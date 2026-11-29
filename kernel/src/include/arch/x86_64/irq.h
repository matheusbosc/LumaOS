/**
 * @file irq.h
 * @brief IRQ Handler and utilities
 *
 * @author Matheus Boscariol
 * @since 24/11/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#ifndef KERNEL_ARCH_X86_64_IRQ_H
#define KERNEL_ARCH_X86_64_IRQ_H

#include <arch/x86_64/idt.h>

typedef void (*irq_handler_fn)(struct interrupt_frame *frame);

/**
 * Registers a handler function for the specified IRQ number
 * @param irq IRQ number
 * @param fn Reference to the handler function
 */
void irq_register(uint8_t irq, irq_handler_fn fn);

/**
 * Calls the correct handler and returns the interrupt
 * @param frame The frame that caused the exception
 */
void irq_handler(struct interrupt_frame *frame);

/**
 * Saves the IRQ and disables interrupts (used when using a variable that is modified by an interrupt)
 * @return The saved IRQ flags
 */
static inline uint64_t irq_save(void) {
    uint64_t flags;
    asm volatile ("pushfq\n\tpopq %0\n\tcli" : "=r"(flags) : : "memory");
    return flags;
}

/**
 * Restores the IRQ and re-enables interrupts (used when using a variable that is modified by an interrupt)
 * @param flags The flags from the saved IRQ
 */
static inline void irq_restore(uint64_t flags) {
    if (flags & (1 << 9)) asm volatile ("sti" : : : "memory");   // bit 9 of rflags is IF
}

#endif
