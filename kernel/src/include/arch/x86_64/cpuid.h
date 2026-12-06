/**
 * @file cpuid.h
 * @brief CPUID instruction for the kernel
 *
 * @author Matheus Boscariol
 * @since 03/12/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#ifndef KERNEL_ARCH_X86_64_CPUID_H
#define KERNEL_ARCH_X86_64_CPUID_H

#include <stdint.h>

/**
 * Get the CPUID information for a given leaf and subleaf.
 * @param leaf The leaf number to query
 * @param subleaf The subleaf number to query
 * @param eax Pointer to store the value of EAX register
 * @param ebx Pointer to store the value of EBX register
 * @param ecx Pointer to store the value of ECX register
 * @param edx Pointer to store the value of EDX register
 */
inline void cpuid(uint32_t leaf, uint32_t subleaf, uint32_t *eax, uint32_t *ebx, uint32_t *ecx, uint32_t *edx) {
    __asm__ volatile (
        "cpuid"
        : "=a" (*eax), "=b" (*ebx), "=c" (*ecx), "=d" (*edx)
        : "a" (leaf), "c" (subleaf)
    );
}

#endif