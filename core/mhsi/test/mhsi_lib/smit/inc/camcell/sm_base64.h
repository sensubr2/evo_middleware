/*---------------------------------------------------------------------------
//
//	Copyright(C) SMIT Corporation, 2000-2010.
//
//  File	:	sm_base64.h
//	Purpose	:
//	History :
//				2008-03-06 created by X.J.MENG.
//              2012-08-10 Modified by Jollen Wang
//
---------------------------------------------------------------------------*/
#ifndef XYSSL_BASE64_H
#define XYSSL_BASE64_H

#ifdef __cplusplus
extern "C"{
#endif

// Encode a buffer into base64 format
int SM_Base64Encode(unsigned char *dst, int *dlen, unsigned char *src, int slen);

// Decode a base64-formatted buffer
int SM_Base64Decode(unsigned char *dst, int *dlen, unsigned char *src, int slen);

#ifdef __cplusplus
}
#endif

#endif
