/**
 * @file vmm.h
 * @brief Virtual memory manager
 *
 * @author Matheus Boscariol
 * @since 29/11/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#ifndef KERNEl_MM_VMM_H
#define KERNEl_MM_VMM_H

#include <stdint.h>
#include <stdbool.h>

#define VMM_TEST_BASE  0xFFFFC00000000000ULL   // PML4 slot 384: unused by Limine (verify!)

/// Represents a virtual memory region.
struct vmm_region {
    /// first virtual address of the region (4 KiB aligned)
    uint64_t start;
    /// one past the last byte (4 KiB aligned)
    uint64_t end;
    /// PTE flags to use when a page of the region is mapped
    uint64_t flags;
};

/// Represents an address space.
struct address_space {
    /// physical address of the top-level table
    uint64_t pml4_phys;
    /// lazily mapped regions (demand paging)
    struct vmm_region regions[8];
    /// number of regions in the address space
    uint64_t region_count;
};

/**
 * Returns the physical address of the top-level table.
 * @return The physical address of the top-level table
 */
uint64_t get_kernel_pml4_phys(void);

/**
 * Initialize the virtual memory manager and the kernel address space.
 */
void vmm_init(void);

/**
 * Add a region to the kernel address space.
 * @param start The starting virtual address of the region (4 KiB aligned)
 * @param end The ending virtual address of the region (4 KiB aligned)
 * @param flags The PTE flags to use when a page of the region is mapped
 */
void vmm_add_region(uint64_t start, uint64_t end, uint64_t flags);

/**
 * Maps a virtual address to a physical address in the given address space.
 * @param pml4_phys The physical address of the top-level table
 * @param virtual_address The virtual address to map
 * @param physical_address The physical address to map to
 * @param flags The PTE flags to use when a page of the region is mapped
 * @return The virtual address of the mapped page, or UINT64_MAX if mapping failed
 */
uint64_t vmm_map(uint64_t pml4_phys, uint64_t virtual_address, uint64_t physical_address, uint64_t flags);

/**
 * Unmaps a virtual address in the given address space.
 * @param pml4_phys The physical address of the top-level table
 * @param virtual_address The virtual address to unmap
 * @return The physical address of the unmapped frame, or UINT64_MAX if unmapping failed
 */
uint64_t vmm_unmap(uint64_t pml4_phys, uint64_t virtual_address);

/**
 * Handles a page fault in the given address space (demand paging).
 * @param fault_address The virtual address that caused the page fault
 * @param error_code The error code associated with the page fault
 * @return True if the page fault was handled successfully, false otherwise
 */
bool vmm_page_fault_handler(uint64_t fault_address, uint64_t error_code);

/**
 * Invalidate a virtual address in the given address space.
 * @param virt The virtual address to invalidate
 */
inline static void invlpg(void *virt)
{
    asm volatile("invlpg (%0)" ::"r"(virt) : "memory");
}

#endif
