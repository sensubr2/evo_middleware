/***************************************************************************
 *  Copyright (c) 2004-2007, Broadcom Corporation
 *  All Rights Reserved
 *  Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 *  $brcm_Workfile: bn_word.cpp $
 *  $brcm_Revision: cnovak_97454_NDS_HDI4/1 $
 *  $brcm_Date: 9/18/07 12:05a $
 *
 *  Module Description: Digital Signature Algorithm - FIPS-186
 *  Originally Provided By Jiang FU
 *
 *  Revision History:
 *
 *  $brcm_Log: /HDI/Hdi_4/bn/bn_word.cpp $
 * 
 * cnovak_97454_NDS_HDI4/1   9/18/07 12:05a cnovak
 * CSP114793:
 * 
 * 1   4/15/05 8:53a anikzad
 * DSA Algorithm to support HDCP/HDMI Signature verification
 * 
 ***************************************************************************/



#include "bn_lcl.h"

/*openssl-0.9.7d bn_word.c */

int BN_add_word(BIGNUM *a, BN_ULONG w)
{
	BN_ULONG l;
	int i;

	if (a->neg)
	{
		a->neg=0;
		i=BN_sub_word(a,w);
		if (!BN_is_zero(a))
			a->neg=!(a->neg);
		return(i);
	}
	w&=BN_MASK2;
	if (bn_wexpand(a,a->top+1) == NULL) return(0);
	i=0;
	for (;;)
	{
		if (i >= a->top)
			l=w;
		else
			l=(a->d[i]+(BN_ULONG)w)&BN_MASK2;
		a->d[i]=l;
		if (w > l)
			w=1;
		else
			break;
		i++;
	}
	if (i >= a->top)
		a->top++;
	return(1);
}

int BN_sub_word(BIGNUM *a, BN_ULONG w)
{
	int i;

	if (BN_is_zero(a) || a->neg)
	{
		a->neg=0;
		i=BN_add_word(a,w);
		a->neg=1;
		return(i);
	}

	w&=BN_MASK2;
	if ((a->top == 1) && (a->d[0] < w))
	{
		a->d[0]=w-a->d[0];
		a->neg=1;
		return(1);
	}
	i=0;
	for (;;)
	{
		if (a->d[i] >= w)
		{
			a->d[i]-=w;
			break;
		}
		else
		{
			a->d[i]=(a->d[i]-w)&BN_MASK2;
			i++;
			w=1;
		}
	}
	if ((a->d[i] == 0) && (i == (a->top-1)))
		a->top--;
	return(1);
}


int BN_mul_word(BIGNUM *a, BN_ULONG w)
{
	BN_ULONG ll;

	w&=BN_MASK2;
	if (a->top)
	{
		if (w == 0)
			BN_zero(a);
		else
		{
			ll=bn_mul_words(a->d,a->d,a->top,w);
			if (ll)
			{
				if (bn_wexpand(a,a->top+1) == NULL) return(0);
				a->d[a->top++]=ll;
			}
		}
	}
	return(1);
}
