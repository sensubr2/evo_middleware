/*
 * Copyright (c) NDS Limited 2012
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

#include <stdint.h>

#include "bitops.h"

/** Helper macro to identify the position of set bits
 *
 * This macro checks a value (v) for a mask.
 *
 * If a bit in the mask is set in v, the inverse of the mask is
 * cleared from v.
 *
 * If a bit in the mask is not set in v, the counter n is incremented
 * by i.
 */
#define CHECK_CLEAR_INV_ELSE_INC(v,mask,n,i) \
    do {                                     \
        if ((v) & (mask)) { (v) &= (mask); } \
        else { (n) += (i); }                 \
    } while(0)

/** Helper macro to identify the position of set bits
 *
 * This macro checks a value (v) for a mask.
 *
 * If a bit in the mask is set in v, the inverse of the mask is
 * cleared from v and the counter n is incremented by i.
 */
#define CHECK_CLEAR_INV_AND_INC(v,mask,n,i)                     \
    do {                                                        \
        if ((v) & (mask)) { (n) += (i); (v) &= (mask); }        \
    } while(0)

/* Do a binary search to locate the offset of the least significant
 * bit which is set.
 *
 * If the input value is zero, return 32 immediately.
 *
 * If a bit is not set in the lowest 16 bits, then the lowest possible
 * set bit is in position 16. If a bit is set in the lowest 16 bits,
 * then mask off the upper 16 bits so they do not affect the subsequent
 * tests.
 *
 * If a bit is not set in the lowest 8 bits of each byte pair, then
 * the lowest possible set bit is 8 positions higher. If a bit is set
 * in the lowest 8 bits of a byte pair, then mask off the upper 8 bits
 * of the byte pairs so they do not affect the subsequent tests.
 *
 * If a bit is not set in the lowest 4 bits of each byte, then the
 * lowest possible set bit is 4 positions higher. If a bit is set in
 * the lowest 4 bits of either byte, then mask off the upper 4 bits of
 * each byte so they do not affect the subsequent tests.
 *
 * If a bit is not set in the lowest 2 bits of each nibble, then the
 * lowest possible set bit is 2 positions higher. If a bit is set in
 * the lowest 2 bits of either nibble, then mask off the upper 2 bits
 * of each nibble so they do not affect the subsequent tests.
 *
 * If the lowest bit is not set in each pair of bits, then the lowest
 * possible set bit is 1 position higher. We don't bother to clear any
 * bits, because we now have the result.
 */
int get_ls_set_bit_32(uint32_t v)
{
    /* At any stage this contains the lowest bit that could possibly
     * be set. */
    int n = 0;

    if (v)
    {
        CHECK_CLEAR_INV_ELSE_INC(v, 0x0000FFFFu, n, 16);
        CHECK_CLEAR_INV_ELSE_INC(v, 0x00FF00FFu, n, 8);
        CHECK_CLEAR_INV_ELSE_INC(v, 0x0F0F0F0Fu, n, 4);
        CHECK_CLEAR_INV_ELSE_INC(v, 0x33333333u, n, 2);

        if (!(v & 0x55555555u))
        {
            n += 1;
        }
    }
    else
    {
        n = 32;
    }

    return n;
}

/* Do a binary search to locate the offset of the least significant
 * bit which is set.
 *
 * If the input value is zero, return 16 immediately.
 *
 * If a bit is not set in the lowest 8 bits, then the lowest possible
 * set bit is in position 8. If a bit is set in the lowest 8 bits,
 * then mask off the upper 8 bits so they do not affect the subsequent
 * tests.
 *
 * If a bit is not set in the lowest 4 bits of each byte, then the
 * lowest possible set bit is 4 positions higher. If a bit is set in
 * the lowest 4 bits of either byte, then mask off the upper 4 bits of
 * each byte so they do not affect the subsequent tests.
 *
 * If a bit is not set in the lowest 2 bits of each nibble, then the
 * lowest possible set bit is 2 positions higher. If a bit is set in
 * the lowest 2 bits of either nibble, then mask off the upper 2 bits
 * of each nibble so they do not affect the subsequent tests.
 *
 * If the lowest bit is not set in each pair of bits, then the lowest
 * possible set bit is 1 position higher. We don't bother to clear any
 * bits, because we now have the result.
 */
int get_ls_set_bit_16(uint16_t v)
{
    /* At any stage this contains the lowest bit that could possibly
     * be set. */
    int n = 0;

    if (v)
    {
        CHECK_CLEAR_INV_ELSE_INC(v, 0x00FFu, n, 8);
        CHECK_CLEAR_INV_ELSE_INC(v, 0x0F0Fu, n, 4);
        CHECK_CLEAR_INV_ELSE_INC(v, 0x3333u, n, 2);

        if (!(v & 0x5555u))
        {
            n += 1;
        }
    }
    else
    {
        n = 16;
    }

    return n;
}


/* Do a binary search to locate the offset of the most significant
 * bit which is set.
 *
 * If the input value is zero, return 32 immediately.
 *
 * If a bit is set in the upper 16 bits, then the bit is in position
 * 16 or higher. Mask off the lower 16 bits so they do not affect the
 * subsequent tests.
 *
 * If a bit is set in the upper 8 bits of either byte pair, then the
 * bit is in 8 positions higher. Mask off the lower 8 bits of each
 * byte pair so they do not affect the subsequent tests.
 *
 * If a bit is set in the upper 4 bits of each byte, then the bit is 4
 * positions higher. Mask off the lower 4 bits of each byte so they do
 * not affect the subsequent tests.
 *
 * If a bit is set in the upper 2 bits of each nibble, then the bit is
 * 2 positions higher. Mask of the lower 2 bits of each nibble so they
 * do not affect the subsequent tests.
 *
 * If the upper bit is set in each pair of bits, then the most
 * significant bit is 1 position higher. We don't bother to clear any
 * bits, because we now have the result.
 */
int get_ms_set_bit_32(uint32_t v)
{
    int n = 0;

    if (v)
    {
        CHECK_CLEAR_INV_AND_INC(v, 0xFFFF0000u, n, 16);
        CHECK_CLEAR_INV_AND_INC(v, 0xFF00FF00u, n, 8);
        CHECK_CLEAR_INV_AND_INC(v, 0xF0F0F0F0u, n, 4);
        CHECK_CLEAR_INV_AND_INC(v, 0xCCCCCCCCu, n, 2);

        if ((v & 0xAAAAAAAAu))
        {
            n += 1;
        }
    }
    else
    {
        n = 32;
    }

    return n;
}

/* Do a binary search to locate the offset of the most significant
 * bit which is set.
 *
 * If the input value is zero, return 16 immediately.
 *
 * If a bit is set in the upper 8 bits, then the bit is in position 8
 * or higher. Mask off the lower 8 bits so they do not affect the
 * subsequent tests.
 *
 * If a bit is set in the upper 4 bits of each byte, then the bit is 4
 * positions higher. Mask off the lower 4 bits of each byte so they do
 * not affect the subsequent tests.
 *
 * If a bit is set in the upper 2 bits of each nibble, then the bit is
 * 2 positions higher. Mask of the lower 2 bits of each nibble so they
 * do not affect the subsequent tests.
 *
 * If the upper bit is set in each pair of bits, then the most
 * significant bit is 1 position higher. We don't bother to clear any
 * bits, because we now have the result.
 */
int get_ms_set_bit_16(uint16_t v)
{
    int n = 0;

    if (v)
    {
        CHECK_CLEAR_INV_AND_INC(v, 0xFF00u, n, 8);
        CHECK_CLEAR_INV_AND_INC(v, 0xF0F0u, n, 4);
        CHECK_CLEAR_INV_AND_INC(v, 0xCCCCu, n, 2);

        if ((v & 0xAAAAu))
        {
            n += 1;
        }
    }
    else
    {
        n = 16;
    }

    return n;
}
