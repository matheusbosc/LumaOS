/**
 * @file sched.h
 * @brief Task scheduling and locking
 *
 * @author Matheus Boscariol
 * @since 07/12/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#include <kernel/sched.h>
#include <kernel/task.h>
#include <arch/x86_64/apic.h>
#include <arch/x86_64/irq.h>
#include <stdint.h>

bool needs_resched = false;

extern void switch_context(uint64_t *old_rsp, uint64_t new_rsp);

void schedule(void) {
    struct task *prev = current;

    if (prev->state == TASK_RUNNING)
        prev->state = TASK_READY;

    struct task *next = pick_next(prev);
    next->ticks_left = TIME_SLICE_TICKS;
    next->state = TASK_RUNNING;
    current = next;
    if (next != prev) {
        switch_context(&prev->rsp, next->rsp);
    }
}

void wake_sleepers(void) {
    struct task *cur = current->next;

    if (cur == idle)
        cur = cur->next;


    while (cur != current && cur != NULL) {
        if (cur->state == TASK_BLOCKED && timer_ticks >= cur->wake_tick) {
            cur->state = TASK_READY;
        }
        cur = cur->next;
    }
}

void thread_sleep(uint64_t ms) {
    uint64_t ticks = (ms * timer_hz + 999) / 1000;
    uint64_t flags = irq_save();
    current->wake_tick = timer_ticks + ticks;
    current->state = TASK_BLOCKED;
    schedule();
    irq_restore(flags);
}