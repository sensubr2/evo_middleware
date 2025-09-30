/*
	slim_bignum_divmod.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>


/*========
	API
 ========*/
/*
	TBignum_Mod is frequently used, so out_q == slim_nil is allowed
	(out_q != out_r) && (out_q != in_bn) && (out_q != in_mod) &&
	(out_r != in_bn) && (out_r != in_mod)

	Required "TBignum_MaxLen(out_q) >= TBignum_Len(in_bn) - TBignum_Len(in_mod)"
	Required "TBignum_MaxLen(out_r) >= TBignum_Len(in_bn) +1"
*/
slim_int
TBignum_DivMod(TBignum *out_q, TBignum *out_r, TBignum *in_bn, TBignum *in_mod)
{
    slim_word divisor_head32, remainder_hi32, remainder_lo32, probable_quotient32;
    slim_int set_index, offset;
    slim_word quo_len, *divisor_len_ptr, *remainder_len_ptr;
	slim_word *remainder_ptr, *get_ptr;

	TBignum *product = slim_nil;
	TBignum *shifted_divisor = slim_nil;

	SLIM_ASSERT(out_q != out_r);
	SLIM_ASSERT(out_q != in_bn);
	SLIM_ASSERT(out_q != in_mod);
	SLIM_ASSERT(out_r != in_bn);
	SLIM_ASSERT(out_r != in_mod);
	SLIM_ASSERT(out_r != slim_nil);
	SLIM_ASSERT(!out_q || 
				(TBignum_Len(in_bn) < TBignum_Len(in_mod) && TBignum_MaxLen(out_q) >= TBignum_Len(in_bn)) ||
				(TBignum_MaxLen(out_q) >= (TBignum_Len(in_bn) - TBignum_Len(in_mod))));
	SLIM_ASSERT(TBignum_MaxLen(out_r) >= TBignum_Len(in_bn) +1);
	SLIM_ASSERT(TBignum_IsPositive(in_bn));
	SLIM_ASSERT(TBignum_IsPositive(in_mod));

	TBignum_Sign(out_r) = slim_true;
	if (out_q)
		TBignum_Sign(out_q) = slim_true;
	
    /* if divisor is less than one word, faster routine is called */
    if (TBignum_Len(in_mod) == 1) {
		slim_int  result;
		slim_word word_mod, word_r;

		word_mod = TBignum_GetLSWord(in_mod);
		if (out_q)
			result = TBignum_DivModQ(out_q, &word_r, in_bn, word_mod);
		else
			result = TBignum_ModQ(&word_r, in_bn, word_mod);
		TBignum_SetQ(out_r, word_r);
		return result;
    }

	/* divisor is bigger than dividend */
	if (TBignum_Cmp(in_bn, in_mod) < 0) {
		if (out_q)	TBignum_SetQ(out_q, 0);
		TBignum_Cpy(out_r, in_bn);
		return SLIM_BIGNUM_E_OK;
	}

    /* You will see bugs if you eliminate this zero-filling */
	if (out_q)
		TBignum_FillZero(out_q);

    /* offset decreases the possibility of failures of quotient prediction */
	/* shift and copy in_bn to out_r */
    divisor_head32 = TBignum_GetWord(in_mod, TBignum_Len(in_mod) - 1);
	offset = 0;
	SLIM_ASSERT(divisor_head32 != 0);
	while ((divisor_head32 & 0x80000000L) == 0) {
		divisor_head32 <<= 1;
		offset++;
	}
    TBignum_LShift2(out_r, in_bn, offset);
    TBignum_LShift(in_mod, offset);

    divisor_len_ptr   = &TBignum_Len(in_mod);
    divisor_head32    = TBignum_GetWord(in_mod, *divisor_len_ptr - 1);

    remainder_len_ptr = &TBignum_Len(out_r);
    remainder_ptr	  = TBignum_Ptr(out_r);
    remainder_lo32	  = TBignum_GetWord(out_r, *remainder_len_ptr - 1);
    remainder_hi32	  = 0;

    /* main loop */
    quo_len = *remainder_len_ptr - *divisor_len_ptr + 1;
	set_index = quo_len - 1;
	get_ptr = remainder_ptr + *remainder_len_ptr - 1;
	
    if ((product = TBignum_Malloc(*divisor_len_ptr + set_index + 1)) == slim_nil)
		return SLIM_BIGNUM_E_NOMEM;

    if ((shifted_divisor = TBignum_Malloc(*divisor_len_ptr + set_index)) == slim_nil) {
		TBignum_Free(product);
		return SLIM_BIGNUM_E_NOMEM;
	}

	TBignum_LShiftWord2(shifted_divisor, in_mod, set_index);

    while (set_index >= 0) {

		if (remainder_hi32 >= divisor_head32) {
			/* special case, because divisor >= divisor_head32 */
			probable_quotient32 = 0xffffffff;
		} else {
			
#ifdef SLIM_CONFIG_BIGNUM_USE_WORD64
			slim_word64 dividend64;
			dividend64 = (((slim_word64)remainder_hi32) << 32) + (slim_word64)remainder_lo32;
			probable_quotient32 = (slim_word)(dividend64 / divisor_head32);
#else
			slim_word dummy;
			/* quotient_hi is always 0, in this alogrithm (because remainder_hi32 < divisor_head32) */
			slim_bignum_divmod64_no_quotient_hi(&probable_quotient32, &dummy, 
												remainder_hi32, remainder_lo32, divisor_head32);
#endif /* SLIM_CONFIG_BIGNUM_USE_WORD64 */
			
		}

		if (probable_quotient32) {
			/* make product using estimated quotient */
			TBignum_MulQ(product, in_mod, probable_quotient32);
			TBignum_LShiftWord(product, set_index);
			/* correction */
			while (TBignum_Cmp(out_r, product) < 0) {
				/* subtract shifted divisor */
				probable_quotient32--;
				/* we cant use TBignumUF_Sub(product_ptr, &product_len, TbnInUF(&shifted_divisor))
				   because of macro argument of macro */
				TBignum_Sub(product, shifted_divisor);
			}
			/* set new remainder */
			TBignum_Sub(out_r, product);
		}
		/* set quotient */
		if (out_q)
			TBignum_SetWord(out_q, set_index, probable_quotient32);

		/* if this time is not last loop, prepare for next loop */
		if (set_index != 0) {
		
			/* get_ptr is always >= remainder_ptr + 1, because get_ptr - remainder_ptr >= set_index > 0*/
			remainder_hi32 = *(get_ptr--);
			remainder_lo32  = *get_ptr;
			TBignum_RShiftWord(shifted_divisor, 1);
		}
		set_index--;
    }
    /* undo divisor and remainder's offsets, normalize quotient */
    TBignum_RShift(out_r, offset);
    TBignum_RShift(in_mod, offset);
	if (out_q)
		TBignum_Normalize(out_q, quo_len);

    TBignum_Free(product);
    TBignum_Free(shifted_divisor);
	return SLIM_BIGNUM_E_OK;
}


/* (out_q != in_bn) && (out_q != in_mod) */
slim_int
TBignum_Div(TBignum *out_q, TBignum *in_bn, TBignum *in_mod)
{
	slim_int result;
	TBignum *dummy;

	SLIM_ASSERT(out_q != in_bn);
	SLIM_ASSERT(out_q != in_mod);

	dummy = TBignum_Malloc(TBignum_Len(in_bn)+1);
	if (dummy == slim_nil)
		return SLIM_BIGNUM_E_NOMEM;
	result = TBignum_DivMod(out_q, dummy, in_bn, in_mod);
	TBignum_Free(dummy);
	return result;
}


/* (out_r != in_bn) && (out_r != in_mod) */
slim_int
TBignum_Mod(TBignum *out_r, TBignum *in_bn, TBignum *in_mod)
{
	SLIM_ASSERT(out_r != in_bn);
	SLIM_ASSERT(out_r != in_mod);
	return TBignum_DivMod(slim_nil, out_r, in_bn, in_mod);
}


#ifdef SLIM_CONFIG_BIGNUM_USE_MODTABLE
slim_int
TBignum_ModByTable(TBignum *out_r, TBignum *in_bn, TBignum *in_mod)
{
	slim_int i, result;
	TBignum *mul, *sum;
	slim_word *set_ptr, *get_ptr;
	slim_word len;
	TBignum *mod_table;

	len = TBignum_Len(in_mod);
	mod_table = in_mod->fTable;

	SLIM_ASSERT(!TBignum_IsZero(in_mod));

	if (TBignum_IsZero(in_mod))
		return SLIM_BIGNUM_E_DIV_BY_ZERO;
	if (TBignum_IsOne(in_mod) || TBignum_Cmp(in_bn, in_mod) == 0) {
		TBignum_SetQ(out_r, 0);
		return SLIM_BIGNUM_E_OK;
	}
	switch (TBignum_Cmp(in_bn, in_mod)) {
	case -1:
		TBignum_Cpy(out_r, in_bn);
		return SLIM_BIGNUM_E_OK;
	case  0:
		TBignum_SetQ(out_r, 0);
		return SLIM_BIGNUM_E_OK;
	}

	mul = TBignum_Malloc(len + 1);
	if (!mul)	return SLIM_BIGNUM_E_NOMEM;
	sum = TBignum_Malloc(len + 3);
	if (!sum)	{TBignum_Free(mul);	return SLIM_BIGNUM_E_NOMEM;}

	set_ptr = TBignum_Ptr(sum);
	get_ptr = TBignum_Ptr(in_bn);
	for (i = 0; i < len; ++i)
		*set_ptr++ = *get_ptr++;
	TBignum_Len(sum) = len;

	for ( ; i < TBignum_Len(in_bn); ++i) {
		TBignum_MulQ(mul, &mod_table[i-len], *get_ptr++);
		TBignum_Add(sum, mul);
	}

	result = TBignum_Mod(out_r, sum, in_mod);

	TBignum_Free(mul);
	TBignum_Free(sum);

	return result;
}
#endif /* SLIM_CONFIG_BIGNUM_USE_MODTABLE */


/*
	(in_bn == out_q) is allowed.
	If in_mod == 0, return SLIM_BIGNUM_E_OK.
*/
slim_int
TBignum_DivModQ(TBignum *out_q, slim_word *out_r, TBignum *in_bn, slim_word in_mod)
{
    slim_int len;
    slim_word *get_ptr, *quo_ptr;

	SLIM_ASSERT(TBignum_IsPositive(in_bn));

	*out_r = 0;
    if (in_mod == 0) {
		SLIM_ASSERT(slim_false);
		SLIM_DP(("TBignum_DivModQ: division by ZERO"));
		TBignum_SetQ(out_q, 0);
		return SLIM_BIGNUM_E_DIV_BY_ZERO;
	}
	if (in_mod == 1) {
		if (out_q != in_bn)
			TBignum_Cpy(out_q, in_bn);
		return SLIM_BIGNUM_E_OK;
	}
	len = TBignum_Len(in_bn) - 1;
    get_ptr = TBignum_Ptr(in_bn) + len;
    quo_ptr = TBignum_Ptr(out_q) + len;

    while (len-- >= 0) {
		SLIM_ASSERT(*out_r < in_mod);
		
#ifdef SLIM_CONFIG_BIGNUM_USE_WORD64
		{
			slim_word64 dividend64;
			dividend64 = (((slim_word64)*out_r) << 32) + (slim_word64)(*(get_ptr--));
			*(quo_ptr--) = (slim_word)(dividend64 / in_mod);
			*out_r = (slim_word)SLIM_POSITIVE_MOD(dividend64, in_mod);
		}
#else
		/* quotient_hi is always 0, in this alogrithm (because *out_r < in_mod) */
		slim_bignum_divmod64_no_quotient_hi(quo_ptr--, out_r, *out_r, *(get_ptr--), in_mod);
#endif /* SLIM_CONFIG_BIGNUM_USE_WORD64 */
		
    }
    TBignum_Normalize(out_q, TBignum_Len(in_bn));
	return SLIM_BIGNUM_E_OK;
}


slim_int
TBignum_ModQ(slim_word *out_r, TBignum *in_bn, slim_word in_mod)
{
	slim_int dividend_length;
	slim_word *get_ptr;
	slim_word remainder;

	SLIM_ASSERT(TBignum_IsPositive(in_bn));

	if (in_mod == 0) {
		SLIM_ASSERT(slim_false);
		SLIM_DP(("TBignum_ModQ: division by ZERO"));
		return SLIM_BIGNUM_E_DIV_BY_ZERO;
	}
	if (in_mod == 1) {
		*out_r = 0;
		return SLIM_BIGNUM_E_OK;
	}

	dividend_length = TBignum_Len(in_bn);
	get_ptr = TBignum_Ptr(in_bn) + dividend_length-1;

	remainder = 0;
	while (dividend_length--) {
		SLIM_ASSERT(remainder < in_mod);
			
#ifdef SLIM_CONFIG_BIGNUM_USE_WORD64
		{
			slim_word64 dividend64;
			dividend64 = (((slim_word64)remainder) << 32) + (slim_word64)(*(get_ptr--));
			remainder = SLIM_POSITIVE_MOD(dividend64, in_mod);
		}
#else
		remainder = slim_bignum_mod64(remainder, *(get_ptr--), in_mod);
#endif /* SLIM_CONFIG_BIGNUM_USE_WORD64 */
		
	}
	
	*out_r = remainder;
	return SLIM_BIGNUM_E_OK;
}


slim_int
TBignum_MulMod(TBignum *out_r, TBignum *in_bn1, TBignum *in_bn2, TBignum *in_mod)
{
	TBignum *bn;
	slim_int result;

	bn = TBignum_Malloc(TBignum_Len(in_bn1) + TBignum_Len(in_bn2) + 3);
	if (bn == slim_nil)	return SLIM_BIGNUM_E_NOMEM;

	if (in_bn1 == in_bn2)
		TBignum_Square(bn, in_bn1);
	else
		TBignum_MulKO(bn, in_bn1, in_bn2);
	result = TBignum_Mod(out_r, bn, in_mod);
	TBignum_Free(bn);
	return result;
}


void
TBignum_ModP2(TBignum *inout_bn, slim_word in_p2)
{
	slim_word ofs, sft, mask;

	if (in_p2 == 0)
		return;

	ofs = in_p2 / SLIM_BIGNUM_BITS_PER_WORD;
	sft = in_p2 % SLIM_BIGNUM_BITS_PER_WORD;

	if (TBignum_Len(inout_bn) <= ofs)
		return;

	mask = (slim_word)((1 << sft) - 1);

	inout_bn->fLen = ofs + (sft != 0);
	inout_bn->fPtr[ofs] &= mask;
}
