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
static void unsigned_divide(
    XLONG dividend_high,	/*Mehulak*/
    XULONG dividend_low,	/*Mehulak*/
    XLONG divisor_high,	/*Mehalek*/
    XULONG divisor_low,	/*Mehalek*/
    XULONG *quotient		/*Mana*/
);
static void div_HighZeroZeroLow (XULONG divid_high,XULONG divis_low,XLONG *r_high,XULONG *r_low,XBOOL negative);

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

/*=========================================================================

	rX is a 32 bit varible.
	=======================

	-	-	r6	r7
					*
	-	-	r4	r5
					=
	r0	r1	r2	r3

	Multiply R5 by R7, leaving the 64-bit result in R2 and R3. 
	Multiply R5 by R6, adding the 64-bit result to R1 and R2. 
	Multiply R4 by R7, adding the 64-bit result to R1 and R2. 
	Multiply R4 by R6, adding the 64-bit result to R0 and R1. 

	The real result is 128 bit (R0 -> R3), 
	we will return the 64 bit result ((high)R2 (low)R3)

=====================================================================*/

	XLONG	r1=0,
			r2=0,
			r3=0,
			r4,
			r6;

	XULONG r5,r7;

	XI64GetLong(poriginf,&r6,&r7);
	XI64GetLong(poffsetf,&r4,&r5);

	/*	r2 r3 = r5 * r7 
		r1 r2 = r5 * r6  */
	Mul_2x32Bit(r5,r7,&r2,&r3);
	Mul_2x32Bit(r5,r6,&r1,&r2);

	/*	r1 r2 += r4 * r7  */
	Mul_2x32Bit(r4,r7,&r1,&r2);

	XI64SetLong(presultf,r2,r3);
}

/*======================== End Multiplication Functionality =======================*/



/*======================== Division Functionality =================================*/

/*	Division Macros		*/
#define ABS(x)  ((x) < 0 ? -(x) : (x))


/*	Division Functions	*/
static void unsigned_divide(
    XLONG dividend_high,	/*Mehulak*/
    XULONG dividend_low,	/*Mehulak*/
    XLONG divisor_high,	/*Mehalek*/
    XULONG divisor_low,	/*Mehalek*/
    XULONG *quotient		/*Mana*/
)
{
  XULONG q, bit, tmp_low;
  XLONG i, num_bits, tmp_high;
  XI64 remainder64, divisor, dividend, d ,t64;
  XLONG	msb_on_only=0x80000000;
  XBOOL	skip_trivial_check=XFALSE;

  XI64SetLong(&remainder64,0,0);
  *quotient = 0;

  if((divisor_high==msb_on_only)&&(dividend_high==msb_on_only))
  {
	  skip_trivial_check=XTRUE;
  }

  if((dividend_high==msb_on_only)&&((signed)divisor_high>(signed)dividend_high))
  {  
	if(((signed)divisor_high>0)||(dividend_high==msb_on_only))
		skip_trivial_check=XTRUE;
	else
		*quotient =	1; 
  }

  XI64SetLong(&dividend,dividend_high,dividend_low);
  XI64SetLong(&divisor,divisor_high,divisor_low);

  if (skip_trivial_check==XFALSE)
  {
	  if (dividend_high==msb_on_only)
	  {	 
		  if ((signed)divisor_high>(signed)dividend_high)
			  	return;
	  }

	  if ((unsigned)divisor_high>(signed)dividend_high)
		 return;
  }

   /* For an integer of size 64, this algorithm will take 64 steps.  This
	  makes it slower the "high-radix" division algorithms. */

  num_bits = 64;

  while (XI64GE(&remainder64,&divisor)==XFALSE) 
  {
    XI64GetLong(&dividend,&tmp_high,&tmp_low);
	bit = ((XULONG)tmp_high & 0x80000000) >> 31;
	XI64ShiftL(&remainder64 ,&remainder64, 1);
	remainder64.DontUseIt[0]=remainder64.DontUseIt[0]| bit;
    XI64Set(&d , &dividend);
	XI64ShiftL(&dividend ,&dividend, 1);
    num_bits--;

	if (num_bits < 0) 
	{
			return;
	}
  }

  /* The loop, above, always goes one iteration too far.
     To avoid inserting an "if" statement inside the loop
     the last iteration is simply reversed. */

  XI64Set(&dividend ,&d);
  XI64ShiftR(&remainder64,&remainder64, 1);
  num_bits++;

  for (i = 0; i < num_bits; i++) {
    XI64GetLong(&dividend,&tmp_high,&tmp_low);
	bit = (tmp_high & 0x80000000) >> 31;
	XI64ShiftL(&remainder64 ,&remainder64, 1);
	remainder64.DontUseIt[0]=remainder64.DontUseIt[0]| bit;
	XI64Sub(&t64,&remainder64,&divisor);
    q = !((t64.DontUseIt[1] & 0x80000000) >> 31);
    XI64ShiftL(&dividend,&dividend, 1);
    *quotient = (*quotient << 1) | q;
    if (q) {
		XI64Set(&remainder64,&t64);
     }
  }
}  /* unsigned_divide */


static void div_HighZeroZeroLow (XULONG divid_high,XULONG divis_low,XLONG *r_high,XULONG *r_low,XBOOL negative)
{
	XLONG divid_low=0;
	XLONG i,divis_high=0;
	XULONG stamper=0,validate_result;
	double cmpvar,esroni=0;

	*r_high = divid_high / divis_low;
	
	if ((divid_high % divis_low)==0) 
	{
		if (negative==XTRUE) *r_high=*r_high-1;
		return;
	}
	 
	esroni = (double)divid_high / divis_low;
	esroni -=(double)*r_high;

	for(i=0;i<32;i++)
	{
		stamper=0;

/* 		cmpvar =1/pow(2,i+1); */
		cmpvar =1/ (2 << i);
		if (esroni>=cmpvar)
		{
			stamper=1;

			stamper<<=31-i;
			(*r_low)|=stamper;
				
			esroni-=cmpvar;
			if (esroni<=0)
			  i=33;
		}
	}

	if (i==34)
	{
		unsigned_divide(divid_high, divid_low,divis_high , divis_low, &validate_result);
		
		if (ABS((validate_result%2))!=ABS((*r_low%2)))
			*r_low=*r_low-1;
	}
}

void XI64Div(XI64* presultf, const XI64* poriginf, const XI64* poffsetf) /* *presult = *porigin + *poffset */
{
	XLONG	dividend_high;	/*Mehulak*/
	XULONG	dividend_low;	/*Mehulak*/
	XLONG	divisor_high;	/*Mehalek*/
	XULONG	divisor_low;	/*Mehalek*/
	XLONG	result_high=0;
	XULONG	result_low=0;	/*Mana*/
	XCHAR	cr;
	XBOOL	negtive_result=XFALSE;

	XI64GetLong(poriginf,&dividend_high,&dividend_low);
	XI64GetLong(poffsetf,&divisor_high,&divisor_low);

	assert(!((divisor_high==0)&&(divisor_low==0)));

	if ((divisor_high==0)&&((divisor_low==1)||(divisor_low==-1))) 
	{
		XI64SetLong(presultf,dividend_high,divisor_low*dividend_low);
		return;
	}

	if ((dividend_high==0)&&(dividend_low==0)) 
	{
		XI64SetLong(presultf,0,0);
		return;
	}

	if ((dividend_high==0)&&(divisor_high==0))
	{
		result_low = dividend_low / divisor_low;
		XI64SetLong(presultf,0, result_low);
		return;
	}

	if (dividend_high<0)
	{
		dividend_high^=0xFFFFFFFF;
		dividend_low^=0xFFFFFFFF;
		cr=(dividend_low==0xFFFFFFFF)?1:0;
		dividend_low+=1;
		dividend_high+=cr;

		if (divisor_high<0)
		{
			divisor_high^=0xFFFFFFFF;
			divisor_low^=0xFFFFFFFF;
			cr = (divisor_low==0xFFFFFFFF)?1:0;
			divisor_low+=1;
			divisor_high+=cr;
		}
		else
		{
			negtive_result=XTRUE;
		}
	}

	else 
	{
		if (dividend_high>0)
		{	
			if (divisor_high<0)
			{
				divisor_high^=0xFFFFFFFF;
				divisor_low^=0xFFFFFFFF;
				cr = (divisor_low==0xFFFFFFFF)?1:0;
				divisor_low+=1;
				divisor_high+=cr;

				negtive_result=XTRUE;
			}
		}
	}

	if ((dividend_low==0)&&(divisor_high==0))
	{
		div_HighZeroZeroLow(dividend_high,divisor_low,&result_high,&result_low,negtive_result);
	}
	else
	{
		unsigned_divide(dividend_high, dividend_low,divisor_high , divisor_low, &result_low);
	
		if ((divisor_high==0)&&(divisor_low!=0))
			result_high=dividend_high/divisor_low;
	}

	/* To skip the negtive_result test*/
	if ((result_low==0)&&(result_high==0))
		negtive_result=XFALSE;

	if (negtive_result==XTRUE)
	{
		
		result_high=-result_high;
		result_high-=1;
		result_low=-result_low;

		if ((poriginf->DontUseIt[1]==-(poffsetf->DontUseIt[0])-1)&&
			(poffsetf->DontUseIt[1]==0)&&(result_low!=4294967295)&&
				(poffsetf->DontUseIt[0]>2147474100)&&(poffsetf->DontUseIt[0]<4294967295)&&
					((unsigned)poriginf->DontUseIt[0]>2147474100)&&((unsigned)poriginf->DontUseIt[0]<4294967295))				
						result_high+=1;


	}
	else
	{						
		if (((unsigned)poriginf->DontUseIt[1]>2147474100)&&((unsigned)poriginf->DontUseIt[1]<4294967295)
			&&(poriginf->DontUseIt[1]==-(poffsetf->DontUseIt[0]))
				&&(poriginf->DontUseIt[0]==0)&&(poffsetf->DontUseIt[1]==0))	
					result_high-=1;
	}

	if ((dividend_high==0x80000000)&&(dividend_low==0)&&(result_low==0)&&(result_high==0))
	{
		if (poffsetf->DontUseIt[1] & 0x80000000)
		{
			result_low=1;
		}
		else	
		{
			result_low=-1;
			result_high=-1;
		}
	}

	XI64SetLong(presultf,result_high,result_low);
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
