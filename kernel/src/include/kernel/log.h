/**
 * @file log.h
 * @brief Logging utilities for the kernel
 *
 * @author Matheus Boscariol
 * @since 02/11/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */
#ifndef KERNEL_KERNEL_LOG_H
#define KERNEL_KERNEL_LOG_H

#include <kernel/kprintf.h>
#include <lib/kstring.h>

/// The logging levels for the log utility
enum log_level {
    LOG_LEVEL_ERROR,
    LOG_LEVEL_WARN,
    LOG_LEVEL_INFO,
    LOG_LEVEL_DEBUG,
};

extern int LOGGING_LEVEL;

#define LOG_INFO(...)  klog(LOG_LEVEL_INFO, __VA_ARGS__)
#define LOG_WARN(...)  klog(LOG_LEVEL_WARN, __VA_ARGS__)
#define LOG_ERROR(...)  klog(LOG_LEVEL_ERROR, __VA_ARGS__)
#define LOG_DEBUG(...)  klog(LOG_LEVEL_DEBUG, __VA_ARGS__)

/**
 * Formats a string to hold a logging level and print it
 * @param level The logging level to print as (info, warn, error, debug)
 * @param ... The format string and its arguments
 */
void klog(int level, ...);

/**
 * Sets the debug mode
 * @param is_on Should the util print debug statements?
 */
void set_debug_on(bool is_on);

/**
 * Gets the current value of LOG_ENABLE_DEBUG
 * @return Is the util printing debug statements
 */
bool get_debug_on(void);

#endif