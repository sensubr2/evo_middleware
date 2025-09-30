/*
	eaglebase.h
	Copyright(c) 2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_EAGLE_BASE_H
#define SLIM_EAGLE_BASE_H

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_EAGLE

/*
 * config verification 
 */
#ifndef SLIM_CONFIG_EAGLE_USE_ARGB32
#ifndef SLIM_CONFIG_EAGLE_USE_RGB32
#ifndef SLIM_CONFIG_EAGLE_USE_RGB12
#ifndef SLIM_CONFIG_EAGLE_USE_RGB16
#ifndef SLIM_CONFIG_EAGLE_USE_ARGB16
#ifndef SLIM_CONFIG_EAGLE_USE_SPECIAL16
#error "EAGLE: at least one of SLIM_CONFIG_EAGLE_USE_<rgbtype> must be defined!"
#endif/*SLIM_CONFIG_EAGLE_USE_SPECIAL16*/
#endif/*SLIM_CONFIG_EAGLE_USE_ARGB16*/
#endif/*SLIM_CONFIG_EAGLE_USE_RGB16*/
#endif/*SLIM_CONFIG_EAGLE_USE_RGB12*/
#endif/*SLIM_CONFIG_EAGLE_USE_RGB32*/
#endif/*SLIM_CONFIG_EAGLE_USE_ARGB32*/

#define SLIM_FXP_PREC (256) /* precision = 1.0 value */
#define SLIM_FXP_FRAC_MASK (0xff)

/* single precision */
struct slim_fxp_ {
	slim_int n; /* including 8bit fractional part */
};
typedef struct slim_fxp_ slim_fxp;

/* initialize */
#define SLIM_FXP_SET(self, other) ((self) = (other))
#define SLIM_FXP_SET_INT(self, i) ((self).n = ((i)*SLIM_FXP_PREC))
#define SLIM_FXP_SET_FRAC(self, numer, denom) ((self).n = ((numer)*SLIM_FXP_PREC)/(denom))
#define SLIM_FXP_INT(self) ((self).n/SLIM_FXP_PREC)

/*
 * high precision fixed point. integer:frac = 15:16 
 */

#define SLIM_FXP_H_PREC (65536) /* precision = 1.0 value */

struct slim_fxp_h_ {
	slim_int h; /* rename num to h, to avoid confusion between slim_fxp. */
};
typedef struct slim_fxp_h_ slim_fxp_h;

/* initialize */
#define SLIM_FXP_H_SET(self, other) ((self) = (other))
#define SLIM_FXP_H_SET_INT(self, i) ((self).h = ((i)*SLIM_FXP_H_PREC))
#define SLIM_FXP_H_SET_FRAC(self, numer, denom) ((self).h = ((numer)*SLIM_FXP_H_PREC)/(denom))
#define SLIM_FXP_H_SET_FXP(self, fxp) ((self).h = (fxp).n*(SLIM_FXP_H_PREC/SLIM_FXP_PREC))

#ifdef SLIM_CONFIG_DEBUG
#define SLIM_EAGLE_TRACE()  SLIM_DP(("[EAGLE Trace] %s:%d", __FILE__, __LINE__))
#define SLIM_EAGLE_TRACE_IF(exp) {if (exp) { SLIM_EAGLE_TRACE(); }}
#else
#define SLIM_EAGLE_TRACE() ((void)0)
#define SLIM_EAGLE_TRACE_IF(exp) ((void)0)
#endif

#endif /*SLIM_CONFIG_USE_EAGLE*/

SLIM_END_C_LINKAGE

#endif/*SLIM_EAGLE_BASE_H*/
