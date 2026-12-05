/**
 * @file vars.h
 * @brief Kernel wide variables
 *
 * @author Matheus Boscariol
 * @since 02/11/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */
#ifndef KERNEL_KERNEL_VARS_H
#define KERNEL_KERNEL_VARS_H

#include <stdint.h>
#include <stdbool.h>

/// Is the APIC being used, or should the legacy PIC be used
extern bool using_apic;

/**
 * Sets the offset for the HDDM
 * @param value The offset to set
 */
void set_hddm_offset(uint64_t value);

/**
 * Gets the offset for the HDDM
 * @return The offset
 */
uint64_t get_hddm_offset(void);

#endif