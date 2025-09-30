/*
 * Copyright (c) NDS Limited 2011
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
 *
 */

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "ums_diag.h"
#include "ums_common_priv.h"
#include "ums_mem.h"

#include "ums_bit_array.h"

typedef uint32_t BIT_ELEMENT;

#define BITS_PER_ELEMENT (sizeof(BIT_ELEMENT) * 8u)

#define NR_ELEMENTS_REQUIRED(largest_value) ((((largest_value) +   \
                             BITS_PER_ELEMENT) / BITS_PER_ELEMENT))

/* Extracts the value in the nibble starting from bit n_index. */
#define GET_NIBBLE_VALUE(v, n_idx) (uint32_t)(((v) >> (uint32_t)(n_idx)) & 0xFu)

/* The number of set bits in each index value */
static const uint8_t f_nibble_table[16] = {
                                                0u, 1u, 1u, 2u,
                                                1u, 2u, 2u, 3u,
                                                1u, 2u, 2u, 3u,
                                                2u, 3u, 3u, 4u
                                            };

/** structure to hold bit array */
struct bit_array
{
    uint32_t largest_value;
    BIT_ELEMENT *array;
};

struct bit_array *UMS_BITARRAY_Alloc(uint32_t largest_value)
{
    struct bit_array *ba;

    ba = UMS_SV_alloc(sizeof(*ba));
    if (ba != NULL)
    {
        ba->largest_value = largest_value;
        ba->array = UMS_SV_calloc((size_t)(NR_ELEMENTS_REQUIRED(largest_value)),
                                  sizeof(BIT_ELEMENT));
        if (ba->array == NULL)
        {
            (void)UMS_SV_free(ba);
            ba = NULL;
        }
    }

    return ba;
}

void UMS_BITARRAY_Free(struct bit_array *ba)
{
    (void)UMS_SV_free(ba->array);
    (void)UMS_SV_free(ba);

    return;
}

void UMS_BITARRAY_SetBits(struct bit_array *ba,
                          const uint32_t *bit_indices,
                          size_t n_bits)
{
    size_t i;

    UMS_DECLARE_FN();

    NON_CONST(ba);

    for (i = 0u ; i < n_bits ; i++)
    {
        if (bit_indices[i] <= ba->largest_value)
        {
            uint32_t idx = bit_indices[i] / BITS_PER_ELEMENT;
            uint32_t bit = bit_indices[i] % BITS_PER_ELEMENT;

            ba->array[idx] |= (1UL << bit);
        }
        else
        {
            UMS_LOG_ERROR(("bit value is %u, cannot not be greater than %u",
                           bit_indices[i],
                           ba->largest_value));
        }
    }

    return;
}

void UMS_BITARRAY_UnSetBits(struct bit_array *ba,
                            const uint32_t *bit_indices,
                            size_t n_bits)
{
    size_t i;

    UMS_DECLARE_FN();

    NON_CONST(ba);

    for (i = 0u ; i < n_bits ; i++)
    {
        if (bit_indices[i] <= ba->largest_value)
        {
            uint32_t idx = bit_indices[i] / BITS_PER_ELEMENT;
            uint32_t bit = bit_indices[i] % BITS_PER_ELEMENT;

            ba->array[idx] &= ~(1UL << bit);
        }
        else
        {
            UMS_LOG_ERROR(("bit value is %u, cannot not be greater than %u",
                           bit_indices[i],
                           ba->largest_value));
        }
    }

    return;
}

void UMS_BITARRAY_SetBit(struct bit_array *ba, uint32_t bit_value)
{
    UMS_DECLARE_FN();

    NON_CONST(ba);

    if (bit_value <= ba->largest_value)
    {
        uint32_t idx = bit_value / BITS_PER_ELEMENT;
        uint32_t bit = bit_value % BITS_PER_ELEMENT;

        ba->array[idx] |= (1UL << bit);
    }
    else
    {
        UMS_LOG_ERROR(("bit value is %u, cannot not be greater than %u",
                       bit_value,
                       ba->largest_value));
    }

    return;
}

void UMS_BITARRAY_UnSetBit(struct bit_array *ba, uint32_t bit_value)
{
    UMS_DECLARE_FN();

    NON_CONST(ba);

    if (bit_value <= ba->largest_value)
    {
        uint32_t idx = bit_value / BITS_PER_ELEMENT;
        uint32_t bit = bit_value % BITS_PER_ELEMENT;

        ba->array[idx] &= ~(1UL << bit);
    }
    else
    {
        UMS_LOG_ERROR(("bit value is %u, cannot not be greater than %u",
                       bit_value,
                       ba->largest_value));
    }

    return;
}

bool UMS_BITARRAY_CheckBit(const struct bit_array *ba, uint32_t bit_value)
{
    bool retval = false;

    UMS_DECLARE_FN();

    if (bit_value <= ba->largest_value)
    {
        uint32_t idx = bit_value / BITS_PER_ELEMENT;
        uint32_t bit = bit_value % BITS_PER_ELEMENT;

        retval = ((ba->array[idx] & (1UL << bit)) == (1UL << bit));
    }
    else
    {
        UMS_LOG_ERROR(("bit value is %u, cannot not be greater than %u",
                       bit_value,
                       ba->largest_value));
    }

    return retval;
}

void UMS_BITARRAY_BitwiseOREquals(const struct bit_array *a,
                                  const struct bit_array *b,
                                  struct bit_array *out)
{
    UMS_DECLARE_FN();

    NON_CONST(out);

    if ((a->largest_value == out->largest_value) &&
        (b->largest_value == out->largest_value))
    {
        size_t max_idx = (size_t)(NR_ELEMENTS_REQUIRED(out->largest_value));
        size_t i;

        for (i = 0u; i < max_idx; i++)
        {
            out->array[i] = a->array[i] | b->array[i];
        }
    }
    else
    {
        UMS_LOG_ERROR(("bit array size mismatch: a is %u, b is %u, out is %u",
                       a->largest_value,
                       b->largest_value,
                       out->largest_value));
    }

    return;
}

void UMS_BITARRAY_BitwiseANDEquals(const struct bit_array *a,
                                   const struct bit_array *b,
                                   struct bit_array *out)
{
    UMS_DECLARE_FN();

    NON_CONST(out);

    if ((a->largest_value == out->largest_value) &&
        (b->largest_value == out->largest_value))
    {
        size_t max_idx = (size_t)(NR_ELEMENTS_REQUIRED(out->largest_value));
        size_t i;

        for (i = 0u; i < max_idx; i++)
        {
            out->array[i] = a->array[i] & b->array[i];
        }
    }
    else
    {
        UMS_LOG_ERROR(("bit array size mismatch: a is %u, b is %u, out is %u",
                       a->largest_value,
                       b->largest_value,
                       out->largest_value));
    }

    return;
}

void UMS_BITARRAY_SetAllBits(struct bit_array *ba)
{
    size_t mem_size = (size_t)(NR_ELEMENTS_REQUIRED(ba->largest_value) *
                               sizeof(BIT_ELEMENT));
    uint32_t top_bit = ba->largest_value % BITS_PER_ELEMENT;

    NON_CONST(ba);

    memset(ba->array, 0xFF, mem_size);

    /* If most significant bit in the largest value is not bit-31, then we need
     * to clear all bits higher than most significant bit in the largest value.
     */
    if (top_bit != (BITS_PER_ELEMENT - 1u))
    {
        uint32_t idx = ba->largest_value / BITS_PER_ELEMENT;
        uint32_t ms_element_value = ((uint32_t)1 << (top_bit + 1u)) - 1u;

        /* Clear all bits higher than MSB. */
        ba->array[idx] = ms_element_value;
    }

    return;
}

void UMS_BITARRAY_UnSetAllBits(struct bit_array *ba)
{
    size_t mem_size = (size_t)(NR_ELEMENTS_REQUIRED(ba->largest_value) *
                               sizeof(BIT_ELEMENT));
    NON_CONST(ba);

    memset(ba->array, 0x00, mem_size);
}

uint32_t UMS_BITARRAY_GetLargestValue(const struct bit_array *ba)
{
    return (ba->largest_value);
}

uint32_t UMS_BITARRAY_CountBits(const struct bit_array *ba)
{
    uint32_t num_bits = 0u;
    uint32_t num_elems = 0u;

    /* Count number of elements, then in each element count number of set
     * bits.
     */
    num_elems += NR_ELEMENTS_REQUIRED(ba->largest_value);

    while (num_elems != 0u)
    {
        uint32_t value = ba->array[--num_elems];

        if (value)
        {
            num_bits += f_nibble_table[GET_NIBBLE_VALUE(value, 0)];
            num_bits += f_nibble_table[GET_NIBBLE_VALUE(value, 4)];
            num_bits += f_nibble_table[GET_NIBBLE_VALUE(value, 8)];
            num_bits += f_nibble_table[GET_NIBBLE_VALUE(value, 12)];
            num_bits += f_nibble_table[GET_NIBBLE_VALUE(value, 16)];
            num_bits += f_nibble_table[GET_NIBBLE_VALUE(value, 20)];
            num_bits += f_nibble_table[GET_NIBBLE_VALUE(value, 24)];
            num_bits += f_nibble_table[GET_NIBBLE_VALUE(value, 28)];
        }
    }

    return num_bits;
}

