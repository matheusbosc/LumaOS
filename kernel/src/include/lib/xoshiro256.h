/**
 * @file xoshiro256.h
 * @brief Pseudorandom number generator based on the Xoshiro256** algorithm.
 *
 * Based on the original implementation by David Blackman and Sebastiano Vigna:
 * https://prng.di.unimi.it/xoshiro256starstar.c
 *
 * Ported to freestanding C by Matheus Boscariol.
 *
 * @author David Blackman (original implementation)
 * @author Sebastiano Vigna (original implementation)
 * @author Matheus Boscariol (freestanding port)
 * @date 2018
 * @copyright Released under Public Domain.
 */

#ifndef KERNEL_LIB_XOSHIRO256_H
#define KERNEL_LIB_XOSHIRO256_H

#include <stdint.h>

typedef struct
{
    uint64_t s[4];
} xoshiro256ss_t;

// SplitMix64 seed generator
static inline uint64_t splitmix64(uint64_t *x)
{
    uint64_t z = (*x += 0x9e3779b97f4a7c15ULL);

    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;

    return z ^ (z >> 31);
}

// Initialize the PRNG with a seed
static inline void xoshiro256ss_init(xoshiro256ss_t *rng, uint64_t seed)
{
    rng->s[0] = splitmix64(&seed);
    rng->s[1] = splitmix64(&seed);
    rng->s[2] = splitmix64(&seed);
    rng->s[3] = splitmix64(&seed);
}

// Rotate left
static inline uint64_t rotl64(uint64_t x, int k)
{
    return (x << k) | (x >> (64 - k));
}

// Generate the next pseudorandom number
static inline uint64_t xoshiro256ss_next(xoshiro256ss_t *rng)
{
    uint64_t result = rotl64(rng->s[1] * 5, 7) * 9;
    uint64_t t = rng->s[1] << 17;

    rng->s[2] ^= rng->s[0];
    rng->s[3] ^= rng->s[1];
    rng->s[1] ^= rng->s[2];
    rng->s[0] ^= rng->s[3];
    rng->s[2] ^= t;
    rng->s[3] = rotl64(rng->s[3], 45);

    return result;
}

#endif
