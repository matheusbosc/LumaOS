/**
 * @file task.h
 * @brief Thread management
 *
 * @author Matheus Boscariol
 * @since 05/12/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#ifndef KERNEL_KERNEL_TASK_H
#define KERNEL_KERNEL_TASK_H

#include <stdbool.h>
#include <stdint.h>

#define TASK_STACK_SIZE 0x4000 // 16 KiB

/// The type of a thread entry point
typedef void (*thread_entry_t)(void *arg);

/// The possible states of a task
enum task_state { TASK_READY, TASK_RUNNING, TASK_BLOCKED, TASK_DEAD, TASK_WAITING };

struct task {
    /// saved kernel stack pointer; only meaningful while the task is NOT running
    uint64_t rsp;
    /// unique id (0 for the boot task)
    uint64_t id;
    /// The current state of the task
    enum task_state state;
    /// lowest address of the kernel stack (from kmalloc), NULL for the boot task
    void *stack_base;
    /// in bytes
    uint64_t stack_size;
    /// physical address of the top-level page table (the kernel's, for now)
    uint64_t cr3;
    /// next task in the circular run list
    struct task *next;
    /// previous task in the circular run list
    struct task *prev;
    /// link for the list of finished tasks waiting to be freed
    struct task *dead_next;
    /// linked list of tasks waiting for the same mutex / job
    struct task *wait_next;
    /// the mutex the task is waiting on
    struct mutex *mutex;
    /// the semaphore the task is waiting on
    struct semaphore *semaphore;
    /// for debugging output
    char name[16];
    /// Is the task joinable or detached?
    bool joinable;
    /// How many ticks until execution is complete
    uint64_t ticks_left;
    /// When blocked, how many ticks until it is ready again
    uint64_t wake_tick;
    /// How long the task has been running in total
    uint64_t total_runtime_ticks;
    /// The thread that created this thread
    struct task *parent;
};

/// The currently running task
extern struct task *current;

extern struct task *idle;

/**
 * Find a task by its id
 * @param id The id of the task to find
 * @return The task with the given id, or NULL if no such task exists
 */
struct task *find_task(uint64_t id);

/**
 * Create a new thread
 * @param name The name of the task to create
 * @param entry The entry point of the task
 * @param arg The argument to pass to the task
 * @param joinable Whether the task is joinable or detached
 * @return The newly created task
 */
struct task *thread_create(const char *name, thread_entry_t entry, void *arg, bool joinable);

/**
 * Pick the next task to run
 * @param prev The previous task
 * @return The next task to run
 */
struct task *pick_next(struct task *prev);

/**
 * Initializes the task subsystem (creates the initial task)
 */
void task_init();

/**
 * Yields the current task and moves to the next task
 */
void thread_yield();

/**
 * Exits the current task and mark it as done
 */
void thread_exit();

/**
 * Kills a thread. The current thread must be the parent of the thread to kill
 * @param t The thread to kill
 */
void thread_kill(struct task *t);

/**
 * Remove all detached, finished tasks from the task list and free their resources
 */
void reap_dead_tasks();

/**
 * Get the number of running tasks
 * @return The number of running tasks
 */
uint64_t get_running_tasks();

/**
 * Wait for a thread to finish and join it
 * @param thread The thread to wait for and join
 * @return 0 on success, -1 on failure
 */
int thread_join(struct task *thread);

#endif
