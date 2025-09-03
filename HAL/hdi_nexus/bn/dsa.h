/***************************************************************************
 *  Copyright (c) 2004-2007, Broadcom Corporation
 *  All Rights Reserved
 *  Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 *  $brcm_Workfile: dsa.h $
 *  $brcm_Revision: cnovak_97454_NDS_HDI4/1 $
 *  $brcm_Date: 9/18/07 12:06a $
 *
 *  Module Description: Digital Signature Algorithm - FIPS-186
 *  Originally Provided By Jiang FU
 *
 *  Revision History:
 *
 *  $brcm_Log: /HDI/Hdi_4/bn/dsa.h $
 * 
 * cnovak_97454_NDS_HDI4/1   9/18/07 12:06a cnovak
 * CSP114793:
 * 
 * 1   4/15/05 3:54p anikzad
 * Adding support for SRM List in HDMI/HDCP
 * 
 ***************************************************************************/





#ifndef _DSA_H
#define _DSA_H

#ifdef __cplusplus
extern "C"
{
#endif

/************************************************************************
The following files is added for DSA Algorithm
dsa.h
dsa.cpp
bn_exp2.cpp
The following files is modified for DSA Algorithm
bn_mod.cpp add bn_mod_mul()
bn_lib.cpp add bn_cmp()
************************************************************************/
#include "bn_lcl.h"



#define SRM_DSA_S_SIZE      20
#define SRM_DSA_R_SIZE      SRM_DSA_S_SIZE
#define SRM_PREAMBLE_SIZE   8
#define SRM_VECT_SIZE       3
#define SRM_VECT_LEN_POS    4
#define SRM_VECT_LEN_MASK   0x0fff
#define SRM_VERSION_POS     2
#define SRM_MIN_SIZE        (SRM_PREAMBLE_SIZE + SRM_DSA_S_SIZE + SRM_DSA_R_SIZE)  
#define SRM_KSV_KEY_SIZE    5

// these are different from LIBC since they take pointer

static inline unsigned long
pntohl(const unsigned char *s)
{
    return (s[0] << 24) | (s[1] << 16) | (s[2] << 8) | s[3];
}

static inline unsigned short
pntohs(const unsigned char *s)
{
    return (s[0] << 8) | s[1];
}

// convience functions to read the SRM fields given a pointer to the begin
// of message
#define SRM_ID                  (0x8000)
#define SRM_GET_ID(_m)          (pntohs((_m)))

#define SRM_GET_VECT_LEN(_m)    (pntohl((_m) + SRM_VECT_LEN_POS) & SRM_VECT_LEN_MASK)
#define SRM_GET_VERSION(_m)     (pntohs((_m) + SRM_VERSION_POS))
#define SRM_GET_MD_SIZE(_m)     (SRM_GET_VECT_LEN(_m) - 35)


/* openssl-0.9.7d err.h */
#define	ERR_R_BN_LIB 3

/* openssl-0.9.7d dsa.h */
#define DSA_R_DATA_TOO_LARGE_FOR_KEY_SIZE	    100
#define DSA_R_MISSING_PARAMETERS                101


typedef struct DSA_SIG_st
{
	BIGNUM *r;
	BIGNUM *s;
} DSA_SIG;


typedef struct dsa_st
{
	/* This first variable is used to pick up errors where
	* a DSA is passed instead of of a EVP_PKEY */
	int pad;
	long version;
	int write_params;
	BIGNUM *p;
	BIGNUM *q;	/* == 20 */
	BIGNUM *g;

	BIGNUM *pub_key;  /* y public key */
	BIGNUM *priv_key; /* x private key */

	BIGNUM *k;	/*-jfu add*/
	BIGNUM *kinv;	/* Signing pre-calc */
	BIGNUM *r;	/* Signing pre-calc */

	int flags;
	/* Normally used to cache montgomery values */
	char *method_mont_p;
	int references;
	//-jfu CRYPTO_EX_DATA ex_data;
	//-jfu const DSA_METHOD *meth;
	/* functional reference if 'meth' is ENGINE-provided */
	//-jfu ENGINE *engine;
} DSA;


/************************************************************************/
/* dsa.cpp interface                                                    */
/************************************************************************/
DSA_SIG *DSA_SIG_new();
void DSA_SIG_free(DSA_SIG *sig);
DSA *DSA_new();
void DSA_free(DSA *r);
void DSA_print(const DSA *dsa);
void DSA_SIG_print(const DSA_SIG *sig);
DSA_SIG *DSA_sign(const unsigned char *dgst, int dlen,DSA *dsa);
int DSA_verify(const unsigned char *dgst, int dgst_len, DSA_SIG *s, DSA *dsa);
unsigned long int htohl(const unsigned char *pVal);
unsigned short int htohs(const unsigned char *pVal);

#ifdef __cplusplus
}
#endif

#endif _DSA_H
