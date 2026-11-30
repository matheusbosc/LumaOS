/**
 * @file paging.c
 * @brief Handles memory paging and translation
 *
 * @author Matheus Boscariol
 * @since 28/11/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#include <arch/x86_64/paging.h>
#include <kernel/panic.h>

#include "kernel/log.h"

uint64_t translate(uint64_t virtual_address)
{

    kprintf("\n");
    LOG_DEBUG("VIRTUAL ADDRESS TRANSLATION\n");
    LOG_DEBUG("VIRTUAL ADDRESS: %lx\n", virtual_address);

    if ((uint64_t)((int64_t)(virtual_address << 16) >> 16) != virtual_address)
    {
        LOG_ERROR("VIRTUAL ADDRESS TRANSLATION FAILED\n");
        LOG_ERROR("Virtual Address is not Canonical: %lx\n", virtual_address);
        return UINT64_MAX;
    }

    uint64_t cr3;

    asm volatile("mov %%cr3, %0" : "=r"(cr3));

    uint64_t table_phys = cr3 & PTE_ADDR_MASK;

    uint64_t phys = 0;

    bool present, writable, user, nx, huge;

    for (int level = 4; level > 0; level--)
    {
        uint64_t index = (virtual_address >> (12 + 9 * (level - 1))) & 0x1FF;
        uint64_t entry = *(uint64_t *)(table_phys + get_hddm_offset() + index * 8);

        present = entry & PTE_PRESENT;
        writable = entry & PTE_WRITABLE;
        user = entry & PTE_USER;
        nx = entry & PTE_NX;
        huge = entry & PTE_HUGE;

        LOG_DEBUG("LEVEL %d, INDEX %lx:\n          RAW ENTRY: %lx\n          FLAGS:\n           PRESENT: %d\n           USER: %d\n           NX: %d\n           HUGE: %d\n           WRITABLE: %d\n\n", level, index, entry, present, user, nx, huge, writable);

        if ((entry & PTE_PRESENT) == 0)
        {
            LOG_ERROR("VIRTUAL ADDRESS TRANSLATION FAILED\n");
            LOG_ERROR("Entry is not mapped at level %d\n", level);
            return UINT64_MAX;
        }

        if (level == 3 && entry & PTE_HUGE) // If its level 3 && PS bit set (large page)...
        {
            LOG_DEBUG("VIRTUAL ADDRESS TRANSLATION COMPLETE\n");
            return (entry & PTE_ADDR_1G) | (virtual_address & ((1ULL << 30) - 1));

        }
        else if (level == 2 && entry & PTE_HUGE) // If its level 2 and PS bit set (large page)...
        {
            LOG_DEBUG("VIRTUAL ADDRESS TRANSLATION COMPLETE\n");
            return (entry & PTE_ADDR_2M) | (virtual_address & ((1ULL << 21) - 1));
        }
        else if (level == 1) // If its level 1...
        {
            LOG_DEBUG("VIRTUAL ADDRESS TRANSLATION COMPLETE\n");
            return (entry & PTE_ADDR_MASK) | (virtual_address & 0xFFF);
        }

        table_phys = entry & PTE_ADDR_MASK;
    }

    LOG_ERROR("VIRTUAL ADDRESS TRANSLATION FAILED\n");

    return UINT64_MAX;
}
