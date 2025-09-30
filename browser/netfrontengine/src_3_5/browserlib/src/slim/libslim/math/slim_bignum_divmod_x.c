/*
	slim_bignum_divmod_x.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>


/*========
	API
 ========*/
/* in_bn == out_q is allowed */
slim_int
TBignum_DivQ(TBignum *out_q, TBignum *in_bn, slim_word in_mod)
{
	slim_word dummy;
	return TBignum_DivModQ(out_q, &dummy, in_bn, in_mod);
}


slim_int
TBignum_GCD(TBignum *out_gcd, TBignum *in_bn1, TBignum *in_bn2)
{
	slim_int result = SLIM_BIGNUM_E_NOMEM;
	TBignum *c = slim_nil, *d = slim_nil, *r = slim_nil;
	TBignum *t;
	slim_word len;

	len = SLIM_MAX(TBignum_Len(in_bn1), TBignum_Len(in_bn2));

	SLIM_ASSERT(TBignum_MaxLen(out_gcd) >= TBignum_Len(in_bn1) + 1);
	SLIM_ASSERT(TBignum_MaxLen(out_gcd) >= TBignum_Len(in_bn2) + 1);
	SLIM_ASSERT(TBignum_IsPositive(in_bn1));
	SLIM_ASSERT(TBignum_IsPositive(in_bn2));

	if (TBignum_IsZero(in_bn1) || TBignum_IsZero(in_bn2))
		return SLIM_BIGNUM_E_DIV_BY_ZERO;
	if (TBignum_Cmp(in_bn1, in_bn2) == 0) {
		TBignum_Cpy(out_gcd, in_bn1);
		return SLIM_BIGNUM_E_OK;
	}

	c = TBignum_Malloc(len*2+3);	if (c == slim_nil)	goto end;
	d = TBignum_Malloc(len*2+3);	if (d == slim_nil)	goto end;
	r = TBignum_Malloc(len*2+3);	if (r == slim_nil)	goto end;

	TBignum_Cpy(c, in_bn1);
	TBignum_Cpy(d, in_bn2);

	for (;;) {
		result = TBignum_Mod(r, c, d);
		if (result != SLIM_BIGNUM_E_OK)	goto end;
		if (TBignum_IsZero(r))	break;
		t = c;
		c = d;
		d = r;
		r = t;
	}

	TBignum_Cpy(out_gcd, d);
	result = slim_true;

end:
	if (c)	TBignum_Free(c);
	if (d)	TBignum_Free(d);
	if (r)	TBignum_Free(r);

	return result;
}


/*
	We use the extended euclidean algorithm.
*/
slim_int
TBignum_InvMod(TBignum *out_inv, TBignum *in_bn, TBignum *in_mod)
{
	slim_int result = SLIM_BIGNUM_E_NOMEM;

	TBignum *c = slim_nil, *d = slim_nil;
	TBignum *q = slim_nil, *r = slim_nil;
	TBignum *u = slim_nil, *x = slim_nil;
	TBignum *t;

	slim_word len;

	len = SLIM_MAX(TBignum_Len(in_bn), TBignum_Len(in_mod));

	c = TBignum_Malloc(len*2+3);	if (c == slim_nil)	goto end;
	d = TBignum_Malloc(len*2+3);	if (d == slim_nil)	goto end;
	q = TBignum_Malloc(len*2+3);	if (q == slim_nil)	goto end;
	r = TBignum_Malloc(len*2+3);	if (r == slim_nil)	goto end;
	u = TBignum_Malloc(len*2+3);	if (u == slim_nil)	goto end;
	x = TBignum_Malloc(len*2+3);	if (x == slim_nil)	goto end;

	TBignum_Cpy(c, in_bn);
	TBignum_Cpy(d, in_mod);
	TBignum_SetQ(u, 1);
	TBignum_SetQ(x, 0);

	while (!TBignum_IsZero(d)) {
		result = TBignum_DivMod(q, r, c, d);
		if (result != SLIM_BIGNUM_E_OK)	goto end;
		t = c;
		c = d;
		d = r;
		TBignum_MulKO(t, q, x);
		TBignum_Sub3(t, u, t);
		r = u;
		u = x;
		x = t;
	}

	if (!TBignum_IsPositive(u))
		TBignum_Add(u, in_mod);

	SLIM_ASSERT(TBignum_IsPositive(u));
	if (TBignum_IsOne(c))
		TBignum_Cpy(out_inv, u);
	else {
		SLIM_DP(("TBignum_InverseMod() : fail to calc"));
		result = SLIM_BIGNUM_E_GENERIC;
		goto end;
	}

end:
	if (c)	TBignum_Free(c);
	if (d)	TBignum_Free(d);
	if (q)	TBignum_Free(q);
	if (r)	TBignum_Free(r);
	if (u)	TBignum_Free(u);
	if (x)	TBignum_Free(x);

	return result;
}
