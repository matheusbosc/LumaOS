/**
 * @file tests.c
 * @brief Tools for testing different parts of the kernel
 *
 * @author Matheus Boscariol
 * @since 31/10/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */
#include <kernel/tests.h>
#include <lib/kstring.h>
#include <arch/x86_64/gdt.h>
#include <kernel/kprintf.h>
#include <kernel/tools.h>
#include <limits.h>

// STRING.H TESTS

bool test_memcpy(uint64_t dest, uint64_t src) {
    // COPY 8 bytes (64 bits) of src into dest
    uint32_t *ret_value = (uint32_t *) memcpy((void *) (&dest), (const void *) (&src), 8);

    if ((uint64_t) ret_value == (uint64_t) &dest && *ret_value == src)
        return true;

    return false;
}

bool test_memmove(uint64_t dest, uint64_t src) {
    // MOVE 8 bytes (64 bits) of src into dest
    uint32_t *ret_value = (uint32_t *) memmove((void *) (&dest), (const void *) (&src), 8);

    if ((uint64_t) ret_value == (uint64_t) &dest && *ret_value == src)
        return true;

    return false;
}

bool test_memset(uint64_t dest, int value) {
    // set 8 bytes of dest to value
    uint8_t *ret_value = (uint8_t *) memset((void *) (&dest), value, 8);

    unsigned char small_value = (unsigned char) value;

    if (ret_value[0] == small_value &&
        ret_value[1] == small_value &&
        ret_value[2] == small_value &&
        ret_value[3] == small_value &&
        ret_value[4] == small_value &&
        ret_value[5] == small_value &&
        ret_value[6] == small_value &&
        ret_value[7] == small_value)
        return true;

    return false;
}

bool test_memcmp(uint64_t a, uint64_t b, int expected_value) {
    // CMP 8 bytes (64 bits) of b and a
    int ret_value = (int) memcmp((void *) (&a), (void *) (&b), 8);

    if (ret_value == expected_value)
        return true;

    return false;
}

bool test_strlen(const char *str, uint8_t expected_value) {
    if (strlen(str) == expected_value)
        return true;

    return false;
}

bool test_access_byte(void) {
    if (get_access_byte(true, true, true, 0) == 0b10011010)
        return true;

    return false;
}

bool test_flag_byte(void) {
    if (get_flag_byte(true, false, true) == 0b10100000)
        return true;

    return false;
}

// KPRINTF.H TESTS

void test_kprintf_values(void) {
    // Print all the values since that is the only way to test.

    kprintf("%d            (0)\n", 0);
    kprintf("%d           (-7)\n", -7);
    kprintf("%d  (-2147483648)\n", -2147483648);
    kprintf("%d   (2147483647)\n", 2147483647);
    kprintf("%u   (4294967295)\n", 4294967295u);
    kprintf("%x           (ff)\n", 255);
    kprintf("%X           (FF)\n", 255);
    kprintf("%x            (0)\n\n", 0);
    kprintf("%lu  (18446744073709551615)\n", 18446744073709551615UL);
    kprintf("%ld  (-9223372036854775808)\n", LONG_MIN);
    kprintf("%lx      (ffffffff80001000)\n", 0xFFFFFFFF80001000UL);
    kprintf("%p    (0xffffffff80001000)\n\n", (void *) 0xFFFFFFFF80001000UL);
    kprintf("%c%c%c     (ABC)\n", 'A', 'B', 'C');
    kprintf("%s|%s      (a|)\n", "a", "");
    kprintf("100%%    (100%%)\n");
    kprintf("%s  ((null))\n", (char *) 0);
}


// FAULT HANDLER TESTS

void test_de_fault(void) {
    volatile int zero = 0;
    asm volatile ("idiv %0, %1" : "=r"(zero), "=r"(zero) : : "memory");
}

void test_pf_read_fault(void) {
    int x = *(volatile int *) 0xdead0000;
}

void test_pf_write_fault(void) {
    uintptr_t addr = 0x10;
    __asm__ volatile ("movl %1, (%0)"
        :
        : "r" (addr), "r" (10)
        : "memory");
}

void test_bp_fault(void) {
    asm volatile ("int3");
}
