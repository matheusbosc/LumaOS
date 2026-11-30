/**
 * @file kstring.h
 * @brief Utilities for memory and string operations
 *
 * @author Matheus Boscariol
 * @since 30/10/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#ifndef KERNEL_LIB_STRING_H
#define KERNEL_LIB_STRING_H

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

/**
 * Copies memory from one address to the other without overlapping
 * @param dest Destination pointer
 * @param src Source pointer
 * @param n Amount of bytes to copy
 * @return the address of the destination
 */
void* memcpy(void* dest, const void* src, size_t n);

/**
 * Copies memory from one address to the other with possible overlap
 * @param dest Destination pointer
 * @param src Source pointer
 * @param n Amount of bytes to copy
 * @return the address of the destination
 */
void* memmove(void* dest, const void* src, size_t n);

/**
 * Fills n bytes of the destination with c
 * @param dest Destination pointer
 * @param c The value to be copied
 * @param n Number of bytes to copy it to
 * @return The address of the destination
 */
void* memset(void* dest, int c, size_t n);

/**
 * Compares 2 the value of 2 memory addresses
 * @param a The first value to compare
 * @param b The second value to compare
 * @param n The amount of bytes to compare
 * @return -1 if a < b
 * @return 0 if a = b
 * @return 1 if a > b
 */
int memcmp(const void* a, const void* b, size_t n);

/**
 * Compares 2 strings
 * @param s1 First string
 * @param s2 Second String
 * @return 0 if s1 = s2
 * @return -1 if s1 < s2
 * @return 1 if s1 > s2
 */
int strcmp(const char *s1, const char *s2);

/**
 * Compares 2 strings up to n characters
 * @param s1 First string
 * @param s2 Second String
 * @param n The amount of characters to compare
 * @return 0 if s1 = s2
 * @return -1 if s1 < s2
 * @return 1 if s1 > s2
 */
int strncmp(const char *s1, const char *s2, size_t n);

/**
 * Calculates the length of a string
 * @param str The string
 * @return The length of the string (excluding \0)
 */
size_t strlen(const char *str);

/**
 * Concatenates (joins) 2 strings
 * @param str1 The first (destination) string
 * @param str2 The second string
 * @return The address of the first (destination) string
 */
char* strcat(char *str1, const char *str2);

/**
 * Converts an integer to a string
 * @param value The value to turn into a string
 * @param buff The buffer to hold the string
 * @return The address of the buffer
 */
char* int_to_str(uint64_t value, char *buff);

/**
 * Converts an integer value into a hex string
 * @param value The value to convert into hex
 * @param buff Buffer to hold the new string
 * @param char_limit Max characters in the string
 * @todo rewrite this function
 */
void int_to_hex_str(unsigned long long value, char *buff, uint8_t char_limit);

#endif