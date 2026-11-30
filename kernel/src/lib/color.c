/**
 * @file color.c
 * @brief Color utilities
 *
 * @author Matheus Boscariol
 * @since 19/11/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */
#include <lib/color.h>

///
struct rgb get_rgb(uint8_t r, uint8_t g, uint8_t b) {
    struct rgb rgb;

    rgb.r = r;
    rgb.g = g;
    rgb.b = b;

    return rgb;
}

struct rgb add_rgb(struct rgb a, struct rgb b) {
    struct rgb rgb;

    rgb.r = (a.r + b.r > 255) ? 255 : a.r + b.r;
    rgb.g = (a.g + b.g > 255) ? 255 : a.g + b.g;
    rgb.b = (a.b + b.b > 255) ? 255 : a.b + b.b;

    return rgb;
}

struct rgb sub_rgb(struct rgb a, struct rgb b) {
    struct rgb rgb;

    rgb.r = (a.r < b.r) ? 0 : a.r - b.r;
    rgb.g = (a.g < b.g) ? 0 : a.g - b.g;
    rgb.b = (a.b < b.b) ? 0 : a.b - b.b;

    return rgb;
}