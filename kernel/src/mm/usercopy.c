/**
 * @file usercopy.c
 * @brief Provides utilities for safely copying memory in user mode
 *
 * @author Matheus Boscariol
 * @since 14/12/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#include <mm/usercopy.h>
#include <kernel/syscall.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "arch/x86_64/paging.h"
#include "kernel/vars.h"
#include "mm/vmm.h"

bool user_range_ok(const void* ptr, size_t len, bool write)
{
    if (len == 0) return true;
    void* end_ptr = (void*)((uintptr_t)ptr + len);

    if (end_ptr < ptr || (uint64_t)end_ptr > USER_TOP) return false;

    if ((uint64_t)((int64_t)((uint64_t)ptr << 16) >> 16) != (uint64_t)ptr || // Address is not canonical
            (uint64_t)ptr % 4096) // Virtual address is not 4KiB aligned
    {
        return false;
    }

    for (uint64_t i = (uint64_t)ptr; i < (uint64_t)end_ptr; i++)
    {
        uint64_t table_phys = get_kernel_pml4_phys();

        for (int level = 4; level >= 2; level--)
        {
            uint64_t index = (i >> (12 + 9 * (level - 1))) & 0x1FF;
            uint64_t entry = *(uint64_t*)(table_phys + get_hddm_offset() + index * 8);


            if (!((entry & PTE_PRESENT) != 0 &&
                (entry & PTE_USER) != 0 &&
                (write ? (entry & PTE_WRITABLE) != 0 : true) &&
                (entry & PTE_HUGE) == 0)) // If entry is invalid
            {
                return false;
            }

            table_phys = entry & PTE_ADDR_MASK; // Go down a level
        }

        uint64_t index = (i >> 12) & 0x1FF;
        uint64_t* leaf = (uint64_t*)(table_phys + get_hddm_offset() + index * 8);

        if (!((*leaf & PTE_PRESENT) != 0 &&
            (*leaf & PTE_USER) != 0 &&
            (write ? (*leaf & PTE_WRITABLE) != 0 : true) &&
            (*leaf & PTE_HUGE) == 0)) // If the leaf is invalid
            return false;
    }

    return true;
}

int copy_from_user()
{
}

int copy_to_user()
{
}
