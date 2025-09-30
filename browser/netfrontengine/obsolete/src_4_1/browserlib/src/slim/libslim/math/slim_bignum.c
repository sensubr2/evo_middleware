/*
	slim_bignum.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>


/*========
	API
 ========*/
void
TBignum_Initialize(TBignum *self, slim_word *in_buf, slim_word in_len)
{
	self->fSign = slim_true;
	self->fMaxLen = in_len;
	self->fPtr = in_buf;

#ifdef SLIM_CONFIG_BIGNUM_USE_MODTABLE
	self->fTable = slim_nil;
#endif /* SLIM_CONFIG_BIGNUM_USE_MODTABLE */

	if (in_buf != slim_nil || in_len != 0)
		TBignum_SetQ(self, 0);
}


void
TBignum_Finalize(TBignum *self)
{
#ifdef SLIM_CONFIG_BIGNUM_USE_MODTABLE
	SLIM_ASSERT(self->fTable == slim_nil);
#endif /* SLIM_CONFIG_BIGNUM_USE_MODTABLE */
}


TBignum *
TBignum_Malloc(slim_word in_max_len)
{
	TBignum *bn;

	SLIM_ASSERT(in_max_len != 0);

	bn = (TBignum *)slim_memory_alloc(sizeof(TBignum) + in_max_len * sizeof(slim_word));
	if (bn)	TBignum_Initialize(bn, (slim_word *)(&bn[1]), in_max_len);
	else	SLIM_DP(("TBignum_Malloc() : Memory allocation failed"));
	return bn;
}


TBignum *
TBignum_Clone(TBignum *self)
{
	TBignum *bn;

	bn = TBignum_Malloc(TBignum_MaxLen(self));
	if (bn == slim_nil)
		return slim_nil;
	TBignum_Cpy(bn, self);
	return bn;
}


void
TBignum_Free(TBignum *self)
{
	TBignum_Finalize(self);
	slim_memory_free(self);
}


#ifdef SLIM_CONFIG_BIGNUM_USE_MODTABLE
slim_int
TBignum_CreateModTable(TBignum *in_mod)
{
	slim_int i;
	slim_int result = SLIM_BIGNUM_E_NOMEM;
	slim_word len;
	
	TBignum *ptr;
	slim_word *buf;

	TBignum *bn = slim_nil;
	TBignum *table = slim_nil;

	len = TBignum_Len(in_mod);
	bn  = TBignum_Malloc(len + 1);
	if (bn == slim_nil)		goto err;
	table = slim_memory_alloc((sizeof(TBignum) + sizeof(slim_word) * (len+2)) * len);
	if (table == slim_nil)	goto err;

	ptr = table;
	buf = (slim_word *)(&table[len]);

	TBignum_FillZero(bn);
	TBignum_SetWord(bn, len, 1);
	bn->fLen = len+1;

	for (i = 0; i < len; ++i) {
		TBignum_Initialize(ptr, buf, len+2);
		result = TBignum_Mod(ptr, bn, in_mod);
		if (result != SLIM_BIGNUM_E_OK)	goto err;
		TBignum_LShiftWord2(bn, ptr, 1);
		ptr += 1;
		buf += (len+2);
	}

	TBignum_Free(bn);
	in_mod->fTable = table;
	return SLIM_BIGNUM_E_OK;

err:
	if (bn)		TBignum_Free(bn);
	if (table)	slim_memory_free(table);

	return result;
}


void
TBignum_DestroyModTable(TBignum *in_mod)
{
	if (in_mod->fTable) {
		slim_memory_free(in_mod->fTable);
		in_mod->fTable = slim_nil;
	}
}


/*
	slim_false : without Mod Table, calculate ExpMod
	slim_true  : create (re-create) Mod Table
*/
slim_bool
TBignum_Optimize(TBignum *in_mod, TBignum *in_p)
{
	slim_word mask, power, counter, patt_num;

	if (TBignum_Len(in_mod) < 3)
		return slim_false;

	if (TBignum_Len(in_p) >= 2)
		return slim_true;

	mask  = 0x80000000L;
	power = TBignum_GetLSWord(in_p);
	counter  = 32;
	patt_num = 0;

	/* move to highest bit */
	while ((power & mask) == 0) {
		power <<= 1;
		--counter;
	}
	/* count Pattern Number */
	while (counter--) {
		patt_num += (1 + ((power & mask) != 0));
		power <<= 1;
	}
	/* return flag */
	if (patt_num > 6)
		return slim_true;
	else
		return slim_false;
}
#endif /* SLIM_CONFIG_BIGNUM_USE_MODTABLE */


slim_word
TBignum_Bits(TBignum *self)
{
	slim_word *bp;
	slim_word w, len;
	slim_int bits_in_highestword;

	len = TBignum_Len(self);
	bp = TBignum_Ptr(self) + len - 1;

	while (len-- > 0) {
		if ((w = *bp--) != 0) {
			bits_in_highestword = 0;
			do {
				w >>= 1;
				++bits_in_highestword;
			}while (w != 0);
			return (bits_in_highestword + len * 32);
		}
	}
	return 0;
}


slim_bool
TBignum_FromByteArray(TBignum *self, slim_byte *in_buf, slim_word in_len)
{
	slim_word *set_ptr;
	slim_word count_len, max_len;

	if (!in_len || ((TBignum_MaxLen(self) << 2) < in_len)) {	/* << 2 == * 4 */
		/* input buffer is too small or too large to store the entire bignum word */
		SLIM_ASSERT(slim_false);
		return slim_false;
	}

	set_ptr = TBignum_Ptr(self);
	max_len = TBignum_MaxLen(self);

	in_len--;
	count_len = 0;
	while (in_len > 3) {
		SLIM_ASSERT(max_len > count_len);
		*set_ptr++ = (((slim_word)(in_buf[in_len])))
				   | (((slim_word)(in_buf[in_len-1])) <<  8)
				   | (((slim_word)(in_buf[in_len-2])) << 16)
				   | (((slim_word)(in_buf[in_len-3])) << 24);
		count_len++;
		in_len -= 4;
		if (count_len == max_len) {
			TBignum_Normalize(self, max_len);
			return slim_true;
		}
	}

	SLIM_ASSERT(max_len > count_len);
	count_len++;
	switch (in_len) {
	case 0:
		*set_ptr = (((slim_word)(in_buf[in_len])));
		break;
	case 1:
		*set_ptr = (((slim_word)(in_buf[in_len])))
				 | (((slim_word)(in_buf[in_len-1])) <<	8);
		break;
	case 2:
		*set_ptr = (((slim_word)(in_buf[in_len])))
				 | (((slim_word)(in_buf[in_len-1])) <<	8)
				 | (((slim_word)(in_buf[in_len-2])) << 16);
		break;
	case 3:
		*set_ptr = (((slim_word)(in_buf[in_len])))
				 | (((slim_word)(in_buf[in_len-1])) <<	8)
				 | (((slim_word)(in_buf[in_len-2])) << 16)
				 | (((slim_word)(in_buf[in_len-3])) << 24);
		break;
	}
	TBignum_Normalize(self, count_len);
	return slim_true;
}


slim_bool
TBignum_ToByteArray(TBignum *self, slim_byte *out_buf, slim_word in_len)
{
	slim_word *get_ptr;
	slim_byte *set_ptr;
	slim_word w, len;

	len = TBignum_Bytes(self);
	if (in_len < len) {
		/* output buffer is too small to store the entire bignum word */
		return slim_false;
	}

	get_ptr = TBignum_Ptr(self);
	set_ptr = out_buf + in_len - 1;
	while (len > 3) {
		w = *get_ptr++;
		*set_ptr-- = (slim_byte)(w);
		*set_ptr-- = (slim_byte)(w >>  8);
		*set_ptr-- = (slim_byte)(w >> 16);
		*set_ptr-- = (slim_byte)(w >> 24);
		len -= 4;
	}

	w = *get_ptr;
	switch (len) {
	case 1:
		*set_ptr-- = (slim_byte)(w);
		break;
	case 2:
		*set_ptr-- = (slim_byte)(w);
		*set_ptr-- = (slim_byte)(w >> 8);
		break;
	case 3:
		*set_ptr-- = (slim_byte)(w);
		*set_ptr-- = (slim_byte)(w >>  8);
		*set_ptr-- = (slim_byte)(w >> 16);
		break;
	}

	while (set_ptr >= out_buf)
		*set_ptr-- = 0;

	return slim_true;
}


/*
	Required "TBignum_MaxLen(self) >= TBignum_Len(in_src)"
*/
TBignum *
TBignum_Cpy(TBignum *self, TBignum *in_src)
{
	slim_word *out_ptr;
	slim_word *in_ptr;
	slim_word in_len;

	out_ptr = TBignum_Ptr(self);
	in_ptr = TBignum_Ptr(in_src);
	in_len = TBignum_Len(in_src);
	
	TBignum_Sign(self) = TBignum_Sign(in_src);
	TBignum_Len(self) = in_len;
	while (in_len--)
		*(out_ptr++) = *(in_ptr++);
	return self;
}


/*
	Compare b1 and b2

	return  1 if the former is larger
	return -1 if the latter is larger
	return  0 if the two are equal
*/
slim_int
TBignum_AbsCmp(TBignum *in_b1, TBignum *in_b2)
{
	slim_int i;
	slim_word w1, w2;
	slim_word *b1_ptr;
	slim_word *b2_ptr;
	slim_word  b1_len;
	slim_word  b2_len;

	b1_ptr = TBignum_Ptr(in_b1);
	b2_ptr = TBignum_Ptr(in_b2);
	b1_len = TBignum_Len(in_b1);
	b2_len = TBignum_Len(in_b2);

	/* we don't take into account the case highest word is full-zero */
	if (b1_len > b2_len)
		return  1;
	else if (b1_len < b2_len)
		return -1;
	else {
		i = b1_len - 1;
		b1_ptr += b1_len - 1;
		b2_ptr += b2_len - 1;
		while (i-- >= 0) {
			w1 = *b1_ptr--;
			w2 = *b2_ptr--;
			if (w1 == w2)
				continue;
			else if (w1 > w2)
				return  1;
			else
				return -1;
		}
		return 0;
	}
}


slim_int
TBignum_Cmp(TBignum *in_b1, TBignum *in_b2)
{
	slim_int sign;

	if (TBignum_IsPositive(in_b1)) {
		if (!TBignum_IsPositive(in_b2))
			return 1;
		/* (+,+) */
		sign = 1;
	}
	else {
		if (TBignum_IsPositive(in_b2))
			return -1;
		/* (-,-) */
		sign = -1;
	}

	return (sign * TBignum_AbsCmp(in_b1, in_b2));
}


slim_int
TBignum_CmpQ(TBignum *in_bn, slim_word in_val)
{
	if (TBignum_Len(in_bn) > 1)
		return 1;
	else if (TBignum_GetLSWord(in_bn) > in_val)
		return 1;
	else if (TBignum_GetLSWord(in_bn) < in_val)
		return -1;
	else
		return 0;
}


/*
	Required "in_len >= 1 && in_len <= TBignum_MaxLen(iself)"
*/
void
TBignum_Normalize(TBignum *iself, slim_word in_len)
{
	slim_word *in_ptr;
	
	in_ptr = TBignum_Ptr(iself);

	SLIM_ASSERT(in_len >= 1);
	in_ptr += in_len - 1;
	while (in_len) {
		if (*in_ptr-- != 0) {
			TBignum_Len(iself) = in_len;
			return;
		}
		in_len--;
	}	
	TBignum_Len(iself) = 1;
}


#ifdef SLIM_CONFIG_BIGNUM_DEBUG
void
TBignum_DebugDump(TBignum *iself, slim_char *prefix, slim_char *suffix)
{
	slim_int word_count;
	slim_word* sweeper;

	sweeper = TBignum_Ptr(iself);
	word_count = TBignum_Len(iself);

	SLIM_DP(("%s", prefix));
	while (word_count) {
		SLIM_DPW(("%08lx ", *(sweeper+word_count-1)));
		word_count--;
		if (((word_count % 8) == 0) && (word_count > 0)){
			SLIM_DP((""));
		}
	}
	SLIM_DP(("%s", suffix));
}
#endif /* SLIM_CONFIG_BIGNUM_DEBUG */
