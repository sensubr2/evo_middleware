/*
	slim_bignum_64_x.c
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

/*
	Compare (num1_hi32, num1_lo32) and (num2_hi32, num2_lo32)

	return  1 if the former is larger
	return -1 if the latter is larger
	return  0 if the two are equal
*/
slim_int
slim_bignum_cmp64(slim_word in_num1_hi32, slim_word in_num1_lo32, slim_word in_num2_hi32, slim_word in_num2_lo32)
{
    if (in_num1_hi32 > in_num2_hi32)
		return 1;
    else if (in_num1_hi32 < in_num2_hi32)
		return -1;
    else { /* high 32 bit coincide! */
		if (in_num1_lo32 > in_num2_lo32)
			return 1;
		else if (in_num1_lo32 < in_num2_lo32)
			return -1;
		else
			return 0;
    }
}


void
slim_bignum_add64_no_carry_out(slim_word *out_result_hi32, slim_word *out_result_lo32, 
							   slim_word in_num1_hi32, slim_word in_num1_lo32, 
							   slim_word in_num2_hi32, slim_word in_num2_lo32)
{
	*out_result_hi32 = in_num1_hi32 + in_num2_hi32;
	if (SLIM_BIGNUM64_ADD_2W_CARRY_OUT(*out_result_lo32, in_num1_lo32, in_num2_lo32))
		(*out_result_hi32)++;
}


void
slim_bignum_sub64_no_borrow_out(slim_word *out_result_hi32, slim_word *out_result_lo32, 
								slim_word in_num1_hi32, slim_word in_num1_lo32, 
								slim_word in_num2_hi32, slim_word in_num2_lo32)
{
	*out_result_hi32 = in_num1_hi32 - in_num2_hi32;
	if (SLIM_BIGNUM64_SUB_2W_BORROW_OUT(*out_result_lo32, in_num1_lo32, in_num2_lo32))
		(*out_result_hi32)--;
}

#endif /* SLIM_CONFIG_BIGNUM_USE_WORD64 */
