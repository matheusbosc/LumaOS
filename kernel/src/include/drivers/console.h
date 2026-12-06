/**
 * @file console.h
 * @brief Console utilities and configuration
 *
 * @author Matheus Boscariol
 * @since 30/10/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */
#ifndef KERNEL_DRIVERS_CONSOLE_H
#define KERNEL_DRIVERS_CONSOLE_H

#include <limine/limine.h>
#include <stddef.h>
#include <stdbool.h>
#include <lib/kstring.h>
#include <lib/color.h>

#define FONT_PSF1 0
#define FONT_PSF2 1

/// The PSF1 font header structure
struct psf1_header { 
    uint8_t magic[2];
    uint8_t mode;
    uint8_t charsize;
};

/// The PSF2 font header structure
struct psf2_header { 
    uint32_t magic;
    uint32_t version;
    uint32_t headersize;
    uint32_t flags;
    uint32_t length;
    uint32_t charsize;
    uint32_t height;
    uint32_t width;
};

/// Console structure, holds all the information about the console
struct console { 
    /// Current Background color
    struct rgb bg_color;

    /// Current Foreground color
    struct rgb fg_color;


    /// The original background color
    struct rgb original_bg_color;

    /// The original foreground color
    struct rgb original_fg_color;


    /// Console glyph size
    uint8_t cols, rows; 

    /// Current cursor position
    uint8_t cursor_row, cursor_col; 

    /// Framebuffer address
    struct limine_framebuffer *fb;

    /// PSF1 Header (set if used)
    struct psf1_header font_psf1_info; 
    
    /// PSF2 Header (set if used)
    struct psf2_header font_psf2_info;
};

extern uint8_t _binary_font_psf_start[];  
extern uint8_t _binary_font_psf_end[];

/**
 * Returns the status of the console (initialized or uninitialized)
 * @return The console status
 */
bool get_console_status(void);

/**
 * Initializes the console struct and fills all the properties
 */
void console_init(void);

/**
 * Clears the console (fills with bg color)
 */
void console_clear(void);

/**
 * Draws a character to the console
 * @param c Character to draw
 * @param col Column to draw it in
 * @param row Row to draw it in
 */
void draw_char(char c, uint8_t col, uint8_t row);

/**
 * Draws a pixel to the screen
 * @param fb Reference to the framebuffer
 * @param x The x pixel coordinate starting at 0
 * @param y The y pixel coordinate starting at 0
 * @param color The color of the pixel
 */
static void draw_pixel(struct limine_framebuffer *fb, uint64_t x, uint64_t y, struct rgb color);

/**
 * Arranges the cursor and prints characters
 * @param c The character to put
 */
void console_putc(char c);

/**
 * Prints a non-formatted string
 * @param str String to print
 * @deprecated Use kprintf()
 */
void console_puts(char* str);

/**
 * Scrolls the whole console up
 */
void scroll_up(void);

/**
 * Prints an int to the console
 * @param value Int to print
 * @deprecated Use kprintf()
 */
void console_print_int(uint64_t value);

/**
 * Sets the background colour
 * @param color The colour to set the bg to
 */
void set_bg_color (struct rgb color);

/**
 * Sets the foreground colour
 * @param color The colour to set the fg to
 */
void set_fg_color (struct rgb color);

/**
 * Gets the default bg colour
 * @return The default bg colour
 */
struct rgb get_default_bg_color (void);

/**
 * Gets the default fg colour
 * @return The default fg colour
 */
struct rgb get_default_fg_color (void);

/**
 * Gets the current bg colour
 * @return The current bg colour
 */
struct rgb get_bg_color (void);

/**
 * Gets the current fg colour
 * @return The current fg colour
 */
struct rgb get_fg_color (void);

/**
 * Fills 32 bytes count times starting at dest with value
 * @param dest The address of the starting destination
 * @param value The value to fill
 * @param count The amount of times to fill
 */
void fill32(uint32_t *dest, uint32_t value, size_t count);

#endif