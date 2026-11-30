/**
 * @file irq.c
 * @brief IRQ Handler and utilities
 *
 * @author Matheus Boscariol
 * @since 24/11/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#include <arch/x86_64/irq.h>
#include <arch/x86_64/idt.h>
#include <arch/x86_64/pic.h>

#include <stddef.h>

static irq_handler_fn irq_handlers[16];

void irq_register(uint8_t irq, irq_handler_fn fn)
{
    if (irq >= 16)
        return;
    irq_handlers[irq] = fn;
}

void irq_handler(struct interrupt_frame *frame)
{
    uint8_t irq = frame->vector - 32;

    if (irq >= 16)
        return;

    if (irq == 7 || irq == 15) {
        // Check for spurious IRQ7
        uint8_t isr = pic_read_isr();

        if (!(isr & (1 << (irq  > 7 ? irq - 8 : irq)))) {
            // Spurious IRQ, no EOI needed
            return;
        }
    }

    if (irq_handlers[irq] != NULL)
        irq_handlers[irq](frame);

    pic_send_eoi(irq);
}
