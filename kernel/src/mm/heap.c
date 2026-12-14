/**
 * @file heap.c
 * @brief Heap memory manager
 *
 * @author Matheus Boscariol
 * @since 01/12/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */


#include <mm/heap.h>

#include "arch/x86_64/paging.h"
#include "arch/x86_64/irq.h"
#include "kernel/log.h"
#include "kernel/panic.h"
#include "kernel/spinlock.h"
#include "mm/pmm.h"
#include "mm/vmm.h"

void *heap_end;
struct heap_block *first;
struct heap_block *last;

spinlock_t heap_lock;

void heap_init(void)
{
    // Initialize heap
    heap_end = (void *)HEAP_BASE;
    first = NULL;
    last = NULL;

    // Grow heap base amount
    if (heap_grow(HEAP_INITIAL_PAGES * PAGE_SIZE) == 0) PANIC("Failed to initialize heap\n");

    // Assign first block
    first = (struct heap_block *)HEAP_BASE;

}

size_t heap_grow(size_t bytes)
{
    uint64_t pages = (bytes + (PAGE_SIZE - 1)) / PAGE_SIZE; // Number of pages to be allocated
    if ((uint64_t)heap_end + pages * PAGE_SIZE > HEAP_BASE + HEAP_MAX_SIZE) return 0; // Check if the heap will exceed the maximum size

    for (uint64_t i = 0; i < pages; i++) // Loop through each page to be allocated
    {
        uint64_t frame = pmm_alloc_frame(); // Allocate a frame to hold the new heap block

        // if the frame allocation fails or the virtual memory mapping fails
        if (frame == 0 || vmm_map(get_kernel_pml4_phys() ,(uint64_t)heap_end + i * PAGE_SIZE, frame, PTE_WRITABLE) == UINT64_MAX)
        {
            // Undo the allocation and mapping for the pages already allocated
            for (uint64_t j = 0; j < i; j++)
            {
                uint64_t phys = vmm_unmap(get_kernel_pml4_phys(), (uint64_t)heap_end + j * PAGE_SIZE);
                pmm_free_frame(phys);
            }

            // If this frame only failed to map, then unmap and free it
            if (frame != 0)
            {
                uint64_t phys = vmm_unmap(get_kernel_pml4_phys(), (uint64_t)heap_end + i * PAGE_SIZE);
                pmm_free_frame(phys);
            } else
                pmm_free_frame(frame);

            return 0;
        }
    }

    // Create new heap block
    struct heap_block *new = heap_end;
    new->size = pages * PAGE_SIZE - 32;
    new->magic = HEAP_MAGIC_FREE;

    // Reorder the block list
    new->prev = last;
    if (last != NULL) last->next = new;
    last = new;
    heap_end += pages * PAGE_SIZE;
    new->next = NULL;

    // Join surrounding empty blocks
    coalesce(new);

    return pages * PAGE_SIZE;
}

void *kmalloc(size_t size)
{
    if (size == 0) return NULL;

    if (size > HEAP_MAX_SIZE) // If the size is bigger than the heap limit...
    {
        LOG_ERROR("Requested size exceeds heap limit!\n");
        return NULL;
    }

    size = (size + 15) / 16 * 16;

    uint64_t flags = spin_lock_irq_save(&heap_lock);

    struct heap_block *best_fit = NULL;

    for (int i = 0; i < 2; i++) // Loop max of 2 times
    {
        for (struct heap_block *block = first; block != NULL; block = block->next) // Check each block
        {
            if (block->magic == HEAP_MAGIC_FREE && block->size >= size) // If the block is free and big enough...
            {
                if (best_fit == NULL || block->size < best_fit->size)
                {
                    best_fit = block;
                }
            }
        }

        if (best_fit != NULL)
        {
            split(best_fit, size); // Split the block into two parts
            best_fit->magic = HEAP_MAGIC_USED; // Mark the block as used
            spin_unlock_irq_restore(&heap_lock, flags);
            return best_fit + 1; // Return the address of the allocated memory (block address + 32 bytes)
        }

        if (i == 1) // If the loop has run twice and still not found a suitable block...
        {
            LOG_ERROR("Failed to allocate memory!\n");
            spin_unlock_irq_restore(&heap_lock, flags);
            return NULL;
        }

        if (heap_grow(size + 32) == 0) // If the heap failed to grow...
        {
            LOG_ERROR("Failed to grow heap!\n");
            spin_unlock_irq_restore(&heap_lock, flags);
            return NULL;
        }
    }

    spin_unlock_irq_restore(&heap_lock, flags);

    return NULL;
}

int kfree(void *ptr)
{
    if (ptr == NULL) return 0;
    if ((uint64_t)ptr > (uint64_t)heap_end || (uint64_t)ptr < HEAP_BASE + 32) // If the pointer is out of the bounds of the heap...
    {
        LOG_ERROR("Invalid free! Pointer out of bounds\n");
        return -1;
    }

    uint64_t flags = spin_lock_irq_save(&heap_lock);

    struct heap_block *block = (struct heap_block *)((uint64_t)ptr - 32); // Get the address of the block header

    struct heap_block *pointer_test = first;
    while (pointer_test != NULL) // Check if the pointer is valid
    {
        if (pointer_test == block) break;
        pointer_test = pointer_test->next;
    }

    if (pointer_test == NULL) // If the pointer is not valid...
    {
        LOG_ERROR("Invalid free! Pointer not found in heap\n");
        spin_unlock_irq_restore(&heap_lock, flags);
        return -1;
    }

    // If the block is already freed...
    if (block->magic == HEAP_MAGIC_FREE)
    {
        LOG_ERROR("Invalid Free! Double Free\n");
        spin_unlock_irq_restore(&heap_lock, flags);
        return -1;
    }

    // If the block has an invalid magic value...
    if (block->magic != HEAP_MAGIC_USED)
    {
        LOG_ERROR("Invalid Free! Heap corrupted\n");
        PANIC("Heap corrupted! Invalid magic value!\n"); // Panic, because heap corruption might've happened, and can cause further issues
    }

    // Mark block as free
    block->magic = HEAP_MAGIC_FREE;

    // Join surrounding free blocks
    coalesce(block);

    spin_unlock_irq_restore(&heap_lock, flags);

    return 0;
}

void split(struct heap_block *block, size_t size)
{
    // Calculate the remaining space after splitting the block
    uint64_t remainder = block->size - size;

    // If the splitting results in an unusable block, return.
    if (remainder < sizeof(struct heap_block) + 16) return;

    // Get the address of the new block
    struct heap_block *new = (struct heap_block *)((uint64_t)block + 32 + size);

    // Set the new block's properties
    new->size = remainder - 32;
    new->magic = HEAP_MAGIC_FREE;

    // Reorder the block list
    new->prev = block;
    new->next = block->next;

    if (block->next != NULL) block->next->prev = new;
    else last = new;

    block->next = new;
    block->size = size;
}

void coalesce(struct heap_block *block)
{
    // If the next block is free
    if (block->next != NULL && block->next->magic == HEAP_MAGIC_FREE)
    {
        // Increase the size of the current block by the size of the next block
        block->size += 32 + block->next->size;

        // Reorder the block list
        if (block->next->next == NULL) {
            last = block;
            block->next = NULL;
        }
        else
        {
            block->next = block->next->next;
            block->next->prev = block;
        }
    }

    // If the previous block is free
    if (block->prev != NULL && block->prev->magic == HEAP_MAGIC_FREE)
    {
        // Increase the size of the previous block by the size of the current block
        block->prev->size += 32 + block->size;

        // Reorder the block list
        if (block->next == NULL) {
            last = block->prev; 
            block->prev->next = NULL;
        }
        else
        {
            block->prev->next = block->next;
            block->next->prev = block->prev;
        }
    }
}

void heap_dump(void)
{
    // If the heap is empty, return
    if (first == NULL) return;

    // Print info from all the blocks
    struct heap_block *block = first;
    while (block != NULL)
    {
        LOG_INFO("Block at %p, size %lu, magic %x, prev %p, next %p\n", block, block->size, block->magic, block->prev, block->next);
        block = block->next;
    }
}

void heap_stats(void)
{
    // If the heap is empty, return
    if (first == NULL) return;

    uint64_t total_bytes_mapped = 0;
    uint64_t bytes_used = 0;
    uint64_t bytes_free = 0;
    uint64_t block_count = 0;
    struct heap_block *largest_block = NULL;
    struct heap_block *block = first;

    // Go through all the blocks and fill out the stats
    while (block != NULL)
    {
        if (largest_block == NULL || largest_block->size < block->size)
        {
            largest_block = block;
        }
        block_count++;
        total_bytes_mapped += 32 + block->size;
        if (block->magic == HEAP_MAGIC_FREE) bytes_free += block->size;
        else bytes_used += block->size;
        block = block->next;
    }

    LOG_INFO("========= HEAP STATS =========\n");
    LOG_INFO("Total bytes mapped: %lu\n", total_bytes_mapped);
    LOG_INFO("Block count: %lu\n", block_count);
    LOG_INFO("Bytes used: %lu\n", bytes_used);
    LOG_INFO("Bytes free: %lu\n", bytes_free);
    LOG_INFO("Largest block: %p, size %lu\n", largest_block, largest_block->size);
    LOG_INFO("======= HEAP STATS END ========\n\n\n");

}