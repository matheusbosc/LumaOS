/**
 * @file log.c
 * @brief Logging utilities for the kernel
 *
 * @author Matheus Boscariol
 * @since 02/11/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */
#include <kernel/kprintf.h>
#include <lib/kstring.h>
#include <kernel/log.h>

/// Should the logging util print Debug statements
static bool LOG_ENABLE_DEBUG = false;
int LOGGING_LEVEL = LOG_LEVEL_INFO;

void klog(int level, ...) {

    // If it is a debug level, then dont print it
    if (!get_debug_on() && level == LOG_LEVEL_DEBUG) return;

    if (level > LOGGING_LEVEL && level != LOG_LEVEL_DEBUG) return;

    // Hold the level turned into a string
    const char* level_str;

    // Assign the string to a level
    switch (level) {
        case LOG_LEVEL_INFO:
            level_str = "\033[2m[INFO]\033[0m";
            break;
        case LOG_LEVEL_WARN:
            level_str = "\033[93m[WARN]\033[0m";
            break;
        case LOG_LEVEL_ERROR:
            level_str = "\033[91m[ERROR]\033[0m";
            break;
        case LOG_LEVEL_DEBUG:
            level_str = "\033[90m[DEBUG]\033[0m";
            break;
        default:
            level_str = "\033[2m[INFO]\033[0m";
    }

    va_list ap;
    va_start(ap, level);

    // Get the original format string
    const char *fmt = va_arg(ap, const char*);

    // New string to hold format string + level identifier
    char txt[strlen(level_str) + strlen(fmt) + 3];
    txt[0] = '\0';

    // Join the strings
    strcat(txt, level_str);
    strcat(txt, "  ");
    strcat(txt, fmt);

    // Print the result
    kvprintf(txt, ap);

    va_end(ap);
}

void set_debug_on(bool is_on) {
    LOG_ENABLE_DEBUG = is_on;
}

bool get_debug_on(void) {
    return LOG_ENABLE_DEBUG || LOGGING_LEVEL >= LOG_LEVEL_DEBUG;
}