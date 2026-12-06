/**
 * @file apic.h
 * @brief Initializes and holds the APIC for the kernel, and handles the LAPIC timer
 *
 * @author Matheus Boscariol
 * @since 03/12/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#ifndef KERNEL_ARCH_X86_64_APIC_H
#define KERNEL_ARCH_X86_64_APIC_H

#include <stdint.h>
#include <arch/x86_64/idt.h>

#include "kernel/kprintf.h"

#define IA32_APIC_BASE_MSR   0x1B
#define APIC_BASE_BSP        (1ULL << 8)      // set on the bootstrap processor (the core you are running on)
#define APIC_BASE_X2APIC     (1ULL << 10)     // set if the core is in x2APIC mode (registers are MSRs, not memory)
#define APIC_BASE_ENABLE     (1ULL << 11)     // global enable
#define APIC_BASE_ADDR_MASK  0x000FFFFFFFFFF000ULL   // bits 12..51: the physical base address

#define LAPIC_ID          0x020      // which core this is (bits 24..31)
#define LAPIC_VERSION     0x030      // version in bits 0..7; highest LVT entry in bits 16..23
#define LAPIC_TPR         0x080      // task priority
#define LAPIC_EOI         0x0B0      // write 0 to signal end of interrupt
#define LAPIC_SVR         0x0F0      // spurious interrupt vector register (and the software-enable bit)
#define LAPIC_LVT_TIMER   0x320      // local vector table entry for the timer
#define LAPIC_TIMER_INIT  0x380      // initial count
#define LAPIC_TIMER_CUR   0x390      // current count (read only)
#define LAPIC_TIMER_DIV   0x3E0      // divide configuration
#define LAPIC_LVT_MASKED      (1U << 16)
#define LAPIC_TIMER_PERIODIC  (1U << 17)     // bits 17..18: 00 one-shot, 01 periodic

#define LAPIC_LVT_LINT0     0x350
#define LAPIC_LVT_LINT1     0x360
#define LAPIC_DELIVERY_EXTINT   (7U << 8)

#define LAPIC_SVR_ENABLE  (1U << 8)    // bit 8: software enable; bits 0..7 hold the spurious vector
#define LAPIC_LVT_MASKED      (1U << 16)
#define LAPIC_TIMER_PERIODIC  (1U << 17)     // bits 17..18: 00 one-shot, 01 periodic

#define IOAPIC_DEFAULT_BASE 0xFEC00000ULL
#define IOAPIC_REGSEL       0x00     // write the index of the register you want here...
#define IOAPIC_WIN          0x10     // ...then read or write its value here
#define IOAPIC_REG_VER      0x01     // bits 16..23: highest redirection entry index
#define IOAPIC_REG_REDTBL   0x10     // entry n: low half at 0x10 + 2n, high half at 0x11 + 2n

typedef void (*handler_fn)(struct interrupt_frame *frame);

extern volatile uint64_t timer_ticks;
extern uint64_t timer_freq;

/**
 * Initializes the APIC and LAPIC Timer
 * @param timer_hz The frequency to run the timer at.
 * @return 0 on success, -1 on failure
 */
int init_apic(uint64_t timer_hz);

/**
 * Writes a value to a register in the local APIC
 * @param offset The offset of the register to write to
 * @param value The value to write
 */
void lapic_write(uint32_t offset, uint32_t value);

/**
 * Reads a value from a register in the local APIC
 * @param offset The offset of the register to read from
 * @return The value read from the register
 */
uint32_t lapic_read(uint32_t offset);

/**
 * Sends an End of Interrupt (EOI) signal to the local APIC
 * @param vector The interrupt vector to send the EOI for
 */
void lapic_send_eoi(uint8_t vector);

/**
 * Handles an APIC interrupt
 * @param frame The interrupt frame
 */
void apic_handler(struct interrupt_frame *frame);

/**
 * Registers an interrupt handler for a specific APIC interrupt vector
 * @param vector The interrupt vector to register the handler for
 * @param fn The interrupt handler function
 */
void apic_register(uint8_t vector, handler_fn fn);

/**
 * Starts the LAPIC timer
 * @param hz The frequency to run the timer at
 * @param vector The interrupt vector to use for the timer
 */
void lapic_timer_start(uint32_t hz, uint8_t vector);

/**
 * Calibrates the LAPIC timer and returns the frequency
 * @return The frequency of the LAPIC timer
 */
uint64_t calibrate_lapic_timer();

/**
 * Allow PIC passthrough
 */
inline void lapic_enable_pic_passthrough(void)
{
    uint32_t v = lapic_read(LAPIC_LVT_LINT0);
    kprintf("LVT_LINT0: 0b%b\r\n", v);
    lapic_write(LAPIC_LVT_LINT0, LAPIC_DELIVERY_EXTINT);
}

/**
 * Sleep for a specified number of milliseconds
 * @param ms The number of milliseconds to sleep
 */
void ksleep(uint32_t ms);

#endif