/**
 * @file panic.h
 * @brief Handler for kernel panics
 *
 * @author Matheus Boscariol
 * @since 02/11/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */
#ifndef KERNEL_KERNEL_PANIC_H
#define KERNEL_KERNEL_PANIC_H

#include <kernel/vars.h>
#include <lib/kstring.h>
#include <kernel/kprintf.h>

/// Calls panic and automatically fills in the parameters
#define PANIC(...) panic_at(__FILE__, __LINE__, __func__, __VA_ARGS__)

/**
 * Prints information about a kernel panic.
 * @param file The file name that caused the panic (FILLED IN AUTOMATICALLY)
 * @param line_int The line number in the file that caused the panic (FILLED IN AUTOMATICALLY)
 * @param func The function name that caused the panic (FILLED IN AUTOMATICALLY)
 * @param ... The extra parameters passed in by the panic (description as a format string, as well as the arguments for that)
 */
__attribute__((noreturn)) void panic_at(const char *file, int line_int, const char *func, ...);

#endif