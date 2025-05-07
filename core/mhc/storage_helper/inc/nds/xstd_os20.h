/**
 ******************************************************************
 *
 * @file xstd.h
 *
 *     <xstd.h> POSIX Subset header file for CDI
 *
 *  Project Name        : FusionOS
 *  Task/Module Name    : Posix Subset Headers
 *
 *  Copyright (c) NDS Limited 2007
 *  
 *  P R O P R I E T A R Y  & C O N F I D E N T I A L
 *  
 *  The copyright of this code and related documentation together with
 *  any other associated intellectual property rights are vested in
 *  NDS Limited and may not be used except in accordance with the terms
 *  of the licence that you have entered into with NDS Limited.
 *  Use of this material without an express licence from NDS Limited
 *  shall be an infringement of copyright and any other intellectual
 *  property rights that may be incorporated with this material.
 *
 ******************************************************************
 */

#ifndef __nds_xstd_h__
#define __nds_xstd_h__

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdint.h>
#include <sys/types.h>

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


extern const xint64_t i64zero;
extern const xint64_t i64one;
extern const xint64_t i64minus_one;
extern const xuint64_t u64zero;
extern const xuint64_t u64one;

extern int32_t xint64_t_high(const xint64_t * origin);
extern uint32_t xint64_t_low(const xint64_t * origin);
extern xint64_t i32_to_xint64_t(int32_t origin_high, uint32_t origin_low);
extern xint64_t xint64_t_add(const xint64_t * const a, const xint64_t * const b);
extern xint64_t xint64_t_sub(const xint64_t * const a, const xint64_t * const b);
extern xint64_t xint64_t_mult(const xint64_t * const a, const xint64_t * const b);
extern xint64_t xint64_t_div(const xint64_t * const a, const xint64_t * const b);
extern int xint64_t_cmp(const xint64_t * const a, const xint64_t * const b);

extern uint32_t xuint64_t_high(const xuint64_t * origin);
extern uint32_t xuint64_t_low(const xuint64_t * origin);
extern xuint64_t u32_to_xuint64_t(uint32_t origin_high, uint32_t origin_low);
extern xuint64_t xuint64_t_add(const xuint64_t * const a, const xuint64_t * const b);
extern xuint64_t xuint64_t_sub(const xuint64_t * const a, const xuint64_t * const b);
extern xuint64_t xuint64_t_mult(const xuint64_t * const a, const xuint64_t * const b);
extern xuint64_t xuint64_t_div(const xuint64_t * const a, const xuint64_t * const b);
extern int xuint64_t_cmp(const xuint64_t * const a, const xuint64_t * const b);

#define IS_ZERO(aVal)       (! xint64_t_cmp((const xint64_t * const)aVal, &i64zero))
#define IS_ONE(aVal)        (! xint64_t_cmp((const xint64_t * const)aVal, &i64one))
#define IS_MINUS_ONE(aVal)  (! xint64_t_cmp(aVal, &i64minus_one))

#ifdef __cplusplus
};
#endif

#endif /* __nds_xstd_h__ */
