/**
 * @file panic.c
 * @brief Handler for kernel panics
 *
 * @author Matheus Boscariol
 * @since 02/11/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */
#include <kernel/vars.h>
#include <lib/kstring.h>
#include <kernel/kprintf.h>
#include <kernel/panic.h>

#include "kernel/task.h"

extern struct console main_console;

/**
 * Halts the CPU
 */
static void hcf(void) {
    for (;;) {
        asm ("hlt");  // Halt the cpu
    }
}

__attribute__((noreturn)) void panic_at(const char *file, int line_int, const char *func, ...) {

    asm volatile ("cli");  // 1. Disable Interrupts

    main_console.original_bg_color = COLOR_BLUE;
    main_console.bg_color = COLOR_BLUE;

    console_clear();

    for (int i = 0; i < main_console.cols; i++)
        kprintf("=");
    kprintf("===");
    main_console.cursor_col = main_console.cols / 2 - 6;
    kprintf("KERNEL PANIC");
    main_console.cursor_col = main_console.cols - 3;
    kprintf("===\n");
    for (int i = 0; i < main_console.cols; i++)
        kprintf("=");


    va_list ap;
    va_start(ap, func);

    char *fmt = va_arg(ap, char *); // Format string is the first argument

    uint64_t line_len = 0;    // The length of the string that will hold the line num
    uint64_t next = line_int; // The next number to continue the length calculation
    
    // Get number length
    while (next != 0) {
        next /= 10;
        line_len++;
    }

    char line[line_len + 1]; // Initialize a string of line_length + 1 length

    int_to_str(line_int, line); // Convert the int to a string and store it in line

    uint64_t len = strlen(file) + line_len + strlen(fmt) + strlen(func) + 23;
    char txt[len]; // A string to hold all the information
    txt[0] = '\0'; // Initialize is with a \0

    // Build the string with all the info
    strcat(txt, "\033[2m");
    strcat(txt, file);
    strcat(txt, ": ");
    strcat(txt, line);
    strcat(txt, " -> ");
    strcat(txt, func);
    strcat(txt, ": \033[22mMSG: ");
    strcat(txt, fmt);

    main_console.cursor_row += 2;
    main_console.cursor_col = (main_console.cols / 2) - (len / 2);
    kvprintf(txt, ap);  // 3. Print location and message

    main_console.cursor_row += 1;
    main_console.cursor_col = (main_console.cols / 2) - 4;
    kprintf("--------");

    kprintf("\n\n  \033[2mTECHNICAL INFO:\033[22m\n");
    kprintf("  Thread: id=%lu  name=%s\n", current->id, current->name);
    kprintf("  Process: pid=%lu  uid=%lu  gid=%lu\n", 0, 0, 0);

    // 4. Print control registers, and stack and frame pointers

    uint64_t cr0;
    asm volatile ("mov %%cr0, %0" : "=r"(cr0));

    uint64_t cr2;
    asm volatile ("mov %%cr2, %0" : "=r"(cr2));

    uint64_t cr3;
    asm volatile ("mov %%cr3, %0" : "=r"(cr3));

    uint64_t cr4;
    asm volatile ("mov %%cr4, %0" : "=r"(cr4));

    void *rbp = __builtin_frame_address(0);

    uintptr_t stack_pointer;
    asm volatile ("mov %%rsp, %0" : "=r"(stack_pointer));

    kprintf("\n\n");
    kprintf("  CR0: \033[95m0x%lx\033[97m    CR2: \033[95m0x%lx\033[97m    CR3: \033[95m0x%lx\033[97m    CR4: \033[95m0x%lx\033[97m\n", cr0, cr2, cr3, cr4);
    kprintf("  FP: \033[95m%p\033[97m    SP: \033[95m%p\033[97m\n\n", rbp, (void *) stack_pointer);

    // 5. Backtrace

    kprintf("  Stack Backtrace:\n");

    #define MAX_DEPTH 16

    for (int i = 0; i < MAX_DEPTH; i++) {
        uint64_t stack_frame = (uint64_t) rbp;
        uint64_t offset = get_hddm_offset();

        // Validate frame alignment and lower boundary.
        if (stack_frame == 0 ||
            stack_frame % 8 != 0 ||
            stack_frame < offset) {
            break;
        }

        // Ensure both frame entries are accessible here.
        uint64_t previous_rbp = ((uint64_t *)stack_frame)[0];
        uint64_t return_addr = ((uint64_t *)stack_frame)[1];

        if (return_addr == 0)
            break;

        kprintf("  \033[95m%16p\033[97m: Return Addr \033[95m%16p\033[97m\n",
                (void *) stack_frame,
                (void *) return_addr);

        if (previous_rbp == 0 ||
            previous_rbp <= stack_frame) {
            break;
        }

        rbp = (uint64_t *) previous_rbp;
    }

    main_console.cursor_row = main_console.rows - 3;
    for (int i = 0; i < main_console.cols; i++)
        kprintf("=");
    kprintf("===");
    main_console.cursor_col = main_console.cols / 2 - 5;
    kprintf("END OF LOG");
    main_console.cursor_col = main_console.cols - 3;
    kprintf("===\n");
    for (int i = 0; i < main_console.cols; i++)
        kprintf("=");

    va_end(ap);

    hcf();
}