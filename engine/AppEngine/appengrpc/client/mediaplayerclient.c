/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  AppEngine
*  Task/Module Name    :  Media player
*  File Name           :
*  Author              :  Rajendrak
*  Originated          :
*
*  Description         :  Interface between the Client(EPG/ITV/BROWSER/NF)
*                         and server for Media support.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:   May 06 2013 16:26:10  $
*
******************************************************************************/

#include "type.h"
#include "hditype.h"
#include "device.h"
#include <nds/xstd.h>
#include "xtv1_037.h"

#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apitype.h"
#include "apierror.h"
#include "apiplay.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apiprov.h"
#include "apisvm.h"
#include "apigui.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apicontext.h"
#include "apiipc.h"
#include "locator.h"

/* CMCF */
#include "memman_api.h"

/* AppEngine */
#include "appbase.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "mediaplayer.h"

#include "appengrpc.h"
#include "appengrpcclient.h"
#include "applistener.h"

#ifdef SAFEC_LIB_SUPPORT
/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif /* SAFEC_LIB_SUPPORT */

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
#else
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
#endif

/**************************** Static Declarations **************************/

static STATUS GetVodPlayParamLength(_in_ uint32_t *in_msg, _in_ MEDIAPLAYER_START_PARAM *start_param);

static SYSTEM_STATUS SerializeVodPlayParam(_in_ UBYTE *shm, _in_ MEDIAPLAYER_START_PARAM *start_param);

/******************************** Declarations ****************************/

void MEDIAPLAYERCLIENT_CallbackHandlerStub(void *payload, void *clbk_fp);

/******************************** Definitions *****************************/

STATUS ENGAPIMEDIAPLAYERRegisterClient(_in_ char *client_name,
                                       _in_ MEDIAPLAYER_CALLBACK_FUNC callback_fn,
                                       _out_ MEDIAPLAYER_CLIENT_HANDLE *client_handle)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t status     = ERROR;
    const uint8_t *args = NULL;
    uint32_t in_msg     = 0;
    IPC_Client_Version ipc_client_version  = 0xFFFF;

    if ((NULL != client_name) && (NULL != client_handle))
    {
        in_msg += IPCUtil_SizeofUint32();
        in_msg += IPCUtil_SizeofUint8();
        in_msg += MAX_CLIENT_NAME_LENGTH;
        in_msg += IPCUtil_SizeofUint32();

        IPCUtil_AllocateMessage(&msg, in_msg, sizeof(MEDIAPLAYER_CLIENT_HANDLE));
        stat = IPCUtil_SerializeUint32(&msg, EPGE_EVENT_ID_MP_REGISTER_CLIENT_NOTIFY);
        stat |= IPCUtil_SerializeUint8(&msg, TRUE);
        stat |= IPCUtil_SerializeData(&msg, (uint8_t *)client_name, MAX_CLIENT_NAME_LENGTH);

        ipc_client_version = APPENGRPCCLIENT_GetIPCClientVersion();
        stat |= IPCUtil_SerializeUint32(&msg, ipc_client_version);

        if (SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_REG_CLBK;
            status = APPLISTENER_RegisterCallbackWithInfo(EPGE_EVENT_ID_MP_REGISTER_CLIENT_NOTIFY, (void *)callback_fn, &msg);

            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeserializeUint32(args, (uint32_t *)client_handle);
            }
        }
        IPCUtil_FreeMessage(&msg);
    }
    return status;
}

STATUS ENGAPIMEDIAPLAYERDeRegisterClient(_in_ MEDIAPLAYER_CLIENT_HANDLE client_handle)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t status     = ERROR;
    uint32_t in_msg     = 0;
    IPC_Client_Version ipc_client_version  = 0xFFFF;

    if (INVALID_PLAYER_CLIENT_HANDLE != client_handle)
    {
        in_msg += IPCUtil_SizeofUint32();
        in_msg += IPCUtil_SizeofUint8();
        in_msg += sizeof(MEDIAPLAYER_CLIENT_HANDLE);
        in_msg += IPCUtil_SizeofUint32();

        IPCUtil_AllocateMessage(&msg, in_msg, 0);
        stat = IPCUtil_SerializeUint32(&msg, EPGE_EVENT_ID_MP_REGISTER_CLIENT_NOTIFY);
        stat |= IPCUtil_SerializeUint8(&msg, FALSE);
        stat |= IPCUtil_SerializeUint32(&msg, client_handle);
        ipc_client_version = APPENGRPCCLIENT_GetIPCClientVersion();
        stat |= IPCUtil_SerializeUint32(&msg, ipc_client_version);

        if (SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_REG_CLBK;
            status = APPLISTENER_RegisterCallbackWithInfo(EPGE_EVENT_ID_MP_REGISTER_CLIENT_NOTIFY, (void *)NULL, &msg);
        }
        IPCUtil_FreeMessage(&msg);
    }
    return status;
}


STATUS ENGAPIMEDIAPLAYERGetContextInfoList(_out_ MEDIAPLAYER_CONTEXT_INFO *context_info_list,
                                           _out_ USHORT *no_contexts)
{
    IPCUtil_Message msg = {0};
    uint32_t status     = ERROR;
    const uint8_t *args = NULL;
    uint32_t out_msg    = 0;

    if ((NULL != context_info_list) && (NULL != no_contexts))
    {
        out_msg += sizeof(MEDIAPLAYER_CONTEXT_INFO) * EPGE_MAX_NUMBER_OF_CONTEXTS;
        out_msg += IPCUtil_SizeofUint16();

        IPCUtil_AllocateMessage(&msg, 0, out_msg);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_MP_GET_CONTEXT_INFO_LIST;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeSerializeData(args, (uint8_t *)context_info_list, sizeof(MEDIAPLAYER_CONTEXT_INFO) * EPGE_MAX_NUMBER_OF_CONTEXTS);
            args = IPCUtil_DeserializeUint16(args, no_contexts);
        }
        IPCUtil_FreeMessage(&msg);
    }
    return status;
}


STATUS ENGAPIMEDIAPLAYER_GetProvisioningData(
                        _in_ const uint8_t *provisioning_request_data,
                        _in_ uint32_t provisioning_request_length,
                        _out_  uint8_t *provisioning_response_data,
                        _in_out_ uint32_t    *provisioning_response_data_length)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    IPCUtil_Message msg = { 0 };
    ULONG msg_in_len = 0, msg_out_len = 0;
    const UBYTE *args = NULL;

    UBYTE* shm_data = NULL;
    UBYTE shm_key [ APPENGRPC_SHARED_MEM_KEY_SIZE ] = { 0 };
    ULONG shm_datain_offset = 0;
    ULONG shm_dataout_offset = shm_datain_offset + provisioning_request_length;
    ULONG shm_length = shm_dataout_offset + (*provisioning_response_data_length);

    EPGE_DBG(("CLI provisioning_request_length = %d & provisioning_response_data_length = %d",
                    provisioning_request_length, *provisioning_response_data_length));

    if ((NULL != provisioning_request_data)  &&  (NULL != provisioning_response_data)
        && (0 != provisioning_request_length) && (0 != *provisioning_response_data_length))
    {
        msg_in_len += IPCUtil_SizeofUint32 ( ); /*provision request length*/
        msg_in_len += IPCUtil_SizeofUint32 ( ); /*provision response length*/

        msg_out_len+= IPCUtil_SizeofUint32 ( ); /* actual provision response length*/

        status = IPCUtil_AllocateMessage ( &msg, msg_in_len, msg_out_len );
        if ( MEMMAN_API_STATUS_OK == status )
        {
            IPCUtil_SerializeUint32 (&msg, (ULONG) provisioning_request_length);
            IPCUtil_SerializeUint32 (&msg, (ULONG) (*provisioning_response_data_length));

            /* Data is shared via shared memory */
            APPENGRPC_SHARED_MEM_KEY_CREATE(
                                             shm_key,
                                             EPGE_RPC_FUNC_ID_GET_PROVISIONING_DATA, 0 );
            shm_data = ( UBYTE* ) APPENGRPC_AllocSharedMemory (
                    ( const UBYTE * ) shm_key, ( ULONG ) ( shm_length ) );
            if ( shm_data != NULL )
            {
                EPGE_DBG( ( "Shared memory allocation success") );
#ifdef SAFEC_LIB_SUPPORT
                memcpy_s ( shm_data, shm_length, provisioning_request_data, provisioning_request_length );
#else
                memcpy ( shm_data, provisioning_request_data, provisioning_request_length );
#endif /* SAFEC_LIB_SUPPORT */

                /*msync data to shm*/
                EPGE_DBG( ( "Shared memory flushing..") );
                APPENGRPC_FlushSharedMemory ( shm_data, shm_length );

                * ( msg.msg_id ) = EPGE_RPC_FUNC_ID_GET_PROVISIONING_DATA;
                status = APPENGRPCCLIENT_SendMsgToServer ( IPC_MSG_TYPE_SYNC, &msg );

                if ( OK == status )
                {
                    args = IPCUtil_GetOutBuffer ( &msg );
                    args = IPCUtil_DeserializeUint32 ( args, provisioning_response_data_length );

                    if ( *provisioning_response_data_length > 0 )
                    {
                        EPGE_DBG(( "reading output from shm provisioning_response_data_length = %d", *provisioning_response_data_length));
#ifdef SAFEC_LIB_SUPPORT
                        memcpy_s ( provisioning_response_data, *provisioning_response_data_length, (shm_data + shm_dataout_offset), *provisioning_response_data_length );
#else
                        memcpy( provisioning_response_data, (shm_data + shm_dataout_offset), *provisioning_response_data_length );
#endif /* SAFEC_LIB_SUPPORT */
                        provisioning_response_data[*provisioning_response_data_length] = '\0';
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("provisioning_response_data_length invalid"));
                    }
                }
                else
                {
                    *provisioning_response_data_length = 0;
                    EPGE_ERROR_DBG(( "ENGAPIMEDIAPLAYER_GetProvisioningData failed"));
                }
                APPENGRPC_FreeSharedMemory ( ( const UBYTE * ) shm_key );
            }
            else
            {
                *provisioning_response_data_length = 0;
                EPGE_ERROR_DBG(( "Shared memory allocation failed"));
            }
            IPCUtil_FreeMessage ( &msg );
        }
        else
        {
            EPGE_ERROR_DBG(( "IPCUtil_Allocate failed"));
        }
    }
    else
    {
        *provisioning_response_data_length = 0;
    }

    return status;
}

#ifdef FEATURE_CMAF_2_0
STATUS ENGAPIMEDIAPLAYERStartPlay(_in_ MEDIAPLAYER_START_PARAM *start_param,
                                  _in_ MEDIAPLAYER_CLIENT_HANDLE client_handle,
                                  _out_ MEDIAPLAYER_SESSION_HANDLE *session_handle,
                                  _out_ MEDIAPLAYER_PLAY_REQUEST *request_state)
#else
STATUS ENGAPIMEDIAPLAYERStartPlay(_in_ MEDIAPLAYER_START_PARAM *start_param,
                                  _out_ MEDIAPLAYER_SESSION_HANDLE *session_handle,
                                  _out_ MEDIAPLAYER_PLAY_REQUEST *request_state)
#endif
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t status     = ERROR;
    const uint8_t *args = NULL;
    uint32_t out_msg    = 0;
    uint32_t in_msg     = 0;
    UBYTE*   shm_data   = NULL,
         *   shm_bkup   = NULL;
    UBYTE   shm_key [APPENGRPC_SHARED_MEM_KEY_SIZE] = {0};
    ULONG unique_key = 0;
    USHORT url_length = 0;
    ULONG size          = IPCUtil_SizeofUint16();
#ifdef FEATURE_MULTIDRM_SUPPORT
    USHORT tok_size = 0;
    USHORT asset_id_size=0;
    USHORT tpCp_blob_size=0;
    USHORT tp_tok_size = 0;
    USHORT usize = IPCUtil_SizeofUint8(); /* Serialize string size */
#endif //FEATURE_MULTIDRM_SUPPORT


    if ((NULL != start_param) && (NULL != request_state) && (NULL != session_handle))
    {
        out_msg += sizeof(MEDIAPLAYER_SESSION_HANDLE);
        out_msg += sizeof(MEDIAPLAYER_PLAY_REQUEST);
        in_msg += sizeof(MEDIAPLAYER_START_PARAM);
#ifdef FEATURE_CMAF_2_0
        in_msg += sizeof(MEDIAPLAYER_CLIENT_HANDLE);
#endif

#ifdef FEATURE_MULTIDRM_SUPPORT
        in_msg+=IPCUtil_SizeofUint32();
        if (start_param->mp_drm_info.content_source == CONTENT_SOURCE_SYNAMEDIA)
        {
            in_msg += (IPCUtil_SizeofUint32()*2);
            in_msg += ((start_param->mp_drm_info.asset_id_len)+start_param->mp_drm_info.token_id_len)*usize;
            in_msg+=IPCUtil_SizeofUint32();
        }
        else if (start_param->mp_drm_info.content_source == CONTENT_SOURCE_THIRD_PARTY)
        {
            in_msg += (IPCUtil_SizeofUint32()*2);
            in_msg += ((start_param->mp_drm_info.tp_cp_blob_len)+start_param->mp_drm_info.tp_token_len)*usize;
        }
#endif //FEATURE_MULTIDRM_SUPPORT

        if (MEDIAPLAYER_CONFIG_PARAM_TYPE_VOD == start_param->param_type)
        {
            status = GetVodPlayParamLength(&in_msg, start_param);
        }
        else
        {
            status = OK;
        }

        if (OK == status)
        {
            in_msg += (strlen((const char *)start_param->content_id) + 1 + size);

            APPENGRPC_GetUniqueSharedMemoryKey(&unique_key);
            APPENGRPC_SHARED_MEM_KEY_CREATE(shm_key, EPGE_RPC_FUNC_ID_MP_START_PLAY, unique_key);
            shm_data = (UBYTE*)APPENGRPC_AllocSharedMemory((const UBYTE *)shm_key, (ULONG)in_msg);
            shm_bkup = shm_data;
            size = in_msg;
            url_length = strlen((const char *)start_param->content_id);
            url_length += 1;
            memcpy(shm_data, &url_length, IPCUtil_SizeofUint16());
            shm_data += IPCUtil_SizeofUint16();
            memcpy(shm_data, &start_param->content_id, url_length - 1);
            shm_data[url_length - 1] = '\0';
            shm_data += url_length;

            memcpy(shm_data, &start_param->context_id, IPCUtil_SizeofUint16());
            shm_data += IPCUtil_SizeofUint16();

            memcpy(shm_data, &start_param->param_type, IPCUtil_SizeofUint32());
            shm_data += IPCUtil_SizeofUint32();

            EPGE_DBG(("Out::Testing in_msg[%d], out_msg[%d] content[%s] context_id[%d] type[%d] shm_data[0x%x]",
                in_msg, out_msg, start_param->content_id, start_param->context_id, start_param->param_type, shm_data));

            if (MEDIAPLAYER_CONFIG_PARAM_TYPE_TUNE == start_param->param_type)
            {
                memcpy(shm_data, &start_param->start_param.tune_param.force_tune, IPCUtil_SizeofUint8());
                shm_data += IPCUtil_SizeofUint8();
            }
            else if (MEDIAPLAYER_CONFIG_PARAM_TYPE_PLAY == start_param->param_type)
            {
                memcpy(shm_data, &start_param->start_param.play_control_param, sizeof(MEDIAPLAYER_PLAY_PARAM));
                shm_data += sizeof(MEDIAPLAYER_PLAY_PARAM);

#ifdef FEATURE_MULTIDRM_SUPPORT
                 /* Writing content source to Shared Memory */
                memcpy(shm_data, &start_param->mp_drm_info.content_source, IPCUtil_SizeofUint32());
                shm_data += IPCUtil_SizeofUint32();

                EPGE_DBG(("Client:: content_source[%d]", start_param->mp_drm_info.content_source));
                if(start_param->mp_drm_info.content_source == CONTENT_SOURCE_SYNAMEDIA)
                {
                    /* 1A. Writing Asset length to Shared Memory */
                    memcpy(shm_data, &start_param->mp_drm_info.asset_id_len, IPCUtil_SizeofUint32());
                    shm_data += IPCUtil_SizeofUint32();
                    /* 1B. Writing Asset ID to Shared Memory */
                    if(start_param->mp_drm_info.asset_id_len!=0)
                    {
                        asset_id_size =start_param->mp_drm_info.asset_id_len*IPCUtil_SizeofUint8();
                        memcpy(shm_data, start_param->mp_drm_info.asset_id,asset_id_size);
                        shm_data += asset_id_size;
                    }

                    /* 2A. Writing Token length to Shared Memory */
                    memcpy(shm_data, &start_param->mp_drm_info.token_id_len, IPCUtil_SizeofUint32());
                    shm_data += IPCUtil_SizeofUint32();
                    /* 2B. Writing Token ID to Shared Memory */
                    if(start_param->mp_drm_info.token_id_len!=0)
                    {
                        tok_size=start_param->mp_drm_info.token_id_len*IPCUtil_SizeofUint8();
                        memcpy(shm_data, start_param->mp_drm_info.token_id,tok_size);
                        shm_data += tok_size;
                    }

                    /* 3. Writing content type id to Shared Memory */
                    memcpy(shm_data, &start_param->mp_drm_info.content_type, IPCUtil_SizeofUint32());
                    shm_data += IPCUtil_SizeofUint32();
                }
                else if(start_param->mp_drm_info.content_source == CONTENT_SOURCE_THIRD_PARTY)
                {
                     /* 1A. Writing tpCpBlob length to Shared Memory */
                    memcpy(shm_data, &start_param->mp_drm_info.tp_cp_blob_len, IPCUtil_SizeofUint32());
                    shm_data += IPCUtil_SizeofUint32();
                     /* 1B. Writing tpCpBlob to Shared Memory */
                    if(start_param->mp_drm_info.tp_cp_blob_len!=0)
                    {
                        tpCp_blob_size =start_param->mp_drm_info.tp_cp_blob_len*IPCUtil_SizeofUint8();
                        memcpy(shm_data, start_param->mp_drm_info.tp_cp_blob,tpCp_blob_size);
                        shm_data += tpCp_blob_size;
                    }

                     /* 2A. Writing tpToken length to Shared Memory */
                    memcpy(shm_data, &start_param->mp_drm_info.tp_token_len, IPCUtil_SizeofUint32());
                    shm_data += IPCUtil_SizeofUint32();
                     /* 2B. Writing tpTokens to Shared Memory */
                    if(start_param->mp_drm_info.tp_token_len!=0)
                    {
                        tp_tok_size =start_param->mp_drm_info.tp_token_len*IPCUtil_SizeofUint8();
                        memcpy(shm_data, start_param->mp_drm_info.tp_tokens,tp_tok_size);
                        shm_data += tp_tok_size;
                    }
                }
#endif //FEATURE_MULTIDRM_SUPPORT
            }
            else if (MEDIAPLAYER_CONFIG_PARAM_TYPE_VOD == start_param->param_type)
            {
                stat = SerializeVodPlayParam(shm_data, start_param);
            }
#ifdef FEATURE_CMAF_2_0
            memcpy(shm_data, &client_handle,sizeof(MEDIAPLAYER_CLIENT_HANDLE));
            shm_data += sizeof(MEDIAPLAYER_CLIENT_HANDLE);
#endif

            in_msg = IPCUtil_SizeofUint32(); /* Unique key */
            in_msg += IPCUtil_SizeofUint32(); /* size */

            IPCUtil_AllocateMessage(&msg, in_msg , out_msg);

            stat = IPCUtil_SerializeUint32(&msg, unique_key);
            stat |= IPCUtil_SerializeUint32(&msg, size);

            if (SERIALIZE_OK == stat)
            {
                APPENGRPC_FlushSharedMemory(shm_bkup, size);

                EPGE_DBG(("Mediaplayerclient.c Out::stat[%d] ", stat));

                *(msg.msg_id) = EPGE_RPC_FUNC_ID_MP_START_PLAY;
                status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeserializeUint32(args, (uint32_t *)session_handle);
                args = IPCUtil_DeserializeUint32(args, request_state);
            }
            IPCUtil_FreeMessage(&msg);
            APPENGRPC_FreeSharedMemory((const UBYTE *)shm_key);
        }
    }
    return status;
}

STATUS ENGAPIMEDIAPLAYERStopPlay(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle)
{
    IPCUtil_Message msg = {0};
    STATUS status       = ERROR;
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;

    if (session_handle != INVALID_PLAYER_SESSION_HANDLE)
    {
        IPCUtil_AllocateMessage(&msg, sizeof(MEDIAPLAYER_SESSION_HANDLE), 0);
        stat = IPCUtil_SerializeUint32(&msg, session_handle);

        if (SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_MP_STOP_PLAY;
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        }

        IPCUtil_FreeMessage(&msg);
    }
    return status;
}

STATUS ENGAPIMEDIAPLAYERSetSpeed(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                 _in_ LONG speed,
                                 _out_ MEDIAPLAYER_REQUEST_STATUS *req_status)
{
    IPCUtil_Message msg = {0};
    const uint8_t *args = NULL;
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t status     = ERROR;
    uint32_t in_msg     = 0;

    if ((session_handle != INVALID_PLAYER_SESSION_HANDLE) && (NULL != req_status))
    {
        in_msg += sizeof(MEDIAPLAYER_SESSION_HANDLE);
        in_msg += sizeof(LONG);

        IPCUtil_AllocateMessage(&msg, in_msg, sizeof(MEDIAPLAYER_REQUEST_STATUS));
        stat = IPCUtil_SerializeUint32(&msg, session_handle);
        stat |= IPCUtil_SerializeInt32(&msg, speed);

        if (SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_MP_SET_SPEED;
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint32(args, req_status);

            EPGE_DBG(("Out::status[%d] speed[%d] ", status, speed));
        }
        IPCUtil_FreeMessage(&msg);
    }
    return status;
}

STATUS ENGAPIMEDIAPLAYERSetPosition (_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                     _in_ MEDIAPLAYER_OFFSET origin,
                                     _in_ LONG position)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t status     = ERROR;
    uint32_t msg_len    = 0;

    if (session_handle != INVALID_PLAYER_SESSION_HANDLE)
    {
        msg_len = sizeof(MEDIAPLAYER_SESSION_HANDLE);
        msg_len += sizeof(MEDIAPLAYER_OFFSET);
        msg_len += sizeof(LONG);

        IPCUtil_AllocateMessage(&msg, msg_len, 0);
        stat = IPCUtil_SerializeUint32(&msg, session_handle);
        stat |= IPCUtil_SerializeUint32(&msg, origin);
        stat |= IPCUtil_SerializeInt32(&msg, position);

        if (SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_MP_SET_POSITION;
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        }

        EPGE_DBG(("Out::status[%d] ", status));
        IPCUtil_FreeMessage(&msg);
    }
    return status;
}


STATUS ENGAPIMEDIAPLAYERGetSpeed(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                 _out_ LONG *speed)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t status     = ERROR;
    const uint8_t *args = NULL;

    if ((NULL != speed) && (session_handle != INVALID_PLAYER_SESSION_HANDLE))
    {
        IPCUtil_AllocateMessage(&msg, sizeof(MEDIAPLAYER_SESSION_HANDLE), sizeof(LONG));
        stat = IPCUtil_SerializeUint32(&msg, session_handle);

        if (SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_MP_GET_SPEED;

            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
#ifdef ENABLE_LP64_SUPPORT
                args = IPCUtil_DeserializeInt32(args, (intptr_t *)speed);
#else
                args = IPCUtil_DeserializeInt32(args, (int32_t *)speed);
#endif
            }

            EPGE_DBG(("Out::status[%d] speed[%d] ", status, *speed));
        }
        IPCUtil_FreeMessage(&msg);
    }
    return status;
}

STATUS ENGAPIMEDIAPLAYERGetPosition(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                    _out_ LONG *position)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t status     = ERROR;
    const uint8_t *args = NULL;

    if ((NULL != position) && (session_handle != INVALID_PLAYER_SESSION_HANDLE))
    {
        IPCUtil_AllocateMessage(&msg, sizeof(MEDIAPLAYER_SESSION_HANDLE), sizeof(LONG));
        stat = IPCUtil_SerializeUint32(&msg, session_handle);

        if (SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_MP_GET_POSITION;
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
#ifdef ENABLE_LP64_SUPPORT
                args = IPCUtil_DeserializeInt32(args, (intptr_t *)position);
#else
                args = IPCUtil_DeserializeInt32(args, (int32_t *)position);
#endif
            }
            EPGE_DBG(("Out::status[%d] position[%d] ", status, *position));
        }
        IPCUtil_FreeMessage(&msg);
    }
    return status;
}

STATUS ENGAPIMEDIAPLAYERGetContentDuration(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                           _out_ ULONG *duration)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t status     = ERROR;
    const uint8_t *args = NULL;

    if ((NULL != duration) && (session_handle != INVALID_PLAYER_SESSION_HANDLE))
    {
        IPCUtil_AllocateMessage(&msg, sizeof(MEDIAPLAYER_SESSION_HANDLE), sizeof(ULONG));
        stat = IPCUtil_SerializeUint32(&msg, session_handle);

        if (SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_MP_GET_CONTENT_DURATION;

            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeserializeUint32(args, (uint32_t *)duration);
            }
            EPGE_DBG(("Out::status[%d] duration[%d] ", status, *duration));
        }
        IPCUtil_FreeMessage(&msg);
    }
    return status;
}

STATUS  ENGAPIMEDIAPLAYERGetAudioTrackInfo(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
    _in_ USHORT audio_track_id, _out_ MEDIAPLAYER_AUDIO_TACK_INFO *audio_track_info)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t status     = ERROR;
    const uint8_t *args = NULL;

    if ((session_handle == INVALID_PLAYER_SESSION_HANDLE) || (audio_track_info == NULL))
        goto Exit;

    EPGE_DBG(("ENGAPIMEDIAPLAYERGetAudioTrackInfo for audio_track_id %d", audio_track_id));

    if (MEMMAN_API_STATUS_OK != IPCUtil_AllocateMessage(&msg, (sizeof(session_handle) + sizeof(USHORT)),
        sizeof(MEDIAPLAYER_AUDIO_TACK_INFO)))
    {
        goto Exit;
    }

    stat = IPCUtil_SerializeUint32(&msg, session_handle);
    stat |= IPCUtil_SerializeUint16(&msg, audio_track_id);

    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_MP_GET_AUDIO_TRACK_INFO;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeSerializeData(args, (uint8_t *)audio_track_info, sizeof(MEDIAPLAYER_AUDIO_TACK_INFO));

        EPGE_DBG(("ENGAPIMEDIAPLAYERGetAudioTrackInfo() Out::status[%d]", status));
    }

    IPCUtil_FreeMessage(&msg);

Exit:
    return status;
}

STATUS  ENGAPIMEDIAPLAYERGetNumberOfAudioTracks(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
    _out_ USHORT *audio_tracks_count)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t status     = ERROR;
    const uint8_t *args = NULL;

    if ((session_handle == INVALID_PLAYER_SESSION_HANDLE) || (audio_tracks_count == NULL))
        goto Exit;

    if (MEMMAN_API_STATUS_OK != IPCUtil_AllocateMessage(&msg, sizeof(session_handle),
        sizeof(USHORT)))
    {
        goto Exit;
    }

    stat = IPCUtil_SerializeUint32(&msg, session_handle);

    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_MP_GET_AUDIO_TRACKS_COUNT;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeserializeUint16(args, (uint16_t *)audio_tracks_count);

        EPGE_DBG(("ENGAPIMEDIAPLAYERGetNumberOfAudioTracks() Out::status[%d] audio_tracks_count [%d]",
            status, audio_tracks_count));
    }

    IPCUtil_FreeMessage(&msg);

Exit:
    return status;
}

STATUS  ENGAPIMEDIAPLAYERGetAdList(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle
    , _out_ MEDIAPLAYER_AD_LIST *ad_list)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t status     = ERROR;
    const uint8_t *args = NULL;

    if ((session_handle == INVALID_PLAYER_SESSION_HANDLE) || (ad_list == NULL))
        goto Exit;

    EPGE_DBG(("ENGAPIMEDIAPLAYERGetAdList"));

    if (MEMMAN_API_STATUS_OK != IPCUtil_AllocateMessage(&msg,sizeof(session_handle)+sizeof(uint32_t),
        sizeof(uint32_t)+(sizeof(MEDIAPLAYER_AD_INFO)*ad_list->ad_count)+(sizeof(MEDIAPLAYER_CONTENT_INFO))))
    {
        goto Exit;
    }

    stat = IPCUtil_SerializeUint32(&msg, session_handle);
    stat = IPCUtil_SerializeUint32(&msg, ad_list->ad_count);

    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_MP_GET_AD_LIST_INFO;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeSerializeData(args, (uint8_t *)ad_list->ad_info, (sizeof(MEDIAPLAYER_AD_INFO)*ad_list->ad_count));
        args = IPCUtil_DeSerializeData(args, (uint8_t *)&ad_list->content_info, (sizeof(MEDIAPLAYER_CONTENT_INFO)*1));

        EPGE_DBG(("ENGAPIMEDIAPLAYERGetAdList() Out::status[%u] count[%u]", status,ad_list->ad_count));
    }

    IPCUtil_FreeMessage(&msg);

Exit:
    return status;
}

STATUS  ENGAPIMEDIAPLAYERGetAdListCount(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
    _out_ USHORT *ad_list_count)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t status     = ERROR;
    const uint8_t *args = NULL;

    if ((session_handle == INVALID_PLAYER_SESSION_HANDLE) || (ad_list_count == NULL))
        goto Exit;

    if (MEMMAN_API_STATUS_OK != IPCUtil_AllocateMessage(&msg, sizeof(session_handle),
        sizeof(USHORT)))
    {
        goto Exit;
    }

    stat = IPCUtil_SerializeUint32(&msg, session_handle);

    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_MP_GET_AD_COUNT;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeserializeUint16(args, (uint16_t *)ad_list_count);

        EPGE_DBG(("ENGAPIMEDIAPLAYERGetAdListCount() Out::status[%u] count [%u]",
            status, *ad_list_count));
    }

    IPCUtil_FreeMessage(&msg);

Exit:
    return status;
}

STATUS  ENGAPIMEDIAPLAYERGetMetadata(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
    _out_ MEDIAPLAYER_METADATA *mp_metadata)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t status     = ERROR;
    const uint8_t *args = NULL;

    if ((session_handle == INVALID_PLAYER_SESSION_HANDLE) || (mp_metadata == NULL))
        goto Exit;

    if (MEMMAN_API_STATUS_OK != IPCUtil_AllocateMessage(&msg, sizeof(session_handle),
        sizeof(MEDIAPLAYER_METADATA)))
    {
        goto Exit;
    }

    stat = IPCUtil_SerializeUint32(&msg, session_handle);

    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_MP_GET_METADATA;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeSerializeData(args, (uint8_t *)mp_metadata, sizeof(MEDIAPLAYER_METADATA));

        EPGE_DBG(("ENGAPIMEDIAPLAYERGetMetadata() Out::status[%u] content_type [%u]",
            status, mp_metadata->content_type));
    }

    IPCUtil_FreeMessage(&msg);

Exit:
    return status;
}

STATUS  ENGAPIMEDIAPLAYERGetPlayStatusInfo(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
    _out_ MEDIAPLAYER_PLAY_STATUS_INFO *mp_playstatus_info)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t status     = ERROR;
    const uint8_t *args = NULL;

    if ((session_handle == INVALID_PLAYER_SESSION_HANDLE) || (mp_playstatus_info == NULL))
    {
        goto Exit;
    }

    if (MEMMAN_API_STATUS_OK != IPCUtil_AllocateMessage(&msg, sizeof(session_handle),
        sizeof(MEDIAPLAYER_PLAY_STATUS_INFO)))
    {
        goto Exit;
    }

    stat = IPCUtil_SerializeUint32(&msg, session_handle);

    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_MP_GET_PLAY_STATUS_INFO;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeSerializeData(args, (uint8_t *)mp_playstatus_info, sizeof(MEDIAPLAYER_PLAY_STATUS_INFO));

        EPGE_DBG(("ENGAPIMEDIAPLAYERGetPlayStatusInfo() Out::status[%u] play_time [%u]",
            status, mp_playstatus_info->play_time));
    }

    IPCUtil_FreeMessage(&msg);

Exit:
    return status;
}
STATUS ENGAPIMEDIAPLAYERGetBufferProgressMetadata  (_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                                                    _out_ MEDIAPLAYER_BUFFER_PROGRESS_METADATA *mp_buffer_progress_metadata)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t status     = ERROR;
    const uint8_t *args = NULL;

    if ((session_handle == INVALID_PLAYER_SESSION_HANDLE) || (mp_buffer_progress_metadata == NULL))
        goto Exit;

    if (MEMMAN_API_STATUS_OK != IPCUtil_AllocateMessage(&msg, sizeof(session_handle),sizeof(MEDIAPLAYER_BUFFER_PROGRESS_METADATA)))
    {
        goto Exit;
    }

    stat = IPCUtil_SerializeUint32(&msg, session_handle);

    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_MP_GET_BUFFER_PROGRESS_METADATA;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeSerializeData(args, (uint8_t *)mp_buffer_progress_metadata, sizeof(MEDIAPLAYER_BUFFER_PROGRESS_METADATA));

        EPGE_DBG(("ENGAPIMEDIAPLAYERGetBufferProgressMetadata() Out::status[%u]",status));
    }

    IPCUtil_FreeMessage(&msg);

Exit:
    return status;
}

STATUS  ENGAPIMEDIAPLAYERGetTextTrackInfo(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
    _in_ USHORT text_track_id, _out_ MEDIAPLAYER_TEXT_TRACK_INFO *text_track_info)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t status     = ERROR;
    const uint8_t *args = NULL;

    if ((session_handle == INVALID_PLAYER_SESSION_HANDLE) || (text_track_info == NULL))
        goto Exit;

    EPGE_DBG(("ENGAPIMEDIAPLAYERGetTextTrackInfo for text_track_id %d", text_track_id));

    if (MEMMAN_API_STATUS_OK != IPCUtil_AllocateMessage(&msg, (sizeof(session_handle) + sizeof(USHORT)),
        sizeof(MEDIAPLAYER_TEXT_TRACK_INFO)))
    {
        goto Exit;
    }

    stat = IPCUtil_SerializeUint32(&msg, session_handle);
    stat |= IPCUtil_SerializeUint16(&msg, text_track_id);

    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_MP_GET_TEXT_TRACK_INFO;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeSerializeData(args, (uint8_t *)text_track_info, sizeof(MEDIAPLAYER_TEXT_TRACK_INFO));

        EPGE_DBG(("ENGAPIMEDIAPLAYERGetTextTrackInfo() Out::status[%d]", status));
    }

    IPCUtil_FreeMessage(&msg);

Exit:
    return status;
}

STATUS  ENGAPIMEDIAPLAYERGetNumberOfTextTracks(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
    _out_ USHORT *text_tracks_count)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t status     = ERROR;
    const uint8_t *args = NULL;

    if ((session_handle == INVALID_PLAYER_SESSION_HANDLE) || (text_tracks_count == NULL))
        goto Exit;

    if (MEMMAN_API_STATUS_OK != IPCUtil_AllocateMessage(&msg, sizeof(session_handle),
        sizeof(USHORT)))
    {
        goto Exit;
    }

    stat = IPCUtil_SerializeUint32(&msg, session_handle);

    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_MP_GET_TEXT_TRACKS_COUNT;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeserializeUint16(args, (uint16_t *)text_tracks_count);

        EPGE_DBG(("ENGAPIMEDIAPLAYERGetNumberOfTextTracks() Out::status[%d] text_tracks_count [%d]",
            status, text_tracks_count));
    }

    IPCUtil_FreeMessage(&msg);

Exit:
    return status;
}

STATUS  ENGAPIMEDIAPLAYERGetAudioTrackList(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
    _out_ MEDIAPLAYER_AUDIO_TRACK_LIST *audio_track_list)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t status     = ERROR;
    const uint8_t *args = NULL;

    if ((session_handle == INVALID_PLAYER_SESSION_HANDLE) || (audio_track_list == NULL))
        goto Exit;

    if (MEMMAN_API_STATUS_OK != IPCUtil_AllocateMessage(&msg, sizeof(session_handle),
        sizeof(MEDIAPLAYER_AUDIO_TRACK_LIST)))
    {
        goto Exit;
    }

    stat = IPCUtil_SerializeUint32(&msg, session_handle);

    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_MP_GET_AUDIO_TRACK_LIST;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeSerializeData(args, (uint8_t *)audio_track_list, sizeof(MEDIAPLAYER_AUDIO_TRACK_LIST));
        }
        EPGE_DBG(("ENGAPIMEDIAPLAYERGetAudioTrackList() Out::status[%d]", status));
    }
    IPCUtil_FreeMessage(&msg);

Exit:
    return status;
}

STATUS ENGAPIMEDIAPLAYEREnableAudioTrack(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
     _in_ USHORT audio_track_id)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t status     = ERROR;
    uint32_t msg_len    = 0;

    if (session_handle == INVALID_PLAYER_SESSION_HANDLE)
        goto Exit;

    msg_len = sizeof(MEDIAPLAYER_SESSION_HANDLE);
    msg_len += sizeof(audio_track_id);

    if (IPCUtil_AllocateMessage(&msg, msg_len, 0) == MEMMAN_API_STATUS_OK)
    {
        stat = IPCUtil_SerializeUint32(&msg, session_handle);
        stat |= IPCUtil_SerializeUint16(&msg, audio_track_id);
    }

    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_MP_ENABLE_AUDIO_TRACK;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }

    EPGE_DBG(("Out::status[%d] ", status));
    IPCUtil_FreeMessage(&msg);

Exit:
    return status;
}

STATUS ENGAPIMEDIAPLAYERSetLanguageInAdvance(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                                _in_ MEDIAPLAYER_OVERRIDE_LANGUAGE_INFO *override_language_info)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t status     = ERROR;
    uint32_t msg_len    = 0;

    EPGE_DBG(("Entry"));

    if (session_handle == INVALID_PLAYER_SESSION_HANDLE)
        goto Exit;

    msg_len = sizeof(MEDIAPLAYER_SESSION_HANDLE);
    msg_len += sizeof(MEDIAPLAYER_OVERRIDE_LANGUAGE_INFO);

    if (IPCUtil_AllocateMessage(&msg, msg_len, 0) == MEMMAN_API_STATUS_OK)
    {
        stat = IPCUtil_SerializeUint32(&msg, session_handle);
        stat |= IPCUtil_SerializeData(&msg, (uint8_t *)override_language_info,
            sizeof(MEDIAPLAYER_OVERRIDE_LANGUAGE_INFO));
    }

    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_MP_SET_LANGUAGE_IN_ADVANCE;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }

    EPGE_DBG(("Out::status[%d] ", status));
    IPCUtil_FreeMessage(&msg);

Exit:
    return status;
}

STATUS ENGAPIMEDIAPLAYEREnableTextTrack(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
     _in_ USHORT text_track_id)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t status     = ERROR;
    uint32_t msg_len    = 0;

    if (session_handle == INVALID_PLAYER_SESSION_HANDLE)
        goto Exit;

    msg_len = sizeof(MEDIAPLAYER_SESSION_HANDLE);
    msg_len += sizeof(text_track_id);

    if (IPCUtil_AllocateMessage(&msg, msg_len, 0) == MEMMAN_API_STATUS_OK)
    {
        stat = IPCUtil_SerializeUint32(&msg, session_handle);
        stat |= IPCUtil_SerializeUint16(&msg, text_track_id);
    }

    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_MP_ENABLE_TEXT_TRACK;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }

    EPGE_DBG(("Out::status[%d] ", status));
    IPCUtil_FreeMessage(&msg);

Exit:
    return status;
}

STATUS ENGAPIMEDIAPLAYERGetCurrentStreamingInfo(_in_ CONTEXT_ID context_id,
                                                _out_ MEDIAPLAYER_STREAMING_INFO *streaming_info)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t status     = ERROR;
    const uint8_t *args = NULL;

    if (NULL != streaming_info)
    {
        IPCUtil_AllocateMessage(&msg, sizeof(CONTEXT_ID), sizeof(MEDIAPLAYER_STREAMING_INFO));
        stat = IPCUtil_SerializeUint16(&msg, context_id);

        if (SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_MP_GET_CURRENT_STREAMING_INFO;

            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeSerializeData(args, (uint8_t *)streaming_info, sizeof(MEDIAPLAYER_STREAMING_INFO));

                EPGE_DBG(("Out::status[%d] type[%d] play_state[0x%x] failure_reason[0x%x] error_type[%d]",
                                status,
                                streaming_info->content_type,
                                streaming_info->play_state,
                                streaming_info->failure_reason_data.failure_reason,
                                streaming_info->failure_reason_data.remote_error_type));
            }
        }

        IPCUtil_FreeMessage(&msg);
    }
    return status;
}

/* Method to Get Secure Video Pipeline (SVP) enabled status from client config
 */
STATUS ENGAPIMEDIAPLAYERGetSecureVideoPiplineEnabledStatus(_out_ BOOLEAN *secure_video_pipeline_status)
{
    uint32_t    status      = ERROR;
    IPCUtil_Message msg     = {0};
    uint32_t    out_len     = 0u;
    const uint8_t   *args   = NULL;
    SYSTEM_STATUS   stat    = SERIALIZE_FAILURE;

    if (NULL != secure_video_pipeline_status)
    {
        out_len += sizeof(BOOLEAN);
        IPCUtil_AllocateMessage(&msg, sizeof(BOOLEAN), out_len);
        stat = IPCUtil_SerializeString(&msg, secure_video_pipeline_status);

        if(SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_MP_GET_SECURE_VIDEO_PIPELINE_STATUS;
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
            if (OK != status)
            {
                EPGE_DBG(("ENGAPIMEDIAPLAYERGetSecureVideoPiplineEnabledStatus: APPENGRPCCLIENT_SendMsgToServer: status[%d]", status));
            }
        }
        else
        {
            EPGE_DBG(("ENGAPIMEDIAPLAYERGetSecureVideoPiplineEnabledStatus: SERIALIZE_Failed value[%d]", stat));
        }

        /* Need to process data even during status error */
        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeSerializeData(args, (uint8_t *)secure_video_pipeline_status, sizeof(BOOLEAN));
        IPCUtil_FreeMessage(&msg);
        EPGE_DBG(("ENGAPIMEDIAPLAYERGetSecureVideoPiplineEnabledStatus: secure_video_pipeline_status[%d]", *secure_video_pipeline_status));
    }
    EPGE_DBG(("ENGAPIMEDIAPLAYERGetSecureVideoPiplineEnabledStatus: status[%d]", status));
    return status;
}

void MEDIAPLAYERCLIENT_CallbackHandlerStub(void *payload, void *clbk_fp)
{
    MEDIAPLAYER_CLIENT_HANDLE handle        = INVALID_PLAYER_CLIENT_HANDLE;
    MEDIAPLAYER_NOTIFY_PAYLOAD mp_notify_pl = {0};
    const uint8_t *arg                      = payload;

    arg = IPCUtil_DeserializeUint32(arg, (uint32_t *)&handle);
    arg = IPCUtil_DeSerializeData(arg, (uint8_t *)&mp_notify_pl, sizeof(MEDIAPLAYER_NOTIFY_PAYLOAD));

    ((MEDIAPLAYER_CALLBACK_FUNC)clbk_fp)(handle, &mp_notify_pl);
}

static SYSTEM_STATUS SerializeVodPlayParam(_in_ UBYTE *shm, _in_ MEDIAPLAYER_START_PARAM *start_param)
{
    SYSTEM_STATUS stat = SERIALIZE_OK;
    USHORT length = 0;

    memcpy(shm, &start_param->start_param.vod_play_param.play_control_param, sizeof(MEDIAPLAYER_PLAY_PARAM));
    shm += sizeof(MEDIAPLAYER_PLAY_PARAM);

    memcpy(shm, &start_param->start_param.vod_play_param.delivery_info, sizeof(PLAYER_PARAMETER_DELIVERY_INFO));
    shm+= sizeof(PLAYER_PARAMETER_DELIVERY_INFO);

    memcpy(shm, &start_param->start_param.vod_play_param.vod_vendor_params.vendor_type, IPCUtil_SizeofUint32());
    shm += IPCUtil_SizeofUint32();

    switch(start_param->start_param.vod_play_param.vod_vendor_params.vendor_type)
    {
        case CABLE_VOD_VENDOR_TYPE_HUAWEI:
            length = strlen((const char *)start_param->start_param.vod_play_param.vod_vendor_params.vod_vsp.cab_huawei.service_heartbeat_url) + 1;
            memcpy(shm, &length, IPCUtil_SizeofUint16());
            shm += IPCUtil_SizeofUint16();
            memcpy(shm, start_param->start_param.vod_play_param.vod_vendor_params.vod_vsp.cab_huawei.service_heartbeat_url, length - 1);
            shm[length - 1] = '\0';
            shm += length;

            length = strlen((const char *)start_param->start_param.vod_play_param.vod_vendor_params.vod_vsp.cab_huawei.vod_qam_ip_addr) + 1;
            memcpy(shm, &length, IPCUtil_SizeofUint16());
            shm += IPCUtil_SizeofUint16();
            memcpy(shm, start_param->start_param.vod_play_param.vod_vendor_params.vod_vsp.cab_huawei.vod_qam_ip_addr, length - 1);
            shm[length - 1] = '\0';
            shm += length;

            length = strlen((const char *)start_param->start_param.vod_play_param.vod_vendor_params.vod_vsp.cab_huawei.vod_qam_ip_port_range) + 1;
            memcpy(shm, &length, IPCUtil_SizeofUint16());
            shm += IPCUtil_SizeofUint16();
            memcpy(shm, start_param->start_param.vod_play_param.vod_vendor_params.vod_vsp.cab_huawei.vod_qam_ip_port_range, length - 1);
            shm[length - 1] = '\0';
            shm += length;

            memcpy(shm, &start_param->start_param.vod_play_param.vod_vendor_params.vod_vsp.cab_huawei.service_heartbeat_interval, IPCUtil_SizeofUint16());
            shm += IPCUtil_SizeofUint16();

            length = strlen((const char *)start_param->start_param.vod_play_param.vod_vendor_params.vod_vsp.cab_huawei.http_cookie) + 1;
            memcpy(shm, &length, IPCUtil_SizeofUint16());
            shm += IPCUtil_SizeofUint16();
            memcpy(shm, start_param->start_param.vod_play_param.vod_vendor_params.vod_vsp.cab_huawei.http_cookie, length - 1);
            shm[length - 1] = '\0';
            shm += length;
            break;

        case IP_VOD_VENDOR_TYPE_HUAWEI:
            length = strlen((const char *)start_param->start_param.vod_play_param.vod_vendor_params.vod_vsp.ip_huawei.service_heartbeat_url) + 1;
            memcpy(shm, &length, IPCUtil_SizeofUint16());
            shm += IPCUtil_SizeofUint16();
            memcpy(shm, start_param->start_param.vod_play_param.vod_vendor_params.vod_vsp.ip_huawei.service_heartbeat_url, length - 1);
            shm[length - 1] = '\0';
            shm += length;

            memcpy(shm, &start_param->start_param.vod_play_param.vod_vendor_params.vod_vsp.ip_huawei.service_heartbeat_interval, IPCUtil_SizeofUint16());
            shm += IPCUtil_SizeofUint16();

            length = strlen((const char *)start_param->start_param.vod_play_param.vod_vendor_params.vod_vsp.ip_huawei.http_cookie) + 1;
            memcpy(shm, &length, IPCUtil_SizeofUint16());
            shm += IPCUtil_SizeofUint16();
            memcpy(shm, start_param->start_param.vod_play_param.vod_vendor_params.vod_vsp.ip_huawei.http_cookie, length - 1);
            shm[length - 1] = '\0';
            shm += length;
            break;

        case VOD_VENDOR_TYPE_SEACHANGE:
            memcpy(shm, &start_param->start_param.vod_play_param.vod_vendor_params.vod_vsp.seachange.stb_serial_no, IPCUtil_SizeofUint32());
            shm += IPCUtil_SizeofUint32();

            length = strlen((const char *)start_param->start_param.vod_play_param.vod_vendor_params.vod_vsp.seachange.gateway_mac_address) + 1;
            memcpy(shm, &length, IPCUtil_SizeofUint16());
            shm += IPCUtil_SizeofUint16();
            memcpy(shm, start_param->start_param.vod_play_param.vod_vendor_params.vod_vsp.seachange.gateway_mac_address, length - 1);
            shm[length - 1] = '\0';
            shm += length;
            break;

        default:
            stat = SERIALIZE_FAILURE; /* This case will never hit. Undefined is return as ERROR in GetVodPlayParamLength */
            break;
    }

    memcpy(shm, &start_param->start_param.vod_play_param.vod_service_group_id, IPCUtil_SizeofUint32());
    shm += IPCUtil_SizeofUint32();

    memcpy(shm, &start_param->start_param.vod_play_param.sgd_force_acq, IPCUtil_SizeofUint8());
    shm += IPCUtil_SizeofUint8();

    memcpy(shm, &start_param->start_param.vod_play_param.asset_flags, IPCUtil_SizeofUint32());
    shm += IPCUtil_SizeofUint32();

    memcpy(shm, &start_param->start_param.vod_play_param.content_duration, IPCUtil_SizeofUint32());
    shm += IPCUtil_SizeofUint32();

    /* Exclude NULL */
    memcpy(shm, &start_param->start_param.vod_play_param.vod_serv_url_ex.vod_server_url_length, IPCUtil_SizeofUint16());
    shm += IPCUtil_SizeofUint16();

    memcpy(shm, start_param->start_param.vod_play_param.vod_serv_url_ex.vod_server_url,
            start_param->start_param.vod_play_param.vod_serv_url_ex.vod_server_url_length + 1); /* Add NULL */

    return stat;
}

static STATUS GetVodPlayParamLength(_in_ uint32_t *in_msg, _in_ MEDIAPLAYER_START_PARAM *start_param)
{
    STATUS status = OK;
    USHORT size = IPCUtil_SizeofUint16(); /* Serialize string size */

    /* static size will be allocated initially using sizeof(MEDIAPLAYER_START_PARAM) */
    switch(start_param->start_param.vod_play_param.vod_vendor_params.vendor_type)
    {
        case CABLE_VOD_VENDOR_TYPE_HUAWEI:
            *in_msg += (strlen((const char *)start_param->start_param.vod_play_param.vod_vendor_params.vod_vsp.cab_huawei.service_heartbeat_url) + 1 + size);
            *in_msg += (strlen((const char *)start_param->start_param.vod_play_param.vod_vendor_params.vod_vsp.cab_huawei.vod_qam_ip_addr) + 1 + size);
            *in_msg += (strlen((const char *)start_param->start_param.vod_play_param.vod_vendor_params.vod_vsp.cab_huawei.vod_qam_ip_port_range) + 1 + size);
            *in_msg += (strlen((const char *)start_param->start_param.vod_play_param.vod_vendor_params.vod_vsp.cab_huawei.http_cookie) + 1 + size);
            break;
        case IP_VOD_VENDOR_TYPE_HUAWEI:
            *in_msg += (strlen((const char *)start_param->start_param.vod_play_param.vod_vendor_params.vod_vsp.ip_huawei.service_heartbeat_url) + 1 + size);
            *in_msg += (strlen((const char *)start_param->start_param.vod_play_param.vod_vendor_params.vod_vsp.ip_huawei.http_cookie) + 1 + size);
            break;
        case VOD_VENDOR_TYPE_SEACHANGE:
            *in_msg += (strlen((const char *)start_param->start_param.vod_play_param.vod_vendor_params.vod_vsp.seachange.gateway_mac_address) + 1 + size);
            break;
        default:
            status = ERROR;
            break;
    }

    *in_msg += (start_param->start_param.vod_play_param.vod_serv_url_ex.vod_server_url_length + 1);

    return status;
}

STATUS  ENGAPIMEDIAPLAYERCatchUpWithLive(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,  _out_ XULONG * conflict_handle)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t status     = ERROR;
    const uint8_t *args = NULL;

    if ((session_handle == INVALID_PLAYER_SESSION_HANDLE) || (conflict_handle == NULL))
    {
        goto Exit;
    }

    if (MEMMAN_API_STATUS_OK != IPCUtil_AllocateMessage(&msg, sizeof(session_handle), sizeof(ULONG)))
    {
        goto Exit;
    }

    stat = IPCUtil_SerializeUint32(&msg, session_handle);

    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_XTV_CATCHUP_WITH_LIVE;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeSerializeData(args, (uint8_t *)conflict_handle, sizeof(XLONG));
        }
        EPGE_DBG(("ENGAPIMEDIAPLAYERCatchUpWithLive() Out::status[%d]", status));
    }

    IPCUtil_FreeMessage(&msg);
    Exit:

    return status;
}

#ifdef FEATURE_ANALYTICS_LOGGER
STATUS ENGAPIMEDIAPLAYERSetStreamingSessionObject(_in_ STREAMING_SESSION_INFO *streaming_session_info)
{

    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t status     = ERROR;
    uint32_t msg_len    = 0;

    if (NULL != streaming_session_info->session_id)
    {
        msg_len += MEDIAPLAYER_MAX_BLOB_LENGTH;
        msg_len += MEDIAPLAYER_MAX_URL_LENGTH;
        msg_len += MEDIAPLAYER_MAX_CONTENT_TYPE_LENGTH;
        msg_len += MEDIAPLAYER_MAX_URL_LENGTH;
        msg_len += MEDIAPLAYER_MAX_CHANNEL_NAME_LENGTH;
        msg_len += MEDIAPLAYER_MAX_EVENT_NAME_LENGTH;

        if (MEMMAN_API_STATUS_OK != IPCUtil_AllocateMessage(&msg, msg_len, 0))
        {
            goto Exit;
        }

        stat = IPCUtil_SerializeData(&msg, (uint8_t *)streaming_session_info->session_id,
                                                                           MEDIAPLAYER_MAX_BLOB_LENGTH);
        stat |= IPCUtil_SerializeData(&msg, (uint8_t *)streaming_session_info->content_type,
                                                                           MEDIAPLAYER_MAX_CONTENT_TYPE_LENGTH);
        stat |= IPCUtil_SerializeData(&msg, (uint8_t *)streaming_session_info->content_id,
                                                                           MEDIAPLAYER_MAX_URL_LENGTH);
        stat |= IPCUtil_SerializeData(&msg, (uint8_t *)streaming_session_info->url,
                                                                           MEDIAPLAYER_MAX_URL_LENGTH);
        stat |= IPCUtil_SerializeData(&msg, (uint8_t *)streaming_session_info->channel_name,
                                                                           MEDIAPLAYER_MAX_CHANNEL_NAME_LENGTH);
        stat |= IPCUtil_SerializeData(&msg, (uint8_t *)streaming_session_info->event_name,
                                                                           MEDIAPLAYER_MAX_EVENT_NAME_LENGTH);


        if (SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_MP_SET_STREAMING_SESSION_ID;
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        }

        EPGE_DBG(("Out::status[%d] ", status));
        IPCUtil_FreeMessage(&msg);
    }

    Exit:

    return status;

}

STATUS ENGAPIMEDIAPLAYERSetPlaybackFailureReason(
                                _in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                _in_ const char *failure_reason)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t status     = ERROR;
    uint32_t msg_len    = 0;

     if ((session_handle != INVALID_PLAYER_SESSION_HANDLE)
          && (NULL != failure_reason))
     {
         msg_len = sizeof(MEDIAPLAYER_SESSION_HANDLE);
         msg_len += MEDIAPLAYER_MAX_ERROR_STR_LEN;

         IPCUtil_AllocateMessage(&msg, msg_len, 0);
         stat = IPCUtil_SerializeUint32(&msg, session_handle);
         stat |= IPCUtil_SerializeData(&msg, (uint8_t *)failure_reason,
                                             MEDIAPLAYER_MAX_ERROR_STR_LEN);
         if (SERIALIZE_OK == stat)
         {
             *(msg.msg_id) = EPGE_RPC_FUNC_ID_MP_SET_PLAYBACK_FAILURE_REASON;
             status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
         }

         EPGE_DBG(("Out::status[%d] ", status));
         IPCUtil_FreeMessage(&msg);
     }
     return status;
}

#endif

STATUS ENGAPIMEDIAPLAYERReleaseAudioResources(void)
{
    IPCUtil_Message msg = {0};
    uint32_t status = ERROR;

    EPGE_DBG(("ENGAPIMEDIAPLAYERReleaseAudioResources"));

    IPCUtil_AllocateMessage(&msg, 0, 0);

    *(msg.msg_id) = EPGE_RPC_FUNC_ID_RELEASE_AUDIO_RESOURCES;

    status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

    if (OK != status)
    {
        EPGE_ERROR_DBG(("ENGAPIMEDIAPLAYERReleaseAudioResources: IPC SendSyncMse Failed status[%d]", status));
    }

    EPGE_DBG(("ENGAPIMEDIAPLAYERReleaseAudioResources"));
    IPCUtil_FreeMessage(&msg);

    return status;
}

STATUS ENGAPIMEDIAPLAYERReacquireAudioResources(void)
{
    IPCUtil_Message msg = {0};
    uint32_t status = ERROR;

    EPGE_DBG(("ENGAPIMEDIAPLAYERReacquireAudioResources"));

    IPCUtil_AllocateMessage(&msg, 0, 0);

    *(msg.msg_id) = EPGE_RPC_FUNC_ID_REACQUIRE_AUDIO_RESOURCES;

    status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

    if (OK != status)
    {
        EPGE_ERROR_DBG(("ENGAPIMEDIAPLAYERReacquireAudioResources: IPC SendSyncMse Failed status[%d]", status));
    }

    EPGE_DBG(("ENGAPIMEDIAPLAYERReacquireAudioResources"));
    IPCUtil_FreeMessage(&msg);

    return status;
}


STATUS ENGAPIMEDIAPLAYERGetAudioResourcesReleaseStatus(BOOLEAN *is_released)
{
    uint32_t    status      = ERROR;
    IPCUtil_Message msg     = {0};
    uint32_t    out_len     = 0u;
    const uint8_t   *args   = NULL;
    SYSTEM_STATUS   stat    = SERIALIZE_FAILURE;

    if (NULL != is_released)
    {
        out_len += sizeof(BOOLEAN);
        IPCUtil_AllocateMessage(&msg, sizeof(BOOLEAN), out_len);
        stat = IPCUtil_SerializeString(&msg, is_released);

        if (SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_AUDIO_RESOURCES_RELEASE_STATUS;
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
            if (OK != status)
            {
                EPGE_DBG(("ENGAPIMEDIAPLAYERGetAudioResourcesReleaseStatus: APPENGRPCCLIENT_SendMsgToServer: status[%d]", status));
            }
        }
        else
        {
            EPGE_DBG(("ENGAPIMEDIAPLAYERGetAudioResourcesReleaseStatus: SERIALIZE_Failed value[%d]", stat));
        }

        /* Need to process data even during status error */
        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeSerializeData(args, (uint8_t *)is_released, sizeof(BOOLEAN));
        IPCUtil_FreeMessage(&msg);
        EPGE_DBG(("ENGAPIMEDIAPLAYERGetAudioResourcesReleaseStatus: is_released[%d]", *is_released));
    }
    EPGE_DBG(("ENGAPIMEDIAPLAYERGetAudioResourcesReleaseStatus: status[%d]", status));
    return status;
}

STATUS ENGAPIMEDIAPLAYERPlayPcmData(_in_ PCM_DATA *pcmdata)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t status     = ERROR;
    uint32_t out_msg    = 0;
    uint32_t in_msg     = 0;
    UBYTE*   shm_data   = NULL;
    UBYTE   shm_key [APPENGRPC_SHARED_MEM_KEY_SIZE] = {0};
    ULONG shm_length;

    EPGE_DBG(("Entering ENGAPIMEDIAPLAYERPlayPcmData"));

    if (NULL != pcmdata)
    {
        shm_length = pcmdata->length;
        in_msg += IPCUtil_SizeofUint16 ( ); /* sample size */
        in_msg += IPCUtil_SizeofUint16 ( ); /* sample rate */
        in_msg += IPCUtil_SizeofUint16 ( ); /* number of channels */
        in_msg += IPCUtil_SizeofUint32( );  /* length */

        status = IPCUtil_AllocateMessage ( &msg, in_msg, out_msg );
        if ( MEMMAN_API_STATUS_OK == status )
        {
            IPCUtil_SerializeUint16(&msg, pcmdata->sample_size);
            IPCUtil_SerializeUint16(&msg, pcmdata->sample_rate);
            IPCUtil_SerializeUint16(&msg, pcmdata->channels);
            IPCUtil_SerializeUint32(&msg, pcmdata->length);

            APPENGRPC_SHARED_MEM_KEY_CREATE(shm_key, EPGE_RPC_FUNC_ID_PLAY_PCM_DATA, 0);
            shm_data = (UBYTE*)APPENGRPC_AllocSharedMemory((const UBYTE *)shm_key, (ULONG)shm_length);

            if ( shm_data != NULL )
            {
                EPGE_DBG( ( "Shared memory allocation success") );
#ifdef SAFEC_LIB_SUPPORT
                memcpy_s ( shm_data, shm_length, pcmdata->pcm_buffer, pcmdata->length );
#else
                memcpy ( shm_data, pcmdata->pcm_buffer, pcmdata->length );
#endif /* SAFEC_LIB_SUPPORT */

                /*msync data to shm*/
                EPGE_DBG( ( "Shared memory flushing..") );
                APPENGRPC_FlushSharedMemory ( shm_data, shm_length );
                *(msg.msg_id) = EPGE_RPC_FUNC_ID_PLAY_PCM_DATA;
                status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
                EPGE_DBG( ( "PCM play sync msg returned...") );
                APPENGRPC_FreeSharedMemory((const UBYTE *)shm_key);
                IPCUtil_FreeMessage(&msg);
            }
            else
            {
                EPGE_ERROR_DBG(( "Shared memory allocation failed for size: ", shm_length));
                IPCUtil_FreeMessage(&msg);
            }

            EPGE_DBG(("Out::Testing in_msg[%d] content[%02x %02x %02x %02x %02x %02x] sample size %d sample rate %d channel %d shm_data[0x%x] ",
                in_msg, pcmdata->pcm_buffer[0], pcmdata->pcm_buffer[1], pcmdata->pcm_buffer[2],
                pcmdata->pcm_buffer[shm_length-3], pcmdata->pcm_buffer[shm_length-2], pcmdata->pcm_buffer[shm_length-1], pcmdata->sample_size,pcmdata->sample_rate, pcmdata->channels, shm_data));
          }
          else
          {
              EPGE_ERROR_DBG(( "IPCUtil_Allocate failed for size %d", in_msg));
          }
    }
    EPGE_DBG(("Exiting ENGAPIMEDIAPLAYERPlayPcmData"));
    return status;
}

STATUS ENGAPIMEDIAPLAYERStopPcmPlay(void)
{
    IPCUtil_Message msg = {0};
    STATUS status       = ERROR;
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;

    status = IPCUtil_AllocateMessage(&msg, sizeof(IPCUtil_SizeofUint32()), 0);
    if ( MEMMAN_API_STATUS_OK == status )
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_STOP_PCM_PLAY;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        IPCUtil_FreeMessage(&msg);
    }

    return status;
}

