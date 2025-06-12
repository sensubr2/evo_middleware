/*
 Copyright (c) NDS Limited 2016

 P R O P R I E T A R Y  & C O N F I D E N T I A L

 The copyright of this code and related documentation together with
 any other associated intellectual property rights are vested in
 NDS Limited and may not be used except in accordance with the terms
 of the license that you have entered into with NDS Limited.
 Use of this material without an express license from NDS Limited
 shall be an infringement of copyright and any other intellectual
 property rights that may be incorporated with this material.
 */

#ifndef VGC_PR_UTILS_H_
#define VGC_PR_UTILS_H_

/************************ESN*********************************/
STATUS AVCU_Netflix_PR_HardenGetESNLength ( ULONG *esnLength );

STATUS AVCU_Netflix_PR_HardenGetESN ( UBYTE *esn, ULONG esnLength );

STATUS AVCU_Netflix_PR_HardenGetKPWLength ( ULONG *kpwLength );

STATUS AVCU_Netflix_PR_HardenGetKPW ( UBYTE *kpw, ULONG kpwLength );

/*********************Secure Stop**************************/
STATUS AVCU_Netflix_PR_EnableSecureStop ( BOOLEAN use );

STATUS AVCU_Netflix_PR_GetSecureStop ( /*_in_*/void * context,/* _in_*/
                                       UBYTE* sessionId, UBYTE *rawData,
                                       SHORT *rawSize );

STATUS AVCU_Netflix_PR_GetSecureStopIDs ( /*_in_*/void *context,/* _in_*/
                                          UBYTE** sessionIds,
                                          /*UBYTE *rawData,*/SHORT *count );

BOOLEAN AVCU_Netflix_PR_SupportSecureStop ( void );

STATUS AVCU_Netflix_PR_CommitSecureStop ( /*_in_*/void *context,/* _in_*/
                                          UBYTE* sessionId );

STATUS AVCU_Netflix_PR_ResetSecureStop ( /*_in_*/void *context,/* _in_*/
                                         ULONG* count );

/*************************WebCrypto*****************************/

STATUS AVCU_Netflix_WebCrypto_Init (/*const DataBuffer &prngSeed*/);
STATUS AVCU_Netflix_WebCrypto_aesCbc ( ULONG keyHandle,
                                       const UBYTE * ivIn,
                                       const UBYTE * dataIn,
                                       const ULONG dataInLength,
                                       ULONG cipherOp,
                                       /*out*/UBYTE * dataOut,
                                       ULONG* dataOut_len );
STATUS AVCU_Netflix_WebCrypto_hmac ( ULONG keyHandle, const ULONG algorithm,
                                     const UBYTE * data,
                                     const ULONG dataLen,
                                     /*out*/UBYTE * hmac,
                                     ULONG hmacLen );

STATUS AVCU_Netflix_WebCrypto_hmacVerify ( ULONG keyHandle,
                                           const ULONG algorithm,
                                           const UBYTE * data,
                                           ULONG data_len,
                                           const UBYTE * signature,
                                           ULONG signature_len,
                                           /*out*/BOOLEAN * isVerified );

STATUS AVCU_Netflix_WebCrypto_getNamedKey ( const UBYTE *name,
                                            /*out*/ULONG *keyHandle );

STATUS AVCU_Netflix_PR_GetLdlSessionsLimit ( /*_in_*/void *context,
                                             ULONG *ldlLimit );

STATUS AVCU_Netflix_PR_Clock_GetSystemTime ( /*_in_*/void *context,
                                             ULONG *utctimelow,
                                             ULONG *utctimehigh );

STATUS AVCU_Netflix_WebCrypto_loadDecryptedData ( ULONG keyHandle,
                                                  const UBYTE* cipherData,
                                                  const ULONG cipherDataLength,
                                                  const UBYTE* iv,
                                                  UBYTE* clearDataOut,
                                                  ULONG* clearDataOutLength );

STATUS AVCU_Netflix_WebCrypto_storeEncryptedData ( ULONG keyType,
                                                   const UBYTE* clearData,
                                                   const ULONG clearDataLength,
                                                   const UBYTE* iv,
                                                   UBYTE* cipherDataOut,
                                                   ULONG* cipherDataOutLength );
#endif   /*VGC_PR_UTILS_H_*/
