/**
 * @file paging.h
 * @brief Handles memory paging and translation
 *
 * @author Matheus Boscariol
 * @since 28/11/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#ifndef KERNEL_ARCH_X86_64_PAGING_H
#define KERNEL_ARCH_X86_64_PAGING_H

#include <stdint.h>

#define PTE_PRESENT   (1ULL << 0)
#define PTE_WRITABLE  (1ULL << 1)
#define PTE_USER      (1ULL << 2)
#define PTE_PWT       (1ULL << 3)
#define PTE_PCD       (1ULL << 4)
#define PTE_ACCESSED  (1ULL << 5)
#define PTE_DIRTY     (1ULL << 6)
#define PTE_HUGE      (1ULL << 7)    // the PS bit in levels 3 and 2
#define PTE_GLOBAL    (1ULL << 8)
#define PTE_NX        (1ULL << 63)

#define PTE_ADDR_MASK   0x000FFFFFFFFFF000ULL   // bits 12 to 51: 4 KiB table or frame
#define PTE_ADDR_2M     0x000FFFFFFFE00000ULL   // bits 21 to 51: 2 MiB page
#define PTE_ADDR_1G     0x000FFFFFC0000000ULL   // bits 30 to 51: 1 GiB page

/**
 * Converts/Translates a virtual address to its corresponding physical address
 * @param virtual_address The virtual address to translate
 * @return The physical address corresponding to the virtual address
 */
uint64_t translate(uint64_t virtual_address);

#endif
