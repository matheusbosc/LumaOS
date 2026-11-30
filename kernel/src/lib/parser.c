/**
 * @file parser.c
 * @brief Parses flags and values from strings
 *
 * @author Matheus Boscariol
 * @since 19/11/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */
#include <lib/parser.h>
#include <stdbool.h>
#include <limits.h>
#include <lib/kstring.h>

/**
 * Find a flag and its associated value in a string
 * @param flag The flag to search for
 * @param str The string to search in
 * @param value If the flag is found, the value associated with it will be stored here
 * @return True if the flag was found, false otherwise
 */
static bool find_argument(const char *flag, const char *str, const char **value)
{
    if (!flag || !str || !*flag)
        return false;

    size_t flag_len = strlen(flag);

    *value = NULL;

    while (*str)
    {
        while (*str == ' ')
            str++;

        if (!*str)
            break;

        const char *start = str;
        const char *end = str;

        while (*end && *end != ' ')
            end++;

        const char *equals = start;

        while (equals < end && *equals != '=')
            equals++;

        size_t name_len = equals - start;

        if (name_len == flag_len)
        {
            size_t i;

            for (i = 0; i < flag_len; i++)
            {
                if (start[i] != flag[i])
                    break;
            }

            if (i == flag_len)
            {
                if (equals < end)
                    *value = equals + 1;

                return true;
            }
        }

        str = end;
    }

    return false;
}

bool parse_flag(const char *flag, const char *str)
{
    const char *value;

    return find_argument(flag, str, &value) && value == NULL;
}

bool parse_bool(const char *flag, const char *str)
{
    if (!flag || !str || !*flag)
        return false;

    size_t flag_len = strlen(flag);

    while (*str)
    {
        // Skip spaces between arguments.
        while (*str == ' ')
            str++;

        if (!*str)
            break;

        // Check whether this argument starts with the requested flag.
        if (strncmp(str, flag, flag_len) == 0)
        {
            const char *value = str + flag_len;

            // Flag without an explicit value.
            if (*value == '\0' || *value == ' ')
                return true;

            // Flag with an explicit value.
            if (*value == '=')
            {
                value++;

                if (strncmp(value, "true", 4) == 0 &&
                    (value[4] == '\0' || value[4] == ' '))
                    return true;

                if (strncmp(value, "false", 5) == 0 &&
                    (value[5] == '\0' || value[5] == ' '))
                    return false;

                return false;
            }
        }

        // Move to the next argument.
        while (*str && *str != ' ')
            str++;
    }

    return false;
}

long parse_int(const char *flag, const char *str)
{
    const char *value;

    if (!find_argument(flag, str, &value) || !value || !*value)
        return 0;

    bool negative = false;

    if (*value == '-')
    {
        negative = true;
        value++;
    }
    else if (*value == '+')
    {
        value++;
    }

    if (!*value || *value == ' ')
        return 0;

    unsigned long num = 0;
    unsigned long limit = negative
        ? (unsigned long)LONG_MAX + 1UL
        : (unsigned long)LONG_MAX;

    while (*value && *value != ' ')
    {
        if (*value < '0' || *value > '9')
            return 0;

        unsigned int digit = *value - '0';

        if (num > (limit - digit) / 10)
            return 0;

        num = num * 10 + digit;
        value++;
    }

    if (negative)
    {
        if (num == (unsigned long)LONG_MAX + 1UL)
            return LONG_MIN;

        return -(long)num;
    }

    return (long)num;
}

bool parse_string(const char *flag, const char *str, char *out, size_t out_size)
{
    if (!out || out_size == 0)
        return false;

    out[0] = '\0';

    const char *value;

    if (!find_argument(flag, str, &value) || !value || !*value)
        return false;

    size_t len = 0;

    while (value[len] && value[len] != ' ')
        len++;

    if (len >= out_size)
        return false;

    for (size_t i = 0; i < len; i++)
        out[i] = value[i];

    out[len] = '\0';

    return true;
}