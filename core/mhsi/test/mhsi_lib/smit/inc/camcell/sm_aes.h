/*---------------------------------------------------------------------------
//
//	Copyright(C) SMIT Corporation, 2000-2010.
//
//  File	:	sm_aes.h
//	Purpose	:	AES ALGORITHM
//	History :
//				2008-03-06 created by X.J.MENG.
//              2012-08-10 Modified by Jollen Wang
//
---------------------------------------------------------------------------*/
#ifndef XYSSL_AES_H
#define XYSSL_AES_H

#ifdef __cplusplus
extern "C"{
#endif

#define AES_OPT_ENCRYPT   0
#define AES_OPT_DECRYPT   1

#define AES_KEY_BUF_LEN     272
#define AES_KEY_IV_LENGTH    16
//   AES context structure
typedef struct
{
	unsigned char    nr;           /*!<  number of rounds  */
	unsigned long    *rk;          /*!<  AES round keys    */
	unsigned long    buf[68];      /*!<  unaligned data    */
	unsigned char    iv[AES_KEY_IV_LENGTH];       /* vector ,need initial */
}aes_context;


//aes_xcbc_mac context structure
//typedef unsigned char aes_block[AES_KEY_IV_LENGTH];
typedef struct {
	aes_context  aes_key;
	unsigned char k1[AES_KEY_IV_LENGTH];
	unsigned char k2[AES_KEY_IV_LENGTH];
	unsigned char k3[AES_KEY_IV_LENGTH];
} aes_context_mac;

/////////////////////////////////////////////////////////////////////////
///////                     Api for CIPLUS                     //////////
/////////////////////////////////////////////////////////////////////////
unsigned long SM_SoftAes128EcbEncSetKey(aes_context *aes_ctx,unsigned char *i_pkey,
                                        unsigned long i_ukeylen);

unsigned long SM_SoftAes128EcbDecSetKey(aes_context *aes_ctx,unsigned char *i_pkey,
                                        unsigned long  i_ukeylen);

unsigned long SM_SoftAes128EcbEnc(aes_context *aes_ctx,unsigned char *i_pdata,
                                  unsigned long  i_udatalen, unsigned char *o_pdata,
                                  unsigned long *o_udatalen);

unsigned long SM_SoftAes128EcbDec(aes_context *aes_ctx,unsigned char *i_pdata,
                                  unsigned long  i_udatalen, unsigned char *o_pdata,
                                  unsigned long *o_udatalen);
//set aes encry key
unsigned long SM_SoftAes128CbcEncSetKey(aes_context *aes_ctx,unsigned char *i_pkey,
                                        unsigned long  i_ukeylen, unsigned char *i_pvector,
                                        unsigned long  i_vectorlen);
//set aes decry key
unsigned long SM_SoftAes128CbcDecSetKey(aes_context *aes_ctx,unsigned char *i_pkey,
                                        unsigned long  i_ukeylen, unsigned char *i_pvector,
                                        unsigned long  i_vectorlen);
//aes encry
unsigned long SM_SoftAes128CbcEnc(aes_context *aes_ctx,unsigned char *i_pdata,
                                  unsigned long  i_udatalen, unsigned char *o_pdata,
                                  unsigned long *o_udatalen);
//aes decry
unsigned long SM_SoftAes128CbcDec(aes_context *aes_ctx,unsigned char *i_pdata,
                                  unsigned long  i_udatalen, unsigned char *o_pdata,
                                  unsigned long *o_udatalen);

//aes_xcbc_mac_128 setkey
unsigned long SM_SoftAesXcbcMacSetKey(aes_context_mac *aes_ctxm,unsigned char *i_pkey,
                                      unsigned long  i_ukeylen, unsigned char *i_pvector,
                                      unsigned long  i_vectorlen);

//aes_xcbc_mac_128 message authentication code
unsigned long SM_SoftAesXcbcMac128Mac(aes_context_mac *aes_ctxm,unsigned char *i_pdata,
                                      unsigned long  i_udatalen, unsigned char *o_pdata,
                                      unsigned long *o_udatalen);

unsigned long SM_SoftAes128EcbEncode(unsigned char *i_pkey, unsigned long  i_ukeylen,
                                     unsigned char *i_pdata, unsigned long  i_udatalen,
                                     unsigned char *o_pdata, unsigned long *o_udatalen);

unsigned long SM_SoftAes128EcbDecode(unsigned char *i_pkey, unsigned long  i_ukeylen,
                                     unsigned char *i_pdata, unsigned long  i_udatalen,
                                     unsigned char *o_pdata, unsigned long *o_udatalen);

unsigned long SM_SoftAes128CbcEncode(unsigned char *i_pkey, unsigned long  i_ukeylen,
                                     unsigned char *i_pvector, unsigned long  i_vectorlen,
                                     unsigned char *i_pdata, unsigned long  i_udatalen,
                                     unsigned char *o_pdata, unsigned long *o_udatalen);

unsigned long SM_SoftAes128CbcDecode(unsigned char *i_pkey, unsigned long  i_ukeylen,
                                     unsigned char *i_pvector, unsigned long  i_vectorlen,
                                     unsigned char *i_pdata, unsigned long  i_udatalen,
                                     unsigned char *o_pdata, unsigned long *o_udatalen);

unsigned long SM_SoftAesXcbcMac128(unsigned char *i_pkey,unsigned long  i_ukeylen,
                                   unsigned char *i_pdata,unsigned long  i_udatalen,
                                   unsigned char *o_pdata, unsigned long *o_udatalen);

#ifdef __cplusplus
}
#endif

#endif
