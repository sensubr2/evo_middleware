#ifndef  _LONGLONG_H_
#define  _LONGLONG_H_
/*!
  \file   MhwLongLong.h
  \brief  some \ref Int64 related macros and variables.

  \author Habib GUISSOUMA
  \date   2001-06-15
*/

/* Copyright © 2004 - 2005 : NDS Ltd
 *
 *   PROPRIETARY & CONFIDENTIAL 
 *
 * The copyright of this document is vested in NDS Ltd. without whose prior  
 * written permission its content must not be published, adapted or reproduced
 * in any form or disclosed or issued to any third party.
*/

/* 
** PROJECT      : CMA-S
** PACKAGE      : Basic/Generic
**
** COMPONENT    : MhwLongLong.h
** IDENTIFIER   : $Id: MhwLongLong.h,v 1.1 2004/12/14 13:32:19 jfbertra Exp $
**
** CREATION     : 
** AUTHOR       : 
**
** DESCRIPTION  : 
*/


/*!
  \defgroup INT64MACROS Macros related to the Int64 type
  \ingroup GENERIC
*/

/*! \addtogroup INT64MACROS
 * @{
 */

#include    <limits.h>
#include "cwb_friend.h"

#ifdef  DEBUG_MHW
#   define  DEBUG_LL_CHECK_RESERVE
#endif  /* DEBUG */

#define LL_CHECK_VAR    _LL_check_var
#define DEFINE_LONG_LONG_CHECK_VARIABLE Int LL_CHECK_VAR;

extern  DEFINE_LONG_LONG_CHECK_VARIABLE
    
#ifndef DEBUG_LL_CHECK_RESERVE

#   define  LL_CHECK_EXP(MACRO, EXP)

#else   /* DEBUG_LL_CHECK_RESERVE */

#   include <MhwDebug.h>
extern  void    exit(int);

#   define  LL_CHECK_EXP(MACRO, EXP)                                \
    ((((LL_CHECK_VAR != 0) ?                                            \
      (PERROR(0, ERR_UNKNOWN,                                       \
              ("Long long macro '%s' inside another one\n"          \
               "possible global variable clash !", #MACRO)),        \
      exit(0)) :                                                    \
      (void)((LL_CHECK_VAR = 1)), (void)(EXP)), (LL_CHECK_VAR = 0)),)

#endif  /* DEBUG_LL_CHECK_RESERVE */

#ifdef  HAS_LONG_LONG
#if 0
#   define  DEFINE_LONG_LONG_TMP_VARIABLE

#   define initint2ll(a)    (a)
#   define initintint2ll(a, b)    (a)
    
#   define ll_high(a)  (a)
#   define ll_low(a)   (a)

#   define int2ll(a)   (a)
    
#   define uint2ll(a)  (a)
    
#   define intint2ll(a,b)  (a)
    
#   define ll2int(a)    (a)
    
#   define ll_add(a, b)   (a)
    

#   define ll_and(a, b)  (a)
    
#   define ll_div(a, b)  (a)
    
#   define ll_mul(a, b)  (a)
    
#   define ll_neg(a)    (a)
#   define ll_not(a)    (a)
    
#   define ll_or(a, b)   (a)
    
#   define ll_shl(a, n)  (a)
    
#   define ll_shr(a, n)  (a)
    

#   define ll_sub(a, b)   (a)

#   define ll_ushr(a, n)  (a)
    
#   define ll_xor(a, b)    (a)
    
#   define ll_rem(a, b)    (a)
#   define ll2float(a)     (a)
#   define ll2double(a)    (a)
                             
#   define float2ll(f)
#   define double2ll(f)

#   define ll_ltz(ll)  (ll)


#   define ll_gtz(ll)   (ll)
#   define ll_lez(ll)   (ll)
#   define ll_gez(ll)   (ll)
#   define ll_eqz(a)     (a)
#   define ll_eq(a, b)  (a)
                             
#   define ll_ne(a, b)   (a)
                             
#   define ll_ge(a, b)  (a)
                             
#   define ll_le(a, b)   (a)
                             
#   define ll_lt(a, b)   (a)
                             
#   define ll_gt(a, b)   (a)


#   define ll_zero_const   0
#   define ll_one_const    0
#   define ll_mone_const   0

#   define ll_min_const    0
#   define ll_max_const    0

#define GET_INT64(_l,_addr)

#define SET_INT64(_l, _addr, _v)

/*************************************************************************/
#else

#   define  DEFINE_LONG_LONG_TMP_VARIABLE

#   define initint2ll(a)        ((Int64)(a))
#   define initintint2ll(a, b)  (((Int64)(a)<<32) | (Card32)(b))

#   define ll_high(a)       ((Int32)((a)>>32))
#   define ll_low(a)        ((Card32)(a))

#   define int2ll(a)        (LL_CHECK_EXP(int2ll, a) (Int64)(a))

#   define uint2ll(a)       (LL_CHECK_EXP(uint2ll, a)   \
                             (Card64)(Card32)(a))

#   define intint2ll(a,b)   (LL_CHECK_EXP(intint2ll, a),LL_CHECK_EXP(intint2ll, b),((Int64)(a)<<32) | (Card32)(b))

#   define ll2int(a)        ((Int32)(a))

#   define ll_add(a, b)     (LL_CHECK_EXP(ll_add, a)            \
                             LL_CHECK_EXP(ll_add, b) (a) + (b))


#   define ll_and(a, b)     (LL_CHECK_EXP(ll_and, a)                \
                             LL_CHECK_EXP(ll_and, b)  (a) & (b))

#   define ll_div(a, b)     (LL_CHECK_EXP(ll_div, a)            \
                             LL_CHECK_EXP(ll_div, b) (a) / (b))

#   define ll_mul(a, b)     (LL_CHECK_EXP(ll_mul, a)            \
                             LL_CHECK_EXP(ll_mul, b) (a) * (b))

#   define ll_neg(a)        (LL_CHECK_EXP(ll_neg, a) -(a))
#   define ll_not(a)        (LL_CHECK_EXP(ll_not, a) ~(a))

#   define ll_or(a, b)      (LL_CHECK_EXP(ll_or, a)             \
                             LL_CHECK_EXP(ll_or, b) (a) | (b))

#   define ll_shl(a, n)     (LL_CHECK_EXP(ll_shl, a) (a) << (n))

#   define ll_shr(a, n)     (LL_CHECK_EXP(ll_shr, a) (a) >> (n))


#   define ll_sub(a, b)     (LL_CHECK_EXP(ll_sub, a)            \
                             LL_CHECK_EXP(ll_sub, b) (a) - (b))

#   define ll_ushr(a, n)    (LL_CHECK_EXP(ll_ushr, a) (Card64)(a) >> (n))

#   define ll_xor(a, b)     (LL_CHECK_EXP(ll_xor, a)            \
                             LL_CHECK_EXP(ll_xor, b) (a) ^ (b))

#   define ll_rem(a, b)     (LL_CHECK_EXP(ll_rem, a)            \
                             LL_CHECK_EXP(ll_rem, b) (a) % (b))

#   define ll2float(a)      ((Float32)(a))
#   define ll2double(a)     ((Float64)(a))

#   define float2ll(f)      (LL_CHECK_EXP(float2ll, f) (Int64) (f))
#   define double2ll(f)     (LL_CHECK_EXP(double2ll, f) (Int64)(f))

#   define ll_ltz(ll)       ((ll)<0)


#   define ll_gtz(ll)       ((ll)>0)
#   define ll_lez(ll)       ((ll)<=0)
#   define ll_gez(ll)       ((ll)>=0)
#   define ll_eqz(a)        ((a) == 0)

#   define ll_eq(a, b)      (LL_CHECK_EXP(ll_eq, a)             \
                             LL_CHECK_EXP(ll_eq, b) (a) == (b))

#   define ll_ne(a, b)      (LL_CHECK_EXP(ll_ne, a)             \
                             LL_CHECK_EXP(ll_ne, b) (a) != (b))

#   define ll_ge(a, b)      (LL_CHECK_EXP(ll_ge, a)             \
                             LL_CHECK_EXP(ll_ge, b) (a) >= (b))

#   define ll_le(a, b)      (LL_CHECK_EXP(ll_le, a)             \
                             LL_CHECK_EXP(ll_le, b) (a) <= (b))

#   define ll_lt(a, b)      (LL_CHECK_EXP(ll_lt, a)             \
                             LL_CHECK_EXP(ll_lt, b) (a) < (b))

#   define ll_gt(a, b)      (LL_CHECK_EXP(ll_gt, a)             \
                             LL_CHECK_EXP(ll_gt, b) (a) > (b))



#   define ll_zero_const    initint2ll(0)
#   define ll_one_const     initint2ll(1)
#   define ll_mone_const        initintint2ll(-1,-1)

#   define ll_min_const     initintint2ll(LONG_MIN, 0)
#   define ll_max_const     initintint2ll(LONG_MAX, ULONG_MAX)

#define GET_INT64(_l,_addr) ( ((Int32 *)&(_l))[0] = ((Int32*)(_addr))[0], \
                              ((Int32 *)&(_l))[1] = ((Int32*)(_addr))[1], (_l))

#define SET_INT64(_l, _addr, _v) ( (_l) = (_v),                    \
                                   ((Int32*)(_addr))[0] = ((Int32 *)&(_l))[0], \
                                   ((Int32*)(_addr))[1] = ((Int32 *)&(_l))[1])



#endif
/*************************************************************/


#else   /* HAS_LONG_LONG */

extern Int64 g_ll_for_macros;
    
#   define  _LL_    g_ll_for_macros

#   define  DEFINE_LONG_LONG_TMP_VARIABLE   Int64   _LL_;
                             
extern  DEFINE_LONG_LONG_TMP_VARIABLE

#   define initintint2ll(a, b)  { (Int32)(a), (Card32)(b) }
#   define initint2ll(a)        initintint2ll(0, a)
    
#   define ll_high(a)   ((Int32)((a).high))

#   define ll_low(a)    ((Card32)((a).low))

#   define int2ll(a)    (LL_CHECK_EXP(int2ll, a)                    \
                         (((_LL_.low = (a)),                            \
                         (_LL_.high = (0)))),   \
                         _LL_)
     
#   define uint2ll(a)   (LL_CHECK_EXP(uint2ll, a)   \
                         _LL_.low = (a),            \
                         _LL_.high = 0,             \
                         _LL_)
    
#   define intint2ll(a, b)  (LL_CHECK_EXP(intint2ll, a) \
                             LL_CHECK_EXP(intint2ll, b) \
                           ((_LL_.low = (Card32)(b)), \
                           (_LL_.high = (Int32)(a))), \
                             _LL_)
    
#   define ll2int(a)    ((Int32)(a).low)
     
#   define ll_add(a, b) (LL_CHECK_EXP(ll_add, a)                            \
                         LL_CHECK_EXP(ll_add, b)                            \
                         _LL_.low = (a).low + (b).low,                      \
                         _LL_.high = (a).high+(b).high+(_LL_.low<(a).low),  \
                         _LL_)
     
#   define ll_and(a, b) (LL_CHECK_EXP(ll_and, a)            \
                         LL_CHECK_EXP(ll_and, b)            \
                         _LL_.low = (a).low & (b).low,      \
                         _LL_.high = (a).high & (b).high,   \
                         _LL_)

#   define ll_div(a, b) (LL_CHECK_EXP(ll_div, a)    \
                         LL_CHECK_EXP(ll_div, b)    \
                         ll_div_fct((a), (b)))
     
#   define ll_mul(a, b) (LL_CHECK_EXP(ll_mul, a)    \
                         LL_CHECK_EXP(ll_mul, b)    \
                         ll_mul_fct((a), (b)))

#   define ll_neg(a)    (((LL_CHECK_EXP(ll_neg, a)                  \
                         _LL_.low = ~(a).low + (unsigned int)1),                    \
                         (_LL_.high = ~(a).high + (_LL_.low == (unsigned int)0))),  \
                         _LL_)

#   define ll_not(a)    (LL_CHECK_EXP(ll_not, a)    \
                         _LL_.low = ~(a).low,       \
                         _LL_.high = ~(a).high,     \
                         _LL_)

#   define ll_or(a, b)  (LL_CHECK_EXP(ll_or, a)             \
                         LL_CHECK_EXP(ll_or, b)             \
                         _LL_.low = (a).low | (b).low,      \
                         _LL_.high = (a).high | (b).high,   \
                         _LL_)

#   define ll_shl(a, n) (LL_CHECK_EXP(ll_shl, a)                    \
                         (n) == 0 ? a :                             \
                         ((_LL_.low = (n)) < 32 ?                   \
                          (_LL_.high = (a).high << _LL_.low |       \
                           (a).low >> (32 - _LL_.low),              \
                           _LL_.low = (a).low << _LL_.low)          \
                          :                                         \
                          (_LL_.high = (a).low << (_LL_.low - 32),  \
                           _LL_.low = 0),                           \
                          _LL_))

#   define ll_shr(a, n) (LL_CHECK_EXP(ll_shr, a)                    \
                         (n) == 0 ? a :                             \
                         ((_LL_.high = (n)) < 32 ?                  \
                          (_LL_.low = (a).low >> _LL_.high |        \
                           (a).high << (32 - _LL_.high),            \
                          _LL_.high = (a).high >> _LL_.high)        \
                         :                                          \
                         (_LL_.low = (a).high >> (_LL_.high - 32),  \
                          _LL_.high = (a).high < 0 ? -1 : 0),       \
                         _LL_))

#   define ll_sub(a, b) (LL_CHECK_EXP(ll_sub, a)                            \
                         LL_CHECK_EXP(ll_sub, b)                            \
                         ((_LL_.low = (Card32)((a).low - (b).low)),                     \
                         (_LL_.high = (Int32)(((a).high-(b).high)-(((a).low < (b).low) ? (1) : (0))))), \
                         _LL_)

#   define ll_ushr(a, n) (LL_CHECK_EXP(ll_ushr, a)                          \
                          (n) == 0 ? a :                                    \
                          ((_LL_.high = (n)) < 32 ?                         \
                           (_LL_.low = (a).low >> _LL_.high |               \
                            (a).high << (32 - _LL_.high),                   \
                            _LL_.high = (Card32)(a).high >> _LL_.high)      \
                           :                                                \
                           (_LL_.low = (Card32)(a).high >>(_LL_.high - 32), \
                            _LL_.high = 0),                                 \
                           _LL_))

#   define ll_xor(a, b) (LL_CHECK_EXP(ll_xor, a)            \
                         LL_CHECK_EXP(ll_xor, b)            \
                         _LL_.low = (a).low ^ (b).low,      \
                         _LL_.high = (a).high ^ (b).high,   \
                         _LL_)

#   define ll_rem(a, b) (LL_CHECK_EXP(ll_rem, a)    \
                         LL_CHECK_EXP(ll_rem, b)    \
                         ll_rem_fct((a), (b)))

#   define ll2float(a)  ((Float32)ll2double(a))
#   define ll2double(a) ((Float64)((Float64)((a).high) *                    \
                                   ((Float64)UINT_MAX + (Float64)1) +   \
                                   (Float64)((a).low)))

#   define float2ll(f)  (double2ll((Float64)(f)))
#   define double2ll(f) (LL_CHECK_EXP(double2ll, f)                         \
                         (((f) > (Float64)0) ?                                      \
                         (_LL_.high = (Int32)((f) / ((Float64)UINT_MAX + (Float64)1)),      \
                          _LL_.low = (Card32)((f)-((Float64)_LL_.high)*((Float64)UINT_MAX +(Float64)1)),    \
                          _LL_)                                             \
                         :                                                  \
                         (_LL_.high = (Int32)(-(f) / ((Float64)UINT_MAX + (Float64)1)),     \
                          _LL_.low = (Card32)(-(f)-((Float64)_LL_.high)*((Float64)UINT_MAX +(Float64)1)),   \
                        ll_neg(_LL_))))

#   define ll_ltz(a)    ((a).high < 0)
#   define ll_gtz(a)    ((a).high > 0)
#   define ll_lez(a)    ((a).high <= 0)
#   define ll_gez(a)    ((a).high >= 0)
#   define ll_eqz(a)    (((a).high == 0) && ((a).low == 0))
                                    
#   define ll_eq(a, b)  (LL_CHECK_EXP(ll_eq, a)     \
                         LL_CHECK_EXP(ll_eq, b)     \
                         ((a).high == (b).high) &&  \
                         ((a).low == (b).low))
                                    
#   define ll_ne(a,b)   (LL_CHECK_EXP(ll_ne, a)     \
                         LL_CHECK_EXP(ll_ne, b)     \
                         ((a).high != (b).high) ||  \
                         ((a).low != (b).low))
                                    
#   define ll_ge(a, b)  (LL_CHECK_EXP(ll_ge, a)                             \
                         LL_CHECK_EXP(ll_ge, b)                             \
                         ((a).high > (b).high) ||                           \
                         (((a).high == (b).high) && ((a).low >= (b).low)))
                                    
#   define ll_le(a, b)  (LL_CHECK_EXP(ll_le, a)                             \
                         LL_CHECK_EXP(ll_le, b)                             \
                         ((a).high < (b).high) ||                           \
                         (((a).high == (b).high) && ((a).low <= (b).low)))
                                    
#   define ll_lt(a, b)  (LL_CHECK_EXP(ll_lt, a)                             \
                         LL_CHECK_EXP(ll_lt, b)                             \
                         ((a).high < (b).high) ||                           \
                         (((a).high == (b).high) && ((a).low < (b).low)))
                                    
#   define ll_gt(a, b)  (LL_CHECK_EXP(ll_gt, a)                             \
                         LL_CHECK_EXP(ll_gt, b)                             \
                         ((a).high > (b).high) ||                           \
                         (((a).high == (b).high) && ((a).low > (b).low)))
     
    extern  Int64   ll_zero_const;
    extern  Int64   ll_one_const;
    extern  Int64   ll_mone_const;

    extern  Int64   ll_min_const;
    extern  Int64   ll_max_const;

    extern  Int64   ll_mul_fct(Int64 a, Int64 b);
    extern  Int64   ll_div_fct(Int64 a, Int64 b);
    extern  Int64   ll_rem_fct(Int64 a, Int64 b);
    
#define GET_INT64(_l,_addr) ( ((Int32 *)&(_l))[0] = ((Int32*)(_addr))[0], \
                              ((Int32 *)&(_l))[1] = ((Int32*)(_addr))[1], (_l))

#define SET_INT64(_l, _addr, _v) ( (_l) = (_v),                    \
                                   ((Int32*)(_addr))[0] = ((Int32 *)&(_l))[0], \
                                   ((Int32*)(_addr))[1] = ((Int32 *)&(_l))[1])

#endif  /* HAS_LONG_LONG */

#define MAX_LENGTH_LONG 21
/* Int64 plus long : -9223372036854775808 */


extern char  *ll2str(Int64 aLong, char *resultString);
extern Int64 str2ll(const char *str, char **endptr, int base);

/*
 * The following four macros are only used inside java stubs .c files
 * to copy from or to the java stack
 */
/* Intermediary cast in Int32 is for avoiding warning */
#define GET_DOUBLE(_d,_addr) ( ((Int32 *)(Int32)&(_d))[0] = ((Int32*)(Int32)(_addr))[0], \
                               ((Int32 *)(Int32)&(_d))[1] = ((Int32*)(Int32)(_addr))[1], (_d))

#define SET_DOUBLE(_d, _addr, _v) ( (_d) = (_v),                    \
                                   ((Int32*)(Int32)(_addr))[0] = ((Int32 *)(Int32)(Int32)&(_d))[0], \
                                   ((Int32*)(Int32)(_addr))[1] = ((Int32 *)(Int32)(Int32)&(_d))[1])

  
/*!
  \def initint2ll
  \hideinitializer
  \brief makes an \ref Int64 value from a \ref Int32 value.

  \param a an \ref Int32 value.
  \return the \ref Int64 value.

*//*!

  \def initintint2ll
  \hideinitializer
  \brief build an \ref Int64 value from 2 \ref Int32 values
  \param a      the \ref Int64 high bytes.
  \param b      the \ref Int64 low bytes.
  \return the \ref Int64 value.
*//*!
  \def ll_high
  \hideinitializer
  \brief To get the four high bytes of an  \ref Int64 value .

  \param a      An \ref Int64 value.
  \return the four high bytes as an \ref Int32 value.
*//*!
  \def ll_low
  \hideinitializer
  \brief To get the four low bytes of an  \ref Int64 value .

  \param a      An \ref Int64 value.
  \return the four low bytes as an \ref Int32 value.
*//*!
  \def int2ll
  \hideinitializer
  \brief casts an \ref Int32 value to an \ref Int64 value
  \param a the \ref Int32 value.      
  \return the \ref Int64 value.
*//*!
  \def uint2ll
  \hideinitializer
  \brief casts an \ref Card32 value to an \ref Int64 value
  \param a the \ref Card32 value.      
  \return the \ref Int64 value.
*//*!
  \def intint2ll
  \hideinitializer
  \brief build an \ref Int64 value from 2 \ref Int32 values
  \param a      the \ref Int64 high bytes.
  \param b      the \ref Int64 low bytes.
  \return the \ref Int64 value.
*//*!
  \def ll2int
  \hideinitializer
  \brief casts an \ref Int64 value to an \ref Int32 value.
  \param a      the \ref Int64 value.
  \return the \ref Int32 value.
*//*!
  \def ll_add
  \hideinitializer
  \brief adds two \ref Int64 values.

  \param a      an \ref Int64 value.
  \param b      an \ref Int64 value.
  \return an \ref Int64 value that is the result of the operation.
*//*!
  \def ll_and
  \hideinitializer
  \brief and operation between two \ref Int64 values.

  \param a      an \ref Int64 value.
  \param b      an \ref Int64 value.
  \return an \ref Int64 value that is the result of the operation.
*//*!
  \def ll_div
  \hideinitializer
  \brief div operation between two \ref Int64 values.

  \param a      an \ref Int64 value.
  \param b      an \ref Int64 value.
  \return an \ref Int64 value that is the result of the operation a div b.
*//*!
  \def ll_mul
  \hideinitializer
  \brief multiplication of two \ref Int64 values.

  \param a      an \ref Int64 value.
  \param b      an \ref Int64 value.
  \return an \ref Int64 value that is the result of the operation.
*//*!
  \def ll_neg
  \hideinitializer
  \brief negates an \ref Int64 value.

  \param a      an \ref Int64 value.
  \return an \ref Int64 value that is the result of the operation.
*//*!
  \def ll_not
  \hideinitializer
  \brief not operation on an \ref Int64 value.

  \param a      an \ref Int64 value.
  \return an \ref Int64 value that is the result of the operation.
*//*!
  \def ll_or
  \hideinitializer
  \brief or operation between two \ref Int64 value.

  \param a      an \ref Int64 value.
  \param b      an \ref Int64 value.
  \return an \ref Int64 value that is the result of the operation.
*//*!
  \def ll_shl
  \hideinitializer
  \brief arythmethic bits left shift on an \ref Int64 value.

  \param a      an \ref Int64 value.
  \param n      number of bits to shift.
  \return an \ref Int64 value that is the result of the operation.
*//*!
  \def ll_shr
  \hideinitializer
  \brief arythmethic bits right shift on an \ref Int64 value.

  \param a      an \ref Int64 value.
  \param n      number of bits to shift.
  \return an \ref Int64 value that is the result of the operation.
*//*!
  \def ll_sub
  \hideinitializer
  \brief substracts an \ref Int64 value from an \ref Int64 value.
  \param a      an \ref Int64 value.
  \param b      the \ref Int64 value to substract.
  \return an \ref Int64 value that is the result of the operation.
*//*!
  \def ll_ushr
  \hideinitializer
  \brief bits right shift on an \ref Card64 value.

  \param a      an \ref Int64 value.
  \param n      number of bits to shift.
  \return an \ref Int64 value that is the result of the operation.
*//*!
  \def ll_xor
  \hideinitializer
  \brief xor operation between two \ref Int64 value.

  \param a      an \ref Int64 value.
  \param b      an \ref Int64 value.
  \return an \ref Int64 value that is the result of the operation.
*//*!
  \def ll_rem
  \hideinitializer
  \brief modulo operation between two \ref Int64 value.

  \param a      an \ref Int64 value.
  \param b      an \ref Int64 value.
  \return an \ref Int64 value that is the result of the operation a modulo b.
*//*!
  \def ll2float
  \hideinitializer
  \brief casts an \ref Int64 value to a \ref Float32 value.

  \param a      an \ref Int64 value.
  \return a \ref Float32 value that is the result of the cast
*//*!
  \def ll2double
  \hideinitializer
  \brief casts an \ref Int64 value to a \ref Float64 value.

  \param f      an \ref Int64 value.
  \return a \ref Float64 value that is the result of the cast
*//*!
  \def float2ll
  \hideinitializer
  \brief casts a \ref Float32 value to an \ref Int64 value.

  \param f      a \ref Float32 value.
  \return an \ref Int64 value that is the result of the cast
*//*!
  \def double2ll
  \hideinitializer
  \brief casts a \ref Float64 value to an \ref Int64 value.
  \param f      a \ref Float64 value.
  \return an \ref Int64 value that is the result of the cast
*//*!
  \def ll_ltz
  \hideinitializer
  \brief tests if an \ref Int64 value is negative.
  \param ll     an \ref Int64 value.
  \return result of the test.
*//*!
  \def ll_gtz
  \hideinitializer
  \brief tests if an \ref Int64 value is positive.
  \param ll     an \ref Int64 value.
  \return result of the test.
*//*!
  \def ll_lez
  \hideinitializer
  \brief tests if an \ref Int64 value is negative or zero.
  \param ll     an \ref Int64 value.
  \return result of the test.
*//*!
  \def ll_gez
  \hideinitializer
  \brief tests if an \ref Int64 value is positive or zero.
  \param ll     an \ref Int64 value.
  \return result of the test.
*//*!
  \def ll_eqz
  \hideinitializer
  \brief tests if an \ref Int64 value is zero.
  \param ll     an \ref Int64 value.
  \return result of the test.
*//*!
  \def ll_eq
  \hideinitializer
  \brief tests if two \ref Int64 values are equal.

  \param a      an \ref Int64 value.
  \param b      an \ref Int64 value.
  \return result of the test.
*//*!
  \def ll_ne
  \hideinitializer
  \brief tests if two \ref Int64 values are not equal.

  \param a      an \ref Int64 value.
  \param b      an \ref Int64 value.
  \return result of the test.
*//*!
  \def ll_ge
  \hideinitializer
  \brief tests if an \ref Int64 value is greater or equal than another.

  \param a      an \ref Int64 value.
  \param b      an \ref Int64 value.
  \return result of the test a>=b.
*//*!
  \def ll_le
  \hideinitializer
  \brief tests if an \ref Int64 value is lower or equal than another.

  \param a      an \ref Int64 value.
  \param b      an \ref Int64 value.
  \return result of the test a<=b.
*//*!
  \def ll_lt
  \hideinitializer
  \brief tests if an \ref Int64 value is lower than another.

  \param a      an \ref Int64 value.
  \param b      an \ref Int64 value.
  \return result of the test a<b.
*//*!
  \def ll_gt
  \hideinitializer
  \brief tests if an \ref Int64 value is greater than another.

  \param a      an \ref Int64 value.
  \param b      an \ref Int64 value.
  \return result of the test a>b.
*/


/*!
  \def ll_zero_const
  \hideinitializer
  \brief the zero value for an \ref Int64
*//*!
  \def ll_one_const
  \hideinitializer
  \brief the '1' value for an \ref Int64
*//*!
  \def ll_min_const
  \hideinitializer
  \brief the minimum value for an \ref Int64
*//*!
  \def ll_max_const
  \hideinitializer
  \brief the maximum value for an \ref Int64
*/

/*!
  \fn char ll2str(Int64 aLong, char *resultString)
  \brief outputs an \ref Int64 value on a string.
  \param aLong  the \ref Int64 value.
  \param resultString   the buffer where to write.
  \return a pointer to the result string.
*//*!
  \fn Int64 str2ll(const char *str, char **endptr, int base)
  \brief parses an \ref Int64 value from a string.
  \param str    a pointer to the buffer to parse
  \param endptr a pointer to a char * variable where to store the location where the parsing stopped ( if NULL, this parameter is not used )
  \param base   the radix to use for the parsing. 
  \return the \ref Int64 value that have been parsed
  \note the global error value may be set if the parsing failed.
       ( see \ref MhwDbgGetError ).
*/

/*
  @}
*/
    
#endif /*_LONGLONG_H_*/
