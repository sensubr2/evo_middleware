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
 *  Task/Module Name    :  netflix_vgcdrmclient
 *  File Name                      :  netflix_vgcdrmclient.c
 *  Author                             :  vshivaji
 *  Originated                     :
 *
 *  Description                     :  VGC DRM client interface for Netflix
 *
 *
 *******************************************************************************
 *
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *  $ Revision:   1.0 $Author:  vshivaji  $Date: 31-Mar-2017 $
 *
 ******************************************************************************/

//#include "stdint.h"
#include "type.h"
#include "hditype.h"
#include "device.h"

#include "apitype.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiipc.h"


/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/*
 #include "apisienq.h"
 #include "apisvm.h"
 #include "apihdtv.h"
 #include "apinvram.h"
 #include "apievent.h"
 #include "apiinit.h"


 #include "apiofs.h"
 #include "apiprov.h"
 #include "apicagen.h"
 #include "apicaprv.h"
 #include "apigui.h"
 #include "api_cmm.h"
 #include "apimodem.h"
 #include "apicontext.h"
 #include "api_ffs.h"
 #include "appbase.h"

 #include "locator.h"

 Nvram
 #include "memcfg.h"
 #include "psclite_nvram.h"
 #include "storage_api.h"
 #include "client_cfg.h"

 AppEngine
 #include "parental.h"
 #include "videoguard.h"
 */

#include "appengrpc.h"
#include "appengrpcclient.h"
#include "applistener.h"
#include "applog.h"
#include "netflix_vgcdrm.h"
#include "memman_api.h"

#define VGC_DRM_HARDENING_IV_SIZE               16

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
    #define EPGE_ENTRY_DBG(params)
    #define EPGE_ENTRY_DBG(params)
    #define HEXDUMPDATA(data, length)    {UBYTE *data_ptr = data; printf("##DUMP START##\n");while(data_ptr!=NULL && length > 0){ printf ( "%02x", *(data_ptr++)); length--; }printf("\n##DUMP END##");}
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

#define DRM_UI64HL(a,b) (((uint64_t)(a)<<32) | (b))

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

/*********************** Declaration**********************************/

/*********************** Definition**********************************/
/**
 * This function gets the length of ESN field
 * @param out esnLength
 * @return   STATUS
 */
STATUS
ENGAPINFXUTIL_GetESNLength ( _out_ ULONG* esnLength )
{
    IPCUtil_Message msg =
            { 0 };
    ULONG msg_in_len = 0, msg_out_len = 0;
    const UBYTE *args = NULL;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status = NOT_OK;

    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_GetESNLength") );
    if ( NULL == esnLength )
    {
        return NOT_OK;
    }
    //msg_out_len += IPCUtil_SizeofUint32(); /*api_status*/
    msg_out_len += IPCUtil_SizeofUint32 ( ); /*esnLength*/

    status = IPCUtil_AllocateMessage ( &msg, 0, msg_out_len );

    if ( MEMMAN_API_STATUS_OK == status )
    {
        * ( msg.msg_id ) = EPGE_RPC_FUNC_ID_NETFLIX_GET_ESN_LENGTH;

        status = APPENGRPCCLIENT_SendMsgToServer ( IPC_MSG_TYPE_SYNC, &msg );

        if ( OK == status )
        {
            args = IPCUtil_GetOutBuffer ( &msg );
            //  args = IPCUtil_DeserializeUint32(args, &api_status);
            args = IPCUtil_DeserializeUint32 ( args, esnLength );
        }
        else
        {
            EPGE_DBG(
                    ( "ENGAPINFXUTIL_GetESNLength: failed %d", status ) );
        }

    }
    IPCUtil_FreeMessage ( &msg );

    EPGE_EXIT_DBG( ("ENGAPINFXUTIL_GetESNLength") );
    return status;
}

/**
 * This function reads the ESN and fills it to the user allocated memory
 * @param esn               - memory is allocated by caller for the esnLength
 * @param esnLength  - Length of esn required to be read
 * @return  NOT_OK       -  if esn is NULL
 *                  OK                - if esn is successfully read and copied to
 *                                           user allocated memory
 */
STATUS
ENGAPINFXUTIL_GetESN ( _out_ unsigned char* esn, _in_ ULONG esnLength )
{
    IPCUtil_Message msg =
            { 0 };
    ULONG msg_in_len = 0, msg_out_len = 0;
    const UBYTE *args = NULL;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status = NOT_OK;

    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_GetESN") );
    if ( NULL == esn || esnLength == 0 )
    {
        return NOT_OK;
    }
    msg_in_len += IPCUtil_SizeofUint32 ( ); /*esnLength*/
    msg_out_len += IPCUtil_SizeofUint8 ( ) * esnLength; /*esn pointer length*/

    status = IPCUtil_AllocateMessage ( &msg, msg_in_len, msg_out_len );

    if ( MEMMAN_API_STATUS_OK == status )
    {
        status = IPCUtil_SerializeUint32 ( &msg, esnLength );
        * ( msg.msg_id ) = EPGE_RPC_FUNC_ID_NETFLIX_GET_ESN;

        status = APPENGRPCCLIENT_SendMsgToServer ( IPC_MSG_TYPE_SYNC, &msg );

        if ( OK == status )
        {
            args = IPCUtil_GetOutBuffer ( &msg );
            if ( esnLength > 0 )
            {
                args = IPCUtil_DeSerializeData ( args, esn,
                                                 ( esnLength ) );
            }
        }
        else
        {
            EPGE_DBG(
                    ( "ENGAPINFXUTIL_GetESN: failed %d", status ) );
        }

    }
    IPCUtil_FreeMessage ( &msg );

    EPGE_EXIT_DBG( ("ENGAPINFXUTIL_GetESN") );
    return status;
}

/**
 * This function gets the length of KPW field
 * @param out KPWLength
 * @return   STATUS
 */
STATUS
ENGAPINFXUTIL_GetKPWLength ( _out_ ULONG* KPWLength )
{
    IPCUtil_Message msg =
            { 0 };
    ULONG msg_in_len = 0, msg_out_len = 0;
    const UBYTE *args = NULL;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status = NOT_OK;

    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_GetKPWLength") );
    if ( NULL == KPWLength )
    {
        return NOT_OK;
    }
    //msg_out_len += IPCUtil_SizeofUint32(); /*api_status*/
    msg_out_len += IPCUtil_SizeofUint32 ( ); /*KPWLength*/

    status = IPCUtil_AllocateMessage ( &msg, 0, msg_out_len );

    if ( MEMMAN_API_STATUS_OK == status )
    {
        * ( msg.msg_id ) = EPGE_RPC_FUNC_ID_NETFLIX_GET_KPW_LENGTH;

        status = APPENGRPCCLIENT_SendMsgToServer ( IPC_MSG_TYPE_SYNC, &msg );

        if ( OK == status )
        {
            args = IPCUtil_GetOutBuffer ( &msg );
            //  args = IPCUtil_DeserializeUint32(args, &api_status);
            args = IPCUtil_DeserializeUint32 ( args, KPWLength );
        }
        else
        {
            EPGE_DBG(
                    ( "ENGAPINFXUTIL_GetKPWLength: failed %d", status ) );
        }

    }
    IPCUtil_FreeMessage ( &msg );

    EPGE_EXIT_DBG( ("ENGAPINFXUTIL_GetKPWLength") );
    return status;
}

/**
 * This function reads the KPW and fills it to the user allocated memory
 * @param KPW               - memory is allocated by caller for the KPWLength
 * @param KPWLength  - Length of KPW required to be read
 * @return  NOT_OK       -  if KPW is NULL
 *                  OK                - if KPW is successfully read and copied to
 *                                           user allocated memory
 */
STATUS
ENGAPINFXUTIL_GetKPW ( _out_ unsigned char* KPW,
                       _in_ ULONG KPWLength )
{
    IPCUtil_Message msg =
            { 0 };
    ULONG msg_in_len = 0, msg_out_len = 0;
    const UBYTE *args = NULL;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status = NOT_OK;

    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_GetKPW") );
    if ( NULL == KPW || KPWLength == 0 )
    {
        return NOT_OK;
    }
    //msg_out_len += IPCUtil_SizeofUint32(); /*api_status*/
    msg_in_len += IPCUtil_SizeofUint32 ( ); /*KPWLength*/
    msg_out_len += IPCUtil_SizeofUint8 ( ) * KPWLength; /*KPW pointer length*/

    status = IPCUtil_AllocateMessage ( &msg, msg_in_len, msg_out_len );

    if ( MEMMAN_API_STATUS_OK == status )
    {
        status = IPCUtil_SerializeUint32 ( &msg, KPWLength );
        * ( msg.msg_id ) = EPGE_RPC_FUNC_ID_NETFLIX_GET_KPW;

        status = APPENGRPCCLIENT_SendMsgToServer ( IPC_MSG_TYPE_SYNC, &msg );

        if ( OK == status )
        {
            args = IPCUtil_GetOutBuffer ( &msg );
            //  args = IPCUtil_DeserializeUint32(args, &api_status);
            if ( KPWLength > 0 )
            {
                args = IPCUtil_DeSerializeData ( args, KPW,
                                                 ( KPWLength ) );
            }
        }
        else
        {
            EPGE_DBG(
                    ( "ENGAPINFXUTIL_GetKPW: failed %d", status ) );
        }

    }
    IPCUtil_FreeMessage ( &msg );

    EPGE_EXIT_DBG( ("ENGAPINFXUTIL_GetKPW") );
    return status;
}
/**
 * This function helps in obtaining the secure stop Data for the
 * given context and session ID
 * @param in context    - appcontext of the secure stop
 * @param in sessionId  - session Id of the required securestop
 * @param in_out rawData  - user allocated memory to read Secure Stop data
 * @param out rawSize   - size of data is copied to rawData
 * @return  STATUS
 */
STATUS
ENGAPINFXUTIL_PRGetSecureStop ( _in_ void * context,
                                _in_ unsigned char* sessionId,
                                _out_ unsigned char *rawData,
                                _in_out_ int16_t *rawSize )
{
    IPCUtil_Message msg =
            { 0 };
    ULONG msg_in_len = 0, msg_out_len = 0;
    const UBYTE *args = NULL;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status = NOT_OK;
    ULONG sessionIdLength = 16; //TODO assumption

    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_DRMGetSecureStop") );

    if ( NULL != context && sessionId != NULL )
    {
        msg_in_len = IPCUtil_SizeofUint32 ( ); /* context */
        msg_in_len += IPCUtil_SizeofUint32 ( ); /* sessionId */
        msg_in_len += IPCUtil_SizeofUint32 ( ); /* length of sessionId*/

        //    msg_out_len += IPCUtil_SizeofUint32(); /*api_status*/
        msg_out_len += IPCUtil_SizeofUint32 ( ); /*rawData pointer length*/
        msg_out_len += IPCUtil_SizeofUint16 ( ); /*rawSize pointer length*/

        status = IPCUtil_AllocateMessage ( &msg, msg_in_len, msg_out_len );
        if ( MEMMAN_API_STATUS_OK == status )
        {
            IPCUtil_SerializeUint32 ( &msg, ( ULONG ) context );
            IPCUtil_SerializeUint32 ( &msg, ( ULONG ) sessionIdLength );
            IPCUtil_SerializeData ( &msg, sessionId, sessionIdLength ); //TODO assume length of session id is 16

            * ( msg.msg_id ) = EPGE_RPC_FUNC_ID_PR_GET_SECURESTOP;

            status = APPENGRPCCLIENT_SendMsgToServer ( IPC_MSG_TYPE_SYNC,
                                                       &msg );

            if ( OK == status )
            {
                args = IPCUtil_GetOutBuffer ( &msg );
                //     args = IPCUtil_DeserializeUint32(args, api_status);
                args = IPCUtil_DeserializeUint16 ( args, rawSize );

                /*                rawData = ( UBYTE * ) malloc (
                 sizeof(UBYTE) * ( *rawSize ) );*/
                args = IPCUtil_DeSerializeData ( args, rawData, *rawSize );
                EPGE_DBG( ( "client: rawSize = %ld", *rawSize ) );
            }
            else
            {
                EPGE_DBG( ( "ENGAPINFXUTIL_DRMGetSecureStop: failed" ) );
            }

        }
        IPCUtil_FreeMessage ( &msg );
    }
    EPGE_EXIT_DBG( ("ENGAPINFXUTIL_DRMGetSecureStop") );
    return status;
}

STATUS
ENGAPINFXUTIL_PREnableSecureStop ( _in_ BOOLEAN use )
{
    IPCUtil_Message msg =
            { 0 };
    ULONG msg_in_len = 0, msg_out_len = 0;
    const UBYTE *args = NULL;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status = NOT_OK;

    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_PREnableSecureStop") );

    msg_in_len += IPCUtil_SizeofUint8 ( ); /*useSecureStop length to store boolean*/
    // msg_out_len += IPCUtil_SizeofUint32(); /*api_status*/
    status = IPCUtil_AllocateMessage ( &msg, msg_in_len, msg_out_len );

    if ( MEMMAN_API_STATUS_OK == status )
    {
        * ( msg.msg_id ) = EPGE_RPC_FUNC_ID_PR_ENABLE_SECURESTOP;

        IPCUtil_SerializeUint8 ( &msg, use );
        status = APPENGRPCCLIENT_SendMsgToServer ( IPC_MSG_TYPE_SYNC, &msg );
        if ( OK != status )
        {
            EPGE_DBG( ( "ENGAPINFXUTIL_PREnableSecureStop: failed" ) );
        }
        else
        {
            args = IPCUtil_GetOutBuffer ( &msg );
            //args = IPCUtil_DeserializeUint32(args, api_status);

        }
    }
    IPCUtil_FreeMessage ( &msg );
    EPGE_EXIT_DBG( ("ENGAPINFXUTIL_PREnableSecureStop") );
    return status;
}

STATUS
ENGAPINFXUTIL_PRGetSecureStopIDs ( _in_ void * context,
                                   _out_ unsigned char** sessionIds,
                                   _out_ int16_t *count )
{
    IPCUtil_Message msg =
            { 0 };
    ULONG msg_in_len = 0, msg_out_len = 0;
    const UBYTE *args = NULL;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status = NOT_OK;
    ULONG sessionIdLength = 16; //TODO assumption
    int sessionIDIndex = 0;
    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_DRMGetSecureStopIDs") );

    if ( NULL != context )
    {
        msg_in_len = IPCUtil_SizeofUint32 ( ); /* context */
        msg_in_len += IPCUtil_SizeofUint32 ( ); /* length of sessionId*/
        //  msg_out_len += IPCUtil_SizeofUint32(); /*api_status*/

        status = IPCUtil_AllocateMessage ( &msg, msg_in_len, msg_out_len );
        if ( MEMMAN_API_STATUS_OK == status )
        {
            IPCUtil_SerializeUint32 ( &msg, ( ULONG ) context );
            IPCUtil_SerializeUint32 ( &msg, ( ULONG ) sessionIdLength );

            * ( msg.msg_id ) = EPGE_RPC_FUNC_ID_PR_GET_SECURESTOP_IDS;

            status = APPENGRPCCLIENT_SendMsgToServer ( IPC_MSG_TYPE_SYNC,
                                                       &msg );

            if ( OK == status )
            {
                args = IPCUtil_GetOutBuffer ( &msg );
                //  args = IPCUtil_DeserializeInt(args, api_status);
                args = IPCUtil_DeserializeInt ( args, count );
                for ( sessionIDIndex = 0; sessionIDIndex < *count;
                        sessionIDIndex++ )
                {
                    args = IPCUtil_DeSerializeData (
                            args, sessionIds [ sessionIDIndex ],
                            sessionIdLength );
                }
                EPGE_DBG( ( "client: count = %ld", *count ) );
            }
            else
            {
                EPGE_DBG( ( "ENGAPINFXUTIL_DRMGetSecureStopIDs: failed" ) );
            }

        }
        IPCUtil_FreeMessage ( &msg );
    }
    EPGE_EXIT_DBG( ("ENGAPINFXUTIL_DRMGetSecureStopIDs") );
    return status;
}

STATUS
ENGAPINFXUTIL_DRMGetDrmTime ( _in_ void * context,
                              _out_ uint64_t * utctime )
{
    IPCUtil_Message msg =
            { 0 };
    ULONG msg_in_len = 0, msg_out_len = 0;
    const UBYTE *args = NULL;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    ULONG ui32utctime [ 2 ];

    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_DRMGetDrmTime") );

    EPGE_DBG( ( "%s () Enter ", __FUNCTION__ ) );

    if ( utctime != NULL )
    {

        msg_out_len += IPCUtil_SizeofUint32 ( ); /*utctimelow*/
        msg_out_len += IPCUtil_SizeofUint32 ( ); /*utctimehigh*/

        status = IPCUtil_AllocateMessage ( &msg, msg_in_len, msg_out_len );

        //EPGE_DBG(("%s () Calling EPGE_RPC_FUNC_ID_PR_GET_DRM_TIME (%d) ", __FUNCTION__,EPGE_RPC_FUNC_ID_PR_GET_DRM_TIME ));

        if ( status == MEMMAN_API_STATUS_OK )
        {
            * ( msg.msg_id ) = EPGE_RPC_FUNC_ID_PR_GET_DRM_TIME;

            status = APPENGRPCCLIENT_SendMsgToServer ( IPC_MSG_TYPE_SYNC,
                                                       &msg );

            EPGE_DBG(
                    ( "%s () Calling EPGE_RPC_FUNC_ID_PR_GET_DRM_TIME Exit status = 0x%x", __FUNCTION__, status ) );

            if ( OK == status )
            {
                args = IPCUtil_GetOutBuffer ( &msg );
                args = IPCUtil_DeserializeUint32 ( args,
                                                   &ui32utctime [ 0 ] );
                args = IPCUtil_DeserializeUint32 ( args,
                                                   &ui32utctime [ 1 ] );

                EPGE_DBG(
                        ( "%s: utctime [0] = %ld", __FUNCTION__, ui32utctime [ 0 ] ) );
                EPGE_DBG(
                        ( "%s: utctime [1] = %ld", __FUNCTION__, ui32utctime [ 1 ] ) );

                *utctime = DRM_UI64HL( ui32utctime [ 1 ],
                                       ui32utctime [ 0 ] );

                EPGE_DBG( ( "%s: utctime= %lld", __FUNCTION__, *utctime ) );

            }
            else
            {
                EPGE_DBG(
                        ( "ENGAPINFXUTIL_DRMGetDrmTime: send failed status = 0x%x", status ) );
            }
        }
        else
        {
            EPGE_DBG(
                    ( "ENGAPINFXUTIL_DRMGetDrmTime: IPC allocate failed status = 0x%x", status ) );
        }
        IPCUtil_FreeMessage ( &msg );
    }
    else
    {
        EPGE_DBG(
                ( "ENGAPINFXUTIL_DRMGetDrmTime: uctime is null failed status = 0x%x", status ) );
    }

    EPGE_DBG( ( "%s () Exit ", __FUNCTION__ ) );

    EPGE_EXIT_DBG( ("ENGAPINFXUTIL_DRMGetDrmTime") );
    return status;
}

STATUS
ENGAPINFXUTIL_DRMGetLdlSessionsLimit ( _in_ void * context,
                                       _out_ ULONG* ldlLimit )
{
    IPCUtil_Message msg =
            { 0 };
    ULONG msg_in_len = 0, msg_out_len = 0;
    const UBYTE *args = NULL;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;

    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_DRMgGtLdlSessionsLimit") );

    EPGE_DBG( ( "%s () Enter ", __FUNCTION__ ) );

    if ( ldlLimit != NULL )
    {
        msg_out_len += IPCUtil_SizeofUint32 ( ); /*ldlLimit*/

        EPGE_DBG( ( "%s: msg_out_len = %d", __FUNCTION__, msg_out_len ) );

        status = IPCUtil_AllocateMessage ( &msg, 0, msg_out_len );

        if ( MEMMAN_API_STATUS_OK == status )
        {
            * ( msg.msg_id ) = EPGE_RPC_FUNC_ID_PR_GET_LDL_SESSION_LIMIT;

            status = APPENGRPCCLIENT_SendMsgToServer ( IPC_MSG_TYPE_SYNC,
                                                       &msg );

            EPGE_DBG(
                    ( "%s () Calling EPGE_RPC_FUNC_ID_PR_GET_LDL_SESSION_LIMIT Exit status = 0x%x", __FUNCTION__, status ) );

            if ( OK == status )
            {
                args = IPCUtil_GetOutBuffer ( &msg );
                args = IPCUtil_DeserializeUint32 ( args, ldlLimit );

                EPGE_DBG( ( "%s: ldlLimit= %ld", __FUNCTION__, *ldlLimit ) );

            }
            else
            {
                EPGE_DBG(
                        ( "ENGAPINFXUTIL_DRMGetDrmTime: failed status = 0x%x", status ) );
            }

        }
        else
        {
            EPGE_DBG(
                    ( "ENGAPINFXUTIL_DRMgGtLdlSessionsLimit: failed status = 0x%x", status ) );
        }
        IPCUtil_FreeMessage ( &msg );

        EPGE_DBG( ( "%s () Exit ", __FUNCTION__ ) );
    }
    else
    {
        EPGE_DBG(
                ( "ENGAPINFXUTIL_DRMgGtLdlSessionsLimit: failed status = 0x%x", status ) );
    }

    EPGE_EXIT_DBG( ("ENGAPINFXUTIL_DRMgGtLdlSessionsLimit") );
    return status;
}

STATUS
ENGAPINFXUTIL_PRSupportSecureStop (_out_ BOOLEAN *supported )
{
    IPCUtil_Message msg =
            { 0 };
    ULONG msg_in_len = 0, msg_out_len = 0;
    const UBYTE *args = NULL;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    ULONG sessionIdLength = 16; //TODO assumption
    int sessionIDIndex = 0;
    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_PRSupportSecureStop") );

    msg_out_len = IPCUtil_SizeofUint8 ( ); /* supported status output */

    status = IPCUtil_AllocateMessage ( &msg, msg_in_len, msg_out_len );

    if ( MEMMAN_API_STATUS_OK == status )
    {
        * ( msg.msg_id ) = EPGE_RPC_FUNC_ID_PR_SUPPORT_SECURESTOP;

        status = APPENGRPCCLIENT_SendMsgToServer ( IPC_MSG_TYPE_SYNC, &msg );

        if ( OK == status )
        {
            args = IPCUtil_GetOutBuffer ( &msg );
            args = IPCUtil_DeserializeUint8 ( args, supported );

            EPGE_DBG( ( "client: supported = %ld", *supported ) );
        }
        else
        {
            EPGE_DBG( ( "ENGAPINFXUTIL_PRSupportSecureStop: failed" ) );
        }

    }
    IPCUtil_FreeMessage ( &msg );

    EPGE_EXIT_DBG( ("ENGAPINFXUTIL_PRSupportSecureStop") );
    return status;
}

STATUS
ENGAPINFXUTIL_PRCommitSecureStop ( _in_ void *context, _in_ unsigned char* sessionId )
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    IPCUtil_Message msg =
            { 0 };
    ULONG msg_in_len = 0, msg_out_len = 0;
    const UBYTE *args = NULL;
    ULONG sessionIdLength = 16; //TODO assumption
    int sessionIDIndex = 0;
    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_PRCommitSecureStop") );

    msg_in_len += IPCUtil_SizeofUint32 ( ); //context
    msg_in_len += IPCUtil_SizeofUint32 ( ); // sessionIdLength
    msg_in_len += ( IPCUtil_SizeofUint8 ( ) * sessionIdLength ); //sessionId string pointer
    //msg_out_len += IPCUtil_SizeofUint16(); /* status output */

    status = IPCUtil_AllocateMessage ( &msg, msg_in_len, msg_out_len );

    if ( MEMMAN_API_STATUS_OK == status )
    {
        IPCUtil_SerializeUint32 ( &msg, ( ULONG ) context );
        IPCUtil_SerializeData ( &msg, ( ULONG ) sessionId, sessionIdLength );

        * ( msg.msg_id ) = EPGE_RPC_FUNC_ID_PR_COMMIT_SECURESTOP;

        status = APPENGRPCCLIENT_SendMsgToServer ( IPC_MSG_TYPE_SYNC, &msg );

        if ( OK == status )
        {
            args = IPCUtil_GetOutBuffer ( &msg );
            //args = IPCUtil_DeserializeUint32(args, &status);

            EPGE_DBG( ( "client: status = %ld", status ) );
        }
        else
        {
            EPGE_DBG( ( "ENGAPINFXUTIL_PRCommitSecureStop: failed" ) );
        }

    }
    IPCUtil_FreeMessage ( &msg );

    EPGE_EXIT_DBG( ("ENGAPINFXUTIL_PRCommitSecureStop") );

    return status;
}

STATUS
ENGAPINFXUTIL_PRResetSecureStop ( _in_ void *context, _out_ ULONG* count )
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    IPCUtil_Message msg =
            { 0 };
    ULONG msg_in_len = 0, msg_out_len = 0;
    const UBYTE *args = NULL;
    ULONG sessionIdLength = 16; //TODO assumption
    int sessionIDIndex = 0;
    EPGE_ENTRY_DBG( ("ENGAPINFXUTIL_PRResetSecureStop") );

    msg_in_len += IPCUtil_SizeofUint32 ( ); /*context*/
    msg_out_len += IPCUtil_SizeofUint32 ( ); /*count*/
    //msg_out_len += IPCUtil_SizeofUint16(); /* status output */

    status = IPCUtil_AllocateMessage ( &msg, msg_in_len, msg_out_len );

    if ( MEMMAN_API_STATUS_OK == status )
    {
        IPCUtil_SerializeUint32 ( &msg, ( ULONG ) context );
        //IPCUtil_SerializeData(&msg, (ULONG)sessionId, sessionIdLength);

        * ( msg.msg_id ) = EPGE_RPC_FUNC_ID_PR_RESET_SECURESTOP;

        status = APPENGRPCCLIENT_SendMsgToServer ( IPC_MSG_TYPE_SYNC, &msg );

        if ( OK == status )
        {
            args = IPCUtil_GetOutBuffer ( &msg );
            args = IPCUtil_DeserializeUint32 ( args, count );

            EPGE_DBG(
                    ( "client: count  = %d, status = %ld", *count, status ) );
        }
        else
        {
            EPGE_DBG( ( "ENGAPINFXUTIL_PRResetSecureStop: failed" ) );
        }

    }
    IPCUtil_FreeMessage ( &msg );

    EPGE_EXIT_DBG( ("ENGAPINFXUTIL_PRResetSecureStop") );

    return status;
}

STATUS
ENGAPINFXUTIL_WebCrypto_Init (/*const DataBuffer &prngSeed*/)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    IPCUtil_Message msg =
            { 0 };
    ULONG msg_in_len = 0, msg_out_len = 0;
    const UBYTE *args = NULL;

    status = IPCUtil_AllocateMessage ( &msg, msg_in_len, msg_out_len );

    if ( MEMMAN_API_STATUS_OK == status )
    {
        * ( msg.msg_id ) = EPGE_RPC_FUNC_ID_WC_INIT;

        status = APPENGRPCCLIENT_SendMsgToServer ( IPC_MSG_TYPE_SYNC, &msg );
        if ( OK != status )
        {
            EPGE_DBG( ( "ENGAPINFXUTIL_WebCrypto_Init: failed" ) );
        }
    }
    IPCUtil_FreeMessage ( &msg );
    return status;
}

STATUS
ENGAPINFXUTIL_WebCrypto_AesCbc ( _in_  ULONG keyHandle,
                                 _in_ const UBYTE * ivIn,
                                 _in_ const UBYTE * dataIn,
                                 _in_ const ULONG dataInLength,
                                 _in_ ULONG cipherOp,
                                 _out_ UBYTE * dataOut,
                                 _in_out_ ULONG* dataOut_len )
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    IPCUtil_Message msg =
            { 0 };
    ULONG msg_in_len = 0, msg_out_len = 0;
    const UBYTE *args = NULL;

    STATUS api_status = OK; /*out*/

    msg_in_len += IPCUtil_SizeofUint32 ( ); /*keyHandle*/
    msg_in_len += IPCUtil_SizeofUint32 ( ); /*dataInLength*/
    msg_in_len += IPCUtil_SizeofUint32 ( ); /*cipherOp*/
    msg_in_len += IPCUtil_SizeofUint8 ( ) * VGC_DRM_HARDENING_IV_SIZE; /*ivIn*/
    msg_in_len += IPCUtil_SizeofUint8 ( ) * dataInLength;  /*dataIn*/

    msg_out_len += IPCUtil_SizeofUint32 ( ); /*dataOut_len*/
    msg_out_len += IPCUtil_SizeofUint8 ( ) * dataInLength; /*dataOut TODO assuming dataOutLen is equal to dataInLen*/

    status = IPCUtil_AllocateMessage ( &msg, msg_in_len, msg_out_len );

    if ( MEMMAN_API_STATUS_OK == status )
    {
        IPCUtil_SerializeUint32 ( &msg, ( ULONG ) keyHandle );
        IPCUtil_SerializeUint32 ( &msg, ( ULONG ) dataInLength );
        IPCUtil_SerializeUint32 ( &msg, ( ULONG ) cipherOp );
        IPCUtil_SerializeData ( &msg, ivIn, VGC_DRM_HARDENING_IV_SIZE );
        IPCUtil_SerializeData ( &msg, dataIn, dataInLength );

        * ( msg.msg_id ) = EPGE_RPC_FUNC_ID_WC_AESCBC;

        status = APPENGRPCCLIENT_SendMsgToServer ( IPC_MSG_TYPE_SYNC, &msg );

        if ( OK == status )
        {
            args = IPCUtil_GetOutBuffer ( &msg );
            args = IPCUtil_DeserializeUint32 ( args, dataOut_len );
            if ( *dataOut_len > 0 )
                args = IPCUtil_DeSerializeData ( args, dataOut, *dataOut_len );
            else
                EPGE_DBG( ( "%s: dataOut_len invalid", __FUNCTION__ ) );
        }
        else
        {
            EPGE_DBG( ( "ENGAPINFXUTIL_WebCrypto_aesCbc: failed" ) );
        }
    }
    IPCUtil_FreeMessage ( &msg );
    return status;
}

STATUS
ENGAPINFXUTIL_WebCrypto_Hmac ( _in_ ULONG keyHandle,
                               _in_ const ULONG algorithm,
                               _in_ const UBYTE * data,
                               _in_ const ULONG dataLen,
                               _out_ UBYTE * hmac,
                               _in_ ULONG hmacLen )
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    IPCUtil_Message msg =
            { 0 };
    ULONG msg_in_len = 0, msg_out_len = 0;
    const UBYTE *args = NULL;

    UBYTE* shm_data = NULL;
    UBYTE shm_key [ APPENGRPC_SHARED_MEM_KEY_SIZE ] = { 0 };
    ULONG shm_datain_offset = 0;
    ULONG shm_dataout_offset = shm_datain_offset + dataLen;
    ULONG shm_length = shm_dataout_offset + hmacLen;

    msg_in_len += IPCUtil_SizeofUint32 ( ); /*keyHandle*/
    msg_in_len += IPCUtil_SizeofUint32 ( ); /*algorithm*/
    msg_in_len += IPCUtil_SizeofUint32 ( ); /*dataLen*/
    msg_in_len += IPCUtil_SizeofUint32 ( ); /*hmacLen*/

    status = IPCUtil_AllocateMessage ( &msg, msg_in_len, msg_out_len );

    if ( MEMMAN_API_STATUS_OK == status )
    {
        IPCUtil_SerializeUint32 ( &msg, ( ULONG ) keyHandle );
        IPCUtil_SerializeUint32 ( &msg, ( ULONG ) algorithm );
        IPCUtil_SerializeUint32 ( &msg, ( ULONG ) dataLen );
        IPCUtil_SerializeUint32 ( &msg, ( ULONG ) hmacLen );

        /* Data is shared via shared memory */
        APPENGRPC_SHARED_MEM_KEY_CREATE(
                                         shm_key,
                                         EPGE_RPC_FUNC_ID_WC_HMAC, 0 );
        shm_data = ( UBYTE* ) APPENGRPC_AllocSharedMemory (
                ( const UBYTE * ) shm_key, ( ULONG ) ( shm_length ) );
        if ( shm_data == NULL )
        {
            status = ERROR;
            EPGE_DBG( ( "Shared memory allocation failed") );
            goto free_and_go;
        }
        EPGE_DBG( ( "Shared memory allocation success") );
        if ( data != NULL && shm_data != NULL )
            memcpy_s ( shm_data, shm_length, data, dataLen );

        /*msync data to shm*/
        EPGE_DBG( ( "Shared memory flushing..") );
        APPENGRPC_FlushSharedMemory ( shm_data, shm_length );

        * ( msg.msg_id ) = EPGE_RPC_FUNC_ID_WC_HMAC;

        status = APPENGRPCCLIENT_SendMsgToServer ( IPC_MSG_TYPE_SYNC, &msg );

        if ( OK == status )
        {
            args = IPCUtil_GetOutBuffer ( &msg );

            if ( hmacLen > 0 )
            {
                EPGE_DBG( ( "ENGAPINFXUTIL_WebCrypto_Hmac: reading output from shm\n" ) );
                memcpy_s ( hmac, hmacLen, (shm_data + shm_dataout_offset), hmacLen );
            }
            else
                EPGE_DBG( ( "%s: hmacLen invalid", __FUNCTION__ ) );
        }
        else
        {
            EPGE_DBG( ( "ENGAPINFXUTIL_WebCrypto_Hmac: failed" ) );
        }
    }

free_and_go :
    APPENGRPC_FreeSharedMemory ( ( const UBYTE * ) shm_key );
    IPCUtil_FreeMessage ( &msg );
    return status;
}

STATUS
ENGAPINFXUTIL_WebCrypto_HmacVerify ( _in_ ULONG keyHandle,
                                     _in_ const ULONG algorithm,
                                     _in_ const UBYTE * data,
                                     _in_ ULONG data_len,
                                     _in_ const UBYTE * signature,
                                     _in_ ULONG signature_len,
                                     _out_ BOOLEAN *is_verified )
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    IPCUtil_Message msg =
            { 0 };
    ULONG msg_in_len = 0, msg_out_len = 0;
    const UBYTE *args = NULL;

    msg_in_len += IPCUtil_SizeofUint32 ( ); /*keyHandle*/
    msg_in_len += IPCUtil_SizeofUint32 ( ); /*algorithm*/
    msg_in_len += IPCUtil_SizeofUint32 ( ); /*data_len*/
    msg_in_len += ( IPCUtil_SizeofUint8 ( ) * data_len ); /*data*/
    msg_in_len += IPCUtil_SizeofUint32 ( ); /*signature_len*/
    msg_in_len += ( IPCUtil_SizeofUint8 ( ) * signature_len ); /*signature*/

    msg_out_len += IPCUtil_SizeofUint32 ( ); /*isVerified*/
    status = IPCUtil_AllocateMessage ( &msg, msg_in_len, msg_out_len );

    if ( MEMMAN_API_STATUS_OK == status )
    {
        IPCUtil_SerializeUint32 ( &msg, ( ULONG ) keyHandle );
        IPCUtil_SerializeUint32 ( &msg, ( ULONG ) algorithm );
        IPCUtil_SerializeUint32 ( &msg, ( ULONG ) data_len );
        IPCUtil_SerializeUint32 ( &msg, ( ULONG ) signature_len );
        IPCUtil_SerializeData ( &msg, data, data_len );
        IPCUtil_SerializeData ( &msg, signature, signature_len );

        * ( msg.msg_id ) = EPGE_RPC_FUNC_ID_WC_HMAC_VERIFY;

        status = APPENGRPCCLIENT_SendMsgToServer ( IPC_MSG_TYPE_SYNC, &msg );

        if ( OK == status )
        {
            args = IPCUtil_GetOutBuffer ( &msg );
            args = IPCUtil_DeserializeUint32 ( args, is_verified );
        }
        else
        {
            EPGE_DBG( ( "ENGAPINFXUTIL_WebCrypto_hmacVerify: failed" ) );
        }

    }
    IPCUtil_FreeMessage ( &msg );
    return status;
}

STATUS
ENGAPINFXUTIL_WebCrypto_GetNamedKey ( _in_ const UBYTE *name,
                                      _out_ ULONG *keyHandle )
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    IPCUtil_Message msg =
            { 0 };
    ULONG msg_in_len = 0, msg_out_len = 0;
    const UBYTE *args = NULL;
    ULONG nameLen = ( strlen ( name ) ) + 1; /* including null terminator*/
    msg_in_len += IPCUtil_SizeofUint32 ( ); /*nameLen*/
    msg_in_len += ( IPCUtil_SizeofUint8 ( ) * nameLen ); /*name*/
    msg_out_len += IPCUtil_SizeofUint32 ( ); /*keyHandle*/

    status = IPCUtil_AllocateMessage ( &msg, msg_in_len, msg_out_len );

    if ( MEMMAN_API_STATUS_OK == status )
    {
        IPCUtil_SerializeUint32 ( &msg, ( ULONG ) nameLen );
        IPCUtil_SerializeString ( &msg, name );

        * ( msg.msg_id ) = EPGE_RPC_FUNC_ID_WC_GET_NAMED_KEY;

        status = APPENGRPCCLIENT_SendMsgToServer ( IPC_MSG_TYPE_SYNC, &msg );

        if ( OK == status )
        {
            args = IPCUtil_GetOutBuffer ( &msg );
            args = IPCUtil_DeserializeUint32 ( args, keyHandle );
        }
        else
        {
            EPGE_DBG( ( "ENGAPINFXUTIL_WebCrypto_getNamedKey: failed" ) );
        }

    }
    IPCUtil_FreeMessage ( &msg );
    return status;
}

STATUS
ENGAPINFXUTIL_WebCrypto_loadDecryptedData ( _in_ ULONG keyHandle,
                                            _in_ const UBYTE * cipherData,
                                            _in_ const ULONG cipherDataLength,
                                            _in_ const UBYTE * ivIn,
                                            _in_ ULONG maxDataOutLength,
                                            _out_ UBYTE * clearDataOut,
                                            _in_out_ ULONG* clearDataOutLength )
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    IPCUtil_Message msg =
            { 0 };
    ULONG msg_in_len = 0, msg_out_len = 0;
    const UBYTE *args = NULL;

    UBYTE* shm_data = NULL;
    UBYTE shm_key [ APPENGRPC_SHARED_MEM_KEY_SIZE ] = { 0 };
    ULONG shm_IV_offset = 0;
    ULONG shm_datain_offset = shm_IV_offset + VGC_DRM_HARDENING_IV_SIZE;
    ULONG shm_dataout_offset = shm_datain_offset + cipherDataLength;
    ULONG shm_length = shm_dataout_offset + (*clearDataOutLength);

    STATUS api_status = OK; /*out*/

    msg_in_len += IPCUtil_SizeofUint32 ( ); /*keyHandle*/
    msg_in_len += IPCUtil_SizeofUint32 ( ); /*dataInLength*/
    msg_in_len += IPCUtil_SizeofUint32 ( ); /*(*clearDataOutLength)*/


    msg_out_len += IPCUtil_SizeofUint32 ( ); /*dataOut_len*/

    status = IPCUtil_AllocateMessage ( &msg, msg_in_len, msg_out_len );

    if ( MEMMAN_API_STATUS_OK == status )
    {

        EPGE_DBG(
                ( "ENGAPINFXUTIL_WebCrypto_loadDecryptedData: IPCmsg allocated") );
        IPCUtil_SerializeUint32 ( &msg, ( ULONG ) keyHandle );
        IPCUtil_SerializeUint32 ( &msg, ( ULONG ) cipherDataLength );
        IPCUtil_SerializeUint32 ( &msg, ( ULONG ) (*clearDataOutLength) );


        /* Data is shared via shared memory */
        APPENGRPC_SHARED_MEM_KEY_CREATE(
                shm_key, EPGE_RPC_FUNC_ID_WC_LOAD_DECRYPTED_DATA, 0 );
        shm_data = ( UBYTE* ) APPENGRPC_AllocSharedMemory (
                ( const UBYTE * ) shm_key, ( ULONG ) ( shm_length ) );
        if ( shm_data == NULL )
        {
            status = ERROR;
            EPGE_DBG( ( "Shared memory allocation failed") );
            goto free_and_go;
        }
        EPGE_DBG( ( "Shared memory allocation success") );
        if ( ivIn )
            memcpy_s ( shm_data, shm_length, ivIn, VGC_DRM_HARDENING_IV_SIZE );
        if ( cipherData )
            memcpy_s ( (shm_data + shm_datain_offset), (shm_length - shm_datain_offset), cipherData,
                     cipherDataLength );
        /*msync data to shm*/
        EPGE_DBG( ( "Shared memory flushing..") );
        APPENGRPC_FlushSharedMemory ( shm_data, shm_length );

        * ( msg.msg_id ) = EPGE_RPC_FUNC_ID_WC_LOAD_DECRYPTED_DATA;

        status = APPENGRPCCLIENT_SendMsgToServer ( IPC_MSG_TYPE_SYNC, &msg );

        if ( OK == status )
        {
            args = IPCUtil_GetOutBuffer ( &msg );
            args = IPCUtil_DeserializeUint32 ( args, clearDataOutLength );
            if ( *clearDataOutLength > 0 )
            {
                memcpy_s ( clearDataOut, (*clearDataOutLength), (shm_data + shm_dataout_offset),
                        (*clearDataOutLength) );
                HEXDUMPDATA(clearDataOut, *clearDataOutLength);

            }
            else
            {
                EPGE_DBG( ( "%s: dataOut_len invalid", __FUNCTION__ ) );
            }
        }
        else
        {
            EPGE_DBG( ( "ENGAPINFXUTIL_WebCrypto_loadDecryptedData: failed" ) );
        }
    }
    else
    {
        EPGE_DBG(
                ( "ENGAPINFXUTIL_WebCrypto_loadDecryptedData: alloc of %d Bytes failed", (msg_in_len+msg_out_len) ) );
    }
    EPGE_DBG( ( "ENGAPINFXUTIL_WebCrypto_loadDecryptedData exit") );

free_and_go :
    if ( shm_key )
        APPENGRPC_FreeSharedMemory ( ( const UBYTE * ) shm_key );
    IPCUtil_FreeMessage ( &msg );
    return status;
}

STATUS
ENGAPINFXUTIL_WebCrypto_storeEncryptedData ( _in_ ULONG keyHandle,
                                             _in_ const UBYTE * clearData,
                                             _in_ const ULONG clearDataLength,
                                             _in_ const UBYTE * ivIn,
                                             _in_ ULONG maxDataOutLength,
                                             _out_ UBYTE * cipherDataOut,
                                             _in_out_ ULONG* cipherDataOutLength )
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    IPCUtil_Message msg =
            { 0 };
    ULONG msg_in_len = 0, msg_out_len = 0;
    const UBYTE *args = NULL;
    UBYTE* shm_data = NULL;
    UBYTE shm_key [ APPENGRPC_SHARED_MEM_KEY_SIZE ] = { 0 };
    ULONG shm_IV_offset = 0;
    ULONG shm_datain_offset = VGC_DRM_HARDENING_IV_SIZE;
    ULONG shm_dataout_offset = VGC_DRM_HARDENING_IV_SIZE + clearDataLength;
    ULONG shm_length = VGC_DRM_HARDENING_IV_SIZE + clearDataLength
            + maxDataOutLength;
    STATUS api_status = OK; /*out*/
    EPGE_DBG( ( "ENGAPINFXUTIL_WebCrypto_storeEncryptedData entry") );
    msg_in_len += IPCUtil_SizeofUint32 ( ); /*keyHandle*/
    msg_in_len += IPCUtil_SizeofUint32 ( ); /*dataInLength*/
    msg_in_len += IPCUtil_SizeofUint32 ( ); /*maxDataOutLength*/

    msg_out_len += IPCUtil_SizeofUint32 ( ); /*dataOut_len*/

    status = IPCUtil_AllocateMessage ( &msg, msg_in_len, msg_out_len );

    if ( MEMMAN_API_STATUS_OK == status )
    {
        EPGE_DBG(
                ( "ENGAPINFXUTIL_WebCrypto_storeEncryptedData: IPCmsg allocated") );
        IPCUtil_SerializeUint32 ( &msg, ( ULONG ) keyHandle );
        IPCUtil_SerializeUint32 ( &msg, ( ULONG ) clearDataLength );
        IPCUtil_SerializeUint32 ( &msg, ( ULONG ) maxDataOutLength );


        /* Data is shared via shared memory */
        APPENGRPC_SHARED_MEM_KEY_CREATE(
                shm_key, EPGE_RPC_FUNC_ID_WC_STORE_ENCRYPTED_DATA, 0 );
        shm_data = ( UBYTE* ) APPENGRPC_AllocSharedMemory (
                ( const UBYTE * ) shm_key, ( ULONG ) ( shm_length ) );
        if ( shm_data == NULL )
        {
            status = ERROR;
            EPGE_DBG( ( "Shared memory allocation failed") );
            goto free_and_go;
        }
        EPGE_DBG( ( "Shared memory allocation success") );
        if ( ivIn )
            memcpy_s ( shm_data, shm_length, ivIn, VGC_DRM_HARDENING_IV_SIZE );
        if ( clearData )
            memcpy_s (( shm_data + shm_datain_offset), (shm_length - shm_datain_offset ),clearData, clearDataLength );
        /*msync data to shm*/
        EPGE_DBG( ( "Shared memory flushing..") );
        APPENGRPC_FlushSharedMemory ( shm_data, shm_length );

        * ( msg.msg_id ) = EPGE_RPC_FUNC_ID_WC_STORE_ENCRYPTED_DATA;

        status = APPENGRPCCLIENT_SendMsgToServer ( IPC_MSG_TYPE_SYNC, &msg );

        if ( OK == status )
        {
            EPGE_DBG(
                    ( "EPGE_RPC_FUNC_ID_WC_STORE_ENCRYPTED_DATA return success") );
            args = IPCUtil_GetOutBuffer ( &msg );
            args = IPCUtil_DeserializeUint32 ( args, cipherDataOutLength );
            if ( *cipherDataOutLength > 0 )
            {
                EPGE_DBG( ( "reading dataout..") );
                memcpy_s ( cipherDataOut, maxDataOutLength, ( shm_data + shm_dataout_offset ),
                         *cipherDataOutLength );
                HEXDUMPDATA(cipherDataOut, *cipherDataOutLength);
            }
            else
            {
                EPGE_DBG( ( "%s: dataOut_len invalid", __FUNCTION__ ) );
            }
        }
        else
        {
            EPGE_DBG(
                    ( "ENGAPINFXUTIL_WebCrypto_storeEncryptedData: failed" ) );
        }
    }
    else
    {
        EPGE_DBG(
                ( "ENGAPINFXUTIL_WebCrypto_storeEncryptedData: alloc of %d Bytes failed", (msg_in_len+msg_out_len) ) );
    }
    EPGE_DBG( ( "ENGAPINFXUTIL_WebCrypto_storeEncryptedData exit") );

free_and_go :
    APPENGRPC_FreeSharedMemory ( ( const UBYTE * ) shm_key );
    IPCUtil_FreeMessage ( &msg );
    return status;
}
