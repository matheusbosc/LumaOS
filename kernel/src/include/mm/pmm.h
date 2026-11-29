/**
 * @file pmm.h
 * @brief Physical memory manager
 *
 * @author Matheus Boscariol
 * @since 26/11/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#ifndef KERNEL_MM_PMM_H
#define KERNEL_MM_PMM_H

#include <limine/limine.h>

#define FRAME_SIZE  4096ULL
#define FRAME_SHIFT 12

/// Holds the state of the physical memory manager and information about its memory
struct pmm_state {
    /// virtual address (through the HHDM) of the bitmap
    uint64_t *bitmap;
    /// number of frames the bitmap covers
    uint64_t  frame_count;
    /// how many frames are currently free
    uint64_t  free_frames;
    /// word index where the next search starts
    uint64_t  next_hint;
};

/**
 * Initialize the physical memory manager
 * @param memmap_response The memory map from the bootloader
 */
void pmm_init(const struct limine_memmap_response *memmap_response);

/**
 * Get the current pmm state
 * @return The current pmm state
 */
struct pmm_state get_pmm_state(void);

/**
 * Allocate a frame from the physical memory manager
 * @return The physical address of the allocated frame
 */
uint64_t pmm_alloc_frame(void);

/**
 * Allocates `count` contiguous frames from the physical memory manager
 * @param count Number of contiguous frames to allocate
 * @return The physical address of the allocated frames
 */
uint64_t pmm_alloc_contiguous(uint64_t count);

/**
 * Allocate and zero a frame from the physical memory manager
 * @return The physical address of the allocated frame
 */
uint64_t pmm_alloc_zeroed(void);

/**
 * Allocate and zero `count` contiguous frames from the physical memory manager
 * @param count Number of contiguous frames to allocate
 * @return The physical address of the allocated frame
 */
uint64_t pmm_alloc_zeroed_contiguous(uint64_t count);

/**
 * Frees a frame from the physical memory manager
 * @param physical_addr The physical address of the frame to free
 */
void pmm_free_frame(uint64_t physical_addr);

#endif
