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

struct semaphore {
    int64_t count;                    // units available
    struct task *waiters_head;
    struct task *waiters_tail;
    spinlock_t lock;
};

void sem_wait(struct semaphore *s);
void sem_post(struct semaphore *s);

#endif