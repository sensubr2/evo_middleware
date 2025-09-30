/*
	slim_bignum_64.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>


/*===============================================================
	API

	Bignum program for machines without 64bit mul/div.
	If your machine has 64-bit mul/div, this file is not used.
 ===============================================================*/
#ifndef SLIM_CONFIG_BIGNUM_USE_WORD64

/* return 1 if carry exists */
slim_int
slim_bignum_add64(slim_word *out_result_hi32, slim_word *out_result_lo32, 
				  slim_word in_num1_hi32, slim_word in_num1_lo32, 
				  slim_word in_num2_hi32, slim_word in_num2_lo32)

{
	slim_int carry_hi;
	if (SLIM_BIGNUM64_ADD_2W_CARRY_OUT(*out_result_lo32, in_num1_lo32, in_num2_lo32)) {
		carry_hi = SLIM_BIGNUM64_ADD_2W_CARRY_OUT(*out_result_hi32, in_num1_hi32, in_num2_hi32);
		return (carry_hi + SLIM_BIGNUM64_INC_W_CARRY_OUT(*out_result_hi32));
	} else {
		return SLIM_BIGNUM64_ADD_2W_CARRY_OUT(*out_result_hi32, in_num1_hi32, in_num2_hi32);
	}
}


/* return 1 if borrow exists */
slim_int
slim_bignum_sub64(slim_word *out_result_hi32, slim_word *out_result_lo32, 
				  slim_word in_num1_hi32, slim_word in_num1_lo32, 
				  slim_word in_num2_hi32, slim_word in_num2_lo32)
{
    slim_int borrow_hi;
	if (SLIM_BIGNUM64_SUB_2W_BORROW_OUT(*out_result_lo32, in_num1_lo32, in_num2_lo32)) {
		borrow_hi = SLIM_BIGNUM64_SUB_2W_BORROW_OUT(*out_result_hi32, in_num1_hi32, in_num2_hi32);
		return (borrow_hi + SLIM_BIGNUM64_DEC_W_BORROW_OUT(*out_result_hi32));
	} else {
		return SLIM_BIGNUM64_SUB_2W_BORROW_OUT(*out_result_hi32, in_num1_hi32,  in_num2_hi32);
	}
}


#ifdef SLIM_CONFIG_MORECOMPACT
void
slim_bignum_mul64(slim_word *out_result_hi32, slim_word *out_result_lo32, slim_word in_num1, slim_word in_num2)
{
    slim_word num1_hi16, num1_lo16;
    slim_word num2_hi16, num2_lo16;
    slim_word mid1_32, mid2_32;

	num1_hi16 = in_num1 >> 16;
	num1_lo16 = (in_num1 & 0x0000ffffL);
	num2_hi16 = in_num2 >> 16;
	num2_lo16 = (in_num2 & 0x0000ffffL);

	mid1_32 = num1_hi16 * num2_lo16;
	*out_result_hi32 =
		(SLIM_BIGNUM64_ADD_2W_CARRY_OUT(mid2_32, mid1_32, (num1_lo16 * num2_hi16)) << 16) +
		(mid2_32>>16) + (num1_hi16 * num2_hi16) +
		SLIM_BIGNUM64_ADD_2W_CARRY_OUT(*out_result_lo32, (mid2_32 << 16), (num1_lo16 * num2_lo16));
}


void
slim_bignum_square64(slim_word *out_result_hi32, slim_word *out_result_lo32, slim_word in_num)
{
    slim_word num_hi16, num_lo16;
    slim_word mid_32;

	num_hi16 = in_num >> 16;
	num_lo16 = (in_num & 0x0000ffffL);

	mid_32 = num_hi16 * num_lo16;
	/* mid_32 >> 15 == shift << 1 ( *=2) then >> 16 */
	/* mid_32 << 17 == shift << 1 ( *=2) then << 16 */
	*out_result_hi32 =
		(mid_32>>15) + (num_hi16 * num_hi16) +
		SLIM_BIGNUM64_ADD_2W_CARRY_OUT(*out_result_lo32, (mid_32 << 17), (num_lo16 * num_lo16));
}


void
slim_bignum_divmod64(slim_word *out_quotient_hi32, slim_word *out_quotient_lo32, slim_word *out_remainder, 
					 slim_word in_dividend_hi32, slim_word in_dividend_lo32, slim_word in_divisor)
{
	/* skip divide by 0 */
	if (!in_divisor)
		return;

	/* divide in_dividend_hi32 by in_divisor */
    if (in_dividend_hi32 >= in_divisor) {
		*out_quotient_hi32 = in_dividend_hi32 / in_divisor;
		in_dividend_hi32 = SLIM_POSITIVE_MOD(in_dividend_hi32, in_divisor);
    } else {
		*out_quotient_hi32 = 0;
    }
	/* special case */
	if (!in_dividend_hi32) {
		*out_quotient_lo32 = in_dividend_lo32 / in_divisor;
		*out_remainder = SLIM_POSITIVE_MOD(in_dividend_lo32, in_divisor);
		return;
	}

	/* in_divisor is 16bit or not */
	if (in_divisor > 0x0000ffff) {
		slim_word divisor_hi16, divisor_lo16, divisor_lohi16;
		slim_word sho1, sho2;
		slim_word product_hi32, product_lo32;

		divisor_hi16 = in_divisor >> 16;
		divisor_lo16 = (in_divisor & 0x0000ffffL);
		divisor_lohi16 = in_divisor << 16;
		
		/* divide dividend high 32 bit by divisor high 16 bit, for estimated product */
		sho1 = in_dividend_hi32 / divisor_hi16;
		product_hi32 = product_lo32 = 0;
		if (sho1) {
			slim_bignum_mul64(&product_hi32, &product_lo32, in_divisor, sho1);
			product_hi32 = (product_hi32 << 16) + (product_lo32 >> 16);
			product_lo32 <<= 16;

			/* decrease estimated value */
			while (SLIM_BIGNUM64_IS_LATTER_LARGER(in_dividend_hi32, in_dividend_lo32, product_hi32, product_lo32)) {
				sho1--;
				slim_bignum_sub64(&product_hi32, &product_lo32, 
					product_hi32, product_lo32, divisor_hi16, divisor_lohi16);
			}
			slim_bignum_sub64(&in_dividend_hi32, &in_dividend_lo32, 
				in_dividend_hi32, in_dividend_lo32, product_hi32, product_lo32);
		}

		/* divide dividend middle 32 bit by divisor high 16 bit, for estimated product */
		sho2 = ((in_dividend_hi32 << 16) + (in_dividend_lo32 >> 16)) / divisor_hi16;
		product_hi32 = product_lo32 = 0;
		if (sho2) {
			slim_bignum_mul64(&product_hi32, &product_lo32, in_divisor, sho2);

			/* decrease estimated value */
			while (SLIM_BIGNUM64_IS_LATTER_LARGER(in_dividend_hi32, in_dividend_lo32, product_hi32, product_lo32)) {
				sho2--;
				slim_bignum_sub64(&product_hi32, &product_lo32, product_hi32, product_lo32, 0, in_divisor);
			}
		}
		slim_bignum_sub64(&in_dividend_hi32, &in_dividend_lo32, 
			in_dividend_hi32, in_dividend_lo32, product_hi32, product_lo32);
		*out_remainder = in_dividend_lo32;
		*out_quotient_hi32 += SLIM_BIGNUM64_ADD_2W_CARRY_OUT(*out_quotient_lo32, (sho1 << 16), sho2);
	} else {
		/* in_dividend_hi32 should be < 0x10000 (because in_dividend_hi32 < in_divisor < 0x10000) */
		/* divide dividend middle 32 bit by in_divisor (16 bit) */
		slim_word in_dividend_mid32;
		in_dividend_mid32 = (in_dividend_hi32 << 16) + (in_dividend_lo32 >> 16);
		in_dividend_lo32 = (SLIM_POSITIVE_MOD(in_dividend_mid32, in_divisor) << 16) + (in_dividend_lo32 & 0x0000ffffL);
		*out_quotient_lo32 = ((in_dividend_mid32 / in_divisor) << 16) + in_dividend_lo32 / in_divisor;
		*out_remainder = SLIM_POSITIVE_MOD(in_dividend_lo32, in_divisor);
	}
			  
}


void
slim_bignum_divmod64_no_quotient_hi(slim_word *out_quotient_lo32, slim_word *out_remainder, 
									slim_word in_dividend_hi32, slim_word in_dividend_lo32, slim_word in_divisor)
{
	slim_word quotient_hi;
	slim_bignum_divmod64(&quotient_hi, out_quotient_lo32, out_remainder, 
		in_dividend_hi32, in_dividend_lo32, in_divisor);
}


slim_word
slim_bignum_mod64(slim_word in_dividend_hi32, slim_word in_dividend_lo32, slim_word in_divisor)
{
	slim_word quotient_hi, quotient_lo, remainder;
	slim_bignum_divmod64(&quotient_hi, &quotient_lo, &remainder, in_dividend_hi32, in_dividend_lo32, in_divisor);
	return remainder;
}


#else
void
slim_bignum_mul64(slim_word *out_result_hi32, slim_word *out_result_lo32, slim_word in_num1, slim_word in_num2)
{
    slim_word num1_hi16, num1_lo16;
    slim_word num2_hi16, num2_lo16;
    slim_word mid_32, mid1_32, mid2_32, mid_hi16, mid_lo16;

	num1_hi16 = in_num1 >> 16;
	num1_lo16 = (in_num1 & 0x0000ffffL);
	num2_hi16 = in_num2 >> 16;
	num2_lo16 = (in_num2 & 0x0000ffffL);

	*out_result_hi32 = num1_hi16 * num2_hi16;
	mid1_32 = num1_hi16 * num2_lo16;
	mid2_32 = num1_lo16 * num2_hi16;
	if (SLIM_BIGNUM64_ADD_2W_CARRY_OUT(mid_32, mid1_32, mid2_32)) {
		mid_hi16 = mid_32 >> 16;
		mid_lo16 = mid_32 << 16;
		if (SLIM_BIGNUM64_ADD_2W_CARRY_OUT(*out_result_lo32, mid_lo16, (num1_lo16 * num2_lo16)))
			*out_result_hi32 += mid_hi16 + 0x00010001L;
		else
			*out_result_hi32 += mid_hi16 + 0x00010000L;
	} else {
		mid_hi16 = mid_32 >> 16;
		mid_lo16 = mid_32 << 16;
		if (SLIM_BIGNUM64_ADD_2W_CARRY_OUT(*out_result_lo32, mid_lo16, (num1_lo16 * num2_lo16)))
			*out_result_hi32 += mid_hi16 + 1;
		else
			*out_result_hi32 += mid_hi16;
	}
}


void
slim_bignum_square64(slim_word *out_result_hi32, slim_word *out_result_lo32, slim_word in_num)
{
    slim_word num_hi16, num_lo16;
    slim_word mid_32, mid_hi16, mid_lo16;

	num_hi16 = in_num >> 16;
	num_lo16 = (in_num & 0x0000ffffL);

	if (num_hi16) {
		/* in_num > 16bit */
			mid_32 = num_hi16 * num_lo16;
			mid_hi16 = mid_32 >> 15;	/* shift << 1 ( *=2) then >> 16 */
			mid_lo16 = mid_32 << 17;	/* shift << 1 ( *=2) then << 16 */
			if (SLIM_BIGNUM64_ADD_2W_CARRY_OUT(*out_result_lo32, mid_lo16, (num_lo16 * num_lo16)))
				*out_result_hi32 = mid_hi16 + (num_hi16 * num_hi16) + 1;
			else
				*out_result_hi32 = mid_hi16 + (num_hi16 * num_hi16);
	} else {
		/* in_num <= 16bit */
		*out_result_hi32 = 0;
		*out_result_lo32 = num_lo16 * num_lo16;
	}
}


void
slim_bignum_divmod64(slim_word *out_quotient_hi32, slim_word *out_quotient_lo32, slim_word *out_remainder, 
					 slim_word in_dividend_hi32, slim_word in_dividend_lo32, slim_word in_divisor)
{
	/* skip divide by 0 */
	if (!in_divisor)
		return;

	/* divide in_dividend_hi32 by in_divisor */
    if (in_dividend_hi32 >= in_divisor) {
		*out_quotient_hi32 = in_dividend_hi32 / in_divisor;
		in_dividend_hi32 = SLIM_POSITIVE_MOD(in_dividend_hi32, in_divisor);
    } else {
		*out_quotient_hi32 = 0;
    }
	/* special case */
	if (!in_dividend_hi32) {
		*out_quotient_lo32 = in_dividend_lo32 / in_divisor;
		*out_remainder = SLIM_POSITIVE_MOD(in_dividend_lo32, in_divisor);
		return;
	}

	/* in_divisor is 16bit or not */
	if (in_divisor > 0x0000ffff) {
		slim_word divisor_hi16, divisor_lo16, divisor_lohi16;
		slim_word sho1, sho2;
		slim_word product_hi32, product_lo32;
		slim_word tmp;

		divisor_hi16 = in_divisor >> 16;
		divisor_lo16 = (in_divisor & 0x0000ffffL);
		divisor_lohi16 = in_divisor << 16;
		
		/* divide dividend high 32 bit by divisor high 16 bit, for estimated product */
		sho1 = in_dividend_hi32 / divisor_hi16;
		product_hi32 = product_lo32 = 0;
		if (sho1) {
			/*
				inline slim_bignum_mul64		in_divisor * sho1 << 16 (sho1 may be > 0x10000)
				slim_bignum_mul64(&product_hi32, &product_lo32, in_divisor, sho1);
				product_hi32 = (product_hi32 << 16) + (product_lo32 >> 16);
				product_lo32 <<= 16;
			*/
			product_hi32 = divisor_hi16 * sho1;
			if (sho1 & 0xffff0000) {
				product_hi32 += divisor_lo16 * (sho1 >> 16);
				tmp = divisor_lo16 * (sho1 & 0x0000ffffL);
			} else {
				tmp = divisor_lo16 * sho1;
			}
			product_lo32 = (tmp<<16);
			product_hi32 += (tmp>>16);

			/* decrease estimated value */
			while (SLIM_BIGNUM64_IS_LATTER_LARGER(in_dividend_hi32, in_dividend_lo32, product_hi32, product_lo32)) {
				sho1--;
				/* inline slim_bignum_sub64_no_borrow_out, hi = 0 */
				product_hi32 -= divisor_hi16;
				if (product_lo32 < divisor_lohi16)
					product_hi32--;
				product_lo32 -= divisor_lohi16;
			}
			/* inline slim_bignum_sub64_no_borrow_out
			   in_dividend_hi32, in_dividend_lo32 - product_hi32, product_lo32 */
			in_dividend_hi32 -= product_hi32;
			if (in_dividend_lo32 < product_lo32)
				in_dividend_hi32--;
			in_dividend_lo32 -= product_lo32;
		}

		/* divide dividend middle 32 bit by divisor high 16 bit, for estimated product */
		sho2 = ((in_dividend_hi32 << 16) + (in_dividend_lo32 >> 16)) / divisor_hi16;
		product_hi32 = product_lo32 = 0;
		if (sho2) {
			/*
				inline slim_bignum_mul64 	in_divisor * sho2
				slim_bignum_mul64(&product_hi32, &product_lo32, in_divisor, sho2);
			*/
			product_hi32 = divisor_hi16 * sho2; /* within 32 bit */
			if (sho2 & 0xffff0000) {
				product_hi32 += divisor_lo16 * (sho2 >> 16);
				tmp = divisor_lo16 * (sho2 & 0x0000ffffL);
			} else {
				tmp = divisor_lo16 * sho2;
			}
			product_hi32 += (tmp>>16);
			product_lo32 = (tmp & 0x0000ffff) + (product_hi32 << 16);
			product_hi32 >>= 16;

			/* decrease estimated value */
			while (SLIM_BIGNUM64_IS_LATTER_LARGER(in_dividend_hi32, in_dividend_lo32, product_hi32, product_lo32)) {
				sho2--;
				/* inline slim_bignum_sub64_no_borrow_out, hi = 0 */
				if (product_lo32 < in_divisor)
					product_hi32--;
				product_lo32 -= in_divisor;
			}
		}
		/* inline slim_bignum_sub64_no_borrow_out in_dividend_hi32, in_dividend_lo32 - product_hi32, product_lo32 */
		/* hi32 should be 0, lo32 will be out_remainder */
		SLIM_ASSERT(in_dividend_hi32 - product_hi32 - (in_dividend_lo32 < product_lo32) == 0);
		*out_remainder = in_dividend_lo32 - product_lo32;
		*out_quotient_hi32 += SLIM_BIGNUM64_ADD_2W_CARRY_OUT(*out_quotient_lo32, (sho1 << 16), sho2);
	} else {
		/* in_dividend_hi32 should be < 0x10000 (because in_dividend_hi32 < in_divisor < 0x10000) */
		/* divide dividend middle 32 bit by in_divisor (16 bit) */
		slim_word in_dividend_mid32;
		in_dividend_mid32 = (in_dividend_hi32 << 16) + (in_dividend_lo32 >> 16);
		in_dividend_lo32 = (SLIM_POSITIVE_MOD(in_dividend_mid32, in_divisor) << 16) + (in_dividend_lo32 & 0x0000ffffL);
		*out_quotient_lo32 = ((in_dividend_mid32 / in_divisor) << 16) + in_dividend_lo32 / in_divisor;
		*out_remainder = SLIM_POSITIVE_MOD(in_dividend_lo32, in_divisor);
	}
			  
}


void
slim_bignum_divmod64_no_quotient_hi(slim_word *out_quotient_lo32, slim_word *out_remainder, 
									slim_word in_dividend_hi32, slim_word in_dividend_lo32, slim_word in_divisor)
{
	/* skip divide by 0 */
	if (!in_divisor)
		return;

	/* divide in_dividend_hi32 by in_divisor */
    if (in_dividend_hi32 >= in_divisor)
		in_dividend_hi32 = SLIM_POSITIVE_MOD(in_dividend_hi32, in_divisor);
	/* special case */
	if (!in_dividend_hi32) {
		*out_quotient_lo32 = in_dividend_lo32 / in_divisor;
		*out_remainder = SLIM_POSITIVE_MOD(in_dividend_lo32, in_divisor);
		return;
	}

	/* in_divisor is 16bit or not */
	if (in_divisor > 0x0000ffff) {
		slim_word divisor_hi16, divisor_lo16, divisor_lohi16;
		slim_word sho1, sho2;
		slim_word product_hi32, product_lo32;
		slim_word tmp;

		divisor_hi16 = in_divisor >> 16;
		divisor_lo16 = (in_divisor & 0x0000ffffL);
		divisor_lohi16 = in_divisor << 16;
		
		/* divide dividend high 32 bit by divisor high 16 bit, for estimated product */
		sho1 = in_dividend_hi32 / divisor_hi16;
		product_hi32 = product_lo32 = 0;
		if (sho1) {
			/*
				inline slim_bignum_mul64	in_divisor * sho1 << 16 (sho1 may be > 0x10000)
				slim_bignum_mul64(&product_hi32, &product_lo32, in_divisor, sho1);
				product_hi32 = (product_hi32 << 16) + (product_lo32 >> 16);
				product_lo32 <<= 16;
			*/
			product_hi32 = divisor_hi16 * sho1;
			if (sho1 & 0xffff0000) {
				product_hi32 += divisor_lo16 * (sho1 >> 16);
				tmp = divisor_lo16 * (sho1 & 0x0000ffffL);
			} else {
				tmp = divisor_lo16 * sho1;
			}
			product_lo32 = (tmp<<16);
			product_hi32 += (tmp>>16);

			/* decrease estimated value */
			while (SLIM_BIGNUM64_IS_LATTER_LARGER(in_dividend_hi32, in_dividend_lo32, product_hi32, product_lo32)) {
				sho1--;
				/* inline slim_bignum_sub64_no_borrow_out, hi = 0 */
				product_hi32 -= divisor_hi16;
				if (product_lo32 < divisor_lohi16)
					product_hi32--;
				product_lo32 -= divisor_lohi16;
			}
			/* inline slim_bignum_sub64_no_borrow_out
			   in_dividend_hi32, in_dividend_lo32 - product_hi32, product_lo32 */
			in_dividend_hi32 -= product_hi32;
			if (in_dividend_lo32 < product_lo32)
				in_dividend_hi32--;
			in_dividend_lo32 -= product_lo32;
		}

		/* divide dividend middle 32 bit by divisor high 16 bit, for estimated product */
		sho2 = ((in_dividend_hi32 << 16) + (in_dividend_lo32 >> 16)) / divisor_hi16;
		product_hi32 = product_lo32 = 0;
		if (sho2) {
			/*
				inline slim_bignum_mul64 	in_divisor * sho2
				slim_bignum_mul64(&product_hi32, &product_lo32, in_divisor, sho2);
			*/
			product_hi32 = divisor_hi16 * sho2; /* within 32 bit */
			if (sho2 & 0xffff0000) {
				product_hi32 += divisor_lo16 * (sho2 >> 16);
				tmp = divisor_lo16 * (sho2 & 0x0000ffffL);
			} else {
				tmp = divisor_lo16 * sho2;
			}
			product_hi32 += (tmp>>16);
			product_lo32 = (tmp & 0x0000ffff) + (product_hi32 << 16);
			product_hi32 >>= 16;

			/* decrease estimated value */
			while (SLIM_BIGNUM64_IS_LATTER_LARGER(in_dividend_hi32, in_dividend_lo32, product_hi32, product_lo32)) {
				sho2--;
				/* inline slim_bignum_sub64_no_borrow_out, hi = 0 */
				if (product_lo32 < in_divisor)
					product_hi32--;
				product_lo32 -= in_divisor;
			}
		}
		/* inline slim_bignum_sub64_no_borrow_out	in_dividend_hi32, in_dividend_lo32 - product_hi32, product_lo32 */
		/* hi32 should be 0, lo32 will be out_remainder */
		SLIM_ASSERT(in_dividend_hi32 - product_hi32 - (in_dividend_lo32 < product_lo32) == 0);
		*out_remainder = in_dividend_lo32 - product_lo32;
		*out_quotient_lo32 = (sho1 << 16) + sho2;
	} else {
		/* in_dividend_hi32 should be < 0x10000 (because in_dividend_hi32 < in_divisor < 0x10000) */
		/* divide dividend middle 32 bit by in_divisor (16 bit) */
		slim_word in_dividend_mid32;
		in_dividend_mid32 = (in_dividend_hi32 << 16) + (in_dividend_lo32 >> 16);
		in_dividend_lo32 = (SLIM_POSITIVE_MOD(in_dividend_mid32, in_divisor) << 16) + (in_dividend_lo32 & 0x0000ffffL);
		*out_quotient_lo32 = ((in_dividend_mid32 / in_divisor) << 16) + in_dividend_lo32 / in_divisor;
		*out_remainder = SLIM_POSITIVE_MOD(in_dividend_lo32, in_divisor);
	}
}

slim_word
slim_bignum_mod64(slim_word in_dividend_hi32, slim_word in_dividend_lo32, slim_word in_divisor)
{
	/* skip divide by 0 */
	if (!in_divisor)
		return 0;

	/* divide in_dividend_hi32 by in_divisor */
    if (in_dividend_hi32 >= in_divisor)
		in_dividend_hi32 = SLIM_POSITIVE_MOD(in_dividend_hi32, in_divisor);
	/* special case */
	if (!in_dividend_hi32) {
		return SLIM_POSITIVE_MOD(in_dividend_lo32, in_divisor);
	}

	/* in_divisor is 16bit or not */
	if (in_divisor > 0x0000ffff) {
		slim_word divisor_hi16, divisor_lo16, divisor_lohi16;
		slim_word sho1, sho2;
		slim_word product_hi32, product_lo32;
		slim_word tmp;

		divisor_hi16 = in_divisor >> 16;
		divisor_lo16 = (in_divisor & 0x0000ffffL);
		divisor_lohi16 = in_divisor << 16;
		
		/* divide dividend high 32 bit by divisor high 16 bit, for estimated product */		
		sho1 = in_dividend_hi32 / divisor_hi16;
		product_hi32 = product_lo32 = 0;
		if (sho1) {
			/* 
				inline slim_bignum_mul64	in_divisor * sho1 << 16 (sho1 may be > 0x10000)
				slim_bignum_mul64(&product_hi32, &product_lo32, in_divisor, sho1);
				product_hi32 = (product_hi32 << 16) + (product_lo32 >> 16);
				product_lo32 <<= 16;
			*/
			product_hi32 = divisor_hi16 * sho1;
			if (sho1 & 0xffff0000) {
				product_hi32 += divisor_lo16 * (sho1 >> 16);
				tmp = divisor_lo16 * (sho1 & 0x0000ffffL);
			} else {
				tmp = divisor_lo16 * sho1;
			}
			product_lo32 = (tmp<<16);
			product_hi32 += (tmp>>16);

			/* decrease estimated value */
			while (SLIM_BIGNUM64_IS_LATTER_LARGER(in_dividend_hi32, in_dividend_lo32, product_hi32, product_lo32)) {
				/* inline slim_bignum_sub64_no_borrow_out, hi = 0 */
				product_hi32 -= divisor_hi16;
				if (product_lo32 < divisor_lohi16)
					product_hi32--;
				product_lo32 -= divisor_lohi16;
			}
			/* inline slim_bignum_sub64_no_borrow_out
			   in_dividend_hi32, in_dividend_lo32 - product_hi32, product_lo32 */
			in_dividend_hi32 -= product_hi32;
			if (in_dividend_lo32 < product_lo32)
				in_dividend_hi32--;
			in_dividend_lo32 -= product_lo32;
		}

		/* divide dividend middle 32 bit by divisor high 16 bit, for estimated product */
		sho2 = ((in_dividend_hi32 << 16) + (in_dividend_lo32 >> 16)) / divisor_hi16;
		product_hi32 = product_lo32 = 0;
		if (sho2) {
			/* 
				inline slim_bignum_mul64 	in_divisor * sho2
				slim_bignum_mul64(&product_hi32, &product_lo32, in_divisor, sho2);
			*/
			product_hi32 = divisor_hi16 * sho2; /* within 32 bit */
			if (sho2 & 0xffff0000) {
				product_hi32 += divisor_lo16 * (sho2 >> 16);
				tmp = divisor_lo16 * (sho2 & 0x0000ffffL);
			} else {
				tmp = divisor_lo16 * sho2;
			}
			product_hi32 += (tmp>>16);
			product_lo32 = (tmp & 0x0000ffff) + (product_hi32 << 16);
			product_hi32 >>= 16;

			/* decrease estimated value */
			while (SLIM_BIGNUM64_IS_LATTER_LARGER(in_dividend_hi32, in_dividend_lo32, product_hi32, product_lo32)) {
				/* inline slim_bignum_sub64_no_borrow_out, hi = 0 */
				if (product_lo32 < in_divisor)
					product_hi32--;
				product_lo32 -= in_divisor;
			}
		}
		/* inline slim_bignum_sub64_no_borrow_out in_dividend_hi32, in_dividend_lo32 - product_hi32, product_lo32 */
		/* hi32 should be 0, lo32 will be out_remainder */
		SLIM_ASSERT(in_dividend_hi32 - product_hi32 - (in_dividend_lo32 < product_lo32) == 0);
		return in_dividend_lo32 - product_lo32;
	} else {
		/* in_dividend_hi32 should be < 0x10000 (because in_dividend_hi32 < in_divisor < 0x10000) */
		/* divide dividend middle 32 bit by in_divisor (16 bit) */
		slim_word in_dividend_mid32;
		in_dividend_mid32 = (in_dividend_hi32 << 16) + (in_dividend_lo32 >> 16);
		in_dividend_lo32 = (SLIM_POSITIVE_MOD(in_dividend_mid32, in_divisor) << 16) + (in_dividend_lo32 & 0x0000ffffL);
		return SLIM_POSITIVE_MOD(in_dividend_lo32, in_divisor);
	}
}

#endif /* SLIM_CONFIG_MORECOMPACT */

#endif /* SLIM_CONFIG_BIGNUM_USE_WORD64 */
