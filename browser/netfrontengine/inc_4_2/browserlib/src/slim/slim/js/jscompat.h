/*
	jscompat.h
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_JSCOMPAT_H
#define SLIM_JSCOMPAT_H

#include <math.h>

SLIM_BEGIN_C_LINKAGE

#define JS_INT_MAX		SLIM_INT_MAX
#define JS_INT_MIN		SLIM_INT_MIN
#define JS_INT_MIN_VALUE	1
#define JS_UINT_MAX		SLIM_UINT_MAX
#define JS_DBL_MAX		1.7976931348623158e+308
#define JS_DBL_MIN		(2.2250738585072014e-308)

#ifndef STB_PATCHES_131
#define JS_DBL_MIN_VALUE		(5e-324)
#else
/* otherwise the ST20 compiler throws errors on comparison */
#define JS_DBL_MIN_VALUE		JS_DBL_MIN
#endif

#define JS_DBL_MAX_10_EXP (308)
#define JS_DBL_DIG		(15)
#define JS_DBL(x) ((slim_double)(x))

#ifndef STB_PATCHES_131
#define JS_POW_2_32		(JS_DBL(4294967296))
#define JS_POW_2_31		(JS_DBL(2147483648))
#else
/* otherwise the ST20 compiler throws errors on comparison */
#define JS_POW_2_32		(JS_DBL(4294967296.0))
#define JS_POW_2_31		(JS_DBL(2147483648uL))
#endif

#if 1
#define JS_CNST_E			(2.7182818284590449)
#define JS_CNST_LN2			(0.69314718055994529)
#define JS_CNST_LN10		(2.3025850929940459)
#define JS_CNST_LOG2E		(1.4426950408889634)
#define JS_CNST_LOG10E		(0.43429448190325182)
#define JS_CNST_PI			(3.1415926535897931)
#define JS_CNST_SQRT1_2		(0.70710678118654757)
#define JS_CNST_SQRT2		(1.4142135623730951)
#else
#define JS_CNST_E			(js_exp(1.0))
#define JS_CNST_LN2			(js_log(2.0))
#define JS_CNST_LN10		(js_log(10.0))
#define JS_CNST_LOG2E		(1.0/js_log(2.0))
#define JS_CNST_LOG10E		(1.0/js_log(10.0))
#define JS_CNST_PI			(js_acos(-1.0))
#define JS_CNST_SQRT1_2		(js_sqrt(2.0)/2.0)
#define JS_CNST_SQRT2		(js_sqrt(2.0))
#endif

#define JS_CNST_PI_3_DIV_4	(JS_CNST_PI * 0.75)
#define JS_CNST_PI_DIV_2	(JS_CNST_PI * 0.5)
#define JS_CNST_PI_DIV_4	(JS_CNST_PI * 0.25)
#define JS_CNST_1_DIV_2		(0.5)

#ifdef SLIM_CONFIG_JS_USE_EXTERNAL_DTOI
#define JS_CONFIG_USE_EXTERNAL_DTOI
#endif
#ifdef JS_CONFIG_USE_EXTERNAL_DTOI
slim_int js_dtoi(slim_double in_dbl);
#else
#define js_dtoi(dbl)		((slim_int)(dbl))
#endif

#define JS_CONFIG_USE_EXTERNAL_EXP10I

#ifdef JS_CONFIG_USE_EXTERNAL_EXP10I
#define js_exp10i(i)		pow(JS_DBL(10), (slim_double)(i))
#endif
#define js_ceil(x)			ceil(x)
#define js_floor(x)			floor(x)
#define js_round(x)			js_floor((x) + 0.5)

#define js_fmod(x, y)		fmod((x), (y))
#define js_acos(x)			acos(x)
#define js_asin(x)			asin(x)
#define js_atan(x)			atan(x)
#define js_atan2(x, y)		atan2((x), (y))
#define js_cos(x)			cos(x)
#define js_exp(x)			exp(x)
#define js_log(x)			log(x)
#define js_pow(x, y)		pow((x), (y))
#define js_sin(x)			sin(x)
#define js_sqrt(x)			sqrt(x)
#define js_tan(x)			tan(x)

/*
slim_double js_exp10i(slim_int in_i);
slim_double js_ceil(slim_double x);
slim_double js_floor(slim_double x);

slim_double js_fmod(slim_double x, slim_double y);
slim_double js_acos(slim_double x);
slim_double js_asin(slim_double x);
slim_double js_atan(slim_double x);
slim_double js_atan2(slim_double x, slim_double y);
slim_double js_cos(slim_double x);
slim_double js_exp(slim_double x);
slim_double js_log(slim_double x);
slim_double js_pow(slim_double x, slim_double y);
slim_double js_sin(slim_double x);
slim_double js_sqrt(slim_double x);
slim_double js_tan(slim_double x);
*/

SLIM_END_C_LINKAGE

#endif
