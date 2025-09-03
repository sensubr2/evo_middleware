/***************************************************************************
 *  Copyright (c) 2004-2008, Broadcom Corporation
 *  All Rights Reserved
 *  Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 *  $brcm_Workfile: dsa.cpp $
 *  $brcm_Revision: 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/1 $
 *  $brcm_Date: 7/14/08 3:06p $
 *
 *  Module Description: Digital Signature Algorithm - FIPS-186
 *  Originally Provided By Jiang FU
 *
 *  Revision History:
 *
 *  $brcm_Log: /HDI/Hdi_4/bn/dsa.cpp $
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/1   7/14/08 3:06p cnovak
 * CSP174702: Checkpoint. Porting to 7325.
 * 
 * cnovak_97454_NDS_HDI4/1   9/18/07 12:05a cnovak
 * CSP114793:
 *
 * 3   9/23/05 11:13a anikzad
 * Removed all BKNI_Printf calls and replace w/ BDBG_MSG.
 *
 * 2   7/20/05 2:06p anikzad
 * Removed a printf statement.
 *
 * 1   4/15/05 8:53a anikzad
 * DSA Algorithm to support HDCP/HDMI Signature verification
 *
 ***************************************************************************/

#include "bstd.h"
#include "bkni.h"
#include "ucos.h"

#include <stdlib.h>

#include "dsa.h"
#include "balcore_base.h"	/* Macros to get the various handles */

BDBG_MODULE(balsrm);

// we really need these, but someone should get the real optimized version for the mips
// htoh indicates possible unaligned data pointed to by pVals.

unsigned long int htohl(const unsigned char *pVal)
{
    unsigned long int tmp;
    unsigned char *ptmp = (unsigned char *) &tmp;
    *ptmp++ = *pVal++;
    *ptmp++ = *pVal++;
    *ptmp++ = *pVal++;
    *ptmp   = *pVal ;
    return tmp;
}

unsigned short int htohs(const unsigned char *pVal)
{
    unsigned short int tmp;
    unsigned char *ptmp = (unsigned char *) &tmp;
    *ptmp++ = *pVal++;
    *ptmp   = *pVal ;
    return tmp;
}


/* -jfu own implementation */
DSA_SIG *DSA_SIG_new()
{
	DSA_SIG *ret;

	ret=(DSA_SIG *)BKNI_Malloc(sizeof(DSA_SIG));

	ret->r=NULL;
	ret->s=NULL;
	return(ret);
}

void DSA_SIG_free(DSA_SIG *sig)
{
	if (sig==NULL) return;

	if (sig->r != NULL) BN_clear_free(sig->r);
	BDBG_MSG(("cleared r"));
	if (sig->s != NULL) BN_clear_free(sig->s);
	BDBG_MSG(("cleared s"));
	free(sig);
}

void DSA_print(const DSA *dsa)
{
	if (dsa->p)
	{
		BDBG_MSG(("\np:"));
		BN_print(dsa->p);
	}
	if (dsa->q)
	{
		BDBG_MSG(("\nq:"));
		BN_print(dsa->q);
	}
	if (dsa->g)
	{
		BDBG_MSG(("\ng:"));
		BN_print(dsa->g);
	}
	if (dsa->priv_key)
	{
		BDBG_MSG(("\nx:"));
		BN_print(dsa->priv_key);
	}
	if (dsa->pub_key)
	{
		BDBG_MSG(("\ny:"));
		BN_print(dsa->pub_key);
	}
	if (dsa->k)
	{
		BDBG_MSG(("\nk:"));
		BN_print(dsa->k);
	}
}

void DSA_SIG_print(const DSA_SIG *sig)
{
	if (sig->r)
	{
		BDBG_MSG(("\nsignature r:"));
		BN_print(sig->r);
	}
	if (sig->s)
	{
		BDBG_MSG(("\nsignature s:"));
		BN_print(sig->s);
	}
}

/* openssl-0.9.7d dsa_ossl.c */
static int dsa_sign_setup(DSA *dsa, BN_CTX *ctx_in, BIGNUM **kinvp, BIGNUM **rp)
{
	BN_CTX *ctx;
	BIGNUM *kinv=NULL,*r=NULL;
	int ret=0;

	if (!dsa->p || !dsa->q || !dsa->g)
	{
		BDBG_MSG(("DSA_F_DSA_SIGN_SETUP,DSA_R_MISSING_PARAMETERS"));
		return 0;
	}

	//-jfu BN_init(&k);

	if (ctx_in == NULL)
	{
		if ((ctx=BN_CTX_new()) == NULL) goto err;
	}
	else
		ctx=ctx_in;

	if ((r=BN_new()) == NULL) goto err;
	kinv=NULL;

	/*-jfu
	// Get random k
	do
	if (!BN_rand_range(&k, dsa->q)) goto err;
	while (BN_is_zero(&k));

	if ((dsa->method_mont_p == NULL) && (dsa->flags & DSA_FLAG_CACHE_MONT_P))
	{
		if ((dsa->method_mont_p=(char *)BN_MONT_CTX_new()) != NULL)
			if (!BN_MONT_CTX_set((BN_MONT_CTX *)dsa->method_mont_p,
				dsa->p,ctx)) goto err;
	}*/

	/* Compute r = (g^k mod p) mod q */
	if (!BN_mod_exp_mont(r,dsa->g,dsa->k,dsa->p,ctx,
		(BN_MONT_CTX *)dsa->method_mont_p)) goto err;
	if (!BN_mod(r,r,dsa->q,ctx)) goto err;

	/* Compute  part of 's = inv(k) (m + xr) mod q' */
	if ((kinv=BN_mod_inverse(NULL,dsa->k,dsa->q,ctx)) == NULL) goto err;

	if (*kinvp != NULL) BN_clear_free(*kinvp);
	*kinvp=kinv;
	kinv=NULL;
	if (*rp != NULL) BN_clear_free(*rp);
	*rp=r;
	ret=1;
err:
	if (!ret)
	{
		BDBG_MSG(("DSA_F_DSA_SIGN_SETUP,ERR_R_BN_LIB"));
		if (kinv != NULL) BN_clear_free(kinv);
		if (r != NULL) BN_clear_free(r);
	}
	if (ctx_in == NULL) BN_CTX_free(ctx);
	if (kinv != NULL) BN_clear_free(kinv);
	//-jfu BN_clear_free(&k);
	return(ret);
}

static DSA_SIG *dsa_do_sign(const unsigned char *dgst, int dlen, DSA *dsa)
{
	BIGNUM *kinv=NULL,*r=NULL,*s=NULL;
	BIGNUM m;
	BIGNUM xr;
	BN_CTX *ctx=NULL;
	int i,reason=ERR_R_BN_LIB;
	DSA_SIG *ret=NULL;

	BN_init(&m);
	BN_init(&xr);

	if (!dsa->p || !dsa->q || !dsa->g)
	{
		reason=DSA_R_MISSING_PARAMETERS;
		goto err;
	}

	s=BN_new();
	if (s == NULL) goto err;

	i=BN_num_bytes(dsa->q); /* should be 20 */
	if ((dlen > i) || (dlen > 50))
	{
		reason=DSA_R_DATA_TOO_LARGE_FOR_KEY_SIZE;
		goto err;
	}

	ctx=BN_CTX_new();
	if (ctx == NULL) goto err;

	if ((dsa->kinv == NULL) || (dsa->r == NULL))
	{
		if (!dsa_sign_setup(dsa,ctx,&kinv,&r)) goto err;
	}
	else
	{
		kinv=dsa->kinv;
		dsa->kinv=NULL;
		r=dsa->r;
		dsa->r=NULL;
	}

	if (BN_bin2bn(dgst,dlen,&m) == NULL) goto err;

	/* Compute  s = inv(k) (m + xr) mod q */
	if (!BN_mod_mul(&xr,dsa->priv_key,r,dsa->q,ctx)) goto err;/* s = xr */
	if (!BN_add(s, &xr, &m)) goto err;		/* s = m + xr */
	if (BN_cmp(s,dsa->q) > 0)
		BN_sub(s,s,dsa->q);
	if (!BN_mod_mul(s,s,kinv,dsa->q,ctx)) goto err;

	ret=DSA_SIG_new();
	if (ret == NULL) goto err;
	ret->r = r;
	ret->s = s;

err:
	if (!ret)
	{
		BDBG_MSG(("DSA_F_DSA_DO_SIGN,reason=%d",reason));
		BN_free(r);
		BN_free(s);
	}
	if (ctx != NULL) BN_CTX_free(ctx);
	BN_clear_free(&m);
	BN_clear_free(&xr);
	if (kinv != NULL) /* dsa->kinv is NULL now if we used it */
		BN_clear_free(kinv);
	return(ret);
}

static int dsa_do_verify(const unsigned char *dgst, int dgst_len, DSA_SIG *sig,
						 DSA *dsa)
{
	BN_CTX *ctx;
	BIGNUM u1,u2,t1;
	BN_MONT_CTX *mont=NULL;
	int ret = -1;
	if (!dsa->p || !dsa->q || !dsa->g)
	{
		BDBG_MSG(("DSA_F_DSA_DO_VERIFY,DSA_R_MISSING_PARAMETERS"));
		return -1;
	}

	BN_init(&u1);
	BN_init(&u2);
	BN_init(&t1);

	if ((ctx=BN_CTX_new()) == NULL) goto err;

	if (BN_is_zero(sig->r) || sig->r->neg || BN_ucmp(sig->r, dsa->q) >= 0)
	{
		ret = 0;
		goto err;
	}
	if (BN_is_zero(sig->s) || sig->s->neg || BN_ucmp(sig->s, dsa->q) >= 0)
	{
		ret = 0;
		goto err;
	}

	/* Calculate W = inv(S) mod Q
	* save W in u2 */
	if ((BN_mod_inverse(&u2,sig->s,dsa->q,ctx)) == NULL) goto err;

	/* save M in u1 */
	if (BN_bin2bn(dgst,dgst_len,&u1) == NULL) goto err;

	/* u1 = M * w mod q */
	if (!BN_mod_mul(&u1,&u1,&u2,dsa->q,ctx)) goto err;

	/* u2 = r * w mod q */
	if (!BN_mod_mul(&u2,sig->r,&u2,dsa->q,ctx)) goto err;

	/*-jfu if ((dsa->method_mont_p == NULL) && (dsa->flags & DSA_FLAG_CACHE_MONT_P))
	{
	if ((dsa->method_mont_p=(char *)BN_MONT_CTX_new()) != NULL)
	if (!BN_MONT_CTX_set((BN_MONT_CTX *)dsa->method_mont_p,
	dsa->p,ctx)) goto err;
	}
	mont=(BN_MONT_CTX *)dsa->method_mont_p;*/

	{
		if (!BN_mod_exp2_mont(&t1,dsa->g,&u1,dsa->pub_key,&u2,
			dsa->p,ctx,mont)) goto err;
		/* BN_copy(&u1,&t1); */
		/* let u1 = u1 mod q */
		if (!BN_mod(&u1,&t1,dsa->q,ctx)) goto err;
	}

	/* V is now in u1.  If the signature is correct, it will be
	* equal to R. */
	ret=(BN_ucmp(&u1, sig->r) == 0);

err:
	if (ret != 1) BDBG_MSG(("DSA_F_DSA_DO_VERIFY,ERR_R_BN_LIB"));
	if (ctx != NULL) BN_CTX_free(ctx);
	BN_free(&u1);
	BN_free(&u2);
	BN_free(&t1);
	return(ret);
}

/* openssl-0.9.7d dsa_lib.c */
//-jfu DSA *DSA_new_method(ENGINE *engine)
DSA *DSA_new()
{
	DSA *ret;

	ret=(DSA *)BKNI_Malloc(sizeof(DSA));
	if (ret == NULL)
	{
		BDBG_MSG(("DSA_F_DSA_NEW_METHOD,ERR_R_MALLOC_FAILURE"));
		return(NULL);
	}
	//-jfu ret->meth = DSA_get_default_method();

	ret->pad=0;
	ret->version=0;
	ret->write_params=1;
	ret->p=NULL;
	ret->q=NULL;
	ret->g=NULL;

	ret->pub_key=NULL;
	ret->priv_key=NULL;

	ret->k=NULL;
	ret->kinv=NULL;
	ret->r=NULL;
	ret->method_mont_p=NULL;

	ret->references=1;
	//-jfu
	ret->flags=0;
	/*ret->flags=ret->meth->flags;
	CRYPTO_new_ex_data(CRYPTO_EX_INDEX_DSA, ret, &ret->ex_data);
	if ((ret->meth->init != NULL) && !ret->meth->init(ret))
	{
	CRYPTO_free_ex_data(CRYPTO_EX_INDEX_DSA, ret, &ret->ex_data);
	OPENSSL_free(ret);
	ret=NULL;
	}*/

	return(ret);
}

void DSA_free(DSA *r)
{


	if (r == NULL) return;

	//-jfu
    /*
    int i;
	i=CRYPTO_add(&r->references,-1,CRYPTO_LOCK_DSA);
	#ifdef REF_PRINT
	REF_PRINT("DSA",r);
	#endif
	if (i > 0) return;
	#ifdef REF_CHECK
	if (i < 0)
	{
	BKNI_fprintf(stderr,"DSA_free, bad reference count\n");
	abort();
	}
	#endif

	if(r->meth->finish)
	r->meth->finish(r);
	#ifndef OPENSSL_NO_ENGINE
	if(r->engine)
	ENGINE_finish(r->engine);
	#endif

	CRYPTO_free_ex_data(CRYPTO_EX_INDEX_DSA, r, &r->ex_data);
    */

	if (r->p != NULL) BN_clear_free(r->p);
	if (r->q != NULL) BN_clear_free(r->q);
	if (r->g != NULL) BN_clear_free(r->g);
	if (r->pub_key != NULL) BN_clear_free(r->pub_key);
	if (r->priv_key != NULL) BN_clear_free(r->priv_key);
	if (r->k != NULL) BN_clear_free(r->k);
	if (r->kinv != NULL) BN_clear_free(r->kinv);
	if (r->r != NULL) BN_clear_free(r->r);
	free(r);
}

/* openssl-0.9.7d dsa_ossl.c */
//note the input should be 20byte digest equals to SHA1(M)
/*-jfu int DSA_sign(int type, const unsigned char *dgst, int dlen, unsigned char *sig,
unsigned int *siglen, DSA *dsa) */
DSA_SIG *DSA_sign(const unsigned char *dgst, int dlen,DSA *dsa)
{
	DSA_SIG *s;
	s=dsa_do_sign(dgst,dlen,dsa);
	if (s == NULL)
	{
		//-jfu *siglen=0;
		return(NULL);
	}
	//-jfu *siglen=i2d_DSA_SIG(s,&sig);
	//-jfu DSA_SIG_free(s);
	return(s);
}

/*int DSA_verify(int type, const unsigned char *dgst, int dgst_len,
			   const unsigned char *sigbuf, int siglen, DSA *dsa)*/
int DSA_verify(const unsigned char *dgst, int dgst_len, DSA_SIG *s, DSA *dsa)
{
	//-jfu DSA_SIG *s;
	int ret=-1;

	//-jfu s = DSA_SIG_new();
	if (s == NULL) return(ret);
	//-jfu if (d2i_DSA_SIG(&s,&sigbuf,siglen) == NULL) goto err;
	ret=dsa_do_verify(dgst,dgst_len,s,dsa);
	return(ret);
}
