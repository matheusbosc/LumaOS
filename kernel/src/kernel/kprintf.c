/**
 * @file kprintf.c
 * @brief Tools for printing to the console and serial output
 *
 * @author Matheus Boscariol
 * @since 30/10/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */
#include <kernel/kprintf.h>
#include <drivers/console.h>
#include <drivers/serial.h>
#include <arch/x86_64/io.h>
#include <lib/kstring.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdbool.h>

void kprintf(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);

    kvprintf(fmt, ap);

    va_end(ap);
    
}

void kvprintf(const char *fmt, va_list ap) {
    unsigned int index = 0; // The index in the string
    bool isDimmed = false; // Is the current text dimmed

    for (index = 0; index < strlen(fmt); index++) {  // Loop through the whole string

        // Handle ANSI Codes
        // More info at https://everything.explained.today/ANSI_escape_code/

        if (fmt[index] == '\033') { // If the current char is an ansi escape code
            index++;

            if (fmt[index] == '[') {
                // If its a valid ansi code...

                index++; // Go to the next index, the start of the formats
                unsigned int format_start_index = index;

                // Types of ansi formats
                #define ANSI_NONE 0
                #define ANSI_TEXT_EFFECT 1

                unsigned int format_type = ANSI_NONE;

                while (index < strlen(fmt)) { // Loop through the whole string
                    switch (fmt[index]) { // Search for control sequence introducer
                        case 'm':
                            format_type = ANSI_TEXT_EFFECT;
                            break;
                        default:
                            break;
                    }

                    index++;

                    if (format_type != ANSI_NONE) break; // If a CSI has been found, stop the loop
                }

                index = format_start_index; // Go back to the start of the formatting

                if (format_type != ANSI_NONE) {
                    if (format_type == ANSI_TEXT_EFFECT) {  // If the CSI is an 'm', control the character style
                        index++;
                        ansi_text_effect_format:

                        //TODO: Add Bold (1), underline (4), and blink (5) effects

                        // Check the characters and apply their effects
                        switch (fmt[index - 1]) {
                            case '0':
                                // Return to normal
                                index--;
                                set_bg_color(get_default_bg_color());
                                set_fg_color(get_default_fg_color());
                                break;
                            case '3':
                                // Normal Text
                                switch (fmt[index]) {
                                    case '0':
                                        set_fg_color(COLOR_BLACK);
                                        break;
                                    case '1':
                                        set_fg_color(COLOR_RED);
                                        break;
                                    case '2':
                                        set_fg_color(COLOR_GREEN);
                                        break;
                                    case '3':
                                        set_fg_color(COLOR_YELLOW);
                                        break;
                                    case '4':
                                        set_fg_color(COLOR_BLUE);
                                        break;
                                    case '5':
                                        set_fg_color(COLOR_MAGENTA);
                                        break;
                                    case '6':
                                        set_fg_color(COLOR_CYAN);
                                        break;
                                    case '7':
                                        set_fg_color(COLOR_WHITE);
                                        break;
                                    case '9':
                                        set_fg_color(get_default_fg_color());
                                        break;
                                }
                                if (isDimmed) set_fg_color(sub_rgb(get_fg_color(), (struct rgb){80,80,80}));
                                break;
                            case '4':
                                // Normal BG
                                switch (fmt[index]) {
                                    case '0':
                                        set_bg_color(COLOR_BLACK);
                                        break;
                                    case '1':
                                        set_bg_color(COLOR_RED);
                                        break;
                                    case '2':
                                        set_bg_color(COLOR_GREEN);
                                        break;
                                    case '3':
                                        set_bg_color(COLOR_YELLOW);
                                        break;
                                    case '4':
                                        set_bg_color(COLOR_BLUE);
                                        break;
                                    case '5':
                                        set_bg_color(COLOR_MAGENTA);
                                        break;
                                    case '6':
                                        set_bg_color(COLOR_CYAN);
                                        break;
                                    case '7':
                                        set_bg_color(COLOR_WHITE);
                                        break;
                                    case '9':
                                        set_bg_color(get_default_bg_color());
                                        break;
                                }
                                break;
                            case '9':
                                // Bright Text
                                switch (fmt[index]) {
                                    case '0':
                                        set_fg_color(COLOR_BLACK_BRIGHT);
                                        break;
                                    case '1':
                                        set_fg_color(COLOR_RED_BRIGHT);
                                        break;
                                    case '2':
                                        set_fg_color(COLOR_GREEN_BRIGHT);
                                        break;
                                    case '3':
                                        set_fg_color(COLOR_YELLOW_BRIGHT);
                                        break;
                                    case '4':
                                        set_fg_color(COLOR_BLUE_BRIGHT);
                                        break;
                                    case '5':
                                        set_fg_color(COLOR_MAGENTA_BRIGHT);
                                        break;
                                    case '6':
                                        set_fg_color(COLOR_CYAN_BRIGHT);
                                        break;
                                    case '7':
                                        set_fg_color(COLOR_WHITE_BRIGHT);
                                        break;
                                    case '9':
                                        set_fg_color(get_default_fg_color());
                                        break;
                                }
                                if (isDimmed) set_fg_color(sub_rgb(get_fg_color(), (struct rgb){80,80,80}));
                                break;
                            case '1':
                                // Bright BG OR Bold
                                switch (fmt[index]) {
                                    case '0':
                                        // Bright BG
                                        index++;
                                        switch (fmt[index]) {
                                            case '0':
                                                set_bg_color(COLOR_BLACK_BRIGHT);
                                                break;
                                            case '1':
                                                set_bg_color(COLOR_RED_BRIGHT);
                                                break;
                                            case '2':
                                                set_bg_color(COLOR_GREEN_BRIGHT);
                                                break;
                                            case '3':
                                                set_bg_color(COLOR_YELLOW_BRIGHT);
                                                break;
                                            case '4':
                                                set_bg_color(COLOR_BLUE_BRIGHT);
                                                break;
                                            case '5':
                                                set_bg_color(COLOR_MAGENTA_BRIGHT);
                                                break;
                                            case '6':
                                                set_bg_color(COLOR_CYAN_BRIGHT);
                                                break;
                                            case '7':
                                                set_bg_color(COLOR_WHITE_BRIGHT);
                                                break;
                                            case '9':
                                                set_bg_color(get_default_bg_color());
                                                break;
                                        }
                                        break;
                                    default:
                                        // Bold
                                        break;
                                }
                                break;
                            case '7':
                                // Reverse Color
                                index--;
                                struct rgb tmp_rgb = get_bg_color();
                                set_bg_color(get_fg_color());
                                set_fg_color(tmp_rgb);
                                break;
                            case '8':
                                // Hide
                                index--;
                                set_fg_color(get_bg_color());
                                break;
                            case '2':
                                // Dim or undo effect
                                switch (fmt[index]) {
                                    case '2':
                                        // Undo Dim
                                        if (isDimmed) set_fg_color(add_rgb(get_fg_color(), (struct rgb){80,80,80}));
                                        isDimmed = false;
                                        break;
                                    case '7':
                                        struct rgb _tmp_rgb = get_bg_color();
                                        set_bg_color(get_fg_color());
                                        set_fg_color(_tmp_rgb);
                                        break;
                                    case '8':
                                        set_fg_color(get_default_fg_color());
                                        break;
                                    default:
                                        index--;
                                        isDimmed = true;
                                        set_fg_color(sub_rgb(get_fg_color(), (struct rgb){80,80,80}));
                                        break;
                                }
                                break;

                        }
                        index++;

                        if (fmt[index] == ';') { // If there is a semicolon, continue checking for more effects
                            //Do this process again.
                            index++;
                            goto ansi_text_effect_format;
                        }

                        index++;
                    }
                }

            }
        }

        // If its not a format identifier, just continue printing
        if (fmt[index] != '%') {
            kputc(fmt[index]);
            continue;
        }


        // Handle format strings
        unsigned int starting_index = index; // The starting index of the format identifier

        index++;

        uint8_t l_count = 0; // Count of l's (for long and long long data types)
        uint8_t len = 0; // The minimum length of the formatted variable

        while (fmt[index] >= '0' && fmt[index] <= '9') { // if its a digit...
            len = (len * 10) + (((uint8_t)fmt[index]) - '0'); // Move the digits over and add this one
            index++;
        }

        while (l_count < 2) {
            if (fmt[index] == 'l') { // If there is an l, add it to the l count
                l_count++;
                index++;
            } else {
                break;
            }
        }

        // Handle the format cases
        switch (fmt[index]) {
            case 'c':  // CHAR
                kputc((char) va_arg(ap, int));
                break;
            case 's':  // STRING
                const char *str = va_arg(ap, const char*);
                if (str == NULL)
                    str = "(null)";
                for (unsigned int j = 0; j < strlen(str); j++) {
                    kputc(str[j]);
                }
                break;
            case 'd': case 'i':  // Signed Digits
                switch (l_count) {
                    case 1:
                        print_signed(va_arg(ap, long), len);
                        break;
                    case 2:
                        print_signed(va_arg(ap, long long), len);
                        break;
                    default:
                        print_signed(va_arg(ap, int), len);
                        break;
                }
                break;
            case 'u': // Unsigned Digits
                switch (l_count) {
                    case 1:
                        print_unsigned(va_arg(ap, unsigned long), 10, false, len);
                        break;
                    case 2:
                        print_unsigned(va_arg(ap, unsigned long long), 10, false, len);
                        break;
                    default:
                        print_unsigned(va_arg(ap, unsigned int), 10, false, len);
                        break;
                }
                break;
            case 'x': // Lowercase hex
                switch (l_count) {
                    case 1:
                        print_unsigned(va_arg(ap, unsigned long), 16, false, len);
                        break;
                    case 2:
                        print_unsigned(va_arg(ap, unsigned long long), 16, false, len);
                        break;
                    default:
                        print_unsigned(va_arg(ap, unsigned int), 16, false, len);
                        break;
                }
                break;
            case 'X': // Uppercase hex
                switch (l_count) {
                    case 1:
                        print_unsigned(va_arg(ap, unsigned long), 16, true, len);
                        break;
                    case 2:
                        print_unsigned(va_arg(ap, unsigned long long), 16, true, len);
                        break;
                    default:
                        print_unsigned(va_arg(ap, unsigned int), 16, true, len);
                        break;
                }
                break;
            case 'b': // Byte
                switch (l_count) {
                    case 1:
                        print_unsigned(va_arg(ap, unsigned long), 2, true, len);
                        break;
                    case 2:
                        print_unsigned(va_arg(ap, unsigned long long), 2, true, len);
                        break;
                    default:
                        print_unsigned(va_arg(ap, unsigned int), 2, true, len);
                        break;
                }
                break;
            case 'p': // Pointer
                void *value = va_arg(ap, void *);
                if (value != NULL) {
                    kputc('0');
                    kputc('x');
                    print_unsigned((uint64_t)value, 16, false, len);
                } else {
                    char *str = "(null)";
                    for (unsigned int j = 0; j < strlen(str); j++) {
                        kputc(str[j]);
                    }
                }
                break;
            case '%': // Just a %
                kputc('%');
                break;
            default: // If its invalid, just print the whole sequence
                for (unsigned int j = starting_index; j <= index; j++) {
                    kputc(fmt[j]);
                }
                break;
                
        }
    }

    set_fg_color(get_default_fg_color()); // Reset the foreground and background colors
    set_bg_color(get_default_bg_color());
}

void kputc(char c) {
    if (get_console_status()) console_putc(c);
    if (get_serial_status()) serial_putc(c);
}

void print_unsigned(unsigned long long value, uint8_t base, bool uppercase, uint8_t _length) {
    if (base > 36) return;

    // The digits that will be printed
    char *digits = "0123456789abcdefghijklmnopqrstuvwxyz";
    if (uppercase) 
        digits = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";

    unsigned long long next = value;  // Holds the next value to calculate
    uint64_t index = 0;  // Holds how many characters have been calculated

    // CALCULATE LENGTH
    while (next != 0) { // Loop until the next value is 0, so the number is done
        next /= base;     // move the decimal point over by one to the left
        index++;        // continue, increase length counter
    }

    // If the value started as 0, set the length to 1
    if (value == 0)
        index = 1;


    uint64_t length = _length > index ? _length : index;
    char chars[length];
    
    for (int i = 0; i < length; i++)
        chars[i] = '0';

    next = value; // Reset next value
    index = 0;    // Reset the index

    while (next != 0) {
        if (index >= length)  // Check if the index passed the length
            break; // Stop the loop if so
        
        chars[index] = digits[next % base]; // Set the digit to the correct digit based on the remainder

        next /= base; // move the decimal, using lossy division
        index++;
    }

    if (value == 0) {    // If the number started as one
        chars[0] = '0';  // set the character in chars to 0
        index = _length <= 0 ? 1 : _length;       // set index to 1
    } else index = length;

    for (int i = index - 1; i >= 0; i--) { // For each char in chars backwards, print it
        kputc(chars[i]);
    }
}

void print_signed(long long value, uint8_t len) {
    unsigned long long magnitude;
    
    if (value < 0) { // If its a negative number
        kputc('-'); // Print a - sign
        magnitude = 0 - (unsigned long long)value; // Takes the absolute value of the number
    } else {
        magnitude = value;
    }

    // Prints the number (base 10)
    print_unsigned(magnitude, 10, false, len);
}