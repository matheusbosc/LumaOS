/**
 * @file tests.h
 * @brief Tools for testing different parts of the kernel
 *
 * @author Matheus Boscariol
 * @since 31/10/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */
#ifndef KERNEL_KERNEL_TESTS_H
#define KERNEL_KERNEL_TESTS_H

#include <lib/kstring.h>
#include <arch/x86_64/gdt.h>
#include <kernel/kprintf.h>
#include <kernel/tools.h>
#include <limits.h>

// STRING.H TESTS

/**
 * Tests the memcpy utility
 * @param dest The destination data pointer
 * @param b The source data pointer
 * @return If memcpy copied the correct value and at the right address
 */
bool test_memcpy(uint64_t dest, uint64_t b);

/**
 * Tests the memmove utility
 * @param dest The destination data pointer
 * @param b The source data pointer
 * @return If memmove copied the correct value and at the right address
 */
bool test_memmove(uint64_t dest, uint64_t b);

/**
 * Tests the memset utility
 * @param dest The destination data pointer
 * @param value The source data pointer
 * @return If memset set all the bytes to the correct value
 */
bool test_memset(uint64_t dest, int value);

/**
 * Tests the memcmp utility
 * @param dest The pointer to the first piece of data to compare
 * @param b The pointer to the second piece of data to compare
 * @param expected_value The value expected to result
 * @return If the result of memcmp matched the expected value
 */
bool test_memcmp(uint64_t dest, uint64_t b, int expected_value);

/**
 * Tests the strlen utility
 * @param str The string to check the length of
 * @param expected_value The expected string length
 * @return Did the length match the expected length
 */
bool test_strlen(const char* str, uint8_t expected_value);

/**
 * Tests the access byte utility for the gdt
 * @return Does the requested access byte match the expected one
 */
bool test_access_byte(void);

/**
 * Tests the flag byte utility for the gdt
 * @return Does the requested flag byte match the expected one
 */
bool test_flag_byte(void);

// KPRINTF.H TESTS

/**
 * Prints test data and the expected values for visual verification of kprintf
 */
void test_kprintf_values(void);

// FAULT HANDLER TESTS

/**
 * Causes a Division error for handler testing
 */
void test_de_fault(void);

/**
 * Causes a Page fault (read) for handler testing
 */
void test_pf_read_fault(void);

/**
 * Causes a Page fault (write) for handler testing
 */
void test_pf_write_fault(void);

/**
 * Triggers a Breakpoint for handler testing
 */
void test_bp_fault(void);

#endif