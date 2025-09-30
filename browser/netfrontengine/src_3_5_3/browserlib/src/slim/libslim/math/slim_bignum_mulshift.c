/*
	slim_bignum_mulshift.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>


/*==========
	Local
 ==========*/
/*
	inout_ptr is the direct pointer to bignum data area.
	this function adds word w to the word* pointed by the pointer.
	Indeed, carry propagates, but, length managament is not implemented.
	So, data area must be cleared 0 first, and length must not be over flow.
*/
#ifdef SLIM_CONFIG_MORESPEED
#define TBignumPtr_AddOffset(set_ptr, val) \
{ \
	slim_word *inout_ptr; \
	slim_word in_val; \
	inout_ptr = (set_ptr); \
	in_val = (val); \
    *inout_ptr += in_val; \
    if (*inout_ptr < in_val) { \
		for (;;) { \
			(*++inout_ptr)++; \
			if (*inout_ptr != 0) \
				break; \
		} \
    } \
}


#else /* !defined(SLIM_CONFIG_MORESPEED) */
static void
TBignumPtr_AddOffset(slim_word *inout_ptr, slim_word in_val)
{
    *inout_ptr += in_val;
    if (*inout_ptr < in_val) {
		/* carry over */
		for (;;) {
			(*++inout_ptr)++;
			if (*inout_ptr != 0) /* no carry -- calculation terminates */
				return;
		}
    }
    return;
}
#endif /* SLIM_CONFIG_MORESPEED */


/*========
	API
 ========*/
/*
	(out_b != in_b1) && (out_b != in_b2)
	Required "TBignum_MaxLen(out_b) >= TBignum_Len(in_b1) + TBignum_Len(in_b2)".
*/
void
TBignum_Mul(TBignum *out_b, TBignum *in_b1, TBignum *in_b2)
{
	slim_word *out_ptr;
	slim_word *in_b1_ptr;
	slim_word *in_b2_ptr;
	slim_word in_b1_len;
	slim_word in_b2_len;
	slim_word product_h, product_l;
	slim_word *result_ptr, *set_ptr, *get_ptr;
	slim_word i, j;
	slim_word w;

#ifdef SLIM_CONFIG_MORESPEED
	slim_word num1_hi16;
	slim_word num1_lo16;
#endif /* SLIM_CONFIG_MORESPEED */

	out_ptr = TBignum_Ptr(out_b);
	in_b1_ptr = TBignum_Ptr(in_b1);
	in_b2_ptr = TBignum_Ptr(in_b2);
	in_b1_len = TBignum_Len(in_b1);
	in_b2_len = TBignum_Len(in_b2);

	SLIM_ASSERT(out_b != in_b1);
	SLIM_ASSERT(out_b != in_b2);

	out_b->fSign = (in_b1->fSign == in_b2->fSign ? slim_true : slim_false);

	if (TBignum_Len(in_b1) == 1) {
		TBignum_MulQ(out_b, in_b2, TBignum_GetLSWord(in_b1));
		return;
	}
	if (TBignum_Len(in_b2) == 1) {
		TBignum_MulQ(out_b, in_b1, TBignum_GetLSWord(in_b2));
		return;
	}

    TBignumPtr_FillZero(out_b);
    result_ptr = out_ptr;

	if (TBignum_IsZero(in_b1) || TBignum_IsZero(in_b2)) {
		TBignum_SetQ(out_b, 0);
		return;
	}
	if (TBignum_IsOne(in_b1)) {
		TBignum_Cpy(out_b, in_b2);
		return;
	}
	if (TBignum_IsOne(in_b2)) {
		TBignum_Cpy(out_b, in_b1);
		return;
	}

	for (i=0; i<in_b1_len; i++) {
		w = *in_b1_ptr++;
#ifdef SLIM_CONFIG_MORESPEED
		num1_hi16 = w >> 16;
		num1_lo16 = (w & 0x0000ffffL);
#endif /* SLIM_CONFIG_MORESPEED */

		get_ptr = in_b2_ptr;
		set_ptr = result_ptr++;
		for (j=0; j<in_b2_len; j++) {
			
#ifdef SLIM_CONFIG_BIGNUM_USE_WORD64
			{
				slim_word64 w64;
				w64 = (slim_word64)(w) * (slim_word64)(*(get_ptr++));
				product_l = w64 & 0xffffffff;
				product_h = w64 >> 32;
			}
#else /* !defined(SLIM_CONFIG_BIGNUM_USE_WORD64) */
#ifdef SLIM_CONFIG_MORESPEED
			/* inline slim_bignum_mul64(&product_h, &product_l, w, *(get_ptr++)); */
			/* because w is not change in j loop */
			{
				slim_word num2;
				slim_word num2_hi16, num2_lo16;
				slim_word mid_32, mid1_32, mid2_32, mid_hi16, mid_lo16;

				num2 = *(get_ptr++);
				num2_hi16 = num2 >> 16;
				num2_lo16 = (num2 & 0x0000ffffL);

				product_h = num1_hi16 * num2_hi16;
				mid1_32 = num1_hi16 * num2_lo16;
				mid2_32 = num1_lo16 * num2_hi16;
				if (SLIM_BIGNUM64_ADD_2W_CARRY_OUT(mid_32, mid1_32, mid2_32)) {
					mid_hi16 = mid_32 >> 16;
					mid_lo16 = mid_32 << 16;
					if (SLIM_BIGNUM64_ADD_2W_CARRY_OUT(product_l, mid_lo16, (num1_lo16 * num2_lo16)))
						product_h += mid_hi16 + 0x00010001L;
					else
						product_h += mid_hi16 + 0x00010000L;
				} else {
					mid_hi16 = mid_32 >> 16;
					mid_lo16 = mid_32 << 16;
					if (SLIM_BIGNUM64_ADD_2W_CARRY_OUT(product_l, mid_lo16, (num1_lo16 * num2_lo16)))
						product_h += mid_hi16 + 1;
					else
						product_h += mid_hi16;
				}
			}
#else /* !defined(SLIM_CONFIG_MOERSPEEC) */
			slim_bignum_mul64(&product_h, &product_l, w, *(get_ptr++));
#endif /* SLIM_CONFIG_MORESPEED */
#endif /* SLIM_CONFIG_BIGNUM_USE_WORD64 */
			
			TBignumPtr_AddOffset(set_ptr, product_l);
			TBignumPtr_AddOffset(++set_ptr, product_h);
		}
    }
    TBignum_Normalize(out_b, in_b1_len + in_b2_len);
}


/*
	X = x0 + x1*b,	Y = y0 + y1*b.

	X * Y = m0 + m1*b + m2*b^2
	m0 = x0 * y0, m1 = (x0 + x1)(y0 + y1) - m0 - m2, m2 = x1 * y1
*/
static void
TBignum_Split(TBignum *out_hi, TBignum *out_lo, TBignum *in_bn, slim_word in_len)
{
	SLIM_ASSERT(TBignum_Ptr(out_lo) == slim_nil);
	TBignum_Ptr(out_lo) = TBignum_Ptr(in_bn);

	TBignum_Sign(out_hi) = TBignum_Sign(out_lo) = TBignum_Sign(in_bn);

	if (TBignum_Len(in_bn) <= in_len) {
		SLIM_ASSERT(TBignum_Ptr(out_hi) != slim_nil);
		TBignum_Sign(out_hi) = slim_true;
		TBignum_SetQ(out_hi, 0);
		TBignum_Len(out_lo) = TBignum_Len(in_bn);
	}
	else {
		TBignum_Ptr(out_hi) = TBignum_WordPtr(in_bn, in_len);
		TBignum_Len(out_hi) = TBignum_Len(in_bn) - in_len;
		TBignum_Len(out_lo) = in_len;
	}
}


slim_int
TBignum_MulKO(TBignum *out_b, TBignum *in_b1, TBignum *in_b2)
{
	TBignum *m1 = slim_nil;
	TBignum *m2 = slim_nil;
	TBignum *add_b1 = slim_nil, *add_b2 = slim_nil;

	TBignum b1_hi, b1_lo, b2_hi, b2_lo;
	slim_word b1_hi_buf[1], b2_hi_buf[1];

	slim_int result = SLIM_BIGNUM_E_NOMEM;

	slim_word len;

	len = SLIM_MAX(TBignum_Len(in_b1), TBignum_Len(in_b2));
	if (len <= 2) {
		TBignum_Mul(out_b, in_b1, in_b2);
		return SLIM_BIGNUM_E_OK;
	}

	out_b->fSign = (in_b1->fSign == in_b2->fSign ? slim_true : slim_false);

	if (TBignum_IsZero(in_b1) || TBignum_IsZero(in_b2)) {
		TBignum_SetQ(out_b, 0);
		return SLIM_BIGNUM_E_OK;
	}
	if (TBignum_IsOne(in_b1)) {
		TBignum_Cpy(out_b, in_b2);
		return SLIM_BIGNUM_E_OK;
	}
	if (TBignum_IsOne(in_b2)) {
		TBignum_Cpy(out_b, in_b1);
		return SLIM_BIGNUM_E_OK;
	}

	m1 = TBignum_Malloc(2*len+1);
	if (!m1)
		goto end;
	m2 = TBignum_Malloc(2*len+1);
	if (!m2)
		goto end;

	len = (len + 1) / 2;

	add_b1 = TBignum_Malloc(len+2);
	if (!add_b1)
		goto end;
	add_b2 = TBignum_Malloc(len+2);
	if (!add_b2)
		goto end;

	TBignum_Initialize(&b1_hi, b1_hi_buf, 1);
	TBignum_Initialize(&b1_lo, slim_nil, 0);
	TBignum_Initialize(&b2_hi, b2_hi_buf, 1);
	TBignum_Initialize(&b2_lo, slim_nil, 0);

	TBignum_Split(&b1_hi, &b1_lo, in_b1, len);
	TBignum_Split(&b2_hi, &b2_lo, in_b2, len);

	TBignum_Add3(add_b1, &b1_hi, &b1_lo);
	TBignum_Add3(add_b2, &b2_hi, &b2_lo);

	TBignum_Mul(out_b, &b1_lo, &b2_lo);
	TBignum_Mul(m1, add_b1, add_b2);
	TBignum_Mul(m2, &b1_hi, &b2_hi);

	TBignum_Sub(m1, out_b);
	TBignum_Sub(m1, m2);
	TBignum_LShiftWord(m1, len);
	TBignum_LShiftWord(m2, 2*len);

	TBignum_Add(out_b, m1);
	TBignum_Add(out_b, m2);

	TBignum_Finalize(&b1_hi);
	TBignum_Finalize(&b1_lo);
	TBignum_Finalize(&b2_hi);
	TBignum_Finalize(&b2_lo);

	result = SLIM_BIGNUM_E_OK;
end:
	if (m1)		TBignum_Free(m1);
	if (m2)		TBignum_Free(m2);
	if (add_b1)	TBignum_Free(add_b1);
	if (add_b2)	TBignum_Free(add_b2);

	return result;
}


/*
	(out_bn == in_b) is allowed.
	Required "TBignum_MaxLen(out_bn) >= TBignum_Len(in_b) + 1".
	in_val >= 0.
*/
void
TBignum_MulQ(TBignum *out_bn, TBignum *in_b, slim_word in_val)
{
	slim_word in_len;

    slim_word product_h, product_l, prev_h;
    slim_word *set_ptr, *get_ptr;
	slim_word i;

#ifdef SLIM_CONFIG_MORESPEED
	slim_word num1_hi16;
	slim_word num1_lo16;
#endif /* SLIM_CONFIG_MORESPEED */

#ifdef SLIM_CONFIG_MORESPEED
	num1_hi16= in_val >> 16;
	num1_lo16 = (in_val & 0x0000ffffL);
#endif /* SLIM_CONFIG_MORESPEED */

	/* special case */
	if (in_val == 0) {
		TBignum_SetQ(out_bn, 0);
		return;
	}
	if (in_val == 1) {
		if (out_bn != in_b)
			TBignum_Cpy(out_bn, in_b);
		return;
	}

	product_h = 0;
	in_len    = TBignum_Len(in_b);
	get_ptr   = TBignum_Ptr(in_b);
	set_ptr   = TBignum_Ptr(out_bn);

	for (i=0; i<in_len; i++) {
		prev_h = product_h;

#ifdef SLIM_CONFIG_BIGNUM_USE_WORD64
		{
			slim_word64 w64;
			w64 = (slim_word64)(in_val) * (slim_word64)(*(get_ptr++));
			w64 += (slim_word64)(prev_h);
			product_l = w64 & 0xffffffff;
			product_h = w64 >> 32;
		}
#else /* !defined(SLIM_CONFIG_BIGNUM_USE_WORD64) */
#ifdef SLIM_CONFIG_MORESPEED
		/* inline slim_bignum_mul64(&product_h, &product_l, in_val, *(get_ptr++)); */
		/* because in_val is not change in j loop */
		{
			slim_word num2;
			slim_word num2_hi16, num2_lo16;
			slim_word mid_32, mid1_32, mid2_32, mid_hi16, mid_lo16;

			num2 = *(get_ptr++);
			num2_hi16 = num2 >> 16;
			num2_lo16 = (num2 & 0x0000ffffL);

			product_h = num1_hi16 * num2_hi16;
			mid1_32 = num1_hi16 * num2_lo16;
			mid2_32 = num1_lo16 * num2_hi16;
			if (SLIM_BIGNUM64_ADD_2W_CARRY_OUT(mid_32, mid1_32, mid2_32)) {
				mid_hi16 = mid_32 >> 16;
				mid_lo16 = mid_32 << 16;
				if (SLIM_BIGNUM64_ADD_2W_CARRY_OUT(product_l, mid_lo16, (num1_lo16 * num2_lo16)))
					product_h += mid_hi16 + 0x00010001L;
				else
					product_h += mid_hi16 + 0x00010000L;
			} else {
				mid_hi16 = mid_32 >> 16;
				mid_lo16 = mid_32 << 16;
				if (SLIM_BIGNUM64_ADD_2W_CARRY_OUT(product_l, mid_lo16, (num1_lo16 * num2_lo16)))
					product_h += mid_hi16 + 1;
				else
					product_h += mid_hi16;
			}
		}
#else /* !defined(SLIM_CONFIG_MOERSPEED) */
		slim_bignum_mul64(&product_h, &product_l, in_val, *(get_ptr++));
#endif /* SLIM_CONFIG_MORESPEED */
		/* inline slim_bignum_add64(&product_h, &product_l, product_h, product_l, 0, prev_h); */
		/* DO NOT call SLIM_BIGNUM64_ADD_2W_CARRY_OUT(product_l, product_l, prev_h) because of side effect of macro */
		product_h += SLIM_BIGNUM64_ADD_2W_CARRY_OUT(product_l, prev_h, product_l);
#endif /* SLIM_CONFIG_BIGNUM_USE_WORD64 */

		*(set_ptr++) = product_l;
    }
	*(set_ptr++) = product_h;
    TBignum_Normalize(out_bn, in_len + 1);
}


/*
	(out_b != in_b)
	Required "TBignum_MaxLen(out_b) >= TBignum_Len(in_b) * 2".
*/
void
TBignum_Square(TBignum *out_b, TBignum *in_b)
{
	slim_word *out_ptr;
	slim_word *in_ptr;
	slim_word in_len;
	slim_word product_h, product_l;
    slim_word *set_ptr, *nd_set_ptr, *nd_get_ptr;
	slim_word i, j;
	slim_word w;

#ifdef SLIM_CONFIG_MORESPEED
	slim_word num1_hi16;
	slim_word num1_lo16;
#endif /* SLIM_CONFIG_MORESPEED */

	out_ptr = TBignum_Ptr(out_b);
	in_ptr = TBignum_Ptr(in_b);
	in_len = TBignum_Len(in_b);

	SLIM_ASSERT(out_b != in_b);
    
	TBignumPtr_FillZero(out_b);

	set_ptr = out_ptr;
	for (i=0; i<in_len; i++) {
		w = *in_ptr++;

#ifdef SLIM_CONFIG_MORESPEED
		num1_hi16 = w >> 16;
		num1_lo16 = (w & 0x0000ffffL);
#endif /* SLIM_CONFIG_MORESPEED */

		/* diagonal */
		
#ifdef SLIM_CONFIG_BIGNUM_USE_WORD64
		{
			slim_word64 w64;
			w64 = (slim_word64)(w) * (slim_word64)(w);
			product_l = w64 & 0xffffffff;
			product_h = w64 >> 32;
		}
#else /* !defined(SLIM_CONFIG_BIGNUM_USE_WORD64) */
#ifdef SLIM_CONFIG_MORESPEED
		/* inline slim_bignum_square64(&product_h, &product_l, w); */
		/* because w is not change in j loop */
		{
			slim_word mid_32, mid_hi16, mid_lo16;

			if (num1_hi16) {
				/* in_num > 16bit */
				mid_32 = num1_hi16 * num1_lo16;
				mid_hi16 = mid_32 >> 15;	/* shift << 1 ( *=2) then >> 16 */
				mid_lo16 = mid_32 << 17;	/* shift << 1 ( *=2) then << 16 */
				if (SLIM_BIGNUM64_ADD_2W_CARRY_OUT(product_l, mid_lo16, (num1_lo16 * num1_lo16)))
					product_h = mid_hi16 + (num1_hi16 * num1_hi16) + 1;
				else
					product_h = mid_hi16 + (num1_hi16 * num1_hi16);
			} else {
				/* in_num <= 16bit */
				product_h = 0;
				product_l = num1_lo16 * num1_lo16;
			}
		}
#else /* !defined(SLIM_CONFIG_MOERSPEED) */
		slim_bignum_square64(&product_h, &product_l, w);
#endif /* SLIM_CONFIG_MORESPEED */
#endif /* SLIM_CONFIG_BIGNUM_USE_WORD64 */
		
		TBignumPtr_AddOffset(set_ptr, product_l);
		TBignumPtr_AddOffset(set_ptr+1, product_h);
		
		/* non-diagonal */
		nd_get_ptr = in_ptr;
		nd_set_ptr = set_ptr+1;
		for (j=i+1; j<in_len; j++) {
			
#ifdef SLIM_CONFIG_BIGNUM_USE_WORD64
			{
				slim_word64 w64;
				w64 = (slim_word64)(w) * (slim_word64)(*(nd_get_ptr++));
				product_l = w64 & 0xffffffff;
				product_h = w64 >> 32;
			}
#else /* !defined(SLIM_CONFIG_BIGNUM_USE_WORD64) */
#ifdef SLIM_CONFIG_MORESPEED
			/* inline slim_bignum_mul64(&product_h, &product_l, w, *(nd_get_ptr++)); */
			/* because w is not change in j loop */
			{
				slim_word num2;
				slim_word num2_hi16, num2_lo16;
				slim_word mid_32, mid1_32, mid2_32, mid_hi16, mid_lo16;

				num2 = *(nd_get_ptr++);
				num2_hi16 = num2 >> 16;
				num2_lo16 = (num2 & 0x0000ffffL);

				product_h = num1_hi16 * num2_hi16;
				mid1_32 = num1_hi16 * num2_lo16;
				mid2_32 = num1_lo16 * num2_hi16;
				if (SLIM_BIGNUM64_ADD_2W_CARRY_OUT(mid_32, mid1_32, mid2_32)) {
					mid_hi16 = mid_32 >> 16;
					mid_lo16 = mid_32 << 16;
					if (SLIM_BIGNUM64_ADD_2W_CARRY_OUT(product_l, mid_lo16, (num1_lo16 * num2_lo16)))
						product_h += mid_hi16 + 0x00010001L;
					else
						product_h += mid_hi16 + 0x00010000L;
				} else {
					mid_hi16 = mid_32 >> 16;
					mid_lo16 = mid_32 << 16;
					if (SLIM_BIGNUM64_ADD_2W_CARRY_OUT(product_l, mid_lo16, (num1_lo16 * num2_lo16)))
						product_h += mid_hi16 + 1;
					else
						product_h += mid_hi16;
				}
			}
#else /* !defined(SLIM_CONFIG_MOERSPEED) */
			slim_bignum_mul64(&product_h, &product_l, w, *(nd_get_ptr++));
#endif /* SLIM_CONFIG_MORESPEED */
#endif /* SLIM_CONFIG_BIGNUM_USE_WORD64 */
			
			/* left shift by 1 (= *2) */
			if (product_h & 0x80000000L)
				TBignumPtr_AddOffset(nd_set_ptr+2, 1);
			TBignumPtr_AddOffset(nd_set_ptr, product_l << 1);
			TBignumPtr_AddOffset(++nd_set_ptr, (product_h << 1) + (product_l >> 31));
		}
		set_ptr += 2;
    }
    TBignum_Normalize(out_b, in_len*2);
	out_b->fSign = slim_true;
}


/*
	(out_bn == in_b) is allowed.
	Required "TBignum_MaxLen(out_bn) >= TBignum_Len(in_b) + offset_outside + 1".
*/
void
TBignum_LShift2(TBignum *out_bn, TBignum *in_b, slim_word in_offset)
{
    slim_word offset_inside, offset_inside_32, offset_outside;
    slim_word *get_ptr, *set_ptr;
    slim_word i, x;
    slim_int len;

    offset_inside  = SLIM_POSITIVE_MOD_P2(in_offset, 32);
    offset_outside = in_offset >> 5; /* /32 */

    if (offset_inside == 0) {
		TBignum_LShiftWord2(out_bn, in_b, offset_outside);
		return;
	}

	len = TBignum_Len(in_b);
    get_ptr = TBignum_Ptr(in_b) + len - 1;
    set_ptr = TBignum_Ptr(out_bn) + len + offset_outside - 1;
	offset_inside_32 = 32 - offset_inside;

	*(set_ptr+1) = 0;
	for (i=0; i<len; i++) {
		x = *(get_ptr--);
		*(set_ptr+1) += (x >> offset_inside_32);
		*(set_ptr--) = (x << offset_inside);
    }
	for (i=0; i<offset_outside; i++)
		*(set_ptr--) = 0;
    TBignum_Normalize(out_bn, len + offset_outside + 1);
}


/*
	(out_bn == in_b) is allowed.
	Required "TBignum_MaxLen(out_bn) >= TBignum_Len(in_b) - offset_outside".
*/
void
TBignum_RShift2(TBignum *out_bn, TBignum *in_b, slim_word in_offset)
{
	slim_int  len;
	slim_word i;
	slim_word offset_inside, offset_outside;

	offset_inside  = SLIM_POSITIVE_MOD_P2(in_offset, 32);
    offset_outside = in_offset >> 5; /* /32 */

	if (offset_inside == 0) {
		TBignum_RShiftWord2(out_bn, in_b, offset_outside);
		return;
	}

	len = TBignum_Len(in_b) - offset_outside;
	if (len > 0) {
		slim_word *set_ptr;
		slim_word *get_ptr;
		slim_word offset_inside_32;

		set_ptr = TBignum_Ptr(out_bn);
		get_ptr = TBignum_Ptr(in_b) + offset_outside;
		offset_inside_32 = 32 - offset_inside;

		*(get_ptr+len) = 0;
		for (i=0; i<len; i++) {
			*(set_ptr) = (*(get_ptr++) >> offset_inside);
			*(set_ptr++) += (*(get_ptr) << offset_inside_32);
		}
		TBignum_Normalize(out_bn, len);
	}
	else
		TBignum_SetQ(out_bn, 0);
}


/*
	argument offset is word count --- not bit offset
	(out_bn == in_b) is allowed.
	Required "TBignum_MaxLen(out_bn) >= TBignum_Len(in_b) + in_offset".
*/
void
TBignum_LShiftWord2(TBignum *out_bn, TBignum *in_b, slim_word in_offset)
{
	slim_word *out_ptr, *out_len;
	slim_word *in_ptr, in_len;

	if ((in_offset == 0) && (out_bn == in_b))
		return;

	if (TBignum_IsZero(in_b)) {
		TBignum_SetQ(out_bn, 0);
		return;
	}

	out_len = &TBignum_Len(out_bn);
	in_len  =  TBignum_Len(in_b);
	
	/* most siginificant word is copied first (do not overwrite, if specified same bignum) */
    *out_len = in_len + in_offset;
	out_ptr = TBignum_Ptr(out_bn) + *out_len - 1;
	in_ptr  = TBignum_Ptr(in_b)  + in_len   - 1;
    while (in_len--)
		*(out_ptr--) = *(in_ptr--);
    while (in_offset--)
		*(out_ptr--) = 0;
}


/*
	argument offset is word count --- not bit offset
	(out_bn == in_b) is allowed.
	Required "TBignum_MaxLen(out_bn) >= TBignum_Len(in_b)".
*/
void
TBignum_RShiftWord2(TBignum *out_bn, TBignum *in_b, slim_word in_offset)
{
	slim_int cp_len;

	if ((in_offset == 0) && (out_bn == in_b))
		return;
	
	/* most siginificant word is copied first (do not overwrite, if specified same bignum) */
	cp_len = TBignum_Len(in_b) - in_offset;
	if (cp_len > 0) {
		slim_word *out_ptr;
		slim_word *in_ptr;

		out_ptr = TBignum_Ptr(out_bn);
		in_ptr = TBignum_Ptr(in_b);
		in_ptr += in_offset;
		TBignum_Len(out_bn) = cp_len;
		while (cp_len--)
			*(out_ptr++) = *(in_ptr++);
	}
	else
		TBignum_SetQ(out_bn, 0);
}
