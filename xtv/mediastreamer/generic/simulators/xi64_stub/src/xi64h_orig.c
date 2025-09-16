/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2000
	All rights reserved

	Project:		XTV
	Module:			XTVFS
	File:			XI64h.c
	Author:			Semion Zak
	Date:			11/10/2000

	Description:	Poor men OO 64 bit long platform independent interface. 
					Implementation is platform dependent.
					hardware implementation
	Last changed by $Author: Szak $ 
	$Modtime: 11/26/02 18:11 $ 
	$Revision: 29 $ 
	History:		$History: xi64h.c $ 
 * 
 * *****************  Version 29  *****************
 * User: Szak         Date: 11/27/02   Time: 9:16
 * Updated in $/Tree/ENVIRONMENTS/Sky+/ST5514_OpenTV_PACE/XTVSer/XTVFS_RB/src
 * 
 * *****************  Version 26  *****************
 * User: Szak         Date: 11/26/02   Time: 18:06
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/XTVFS_RB_2_1/src
 * XTVFS_RB_2.1.b restored
 * 
 * *****************  Version 25  *****************
 * User: Szak         Date: 8/14/02    Time: 10:45a
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/XTVFS_RB/src
 * Ver.14.00.F
 * 
 * *****************  Version 22  *****************
 * User: Szak         Date: 5/28/02    Time: 4:33p
 * Updated in $/NEW/Modules/XTVFS/src
 * after merge
 * 
 * *****************  Version 23  *****************
 * User: Szak         Date: 5/12/02    Time: 9:44a
 * Updated in $/NEW/Modules/XTVFSCN/src
 * 
 * *****************  Version 21  *****************
 * User: Ninbari      Date: 4/28/02    Time: 11:09a
 * Updated in $/NEW/Tools/Arithmetical_Test
 * Fixed (dividend_high==0x80000000) bug.
 * 
 * *****************  Version 20  *****************
 * User: Ninbari      Date: 2/19/02    Time: 10:43a
 * Updated in $/NEW/PVR1/OnCore/PACE_ST_NDSCore/XTVFS/src
 * Add Div patch, fix Mul bug.
 * 
 * *****************  Version 19  *****************
 * User: Ninbari      Date: 2/18/02    Time: 3:37p
 * Updated in $/NEW/PVR1/OnCore/PACE_ST_NDSCore/XTVFS/src
 * Fixed Add and Sub bugs, changed Div algorithm.
 * 
 * *****************  Version 18  *****************
 * User: Ninbari      Date: 1/07/02    Time: 1:41p
 * Updated in $/NEW/PVR1/OnCore/PACE_ST_NDSCore/XTVFS/src
 * Div bug fix for OnCore project
 * 
 * *****************  Version 17  *****************
 * User: Szak         Date: 12/31/01   Time: 6:12p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * get avay ST wornings
 * 
 * *****************  Version 16  *****************
 * User: Dsalis       Date: 12/20/01   Time: 11:33a
 * Updated in $/NEW/Modules/XTVFS/src
 * Reverting back to previous version.  Don't need new function
 * XI64GR since can use XI64GE to get the desired result.
 * 
 * *****************  Version 14  *****************
 * User: Szak         Date: 11/29/01   Time: 4:55p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/src
 * 
 * *****************  Version 11  *****************
 * User: Szak         Date: 11/28/01   Time: 8:28a
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Src
 * 
 * *****************  Version 10  *****************
 * User: Ninbari      Date: 9/24/01    Time: 5:08p
 * Updated in $/XTV/XTV_0_5/Environment/PC/PC_PSC_OpenTV/XTVFS/Common/Src
 * Add division functionality
 * 
 * *****************  Version 9  *****************
 * User: Szak         Date: 6/24/01    Time: 3:27p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Less wornings
 * 
 * *****************  Version 8  *****************
 * User: Ninbari      Date: 6/17/01    Time: 11:46a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Add Multiplication functionality for ST
 * 
 * *****************  Version 7  *****************
 * User: Szak         Date: 6/06/01    Time: 3:55p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * From Ver.8.01.b
 * 
 * *****************  Version 9  *****************
 * User: Ninbari      Date: 6/03/01    Time: 4:19p
 * Updated in $/XTV/XTV_0_5/Experiment/XTVFS/Common/Src
 * ST Compatibility
 * 
 * *****************  Version 6  *****************
 * User: Szak         Date: 2/28/01    Time: 11:02a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * 02.a XI64ToChar added 
 * 
 * *****************  Version 5  *****************
 * User: Szak         Date: 2/08/01    Time: 11:13a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * NDS-XTV - MSky272 : Adress exception in 64 bit arithmetic. Native 64
 * bit variables request 8 bytes alignment .
 * 
 * *****************  Version 4  *****************
 * User: Szak         Date: 1/28/01    Time: 3:01p
 * Updated in $/Backup/Modules/XTVFSX/Common/Src
 * Div and Mul functions
 * 
 * *****************  Version 3  *****************
 * User: Szak         Date: 11/13/00   Time: 11:01a
 * Updated in $/XTV/XTVFS/XTVFSX/XtvFsH
 * XTVFS_GetContiguousAllocatedBlocks fix + fragment disk tool +
 * partitioning merge from CAD1/Devided
 * 
 * *****************  Version 2  *****************
 * User: Szak         Date: 10/31/00   Time: 10:01a
 * Updated in $/XTV/XTVFS/XTVFSX/XtvFsH
 * 64 bits file size checked with little files
 * 
 * *****************  Version 1  *****************
 * User: Szak         Date: 10/30/00   Time: 11:06a
 * Created in $/XTV/XTVFS/XTVFSX/XtvFsH
 * 
 * *****************  Version 1  *****************
 * User: Szak         Date: 10/29/00   Time: 2:15p
 * Created in $/XTV/XTVFS/XTVFSX
 
****************************************************************************/
#include "xtvtypes.h"
#include "xi64_conversion.h"
#include "nds/xstd.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <assert.h>

/* Hardware implementation */

#ifdef _MSC_VER
typedef __int64 XI64h;
#else
#ifdef __LL_Is_64		/* Multi */
typedef long long XI64h;
#else
#define _SOFT_64
#endif
#endif

#ifdef STBS
#define _SOFT_64
#endif

#define To64(a) (*((XI64*)&a))

static XSHORT Mul_AddCarry(XSHORT *ToAdd, XSHORT *AddTo);
static void Mul_2x32Bit(XLONG x, XLONG y, XLONG *result_h, XLONG *result_l);


uint32_t xint64_t_low(const xint64_t * origin)
{
    return (unsigned long) (*origin);
}

int32_t xint64_t_high(const xint64_t * origin)
{
    return (long)((*origin) >> 32);
}

xint64_t xint64_t_div(const xint64_t * const a, const xint64_t * const b)
{
    return *a / *b ;
}

xint64_t i32_to_xint64_t(int32_t origin_high, uint32_t origin_low)
{
    return (((xint64_t) origin_high) << 32U) | (xint64_t)origin_low ;
}

void XI64Set(XI64* ptarget, const XI64* porigin)
{
	if(porigin){
		*ptarget = *porigin;
	}
	else{
		ptarget->DontUseIt[0] = 0;
		ptarget->DontUseIt[1] = 0;
	}
}

XBOOL64	XI64Equal(const XI64* ptarget, const XI64* porigin)
{
	return (XBOOL64)((ptarget->DontUseIt[0] == porigin->DontUseIt[0]) &&
		(ptarget->DontUseIt[1] == porigin->DontUseIt[1]));
}

XBOOL64	XI64Equal0(const XI64* ptarget) 
{
	return (XBOOL64)((ptarget->DontUseIt[0] == 0) &&
		(ptarget->DontUseIt[1] == 0));
}
/* character representation, 10 based */
char*	XI64ToChar(const XI64* ptarget)
{
	XLONG  high; 
	XULONG low;
	static char s_buffer[50];

	if(ptarget){
		XI64GetLong(ptarget, &high, &low);
		sprintf(s_buffer,"(%ld, %lu)", high, low);
	}
	else
		strcpy(s_buffer, "00");
	return s_buffer;
}

#ifndef _SOFT_64


XBOOL64	XI64GE(XI64* ptargetf, const XI64* poriginf) 
{
	XI64h target; 
	XI64h origin;
	To64(target) =  *ptargetf;
	To64(origin) =  *poriginf;
	return (XBOOL64)(target >= origin);
}


XBOOL64	XI64Negative(XI64* ptargetf) 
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

void XI64GetLong(XI64* ptargetf, XLONG* phigh, XULONG* plow)
{
	XI64h target;
	To64(target) =  *ptargetf;
	*plow = (XULONG)target;
	*phigh = (XLONG)(target>>32);
}

void XI64Add(XI64* presultf, const XI64* poriginf, const XI64* poffsetf) // *presult = *porigin + *poffset 
{
	XI64h result, origin, offset;

	To64(origin) =  *poriginf;
	To64(offset) =  *poffsetf;
	result = origin + offset;
	*presultf = To64(result);
}

void	XI64Sub(XI64* presultf, const XI64* poriginf, const XI64* poffsetf) // *presult = *porigin - *poffset 
{
	XI64h result, origin, offset;

	To64(origin) =  *poriginf;
	To64(offset) =  *poffsetf;
	result = origin - offset;
	*presultf = To64(result);
}

void XI64Div(XI64* presultf, const XI64* poriginf, const XI64* poffsetf) // *presult = *porigin + *poffset 
{
	XI64h result, origin, offset;

	To64(origin) =  *poriginf;
	To64(offset) =  *poffsetf;
	result = origin / offset;
	*presultf = To64(result);
        printf("ELLLADDDD");
}

void XI64Mul(XI64* presultf, const XI64* poriginf, const XI64* poffsetf) // *presult = *porigin + *poffset 
{
	XI64h result, origin, offset;

	To64(origin) =  *poriginf;
	To64(offset) =  *poffsetf;
	result = origin * offset;
	*presultf = To64(result);
}

void	XI64ShiftL(XI64* presultf, const XI64* poriginf, int numBits) // *presult = *porigin << *numBits 
{
	XI64h result, origin;
	
	To64(origin)= *poriginf;
	result		= origin << numBits;
	*presultf	= To64(result);
}

void	XI64ShiftR(XI64* presultf, const XI64* poriginf, int numBits) // *presult = *porigin >> *numBits 
{
	XI64h result, origin;
	
	To64(origin)= *poriginf;
	result		= origin >> numBits;
	*presultf	= To64(result);
}


#else

XBOOL64	XI64GE(const XI64* ptargetf, const XI64* poriginf) 
{

	if (ptargetf->DontUseIt[1] > poriginf->DontUseIt[1]) 
		return XTRUE;

	if (ptargetf->DontUseIt[1] < poriginf->DontUseIt[1]) 
		return XFALSE;

	return ((unsigned)ptargetf->DontUseIt[0] >= (unsigned)poriginf->DontUseIt[0]);

}



XBOOL64	XI64Negative(const XI64* ptargetf) 
{
	return (ptargetf->DontUseIt[1] < 0);
}


void XI64SetLong(XI64* ptargetf, XLONG high, XULONG low)
{
	ptargetf->DontUseIt[1]	=	high;
	ptargetf->DontUseIt[0]	=	low;

}

void XI64GetLong(const XI64* ptargetf, XLONG* phigh, XULONG* plow)
{
	*phigh	=	ptargetf->DontUseIt[1];
	*plow	=	ptargetf->DontUseIt[0];
}

void XI64Add(XI64* presultf, const XI64* poriginf, const XI64* poffsetf) /* *presult = *porigin + *poffset */
{
	XCHAR	add2high=0;
	XBOOL64	chk4carry=XTRUE;

	if(((signed)poriginf->DontUseIt[0] < 0)&&((signed)poffsetf->DontUseIt[0] < 0))	{
		add2high=1;
		chk4carry=XFALSE;
	}

	else if(((signed)poriginf->DontUseIt[0] >= 0)&&((signed)poffsetf->DontUseIt[0] >= 0))	{
		add2high=0;
		chk4carry=XFALSE;
	}
	
	presultf->DontUseIt[0] = poriginf->DontUseIt[0] + poffsetf->DontUseIt[0];
	presultf->DontUseIt[1] = poriginf->DontUseIt[1] + poffsetf->DontUseIt[1];

	if (chk4carry==XTRUE)
		add2high=((signed)presultf->DontUseIt[0] >= 0 ) ? 1 : 0;

	presultf->DontUseIt[1] +=(long)add2high;
}

void	XI64Sub(XI64* presultf, const XI64* poriginf, const XI64* poffsetf) /* *presult = *porigin - *poffset */
{
	XULONG	org_poriginf_zero = (unsigned)poriginf->DontUseIt[0];
	XULONG	org_poffset_zero =  (unsigned)poffsetf->DontUseIt[0];

	presultf->DontUseIt[1] = poriginf->DontUseIt[1] - poffsetf->DontUseIt[1];
	presultf->DontUseIt[0] = poriginf->DontUseIt[0] - poffsetf->DontUseIt[0];

	if (org_poriginf_zero < org_poffset_zero) 
		presultf->DontUseIt[1] -=1;
}

/*======================== Multiplication Functionality ===========================*/

/*	Multiplication	Macros		*/
#define ADD_LOW(b16,b32)	b16+=(XSHORT)(b32 & (0x0000FFFF));
#define ADD_HIGH(b16,b32)	b16+=(XSHORT)((b32 & (0xFFFF0000))>>16);

/*	Multiplication Functions	*/
static XSHORT Mul_AddCarry(XSHORT *ToAdd, XSHORT *AddTo)
{
	XSHORT	add2high=0;
	XBOOL64	chk4carry=XTRUE;

	if(((signed)*ToAdd < 0)&&((signed)*AddTo < 0))	{
		add2high=1;
		chk4carry=XFALSE;
	}

	else if(((signed)*ToAdd >= 0)&&((signed)*AddTo >= 0))	{
		add2high=0;
		chk4carry=XFALSE;
	}

	*AddTo+=*ToAdd;

	if (chk4carry==XTRUE)
		add2high=((signed)*AddTo >= 0 ) ? 1 : 0;

	*ToAdd = 0;
	return add2high;
}

/* Multiply two 32-bit integers.  */

static void Mul_2x32Bit(XLONG x, XLONG y, XLONG *result_h, XLONG *result_l)
{
/*=========================================================================

	To Multifly two 32 bit varibles, we will use 8x 16 bit varibles :
	
	-	  -	  x_h_ x_l_
						*
	-	  -	  y_h_ y_l_
				 		=
	aaaa bbbb cccc dddd
		
	And one 32 bit varible : TmpH_TmpL.

	Multiply y_l_ by x_l_, leaving the 32-bit result in cccc dddd. 
	Multiply y_l_ by x_h_, adding the 32-bit result in bbbb cccc.	
	Multiply y_h_ by x_l_, adding the 32-bit result in bbbb cccc. 
	Multiply y_h_ by x_h_, adding the 32-bit result in aaaa bbbb. 

=====================================================================*/
	
	XSHORT	aaaa=0,
			cccc=0,
			Tmp_Short=0;

	XUSHORT	bbbb=0,
			dddd=0,
			x_l_=0,
			y_l_=0,
			x_h_=0,
			y_h_=0;

	XLONG	TmpH_TmpL=0, TmpRes_Low, TmpRes_High;

	/* Init */
	ADD_LOW  (x_l_,x);
	ADD_HIGH (x_h_,x);
	ADD_LOW  (y_l_,y);
	ADD_HIGH (y_h_,y);

	/* Step 1 */
	TmpH_TmpL = x_l_ * y_l_;
	ADD_LOW  ( dddd , TmpH_TmpL );
	ADD_HIGH ( cccc , TmpH_TmpL );

	/* Step 2 */
	TmpH_TmpL = x_l_ * y_h_;

	ADD_LOW  ( Tmp_Short , TmpH_TmpL );
	bbbb+=Mul_AddCarry(&Tmp_Short , &cccc);

	ADD_HIGH ( Tmp_Short , TmpH_TmpL );
	aaaa+=Mul_AddCarry(&Tmp_Short , (XSHORT*)&bbbb);

	/* Step 3 */
	TmpH_TmpL = x_h_ * y_l_;

	ADD_LOW  ( Tmp_Short , TmpH_TmpL );
	bbbb+=Mul_AddCarry(&Tmp_Short , &cccc);

	ADD_HIGH ( Tmp_Short , TmpH_TmpL );
	aaaa+=Mul_AddCarry(&Tmp_Short , (XSHORT*)&bbbb);


	/* Step 4 */
	TmpH_TmpL = x_h_ * y_h_;
	
	ADD_LOW ( Tmp_Short , TmpH_TmpL );
	aaaa+=Mul_AddCarry(&Tmp_Short , (XSHORT*)&bbbb);

	ADD_HIGH ( aaaa , TmpH_TmpL );

	/*	Reassemble the 32 bit number	*/

	TmpRes_Low =  cccc;
	TmpRes_Low <<=16;
	TmpRes_Low += dddd;

	TmpRes_High =  aaaa;
	TmpRes_High <<=16;
	TmpRes_High += bbbb;

	/*	Adding the result to previous result	*/
	*result_l+=TmpRes_Low;
	*result_h+=TmpRes_High;
}

void XI64Mul(XI64* presultf, const XI64* poriginf, const XI64* poffsetf) /* *presult = *porigin + *poffset */
{
   xint64_t resultf;
   xint64_t originf;
   xint64_t offsetf;

   XI64_to_xint64_t(poriginf, &originf);
   XI64_to_xint64_t(poffsetf, &offsetf);

   resultf =  originf * offsetf ;

   xint64_t_to_XI64(&resultf,presultf);
}

/*======================== End Multiplication Functionality =======================*/



/*======================== Division Functionality =================================*/
void XI64Div(XI64* presultf, const XI64* poriginf, const XI64* poffsetf) /* *presult = *porigin + *poffset */
{
	xint64_t resultf;
	xint64_t originf;
	xint64_t offsetf;

	XI64_to_xint64_t(poriginf, &originf);
	XI64_to_xint64_t(poffsetf, &offsetf);
        printf("origin=%llu offset=%llu" , originf, offsetf);  
	resultf =  xint64_t_div(&originf,&offsetf);

	xint64_t_to_XI64(&resultf,presultf);
}

/*=========================End Division Functionality =============================*/


void	XI64ShiftL(XI64* presultf, const XI64* poriginf, int numBits) /* *presult = *porigin << *numBits */
{
	int i;
	XI64Set(presultf,poriginf);

	for (i=0;i<numBits;i++) {
		
		presultf->DontUseIt[1] <<=1;
		presultf->DontUseIt[1] +=((signed)presultf->DontUseIt[0] < 0 ) ? 1 : 0;
		presultf->DontUseIt[0] <<=1;
	}

}

void	XI64ShiftR(XI64* presultf, const XI64* poriginf, int numBits) /* *presult = *porigin >> *numBits */
{
	int i;
	XI64 result;
	XI64Set(&result,poriginf);

	for (i=0;i<numBits;i++) {
		
		result.DontUseIt[0] =(unsigned)result.DontUseIt[0]>>1;
		result.DontUseIt[0] +=(result.DontUseIt[1] & (long)1 ) ? 0x80000000 : 0;
		result.DontUseIt[1] >>=1;
	}

	presultf->DontUseIt[0]=result.DontUseIt[0];
	presultf->DontUseIt[1]=result.DontUseIt[1];
	
	*presultf = To64(result);

}

#endif


int XI64_to_xint64_t(const XI64 *p_xi64, xint64_t *p_xint64_t)
{
	XLONG		high_val_64;
	XULONG		low_val_64;
    int32_t		high;
    uint32_t	low;

    if (p_xi64 == NULL || p_xint64_t == NULL)
    {
        return -1;
    }

    XI64GetLong(p_xi64, &high_val_64, &low_val_64);
	high	= (int32_t)high_val_64;
	low		= (uint32_t)low_val_64;

    *p_xint64_t = i32_to_xint64_t(high, low);
    return 0;
}

int xint64_t_to_XI64(const xint64_t *p_xint64_t, XI64 *p_xi64)
{
    XLONG		high_val_64;
	XULONG		low_val_64;
    int32_t		high;
    uint32_t	low;

    if (p_xint64_t == NULL || p_xi64 == NULL)
    {
        return -1;
    }

	high = xint64_t_high(p_xint64_t);
    low = xint64_t_low(p_xint64_t);

	high_val_64 = (XLONG)high;
	low_val_64	= (XULONG)low;

    XI64SetLong(p_xi64, high_val_64, low_val_64);
    return 0;
}

char*	xint64_tToChar(const xint64_t *p_xint64_t, XINT64_T_STR xint64_t_str)
{
	int32_t		high;
    uint32_t	low;

	if(p_xint64_t)
	{
		high = xint64_t_high(p_xint64_t);
		low = xint64_t_low(p_xint64_t);
		sprintf(xint64_t_str,"(%ld, %lu)", high, low);
	}
	else
	{
		strcpy(xint64_t_str, "00");
	}
	return (xint64_t_str);
}
