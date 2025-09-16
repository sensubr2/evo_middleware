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
	$Modtime: 10/10/03 4:49p $ 
	$Revision: 1 $ 
 
****************************************************************************/
#include "xtvfs_common.h"
#include "xtvtypes.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <assert.h>
#include <math.h>
#include "xi64h.h"
/* Hardware implementation */


#define To64(a) (*((XI64*)&a))

XBOOL64	XI64GE(const XI64* ptargetf, const XI64* poriginf)
{
	XI64h target;
	XI64h origin;
	To64(target) =  *ptargetf;
	To64(origin) =  *poriginf;
	return (XBOOL64)(target >= origin);
}


XBOOL64	XI64Negative(const XI64* ptargetf)
{
	XI64h target;
	To64(target) = *ptargetf;
	return (XBOOL64)(target < 0);
}


void XI64SetLong(XI64* ptargetf, XLONG high, XULONG low)
{
	XI64h target;
	target = high;
	target = (target << 32) | low;
	*ptargetf = To64(target);
}

#ifdef ENABLE_LP64_SUPPORT
void XI64GetLong(const XI64* ptargetf, XLONG* phigh, XULONG* plow)
{
    XLONG target;
    To64(target)=*ptargetf;
    *plow = (unsigned int)target;
    *phigh = (unsigned int)(target>>32L);
}
#else
void XI64GetLong(const XI64* ptargetf, XLONG* phigh, XULONG* plow)
{
	XI64h target;
	To64(target) =  *ptargetf;
	*plow = (XULONG)target;
	*phigh = (XLONG)(target>>32);
}
#endif

void XI64Add(XI64* presultf, const XI64* poriginf, const XI64* poffsetf) /* *presult = *porigin + *poffset*/
{
	XI64h result, origin, offset;

	To64(origin) =  *poriginf;
	To64(offset) =  *poffsetf;
	result = origin + offset;
	*presultf = To64(result);
}

void	XI64Sub(XI64* presultf, const XI64* poriginf, const XI64* poffsetf) /* *presult = *porigin - *poffset*/
{
	XI64h result, origin, offset;

	To64(origin) =  *poriginf;
	To64(offset) =  *poffsetf;
	result = origin - offset;
	*presultf = To64(result);
}

void XI64Div(XI64* presultf, const XI64* poriginf, const XI64* poffsetf) /* *presult = *porigin + *poffset*/
{
	XI64h result, origin, offset;

	To64(origin) =  *poriginf;
	To64(offset) =  *poffsetf;
	result = origin / offset;
	*presultf = To64(result);
}

void XI64Mul(XI64* presultf, const XI64* poriginf, const XI64* poffsetf) /* *presult = *porigin + *poffset*/
{
	XI64h result, origin, offset;

	To64(origin) =  *poriginf;
	To64(offset) =  *poffsetf;
	result = origin * offset;
	*presultf = To64(result);
}

void	XI64ShiftL(XI64* presultf, const XI64* poriginf, int numBits) /* *presult = *porigin << *numBits*/
{
	XI64h result, origin;

	To64(origin)= *poriginf;
	result		= origin << numBits;
	*presultf	= To64(result);
}

void	XI64ShiftR(XI64* presultf, const XI64* poriginf, int numBits) /* *presult = *porigin >> *numBits*/
{
	XI64h result, origin;

	To64(origin)= *poriginf;
	result		= origin >> numBits;
	*presultf	= To64(result);
}

