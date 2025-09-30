/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 sts=4 sta et fdm=marker :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#ifndef SII_JS_MATH_H
#define SII_JS_MATH_H

#include <float.h>
#include <math.h>

SII_BEGIN_C_LINKAGE

#define SII_SIGNED_INT_DIG (11)   /* sign character + 32bit digits as radix10 */
#define SII_UNSIGNED_INT_DIG (10) /* 32bit digits as radix10 */

/* floating types
    Note; The related floating-point-number did not define in ccconfig.h and base.h.
          Because all modules except the js module MUST NOT use the related floating-point-number.
*/

typedef double sii_double;
#define SII_DBL_DIG        DBL_DIG
#define SII_DBL_MANT_DIG   DBL_MANT_DIG
#define SII_DBL_MAX        DBL_MAX
#define SII_DBL_MIN        DBL_MIN
#define SII_DBL_MAX_10_EXP DBL_MAX_10_EXP
#define SII_DBL_MIN_10_EXP DBL_MIN_10_EXP
#define SII_DBL_MAX_EXP    DBL_MAX_EXP
#define SII_DBL_MIN_EXP    DBL_MIN_EXP

#define SII_DBL_MAX_STRING_SIZE (SII_DBL_MANT_DIG - SII_DBL_MIN_EXP + 3)
    /* e.g. IEEE754 64bit double-precision -5e-324 as radix2 */

#define SII_DBL_POW_2_32   (4294967296.0)
#define SII_DBL_POW_2_31   (2147483648.0)
#define SII_DBL_POW_2_16   (65536.0)


#define jsFMath_CONST_E (2.7182818284590452354)
#define jsFMath_CONST_LN10 (2.302585092994046)
#define jsFMath_CONST_LN2 (0.6931471805599453)
#define jsFMath_CONST_LOG2E (1.4426950408889634)
#define jsFMath_CONST_LOG10E (0.4342944819032518)
#define jsFMath_CONST_PI (3.1415926535897932)
#define jsFMath_CONST_SQRT1_2 (0.7071067811865476)
#define jsFMath_CONST_SQRT2 (1.4142135623730951)
#define jsFMath_PI_DIV_2 (jsFMath_CONST_PI / 2)
#define jsFMath_PI_DIV_4 (jsFMath_CONST_PI / 4)
#define jsFMath_3PI_DIV_4 (3 * jsFMath_CONST_PI / 4)

#define jsFMath_acos(x) acos((x))
#define jsFMath_asin(x) asin((x))
#define jsFMath_atan(x) atan((x))
#define jsFMath_atan2(y, x) atan2((y), (x))
#define jsFMath_ceil(x) ceil((x))
#define jsFMath_cos(x) cos((x))
#define jsFMath_exp(x) exp((x))
#define jsFMath_fabs(x) fabs((x))
#define jsFMath_floor(x) floor((x))
#define jsFMath_fmod(x, y) fmod((x), (y))
#define jsFMath_log(x) log((x))
#define jsFMath_pow(x, y) pow((x), (y))
#define jsFMath_sin(x) sin((x))
#define jsFMath_sqrt(x) sqrt((x))
#define jsFMath_tan(x) tan((x))

#define jsFMath_frexp(x, e) frexp((x), (e))
#define jsFMath_ldexp(x, e) ldexp((x), (e))
#define jsFMath_modf(x, i)  modf((x), (i))

SII_END_C_LINKAGE

#endif
