/**
 * @file pit.h
 * @brief Handles timer interrupts from the PIT (Programmable Interrupt Timer)
 *
 * @author Matheus Boscariol
 * @since 24/11/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#ifndef KERNEL_ARCH_X86_64_PIT_H
#define KERNEL_ARCH_X86_64_PIT_H

#include <arch/x86_64/idt.h>

extern volatile uint64_t pit_ticks;
extern volatile uint16_t pit_frequency;

/**
 * Initialize the PIT timer
 * @param frequency The frequency of the timer in Hz
 */
void pit_init(uint16_t frequency);

/**
 * Sleep for a certain time using the PIT
 * @param ms Amount of milliseconds to sleep
 */
void pit_sleep_ms(uint32_t ms);

#endif
