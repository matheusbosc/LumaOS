/**
 * @file pit.c
 * @brief Handles timer interrupts from the PIT (Programmable Interrupt Timer)
 *
 * @author Matheus Boscariol
 * @since 24/11/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#include <arch/x86_64/pit.h>

#include "arch/x86_64/io.h"
#include <kernel/kprintf.h> 
#include "arch/x86_64/irq.h"
#include "arch/x86_64/pic.h"

volatile uint64_t pit_ticks = 0;
volatile uint16_t pit_frequency = 0;

/**
 * Handles the timer
 * @param frame The frame that caused the exception
 */
static void timer_irq(struct interrupt_frame *frame)
{
    (void)frame;
    pit_ticks++;
}

void pit_init(uint16_t frequency)
{
    if (frequency == 0) return;

    uint16_t divisor = 1193182 / frequency;

    outb(0x43, 0x36); // PIT command byte
    outb(0x40, divisor & 0xFF); // Send the divisor low byte
    outb(0x40, divisor >> 8);   // Send the divisor high byte

    pit_frequency = frequency;

    irq_register(0, timer_irq); // Register the handler with the irq handler
    pic_clear_mask(0);
}

void pit_sleep_ms(uint32_t ms)
{
    uint64_t target = pit_ticks + (ms * pit_frequency / 1000);

    while (pit_ticks < target)
        asm volatile ("hlt");
}
