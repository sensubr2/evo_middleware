/*
	slim_bignum_expmod_x.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>


/*========
	API
 ========*/
void
TBignum_Exp(TBignum *out_bn, TBignum *in_bn, TBignum *in_p)
{
    TBignum *b_2_n, *tmp;
	slim_word pow_len, pow_bit, i;
	slim_word *pow_ptr;

	TBignum_SetQ(out_bn, 1);
    if (TBignum_IsZero(in_p))
		return;
	b_2_n = TBignum_Malloc(SLIM_BIGNUM_MAX_WORDLEN);
	if (b_2_n == slim_nil) {
		return;
	}
	tmp = TBignum_Malloc(SLIM_BIGNUM_MAX_WORDLEN);
	if (tmp == slim_nil) {
		TBignum_Free(b_2_n);
		return;
	}
	
    TBignum_Cpy(b_2_n, in_bn);
	pow_len = TBignum_Len(in_p);
	pow_ptr = TBignum_Ptr(in_p);

	/* b ^ pow = (0, 1)b^1 * (0, 1)b^2 * (0, 1)b^4 * (0, 1)b^8 * .... (0, 1)b^(2^n)*/
	while (pow_len--) {
		/* if mod 2 == 0, skip this level */
		pow_bit = *(pow_ptr++);
		for (i = 0; i < 32; i++) {
			if (SLIM_POSITIVE_MOD(pow_bit, 2)) {
				/* out_bn *= b^(2^n) */
				TBignum_Cpy(tmp, out_bn);
				TBignum_MulKO(out_bn, tmp, b_2_n);
			}
			/* check this is the last loop or not */
			pow_bit >>= 1;
			if (pow_bit) {
				/* if (pow_bit =! 0) or (pow_len != 0), there is power bit remaining, prepare for next loop */
				/* pow_bit = pow_bit / 2, b_2n = b_2n ^ 2*/
				TBignum_Cpy(tmp, b_2_n);
				TBignum_Square(b_2_n, tmp);
			} else {
				break;
			}
		}
	}

    TBignum_Free(b_2_n);
    TBignum_Free(tmp);
}
