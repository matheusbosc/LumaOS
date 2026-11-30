/**
 * @file io.h
 * @brief Provides utilities for IO operations with the hardware
 *
 * @author Matheus Boscariol
 * @since 15/11/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#ifndef KERNEL_ARCH_X86_64_IO_H
#define KERNEL_ARCH_X86_64_IO_H

#define COM1 0x3F8

#include <stdint.h>

/**
 * Outputs a byte to the specified port
 * @param port The port to output to
 * @param value The value to output
 */
inline void outb(uint16_t port, uint8_t value) {
    asm volatile ("out %1, %0" : : "d"(port), "a"(value) : "memory");  // Output data to the serial port
}

/**
 * Inputs a byte from the specified port
 * @param port The port to input from
 * @return The value input
 */
inline uint8_t inb(uint16_t port) {
    uint8_t value;
    asm volatile ("in %1, %0" : "=a"(value) : "d"(port) : "memory");
    return value;
}


/**
 * Outputs 2 bytes to the specified port
 * @param port The port to output to
 * @param value The value to output
 */
inline void outw(uint32_t port, uint16_t value) {
    asm volatile ("out %1, %0" : : "d"(port), "a"(value) : "memory");  // Output data to the serial port
}

/**
 * Inputs 2 bytes from the specified port
 * @param port The port to input from
 * @return The value input
 */
inline uint16_t inw(uint32_t port) {
    uint16_t value;
    asm volatile ("in %1, %0" : "=a"(value) : "d"(port) : "memory");
    return value;
}



/**
 * Outputs 4 bytes to the specified port
 * @param port The port to output to
 * @param value The value to output
 */
inline void outl(uint32_t port, uint32_t value) {
    asm volatile ("out %1, %0" : : "d"(port), "a"(value) : "memory");  // Output data to the serial port
}

/**
 * Inputs 4 bytes from the specified port
 * @param port The port to input from
 * @return The value input
 */
inline uint32_t inl(uint32_t port) {
    uint32_t value;
    asm volatile ("in %1, %0" : "=a"(value) : "d"(port) : "memory");
    return value;
}

/**
 * Write 0 to unused port 0x80 to perform a short pause
 */
inline void io_wait(void)
{
    outb(0x80, 0x00);
}

static inline uint64_t rdmsr(uint32_t msr)
{
    uint32_t lo, hi;
    __asm__ volatile("rdmsr" : "=a"(lo), "=d"(hi) : "c"(msr));
    return ((uint64_t)hi << 32) | lo;
}

static inline void wrmsr(uint32_t msr, uint64_t value)
{
    uint32_t lo = (uint32_t)value;
    uint32_t hi = (uint32_t)(value >> 32);
    __asm__ volatile("wrmsr" :: "c"(msr), "a"(lo), "d"(hi) : "memory");
}

#endif