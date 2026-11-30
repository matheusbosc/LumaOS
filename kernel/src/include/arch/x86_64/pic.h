/**
 * @file pic.h
 * @brief Handles the legacy PIC for IRQ interrupts
 *
 * @author Matheus Boscariol
 * @since 24/11/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#ifndef KERNEL_ARCH_X86_64_PIC_H
#define KERNEL_ARCH_X86_64_PIC_H

#include <stdint.h>

#include "io.h"

#define PIC_MASTER_COMMAND_PORT 0x20
#define PIC_MASTER_DATA_PORT 0x21

#define PIC_SLAVE_COMMAND_PORT 0xA0
#define PIC_SLAVE_DATA_PORT 0xA1

/**
 * Initializes the PIC using ICWs and mask all lines
 * @param master_offset Vector offset for the master IRQs
 * @param slave_offset Vector offset for the slave IRQs
 */
void pic_remap(uint8_t master_offset, uint8_t slave_offset);

/**
 * Masks (Disables) a line
 * @param irq The IRQ number
 */
void pic_set_mask(uint8_t irq);

/**
 * Unmasks (Enables) a line
 * @param irq The IRQ Number
 */
void pic_clear_mask(uint8_t irq);

/**
 * Sends an EOI to tell the PIC that the interrupt is over
 * @param irq The IRQ Number
 */
void pic_send_eoi(uint8_t irq);

inline uint8_t pic_read_irr(void)
{
    outb(PIC_MASTER_COMMAND_PORT, 0x0A);
    return inb(PIC_MASTER_COMMAND_PORT);
}

inline uint8_t pic_read_isr(void)
{
    outb(PIC_MASTER_COMMAND_PORT, 0x0B);
    return inb(PIC_MASTER_COMMAND_PORT);
}

#endif
