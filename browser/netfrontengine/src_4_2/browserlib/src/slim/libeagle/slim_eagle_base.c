/*
	slim_eagle_base.c
	Copyright(c) 2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libeagle.h>

#ifdef SLIM_CONFIG_USE_EAGLE

#include "slim_eagle_base_fxp_sqrt.inl"

/*
 * SLIM_E_OK < SLIM_E_IOSLEEP < SLIM_E_WOULDBLOCK < SLIM_E_*
 */ 
slim_int
slim_eagle_compute_ret(slim_int in_cur_ret, slim_int in_new_ret)
{
	slim_int ret;

	switch (in_cur_ret) {
	case SLIM_E_OK:
		ret = in_new_ret;
		break;
	case SLIM_E_IOSLEEP:
		switch (in_new_ret) {
		case SLIM_E_OK:
			ret = in_cur_ret;
			break;
		default:
			ret = in_new_ret;
			break;
		}
		break;
	case SLIM_E_WOULDBLOCK:
		switch (in_new_ret) {
		case SLIM_E_OK:
		case SLIM_E_IOSLEEP:
			ret = in_cur_ret;
			break;
		default:
			ret = in_new_ret;
			break;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		ret = in_cur_ret;
		break;
	}

	return ret;
}

SLIM_ROM slim_fxp cSlim_fxp_zero = { 0 };
SLIM_ROM slim_fxp cSlim_fxp_one = { SLIM_FXP_PREC };
SLIM_ROM slim_fxp cSlim_fxp_max = { SLIM_INT_MAX  };
SLIM_ROM slim_fxp cSlim_fxp_min = { SLIM_INT_MIN  };
SLIM_ROM slim_fxp cSlim_fxp_epsilon   = { 4 };
SLIM_ROM slim_fxp cSlim_fxp_least_bit = { 1 };
SLIM_ROM slim_fxp cSlim_fxp_safe_to_div         = { SLIM_INT_MAX/256 };
SLIM_ROM slim_fxp cSlim_fxp_safe_to_square      = { SLIM_SHORT_MAX };
SLIM_ROM slim_fxp cSlim_fxp_safe_to_square_safe = { 524288 /* 2**19 */ };

SLIM_ROM slim_fxp_h cSlim_fxp_h_zero = { 0 };
SLIM_ROM slim_fxp_h cSlim_fxp_h_one  = { SLIM_FXP_H_PREC };
SLIM_ROM slim_fxp_h cSlim_fxp_h_max  = { SLIM_INT_MAX  };
SLIM_ROM slim_fxp_h cSlim_fxp_h_epsilon      = { 4 };
SLIM_ROM slim_fxp_h cSlim_fxp_h_safe_to_div  = { SLIM_SHORT_MAX };

SLIM_ROM slim_fxp_d cSlim_fxp_d_zero = { 0, 0 };
SLIM_ROM slim_fxp_d cSlim_fxp_d_one  = { 0, SLIM_FXP_PREC };
SLIM_ROM slim_fxp_d cSlim_fxp_d_max  = { SLIM_INT_MAX, SLIM_WORD_MAX };
SLIM_ROM slim_fxp_d cSlim_fxp_d_safe = { 0, 0 }; /* not yet set */
SLIM_ROM slim_fxp_d cSlim_fxp_d_epsilon   = { 0, 4 };
SLIM_ROM slim_fxp_d cSlim_fxp_d_least_bit = { 0, 1 };


slim_bool
slim_fxp_equals_err_x(slim_fxp in_x, slim_fxp in_y, slim_fxp in_err)
{
	slim_fxp diff;
	SLIM_FXP_SUB(diff, in_x, in_y);
	return SLIM_FXP_ABS_LT(diff, in_err);
}

slim_bool
slim_fxp_safe_to_mul_x(slim_fxp in_x, slim_fxp in_y)
{
	slim_word xl, yl, xh, yh;
	slim_word xlyh, xhyl, xhyh;

	xl = ((slim_word)SLIM_ABS(in_x.n) &  0xffff);
	xh = ((slim_word)SLIM_ABS(in_x.n) >> 16);
	yl = ((slim_word)SLIM_ABS(in_y.n) &  0xffff);
	yh = ((slim_word)SLIM_ABS(in_y.n) >> 16);

	xlyh = xl*yh;
	xhyl = xh*yl;
	xhyh = xh*yh;

	return ((xlyh+xhyl) < SLIM_SHORT_MAX) && (0 == xhyh);
}

slim_bool
slim_fxp_safe_to_mul_safe_x(slim_fxp in_x, slim_fxp in_y)
{
	slim_word xh, yh;
	slim_word h;

	xh = ((slim_word)SLIM_ABS(in_x.n) >> 16);
	yh = ((slim_word)SLIM_ABS(in_y.n) >> 16);
	h  = xh*yh;

	return 0x7f < h;
}

void
slim_fxp_mul_check_x(slim_fxp* out_x, slim_fxp in_a, slim_fxp in_b)
{
	if (!SLIM_FXP_SAFE_TO_MUL(in_a, in_b)) {
		SLIM_DP( ("slim_fxp_mul_check_x: Detect Overflow!") );
	}

	out_x->n = (in_a.n*in_b.n)/SLIM_FXP_PREC;
}

void
slim_fxp_div_check_x(slim_fxp* out_x, slim_fxp in_a, slim_fxp in_b)
{
	if (!SLIM_FXP_SAFE_TO_DIV(in_a)) {
		SLIM_DP( ("slim_fxp_div_check_overflow_x: Detect Overflow!") );
	}

	out_x->n = (in_a.n*SLIM_FXP_PREC)/in_b.n;
}

void
slim_fxp_muldiv_check_x(slim_fxp* out_x, slim_fxp in_a, slim_fxp in_b, slim_fxp in_c)
{
	SLIM_ASSERT(0 != in_c.n);

	if (!SLIM_FXP_SAFE_TO_MUL(in_a, in_b)) {
		SLIM_DP( ("slim_fxp_mul_check_overflow_x: Detect Overflow!") );
	}

	out_x->n = (in_a.n*in_b.n)/in_c.n;
}

void
slim_fxp_mul_safe_x(slim_fxp* out_x, slim_fxp in_a, slim_fxp in_b)
{
	slim_int sign;
	slim_word ah, bh, al, bl, h, m, l; 
	
	sign = 1;

	if (in_a.n < 0) {
		in_a.n = -in_a.n;
		sign *= -1;
	}
	if (in_b.n < 0) {
		in_b.n = -in_b.n;
		sign *= -1;
	}

	ah = (slim_word)(in_a.n >> 16);
	al = (slim_word)(in_a.n  & 0xffff);
	bh = (slim_word)(in_b.n >> 16);
	bl = (slim_word)(in_b.n  & 0xffff);

	h = ah*bh;
	l = al*bl;
	m = ah*bl + al*bh;

#ifdef SLIM_CONFIG_DEBUG
	if (0x7f < h) {
		SLIM_DP( ("slim_fxp_mul_safe_x: Detect Overflow!") );
	}
#endif

	out_x->n =  sign*((h << 24) + (m << 8) + (l >> 8));
}

void 
slim_fxp_div_safe_x(slim_fxp* out_x, slim_fxp in_a, slim_fxp in_b)
{
	/*
	 * hibit : divide, then shift
	 * lobit : shift, then divide
	 */
	slim_int sign;
	slim_word ah, al, div, mod;
	
	sign = 1;

	if (in_a.n < 0) {
		in_a.n = -in_a.n;
		sign *= -1;
	}
	if (in_b.n < 0) {
		in_b.n = -in_b.n;
		sign *= -1;
	}

	if (0x000fffff < in_b.n) { 
		/* can ignore fractional part at division with large number */
		slim_fxp x;
		SLIM_FXP_IDIV(x, in_a, SLIM_FXP_INT(in_b));
		SLIM_FXP_IMUL(*out_x, x, sign);
		return;
	}

	ah  = (slim_word)((in_a.n & 0xfff00000));
	div = (slim_word)(ah/in_b.n);
	mod = (slim_word)(ah%in_b.n);

	SLIM_ASSERT(mod < 0x000fffff);

	al  = ((slim_word)(in_a.n & 0x000fffff));
	al += mod;
	al  = al << 8;

#ifdef SLIM_CONFIG_DEBUG
	if (div & 0xff000000) {
		SLIM_DP( ("slim_fxp_div_safe_x: Detect Overflow!") );
	}
#endif

	out_x->n =  sign*((div << 8) + (al/in_b.n));
}

#define SLIM_FXP_DIV_ADAPTIVE(ret, x, y) (SLIM_FXP_SAFE_TO_DIV(x) ? SLIM_FXP_DIV(ret, x, y) : SLIM_FXP_DIV_SAFE(ret, x, y))


void
slim_fxp_sqrt_x(slim_fxp* out_x, slim_fxp in_a, slim_fxp in_error)
{
	slim_fxp x, r, diff;

#ifdef SLIM_CONFIG_DEBUG
	if (SLIM_FXP_LT(in_a, cSlim_fxp_zero)) {
		SLIM_ASSERT(slim_false);
		SLIM_FXP_SET(*out_x, cSlim_fxp_zero);
		return;
	}/*if*/
#endif/*SLIM_CONFIG_DEBUG*/

	if (SLIM_FXP_LE(in_a, cSlim_fxp_sqrt_small_limit)) {
		SLIM_FXP_SQRT_SMALL(*out_x, in_a);
		return;
	}

	SLIM_FXP_SET(x,    in_a);
	SLIM_FXP_SET(r,    in_a);
	SLIM_FXP_SET(diff, cSlim_fxp_max);

	do {
		slim_fxp d, x_r, r_x_r;

		if (SLIM_FXP_EQL(r, cSlim_fxp_zero)) { break; }

		/* r = (r + x/r)/2 */
		if (SLIM_FXP_SAFE_TO_DIV(x)) {
			SLIM_FXP_DIV(x_r, x, r);
		} else {
			SLIM_FXP_DIV_SAFE(x_r, x, r);
		}

		SLIM_FXP_ADD(r_x_r, r, x_r);
		SLIM_FXP_IDIV(r, r_x_r, 2);

		/* error measurement */
		SLIM_FXP_SUB(d, x_r, r);
		SLIM_FXP_ABS(d, d);
		if (SLIM_FXP_LT(d, diff)) {
			SLIM_FXP_SET(diff, d);
		} else {
			break; /* caught numerical error */
		}/*else*/
	} while (SLIM_FXP_LT(in_error, diff));

	SLIM_FXP_SET(*out_x, r);
}

void
slim_fxp_h_mul_x(slim_fxp_h* out_x, slim_fxp_h in_a, slim_fxp_h in_b)
{
	slim_int sign;
	slim_word ah, bh, al, bl, h, m, l; 
	
	sign = 1;

	if (in_a.h < 0) {
		in_a.h = -in_a.h;
		sign *= -1;
	}
	if (in_b.h < 0) {
		in_b.h = -in_b.h;
		sign *= -1;
	}

	ah = (slim_word)(in_a.h >> 16);
	al = (slim_word)(in_a.h  & 0xffff);
	bh = (slim_word)(in_b.h >> 16);
	bl = (slim_word)(in_b.h  & 0xffff);

	h = ah*bh;
	l = al*bl;
	m = ah*bl + al*bh;

#ifdef SLIM_CONFIG_DEBUG
	if (SLIM_SHORT_MAX < h) {
		SLIM_DP( ("slim_fxp_h_mul_x: Detect Overflow!") );
	}
#endif

	out_x->h =  sign*((h << 16) + (m) + (l >> 16));
}

void
slim_fxp_h_div_x(slim_fxp_h* out_x, slim_fxp_h in_a, slim_fxp_h in_b)
{
	/*
	 * hibit : divide, then shift
	 * lobit : shift, then divide
	 */
	slim_int sign;
	slim_word ah, al, div, mod;

	sign = 1;

	if (in_a.h < 0) {
		in_a.h = -in_a.h;
		sign *= -1;
	}
	if (in_b.h < 0) {
		in_b.h = -in_b.h;
		sign *= -1;
	}

	if (0x0000ffff < in_b.h) { 
		/* can ignore fractional part at division with large number */
		slim_fxp_h x;
		SLIM_FXP_H_IDIV(x, in_a, SLIM_FXP_H_INT(in_b));
		SLIM_FXP_H_IMUL(*out_x, x, sign);
		return;
	}

	ah  = (slim_word)((in_a.h & 0xffff0000));
	div = (slim_word)(ah/in_b.h);
	mod = (slim_word)(ah%in_b.h);

	SLIM_ASSERT(mod < 0x0000ffff);

	al  = ((slim_word)(in_a.h & 0x0000ffff));
	al += mod;
	al  = al << 16;

#ifdef SLIM_CONFIG_DEBUG
	if (div & 0xffff0000) {
		SLIM_DP( ("slim_fxp_h_div_x: Detect Overflow!") );
	}
#endif

	out_x->h =  sign*((div << 16) + (al/in_b.h));
}

slim_bool
slim_fxp_h_safe_to_mul_x(slim_fxp_h in_x, slim_fxp_h in_y)
{
	SLIM_ASSERT(slim_false); /* TODO:impl */
	return slim_false;
}


/*
 * NOTE: 
 * fxp_d arithmetic implementation assumes following
 *
 * - the architecture uses 2's complement representation for interger value.
 * - conversion from signed to unsigned does simple bit-copy, with no modification
 */

void
slim_fxp_d_set_int_x(slim_fxp_d* self, slim_int in_i)
{
	self->lo = ((slim_word)SLIM_ABS(in_i))*SLIM_FXP_PREC;
	self->hi = in_i >> 24;
}

void
slim_fxp_d_set_frac_x(slim_fxp_d* self, slim_int in_numer, slim_int in_denom)
{
	slim_fxp fxp;
	SLIM_FXP_SET_FRAC(fxp, in_numer, in_denom);
	SLIM_FXP_D_SET_FXP(*self, fxp);
}

void
slim_fxp_d_neg_x(slim_fxp_d* self, slim_fxp_d in_x)
{
	self->hi = ~(in_x).hi;
	self->lo = ~(in_x).lo;
	SLIM_FXP_D_ADD(*self, *self, cSlim_fxp_d_least_bit);
}

void
slim_fxp_d_add_x(slim_fxp_d* self, slim_fxp_d in_x, slim_fxp_d in_y)
{
	/* overflow condition : limit < x + y 
	 *                   -> limit - x < y 
	 */
	self->hi = (in_x.hi + in_y.hi) + ((SLIM_WORD_MAX - in_x.lo < in_y.lo) ? 1 : 0);
	self->lo = (in_x.lo + in_y.lo);
}

void
slim_fxp_d_sub_x(slim_fxp_d* self, slim_fxp_d in_x, slim_fxp_d in_y)
{
	slim_fxp_d ny;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(&ny, 0, sizeof(slim_fxp_d));
#endif

	SLIM_FXP_D_NEG(ny, in_y); /* x - y -> x + (-y) */
	SLIM_FXP_D_ADD(*self, in_x, ny);
}

#define SLIM_WORD_EAGLE_HIBITS(x) ((x) >> 16)
#define SLIM_WORD_EAGLE_LOBITS(x) ((x)  & 0x00ffff)

struct slim_double_word_ {
	slim_word hi;
	slim_word lo;
};
typedef struct slim_double_word_ slim_double_word;

static void
slim_double_word_mul_word(slim_double_word* out, slim_word in_x, slim_word in_y)
{
	slim_word xl, yl, xh, yh, xlyl, xlyh, xhyl, xhyh, mid, s, t;

	xh  = SLIM_WORD_EAGLE_HIBITS(in_x);
	xl  = SLIM_WORD_EAGLE_LOBITS(in_x);
	yh  = SLIM_WORD_EAGLE_HIBITS(in_y);
	yl  = SLIM_WORD_EAGLE_LOBITS(in_y);
	
	xlyl = xl*yl;
	xlyh = xl*yh;
	xhyl = xh*yl;
	xhyh = xh*yh;
	
	mid = xlyh + xhyl;
	s   = mid << 16;
	t   = mid >> 16;

	out->lo = xlyl + s; 
	out->hi = xhyh + t; 
	
	if (out->lo < xlyl || out->lo < s) {
		out->hi++; /* treat overflow */
	}

}

/* x += y */
static void
slim_double_word_accum(slim_double_word* inout_x, slim_double_word in_y)
{
	/* carry condition : limit < x + y 
	 *                -> limit - x < y 
	 */
	inout_x->hi = inout_x->hi + in_y.hi + ((SLIM_WORD_MAX - inout_x->lo < in_y.lo) ? 1 : 0);
	inout_x->lo = inout_x->lo + in_y.lo;
}

static void
slim_fxp_d_mul_positive(slim_fxp_d* self, slim_fxp_d in_x, slim_fxp_d in_y)
{
	slim_double_word xlyl, xlyh, xhyl, mid;

	SLIM_ASSERT(SLIM_FXP_D_GEZ(in_x));
	SLIM_ASSERT(SLIM_FXP_D_GEZ(in_y));

	/*
	 * bit-range
	 * - xlyl :  1-64
	 * - xlyh : 32-96
	 * - xhyl : 32-96
	 * - mid  : 32-96
	 */
	slim_double_word_mul_word(&xlyl, in_x.lo, in_y.lo);
	slim_double_word_mul_word(&xlyh, in_x.lo, (slim_word)in_y.hi);
	slim_double_word_mul_word(&xhyl, (slim_word)in_x.hi, in_y.lo);

    /* mid.hi may overflow, but we can't help it neveretheless */
	mid.hi = (slim_word)(in_x.hi*in_y.hi); 
	mid.lo = xlyl.hi;
	slim_double_word_accum(&mid, xhyl);
	slim_double_word_accum(&mid, xlyh);

	self->lo = (xlyl.lo >>  8) + (mid.lo << 24);
	self->hi = (slim_int)((mid.hi << 24) + (mid.lo >> 8));
}

void
slim_fxp_d_mul_x(slim_fxp_d* self, slim_fxp_d in_x, slim_fxp_d in_y)
{
	slim_fxp_d nx, ny;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(&nx, 0, sizeof(slim_fxp_d));
	slim_memset(&ny, 0, sizeof(slim_fxp_d));
#endif

	/*
	 * wish more clever implementation...
	 */

	if (SLIM_FXP_D_GEZ(in_x)) {
		if (SLIM_FXP_D_GEZ(in_y)) {
			/* pos-pos */
			slim_fxp_d_mul_positive(self, in_x, in_y);
		} else {
			/* pos-neg */
			SLIM_FXP_D_NEG(ny, in_y);
			slim_fxp_d_mul_positive(self, in_x,   ny);
			SLIM_FXP_D_NEG(*self, *self);
		}
	} else {
		if (SLIM_FXP_D_GEZ(in_y)) {
			/* neg-pos */
			SLIM_FXP_D_NEG(nx, in_x);
			slim_fxp_d_mul_positive(self,   nx, in_y);
			SLIM_FXP_D_NEG(*self, *self);
		} else {
			SLIM_FXP_D_NEG(nx, in_x);
			SLIM_FXP_D_NEG(ny, in_y);
			slim_fxp_d_mul_positive(self,   nx,   ny);
		}
	}

}

void
slim_fxp_d_shift_x(slim_fxp_d* self, slim_fxp_d in_x, slim_int in_shift)
{
	if (0 < in_shift) { /* shift left */
		self->hi = (in_x.hi << in_shift) + (in_x.lo >> (32 - in_shift));
		self->lo =  in_x.lo << in_shift;
	} else {
		if (0 < in_x.hi) {
			self->hi = in_x.hi >> (-in_shift);
		} else {
			/* 
			 * to avoid undefined behavior with negative integer shifting.
			 * see "The C Programming Language. Second Edition." 2.9 for detail.
			 */
			slim_int h;
			h = -in_x.hi;
			h = h >> (-in_shift);
			self->hi = h;
		}
		self->lo = (in_x.lo >> (-in_shift)) + (in_x.hi << (32 - (-in_shift)));
	}
}

static void
slim_fxp_d_mul_int_positive(slim_fxp_d* self, slim_fxp_d in_x, slim_int in_iy)
{
	slim_double_word res;

	SLIM_ASSERT(SLIM_FXP_D_GEZ(in_x));
	SLIM_ASSERT(0 <= in_iy);

	/*
	 * xl*y + (xh*y << 32)
	 */
	slim_double_word_mul_word(&res, in_x.lo, in_iy);
	res.hi += in_x.hi*in_iy; /* ignore unrecoverable overflow */
	self->lo = res.lo;
	self->hi = (slim_int)res.hi;
}

void
slim_fxp_d_mul_int_x(slim_fxp_d* self, slim_fxp_d in_x, slim_int in_iy)
{
	slim_fxp_d nx;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(&nx, 0, sizeof(slim_fxp_d));
#endif

	if (SLIM_FXP_D_GEZ(in_x)) {
		if (0 < in_iy) {
			/* pos-pos */
			slim_fxp_d_mul_int_positive(self, in_x,  in_iy);
		} else {
			/* pos-neg */
			slim_fxp_d_mul_int_positive(self, in_x, -in_iy);
			SLIM_FXP_D_NEG(*self, *self);
		}
	} else {
		if (0 < in_iy) {
			/* neg-pos */
			SLIM_FXP_D_NEG(nx, in_x);
			slim_fxp_d_mul_int_positive(self, nx,  in_iy);
			SLIM_FXP_D_NEG(*self, *self);
		} else {
			SLIM_FXP_D_NEG(nx, in_x);
			slim_fxp_d_mul_int_positive(self, nx, -in_iy);
		}
	}

}

static void
slim_double_word_div_word_normalized(slim_double_word* self, slim_word in_x_hi, slim_word in_x_lo, slim_word in_y)
{
	slim_word xll, xlh, xhl, xhh, shh, shl, slh, sll, n, mod;
	
	SLIM_ASSERT(in_y <= 0xffff);

	xll = SLIM_WORD_EAGLE_LOBITS(in_x_lo);
	xlh = SLIM_WORD_EAGLE_HIBITS(in_x_lo);
	xhl = SLIM_WORD_EAGLE_LOBITS(in_x_hi);
	xhh = SLIM_WORD_EAGLE_HIBITS(in_x_hi);

	n   = xhh;
	shh = n/in_y;
	mod = n%in_y;
	n   = xhl + (mod << 16);
	shl = n/in_y;
	mod = n%in_y;
	n   = xlh + (mod << 16);
	slh = n/in_y;
	mod = n%in_y;
	n   = xll + (mod << 16);
	sll = n/in_y;
	/* mod = n%in_y; */

	self->hi = (shh << 16) + shl;
	self->lo = (slh << 16) + sll;
}

static void
slim_double_word_div_word(slim_double_word* self, slim_word in_x_hi, slim_word in_x_lo, slim_word in_y)
{
	slim_word x_hi, x_lo, y;

	/* normalize divider */
	x_hi = in_x_hi;
	x_lo = in_x_lo;
	y    = in_y;
	while (0xffff < y) {
		x_lo /= 2;
		x_lo += (x_hi%2) << 31;
		x_hi /= 2;
		y    /= 2;
	}

	slim_double_word_div_word_normalized(self, x_hi, x_lo, y);
}

static void
slim_fxp_d_div_x_positive(slim_fxp_d* self, slim_fxp_d in_x, slim_int in_y, slim_int in_shift)
{
	slim_double_word w;

	if (in_shift) {
		slim_fxp_d x;
		SLIM_FXP_D_SLA(x, in_x, in_shift); 
		slim_double_word_div_word(&w, x.hi, x.lo, in_y);
	} else {
		slim_double_word_div_word(&w, in_x.hi, in_x.lo, in_y);
	}

	self->hi = w.hi;
	self->lo = w.lo;
}


void
slim_fxp_d_div_x(slim_fxp_d* self, slim_fxp_d in_x, slim_int in_iy, slim_int in_shift)
{
	slim_fxp_d nx;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(&nx, 0, sizeof(slim_fxp_d));
#endif

	if (SLIM_FXP_D_GEZ(in_x)) {
		if (0 < in_iy) {
			/* pos-pos */
			slim_fxp_d_div_x_positive(self, in_x,  in_iy, in_shift);
		} else {
			/* pos-neg */
			slim_fxp_d_div_x_positive(self, in_x, -in_iy, in_shift);
			SLIM_FXP_D_NEG(*self, *self);
		}
	} else {
		if (0 < in_iy) {
			/* neg-pos */
			SLIM_FXP_D_NEG(nx, in_x);
			slim_fxp_d_div_x_positive(self,   nx,  in_iy, in_shift);
			SLIM_FXP_D_NEG(*self, *self);
		} else {
			SLIM_FXP_D_NEG(nx, in_x);
			slim_fxp_d_div_x_positive(self,   nx, -in_iy, in_shift);
		}
	}

}

void
slim_fxp_imuldiv_safe_x(slim_fxp* self, slim_fxp in_x, slim_int in_iy, slim_int in_iz)
{
	slim_fxp_d d;

	SLIM_FXP_D_SET_FXP(d, in_x);
	SLIM_FXP_D_IMUL(d, d, in_iy);
	SLIM_FXP_D_IDIV(d, d, in_iz);
	SLIM_FXP_D_FXP(d, *self);
}

void
slim_fxp_muldiv_safe_x(slim_fxp* self, slim_fxp in_x, slim_fxp in_y, slim_fxp in_z)
{
#if 0
	slim_fxp_d d, dx, dy;
	SLIM_FXP_D_SET_FXP(dx, in_x);
	SLIM_FXP_D_SET_FXP(dy, in_y);
	SLIM_FXP_D_MUL(d, dx, dy);
	SLIM_FXP_D_FDIV(d, d, in_z);
	SLIM_FXP_D_FXP(d, *self);
#else
	slim_fxp_imuldiv_safe_x(self, in_x, in_y.n, in_z.n);
#endif
}


/* 
 * TFXPTransform implementation
 */
void
TFXPTransform_SetX_Checked(TFXPTransform* self, slim_int in_i, slim_int in_j, slim_fxp_h in_x)
{
	SLIM_ASSERT(0 <= in_i && in_i < 2);
	SLIM_ASSERT(0 <= in_j && in_j < 3);
	TFXPTransform_SetX_Direct(self, in_i, in_j, in_x);
}

void
TFXPTransform_GetX_Checked(TFXPTransform* self, slim_int in_i, slim_int in_j, slim_fxp_h* in_x)
{
	SLIM_ASSERT(0 <= in_i && in_i < 2);
	SLIM_ASSERT(0 <= in_j && in_j < 3);
	TFXPTransform_GetX_Direct(self, in_i, in_j, in_x);
}

void
TFXPTransform_SetFXPX_Checked(TFXPTransform* self, slim_int in_i, slim_int in_j, slim_fxp in_x)
{
	SLIM_ASSERT(0 <= in_i && in_i < 2);
	SLIM_ASSERT(0 <= in_j && in_j < 3);
	TFXPTransform_SetFXPX_Direct(self, in_i, in_j, in_x);
}

void
TFXPTransform_GetFXPX_Checked(TFXPTransform* self, slim_int in_i, slim_int in_j, slim_fxp* out_x)
{
	SLIM_ASSERT(0 <= in_i && in_i < 2);
	SLIM_ASSERT(0 <= in_j && in_j < 3);
	TFXPTransform_GetFXPX_Direct(self, in_i, in_j, out_x);
}

void
TFXPTransform_SetIntX_Checked(TFXPTransform* self, slim_int in_i, slim_int in_j, slim_int in_x)
{
	SLIM_ASSERT(0 <= in_i && in_i < 2);
	SLIM_ASSERT(0 <= in_j && in_j < 3);
	TFXPTransform_SetIntX_Direct(self, in_i, in_j, in_x);
}

void
TFXPTransform_SetAccumulate(TFXPTransform* self, TFXPTransform* in_t0, TFXPTransform* in_t1)
{
	slim_fxp_h val[6], t;

	SLIM_FXP_H_SET(val[0], cSlim_fxp_h_zero);
	SLIM_FXP_H_MUL(t, in_t0->fValues[0], in_t1->fValues[0]);
	SLIM_FXP_H_ADD(val[0], val[0], t);
	SLIM_FXP_H_MUL(t, in_t0->fValues[1], in_t1->fValues[3]);
	SLIM_FXP_H_ADD(val[0], val[0], t);

	SLIM_FXP_H_SET(val[1], cSlim_fxp_h_zero);
	SLIM_FXP_H_MUL(t, in_t0->fValues[0], in_t1->fValues[1]);
	SLIM_FXP_H_ADD(val[1], val[1], t);
	SLIM_FXP_H_MUL(t, in_t0->fValues[1], in_t1->fValues[4]);
	SLIM_FXP_H_ADD(val[1], val[1], t);

	SLIM_FXP_H_SET(val[2], cSlim_fxp_h_zero);
	SLIM_FXP_H_MUL(t, in_t0->fValues[0], in_t1->fValues[2]);
	SLIM_FXP_H_ADD(val[2], val[2], t);
	SLIM_FXP_H_MUL(t, in_t0->fValues[1], in_t1->fValues[5]);
	SLIM_FXP_H_ADD(val[2], val[2], t);
	SLIM_FXP_H_MUL(t, in_t0->fValues[2], cSlim_fxp_h_one);
	SLIM_FXP_H_ADD(val[2], val[2], t);

	SLIM_FXP_H_SET(val[3], cSlim_fxp_h_zero);
	SLIM_FXP_H_MUL(t, in_t0->fValues[3], in_t1->fValues[0]);
	SLIM_FXP_H_ADD(val[3], val[3], t);
	SLIM_FXP_H_MUL(t, in_t0->fValues[4], in_t1->fValues[3]);
	SLIM_FXP_H_ADD(val[3], val[3], t);

	SLIM_FXP_H_SET(val[4], cSlim_fxp_h_zero);
	SLIM_FXP_H_MUL(t, in_t0->fValues[3], in_t1->fValues[1]);
	SLIM_FXP_H_ADD(val[4], val[4], t);
	SLIM_FXP_H_MUL(t, in_t0->fValues[4], in_t1->fValues[4]);
	SLIM_FXP_H_ADD(val[4], val[4], t);

	SLIM_FXP_H_SET(val[5], cSlim_fxp_h_zero);
	SLIM_FXP_H_MUL(t, in_t0->fValues[3], in_t1->fValues[2]);
	SLIM_FXP_H_ADD(val[5], val[5], t);
	SLIM_FXP_H_MUL(t, in_t0->fValues[4], in_t1->fValues[5]);
	SLIM_FXP_H_ADD(val[5], val[5], t);
	SLIM_FXP_H_MUL(t, in_t0->fValues[5], cSlim_fxp_h_one);
	SLIM_FXP_H_ADD(val[5], val[5], t);

	SLIM_FXP_H_SET(self->fValues[0], val[0]);
	SLIM_FXP_H_SET(self->fValues[1], val[1]);
	SLIM_FXP_H_SET(self->fValues[2], val[2]);
	SLIM_FXP_H_SET(self->fValues[3], val[3]);
	SLIM_FXP_H_SET(self->fValues[4], val[4]);
	SLIM_FXP_H_SET(self->fValues[5], val[5]);
}


static void
TFXPTransform_SetValues(TFXPTransform* self, slim_fxp_h in_0, slim_fxp_h in_1, slim_fxp_h in_2, slim_fxp_h in_3, slim_fxp_h in_4, slim_fxp_h in_5)
{
	TFXPTransform_Set(self, 0, 0, in_0);
	TFXPTransform_Set(self, 0, 1, in_1);
	TFXPTransform_Set(self, 0, 2, in_2);
	TFXPTransform_Set(self, 1, 0, in_3);
	TFXPTransform_Set(self, 1, 1, in_4);
	TFXPTransform_Set(self, 1, 2, in_5);
}


void
TFXPTransform_SetIdentity(TFXPTransform* self)
{
	TFXPTransform_SetValues(self,
							cSlim_fxp_h_one,
							cSlim_fxp_h_zero,
							cSlim_fxp_h_zero,
							cSlim_fxp_h_zero,
							cSlim_fxp_h_one,
							cSlim_fxp_h_zero);
}


void
TFXPTransform_SetMatrix(TFXPTransform* self, slim_fxp in_0, slim_fxp in_1, slim_fxp in_2, slim_fxp in_3, slim_fxp in_4, slim_fxp in_5)
{
	TFXPTransform_SetFXP(self, 0, 0, in_0);
	TFXPTransform_SetFXP(self, 0, 1, in_1);
	TFXPTransform_SetFXP(self, 0, 2, in_2);
	TFXPTransform_SetFXP(self, 1, 0, in_3);
	TFXPTransform_SetFXP(self, 1, 1, in_4);
	TFXPTransform_SetFXP(self, 1, 2, in_5);
}

void
TFXPTransform_GetMaxAbsMatrixElem(TFXPTransform* self, slim_fxp* out_max)
{
	slim_fxp m00, m01, m10, m11, abs_m00, abs_m01, abs_m10, abs_m11, max0, max1;

	TFXPTransform_GetFXP(self, 0, 0, &m00);
	TFXPTransform_GetFXP(self, 0, 1, &m01);
	TFXPTransform_GetFXP(self, 1, 0, &m10);
	TFXPTransform_GetFXP(self, 1, 1, &m11);

	SLIM_FXP_ABS(abs_m00, m00);
	SLIM_FXP_ABS(abs_m01, m01);
	SLIM_FXP_ABS(abs_m10, m10);
	SLIM_FXP_ABS(abs_m11, m11);

	SLIM_FXP_MAX(max0, abs_m00, abs_m01);
	SLIM_FXP_MAX(max1, abs_m10, abs_m11);
	SLIM_FXP_MAX(*out_max, max0, max1);
}

void
TFXPTransform_SetMatrixFXPH(TFXPTransform* self, slim_fxp_h in_0, slim_fxp_h in_1, slim_fxp_h in_2, slim_fxp_h in_3, slim_fxp_h in_4, slim_fxp_h in_5)
{
	TFXPTransform_Set(self, 0, 0, in_0);
	TFXPTransform_Set(self, 0, 1, in_1);
	TFXPTransform_Set(self, 0, 2, in_2);
	TFXPTransform_Set(self, 1, 0, in_3);
	TFXPTransform_Set(self, 1, 1, in_4);
	TFXPTransform_Set(self, 1, 2, in_5);
}

void
TFXPTransform_SetMatrixInt(TFXPTransform* self, slim_int in_0, slim_int in_1, slim_int in_2, slim_int in_3, slim_int in_4, slim_int in_5)
{
	TFXPTransform_SetInt(self, 0, 0, in_0);
	TFXPTransform_SetInt(self, 0, 1, in_1);
	TFXPTransform_SetInt(self, 0, 2, in_2);
	TFXPTransform_SetInt(self, 1, 0, in_3);
	TFXPTransform_SetInt(self, 1, 1, in_4);
	TFXPTransform_SetInt(self, 1, 2, in_5);
}

void
TFXPTransform_SetTranslate(TFXPTransform* self, slim_fxp in_x, slim_fxp in_y)
{
	TFXPTransform_SetMatrix(self,
							cSlim_fxp_one,
							cSlim_fxp_zero,
							in_x,
							cSlim_fxp_zero,
							cSlim_fxp_one,
							in_y);
}

void
TFXPTransform_SetTranslateInt(TFXPTransform* self, slim_int in_x, slim_int in_y)
{
	slim_fxp x, y;

	SLIM_FXP_SET_INT(x, in_x);
	SLIM_FXP_SET_INT(y, in_y);
	TFXPTransform_SetTranslate(self, x, y);
}

void
TFXPTransform_SetScale(TFXPTransform* self, slim_fxp in_x, slim_fxp in_y)
{
	TFXPTransform_SetMatrix(self,
							in_x,
							cSlim_fxp_zero,
							cSlim_fxp_zero,
							cSlim_fxp_zero,
							in_y,
							cSlim_fxp_zero);
}

void
TFXPTransform_SetScaleFXPH(TFXPTransform* self, slim_fxp_h in_x, slim_fxp_h in_y)
{
	TFXPTransform_SetMatrixFXPH(self,
								in_x,
								cSlim_fxp_h_zero,
								cSlim_fxp_h_zero,
								cSlim_fxp_h_zero,
								in_y,
								cSlim_fxp_h_zero);
}

void
TFXPTransform_SetScaleInt(TFXPTransform* self, slim_int in_x, slim_int in_y)
{
	slim_fxp x, y;

	SLIM_FXP_SET_INT(x, in_x);
	SLIM_FXP_SET_INT(y, in_y);
	TFXPTransform_SetScale(self, x, y);
}

void
TFXPTransform_SetRotate(TFXPTransform* self, slim_fxp in_x)
{
	slim_fxp_h sin, nsin, cos;

	slim_trig_sin_cos(in_x, &sin, &cos);
	SLIM_FXP_H_NEG(nsin, sin);

	TFXPTransform_Set(self, 0, 0,  cos);
	TFXPTransform_Set(self, 0, 1, nsin);
	TFXPTransform_Set(self, 0, 2, cSlim_fxp_h_zero);
	TFXPTransform_Set(self, 1, 0,  sin);
	TFXPTransform_Set(self, 1, 1,  cos);
	TFXPTransform_Set(self, 1, 2, cSlim_fxp_h_zero);

}

void
TFXPTransform_SetRotateInt(TFXPTransform* self, slim_int in_x)
{
	slim_fxp x;

	SLIM_FXP_SET_INT(x, in_x);
	TFXPTransform_SetRotate(self, x);
}

void
TFXPTransform_SetSkewX(TFXPTransform* self, slim_fxp in_x)
{
	slim_fxp_h sin, cos, tan;

	slim_trig_sin_cos(in_x, &sin, &cos);

	if (SLIM_FXP_H_EQL(cSlim_fxp_h_zero, cos)) {
		SLIM_FXP_H_SET(tan, cSlim_fxp_h_zero);
	} else {
		SLIM_FXP_H_DIV(tan, sin, cos);
	}

	TFXPTransform_Set(self, 0, 0, cSlim_fxp_h_one);
	TFXPTransform_Set(self, 0, 1, tan);
	TFXPTransform_Set(self, 0, 2, cSlim_fxp_h_zero);
	TFXPTransform_Set(self, 1, 0, cSlim_fxp_h_zero);
	TFXPTransform_Set(self, 1, 1, cSlim_fxp_h_one);
	TFXPTransform_Set(self, 1, 2, cSlim_fxp_h_zero);
}

void
TFXPTransform_SetSkewY(TFXPTransform* self, slim_fxp in_x)
{
	slim_fxp_h sin, cos, tan;

	slim_trig_sin_cos(in_x, &sin, &cos);

	if (SLIM_FXP_H_EQL(cSlim_fxp_h_zero, cos)) {
		SLIM_FXP_H_SET(tan, cSlim_fxp_h_zero);
	} else {
		SLIM_FXP_H_DIV(tan, sin, cos);
	}

	TFXPTransform_Set(self, 0, 0, cSlim_fxp_h_one);
	TFXPTransform_Set(self, 0, 1, cSlim_fxp_h_zero);
	TFXPTransform_Set(self, 0, 2, cSlim_fxp_h_zero);
	TFXPTransform_Set(self, 1, 0, tan);
	TFXPTransform_Set(self, 1, 1, cSlim_fxp_h_one);
	TFXPTransform_Set(self, 1, 2, cSlim_fxp_h_zero);
}

void
TFXPTransform_SetCenterRotate(TFXPTransform* self, slim_fxp in_r, slim_fxp in_cx, slim_fxp in_cy)
{

	TFXPTransform tm;
	slim_fxp tx, ty;
	
	TFXPTransform_SetTranslate(self, in_cx, in_cy);
	TFXPTransform_SetRotate(&tm, in_r);
	TFXPTransform_SetAccumulate(self, self, &tm);
	SLIM_FXP_NEG(tx, in_cx);
	SLIM_FXP_NEG(ty, in_cy);
	TFXPTransform_SetTranslate(&tm, tx, ty);
	TFXPTransform_SetAccumulate(self, self, &tm);
}

void
TFXPTransform_MapTuplesX(TFXPTransform* self, TFXPTuple* in_t, TFXPTuple* out_t, slim_int in_len, slim_bool in_safe)
{
	slim_fxp m00, m01, m02, m10, m11, m12;
	slim_int i;

	TFXPTransform_GetFXP(self, 0, 0, &m00);
	TFXPTransform_GetFXP(self, 0, 1, &m01);
	TFXPTransform_GetFXP(self, 0, 2, &m02);
	TFXPTransform_GetFXP(self, 1, 0, &m10);
	TFXPTransform_GetFXP(self, 1, 1, &m11);
	TFXPTransform_GetFXP(self, 1, 2, &m12);

	for (i=0; i<in_len; ++i) {
		slim_fxp t;

		/*
		 * out_t[i].x = in_t[i].x*m00 + in_t[i].y*m01 + 1*m02 
		 * out_t[i].y = in_t[i].y*m10 + in_t[i].y*m11 + 1*m12 
		 */
		if (in_safe) {
			SLIM_FXP_MUL_SAFE(out_t[i].fX, in_t[i].fX,  m00);
			SLIM_FXP_MUL_SAFE(t          , in_t[i].fY,  m01);
			SLIM_FXP_ADD(out_t[i].fX, out_t[i].fX, t);
			SLIM_FXP_ADD(out_t[i].fX, out_t[i].fX, m02);

			SLIM_FXP_MUL_SAFE(out_t[i].fY, in_t[i].fX,  m10);
			SLIM_FXP_MUL_SAFE(t          , in_t[i].fY,  m11);
			SLIM_FXP_ADD(out_t[i].fY, out_t[i].fY, t);
			SLIM_FXP_ADD(out_t[i].fY, out_t[i].fY, m12);
		} else {
			SLIM_ASSERT(SLIM_FXP_SAFE_TO_MUL(in_t[i].fX,  m00));
			SLIM_ASSERT(SLIM_FXP_SAFE_TO_MUL(in_t[i].fY,  m01));
			SLIM_ASSERT(SLIM_FXP_SAFE_TO_MUL(in_t[i].fX,  m10));
			SLIM_ASSERT(SLIM_FXP_SAFE_TO_MUL(in_t[i].fY,  m11));

			SLIM_FXP_MUL(out_t[i].fX, in_t[i].fX,  m00);
			SLIM_FXP_MUL(t          , in_t[i].fY,  m01);
			SLIM_FXP_ADD(out_t[i].fX, out_t[i].fX, t);
			SLIM_FXP_ADD(out_t[i].fX, out_t[i].fX, m02);

			SLIM_FXP_MUL(out_t[i].fY, in_t[i].fX,  m10);
			SLIM_FXP_MUL(t          , in_t[i].fY,  m11);
			SLIM_FXP_ADD(out_t[i].fY, out_t[i].fY, t);
			SLIM_FXP_ADD(out_t[i].fY, out_t[i].fY, m12);
		}
	}

}

static void
FXPTransform_SwapRow(slim_fxp in_mat[3][5], slim_int in_r0, slim_int in_r1)
{
	slim_int i=0;
	slim_fxp t;

	for (i=0; i<5; ++i) {
		t = in_mat[in_r0][i];
		in_mat[in_r0][i] = in_mat[in_r1][i];
		in_mat[in_r1][i] = t;
	}

}

slim_int
TFXPTransform_InvertTuplesX(TFXPTransform* self, TFXPTuple* in_t, TFXPTuple* out_t, slim_int in_len, slim_bool in_translate)
{
	slim_int i, j, k;
	slim_fxp var[3][5];
	slim_fxp m_ii, d, x;

	SLIM_ASSERT(in_len == 2);

	TFXPTransform_GetFXP(self, 0, 0, &var[0][0]);
	TFXPTransform_GetFXP(self, 0, 1, &var[0][1]);
	TFXPTransform_GetFXP(self, 1, 0, &var[1][0]);
	TFXPTransform_GetFXP(self, 1, 1, &var[1][1]);

	if (in_translate) {
		TFXPTransform_GetFXP(self, 0, 2, &var[0][2]);
		TFXPTransform_GetFXP(self, 1, 2, &var[1][2]);
	} else {
		var[0][2] = cSlim_fxp_zero;
		var[1][2] = cSlim_fxp_zero;
	}

	SLIM_FXP_SET_INT(var[2][0], 0);
	SLIM_FXP_SET_INT(var[2][1], 0);
	SLIM_FXP_SET_INT(var[2][2], 1);
	var[0][3] = in_t[0].fX;
	var[1][3] = in_t[0].fY;
	var[2][3] = cSlim_fxp_one;
	var[0][4] = in_t[1].fX;
	var[1][4] = in_t[1].fY;
	var[2][4] = cSlim_fxp_one;

	for (i=0; i<3; ++i) { /* for each col */

		for (j=i; j<3; ++j) { /* make satisty m_ii != 0 */
			if (!SLIM_FXP_EQL(var[j][i], cSlim_fxp_zero)) {

				if (i != j) {
					FXPTransform_SwapRow(var, i, j);
				}

				goto setup_m_ii;
			}
		}
		
		SLIM_DP(("TFXPTransform_InvertTuplesX: Unsatisfiable Transformation"));
		return SLIM_E_INVAL;

	setup_m_ii:
		SLIM_ASSERT(!SLIM_FXP_EQL(var[i][i], cSlim_fxp_zero));
		m_ii = var[i][i];

		for (j=0; j<3; ++j) { /* for each row */
			/*
			 * - eliminate var[j][i] using var[i][i] 
			 * - i != j
			 */
			if (i != j && !SLIM_FXP_EQL(var[j][i], cSlim_fxp_zero)) {

				SLIM_FXP_DIV(d, var[j][i], m_ii);

				for (k=0; k<5; k++) {
					SLIM_FXP_MUL(x, d, var[i][k]);
					SLIM_FXP_SUB(var[j][k], var[j][k], x);
				}
			}

		}

		for (j=0; j<5; j++) {
			SLIM_FXP_DIV(var[i][j], var[i][j], m_ii);
		}
		
	}
	
	out_t[0].fX = var[0][3];
	out_t[0].fY = var[1][3];
	out_t[1].fX = var[0][4];
	out_t[1].fY = var[1][4];
	
	return SLIM_E_OK;
}

slim_bool
TFXPTransform_Equals(TFXPTransform* self, TFXPTransform* other)
{
	return (0 == slim_memcmp(self, other, sizeof(TFXPTransform)));
}


/*
 * code and transform structures implementation
 */

slim_bool
FXPCode_Initialize(TFXPCodeClass* in_cls)
{
	slim_bool ret;

	ret = TLinearArray_Initialize(&(in_cls->fItemArray), sizeof(TFXPCodeItem));
	if (!ret) {
		SLIM_EAGLE_TRACE();
		return slim_false; 
	}

	ret = TLinearArray_Initialize(&(in_cls->fParamArray), sizeof(slim_fxp));
	if (!ret) {
		TLinearArray_Finalize(&(in_cls->fItemArray));
		return slim_false; 
	}

	TLinearArray_SetRoundup(&(in_cls->fParamArray), SLIM_MEMORY_BSIZE);
	TLinearArray_SetRoundup(&(in_cls->fItemArray), SLIM_MEMORY_BSIZE);

	in_cls->fItemArrayFreeList = -1;
	in_cls->fParamArrayFreeList = -1;

	return slim_true;
}

void
FXPCode_Finalize(TFXPCodeClass* in_cls)
{
	TLinearArray_Finalize(&(in_cls->fItemArray));
	TLinearArray_Finalize(&(in_cls->fParamArray));
}

void
FXPCode_Clear(TFXPCodeClass* in_cls)
{
	TLinearArray_MakeEmpty(&(in_cls->fItemArray));
	TLinearArray_MakeEmpty(&(in_cls->fParamArray));
}

void
FXPCode_ClearSavePoint(TFXPCodeSavePoint* in_sp)
{
	in_sp->fItemLength = in_sp->fParamLength = -1;
}

slim_bool
FXPCode_IsSavePointUsed(TFXPCodeSavePoint* in_sp)
{
	return (0 <= in_sp->fItemLength &&
			0 <= in_sp->fParamLength);
}

void
FXPCode_Save(TFXPCodeClass* in_cls, TFXPCodeSavePoint* in_sp)
{
	in_sp->fItemLength  = TLinearArray_Length(&(in_cls->fItemArray));
	in_sp->fParamLength = TLinearArray_Length(&(in_cls->fParamArray));
}

void
FXPCode_Rollback(TFXPCodeClass* in_cls, TFXPCodeSavePoint* in_sp)
{
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
#ifdef SLIM_CONFIG_DEBUG
	slim_bool ret0, ret1;
#endif
#else
	slim_bool ret0, ret1;
#endif
	
	SLIM_ASSERT(in_sp->fItemLength  <= TLinearArray_Length(&(in_cls->fItemArray)));
	SLIM_ASSERT(in_sp->fParamLength <= TLinearArray_Length(&(in_cls->fParamArray)));

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
#ifdef SLIM_CONFIG_DEBUG
	ret0 = TLinearArray_SetLength(&(in_cls->fItemArray),  in_sp->fItemLength);
	ret1 = TLinearArray_SetLength(&(in_cls->fParamArray), in_sp->fParamLength);

	/* realloc to smaller size should not be failed */
	SLIM_ASSERT(ret0 && ret1); 
#else
	TLinearArray_SetLength(&(in_cls->fItemArray),  in_sp->fItemLength);
	TLinearArray_SetLength(&(in_cls->fParamArray), in_sp->fParamLength);
#endif
#else
	ret0 = TLinearArray_SetLength(&(in_cls->fItemArray),  in_sp->fItemLength);
	ret1 = TLinearArray_SetLength(&(in_cls->fParamArray), in_sp->fParamLength);
	
	/* realloc to smaller size should not be failed */
	SLIM_ASSERT(ret0 && ret1);
#endif
}

slim_bool
TFXPCode_IsValid(TFXPCodeClass* in_cls, TFXPCode* self)
{
	return (0 <= self->fItemRange.off &&
			(self->fItemRange.off + self->fItemRange.len) <= TLinearArray_Length(&(in_cls->fItemArray)));
}

static void
TFXPCode_Set(TFXPCode* self, slim_int in_item_off, slim_int in_item_len)
{
	self->fItemRange.off = in_item_off;
	self->fItemRange.len = in_item_len;
}

void
TFXPCodeBuilder_Initialize(TFXPCodeBuilder* self, TFXPCodeClass* in_cls, TFXPCode* in_code)
{
	self->fCodeClass   = in_cls;
	self->fItemOffset  = TLinearArray_Length(&(in_cls->fItemArray));
	self->fTarget     = in_code; 
	self->fError      = slim_false;
	TFXPCode_Set(self->fTarget, -1, -1); /* for safe */
}

void
TFXPCodeBuilder_Finalize(TFXPCodeBuilder* self)
{
	if (TFXPCodeBuilder_HasError(self)) {
		TFXPCode_SetEmpty(self->fTarget);
	} else {
		TFXPCodeBuilder_Flush(self);
		SLIM_ASSERT(0 <= self->fTarget->fItemRange.len);
	}
}

void 
TFXPCodeBuilder_Flush(TFXPCodeBuilder* self)
{
	SLIM_ASSERT(!TFXPCodeBuilder_HasError(self));
	TFXPCode_Set(self->fTarget, self->fItemOffset, TLinearArray_Length(&(self->fCodeClass->fItemArray)) - self->fItemOffset);
}


#define TFXPCodeBuilder_CurrentItemIndex(self) (TLinearArray_Length(&((self)->fCodeClass->fItemArray)) - 1)
#define TFXPCodeBuilder_LocateCurrentItem(self) TLinearArray_LocateItem(&((self)->fCodeClass->fItemArray), TFXPCodeBuilder_CurrentItemIndex(self))
#define TFXPCodeBuilder_UnlocateCurrentItem(self) TLinearArray_UnlocateItem(&((self)->fCodeClass->fItemArray), TFXPCodeBuilder_CurrentItemIndex(self))
#define TFXPCodeBuilder_ItemLength(self) (TLinearArray_Length(&((self)->fCodeClass->fItemArray)) - (self)->fItemOffset)

static slim_int
TFXPCodeBuilder_CurrentParamLength(TFXPCodeBuilder* self)
{
	TFXPCodeItem* item;
	slim_int err;

	item = TFXPCodeBuilder_LocateCurrentItem(self);
	err  = item->fLength;
	TFXPCodeBuilder_UnlocateCurrentItem(self);

	return err;
}

static void
TFXPCodeBuilder_AddCurrentParamLength(TFXPCodeBuilder* self, slim_int in_size)
{
	TFXPCodeItem* item;

	item = TFXPCodeBuilder_LocateCurrentItem(self);
	SLIM_ASSERT(0 <= item->fLength + in_size);
	item->fLength += in_size;
	TFXPCodeBuilder_UnlocateCurrentItem(self);

}

slim_bool
TFXPCodeBuilder_IsCurrentItemValid(TFXPCodeBuilder* self)
{
	/*
	 * see SVG1.1 Section 8.3 for more detail.
	 * - http://www.w3.org/TR/SVG11/codes.html#CodeData
	 */
	TFXPCodeItem* item;
	slim_bool     ok;

	if (TFXPCodeBuilder_ItemLength(self) <= 0) {
		return slim_true; /* there are no current item */
	}

	item = TFXPCodeBuilder_LocateCurrentItem(self);
	switch (item->fType) {
	case SLIM_FXP_CODE_PATH_M:
		ok = (2 <= item->fLength && 0 == item->fLength%2);
		break;
	case SLIM_FXP_CODE_PATH_Z:
		ok = (0 == item->fLength);
		break;
	case SLIM_FXP_CODE_PATH_L:
		ok = (2 <= item->fLength && 0 == item->fLength%2);
		break;
	case SLIM_FXP_CODE_PATH_H:
		ok = (0 < item->fLength);
		break;
	case SLIM_FXP_CODE_PATH_V:
		ok = (0 < item->fLength);
		break;
	case SLIM_FXP_CODE_PATH_C:
		ok = (6 <= item->fLength && 0 == item->fLength%6);
		break;
	case SLIM_FXP_CODE_PATH_S:
		ok = (4 <= item->fLength && 0 == item->fLength%4);
		break;
	case SLIM_FXP_CODE_PATH_Q:
		ok = (4 <= item->fLength && 0 == item->fLength%4);
		break;
	case SLIM_FXP_CODE_PATH_T:
		ok = (2 <= item->fLength && 0 == item->fLength%2);
		break;
	case SLIM_FXP_CODE_PATH_A:
		ok = (7 <= item->fLength && 0 == item->fLength%7);
		break;
	case SLIM_FXP_CODE_TRFM_MATRIX:
		ok = (6 == item->fLength);
		break;
	case SLIM_FXP_CODE_TRFM_TRANSLATE:
		ok = (1 == item->fLength || 2 == item->fLength);
		break;
	case SLIM_FXP_CODE_TRFM_SCALE:
		ok = (1 == item->fLength || 2 == item->fLength);
		break;
	case SLIM_FXP_CODE_TRFM_ROTATE:
		ok = (1 == item->fLength || 3 == item->fLength);
		break;
	case SLIM_FXP_CODE_TRFM_SKEWX:
		ok = (1 == item->fLength);
		break;
	case SLIM_FXP_CODE_TRFM_SKEWY:
		ok = (1 == item->fLength);
		break;
	case SLIM_FXP_CODE_ARRAY:
		ok = slim_true;
		break;
	case SLIM_FXP_CODE_VERT:
	case SLIM_FXP_CODE_LENGTH:
		ok = (0 == item->fLength%2);
		break;
	default:
		SLIM_ASSERT(slim_false);
		ok = slim_false;
		break;
	}
	TFXPCodeBuilder_UnlocateCurrentItem(self);

	return ok;
}


slim_int
TFXPCodeBuilder_AppendItem(TFXPCodeBuilder* self, slim_half in_type, slim_half in_flag)
{
	slim_bool     ok;
	TFXPCodeItem  new_item;

	new_item.fType   = in_type;
	new_item.fFlag   = in_flag;
	new_item.fLength = 0;
	new_item.fOffset = TLinearArray_Length(&(self->fCodeClass->fParamArray));

	ok = TLinearArray_Append(&(self->fCodeClass->fItemArray), &new_item); 
	if (!ok) {
		TFXPCodeBuilder_SetError(self);
		SLIM_EAGLE_TRACE();
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

slim_int
TFXPCodeBuilder_RemoveItem(TFXPCodeBuilder* self)
{
	slim_bool ok;
	slim_int  len;

	len = TLinearArray_Length(&(self->fCodeClass->fItemArray));
	if (len <= 0) {
		return SLIM_E_INVAL;
	}

	ok = TLinearArray_SetLength(&(self->fCodeClass->fItemArray), len-1);
	if (!ok) {
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

static slim_int
TFXPCodeBuilder_AccumulateParameterLength(TFXPCodeBuilder* self, slim_int in_size)
{
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
#ifdef SLIM_CONFIG_DEBUG
	slim_int plen, alen;
#else
	slim_int alen;
#endif
#else
	slim_int plen, alen;
#endif

	SLIM_ASSERT(0 < TFXPCodeBuilder_ItemLength(self));

	alen = TLinearArray_Length(&(self->fCodeClass->fParamArray));
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
#ifdef SLIM_CONFIG_DEBUG
	plen = TFXPCodeBuilder_CurrentParamLength(self);
	alen = TLinearArray_Length(&(self->fCodeClass->fParamArray));

	SLIM_ASSERT(0 <= plen + in_size);
#else
	TFXPCodeBuilder_CurrentParamLength(self);
#endif
#else
	plen = TFXPCodeBuilder_CurrentParamLength(self);
	
	SLIM_ASSERT(0 <= plen + in_size);
#endif

	if (!TLinearArray_SetLength(&(self->fCodeClass->fParamArray), alen + in_size)) {
		SLIM_EAGLE_TRACE();
		TFXPCodeBuilder_SetError(self);
		return SLIM_E_NOMEM;
	}

	TFXPCodeBuilder_AddCurrentParamLength(self, in_size);

	return SLIM_E_OK;
}


slim_int
TFXPCodeBuilder_AppendEmptyParams(TFXPCodeBuilder* self, slim_int in_size)
{
	SLIM_ASSERT(0 <= in_size);
	return TFXPCodeBuilder_AccumulateParameterLength(self, in_size);
}

slim_int
TFXPCodeBuilder_RemoveParams(TFXPCodeBuilder* self, slim_int in_size)
{
	SLIM_ASSERT(0 <= in_size);
	return TFXPCodeBuilder_AccumulateParameterLength(self, -in_size);
}

void
TFXPCodeBuilder_LockCurrentParams(TFXPCodeBuilder* self, slim_fxp** out_p, slim_int *out_p_len)
{
	TFXPCodeItem* item;
	slim_int para_off, para_len;
	slim_fxp *para_head;

	item  = TFXPCodeBuilder_LocateCurrentItem(self);
	para_off = item->fOffset;
	para_len = item->fLength;
	TFXPCodeBuilder_UnlocateCurrentItem(self);

	
	para_head  = TLinearArray_LockBuffer(&(self->fCodeClass->fParamArray)); 
	*out_p     = (para_head + para_off);
	*out_p_len = para_len;
}

void
TFXPCodeBuilder_UnlockCurrentParams(TFXPCodeBuilder* self)
{
	TLinearArray_UnlockBuffer(&(self->fCodeClass->fParamArray)); 
}

slim_bool
TFXPCodeBuilder_StartAppend(TFXPCodeBuilder* self, TFXPCodeParamAppend* out_append, slim_int in_to_write)
{
	slim_bool err;
	slim_int  len_limit;

	SLIM_ASSERT(0 <= in_to_write);

	out_append->fLength   = TFXPCodeBuilder_CurrentParamLength(self);
	out_append->fReserved = in_to_write;
	out_append->fWritten  = 0;

	err = TFXPCodeBuilder_AppendEmptyParams(self, in_to_write);
	if (SLIM_E_OK != err) {
		SLIM_EAGLE_TRACE();
		out_append->fHead = slim_nil; /* for safe */
		TFXPCodeBuilder_SetError(self);
		return slim_false; 
	}

	TFXPCodeBuilder_LockCurrentParams(self, &(out_append->fHead), &len_limit);

	SLIM_ASSERT(len_limit == out_append->fLength + out_append->fReserved);

	return slim_true; 
}

void
TFXPCodeBuilder_EndAppend(TFXPCodeBuilder* self, TFXPCodeParamAppend* in_append)
{
	SLIM_ASSERT(in_append->fWritten <= in_append->fReserved);

	TFXPCodeBuilder_UnlockCurrentParams(self);
	TFXPCodeBuilder_RemoveParams(self, (in_append->fReserved - in_append->fWritten));
	in_append->fHead = slim_nil; /* for safe */
}

void
TFXPCodeBuilder_AllocParamsX_Checked(TFXPCodeBuilder* self, TFXPCodeParamAppend* in_append, slim_int in_len, slim_fxp** out_buf)
{
	SLIM_ASSERT(in_append->fWritten + in_len <= in_append->fReserved);

	*out_buf = in_append->fHead + (in_append->fLength + in_append->fWritten);
	in_append->fWritten += in_len;
}

void
TFXPCodeBuilder_AppendParams(TFXPCodeBuilder* self, TFXPCodeParamAppend* in_append, slim_fxp* in_p, slim_int in_len)
{
	slim_fxp* buf;
	slim_int  i;

	TFXPCodeBuilder_AllocParams(self, in_append, in_len, &buf);
	for (i=0; i<in_len; ++i) {
		buf[i] = in_p[i];
	}
}

slim_int
TFXPCodeBuilder_AppendParam(TFXPCodeBuilder* self, slim_fxp in_param)
{

#ifdef SLIM_EAGLE_CONFIG_USE_PARAMAPPEND
	slim_bool ok;
	TFXPCodeParamAppend append;

	SLIM_ASSERT(0 < TFXPCodeBuilder_ItemLength(self));
	
	ok = TFXPCodeBuilder_StartAppend(self, &append, 1);
	if (!ok) {
		SLIM_EAGLE_TRACE();
		return SLIM_E_NOMEM;
	}

	TFXPCodeBuilder_AppendParams(self, &append, &in_param, 1);

	TFXPCodeBuilder_EndAppend(self, &append);
	return SLIM_E_OK;

#else
	if (TFXPCodeBuilder_ItemLength(self) <= 0) {
		/* any number must follow some item */
		SLIM_ASSERT(0 == TFXPCodeBuilder_ItemLength(self));
		SLIM_EAGLE_TRACE();
		TFXPCodeBuilder_SetError(self);
		return SLIM_E_INVAL; 
	}

	if (!TLinearArray_Append(&(self->fCodeClass->fParamArray), &in_param)) {
		SLIM_EAGLE_TRACE();
		TFXPCodeBuilder_SetError(self);
		return SLIM_E_NOMEM;
	}

	TFXPCodeBuilder_AddCurrentParamLength(self, 1);
#endif
	return SLIM_E_OK;
}


slim_int
FXPCode_Copy(TFXPCodeClass* in_src_cls, TFXPCode* in_src, TFXPCodeClass* in_dst_cls, TFXPCode* out_dst, slim_bool in_copy_param)
{
	slim_int err;
	TFXPCodeIterator iter;
	TFXPCodeBuilder  builder;
	
	if (in_src_cls == in_dst_cls) {
		slim_bool ok;
		TFXPCodeClass buf_cls;
		TFXPCode      buf;
			
		ok = FXPCode_Initialize(&buf_cls);
		if (!ok)
			return SLIM_E_NOMEM;

		err = FXPCode_Copy(in_src_cls, in_src, &buf_cls, &buf, in_copy_param);
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			goto finish_dup;
		}

		err = FXPCode_Copy(&buf_cls, &buf, in_dst_cls, out_dst, in_copy_param);
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			goto finish_dup;
		}

	finish_dup:
		FXPCode_Finalize(&buf_cls);
		return err;
	}


	err = SLIM_E_OK;
	TFXPCodeIterator_Initialize(&iter, in_src_cls, in_src);
	TFXPCodeBuilder_Initialize(&builder, in_dst_cls, out_dst);

	while (TFXPCodeIterator_Next(&iter)) {
		err = TFXPCodeBuilder_AppendItem(&builder, TFXPCodeIterator_ItemType(&iter), TFXPCodeIterator_ItemFlag(&iter));
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			goto finish;
		}
		
		if (in_copy_param) {
			slim_int  i,len;
			slim_fxp* p;

			p   = TFXPCodeIterator_Param(&iter);
			len = TFXPCodeIterator_ParamLength(&iter);
			for (i=0; i<len; ++i) {
				err = TFXPCodeBuilder_AppendParam(&builder, p[i]);
				if (SLIM_E_OK != err) {
					SLIM_EAGLE_TRACE();
					goto finish;
				}
			}

		} else {
			err = TFXPCodeBuilder_AppendEmptyParams(&builder, TFXPCodeIterator_ParamLength(&iter));
			if (SLIM_E_OK != err) {
				SLIM_EAGLE_TRACE();
				goto finish;
			}
		}
	}

 finish:
	TFXPCodeIterator_Finalize(&iter);
 	TFXPCodeBuilder_Finalize(&builder);

	return err;
}

slim_int
FXPCode_Assign(TFXPCodeClass* in_src_cls, TFXPCode* in_src, TFXPCodeClass* in_dst_cls, TFXPCode* out_dst)
{
	slim_int err;
	TFXPCodeIterator src_iter, dst_iter;

	err = SLIM_E_OK;
	TFXPCodeIterator_Initialize(&src_iter, in_src_cls, in_src);
	TFXPCodeIterator_Initialize(&dst_iter, in_dst_cls, out_dst);

	while (TFXPCodeIterator_Next(&src_iter)) {
		slim_bool ok;
		slim_int src_plen, dst_plen;

		ok = TFXPCodeIterator_Next(&dst_iter);
		if (!ok  ||
			TFXPCodeIterator_ItemType(&dst_iter) !=
			TFXPCodeIterator_ItemType(&src_iter)) {
			err = SLIM_E_INVAL;
			SLIM_EAGLE_TRACE();
			goto finish;
		}
		
		src_plen = TFXPCodeIterator_ParamLength(&src_iter);
		dst_plen = TFXPCodeIterator_ParamLength(&dst_iter);
		if (src_plen != dst_plen) {
			err = SLIM_E_INVAL;
			SLIM_EAGLE_TRACE();
			goto finish;
		}

		slim_memcpy(TFXPCodeIterator_Param(&dst_iter), TFXPCodeIterator_Param(&src_iter),
					TLinearArray_ItemSize(&in_dst_cls->fParamArray) * dst_plen);
	}

 finish:
	TFXPCodeIterator_Finalize(&src_iter);
	TFXPCodeIterator_Finalize(&dst_iter);

	return err;
}

slim_bool
FXPCode_Equals(TFXPCodeClass* in_cls0, TFXPCode* in_code0, TFXPCodeClass* in_cls1, TFXPCode* in_code1, slim_bool in_compare_param)
{
	slim_bool ok;
	TFXPCodeIterator iter0, iter1;
	
	ok = slim_true;
	TFXPCodeIterator_Initialize(&iter0, in_cls0, in_code0);
	TFXPCodeIterator_Initialize(&iter1, in_cls1, in_code1);

	for (;;) {
		slim_bool n0, n1;

		n0 = TFXPCodeIterator_Next(&iter0);
		n1 = TFXPCodeIterator_Next(&iter1);
		if (n0 != n1) {
			ok = slim_false;
			goto finish;
		}
		
		if (!n0) {
			break;
		}

		if (TFXPCodeIterator_ItemType(&iter0) != 
			TFXPCodeIterator_ItemType(&iter1)) {
			ok = slim_false;
			goto finish;
		}

		if (TFXPCodeIterator_ItemFlag(&iter0) !=
			TFXPCodeIterator_ItemFlag(&iter1)) {
			ok = slim_false;
			goto finish;
		}

		if (TFXPCodeIterator_ParamLength(&iter0) !=
			TFXPCodeIterator_ParamLength(&iter1)) {
			ok = slim_false;
			goto finish;
		}

		if (in_compare_param) {
			slim_int i, len;
			slim_fxp  *p0, *p1;		

			len = TFXPCodeIterator_ParamLength(&iter0);
			p0  = TFXPCodeIterator_Param(&iter0);
			p1  = TFXPCodeIterator_Param(&iter1);

			for (i=0; i<len; ++i) {
				if (!SLIM_FXP_EQL(p0[i], p1[i])) {
					ok = slim_false;
					goto finish;
				}
			}
		}
	}

 finish:
	TFXPCodeIterator_Finalize(&iter0);
	TFXPCodeIterator_Finalize(&iter1);

	return ok;
}

slim_int
FXPCode_ItemTypeAt(TFXPCodeClass* in_cls, TFXPCode* in_code, slim_int in_ii, slim_int* out_val)
{
	slim_int  err;
	slim_int  i;
	TFXPCodeIterator iter;

	SLIM_ASSERT(0 <= in_ii);	

	err = SLIM_E_INVAL;
	i    = 0;
	TFXPCodeIterator_Initialize(&iter, in_cls, in_code);
	while (TFXPCodeIterator_Next(&iter)) {
		if (i == in_ii) {
			*out_val = TFXPCodeIterator_ItemType(&iter);
			err = SLIM_E_OK;
			break;
		}
		i++;
	}
	TFXPCodeIterator_Finalize(&iter);

	SLIM_EAGLE_TRACE_IF(SLIM_E_OK != err);
	return err;
}

slim_int
FXPCode_ParamAt(TFXPCodeClass* in_cls, TFXPCode* in_code, slim_int in_ii, slim_int in_pi, slim_fxp* out_val)
{
	slim_int  err;
	slim_int  i;
	TFXPCodeIterator iter;

	SLIM_ASSERT(0 <= in_ii);	
	SLIM_ASSERT(0 <= in_pi);

	err = SLIM_E_INVAL;
	i    = 0;
	TFXPCodeIterator_Initialize(&iter, in_cls, in_code);

	while (TFXPCodeIterator_Next(&iter)) {

		if (i == in_ii) {

			if (in_pi < TFXPCodeIterator_ParamLength(&iter)) {
				*out_val = TFXPCodeIterator_Param(&iter)[in_pi];
				err = SLIM_E_OK;
			}

			break;
		}

		i++;
	}

	TFXPCodeIterator_Finalize(&iter);

	return err;
}

slim_int
FXPCode_SetParamAt(TFXPCodeClass* in_cls, TFXPCode* in_code, slim_int in_ii, slim_int in_pi, slim_fxp in_val)
{
	slim_int  err;
	slim_int  i;
	TFXPCodeIterator iter;

	SLIM_ASSERT(0 <= in_ii);	
	SLIM_ASSERT(0 <= in_pi);

	err = SLIM_E_INVAL;
	i    = 0;
	TFXPCodeIterator_Initialize(&iter, in_cls, in_code);

	while (TFXPCodeIterator_Next(&iter)) {

		if (i == in_ii) {

			if (in_pi < TFXPCodeIterator_ParamLength(&iter)) {
				TFXPCodeIterator_Param(&iter)[in_pi] = in_val;
				err = SLIM_E_OK;
			}

			break;
		}

		i++;
	}

	TFXPCodeIterator_Finalize(&iter);

	return err;
}

slim_int
FXPCode_SeekParam(TFXPCodeClass* in_cls, TFXPCode* in_code, slim_int in_idx, slim_fxp* out_val)
{
	slim_int  err;
	slim_int  p;
	TFXPCodeIterator iter;
	slim_int plen;

	SLIM_ASSERT(0 <= in_idx);

	err = SLIM_E_INVAL;
	p    = 0;
	TFXPCodeIterator_Initialize(&iter, in_cls, in_code);

	while (TFXPCodeIterator_Next(&iter)) {
		plen = TFXPCodeIterator_ParamLength(&iter);
		if ((in_idx >= p) && (p + plen > in_idx) ) {
			*out_val = TFXPCodeIterator_Param(&iter)[in_idx - p];
			err = SLIM_E_OK;
			break;
		}
		p += plen;
	}

	TFXPCodeIterator_Finalize(&iter);

	return err;
}

slim_int
FXPCode_ParamLen(TFXPCodeClass* in_cls, TFXPCode* in_code)
{
	TFXPCodeIterator iter;
	slim_int len;

	len = 0;
	TFXPCodeIterator_Initialize(&iter, in_cls, in_code);
	while (TFXPCodeIterator_Next(&iter)) {		
		len += TFXPCodeIterator_ParamLength(&iter);
	}
	TFXPCodeIterator_Finalize(&iter);

	return len;
}

static void
FXPCode_UpdateItemFreeList(TFXPCodeClass* in_cls, TFXPCode* in_code, TFXPCodeItem *in_buffer, slim_int in_off, slim_int in_len, slim_int *in_list_ptr)
{
	slim_int next_off, prev_off, *prev_next_ptr;

	TFXPCodeFreeBlock *next_block, *prev_block, *item_block;

	next_block = prev_block = item_block = slim_nil;

	prev_off = -1;
	next_off = *in_list_ptr;

	while(next_off >= 0) {
		if (next_off > in_off)
			break;
		next_block = (TFXPCodeFreeBlock*)(in_buffer + next_off);
		prev_off = next_off;
		next_off = next_block->fNext;
	}

	SLIM_ASSERT(next_off < 0 || in_off + in_len <= next_off);

	if (prev_off >= 0) {
		prev_block = (TFXPCodeFreeBlock*)(in_buffer + prev_off);
		prev_next_ptr = &prev_block->fNext;
		SLIM_ASSERT(prev_off + prev_block->fLen <= in_off);
	} else {
		prev_next_ptr = in_list_ptr;
	}

	if (prev_off >= 0 && prev_off + prev_block->fLen == in_off) {
		if (next_off >= 0 && in_off + in_len == next_off) {
			next_block = (TFXPCodeFreeBlock*)(in_buffer + next_off);
			prev_block->fNext = next_block->fNext;
			prev_block->fLen += in_len + next_block->fLen;
		} else {
			prev_block->fLen += in_len;
		}
	} else {
		item_block = (TFXPCodeFreeBlock*)(in_buffer + in_off);
		if (next_off >= 0 && in_off + in_len == next_off) {
			next_block = (TFXPCodeFreeBlock*)(in_buffer + next_off);
			item_block->fNext = next_block->fNext;
			item_block->fLen = in_len + next_block->fLen;
		} else {
			item_block->fNext = *prev_next_ptr;
			item_block->fLen = in_len;
		}
		*prev_next_ptr = in_off;
	}
}

static void
FXPCode_UpdateParamFreeList(TFXPCodeClass* in_cls, TFXPCode* in_code, slim_fxp *in_buffer, slim_int in_off, slim_int in_len, slim_int *in_list_ptr)
{
	slim_int next_off, prev_off, *prev_next_ptr;

	TFXPCodeFreeBlock *next_block, *prev_block, *item_block;

	next_block = prev_block = item_block = slim_nil;

	prev_off = -1;
	next_off = *in_list_ptr;

	while(next_off >= 0) {
		if (next_off > in_off)
			break;
		next_block = (TFXPCodeFreeBlock*)(in_buffer + next_off);
		prev_off = next_off;
		next_off = next_block->fNext;
	}
	SLIM_ASSERT(next_off < 0 || (in_off + in_len <= next_off));
	if (prev_off >= 0) {
		prev_block = (TFXPCodeFreeBlock*)(in_buffer + prev_off);
		prev_next_ptr = &prev_block->fNext;
		SLIM_ASSERT(prev_off + prev_block->fLen <= in_off);
	} else {
		prev_next_ptr = in_list_ptr;
	}

	if (prev_off >= 0 && prev_off + prev_block->fLen == in_off) {
		if (next_off >= 0 && in_off + in_len == next_off) {
			next_block = (TFXPCodeFreeBlock*)(in_buffer + next_off);
			prev_block->fNext = next_block->fNext;
			prev_block->fLen += in_len + next_block->fLen;
		} else {
			prev_block->fLen += in_len;
		}
	} else {
		item_block = (TFXPCodeFreeBlock*)(in_buffer + in_off);
		if (next_off >= 0 && in_off + in_len == next_off) {
			next_block = (TFXPCodeFreeBlock*)(in_buffer + next_off);
			item_block->fNext = next_block->fNext;
			item_block->fLen = in_len + next_block->fLen;
		} else {
			item_block->fNext = *prev_next_ptr;
			item_block->fLen = in_len;
		}
		*prev_next_ptr = in_off;
	}
}

void
FXPCode_Free(TFXPCodeClass* in_cls, TFXPCode* in_code)
{
	slim_int item_off, item_len;
	slim_int param_off, param_len;
	TFXPCodeItem *item;
	slim_fxp *p;
	TFXPCodeIterator iter;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
#ifdef SLIM_CONFIG_DEBUG
	slim_bool ok;
#endif
#else
	slim_bool ok;
#endif
	
	item_off = in_code->fItemRange.off;
	item_len = in_code->fItemRange.len;
	if (item_len <= 0) {
		return;
	}
	SLIM_ASSERT(item_off >= 0);
	SLIM_ASSERT(item_len > 0);

	TFXPCodeIterator_Initialize(&iter, in_cls, in_code);
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
#ifdef SLIM_CONFIG_DEBUG
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
#else
	TFXPCodeIterator_Next(&iter);
#endif
#else
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
#endif
	param_off = TFXPCodeIterator_Item(&iter)->fOffset;
	param_len = TFXPCodeIterator_ParamLength(&iter);
	while (TFXPCodeIterator_Next(&iter)) {
		param_len += TFXPCodeIterator_ParamLength(&iter);
	}
	TFXPCodeIterator_Finalize(&iter);

	/* Item Array*/
	item = TLinearArray_LockBuffer(&(in_cls->fItemArray));
	FXPCode_UpdateItemFreeList(in_cls, in_code, item, item_off, item_len, &(in_cls->fItemArrayFreeList));
	TLinearArray_UnlockBuffer(&(in_cls->fItemArray));

	/* Param Array */
	if (param_len <= 0) {
		return;
	}
	p = TLinearArray_LockBuffer(&(in_cls->fParamArray));
	FXPCode_UpdateParamFreeList(in_cls, in_code, p, param_off, param_len, &(in_cls->fParamArrayFreeList));
	TLinearArray_UnlockBuffer(&(in_cls->fParamArray));

	TFXPCode_SetEmpty(in_code);
}

static void
FXPCode_ReuseItemArray(TFXPCodeClass* in_cls, TFXPCode* in_code, slim_int in_off, slim_int in_len)
{
	slim_int free_offset, array_len;
	TFXPCodeItem *item;
	TFXPCodeFreeBlock *block, *new_block;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
#ifdef SLIM_CONFIG_DEBUG
	slim_bool ok;
#endif
#else
	slim_bool ok;
#endif
	slim_int next_off, prev_off, *prev_next_ptr;

	item = TLinearArray_LockBuffer(&(in_cls->fItemArray));
	free_offset = in_cls->fItemArrayFreeList;
	if (free_offset == -1) {
		TLinearArray_UnlockBuffer(&(in_cls->fItemArray));
		return;
	}
	block = (TFXPCodeFreeBlock*)(item + free_offset);
	array_len = TLinearArray_Length(&(in_cls->fItemArray));
	prev_off = -1;
	next_off = block->fNext;
	while (slim_true) {
		if (block->fLen >= in_len) {
			/* Update Free List */
			if (prev_off < 0) {
				prev_next_ptr = &in_cls->fItemArrayFreeList;
			} else {
				prev_next_ptr = &((TFXPCodeFreeBlock*)(item + prev_off))->fNext;
			}
			if (block->fLen == in_len) {
				*prev_next_ptr = next_off;
			} else {
				new_block = (TFXPCodeFreeBlock*)(item + free_offset + in_len);
				new_block->fNext = next_off;
				new_block->fLen = block->fLen - in_len;
				*prev_next_ptr = free_offset + in_len;
			}
			
			in_code->fItemRange.off = free_offset;
			slim_memcpy((item + free_offset),(item + in_off), TLinearArray_ItemSize(&(in_cls->fItemArray)) * in_len);
			TLinearArray_UnlockBuffer(&(in_cls->fItemArray));
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
#ifdef SLIM_CONFIG_DEBUG
			ok = TLinearArray_SetLength(&(in_cls->fItemArray), array_len - in_len);
			SLIM_ASSERT(ok);
#else
			TLinearArray_SetLength(&(in_cls->fItemArray), array_len - in_len);
#endif
#else
			ok = TLinearArray_SetLength(&(in_cls->fItemArray), array_len - in_len);
			SLIM_ASSERT(ok);
#endif
			return;
		}
		SLIM_ASSERT((block->fNext >= -1) && (block->fNext <= array_len));
		if (-1 == block->fNext) {
			TLinearArray_UnlockBuffer(&(in_cls->fItemArray));
			return;
		}
		prev_off = free_offset;
		free_offset = next_off;
		block = (TFXPCodeFreeBlock*)(item + block->fNext);
		next_off = block->fNext;
	}
}

static void
FXPCode_ReuseParamArray(TFXPCodeClass* in_cls, TFXPCode* in_code, slim_int in_off, slim_int in_len)
{
	slim_int free_offset, array_len;
	slim_fxp *p;
	TFXPCodeFreeBlock *block, *new_block;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
#ifdef SLIM_CONFIG_DEBUG
	slim_bool ok;
#endif
#else
	slim_bool ok;
#endif
	TFXPCodeIterator iter;
	slim_int next_off, prev_off, *prev_next_ptr;

	p = TLinearArray_LockBuffer(&(in_cls->fParamArray));
	free_offset = in_cls->fParamArrayFreeList;
	if (free_offset == -1) {
		TLinearArray_UnlockBuffer(&(in_cls->fParamArray));
		return;
	}
	block = (TFXPCodeFreeBlock*)(p + free_offset);
	array_len = TLinearArray_Length(&(in_cls->fParamArray));
	prev_off = -1;
	next_off = block->fNext;
	while (slim_true) {
		if (block->fLen >= in_len) {
			/* Update Free List */
			if (prev_off < 0) {
				prev_next_ptr = &in_cls->fParamArrayFreeList;
			} else {
				prev_next_ptr = &((TFXPCodeFreeBlock*)(p + prev_off))->fNext;
			}
			if (block->fLen == in_len) {
				*prev_next_ptr = next_off;
			} else {
				new_block = (TFXPCodeFreeBlock*)(p + free_offset + in_len);
				new_block->fNext = next_off;
				new_block->fLen = block->fLen - in_len;
				*prev_next_ptr = free_offset + in_len;
			}

			slim_memcpy((p + free_offset), (p + in_off), TLinearArray_ItemSize(&(in_cls->fParamArray)) * in_len);
			TFXPCodeIterator_Initialize(&iter, in_cls, in_code);
			while (TFXPCodeIterator_Next(&iter)) {
				TFXPCodeIterator_Item(&iter)->fOffset -= (in_off - free_offset);
			}
			TFXPCodeIterator_Finalize(&iter);

			TLinearArray_UnlockBuffer(&(in_cls->fParamArray));
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
#ifdef SLIM_CONFIG_DEBUG
			ok = TLinearArray_SetLength(&(in_cls->fParamArray), array_len - in_len);
			SLIM_ASSERT(ok);
#else
			TLinearArray_SetLength(&(in_cls->fParamArray), array_len - in_len);
#endif
#else
			ok = TLinearArray_SetLength(&(in_cls->fParamArray), array_len - in_len);
			SLIM_ASSERT(ok);
#endif
			return;
		}
		SLIM_ASSERT((block->fNext >= -1) && (block->fNext <= array_len));
		if (-1 == block->fNext) {
			TLinearArray_UnlockBuffer(&(in_cls->fParamArray));
			return;
		}
		prev_off = free_offset;
		free_offset = next_off;
		block = (TFXPCodeFreeBlock*)(p + block->fNext);
		next_off = block->fNext;
	}
}

void
FXPCode_ReuseFreeList(TFXPCodeClass* in_cls, TFXPCode* in_code)
{
	slim_int item_off, item_len;
	slim_int param_off, param_len;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
#ifdef SLIM_CONFIG_DEBUG
	slim_bool ok;
#endif
#else
	slim_bool ok;
#endif
	TFXPCodeIterator iter;

	item_off = in_code->fItemRange.off;
	item_len = in_code->fItemRange.len;
	if (item_len <= 0) {
		return;
	}

	TFXPCodeIterator_Initialize(&iter, in_cls, in_code);
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
#ifdef SLIM_CONFIG_DEBUG
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
#else
	TFXPCodeIterator_Next(&iter);
#endif
#else
	ok = TFXPCodeIterator_Next(&iter);
	SLIM_ASSERT(ok);
#endif
	param_off = TFXPCodeIterator_Item(&iter)->fOffset;
	param_len = TFXPCodeIterator_ParamLength(&iter);
	while (TFXPCodeIterator_Next(&iter)) {
		param_len += TFXPCodeIterator_ParamLength(&iter);
	}
	TFXPCodeIterator_Finalize(&iter);

	/* Item Array*/
	FXPCode_ReuseItemArray(in_cls, in_code, item_off, item_len);

	/* Param Array*/
	if (param_len <= 0) {
		return;
	}
	FXPCode_ReuseParamArray(in_cls, in_code, param_off, param_len);

	return;
}

slim_int
FXPCode_Normalization(TFXPCodeClass* in_src_cls, TFXPCode* in_src, TFXPCodeClass* in_dst_cls, TFXPCode* out_dst)
{
	slim_int err;
	TFXPCodeIterator iter;
	TFXPCodeBuilder builder;
	slim_half item_type;
	slim_int prev_item_type;
	slim_fxp prev_param1_x, prev_param1_y, prev_param2_x, prev_param2_y;
	slim_fxp next_param_x, next_param_y;
	slim_fxp *p;
	slim_fxp tmp;
	slim_int len;
	slim_int i;

	err = SLIM_E_OK;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	prev_item_type = SLIM_FXP_CODE_PATH_M;
#endif
	SLIM_INT_UNINITIALIZE(prev_item_type);

	TFXPCodeIterator_Initialize(&iter, in_src_cls, in_src);
	TFXPCodeBuilder_Initialize(&builder, in_dst_cls, out_dst);
	SLIM_FXP_SET(prev_param1_x, cSlim_fxp_zero);
	SLIM_FXP_SET(prev_param1_y, cSlim_fxp_zero);
	SLIM_FXP_SET(prev_param2_x, cSlim_fxp_zero);
	SLIM_FXP_SET(prev_param2_y, cSlim_fxp_zero);

	while (TFXPCodeIterator_Next(&iter)) {
		item_type = TFXPCodeIterator_ItemType(&iter);
		p   = TFXPCodeIterator_Param(&iter);
		len = TFXPCodeIterator_ParamLength(&iter);

		switch (item_type) {
		case SLIM_FXP_CODE_PATH_M:
		case SLIM_FXP_CODE_PATH_L:
			err = TFXPCodeBuilder_AppendItem(&builder, item_type, 0);
			if (SLIM_E_OK != err) {
				SLIM_EAGLE_TRACE();
				goto finish;
			}

			for (i=0; i<len; ++i) {
				if (TFXPCodeIterator_IsItemRelative(&iter)) {
					if (0 == i%2) {
						SLIM_FXP_ADD(tmp, p[i], prev_param1_x);
					} else {
						SLIM_FXP_ADD(tmp, p[i], prev_param1_y);
					}
					err = TFXPCodeBuilder_AppendParam(&builder, tmp);
				} else {
					err = TFXPCodeBuilder_AppendParam(&builder, p[i]);
				}
				if (SLIM_E_OK != err) {
					SLIM_EAGLE_TRACE();
					goto finish;
				}
			}
			prev_item_type = item_type;
			if (TFXPCodeIterator_IsItemRelative(&iter)) {
				SLIM_FXP_ADD(tmp, p[len-2], prev_param1_x);
				SLIM_FXP_SET(prev_param1_x, tmp);
				SLIM_FXP_ADD(tmp, p[len-1], prev_param1_y);
				SLIM_FXP_SET(prev_param1_y, tmp);
			} else {
				SLIM_FXP_SET(prev_param1_x, p[len-2]);
				SLIM_FXP_SET(prev_param1_y, p[len-1]);
			}
			break;
		case SLIM_FXP_CODE_PATH_C:
		case SLIM_FXP_CODE_PATH_Q:
			err = TFXPCodeBuilder_AppendItem(&builder, TFXPCodeIterator_ItemType(&iter), 0);
			if (SLIM_E_OK != err) {
				SLIM_EAGLE_TRACE();
				goto finish;
			}
			for (i=0; i<len; ++i) {
				if (TFXPCodeIterator_IsItemRelative(&iter)) {
					if (0 == i%2) {
						SLIM_FXP_ADD(tmp, p[i], prev_param1_x);
					} else {
						SLIM_FXP_ADD(tmp, p[i], prev_param1_y);
					}
					err = TFXPCodeBuilder_AppendParam(&builder, tmp);
				} else {
					err = TFXPCodeBuilder_AppendParam(&builder, p[i]);
				}
				if (SLIM_E_OK != err) {
					SLIM_EAGLE_TRACE();
					goto finish;
				}
			}
			prev_item_type = item_type;
			if (TFXPCodeIterator_IsItemRelative(&iter)) {
				SLIM_FXP_ADD(tmp, p[len-2], prev_param1_x);
				SLIM_FXP_SET(prev_param1_x, p[len-2]);
				SLIM_FXP_ADD(tmp, p[len-1], prev_param1_y);
				SLIM_FXP_SET(prev_param1_y, p[len-1]);
				SLIM_FXP_ADD(tmp, p[len-4], prev_param1_x);
				SLIM_FXP_SET(prev_param2_x, p[len-4]);
				SLIM_FXP_ADD(tmp, p[len-3], prev_param1_y);
				SLIM_FXP_SET(prev_param2_y, p[len-3]);
			} else {
				SLIM_FXP_SET(prev_param1_x, p[len-2]);
				SLIM_FXP_SET(prev_param1_y, p[len-1]);
				SLIM_FXP_SET(prev_param2_x, p[len-4]);
				SLIM_FXP_SET(prev_param2_y, p[len-3]);
			}
			break;		
		case SLIM_FXP_CODE_PATH_Z:
			err = TFXPCodeBuilder_AppendItem(&builder, TFXPCodeIterator_ItemType(&iter), 0);
			if (SLIM_E_OK != err) {
				SLIM_EAGLE_TRACE();
				goto finish;
			}
			SLIM_ASSERT(len == 0);
			break;
		case SLIM_FXP_CODE_PATH_S:
			if ((SLIM_FXP_CODE_PATH_C == prev_item_type) || (SLIM_FXP_CODE_PATH_S == prev_item_type) ) {
				SLIM_FXP_SUB(next_param_x, prev_param1_x, prev_param2_x);
				SLIM_FXP_ADD(next_param_x, next_param_x, prev_param1_x);
				SLIM_FXP_SUB(next_param_y, prev_param1_y, prev_param2_y);
				SLIM_FXP_ADD(next_param_y, next_param_y, prev_param1_y);
			} else {
				SLIM_FXP_SET(next_param_x, prev_param1_x);
				SLIM_FXP_SET(next_param_y, prev_param1_y);
			}
			err = TFXPCodeBuilder_AppendItem(&builder, SLIM_FXP_CODE_PATH_C, 0);
			if (SLIM_E_OK != err) {
				SLIM_EAGLE_TRACE();
				goto finish;
			}

			err = TFXPCodeBuilder_AppendParam(&builder, next_param_x);
			if (SLIM_E_OK != err) {
				SLIM_EAGLE_TRACE();
				goto finish;
			}
			err = TFXPCodeBuilder_AppendParam(&builder, next_param_y);
			if (SLIM_E_OK != err) {
				SLIM_EAGLE_TRACE();
				goto finish;
			}
			for (i=0; i<len; ++i) {
				if (TFXPCodeIterator_IsItemRelative(&iter)) {
					if (0 == i%2) {
						SLIM_FXP_ADD(tmp, p[i], prev_param1_x);
					} else {
						SLIM_FXP_ADD(tmp, p[i], prev_param1_y);
					}
					err = TFXPCodeBuilder_AppendParam(&builder, tmp);
				} else {
					err = TFXPCodeBuilder_AppendParam(&builder, p[i]);
				}
				if (SLIM_E_OK != err) {
					SLIM_EAGLE_TRACE();
					goto finish;
				}
			}
			prev_item_type = item_type;
			if (TFXPCodeIterator_IsItemRelative(&iter)) {
				SLIM_FXP_ADD(tmp, p[len-2], prev_param1_x);
				SLIM_FXP_SET(prev_param1_x, p[len-2]);
				SLIM_FXP_ADD(tmp, p[len-1], prev_param1_y);
				SLIM_FXP_SET(prev_param1_y, p[len-1]);
				SLIM_FXP_ADD(tmp, p[len-4], prev_param1_x);
				SLIM_FXP_SET(prev_param2_x, p[len-4]);
				SLIM_FXP_ADD(tmp, p[len-3], prev_param1_y);
				SLIM_FXP_SET(prev_param2_y, p[len-3]);
			} else {
				SLIM_FXP_SET(prev_param1_x, p[len-2]);
				SLIM_FXP_SET(prev_param1_y, p[len-1]);
				SLIM_FXP_SET(prev_param2_x, p[len-4]);
				SLIM_FXP_SET(prev_param2_y, p[len-3]);
			}
			break;
		case SLIM_FXP_CODE_PATH_T:
			if ((SLIM_FXP_CODE_PATH_Q == prev_item_type) || (SLIM_FXP_CODE_PATH_T == prev_item_type) ) {
				SLIM_FXP_SUB(next_param_x, prev_param1_x, prev_param2_x);
				SLIM_FXP_ADD(next_param_x, next_param_x, prev_param1_x);
				SLIM_FXP_SUB(next_param_y, prev_param1_y, prev_param2_y);
				SLIM_FXP_ADD(next_param_y, next_param_y, prev_param1_y);
			} else {
				SLIM_FXP_SET(next_param_x, prev_param1_x);
				SLIM_FXP_SET(next_param_y, prev_param1_y);
			}
			err = TFXPCodeBuilder_AppendItem(&builder, SLIM_FXP_CODE_PATH_Q, 0);
			if (SLIM_E_OK != err) {
				SLIM_EAGLE_TRACE();
				goto finish;
			}
			err = TFXPCodeBuilder_AppendParam(&builder, next_param_x);
			if (SLIM_E_OK != err) {
				SLIM_EAGLE_TRACE();
				goto finish;
			}
			err = TFXPCodeBuilder_AppendParam(&builder, next_param_y);
			if (SLIM_E_OK != err) {
				SLIM_EAGLE_TRACE();
				goto finish;
			}
			for (i=0; i<len; ++i) {
				if (TFXPCodeIterator_IsItemRelative(&iter)) {
					if (0 == i%2) {
						SLIM_FXP_ADD(tmp, p[i], prev_param1_x);
					} else {
						SLIM_FXP_ADD(tmp, p[i], prev_param1_y);
					}
					err = TFXPCodeBuilder_AppendParam(&builder, tmp);
				} else {
					err = TFXPCodeBuilder_AppendParam(&builder, p[i]);
				}
				if (SLIM_E_OK != err) {
					SLIM_EAGLE_TRACE();
					goto finish;
				}
			}
			prev_item_type = item_type;
			if (TFXPCodeIterator_IsItemRelative(&iter)) {
				SLIM_FXP_ADD(tmp, p[len-2], prev_param1_x);
				SLIM_FXP_SET(prev_param1_x, p[len-2]);
				SLIM_FXP_ADD(tmp, p[len-1], prev_param1_y);
				SLIM_FXP_SET(prev_param1_y, p[len-1]);
				SLIM_FXP_ADD(tmp, p[len-4], prev_param1_x);
				SLIM_FXP_SET(prev_param2_x, p[len-4]);
				SLIM_FXP_ADD(tmp, p[len-3], prev_param1_y);
				SLIM_FXP_SET(prev_param2_y, p[len-3]);
			} else {
				SLIM_FXP_SET(prev_param1_x, p[len-2]);
				SLIM_FXP_SET(prev_param1_y, p[len-1]);
				SLIM_FXP_SET(prev_param2_x, p[len-4]);
				SLIM_FXP_SET(prev_param2_y, p[len-3]);
			}
			break;
		case SLIM_FXP_CODE_PATH_H:
			err = TFXPCodeBuilder_AppendItem(&builder, SLIM_FXP_CODE_PATH_L, 0);
			for (i=0; i<len; ++i) {
				if (TFXPCodeIterator_IsItemRelative(&iter)) {
					SLIM_FXP_ADD(tmp, p[i], prev_param1_x);
					err = TFXPCodeBuilder_AppendParam(&builder, tmp);
				} else {
					err = TFXPCodeBuilder_AppendParam(&builder, p[i]);
				}
				if (SLIM_E_OK != err) {
					SLIM_EAGLE_TRACE();
					goto finish;
				}
				err = TFXPCodeBuilder_AppendParam(&builder, prev_param1_y);
				if (SLIM_E_OK != err) {
					SLIM_EAGLE_TRACE();
					goto finish;
				}
			}
			prev_item_type = item_type;
			if (TFXPCodeIterator_IsItemRelative(&iter)) {
				SLIM_FXP_ADD(tmp, p[len-1], prev_param1_x);
				SLIM_FXP_SET(prev_param1_x, tmp);
			} else {
				SLIM_FXP_SET(prev_param1_x, p[len-1]);
			}
			break;
		case SLIM_FXP_CODE_PATH_V:
			err = TFXPCodeBuilder_AppendItem(&builder, SLIM_FXP_CODE_PATH_L, 0);
			for (i=0; i<len; ++i) {
				err = TFXPCodeBuilder_AppendParam(&builder, prev_param1_x);
				if (SLIM_E_OK != err) {
					SLIM_EAGLE_TRACE();
					goto finish;
				}
				if (TFXPCodeIterator_IsItemRelative(&iter)) {
					SLIM_FXP_ADD(tmp, p[i], prev_param1_y);
					err = TFXPCodeBuilder_AppendParam(&builder, tmp);
				} else {
					err = TFXPCodeBuilder_AppendParam(&builder, p[i]);
				}
				if (SLIM_E_OK != err) {
					SLIM_EAGLE_TRACE();
					goto finish;
				}
			}
			prev_item_type = item_type;
			if (TFXPCodeIterator_IsItemRelative(&iter)) {
				SLIM_FXP_ADD(tmp, p[len-1], prev_param1_y);
				SLIM_FXP_SET(prev_param1_y, tmp);
			} else {
				SLIM_FXP_SET(prev_param1_y, p[len-1]);
			}
			break;
		default:
			SLIM_EAGLE_TRACE();
			break;
		}
	}

 finish:
	TFXPCodeIterator_Finalize(&iter);
	TFXPCodeBuilder_Finalize(&builder);

	return err;
}

void
TFXPCodeIterator_Initialize(TFXPCodeIterator* self, TFXPCodeClass* in_cls, TFXPCode* in_code)
{
	self->fCodeClass = in_cls;
	self->fCode      = in_code;
	self->fItemHead  = TLinearArray_LockBuffer(&(in_cls->fItemArray));
	self->fParamHead = TLinearArray_LockBuffer(&(in_cls->fParamArray));
	self->fItemIndex = self->fCode->fItemRange.off - 1;
}

void
TFXPCodeIterator_InitByIter(TFXPCodeIterator* self, TFXPCodeIterator* in_src)
{
	TFXPCodeIterator_Initialize(self, in_src->fCodeClass, in_src->fCode);
	self->fItemIndex = in_src->fItemIndex;
}

void
TFXPCodeIterator_Finalize(TFXPCodeIterator* self)
{
	TLinearArray_UnlockBuffer(&(self->fCodeClass->fParamArray));
	TLinearArray_UnlockBuffer(&(self->fCodeClass->fItemArray));
}

slim_bool
TFXPCodeIterator_Next(TFXPCodeIterator* self)
{
	self->fItemIndex++;

	if (self->fCode->fItemRange.off + self->fCode->fItemRange.len <= self->fItemIndex) {
		/* for safe */
		self->fItemIndex = self->fCode->fItemRange.off - 1;
		self->fItemHead  = slim_nil; 
		self->fParamHead = slim_nil;
		return slim_false;
	}

	return slim_true;
}

#ifdef SLIM_CONFIG_DEBUG
static TString
FXPCode_DebugMakeString(TFXPCodeClass* in_cls, TFXPCode* in_code)
{
	slim_bool ret;
	TFXPCodeIterator iter;
	TString str;
	TStringFormatCookie cookie;

	str = String_NewSS(SLIM_T(""), 0);
	if (!str) { return slim_nil; }

	ret = slim_true;
	TString_ContinueFormat(str, &cookie, 0);
	TFXPCodeIterator_Initialize(&iter, in_cls, in_code);
	while (TFXPCodeIterator_Next(&iter)) {
		slim_bool rel;
		slim_int  plen, i;
		slim_fxp* phead;

		rel = TFXPCodeIterator_IsItemRelative(&iter);
		switch (TFXPCodeIterator_ItemType(&iter)) {
		case SLIM_FXP_CODE_PATH_M:
			ret = TString_FormatCS(str, &cookie, rel ? SLIM_T("m") : SLIM_T("M"));
			break;
		case SLIM_FXP_CODE_PATH_Z:
			ret = TString_FormatCS(str, &cookie, rel ? SLIM_T("z") : SLIM_T("Z"));
			break;
		case SLIM_FXP_CODE_PATH_L:
			ret = TString_FormatCS(str, &cookie, rel ? SLIM_T("l") : SLIM_T("L"));
			break;
		case SLIM_FXP_CODE_PATH_H:
			ret = TString_FormatCS(str, &cookie, rel ? SLIM_T("h") : SLIM_T("H"));
			break;
		case SLIM_FXP_CODE_PATH_V:
			ret = TString_FormatCS(str, &cookie, rel ? SLIM_T("v") : SLIM_T("V"));
			break;
		case SLIM_FXP_CODE_PATH_C:
			ret = TString_FormatCS(str, &cookie, rel ? SLIM_T("c") : SLIM_T("C"));
			break;
		case SLIM_FXP_CODE_PATH_S:
			ret = TString_FormatCS(str, &cookie, rel ? SLIM_T("s") : SLIM_T("S"));
			break;
		case SLIM_FXP_CODE_PATH_Q:
			ret = TString_FormatCS(str, &cookie, rel ? SLIM_T("q") : SLIM_T("Q"));
			break;
		case SLIM_FXP_CODE_PATH_T:
			ret = TString_FormatCS(str, &cookie, rel ? SLIM_T("t") : SLIM_T("T"));
			break;
		case SLIM_FXP_CODE_PATH_A:
			ret = TString_FormatCS(str, &cookie, rel ? SLIM_T("a") : SLIM_T("A"));
			break;
		case SLIM_FXP_CODE_TRFM_MATRIX:
			ret = TString_FormatCS(str, &cookie, SLIM_T("matrix"));
			break;
		case SLIM_FXP_CODE_TRFM_TRANSLATE:
			ret = TString_FormatCS(str, &cookie, SLIM_T("translate"));
			break;
		case SLIM_FXP_CODE_TRFM_SCALE:
			ret = TString_FormatCS(str, &cookie, SLIM_T("scale"));
			break;
		case SLIM_FXP_CODE_TRFM_ROTATE:
			ret = TString_FormatCS(str, &cookie, SLIM_T("rotate"));
			break;
		case SLIM_FXP_CODE_TRFM_SKEWX:
			ret = TString_FormatCS(str, &cookie, SLIM_T("skewX"));
			break;
		case SLIM_FXP_CODE_TRFM_SKEWY:
			ret = TString_FormatCS(str, &cookie, SLIM_T("skewY"));
			break;
		default:
			SLIM_ASSERT(slim_false);
			ret = slim_false;
			break;
		}

		if (!ret) {
			SLIM_EAGLE_TRACE();
			goto finish;
		}

		ret = TString_FormatCS(str, &cookie, SLIM_T("("));
		if (!ret) {
			SLIM_EAGLE_TRACE();
			goto finish;
		}

		plen  = TFXPCodeIterator_ParamLength(&iter);
		phead = TFXPCodeIterator_Param(&iter);
		for (i=0; i<plen; ++i) {
			/* TODO: format fractional part */
			ret = TString_FormatInt(str, &cookie, SLIM_FXP_INT(phead[i]));
			if (!ret) {
				SLIM_EAGLE_TRACE();
				goto finish;
			}

			if (i <plen-1) {
				ret = TString_FormatCS(str, &cookie, SLIM_T(","));
				if (!ret) {
					SLIM_EAGLE_TRACE();
					goto finish;
				}
			}
		}

		ret = TString_FormatCS(str, &cookie, SLIM_T("), "));
		if (!ret) { 
			SLIM_EAGLE_TRACE();
			goto finish;
		}

	}

 finish:
	TFXPCodeIterator_Finalize(&iter);
	TString_EndFormat(str, &cookie);
	if (!ret) {
		TString_Delete(str);
		SLIM_EAGLE_TRACE();
		return slim_nil;
	}

	return str;
}

void
FXPCode_DebugPrint(TFXPCodeClass* in_cls, TFXPCode* in_code)
{
	
	TString    str;
	slim_char* ch;

	str = FXPCode_DebugMakeString(in_cls, in_code);
	SLIM_ASSERT(str);
	
	ch = TString_Lock(str);
	SLIM_DP(("%s", ch));
	TString_Unlock(str);
	TString_Delete(str);
}

slim_int
FXPCode_DebugSize(TFXPCodeClass* in_cls)
{
	return TLinearArray_Length(&(in_cls->fItemArray))*TLinearArray_ItemSize(&(in_cls->fItemArray)) + TLinearArray_Length(&(in_cls->fParamArray))*TLinearArray_ItemSize(&(in_cls->fParamArray));
}
#endif

SLIM_ROM TFXPTuple cSlim_fxp_tuple_zero    = { {0}, {0} };
SLIM_ROM TFXPTuple cSlim_fxp_tuple_invalid = { {SLIM_INT_MAX}, {SLIM_INT_MAX} };

void
TFXPTuple_SetMirror(TFXPTuple* self, TFXPTuple* in_org, TFXPTuple* in_p)
{
	slim_fxp dx, dy;

	SLIM_FXP_SUB(dx, in_org->fX, in_p->fX);
	SLIM_FXP_SUB(dy, in_org->fY, in_p->fY);
	SLIM_FXP_ADD(self->fX, in_org->fX, dx);
	SLIM_FXP_ADD(self->fY, in_org->fY, dy);
}

void
TFXPTuple_SetAdd(TFXPTuple* self, TFXPTuple* in_x, TFXPTuple* in_y)
{
	SLIM_FXP_ADD(self->fX, in_x->fX, in_y->fX); 
	SLIM_FXP_ADD(self->fY, in_x->fY, in_y->fY); 
}

void
TFXPTuple_SetSub(TFXPTuple* self, TFXPTuple* in_x, TFXPTuple* in_y)
{
	SLIM_FXP_SUB(self->fX, in_x->fX, in_y->fX); 
	SLIM_FXP_SUB(self->fY, in_x->fY, in_y->fY); 
}

void
TFXPTuple_SetNegate(TFXPTuple* self, TFXPTuple* in_x)
{
	SLIM_FXP_NEG(self->fX, in_x->fX);
	SLIM_FXP_NEG(self->fY, in_x->fY);
}

SLIM_PRIVATE SLIM_ROM slim_fxp
cSlim_fxp_tuple_border_scaleup   = { 4*SLIM_FXP_PREC };

static slim_int
TFXPTuple_SetEnsureRange(TFXPTuple* self, TFXPTuple* in_x, slim_fxp in_lower, slim_fxp in_upper)
{
	slim_int num_shift;
	slim_fxp d, dx, dy;

	SLIM_FXP_SET(*self, *in_x);

	num_shift = 0;

	SLIM_ASSERT(!TFXPTuple_Equals(in_x, &cSlim_fxp_tuple_zero));
	
	/* 
	 * to check upper bound, 
	 * use max instead of mlength to avoid overflow 
	 */
	SLIM_FXP_ABS(dx, self->fX);
	SLIM_FXP_ABS(dy, self->fY);
	SLIM_FXP_MAX(d, dx, dy);

	if (SLIM_FXP_LT(in_upper, d)) {
		/* too large : cut it down */
		do {
			SLIM_FXP_SRA((self->fX), (self->fX), 1);
			SLIM_FXP_SRA((self->fY), (self->fY), 1);
			SLIM_FXP_SRA(d, d, 1);
			num_shift++;
		} while (SLIM_FXP_LT(in_upper, d));

	} else {

		/* 
		 * to check lower bound, 
		 * use mlength instead of max for utility
		 */
		TFXPTuple_MLength(self, &d);

		if (SLIM_FXP_LT(d, in_lower)) {
			/* too small : cut it up */
			do {
				SLIM_FXP_SLA((self->fX), (self->fX), 1);
				SLIM_FXP_SLA((self->fY), (self->fY), 1);
				SLIM_FXP_SLA(d, d, 1);
				num_shift--;
			} while (SLIM_FXP_LT(d, in_lower));
		}

	}

#ifdef SLIM_CONFIG_DEBUG
	SLIM_FXP_ABS(dx, self->fX);
	SLIM_FXP_ABS(dy, self->fY);
	SLIM_FXP_MAX(d, dx, dy);
	SLIM_ASSERT(SLIM_FXP_LE(d, in_upper));
	TFXPTuple_MLength(self, &d);
	SLIM_FXP_LT(in_lower, d);
#endif 

	return num_shift;
}

slim_int
TFXPTuple_SetEnsureSafe(TFXPTuple* self, TFXPTuple* in_x)
{
	return TFXPTuple_SetEnsureRange(self, in_x, cSlim_fxp_tuple_border_scaleup, cSlim_fxp_safe_to_square_safe);
}

void
TFXPTuple_SetScaled(TFXPTuple* self, TFXPTuple* in_t, slim_fxp in_scale)
{
	SLIM_FXP_MUL(self->fX, in_t->fX, in_scale);
	SLIM_FXP_MUL(self->fY, in_t->fY, in_scale);
}

void
TFXPTuple_SetScaledXY(TFXPTuple* self, TFXPTuple* in_t, slim_fxp in_scale_x, slim_fxp in_scale_y)
{
	SLIM_FXP_MUL(self->fX, in_t->fX, in_scale_x);
	SLIM_FXP_MUL(self->fY, in_t->fY, in_scale_y);
}

SLIM_PRIVATE SLIM_ROM slim_fxp
cSlim_fxp_tuple_normalize_scaleup   = { 256 };

slim_bool
TFXPTuple_SetNormalized(TFXPTuple* self, TFXPTuple* in_t)
{
	slim_fxp len;

	TFXPTuple_SetEnsureRange(self, in_t, cSlim_fxp_tuple_normalize_scaleup, cSlim_fxp_safe_to_square_safe);
	TFXPTuple_LengthSquared(self, &len);
	SLIM_FXP_SQRT(len, len);

#ifdef SLIM_CONFIG_DEBUG
	if (SLIM_FXP_EQL(cSlim_fxp_zero, len)) {
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
#endif /*SLIM_CONFIG_DEBUG*/

	SLIM_FXP_DIV(self->fX, self->fX, len);
	SLIM_FXP_DIV(self->fY, self->fY, len);

	return slim_true;
}


void
TFXPTuple_SetOrthoCW(TFXPTuple* self, TFXPTuple* in_t)
{
	TFXPTuple res;

	/* rotate clockwise */
	SLIM_FXP_NEG(res.fX, in_t->fY);
	SLIM_FXP_SET(res.fY, in_t->fX);
	*self = res;
}

void
TFXPTuple_SetOrthoCCW(TFXPTuple* self, TFXPTuple* in_t)
{
	TFXPTuple res;

	/* rotate counter-clockwise */
	SLIM_FXP_SET(res.fX,  in_t->fY);
	SLIM_FXP_NEG(res.fY,  in_t->fX);
	*self = res;
}

void
TFXPTuple_SetEdgeNormal(TFXPTuple* self, TFXPTuple* in_from, TFXPTuple* in_to)
{
#if 1
	TFXPTuple t;
	SLIM_FXP_SUB(t.fX, in_to->fY, in_from->fY); 
	SLIM_FXP_SUB(t.fY, in_from->fX, in_to->fX); 
	TFXPTuple_SetNormalized(self, &t);
#else
	/* compute normal for bevel */
	TFXPTuple_SetSub(self, in_from, in_to);
	TFXPTuple_SetOrthoCW(self, self);
	TFXPTuple_SetNormalized(self, self);
#endif
}

void
TFXPTuple_SetRotate(TFXPTuple* self, TFXPTuple* in_src, slim_fxp in_angle)
{
	slim_fxp_h sin, nsin, cos, x_src, y_src, p, q, x_rotated, y_rotated;

	slim_trig_sin_cos(in_angle, &sin, &cos);
	SLIM_FXP_H_NEG(nsin, sin);

	SLIM_FXP_H_SET_FXP(x_src, in_src->fX);
	SLIM_FXP_H_SET_FXP(y_src, in_src->fY);

	SLIM_FXP_H_MUL(p, cos, x_src);
	SLIM_FXP_H_MUL(q, nsin, y_src);
	SLIM_FXP_H_ADD(x_rotated, p, q);

	SLIM_FXP_H_MUL(p, sin, x_src);
	SLIM_FXP_H_MUL(q, cos, y_src);
	SLIM_FXP_H_ADD(y_rotated, p, q);

	SLIM_FXP_SET_FXP_H(self->fX, x_rotated);
	SLIM_FXP_SET_FXP_H(self->fY, y_rotated);
}

void
TFXPTuple_LengthSquared(TFXPTuple* self, slim_fxp* out_lensq)
{
	slim_fxp x, y;

	x = self->fX;
	y = self->fY;

	if (SLIM_FXP_ABS_LT(x, cSlim_fxp_safe_to_square)) {
		SLIM_FXP_MUL(x, x, x);
	} else {
		SLIM_FXP_MUL_SAFE(x, x, x);
	}

	if (SLIM_FXP_ABS_LT(y, cSlim_fxp_safe_to_square)) {
		SLIM_FXP_MUL(y, y, y);
	} else {
		SLIM_FXP_MUL_SAFE(y, y, y);
	}

	SLIM_ASSERT(SLIM_FXP_GEZ(x) && SLIM_FXP_GEZ(y));
	SLIM_FXP_ADD(*out_lensq, x, y);
}

void
TFXPTuple_Length(TFXPTuple* self, slim_fxp* out_len)
{
	slim_fxp ax, ay, x2, y2, lensq, len;
	slim_int i;

	i = 0;
	SLIM_FXP_ABS(ax, self->fX);
	SLIM_FXP_ABS(ay, self->fY);

	while (!SLIM_FXP_LT(ax, cSlim_fxp_safe_to_square_safe) ||
		   !SLIM_FXP_LT(ay, cSlim_fxp_safe_to_square_safe)) {
		SLIM_FXP_SRA(ax, ax, 1);
		SLIM_FXP_SRA(ay, ay, 1);
		i++;
	}
	
	/* TODO: handle overflow */
	SLIM_FXP_MUL_SAFE(x2, ax, ax);
	SLIM_FXP_MUL_SAFE(y2, ay, ay);
	SLIM_FXP_ADD(lensq, x2, y2);
	SLIM_FXP_SQRT(len, lensq);
	SLIM_FXP_SLA(len, len, i);

	*out_len = len;
}

void
TFXPTuple_MLength(TFXPTuple* self, slim_fxp* out_len)
{
	slim_fxp ax, ay;
	SLIM_FXP_ABS(ax, self->fX);
	SLIM_FXP_ABS(ay, self->fY);
	SLIM_FXP_ADD(*out_len, ax, ay);
}

void
FXPTuple_Dot(TFXPTuple* in_x, TFXPTuple* in_y, slim_fxp* out_n)
{
	slim_fxp xx, yy;

	SLIM_ASSERT(SLIM_FXP_SAFE_TO_MUL(in_x->fX, in_y->fY));
	SLIM_ASSERT(SLIM_FXP_SAFE_TO_MUL(in_x->fY, in_y->fX));
	SLIM_FXP_MUL(xx, in_x->fX, in_y->fX);
	SLIM_FXP_MUL(yy, in_y->fY, in_x->fY);
	SLIM_FXP_ADD(*out_n, xx, yy);
}


void
FXPTuple_CrossZ(TFXPTuple* in_x, TFXPTuple* in_y, slim_fxp* out_n)
{
	slim_fxp xy, yx;

	SLIM_ASSERT(SLIM_FXP_SAFE_TO_MUL(in_x->fX, in_y->fY));
	SLIM_ASSERT(SLIM_FXP_SAFE_TO_MUL(in_x->fY, in_y->fX));
	SLIM_FXP_MUL(xy, in_x->fX, in_y->fY);
	SLIM_FXP_MUL(yx, in_y->fX, in_x->fY);
	SLIM_FXP_SUB(*out_n, xy, yx);
}


void
FXPTuple_MDistance(TFXPTuple* in_t0, TFXPTuple* in_t1, slim_fxp* out_d)
{
	slim_fxp dx, dy;

	SLIM_FXP_SUB(dx, in_t0->fX, in_t1->fX);
	SLIM_FXP_ABS(dx, dx);
	SLIM_FXP_SUB(dy, in_t0->fY, in_t1->fY);
	SLIM_FXP_ABS(dy, dy);
	SLIM_FXP_ADD(*out_d, dx, dy);
}

void
FXPTuple_Distance(TFXPTuple* in_t0, TFXPTuple* in_t1, slim_fxp* out_d)
{
	TFXPTuple d;
	TFXPTuple_SetSub(&d, in_t0, in_t1);
	TFXPTuple_Length(&d, out_d);
}

slim_int
TFXPCodeBuilder_AppendTuple(TFXPCodeBuilder* self, TFXPTuple* in_t)
{
#ifdef SLIM_EAGLE_CONFIG_USE_PARAMAPPEND
	slim_bool ok;
	TFXPCodeParamAppend append;

	ok = TFXPCodeBuilder_StartAppend(self, &append, SLIM_FXP_SIZEOF(TFXPTuple));
	if (!ok) {
		return SLIM_E_NOMEM;
	}

	TFXPCodeBuilder_AppendParams(self, &append, (slim_fxp*)in_t, SLIM_FXP_SIZEOF(TFXPTuple));
	TFXPCodeBuilder_EndAppend(self, &append);

	return SLIM_E_OK;
#else
	slim_int ret;

	ret = TFXPCodeBuilder_AppendParam(self, in_t->fX);
	if (SLIM_E_OK != ret) {
		SLIM_EAGLE_TRACE();
		return ret;
	}

	ret = TFXPCodeBuilder_AppendParam(self, in_t->fY);
	if (SLIM_E_OK != ret) {
		SLIM_EAGLE_TRACE();
		return ret;
	}

	return SLIM_E_OK;
#endif
}

slim_int
TFXPCodeBuilder_AppendTupleInt(TFXPCodeBuilder* self, slim_int in_x, slim_int in_y)
{
	TFXPTuple t;
	TFXPTuple_SetInt(&t, in_x, in_y);
	return TFXPCodeBuilder_AppendTuple(self, &t);
}


/*  */
void
TFXPRect_SetNil(TFXPRect *self)
{
	SLIM_FXP_SET(self->fX, cSlim_fxp_min);
	SLIM_FXP_SET(self->fY, cSlim_fxp_min);
	SLIM_FXP_SET(self->fWidth, cSlim_fxp_min);
	SLIM_FXP_SET(self->fHeight, cSlim_fxp_min);
}

void
TFXPRect_SetXYWH(TFXPRect* self, slim_fxp in_x, slim_fxp in_y, slim_fxp in_w, slim_fxp in_h)
{
	self->fX      = in_x;
	self->fY      = in_y;
	self->fWidth  = in_w;
	self->fHeight = in_h;
}

void
TFXPRect_SetXYWHInt(TFXPRect* self, slim_int in_x, slim_int in_y, slim_int in_w, slim_int in_h)
{
	SLIM_FXP_SET_INT(self->fX, in_x);
	SLIM_FXP_SET_INT(self->fY, in_y);
	SLIM_FXP_SET_INT(self->fWidth, in_w);
	SLIM_FXP_SET_INT(self->fHeight, in_h);
}

slim_bool
TFXPRect_IsNil(TFXPRect *self)
{
	return (SLIM_FXP_EQL(self->fX, cSlim_fxp_min)
			&& SLIM_FXP_EQL(self->fY, cSlim_fxp_min)
			&& SLIM_FXP_EQL(self->fWidth, cSlim_fxp_min)
			&& SLIM_FXP_EQL(self->fHeight, cSlim_fxp_min));
}

slim_bool
TFXPRect_IsEmpty(TFXPRect *self)
{
	return (SLIM_FXP_EQL(self->fWidth, cSlim_fxp_zero)
			|| SLIM_FXP_EQL(self->fHeight, cSlim_fxp_zero));
}

slim_bool
TFXPRect_IsEqual(TFXPRect *self, TFXPRect *in_rect)
{
	return (SLIM_FXP_EQL(self->fX, in_rect->fX)
			&& SLIM_FXP_EQL(self->fY, in_rect->fY)
			&& SLIM_FXP_EQL(self->fWidth, in_rect->fWidth)
			&& SLIM_FXP_EQL(self->fHeight, in_rect->fHeight));
}

void
TFXPRect_Rect(TFXPRect* self, TRect* out_rect)
{
	slim_fxp r, b;

	SLIM_FXP_ADD(r,  self->fX, self->fWidth);
	SLIM_FXP_ADD(b, self->fY, self->fHeight);

	out_rect->fX = SLIM_FXP_IFLOOR(self->fX);
	out_rect->fY = SLIM_FXP_IFLOOR(self->fY);
	out_rect->fWidth  = SLIM_FXP_ICEIL(r) - out_rect->fX;
	out_rect->fHeight = SLIM_FXP_ICEIL(b) - out_rect->fY;

}

/*  */

void
TTransformBuilder_Initialize(TTransformBuilder* self, TFXPTransform* in_target)
{
	self->fTarget = in_target;
}

void
TTransformBuilder_Finalize(TTransformBuilder* self)
{

}

slim_int
TTransformBuilder_Append(TTransformBuilder* self, slim_int in_type, slim_fxp* in_params, slim_int in_plen)
{
	TFXPTransform local;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(&local, 0, sizeof(TFXPTransform));
#endif

	switch (in_type) {
	case SLIM_FXP_CODE_TRFM_MATRIX:
		SLIM_ASSERT(6 == in_plen);
		TFXPTransform_SetMatrix(&local, in_params[0], in_params[2], in_params[4], in_params[1], in_params[3], in_params[5]);
		break;
	case SLIM_FXP_CODE_TRFM_TRANSLATE:
		switch (in_plen) {
		case 1:
			TFXPTransform_SetTranslate(&local, in_params[0], cSlim_fxp_zero);
			break;
		case 2:
			TFXPTransform_SetTranslate(&local, in_params[0], in_params[1]);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_FXP_CODE_TRFM_SCALE:
		switch (in_plen) {
		case 1:
				TFXPTransform_SetScale(&local, in_params[0], in_params[0]);
			break;
		case 2:
			TFXPTransform_SetScale(&local, in_params[0], in_params[1]);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_FXP_CODE_TRFM_ROTATE:
		switch (in_plen) {
		case 1:
			TFXPTransform_SetRotate(&local, in_params[0]);
			break;
		case 3:
			TFXPTransform_SetCenterRotate(&local, in_params[0], in_params[1], in_params[2]);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		break;
	case SLIM_FXP_CODE_TRFM_SKEWX:
		SLIM_ASSERT(1 == in_plen);
		TFXPTransform_SetSkewX(&local, in_params[0]);
		break;
	case SLIM_FXP_CODE_TRFM_SKEWY:
		SLIM_ASSERT(1 == in_plen);
		TFXPTransform_SetSkewY(&local, in_params[0]);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	TFXPTransform_SetAccumulate(self->fTarget, self->fTarget, &local);

	/* TODO: overflow check */

	return SLIM_E_OK;
}

slim_int
TransformBuilder_Build(TFXPCodeClass* in_ccls, TFXPCode* in_code, TFXPTransform* out_trans)
{
	slim_int err;
	TTransformBuilder builder;
	TFXPCodeIterator  iter;
	TFXPTransform tm;

	err = SLIM_E_OK;
	TFXPTransform_SetIdentity(&tm);
	TFXPCodeIterator_Initialize(&iter, in_ccls, in_code);
	TTransformBuilder_Initialize(&builder, &tm);
	while (TFXPCodeIterator_Next(&iter)) {
		err = TTransformBuilder_Append(&builder, TFXPCodeIterator_ItemType(&iter), TFXPCodeIterator_Param(&iter), TFXPCodeIterator_ParamLength(&iter));
		if (SLIM_E_OK != err) {
			SLIM_EAGLE_TRACE();
			break;
		}
	}
	TTransformBuilder_Finalize(&builder);
	TFXPCodeIterator_Finalize(&iter);
	
	if (SLIM_E_OK == err) {
		*out_trans = tm;
	}

	return err;
}

/*
 * slim_trig : trigonometric function
 */

typedef slim_int slim_trig_fxp;

#include "slim_trig_tbl.txt"

#define SLIM_ANGLE_90 (90 * SLIM_FXP_PREC)
#define SLIM_ANGLE_180 (180 * SLIM_FXP_PREC)
#define SLIM_ANGLE_360 (360 * SLIM_FXP_PREC)

void
slim_trig_sin_cos(slim_fxp in_angle, slim_fxp_h *out_sin, slim_fxp_h *out_cos)
{
	slim_trig_fxp x, y;
	slim_int sighn_x, sighn_y;
	slim_int target, current = 0;
	slim_int i;

	target = in_angle.n % SLIM_ANGLE_360;
	if (target < 0)
		target += SLIM_ANGLE_360;
	if (target > SLIM_ANGLE_180) {
		target = -target + SLIM_ANGLE_360;
		sighn_y = -1;
	} else {
		sighn_y = 1;
	}
	if (target > SLIM_ANGLE_90) {
		target = -target + SLIM_ANGLE_180;
		sighn_x = -1;
	} else {
		sighn_x = 1;
	}

	target = SLIM_FXP_TO_TRIG_ANGLE(target);
	x = SLIM_TRIG_FXP_ACCUM_COS;
	y = 0;

	for (i = 0; i < SLIM_ARRAYSIZE(cSlim_trig_angle_table); i++) {
		slim_trig_fxp next_x;

		if (target > current) {
			next_x = x - (y >> i);
			y = (x >> i) + y;
			x = next_x;
			current += cSlim_trig_angle_table[i];
		} else {
			next_x = x + (y >> i);
			y = -(x >> i) + y;
			x = next_x;
			current -= cSlim_trig_angle_table[i];
		}
	}

	SLIM_FXP_H_SET_SLIM_TRIG_FXP(*out_sin, sighn_y * y);
	SLIM_FXP_H_SET_SLIM_TRIG_FXP(*out_cos, sighn_x * x);

	return;
}

slim_bool
TRect_EAGLE_IntersectRect(TRect *self, TRect *in_r, TRect *out_r)
{
	slim_int r0r, r0b, r1r, r1b;
	TRect rect;

	r0r = self->fX + self->fWidth;
	r0b = self->fY + self->fHeight;
	r1r = in_r->fX + in_r->fWidth;
	r1b = in_r->fY + in_r->fHeight;

	rect.fX = SLIM_MAX(self->fX, in_r->fX);
	rect.fWidth = SLIM_MIN(r0r, r1r) - rect.fX;
	rect.fWidth = SLIM_MAX(0, rect.fWidth);

	rect.fY = SLIM_MAX(self->fY, in_r->fY);
	rect.fHeight = SLIM_MIN(r0b, r1b) - rect.fY;
	rect.fHeight = SLIM_MAX(0, rect.fHeight);

	if (out_r)
		*out_r = rect;

	return rect.fWidth && rect.fHeight;
}

void
TRect_EAGLE_UnionRect(TRect *self, TRect *in_r, TRect *out_r)
{
	slim_int r0r, r0b, r1r, r1b;

	SLIM_ASSERT(out_r);

	r0r = self->fX + self->fWidth;
	r0b = self->fY + self->fHeight;
	r1r = in_r->fX + in_r->fWidth;
	r1b = in_r->fY + in_r->fHeight;
	out_r->fX = SLIM_MIN(self->fX, in_r->fX);
	out_r->fWidth = SLIM_MAX(r0r, r1r) - out_r->fX;
	out_r->fY = SLIM_MIN(self->fY, in_r->fY);
	out_r->fHeight = SLIM_MAX(r0b, r1b) - out_r->fY;
}

void
TRect_EAGLE_SetXYWHFxp(TRect* self, slim_fxp in_x, slim_fxp in_y, slim_fxp in_w, slim_fxp in_h)
{
	TFXPRect fr;
	TFXPRect_SetXYWH(&fr, in_x, in_y, in_w, in_h);
	TFXPRect_Rect(&fr, self);
}

#endif /* SLIM_CONFIG_USE_EAGLE */
