/**
 * @file pic.c
 * @brief Handles the legacy PIC for IRQ interrupts
 *
 * @author Matheus Boscariol
 * @since 24/11/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#include <stdint.h>
#include <arch/x86_64/pic.h>

#include <arch/x86_64/io.h>

#include "kernel/log.h"

static uint8_t master_mask, slave_mask;

void pic_remap(uint8_t master_offset, uint8_t slave_offset)
{
    // Initialization Sequence
    outb(PIC_MASTER_COMMAND_PORT, 0x11);  // Master: Start Init
    io_wait();
    outb(PIC_SLAVE_COMMAND_PORT, 0x11);  // Slave:  Start Init
    io_wait();

    outb(PIC_MASTER_DATA_PORT, master_offset);  // Master: Vector Offset
    io_wait();
    outb(PIC_SLAVE_DATA_PORT, slave_offset);  // Slave:  Vector Offset
    io_wait();

    outb(PIC_MASTER_DATA_PORT, 0x04);  // Master: Slave Location
    io_wait();
    outb(PIC_SLAVE_DATA_PORT, 0x02);  // Slave:  Cascade Identity
    io_wait();

    outb(PIC_MASTER_DATA_PORT, 0x01);  // Master: 8086 Mode
    io_wait();
    outb(PIC_SLAVE_DATA_PORT, 0x01);  // Slave:  8086 Mode
    io_wait();

    // Set Masks
    outb(PIC_MASTER_DATA_PORT, 0xFF);  // Master: Mask Everything
    io_wait();
    outb(PIC_SLAVE_DATA_PORT, 0xFF);  // Slave:  Mask Everything
    io_wait();

    master_mask = 0xFF;
    slave_mask = 0xFF;


}

void pic_set_mask(uint8_t irq)
{
    uint8_t bit = irq % 8;

    uint8_t mask;
    if (irq >= 8) mask = slave_mask;
    else mask = master_mask;

    mask = mask | (1 << bit); // Calculate the mask (XOR the correct irq bit)

    if (irq >= 8)
    {
        outb(PIC_SLAVE_DATA_PORT, mask);
        slave_mask = mask;
    }
    else
    {
        outb(PIC_MASTER_DATA_PORT, mask);
        master_mask = mask;
    }

    LOG_DEBUG("master: %2x   slave: %2x\n", master_mask, slave_mask);

}

void pic_clear_mask(uint8_t irq)
{
    uint8_t bit = irq % 8;

    uint8_t mask;
    if (irq >= 8) mask = slave_mask;
    else mask = master_mask;

    mask = mask & ~(1 << bit); // Calculate the mask

    if (irq >= 8)
    {
        outb(PIC_SLAVE_DATA_PORT, mask);
        slave_mask = mask;
    }
    else
    {
        outb(PIC_MASTER_DATA_PORT, mask);
        master_mask = mask;
    }

    LOG_DEBUG("master: %2x   slave: %2x\n", master_mask, slave_mask);
}

void pic_send_eoi(uint8_t irq)
{
    if (irq >= 8) outb(PIC_SLAVE_COMMAND_PORT, 0x20);
    outb(PIC_MASTER_COMMAND_PORT, 0x20);
}