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
 *  Task/Module Name    :  netflix_vgcdrmserver
 *  File Name                      :  netflix_vgcdrmserver.c
 *  Author                             :  vshivaji
 *  Originated                     :
 *
 *  Description                     :  VGC DRM server interface for Netflix
 *
 *
 *******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $ Revision:   1.0 $Author:  vshivaji  $Date: 31-Mar-2017 $
 *  TODO
 *  1. Cleaup the unwanted/commented code
 ******************************************************************************/

#include "type.h"
#include "hditype.h"
#include "device.h"
#include <nds/xstd.h>
#include "xtv1_037.h"

#include "apitype.h"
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
#include "applog.h"
/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "parental.h"
#include "videoguard.h"

#include "appengrpc.h"
#include "netflix_vgcdrm.h"
#include "netflix_vgcdrmserver.h"
#include "appengrpcserver.h"
#include "memman_api.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

#define SAFEC_MEMCPY_S(dest, src, size)   memcpy_s(dest, size, src, size)

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_NFX_DBG(params)
    #define EPGE_ENTRY_DBG(params)  EPGE_NFX_DBG(params)
    #define EPGE_ENTRY_DBG(params)  EPGE_NFX_DBG(params)
    #define HEXDUMPDATA(data, length) {UBYTE *data_ptr = data; printf("##DUMP START##\n");while(data_ptr!=NULL && length > 0){ printf ( "%02x", *(data_ptr++)); length--; }printf("\n##DUMP END##");}
#else
    #define HEXDUMPDATA(data, length)
    #ifdef NFX_PARTNER_PRINTF
        #define EPGE_ENTRY_DBG(params) do { printf("FUN: %s | LINE: %d | INFO | ", __FUNCTION__, __LINE__);printf params; printf("\n"); } while (0)
        #define EPGE_DBG(params)   do { printf("FUN: %s | LINE: %d | INFO | ", __FUNCTION__, __LINE__);printf params; printf("\n"); } while (0)
        #define EPGE_EXIT_DBG(params) do { printf("FUN: %s | LINE: %d | INFO | ", __FUNCTION__, __LINE__);printf params; printf("\n"); } while (0)
    #else
        #define EPGE_DBG(params)
    #endif
#endif

// session ID
#define TEE_SESSION_ID_LEN                        16 // session ID length

// key ID
#define TEE_KEY_ID_LEN                            16 // content key ID length

#define TEE_MAX_NUM_SECURE_STOPS                   8 // maximum number of persisted secure stops
#define VGC_DRM_HARDENING_IV_SIZE 16
#define FREE_PTR(ptr)   if(ptr) { APIFree ( ptr ) ; ptr = NULL; }

/**************************Global Functions**************************/

SYSTEM_STATUS
ENGAPINFXUTIL_NetflixGetESNLength_Stub ( uint32_t msg_id, uint8_t *pl,
                                         uint32_t pl_sz,
                                         IPCUtil_Message *msg )

{
    uint32_t msg_len = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status = ERROR;
    uint8_t *esn = NULL;
    uint32_t esnlength = 0;

    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_NetflixGetESNLength_Stub") );

    api_status = ENGAPINFXUTIL_GetESNLength ( &esnlength );
    EPGE_DBG(
            ("ENGAPINFXUTIL_NetflixGetESNLength_Stub: server returned: esnlength = %ld",esnlength) );
    msg_len += IPCUtil_SizeofUint32 ( ); // api_status
    msg_len += IPCUtil_SizeofUint32 ( ); // esnlength

    status = IPCUtil_AllocateMessage ( msg, msg_len, 0 );
    EPGE_DBG( ("status = %ld [%ld]", status, SERIALIZE_OK) );
    if ( status == MEMMAN_API_STATUS_OK )
    {
        status = IPCUtil_SerializeUint32 ( msg, api_status );
        EPGE_DBG( ("serializing esnlength") );
        status = IPCUtil_SerializeUint32 ( msg, esnlength );
    }
    else
    {
        status = APPENGRPC_FillReturnStatus ( msg, ERROR );
    }
    return status;
}

SYSTEM_STATUS
ENGAPINFXUTIL_NetflixGetESN_Stub ( uint32_t msg_id, uint8_t *pl,
                                   uint32_t pl_sz,
                                   IPCUtil_Message *msg )

{
    uint32_t msg_len = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status = ERROR;
    uint8_t *esn = NULL;
    uint32_t esnlength = 0;

    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_NetflixGetESN_Stub") );
    pl = ( uint8_t * ) IPCUtil_DeserializeUint32 (
            pl, ( uint32_t * ) ( &esnlength ) );
    esn = ( uint8_t * ) APIMalloc ( sizeof(uint8_t) * esnlength );

    if ( esn )
    {
        api_status = ENGAPINFXUTIL_GetESN ( esn, esnlength );
        EPGE_DBG(
                ("ENGAPINFXUTIL_NetflixGetESN_Stub: server returned: esnlength = %ld",esnlength) );
        msg_len += IPCUtil_SizeofUint32 ( ); // api_status
        msg_len += IPCUtil_SizeofUint8 ( ) * esnlength; /*esn*/

        status = IPCUtil_AllocateMessage ( msg, msg_len, 0 );
        EPGE_DBG( ("status = %ld [%ld]", status, SERIALIZE_OK) );
        if ( status == MEMMAN_API_STATUS_OK )
        {
            status = IPCUtil_SerializeUint32 ( msg, api_status );
            if ( esn )
            {
                EPGE_DBG( ("serializing esn") );
                status |= IPCUtil_SerializeData ( msg, esn, esnlength );

                EPGE_DBG( ("server: esn:%x",esn) );
            }
        }
        else
        {
            status = APPENGRPC_FillReturnStatus ( msg, ERROR );
        }
        FREE_PTR ( esn );
    }
    else
    {
        status = APPENGRPC_FillReturnStatus ( msg, ERROR );
    }

    return status;
}

SYSTEM_STATUS
ENGAPINFXUTIL_NetflixGetKPWLength_Stub ( uint32_t msg_id, uint8_t *pl,
                                         uint32_t pl_sz,
                                         IPCUtil_Message *msg )

{
    uint32_t msg_len = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status = ERROR;
    uint8_t *KPW = NULL;
    uint32_t KPWlength = 0;

    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_NetflixGetKPWLength_Stub") );

    api_status = ENGAPINFXUTIL_GetKPWLength ( &KPWlength );
    EPGE_DBG(
            ("ENGAPINFXUTIL_NetflixGetKPWLength_Stub: server returned: KPWlength = %ld",KPWlength) );
    msg_len += IPCUtil_SizeofUint32 ( ); // api_status
    msg_len += IPCUtil_SizeofUint32 ( ); // KPWlength

    status = IPCUtil_AllocateMessage ( msg, msg_len, 0 );
    EPGE_DBG( ("status = %ld [%ld]", status, SERIALIZE_OK) );
    if ( status == MEMMAN_API_STATUS_OK )
    {
        status = IPCUtil_SerializeUint32 ( msg, api_status );
        EPGE_DBG( ("serializing KPWlength") );
        status = IPCUtil_SerializeUint32 ( msg, KPWlength );
    }
    else
    {
        status = APPENGRPC_FillReturnStatus ( msg, ERROR );
    }
    return status;
}

SYSTEM_STATUS
ENGAPINFXUTIL_NetflixGetKPW_Stub ( uint32_t msg_id, uint8_t *pl,
                                   uint32_t pl_sz,
                                   IPCUtil_Message *msg )

{
    uint32_t msg_len = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status = ERROR;
    uint8_t *KPW = NULL;
    uint32_t KPWlength = 0;

    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_NetflixGetKPW_Stub") );
    pl = ( uint8_t * ) IPCUtil_DeserializeUint32 (
            pl, ( uint32_t * ) ( &KPWlength ) );
    KPW = ( uint8_t * ) APIMalloc ( sizeof(uint8_t) * KPWlength );

    if ( KPW )
    {
        api_status = ENGAPINFXUTIL_GetKPW ( KPW, KPWlength );
        EPGE_DBG(
                ("ENGAPINFXUTIL_NetflixGetKPW_Stub: server returned: KPWlength = %ld",KPWlength) );
        msg_len += IPCUtil_SizeofUint32 ( ); // api_status
        msg_len += IPCUtil_SizeofUint8 ( ) * KPWlength; /*KPW*/

        status = IPCUtil_AllocateMessage ( msg, msg_len, 0 );
        EPGE_DBG( ("status = %ld [%ld]", status, SERIALIZE_OK) );
        if ( status == MEMMAN_API_STATUS_OK )
        {
            status = IPCUtil_SerializeUint32 ( msg, api_status );
            if ( KPW )
            {
                EPGE_DBG( ("serializing KPW") );
                status |= IPCUtil_SerializeData ( msg, KPW, KPWlength );

                EPGE_DBG( ("server: KPW:%x",KPW) );
            }
        }
        else
        {
            status = APPENGRPC_FillReturnStatus ( msg, ERROR );
        }
        FREE_PTR ( KPW );
    }
    else
    {
        status = APPENGRPC_FillReturnStatus ( msg, ERROR );
    }

    return status;
}
SYSTEM_STATUS
ENGAPINFXUTIL_PREnableSecureStop_Stub ( uint32_t msg_id, uint8_t *pl,
                                        uint32_t pl_sz,
                                        IPCUtil_Message *msg )
{
    uint32_t msg_len = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status = ERROR;
    uint8_t useSecureStop = 0;
    pl = ( uint8_t * ) IPCUtil_DeserializeUint8 (
            pl, ( uint8_t * ) ( &useSecureStop ) );
    EPGE_ENTRY_DBG(
            ("ENGAPINFXUTIL_PREnableSecureStop_Stub: useSecureStop = %d",useSecureStop) );
    api_status = ENGAPINFXUTIL_PREnableSecureStop ( useSecureStop );
    msg_len += IPCUtil_SizeofUint32 ( ); /*api_status*/
    status = IPCUtil_AllocateMessage ( msg, msg_len, 0 );
    if ( status == MEMMAN_API_STATUS_OK )
    {
        status = IPCUtil_SerializeUint32 ( msg, api_status );
    }
    else
    {
        status = APPENGRPC_FillReturnStatus ( msg, ERROR );
    }
    return status;
}

SYSTEM_STATUS
ENGAPINFXUTIL_PRGetSecureStop_Stub ( uint32_t msg_id, uint8_t *pl,
                                     uint32_t pl_sz,
                                     IPCUtil_Message *msg )
{
    uint32_t msg_len = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status = ERROR;
    uint8_t* sessionId = NULL;
    uint8_t* rawData = NULL;
    uint16_t rawSize = 0, sessionIdLength = 0;
    uint32_t context = 0;

    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_DRMGetSecureStop_Stub") );
    pl = ( uint8_t * ) IPCUtil_DeserializeUint32 (
            pl, ( uint32_t * ) ( &context ) );
    pl = ( uint8_t * ) IPCUtil_DeserializeUint32 (
            pl,
            ( uint32_t * ) ( &sessionIdLength ) );
    pl = ( uint8_t * ) IPCUtil_DeSerializeData ( pl,
                                                 ( uint8_t * ) ( &sessionId ),
                                                 sessionIdLength ); /* sessionidlength is 16 bytes*/
    EPGE_DBG(
            ("%s: context = 0x%x, sessionId = 0x%x", __FUNCTION__, context, sessionId) );

    ENGAPINFXUTIL_PRGetSecureStop ( context, sessionId, rawData, &rawSize );
    msg_len += IPCUtil_SizeofUint32 ( ); /* api_status*/
    msg_len += IPCUtil_SizeofUint16 ( ); /* rawSize*/
    msg_len += rawSize; /*rawData of size rawSize*/
    status = IPCUtil_AllocateMessage ( msg, msg_len, 0 );
    if ( status == MEMMAN_API_STATUS_OK )
    {
        status = IPCUtil_SerializeUint32 ( msg, api_status );
        status |= IPCUtil_SerializeUint16 ( msg, rawSize );
        status |= IPCUtil_SerializeData ( msg, ( uint8_t * ) rawData, rawSize );
    }
    else
    {
        status = APPENGRPC_FillReturnStatus ( msg, ERROR );
    }
    return status;
}

SYSTEM_STATUS
ENGAPINFXUTIL_PRGetSecureStopIDs_Stub ( uint32_t msg_id, uint8_t *pl,
                                        uint32_t pl_sz,
                                        IPCUtil_Message *msg )
{
    uint32_t msg_len = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status = ERROR;
    uint8_t sessionIds [ TEE_MAX_NUM_SECURE_STOPS ] [ TEE_SESSION_ID_LEN ] =
            { 0 };
    int16_t count = 0;
    uint32_t sessionIdLength = TEE_SESSION_ID_LEN; /* assumption*/
    uint32_t context = 0;
    int sessionIndex = 0;

    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_DRMGetSecureStopIDs_Stub") );
    pl = ( uint8_t * ) IPCUtil_DeserializeUint32 (
            pl, ( uint32_t * ) ( &context ) );
    pl = ( uint8_t * ) IPCUtil_DeserializeUint32 (
            pl,
            ( uint32_t * ) ( &sessionIdLength ) );
    // pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)(&sessionIds), sessionIdLength); //TODO sessionidlength is 16 bytes
    EPGE_DBG( ("%s: context = 0x%x", __FUNCTION__, context) );

    ENGAPINFXUTIL_PRGetSecureStopIDs ( ( void * ) &context, sessionIds,
                                       &count );
    msg_len += IPCUtil_SizeofUint32 ( ); /* api_status*/
    msg_len += IPCUtil_SizeofInt ( );  /*count*/
    msg_len += count * sessionIdLength * IPCUtil_SizeofUint32 ( ); /*count x length of pointers of sessionIds*/
    status = IPCUtil_AllocateMessage ( msg, msg_len, 0 );
    if ( status == MEMMAN_API_STATUS_OK )
    {
        status = IPCUtil_SerializeUint32 ( msg, api_status );
        status |= IPCUtil_SerializeInt ( msg, count );

        for ( sessionIndex = 0; sessionIndex < count;
                sessionIndex++ )/*, ( uint8_t ** )sessionIds++ )*/
        {
            status |= IPCUtil_SerializeData (
                    msg, ( uint8_t * ) sessionIds [ sessionIndex ],
                    sessionIdLength );
        }
    }
    else
    {
        status = APPENGRPC_FillReturnStatus ( msg, ERROR );
    }

    return status;
}

SYSTEM_STATUS
ENGAPINFXUTIL_PRSupportSecureStop_Stub ( uint32_t msg_id, uint8_t *pl,
                                         uint32_t pl_sz,
                                         IPCUtil_Message *msg )
{
    uint32_t msg_len = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status = ERROR;
    int16_t count = 0;
    BOOLEAN supported = FALSE;
    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_PRSupportSecureStop_Stub") );
    api_status = ENGAPINFXUTIL_PRSupportSecureStop ( &supported );
    msg_len += IPCUtil_SizeofUint32 ( ); /* api_status*/
    msg_len += IPCUtil_SizeofUint8 ( ); /* supported*/
    status = IPCUtil_AllocateMessage ( msg, msg_len, 0 );
    if ( status == MEMMAN_API_STATUS_OK )
    {
        status = IPCUtil_SerializeUint32 ( msg, api_status );
        status |= IPCUtil_SerializeUint8 ( msg, supported ); //TODO need to take care of sending BOOLEAN via IPC
    }
    else
    {
        status = APPENGRPC_FillReturnStatus ( msg, ERROR );
    }
    return status;
}

SYSTEM_STATUS
ENGAPINFXUTIL_PRCommitSecureStop_Stub ( uint32_t msg_id, uint8_t *pl,
                                        uint32_t pl_sz,
                                        IPCUtil_Message *msg )
{
    uint32_t msg_len = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status = ERROR;
    uint8_t* sessionId = NULL;
    int16_t count = 0;
    uint32_t sessionIdLength = 0; //TODO assumption
    uint32_t context = 0;
    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_PRCommitSecureStop_Stub") );

    pl = ( uint8_t * ) IPCUtil_DeserializeUint32 (
            pl, ( uint32_t * ) ( &context ) );
    pl = ( uint8_t * ) IPCUtil_DeserializeUint32 (
            pl,
            ( uint32_t * ) ( &sessionIdLength ) );
    sessionId = ( uint8_t * ) APIMalloc (
            sessionIdLength * ( sizeof(uint8_t) ) );
    if ( sessionId )
    {
        pl = ( uint8_t * ) IPCUtil_DeSerializeData (
                pl,
                ( uint32_t * ) ( &sessionId ),
                sessionIdLength );
        api_status = ENGAPINFXUTIL_PRCommitSecureStop ( context, sessionId );

        msg_len += IPCUtil_SizeofUint32 ( ); /*api_status*/
        // msg_len += count * sessionIdLength *  IPCUtil_SizeofUint32() ; //count x length of pointers of sessionIds
        status = IPCUtil_AllocateMessage ( msg, msg_len, 0 );
        if ( MEMMAN_API_STATUS_OK == status )
        {
            status = IPCUtil_SerializeUint32 ( msg, api_status );
        }
        else
        {
            status = APPENGRPC_FillReturnStatus ( msg, ERROR );
        }
        FREE_PTR ( sessionId );
    }
    else
    {
        status = APPENGRPC_FillReturnStatus ( msg, ERROR );
    }

    return status;
}

SYSTEM_STATUS
ENGAPINFXUTIL_PRResetSecureStop_Stub ( uint32_t msg_id, uint8_t *pl,
                                       uint32_t pl_sz,
                                       IPCUtil_Message *msg )
{
    uint32_t msg_len = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status = ERROR;
    int16_t count = 0;
    uint32_t context = 0;

    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_PRResetSecureStop_Stub") );
    pl = ( uint8_t * ) IPCUtil_DeserializeUint32 (
            pl, ( uint32_t * ) ( &context ) );
    //pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)(&sessionIdLength));
    // pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)(&sessionIds), sessionIdLength); //TODO sessionidlength is 16 bytes
    EPGE_DBG( ("%s: context = 0x%x", __FUNCTION__, context) );

    api_status = ENGAPINFXUTIL_PRResetSecureStop ( ( void * ) &context,
                                                   &count );

    msg_len += IPCUtil_SizeofUint32 ( ); // count
    msg_len += IPCUtil_SizeofUint32 ( ); // api_status
    status = IPCUtil_AllocateMessage ( msg, msg_len, 0 );
    if ( status == MEMMAN_API_STATUS_OK )
    {
        status = IPCUtil_SerializeUint32 ( msg, api_status );
        status |= IPCUtil_SerializeUint32 ( msg, count );
    }
    else
    {
        status = APPENGRPC_FillReturnStatus ( msg, ERROR );
    }

    return status;
}

SYSTEM_STATUS
ENGAPINFXUTIL_DRMClock_GetSystemTime_Stub ( uint32_t msg_id, uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg )
{
    uint32_t msg_len = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status = ERROR;
    uint32_t utctime [ 2 ];

    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_DRMClock_GetSystemTime_Stub") );

    EPGE_DBG( ("ENGAPINFXUTIL_DRMClock_GetSystemTime_Stub() Enter ") );

    api_status = ENGAPINFXUTIL_DRMClock_GetSystemTime ( NULL, &utctime [ 0 ],
                                                        &utctime [ 1 ] );

    EPGE_DBG( ("%s() api_status = 0x%x", __FUNCTION__, api_status) );
    EPGE_DBG( ("%s: utctime [0] = %ld", __FUNCTION__, utctime[0]) );
    EPGE_DBG( ("%s: utctime [1] = %ld", __FUNCTION__, utctime[1]) );
    msg_len += IPCUtil_SizeofUint32 ( ); /*status*/
    msg_len += IPCUtil_SizeofUint32 ( ); /*utctimelow*/
    msg_len += IPCUtil_SizeofUint32 ( ); /* utctimehigh*/

    EPGE_DBG( ("%s: msg_len = %d", __FUNCTION__, msg_len) );

    status = IPCUtil_AllocateMessage ( msg, msg_len, 0 );

    if ( status == MEMMAN_API_STATUS_OK )
    {
        status = IPCUtil_SerializeUint32 ( msg, api_status );

        EPGE_DBG(
                ("%s() after serialize api_status status = 0x%x", __FUNCTION__,
                status) );

        status |= IPCUtil_SerializeUint32 ( msg, utctime [ 0 ] );

        EPGE_DBG( ("%s() status = 0x%x", __FUNCTION__, status) );

        status |= IPCUtil_SerializeUint32 ( msg, utctime [ 1 ] );

        EPGE_DBG( ("%s() after second serialize status = 0x%x", __FUNCTION__,
                  status) );
    }
    else
    {
        status = APPENGRPC_FillReturnStatus ( msg, ERROR );
    }

    EPGE_DBG( ("ENGAPINFXUTIL_DRMClock_GetSystemTime_Stub() Exit ") );

    return status;
}

SYSTEM_STATUS
ENGAPINFXUTIL_DRMGetLdlSessionsLimit_Stub ( uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg )
{
    uint32_t msg_len = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status = ERROR;
    uint32_t ldlLimit = 0;

    EPGE_ENTRY_DBG( ("ENGAPIDRMClock_ENGAPIDRMGetLdlSessionsLimit_Stub") );

    EPGE_DBG(
            ("ENGAPIDRMClock_ENGAPIDRMGetLdlSessionsLimiENGAPINFXUTIL_() Enter ") );

    api_status = ENGAPINFXUTIL_DRMGetLdlSessionsLimit ( NULL, &ldlLimit );

    EPGE_DBG(
            ("%s() ldlLimit = %ld api_status = 0x%x", __FUNCTION__, ldlLimit, api_status) );

    msg_len += IPCUtil_SizeofUint32 ( ); /* status*/
    msg_len += IPCUtil_SizeofUint32 ( ); /*ldlLimit*/

    EPGE_DBG( ("%s: msg_len = %d", __FUNCTION__, msg_len) );

    status = IPCUtil_AllocateMessage ( msg, msg_len, 0 );

    if ( MEMMAN_API_STATUS_OK == status )
    {
        status = IPCUtil_SerializeUint32 ( msg, api_status );

        EPGE_DBG(
                ("%s() after serialize api_status status = 0x%x", __FUNCTION__, status) );

        status |= IPCUtil_SerializeUint32 ( msg, ldlLimit );

        EPGE_DBG(
                ("ENGAPINFXUTIL_DRMClock_GetLdlSessionsLimit_Stub() Exit status = 0x%x", status) );
    }
    else
    {
        status = APPENGRPC_FillReturnStatus ( msg, ERROR );
    }

    return status;
}

STATUS
ENGAPINFXUTIL_WebCrypto_Init_Stub ( uint32_t msg_id,
                                    uint8_t *pl,
                                    uint32_t pl_sz,
                                    IPCUtil_Message *msg )
{
    uint32_t msg_len = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status = ERROR;

    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_WebCrypto_Init_Stub") );
    api_status = ENGAPINFXUTIL_WebCrypto_Init ( );

    msg_len += IPCUtil_SizeofUint32 ( ); /*api_status*/
    status = IPCUtil_AllocateMessage ( msg, msg_len, 0 );
    if ( MEMMAN_API_STATUS_OK == status )
    {
        status = IPCUtil_SerializeUint32 ( msg, api_status );
    }
    else
    {
        status = APPENGRPC_FillReturnStatus ( msg, ERROR );
    }

    return status;
}
STATUS
ENGAPINFXUTIL_WebCrypto_AesCbc_Stub ( uint32_t msg_id,
                                      uint8_t *pl,
                                      uint32_t pl_sz,
                                      IPCUtil_Message *msg )

{
    uint32_t msgin_len = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status = ERROR;

    uint32_t keyHandle;
    uint8_t * ivIn = NULL;
    uint8_t * dataIn = NULL;
    uint32_t dataInLength = 0;
    uint32_t cipherOp = 0;
    uint8_t * dataOut = NULL; /*out*/
    uint32_t dataOut_len = 0;

    pl = ( uint8_t * ) IPCUtil_DeserializeUint32 (
            pl, ( uint32_t * ) ( &keyHandle ) );
    /*dataIn*/
    pl = ( uint8_t * ) IPCUtil_DeserializeUint32 (
            pl, ( uint32_t * ) ( &dataInLength ) );
    if ( dataInLength <= 0 )
    {
        EPGE_DBG(
                ("ENGAPINFXUTIL_WebCrypto_aesCbc_Stub, Failed dataInLength is NOT passed!") );
        status = APPENGRPC_FillReturnStatus ( msg, ERROR );
        return status;
    }
    pl = ( uint8_t * ) IPCUtil_DeserializeUint32 (
            pl, ( uint32_t * ) ( &cipherOp ) );

    ivIn = ( uint8_t * ) APIMalloc (
            sizeof(uint8_t) * VGC_DRM_HARDENING_IV_SIZE );

    dataIn = ( uint8_t * ) APIMalloc ( sizeof(uint8_t) * dataInLength );

    if ( ivIn && dataIn )
    {
        pl = ( uint8_t * ) IPCUtil_DeSerializeData ( pl, ivIn,
        VGC_DRM_HARDENING_IV_SIZE );
        pl = ( uint8_t * ) IPCUtil_DeSerializeData ( pl, dataIn, dataInLength );

        EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_WebCrypto_aesCbc_Stub") );
        api_status = ENGAPINFXUTIL_WebCrypto_AesCbc ( keyHandle, ivIn, dataIn,
                                                      dataInLength,
                                                      cipherOp,
                                                      dataOut,
                                                      &dataOut_len );
        if ( dataOut_len <= 0 )
        {
            EPGE_DBG(
                    ("ENGAPINFXUTIL_WebCrypto_aesCbc_Stub, Failed dataOut_len is invalid!") );
            status = APPENGRPC_FillReturnStatus ( msg, ERROR );
            goto clean_exit;
        }
        msgin_len += IPCUtil_SizeofUint32 ( ); /*api_status*/
        msgin_len += IPCUtil_SizeofUint32 ( ); /*dataOut_len*/
        msgin_len += ( IPCUtil_SizeofUint8 ( ) * dataOut_len ); /*dataOut*/
        status = IPCUtil_AllocateMessage ( msg, msgin_len, 0 );
        if ( MEMMAN_API_STATUS_OK == status )
        {
            status = IPCUtil_SerializeUint32 ( msg, api_status );
            status |= IPCUtil_SerializeUint32 ( msg, dataOut_len );
            if ( dataOut_len )
            {
                status |= IPCUtil_SerializeData ( msg, dataOut, dataOut_len );
            }
        }
        else
        {
            status = APPENGRPC_FillReturnStatus ( msg, ERROR );
        }
        goto clean_exit;
    }
    else
    {
        status = APPENGRPC_FillReturnStatus ( msg, ERROR );
    }
clean_exit:
    FREE_PTR ( ivIn );
    FREE_PTR ( dataIn );
    return status;
}

STATUS
ENGAPINFXUTIL_WebCrypto_Hmac_Stub ( uint32_t msg_id,
                                    uint8_t *pl,
                                    uint32_t pl_sz,
                                    IPCUtil_Message *msg )
{

    UBYTE* shm_data = NULL;
    UBYTE shm_key [ APPENGRPC_SHARED_MEM_KEY_SIZE ] = { 0 };
    ULONG shm_iv_offset = 0, shm_datain_offset = VGC_DRM_HARDENING_IV_SIZE,
            shm_dataout_offset = 0, shm_length = 0;

    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status = ERROR;
    uint32_t msg_len = 0u;
    uint32_t keyHandle = 0;
    uint32_t algorithm = 0;
    uint32_t dataLen = 0;
    uint8_t * data = NULL;
    uint32_t hmacLen = 0;
    uint8_t * hmac = NULL; /*out*/

    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_WebCrypto_hmac_Stub") );
    pl = ( uint8_t * ) IPCUtil_DeserializeUint32 (
            pl, ( uint32_t * ) ( &keyHandle ) );
    pl = ( uint8_t * ) IPCUtil_DeserializeUint32 (
            pl, ( uint32_t * ) ( &algorithm ) );
    /*dataLen*/
    pl = ( uint8_t * ) IPCUtil_DeserializeUint32 (
            pl, ( uint32_t * ) ( &dataLen ) );
    if ( dataLen <= 0 )
    {
        EPGE_DBG(
                ("ENGAPINFXUTIL_WebCrypto_hmac_Stub, Failed dataLen is NOT passed!") );
        status = APPENGRPC_FillReturnStatus ( msg, ERROR );
        return status;
    }
    data = ( uint8_t * ) APIMalloc ( sizeof(uint8_t) * dataLen );
    if ( data )
    {
        pl = ( uint8_t * ) IPCUtil_DeserializeUint32 (
                pl, ( uint32_t * ) ( &hmacLen ) );
        shm_length = dataLen + hmacLen;
        shm_dataout_offset = dataLen;
        APPENGRPC_SHARED_MEM_KEY_CREATE(
                                         shm_key,
                                         EPGE_RPC_FUNC_ID_WC_HMAC, 0 );
        shm_data = ( UBYTE* ) APPENGRPC_MapSharedMemory (
                ( const UBYTE * ) shm_key, ( ULONG ) ( shm_length ) );

        if ( shm_data != NULL && data != NULL )
        {
            if ( dataLen <= 0 )
            {
                EPGE_DBG(
                        ("ENGAPINFXUTIL_WebCrypto_hmac_Stub, Failed dataLen is invalid!") );
                status = APPENGRPC_FillReturnStatus ( msg, ERROR );
                APPENGRPC_UnmapSharedMemory ( shm_key );
                goto clean_exit;
            }
            memcpy_s ( data, dataLen, shm_data, dataLen );
            hmac = shm_data + shm_dataout_offset;
            api_status = ENGAPINFXUTIL_WebCrypto_Hmac ( keyHandle, algorithm,
                                                        data,
                                                        dataLen,
                                                        hmac,
                                                        hmacLen );
            msg_len += IPCUtil_SizeofUint32 ( ); /*api_status*/

            status = IPCUtil_AllocateMessage ( msg, msg_len, 0 );
            if ( MEMMAN_API_STATUS_OK == status )
            {
                status = IPCUtil_SerializeUint32 ( msg, api_status );

                if ( hmacLen )
                {
                    APPENGRPC_FlushSharedMemory ( shm_data, shm_length );
                }
                else
                {
                    EPGE_DBG(
                            ("ENGAPINFXUTIL_WebCrypto_hmac_Stub, Failed HMAC length = %d!", hmacLen) );
                }
            }
            else
            {
                EPGE_DBG(
                        ("ENGAPINFXUTIL_WebCrypto_hmac_Stub, IPC malloc failed!!") );
                status = APPENGRPC_FillReturnStatus ( msg, ERROR );
            }
            APPENGRPC_UnmapSharedMemory ( shm_key );
        }
        goto clean_exit;
    }
    else
    {
        EPGE_DBG(
                  ("ENGAPINFXUTIL_WebCrypto_hmac_Stub, data alloc failed!!!") );
        status = APPENGRPC_FillReturnStatus ( msg, ERROR );
    }
clean_exit:
FREE_PTR ( data );
    return status;
}
STATUS
ENGAPINFXUTIL_WebCrypto_HmacVerify_Stub ( uint32_t msg_id,
                                          uint8_t *pl,
                                          uint32_t pl_sz,
                                          IPCUtil_Message *msg )
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status = ERROR;
    uint32_t msg_len = 0u;

    /*API params*/
    uint32_t keyHandle;
    const uint32_t algorithm;
    uint8_t * data = NULL;
    uint32_t data_len;
    uint8_t * signature = NULL;
    uint32_t signature_len;
    BOOLEAN is_verified = FALSE;/*out*/

    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_WebCrypto_hmacVerify_Stub") );
    pl = ( uint8_t * ) IPCUtil_DeserializeUint32 (
            pl, ( uint32_t * ) ( &keyHandle ) );
    pl = ( uint8_t * ) IPCUtil_DeserializeUint32 (
            pl, ( uint32_t * ) ( &algorithm ) );
    /*data_len*/
    pl = ( uint8_t * ) IPCUtil_DeserializeUint32 (
            pl, ( uint32_t * ) ( &data_len ) );
    /*signature_len*/
    pl = ( uint8_t * ) IPCUtil_DeserializeUint32 (
            pl, ( uint32_t * ) ( &signature_len ) );
    if ( data_len <= 0 || signature_len <= 0 )
    {
        status = APPENGRPC_FillReturnStatus ( msg, ERROR );
        return status;
    }
    data = ( uint8_t * ) APIMalloc ( sizeof(uint8_t) * data_len );
    signature = ( uint8_t * ) APIMalloc ( sizeof(uint8_t) * signature_len );

    if ( data && signature )
    {
        pl = ( uint8_t* ) IPCUtil_DeSerializeData ( pl, ( uint8_t * ) data,
                                                    data_len );
        pl = ( uint8_t* ) IPCUtil_DeSerializeData ( pl, ( uint8_t * ) signature,
                                                    signature_len );

        api_status = ENGAPINFXUTIL_WebCrypto_HmacVerify ( keyHandle, algorithm,
                                                          data,
                                                          data_len,
                                                          signature,
                                                          signature_len,
                                                          &is_verified );
        msg_len += IPCUtil_SizeofUint32 ( ); /*api_status*/
        msg_len += IPCUtil_SizeofUint32 ( ); /*isVerified*/

        status = IPCUtil_AllocateMessage ( msg, msg_len, 0 );

        if ( MEMMAN_API_STATUS_OK == status )
        {
            status = IPCUtil_SerializeUint32 ( msg, api_status );
            status |= IPCUtil_SerializeUint32 ( msg, is_verified );
        }
        FREE_PTR ( data );
        FREE_PTR ( signature );
    }
    else
    {
        status = APPENGRPC_FillReturnStatus ( msg, ERROR );
    }

    return status;
}

STATUS
ENGAPINFXUTIL_WebCrypto_GetNamedKey_Stub ( uint32_t msg_id,
                                           uint8_t *pl,
                                           uint32_t pl_sz,
                                           IPCUtil_Message *msg )
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status = ERROR;
    uint32_t msg_len = 0u;

    /*API params*/
    uint8_t * name = NULL;
    uint32_t nameLen = 0;
    uint32_t keyHandle;/*out*/

    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_WebCrypto_getNamedKey_Stub") );
    pl = ( uint8_t * ) IPCUtil_DeserializeUint32 (
            pl, ( uint32_t * ) ( &nameLen ) );
    if ( nameLen > 0 )
    {
        name = ( uint8_t * ) APIMalloc ( sizeof(uint8_t) * nameLen );

        if ( name )
        {
            pl = ( uint8_t* ) IPCUtil_DeSerializeString ( pl,
                                                          ( uint8_t * ) name );

            api_status = ENGAPINFXUTIL_WebCrypto_GetNamedKey ( name,
                                                               &keyHandle );
            msg_len += IPCUtil_SizeofUint32 ( ); /*api_status*/
            msg_len += IPCUtil_SizeofUint32 ( ); /*keyHandle*/

            status = IPCUtil_AllocateMessage ( msg, msg_len, 0 );
            if ( MEMMAN_API_STATUS_OK == status )
            {
                status = IPCUtil_SerializeUint32 ( msg, api_status );
                status |= IPCUtil_SerializeUint32 ( msg, keyHandle );
            }
            else
            {
                EPGE_ERROR_DBG ( ( "Memory Allocation failed !!!" ) );
                status = APPENGRPC_FillReturnStatus ( msg, ERROR );
            }
            FREE_PTR ( name );
        }
    }
    else
    {
        status = APPENGRPC_FillReturnStatus ( msg, ERROR );
    }

    return status;
}

SYSTEM_STATUS
ENGAPINFXUTIL_WebCrypto_loadDecryptedData_Stub ( uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg )
{
    uint32_t msgin_len = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;

    UBYTE* shm_data = NULL;
    UBYTE shm_key [ APPENGRPC_SHARED_MEM_KEY_SIZE ] = { 0 };
    ULONG shm_iv_offset = 0, shm_datain_offset = shm_iv_offset
            + VGC_DRM_HARDENING_IV_SIZE,
            shm_dataout_offset = 0, shm_length = 0;

    STATUS api_status = ERROR;

    uint32_t keyHandle;
    uint8_t * ivIn = NULL;
    uint8_t * cipherData = NULL;
    uint32_t cipherDataLength = 0;
    uint32_t maxDataOutLength = 0;

    uint8_t * clearDataOut = NULL; /*out*/
    uint32_t clearDataOutLength = 0;
    uint8_t* tempDataOut = NULL;

    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_WebCrypto_loadDecryptedData_Stub") );
    pl = ( uint8_t * ) IPCUtil_DeserializeUint32 (
            pl, ( uint32_t * ) ( &keyHandle ) );
    /*dataIn*/
    pl = ( uint8_t * ) IPCUtil_DeserializeUint32 (
            pl, ( uint32_t * ) ( &cipherDataLength ) );
    if ( cipherDataLength <= 0 )
    {
        EPGE_DBG(
                ("ENGAPINFXUTIL_WebCrypto_loadDecryptedData_Stub, Failed dataInLength is NOT passed!") );
        status = APPENGRPC_FillReturnStatus ( msg, ERROR );
        return status;
    }

    ivIn = ( uint8_t * ) APIMalloc (
            sizeof(uint8_t) * VGC_DRM_HARDENING_IV_SIZE );

    cipherData = ( uint8_t * ) APIMalloc ( sizeof(uint8_t) * cipherDataLength );

    if ( ivIn && cipherData )
    {
        pl = ( uint8_t * ) IPCUtil_DeserializeUint32 (
                pl, ( uint32_t * ) ( &clearDataOutLength ) );

        shm_length = VGC_DRM_HARDENING_IV_SIZE + cipherDataLength
                + clearDataOutLength;
        shm_dataout_offset = VGC_DRM_HARDENING_IV_SIZE + cipherDataLength;
        APPENGRPC_SHARED_MEM_KEY_CREATE(
                shm_key, EPGE_RPC_FUNC_ID_WC_LOAD_DECRYPTED_DATA, 0 );
        shm_data = ( UBYTE* ) APPENGRPC_MapSharedMemory (
                ( const UBYTE * ) shm_key, ( ULONG ) ( shm_length ) );
        if ( shm_data )
        {
            memcpy_s ( ivIn, VGC_DRM_HARDENING_IV_SIZE, shm_data, VGC_DRM_HARDENING_IV_SIZE );
            memcpy_s ( cipherData, cipherDataLength, ( shm_data + shm_datain_offset),
                     cipherDataLength );
            tempDataOut = ( uint8_t* ) APIMalloc (
                    sizeof(uint8_t) * clearDataOutLength );
            clearDataOut = shm_data + shm_dataout_offset;

            api_status = ENGAPINFXUTIL_WebCrypto_loadDecryptedData (
                    keyHandle, cipherData,
                    cipherDataLength,
                    ivIn,
                    clearDataOutLength,
                    tempDataOut,
                    &clearDataOutLength );
            if ( api_status != OK || clearDataOutLength <= 0 )
            {
                EPGE_DBG(
                        ("ENGAPINFXUTIL_WebCrypto_loadDecryptedData_Stub, Failed dataOut_len is invalid or api_status = 0x%x!",api_status) );
                status = APPENGRPC_FillReturnStatus ( msg, ERROR );
                goto clean_exit;
            }
            msgin_len += IPCUtil_SizeofUint32 ( ); // api_status
            msgin_len += IPCUtil_SizeofUint32 ( ); // dataOut_len

            status = IPCUtil_AllocateMessage ( msg, msgin_len, 0 );
            if ( MEMMAN_API_STATUS_OK == status )
            {
                status = IPCUtil_SerializeUint32 ( msg, api_status );
                status |= IPCUtil_SerializeUint32 ( msg, clearDataOutLength );
                if ( clearDataOutLength )
                {
                    memcpy_s (clearDataOut, clearDataOutLength,
                             tempDataOut,
                             clearDataOutLength );
                    APPENGRPC_FlushSharedMemory ( shm_data, shm_length );
                    HEXDUMPDATA(tempDataOut, clearDataOutLength);
                }
            }
            else
            {
                status = APPENGRPC_FillReturnStatus ( msg, ERROR );
            }
            goto clean_exit;
        }
    }
    else
    {
        status = APPENGRPC_FillReturnStatus ( msg, ERROR );
    }
clean_exit:
    FREE_PTR ( ivIn );
    FREE_PTR ( cipherData );
    FREE_PTR ( tempDataOut );
    APPENGRPC_UnmapSharedMemory ( shm_key );
    return status;
}

SYSTEM_STATUS
ENGAPINFXUTIL_WebCrypto_storeEncryptedData_Stub ( uint32_t msg_id,
                                                  uint8_t *pl,
                                                  uint32_t pl_sz,
                                                  IPCUtil_Message *msg )
{
    uint32_t msgin_len = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;

    UBYTE* shm_data = NULL;
    UBYTE shm_key [ APPENGRPC_SHARED_MEM_KEY_SIZE ] = { 0 };
    ULONG shm_iv_offset = 0, shm_datain_offset = VGC_DRM_HARDENING_IV_SIZE,
            shm_dataout_offset = 0, shm_length = 0;

    STATUS api_status = ERROR;

    uint32_t keyHandle;
    uint8_t * ivIn = NULL;
    uint8_t * clearData = NULL;
    uint32_t clearDataLength = 0;
    uint32_t maxDataOutLength = 0;

    uint8_t * cipherDataOut = NULL;
    uint32_t cipherDataOutLength = 0;
    uint8_t* tempDataOut = NULL;

    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_WebCrypto_storeEncryptedData_Stub") );
    pl = ( uint8_t * ) IPCUtil_DeserializeUint32 (
            pl, ( uint32_t * ) ( &keyHandle ) );
    /*dataIn*/
    pl = ( uint8_t * ) IPCUtil_DeserializeUint32 (
            pl, ( uint32_t * ) ( &clearDataLength ) );
    if ( clearDataLength <= 0 )
    {
        EPGE_DBG(
                ("ENGAPINFXUTIL_WebCrypto_storeEncryptedData_Stub, Failed dataInLength is NOT passed!") );
        status = APPENGRPC_FillReturnStatus ( msg, ERROR );
        return status;
    }

    ivIn = ( uint8_t * ) APIMalloc (
            sizeof(uint8_t) * VGC_DRM_HARDENING_IV_SIZE );

    clearData = ( uint8_t * ) APIMalloc ( sizeof(uint8_t) * clearDataLength );

    if ( ivIn && clearData )
    {
        pl = ( uint8_t * ) IPCUtil_DeserializeUint32 (
                pl, ( uint32_t * ) ( &maxDataOutLength ) );

        shm_length = VGC_DRM_HARDENING_IV_SIZE + clearDataLength
                + maxDataOutLength;
        shm_dataout_offset = VGC_DRM_HARDENING_IV_SIZE + clearDataLength;
        APPENGRPC_SHARED_MEM_KEY_CREATE(
                shm_key, EPGE_RPC_FUNC_ID_WC_STORE_ENCRYPTED_DATA, 0 );
        shm_data = ( UBYTE* ) APPENGRPC_MapSharedMemory (
                ( const UBYTE * ) shm_key, ( ULONG ) ( shm_length ) );
        if ( shm_data )
        {
            memcpy_s ( ivIn, VGC_DRM_HARDENING_IV_SIZE, shm_data, VGC_DRM_HARDENING_IV_SIZE );
            memcpy_s ( clearData, clearDataLength, (shm_data + shm_datain_offset), clearDataLength );

            cipherDataOut = shm_data + shm_dataout_offset;
            cipherDataOutLength = maxDataOutLength;
            tempDataOut = ( uint8_t * ) APIMalloc (
                    sizeof(uint8_t) * maxDataOutLength );
            api_status = ENGAPINFXUTIL_WebCrypto_storeEncryptedData (
                    keyHandle, clearData,
                    clearDataLength,
                    ivIn,
                    maxDataOutLength,
                    tempDataOut,
                    &cipherDataOutLength );

            if ( api_status != OK || cipherDataOutLength <= 0 )
            {
                EPGE_DBG(
                        ("ENGAPINFXUTIL_WebCrypto_storeEncryptedData_Stub, Failed dataOut_len(%ld) is invalid or api_status = 0x%x!",cipherDataOutLength, api_status) );
                status = APPENGRPC_FillReturnStatus ( msg, ERROR );
                goto clean_exit;
            }
            msgin_len += IPCUtil_SizeofUint32 ( ); // api_status
            msgin_len += IPCUtil_SizeofUint32 ( ); // dataOut_len

            status = IPCUtil_AllocateMessage ( msg, msgin_len, 0 );
            if ( MEMMAN_API_STATUS_OK == status )
            {
                status = IPCUtil_SerializeUint32 ( msg, api_status );
                status |= IPCUtil_SerializeUint32 ( msg, cipherDataOutLength );
                if ( cipherDataOutLength > 0 )
                {
                    memcpy_s ( cipherDataOut,
                               maxDataOutLength,
                             tempDataOut,
                             cipherDataOutLength );
                    APPENGRPC_FlushSharedMemory ( shm_data, shm_length );
                    HEXDUMPDATA(/*shm_data + shm_dataout_offset*/tempDataOut, cipherDataOutLength);
                }
            }
            else
            {
                status = APPENGRPC_FillReturnStatus ( msg, ERROR );
            }
            goto clean_exit;
        }
    }
    else
    {
        status = APPENGRPC_FillReturnStatus ( msg, ERROR );
    }
clean_exit:
    FREE_PTR ( ivIn );
    FREE_PTR ( clearData );
    FREE_PTR ( tempDataOut );
    APPENGRPC_UnmapSharedMemory ( shm_key );

    return status;
}

