/******************************************************************************
 *           Copyright (c) 2017       : Cisco Systems                                               *
 *                                                                                                                                *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L                                    *
 *******************************************************************************
 * The copyright of this document is vested in Cisco Systems Ltd.            *
 * without whose prior written permission its contents must not be           *
 * published,  adapted or reproduced in any form or disclosed or           *
 * issued to any third party.                                                                                  *
 *******************************************************************************
 *
 *  Project Name               :  AppEngine
 *  Task/Module Name    :  netflix_vgcdrm
 *  File Name                      :  netflix_vgcdrm.h
 *  Author                             :  vshivaji
 *  Originated                     :
 *
 *  Description                     :  VGC DRM interface header for Netflix
 *
 *
 *******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $ Revision:   1.0 $Author:  vshivaji  $Date: 31-Mar-2017 $
 *
 ******************************************************************************/

#ifndef _NETFLIX_VGCDRM_H_
#define _NETFLIX_VGCDRM_H_

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

/**
 * This function gets the length of ESN
 * @param out esnLength
 * @return
 */
STATUS
ENGAPINFXUTIL_GetESNLength ( ULONG* esnLength );

/**
 * This function reads out the esn of the requested length
 * @param out esn
 * @param in esnLength
 * @return
 */
STATUS
ENGAPINFXUTIL_GetESN ( UBYTE* esn, ULONG esnLength );

/**
 * This function gets the length of KPW
 * @param out KPWLength
 * @return
 */
STATUS
ENGAPINFXUTIL_GetKPWLength ( ULONG* KPWLength );

/**
 * This function reads out the KPW of the requested length
 * @param out KPW
 * @param in KPWLength
 * @return
 */
STATUS
ENGAPINFXUTIL_GetKPW ( UBYTE* KPW, ULONG KPWLength );

/*secure stop*/
/**
 * This function enables/disables SecureStop functionality
 * @param in use
 * @return
 */
STATUS
ENGAPINFXUTIL_PREnableSecureStop ( BOOLEAN use );

/**
 * This function reads out the secure stop and provides the size of data read
 * @param in context
 * @param in sessionId
 * @param out rawData - user allocated memory
 * @param out rawSize - size of data read
 * @return
 */
STATUS
ENGAPINFXUTIL_PRGetSecureStop ( /*_in_*/void * context,/* _in_*/
                                UBYTE* sessionId, UBYTE *rawData,
                                SHORT *rawSize );

/**
 * This function reads the session IDs
 * @param in context - appContext
 * @param out sessionIds - array of session Ids. this memory is allocated by caller
 * @param out count - number of sessionIds read
 * @return
 */
STATUS
ENGAPINFXUTIL_PRGetSecureStopIDs ( /*_in_*/void * context,/* _out_*/
                                   UBYTE** sessionIds, SHORT *count );

/**
 * This function returns if secure stop is supported or not
 * @param out supported
 * @return
 */
STATUS
ENGAPINFXUTIL_PRSupportSecureStop ( BOOLEAN *supported );

/**
 * This function removes all secure Stop tokens of the given session Id
 * @param in context
 * @param in sessionId
 * @return
 */
STATUS
ENGAPINFXUTIL_PRCommitSecureStop ( /*_in_*/void *context,/* _in_*/
                                   UBYTE* sessionId );

/**
 * This function resets Secure Stop for the given context
 * @param in context
 * @param out count - number of secure Stops reset
 * @return
 */
STATUS
ENGAPINFXUTIL_PRResetSecureStop ( /*_in_*/void *context,
                                  ULONG* count );

/*Webcrypto*/
/**
 * This function initializes Webcrypto
 * @return
 */
STATUS
ENGAPINFXUTIL_WebCrypto_Init (/*const DataBuffer &prngSeed*/);

/**
 * This function gets the keyhandle based on the keyName
 * @param in name
 * @param out keyHandle
 * @return
 */
STATUS
ENGAPINFXUTIL_WebCrypto_GetNamedKey ( const UBYTE *name,
                                      /*out*/ULONG *keyHandle );

/**
 * This funciton is used to encrypt/decrypt the input data
 * @param keyHandle
 * @param ivIn
 * @param dataIn
 * @param dataInLength
 * @param cipherOp
 * @param dataOut
 * @param dataOut_len
 * @return
 */
STATUS
ENGAPINFXUTIL_WebCrypto_AesCbc ( ULONG keyHandle, const UBYTE * ivIn,
                                 const UBYTE * dataIn,
                                 const ULONG dataInLength, ULONG cipherOp,
                                 /*out*/UBYTE * dataOut,
                                 ULONG* dataOut_len );

/**
 * This function is used to sign the input data
 * @param keyHandle
 * @param algorithm
 * @param data
 * @param dataLen
 * @param hmac
 * @param hmacLen
 * @return
 */
STATUS
ENGAPINFXUTIL_WebCrypto_Hmac ( ULONG keyHandle, const ULONG algorithm,
                               const UBYTE * data,
                               const ULONG dataLen,
                               /*out*/UBYTE * hmac,
                               /*out*/ULONG hmacLen );

/**
 * This function is used to verify the signature of the given data
 * @param keyHandle
 * @param algorithm
 * @param data
 * @param data_len
 * @param signature
 * @param signature_len
 * @param isVerified
 * @return
 */
STATUS
ENGAPINFXUTIL_WebCrypto_HmacVerify ( ULONG keyHandle, const ULONG algorithm,
                                     const UBYTE * data,
                                     ULONG data_len, const UBYTE * signature,
                                     ULONG signature_len,
                                     /*out*/BOOLEAN *isVerified );

/**
 * This function is used to get the DRM time
 * @param context
 * @param utctime
 * @return
 */
STATUS
ENGAPINFXUTIL_DRMGetDrmTime ( /*_in_*/void * context,/* _out_*/
                              uint64_t* utctime );

/**
 * This funciton is used to get LdlSession Limit
 * @param context
 * @param out ldlLimit
 * @return
 */
STATUS
ENGAPINFXUTIL_DRMGetLdlSessionsLimit ( /*_in_*/void * context,/* _out_*/
                                       ULONG* ldlLimit );

/**
 * This function is used to load decrypted data from storage
 */
STATUS
ENGAPINFXUTIL_WebCrypto_loadDecryptedData ( ULONG keyHandle,
                                                  const UBYTE* cipherData,
                                                  const ULONG cipherDataLength,
                                                  const UBYTE* iv,
                                                  ULONG maxDataOutLength,
                                                  UBYTE* clearDataOut,
                                                  ULONG* clearDataOutLength );

/**
 * This function is used to store encrypted data from storage
 */
STATUS
ENGAPINFXUTIL_WebCrypto_storeEncryptedData ( ULONG keyHandle,
                                                   const UBYTE* clearData,
                                                   const ULONG clearDataLength,
                                                   const UBYTE* iv,
                                                   ULONG maxDataOutLength,
                                                   UBYTE* cipherDataOut,
                                                   ULONG* cipherDataOutLength );
#endif /*_NETFLIX_VGCDRM_H_*/

