/*
	Copyright (c) NDS Limited 2009

	P R O P R I E T A R Y  & C O N F I D E N T I A L

	The copyright of this code and related documentation together with
	any other associated intellectual property rights are vested in
	NDS Limited and may not be used except in accordance with the terms
	of the licence that you have entered into with NDS Limited.
	Use of this material without an express licence from NDS Limited
	shall be an infringement of copyright and any other intellectual
	property rights that may be incorporated with this material.
*/

/* this stub-file is implementing symbbols defined in xstd.h which are undefined in
   KDGPVR_SAG_ST7105_LNUX_01 platform */

#include "pan_common.h"
#include "nds/xstd.h"

const xint64_t i64zero = ((xint64_t)0);
const xint64_t i64one = ((xint64_t)1);
const xint64_t i64minus_one = ((xint64_t)-1);
const xuint64_t u64zero = ((xuint64_t)0U);
const xuint64_t u64one = ((xuint64_t)1U);

int32_t xint64_t_high(const xint64_t * origin){ return (int32_t)(*(origin)>>32);}
uint32_t xint64_t_low(const xint64_t * origin){ return (uint32_t)*origin;}
xint64_t i32_to_xint64_t(int32_t origin_high, uint32_t origin_low){
	xint64_t rv = origin_high;
	rv <<=32 ;
	rv += origin_low;
	return rv;
}
xint64_t xint64_t_add(const xint64_t * const a, const xint64_t * const b){return (*a)+(*b);}
xint64_t xint64_t_sub(const xint64_t * const a, const xint64_t * const b){return (*a)-(*b);}
xint64_t xint64_t_mult(const xint64_t * const a, const xint64_t * const b){return (*a)*(*b);}
xint64_t xint64_t_div(const xint64_t * const a, const xint64_t * const b){return (*a)/(*b);}
int xint64_t_cmp(const xint64_t * const a, const xint64_t * const b){return (*a)==(*b);}

uint32_t xuint64_t_high(const xuint64_t * origin){ return (uint32_t)(*(origin)>>32);}
uint32_t xuint64_t_low(const xuint64_t * origin){ return (uint32_t)*origin;}
xuint64_t u32_to_xuint64_t(uint32_t origin_high, uint32_t origin_low){
	xuint64_t rv = origin_high;
	rv <<=32 ;
	rv += origin_low;
	return rv;
}
xuint64_t xuint64_t_add(const xuint64_t * const a, const xuint64_t * const b){return (*a)+(*b);}
xuint64_t xuint64_t_sub(const xuint64_t * const a, const xuint64_t * const b){return (*a)-(*b);}
xuint64_t xuint64_t_mult(const xuint64_t * const a, const xuint64_t * const b){return (*a)*(*b);}
xuint64_t xuint64_t_div(const xuint64_t * const a, const xuint64_t * const b){return (*a)/(*b);}
int xuint64_t_cmp(const xuint64_t * const a, const xuint64_t * const b){return (*a)==(*b);}

