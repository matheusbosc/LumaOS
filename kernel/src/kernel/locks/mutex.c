/**
 * @file mutex.c
 * @brief Locking using mutual exclusion
 *
 * @author Matheus Boscariol
 * @since 11/12/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#include <stddef.h>
#include <kernel/mutex.h>

#include "kernel/log.h"
#include "kernel/sched.h"
#include "kernel/task.h"

void mutex_lock(struct mutex *m)
{
    uint64_t flags = spin_lock_irq_save(&m->lock);
    while (m->owner != NULL)
    {
        if (m->waiters_head == NULL)
        {
            m->waiters_head = current;
            m->waiters_tail = current;
            current->wait_next = NULL;
        } else
        {
            struct task *t = m->waiters_tail;

            if (t == NULL)
            {
                t = m->waiters_head;
                while (t->wait_next != NULL)
                {
                    t = t->wait_next;
                }
            }

            t->wait_next = current;

            m->waiters_tail = current;
            current->wait_next = NULL;
        }

        current->mutex = m;

        current->wake_tick = UINT64_MAX;
        current->state = TASK_WAITING;
        spin_unlock(&m->lock);
        schedule();
        spin_lock(&m->lock);
    }

    current->mutex = m;
    current->wait_next = NULL;

    m->owner = current;
    spin_unlock_irq_restore(&m->lock,flags);
}

int mutex_unlock(struct mutex *m)
{
    uint64_t flags = spin_lock_irq_save(&m->lock);

    if (m->owner != current)
    {
        // ERROR: MUTEX NOT OWNED BY CURRENT THREAD
        LOG_ERROR("Thread attempted to unlock mutex it does not own!");
        spin_unlock_irq_restore(&m->lock, flags);
        return -1;
    }

    m->owner->mutex = NULL;
    m->owner = NULL;

    if (m->waiters_head != NULL)
    {
        m->waiters_head->state = TASK_READY;
        m->waiters_head = m->waiters_head->wait_next;
        m->waiters_head->mutex = m;
    }

    m->waiters_head = NULL;
    m->waiters_tail = NULL;

    spin_unlock_irq_restore(&m->lock, flags);
    return 0;
}
