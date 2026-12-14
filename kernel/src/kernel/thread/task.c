/**
 * @file task.c
 * @brief Thread management
 *
 * @author Matheus Boscariol
 * @since 05/12/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#include <kernel/task.h>
#include <kernel/sched.h>

#include "arch/x86_64/irq.h"
#include "kernel/log.h"
#include "kernel/mutex.h"
#include "kernel/semaphore.h"
#include "lib/kstring.h"
#include "mm/heap.h"

/// The currently active task
struct task* current;

/// Idle task
struct task* idle;

/// The first task in the linked list
struct task* head;

/// The last task in the linked list
struct task* tail;

/// First dead task in the linked list
struct task* dead;

/// Total number of tasks
static uint64_t total_tasks = 0;

extern void thread_trampoline(void);
extern void switch_context(uint64_t* old_rsp, uint64_t new_rsp);

struct task* thread_create(const char* name, thread_entry_t entry, void* arg, bool joinable)
{
    struct task* task = kmalloc(sizeof(struct task));
    if (task == NULL) return NULL;

    void* stack = kmalloc(TASK_STACK_SIZE);
    if (stack == NULL)
    {
        kfree(task);
        return NULL;
    }

    uint64_t flags = irq_save();

    // Fill in params
    task->id = total_tasks;
    total_tasks++;
    task->stack_base = stack;
    task->stack_size = TASK_STACK_SIZE;
    task->cr3 = current->cr3;
    task->state = TASK_READY;
    task->joinable = joinable;
    task->wake_tick = 0;
    task->ticks_left = 0;
    task->total_runtime_ticks = 0;
    task->wait_next = NULL;
    task->parent = current;
    task->mutex = NULL;
    task->semaphore = NULL;

    // Name
    uint8_t len_tmp = strlen(name) + 1;
    len_tmp = len_tmp > 16 ? 16 : len_tmp;
    memcpy(task->name, name, len_tmp); // Copy max of 16 bytes from name to task->name (copy the string max of 16 chars
    task->name[15] = '\0';

    // Build initial stack
    uint64_t* stack_top = (uint64_t*)((uintptr_t)task->stack_base + TASK_STACK_SIZE);
    stack_top = (uint64_t*)((uintptr_t)stack_top & ~0xFULL);

    *--stack_top = (uint64_t)thread_trampoline; // Return address
    *--stack_top = 0; // rbx
    *--stack_top = 0; // rbp
    *--stack_top = (uint64_t)entry; // r12
    *--stack_top = (uint64_t)arg; // r13
    *--stack_top = 0; // r14
    *--stack_top = 0; // r15

    task->rsp = (uint64_t)stack_top;

    if (tail == NULL || head == NULL)
    {
        // Undo Everything
        kfree(task);
        kfree(stack);
        total_tasks--;
        irq_restore(flags);
        return NULL;
    }

    // Set list
    tail->next = task;
    head->prev = task;

    task->next = head;
    task->prev = tail;

    tail = task;

    irq_restore(flags);

    return task;
}

/**
 * Run the idle thread
 * @param arg The argument passed in by the thread (unused)
 */
static void idle_thread(void* arg)
{
    for (;;)
    {
        asm volatile ("sti\nhlt");
    }
}

struct task* find_task(uint64_t id)
{
    if (id >= total_tasks) return NULL;

    struct task* task = current;
    do
    {
        if (task->id == id)
            return task;
        task = task->next;
    }
    while (task != current);
    return NULL;
}

void task_init()
{
    LOG_INFO("Initializing Task System...............");
    struct task* boot = kmalloc(sizeof(struct task));
    boot->state = TASK_RUNNING;
    boot->stack_base = NULL;
    boot->rsp = 0;
    boot->cr3 = 0;
    boot->joinable = false;
    boot->wake_tick = 0;
    boot->ticks_left = 0;
    boot->total_runtime_ticks = 0;
    boot->wait_next = NULL;
    boot->parent = NULL;
    boot->mutex = NULL;
    boot->semaphore = NULL;


    uint64_t cr3;
    asm volatile ("mov %%cr3, %0" : "=r"(cr3));
    boot->cr3 = cr3;

    // Set ID
    boot->id = total_tasks;
    total_tasks++;

    // Set name
    char* name = "kmain";
    memcpy(boot->name, name, 6);

    // Set list
    head = boot;
    tail = boot;
    boot->next = boot;
    boot->prev = boot;
    current = boot;

    idle = kmalloc(sizeof(struct task));
    idle->state = TASK_READY;
    idle->stack_base = NULL;
    idle->rsp = 0;
    idle->cr3 = current->cr3;
    idle->joinable = false;
    idle->ticks_left = 0;
    idle->wake_tick = 0;
    idle->ticks_left = 0;
    idle->total_runtime_ticks = 0;
    idle->wait_next = NULL;
    idle->parent = NULL;
    idle->mutex = NULL;
    idle->semaphore = NULL;

    // Set ID
    idle->id = total_tasks;
    total_tasks++;

    // Set name
    char* name2 = "init";
    memcpy(idle->name, name2, 6);
    kprintf("\033[92mPASS\n");
}

void thread_yield()
{
    uint64_t flags = irq_save();

    schedule();

    reap_dead_tasks();

    irq_restore(flags);
}

struct task* pick_next(struct task* prev)
{
    struct task* cur = prev->next;

    while ((prev == idle ? cur != prev->next : cur != prev))
    {
        if (cur->state == TASK_READY)
        {
            return cur;
        }
        cur = cur->next;
    }

    if (prev->state != TASK_READY)
        return idle;

    return prev;
}

void thread_exit()
{
    uint64_t flags = irq_save();

    current->state = TASK_DEAD;
    current->next->prev = current->prev;
    current->prev->next = current->next;

    if (current == tail) tail = current->prev;
    if (current == head) head = current->next;

    if (dead != NULL)
    {
        struct task* dead_tail = dead;
        while (dead_tail->dead_next != NULL)
        {
            dead_tail = dead_tail->dead_next;
        }

        dead_tail->dead_next = current;
    }
    else dead = current;
    current->dead_next = NULL;

    struct task* old = current;
    current = pick_next(old);
    current->state = TASK_RUNNING;

    switch_context(&old->rsp, current->rsp);
}

void thread_kill(struct task* t)
{
    if (t == NULL) return;
    if (t == current)
    {
        thread_exit();
        return;
    }

    if (t->parent == NULL) return;
    if (current != t->parent) return;

    uint64_t flags = irq_save();

    t->state = TASK_DEAD;
    t->next->prev = t->prev;
    t->prev->next = t->next;

    if (t == tail) tail = t->prev;
    if (t == head) head = t->next;

    if (dead != NULL)
    {
        struct task* dead_tail = dead;
        while (dead_tail->dead_next != NULL)
        {
            dead_tail = dead_tail->dead_next;
        }

        dead_tail->dead_next = t;
    }
    else dead = t;
    t->dead_next = NULL;

    // Remove from mutex/semaphore waitlist
    if (t->mutex != NULL)
    {
        if (t->mutex->owner == t)
        {
            mutex_unlock(t->mutex);
        }
        else
        {
            struct mutex* mutex = t->mutex;
            struct task* prev = NULL;
            struct task* cur = mutex->waiters_head;

            while (cur != t)
            {
                prev = cur;
                cur = cur->wait_next;
            }

            if (prev != NULL)
            {
                prev->wait_next = cur->wait_next;
            }

            if (mutex->waiters_head == t)
            {
                mutex->waiters_head = t->wait_next;
            }

            if (mutex->waiters_tail == t)
            {
                if (prev != NULL) mutex->waiters_tail = prev;
                else mutex->waiters_tail = NULL;
            }
        }
    }
    else if (t->semaphore != NULL)
    {
        struct semaphore* sem = t->semaphore;
        struct task* prev = NULL;
        struct task* cur = sem->waiters_head;

        while (cur != t)
        {
            prev = cur;
            cur = cur->wait_next;
        }

        if (prev != NULL)
        {
            prev->wait_next = cur->wait_next;
        }

        if (sem->waiters_head == t)
        {
            sem->waiters_head = t->wait_next;
        }

        if (sem->waiters_tail == t)
        {
            if (prev != NULL) sem->waiters_tail = prev;
            else sem->waiters_tail = NULL;
        }
    }

    irq_restore(flags);
}

void reap_dead_tasks()
{
    if (dead == NULL) return;

    struct task* dead_tail = dead;
    dead = NULL;
    while (dead_tail->dead_next != NULL)
    {
        struct task* to_free = dead_tail;
        dead_tail = dead_tail->dead_next;

        if (to_free->joinable)
        {
            if (dead == NULL)
            {
                dead = to_free;
                dead->dead_next = NULL;
            }
            else
            {
                struct task* t = dead;
                while (t->dead_next != NULL)
                    t = t->dead_next;
                t->dead_next = to_free;
                to_free->dead_next = NULL;
            }

            continue;
        }

        kfree(to_free->stack_base);
        kfree(to_free);
    }

    if (!dead_tail->joinable)
    {
        kfree(dead_tail->stack_base);
        kfree(dead_tail);
    }
    else
    {
        if (dead == NULL)
        {
            dead = dead_tail;
            dead->dead_next = NULL;
        }
        else
        {
            struct task* t = dead;
            while (t->dead_next != NULL)
                t = t->dead_next;
            t->dead_next = dead_tail;
            dead_tail->dead_next = NULL;
        }
    }
}

uint64_t get_running_tasks()
{
    uint64_t total = 0;
    struct task* cur = current;
    do
    {
        if (cur->state != TASK_DEAD)
        {
            total++;
        }
        cur = cur->next;
    }
    while (cur != current);
    return total;
}

int thread_join(struct task* thread)
{
    if (thread == NULL || !thread->joinable || thread == current) return -1;

    while (thread->state != TASK_DEAD)
        thread_yield();

    uint64_t flags = irq_save();

    if (dead == thread)
    {
        dead = thread->dead_next;
        thread->dead_next = NULL;
    }
    else
    {
        struct task* t = dead;
        while (t->dead_next != thread)
            t = t->dead_next;
        if (t == NULL)
        {
            irq_restore(flags);
            return -1;
        }
        t->dead_next = thread->dead_next;
    }

    kfree(thread->stack_base);
    kfree(thread);

    irq_restore(flags);

    return 0;
}
