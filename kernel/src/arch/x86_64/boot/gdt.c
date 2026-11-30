/**
 * @file gdt.c
 * @brief Initializes and holds the GDT for the kernel
 *
 * @author Matheus Boscariol
 * @since 15/11/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */
#include <arch/x86_64/gdt.h>
#include <lib/kstring.h>
#include <stdbool.h>
#include <kernel/tools.h>
#include <kernel/log.h>
#include <stdint.h>

struct gdt_entry gdt[7];
struct gdtr _gdtr;
struct tss tss_data;

static uint8_t ist1_stack[16384] __attribute__((aligned(16)));
static uint8_t ist2_stack[16384] __attribute__((aligned(16)));
static uint8_t ist3_stack[16384] __attribute__((aligned(16)));
static uint8_t ist4_stack[16384] __attribute__((aligned(16)));
static uint8_t ist5_stack[16384] __attribute__((aligned(16)));
static uint8_t ist6_stack[16384] __attribute__((aligned(16)));
static uint8_t ist7_stack[16384] __attribute__((aligned(16)));
static uint8_t kernel_stack[16384] __attribute__((aligned(16)));

void init_gdt(void) {
    LOG_DEBUG("Initializing GDT...\n");
    LOG_DEBUG("Setting Entries...\n");

    gdt_set_entry(1, get_access_byte(true, true, CODE_DATA_SEGMENT, 0), get_flag_byte(LIMIT_4KIB_PAGES, SEGMENT_16_BIT, true)); // kernel code
    gdt_set_entry(2, get_access_byte(true, false, CODE_DATA_SEGMENT, 0), get_flag_byte(LIMIT_4KIB_PAGES, SEGMENT_16_BIT, false)); // kernel data
    gdt_set_entry(3, get_access_byte(true, false, CODE_DATA_SEGMENT, 3), get_flag_byte(LIMIT_4KIB_PAGES, SEGMENT_16_BIT, false)); // user data
    gdt_set_entry(4, get_access_byte(true, true, CODE_DATA_SEGMENT, 3), get_flag_byte(LIMIT_4KIB_PAGES, SEGMENT_16_BIT, true)); // user code

    LOG_DEBUG("Assigning IST Stacks...\n");
    tss_data.ist[0] = (uint64_t)(ist1_stack + sizeof(ist1_stack));
    tss_data.ist[1] = (uint64_t)(ist2_stack + sizeof(ist2_stack));
    tss_data.ist[2] = (uint64_t)(ist3_stack + sizeof(ist3_stack));
    tss_data.ist[3] = (uint64_t)(ist4_stack + sizeof(ist4_stack));
    tss_data.ist[4] = (uint64_t)(ist5_stack + sizeof(ist5_stack));
    tss_data.ist[5] = (uint64_t)(ist6_stack + sizeof(ist6_stack));
    tss_data.ist[6] = (uint64_t)(ist7_stack + sizeof(ist7_stack));

    tss_data.rsp0 = (uint64_t)(kernel_stack + sizeof(kernel_stack));

    tss_data.iopb_offset = sizeof(struct tss);

    LOG_DEBUG("Creating TSS...\n");

    uint64_t tss_base = (uint64_t) & tss_data;
    uint64_t tss_limit = sizeof(tss_data) - 1;

    uint64_t tss_entry_1 = 0;
    uint64_t tss_entry_2 = 0;

    tss_entry_1 |= (tss_limit & 0xFFFF);
    tss_entry_1 |= (tss_base & 0xFFFFFF) << 16;
    tss_entry_1 |= 0x89ULL << 40;
    tss_entry_1 |= ((tss_limit >> 16) & 0xF) << 48;
    tss_entry_1 |= ((tss_base >> 24) & 0xFF) << 56;

    tss_entry_2 |= (tss_base >> 32);

    LOG_DEBUG("Copying TSS to GDT table...\n");

    memcpy(&gdt[5], &tss_entry_1, 8);
    memcpy(&gdt[6], &tss_entry_2, 8);

    LOG_DEBUG("Setting Up GDTR...\n");
    _gdtr.limit = sizeof(gdt) - 1;
    _gdtr.base = (uint64_t) & gdt;

    LOG_DEBUG("Loading GDT...\n");
    asm volatile ("lgdt %0" : : "m"(_gdtr) : "memory");

    LOG_DEBUG("Setting Descriptors...\n");
    asm volatile (
        "movw $0x10, %%ax\n\t"
        "movw %%ax, %%ds\n\t"
        "movw %%ax, %%es\n\t"
        "movw %%ax, %%ss\n\t"
        "movw %%ax, %%fs\n\t"
        "movw %%ax, %%gs\n\t"
        : : : "rax", "memory"
    );

    LOG_DEBUG("Setting CS (long jump)...\n");
    asm volatile (
        "pushq $0x08\n\t"
        "leaq 1f(%%rip), %%rax\n\t"
        "pushq %%rax\n\t"
        "lretq\n\t"
        "1:\n\t"
        : : : "rax", "memory"
    );

    LOG_DEBUG("Marking TSS as busy...\n");
    asm volatile (
        "movw $0x28, %%ax\n\t"
        "ltr %%ax\n\t"
        : : : "rax", "memory"
    );

    LOG_DEBUG("Loaded GDT Successfully\n\n");
}

void gdt_set_entry(int index, uint8_t access, uint8_t flags) {
    gdt[index].limit = 0xFFFF;
    gdt[index].base1 = 0;
    gdt[index].base2 = 0;
    gdt[index].base3 = 0;

    gdt[index].flags = flags | 0b00001111;
    gdt[index].access = access;
}

uint8_t get_access_byte(bool rw, bool exec, bool type, uint8_t dpl) {
    return 0x80 // Present
           | ((dpl & 3) << 5) // Privilege level
           | (type ? 0x10 : 0x00) // Descriptor type (S)
           | (exec ? 0x08 : 0x00) // Executable
           | (rw ? 0x02 : 0x00); // Readable / writable
}

uint8_t get_flag_byte(bool granularity, bool size, bool long_mode) {
    return (granularity ? 0x80 : 0)
           | (size ? 0x40 : 0)
           | (long_mode ? 0x20 : 0);
}
