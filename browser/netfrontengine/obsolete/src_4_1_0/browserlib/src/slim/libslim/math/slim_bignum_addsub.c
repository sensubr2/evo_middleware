/*
	slim_bignum_addsub.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>


/*==========
	Local
 ==========*/
/*
	(self == in_b1 == in_b2) are allowed.
	Required "TBignum_MaxLen(self) >= TBignum_GetLongerLen(in_b1, in_b2) + 1".
*/
static void
TBignum_AddX(TBignum *in_b1, TBignum *in_b2, TBignum *self)
{
	slim_word *out_ptr;
	slim_word c1, c1_plus_c2, all_sum;
	slim_int iterator;
	slim_int carry;

	slim_word *bigger_ptr;
	slim_word *smaller_ptr;
	slim_word bigger_len;
	slim_word smaller_len;

	bigger_ptr  = TBignum_Ptr(in_b1);
	smaller_ptr = TBignum_Ptr(in_b2);
	bigger_len  = TBignum_Len(in_b1);
	smaller_len = TBignum_Len(in_b2);

	out_ptr = TBignum_Ptr(self);

	carry = 0;
	iterator = bigger_len - smaller_len;
	while (smaller_len--) {
		c1 = *(bigger_ptr++);
		c1_plus_c2 = c1 + *(smaller_ptr++);
		*(out_ptr++) = all_sum = c1_plus_c2 + carry;
		/* carry is 1 if either of them holds true */
		carry = ((c1_plus_c2 < c1) | (all_sum < c1_plus_c2));
	}	
	while (iterator--) {
		if (carry) {
			c1 = *(bigger_ptr++);
			*(out_ptr++) = ++c1;
			/* carry is 1 if true */
			carry = (c1 == 0);
		} else {
			/* no more carry over */
			if (out_ptr != bigger_ptr) {
				/* just copy remainder significant words, and copy length */
				do {
					*out_ptr++ = *bigger_ptr++;
				} while (iterator--);
				TBignum_Len(self) = bigger_len;
			}
			/* else same pointer (ie. a = a + b, (a > b)), do nothing */
			return;
		}
	}

	/* final carry --- that is the very content of highest new word */
	*out_ptr = carry;
	TBignum_Len(self) = bigger_len + carry;
}


/*
	(self == in_b1 == in_b2) are allowed.
	Required "TBignum_MaxLen(out_b) >= TBignum_GetLongerLen(in_b1, in_b2)".
*/
static void
TBignum_SubX(TBignum *in_b1, TBignum *in_b2, TBignum *self)
{
	slim_word *out_ptr;
	slim_word *in_b1_ptr;
	slim_word *in_b2_ptr;
	slim_word in_b1_len;
	slim_word in_b2_len;
	slim_word b1, b1_minus_b2, all_sub;
	slim_word iterator;
	slim_word borrow   = 0;


	out_ptr   = TBignum_Ptr(self);
	in_b1_ptr = TBignum_Ptr(in_b1);
	in_b2_ptr = TBignum_Ptr(in_b2);
	in_b1_len = TBignum_Len(in_b1);
	in_b2_len = TBignum_Len(in_b2);

	iterator = in_b1_len - in_b2_len;

	while (in_b2_len--) {
		b1 = *(in_b1_ptr++);
		b1_minus_b2 = b1 - *(in_b2_ptr++);
		*(out_ptr++) = all_sub = b1_minus_b2 - borrow;
		borrow = ((b1 < b1_minus_b2) | (b1_minus_b2 < all_sub));
	}
	while (iterator-- > 0) {
		if (borrow) {
			b1 = *(in_b1_ptr++);
			*(out_ptr++) = --b1;
			/* borrow = 1, if right hand is true */
			borrow = (b1 == 0xffffffff);
		}
		/* no more borrow */
		else {
			if (out_ptr != in_b1_ptr) {
				/* just copy remainder significant words, and copy length */
				do {
					*(out_ptr++) = *(in_b1_ptr++);
				} while (iterator--);
				TBignum_Len(self) = in_b1_len;
			}
			/* else same pointer (ie. a = a - b, (a > b)), do nothing */
			return;
		}
	}
	TBignum_Normalize(self, in_b1_len);
}


/*
	Required "TBignum_MaxLen(self) >= TBignum_Len(self) + 1"
*/
static void
TBignum_AddQX(TBignum *self, slim_word in_val)
{
	slim_word *inout_ptr;
	slim_word *inout_len;
	slim_int carry;
	slim_int iterator;

	inout_ptr =  TBignum_Ptr(self);
	inout_len = &TBignum_Len(self);

	*inout_ptr += in_val;
	/* carry is 1 if true */
	carry = (*(inout_ptr++) < in_val);

	iterator = *inout_len - 1;
    while (iterator--) {
		if (carry) {
			(*inout_ptr)++;
			/* carry is 1 if true */
			carry = (*(inout_ptr++) == 0);
		}
		else {
			/* no more carry over */
			return;
		}
	}
    /* final carry --- that is the very content of highest new word */
	*inout_ptr = carry;
	*inout_len += carry;
}


static void
TBignum_SubQX(TBignum *self, slim_word in_val)
{
	slim_word *inout_ptr;
    slim_int  borrow, i;
	slim_word x, sub;
	slim_word len;

	inout_ptr = TBignum_Ptr(self);
	len = TBignum_Len(self);
	borrow = in_val;
	for (i = 0; i < len; i++) {
		x = *(inout_ptr);
		sub = x - borrow;
		*(inout_ptr++) = sub;
		if (sub <= x) {
			TBignum_Normalize(self, len);
			return;
		}
		borrow = 1;
	}

	/* if (self - in_val < 0), reset self == 0 */
	TBignum_SetQ(self, 0);
}


/*========
	API
 ========*/
/*
	calc self = in_b1 + in_b2
*/
void
TBignum_Add3(TBignum *self, TBignum *in_b1, TBignum *in_b2)
{
	TBignum *large, *small;

	if (TBignum_AbsCmp(in_b1, in_b2) >= 0) {
		large = in_b1;	small = in_b2;
	}
	else {
		large = in_b2;	small = in_b1;
	}

	if (TBignum_Sign(in_b1) == TBignum_Sign(in_b2))
		TBignum_AddX(large, small, self);
	else
		TBignum_SubX(large, small, self);

	TBignum_Sign(self) = TBignum_Sign(large);
}


/*
	calc self = in_b1 - in_b2
*/
void
TBignum_Sub3(TBignum *self, TBignum *in_b1, TBignum *in_b2)
{
	slim_bool sign;
	TBignum *large, *small;

	SLIM_BOOL_UNINITIALIZE(sign);
	SLIM_PTR_UNINITIALIZE(large);
	SLIM_PTR_UNINITIALIZE(small);

	switch (TBignum_AbsCmp(in_b1, in_b2)) {
	case 0:
		TBignum_Sign(self) = slim_true;
		TBignum_SetQ(self, 0);
		return;
	case 1:
		large = in_b1;	small = in_b2;	sign = TBignum_Sign(in_b1);
		break;
	case -1:
		large = in_b2;	small = in_b1;	sign = !TBignum_Sign(in_b2);
		break;
	default:
		SLIM_ASSERT(slim_false);
	}

	if (TBignum_Sign(in_b1) != TBignum_Sign(in_b2))
		TBignum_AddX(large, small, self);
	else
		TBignum_SubX(large, small, self);

	TBignum_Sign(self) = sign;
}


/*
	calc self += in_val
	in_val >= 0
*/
void
TBignum_AddQ(TBignum *self, slim_word in_val)
{
	if (TBignum_IsPositive(self))
		TBignum_AddQX(self, in_val);
	else if (TBignum_CmpQ(self, in_val) > 0)
		TBignum_SubQX(self, in_val);
	else {
		slim_word tmp;

		tmp = in_val;
		in_val = TBignum_GetLSWord(self);
		TBignum_SetQ(self, tmp);
		TBignum_SubQX(self, in_val);
		self->fSign = slim_true;
	}
}


void
TBignum_SubQ(TBignum *self, slim_word in_val)
{
	if (!TBignum_IsPositive(self))
		TBignum_AddQX(self, in_val);
	else if (TBignum_CmpQ(self, in_val) > 0)
		TBignum_SubQX(self, in_val);
	else {
		slim_word tmp;

		tmp = in_val;
		in_val = TBignum_GetLSWord(self);
		TBignum_SetQ(self, tmp);
		TBignum_SubQX(self, in_val);
		self->fSign = slim_false;
	}
}
