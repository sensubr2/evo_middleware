/***************************************************************************
 *  Copyright (c) 2004-2009, Broadcom Corporation
 *  All Rights Reserved
 *  Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 *  $brcm_Workfile: mem_clr.c $
 *  $brcm_Revision: 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/1 $
 *  $brcm_Date: 6/12/09 3:58p $
 *
 *  Module Description: Digital Signature Algorithm - FIPS-186
 *  Originally Provided By Jiang FU
 *
 *  Revision History:
 *
 *  $brcm_Log: /HDI/Hdi_4/bn/mem_clr.c $
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/1   6/12/09 3:58p cnovak
 * CSP236445: Remove references to balcore
 * 
 * cnovak_97454_NDS_HDI4/1   9/18/07 12:06a cnovak
 * CSP114793:
 * 
 * 2   4/15/05 4:25p anikzad
 * Took care of warning for BKNI_Memchr()
 * 
 * 1   4/15/05 8:53a anikzad
 * DSA Algorithm to support HDCP/HDMI Signature verification
 * 
 ***************************************************************************/



#include <stdio.h>
#include <string.h>

/* openssl-0.9.7d mem_clr.c */

unsigned char cleanse_ctr = 0;

void OPENSSL_cleanse(void *ptr, size_t len)
{
	unsigned char *p = ptr;
	size_t loop = len;
	while(loop--)
	{
		*(p++) = cleanse_ctr;
		cleanse_ctr += (17 + (unsigned char)((int)p & 0xF));
	}
	if(BKNI_Memchr(ptr, cleanse_ctr, len))
		cleanse_ctr += 63;
}
