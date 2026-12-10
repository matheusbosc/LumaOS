/**
 * @file sched.h
 * @brief Task scheduling and locking
 *
 * @author Matheus Boscariol
 * @since 07/12/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#ifndef KERNEL_KERNEL_SCHED_H
#define KERNEL_KERNEL_SCHED_H

#include <stdbool.h>
#include <stdint.h>

#define TIME_SLICE_TICKS 5

extern bool needs_resched;

/**
 * Runs the next task in the schedule
 */
void schedule(void);

/**
 * Wake up all sleeping threads if possible
 */
void wake_sleepers(void);

/**
 * Sleep the thread for a certain time
 * @param ms the time to sleep for in milliseconds
 */
void thread_sleep(uint64_t ms);

#endif
