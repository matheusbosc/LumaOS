/**
 * @file hexdump.h
 * @brief Hexdump utility for displaying memory contents in hexadecimal.
 *
 * Based on the original implementation by ccbrown:
 * https://gist.github.com/ccbrown/9722406
 *
 * Modified by Matheus Boscariol.
 *
 * @author ccbrown (original implementation)
 * @author Matheus Boscariol (modifications)
 * @date 23/03/2014
 * @copyright See original source for licensing information.
 */
#ifndef KERNEL_KERNEL_HEXDUMP_H
#define KERNEL_KERNEL_HEXDUMP_H

#include <stddef.h>
#include <kernel/kprintf.h>

/**
 * Prints each byte as a hex number from a buffer of bytes.
 * @param data Pointer to the data (string, file, etc.)
 * @param size Amount of bytes being parsed
 */
void hexdump(const void* data, size_t size);

#endif