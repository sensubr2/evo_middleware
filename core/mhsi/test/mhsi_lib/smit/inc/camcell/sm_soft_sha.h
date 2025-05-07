/*---------------------------------------------------------------------------
//
//	Copyright(C) SMIT Corporation, 2000-2010.
//
//  File	:	sm_soft_sha.h
//	Purpose	:	SHA ALGORITHM
//	History :
//				2008-03-06 created by X.J.MENG.
//
---------------------------------------------------------------------------*/
#ifndef XYSSL_SHA_H
#define XYSSL_SHA_H

#ifdef __cplusplus
extern "C"{
#endif
#define XYSSL_SHA1_H
#define XYSSL_SHA256_H

#define SHA1_KEY_LENGTH            20
#define SHA256_KEY_LENGTH        32

/////////////////////////////////////////////////////////////////////////
///////                     Api for CIPLUS                     //////////
/////////////////////////////////////////////////////////////////////////

//sha1 algorithm
unsigned long SM_SoftSha1(unsigned char *i_pdata,
                          unsigned long i_udatalen,
                          unsigned char *o_pdata);

//sha256 algorithm
unsigned long SM_SoftSha256(unsigned char *i_pdata,
                            unsigned long i_udatalen,
                            unsigned char *o_pdata);

#ifdef __cplusplus
}
#endif

#endif
