/**
 * @file serial.h
 * @brief Serial utilities and configuration
 *
 * @author Matheus Boscariol
 * @since 30/10/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */
#ifndef KERNEL_DRIVERS_SERIAL_H
#define KERNEL_DRIVERS_SERIAL_H

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <arch/x86_64/io.h>

#define SERIAL_BAUD_DIVISOR  1

/**
 * Returns the status of the serial output (enabled or disabled)
 * @return The serial output status
 */
bool get_serial_status(void);

/**
 * Initializes the serial port & output
 * @return 0 = self test passed
 * @return 1 = self test failed
 */
int serial_init(void);

/**
 * Prints a string to the serial port
 * @param str String to print
 * @deprecated Use kprintf()
 */
void serial_puts(char *str);

/**
 * Prints a character to serial port
 * @param c Character to print
 */
void serial_putc(char c);

/**
 * Prints a number to the serial port
 * @param value Number to print
 * @deprecated Use kprintf()
 */
void serial_print_int(uint64_t value);

/**
 * Print a hex number to serial output
 * @param address Number to print as hex
 * @param digit_count Digits to print
 * @deprecated Use kprintf()
 */
void serial_print_hex(uint64_t address, uint64_t byte_count);

#endif