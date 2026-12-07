/**
 * @file idt.c
 * @brief Initializes and holds the IDT for the kernel
 *
 * @author Matheus Boscariol
 * @since 18/11/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */
#include <arch/x86_64/idt.h>
#include <arch/x86_64/irq.h>
#include <kernel/kprintf.h>
#include <kernel/log.h>
#include <kernel/vars.h>
#include <stdint.h>

#include "kernel/task.h"
#include "mm/vmm.h"

/**
 * Halts the cpu
 */
static void hcf(void);

/// List of exceptions as strings
const char *idt_exception_table[] = {
    "#DE  Divide Error", // 0
    "#DB  Debug", // 1
    "NMI  Non-maskable Interrupt", // 2
    "#BP  Breakpoint", // 3
    "#OF  Overflow", // 4
    "#BR  Bound Range Exceeded", // 5
    "#UD  Invalid Opcode", // 6
    "#NM  Device Not Available", // 7
    "#DF  Double Fault", // 8
    "     Coprocessor Segment Overrun", // 9
    "#TS  Invalid TSS", // 10
    "#NP  Segment Not Present", // 11
    "#SS  Stack-Segment Fault", // 12
    "#GP  General Protection Fault", // 13
    "#PF  Page Fault", // 14
    "", // 15
    "#MF  x87 Floating-Point Exception", // 16
    "#AC  Alignment Check", // 17
    "#MC  Machine Check", // 18
    "#XM  SIMD Floating-Point Exception", // 19
    "#VE  Virtualization Exception", // 20
    "#CP  Control Protection Exception", // 21
    "", // 22
    "", // 23
    "", // 24
    "", // 25
    "", // 26
    "", // 27
    "#HV  Hypervisor Injection Exception", // 28
    "#VC  VMM Communication Exception", // 29
    "#SX  Security Exception", // 30
    "" // 31
};

struct idt_entry idt[256]; // a global, so it starts as all zeros

struct idtr _idtr;

void exception_handler(struct interrupt_frame *frame) {
    // Check if the vector is an IRQ
    if (frame->vector >= 32)
    {
        irq_handler(frame);
        return;
    }

    uint64_t _vector = frame->vector;
    uint64_t _error_code = frame->error_code;

    if (_vector == 14)
    {
        uint64_t fault_address;
        asm volatile ("mov %%cr2, %0" : "=r" (fault_address));

        if (vmm_page_fault_handler(fault_address, _error_code))
            return; // Return if the page fault handler handled the fault

        // Else, continue with the exception handling
    }

    kprintf("\n\n===============\n=  EXCEPTION  =\n===============\n");

    // Base Info
    kprintf("\n%ld: %s\n\n", _vector, idt_exception_table[_vector]);

    // If the gate has an error code, print it
    if (_vector == 8 ||
        _vector == 10 ||
        _vector == 11 ||
        _vector == 12 ||
        _vector == 13 ||
        _vector == 14 ||
        _vector == 17 ||
        _vector == 21 ||
        _vector == 29 ||
        _vector == 30) {
        kprintf("Error Code: %ld\n\n", _error_code);
    }

    kprintf("Thread: %lu  %s\n", current->id, current->name);

    // Registers
    kprintf("RIP: %8lx  CS: %4lx  RFLAGS: %lb  RSP: %8lx  SS: %4lx\n\n", frame->rip, frame->cs, frame->rflags,
            frame->rsp, frame->ss);
    kprintf("RAX: %8lx  RBX: %8lx  RCX: %8lx  RDX: %8lx\n", frame->rax, frame->rbx, frame->rcx, frame->rdx);
    kprintf("RBP: %8lx  RDI: %8lx  RSI: %8lx\n", frame->rbp, frame->rdi, frame->rsi);
    kprintf("R8: %8lx  R9: %8lx  R10: %8lx  R11: %8lx\n", frame->r8, frame->r9, frame->r10, frame->r11);
    kprintf("R12: %8lx  R13: %8lx  R14: %8lx  R15: %8lx\n\n", frame->r12, frame->r13, frame->r14, frame->r15);

    if (_vector == 14) {
        // PAGE FAULT
        uint64_t cr2;
        asm volatile ("mov %%cr2, %0" : "=r"(cr2));

        bool present = _error_code & 0b1;
        bool write = (_error_code >> 1) & 0b1;
        bool user_mode = (_error_code >> 2) & 0b1;
        bool reserved = (_error_code >> 3) & 0b1;
        bool instruction_fetch = (_error_code >> 4) & 0b1;

        kprintf("CR2: 0x%lx\n", cr2);
        kprintf("Present: %s\n", present ? "TRUE" : "FALSE");
        kprintf("Read/Write: %s\n", write ? "WRITE" : "READ");
        kprintf("User/Kernel Mode: %s\n", user_mode ? "USER" : "KERNEL");
        kprintf("Reserved: %s\n", reserved ? "TRUE" : "FALSE");
        kprintf("Instruction Fetch: %s\n\n", instruction_fetch ? "TRUE" : "FALSE");
    }

    // BACKTRACE
    kprintf("Stack Backtrace:\n");

    #define MAX_DEPTH 16

    uint64_t *rbp = (uint64_t *) frame->rbp;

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
        uint64_t previous_rbp = rbp[0];
        uint64_t return_addr = rbp[1];

        if (return_addr == 0)
            break;

        kprintf("%16p: Return Addr %16p\n",
                (void *) stack_frame,
                (void *) return_addr);

        if (previous_rbp == 0 ||
            previous_rbp <= stack_frame) {
            break;
        }

        rbp = (uint64_t *) previous_rbp;
    }

    if (_vector != 3)
        hcf();
}

void init_idt(void) {
    LOG_DEBUG("Initializing IDT gates...\n");
    for (int i = 0; i < 256; i++) {
        idt_set_gate(i, isr_stub_table[i], 0x08, 0, 0x8E);
    }

    idt_set_gate(8, isr_stub_table[8], 0x08, 1, 0x8E);

    _idtr.limit = sizeof(idt) - 1;
    _idtr.base = (uint64_t) &idt;

    LOG_DEBUG("Loading IDT...\n");
    asm volatile ("lidt %0" : : "m"(_idtr) : "memory");
    LOG_DEBUG("IDT Loaded successfully!\n\n");
}

void idt_set_gate(int vector, uint64_t handler, uint16_t selector, uint8_t ist, uint8_t type_attr) {
    idt[vector].selector = selector;
    idt[vector].ist = ist & 0b111;
    idt[vector].type_attr = type_attr;
    idt[vector].offset_low = handler & 0xffff;
    idt[vector].offset_mid = (handler >> 16) & 0xffff;
    idt[vector].offset_high = (handler >> 32) & 0xffffffff;
}

static void hcf(void) {
    for (;;) {
        asm ("hlt"); // Halt the cpu
    }
}
