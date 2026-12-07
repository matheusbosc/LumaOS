;;
; \file switch.asm
; \brief Switches the current context for the thread
;
; \author Matheus Boscariol
; \since 05/12/2026
; \copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
;;

extern thread_exit

global switch_context
global thread_trampoline

;;
; Switches the threads context
; \param rdi The old rsp slot (the RSP of the thread that called the context switch)
; \param rsi The new rsp slot (the RSP of the thread that is being switched to)
;;
switch_context:
    push rbx ; Push all the callee-saved registers
    push rbp
    push r12
    push r13
    push r14
    push r15

    mov [rdi], rsp ; Set the address of the rsp that is stored at rdi to the address of rsp
    mov rsp, rsi ; Set the current stack to the new one stored at rsi

    pop r15 ; Pop all the callee saved registers stored at rsi
    pop r14
    pop r13
    pop r12
    pop rbp
    pop rbx

    ret ; Return

thread_trampoline:
    sti              ; Enable interupts
    mov rdi, r13     ; Set the argument for the entry
    call r12       ; Call the entry function
    call thread_exit ; Call the thread exit function
    jmp halt         ; Halt forever

halt:
    hlt
    jmp halt

section .note.GNU-stack noalloc noexec nowrite progbits