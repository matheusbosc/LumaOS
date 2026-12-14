/**
 * @file semaphore.h
 * @brief Locking using a semaphore
 *
 * @author Matheus Boscariol
 * @since 11/12/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#ifndef KERNEL_KERNEL_SEMAPHORE_H
#define KERNEL_KERNEL_SEMAPHORE_H

#include <stdint.h>
#include "spinlock.h"

/// The semaphore structure
struct semaphore {
    /// Units available
    int64_t count;
    /// The head of the wait list
    struct task *waiters_head;
    /// The tail of the wait list
    struct task *waiters_tail;
    /// A lock to protect the wait list
    spinlock_t lock;
};

/**
 * Wait on a semaphore
 * @param s The semaphore to wait on
 */
void sem_wait(struct semaphore *s);

/**
 * Post to a semaphore
 * @param s The semaphore to post to
 */
void sem_post(struct semaphore *s);

#endif