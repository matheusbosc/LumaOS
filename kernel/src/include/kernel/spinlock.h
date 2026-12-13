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

#define SPINLOCK_LIMIT 10000

typedef struct {
    volatile uint32_t locked;      // 0 = free, 1 = held
} spinlock_t;

void spin_lock(spinlock_t *l);
void spin_unlock(spinlock_t *l);

uint64_t spin_lock_irq_save(spinlock_t *l);
void spin_unlock_irq_restore(spinlock_t *l, uint64_t flags);

#endif