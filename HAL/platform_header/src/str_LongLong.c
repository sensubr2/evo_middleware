/**
 ******************************************************************************************* *
 * @file str_LongLong.c
 *
 *     <xstd.h> functions
 *
 *  Project Name        :
 *  Task/Module Name    :
 *
 *  Copyright (c) 2007  : NDS Limited
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *
 * @author  Bruno Giordano
 *
 *******************************************************************************************
 */

/* headers */
#include <xstd.h>

#include <str_Limits.h>
#include <str_LongLong.h>

/*Implementation*/
#if !defined(__linux__) && !defined(STBS)
/*OS20 and other platforms which doesnt support native 64 bit integer support.*/
__storage_int64_t _LL_;
__storage_uint64_t _ULL_;

__storage_int64_t   storage_ll_zero_const   = { 0, 0 } ;
__storage_int64_t   storage_ll_one_const    = { 0, 1 } ;
__storage_uint64_t  storage_ull_zero_const  = { 0, 0 } ;
__storage_uint64_t  storage_ull_one_const   = { 0, 1 } ;

__storage_int64_t   storage_ll_min_const    = storage_initintint2ll(STORAGE_LONG_MIN, 0);
__storage_int64_t   storage_ll_max_const    = storage_initintint2ll(STORAGE_LONG_MAX, (uint32_t)STORAGE_ULONG_MAX);


/**
 *******************************************************************************************
 *
 * @brief brief The storage_ll_mul_fct is a private function which perform multiplication
 * between 2xsigned 64 integers and returns a 64-bit signed integer
 *
 * @param[in]  a The first parameter
 * @param[out]  b The second parameter
 * @see
 *
 * @return 64-bit signed integer which is the result of multiplication of both parameters
 *
 *******************************************************************************************
 */
__storage_int64_t storage_ll_mul_fct(__storage_int64_t a, __storage_int64_t b)
{
    __storage_int64_t   result;
    uint32_t    tmp;
    uint32_t    carry;

    result.low = (uint16_t)(a).low * (uint16_t)(b).low;

    tmp = (((a).low >> 16) * (uint16_t)(b).low +
            (uint16_t)(a).low * ((b).low >> 16));
    carry = (tmp < (((a).low >> 16) * (uint16_t)(b).low)) << 16;

    result.low += tmp << 16;
    carry += (result.low < (tmp << 16));

    result.high = (tmp >> 16);
    result.high += ((a).low >> 16) * ((b).low >> 16);
    result.high += (a).high * (b).low + (a).low * (b).high;

    result.high += carry;

    return result;
}

/**
 *******************************************************************************************
 *
 * @brief brief The storage_ull_mul_fct is a private function which perform multiplication
 * between 2xunsigned 64 integers and returns a 64-bit unsigned integer
 *
 * @param[in]  a The first parameter
 * @param[out]  b The second parameter
 * @see
 *
 * @return 64-bit unsigned integer which is the result of multiplication of both parameters
 *
 *******************************************************************************************
 */
__storage_uint64_t storage_ull_mul_fct(__storage_uint64_t a, __storage_uint64_t b)
{
    __storage_uint64_t result;
    uint32_t tmp;
    uint32_t carry;

    result.low = (uint16_t)(a).low * (uint16_t)(b).low;

    tmp = (((a).low >> 16) * (uint16_t)(b).low +
            (uint16_t)(a).low * ((b).low >> 16));
    carry = (tmp < (((a).low >> 16) * (uint16_t)(b).low)) << 16;

    result.low += tmp << 16;
    carry += (result.low < (tmp << 16));

    result.high = (tmp >> 16);
    result.high += ((a).low >> 16) * ((b).low >> 16);
    result.high += (a).high * (b).low + (a).low * (b).high;

    result.high += carry;

    return result;
}

#define my_ll_ult(a,b)  (((uint32_t)((a).high) < (uint32_t)((b).high)) ||       \
        (((a).high == (b).high) && ((a).low < (b).low)))

#define my_ll_ugt(a,b)  (((uint32_t)((a).high) > (uint32_t)((b).high)) ||       \
        (((a).high == (b).high) && ((a).low > (b).low)))

/**
 *******************************************************************************************
 *
 * @brief brief The storage_ll_div_fct is a private function which perform division
 * between 2xsigned 64 integers and returns a 64-bit signed integer
 *
 * @param[in]  a The first parameter
 * @param[out]  b The second parameter
 * @see
 *
 * @return 64-bit signed integer which is the result of divison of both parameters
 *
 *******************************************************************************************
 */
__storage_int64_t storage_ll_div_fct(__storage_int64_t a, __storage_int64_t b)
{
    __storage_int64_t a1, b1;
    __storage_int64_t result;
    int32_t flagNegative;
    uint32_t mask;
    uint32_t offset, offsetTmp, quotient;

    /* Final sign */
    flagNegative = a.high ^ b.high;
    /* a and b are "positive" */
    if (a.high < 0)
    {
        a = storage_ll_neg(a);
    }

    if (b.high < 0)
    {
        b = storage_ll_neg(b);
    }

    /* shorcut */
    if (my_ll_ult(a, b) || storage_ll_eqz(b) || storage_ll_eqz(a))
        return storage_ll_zero_const;

    /* From now, we are a > 0, b > 0 et a > b */
    /* We want to use the classic division 32bits/32bits
     * For that, we want the divisor on 31 bits
     * because like this we're working on 32 bits
     * and then in carrying out the division
     * we are sure to have a1.high > b1.low => quotient > 0 */
    if (b.high)
    {
        /* if MSB is in b.high then
         * we want to have a simple case
         * => we want the quotient on 32 bits */

        /* Search the first MSB != 0 */
        if (b.high & 0xFFFF0000)
        {
            if (b.high & 0xFF000000)
            {
                mask = 0x80000000;
                offsetTmp = 32 + 1;
            }
            else
            {
                mask = 0x800000;
                offsetTmp = 24 + 1;
            }
        }
        else
        {
            if (b.high & 0xFF00)
            {
                mask = 0x8000;
                offsetTmp = 16 + 1;
            }
            else
            {
                mask = 0x80;
                offsetTmp = 8 + 1;
            }
        }
        while (!(b.high & mask))
        {
            offsetTmp --;
            mask >>= 1;
        }
        /* Shift to the right */
        a1 = storage_ll_ushr(a, offsetTmp);
        b1 = storage_ll_ushr(b, offsetTmp);
    }
    else /* b.high == 0 */
    {
        /* shortcut : a and b are on 32 bits from the start */
        if (a.high == 0)
        {
            result.high = 0;
            result.low = a.low / b.low;
            goto CorrectionSigne;
        }
        /* we want the divisor on 31 bits */
        /* 32nd bit ? */
        if (b.low & 0x80000000)
        {
            /* Shift to the right from 1 */
            a1.low = (a.low >> 1) | (a.high << 31);
            a1.high = (int32_t) (((uint32_t)a.high) >> 1);
            b1.low = (b.low >> 1) | (b.high << 31);
            b1.high = (int32_t) (((uint32_t)b.high) >> 1);
        }
        else
        {
            a1 = a;
            b1 = b;
        }
    }
    /* From now, we're working with a1 and b1 */
    /* shorcut : a1 and b2 are on 32bits after shifting to the right */
    if (a1.high == 0)
    {
        result.high = 0;
        result.low = a1.low / b1.low;
        goto CorrectionQuotient;
    }
    /* From now, we are :               */
    /*      a1.high > 0,                */
    /*      0 < b1.low < 0x80000000,    */
    /*      a1.high > b1.low,           */
    /*      b1.high = 0                 */
    /* Now the division is made with                    */
    /* the atomic operator 32bits/32bits                */
    /* We can repeat the operation only on 32 offsets   */
    offset = 32;
    result.low = 0;
    result.high = 0;
    while (1)
    {
        if (a1.high)
        {
            /* Search the first MSB != 0 in a1.high */
            if (a1.high & 0xFFFF0000)
            {
                if (a1.high & 0xFF000000)
                {
                    mask = 0x80000000;
                    offsetTmp = 0;
                }
                else
                {
                    mask = 0x800000;
                    offsetTmp = 8;
                }
            }
            else
            {
                if (a1.high & 0xFF00)
                {
                    mask = 0x8000;
                    offsetTmp = 16;
                }
                else
                {
                    mask = 0x80;
                    offsetTmp = 24;
                }
            }
            while (!(a1.high & mask))
            {
                offsetTmp ++;
                mask >>= 1;
            }
            /* peut on shifter autant que cela ? */
            if (offsetTmp >= offset)
            {
                /* last division */
                a1 = storage_ll_shl(a1, offset);
                result = storage_ll_shl(result, offset);
                /* offset = 0 */
                if (((uint32_t)(a1.high)) >= b1.low)
                {
                    quotient = ((uint32_t)(a1.high)) / b1.low;
                    result.low |= quotient;
                }
                break;
            }
            offset -= offsetTmp;
            a1 = storage_ll_shl(a1, offsetTmp);
            result = storage_ll_shl(result, offsetTmp);
            quotient = ((uint32_t)(a1.high)) / b1.low;
            a1.high = (int32_t) (((uint32_t)a1.high) - (quotient*b1.low));
            result.low |= quotient;
            continue;
        }
        else
        {
            a1 = storage_ll_shl(a1, offset);
            result = storage_ll_shl(result, offset);
            /*offset = 0;*/
            if (((uint32_t)(a1.high)) >= b1.low)
            {
                quotient = ((uint32_t)(a1.high)) / b1.low;
                result.low |= quotient;
            }
            break;
        }
    }

CorrectionQuotient:
    a1 = storage_ll_mul(result, b);
    if my_ll_ugt(a1, a)
    {
        result.low -= 1;
        if (result.low == 0xFFFFFFFF)
        {
            result.high = (int32_t) (((uint32_t)result.high) - 1);
        }
    }

CorrectionSigne:
    if (flagNegative < 0)
    {
        /* negate result */
        result = storage_ll_neg(result);
    }

    return result;
}

/**
 *******************************************************************************************
 *
 * @brief brief The storage_ull_div_fct is a private function which perform divison
 * between 2xunsigned 64 integers and returns a 64-bit unsigned integer
 *
 * @param[in]  a The first parameter
 * @param[out]  b The second parameter
 * @see
 *
 * @return 64-bit unsigned integer which is the result of division of both parameters
 *
 *******************************************************************************************
 */
__storage_uint64_t storage_ull_div_fct(__storage_uint64_t a, __storage_uint64_t b)
{
    __storage_uint64_t a1, b1;
    __storage_uint64_t result;
    uint32_t mask;
    uint32_t offset, offsetTmp, quotient;

    /* shorcut */
    if (my_ll_ult(a, b) || storage_ll_eqz(b) || storage_ll_eqz(a))
        return storage_ull_zero_const;

    /* From now, we are a > 0, b > 0 et a > b */
    /* We want to use the classic division 32bits/32bits
     * For that, we want the divisor on 31 bits
     * because like this we're working on 32 bits
     * and then in carrying out the division
     * we are sure to have a1.high > b1.low => quotient > 0 */
    if (b.high)
    {
        /* if MSB is in b.high then
         * we want to have a simple case
         * => we want the quotient on 32 bits */

        /* Search the first MSB != 0 */
        if (b.high & 0xFFFF0000)
        {
            if (b.high & 0xFF000000)
            {
                mask = 0x80000000;
                offsetTmp = 32 + 1;
            }
            else
            {
                mask = 0x800000;
                offsetTmp = 24 + 1;
            }
        }
        else
        {
            if (b.high & 0xFF00)
            {
                mask = 0x8000;
                offsetTmp = 16 + 1;
            }
            else
            {
                mask = 0x80;
                offsetTmp = 8 + 1;
            }
        }
        while (!(b.high & mask))
        {
            offsetTmp --;
            mask >>= 1;
        }
        /* Shift to the right */
        a1 = storage_ull_ushr(a, offsetTmp);
        b1 = storage_ull_ushr(b, offsetTmp);
    }
    else /* b.high == 0 */
    {
        /* shortcut : a and b are on 32 bits from the start */
        if (a.high == 0)
        {
            result.high = 0;
            result.low = a.low / b.low;
            goto CorrectionQuotient;
        }
        /* we want the divisor on 31 bits */
        /* 32nd bit ? */
        if (b.low & 0x80000000)
        {
            /* Shift to the right from 1 */
            a1.low = (a.low >> 1) | (a.high << 31);
            a1.high = ((uint32_t)a.high) >> 1;
            b1.low = (b.low >> 1) | (b.high << 31);
            b1.high = ((uint32_t)b.high) >> 1;
        }
        else
        {
            a1 = a;
            b1 = b;
        }
    }

    /* From now, we're working with a1 and b1 */
    /* shorcut : a1 and b2 are on 32bits after shifting to the right */
    if (a1.high == 0)
    {
        result.high = 0;
        result.low = a1.low / b1.low;
        goto CorrectionQuotient;
    }

    /* From now, we are :               */
    /*      a1.high > 0,                */
    /*      0 < b1.low < 0x80000000,    */
    /*      a1.high > b1.low,           */
    /*      b1.high = 0                 */
    /* Now the division is made with                    */
    /* the atomic operator 32bits/32bits                */
    /* We can repeat the operation only on 32 offsets   */
    offset = 32;
    result.low = 0;
    result.high = 0;
    while (1)
    {
        if (a1.high)
        {
            /* Search the first MSB != 0 in a1.high */
            if (a1.high & 0xFFFF0000)
            {
                if (a1.high & 0xFF000000)
                {
                    mask = 0x80000000;
                    offsetTmp = 0;
                }
                else
                {
                    mask = 0x800000;
                    offsetTmp = 8;
                }
            }
            else
            {
                if (a1.high & 0xFF00)
                {
                    mask = 0x8000;
                    offsetTmp = 16;
                }
                else
                {
                    mask = 0x80;
                    offsetTmp = 24;
                }
            }
            while (!(a1.high & mask))
            {
                offsetTmp ++;
                mask >>= 1;
            }
            /* peut on shifter autant que cela ? */
            if (offsetTmp >= offset)
            {
                /* last division */
                a1 = storage_ull_shl(a1, offset);
                result = storage_ull_shl(result, offset);
                /* offset = 0 */
                if (a1.high >= b1.low)
                {
                    quotient = a1.high / b1.low;
                    result.low |= quotient;
                }
                break;
            }
            offset -= offsetTmp;
            a1 = storage_ull_shl(a1, offsetTmp);
            result = storage_ull_shl(result, offsetTmp);
            quotient = a1.high / b1.low;
            a1.high = a1.high - (quotient*b1.low);
            result.low |= quotient;
            continue;
        }
        else
        {
            a1 = storage_ull_shl(a1, offset);
            result = storage_ull_shl(result, offset);
            /*offset = 0;*/
            if (a1.high >= b1.low)
            {
                quotient = a1.high / b1.low;
                result.low |= quotient;
            }
            break;
        }
    }

CorrectionQuotient:
    a1 = storage_ull_mul(result, b);
    if my_ll_ugt(a1, a)
    {
        result.low -= 1;
        if (result.low == 0xFFFFFFFF)
        {
            result.high = result.high - 1;
        }
    }

    return result;
}

/**
 *******************************************************************************************
 *
 * @brief brief The storage_ll_rem_fct is a private function which computes the remainder
 * of the division between 2x64-bit signed integer
 *
 * @param[in]  a The first parameter
 * @param[out]  b The second parameter
 * @see
 *
 * @return 64-bit signed integer which is the remainder of the division of both parameters
 *
 *******************************************************************************************
 */
__storage_int64_t storage_ll_rem_fct(__storage_int64_t a, __storage_int64_t b)
{
    __storage_int64_t q, p, r;

    if (storage_ll_eqz(b) || storage_ll_eqz(a))
    {
        return storage_ll_zero_const;
    }

    q = storage_ll_div(a, b);
    p = storage_ll_mul(q, b);
    r = storage_ll_sub(a, p);
    return r;
}

#endif


