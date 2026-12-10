/**
 * @file apic.c
 * @brief Initializes and holds the APIC for the kernel, and handles the LAPIC timer
 *
 * @author Matheus Boscariol
 * @since 03/12/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#include <stdbool.h>
#include <arch/x86_64/apic.h>
#include <arch/x86_64/io.h>
#include <arch/x86_64/cpuid.h>
#include <arch/x86_64/pit.h>
#include <mm/mmio.h>
#include <kernel/sched.h>
#include <kernel/task.h>
#include <kernel/vars.h>

#include "kernel/log.h"

static volatile uint32_t *lapic_virt;

static handler_fn apic_vector_handlers[223];

uint64_t timer_freq = 0;
volatile uint64_t timer_ticks = 0;
uint64_t timer_hz = 0;

/**
 * Handles the timer
 * @param frame The frame that caused the exception
 */
static void timer_irq(struct interrupt_frame *frame)
{
    //kprintf("%lu  %lu\n", timer_ticks, timer_freq);
    (void)frame;
    timer_ticks++;
    current->total_runtime_ticks++;
    wake_sleepers();
    current->ticks_left--;
    if (current->ticks_left == 0 || (current == idle && pick_next(current) != idle))
        needs_resched = true;
}

/**
 * Enables the APIC
 */
static void enable_apic() {
    uint64_t apic_base_msr = rdmsr(IA32_APIC_BASE_MSR);
    apic_base_msr |= APIC_BASE_ENABLE; // enable the APIC
    wrmsr(IA32_APIC_BASE_MSR, apic_base_msr);
}

/**
 * Disables the APIC
 */
static void disable_apic() {
    // Disable APIC
    uint64_t apic_base = rdmsr(IA32_APIC_BASE_MSR);

    if (apic_base & APIC_BASE_X2APIC) {
        apic_base &= ~APIC_BASE_X2APIC; // disable x2APIC mode
        wrmsr(IA32_APIC_BASE_MSR, apic_base);
    }

    apic_base &= ~APIC_BASE_ENABLE;
    wrmsr(IA32_APIC_BASE_MSR, apic_base);
}

int init_apic(uint64_t _timer_hz)
{
    asm volatile("cli"); // disable interrupts while we set up the APIC
    uint32_t eax, ebx, ecx, edx;
    cpuid(1, 0, &eax, &ebx, &ecx, &edx); // check if APIC is supported
    if (!(edx & (1 << 9))) {
        using_apic = false;
        asm volatile("sti"); // re_enable interrupts before returning
        return -1; // APIC not supported
    }

    uint64_t apic_base_msr = rdmsr(IA32_APIC_BASE_MSR);

    if (!(apic_base_msr & APIC_BASE_ENABLE)) {
        enable_apic(); // enable the APIC
    }

    if (apic_base_msr & APIC_BASE_X2APIC) {
        disable_apic();
        using_apic = false;
        asm volatile("sti"); // re_enable interrupts before returning
        return -1; // x2APIC mode is not supported in this kernel
    }

    uint64_t apic_phys_base = apic_base_msr & APIC_BASE_ADDR_MASK;

    lapic_virt = (uint32_t *)mmio_map(apic_phys_base, 4096);
    if (lapic_virt == (uint32_t *)UINT64_MAX)
    {
        disable_apic();
        using_apic = false;
        asm volatile("sti"); // re_enable interrupts before returning
        return -1; // Mapping failed
    }

    lapic_write(LAPIC_TPR, 0);
    lapic_write(LAPIC_SVR, LAPIC_SVR_ENABLE | 0xFF);

    LOG_DEBUG("LAPIC ID %x", lapic_read(LAPIC_ID));
    LOG_DEBUG("LAPIC Version %x", lapic_read(LAPIC_VERSION));

    // Initialize the timer using the PIT to calibrate it

    timer_hz = _timer_hz;

    timer_freq = calibrate_lapic_timer(); // calibrate the LAPIC timer
    lapic_timer_start(timer_hz, 0x30); // start the LAPIC timer at the calibrated frequency, using vector 0x30 (which is ignored)

    lapic_enable_pic_passthrough();

    LOG_DEBUG("LAPIC Initialized");

    return 0;
}

void lapic_write(uint32_t offset, uint32_t value)
{
    lapic_virt[offset/4] = value;
}

uint32_t lapic_read(uint32_t offset)
{
    return lapic_virt[offset / 4];
}

void lapic_send_eoi(uint8_t vector)
{
    if (vector == 0xFF) return;

    lapic_write(LAPIC_EOI, 0); // Send EOI
}

void apic_handler(struct interrupt_frame *frame)
{
    if (apic_vector_handlers[frame->vector - 32] != NULL)
        apic_vector_handlers[frame->vector - 32](frame);
    lapic_send_eoi(frame->vector);

    if (needs_resched)
    {
        needs_resched = false;
        schedule();
    }
}

void apic_register(uint8_t vector, handler_fn fn)
{
    if (vector < 32)
        return;
    apic_vector_handlers[vector - 32] = fn;
}

uint64_t calibrate_lapic_timer(void)
{
    const uint32_t pit_hz = 1193182;
    const uint16_t count = 11932; // approximately 10 ms
    uint8_t port61 = inb(0x61);

    // Gate channel 2 off and disable the speaker.
    outb(0x61, port61 & ~0x03);
    outb(0x43, 0xB0); // channel 2, low/high byte, mode 0, binary
    outb(0x42, count & 0xFF);
    outb(0x42, count >> 8);

    lapic_write(LAPIC_TIMER_DIV, 0x3); // divide by 16
    lapic_write(LAPIC_LVT_TIMER, LAPIC_LVT_MASKED | 0x30);
    lapic_write(LAPIC_TIMER_INIT, 0xFFFFFFFF);

    // Start the PIT countdown; bit 5 goes high when it expires.
    outb(0x61, (port61 & ~0x03) | 0x01);
    uint32_t spins = 10000000;
    while (!(inb(0x61) & 0x20) && --spins)
        asm volatile("pause");

    uint32_t cur = lapic_read(LAPIC_TIMER_CUR);
    lapic_write(LAPIC_TIMER_INIT, 0); // stop the calibration timer
    outb(0x61, (inb(0x61) & ~0x03) | (port61 & 0x03));

    if (!spins)
        return 0; // PIT did not complete; timeout is iteration-based

    uint32_t elapsed = 0xFFFFFFFF - cur;
    return (uint64_t)elapsed * pit_hz / count;
}

void lapic_timer_start(uint32_t hz, uint8_t vector)
{
    if (timer_freq == 0) return; // timer not calibrated yet

    uint32_t initial = timer_freq / hz;
    apic_register(vector, timer_irq);
    lapic_write(LAPIC_TIMER_DIV, 0x3); // divide by 16
    lapic_write(LAPIC_LVT_TIMER, LAPIC_TIMER_PERIODIC | vector); // unmasked, periodic
    lapic_write(LAPIC_TIMER_INIT, initial);
    timer_ticks = pit_ticks;
}

void ksleep(uint32_t ms)
{
    thread_sleep(ms);
}