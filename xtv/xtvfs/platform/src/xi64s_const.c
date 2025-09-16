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
	$Modtime: 10/14/03 10:01a $

	$Revision: 2 $

****************************************************************************/
#include "xtvfs_common.h"
#include "xtvtypes.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <assert.h>
#include <math.h>
#include "xtvfs_xdebug.h"

XDEBUG_DEFINE_FILE("xi64s_const.c",XFS)


#define To64(a) (*((XI64*)&a))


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
XSHORT Mul_AddCarry(XSHORT *ToAdd, XSHORT *AddTo)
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

void Mul_2x32Bit(XLONG x, XLONG y, XLONG *result_h, XLONG *result_l)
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
void unsigned_divide(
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

	if((divisor_high==msb_on_only)&&(dividend_high==msb_on_only)) {
		skip_trivial_check=XTRUE;
	}

	if((dividend_high==msb_on_only)&&((signed)divisor_high>(signed)dividend_high)) {
		if(((signed)divisor_high>0)||(dividend_high==msb_on_only))
			skip_trivial_check=XTRUE;
		else
			*quotient =	1;
	}

	XI64SetLong(&dividend,dividend_high,dividend_low);
	XI64SetLong(&divisor,divisor_high,divisor_low);

	if (skip_trivial_check==XFALSE) {
		if (dividend_high==msb_on_only) {
			if ((signed)divisor_high>(signed)dividend_high)
				return;
		}

		if ((unsigned)divisor_high>(signed)dividend_high)
			return;
	}

	/* For an integer of size 64, this algorithm will take 64 steps.  This
	makes it slower the "high-radix" division algorithms. */

	num_bits = 64;

	while (XI64GE(&remainder64,&divisor)==XFALSE) {
		XI64GetLong(&dividend,&tmp_high,&tmp_low);
		bit = ((XULONG)tmp_high & 0x80000000) >> 31;
		XI64ShiftL(&remainder64 ,&remainder64, 1);
		remainder64.DontUseIt[0]=remainder64.DontUseIt[0]| bit;
		XI64Set(&d , &dividend);
		XI64ShiftL(&dividend ,&dividend, 1);
		num_bits--;

		if (num_bits < 0) {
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


void div_HighZeroZeroLow (XULONG divid_high,XULONG divis_low,XLONG *r_high,XULONG *r_low,XBOOL negative)
{
	XLONG divid_low=0;
	XLONG i,divis_high=0;
	XULONG stamper=0,validate_result;
	double cmpvar,esroni=0;

	*r_high = divid_high / divis_low;

	if ((divid_high % divis_low)==0) {
		if (negative==XTRUE)
			*r_high=*r_high-1;
		return;
	}

	esroni = (double)divid_high / divis_low;
	esroni -=(double)*r_high;

	for(i=0;i<32;i++) {
		stamper=0;

		cmpvar =1/pow(2,i+1);
		if (esroni>=cmpvar) {
			stamper=1;

			stamper<<=31-i;
			(*r_low)|=stamper;

			esroni-=cmpvar;
			if (esroni<=0)
				i=33;
		}
	}

	if (i==34) {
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
	XDEBUG_DEFINE_FUNC(XI64Div);

	XI64GetLong(poriginf,&dividend_high,&dividend_low);
	XI64GetLong(poffsetf,&divisor_high,&divisor_low);

	XERR_AB(!((divisor_high==0)&&(divisor_low==0)));

	if ((divisor_high==0)&&((divisor_low==1)||(divisor_low==-1))) {
		XI64SetLong(presultf,dividend_high,divisor_low*dividend_low);
		return;
	}

	if ((dividend_high==0)&&(dividend_low==0)) {
		XI64SetLong(presultf,0,0);
		return;
	}

	if ((dividend_high==0)&&(divisor_high==0)) {
		result_low = dividend_low / divisor_low;
		XI64SetLong(presultf,0, result_low);
		return;
	}

	if (dividend_high<0) {
		dividend_high^=0xFFFFFFFF;
		dividend_low^=0xFFFFFFFF;
		cr=(dividend_low==0xFFFFFFFF)?1:0;
		dividend_low+=1;
		dividend_high+=cr;

		if (divisor_high<0) {
			divisor_high^=0xFFFFFFFF;
			divisor_low^=0xFFFFFFFF;
			cr = (divisor_low==0xFFFFFFFF)?1:0;
			divisor_low+=1;
			divisor_high+=cr;
		} else {
			negtive_result=XTRUE;
		}
	}
	else {
		if (dividend_high>0) {
			if (divisor_high<0) {
				divisor_high^=0xFFFFFFFF;
				divisor_low^=0xFFFFFFFF;
				cr = (divisor_low==0xFFFFFFFF)?1:0;
				divisor_low+=1;
				divisor_high+=cr;

				negtive_result=XTRUE;
			}
		}
	}

	if ((dividend_low==0)&&(divisor_high==0)) {
		div_HighZeroZeroLow(dividend_high,divisor_low,&result_high,&result_low,negtive_result);
	} else {
		unsigned_divide(dividend_high, dividend_low,divisor_high , divisor_low, &result_low);

		if ((divisor_high==0)&&(divisor_low!=0))
			result_high=dividend_high/divisor_low;
	}

	/* To skip the negtive_result test*/
	if ((result_low==0)&&(result_high==0))
		negtive_result=XFALSE;

	if (negtive_result==XTRUE) {

		result_high=-result_high;
		result_high-=1;
		result_low=-result_low;

		if ((poriginf->DontUseIt[1]==-(poffsetf->DontUseIt[0])-1)&&
				(poffsetf->DontUseIt[1]==0)&&(result_low!=4294967295)&&
				(poffsetf->DontUseIt[0]>2147474100)&&(poffsetf->DontUseIt[0]<4294967295)&&
				((unsigned)poriginf->DontUseIt[0]>2147474100)&&((unsigned)poriginf->DontUseIt[0]<4294967295))
			result_high+=1;


	} else {
		if (((unsigned)poriginf->DontUseIt[1]>2147474100)&&((unsigned)poriginf->DontUseIt[1]<4294967295)
				&&(poriginf->DontUseIt[1]==-(poffsetf->DontUseIt[0]))
				&&(poriginf->DontUseIt[0]==0)&&(poffsetf->DontUseIt[1]==0))
			result_high-=1;
	}

	if ((dividend_high==0x80000000)&&(dividend_low==0)&&(result_low==0)&&(result_high==0)) {
		if (poffsetf->DontUseIt[1] & 0x80000000) {
			result_low=1;
		} else {
			result_low=-1;
			result_high=-1;
		}
	}

	XI64SetLong(presultf,result_high,result_low);
	XDEBUG_EXIT_POINT
    return;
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

