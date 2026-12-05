/**
 * @file idt.h
 * @brief Initializes and holds the IDT for the kernel
 *
 * @author Matheus Boscariol
 * @since 18/11/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#ifndef KERNEL_ARCH_X86_64_IDT_H
#define KERNEL_ARCH_X86_64_IDT_H

#include <stdint.h>

/// The frame holding the registers when an interrupt happens
struct interrupt_frame {
    uint64_t r15, r14, r13, r12, r11, r10, r9, r8, rbp, rdi, rsi, rdx, rcx, rbx, rax;
    uint64_t vector, error_code;
    uint64_t rip, cs, rflags, rsp, ss;     // pushed by the CPU
};

_Static_assert(sizeof(struct interrupt_frame) == 176, "Interrupt Frame must be 176 bytes");

/// Entry for the ist holding information about the interrupt
struct __attribute__((packed)) idt_entry {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t  ist;
    uint8_t  type_attr;
    uint16_t offset_mid;
    uint32_t offset_high;
    uint32_t reserved;
};
_Static_assert(sizeof(struct idt_entry) == 16, "IDT entry must be 16 bytes");

/// The idtr register holding information about the idt
struct __attribute__((packed)) idtr {
    /// The size of the idt
    uint16_t limit;
    /// The base address of the idt
    uint64_t base;
};

_Static_assert(sizeof(struct idtr) == 10, "IDTR must be 10 bytes");

extern const char *idt_exception_table[];
extern uint64_t isr_stub_table[256];

/**
 * Prints information about an exception
 * @param frame The frame that caused the exception
 */
void exception_handler(struct interrupt_frame *frame);

/**
 * Initializes the IDT and loads it
 */
void init_idt(void);

/**
 * Sets a gate (entry) for the idt
 * @param vector The exception vector
 * @param handler The address of the handler
 * @param selector The GDT selector
 * @param ist The ist used (0 = none, 1-7)
 * @param type_attr The type attribute
 */
void idt_set_gate(int vector, uint64_t handler, uint16_t selector, uint8_t ist, uint8_t type_attr);

#endif
