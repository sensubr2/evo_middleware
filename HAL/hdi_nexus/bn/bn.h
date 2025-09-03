/***************************************************************************
 *  Copyright (c) 2004-2007, Broadcom Corporation
 *  All Rights Reserved
 *  Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 *  $brcm_Workfile: bn.h $
 *  $brcm_Revision: cnovak_97454_NDS_HDI4/1 $
 *  $brcm_Date: 9/18/07 12:01a $
 *
 *  Module Description: Digital Signature Algorithm - FIPS-186
 *  Originally Provided By Jiang FU
 *
 *  Revision History:
 *
 *  $brcm_Log: /HDI/Hdi_4/bn/bn.h $
 * 
 * cnovak_97454_NDS_HDI4/1   9/18/07 12:01a cnovak
 * CSP114793:
 * 
 * 1   4/15/05 3:54p anikzad
 * Adding support for SRM List in HDMI/HDCP
 * 
 ***************************************************************************/



#ifndef _BN_H
#define _BN_H

#ifdef __cplusplus
extern "C"
{
#endif

//#include <memory.h>
#include <limits.h>
#include <string.h>

/* openssl-0.9.7d bn.h */
#define BN_FLG_MALLOCED		0x01
#define BN_FLG_STATIC_DATA	0x02
#define BN_FLG_FREE		0x8000	/* used for debuging */
//the follow macro are used for 32bit machine
#define BN_ULLONG	unsigned long long
#define BN_ULONG	unsigned long
#define BN_LONG		long
#define BN_BITS		64
#define BN_BYTES	4
#define BN_BITS2	32
#define BN_BITS4	16
#define BN_MASK2	(0xffffffffL)
#define BN_MASK2l	(0xffff)
#define BN_TBIT		(0x80000000L)

typedef struct bignum_st
{
	BN_ULONG *d;	/* Pointer to an array of 'BN_BITS2' bit chunks. */
	int top;			/* Index of last used d +1. */
	/* The next are internal book keeping for bn_expand. */
	int dmax;			/* Size of the d array. */
	int neg;			/* one if the number is negative */
	int flags;
} BIGNUM;

typedef struct bn_blinding_st
{
	int init;
	BIGNUM *A;
	BIGNUM *Ai;
	BIGNUM *mod; /* just a reference */
	unsigned long thread_id; /* added in OpenSSL 0.9.6j and 0.9.7b;
							 * used only by crypto/rsa/rsa_eay.c, rsa_lib.c */
} BN_BLINDING;

/* Used for montgomery multiplication */
typedef struct bn_mont_ctx_st
{
	int ri;        /* number of bits in R */
	BIGNUM RR;     /* used to convert to montgomery form */
	BIGNUM N;      /* The modulus */
	BIGNUM Ni;     /* R*(1/R mod N) - N*Ni = 1
				   * (Ni is only stored for bignum algorithm) */
	BN_ULONG n0;   /* least significant word of Ni */
	int flags;
} BN_MONT_CTX;

/* Used for temp variables (declaration hidden in bn_lcl.h) */
typedef struct bignum_ctx BN_CTX;

#define BN_set_flags(b,n)	((b)->flags|=(n))
#define BN_get_flags(b,n)	((b)->flags&(n))
#define BN_num_bytes(a)	((BN_num_bits(a)+7)/8)
#define bn_wexpand(a,words) (((words) <= (a)->dmax)?(a):bn_expand2((a),(words)))
#define bn_expand(a,bits) ((((((bits+BN_BITS2-1))/BN_BITS2)) <= (a)->dmax)?\
	(a):bn_expand2((a),(bits)/BN_BITS2+1))
#define bn_fix_top(a) \
        { \
        BN_ULONG *ftl; \
	if ((a)->top > 0) \
		{ \
		for (ftl= &((a)->d[(a)->top-1]); (a)->top > 0; (a)->top--) \
		if (*(ftl--)) break; \
		} \
	}
#define BN_abs_is_word(a,w) (((a)->top == 1) && ((a)->d[0] == (BN_ULONG)(w)))
#define BN_is_zero(a)       (((a)->top == 0) || BN_abs_is_word(a,0))
#define BN_is_one(a)        (BN_abs_is_word((a),1) && !(a)->neg)
#define BN_is_odd(a)	    (((a)->top > 0) && ((a)->d[0] & 1))
#define BN_is_word(a,w)     ((w) ? BN_abs_is_word((a),(w)) && !(a)->neg : \
                                   BN_is_zero((a)))
#define BN_one(a)	(BN_set_word((a),1))
#define BN_zero(a)	(BN_set_word((a),0))
#define BN_mod(rem,m,d,ctx) BN_div(NULL,(rem),(m),(d),(ctx))

/*bn_lib.cpp*/
void BN_init(BIGNUM *);
BIGNUM *BN_new(void);
int	BN_num_bits(const BIGNUM *a);
BIGNUM *bn_expand2(BIGNUM *b, int words);
int	BN_set_word(BIGNUM *a, BN_ULONG w);
BIGNUM *BN_bin2bn(const unsigned char *s, int len, BIGNUM *ret);
int BN_bn2bin(const BIGNUM *a, unsigned char *to);
int BN_ucmp(const BIGNUM *a, const BIGNUM *b);
void BN_clear_free(BIGNUM *a);
BIGNUM *BN_copy(BIGNUM *a, const BIGNUM *b);
int BN_set_bit(BIGNUM *a, int n);
int BN_is_bit_set(const BIGNUM *a, int n);
void BN_free(BIGNUM *a);
int BN_mask_bits(BIGNUM *a, int n);
const BIGNUM *BN_value_one(void);
int BN_cmp(const BIGNUM *a, const BIGNUM *b);

/*bn_ctx.cpp*/
BN_CTX *BN_CTX_new(void);
void BN_CTX_free(BN_CTX *ctx);
void BN_CTX_start(BN_CTX *ctx);
BIGNUM *BN_CTX_get(BN_CTX *ctx);
void BN_CTX_end(BN_CTX *ctx);

/*bn_exp.cpp*/
int BN_mod_exp_mont(BIGNUM *rr, const BIGNUM *a, const BIGNUM *p,
					const BIGNUM *m, BN_CTX *ctx, BN_MONT_CTX *in_mont);
int BN_mod_exp_mont_word(BIGNUM *rr, BN_ULONG a, const BIGNUM *p,
						 const BIGNUM *m, BN_CTX *ctx, BN_MONT_CTX *in_mont);

/*bn_mont.cpp*/
int BN_mod_mul_montgomery(BIGNUM *r, const BIGNUM *a, const BIGNUM *b,
						  BN_MONT_CTX *mont, BN_CTX *ctx);
#define BN_to_montgomery(r,a,mont,ctx)	BN_mod_mul_montgomery(\
	(r),(a),&((mont)->RR),(mont),(ctx))
int BN_from_montgomery(BIGNUM *ret, const BIGNUM *a, BN_MONT_CTX *mont,
					   BN_CTX *ctx);
BN_MONT_CTX *BN_MONT_CTX_new(void);
int BN_MONT_CTX_set(BN_MONT_CTX *mont, const BIGNUM *mod, BN_CTX *ctx);
void BN_MONT_CTX_free(BN_MONT_CTX *mont);

/*bn_gcd.cpp*/
BIGNUM *BN_mod_inverse(BIGNUM *in,
					   const BIGNUM *a, const BIGNUM *n, BN_CTX *ctx);

/*bn_mod.cpp*/
int BN_nnmod(BIGNUM *r, const BIGNUM *m, const BIGNUM *d, BN_CTX *ctx);
int BN_mod_mul(BIGNUM *r, const BIGNUM *a, const BIGNUM *b, const BIGNUM *m,
			   BN_CTX *ctx);

/*bn_div.cpp*/
int BN_div(BIGNUM *dv, BIGNUM *rem, const BIGNUM *m, const BIGNUM *d,
		   BN_CTX *ctx);

/*bn_shift.cpp*/
int BN_lshift1(BIGNUM *r, const BIGNUM *a);
int BN_rshift1(BIGNUM *r, const BIGNUM *a);
int BN_lshift(BIGNUM *r, const BIGNUM *a, int n);
int BN_rshift(BIGNUM *r, const BIGNUM *a, int n);


/*bn_add.cpp*/
int BN_add(BIGNUM *r, const BIGNUM *a, const BIGNUM *b);
int BN_uadd(BIGNUM *r, const BIGNUM *a, const BIGNUM *b);
int BN_usub(BIGNUM *r, const BIGNUM *a, const BIGNUM *b);
int BN_sub(BIGNUM *r, const BIGNUM *a, const BIGNUM *b);

/*bn_asm.cpp*/
BN_ULONG bn_mul_add_words(BN_ULONG *rp, const BN_ULONG *ap, int num, BN_ULONG w);
BN_ULONG bn_mul_words(BN_ULONG *rp, const BN_ULONG *ap, int num, BN_ULONG w);
void bn_sqr_words(BN_ULONG *r, const BN_ULONG *a, int n);
BN_ULONG bn_add_words(BN_ULONG *r, const BN_ULONG *a, const BN_ULONG *b, int n);

/*bn_word.cpp*/
int BN_add_word(BIGNUM *a, BN_ULONG w);
int BN_sub_word(BIGNUM *a, BN_ULONG w);
int BN_mul_word(BIGNUM *a, BN_ULONG w);

/*bn_mul.cpp*/
int BN_mul(BIGNUM *r, const BIGNUM *a, const BIGNUM *b, BN_CTX *ctx);

/*bn_sqr.cpp*/
int BN_sqr(BIGNUM *r, const BIGNUM *a, BN_CTX *ctx);

/*bn_print.cpp*/
char *BN_bn2hex(const BIGNUM *a);
int BN_hex2bn(BIGNUM **bn, const char *a);
int BN_print(const BIGNUM *a);

//-jfu in c++, void* cannot assign to unsigned char*
/*mem_clr.c*/
void OPENSSL_cleanse(void *ptr, size_t len);

/*bn_exp2.cpp*/
int BN_mod_exp2_mont(BIGNUM *rr, const BIGNUM *a1, const BIGNUM *p1,
					 const BIGNUM *a2, const BIGNUM *p2, const BIGNUM *m,
					 BN_CTX *ctx, BN_MONT_CTX *in_mont);

#ifdef __cplusplus
}
#endif

#endif //_BN_H

