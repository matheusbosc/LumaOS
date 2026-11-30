/**
 * @file kprintf.h
 * @brief Tools for printing to the console and serial output
 *
 * @author Matheus Boscariol
 * @since 30/10/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */
#ifndef KERNEL_KERNEL_KPRINTF_H
#define KERNEL_KERNEL_KPRINTF_H

#include <drivers/console.h>
#include <drivers/serial.h>
#include <arch/x86_64/io.h>
#include <lib/kstring.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdbool.h>

/**
 * Wrapper for a standard print
 * @param fmt The string with format characters
 * @param ... The arguments for the format string
 */
void kprintf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

/**
 * Handles printing a formatted string
 * @param fmt The string with format characters
 * @param ap The list of extra arguments
 */
void kvprintf(const char *fmt, va_list ap);

/**
 * Sends characters to print in the console and serial
 * @param c The character to print
 */
void kputc(char c);

/**
 * Prints unsigned integers of any base lower than base 36.
 * @param value The int to print
 * @param base The base to print in (base 10 (0-9), base 16 (0-9 + a-f), base 2 (0 & 1), etc..)
 * @param uppercase Should it use the uppercase letters for base 11+
 * @param _length The minimum length for digits (123 with _length=5 will print as "00123")
 */
void print_unsigned(unsigned long long value, uint8_t base, bool uppercase, uint8_t _length);

/**
 * Prepares a signed number to be printed through the unsigned print
 * @param value The integer to print
 * @param len The minimum length for the printed integer (see print_unsigned())
 */
void print_signed(long long value, uint8_t len);

#endif