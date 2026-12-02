/**
 * @file vmm.c
 * @brief Virtual memory manager
 *
 * @author Matheus Boscariol
 * @since 29/11/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#include <stdbool.h>
#include <mm/vmm.h>
#include <mm/pmm.h>
#include <arch/x86_64/paging.h>
#include <kernel/log.h>
#include <kernel/vars.h>

struct address_space kernel_address_space;

uint64_t get_kernel_pml4_phys(void)
{
    return kernel_address_space.pml4_phys;
}

void vmm_init(void)
{
    uint64_t cr3;
    asm volatile ("mov %%cr3, %0" : "=r" (cr3));

    kernel_address_space.pml4_phys = cr3 & PTE_ADDR_MASK;
    kernel_address_space.region_count = 0;
}

void vmm_add_region(uint64_t start, uint64_t end, uint64_t flags)
{
    if (kernel_address_space.region_count == 8 || start % 4096 || end % 4096 || start >= end)
    {
        LOG_ERROR("VMM Add Region: Region is Invalid!\n");
        return;
    }

    kernel_address_space.regions[kernel_address_space.region_count].start = start;
    kernel_address_space.regions[kernel_address_space.region_count].end = end;
    kernel_address_space.regions[kernel_address_space.region_count].flags = flags;
    kernel_address_space.region_count++;
}

uint64_t vmm_map(uint64_t pml4_phys, uint64_t virtual_address, uint64_t physical_address, uint64_t flags)
{
    LOG_DEBUG("VMM MAPPER");
    if ((uint64_t)((int64_t)(virtual_address << 16) >> 16) != virtual_address || // Address is not canonical
        physical_address % 4096 || // Physical Address is not 4KiB aligned
        virtual_address % 4096)    // Virtual address is not 4KiB aligned
    {
        LOG_ERROR("VMM Map: Address is Invalid!\n");
        return UINT64_MAX; // Return error
    }

    LOG_DEBUG("Address verified\n");

    uint64_t table_phys = pml4_phys;

    for (int level = 4; level >= 2; level--)
    {
        LOG_DEBUG("Level: %d\n", level);
        uint64_t index = (virtual_address >> (12 + 9 * (level - 1))) & 0x1FF;
        uint64_t entry = *(uint64_t *)(table_phys + get_hddm_offset() + index * 8);


        if ((entry & PTE_PRESENT) != 0) // If entry is present, 
        {
            if (level <= 3 && entry & PTE_HUGE) { // if the level is 3 or lower, and its a large page...
                LOG_ERROR("VMM Map: Address already covered by large page\n");
                return UINT64_MAX; // Return error
            }

            // if its present, but not large, just go down
        } else { // If its not present, allocate a new page table

            uint64_t new_table = pmm_alloc_zeroed(); // Allocate memory for a page table
            if (new_table == 0) // If allocation fails...
            {
                LOG_ERROR("VMM Map: Failed to allocate new page table. Out Of Memory!\n");
                return UINT64_MAX; // Return error
            }

            entry = new_table | PTE_PRESENT | PTE_WRITABLE; // The new entry value
            if ((flags & PTE_USER) != 0) // If its user accessible...
            {
                entry |= PTE_USER; // Set user flag
            }

            uint64_t slot_address = table_phys + get_hddm_offset() + index * 8; // The address of the slot in the table (where the entry goes)
            *(uint64_t *)slot_address = entry; // Set the entry
        }

        table_phys = entry & PTE_ADDR_MASK; // Go down a level

    }

    uint64_t index = (virtual_address >> 12) & 0x1FF;
    uint64_t *leaf = (uint64_t *)(table_phys + get_hddm_offset() + index * 8);

    if ((*leaf & PTE_PRESENT) != 0) // If the leaf is present...
    {
        LOG_ERROR("VMM Map: Address already mapped\n");
        return UINT64_MAX;
    }

    LOG_DEBUG("Setting leaf\n");
    *leaf = physical_address | flags | PTE_PRESENT;
    LOG_DEBUG("Invalidating virtual address\n");
    invlpg((void *)virtual_address);
    return virtual_address;
}

uint64_t vmm_unmap(uint64_t pml4_phys, uint64_t virtual_address)
{
    if ((uint64_t)((int64_t)(virtual_address << 16) >> 16) != virtual_address || // Address is not canonical
        virtual_address % 4096)    // Virtual address is not 4KiB aligned
    {
        LOG_ERROR("VMM Unmap: Address is Invalid!\n");
        return UINT64_MAX; // Return error
    }

    uint64_t table_phys = pml4_phys;

    for (int level = 4; level >= 2; level--)
    {
        uint64_t index = (virtual_address >> (12 + 9 * (level - 1))) & 0x1FF;
        uint64_t entry = *(uint64_t *)(table_phys + get_hddm_offset() + index * 8);

        // Check for a non-present level...
        if ((entry & PTE_PRESENT) == 0)
        {
            LOG_ERROR("VMM Unmap: Address is not mapped\n");
            return UINT64_MAX;
        }

        // Check for a large level 3 or 2
        if (level <= 3 && (entry & PTE_HUGE))
        {
            LOG_ERROR("VMM Unmap: Address is a large page\n");
            return UINT64_MAX;
        }

        table_phys = entry & PTE_ADDR_MASK; // Go down a level
    }

    uint64_t index = (virtual_address >> 12) & 0x1FF;
    uint64_t *leaf = (uint64_t *)(table_phys + get_hddm_offset() + index * 8);

    if ((*leaf & PTE_PRESENT) == 0) // If the leaf is not present...
    {
        LOG_ERROR("VMM Unmap: Address not mapped\n");
        return UINT64_MAX;
    }

    uint64_t phys = (*leaf & PTE_ADDR_MASK) | (virtual_address & 0xFFF); // Get the physical address

    *leaf = 0; // Clear the leaf entry
    invlpg((void *)virtual_address);
    return phys; // Return physical address
}

bool vmm_page_fault_handler(uint64_t fault_address, uint64_t error_code)
{
    if (error_code & 1) // If its present...
        return false; // Protection violation

    if (kernel_address_space.region_count == 0) // If no regions are defined...
        return false; // Bad access

    struct vmm_region region;

    // Find the region that contains the fault address
    for (int i = 0; i < kernel_address_space.region_count; i++)
    {
        struct vmm_region temp = kernel_address_space.regions[i];
        if (temp.start <= fault_address && fault_address < temp.end)
        {
            region = kernel_address_space.regions[i];
            break;
        } else if (i == kernel_address_space.region_count - 1)
            return false; // Bad access
    }

    // Allocate and map the page
    uint64_t page = (fault_address / 4096) * 4096; // Round down to nearest page
    uint64_t frame = pmm_alloc_zeroed();
    if (frame == 0) return false; // Out of memory

    if (vmm_map(kernel_address_space.pml4_phys, page, frame, region.flags) == UINT64_MAX)
    {
        pmm_free_frame(frame);
        return false;
    }

    return true;
}