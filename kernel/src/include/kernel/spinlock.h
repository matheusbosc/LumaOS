/**
 * @file spinlock.h
 * @brief Locking using a spinlock
 *
 * @author Matheus Boscariol
 * @since 11/12/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#ifndef KERNEL_KERNEL_SPINLOCK_H
#define KERNEL_KERNEL_SPINLOCK_H

#include <stdint.h>

#define SPINLOCK_LIMIT 10000000

/// A spinlock
typedef struct {
    volatile uint32_t locked;      // 0 = free, 1 = held
} spinlock_t;

/**
 * Acquire a spinlock
 * @param l The spinlock to acquire
 */
void spin_lock(spinlock_t *l);

/**
 * Release a spinlock
 * @param l The spinlock to release
 */
void spin_unlock(spinlock_t *l);

/**
 * Save the irq flags and acquire a spinlock
 * @param l The spinlock to acquire
 * @return The flags that were saved
 */
uint64_t spin_lock_irq_save(spinlock_t *l);

/**
 * Restore the irq flags and release a spinlock
 * @param l The spinlock to release
 * @param flags The flags to restore
 */
void spin_unlock_irq_restore(spinlock_t *l, uint64_t flags);

#endif