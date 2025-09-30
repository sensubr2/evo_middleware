/*
	slim_bignum_expmod.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>


/*========
	API
 ========*/
/*
	ASSERTION

	TBignum_MaxLen(out_r) >= TBignum_GetLongerLen(in_b, in_mod) +TBignum_Len(in_mod) +2
	TBignum_MaxLen(b_2_n) >= 2*TBignum_GetLongerLen(in_b, in_mod) +2
	TBignum_MaxLen(&tmp) >= 2*TBignum_GetLongerLen(in_b, in_mod) +1
*/
slim_int
TBignum_ExpMod(TBignum *out_r, TBignum *in_b, TBignum *in_p, TBignum *in_mod)
{
	TBignum *b_2_n = slim_nil;
	TBignum *tmp = slim_nil;

	slim_word pow_len, pow_bit, i;
	slim_word *pow_ptr;

	slim_int result = SLIM_BIGNUM_E_NOMEM;

#ifdef SLIM_CONFIG_BIGNUM_USE_MODTABLE
	slim_int (*mod_func)(TBignum *, TBignum *, TBignum *);
#endif /* SLIM_CONFIG_BIGNUM_USE_MODTABLE */

	TBignum_SetQ(out_r, 1);
	if (TBignum_IsZero(in_p))
		return SLIM_BIGNUM_E_GENERIC;

#ifdef SLIM_CONFIG_BIGNUM_USE_DSP
	result = TBignum_DSPExpMod(out_r, in_b, in_p, in_mod);
	if (result != SLIM_BIGNUM_E_DSP_BUSY)
		return result;
#endif /* SLIM_CONFIG_BIGNUM_USE_DSP */

	/* allocate memory needed to calculate */
	b_2_n = TBignum_Malloc(2*TBignum_GetLongerLen(in_b, in_mod)+2);
	if (b_2_n == slim_nil)	goto end;
	tmp   = TBignum_Malloc(2*TBignum_GetLongerLen(in_b, in_mod)+1);
	if (tmp == slim_nil)	goto end;

	SLIM_ASSERT(TBignum_MaxLen(b_2_n) >= TBignum_Len(in_b));
	TBignum_Cpy(b_2_n, in_b);
	pow_len = TBignum_Len(in_p);
	pow_ptr = TBignum_Ptr(in_p);

#ifdef SLIM_CONFIG_BIGNUM_USE_MODTABLE
	if (in_mod->fTable)	mod_func = TBignum_ModByTable;
	else				mod_func = TBignum_Mod;
#endif /* SLIM_CONFIG_BIGNUM_USE_MODTABLE */

	/* b ^ pow = (0, 1)b^1 * (0, 1)b^2 * (0, 1)b^4 * (0, 1)b^8 * .... (0, 1)b^(2^n)*/
	while (pow_len--) {
		/* if mod 2 == 0, skip this level */
		pow_bit = *(pow_ptr++);
		for (i = 0; i < 32; i++) {
			if (SLIM_POSITIVE_MOD(pow_bit, 2)) {
				/* out_r *= b^(2^n) MOD modulo*/
				SLIM_ASSERT(TBignum_MaxLen(tmp) >= (TBignum_Len(out_r) + TBignum_Len(b_2_n)));
				result = TBignum_MulKO(tmp, out_r, b_2_n);
				if (result != SLIM_BIGNUM_E_OK)	goto end;
#ifdef SLIM_CONFIG_BIGNUM_USE_MODTABLE
				SLIM_ASSERT((in_mod->fTable == 0)? (TBignum_MaxLen(out_r) >= TBignum_Len(tmp) +1): slim_true);
				result = (*mod_func)(out_r, tmp, in_mod);
#else /* !defined(SLIM_CONFIG_BIGNUM_USE_MODTABLE) */
				SLIM_ASSERT(TBignum_MaxLen(out_r) >= TBignum_Len(tmp) +1);
				result = TBignum_Mod(out_r, tmp, in_mod);
#endif /* SLIM_CONFIG_BIGNUM_USE_MODTABLE */
				if (result != SLIM_BIGNUM_E_OK)	goto end;
			}
			/* check this is the last loop or not */
			pow_bit >>= 1;
			if (pow_bit || pow_len) {
				/* if (pow_bit =! 0) or (pow_len != 0), there is power bit remaining, prepare for next loop */
				/* pow_bit = pow_bit / 2, b_2n = b_2n ^ 2 MOD modulo */
				SLIM_ASSERT(TBignum_MaxLen(tmp) >= (2*TBignum_Len(b_2_n)));
				TBignum_Square(tmp, b_2_n);
#ifdef SLIM_CONFIG_BIGNUM_USE_MODTABLE
				SLIM_ASSERT((in_mod->fTable == 0)? (TBignum_MaxLen(b_2_n) >= TBignum_Len(tmp) +1): slim_true);
				result = (*mod_func)(b_2_n, tmp, in_mod);
#else /* !defined(SLIM_CONFIG_BIGNUM_USE_MODTABLE) */
				SLIM_ASSERT(TBignum_MaxLen(b_2_n) >= TBignum_Len(tmp) +1);
				result = TBignum_Mod(b_2_n, tmp, in_mod);
#endif /* SLIM_CONFIG_BIGNUM_USE_MODTABLE */
				if (result != SLIM_BIGNUM_E_OK)	goto end;
			} else {
				break;
			}
		}
	}

end:
	if (b_2_n)		TBignum_Free(b_2_n);
	if (tmp)		TBignum_Free(tmp);

	return result;
}
