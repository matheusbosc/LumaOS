/**
 * @file semaphore.c
 * @brief Locking using a semaphore
 *
 * @author Matheus Boscariol
 * @since 11/12/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#include <stddef.h>
#include <kernel/semaphore.h>

#include "kernel/sched.h"
#include "kernel/task.h"

void sem_wait(struct semaphore *s)
{
    uint64_t flags = spin_lock_irq_save(&s->lock);

    while (s->count == 0)
    {
        if (s->waiters_head == NULL)
        {
            s->waiters_head = current;
            s->waiters_tail = current;
            current->wait_next = NULL;
        } else
        {
            struct task *t = s->waiters_tail;

            if (t == NULL)
            {
                t = s->waiters_head;
                while (t->wait_next != NULL)
                {
                    t = t->wait_next;
                }
            }

            t->wait_next = current;

            s->waiters_tail = current;
            current->wait_next = NULL;
        }

        current->semaphore = s;

        current->wake_tick = UINT64_MAX;
        current->state = TASK_WAITING;
        spin_unlock(&s->lock);
        schedule();
        spin_lock(&s->lock);
    }

    current->semaphore = s;
    current->wait_next = NULL;

    s->count--;
    spin_unlock_irq_restore(&s->lock, flags);
}

void sem_post(struct semaphore *s)
{
    uint64_t flags = spin_lock_irq_save(&s->lock);

    s->count++;

    if (s->waiters_head != NULL)
    {
        s->waiters_head->state = TASK_READY;
        s->waiters_head = s->waiters_head->wait_next;
        s->waiters_head->semaphore = s;
    }

    spin_unlock_irq_restore(&s->lock, flags);
}