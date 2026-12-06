/**
 * @file console.c
 * @brief Console utilities and configuration
 *
 * @author Matheus Boscariol
 * @since 30/10/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */
#include <limine/limine.h>
#include <stddef.h>
#include <stdbool.h>
#include <lib/kstring.h>
#include <lib/color.h>
#include <kernel/tests.h>
#include <drivers/console.h>

int font_type;

/// The main console info
struct console main_console;

bool console_enabled = false;
bool get_console_status(void)
{
    return console_enabled;
}

void scroll_up(void) {
    uint8_t height;  // Hold character height
    uint8_t width = 8;  // Hold character width
    
    // Get character height and width based on font header
    if (font_type == FONT_PSF1) { 
        height = main_console.font_psf1_info.charsize;  
    } else {
        height = main_console.font_psf2_info.height;
        width = main_console.font_psf2_info.width;
    }

    // Move pixels from one row to the previous
    for (uint32_t y = 0; y < main_console.fb->height - height; y++) {
        const uint8_t* src = (uint8_t*)main_console.fb->address + ((y + height) * main_console.fb->pitch);
        uint8_t* dst = (uint8_t*)main_console.fb->address + (y * main_console.fb->pitch);

        memmove(dst, src, main_console.fb->pitch);
    }

    uint32_t pixel = ((uint32_t)main_console.bg_color.r   << main_console.fb->red_mask_shift) |
                     ((uint32_t)main_console.bg_color.g << main_console.fb->green_mask_shift) |
                     ((uint32_t)main_console.bg_color.b  << main_console.fb->blue_mask_shift);

    size_t pixel_count = height * width * main_console.cols;

    uint32_t *pixel_addr = (uint32_t *)(
        (uint8_t *)main_console.fb->address +
        ((main_console.rows - 1) * height * main_console.fb->pitch)
    );

    for (size_t y = 0; y < height; y++) {
        uint32_t *dest = (uint32_t *)(
            (uint8_t *)pixel_addr + y * main_console.fb->pitch
        );

        fill32(dest, pixel, width * main_console.cols);
    }
}

void console_clear(void) {
    uint8_t height;  // Hold character height
    uint8_t width = 8;  // Hold character width

    // Get character height and width based on font header
    if (font_type == FONT_PSF1) {
        height = main_console.font_psf1_info.charsize;
    } else {
        height = main_console.font_psf2_info.height;
        width = main_console.font_psf2_info.width;
    }

    uint32_t pixel = ((uint32_t)main_console.bg_color.r   << main_console.fb->red_mask_shift) |
                     ((uint32_t)main_console.bg_color.g << main_console.fb->green_mask_shift) |
                     ((uint32_t)main_console.bg_color.b  << main_console.fb->blue_mask_shift);

    size_t pixel_count = height * width * main_console.cols * main_console.rows;

    uint32_t *pixel_addr = main_console.fb->address;

    for (size_t y = 0; y < height * main_console.rows; y++) {
        uint32_t *dest = (uint32_t *)(
            (uint8_t *)pixel_addr + y * main_console.fb->pitch
        );

        fill32(dest, pixel, width * main_console.cols);
    }

    main_console.cursor_col = 0;
    main_console.cursor_row = 0;
}

void console_init(void) {  // Initialize all the values in the main console
    if (console_enabled) return;

    main_console.bg_color = COLOR_BLACK;
    main_console.fg_color = COLOR_WHITE_BRIGHT;

    main_console.original_bg_color = main_console.bg_color;
    main_console.original_fg_color = main_console.fg_color;
    
    if (font_type == FONT_PSF1) {
        main_console.font_psf1_info.magic[0] = *(_binary_font_psf_start);
        main_console.font_psf1_info.magic[1] = *(_binary_font_psf_start + 1);
        main_console.font_psf1_info.mode = *(_binary_font_psf_start + 2);
        main_console.font_psf1_info.charsize = *(_binary_font_psf_start + 3);

        main_console.cols = main_console.fb->width / 8;
        main_console.rows = main_console.fb->height / main_console.font_psf1_info.charsize;
    } else {
        main_console.font_psf2_info.magic = *(_binary_font_psf_start);
        main_console.font_psf2_info.version = *(_binary_font_psf_start + 4);
        main_console.font_psf2_info.headersize = *(_binary_font_psf_start + 8);
        main_console.font_psf2_info.flags = *(_binary_font_psf_start + 12);
        main_console.font_psf2_info.length = *(_binary_font_psf_start + 16);
        main_console.font_psf2_info.charsize = *(_binary_font_psf_start + 20);
        main_console.font_psf2_info.height = *(_binary_font_psf_start + 24);
        main_console.font_psf2_info.width = *(_binary_font_psf_start + 28);

        main_console.cols = main_console.fb->width / main_console.font_psf2_info.width;
        main_console.rows = main_console.fb->height / main_console.font_psf2_info.height;
    }

    console_enabled = true;
}

void set_bg_color (struct rgb color) {main_console.bg_color = color;}
void set_fg_color (struct rgb color) {main_console.fg_color = color;}

struct rgb get_bg_color (void) {return main_console.bg_color;}
struct rgb get_fg_color (void) {return main_console.fg_color;}

struct rgb get_default_bg_color (void) {return main_console.original_bg_color;}
struct rgb get_default_fg_color (void) {return main_console.original_fg_color;}

void draw_char(const char c, const uint8_t col, const uint8_t row) {
    uint64_t glyph; // Store the address of the glyph
    uint8_t height; // store the height of a glyph
    uint8_t width; // store the width of a glyph
    
    if (font_type == FONT_PSF1) { // Calculate for the psf1 font
        glyph = (uint64_t) _binary_font_psf_start + 4 + c * main_console.font_psf1_info.charsize; // calculate glyph addr
        width = 8; // glyph width = 8
        height = main_console.font_psf1_info.charsize;   // glyph height = charsize
    } else { // Calculate for the psf2 font
        glyph = (uint64_t) _binary_font_psf_start + 32 + c * main_console.font_psf2_info.charsize; // calculate glyph addr
        width = main_console.font_psf2_info.width; // glyph width = width
        height = main_console.font_psf2_info.height;// glyph height = height
    }

    const int px = col * width;  // the starting horizontal pixel of the glyph
    const int py = row * height;   // the starting vertical pixel of the glyph

    const uint8_t bytes_per_row = (width + 7) / 8;  // Get the amount of bytes per row in the glyph: (glyph width + 7) / 8 (one byte)

    for (int y = 0; y < height; y++) {  // For each row in the glyph...
        const uint8_t *glyph_row = (uint8_t *)(glyph + y * bytes_per_row);  // Get all the bits in the row as bytes: base glyph address + (the current row * bytes per row)

        for (int x = 0; x < width; x++) {  // For each pixel in the row (each column)...
            const uint8_t row_bits = glyph_row[x / 8]; // Get the bit (stored as a whole byte)
            const uint8_t bit = (row_bits >> (7 - (x % 8))) & 1; // Move the useful bit to the right and isolate it with '& 1'

            const unsigned int pixel_x = px + x; // Get the position of the pixel
            const unsigned int pixel_y = py + y;

            // Check if its within screen bounds
            if (pixel_x >= main_console.fb->width || pixel_y >= main_console.fb->height) {
                return;
            }

            uint32_t *pixel_addr = (uint32_t *)( // Get the address of the pixel
                (uint8_t *)main_console.fb->address + (pixel_y * main_console.fb->pitch) + (pixel_x * 4)
            );

            uint32_t pixel; // Store the pixel color info

            if (bit == 1) {
                // Draw foreground if the bit is set
                pixel =
                    ((uint32_t)main_console.fg_color.r   << main_console.fb->red_mask_shift) |
                    ((uint32_t)main_console.fg_color.g << main_console.fb->green_mask_shift) |
                    ((uint32_t)main_console.fg_color.b  << main_console.fb->blue_mask_shift);
            } else {
                // Draw background if the bit is clear
                pixel =
                    ((uint32_t)main_console.bg_color.r   << main_console.fb->red_mask_shift) |
                    ((uint32_t)main_console.bg_color.g << main_console.fb->green_mask_shift) |
                    ((uint32_t)main_console.bg_color.b  << main_console.fb->blue_mask_shift);
            }

            *pixel_addr = pixel; // Set the pixel address value to the pixel color info
        }
    }
    
}

static void draw_pixel(struct limine_framebuffer *fb, uint64_t x, uint64_t y, struct rgb color) {
    if (x >= fb->width || y >= fb->height) { // Return if its outside the bounds of the screen
        return;
    }

    uint32_t *pixel_addr = (uint32_t *)(  // Get the address of the pixel
        (uint8_t *)fb->address + (y * fb->pitch) + (x * 4)
    );

    uint32_t pixel =  // Store the pixel as one int
        ((uint32_t)color.r   << fb->red_mask_shift) |
        ((uint32_t)color.g << fb->green_mask_shift) |
        ((uint32_t)color.b << fb->blue_mask_shift);

    *pixel_addr = pixel; // Set the value at the pixel address to the pixel int
}

void fill32(uint32_t *dest, uint32_t value, size_t count) {
    for (size_t i = 0; i < count; i++) {
        dest[i] = value;
    }
}

void console_putc(char c) {

    if (c == '\r') // If its a \r, move to the start of the same line
        main_console.cursor_col = 0;

    if (c == '\t') // If its a \t, indent by 4 spaces (tab)
        main_console.cursor_col = (main_console.cursor_col / 4 + 1) * 4;

    if (c == '\b') { // If its a backspace character
        if (main_console.cursor_col == 0) { //      If its already in the first column, go to the end of the previous line
            main_console.cursor_col = main_console.cols - 1;
            main_console.cursor_row--;

        } else // else go to the previous column
            main_console.cursor_col--;
    }

    if (main_console.cursor_col >= main_console.cols || c == '\n') {  // If it reached the end of the line or its a newline character
        main_console.cursor_row++;
        main_console.cursor_col = 0;
    }

    if (main_console.cursor_row >= main_console.rows) { // If it reached past the last row
        main_console.cursor_row = main_console.rows - 1; // Go back a row
        main_console.cursor_col = 0; // Go to the first column
        scroll_up(); // scroll up the screen
    }

    if (c == '\n' ||  // If its a non readable character, dont print it
        c == '\t' ||
        c == '\b' ||
        c == '\r') {
        
            return;
    }

    draw_char(c, main_console.cursor_col, main_console.cursor_row); // Print the current character
    
    main_console.cursor_col++; // Move cursor
}

void console_puts(char* str) {
    // Holds current char

    uint64_t index = 0;  // string char index

    while (true) { // for each character...
        char current = str[index];  // store the current char

        if (current == '\0') break; // If its the end of the string, break

        console_putc(current); // Print the current character

        index++; // increase index and column
    }
}



void console_print_int(uint64_t value) {
    uint64_t next = value;  // Holds the next value to calculate
    uint64_t index = 0;  // Holds how many characters have been calculated
    
    // Get number length
    while (next != 0) { // Loop until the next value is 0, so the number is done
        next /= 10;     // move the decimal point over by one to the left
        index++;        // continue, increase length counter
    }

    // If the value started as 0, set the length to 1
    if (value == 0)
        index = 1;

    const uint64_t MAX_LENGTH = index; // Hold the length of the number
    char chars[MAX_LENGTH];      // Hold the number (backwards) as chars

    next = value; // Reset next value
    index = 0;    // Reset the index

    while (next != 0) {
        if (index >= MAX_LENGTH)  // Check if the index passed the length
        {
            break; // Stop the loop if so
        }
        chars[index] = ((next % 10) + '0'); // add the remainder of next/10, + '0' to turn it into the corresponding char to the chars array

        next /= 10; // move the decimal, using lossy division
        index++;
    }

    if (value == 0) {    // If the number started as one
        chars[0] = '0';  // set the character in chars to 0
        index = 1;       // set index to 1
    }

    char str[MAX_LENGTH + 1];  // Hold the chars as a string ready to print + space for a null terminator

    for (int i = index - 1; i >= 0; i--) { // For each char in chars
        str[MAX_LENGTH - i - 1] = chars[i]; // Add the char to the end of the string, but leaving space for the null terminator
    }

    str[MAX_LENGTH] = '\0'; // Add the null terminator

    console_puts(str); // Print the number
}