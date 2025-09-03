/*
Copyright ((c)) NDS Limited 2005-2017

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source
Specification file in XML format.
*/
/*
FOS Helper Issue 19
*/

/*
FOS header file for the integer management helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_OSI_XSTD_H__
#define __NDS_OSI_XSTD_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include <sys/types.h>

/* Definitions and types. */

#if defined(__APPLE__) || (defined(__linux__) && !defined(__NDS_FOS_REF_PLATFORM__))

typedef int64_t xint64_t;
typedef uint64_t xuint64_t;

#elif defined(STBS)

#if defined (CROSSNT)

typedef signed long long xint64_t;
typedef unsigned long long xuint64_t;

#else

typedef signed __int64 xint64_t;
typedef unsigned __int64 xuint64_t;

#endif

#else /*OS20 and other platforms which doesnt support native 64 bit integer support.*/
typedef struct
{
	int32_t high;
	uint32_t low;
} xint64_t;

typedef struct
{
	uint32_t high;
	uint32_t low;
} xuint64_t;
#endif


extern const xint64_t i64zero;

extern const xint64_t i64one;

extern const xint64_t i64minus_one;

extern const xuint64_t u64zero;

extern const xuint64_t u64one;

/* Helper Macros definitions. */
#define IS_ZERO(aVal)         (! xint64_t_cmp((const xint64_t * const)aVal, &i64zero))
#define IS_ONE(aVal)          (! xint64_t_cmp((const xint64_t * const)aVal, &i64one))
#define IS_MINUS_ONE(aVal)    (! xint64_t_cmp(aVal, &i64minus_one))

int32_t xint64_t_high(const xint64_t *origin);

uint32_t xint64_t_low(const xint64_t *origin);

xint64_t i32_to_xint64_t(int32_t origin_high,
                         uint32_t origin_low);

xint64_t xint64_t_add(const xint64_t * const a,
                      const xint64_t * const b);

xint64_t xint64_t_sub(const xint64_t * const a,
                      const xint64_t * const b);

xint64_t xint64_t_mult(const xint64_t * const a,
                       const xint64_t * const b);

xint64_t xint64_t_div(const xint64_t * const a,
                      const xint64_t * const b);

int xint64_t_cmp(const xint64_t * const a,
                 const xint64_t * const b);

uint32_t xuint64_t_high(const xuint64_t *origin);

uint32_t xuint64_t_low(const xuint64_t *origin);

xuint64_t u32_to_xuint64_t(uint32_t origin_high,
                           uint32_t origin_low);

xuint64_t xuint64_t_add(const xuint64_t * const a,
                        const xuint64_t * const b);

xuint64_t xuint64_t_sub(const xuint64_t * const a,
                        const xuint64_t * const b);

xuint64_t xuint64_t_mult(const xuint64_t * const a,
                         const xuint64_t * const b);

xuint64_t xuint64_t_div(const xuint64_t * const a,
                        const xuint64_t * const b);

int xuint64_t_cmp(const xuint64_t * const a,
                  const xuint64_t * const b);

#ifdef __cplusplus
};
#endif

#endif /* __NDS_OSI_XSTD_H__ */
/* End of File. */
