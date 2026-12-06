/**
 * @file mmio.c
 * @brief Memory-mapped I/O (MMIO) management for the kernel
 *
 * @author Matheus Boscariol
 * @since 03/12/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#include <mm/mmio.h>

#include "arch/x86_64/paging.h"
#include "kernel/log.h"
#include "mm/vmm.h"

#define PTE_PWT (1ULL << 3)     // page write-through
#define PTE_PCD (1ULL << 4)     // page cache disable
#define MMIO_BASE 0xFFFFD00000000000ULL   // PML4 slot 416: a window for device mappings (verify it is empty with your walker!)

uint64_t bump_pointer = MMIO_BASE; // bump pointer to keep track of the next free address

uint64_t mmio_map(uint64_t phys, size_t size) {
    uint64_t offset = phys % 4096;
    uint64_t first_page = phys - offset;
    uint64_t pages = (offset + size + 4095) / 4096; // round up to whole pages
    uint64_t virt = bump_pointer; // start of the MMIO window

    for (uint64_t i = 0; i < pages; i++) {
        if (vmm_map(get_kernel_pml4_phys(), virt + i * 4096, first_page + i * 4096, PTE_WRITABLE | PTE_PWT | PTE_PCD) == UINT64_MAX) {
            // undo the pages already mapped
            for (uint64_t j = 0; j < i; j++) {
                vmm_unmap(get_kernel_pml4_phys(), virt + j * 4096);
            }
            return UINT64_MAX; // return failure
        }
    }

    bump_pointer = virt + pages * 4096; // advance the bump pointer

    return virt + offset;
}