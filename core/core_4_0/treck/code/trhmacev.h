/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description:  SSL authentication and privacy definitions and structs
 * Filename:     trregstr.h
 * Author:       Leonard
 * Date Created: 12/04/01
 *
 * Modification History
 * Date:     $Date:   Sep 19 2002 16:01:18  $
 * Version:  $Revision:   1.0  $
 * Release:  $ProjectRevision: 3.0.1.22 $
 *
 */ 
/* Copyright (C) 1995-1998 Eric Young (eay@cryptsoft.com)
 * All rights reserved.
 *
 * This package is an SSL implementation written
 * by Eric Young (eay@cryptsoft.com).
 * The implementation was written so as to conform with Netscapes SSL.
 * 
 * This library is free for commercial and non-commercial use as long as
 * the following conditions are aheared to.  The following conditions
 * apply to all code found in this distribution, be it the RC4, RSA,
 * lhash, DES, etc., code; not just the SSL code.  The SSL documentation
 * included with this distribution is covered by the same copyright terms
 * except that the holder is Tim Hudson (tjh@cryptsoft.com).
 * 
 * Copyright remains Eric Young's, and as such any Copyright notices in
 * the code are not to be removed.
 * If this package is used in a product, Eric Young should be given attribution
 * as the author of the parts of the library used.
 * This can be in the form of a textual message at program startup or
 * in documentation (online or textual) provided with the package.
 * 
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. All advertising materials mentioning features or use of this software
 *    must display the following acknowledgement:
 *    "This product includes cryptographic software written by
 *     Eric Young (eay@cryptsoft.com)"
 *    The word 'cryptographic' can be left out if the rouines from the library
 *    being used are not cryptographic related :-).
 * 4. If you include any Windows specific code (or a derivative thereof) from 
 *    the apps directory (application code) you must include an acknowledgement:
 *    "This product includes software written by Tim Hudson (tjh@cryptsoft.com)"
 * 
 * THIS SOFTWARE IS PROVIDED BY ERIC YOUNG ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE AUTHOR OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 * 
 * The licence and distribution terms for any publically available version or
 * derivative of this code cannot be changed.  i.e. this code cannot simply be
 * copied and put under another distribution licence
 * [including the GNU Public Licence.]
 */

#ifndef _TRHMACEV_H_
#define _TRHMACEV_H_

#ifdef __cplusplus
extern "C" {
#endif

#define MD5_DIGEST_LENGTH       16

#define SHA_LONG                unsigned long
#define SHA_LONG_LOG2           3

#define SHA_LBLOCK      16
#define SHA_CBLOCK      (SHA_LBLOCK*4)  /* SHA treats input data as a
                                         * contiguous array of 32 bit
                                         * wide big-endian values. */
#define SHA_LAST_BLOCK  (SHA_CBLOCK-8)
#define SHA_DIGEST_LENGTH 20

typedef struct SHAstate_st
{
    SHA_LONG h0, h1, h2, h3, h4;
    SHA_LONG Nl, Nh;
    SHA_LONG data[SHA_LBLOCK];
    int num;
}
SHA_CTX;
void SHA1_Init (SHA_CTX * c);
void SHA1_Update (SHA_CTX * c, const unsigned char *data, unsigned long len);
void SHA1_Final (unsigned char *md, SHA_CTX * c);
unsigned char *SHA1 (const unsigned char *d, unsigned long n,
                     unsigned char *md);
void SHA1_Transform (SHA_CTX * c, unsigned char *data);

typedef struct env_md_st
{
    int type;
    int pkey_type;
    int md_size;
    void (*init) ();
    void (*update) ();
    void (*final) ();

    int (*sign) ();
    int (*verify) ();
    int required_pkey_type[5];  /*EVP_PKEY_xxx */
    int block_size;
    int ctx_size;               /* how big does the ctx need to be */
}
EVP_MD;

typedef struct env_md_ctx_st
{
    const EVP_MD *digest;
    union
    {
        unsigned char base[4];
        SHA_CTX sha;
    }
    md;
}
EVP_MD_CTX;


#define EVP_MD_type(e)          ((e)->type)
#define EVP_MD_pkey_type(e)		((e)->pkey_type)
#define EVP_MD_size(e)			((e)->md_size)
#define EVP_MD_block_size(e)	((e)->block_size)

#define EVP_MD_CTX_size(e)		EVP_MD_size((e)->digest)
#define EVP_MD_CTX_block_size(e)        EVP_MD_block_size((e)->digest)
#define EVP_MD_CTX_type(e)		((e)->digest)


int EVP_MD_CTX_copy (EVP_MD_CTX * out, EVP_MD_CTX * in);
void EVP_DigestInit (EVP_MD_CTX * ctx, const EVP_MD * type);
void EVP_DigestUpdate (EVP_MD_CTX * ctx, const void *d, unsigned int cnt);
void EVP_DigestFinal (EVP_MD_CTX * ctx, unsigned char *md, unsigned int *s);


EVP_MD *EVP_md5 (void);
EVP_MD *EVP_sha1 (void);


const EVP_MD *EVP_get_digestbyname (const char *name);
void EVP_cleanup (void);

/* Error codes for the EVP functions. */

/* Function codes. */
#define EVP_F_D2I_PKEY                  100
#define EVP_F_EVP_DECRYPTFINAL			101
#define EVP_F_EVP_MD_CTX_COPY			110
#define EVP_F_EVP_OPENINIT				102
#define EVP_F_EVP_PBE_ALG_ADD			115
#define EVP_F_EVP_PBE_CIPHERINIT		116
#define EVP_F_EVP_PKCS82PKEY			111
#define EVP_F_EVP_PKCS8_SET_BROKEN		112
#define EVP_F_EVP_PKEY2PKCS8			113
#define EVP_F_EVP_PKEY_COPY_PARAMETERS	103
#define EVP_F_EVP_PKEY_DECRYPT			104
#define EVP_F_EVP_PKEY_ENCRYPT			105
#define EVP_F_EVP_PKEY_NEW				106
#define EVP_F_EVP_SIGNFINAL				107
#define EVP_F_EVP_VERIFYFINAL			108
#define EVP_F_PKCS5_PBE_KEYIVGEN		117
#define EVP_F_PKCS5_V2_PBE_KEYIVGEN		118
#define EVP_F_RC2_MAGIC_TO_METH			109

/* Reason codes. */
#define EVP_R_BAD_DECRYPT				100
#define EVP_R_BN_DECODE_ERROR			112
#define EVP_R_BN_PUBKEY_ERROR			113
#define EVP_R_CIPHER_PARAMETER_ERROR	122
#define EVP_R_DECODE_ERROR				114
#define EVP_R_DIFFERENT_KEY_TYPES		101
#define EVP_R_ENCODE_ERROR				115
#define EVP_R_EVP_PBE_CIPHERINIT_ERROR	119
#define EVP_R_INPUT_NOT_INITIALIZED		111
#define EVP_R_IV_TOO_LARGE				102
#define EVP_R_KEYGEN_FAILURE			120
#define EVP_R_MISSING_PARMATERS			103
#define EVP_R_NO_DSA_PARAMETERS			116
#define EVP_R_NO_SIGN_FUNCTION_CONFIGURED       104
#define EVP_R_NO_VERIFY_FUNCTION_CONFIGURED		105
#define EVP_R_PKCS8_UNKNOWN_BROKEN_TYPE	117
#define EVP_R_PUBLIC_KEY_NOT_RSA		106
#define EVP_R_UNKNOWN_PBE_ALGORITHM		121
#define EVP_R_UNSUPPORTED_CIPHER		107
#define EVP_R_UNSUPPORTED_KEYLENGTH		123
#define EVP_R_UNSUPPORTED_KEY_DERIVATION_FUNCTION 124
#define EVP_R_UNSUPPORTED_KEY_SIZE		108
#define EVP_R_UNSUPPORTED_PRF			125
#define EVP_R_UNSUPPORTED_PRIVATE_KEY_ALGORITHM 118
#define EVP_R_UNSUPPORTED_SALT_TYPE		126
#define EVP_R_WRONG_FINAL_BLOCK_LENGTH	109
#define EVP_R_WRONG_PUBLIC_KEY_TYPE		110

#define HMAC_MAX_MD_CBLOCK              64

typedef struct hmac_ctx_st
{
    const EVP_MD *md;
    EVP_MD_CTX md_ctx;
    EVP_MD_CTX i_ctx;
    EVP_MD_CTX o_ctx;
    unsigned int key_length;
    unsigned char key[HMAC_MAX_MD_CBLOCK];
}
HMAC_CTX;

#define HMAC_size(e)	(EVP_MD_size((e)->md))

void HMAC_Init (HMAC_CTX * ctx, const void *key, int len, const EVP_MD * md);
void HMAC_Update (HMAC_CTX * ctx, unsigned char *key, int len);
void HMAC_Final (HMAC_CTX * ctx, unsigned char *md, unsigned int *len);
void HMAC_cleanup (HMAC_CTX * ctx);
unsigned char *HMAC (
    const EVP_MD * evp_md, const void *key, int key_len,
    unsigned char *d, int n, unsigned char *md, unsigned int *md_len);

#ifdef __cplusplus
}
#endif

#endif /* #ifndef _TRHMACEV_H_ */
