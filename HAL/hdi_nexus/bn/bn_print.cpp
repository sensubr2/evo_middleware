/***************************************************************************
 *  Copyright (c) 2004-2008, Broadcom Corporation
 *  All Rights Reserved
 *  Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 *  $brcm_Workfile: bn_print.cpp $
 *  $brcm_Revision: 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/1 $
 *  $brcm_Date: 7/14/08 3:06p $
 *
 *  Module Description: Digital Signature Algorithm - FIPS-186
 *  Originally Provided By Jiang FU
 *
 *  Revision History:
 *
 *  $brcm_Log: /HDI/Hdi_4/bn/bn_print.cpp $
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/1   7/14/08 3:06p cnovak
 * CSP174702: Checkpoint. Porting to 7325.
 * 
 * cnovak_97454_NDS_HDI4/1   9/18/07 12:04a cnovak
 * CSP114793:
 *
 * 2   9/23/05 11:13a anikzad
 * Removed all BKNI_Printf calls and replace w/ BDBG_MSG.
 *
 * 1   4/15/05 8:52a anikzad
 * DSA Algorithm to support HDCP/HDMI Signature verification
 *
 ***************************************************************************/



#include <ctype.h>

#include "bstd.h"
#include "bkni.h"
#include "ucos.h"

#include "bn_lcl.h"
#include "balcore_base.h"	/* Macros to get the various handles */

BDBG_MODULE(balsrm);

/* openssl-0.9.7d bn_print.c */

static const char *Hex="0123456789ABCDEF";

/* Must 'OPENSSL_free' the returned data */
char *BN_bn2hex(const BIGNUM *a)
{
	int i,j,v,z=0;
	char *buf;
	char *p;

	buf=(char *)BKNI_Malloc(a->top*BN_BYTES*2+2);
	if (buf == NULL)
	{
		BDBG_MSG(("BN_F_BN_BN2HEX,ERR_R_MALLOC_FAILURE"));
		goto err;
	}
	p=buf;
	if (a->neg) *(p++)='-';
	if (a->top == 0) *(p++)='0';
	for (i=a->top-1; i >=0; i--)
	{
		for (j=BN_BITS2-8; j >= 0; j-=8)
		{
			/* strip leading zeros */
			v=((int)(a->d[i]>>(long)j))&0xff;
			if (z || (v != 0))
			{
				*(p++)=Hex[v>>4];
				*(p++)=Hex[v&0x0f];
				z=1;
			}
		}
	}
	*p='\0';
err:
	return(buf);
}

int BN_hex2bn(BIGNUM **bn, const char *a)
{
	BIGNUM *ret=NULL;
	BN_ULONG l=0;
	int neg=0,h,m,i,j,k,c;
	int num;

	if ((a == NULL) || (*a == '\0')) return(0);

	if (*a == '-') { neg=1; a++; }

	for (i=0; isxdigit((unsigned char) a[i]); i++)
		;

	num=i+neg;
	if (bn == NULL) return(num);

	/* a is the start of the hex digits, and it is 'i' long */
	if (*bn == NULL)
	{
		if ((ret=BN_new()) == NULL) return(0);
	}
	else
	{
		ret= *bn;
		BN_zero(ret);
	}

	/* i is the number of hex digests; */
	if (bn_expand(ret,i*4) == NULL) goto err;

	j=i; /* least significant 'hex' */
	m=0;
	h=0;
	while (j > 0)
	{
		m=((BN_BYTES*2) <= j)?(BN_BYTES*2):j;
		l=0;
		for (;;)
		{
			c=a[j-m];
			if ((c >= '0') && (c <= '9')) k=c-'0';
			else if ((c >= 'a') && (c <= 'f')) k=c-'a'+10;
			else if ((c >= 'A') && (c <= 'F')) k=c-'A'+10;
			else k=0; /* paranoia */
			l=(l<<4)|k;

			if (--m <= 0)
			{
				ret->d[h++]=l;
				break;
			}
		}
		j-=(BN_BYTES*2);
	}
	ret->top=h;
	bn_fix_top(ret);
	ret->neg=neg;

	*bn=ret;
	return(num);
err:
	if (*bn == NULL) BN_free(ret);
	return(0);
}

//-jfu modified from BN_print(BIO *bp, const BIGNUM *a)
int BN_print(const BIGNUM *a)
{
	int i,j,v,z=0;
	int ret=0;

	if ((a->neg))
	{
		BDBG_MSG(("-"));
	}
	if (a->top == 0)
	{
		BDBG_MSG(("0"));
		goto end;
	}

	for (i=a->top-1; i >=0; i--)
	{
		for (j=BN_BITS2-4; j >= 0; j-=4)
		{
			/* strip leading zeros */
			v=((int)(a->d[i]>>(long)j))&0x0f;
			if (z || (v != 0))
			{
				BDBG_MSG(("%c",Hex[v]));
				z=1;
			}
		}
	}
	ret=1;
end:
	return(ret);
}
