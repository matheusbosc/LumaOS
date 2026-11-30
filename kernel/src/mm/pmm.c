/**
 * @file pmm.c
 * @brief Physical memory manager
 *
 * @author Matheus Boscariol
 * @since 26/11/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#include <stddef.h>
#include <mm/pmm.h>
#include <limine/limine.h>
#include <kernel/panic.h>

#include "kernel/log.h"

struct pmm_state state;

struct pmm_state get_pmm_state(void) {
    return state;
}

void pmm_init(const struct limine_memmap_response* memmap_response)
{
    // Get the highest usable address
    uint64_t highest_address = 0;

    for (int i = 0; i < memmap_response->entry_count; i++)
    {
        if (memmap_response->entries[i]->type != LIMINE_MEMMAP_USABLE) continue;

        uint64_t end = memmap_response->entries[i]->base +
               memmap_response->entries[i]->length;

        if (end > highest_address)
            highest_address = end;
    }

    if (highest_address == 0)
        PANIC("No usable memory found");

    state.frame_count = highest_address / FRAME_SIZE;
    uint64_t bitmap_bytes = (state.frame_count + 7) / 8;
    uint64_t bitmap_frames = (bitmap_bytes + (FRAME_SIZE - 1)) / FRAME_SIZE;

    struct limine_memmap_entry *first_usable_entry = NULL;

    // Find the first usable entry starting at or above 1 MiB and is at least bitmap_bytes long
    for (int i = 0; i < memmap_response->entry_count; i++)
    {
        struct limine_memmap_entry *entry = memmap_response->entries[i];

        if (entry->type != LIMINE_MEMMAP_USABLE ||  // Is not usable
            entry->base < 0x100000 ||  // Is not above 1 MiB
            entry->length < bitmap_bytes)  // Is not at least bitmap_bytes long
            continue; // Not suitable, continue searching

        first_usable_entry = entry;
        break;
    }

    if (first_usable_entry == NULL)
        PANIC("No usable memory found");

    uint64_t bitmap_phys_addr = first_usable_entry->base;
    state.bitmap = (uint64_t *)(bitmap_phys_addr + get_hddm_offset());

    for (uint64_t i = 0; i < bitmap_frames * (FRAME_SIZE / 8); i++)
    {
        state.bitmap[i] = 0xFFFFFFFFFFFFFFFF; // mark all frames as used (all bits = 1)
    }

    state.free_frames = 0;

    for (uint64_t i = 0; i < memmap_response->entry_count; i++)
    {
        struct limine_memmap_entry *entry = memmap_response->entries[i];

        if (entry->type != LIMINE_MEMMAP_USABLE)
                continue; // Not suitable, continue

        for (uint64_t j = 0; j < entry->length / FRAME_SIZE; j++)
        {
            if (entry->base + (j * FRAME_SIZE) < 0x100000) continue;

            uint64_t frame = (entry->base + (j * FRAME_SIZE)) / FRAME_SIZE; // Get the frame number
            state.bitmap[frame / 64] &= ~(1ULL << (frame % 64)); // clear the bit for the frame

            state.free_frames++;
        }
    }


    for (uint64_t i = 0; i < bitmap_frames; i++)
    {
        // bitmap_phys_addr + (i * FRAME_SIZE) = frame
        // set its bit

        uint64_t frame = (bitmap_phys_addr + (i * FRAME_SIZE)) / FRAME_SIZE; // Get the frame number
        state.bitmap[frame / 64] |= 1ULL << (frame % 64); // set the bit for the frame

        state.free_frames--;
    }

    state.next_hint = 0;


    LOG_DEBUG("Total Memory: %lluMiB\n", state.frame_count * FRAME_SIZE / 1024 / 1024);

}

uint64_t pmm_alloc_frame(void)
{
    for (uint64_t i = 0; i < (state.frame_count + 63) / 64; i++)
    {
        if (state.next_hint == (state.frame_count + 63) / 64) state.next_hint = 0;

        if (state.bitmap[state.next_hint] != 0xFFFFFFFFFFFFFFFF)
        {
            uint64_t bit = __builtin_ffsll(~state.bitmap[state.next_hint]);
            state.bitmap[state.next_hint] |= 1ULL << (bit - 1);
            state.free_frames--;
            return (state.next_hint * 64 + (bit - 1)) * FRAME_SIZE;
        }

        state.next_hint++;

        if (state.next_hint == (state.frame_count + 63) / 64) state.next_hint = 0;
    }

    return 0;
}

uint64_t pmm_alloc_contiguous(uint64_t count)
{
    if (count == 0) return 0;

    uint64_t frames = 0;

    uint64_t contiguous_hint = 0; // The hint that the contiguous frame starts at
    uint64_t contiguous_bit = 0; // The bit that holds the first frame of the contiguous frames

    uint64_t t_next_hint = state.next_hint;

    for (uint64_t i = 0; i < (state.frame_count + 63) / 64; i++)
    {
        if (state.bitmap[t_next_hint] != 0xFFFFFFFFFFFFFFFF)
        {
            // Starting from the left, increase frames for every 0 bit, and reset it to 0 on every 1 bit
            for (long bit = 0; bit < 64; bit++)
            {
                if (frames == 0) contiguous_hint = t_next_hint;

                uint8_t bit_value = (state.bitmap[t_next_hint] >> bit) & 1;

                if (bit_value == 1)
                {
                    frames = 0;
                } else
                {
                    if (frames == 0) contiguous_bit = bit;
                    frames++;
                    if (frames >= count) break;
                }
            }

            if (frames >= count)
            {
                long current_bit = contiguous_bit;
                uint64_t current_hint = contiguous_hint;
                for (uint64_t j = 0; j < count; j++)
                {
                    if (current_bit >= 64)
                    {
                        current_bit = 0;
                        current_hint++;
                    }

                    state.bitmap[current_hint] |= 1ULL << (current_bit);

                    current_bit++;
                }
                state.free_frames -= count;
                state.next_hint = t_next_hint;
                return (contiguous_hint * 64 + (contiguous_bit)) * FRAME_SIZE;
            }
        } else
        {
            frames = 0;
        }

        t_next_hint++;

        if (t_next_hint == (state.frame_count + 63) / 64)
        {
            t_next_hint = 0;
            frames = 0;
        }
    }

    return 0;
}

uint64_t pmm_alloc_zeroed(void)
{
    uint64_t phys_addr = pmm_alloc_frame();

    if (phys_addr == 0)
        return 0;

    // Zero the frame
    return (uint64_t) memset((void*)(phys_addr + get_hddm_offset()), 0, FRAME_SIZE) - get_hddm_offset();
}

uint64_t pmm_alloc_zeroed_contiguous(uint64_t count)
{
    uint64_t phys_addr = pmm_alloc_contiguous(count);

    if (phys_addr == 0)
        return 0;

    // Zero the frame
    return (uint64_t) memset((void*)(phys_addr + get_hddm_offset()), 0, FRAME_SIZE * count) - get_hddm_offset(); // Zero `count` frames
}


void pmm_free_frame(uint64_t physical_addr)
{
    if (physical_addr % FRAME_SIZE != 0)
        PANIC("Invalid physical address: %lx", physical_addr);

    uint64_t frame = physical_addr / FRAME_SIZE;

    if (frame >= state.frame_count)
        PANIC("Invalid frame number %lu. Address: %lx", frame, physical_addr);

    uint64_t word_index = frame / 64;

    if (((state.bitmap[word_index] >> (frame % 64)) & 1) == 1)
    {
        // Clear bit
        state.bitmap[word_index] = ~(~state.bitmap[word_index] | (1ULL << (frame % 64)));
    } else
    {
        PANIC("Double free: %lx", physical_addr);
    }

    state.free_frames++;

    if (word_index < state.next_hint)
        state.next_hint = word_index;
}