/**
 * @file keyboard.h
 * @brief Handler and utilities for the keyboard.
 *
 * @author Matheus Boscariol
 * @since 25/11/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#ifndef KERNEL_ARCH_X86_64_KEYBOARD_H
#define KERNEL_ARCH_X86_64_KEYBOARD_H

#include <stdbool.h>
#include <arch/x86_64/io.h>
#include <stdint.h>

#define PS2_DATA    0x60
#define PS2_STATUS  0x64
#define PS2_COMMAND 0x64

#define KBD_BUF_SIZE 256

/// A decoded key event
struct key_event {
    /// the code with bit 7 removed
    uint8_t scancode;
    /// came after an 0xE0 prefix
    bool extended;
    /// true = key down, false = key up
    bool pressed;
    /// 0 if the key has no printable character
    char ascii;
};

extern bool shift_down, ctrl_down, alt_down, caps_on;

/**
 * Wait until ps/2 input buffer is empty
 */
static inline void ps2_wait_write(void) { while (inb(PS2_STATUS) & 0x02) { } }

/**
 * wait until a byte is waiting
 */
static inline void ps2_wait_read(void)  { while (!(inb(PS2_STATUS) & 0x01)) { } }

/**
 * Initialize the keyboard driver and register the handler with the IRQ handler.
 */
void keyboard_init(void);

/**
 * Pops byte from the keyboard key buffer
 * @returns Byte from the key buffer (FIFO)
 */
int kbd_buf_pop(void);

/**
 * Convert a keyboard byte into the correct char
 * @param raw The raw byte from the keyboard
 * @param ev The key event to write to.
 * @return true = decoding successful
 * @return false = decoding failed
 */
bool kbd_decode(uint8_t raw, struct key_event *ev);

/**
 * Waits for a key to be pressed and returns the character
 * @return The next raw keyboard byte from the buffer
 */
int kbd_getchar(void);

#endif