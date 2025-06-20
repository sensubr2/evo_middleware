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
 *  File Name                      :  netflix_vgcdrm.c
 *  Author                             :  vshivaji
 *  Originated                     :
 *
 *  Description                     :  VGC DRM interface for Netflix
 *
 *
 *******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $ Revision:   1.0 $Author:  vshivaji  $Date: 31-Mar-2017 $
 *
 ******************************************************************************/

/* Common Includes */
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "type.h"
#include "apitype.h"
#include "system_common.h"
#include "applog.h"
/*
 #include "apisienq.h"
 #include "apisvm.h"
 #include "apihdtv.h"
 #include "apinvram.h"
 #include "apievent.h"
 #include "apiinit.h"
 #include "system_common.h"
 #include "ipcutil_msg.h"
 #include "ipcutil.h"
 #include "apiofs.h"
 #include "apiprov.h"
 #include "apicagen.h"
 #include "apicaprv.h"
 #include "apigui.h"
 #include "api_cmm.h"
 #include "apimodem.h"
 #include "apicontext.h"
 #include "api_ffs.h"
 #include "apiipc.h"
 #include "locator.h"
 #include "appbase.h"
 */

/* VGC DRM Includes */
#include "netflix_vgcdrm.h"
#include "vgc_drmplayreadyutils.h"

#if (defined _DEBUG  || defined WIN32)
#define EPGE_DBG(params)  EPGE_NFX_DBG(params)
#else
#ifdef NFX_PARTNER_PRINTF
#define EPGE_ENTRY_DBG(params) do { printf("FUN: %s | LINE: %d | INFO | ", __FUNCTION__, __LINE__);printf params; printf("\n"); } while (0)
#define EPGE_DBG(params)   do { printf("FUN: %s | LINE: %d | INFO | ", __FUNCTION__, __LINE__);printf params; printf("\n"); } while (0)
#define EPGE_EXIT_DBG(params) do { printf("FUN: %s | LINE: %d | INFO | ", __FUNCTION__, __LINE__);printf params; printf("\n"); } while (0)
#else
#define EPGE_ENTRY_DBG(params)
#define EPGE_DBG(params)
#define EPGE_EXIT_DBG(params)
#endif
#endif
UBYTE g_nfx_comp_id = 0xFF;
STATUS
ENGAPINFXUTIL_GetESNLength ( ULONG* esnLength )

{
    STATUS status = NOT_OK;
    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_NetflixGetESNLength: entry") );
    status = AVCU_Netflix_PR_HardenGetESNLength ( esnLength );
    EPGE_EXIT_DBG( ("ENGAPINFXUTIL_NetflixGetESNLength: exit") );
    return status;
}

STATUS
ENGAPINFXUTIL_GetESN ( UBYTE* esn, ULONG esnLength )

{
    STATUS status = NOT_OK;
    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_NetflixGetESN: entry") );

    if ( esnLength > 0 )
    {
        status = AVCU_Netflix_PR_HardenGetESN ( esn, esnLength );
        if ( status == OK && esn )
        {
            EPGE_DBG( ("ENGAPINFXUTIL_NetflixGetESN: Input - esn address = %x", esn) );
        }
    }
    EPGE_EXIT_DBG( ("ENGAPINFXUTIL_NetflixGetESN: exit") );
    return status;
}


STATUS
ENGAPINFXUTIL_GetKPWLength ( ULONG* KPWLength )

{
    STATUS status = NOT_OK;
    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_NetflixGetKPWLength: entry") );
    status = AVCU_Netflix_PR_HardenGetKPWLength ( KPWLength );
    EPGE_EXIT_DBG( ("ENGAPINFXUTIL_NetflixGetKPWLength: exit") );
    return status;
}

STATUS
ENGAPINFXUTIL_GetKPW ( UBYTE* KPW, ULONG KPWLength )

{
    STATUS status = NOT_OK;
    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_NetflixGetKPW: entry") );

    if ( KPWLength > 0 )
    {
        status = AVCU_Netflix_PR_HardenGetKPW ( KPW, KPWLength );
        if ( status == OK && KPW )
        {
            EPGE_DBG( ("ENGAPINFXUTIL_NetflixGetKPW: Input - KPW address = %x", KPW) );
        }
    }
    EPGE_EXIT_DBG( ("ENGAPINFXUTIL_NetflixGetKPW: exit") );
    return status;
}
STATUS
ENGAPINFXUTIL_PREnableSecureStop ( BOOLEAN use )
{
    STATUS status = NOT_OK;
    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_PREnableSecureStop: entry") );
    status = AVCU_Netflix_PR_EnableSecureStop ( use );
    EPGE_EXIT_DBG( ("ENGAPINFXUTIL_PREnableSecureStop: exit") );
    return status;
}

STATUS
ENGAPINFXUTIL_PRGetSecureStop ( /*_in_*/void * context,/* _in_*/
                                UBYTE* sessionId, UBYTE *rawData,
                                SHORT *rawSize )
{
    STATUS status = NOT_OK;
    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_PRGetSecureStop: entry") );
    status = AVCU_Netflix_PR_GetSecureStop ( context, sessionId, rawData,
                                             rawSize );
    EPGE_EXIT_DBG( ("ENGAPINFXUTIL_PRGetSecureStop: exit") );
    return status;
}

STATUS
ENGAPINFXUTIL_PRGetSecureStopIDs ( /*_in_*/void * context,/* _in_*/
                                   UBYTE** sessionIds, SHORT *count )
{
    STATUS status = NOT_OK;
    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_PRGetSecureStopIDs: entry") );
    status = AVCU_Netflix_PR_GetSecureStopIDs ( context, sessionIds, count );
    EPGE_EXIT_DBG( ("ENGAPINFXUTIL_PRGetSecureStopIDs: exit") );
    return status;
}

STATUS
ENGAPINFXUTIL_PRSupportSecureStop ( BOOLEAN *supported )
{
    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_PRSupportSecureStop: entry") );
    *supported = AVCU_Netflix_PR_SupportSecureStop ( );
    EPGE_EXIT_DBG( ("ENGAPINFXUTIL_PRSupportSecureStop: exit") );
    return OK;
}

STATUS
ENGAPINFXUTIL_PRCommitSecureStop ( /*_in_*/void *context,/* _in_*/
                                   UBYTE* sessionId )
{
    STATUS status = NOT_OK;
    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_PRCommitSecureStop: entry") );
    status = AVCU_Netflix_PR_CommitSecureStop ( context, sessionId );
    EPGE_EXIT_DBG( ("ENGAPINFXUTIL_PRCommitSecureStop: exit") );
    return status;

}

STATUS
ENGAPINFXUTIL_PRResetSecureStop ( /*_in_*/void *context,/* _in_*/ULONG* count )
{
    STATUS status = NOT_OK;
    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_PRResetSecureStop: entry") );
    status = AVCU_Netflix_PR_ResetSecureStop ( context, count );
    EPGE_EXIT_DBG( ("ENGAPINFXUTIL_PRResetSecureStop: exit") );
    return status;
}

STATUS
ENGAPINFXUTIL_DRMClock_GetSystemTime ( /*_in_*/void * context,
                                       ULONG *utctimelow,
                                       ULONG *utctimehigh )
{
    STATUS status = NOT_OK;
    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_DRMClock_GetSystemTime: entry") );
    status = AVCU_Netflix_PR_Clock_GetSystemTime ( context, utctimelow,
                                                   utctimehigh );
    EPGE_EXIT_DBG( ("ENGAPINFXUTIL_DRMClock_GetSystemTime: exit") );
    return status;
}

STATUS
ENGAPINFXUTIL_DRMGetLdlSessionsLimit ( /*_in_*/void * context, ULONG *ldlLimit )
{
    STATUS status = NOT_OK;
    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_DRMGetLdlSessionsLimit: entry") );
    status = AVCU_Netflix_PR_GetLdlSessionsLimit ( context, ldlLimit );
    EPGE_EXIT_DBG( ("ENGAPINFXUTIL_DRMGetLdlSessionsLimit: exit") );
    return status;
}

/*WebCrypto*/
STATUS
ENGAPINFXUTIL_WebCrypto_Init (/*const DataBuffer &prngSeed*/)
{
    STATUS status = NOT_OK;
    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_WebCrypto_Init: entry") );
    status = AVCU_Netflix_WebCrypto_Init ( );
    EPGE_EXIT_DBG( ("ENGAPINFXUTIL_WebCrypto_Init: exit") );
    return status;
}
STATUS
ENGAPINFXUTIL_WebCrypto_AesCbc ( ULONG keyHandle, const UBYTE * ivIn,
                                 const UBYTE * dataIn,
                                 const ULONG dataInLength, ULONG cipherOp,
                                 /*out*/UBYTE * dataOut,
                                 ULONG* dataOut_len )
{
    STATUS status = NOT_OK;
    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_WebCrypto_aesCbc: entry") );
    status = AVCU_Netflix_WebCrypto_aesCbc ( keyHandle, ivIn, dataIn,
                                             dataInLength,
                                             cipherOp,
                                             dataOut,
                                             dataOut_len );
    EPGE_EXIT_DBG( ("ENGAPINFXUTIL_WebCrypto_aesCbc: exit") );
    return status;
}
STATUS
ENGAPINFXUTIL_WebCrypto_Hmac ( ULONG keyHandle, const ULONG algorithm,
                               const UBYTE * data,
                               const ULONG dataLen,
                               /*out*/UBYTE * hmac, /*out*/
                               ULONG hmacLen )
{
    STATUS status = NOT_OK;
    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_WebCrypto_hmac: entry") );

    status = AVCU_Netflix_WebCrypto_hmac ( keyHandle, algorithm, data, dataLen,
                                           hmac,
                                           hmacLen );
    EPGE_EXIT_DBG( ("ENGAPINFXUTIL_WebCrypto_hmac: exit") );
    return status;
}
STATUS
ENGAPINFXUTIL_WebCrypto_HmacVerify ( ULONG keyHandle, const ULONG algorithm,
                                     const UBYTE * data,
                                     ULONG data_len, const UBYTE * signature,
                                     ULONG signature_len,/*out*/
                                     BOOLEAN *isVerified )
{
    STATUS status = NOT_OK;
    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_WebCrypto_hmacVerify: entry") );

    status = AVCU_Netflix_WebCrypto_hmacVerify ( keyHandle, algorithm, data,
                                                 data_len,
                                                 signature,
                                                 signature_len,
                                                 isVerified );
    EPGE_EXIT_DBG( ("ENGAPINFXUTIL_WebCrypto_hmacVerify: exit") );
    return status;

}
STATUS
ENGAPINFXUTIL_WebCrypto_GetNamedKey ( const UBYTE *name,
                                      /*out*/ULONG *keyHandle )
{
    STATUS status = NOT_OK;
    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_WebCrypto_GetNamedKey: entry") );

    status = AVCU_Netflix_WebCrypto_getNamedKey ( name, keyHandle );
    EPGE_EXIT_DBG( ("ENGAPINFXUTIL_WebCrypto_GetNamedKey: exit") );
    return status;
}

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
                                            ULONG* clearDataOutLength )
{
    STATUS status = NOT_OK;
    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_WebCrypto_loadDecryptedData: entry") );

    status = AVCU_Netflix_WebCrypto_loadDecryptedData ( keyHandle, cipherData,
                                                        cipherDataLength, iv,
                                                        clearDataOut,
                                                        clearDataOutLength );
    EPGE_EXIT_DBG( ("ENGAPINFXUTIL_WebCrypto_loadDecryptedData: exit") );
    return status;
}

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
                                             ULONG* cipherDataOutLength )
{
    STATUS status = NOT_OK;
    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_WebCrypto_storeEncryptedData: entry") );

    status = AVCU_Netflix_WebCrypto_storeEncryptedData ( keyHandle, clearData,
                                                         clearDataLength, iv,
                                                         cipherDataOut,
                                                         cipherDataOutLength );
    EPGE_EXIT_DBG( ("ENGAPINFXUTIL_WebCrypto_storeEncryptedData: exit") );
    return status;
}
