/**
 * @file vars.c
 * @brief Kernel wide variables
 *
 * @author Matheus Boscariol
 * @since 02/11/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */
#include <stdbool.h>
#include <stdint.h>
#include <kernel/vars.h>

static uint64_t hddm_offset = 0;

bool using_apic = true;

void set_hddm_offset(const uint64_t value) {
    hddm_offset = value;
}

uint64_t get_hddm_offset(void) {
    return hddm_offset;
}