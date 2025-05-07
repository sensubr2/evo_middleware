/*---------------------------------------------------------------------------
//
//	Copyright(C) SMIT Corporation, 2000-2010.
//
//  File	:	sm_soft_rsa.h
//	Purpose	:
//	History :
//				2008-03-06 created by X.J.MENG.
//
---------------------------------------------------------------------------*/
#ifndef XYSSL_RSA_H
#define XYSSL_RSA_H

#ifdef __cplusplus
extern "C"{
#endif

#include "sm_bignum.h"
#include "sm_crypto.h"

/*
 * PKCS#1 constants
 */
#define RSA_RAW         0
#define RSA_MD2         2
#define RSA_MD4         3
#define RSA_MD5         4
#define RSA_SHA1        5
#define RSA_SHA256      6

#define RSA_PUBLIC      0
#define RSA_PRIVATE     1

#define RSAES_PKCS_V15  0
#define RSAES_OAEP      1

#define RSA_SIGN        1
#define RSA_CRYPT       2

#define HASH_LEN       20
#define ASN1_HASH_MDX                       \
	"\x30\x20\x30\x0C\x06\x08\x2A\x86\x48"  \
	"\x86\xF7\x0D\x02\x00\x05\x00\x04\x10"

#define ASN1_HASH_SHA1                      \
	"\x30\x21\x30\x09\x06\x05\x2B\x0E\x03"  \
	"\x02\x1A\x05\x00\x04\x14"
#define OAEP_LHASH                          \
	"\xda\x39\xa3\xee\x5e\x6b\x4b\x0d\x32"  \
	"\x55\xbf\xef\x95\x60\x18\x90\xaf\xd8"  \
	"\x07\x09"

#define RSA_MODULUS_BITS 2048
#define RSA_MODULUS_LEN ((RSA_MODULUS_BITS + 7) / 8)
#define RSA_PUBLIC_E_LEN    4
#define RSA_PRIME_BITS ((RSA_MODULUS_BITS + 1) / 2)
#define RSA_PRIME_LEN ((RSA_PRIME_BITS + 7) / 8)


//#define MAX_RSA_MODULUS_LEN  ((MAX_RSA_MODULUS_BITS + 7) / 8)
//#define MAX_RSA_PRIME_BITS   ((MAX_RSA_MODULUS_BITS + 1) / 2)
//#define MAX_RSA_PRIME_LEN    ((MAX_RSA_PRIME_BITS + 7) / 8)

#define DA_SHA1        0x01 // 摘要算法, 暂时只支持sha1
#define SHA1_LEN       20   //sha1 摘要结果是20个字节, 160 bit.
#define MIN_DIGEST_LEN 20
#define MAX_DIGEST_LEN 32

#define MGF_1              0x11                 //掩码产生函数
#define MAX_MGF_INPUT_LEN  RSA_MODULUS_LEN
#define MAX_MGF_OUTPUT_LEN RSA_MODULUS_LEN
#define EMSA_PSS           0x31                 //签名的编码方法指示
#define MAX_PSS_SALT_LEN   MAX_DIGEST_LEN       //产生盐的最大长度
#define MAX_SIGNATURE_LEN  RSA_MODULUS_LEN  //最大的签名长度

int SM_RsaCheckPubkey(rsa_context *ctx);
int SM_RsaCheckPrivkey(rsa_context *ctx);
void SM_RsaFree(rsa_context *ctx);

/////////////////////////////////////////////////////////////////////////
///////                     Api for CIPLUS                     //////////
/////////////////////////////////////////////////////////////////////////
#if 0
// set key
unsigned long soft_rsaes_enc_setkey(unsigned char *i_pkey,
										unsigned long  i_ukeylen);

unsigned long soft_rsaes_dec_setkey(unsigned char *i_pkey,
										unsigned long  i_ukeylen);
// rsassa encry
unsigned long soft_rsaes_enc_pss(int mode,
									unsigned char *i_pdata,
									   unsigned long  i_udatalen,
		   									unsigned char *o_pdata,
		   									   unsigned long *o_udatalen);

unsigned long soft_rsaes_dec_pss(int mode,
									unsigned char *i_pdata,
									   unsigned long  i_udatalen,
																	 unsigned char *o_pdata,
																		unsigned long *o_udatalen);
#endif
// parameter : mode --- RSASSA_PSS  or RSASSA_PKCS_V15 selection (RSASSA_PSS: 1 ;RSASSA_PKCS_V15:0)
unsigned long SM_SoftRsassaSign(unsigned char *i_pkey,
                                int mode,
                                unsigned char *i_data,
                                unsigned long i_len,
                                unsigned char *o_data,
                                unsigned long *o_len);

// parameter : mode --- RSASSA_PSS  or RSASSA_PKCS_V15 selection (RSASSA_PSS: 1 ;RSASSA_PKCS_V15:0)
unsigned long SM_SoftRsassaVerify(unsigned char *i_pkey,
                                  unsigned long i_ukeylen,
                                  int mode,
                                  unsigned char *i_data,
                                  unsigned long i_len,
                                  unsigned char *i_sdata,
                                  unsigned long i_slen);

#ifdef __cplusplus
}
#endif

#endif
