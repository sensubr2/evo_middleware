/***************************************************************************
 *  Copyright (c) 2004-2007, Broadcom Corporation
 *  All Rights Reserved
 *  Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 *  $brcm_Workfile: bn_ctx.cpp $
 *  $brcm_Revision: cnovak_97454_NDS_HDI4/1 $
 *  $brcm_Date: 9/18/07 12:02a $
 *
 *  Module Description: Digital Signature Algorithm - FIPS-186
 *  Originally Provided By Jiang FU
 *
 *  Revision History:
 *
 *  $brcm_Log: /HDI/Hdi_4/bn/bn_ctx.cpp $
 * 
 * cnovak_97454_NDS_HDI4/1   9/18/07 12:02a cnovak
 * CSP114793:
 *
 * 1   4/15/05 8:52a anikzad
 * DSA Algorithm to support HDCP/HDMI Signature verification
 *
 ***************************************************************************/


#include "bn_lcl.h"
#include "balcore_base.h"	/* Macros to get the various handles */

#include <stdlib.h>

/* openssl-0.9.7d bn_ctx.c */
static void BN_CTX_init(BN_CTX *ctx)
{
	BKNI_Memset(ctx, 0, sizeof *ctx);
}

BN_CTX *BN_CTX_new(void)
{
	BN_CTX *ret;

	ret=(BN_CTX *)BKNI_Malloc(sizeof(BN_CTX));
	if (ret == NULL)
	{
		BKNI_Printf("BN_F_BN_CTX_NEW,ERR_R_MALLOC_FAILURE\n");
		return(NULL);
	}

	BN_CTX_init(ret);
	ret->flags=BN_FLG_MALLOCED;
	return(ret);
}


void BN_CTX_free(BN_CTX *ctx)
{
	int i;

	if (ctx == NULL) return;
	BDBG_ASSERT(ctx->depth == 0);

	for (i=0; i < BN_CTX_NUM; i++)
		BN_clear_free(&(ctx->bn[i]));
	if (ctx->flags & BN_FLG_MALLOCED)
		free(ctx);
}


void BN_CTX_start(BN_CTX *ctx)
{
	if (ctx->depth < BN_CTX_NUM_POS)
		ctx->pos[ctx->depth] = ctx->tos;
	ctx->depth++;
}

BIGNUM *BN_CTX_get(BN_CTX *ctx)
{
	/* Note: If BN_CTX_get is ever changed to allocate BIGNUMs dynamically,
	* make sure that if BN_CTX_get fails once it will return NULL again
	* until BN_CTX_end is called.  (This is so that callers have to check
	* only the last return value.)
	*/
	if (ctx->depth > BN_CTX_NUM_POS || ctx->tos >= BN_CTX_NUM)
	{
		if (!ctx->too_many)
		{
			BKNI_Printf("BN_F_BN_CTX_GET,BN_R_TOO_MANY_TEMPORARY_VARIABLES\n");
			/* disable error code until BN_CTX_end is called: */
			ctx->too_many = 1;
		}
		return NULL;
	}
	return (&(ctx->bn[ctx->tos++]));
}

void BN_CTX_end(BN_CTX *ctx)
{
	if (ctx == NULL) return;
	BDBG_ASSERT(ctx->depth > 0);
	if (ctx->depth == 0)
		/* should never happen, but we can tolerate it if not in
		* debug mode (could be a 'goto err' in the calling function
		* before BN_CTX_start was reached) */
		BN_CTX_start(ctx);

	ctx->too_many = 0;
	ctx->depth--;
	if (ctx->depth < BN_CTX_NUM_POS)
		ctx->tos = ctx->pos[ctx->depth];
}
