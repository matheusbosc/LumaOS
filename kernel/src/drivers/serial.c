/**
 * @file serial.c
 * @brief Serial utilities and configuration
 *
 * @author Matheus Boscariol
 * @since 30/10/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */
#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <drivers/serial.h>
#include <arch/x86_64/io.h>

bool serial_enabled = false;
bool get_serial_status(void)
{
    return serial_enabled;
}

int serial_init(void) {
    if (serial_enabled) {
        return 1;
    }

    outb(COM1 + 1, 0x00); // Disable UART Interrupts
    outb(COM1 + 3, 0x80); // Set DLAB
    outb(COM1, SERIAL_BAUD_DIVISOR & 0xFF);  // Set speed by setting divisor (low byte)
    outb(COM1 + 1, SERIAL_BAUD_DIVISOR >> 8);  // Divisor high byte
    outb(COM1 + 3, 0x03); // Clear DLAB, and 8 data bits, no parity, 1 stop bit ("8N1")
    outb(COM1 + 2, 0xC7); // Enable & clear FIFOs with 14 byte threshold
    outb(COM1 + 4, 0x0B); // Set modem control bits

    // Self test
    outb(COM1 + 4, 0x1E); // Set loopback mode
    outb(COM1, 0xAE); // Send test byte
    
    if (inb(COM1) != 0xAE) {
        // Failed
        serial_enabled = false;
        return 1;
    }

    serial_enabled = true;
    outb(COM1 + 4, 0x0F); // Return to normal mode
    return 0;

}

void serial_puts(char *str) {
    int index = 0;  // Holds the index of the string character
    
    while (true) {
        if (str[index] == '\0') {
            break;  // If the character is \0 terminator, stop the loop
        }

        serial_putc(str[index]); // Output character to the correct serial port
        index++;  // Increase index
    }
}

void serial_putc(char c) {
    if (!serial_enabled) return;
    
    if (c == '\n') {
        serial_putc('\r'); // If the character is a new line, also return the carriage
    }
    
    while ((inb(COM1 + 5) & 0x20) == 0) { // Wait until the serial port is ready to send data
        continue;
    }

    outb(COM1, c);
}

void serial_print_int(uint64_t value) {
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

    uint64_t MAX_LENGTH = index; // Hold the length of the number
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

    for (int i = index - 1; i >= 0; i--) {  // For each char in the chars array
        serial_putc(chars[i]); // Print the char
    }
}

void serial_print_hex(uint64_t address, uint64_t digit_count) {
    serial_putc('0'); // Print "0x"
    serial_putc('x');
    
    for (int i = digit_count; i > 0; i--)  // For each digit (byte)...
    {
        address = address << 4 | (address >> (((digit_count / 2) * 8) - 4)); // Shift bytes left by 4
        int digit = address & 0xF; // address AND 0xF

        char c;

        // Get correct digit
        if (digit < 10) {
            c = '0' + digit;
        } else {
            c = 'A' + (digit - 10);
        }

        serial_putc(c); // Output character to serial port
    }
}