/**
 * @file keyboard.c
 * @brief Handler and utilities for the keyboard.
 *
 * @author Matheus Boscariol
 * @since 25/11/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */

#include <drivers/keyboard.h>
#include <arch/x86_64/io.h>
#include <arch/x86_64/irq.h>

#include <stdbool.h>

#include "arch/x86_64/pic.h"

/// The buffer holding the keys codes
static volatile uint8_t  kbd_buf[KBD_BUF_SIZE];

/// next slot to WRITE: only the handler changes this
static volatile uint32_t kbd_head;
/// next slot to READ:  only the main code changes this
static volatile uint32_t kbd_tail;

/// saw 0xE0, the next byte completes the key
static bool e0_pending;

/// Keyboard modifier key status
bool shift_down, ctrl_down, alt_down, caps_on;

/// The lowercase character conversion table for set 1
static const char sc_lower[0x3A] = {
    0, 27, '1','2','3','4','5','6','7','8','9','0','-','=', '\b', '\t',   // 0x00 - 0x0F
    'q','w','e','r','t','y','u','i','o','p','[',']','\n', 0, 'a','s',     // 0x10 - 0x1F
    'd','f','g','h','j','k','l',';','\'','`', 0, '\\','z','x','c','v',    // 0x20 - 0x2F
    'b','n','m',',','.','/', 0, '*', 0, ' '                                // 0x30 - 0x39
};

/// The uppercase (shifted) character conversion table for set 1
static const char sc_upper[0x3A] = {
    0, 27, '!','@','#','$','%','^','&','*','(',')','_','+', '\b', '\t',
    'Q','W','E','R','T','Y','U','I','O','P','{','}','\n', 0, 'A','S',
    'D','F','G','H','J','K','L',':','"','~', 0, '|','Z','X','C','V',
    'B','N','M','<','>','?', 0, '*', 0, ' '
};

/**
 * Pushes byte to key buffer
 * @param b Byte to push to buffer
 * @returns true if push was successful, false if it failed
 */
static bool kbd_buf_push(uint8_t b) {        // called from the IRQ handler
    uint32_t next = (kbd_head + 1) & (KBD_BUF_SIZE - 1);
    if (next == kbd_tail) return false;      // full: drop the byte
    kbd_buf[kbd_head] = b;
    kbd_head = next;
    return true;
}

int kbd_buf_pop(void) {
    if (kbd_tail == kbd_head) return -1;
    uint8_t b = kbd_buf[kbd_tail];
    kbd_tail = (kbd_tail + 1) & (KBD_BUF_SIZE - 1);
    return b;
}

int kbd_getchar(void) {
    for (;;)
    {
        asm volatile ("hlt");

        int raw;
        if ((raw = kbd_buf_pop()) >= 0) return raw;
    }
}

bool kbd_decode(uint8_t raw, struct key_event *ev) {
    if (raw == 0xE0) { e0_pending = true; return false; }   // prefix: remember it, wait for the next byte

    bool ext = e0_pending;
    e0_pending = false;
    bool pressed = !(raw & 0x80);
    uint8_t code = raw & 0x7F;

    // Update modifier state from BOTH make and break codes
    if (!ext) {
        if (code == 0x2A || code == 0x36) shift_down = pressed; // left or right shift
        else if (code == 0x1D) ctrl_down = pressed;
        else if (code == 0x38) alt_down = pressed;
        else if (code == 0x3A && pressed) caps_on = !caps_on;   // toggles on press only
    } else {
        if (code == 0x1D) ctrl_down = pressed;                  // right ctrl
        else if (code == 0x38) alt_down = pressed;              // right alt (AltGr)
    }

    // Translate to a character
    char c = 0;
    if (!ext && code < 0x3A) {
        char base = sc_lower[code];
        bool is_letter = base >= 'a' && base <= 'z';
        bool use_shift = shift_down ^ (caps_on && is_letter);   // Caps Lock only flips letters
        c = use_shift ? sc_upper[code] : base;
    }

    ev->scancode = code;
    ev->extended = ext;
    ev->pressed = pressed;
    ev->ascii = c;
    return true;
}

/**
 * Pushes the key code to the key buffer
 * @param frame the frame status when the interrupt happened
 */
static void keyboard_handler(struct interrupt_frame *frame) {
    (void)frame;

    // Check if there's no byte to read or interrupt came from port 2:
    if ((inb(PS2_STATUS) & 0x01) == 0 || (inb(PS2_STATUS) & 0b100000) == 1)
        return;

    uint8_t scancode = inb(PS2_DATA);   // read it: this empties the controller's output buffer
    kbd_buf_push(scancode);             // hand it to the main code
}

void keyboard_init(void) {
    while (inb(PS2_STATUS) & 0x01)   // flush stale bytes
        (void)inb(PS2_DATA);

    irq_register(1, keyboard_handler);
    pic_clear_mask(1);
}