/*!******************************************************************************
*  Copyright (c) NDS Limited 2011-2012
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name         : MDM
*  Task/Module Name     :
*  File Name            : mdm_mock_storage_mgr.c
*  Author               : Mahind PG
*  Originated           : 25/12/11
*
*  Description          : This file handles the 64 bit operations.
*
*******************************************************************************/

/* headers */
#if defined (_STORAGE_BSD)
#include <nds/xstd_os20.h>
#elif defined (_STORAGE_WIN32)
#include <nds/xstd_win.h>
#elif defined (_STORAGE_CROSSNT)
#include <nds/xstd_crossnt.h>
#else
#include <nds/xstd_lnux.h>
#endif
#include <nds/storage_LongLong.h>

/*Implementation constants*/

#if defined (_HAVE_LONG_LONG)
const xint64_t i64zero      = 0;
const xint64_t i64one       = 1;
const xint64_t i64minus_one = -1;
const xuint64_t u64zero     = 0U;
const xuint64_t u64one      = 1U;
#else
const xint64_t i64zero      = {0, 0};
const xint64_t i64one       = {0, 1};
const xint64_t i64minus_one = {-1, -1};
const xuint64_t u64zero     = {0, 0};
const xuint64_t u64one      = {0, 1};
#endif

/*Implementation functions*/

/**
 *******************************************************************************************
 *
 * @brief brief The xint64_t_high function converts the 64-bit signed integer value
 *  to standard integral type and return the higher 32 bits.
 *
 * @param[in]  origin The 64-bit value to be resolved into a 32-bit value
 * @see
 *
 * @return Upper 32-bit  of origin parameter as a signed integer
 *
 *******************************************************************************************
 */
int32_t xint64_t_high(const xint64_t * origin)
{
#if defined (_STORAGE_BSD)
    return (storage_ll_high(*origin));
#else
    {
        void * pvoidptr = 0;
        int32_t * pi32ret = 0;

        pvoidptr= (void *)origin;

#ifdef IS_BIG_ENDIAN
        pi32ret =  ((int32_t *)pvoidptr ) + 0;
#else
        pi32ret =  ((int32_t *)pvoidptr ) + 1;
#endif

        return (*pi32ret);
    }
#endif
}

/**
 *******************************************************************************************
 *
 * @brief brief The xint64_t_low function converts the 64-bit signed integer value to
 * standard integral type and return the lower 32 bits
 *
 * @param[in]  origin The 64-bit value to be resolved into 32-bit value
 * @see
 *
 * @return Lower 32-bit  of origin parameter as a unsigned integer
 *
 *******************************************************************************************
 */
uint32_t xint64_t_low(const xint64_t * origin)
{
    return (storage_ll_low(*origin));
}

/**
 *******************************************************************************************
 *
 * @brief brief The i32_to_xint64_t function takes the arguments origin_high and
 * origin_low, and converts them into a 64-bit value of the type xint64_t
 *
 * @param[in]  origin_high The most significant 32 bits of the 64-bit value
 * @param[out] origin_low The least significant 32 bits of the 64-bit value
 * @see
 *
 * @return 64-bit signed integer that represent the result of the conversion
 *
 *******************************************************************************************
 */
xint64_t i32_to_xint64_t(int32_t origin_high, uint32_t origin_low)
{
#ifdef  _HAVE_LONG_LONG
    {
        void * pvAddr0 = 0;
        void * pvAddr1 = 0;
        uint32_t pi32ptr[2] = {0U};
        int32_t * pint32ptr = 0;
        xint64_t * pint64ptr = 0;

        pvAddr0 = (void *)(pi32ptr + 0);
        pvAddr1 = (void *)(pi32ptr + 1);
        pint32ptr = (int32_t*)pvAddr1;

#ifdef IS_BIG_ENDIAN
        pi32ptr[0] = origin_high;
        *pint32ptr = origin_low;
#else
        pi32ptr[0] = origin_low;
        *pint32ptr = origin_high;
#endif

        pint64ptr = (xint64_t*)pvAddr0;

        return(*pint64ptr);
    }
#else
    return (storage_intuint2ll(origin_high, origin_low));
#endif
}

/**
 *******************************************************************************************
 *
 * @brief brief xint64_t_add() adds 2 x 64-bit signed integer and
 * and returns the result as a 64-bit signed integer
 *
 * @param[in]  a The first operand
 * @param[in]  b the second operand
 * @see
 *
 * @return 64-bit signed integer that represents the result of the addition.
 *
 *******************************************************************************************
 */
xint64_t xint64_t_add(const xint64_t * const a, const xint64_t * const b)
{
    return (storage_ll_add(*a, *b));
}

/**
 *******************************************************************************************
 *
 * @brief brief xint64_t_sub() substracts 2 x 64-bit signed integer and
 * and returns the result as a 64-bit signed integer
 *
 * @param[in]  a the first operand
 * @param[in]  b the second operand
 * @see
 *
 * @return 64-bit signed integer that represent the result of substraction of b
 * from a
 *
 *******************************************************************************************
 */
xint64_t xint64_t_sub(const xint64_t * const a, const xint64_t * const b)
{
    return (storage_ll_sub(*a, *b));
}

/**
 *******************************************************************************************
 *
 * @brief brief xint64_t_mult() multiplies 2 x 64-bit signed integer values and
 * returns a 64-bit signed integer.
 *
 * @param[in]  a The first operand
 * @param[in]  b The second operand
 * @see
 *
 * @return 64-bit signed integer  that represent the result of multiplicaiton.
 *
 *******************************************************************************************
 */

xint64_t xint64_t_mult(const xint64_t * const a, const xint64_t * const b)
{
    return (storage_ll_mul(*a, *b));
}

/**
 *******************************************************************************************
 *
 * @brief brief xint64_t_div() divides 2 x 64-bit signed integers and
 * returns a 64-bit signed integer
 *
 * @param[in]  a The first operand
 * @param[out]  b The second operand
 * @see
 *
 * @return 64-bit signed integer that represents the result of divison of a by b
 *
 *******************************************************************************************
 */
xint64_t xint64_t_div(const xint64_t * const a, const xint64_t * const b)
{
    return (storage_ll_div(*a, *b));
}

/**
 *******************************************************************************************
 *
 * @brief brief xint64_t_cmp() compares 2 x 64bit signed integer values
 *
 * @param[in]  a The first value.
 * @param[in]  b The second value.
 * @see
 *
 * @return 1/0/-1
 * @return   If (*a == *b), the function returns 0.
 * @return   If (*a < *b), the function returns -1.
 * @return   If (*a > *b), the function returns +1.
 *
 *******************************************************************************************
 */
int xint64_t_cmp(const xint64_t * const a, const xint64_t * const b)
{
    if (storage_ll_eq(*a, *b))
    {
        return(0);
    }
    if (storage_ll_le(*a, *b))
    {
        return(-1);
    }
    return(1);
}

/**
 *******************************************************************************************
 *
 * @brief brief xuint64_t_high() returns a 32-bit unsigned integer
 * representing the high 32 bits of a 64-bit unsigned integer value
 *
 * @param[in]  origin The 64-bit value to be resolved into a 32-bit value.
 * @see
 *
 * @return Upper 32-bits  of origin parameter as an unsigned integer
 *
 *******************************************************************************************
 */
uint32_t xuint64_t_high(const xuint64_t * origin)
{
#if defined (_STORAGE_WIN32) || defined (_STORAGE_CROSSNT)
    return (storage_ull_high(*(__storage_uint64_t * )origin));
#else
    return (storage_ull_high(*origin));
#endif
}

/**
 *******************************************************************************************
 *
 * @brief brief xuint64_t_low() returns a 32-bit unsigned integer
 * representing the low 32 bits of a 64-bit unsigned integer value
 *
 * @param[in]  origin parameter from which los 32-bit will be returned.
 * @see
 *
 * @return lower 32-bit of the origin parameter as an unsigned integer
 *
 *******************************************************************************************
 */
uint32_t xuint64_t_low(const xuint64_t * origin)
{
    return (storage_ull_low(*origin));
}

/**
 *******************************************************************************************
 *
 * @brief brief u32_to_xuint64_t() converts 2 x 32-bit unsigned integer values
 * to a 64-bit unsigned integer
 *
 * @param[in]  origin_high The most significant 32-bit of the 64-bit value.
 * @param[in]  origin_low The least significant 32-bit of the 64-bit value.
 * @see
 *
 * @return 64-bit unsigned integer the represents the result of the converion.
 *
 *******************************************************************************************
 */
xuint64_t u32_to_xuint64_t(uint32_t origin_high, uint32_t origin_low)
{
    return (storage_uintuint2ull(origin_high, origin_low));
}

/**
 *******************************************************************************************
 *
 * @brief brief xuint64_t_add() adds 2 x 64-bit unsigned integer and
 * and returns the result as a 64-bit unsigned integer
 *
 * @param[in]  a The first operand
 * @param[in]  b The first operand
 * @see
 *
 * @return 64-bit unsigned integer that represents the result of addition.
 *
 *******************************************************************************************
 */
xuint64_t xuint64_t_add(const xuint64_t * const a, const xuint64_t * const b)
{
    return (storage_ull_add(*a, *b));
}

/**
 *******************************************************************************************
 *
 * @brief brief xuint64_t_sub() substracts 2 x 64-bit unsigned integer and
 * and returns the result as a 64-bit unsigned integer
 *
 * @param[in]  a The first operand
 * @param[in]  b The second operand
 * @see
 *
 * @return 64-bit unsigned integer that represents the result of subtraction of b from a.
 *
 *******************************************************************************************
 */
xuint64_t xuint64_t_sub(const xuint64_t * const a, const xuint64_t * const b)
{
    return (storage_ull_sub(*a, *b));
}

/**
 *******************************************************************************************
 *
 * @brief brief xuint64_t_mult() multiplies 2 x 64-bit unsigned integer values and
 * returns a 64-bit unsigned integer.
 *
 * @param[in]  a The first operand
 * @param[in]  b The second operand
 * @see
 *
 * @return 64-bit unsigned integer that represents the result of multiplication.
 *
 *******************************************************************************************
 */
xuint64_t xuint64_t_mult(const xuint64_t * const a, const xuint64_t * const b)
{
    return (storage_ull_mul(*a, *b));
}

/**
 *******************************************************************************************
 *
 * @brief brief xuint64_t_div() divides 2 x 64-bit unsigned integers and
 * returns a 64-bit unsigned integer
 *
 * @param[in]  a The first operand
 * @param[in]  b The second operand. This shall not be zero.
 * @see
 *
 * @return 64-bit unsigned integer that represents the result of division of a by b.
 *
 *******************************************************************************************
 */
xuint64_t xuint64_t_div(const xuint64_t * const a, const xuint64_t * const b)
{
    return (storage_ull_div(*a, *b));
}

/**
 *******************************************************************************************
 *
 * @brief brief xuint64_t_cmp() compares 2 x 64-bit unsigned integer values
 *
 * @param[in]  a The first operand
 * @param[in]  b The second operand
 * @see
 *
 * @return 1/0/-1
 * @return  If(*a == *b), the function return 0.
 * @return  If(*a < *b), the function return -1.
 * @return  If(*a > *b), the function return +1.
 *
 *******************************************************************************************
 */
int xuint64_t_cmp(const xuint64_t * const a, const xuint64_t * const b)
{
    if (storage_ll_eq(*a, *b))
    {
        return(0);
    }
    if (storage_ll_le(*a, *b))
    {
        return(-1);
    }
    return(1);
}

