/**
 * @file syscall.h
 * @brief Handler for syscalls
 *
 * @author Matheus Boscariol
 * @since 14/12/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#ifndef KERNEL_KERNEL_SYSCALL_H
#define KERNEL_KERNEL_SYSCALL_H

#define SEL_KERNEL_CODE  0x08
#define SEL_KERNEL_DATA  0x10
#define SEL_USER_DATA    (0x18 | 3)     // 0x1B
#define SEL_USER_CODE    (0x20 | 3)     // 0x23
#define USER_TOP         0x0000800000000000ULL     // first address above the user half

#endif
