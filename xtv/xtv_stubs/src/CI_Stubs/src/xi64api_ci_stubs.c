/*****************************************************************************\
  Copyright (c) NDS Limited 2007
  
  P R O P R I E T A R Y & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  */
/*****************************************************************************\
  \Implementation details: Stub
  
  
\*****************************************************************************/
  
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xi64api_ci_stubs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define To64(a) (*((XI64*)&a))
/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*===========================================================================*/

void XI64_COMMON_IMPL_Set(XI64* ptarget, const XI64* porigin)
{
	if(porigin) {
		*ptarget = *porigin;
	} else {
		ptarget->DontUseIt[0] = 0;
		ptarget->DontUseIt[1] = 0;
	}
}

XBOOL64	XI64_COMMON_IMPL_Equal(const XI64* ptarget, const XI64* porigin)
{
	return (XBOOL64)((ptarget->DontUseIt[0] == porigin->DontUseIt[0]) &&
					 (ptarget->DontUseIt[1] == porigin->DontUseIt[1]));
}

XBOOL64	XI64_COMMON_IMPL_Equal0(const XI64* ptarget)
{
	return (XBOOL64)((ptarget->DontUseIt[0] == 0) &&
					 (ptarget->DontUseIt[1] == 0));
}
/* character representation, 10 based */
char*	XI64_COMMON_IMPL_ToChar(const XI64* ptarget)
{
	XLONG  high;
	XULONG low;
	static char s_buffer[50];

	if(ptarget) {
		XI64GetLong(ptarget, &high, &low);
		sprintf(s_buffer,"(%ld, %lu)", high, low);
	} else
		strcpy(s_buffer, "00");
	return s_buffer;
}



XBOOL64	XI64_COMMON_IMPL_GE(const XI64* ptargetf, const XI64* poriginf)
{
	XI64h target;
	XI64h origin;
	To64(target) =  *ptargetf;
	To64(origin) =  *poriginf;
	return (XBOOL64)(target >= origin);
}


XBOOL64	XI64_COMMON_IMPL_Negative(const XI64* ptargetf)
{
	XI64h target;
	To64(target) = *ptargetf;
	return (XBOOL64)(target < 0);
}


void XI64_COMMON_IMPL_SetLong(XI64* ptargetf, XLONG high, XULONG low)
{
	XI64h target;
	target = high;
	target = (target << 32) | low;
	*ptargetf = To64(target);
}

void XI64_COMMON_IMPL_GetLong(const XI64* ptargetf, XLONG* phigh, XULONG* plow)
{
	XI64h target;
	To64(target) =  *ptargetf;
	*plow = (XULONG)target;
	*phigh = (XLONG)(target>>32);
}

void XI64_COMMON_IMPL_Add(XI64* presultf, const XI64* poriginf, const XI64* poffsetf) // *presult = *porigin + *poffset
{
	XI64h result, origin, offset;

	To64(origin) =  *poriginf;
	To64(offset) =  *poffsetf;
	result = origin + offset;
	*presultf = To64(result);
}

void	XI64_COMMON_IMPL_Sub(XI64* presultf, const XI64* poriginf, const XI64* poffsetf) // *presult = *porigin - *poffset
{
	XI64h result, origin, offset;

	To64(origin) =  *poriginf;
	To64(offset) =  *poffsetf;
	result = origin - offset;
	*presultf = To64(result);
}

void XI64_COMMON_IMPL_Div(XI64* presultf, const XI64* poriginf, const XI64* poffsetf) // *presult = *porigin + *poffset
{
	XI64h result, origin, offset;

	To64(origin) =  *poriginf;
	To64(offset) =  *poffsetf;
	result = origin / offset;
	*presultf = To64(result);
}

void XI64_COMMON_IMPL_Mul(XI64* presultf, const XI64* poriginf, const XI64* poffsetf) // *presult = *porigin + *poffset
{
	XI64h result, origin, offset;

	To64(origin) =  *poriginf;
	To64(offset) =  *poffsetf;
	result = origin * offset;
	*presultf = To64(result);
}

void	XI64_COMMON_IMPL_ShiftL(XI64* presultf, const XI64* poriginf, int numBits) // *presult = *porigin << *numBits
{
	XI64h result, origin;

	To64(origin)= *poriginf;
	result		= origin << numBits;
	*presultf	= To64(result);
}

void	XI64_COMMON_IMPL_ShiftR(XI64* presultf, const XI64* poriginf, int numBits) // *presult = *porigin >> *numBits
{
	XI64h result, origin;

	To64(origin)= *poriginf;
	result		= origin >> numBits;
	*presultf	= To64(result);
}

                      

