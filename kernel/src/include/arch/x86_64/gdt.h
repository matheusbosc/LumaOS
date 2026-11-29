/**
 * @file gdt.h
 * @brief Initializes and holds the GDT for the kernel
 *
 * @author Matheus Boscariol
 * @since 15/11/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */
#ifndef KERNEL_ARCH_X86_64_GDT_H
#define KERNEL_ARCH_X86_64_GDT_H

#include <lib/kstring.h>
#include <stdbool.h>
#include <kernel/tools.h>
#include <kernel/log.h>
#include <stdint.h>

#define CODE_DATA_SEGMENT true
#define LIMIT_BYTES false
#define LIMIT_4KIB_PAGES true
#define SEGMENT_32_BIT true
#define SEGMENT_16_BIT false

/// Entry to be passed to the gdt
struct __attribute__((packed)) gdt_entry {
    uint16_t limit;
    uint16_t base1;
    uint8_t base2;
    /// Generate access byte with get_access_byte()
    uint8_t access;
    /// Generate flag byte with get_flag_byte()
    uint8_t flags;
    uint8_t base3;
};

/// TSS Entry (Equivalent to 2 gdt entries)
struct __attribute__((packed)) tss {
    uint32_t reserved0;
    uint64_t rsp0, rsp1, rsp2;
    uint64_t reserved1;
    /// IST stack addresses
    uint64_t ist[7];
    uint64_t reserved2;
    uint16_t reserved3;
    uint16_t iopb_offset;
};

_Static_assert(sizeof(struct tss) == 104, "TSS must be 104 bytes");

/// Struct to be passed to the cpu holding information about the gdt
struct __attribute__((packed)) gdtr {
    /// Size of the gdt
    uint16_t limit;
    /// Address of the first gdt entry
    uint64_t base;
};

/**
 * Initializes the gdt and loads it
 */
void init_gdt(void);

/**
 * Sets an entry of the gdt with the correct access and flags
 * @param index The GDT entry index
 * @param access The access byte
 * @param flags The flag and limit byte
 */
void gdt_set_entry(int index, uint8_t access, uint8_t flags);

/**
 * Generates the access byte for the GDT
 * @param rw Is the entry readable or writable (data or code)
 * @param exec Is the entry executable (code or data)
 * @param type Descriptor type (code/data or system)
 * @param dpl Privilege level (0 = kernel, 3 = user)
 * @return The full access byte
 */
uint8_t get_access_byte(bool rw, bool exec, bool type, uint8_t dpl);

/**
 * Generates the flag byte for the GDT
 * @param granularity Limit counts bytes or 4kib pages
 * @param size 16-bit segments or 32-bit segments
 * @param long_mode Is a long mode segment
 * @return The full flag byte with limit = 0
 */
uint8_t get_flag_byte(bool granularity, bool size, bool long_mode);

#endif