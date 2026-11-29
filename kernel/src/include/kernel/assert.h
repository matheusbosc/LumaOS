/**
 * @file assert.h
 * @brief Runtime assertion
 *
 * @author Matheus Boscariol
 * @since 02/11/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */
#ifndef KERNEL_KERNEL_ASSERT_H
#define KERNEL_KERNEL_ASSERT_H

#include <kernel/panic.h>

#define ASSERT(cond) \
    do { if (!(cond)) PANIC("Assertion failed: %s", #cond); } while (0)

#endif