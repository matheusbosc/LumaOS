/**
 * @file heap.h
 * @brief Heap memory manager
 *
 * @author Matheus Boscariol
 * @since 01/12/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#ifndef KERNEL_MM_HEAP_H
#define KERNEL_MM_HEAP_H

#include <stdint.h>
#include <stddef.h>

#define HEAP_BASE          0xFFFFC80000000000ULL        // PML4 slot 400 (verify it is empty with your walker!)
#define HEAP_MAX_SIZE      (64ULL * 1024 * 1024)        // the heap may never grow past 64 MiB
#define HEAP_INITIAL_PAGES 4                            // 16 KiB mapped at boot
#define PAGE_SIZE          4096ULL


#define HEAP_MAGIC_USED  0xA110C8EDA110C8EDULL
#define HEAP_MAGIC_FREE  0xF4EEF4EEF4EEF4EEULL
#define HEAP_ALIGN       16

/// Describes a heap allocation block header.
struct heap_block {
    /// payload bytes (a multiple of 16); the header is NOT counted
    uint64_t size;
    /// HEAP_MAGIC_USED or HEAP_MAGIC_FREE
    uint64_t magic;
    /// next block in ADDRESS order, NULL for the last block
    struct heap_block *next;
    /// previous block in address order, NULL for the first
    struct heap_block *prev;
};  // 32 bytes, so the payload starts 16-byte aligned

struct heap_test_info
{
    void *addr;
    uint64_t magic;
    uint64_t size;
};

/**
 * Initialize the heap and grow it the initial amount of pages.
 */
void heap_init(void);

/**
 * Grows the heap by the specified number of bytes.
 * @param bytes Number of bytes to grow the heap by.
 * @return The number of bytes it grew (or 0 if it failed).
 */
size_t heap_grow(size_t bytes);

/**
 * Allocates a block of heap memory of the specified size.
 * @param size The size of the allocation.
 * @return A pointer to the allocated memory, or NULL if the allocation failed.
 */
void *kmalloc(size_t size);

/**
 * Frees a block of heap memory.
 * @param ptr A pointer to the memory inside the block to free.
 * @return 0 on success, -1 on failure (invalid pointer or double free).
 */
int kfree(void *ptr);

/**
 * Splits a block of heap memory into two blocks.
 * @param block A pointer to the block to split.
 * @param size The size of the allocation (first block).
 */
void split(struct heap_block *block, size_t size);

/**
 * Coalesces adjacent free blocks into a single block.
 * @param block A pointer to the block to coalesce.
 */
void coalesce(struct heap_block *block);

/**
 * Dumps the heap's content for debugging.
 */
void heap_dump(void);

/**
 * Prints the current state and stats of the heap.
 */
void heap_stats(void);

#endif
