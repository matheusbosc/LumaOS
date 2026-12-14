/**
 * @file mutex.h
 * @brief Locking using mutual exclusion
 *
 * @author Matheus Boscariol
 * @since 11/12/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#ifndef KERNEL_KERNEL_MUTEX_H
#define KERNEL_KERNEL_MUTEX_H

#include "spinlock.h"

/// The mutex structure
struct mutex {
    /// The owner (who locked) of the mutex (null when unlocked)
    struct task *owner;
    /// FIFO list of tasks waiting for the mutex
    struct task *waiters_head;
    /// the last task added to the waiting list
    struct task *waiters_tail;
    /// A spinlock to protect the fields above
    spinlock_t lock;
};

/**
 * Lock a mutex
 * @param m The mutex to lock
 */
void mutex_lock(struct mutex *m);

/**
 * Unlock a mutex
 * @param m The mutex to unlock
 * @return 0 on success, -1 on failure
 */
int mutex_unlock(struct mutex *m);

#endif