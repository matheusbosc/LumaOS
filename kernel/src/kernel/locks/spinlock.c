/**
 * @file spinlock.c
 * @brief Locking using a spinlock
 *
 * @author Matheus Boscariol
 * @since 11/12/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#include <kernel/spinlock.h>

#include "arch/x86_64/irq.h"
#include "kernel/panic.h"

void spin_lock(spinlock_t *l)
{
    uint64_t i = 0;
    while (__atomic_exchange_n(&l->locked, 1, __ATOMIC_ACQUIRE) == 1)
    {
        asm volatile("pause");

        i++;

        if (i > SPINLOCK_LIMIT)
        {
            PANIC("Spinlock timed out!");
        }
    }
}

void spin_unlock(spinlock_t *l)
{
    __atomic_store_n(&l->locked, 0, __ATOMIC_RELEASE);
}

uint64_t spin_lock_irq_save(spinlock_t *l)
{
    uint64_t flags = irq_save();
    spin_lock(l);
    return flags;
}

void spin_unlock_irq_restore(spinlock_t *l, uint64_t flags)
{
    spin_unlock(l);
    irq_restore(flags);
}