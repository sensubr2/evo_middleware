/***************************************************************************
 *  Copyright (c) 2004-2007, Broadcom Corporation
 *  All Rights Reserved
 *  Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 *  $brcm_Workfile: bn_lib.cpp $
 *  $brcm_Revision: cnovak_97454_NDS_HDI4/1 $
 *  $brcm_Date: 9/18/07 12:03a $
 *
 *  Module Description: Digital Signature Algorithm - FIPS-186
 *  Originally Provided By Jiang FU
 *
 *  Revision History:
 *
 *  $brcm_Log: /HDI/Hdi_4/bn/bn_lib.cpp $
 * 
 * cnovak_97454_NDS_HDI4/1   9/18/07 12:03a cnovak
 * CSP114793:
 *
 * 1   4/15/05 8:52a anikzad
 * DSA Algorithm to support HDCP/HDMI Signature verification
 *
 ***************************************************************************/



#include "bn_lcl.h"
#include "balcore_base.h"	/* Macros to get the various handles */

#include <stdlib.h>

void BN_init(BIGNUM *a)
{
	BKNI_Memset(a,0,sizeof(BIGNUM));
}


BIGNUM *BN_new(void)
{
	BIGNUM *ret;

	if ((ret=(BIGNUM *)BKNI_Malloc(sizeof(BIGNUM))) == NULL)
	{
		BKNI_Printf("BN_F_BN_NEW,ERR_R_MALLOC_FAILURE\n");
		return(NULL);
	}
	ret->flags=BN_FLG_MALLOCED;
	ret->top=0;
	ret->neg=0;
	ret->dmax=0;
	ret->d=NULL;
	return(ret);
}

int BN_num_bits_word(BN_ULONG l)
{
	static const char bits[256]={
		0,1,2,2,3,3,3,3,4,4,4,4,4,4,4,4,
			5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,
			6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,
			6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,
			7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,
			7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,
			7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,
			7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,
			8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,
			8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,
			8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,
			8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,
			8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,
			8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,
			8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,
			8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,
	};

	if (l & 0xffff0000L)
	{
		if (l & 0xff000000L)
			return(bits[(int)(l>>24L)]+24);
		else	return(bits[(int)(l>>16L)]+16);
	}
	else
	{
		if (l & 0xff00L)
			return(bits[(int)(l>>8)]+8);
		else
			return(bits[(int)(l   )]  );
	}
}

int BN_num_bits(const BIGNUM *a)
{
	BN_ULONG l;
	int i;

	bn_check_top(a);

	if (a->top == 0) return(0);
	l=a->d[a->top-1];
	BDBG_ASSERT(l != 0);
	i=(a->top-1)*BN_BITS2;
	return(i+BN_num_bits_word(l));
}


/* This is used both by bn_expand2() and bn_dup_expand() */
/* The caller MUST check that words > b->dmax before calling this */
static BN_ULONG *bn_expand_internal(const BIGNUM *b, int words)
{
	BN_ULONG *A,*a = NULL;
	const BN_ULONG *B;
	int i;

	if (words > (INT_MAX/(4*BN_BITS2)))
	{
		BKNI_Printf("BN_F_BN_EXPAND_INTERNAL,BN_R_BIGNUM_TOO_LONG\n");
		return NULL;
	}

	bn_check_top(b);
	if (BN_get_flags(b,BN_FLG_STATIC_DATA))
	{
		BKNI_Printf("BN_F_BN_EXPAND_INTERNAL,BN_R_EXPAND_ON_STATIC_BIGNUM_DATA\n");
		return(NULL);
	}
	a=A=(BN_ULONG *)BKNI_Malloc(sizeof(BN_ULONG)*(words+1));
	if (A == NULL)
	{
		BKNI_Printf("BN_F_BN_EXPAND_INTERNAL,ERR_R_MALLOC_FAILURE\n");
		return(NULL);
	}
#if 1
	B=b->d;
	/* Check if the previous number needs to be copied */
	if (B != NULL)
	{
		for (i=b->top>>2; i>0; i--,A+=4,B+=4)
		{
			/*
			* The fact that the loop is unrolled
			* 4-wise is a tribute to Intel. It's
			* the one that doesn't have enough
			* registers to accomodate more data.
			* I'd unroll it 8-wise otherwise:-)
			*
			*		<appro@fy.chalmers.se>
			*/
			BN_ULONG a0,a1,a2,a3;
			a0=B[0]; a1=B[1]; a2=B[2]; a3=B[3];
			A[0]=a0; A[1]=a1; A[2]=a2; A[3]=a3;
		}
		switch (b->top&3)
		{
		case 3:	A[2]=B[2];
		case 2:	A[1]=B[1];
		case 1:	A[0]=B[0];
		case 0: /* workaround for ultrix cc: without 'case 0', the optimizer does
				* the switch table by doing a=top&3; a--; goto jump_table[a];
				* which fails for top== 0 */
			;
		}
	}

	/* Now need to zero any data between b->top and b->max */
	/* XXX Why? */

	A= &(a[b->top]);
	for (i=(words - b->top)>>3; i>0; i--,A+=8)
	{
		A[0]=0; A[1]=0; A[2]=0; A[3]=0;
		A[4]=0; A[5]=0; A[6]=0; A[7]=0;
	}
	for (i=(words - b->top)&7; i>0; i--,A++)
		A[0]=0;
#else
	BKNI_Memset(A,0,sizeof(BN_ULONG)*(words+1));
	BKNI_Memcpy(A,b->d,sizeof(b->d[0])*b->top);
#endif

	return(a);
}

BIGNUM *bn_expand2(BIGNUM *b, int words)
{
	if (words > b->dmax)
	{
		BN_ULONG *a = bn_expand_internal(b, words);

		if (a)
		{
			if (b->d)
				BKNI_Free(b->d);
			b->d=a;
			b->dmax=words;
		}
		else
			b = NULL;
	}
	return b;
}

int BN_set_word(BIGNUM *a, BN_ULONG w)
{
	int i,n;
	if (bn_expand(a,(int)(sizeof(BN_ULONG))*8) == NULL) return(0);

	n=sizeof(BN_ULONG)/BN_BYTES;
	a->neg=0;
	a->top=0;
	a->d[0]=(BN_ULONG)w&BN_MASK2;
	if (a->d[0] != 0) a->top=1;
	for (i=1; i<n; i++)
	{
		/* the following is done instead of
		* w>>=BN_BITS2 so compilers don't complain
		* on builds where sizeof(long) == BN_TYPES */
#ifndef SIXTY_FOUR_BIT /* the data item > unsigned long */
		w>>=BN_BITS4;
		w>>=BN_BITS4;
#else
		w=0;
#endif
		a->d[i]=(BN_ULONG)w&BN_MASK2;
		if (a->d[i] != 0) a->top=i+1;
	}
	return(1);
}

BIGNUM *BN_bin2bn(const unsigned char *s, int len, BIGNUM *ret)
{
	unsigned int i,m;
	unsigned int n;
	BN_ULONG l;

	if (ret == NULL) ret=BN_new();
	if (ret == NULL) return(NULL);
	l=0;
	n=len;
	if (n == 0)
	{
		ret->top=0;
		return(ret);
	}
	if (bn_expand(ret,(int)(n+2)*8) == NULL)
		return(NULL);
	i=((n-1)/BN_BYTES)+1;
	m=((n-1)%(BN_BYTES));
	ret->top=i;
	ret->neg=0;
	while (n-- > 0)
	{
		l=(l<<8L)| *(s++);
		if (m-- == 0)
		{
			ret->d[--i]=l;
			l=0;
			m=BN_BYTES-1;
		}
	}
	/* need to call this due to clear byte at top if avoiding
	* having the top bit set (-ve number) */
	bn_fix_top(ret);
	return(ret);
}


/* ignore negative */
int BN_bn2bin(const BIGNUM *a, unsigned char *to)
{
	int n,i;
	BN_ULONG l;

	n=i=BN_num_bytes(a);
	while (i-- > 0)
	{
		l=a->d[i/BN_BYTES];
		*(to++)=(unsigned char)(l>>(8*(i%BN_BYTES)))&0xff;
	}
	return(n);
}


int BN_ucmp(const BIGNUM *a, const BIGNUM *b)
{
	int i;
	BN_ULONG t1,t2,*ap,*bp;

	bn_check_top(a);
	bn_check_top(b);

	i=a->top-b->top;
	if (i != 0) return(i);
	ap=a->d;
	bp=b->d;
	for (i=a->top-1; i>=0; i--)
	{
		t1= ap[i];
		t2= bp[i];
		if (t1 != t2)
			return(t1 > t2?1:-1);
	}
	return(0);
}

void BN_clear_free(BIGNUM *a)
{
	int i;

	if (a == NULL) return;
	if (a->d != NULL)
	{
		OPENSSL_cleanse(a->d,a->dmax*sizeof(a->d[0]));
		if (!(BN_get_flags(a,BN_FLG_STATIC_DATA)))
			free(a->d);
	}
	i=BN_get_flags(a,BN_FLG_MALLOCED);
	OPENSSL_cleanse(a,sizeof(BIGNUM));
	if (i)
		free(a);
}

BIGNUM *BN_copy(BIGNUM *a, const BIGNUM *b)
{
	int i;
	BN_ULONG *A;
	const BN_ULONG *B;

	bn_check_top(b);

	if (a == b) return(a);
	if (bn_wexpand(a,b->top) == NULL) return(NULL);

#if 1
	A=a->d;
	B=b->d;
	for (i=b->top>>2; i>0; i--,A+=4,B+=4)
	{
		BN_ULONG a0,a1,a2,a3;
		a0=B[0]; a1=B[1]; a2=B[2]; a3=B[3];
		A[0]=a0; A[1]=a1; A[2]=a2; A[3]=a3;
	}
	switch (b->top&3)
	{
	case 3: A[2]=B[2];
	case 2: A[1]=B[1];
	case 1: A[0]=B[0];
	case 0: ; /* ultrix cc workaround, see comments in bn_expand_internal */
	}
#else
	BKNI_Memcpy(a->d,b->d,sizeof(b->d[0])*b->top);
#endif

	/*	memset(&(a->d[b->top]),0,sizeof(a->d[0])*(a->max-b->top));*/
	a->top=b->top;
	if ((a->top == 0) && (a->d != NULL))
		a->d[0]=0;
	a->neg=b->neg;
	return(a);
}

int BN_set_bit(BIGNUM *a, int n)
{
	int i,j,k;

	i=n/BN_BITS2;
	j=n%BN_BITS2;
	if (a->top <= i)
	{
		if (bn_wexpand(a,i+1) == NULL) return(0);
		for(k=a->top; k<i+1; k++)
			a->d[k]=0;
		a->top=i+1;
	}

	a->d[i]|=(((BN_ULONG)1)<<j);
	return(1);
}


int BN_is_bit_set(const BIGNUM *a, int n)
{
	int i,j;

	if (n < 0) return(0);
	i=n/BN_BITS2;
	j=n%BN_BITS2;
	if (a->top <= i) return(0);
	return((a->d[i]&(((BN_ULONG)1)<<j))?1:0);
}


void BN_free(BIGNUM *a)
{
	if (a == NULL) return;
	if ((a->d != NULL) && !(BN_get_flags(a,BN_FLG_STATIC_DATA)))
		free(a->d);
	a->flags|=BN_FLG_FREE; /* REMOVE? */
	if (a->flags & BN_FLG_MALLOCED)
		free(a);
}


int BN_mask_bits(BIGNUM *a, int n)
{
	int b,w;

	w=n/BN_BITS2;
	b=n%BN_BITS2;
	if (w >= a->top) return(0);
	if (b == 0)
		a->top=w;
	else
	{
		a->top=w+1;
		a->d[w]&= ~(BN_MASK2<<b);
	}
	bn_fix_top(a);
	return(1);
}


const BIGNUM *BN_value_one(void)
{
	static BN_ULONG data_one=1L;
	static BIGNUM const_one={&data_one,1,1,0};

	return(&const_one);
}


int BN_cmp(const BIGNUM *a, const BIGNUM *b)
{
	int i;
	int gt,lt;
	BN_ULONG t1,t2;

	if ((a == NULL) || (b == NULL))
	{
		if (a != NULL)
			return(-1);
		else if (b != NULL)
			return(1);
		else
			return(0);
	}

	bn_check_top(a);
	bn_check_top(b);

	if (a->neg != b->neg)
	{
		if (a->neg)
			return(-1);
		else	return(1);
	}
	if (a->neg == 0)
	{ gt=1; lt= -1; }
	else	{ gt= -1; lt=1; }

	if (a->top > b->top) return(gt);
	if (a->top < b->top) return(lt);
	for (i=a->top-1; i>=0; i--)
	{
		t1=a->d[i];
		t2=b->d[i];
		if (t1 > t2) return(gt);
		if (t1 < t2) return(lt);
	}
	return(0);
}
