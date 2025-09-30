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
 */

#include <string.h>
#include <stdint.h>
#include <stdbool.h>

#include "CUnit.h"

#include "system_common.h"

#include "ums_test.h"
#include "profile_cfg.h"
#include "timeutils.h"
#include "ums_bit_array.h"
#include "ums.h"


/* Maximum number of bits in a bit array. */
#define BIT_ARRAY_MAX_BITS    (315u)

/* Mimum number of bit arrays. */
#define MAX_BIT_ARRAYS  (BIT_ARRAY_MAX_BITS)

static int start_UMS(void)
{
    int retval = 1;

    if (set_profile(DEFAULT_CFG) == 0)
    {
        if(SYSTEM_STATUS_IS_OK(UMS_Init(NULL)))
	 {
            retval = 0;
	 }
    }

    return retval;
}

static int stop_UMS(void)
{
    int retval = 1;

    if(SYSTEM_STATUS_IS_OK(UMS_Term()))
    {
        retval = 0;
    }

    return retval;
}

static void test_alloc_free(void)
{
    struct bit_array *array = UMS_BITARRAY_Alloc(256u);

    CU_ASSERT(array != NULL);

    UMS_BITARRAY_Free(array);
}

static bool test_set_bit_x(uint32_t x)
{
    struct bit_array *array = UMS_BITARRAY_Alloc(x);
    uint32_t i;
    bool retval = true;

    CU_ASSERT_FATAL(array != NULL);

    UMS_BITARRAY_SetBits(array, &x, 1u);

    for (i = 0u; (i <= x) && (retval == true); i++)
    {
        if (i == x)
        {
            retval = UMS_BITARRAY_CheckBit(array, i);
        }
        else
        {
            retval = !UMS_BITARRAY_CheckBit(array, i);
        }
    }

    UMS_BITARRAY_Free(array);

    return retval;
}

static bool test_set_single_bit_x(uint32_t x)
{
    struct bit_array *array = UMS_BITARRAY_Alloc(x);
    uint32_t i;
    bool retval = true;

    CU_ASSERT_FATAL(array != NULL);

    UMS_BITARRAY_SetBit(array, x);

    for (i = 0u; (i <= x) && (retval == true); i++)
    {
        if (i == x)
        {
            retval = UMS_BITARRAY_CheckBit(array, i);
        }
        else
        {
            retval = !UMS_BITARRAY_CheckBit(array, i);
        }
    }

    UMS_BITARRAY_Free(array);

    return retval;
}

static void test_set_bit_1(void)
{
    CU_ASSERT(test_set_bit_x(1u));
    CU_ASSERT(test_set_single_bit_x(1u));
}

static void test_set_bit_4(void)
{
    CU_ASSERT(test_set_bit_x(4u));
    CU_ASSERT(test_set_single_bit_x(4u));
}

static void test_set_bit_15(void)
{
    CU_ASSERT(test_set_bit_x(15u));
    CU_ASSERT(test_set_single_bit_x(15u));
}

static void test_set_bit_16(void)
{
    CU_ASSERT(test_set_bit_x(16u));
    CU_ASSERT(test_set_single_bit_x(16u));
}

static void test_set_bit_22(void)
{
    CU_ASSERT(test_set_bit_x(22u));
    CU_ASSERT(test_set_single_bit_x(22u));
}

static void test_set_bit_31(void)
{
    CU_ASSERT(test_set_bit_x(31u));
    CU_ASSERT(test_set_single_bit_x(31u));
}

static void test_set_bit_32(void)
{
    CU_ASSERT(test_set_bit_x(32u));
    CU_ASSERT(test_set_single_bit_x(32u));
}

static void test_set_bit_33(void)
{
    CU_ASSERT(test_set_bit_x(33u));
    CU_ASSERT(test_set_single_bit_x(33u));
}

static void test_set_bit_60(void)
{
    CU_ASSERT(test_set_bit_x(60u));
    CU_ASSERT(test_set_single_bit_x(60u));
}

static void test_set_bit_256(void)
{
    CU_ASSERT(test_set_bit_x(256u));
    CU_ASSERT(test_set_single_bit_x(256u));
}

static void test_set_bit_511(void)
{
    CU_ASSERT(test_set_bit_x(511u));
    CU_ASSERT(test_set_single_bit_x(511u));
}

static void test_set_bit_512(void)
{
    CU_ASSERT(test_set_bit_x(512u));
    CU_ASSERT(test_set_single_bit_x(512u));
}

static void test_set_bit_513(void)
{
    CU_ASSERT(test_set_bit_x(513u));
    CU_ASSERT(test_set_single_bit_x(513u));
}


static void test_set_multiple_bits_set(void)
{
    struct bit_array *array = UMS_BITARRAY_Alloc(15u);

    uint32_t set_bits[] = {2u,4u,5u,14u,15u};

    CU_ASSERT_FATAL(array != NULL);

    UMS_BITARRAY_SetBits(array, set_bits, ARRAY_SIZE(set_bits));

    CU_ASSERT(!UMS_BITARRAY_CheckBit(array, 0u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(array, 1u));
    CU_ASSERT(UMS_BITARRAY_CheckBit(array, 2u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(array, 3u));
    CU_ASSERT(UMS_BITARRAY_CheckBit(array, 4u));
    CU_ASSERT(UMS_BITARRAY_CheckBit(array, 5u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(array, 6u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(array, 7u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(array, 8u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(array, 9u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(array, 10u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(array, 11u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(array, 12u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(array, 13u));
    CU_ASSERT(UMS_BITARRAY_CheckBit(array, 14u));
    CU_ASSERT(UMS_BITARRAY_CheckBit(array, 15u));

    UMS_BITARRAY_Free(array);

}

static void test_set_unset_multiple_bits_set(void)
{
    struct bit_array *array = UMS_BITARRAY_Alloc(15u);

    uint32_t set_bits[] = {2u,4u,5u,14u,15u};
    uint32_t unset_bits[] = {4u,14u};

    CU_ASSERT_FATAL(array != NULL);

    UMS_BITARRAY_SetBits(array, set_bits, ARRAY_SIZE(set_bits));

    UMS_BITARRAY_UnSetBits(array, unset_bits, ARRAY_SIZE(unset_bits));

    CU_ASSERT(UMS_BITARRAY_CheckBit(array, 2u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(array, 4u));
    CU_ASSERT(UMS_BITARRAY_CheckBit(array, 5u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(array, 14u));
    CU_ASSERT(UMS_BITARRAY_CheckBit(array, 15u));

    UMS_BITARRAY_UnSetBit(array, 2u);

    CU_ASSERT(!UMS_BITARRAY_CheckBit(array, 2u));
    CU_ASSERT(UMS_BITARRAY_CheckBit(array, 5u));
    CU_ASSERT(UMS_BITARRAY_CheckBit(array, 15u));

    UMS_BITARRAY_UnSetBit(array, 5u);

    CU_ASSERT(!UMS_BITARRAY_CheckBit(array, 5u));
    CU_ASSERT(UMS_BITARRAY_CheckBit(array, 15u));

    UMS_BITARRAY_UnSetBit(array, 15u);

    CU_ASSERT(!UMS_BITARRAY_CheckBit(array, 2u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(array, 4u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(array, 5u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(array, 14u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(array, 15u));

    UMS_BITARRAY_Free(array);
}

static void test_bitwise_or(void)
{
    struct bit_array *a = UMS_BITARRAY_Alloc(16u);
    struct bit_array *b = UMS_BITARRAY_Alloc(16u);
    struct bit_array *c = UMS_BITARRAY_Alloc(16u);

    uint32_t set_bits_a[] = {2u,4u};
    uint32_t set_bits_b[] = {5u,14u,15u};

    CU_ASSERT_FATAL(a != NULL);
    CU_ASSERT_FATAL(b != NULL);
    CU_ASSERT_FATAL(c != NULL);

    UMS_BITARRAY_SetBits(a, set_bits_a, ARRAY_SIZE(set_bits_a));
    UMS_BITARRAY_SetBits(b, set_bits_b, ARRAY_SIZE(set_bits_b));

    UMS_BITARRAY_BitwiseOREquals(a, b, c);

    CU_ASSERT(UMS_BITARRAY_CheckBit(c, 2u));
    CU_ASSERT(UMS_BITARRAY_CheckBit(c, 4u));
    CU_ASSERT(UMS_BITARRAY_CheckBit(c, 5u));
    CU_ASSERT(UMS_BITARRAY_CheckBit(c, 14u));
    CU_ASSERT(UMS_BITARRAY_CheckBit(c, 15u));

    UMS_BITARRAY_Free(a);
    UMS_BITARRAY_Free(b);
    UMS_BITARRAY_Free(c);
}

static void test_bitwise_and(void)
{
    struct bit_array *a = UMS_BITARRAY_Alloc(35u);
    struct bit_array *b = UMS_BITARRAY_Alloc(35u);
    struct bit_array *c = UMS_BITARRAY_Alloc(35u);

    uint32_t set_bits_a[] = {2u,4u,5u,14u,15u,32u,35u};
    uint32_t set_bits_b[] = {2u,5u,32u,35u};

    CU_ASSERT_FATAL(a != NULL);
    CU_ASSERT_FATAL(b != NULL);
    CU_ASSERT_FATAL(c != NULL);

    UMS_BITARRAY_SetBits(a, set_bits_a, ARRAY_SIZE(set_bits_a));
    UMS_BITARRAY_SetBits(b, set_bits_b, ARRAY_SIZE(set_bits_b));

    UMS_BITARRAY_BitwiseANDEquals(a, b, c);

    CU_ASSERT(UMS_BITARRAY_CheckBit(c, 2u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(c, 4u));
    CU_ASSERT(UMS_BITARRAY_CheckBit(c, 5u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(c, 14u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(c, 15u));
    CU_ASSERT(UMS_BITARRAY_CheckBit(c, 32u));
    CU_ASSERT(UMS_BITARRAY_CheckBit(c, 35u));

    UMS_BITARRAY_Free(a);
    UMS_BITARRAY_Free(b);
    UMS_BITARRAY_Free(c);
}

static void test_bit_invalid(void)
{
    struct bit_array *a = UMS_BITARRAY_Alloc(35u);
    struct bit_array *b = UMS_BITARRAY_Alloc(35u);
    struct bit_array *c = UMS_BITARRAY_Alloc(36u);

    uint32_t set_bits_a[] = {2u,4u,5u,14u,36u,15u,32u,35u};
    uint32_t set_bits_b[] = {2u,6u,31u,35u};

    CU_ASSERT_FATAL(a != NULL);
    CU_ASSERT_FATAL(b != NULL);
    CU_ASSERT_FATAL(c != NULL);

    UMS_BITARRAY_SetBits(a, set_bits_a, ARRAY_SIZE(set_bits_a));

    CU_ASSERT(UMS_BITARRAY_CheckBit(a, 2u));
    CU_ASSERT(UMS_BITARRAY_CheckBit(a, 4u));
    CU_ASSERT(UMS_BITARRAY_CheckBit(a, 5u));
    CU_ASSERT(UMS_BITARRAY_CheckBit(a, 14u));
    CU_ASSERT(UMS_BITARRAY_CheckBit(a, 15u));
    CU_ASSERT(UMS_BITARRAY_CheckBit(a, 32u));
    CU_ASSERT(UMS_BITARRAY_CheckBit(a, 35u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(a, 36u));

    UMS_BITARRAY_SetBit(a, 36u); /* test for an out of range bit value */
    CU_ASSERT(!UMS_BITARRAY_CheckBit(a, 36u));

    UMS_BITARRAY_UnSetBits(a, set_bits_a, ARRAY_SIZE(set_bits_a));

    CU_ASSERT(!UMS_BITARRAY_CheckBit(a, 2u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(a, 4u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(a, 5u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(a, 14u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(a, 15u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(a, 32u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(a, 35u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(a, 36u));

    UMS_BITARRAY_UnSetBit(a, 36u); /* test for an out of range bit value */
    CU_ASSERT(!UMS_BITARRAY_CheckBit(a, 36u));

    UMS_BITARRAY_SetBits(a, set_bits_a, ARRAY_SIZE(set_bits_a));
    UMS_BITARRAY_SetBits(b, set_bits_b, ARRAY_SIZE(set_bits_b));

    UMS_BITARRAY_BitwiseOREquals(a, b, c);

    CU_ASSERT(!UMS_BITARRAY_CheckBit(c, 2u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(c, 4u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(c, 5u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(c, 6u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(c, 14u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(c, 15u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(c, 31u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(c, 32u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(c, 35u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(c, 36u));

    UMS_BITARRAY_BitwiseANDEquals(a, b, c);

    CU_ASSERT(!UMS_BITARRAY_CheckBit(c, 2u));
    CU_ASSERT(!UMS_BITARRAY_CheckBit(c, 35u));

    UMS_BITARRAY_Free(a);
    UMS_BITARRAY_Free(b);
    UMS_BITARRAY_Free(c);
}

static void test_set_all_bits(void)
{
    struct bit_array *a = UMS_BITARRAY_Alloc(64u);
    uint32_t i = 0u;

    CU_ASSERT_FATAL(a != NULL);

    UMS_BITARRAY_SetAllBits(a);

    for (i = 0u; i < 64u; i++)
    {
        CU_ASSERT(UMS_BITARRAY_CheckBit(a, i));
    }

    UMS_BITARRAY_Free(a);
}

static void test_unset_all_bits(void)
{
    struct bit_array *a = UMS_BITARRAY_Alloc(64u);
    uint32_t i = 0u;

    CU_ASSERT_FATAL(a != NULL);

    UMS_BITARRAY_SetAllBits(a);

    for (i = 0u; i < 64u; i++)
    {
        CU_ASSERT_EQUAL(UMS_BITARRAY_CheckBit(a, i), true);
    }

    UMS_BITARRAY_UnSetAllBits(a);

    for (i = 0u; i < 64u; i++)
    {
        CU_ASSERT_EQUAL(UMS_BITARRAY_CheckBit(a, i), false);
    }

    UMS_BITARRAY_Free(a);
}

static void test_get_largest_value(void)
{
    struct bit_array *ba = UMS_BITARRAY_Alloc(127u);
    uint32_t largest_value;

    CU_ASSERT_FATAL(ba != NULL);

    largest_value = UMS_BITARRAY_GetLargestValue(ba);

    CU_ASSERT(largest_value == 127u);

    UMS_BITARRAY_Free(ba);
}

static void test_bit_count_perf(void)
{
    struct bit_array *a[MAX_BIT_ARRAYS];
    uint32_t ar_idx;
    uint32_t count1;
    uint32_t count2;

    struct timespec start_time;
    struct timespec stop_time;
    uint32_t diff_time;
    uint32_t actual[MAX_BIT_ARRAYS] = { 0u };
    bool passed = true;

    /* Allocate bit-arrays. */
    for (ar_idx = 0u; ar_idx < MAX_BIT_ARRAYS; ar_idx++)
    {
        a[ar_idx] = UMS_BITARRAY_Alloc(BIT_ARRAY_MAX_BITS - 1u);
        CU_ASSERT_NOT_EQUAL(a[ar_idx], NULL);
        if (a[ar_idx] == NULL)
        {
            break;
        }
    }

    /* Setting bits in bit-arrays. */
    for (count1 = 0u; count1 < ar_idx; count1++)
    {
        for (count2 = count1; count2 < BIT_ARRAY_MAX_BITS; count2++)
        {
            UMS_BITARRAY_SetBit(a[count1], count2);
        }
    }

    (void)clock_gettime(CLOCK_REALTIME, &start_time);

    /* Count bits in bit-arrays. */
    for (count1 = 0u; count1 < ar_idx; count1++)
    {
        actual[count1] = UMS_BITARRAY_CountBits(a[count1]);
    }

    (void)clock_gettime(CLOCK_REALTIME, &stop_time);

    /* Now compare the results.*/
    for (count1 = 0u; count1 < ar_idx; count1++)
    {
        CU_ASSERT_EQUAL(actual[count1], BIT_ARRAY_MAX_BITS - count1);
        if (actual[count1] != (BIT_ARRAY_MAX_BITS - count1))
        {
            passed = false;
        }
    }

    if (passed != true)
    {
        DBG(("UMS_BITARRAY_CountBits failed to get correct bit values from "
             "bit-array"));
    }

    (void)diffTimespec(start_time, stop_time, &diff_time);
    DBG(("UMS_BITARRAY_CountBits took %ld milliseconds for %d bit-arrays, "
         "ranging from 1 to 315 set bits\n", diff_time, ar_idx));

    for (count1 = 0u; count1 < ar_idx; count1++)
    {
        UMS_BITARRAY_Free(a[count1]);
    }
}

static void test_bit_count(void)
{
    struct bit_array *a;

    /* Create bit array with bits mapping to at max of 1 bit. */
    a = UMS_BITARRAY_Alloc(0u);
    CU_ASSERT_NOT_EQUAL(a, NULL);
    if (a != NULL)
    {
        CU_ASSERT_EQUAL(UMS_BITARRAY_CountBits(a), 0u);

        UMS_BITARRAY_SetBit(a, 0u);

        CU_ASSERT_EQUAL(UMS_BITARRAY_CountBits(a), 1u);

        UMS_BITARRAY_Free(a);
    }

    /* Create bit array with bits mapping to at max of 32bits. */
    a = UMS_BITARRAY_Alloc(31u);
    CU_ASSERT_NOT_EQUAL(a, NULL);
    if (a != NULL)
    {
        uint32_t nibble_offset;
        uint32_t idx;
        uint32_t bit;

        /* Represents each value and number of bits set in it. */
        uint32_t value_bit_count_table[16][2] =
        {
            { 0u, 0u }, { 1u, 1u }, { 2u, 1u }, { 3u, 2u },
            { 4u, 1u }, { 5u, 2u }, { 6u, 2u }, { 7u, 3u },
            { 8u, 1u }, { 9u, 2u }, { 10u, 2u }, { 11u, 3u },
            { 12u, 2u }, { 13u, 3u }, { 14u, 3u }, { 15u, 4u }
        };

        /* Set all bits and count them. */
        UMS_BITARRAY_SetAllBits(a);

        CU_ASSERT_EQUAL(UMS_BITARRAY_CountBits(a), 32u);

        for (bit = 0u; bit <= 31u; bit++)
        {
            UMS_BITARRAY_UnSetBit(a, bit);
        }
        CU_ASSERT_EQUAL(UMS_BITARRAY_CountBits(a), 0u);

        /* Set MSB and count set bits. */
        UMS_BITARRAY_SetBit(a, 31u);
        CU_ASSERT_EQUAL(UMS_BITARRAY_CountBits(a), 1u);
        UMS_BITARRAY_UnSetBit(a, 31u);

        /* Set LSB and count set bits. */
        UMS_BITARRAY_SetBit(a, 0u);
        CU_ASSERT_EQUAL(UMS_BITARRAY_CountBits(a), 1u);

        /* As LSB is set, set MSB as well and count set bits. */
        UMS_BITARRAY_SetBit(a, 31u);
        CU_ASSERT_EQUAL(UMS_BITARRAY_CountBits(a), 2u);
        UMS_BITARRAY_UnSetBit(a, 0u);
        UMS_BITARRAY_UnSetBit(a, 31u);

        /* Test all possible bit combinations in all nibbles. */
        for (nibble_offset = 0u; nibble_offset < 32u; nibble_offset += 4u)
        {
            for (idx = 0u; idx < ARRAY_SIZE(value_bit_count_table); idx++)
            {
                uint32_t count = 0u;
                bit = 1u;

                /* Set all bits in this value. */
                while (count < 4u)
                {
                    if (value_bit_count_table[idx][0] & bit)
                    {
                        UMS_BITARRAY_SetBit(a, count + nibble_offset);
                    }
                    count++;
                    bit <<= 1u;
                }

                /* Count bits. */
                CU_ASSERT_EQUAL(UMS_BITARRAY_CountBits(a),
                                value_bit_count_table[idx][1]);

                /* Clear all bits in this value. */
                count = 0u;
                bit = 1u;
                while (count < 4u)
                {
                    if (value_bit_count_table[idx][0] & bit)
                    {
                        UMS_BITARRAY_UnSetBit(a, count + nibble_offset);
                    }
                    count++;
                    bit <<= 1u;
                }
                /* Make sure all bits were cleared. */
                CU_ASSERT_EQUAL(UMS_BITARRAY_CountBits(a), 0u);
            }
        }

        UMS_BITARRAY_Free(a);
    }

    /* Create bit array with bits mapping to at max 3 elements(32 bits per
     * element) and 3 bits, i.e. bit counting starts from bit 0.
     */
    a = UMS_BITARRAY_Alloc(98u);
    CU_ASSERT_NOT_EQUAL(a, NULL);
    if (a != NULL)
    {

        UMS_BITARRAY_SetBit(a, 0u);
        CU_ASSERT_EQUAL(UMS_BITARRAY_CountBits(a), 1u);
        UMS_BITARRAY_UnSetBit(a, 0u);

        UMS_BITARRAY_SetBit(a, 98u);
        CU_ASSERT_EQUAL(UMS_BITARRAY_CountBits(a), 1u);
        UMS_BITARRAY_UnSetBit(a, 0u);

        UMS_BITARRAY_SetAllBits(a);
        CU_ASSERT_EQUAL(UMS_BITARRAY_CountBits(a), 99u);

        UMS_BITARRAY_Free(a);
    }
}

struct CU_TestInfo bit_array_tests[] =
{
    { "Alloc test", test_alloc_free },
    { "Test set bit 1", test_set_bit_1 },
    { "Test set bit 4", test_set_bit_4 },
    { "Test set bit 15", test_set_bit_15 },
    { "Test set bit 16", test_set_bit_16 },
    { "Test set bit 22", test_set_bit_22 },
    { "Test set bit 31", test_set_bit_31 },
    { "Test set bit 32", test_set_bit_32 },
    { "Test set bit 33", test_set_bit_33 },
    { "Test set bit 60", test_set_bit_60 },
    { "Test set bit 256", test_set_bit_256 },
    { "Test set bit 511", test_set_bit_511 },
    { "Test set bit 512", test_set_bit_512 },
    { "Test set bit 513", test_set_bit_513 },
    { "Test set multiple bits", test_set_multiple_bits_set },
    { "Test set multiple bits, unset one", test_set_unset_multiple_bits_set },
    { "Test bitwise OR", test_bitwise_or },
    { "Test bitwise AND", test_bitwise_and },
    { "Test bit invalid", test_bit_invalid },
    { "Test set all bits", test_set_all_bits },
    { "Test unset all bits", test_unset_all_bits },
    { "Test Get Largest Value", test_get_largest_value },
    { "Test get bit count: timing test", test_bit_count_perf },
    { "Test get bit count: verification test", test_bit_count },

    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo bit_array =
{
    "Bit array",
    start_UMS,
    stop_UMS,
    bit_array_tests
};

