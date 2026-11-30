/**
 * @file tools.h
 * @brief Extra kernel utilities
 *
 * @author Matheus Boscariol
 * @since 15/11/2026
 * @copyright (c) 2026 Matheus Boscariol. Licensed under GNU AGPL-3.0.
 */
#ifndef KERNEL_KERNEL_TOOLS_H
#define KERNEL_KERNEL_TOOLS_H

#define ROR(x,y) (((unsigned)(x) >> (y)) | ((unsigned)(x) << (32 - (y))))
#define ROL(x,y) (((unsigned)(x) << (y)) | ((unsigned)(x) >> (32 - (y))))

/**
 * Rotates a 32-bit value right by a specified number of bits
 * @param x The value to rotate
 * @param y The number of bits to rotate by
 * @return The rotated value
 */
static inline unsigned ror(const unsigned x, const unsigned y)
{
    return ROR(x, y);
}

/**
 * Rotates a 32-bit value left by a specified number of bits
 * @param x The value to rotate
 * @param y The number of bits to rotate by
 * @return The rotated value
 */
static inline unsigned rol(const unsigned x, const unsigned y)
{
    return ROL(x, y);
}

#endif