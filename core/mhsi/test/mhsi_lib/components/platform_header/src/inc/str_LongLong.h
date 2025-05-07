/**
 * @file      str_LongLong.h
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2011
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 * @endverbatim
 *
 * @project             $project $
 * @component           $component $
 * @interface           $filename$
 * @identifier          $id   $
 * @creation            $date $
 * @author              $author $
 * @version             $revision $
 * @modification        $author:$$date:$$modtime:$
 *
 * @brief       UTILITIES HELPER LIB internal interface
 */

#ifndef  _STR_LONGLONG_H_
#define  _STR_LONGLONG_H_

#include <xstd.h>

#define LL_CHECK_EXP(MACRO, EXP)
#define ULL_CHECK_EXP(MACRO, EXP)

typedef xuint64_t __storage_uint64_t;
typedef xint64_t __storage_int64_t;


#if defined(__linux__) || defined(STBS)

#define  DEFINE_LONG_LONG_TMP_VARIABLE
#define  DEFINE_ULONG_LONG_TMP_VARIABLE

#define storage_initint2ll(a)        ((__storage_int64_t)(a))
#define storage_initintint2ll(a, b)  (((__storage_int64_t)(a)<<32) | (int32_t)(b))

#define storage_ll_high(a)       ((int32_t)((a)>>32))
#define storage_ll_low(a)        ((uint32_t)(a))

#define storage_ull_high(a)      ((uint32_t)((a)>>32))
#define storage_ull_low(a)       ((uint32_t)(a))

#define storage_int2ll(a)        (LL_CHECK_EXP(storage_int2ll, a) (__storage_int64_t)(a))

#define storage_uint2ll(a)       (LL_CHECK_EXP(storage_uint2ll, a)   \
                             (__storage_int64_t)(int32_t)(a))
#define storage_uint2ull(a)      (LL_CHECK_EXP(storage_uint2ll, a)   \
                             (__storage_uint64_t)(uint32_t)(a))


#define storage_intint2ll(a,b)   (LL_CHECK_EXP(storage_intint2ll, a)         \
                             LL_CHECK_EXP(storage_intint2ll, b)         \
                             ((__storage_int64_t)(a)<<32) | (int32_t)(b))

#define storage_intuint2ll(a,b)  (LL_CHECK_EXP(storage_intuint2ll, a)            \
                             LL_CHECK_EXP(storage_intuint2ll, b)            \
                             ((__storage_int64_t)(a)<<32) | (uint32_t)(b))

#define storage_intint2ull(a,b)  (LL_CHECK_EXP(storage_intint2ull, a)            \
                             LL_CHECK_EXP(storage_intint2ull, b)            \
                             ((__storage_uint64_t)(a)<<32) | (int32_t)(b))

#define storage_uintuint2ull(a,b)    (LL_CHECK_EXP(storage_uintuint2ull, a)  \
                            LL_CHECK_EXP(storage_uintuint2ull, b)   \
                            ((__storage_uint64_t)(a)<<32) | (uint32_t)(b))

#define storage_ll2int(a)        ((int32_t)(a))
#define storage_ll2ull(a)        ((__storage_uint64_t)(a))
#define storage_ull2ll(a)        ((__storage_int64_t)(a))

#define storage_ll_add(a, b)     (LL_CHECK_EXP(storage_ll_add, a)            \
                             LL_CHECK_EXP(storage_ll_add, b) (a) + (b))

#define storage_ull_add(a, b)    (LL_CHECK_EXP(storage_ull_add, a)            \
                            LL_CHECK_EXP(storage_ull_add, b) (a) + (b))

#define storage_ll_and(a, b)     (LL_CHECK_EXP(storage_ll_and, a)                \
                             LL_CHECK_EXP(storage_ll_and, b)  (a) & (b))

#define storage_ll_div(a, b)     (LL_CHECK_EXP(storage_ll_div, a)            \
                             LL_CHECK_EXP(storage_ll_div, b) (a) / (b))

#define storage_ull_div(a, b)    (LL_CHECK_EXP(storage_ull_div, a)   \
                            LL_CHECK_EXP(storage_ull_div, b) (a) / (b))

#define storage_ll_mul(a, b)     (LL_CHECK_EXP(storage_ll_mul, a)            \
                             LL_CHECK_EXP(storage_ll_mul, b) (a) * (b))

#define storage_ull_mul(a, b)    (LL_CHECK_EXP(storage_ull_mul, a)   \
                            LL_CHECK_EXP(storage_ull_mul, b) (a) * (b))

#define storage_ll_neg(a)        (LL_CHECK_EXP(storage_ll_neg, a) -(a))
#define storage_ll_not(a)        (LL_CHECK_EXP(storage_ll_not, a) ~(a))

#define storage_ll_or(a, b)      (LL_CHECK_EXP(storage_ll_or, a)             \
                             LL_CHECK_EXP(storage_ll_or, b) (a) | (b))

#define storage_ll_shl(a, n)     (LL_CHECK_EXP(storage_ll_shl, a) (a) << (n))

#define storage_ull_shl(a, n)    (LL_CHECK_EXP(storage_ull_shl, a) (a) << (n))

#define storage_ll_shr(a, n)     (LL_CHECK_EXP(storage_ll_shr, a) (a) >> (n))

#define storage_ll_sub(a, b)     (LL_CHECK_EXP(storage_ll_sub, a)            \
                             LL_CHECK_EXP(storage_ll_sub, b) (a) - (b))

#define storage_ull_sub(a, b)    (LL_CHECK_EXP(storage_ull_sub, a)    \
                            LL_CHECK_EXP(storage_ull_sub, b) (a) - (b))

#define storage_ll_ushr(a, n)    (LL_CHECK_EXP(storage_ll_ushr, a) (__storage_int64_t)(a) >> (n))

#define storage_ull_ushr(a, n)   (LL_CHECK_EXP(storage_ull_ushr, a) (a) >> (n)

#define storage_ll_xor(a, b)     (LL_CHECK_EXP(storage_ll_xor, a)            \
                             LL_CHECK_EXP(storage_ll_xor, b) (a) ^ (b))

#define storage_ll_rem(a, b)     (LL_CHECK_EXP(storage_ll_rem, a)            \
                             LL_CHECK_EXP(storage_ll_rem, b) (a) % (b))

#define storage_ll2float(a)      ((CMAOS_Float32)(a))
#define storage_ll2double(a)     ((CMAOS_Float64)(a))

#define storage_float2ll(f)      (LL_CHECK_EXP(storage_float2ll, f) (__storage_int64_t) (f))
#define storage_double2ll(f)     (LL_CHECK_EXP(storage_double2ll, f) (__storage_int64_t)(f))

#define storage_ll_ltz(ll)       ((ll)<0)
#define storage_ll_gtz(ll)       ((ll)>0)
#define storage_ll_lez(ll)       ((ll)<=0)
#define storage_ll_gez(ll)       ((ll)>=0)
#define storage_ll_eqz(a)        ((a) == 0)

#define storage_ll_eq(a, b)      (LL_CHECK_EXP(storage_ll_eq, a)             \
                             LL_CHECK_EXP(storage_ll_eq, b) (a) == (b))

#define storage_ll_ne(a, b)      (LL_CHECK_EXP(storage_ll_ne, a)             \
                             LL_CHECK_EXP(storage_ll_ne, b) (a) != (b))

#define storage_ll_ge(a, b)      (LL_CHECK_EXP(storage_ll_ge, a)             \
                             LL_CHECK_EXP(storage_ll_ge, b) (a) >= (b))

#define storage_ll_le(a, b)      (LL_CHECK_EXP(storage_ll_le, a)             \
                             LL_CHECK_EXP(storage_ll_le, b) (a) <= (b))

#define storage_ll_lt(a, b)      (LL_CHECK_EXP(storage_ll_lt, a)             \
                             LL_CHECK_EXP(storage_ll_lt, b) (a) < (b))

#define storage_ll_gt(a, b)      (LL_CHECK_EXP(storage_ll_gt, a)             \
                             LL_CHECK_EXP(storage_ll_gt, b) (a) > (b))

#define storage_ll_zero_const        storage_initint2ll(0)
#define storage_ll_one_const     storage_initint2ll(1)

#define storage_ll_min_const     storage_initintint2ll(STORAGE_LONG_MIN, 0)
#define storage_ll_max_const     storage_initintint2ll(STORAGE_LONG_MAX, STORAGE_ULONG_MAX)

#ifdef IS_BIG_ENDIAN
#define GET_64(_l,_addr) ( ((int32_t *)&(_l))[0] = ((int32_t*)(_addr))[0], \
                              ((int32_t *)&(_l))[1] = ((int32_t*)(_addr))[1], (_l))

#define SET_64(_l, _addr, _v) ( (_l) = (_v),                    \
                                   ((int32_t*)(_addr))[0] = ((int32_t *)&(_l))[0], \
                                   ((int32_t*)(_addr))[1] = ((int32_t *)&(_l))[1])
#elif defined(IS_LITTLE_ENDIAN)
#define GET_64(_l,_addr) ( ((int32_t *)&(_l))[0] = ((int32_t*)(_addr))[1], \
                              ((int32_t *)&(_l))[1] = ((int32_t*)(_addr))[0], (_l))

#define SET_64(_l, _addr, _v) ( (_l) = (_v),                    \
                                   ((int32_t*)(_addr))[0] = ((int32_t *)&(_l))[1], \
                                   ((int32_t*)(_addr))[1] = ((int32_t *)&(_l))[0])
#else
#error BIG_ENDIAN or LITTLE ENDIAN not defined
#endif

#else   /* _HAVE_LONG_LONG */
/*OS20 and other platforms which doesnt support native 64 bit integer support.*/
//#define __GNUC__
#ifdef __GNUC__



#define storage_initintint2ll(a, b)  { (int32_t)(a), (int32_t)(b) }
#define storage_initint2ll(a)        storage_initintint2ll(0, a)

#define storage_ll_high(a)   ((int32_t)((a).high))
#define storage_ll_low(a)    ((uint32_t)((a).low))

#define storage_ull_high(a)  ((uint32_t)((a).high))
#define storage_ull_low(a)   ((uint32_t)((a).low))


/**
 *******************************************************************************************
 *
 * @brief The storage_int2ll is a local private function which converts an signed int
 * data type to 64-bit signed integer
 *
 * @param[in]  a a signed integer parameter
 * @see
 *
 * @return 64-bit signed integer which is the result of conversion of signed int
 *
 *******************************************************************************************
 */
static  __inline__  __storage_int64_t   storage_int2ll(int a)
{
    __storage_int64_t   _LL_;
    _LL_.low = (a);
    _LL_.high = ((int32_t)(a) >= 0) ? 0 : -1;
    return(_LL_);
}

/**
 *******************************************************************************************
 *
 * @brief The storage_uint2ll is a local private function which converts an unsigned
 * integer to signed 64-bit value
 *
 * @param[in]  a unsigned integer
 * @see
 *
 * @return 64-bit signed integer which is the result of conversion
 *
 *******************************************************************************************
 */
static  __inline__  __storage_int64_t   storage_uint2ll(unsigned int a)
{
    __storage_int64_t     _LL_;
    _LL_.low = (a);
    _LL_.high = 0;
    return(_LL_);
}

/**
 *******************************************************************************************
 *
 * @brief The storage_uint2ull is a local private function which converts an unsigned
 * integer to 64-bit unsigned value
 *
 * @param[in]  a an unsigned integer
 * @see
 *
 * @return 64-bit unsigned integer which is the result of conversion
 *
 *******************************************************************************************
 */
static  __inline__  __storage_uint64_t  storage_uint2ull(unsigned int a)
{
    __storage_uint64_t     _ULL_;
    _ULL_.low = (a);
    _ULL_.high = 0;
    return(_ULL_);
}

/**
 *******************************************************************************************
 *
 * @brief The storage_intint2ll is a local private function which   2Xsigned
 * integer to signed 64-bit value
 *
 * @param[in]  a The first integer
 * @param[out]  b The second integer
 * @see
 *
 * @return 64-bit signed integer which is the result of conversion of 2 integers
 *
 *******************************************************************************************
 */
static  __inline__  __storage_int64_t   storage_intint2ll(int a, int b)
{
    __storage_int64_t     _LL_;
    _LL_.low = (b);
    _LL_.high = (a);
    return(_LL_);
}

/**
 *******************************************************************************************
 *
 * @brief The storage_intuint2ll is a local private function which converts a signed and
 * an unsigned integer to 64-bit value signed value
 *
 * @param[in]  a The first integer
 * @param[out]  b The second integer
 * @see
 *
 * @return 64-bit signed integer which is the result of conversion of 2 integers
 *
 *******************************************************************************************
 */
static  __inline__  __storage_int64_t   storage_intuint2ll(int a, unsigned int b)
{
    __storage_int64_t     _LL_;
    _LL_.low = (b);
    _LL_.high = (a);
    return(_LL_);
}

/**
 *******************************************************************************************
 *
 * @brief The storage_intint2ull is a local private function which converts 2Xsigned
 * to 64-bit value unsigned value
 *
 * @param[in]  a The first integer
 * @param[out]  b The second integer
 * @see
 *
 * @return 64-bit signed integer which is the result of conversion of 2 integers
 *
 *******************************************************************************************
 */
static  __inline__  __storage_uint64_t  storage_intint2ull(int a, int b)
{
    __storage_uint64_t     _ULL_;
    _ULL_.low = (b);
    _ULL_.high = (a);
    return(_ULL_);
}

/**
 *******************************************************************************************
 *
 * @brief The storage_uintuint2ull is a local private function which converts
 * 2xunsigned integers and returns a 64-bit unsigned integer
 *
 * @param[in]  a The first parameter
 * @param[out]  b The second parameter
 * @see
 *
 * @return 64-bit unsigned integer which is the result of divison of both parameters
 *
 *******************************************************************************************
 */
static  __inline__  __storage_uint64_t  storage_uintuint2ull(unsigned int a, unsigned int b)
{
    __storage_uint64_t     _ULL_;
    _ULL_.low = (b);
    _ULL_.high = (a);
    return(_ULL_);
}

#define storage_ll2int(a)   ((int32_t)(a).low)
/**
 *******************************************************************************************
 *
 * @brief The storage_ll2ull is a local private function which converts a 64-bit
 * signed integer to 64-bit unsigned integer
 *
 * @param[in]  a The first parameter
 * @param[out]  b The second parameter
 * @see
 *
 * @return 64-bit unsigned integer which is the result of conversion
 *
 *******************************************************************************************
 */
static  __inline__  __storage_uint64_t  storage_ll2ull(__storage_int64_t a)
{
    __storage_uint64_t     _ULL_;
    _ULL_.low = a.low;
    _ULL_.high = a.high;
    return(_ULL_);
}

/**
 *******************************************************************************************
 *
 * @brief The storage_ull2ll is a local  private function which converts a
 * 64-bit unsigned integer to 64-bit signed integer
 *
 * @param[in]  a The first parameter
 * @param[out]  b The second parameter
 * @see
 *
 * @return 64-bit signed integer which is the result of conversion
 *
 *******************************************************************************************
 */
static  __inline__  __storage_int64_t   storage_ull2ll(__storage_uint64_t a)
{
    __storage_int64_t     _LL_;
    _LL_.low = a.low;
    _LL_.high = a.high;
    return(_LL_);
}

/**
 *******************************************************************************************
 *
 * @brief The storage_ll_add is a local private function which perform addition
 * between 2xsigned 64 integers and returns a 64-bit signed integer
 *
 * @param[in]  a The first parameter
 * @param[out]  b The second parameter
 * @see
 *
 * @return 64-bit signed integer which is the result of addition of both parameters
 *
 *******************************************************************************************
 */
static  __inline__  __storage_int64_t   storage_ll_add(__storage_int64_t a, __storage_int64_t b)
{
    __storage_int64_t     _LL_;
    _LL_.low = (a).low + (b).low;
    _LL_.high = (a).high+(b).high+(_LL_.low<(a).low);
    return(_LL_);
}

/**
 *******************************************************************************************
 *
 * @brief The storage_ull_add is a private function which perform addition
 * between 2xunsigned 64 integers and returns a 64-bit unsigned integer
 *
 * @param[in]  a The first parameter
 * @param[out]  b The second parameter
 * @see
 *
 * @return 64-bit unsigned integer which is the result of addition of both parameters
 *
 *******************************************************************************************
 */
static  __inline__  __storage_uint64_t  storage_ull_add(__storage_uint64_t a, __storage_uint64_t b)
{
    __storage_uint64_t     _ULL_;
    _ULL_.low = (a).low + (b).low;
    _ULL_.high = (a).high + (b).high + (_ULL_.low < (a).low);
    return(_ULL_);
}

/**
 *******************************************************************************************
 *
 * @brief The storage_ll_and is a private function which perform a bitwise or
 * between 2xsigned 64 integers and returns a 64-bit signed integer
 *
 * @param[in]  a The first parameter
 * @param[out]  b The second parameter
 * @see
 *
 * @return 64-bit signed integer which is the result of bitwise AND'ing of both parameters
 *
 *******************************************************************************************
 */
static  __inline__  __storage_int64_t   storage_ll_and(__storage_int64_t a, __storage_int64_t b)
{
    __storage_int64_t     _LL_;
    _LL_.low = (a).low & (b).low;
    _LL_.high = (a).high & (b).high;
     return(_LL_);
}

#define storage_ll_div(a, b)    (LL_CHECK_EXP(storage_ll_div, a)    \
             LL_CHECK_EXP(storage_ll_div, b)    \
             storage_ll_div_fct((a), (b)))

#define storage_ull_div(a, b)   (LL_CHECK_EXP(storage_ull_div, a)   \
            LL_CHECK_EXP(storage_ull_div, b)   \
            storage_ull_div_fct((a), (b)))

#define storage_ll_mul(a, b)    (LL_CHECK_EXP(storage_ll_mul, a)    \
             LL_CHECK_EXP(storage_ll_mul, b)    \
             storage_ll_mul_fct((a), (b)))

#define storage_ull_mul(a, b)    (LL_CHECK_EXP(storage_ull_mul, a)  \
             LL_CHECK_EXP(storage_ull_mul, b)   \
             storage_ull_mul_fct((a), (b)))

/**
 *******************************************************************************************
 *
 * @brief The storage_ll_neg is a private function which perform negation(2's Complement)
 * of signed 64 integers and returns a 64-bit signed integer
 *
 * @param[in]  a The  parameter to be negated
 * @see
 *
 * @return 64-bit signed integer which is the result of negation of parameter
 *
 *******************************************************************************************
*/
static  __inline__  __storage_int64_t   storage_ll_neg(__storage_int64_t a)
{
    __storage_int64_t     _LL_;
    _LL_.low = ~(a).low + 1;
    _LL_.high = ~(a).high + (_LL_.low == 0);
    return(_LL_);
}

/**
 *******************************************************************************************
 *
 * @brief The storage_ll_not is a private function which perform a bitwise not
 * of signed 64 integer and returns a 64-bit signed integer.
 *
 * @param[in]  a The first parameter
 * @see
 *
 * @return 64-bit signed integer which is the result of bitwise Not of parameter a.
 *
 *******************************************************************************************
 */
static  __inline__  __storage_int64_t   storage_ll_not(__storage_int64_t a)
{
    __storage_int64_t     _LL_;
    _LL_.low = ~(a).low;
    _LL_.high = ~(a).high;
    return(_LL_);
}

/**
 *******************************************************************************************
 *
 * @brief The storage_ll_or is a private function which perform bitwise OR
 * between 2xsigned 64 integers and returns a 64-bit signed integer
 *
 * @param[in]  a The first parameter
 * @param[out]  b The second parameter
 * @see
 *
 * @return 64-bit signed integer which is the result of bitwise OR  of both parameters
 *
 *******************************************************************************************
 */
static  __inline__  __storage_int64_t storage_ll_or(__storage_int64_t a, __storage_int64_t b)
{
    __storage_int64_t     _LL_;
    _LL_.low = (a).low | (b).low;
    _LL_.high = (a).high | (b).high;
    return(_LL_);
}

/**
 *******************************************************************************************
 *
 * @brief The storage_ll_shl is a private function which perform perform the left shift
 * of 64-bit signed integer by n positions and returns the 64-bit signed value
 *
 * @param[in]  a 64-bit signed integer to be shifted
 * @param[out]  n No of positions to be shifted
 * @see
 *
 * @return 64-bit signed integer which is the result of left shift of parameter a
 *
 *******************************************************************************************
 */
static  __inline__  __storage_int64_t storage_ll_shl(__storage_int64_t a, int n)
{
    __storage_int64_t     _LL_;

    if (n == 0)
    {
        return(a);
    }

    _LL_.low = n;

    if (n < 32)
    {
        _LL_.high = (a).high << _LL_.low | (a).low >> (32 - _LL_.low);
        _LL_.low = (a).low << _LL_.low;
    }
    else
    {
        _LL_.high = (a).low << (_LL_.low - 32);
        _LL_.low = 0;
    }

    return(_LL_);
}

/**
 *******************************************************************************************
 *
 * @brief The storage_ull_shl is a private function which perform perform the left shift
 * of 64-bit unsigned integer by n positions and returns the 64-bit unsigned value
 *
 * @param[in]  a 64-bit unsigned integer to be shifted
 * @param[out]  n The no of positions to be shifted
 * @see
 *
 * @return 64-bit unsigned integer which is the result of left shift of parameter a
 *
 *******************************************************************************************
 */
static __inline__ __storage_uint64_t storage_ull_shl(__storage_uint64_t a, int n)
{
    __storage_uint64_t     _ULL_;

    if (n == 0)
    {
        return(a);
    }

    _ULL_.low = n;

    if (n < 32)
    {
        _ULL_.high = (a).high << _ULL_.low | (a).low >> (32 - _ULL_.low);
        _ULL_.low = (a).low << _ULL_.low;
    }
    else
    {
        _ULL_.high = (a).low << (_ULL_.low - 32);
        _ULL_.low = 0;
    }

    return(_ULL_);
}

/**
 *******************************************************************************************
 *
 * @brief The storage_ll_shr is a private function which perform perform the right shift
 * of 64-bit signed integer by n positions and returns the 64-bit signed value
 *
 * @param[in]  a 64-bit signed integer to be shifted
 * @param[out]  n The no of positions to be shifted
 * @see
 *
 * @return 64-bit signed integer which is the result of right shift of parameter a
 *
 *******************************************************************************************
 */

static  __inline__  __storage_int64_t storage_ll_shr(__storage_int64_t a, int n)
{
    __storage_int64_t     _LL_;

    if (n == 0)
    {
        return(a);
    }

    _LL_.high = (n);

    if (n < 32)
    {
        _LL_.low = (a).low >> _LL_.high | (a).high << (32 - _LL_.high);
        _LL_.high = (a).high >> _LL_.high;
    }
    else
    {
        _LL_.low = (a).high >> (_LL_.high - 32);
        _LL_.high = (a).high < 0 ? -1 : 0;
    }
    return(_LL_);
}

/**
 *******************************************************************************************
 *
 * @brief The storage_ll_sub is a local  private function which perform subtraction
 * between 2xsigned 64 integers and returns a 64-bit signed integer
 *
 * @param[in]  a The first parameter
 * @param[out]  b The second parameter
 * @see
 *
 * @return 64-bit signed integer which is the result of subtraction of b from a
 *
 *******************************************************************************************
 */
static  __inline__  __storage_int64_t storage_ll_sub(__storage_int64_t a, __storage_int64_t b)
{
    __storage_int64_t     _LL_;
    _LL_.low = (a).low - (b).low;
    _LL_.high = (a).high-(b).high-((a).low<(b).low);
    return(_LL_);
}

/**
 *******************************************************************************************
 *
 * @brief The storage_ull_sub is a local  private function which perform subtraction
 * between 2xunsigned 64 integers and returns a 64-bit unsigned integer
 *
 * @param[in]  a The first parameter
 * @param[out]  b The second parameter
 * @see
 *
 * @return 64-bit unsigned integer which is the result of subtraction of b from a
 *
 *******************************************************************************************
 */
static  __inline__  __storage_uint64_t storage_ull_sub(__storage_uint64_t a, __storage_uint64_t b)
{
    __storage_uint64_t  _ULL_;
    _ULL_.low = (a).low - (b).low;
    _ULL_.high = (a).high - (b).high - ((a).low < (b).low);
    return(_ULL_);
}

/**
 *******************************************************************************************
 *
 * @brief The storage_ll_ushr is a private function which perform perform the right shift
 * of 64-bit signed integer by n positions and returns the 64-bit signed value
 *
 * @param[in]  a 64-bit signed integer to be shifted
 * @param[out]  n The no of positions to be shifted
 * @see
 *
 * @return 64-bit signed integer which is the result of right shift of parameter a
 *
 *******************************************************************************************
 */
static  __inline__  __storage_int64_t storage_ll_ushr(__storage_int64_t a, int n)
{
    __storage_int64_t     _LL_;

    if (n == 0)
    {
        return(a);
    }

    _LL_.high = n;

    if (n < 32)
    {
        _LL_.low = (a).low >> _LL_.high | (a).high << (32 - _LL_.high);
        _LL_.high = (int32_t)(a).high >> _LL_.high;
    }
    else
    {
        _LL_.low = (int32_t)(a).high >>(_LL_.high - 32);
        _LL_.high = 0;
    }

    return(_LL_);
}

/**
 *******************************************************************************************
 *
 * @brief The storage_ull_ushr is a private function which perform perform the right shift
 * of 64-bit unsigned integer by n positions and returns the 64-bit unsigned value
 *
 * @param[in]  a 64-bit unsigned integer to be shifted
 * @param[out]  n The no of positions to be shifted
 * @see
 *
 * @return 64-bit unsigned integer which is the result of right shift of parameter a
 *
 *******************************************************************************************
 */

static    __inline__    __storage_uint64_t storage_ull_ushr(__storage_uint64_t a, int n)
{
    __storage_uint64_t _ULL_;

    if (n == 0)
    {
        return(a);
    }

    _ULL_.high = n;

    if (n < 32)
    {
        _ULL_.low = (a).low >> _ULL_.high | (a).high << (32 - _ULL_.high);
        _ULL_.high = (a).high >> _ULL_.high;
    }
    else
    {
        _ULL_.low = (a).high >> (_ULL_.high - 32);
        _ULL_.high = 0;
    }

    return(_ULL_);
}

/**
 *******************************************************************************************
 *
 * @brief The storage_ll_xor is a private function which perform bitwise XOR
 * between 2xsigned 64 integers and returns a 64-bit signed integer
 *
 * @param[in]  a The first parameter
 * @param[out]  b The second parameter
 * @see
 *
 * @return 64-bit signed integer which is the result of bitwise XOR of both parameters
 *
 *******************************************************************************************
 */
static  __inline__  __storage_int64_t storage_ll_xor(__storage_int64_t a, __storage_int64_t b)
{
    __storage_int64_t     _LL_;
    _LL_.low = (a).low ^ (b).low;
    _LL_.high = (a).high ^ (b).high;
    return(_LL_);
}

#define storage_ll_rem(a, b) (LL_CHECK_EXP(storage_ll_rem, a)    \
                         LL_CHECK_EXP(storage_ll_rem, b)    \
                         storage_ll_rem_fct((a), (b)))

#if 0
#define storage_ll2float(a)  ((CMAOS_Float32)storage_ll2double(a))
#define storage_ll2double(a) ((CMAOS_Float64)((a).high *                 \
                                   ((CMAOS_Float64)STORAGE_UINT_MAX + 1) +  \
                                   (a).low))

#define storage_float2ll(f)  (storage_double2ll((CMAOS_Float64)(f)))

static  __inline__  __storage_int64_t storage_double2ll(double f)
{
    __storage_int64_t     _LL_;

    if (f > 0)
    {
        _LL_.high = (int32_t)((CMAOS_Float64)(f) / ((CMAOS_Float64)STORAGE_UINT_MAX + (CMAOS_Float64)1));
        _LL_.low = (int32_t)((CMAOS_Float64)(f)-(CMAOS_Float64)_LL_.high*((CMAOS_Float64)STORAGE_UINT_MAX +(CMAOS_Float64)1));
        return(_LL_);
    }
    else
    {
        _LL_.high = (int32_t)((CMAOS_Float64)(-(f)) / ((CMAOS_Float64)STORAGE_UINT_MAX + (CMAOS_Float64)1));
        _LL_.low = (int32_t)((CMAOS_Float64)(-(f))-(CMAOS_Float64)_LL_.high*((CMAOS_Float64)STORAGE_UINT_MAX +(CMAOS_Float64)1));
        return(storage_ll_neg(_LL_));
    }
}
#endif

#define storage_ll_ltz(a)    ((a).high < 0)
#define storage_ll_gtz(a)    ((a).high > 0)
#define storage_ll_lez(a)    ((a).high <= 0)
#define storage_ll_gez(a)    ((a).high >= 0)
#define storage_ll_eqz(a)    (((a).high == 0) && ((a).low == 0))

#define storage_ll_eq(a, b)  (LL_CHECK_EXP(storage_ll_eq, a)     \
                         LL_CHECK_EXP(storage_ll_eq, b)     \
                         ((a).high == (b).high) &&  \
                         ((a).low == (b).low))

#define storage_ll_ne(a,b)   (LL_CHECK_EXP(storage_ll_ne, a)     \
                         LL_CHECK_EXP(storage_ll_ne, b)     \
                         ((a).high != (b).high) ||  \
                         ((a).low != (b).low))

#define storage_ll_ge(a, b)  (LL_CHECK_EXP(storage_ll_ge, a)                             \
                         LL_CHECK_EXP(storage_ll_ge, b)                             \
                         ((a).high > (b).high) ||                           \
                         (((a).high == (b).high) && ((a).low >= (b).low)))

#define storage_ll_le(a, b)  (LL_CHECK_EXP(storage_ll_le, a)                             \
                         LL_CHECK_EXP(storage_ll_le, b)                             \
                         ((a).high < (b).high) ||                           \
                         (((a).high == (b).high) && ((a).low <= (b).low)))

#define storage_ll_lt(a, b)  (LL_CHECK_EXP(storage_ll_lt, a)                             \
                         LL_CHECK_EXP(storage_ll_lt, b)                             \
                         ((a).high < (b).high) ||                           \
                         (((a).high == (b).high) && ((a).low < (b).low)))

#define storage_ll_gt(a, b)  (LL_CHECK_EXP(storage_ll_gt, a)                             \
                         LL_CHECK_EXP(storage_ll_gt, b)                             \
                         ((a).high > (b).high) ||                           \
                         (((a).high == (b).high) && ((a).low > (b).low)))

extern  __storage_int64_t   storage_ll_zero_const;
extern  __storage_int64_t   storage_ll_one_const;

extern  __storage_int64_t   storage_ll_min_const;
extern  __storage_int64_t   storage_ll_max_const;

extern  __storage_int64_t   storage_ll_mul_fct(__storage_int64_t a, __storage_int64_t b);
extern  __storage_uint64_t  storage_ull_mul_fct(__storage_uint64_t a, __storage_uint64_t b);
extern  __storage_int64_t   storage_ll_div_fct(__storage_int64_t a, __storage_int64_t b);
extern  __storage_uint64_t  storage_ull_div_fct(__storage_uint64_t a, __storage_uint64_t b);
extern  __storage_int64_t   storage_ll_rem_fct(__storage_int64_t a, __storage_int64_t b);

#define GET_64(_l,_addr) ( ((int32_t *)&(_l))[0] = ((int32_t*)(_addr))[0], \
                              ((int32_t *)&(_l))[1] = ((int32_t*)(_addr))[1], (_l))

#define SET_64(_l, _addr, _v) ( (_l) = (_v),                    \
                                   ((int32_t*)(_addr))[0] = ((int32_t *)&(_l))[0], \
                                   ((int32_t*)(_addr))[1] = ((int32_t *)&(_l))[1])
#else
#if 0
#   define  _LL_    g_ll_for_macros
#endif
extern __storage_int64_t    _LL_;
extern __storage_uint64_t   _ULL_;

#define  DEFINE_LONG_LONG_TMP_VARIABLE   __storage_int64_t   _LL_;
#define  DEFINE_ULONG_LONG_TMP_VARIABLE  __storage_uint64_t  _ULL_;


#define storage_initintint2ll(a, b)  { (int32_t)(a), (int32_t)(b) }
#define storage_initint2ll(a)        initintint2ll(0, a)

#define storage_ll_high(a)   ((int32_t)((a).high))
#define storage_ll_low(a)    ((uint32_t)((a).low))

#define storage_ull_high(a)  ((uint32_t)((a).high))
#define storage_ull_low(a)   ((uint32_t)((a).low))

#define storage_int2ll(a)    (LL_CHECK_EXP(int2ll, a)                    \
                         _LL_.low = (a),                            \
                         _LL_.high = ((int32_t)(a) >= 0) ? 0 : -1,  \
                         _LL_)

#define storage_uint2ll(a)   (LL_CHECK_EXP(uint2ll, a)   \
                         _LL_.low = (a),            \
                         _LL_.high = 0,             \
                         _LL_)
#define storage_uint2ull(a)  (LL_CHECK_EXP(uint2ll, a)   \
                         _ULL_.low = (a),           \
                         _ULL_.high = 0,                \
                         _ULL_)



#define storage_intint2ll(a, b)  (LL_CHECK_EXP(storage_intint2ll, a) \
                             LL_CHECK_EXP(storage_intint2ll, b) \
                             _LL_.low = (b),            \
                             _LL_.high = (a),           \
                             _LL_)

#define storage_intuint2ll(a, b) (LL_CHECK_EXP(storage_intuint2ll, a)    \
                             LL_CHECK_EXP(storage_intuint2ll, b)    \
                             _LL_.low = (b),            \
                             _LL_.high = (a),           \
                             _LL_)

#define storage_intint2ull(a, b) (LL_CHECK_EXP(storage_intint2ull, a)    \
                             LL_CHECK_EXP(storage_intintu2ll, b)    \
                             _ULL_.low = (b),           \
                             _ULL_.high = (a),          \
                             _ULL_)

#define storage_uintuint2ull(a, b)   (LL_CHECK_EXP(storage_uintuint2ull, a)  \
                            LL_CHECK_EXP(storage_uintuintu2ll, b)   \
                            _ULL_.low = (b),    \
                            _ULL_.high = (a),   \
                            _ULL_)

#define storage_ll2int(a)    ((int32_t)(a).low)

#define storage_ll2ull(a)    (LL_CHECK_EXP(uint2ll, a)   \
                         _ULL_.low = a.low,         \
                         _ULL_.high = a.high,               \
                         _ULL_)
#define storage_ull2ll(a)    (LL_CHECK_EXP(uint2ll, a)   \
                         _LL_.low = a.low,          \
                         _LL_.high = a.high,                \
                         _LL_)



#define storage_ll_add(a, b) (LL_CHECK_EXP(storage_ll_add, a)                            \
                         LL_CHECK_EXP(storage_ll_add, b)                            \
                         _LL_.low = (a).low + (b).low,                      \
                         _LL_.high = (a).high+(b).high+(_LL_.low<(a).low),  \
                         _LL_)

#define storage_ull_add(a, b)    (LL_CHECK_EXP(storage_ull_add, a)    \
                        LL_CHECK_EXP(storage_ull_add, b)    \
                        _ULL_.low = (a).low + (b).low,  \
                        _ULL_.high = (a).high + (b).high + (_ULL_.low < (a).low),    \
                        _ULL_)

#define storage_ll_and(a, b) (LL_CHECK_EXP(ll_and, a)            \
                         LL_CHECK_EXP(storage_ll_and, b)            \
                         _LL_.low = (a).low & (b).low,      \
                         _LL_.high = (a).high & (b).high,   \
                         _LL_)

#define storage_ll_div(a, b) (LL_CHECK_EXP(storage_ll_div, a)    \
                         LL_CHECK_EXP(storage_ll_div, b)    \
                         storage_ll_div_fct((a), (b)))

#define storage_ull_div(a, b) (LL_CHECK_EXP(storage_ull_div, a)    \
                        LL_CHECK_EXP(storage_ull_div, b)    \
                        storage_ull_div_fct((a), (b)))

#define storage_ll_mul(a, b) (LL_CHECK_EXP(storage_ll_mul, a)    \
                         LL_CHECK_EXP(storage_ll_mul, b)    \
                         storage_ll_mul_fct((a), (b)))

#define storage_ull_mul(a, b)    (LL_CHECK_EXP(storage_ull_mul, a)   \
                        LL_CHECK_EXP(storage_ull_mul, b)    \
                        storage_ull_mul_fct((a), (b)))

#define storage_ll_neg(a)    (LL_CHECK_EXP(ll_neg, a)                    \
                         _LL_.low = ~(a).low + 1,                   \
                         _LL_.high = ~(a).high + (_LL_.low == 0),   \
                         _LL_)

#define storage_ll_not(a)    (LL_CHECK_EXP(storage_ll_not, a)    \
                         _LL_.low = ~(a).low,       \
                         _LL_.high = ~(a).high,     \
                         _LL_)

#define storage_ll_or(a, b)  (LL_CHECK_EXP(storage_ll_or, a)             \
                         LL_CHECK_EXP(storage_ll_or, b)             \
                         _LL_.low = (a).low | (b).low,      \
                         _LL_.high = (a).high | (b).high,   \
                         _LL_)

#define storage_ll_shl(a, n) (LL_CHECK_EXP(storage_ll_shl, a)                    \
                         (n) == 0 ? a :                             \
                         ((_LL_.low = (n)) < 32 ?                   \
                          (_LL_.high = (a).high << _LL_.low |       \
                           (a).low >> (32 - _LL_.low),              \
                           _LL_.low = (a).low << _LL_.low)          \
                          :                                         \
                          (_LL_.high = (a).low << (_LL_.low - 32),  \
                           _LL_.low = 0),                           \
                          _LL_))

#define storage_ull_shl(a, n)    (LL_CHECK_EXP(storage_ull_shl, a)   \
                        (n) == 0 ? a :                                  \
                        ((_ULL_.low = (n)) < 32 ?                       \
                        (_ULL_.high = (a).high << _ULL_.low |           \
                        (a).low >> (32 - _ULL_.low),                    \
                        _ULL_.low = (a).low << _ULL_.low)               \
                        :                                               \
                        (_ULL_.high = (a).low << (_ULL_.low - 32),      \
                        _ULL_.low = 0),                                 \
                        _ULL_))

#define storage_ll_shr(a, n) (LL_CHECK_EXP(storage_ll_shr, a)                    \
                         (n) == 0 ? a :                             \
                         ((_LL_.high = (n)) < 32 ?                  \
                          (_LL_.low = (a).low >> _LL_.high |        \
                           (a).high << (32 - _LL_.high),            \
                          _LL_.high = (a).high >> _LL_.high)        \
                         :                                          \
                         (_LL_.low = (a).high >> (_LL_.high - 32),  \
                          _LL_.high = (a).high < 0 ? -1 : 0),       \
                         _LL_))

#define storage_ll_sub(a, b) (LL_CHECK_EXP(storage_ll_sub, a)                            \
                         LL_CHECK_EXP(storage_ll_sub, b)                            \
                         _LL_.low = (a).low - (b).low,                      \
                         _LL_.high = (a).high-(b).high-((a).low<(b).low),   \
                         _LL_)

#define storage_ull_sub(a, b)    (LL_CHECK_EXP(storage_ull_sub, a)   \
                        LL_CHECK_EXP(storage_ull_sub, b)   \
                        _ULL_.low = (a).low - (b).low, \
                        _ULL_.high = (a).high - (b).high - ((a).low < (b).low),    \
                        _ULL_)

#define storage_ll_ushr(a, n) (LL_CHECK_EXP(storage_ll_ushr, a)                          \
                          (n) == 0 ? a :                                    \
                          ((_LL_.high = (n)) < 32 ?                         \
                           (_LL_.low = (a).low >> _LL_.high |               \
                            (a).high << (32 - _LL_.high),                   \
                            _LL_.high = (int32_t)(a).high >> _LL_.high)     \
                           :                                                \
                           (_LL_.low = (int32_t)(a).high >>(_LL_.high - 32),    \
                            _LL_.high = 0),                                 \
                           _LL_))

/* unsigned shift right operation for unsigned 64-bit */
#define storage_ull_ushr(a, n) (LL_CHECK_EXP(storage_ull_ushr, a)       \
                        (n) == 0 ? a :                                      \
                        ((_ULL_.high = (n)) < 32 ?                          \
                        (_ULL_.low = (a).low >> _ULL_.high |                \
                        (a).high << (32 - _ULL_.high),                      \
                        _ULL_.high = (a).high >> _ULL_.high)                \
                        :                                                   \
                        (_ULL_.low = (a).high >> (_ULL_.high - 32),         \
                        _ULL_.high = 0),                                    \
                        _ULL_))

#define storage_ll_xor(a, b) (LL_CHECK_EXP(storage_ll_xor, a)            \
                         LL_CHECK_EXP(storage_ll_xor, b)            \
                         _LL_.low = (a).low ^ (b).low,      \
                         _LL_.high = (a).high ^ (b).high,   \
                         _LL_)

#define storage_ll_rem(a, b) (LL_CHECK_EXP(storage_ll_rem, a)    \
                         LL_CHECK_EXP(storage_ll_rem, b)    \
                         storage_ll_rem_fct((a), (b)))

#define storage_ll2float(a)  ((Float32)storage_ll2double(a))
#define storage_ll2double(a) ((Float64)((Float64)((a).high) *                    \
                                   ((Float64)STORAGE_UINT_MAX + (Float64)1) +   \
                                   (Float64)((a).low)))

#define storage_float2ll(f)  (storage_double2ll((Float64)(f)))
#if 0
#define storage_double2ll(f) (LL_CHECK_EXP(storage_double2ll, f)                         \
                         (((f) > (Float64)0) ?                                      \
                        ll_neg(_LL_)))
                         (_LL_.high = (int32_t)((f) / ((Float64)STORAGE_UINT_MAX + (Float64)1)),        \
                          _LL_.low = (int32_t)((f)-((Float64)_LL_.high)*((Float64)STORAGE_UINT_MAX +(Float64)1)),   \
                          _LL_)                                             \
                         :                                                  \
                         (_LL_.high = (int32_t)(-(f) / ((Float64)STORAGE_UINT_MAX + (Float64)1)),       \
                          _LL_.low = (int32_t)(-(f)-((Float64)_LL_.high)*((Float64)STORAGE_UINT_MAX +(Float64)1)),  \
                          _LL_)
#endif
#define storage_double2ll(f) (LL_CHECK_EXP(storage_double2ll, f)                         \
                         (((f) > (Float64)0) ?                                      \
                         (ll_neg(_LL_) \
			  _LL_.high = (int32_t)((f) / ((Float64)STORAGE_UINT_MAX + (Float64)1)),        \
                          _LL_.low = (int32_t)((f)-((Float64)_LL_.high)*((Float64)STORAGE_UINT_MAX +(Float64)1)))   \
                         :                                                  \
                         (_LL_.high = (int32_t)(-(f) / ((Float64)STORAGE_UINT_MAX + (Float64)1)),       \
                          _LL_.low = (int32_t)(-(f)-((Float64)_LL_.high)*((Float64)STORAGE_UINT_MAX +(Float64)1)))) \
			  _LL_)
#define storage_ll_ltz(a)    ((a).high < 0)
#define storage_ll_gtz(a)    ((a).high > 0)
#define storage_ll_lez(a)    ((a).high <= 0)
#define storage_ll_gez(a)    ((a).high >= 0)
#define storage_ll_eqz(a)    (((a).high == 0) && ((a).low == 0))

#define storage_ll_eq(a, b)  (LL_CHECK_EXP(storage_ll_eq, a)     \
                         LL_CHECK_EXP(storage_ll_eq, b)     \
                         ((a).high == (b).high) &&  \
                         ((a).low == (b).low))

#define storage_ll_ne(a,b)   (LL_CHECK_EXP(storage_ll_ne, a)     \
                         LL_CHECK_EXP(storage_ll_ne, b)     \
                         ((a).high != (b).high) ||  \
                         ((a).low != (b).low))
#if 0
#define storage_ll_ge(a, b)  (LL_CHECK_EXP(storage_ll_ge, a)                             \
                         LL_CHECK_EXP(storage_ll_ge, b)                             \
                         (((a).high == (b).high) && ((a).low >= (b).low)))
                         ((a).high > (b).high) ||                           \

#endif
#define storage_ll_ge(a, b) \
                         ((((a).high == (b).high) && ((a).low >= (b).low)) ||  \
                         ((a).high > (b).high))

#define storage_ll_le(a, b)  (LL_CHECK_EXP(storage_ll_le, a)                             \
                         LL_CHECK_EXP(storage_ll_le, b)                             \
                         ((a).high < (b).high) ||                           \
                         (((a).high == (b).high) && ((a).low <= (b).low)))

#define storage_ll_lt(a, b)  (LL_CHECK_EXP(storage_ll_lt, a)                             \
                         LL_CHECK_EXP(storage_ll_lt, b)                             \
                         ((a).high < (b).high) ||                           \
                         (((a).high == (b).high) && ((a).low < (b).low)))

#define storage_ll_gt(a, b)  (LL_CHECK_EXP(storage_ll_gt, a)                             \
                         LL_CHECK_EXP(storage_ll_gt, b)                             \
                         ((a).high > (b).high) ||                           \
                         (((a).high == (b).high) && ((a).low > (b).low)))

extern  __storage_int64_t   storage_ll_zero_const;
extern  __storage_int64_t   storage_ll_one_const;
extern  __storage_int64_t   storage_ll_mone_const;

extern  __storage_int64_t   storage_ll_min_const;
extern  __storage_int64_t   storage_ll_max_const;

extern  __storage_int64_t   storage_ll_mul_fct(__storage_int64_t a, __storage_int64_t b);
extern  __storage_uint64_t  storage_ull_mul_fct(__storage_uint64_t a, __storage_uint64_t b);
extern  __storage_int64_t   storage_ll_div_fct(__storage_int64_t a, __storage_int64_t b);
extern  __storage_uint64_t  storage_ull_div_fct(__storage_uint64_t a, __storage_uint64_t b);
extern  __storage_int64_t   storage_ll_rem_fct(__storage_int64_t a, __storage_int64_t b);


#define GET_INT64(_l,_addr) ( ((int32_t *)&(_l))[0] = ((int32_t*)(_addr))[0], \
                              ((int32_t *)&(_l))[1] = ((int32_t*)(_addr))[1], (_l))

#define SET_INT64(_l, _addr, _v) ( (_l) = (_v),                    \
                                   ((int32_t*)(_addr))[0] = ((int32_t *)&(_l))[0], \
                                   ((int32_t*)(_addr))[1] = ((int32_t *)&(_l))[1])


#endif

#endif  /* HAS_LONG_LONG */

#define MAX_LENGTH_LONG 21

/*
 * The following four macros are only used inside java stubs .c files
 * to copy from or to the java stack
 */

#define STORAGE_GET_DOUBLE(_d,_addr) ( ((int32_t *)&(_d))[0] = ((int32_t*)(_addr))[0], \
                               ((int32_t *)&(_d))[1] = ((int32_t*)(_addr))[1], (_d))

#define STORAGE_SET_DOUBLE(_d, _addr, _v) ( (_d) = (_v),                    \
                                   ((int32_t*)(_addr))[0] = ((int32_t *)&(_d))[0], \
                                   ((int32_t*)(_addr))[1] = ((int32_t *)&(_d))[1])


#endif /* _UTILITIES_LONGLONG_H_ */


