/**
 * @file parser.h
 * @brief Parses flags and values from strings
 *
 * @author Matheus Boscariol
 * @since 19/11/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */
#ifndef KERNEL_LIB_PARSER_H
#define KERNEL_LIB_PARSER_H
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

/**
 * Checks if a flag is present in a string
 * @param flag The expected flag
 * @param str The string to check
 * @return If the flag was found or not
 */
bool parse_flag(const char *flag, const char *str);

/**
 * Checks if a flag is present in a string and if its set to true or false
 * @param flag The expected flag
 * @param str The string to check
 * @return If the flag was found or not or if the flag is set to true or false
 */
bool parse_bool(const char *flag, const char *str);

/**
 * Gets the int value of a flag
 * @param flag The expected flag
 * @param str The string to check
 * @return 0 if the flag was not found or had an invalid value, or the number that it holds
 */
long parse_int(const char *flag, const char *str);

bool parse_string(const char *flag, const char *str, char *out, size_t out_size);

#endif