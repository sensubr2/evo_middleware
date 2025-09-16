/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2000
	All rights reserved

	Project:		XTV
	Module:			XTVFS
	File:			XI64h.c
	Author:			Semion Zak, Noam Inbari
	Date:			11/10/2000

	Description:	Poor men OO 64 bit long platform independent interface.
					Implementation is platform dependent.
					hardware implementation
	Last changed by $Author: Szak $
	$Modtime: 8/30/04 17:43 $
	$Revision: 3 $

****************************************************************************/
#include "xtvfs_common.h"
#include "xtvfs.h"
#include "xtvtypes.h"
#ifndef __KERNEL__
#include <string.h>
#include <assert.h>
#else
#include <linux/string.h>
#endif /*__KERNEL__ */
#include "xi64h.h"
/* Hardware implementation */

#define toh(h, ps) memcpy(&h, ps, 8U)
#define tos(ps, h) memcpy(ps, &h, 8U)

XBOOL64	XI64GE(const XI64* ptargetf,const  XI64* poriginf)
{
	XI64h target;
	XI64h origin;
	toh(target, ptargetf);
	toh(origin, poriginf);
	return (XBOOL64)(target >= origin);
}


XBOOL64	XI64Negative(const XI64* ptargetf)
{
	XI64h target;
	toh(target, ptargetf);
	return (XBOOL64)(target < 0);
}


void XI64SetLong(XI64* ptargetf, XLONG high, XULONG low)
{
	UXI64h target;
	target = (UXI64h) high;
	target = (target << 32) | low;
	tos(ptargetf, target);
}

void XI64GetLong(const XI64* ptargetf, XLONG* phigh, XULONG* plow)
{
	UXI64h target;
	XULONG high;
	toh(target, ptargetf);
	*plow = (XULONG)target;
	high  =	(XULONG)(target>>32U);
	*phigh = (XLONG)high;
}

void XI64Add(XI64* presultf, const XI64* poriginf, const XI64* poffsetf) /* *presult = *porigin + *poffset */
{
	XI64h result, origin, offset;

	toh(origin, poriginf);
	toh(offset, poffsetf);
	result = origin + offset;
	tos(presultf, result);
}

void	XI64Sub(XI64* presultf, const XI64* poriginf, const XI64* poffsetf) /*  *presult = *porigin - *poffset */
{
	XI64h result, origin, offset;

	toh(origin, poriginf);
	toh(offset, poffsetf);
	result = origin - offset;
	tos(presultf, result);
}

#ifdef USE_64DIV 
void XI64Div(XI64* presultf, const XI64* poriginf, const XI64* poffsetf) /* *presult = *porigin / *poffset */
{
	XDEBUG_DEFINE_FUNC(XI64Div) /* automatically added */ 
	XI64h result, origin, offset;

	toh(origin, poriginf);
	toh(offset, poffsetf);
	if(offset){
		result = origin / offset;
		tos(presultf, result);
		return;
	}
	XDEBUG_ERROR_0(0u,"XI64Div: offset = 0 !!!!!");
#ifdef __KERNEL__
	dump_stack();
#endif
}
#endif	/* def USE_64DIV  */

void XI64Mul(XI64* presultf, const XI64* poriginf, const XI64* poffsetf) /* *presult = *porigin + *poffset */
{
	XI64h result, origin, offset;

	toh(origin, poriginf);
	toh(offset, poffsetf);
	result = origin * offset;
	tos(presultf, result);
}

void	XI64ShiftL(XI64* presultf, const XI64* poriginf, int numBits) /* *presult = *porigin << *numBits */
{
	UXI64h result, origin;

	toh(origin, poriginf);
	result = origin << numBits;
	tos(presultf, result);
}

void	XI64ShiftR(XI64* presultf, const XI64* poriginf, int numBits) /* *presult = *porigin >> *numBits */
{
	UXI64h result, origin;

	toh(origin, poriginf);
/*	assert(((XI64h)origin) >= 0LL);  MISRA prohibits >> of negatives */
	result = origin >> numBits;
	tos(presultf, result);
}
