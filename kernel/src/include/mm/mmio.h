/**
 * @file mmio.h
 * @brief Memory-mapped I/O (MMIO) management for the kernel
 *
 * @author Matheus Boscariol
 * @since 03/12/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#ifndef KERNEL_MM_MMIO_H
#define KERNEL_MM_MMIO_H

#include <stdint.h>
#include <stddef.h>

#define PTE_PWT (1ULL << 3)     // page write-through
#define PTE_PCD (1ULL << 4)     // page cache disable
#define MMIO_BASE 0xFFFFD00000000000ULL   // PML4 slot 416: a window for device mappings (verify it is empty with your walker!)

/**
 * Maps a physical address range to a virtual address range in the MMIO window.
 * @param phys The physical address to map.
 * @param size The size of the range to map.
 * @return The virtual address corresponding to the physical address, or UINT64_MAX on failure
 */
uint64_t mmio_map(uint64_t phys, size_t size);

#endif