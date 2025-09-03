/***************************************************************************
 *  Copyright (c) 2004-2007, Broadcom Corporation
 *  All Rights Reserved
 *  Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 *  $brcm_Workfile: bn_exp.cpp $
 *  $brcm_Revision: cnovak_97454_NDS_HDI4/1 $
 *  $brcm_Date: 9/18/07 12:03a $
 *
 *  Module Description: Digital Signature Algorithm - FIPS-186
 *  Originally Provided By Jiang FU
 *
 *  Revision History:
 *
 *  $brcm_Log: /HDI/Hdi_4/bn/bn_exp.cpp $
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

#define TABLE_SIZE	32

int BN_mod_exp_mont(BIGNUM *rr, const BIGNUM *a, const BIGNUM *p,
					const BIGNUM *m, BN_CTX *ctx, BN_MONT_CTX *in_mont)
{
	int i,j,bits,ret=0,wstart,wend,window,wvalue;
	int start=1,ts=0;
	BIGNUM *d,*r;
	const BIGNUM *aa;
	BIGNUM val[TABLE_SIZE];
	BN_MONT_CTX *mont=NULL;

	bn_check_top(a);
	bn_check_top(p);
	bn_check_top(m);

	if (!(m->d[0] & 1))
	{
		BKNI_Printf("BN_F_BN_MOD_EXP_MONT,BN_R_CALLED_WITH_EVEN_MODULUS\n");
		return(0);
	}
	bits=BN_num_bits(p);
	if (bits == 0)
	{
		ret = BN_one(rr);
		return ret;
	}

	BN_CTX_start(ctx);
	d = BN_CTX_get(ctx);
	r = BN_CTX_get(ctx);
	if (d == NULL || r == NULL) goto err;

	/* If this is not done, things will break in the montgomery
	* part */

	if (in_mont != NULL)
		mont=in_mont;
	else
	{
		if ((mont=BN_MONT_CTX_new()) == NULL) goto err;
		if (!BN_MONT_CTX_set(mont,m,ctx)) goto err;
	}

	BN_init(&val[0]);
	ts=1;
	if (a->neg || BN_ucmp(a,m) >= 0)
	{
		if (!BN_nnmod(&(val[0]),a,m,ctx))
			goto err;
		aa= &(val[0]);
	}
	else
		aa=a;
	if (BN_is_zero(aa))
	{
		ret = BN_zero(rr);
		goto err;
	}
	if (!BN_to_montgomery(&(val[0]),aa,mont,ctx)) goto err; /* 1 */

	window = BN_window_bits_for_exponent_size(bits);
	if (window > 1)
	{
		if (!BN_mod_mul_montgomery(d,&(val[0]),&(val[0]),mont,ctx)) goto err; /* 2 */
		j=1<<(window-1);
		for (i=1; i<j; i++)
		{
			BN_init(&(val[i]));
			if (!BN_mod_mul_montgomery(&(val[i]),&(val[i-1]),d,mont,ctx))
				goto err;
		}
		ts=i;
	}

	start=1;	/* This is used to avoid multiplication etc
				* when there is only the value '1' in the
				* buffer. */
	wvalue=0;	/* The 'value' of the window */
	wstart=bits-1;	/* The top bit of the window */
	wend=0;		/* The bottom bit of the window */

	if (!BN_to_montgomery(r,BN_value_one(),mont,ctx)) goto err;
	for (;;)
	{
		if (BN_is_bit_set(p,wstart) == 0)
		{
			if (!start)
			{
				if (!BN_mod_mul_montgomery(r,r,r,mont,ctx))
					goto err;
			}
			if (wstart == 0) break;
			wstart--;
			continue;
		}
		/* We now have wstart on a 'set' bit, we now need to work out
		* how bit a window to do.  To do this we need to scan
		* forward until the last set bit before the end of the
		* window */
		j=wstart;
		wvalue=1;
		wend=0;
		for (i=1; i<window; i++)
		{
			if (wstart-i < 0) break;
			if (BN_is_bit_set(p,wstart-i))
			{
				wvalue<<=(i-wend);
				wvalue|=1;
				wend=i;
			}
		}

		/* wend is the size of the current window */
		j=wend+1;
		/* add the 'bytes above' */
		if (!start)
			for (i=0; i<j; i++)
			{
				if (!BN_mod_mul_montgomery(r,r,r,mont,ctx))
					goto err;
			}

			/* wvalue will be an odd number < 2^window */
			if (!BN_mod_mul_montgomery(r,r,&(val[wvalue>>1]),mont,ctx))
				goto err;

			/* move the 'window' down further */
			wstart-=wend+1;
			wvalue=0;
			start=0;
			if (wstart < 0) break;
	}
	if (!BN_from_montgomery(rr,r,mont,ctx)) goto err;
	ret=1;
err:
	if ((in_mont == NULL) && (mont != NULL)) BN_MONT_CTX_free(mont);
	BN_CTX_end(ctx);
	for (i=0; i<ts; i++)
		BN_clear_free(&(val[i]));
	return(ret);
}


int BN_mod_exp_mont_word(BIGNUM *rr, BN_ULONG a, const BIGNUM *p,
						 const BIGNUM *m, BN_CTX *ctx, BN_MONT_CTX *in_mont)
{
	BN_MONT_CTX *mont = NULL;
	int b, bits, ret=0;
	int r_is_one;
	BN_ULONG w, next_w;
	BIGNUM *d, *r, *t;
	BIGNUM *swap_tmp;
#define BN_MOD_MUL_WORD(r, w, m) \
	(BN_mul_word(r, (w)) && \
	(/* BN_ucmp(r, (m)) < 0 ? 1 :*/  \
	(BN_mod(t, r, m, ctx) && (swap_tmp = r, r = t, t = swap_tmp, 1))))
	/* BN_MOD_MUL_WORD is only used with 'w' large,
	* so the BN_ucmp test is probably more overhead
	* than always using BN_mod (which uses BN_copy if
	* a similar test returns true). */
	/* We can use BN_mod and do not need BN_nnmod because our
	* accumulator is never negative (the result of BN_mod does
	* not depend on the sign of the modulus).
	*/
#define BN_TO_MONTGOMERY_WORD(r, w, mont) \
	(BN_set_word(r, (w)) && BN_to_montgomery(r, r, (mont), ctx))

	bn_check_top(p);
	bn_check_top(m);

	if (m->top == 0 || !(m->d[0] & 1))
	{
		BKNI_Printf("BN_F_BN_MOD_EXP_MONT_WORD,BN_R_CALLED_WITH_EVEN_MODULUS\n");
		return(0);
	}
	if (m->top == 1)
		a %= m->d[0]; /* make sure that 'a' is reduced */

	bits = BN_num_bits(p);
	if (bits == 0)
	{
		ret = BN_one(rr);
		return ret;
	}
	if (a == 0)
	{
		ret = BN_zero(rr);
		return ret;
	}

	BN_CTX_start(ctx);
	d = BN_CTX_get(ctx);
	r = BN_CTX_get(ctx);
	t = BN_CTX_get(ctx);
	if (d == NULL || r == NULL || t == NULL) goto err;

	if (in_mont != NULL)
		mont=in_mont;
	else
	{
		if ((mont = BN_MONT_CTX_new()) == NULL) goto err;
		if (!BN_MONT_CTX_set(mont, m, ctx)) goto err;
	}

	r_is_one = 1; /* except for Montgomery factor */

	/* bits-1 >= 0 */

	/* The result is accumulated in the product r*w. */
	w = a; /* bit 'bits-1' of 'p' is always set */
	for (b = bits-2; b >= 0; b--)
	{
		/* First, square r*w. */
		next_w = w*w;
		if ((next_w/w) != w) /* overflow */
		{
			if (r_is_one)
			{
				if (!BN_TO_MONTGOMERY_WORD(r, w, mont)) goto err;
				r_is_one = 0;
			}
			else
			{
				if (!BN_MOD_MUL_WORD(r, w, m)) goto err;
			}
			next_w = 1;
		}
		w = next_w;
		if (!r_is_one)
		{
			if (!BN_mod_mul_montgomery(r, r, r, mont, ctx)) goto err;
		}

		/* Second, multiply r*w by 'a' if exponent bit is set. */
		if (BN_is_bit_set(p, b))
		{
			next_w = w*a;
			if ((next_w/a) != w) /* overflow */
			{
				if (r_is_one)
				{
					if (!BN_TO_MONTGOMERY_WORD(r, w, mont)) goto err;
					r_is_one = 0;
				}
				else
				{
					if (!BN_MOD_MUL_WORD(r, w, m)) goto err;
				}
				next_w = a;
			}
			w = next_w;
		}
	}

	/* Finally, set r:=r*w. */
	if (w != 1)
	{
		if (r_is_one)
		{
			if (!BN_TO_MONTGOMERY_WORD(r, w, mont)) goto err;
			r_is_one = 0;
		}
		else
		{
			if (!BN_MOD_MUL_WORD(r, w, m)) goto err;
		}
	}

	if (r_is_one) /* can happen only if a == 1*/
	{
		if (!BN_one(rr)) goto err;
	}
	else
	{
		if (!BN_from_montgomery(rr, r, mont, ctx)) goto err;
	}
	ret = 1;
err:
	if ((in_mont == NULL) && (mont != NULL)) BN_MONT_CTX_free(mont);
	BN_CTX_end(ctx);
	return(ret);
}
