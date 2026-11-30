/**
 * @file kstring.c
 * @brief Utilities for memory and string operations
 *
 * @author Matheus Boscariol
 * @since 30/10/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */
#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <lib/kstring.h>

void* memcpy(void* dest, const void* src, size_t n) {
    uint8_t* d = (uint8_t*)dest;
    const uint8_t* s = (const uint8_t*)src;

    if (s < d+n && d < s+n)
        return dest;

    asm volatile ("rep movsb" : "+D"(d), "+S"(s), "+c"(n) : : "memory");

    return dest;
}

void* memmove(void* dest, const void* src, size_t n) {
    uint8_t* d = (uint8_t*)dest;
    const uint8_t* s = (const uint8_t*)src;

    if (d < s) {
        // Copy start -> end
        asm volatile ("rep movsb" : "+D"(d), "+S"(s), "+c"(n) : : "memory");

    } else {
        // Copy end -> start
        for (size_t i = n; i > 0; i--) {
            d[i-1] = s[i-1];
        }
    }

    return dest;
}

void* memset(void* dest, int c, size_t n) {
    uint8_t* d = (uint8_t*)dest;

    asm volatile ("rep stosb" : "+D"(d), "+a"(c), "+c"(n) : : "memory");

    return dest;
}

int memcmp(const void* a, const void* b, const size_t n) {
    const uint8_t* int_a = (uint8_t*)a;
    const uint8_t* int_b = (uint8_t*)b;

    for (size_t i = 0; i < n; i++) {
        if (int_a[i] < int_b[i])
            return -1;
        else if (int_a[i] > int_b[i])
            return 1;
    }

    return 0;
}

int strcmp(const char *s1, const char *s2)
{
    while (*s1 && (*s1 == *s2))
    {
        s1++;
        s2++;
    }

    return (unsigned char)*s1 - (unsigned char)*s2;
}

int strncmp(const char *s1, const char *s2, size_t n)
{
    while (n && *s1 && (*s1 == *s2))
    {
        s1++;
        s2++;
        n--;
    }

    if (n == 0)
        return 0;

    return (unsigned char)*s1 - (unsigned char)*s2;
}

size_t strlen(const char *str) {
    size_t index = 1;

    while (true) {
        if (str[index-1] == '\0') {
            index--;
            break;
        }

        index++;
    }

    return index;
}

char* strcat(char *str1, const char *str2) {
    const size_t str1_len = strlen(str1);
    const size_t str2_len = strlen(str2);

    for (size_t i = str1_len; i < str1_len+str2_len; i++) {
        str1[i] = str2[i - str1_len];
    }

    str1[str1_len + str2_len] = '\0';

    return str1;
}

char* int_to_str(const uint64_t value, char *buff) {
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

    for (int i = index - 1; i >= 0; i--) { // For each char in chars
        buff[MAX_LENGTH - i - 1] = chars[i]; // Add the char to the end of the string, but leaving space for the null terminator
    }

    buff[MAX_LENGTH] = '\0'; // Add the null terminator

    return buff;
}

void int_to_hex_str(const unsigned long long value, char *buff, const uint8_t char_limit) {
    unsigned long long next = value;  // Holds the next value to calculate
    uint64_t index = 0;  // Holds how many characters have been calculated

    // CALCULATE LENGTH
    while (next != 0) { // Loop until the next value is 0, so the number is done
        next /= 10;     // move the decimal point over by one to the left
        index++;        // continue, increase length counter
    }

    // If the value started as 0, set the length to 1
    if (value == 0)
        index = 1;

    const uint64_t length = char_limit;
    char chars[length];

    next = value; // Reset next value
    index = 0;    // Reset the index

    while (next != 0) {
        const char *digits = "0123456789abcdef";
        if (index >= length)  // Check if the index passed the length
            break; // Stop the loop if so
        
        chars[index] = digits[next % 16]; // Set the digit to the correct digit based on the remainder

        next /= 16; // move the decimal, using lossy division
        index++;
    }

    if (value == 0) {    // If the number started as one
        chars[0] = '0';  // set the character in chars to 0
        index = 1;       // set index to 1
    }

    for (int i = index - 1; i >= 0; i--) { // For each char in chars backwards, add it to the buffer
        buff[index - (i + 1)] = chars[i];
    }

    buff[index] = '0x0';
}