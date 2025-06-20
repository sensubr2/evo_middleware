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
#include "appengrpcserver.h"
#include "mediaplayerserver.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
#else
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
#endif

#define INVALID_IPC_CLIENT_VERSION 0xFFFF

typedef struct _MEDIAPLAYER_CONNECTED_CLIENT_LIST
{
    IPC_Client_Version ipc_client_version;
    MEDIAPLAYER_CLIENT_HANDLE player_client_handle;
    uint32_t in_use;/* 0 - currently in use; 1 - slot is free */
}MEDIAPLAYER_CONNECTED_CLIENT_LIST;

static MEDIAPLAYER_CONNECTED_CLIENT_LIST f_mediaplayer_client_list[MAX_MEDIAPLAYER_CLIENTS] = {{0}};
static STATUS AddPlayerClientHandleToList(IPC_Client_Version ipc_client_version, MEDIAPLAYER_CLIENT_HANDLE player_client_handle);
static void RemovePlayerClientHandleFromList(IPC_Client_Version ipc_client_version);
static IPC_Client_Version GetIPCCompVersionForGivenHandle(MEDIAPLAYER_CLIENT_HANDLE handle);

/**************************** Static Declarations **************************/

static STATUS DeserializeVodPlayParam(const uint8_t *arg, MEDIAPLAYER_VOD_PARAM *vod_play_param);

static void FreeVodPlayParam(MEDIAPLAYER_VOD_PARAM *vod_play_param);

static void MEDIAPLAYERSERVER_CallbackFunc(MEDIAPLAYER_CLIENT_HANDLE handle,
                                           MEDIAPLAYER_NOTIFY_PAYLOAD *payload);

/******************************** Definitions ******************************/

SYSTEM_STATUS ENGAPIMEDIAPLAYERRegisterClient_Stub(BOOLEAN reg,
                                                   uint8_t *pl,
                                                   uint32_t pl_sz,
                                                   IPCUtil_Message *msg)
{
    MEDIAPLAYER_CLIENT_HANDLE client_handle = INVALID_PLAYER_CLIENT_HANDLE;
    char client_name[MAX_CLIENT_NAME_LENGTH]= {0};
    SYSTEM_STATUS stat                      = SERIALIZE_FAILURE;
    STATUS status                           = ERROR;
    uint32_t msg_len                        = 0;
    IPC_Client_Version ipc_client_version = INVALID_IPC_CLIENT_VERSION;

    EPGE_DBG(("ENGAPIMEDIAPLAYERRegisterClient_stub"));

    if (reg == TRUE)
    {
        pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)client_name, MAX_CLIENT_NAME_LENGTH);

        status = ENGAPIMEDIAPLAYERRegisterClient((char *)client_name,
                                                 MEDIAPLAYERSERVER_CallbackFunc,
                                                 &client_handle);
        if (OK == status)
        {
            msg_len += IPCUtil_SizeofUint32();
            msg_len += sizeof(MEDIAPLAYER_CLIENT_HANDLE);

            IPCUtil_AllocateMessage(msg, msg_len, 0);
            stat = IPCUtil_SerializeUint32(msg, status);
            stat |= IPCUtil_SerializeUint32(msg, client_handle);
            EPGE_DBG(("ENGAPIMEDIAPLAYERRegisterClient_stub:stat[%d] client_handle[%0x]", stat, client_handle));
            pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&ipc_client_version);
            // Add ipc client handle and client handle into the list
            status = AddPlayerClientHandleToList(ipc_client_version, client_handle);
        }
        else
        {
            APPENGRPC_FillReturnStatus(msg, status);
        }
        EPGE_DBG(("ENGAPIMEDIAPLAYERRegisterClient_stub: Register Handler"));
    }
    else
    {
        pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&client_handle);
        status = ENGAPIMEDIAPLAYERDeRegisterClient(client_handle);
        pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&ipc_client_version);
        // Remove ipc client handle from the list
        RemovePlayerClientHandleFromList(ipc_client_version);

        APPENGRPC_FillReturnStatus(msg, status);
        EPGE_DBG(("ENGAPIMEDIAPLAYERRegisterClient_stub:Remove Registered Handler"));
    }

    EPGE_DBG(("ENGAPINetworkSearchRegisterSearchHandler_stub Exit"));
    return status;
}


SYSTEM_STATUS ENGAPIMEDIAPLAYERGetContextInfoList_Stub(uint32_t msg_id,
                                                     uint8_t *pl,
                                                     uint32_t pl_sz,
                                                     IPCUtil_Message *msg)
{
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    STATUS  api_status  = ERROR;
    uint32_t msg_len    = 0;
    USHORT no_contexts  = 0;
    MEDIAPLAYER_CONTEXT_INFO context_info_list[EPGE_MAX_NUMBER_OF_CONTEXTS] = {0};

    api_status = ENGAPIMEDIAPLAYERGetContextInfoList(context_info_list, &no_contexts);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(MEDIAPLAYER_CONTEXT_INFO) * EPGE_MAX_NUMBER_OF_CONTEXTS;
    msg_len += IPCUtil_SizeofUint16();

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    /* serialize the parameters into the serialized message object */
    stat = IPCUtil_SerializeUint32(msg, api_status);
    stat |= IPCUtil_SerializeData(msg, (uint8_t *)context_info_list, sizeof(MEDIAPLAYER_CONTEXT_INFO) * EPGE_MAX_NUMBER_OF_CONTEXTS);
    stat |= IPCUtil_SerializeUint16(msg, no_contexts);

    return stat;
}

SYSTEM_STATUS ENGAPIMEDIAPLAYER_GetProvisioningData_Stub(
          uint32_t msg_id, uint8_t * pl, uint32_t pl_sz, IPCUtil_Message * msg)
{
    STATUS api_status   = ERROR;
    const uint8_t *args = pl;
    uint32_t provisioning_request_length;
    uint8_t *provisioning_request_data;
    uint32_t provisioning_response_data_length;
    uint32_t max_provisioning_response_data_length;
    uint8_t *provisioning_response_data;
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;

    UBYTE* shm_data = NULL;
    UBYTE shm_key [ APPENGRPC_SHARED_MEM_KEY_SIZE ] = { 0 };
    ULONG shm_datain_offset = 0,
          shm_dataout_offset = 0, shm_length = 0;

    EPGE_DBG(("ENGAPIMEDIAPLAYER_GetProvisioningData_Stub"));

    args = IPCUtil_DeserializeUint32(args, (uint32_t *)&provisioning_request_length);
    args = IPCUtil_DeserializeUint32(args, (uint32_t *)&max_provisioning_response_data_length);
    provisioning_request_data = (uint8_t *) APIMalloc(provisioning_request_length+1);
    if (provisioning_request_data != NULL)
    {

        shm_length = provisioning_request_length + max_provisioning_response_data_length;
        shm_dataout_offset = provisioning_request_length;
        APPENGRPC_SHARED_MEM_KEY_CREATE(
                                         shm_key,
                                         EPGE_RPC_FUNC_ID_GET_PROVISIONING_DATA, 0 );

        shm_data = ( UBYTE* ) APPENGRPC_MapSharedMemory (
                ( const UBYTE * ) shm_key, ( ULONG ) ( shm_length ) );

        if ( shm_data != NULL)
        {
#ifdef SAFEC_LIB_SUPPORT
            memcpy_s ( provisioning_request_data, shm_length, shm_data, provisioning_request_length );
#else
            memcpy ( provisioning_request_data, shm_data, provisioning_request_length );
#endif /* SAFEC_LIB_SUPPORT */
            provisioning_request_data[provisioning_request_length] = '\0';
            provisioning_response_data = shm_data + shm_dataout_offset;

            provisioning_response_data_length = max_provisioning_response_data_length;
            api_status = ENGAPIMEDIAPLAYER_GetProvisioningData(
                                    provisioning_request_data,
                                    provisioning_request_length,
                                    provisioning_response_data,
                                    &provisioning_response_data_length);

            msg_len = IPCUtil_SizeofUint32(); /* api status */
            msg_len += IPCUtil_SizeofUint32(); /* actual provision response length */

            status = IPCUtil_AllocateMessage ( msg, msg_len, 0 );
            if ( MEMMAN_API_STATUS_OK == status )
            {
                status = IPCUtil_SerializeUint32 ( msg, api_status );
                status = IPCUtil_SerializeUint32 ( msg, provisioning_response_data_length );

                if ( provisioning_response_data_length > 0)
                {
                    APPENGRPC_FlushSharedMemory ( shm_data, shm_length );
                }
            }
            else
            {
                EPGE_DBG(("ENGAPIMEDIAPLAYER_GetProvisioningData_Stub IPC malloc failed!!"));
                status = APPENGRPC_FillReturnStatus ( msg, ERROR );
            }
            APPENGRPC_UnmapSharedMemory ( shm_key );
        }
    }

    /* Free allocated memory */
    if(provisioning_request_data != NULL)
    {
        APIFree(provisioning_request_data);
        provisioning_request_data = NULL;
    }

    EPGE_DBG(("ENGAPIMEDIAPLAYER_GetProvisioningData_Stub Exit"));
    return SERIALIZE_OK;
}

SYSTEM_STATUS ENGAPIMEDIAPLAYERStartPlay_Stub(uint32_t msg_id,
                                        uint8_t *pl,
                                        uint32_t pl_sz,
                                        IPCUtil_Message *msg)
{
    MEDIAPLAYER_SESSION_HANDLE session_handle = INVALID_PLAYER_SESSION_HANDLE;
    MEDIAPLAYER_PLAY_REQUEST request_state = MEDIAPLAYER_PLAY_REQUEST_NONE;
    MEDIAPLAYER_START_PARAM start_param = {{0},0};
#ifdef FEATURE_CMAF_2_0
    MEDIAPLAYER_CLIENT_HANDLE client_handle=INVALID_PLAYER_CLIENT_HANDLE;
#endif
    uint32_t status     = OK;
    uint32_t msg_len    = 0;
    const uint8_t *arg  = pl;
    UBYTE *shm_data     = NULL;
    UBYTE shm_key [APPENGRPC_SHARED_MEM_KEY_SIZE] = {0};
    ULONG unique_key    = 0;
    USHORT size = 0;
    uint8_t force_tune = 0;
#ifdef FEATURE_MULTIDRM_SUPPORT
    USHORT token_size=0;
    USHORT asset_id_size=0;
    USHORT tpCp_blob_size=0;
    USHORT tp_tok_size  = 0;
#endif //FEATURE_MULTIDRM_SUPPORT
    arg = IPCUtil_DeserializeUint32(arg, (uint32_t *)&unique_key);
    arg = IPCUtil_DeserializeUint32(arg, &msg_len);

    APPENGRPC_SHARED_MEM_KEY_CREATE(shm_key, EPGE_RPC_FUNC_ID_MP_START_PLAY, (unsigned int)unique_key);
    shm_data = (UBYTE*)APPENGRPC_MapSharedMemory(shm_key, msg_len);

    EPGE_DBG(("Out::msg_len[%d] shm_data[0x%x]", msg_len, shm_data));

    if (shm_data != NULL)
    {
        arg = shm_data;

        memcpy(&size, arg, IPCUtil_SizeofUint16());
        arg += IPCUtil_SizeofUint16();
        memcpy(&start_param.content_id, arg, size);
        arg += size;

        memcpy(&start_param.context_id, arg, IPCUtil_SizeofUint16());
        arg += IPCUtil_SizeofUint16();

        memcpy(&start_param.param_type, arg, IPCUtil_SizeofUint32());
        arg += IPCUtil_SizeofUint32();

        EPGE_DBG(("Out::content[%s] context_id[%d] type[%u]", start_param.content_id, start_param.context_id, start_param.param_type));

    if (MEDIAPLAYER_CONFIG_PARAM_TYPE_TUNE == start_param.param_type)
    {
            memcpy(&force_tune, arg, IPCUtil_SizeofUint8());
            start_param.start_param.tune_param.force_tune = force_tune;
            arg += IPCUtil_SizeofUint8();
    }
    else if (MEDIAPLAYER_CONFIG_PARAM_TYPE_PLAY == start_param.param_type)
    {
            memcpy(&start_param.start_param.play_control_param, arg, sizeof(MEDIAPLAYER_PLAY_PARAM));
            arg += sizeof(MEDIAPLAYER_PLAY_PARAM);

#ifdef FEATURE_MULTIDRM_SUPPORT
            /* Reading Content Source from Shared Memory to Structure */
            memcpy(&start_param.mp_drm_info.content_source, arg, IPCUtil_SizeofUint32());
            arg += IPCUtil_SizeofUint32();

            EPGE_DBG(("Server:: content_source[%d]", start_param.mp_drm_info.content_source));
            if(start_param.mp_drm_info.content_source == CONTENT_SOURCE_SYNAMEDIA)
            {
                /* 1A. Reading Asset length from Shared Memory to Structure */
                memcpy(&start_param.mp_drm_info.asset_id_len, arg, IPCUtil_SizeofUint32());
                arg += IPCUtil_SizeofUint32();
                /* 1B. Reading Asset ID from Shared Memory to Structure */
                if(start_param.mp_drm_info.asset_id_len!=0)
                {
                    asset_id_size=IPCUtil_SizeofUint8()*start_param.mp_drm_info.asset_id_len;

                    start_param.mp_drm_info.asset_id =(char *)APIMalloc(asset_id_size);
                    if(start_param.mp_drm_info.asset_id != NULL)
                    {
                        memset(start_param.mp_drm_info.asset_id, 0, asset_id_size);
                        memcpy(start_param.mp_drm_info.asset_id, arg, asset_id_size);
                        arg += asset_id_size;
                    }
                    else
                    {
                        status = ERROR;
                        EPGE_ERROR_DBG(("Out::Asset ID memory allocation failed."));
                    }
                }

                /* 2A. Reading Token length from Shared Memory to Structure */
                memcpy(&start_param.mp_drm_info.token_id_len, arg, IPCUtil_SizeofUint32());
                arg += IPCUtil_SizeofUint32();
                /* 2B. Reading Token ID from Shared Memory to Structure */
                if(start_param.mp_drm_info.token_id_len!=0)
                {
                    token_size=IPCUtil_SizeofUint8()*start_param.mp_drm_info.token_id_len;

                    start_param.mp_drm_info.token_id=(char *)APIMalloc(token_size);
                    if(start_param.mp_drm_info.token_id != NULL)
                    {
                        memset(start_param.mp_drm_info.token_id, 0, token_size);
                        memcpy(start_param.mp_drm_info.token_id, arg, token_size);
                        arg += token_size;
                    }
                    else
                    {
                        status = ERROR;
                        EPGE_ERROR_DBG(("Out::TOKEN ID memory allocation failed."));
                    }
                }

                /* 3. Reading Content Type from Shared Memory to Structure */
                memcpy(&start_param.mp_drm_info.content_type, arg, IPCUtil_SizeofUint32());
                arg += IPCUtil_SizeofUint32();
            }
            else if(start_param.mp_drm_info.content_source == CONTENT_SOURCE_THIRD_PARTY)
            {
                /* 1A. Reading third party CpBlob length from Shared Memory to Structure */
                memcpy(&start_param.mp_drm_info.tp_cp_blob_len, arg, IPCUtil_SizeofUint32());
                arg += IPCUtil_SizeofUint32();
                /* 1B. Reading third party CpBlob data from Shared Memory to Structure */
                if(start_param.mp_drm_info.tp_cp_blob_len!=0)
                {
                    tpCp_blob_size=IPCUtil_SizeofUint8()*start_param.mp_drm_info.tp_cp_blob_len;

                    start_param.mp_drm_info.tp_cp_blob =(char *)APIMalloc(tpCp_blob_size);
                    if(start_param.mp_drm_info.tp_cp_blob != NULL)
                    {
                        memset(start_param.mp_drm_info.tp_cp_blob, 0, tpCp_blob_size);
                        memcpy(start_param.mp_drm_info.tp_cp_blob, arg, tpCp_blob_size);
                        arg += tpCp_blob_size;
                    }
                    else
                    {
                        status = ERROR;
                        EPGE_ERROR_DBG(("Out::Third party CpBlob memory allocation failed."));
                    }
                }
                EPGE_DBG(("tp_cp_blob_len[%d]",start_param.mp_drm_info.tp_cp_blob_len));

                /* 2A. Reading third party tokens length from Shared Memory to Structure */
                memcpy(&start_param.mp_drm_info.tp_token_len, arg, IPCUtil_SizeofUint32());
                arg += IPCUtil_SizeofUint32();

                /* 2B. Reading third party tokens from Shared Memory to Structure */
                if(start_param.mp_drm_info.tp_token_len!=0)
                {
                    tp_tok_size=IPCUtil_SizeofUint8()*start_param.mp_drm_info.tp_token_len;

                    start_param.mp_drm_info.tp_tokens =(char *)APIMalloc(tp_tok_size);
                    if(start_param.mp_drm_info.tp_tokens != NULL)
                    {
                        memset(start_param.mp_drm_info.tp_tokens, 0, tp_tok_size);
                        memcpy(start_param.mp_drm_info.tp_tokens, arg, tp_tok_size);
                        arg += tp_tok_size;
                    }
                    else
                    {
                        status = ERROR;
                        EPGE_ERROR_DBG(("Out::Third party tokens memory allocation failed."));
                    }
                }
                EPGE_DBG(("tp_token_len[%d]",start_param.mp_drm_info.tp_token_len));
            }
#endif //FEATURE_MULTIDRM_SUPPORT
    }
    else if (MEDIAPLAYER_CONFIG_PARAM_TYPE_VOD == start_param.param_type)
    {
        DeserializeVodPlayParam(arg, &start_param.start_param.vod_play_param);
    }

        if(OK == status)
        {
#ifdef FEATURE_CMAF_2_0
    memcpy(&client_handle, arg, sizeof(MEDIAPLAYER_CLIENT_HANDLE));
    arg += sizeof(MEDIAPLAYER_CLIENT_HANDLE);

    status = ENGAPIMEDIAPLAYERStartPlay(&start_param, client_handle, &session_handle, &request_state);
#else
    status = ENGAPIMEDIAPLAYERStartPlay(&start_param, &session_handle, &request_state);
#endif
        }

#ifdef FEATURE_MULTIDRM_SUPPORT
        if (MEDIAPLAYER_CONFIG_PARAM_TYPE_PLAY== start_param.param_type)
        {
            if (start_param.mp_drm_info.asset_id != NULL)
            {
                APIFree(start_param.mp_drm_info.asset_id);
                start_param.mp_drm_info.asset_id = NULL;
            }

            if(start_param.mp_drm_info.token_id != NULL)
            {
                APIFree(start_param.mp_drm_info.token_id);
                start_param.mp_drm_info.token_id = NULL;
            }

            if(start_param.mp_drm_info.tp_cp_blob != NULL)
            {
                APIFree(start_param.mp_drm_info.tp_cp_blob);
                start_param.mp_drm_info.tp_cp_blob = NULL;
            }

            if(start_param.mp_drm_info.tp_tokens != NULL)
            {
                APIFree(start_param.mp_drm_info.tp_tokens);
                start_param.mp_drm_info.tp_tokens = NULL;
            }
        }
#endif //FEATURE_MULTIDRM_SUPPORT

    if (MEDIAPLAYER_CONFIG_PARAM_TYPE_VOD == start_param.param_type)
    {
        FreeVodPlayParam(&start_param.start_param.vod_play_param);
    }

        APPENGRPC_UnmapSharedMemory(shm_key);
    }

    msg_len = IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, status);
    status |= IPCUtil_SerializeInt32(msg, session_handle);
    status |= IPCUtil_SerializeInt32(msg, request_state);

    return status;
}

SYSTEM_STATUS ENGAPIMEDIAPLAYERStopPlay_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    MEDIAPLAYER_SESSION_HANDLE session_handle = INVALID_PLAYER_SESSION_HANDLE;
    STATUS api_status   = ERROR;
    const uint8_t *args = pl;

    args = IPCUtil_DeserializeUint32(args, (uint32_t *)&session_handle);

    EPGE_DBG(("ENGAPIMEDIAPLAYERStopPlay_Stub"));

    api_status = ENGAPIMEDIAPLAYERStopPlay(session_handle);

    APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("ENGAPIMEDIAPLAYERStopPlay_Stub Exit"));
    return SERIALIZE_OK;
}

SYSTEM_STATUS ENGAPIMEDIAPLAYERSetSpeed_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    MEDIAPLAYER_SESSION_HANDLE session_handle = INVALID_PLAYER_SESSION_HANDLE;
    STATUS api_status   = ERROR;
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    const uint8_t *args = pl;
    LONG speed          = 0;
    uint32_t msg_len    = 0u;
    MEDIAPLAYER_REQUEST_STATUS req_status = MEDIAPLAYER_REQUEST_STATUS_ERROR;
#ifdef ENABLE_LP64_SUPPORT
	int32_t speed1 = 0;
#endif

    args = IPCUtil_DeserializeUint32(args, (uint32_t *)&session_handle);
#ifdef ENABLE_LP64_SUPPORT
    args = IPCUtil_DeserializeInt32(args, &speed1);
	speed = (LONG)speed1;
#else
    args = IPCUtil_DeserializeInt32(args, (int32_t *)&speed);
#endif

    EPGE_DBG(("ENGAPIMEDIAPLAYERSetSpeed_Stub"));

    api_status = ENGAPIMEDIAPLAYERSetSpeed(session_handle, speed, &req_status);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofInt32();
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint32(msg, req_status);

    EPGE_DBG(("ENGAPIMEDIAPLAYERSetSpeed_Stub Exit"));
    return SERIALIZE_OK;
}


SYSTEM_STATUS ENGAPIMEDIAPLAYERSetPosition_Stub(uint32_t msg_id, uint8_t * pl, uint32_t pl_sz, IPCUtil_Message * msg)
{
    MEDIAPLAYER_SESSION_HANDLE session_handle = INVALID_PLAYER_SESSION_HANDLE;
    MEDIAPLAYER_OFFSET origin = XPOSITION_OFFSET_START;
    STATUS api_status   = ERROR;
    const uint8_t *args = pl;
    LONG position       = 0;

    args = IPCUtil_DeserializeUint32(args, (uint32_t *)&session_handle);
    args = IPCUtil_DeserializeUint32(args, &origin);
    args = IPCUtil_DeserializeInt32(args, (int32_t *)&position);

    EPGE_DBG(("ENGAPIMEDIAPLAYERSetPosition_Stub"));

    api_status = ENGAPIMEDIAPLAYERSetPosition(session_handle, origin, position);

    APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("ENGAPIMEDIAPLAYERSetPosition_Stub Exit"));
    return SERIALIZE_OK;
}


SYSTEM_STATUS ENGAPIMEDIAPLAYERGetSpeed_Stub(uint32_t msg_id, uint8_t * pl, uint32_t pl_sz, IPCUtil_Message * msg)
{
    MEDIAPLAYER_SESSION_HANDLE session_handle = INVALID_PLAYER_SESSION_HANDLE;
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    STATUS api_status   = ERROR;
    LONG speed          = 0;

    EPGE_DBG((" ENGAPIMEDIAPLAYERGetSpeed_Stub : START"));

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&session_handle);

    api_status = ENGAPIMEDIAPLAYERGetSpeed(session_handle, &speed);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofInt32();
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeInt32(msg, speed);

    EPGE_DBG((" ENGAPIMEDIAPLAYERGetSpeed_Stub : END"));
    return status;
}


SYSTEM_STATUS ENGAPIMEDIAPLAYERGetPosition_Stub(uint32_t msg_id, uint8_t * pl, uint32_t pl_sz, IPCUtil_Message * msg)
{
    MEDIAPLAYER_SESSION_HANDLE session_handle = INVALID_PLAYER_SESSION_HANDLE;
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    STATUS api_status   = ERROR;
    LONG position       = 0;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&session_handle);

    api_status = ENGAPIMEDIAPLAYERGetPosition(session_handle, &position);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofInt32();
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeInt32(msg, position);

    EPGE_DBG((" ENGAPIMEDIAPLAYERGetPosition_Stub : END"));
    return status;
}


SYSTEM_STATUS ENGAPIMEDIAPLAYERGetContentDuration_Stub(uint32_t msg_id, uint8_t * pl, uint32_t pl_sz, IPCUtil_Message * msg)
{
    MEDIAPLAYER_SESSION_HANDLE session_handle = INVALID_PLAYER_SESSION_HANDLE;
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    STATUS api_status   = ERROR;
    ULONG duration       = 0;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&session_handle);

    api_status = ENGAPIMEDIAPLAYERGetContentDuration(session_handle, &duration);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint32(msg, duration);

    EPGE_DBG((" ENGAPIMEDIAPLAYERGetPosition_Stub : END"));
    return status;
}

SYSTEM_STATUS ENGAPIMEDIAPLAYERGetAudioTrackList_Stub(uint32_t msg_id, uint8_t * pl, uint32_t pl_sz, IPCUtil_Message * msg)
{
    MEDIAPLAYER_SESSION_HANDLE session_handle = INVALID_PLAYER_SESSION_HANDLE;
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    STATUS api_status   = ERROR;
    MEDIAPLAYER_AUDIO_TRACK_LIST audio_track_list = {0};

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&session_handle);

    api_status = ENGAPIMEDIAPLAYERGetAudioTrackList(session_handle, &audio_track_list);

    msg_len = IPCUtil_SizeofUint32();
    msg_len += sizeof(MEDIAPLAYER_AUDIO_TRACK_LIST);
    if (IPCUtil_AllocateMessage(msg, msg_len, 0) == MEMMAN_API_STATUS_OK)
    {
        status = IPCUtil_SerializeUint32(msg, api_status);
        status |= IPCUtil_SerializeData(msg,(uint8_t *)&audio_track_list, sizeof(MEDIAPLAYER_AUDIO_TRACK_LIST));
    }

    EPGE_DBG((" ENGAPIMEDIAPLAYERGetAudioTrackList_Stub : END"));
    return status;
}

SYSTEM_STATUS ENGAPIMEDIAPLAYERGetAudioTrackInfo_Stub(uint32_t msg_id, uint8_t * pl, uint32_t pl_sz, IPCUtil_Message * msg)
{
    MEDIAPLAYER_SESSION_HANDLE session_handle = INVALID_PLAYER_SESSION_HANDLE;
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    STATUS api_status   = ERROR;
    MEDIAPLAYER_AUDIO_TACK_INFO audio_track_info = {0};
    USHORT audio_track_id = 0;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&session_handle);
    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &audio_track_id);

    EPGE_DBG(("ENGAPIMEDIAPLAYERGetAudioTrackInfo_Stub audio_track_id [%d]", audio_track_id));

    api_status = ENGAPIMEDIAPLAYERGetAudioTrackInfo(session_handle, audio_track_id, &audio_track_info);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(MEDIAPLAYER_AUDIO_TACK_INFO);
    IPCUtil_AllocateMessage(msg, msg_len, 0);
    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg,(uint8_t *)&audio_track_info, sizeof(MEDIAPLAYER_AUDIO_TACK_INFO));

    EPGE_DBG(("ENGAPIMEDIAPLAYERGetAudioTrackInfo_Stub : END"));
    return status;
}

SYSTEM_STATUS ENGAPIMEDIAPLAYERGetNumberOfAudioTracks_Stub(uint32_t msg_id, uint8_t * pl, uint32_t pl_sz, IPCUtil_Message * msg)
{
    MEDIAPLAYER_SESSION_HANDLE session_handle = INVALID_PLAYER_SESSION_HANDLE;
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    STATUS api_status   = ERROR;
    USHORT audio_tracks_count = 0;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&session_handle);

    api_status = ENGAPIMEDIAPLAYERGetNumberOfAudioTracks(session_handle, &audio_tracks_count);

    msg_len = IPCUtil_SizeofUint32();
    msg_len += sizeof(USHORT);
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint16(msg, audio_tracks_count);

    EPGE_DBG(("ENGAPIMEDIAPLAYERGetNumberOfAudioTracks_Stub : END"));
    return status;
}

SYSTEM_STATUS ENGAPIMEDIAPLAYERGetAdList_Stub(uint32_t msg_id, uint8_t * pl, uint32_t pl_sz, IPCUtil_Message * msg)
{
    MEDIAPLAYER_SESSION_HANDLE session_handle = INVALID_PLAYER_SESSION_HANDLE;
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    STATUS api_status   = ERROR;
    MEDIAPLAYER_AD_LIST ad_list = {0};

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&session_handle);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&ad_list.ad_count);

    EPGE_DBG(("ENGAPIMEDIAPLAYERGetAdList_Stub count [%u]",ad_list.ad_count));

    ad_list.ad_info = APIMalloc((sizeof(MEDIAPLAYER_AD_INFO))*ad_list.ad_count);

    api_status = ENGAPIMEDIAPLAYERGetAdList(session_handle,&ad_list);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += (sizeof(MEDIAPLAYER_AD_INFO)*ad_list.ad_count);
    msg_len += (sizeof(MEDIAPLAYER_CONTENT_INFO));
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg,(uint8_t *)ad_list.ad_info, ((sizeof(MEDIAPLAYER_AD_INFO))*(ad_list.ad_count)));
    status |= IPCUtil_SerializeData(msg,(uint8_t *)&ad_list.content_info, ((sizeof(MEDIAPLAYER_CONTENT_INFO))));

    APIFree(ad_list.ad_info);

    EPGE_DBG(("ENGAPIMEDIAPLAYERGetAdList_Stub : END"));
    return status;
}

SYSTEM_STATUS ENGAPIMEDIAPLAYERGetAdListCount_Stub(uint32_t msg_id, uint8_t * pl, uint32_t pl_sz, IPCUtil_Message * msg)
{
    MEDIAPLAYER_SESSION_HANDLE session_handle = INVALID_PLAYER_SESSION_HANDLE;
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    STATUS api_status   = ERROR;
    USHORT ad_list_count = 0;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&session_handle);

    api_status = ENGAPIMEDIAPLAYERGetAdListCount(session_handle, &ad_list_count);

    msg_len = IPCUtil_SizeofUint32();
    msg_len += sizeof(USHORT);
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint16(msg, ad_list_count);

    EPGE_DBG(("ENGAPIMEDIAPLAYERGetAdListCount_Stub : END"));
    return status;
}

SYSTEM_STATUS ENGAPIMEDIAPLAYERGetMetadata_Stub(uint32_t msg_id, uint8_t * pl, uint32_t pl_sz, IPCUtil_Message * msg)
{
    MEDIAPLAYER_SESSION_HANDLE session_handle = INVALID_PLAYER_SESSION_HANDLE;
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    STATUS api_status   = ERROR;
    MEDIAPLAYER_METADATA mp_metadata = {0};

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&session_handle);

    api_status = ENGAPIMEDIAPLAYERGetMetadata(session_handle, &mp_metadata);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(MEDIAPLAYER_METADATA);
    IPCUtil_AllocateMessage(msg, msg_len, 0);
    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg,(uint8_t *)&mp_metadata, sizeof(MEDIAPLAYER_METADATA));

    EPGE_DBG(("ENGAPIMEDIAPLAYERGetMetadata_Stub : END"));
    return status;
}

SYSTEM_STATUS ENGAPIMEDIAPLAYERGetPlayStatusInfo_Stub(uint32_t msg_id, uint8_t * pl, uint32_t pl_sz, IPCUtil_Message * msg)
{
    MEDIAPLAYER_SESSION_HANDLE session_handle = INVALID_PLAYER_SESSION_HANDLE;
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    STATUS api_status   = ERROR;
    MEDIAPLAYER_PLAY_STATUS_INFO mp_play_status_info = {0};

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&session_handle);

    api_status = ENGAPIMEDIAPLAYERGetPlayStatusInfo(session_handle, &mp_play_status_info);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(MEDIAPLAYER_PLAY_STATUS_INFO);
    IPCUtil_AllocateMessage(msg, msg_len, 0);
    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg,(uint8_t *)&mp_play_status_info, sizeof(MEDIAPLAYER_PLAY_STATUS_INFO));

    EPGE_DBG(("ENGAPIMEDIAPLAYERGetPlayStatusInfo_Stub : END"));
    return status;
}
SYSTEM_STATUS ENGAPIMEDIAPLAYERGetBufferProgressMetadata_Stub(uint32_t msg_id, uint8_t * pl, uint32_t pl_sz, IPCUtil_Message * msg)
{
    MEDIAPLAYER_SESSION_HANDLE session_handle = INVALID_PLAYER_SESSION_HANDLE;
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    STATUS api_status   = ERROR;
    MEDIAPLAYER_BUFFER_PROGRESS_METADATA mp_buffer_progress_metadata= {0};

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&session_handle);


    api_status = ENGAPIMEDIAPLAYERGetBufferProgressMetadata(session_handle, &mp_buffer_progress_metadata);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(MEDIAPLAYER_BUFFER_PROGRESS_METADATA);
    IPCUtil_AllocateMessage(msg, msg_len, 0);
    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg,(uint8_t *)&mp_buffer_progress_metadata, sizeof(MEDIAPLAYER_BUFFER_PROGRESS_METADATA));

    EPGE_DBG((" ENGAPIMEDIAPLAYERGetBufferProgressMetadata_Stub : END"));
    return status;
}

SYSTEM_STATUS ENGAPIMEDIAPLAYERGetTextTrackInfo_Stub(uint32_t msg_id, uint8_t * pl, uint32_t pl_sz, IPCUtil_Message * msg)
{
    MEDIAPLAYER_SESSION_HANDLE session_handle = INVALID_PLAYER_SESSION_HANDLE;
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    STATUS api_status   = ERROR;
    MEDIAPLAYER_TEXT_TRACK_INFO text_track_info = {0};
    USHORT text_track_id = 0;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&session_handle);
    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &text_track_id);

    EPGE_DBG(("ENGAPIMEDIAPLAYERGetTextTrackInfo_Stub text_track_id [%d]", text_track_id));

    api_status = ENGAPIMEDIAPLAYERGetTextTrackInfo(session_handle, text_track_id, &text_track_info);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(MEDIAPLAYER_TEXT_TRACK_INFO);
    IPCUtil_AllocateMessage(msg, msg_len, 0);
    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg,(uint8_t *)&text_track_info, sizeof(MEDIAPLAYER_TEXT_TRACK_INFO));

    EPGE_DBG(("ENGAPIMEDIAPLAYERGetTextTrackInfo_Stub : END"));
    return status;
}

SYSTEM_STATUS ENGAPIMEDIAPLAYERGetNumberOfTextTracks_Stub(uint32_t msg_id, uint8_t * pl, uint32_t pl_sz, IPCUtil_Message * msg)
{
    MEDIAPLAYER_SESSION_HANDLE session_handle = INVALID_PLAYER_SESSION_HANDLE;
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    STATUS api_status   = ERROR;
    USHORT text_tracks_count = 0;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&session_handle);

    api_status = ENGAPIMEDIAPLAYERGetNumberOfTextTracks(session_handle, &text_tracks_count);

    EPGE_DBG(("ENGAPIMEDIAPLAYERGetNumberOfTextTracks text_tracks_count : %d",text_tracks_count));

    msg_len = IPCUtil_SizeofUint32();
    msg_len += sizeof(USHORT);
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint16(msg, text_tracks_count);

    EPGE_DBG(("ENGAPIMEDIAPLAYERGetNumberOfTextTracks_Stub : END"));

    return status;
}

SYSTEM_STATUS ENGAPIMEDIAPLAYEREnableAudioTrack_Stub(uint32_t msg_id, uint8_t * pl, uint32_t pl_sz, IPCUtil_Message * msg)
{
    MEDIAPLAYER_SESSION_HANDLE session_handle = INVALID_PLAYER_SESSION_HANDLE;
    USHORT audio_track_id = 0;
    STATUS api_status   = ERROR;
    const uint8_t *args = pl;

    args = IPCUtil_DeserializeUint32(args, (uint32_t *)&session_handle);
    args = IPCUtil_DeserializeUint16(args, &audio_track_id);

    EPGE_DBG(("ENGAPIMEDIAPLAYEREnableAudioTrack_Stub"));

    api_status = ENGAPIMEDIAPLAYEREnableAudioTrack(session_handle, audio_track_id);
    APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("ENGAPIMEDIAPLAYEREnableAudioTrack_Stub Exit"));
    return SERIALIZE_OK;
}

SYSTEM_STATUS ENGAPIMEDIAPLAYERSetLanguageInAdvance_Stub(uint32_t msg_id, uint8_t * pl, uint32_t pl_sz, IPCUtil_Message * msg)
{
    MEDIAPLAYER_SESSION_HANDLE session_handle = INVALID_PLAYER_SESSION_HANDLE;
    STATUS api_status   = ERROR;
    MEDIAPLAYER_OVERRIDE_LANGUAGE_INFO override_language_info = {0};
    const uint8_t *args = pl;

    EPGE_DBG(("ENGAPIMEDIAPLAYERSetLanguageInAdvance_Stub"));

    args = IPCUtil_DeserializeUint32(args, (uint32_t *)&session_handle);
    args = (uint8_t *)IPCUtil_DeSerializeData(args, (uint8_t *)&override_language_info,
                                                sizeof(MEDIAPLAYER_OVERRIDE_LANGUAGE_INFO));

    api_status = ENGAPIMEDIAPLAYERSetLanguageInAdvance(session_handle, &override_language_info);

    APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("ENGAPIMEDIAPLAYERSetLanguageInAdvance_Stub Exit"));
    return SERIALIZE_OK;
}

SYSTEM_STATUS ENGAPIMEDIAPLAYEREnableTextTrack_Stub(uint32_t msg_id, uint8_t * pl, uint32_t pl_sz, IPCUtil_Message * msg)
{
    MEDIAPLAYER_SESSION_HANDLE session_handle = INVALID_PLAYER_SESSION_HANDLE;
    USHORT text_track_id = 0;
    STATUS api_status   = ERROR;
    const uint8_t *args = pl;

    args = IPCUtil_DeserializeUint32(args, (uint32_t *)&session_handle);
    args = IPCUtil_DeserializeUint16(args, &text_track_id);

    EPGE_DBG(("ENGAPIMEDIAPLAYEREnableTextTrack_Stub"));

    api_status = ENGAPIMEDIAPLAYEREnableTextTrack(session_handle, text_track_id);
    APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("ENGAPIMEDIAPLAYEREnableTextTrack_Stub Exit"));
    return SERIALIZE_OK;
}

SYSTEM_STATUS ENGAPIMEDIAPLAYERGetCurrentStreamingInfo_Stub(uint32_t msg_id, uint8_t * pl, uint32_t pl_sz, IPCUtil_Message * msg)
{
    MEDIAPLAYER_STREAMING_INFO streaming_info = {0};
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    STATUS api_status   = ERROR;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;

    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &context_id);

    api_status = ENGAPIMEDIAPLAYERGetCurrentStreamingInfo(context_id, &streaming_info);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(MEDIAPLAYER_STREAMING_INFO);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg,(uint8_t *)&streaming_info, sizeof(MEDIAPLAYER_STREAMING_INFO));

    EPGE_DBG((" ENGAPIMEDIAPLAYERGetPosition_Stub : END"));
    return status;
}

static void MEDIAPLAYERSERVER_CallbackFunc(MEDIAPLAYER_CLIENT_HANDLE handle,
                                           MEDIAPLAYER_NOTIFY_PAYLOAD *payload)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    uint32_t msg_len = 0u;
    IPC_Client_Version client_version = 0xFFFF;

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(MEDIAPLAYER_CLIENT_HANDLE);
    msg_len += sizeof(MEDIAPLAYER_NOTIFY_PAYLOAD);

    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    stat = IPCUtil_SerializeUint32(&msg, EPGE_EVENT_ID_MP_REGISTER_CLIENT_NOTIFY);
    stat |= IPCUtil_SerializeUint32(&msg, handle);
    stat |= IPCUtil_SerializeData(&msg, (uint8_t *)payload, sizeof(MEDIAPLAYER_NOTIFY_PAYLOAD));
    client_version = GetIPCCompVersionForGivenHandle(handle);

    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_NOTIFY_EVENT;
        APPENGRPCSERVER_SendMsgToClientEx(IPC_MSG_TYPE_ASYNC, &msg, client_version);
    }

    IPCUtil_FreeMessage(&msg);
}

static STATUS DeserializeVodPlayParam(const uint8_t *arg, MEDIAPLAYER_VOD_PARAM *vod_play_param)
{
    STATUS status = OK;
    USHORT size = 0;
    uint32_t int32_loc_var = 0;
    uint8_t int8_loc_var = 0;

    memcpy(&vod_play_param->play_control_param, arg, sizeof(MEDIAPLAYER_PLAY_PARAM));
    arg += sizeof(MEDIAPLAYER_PLAY_PARAM);

    memcpy(&vod_play_param->delivery_info, arg, sizeof(PLAYER_PARAMETER_DELIVERY_INFO));
    arg += sizeof(PLAYER_PARAMETER_DELIVERY_INFO);

    memcpy(&vod_play_param->vod_vendor_params.vendor_type, arg, IPCUtil_SizeofUint32());
    arg += IPCUtil_SizeofUint32();

    switch(vod_play_param->vod_vendor_params.vendor_type)
    {
        case CABLE_VOD_VENDOR_TYPE_HUAWEI:
            memcpy(&size, arg, IPCUtil_SizeofUint16());
            arg += IPCUtil_SizeofUint16();
            if (size > 0)
            {
                vod_play_param->vod_vendor_params.vod_vsp.cab_huawei.service_heartbeat_url = (UBYTE *)APIMalloc(size);
                if (vod_play_param->vod_vendor_params.vod_vsp.cab_huawei.service_heartbeat_url)
                {
                    memset(vod_play_param->vod_vendor_params.vod_vsp.cab_huawei.service_heartbeat_url, 0, size);
                    memcpy(vod_play_param->vod_vendor_params.vod_vsp.cab_huawei.service_heartbeat_url, arg, size);
                    arg += size;
                }
            }

            memcpy(&size, arg, IPCUtil_SizeofUint16());
            arg += IPCUtil_SizeofUint16();
            if (size > 0)
            {
                vod_play_param->vod_vendor_params.vod_vsp.cab_huawei.vod_qam_ip_addr = (UBYTE *)APIMalloc(size);
                if (vod_play_param->vod_vendor_params.vod_vsp.cab_huawei.vod_qam_ip_addr)
                {
                    memset(vod_play_param->vod_vendor_params.vod_vsp.cab_huawei.vod_qam_ip_addr, 0, size);
                    memcpy(vod_play_param->vod_vendor_params.vod_vsp.cab_huawei.vod_qam_ip_addr, arg, size);
                    arg += size;
                }
            }

            memcpy(&size, arg, IPCUtil_SizeofUint16());
            arg += IPCUtil_SizeofUint16();
            if (size > 0)
            {
                vod_play_param->vod_vendor_params.vod_vsp.cab_huawei.vod_qam_ip_port_range = (UBYTE *)APIMalloc(size);
                if (vod_play_param->vod_vendor_params.vod_vsp.cab_huawei.vod_qam_ip_port_range)
                {
                    memset(vod_play_param->vod_vendor_params.vod_vsp.cab_huawei.vod_qam_ip_port_range, 0, size);
                    memcpy(vod_play_param->vod_vendor_params.vod_vsp.cab_huawei.vod_qam_ip_port_range, arg, size);
                    arg += size;
                }
            }

            memcpy(&vod_play_param->vod_vendor_params.vod_vsp.cab_huawei.service_heartbeat_interval, arg, IPCUtil_SizeofUint16());
            arg += IPCUtil_SizeofUint16();

            memcpy(&size, arg, IPCUtil_SizeofUint16());
            arg += IPCUtil_SizeofUint16();
            if (size > 0)
            {
                vod_play_param->vod_vendor_params.vod_vsp.cab_huawei.http_cookie = (UBYTE *)APIMalloc(size);
                if (vod_play_param->vod_vendor_params.vod_vsp.cab_huawei.http_cookie)
                {
                    memset(vod_play_param->vod_vendor_params.vod_vsp.cab_huawei.http_cookie, 0, size);
                    memcpy(vod_play_param->vod_vendor_params.vod_vsp.cab_huawei.http_cookie, arg, size);
                    arg += size;
                }
            }
            break;

        case IP_VOD_VENDOR_TYPE_HUAWEI:
            memcpy(&size, arg, IPCUtil_SizeofUint16());
            arg += IPCUtil_SizeofUint16();
            if (size > 0)
            {
                vod_play_param->vod_vendor_params.vod_vsp.ip_huawei.service_heartbeat_url = (UBYTE *)APIMalloc(size);
                if (vod_play_param->vod_vendor_params.vod_vsp.ip_huawei.service_heartbeat_url)
                {
                    memset(vod_play_param->vod_vendor_params.vod_vsp.ip_huawei.service_heartbeat_url, 0, size);
                    memcpy(vod_play_param->vod_vendor_params.vod_vsp.ip_huawei.service_heartbeat_url, arg, size);
                    arg += size;
                }
            }

            memcpy(&vod_play_param->vod_vendor_params.vod_vsp.ip_huawei.service_heartbeat_interval, arg, IPCUtil_SizeofUint16());
            arg += IPCUtil_SizeofUint16();

            memcpy(&size, arg, IPCUtil_SizeofUint16());
            arg += IPCUtil_SizeofUint16();
            if (size > 0)
            {
                vod_play_param->vod_vendor_params.vod_vsp.ip_huawei.http_cookie = (UBYTE *)APIMalloc(size);
                if (vod_play_param->vod_vendor_params.vod_vsp.ip_huawei.http_cookie)
                {
                    memset(vod_play_param->vod_vendor_params.vod_vsp.ip_huawei.http_cookie, 0, size);
                    memcpy(vod_play_param->vod_vendor_params.vod_vsp.ip_huawei.http_cookie, arg, size);
                    arg += size;
                }
            }
            break;

        case VOD_VENDOR_TYPE_SEACHANGE:
            memcpy(&int32_loc_var, arg, IPCUtil_SizeofUint32());
            vod_play_param->vod_vendor_params.vod_vsp.seachange.stb_serial_no = int32_loc_var;
            arg += IPCUtil_SizeofUint32();

            memcpy(&size, arg, IPCUtil_SizeofUint16());
            arg += IPCUtil_SizeofUint16();
            if (size > 0)
            {
                vod_play_param->vod_vendor_params.vod_vsp.seachange.gateway_mac_address = (UBYTE *)APIMalloc(size);
                if (vod_play_param->vod_vendor_params.vod_vsp.seachange.gateway_mac_address)
                {
                    memset(vod_play_param->vod_vendor_params.vod_vsp.seachange.gateway_mac_address, 0, size);
                    memcpy(vod_play_param->vod_vendor_params.vod_vsp.seachange.gateway_mac_address, arg, size);
                    arg += size;
                }
            }
            break;

        default:
            status = ERROR;
            break;
    }

    if (status == OK)
    {
        memcpy(&int32_loc_var, arg, IPCUtil_SizeofUint32());
        vod_play_param->vod_service_group_id = int32_loc_var;
        arg += IPCUtil_SizeofUint32();

        memcpy(&int8_loc_var, arg, IPCUtil_SizeofUint8());
        vod_play_param->sgd_force_acq = int8_loc_var;
        arg += IPCUtil_SizeofUint8();

        memcpy(&int32_loc_var, arg, IPCUtil_SizeofUint32());
        vod_play_param->asset_flags = int32_loc_var;
        arg += IPCUtil_SizeofUint32();

        memcpy(&int32_loc_var, arg, IPCUtil_SizeofUint32());
        vod_play_param->content_duration = int32_loc_var;
        arg += IPCUtil_SizeofUint32();

        memcpy(&size, arg, IPCUtil_SizeofUint16());
        arg += IPCUtil_SizeofUint16();

        if (size > 0)
        {
            vod_play_param->vod_serv_url_ex.vod_server_url_length = size;
            vod_play_param->vod_serv_url_ex.vod_server_url = (UBYTE *)APIMalloc(size + 1); /* Include NULL */
            if (vod_play_param->vod_serv_url_ex.vod_server_url)
            {
                memset(vod_play_param->vod_serv_url_ex.vod_server_url, 0, size);
                memcpy(vod_play_param->vod_serv_url_ex.vod_server_url, arg, size + 1); /* Add NULL */
                arg += size;
            }
        }
    }
    return status;
}

SYSTEM_STATUS ENGAPIMEDIAPLAYERCatchUpWithLive_Stub(uint32_t msg_id, uint8_t * pl, uint32_t pl_sz, IPCUtil_Message * msg)
{
    MEDIAPLAYER_SESSION_HANDLE session_handle = INVALID_PLAYER_SESSION_HANDLE;
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    STATUS api_status   = ERROR;
    XULONG  conflict_handle;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&session_handle);

    api_status = ENGAPIMEDIAPLAYERCatchUpWithLive(session_handle, &conflict_handle);

    msg_len = IPCUtil_SizeofUint32();
    msg_len += sizeof(XLONG);

    if (IPCUtil_AllocateMessage(msg, msg_len, 0) == MEMMAN_API_STATUS_OK)
    {
        status = IPCUtil_SerializeUint32(msg, api_status);
        status |= IPCUtil_SerializeData(msg,(uint8_t *)&conflict_handle, sizeof(XLONG));
    }

    EPGE_DBG((" ENGAPIMEDIAPLAYERCatchUpWithLive_Stub : END"));
    return status;
}

#ifdef FEATURE_ANALYTICS_LOGGER
SYSTEM_STATUS ENGAPIMEDIAPLAYERSetStreamingSessionObject_Stub(
          uint32_t msg_id, uint8_t * pl, uint32_t pl_sz, IPCUtil_Message * msg)
{
    STATUS api_status   = ERROR;
    STREAMING_SESSION_INFO streaming_session_info = {0};

    /* Allocating memory */
    streaming_session_info.session_id = (char *) APIMalloc(MEDIAPLAYER_MAX_BLOB_LENGTH);
    streaming_session_info.content_type = (char *) APIMalloc(MEDIAPLAYER_MAX_CONTENT_TYPE_LENGTH);
    streaming_session_info.content_id = (char *) APIMalloc(MEDIAPLAYER_MAX_URL_LENGTH);
    streaming_session_info.url = (char *) APIMalloc(MEDIAPLAYER_MAX_URL_LENGTH);
    streaming_session_info.channel_name = (char *) APIMalloc(MEDIAPLAYER_MAX_CHANNEL_NAME_LENGTH);
    streaming_session_info.event_name = (char *) APIMalloc(MEDIAPLAYER_MAX_EVENT_NAME_LENGTH);

    if( (streaming_session_info.session_id != NULL) && (streaming_session_info.content_type != NULL) &&
        (streaming_session_info.content_id != NULL) && (streaming_session_info.url != NULL) &&
        (streaming_session_info.channel_name != NULL) && (streaming_session_info.event_name != NULL))
    {
        memset_s(streaming_session_info.session_id, MEDIAPLAYER_MAX_BLOB_LENGTH, 0,
                                                       MEDIAPLAYER_MAX_BLOB_LENGTH);
        memset_s(streaming_session_info.content_type, MEDIAPLAYER_MAX_CONTENT_TYPE_LENGTH, 0,
                                                       MEDIAPLAYER_MAX_CONTENT_TYPE_LENGTH);
        memset_s(streaming_session_info.content_id, MEDIAPLAYER_MAX_URL_LENGTH, 0,
                                                       MEDIAPLAYER_MAX_URL_LENGTH);
        memset_s(streaming_session_info.url, MEDIAPLAYER_MAX_URL_LENGTH, 0,
                                                       MEDIAPLAYER_MAX_URL_LENGTH);
        memset_s(streaming_session_info.channel_name, MEDIAPLAYER_MAX_CHANNEL_NAME_LENGTH, 0,
                                                        MEDIAPLAYER_MAX_CHANNEL_NAME_LENGTH);
        memset_s(streaming_session_info.event_name, MEDIAPLAYER_MAX_EVENT_NAME_LENGTH, 0,
                                                        MEDIAPLAYER_MAX_EVENT_NAME_LENGTH);

        pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)streaming_session_info.session_id,
                                                    MEDIAPLAYER_MAX_BLOB_LENGTH);
        pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)streaming_session_info.content_type,
                                                    MEDIAPLAYER_MAX_CONTENT_TYPE_LENGTH);
        pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)streaming_session_info.content_id,
                                                    MEDIAPLAYER_MAX_URL_LENGTH);
        pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)streaming_session_info.url,
                                                    MEDIAPLAYER_MAX_URL_LENGTH);
        pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)streaming_session_info.channel_name,
                                                    MEDIAPLAYER_MAX_CHANNEL_NAME_LENGTH);
        pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)streaming_session_info.event_name,
                                                    MEDIAPLAYER_MAX_EVENT_NAME_LENGTH);

        api_status = ENGAPIMEDIAPLAYERSetStreamingSessionObject(&streaming_session_info);
    }

    /* Free allocated memory */
    if(streaming_session_info.session_id != NULL)
    {
        APIFree(streaming_session_info.session_id);
        streaming_session_info.session_id = NULL;
    }
    if(streaming_session_info.content_type != NULL)
    {
        APIFree(streaming_session_info.content_type);
        streaming_session_info.content_type = NULL;
    }
    if(streaming_session_info.content_id != NULL)
    {
        APIFree(streaming_session_info.content_id);
        streaming_session_info.content_id = NULL;
    }
    if(streaming_session_info.url != NULL)
    {
        APIFree(streaming_session_info.url);
        streaming_session_info.url = NULL;
    }
    if(streaming_session_info.channel_name != NULL)
    {
        APIFree(streaming_session_info.channel_name);
        streaming_session_info.channel_name = NULL;
    }
    if(streaming_session_info.event_name != NULL)
    {
        APIFree(streaming_session_info.event_name);
        streaming_session_info.event_name = NULL;
    }

    APPENGRPC_FillReturnStatus(msg, api_status);
    EPGE_DBG(("ENGAPIMEDIAPLAYERSetStreamingSessionObject_Stub Exit"));
    return SERIALIZE_OK;

}

SYSTEM_STATUS ENGAPIMEDIAPLAYERSetPlaybackFailureReason_Stub(
          uint32_t msg_id, uint8_t * pl, uint32_t pl_sz, IPCUtil_Message * msg)
{
    MEDIAPLAYER_SESSION_HANDLE session_handle = INVALID_PLAYER_SESSION_HANDLE;
    STATUS api_status   = ERROR;
    char failure_reason[MEDIAPLAYER_MAX_ERROR_STR_LEN] = {0};

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&session_handle);
    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)failure_reason,
                                                    MEDIAPLAYER_MAX_ERROR_STR_LEN);
    api_status = ENGAPIMEDIAPLAYERSetPlaybackFailureReason(session_handle, failure_reason);

    APPENGRPC_FillReturnStatus(msg, api_status);
    EPGE_DBG(("ENGAPIMEDIAPLAYERSetPlaybackFailureReason_Stub Exit"));
    return SERIALIZE_OK;
}
#endif

SYSTEM_STATUS ENGAPIMEDIAPLAYERReleaseAudioResources_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg)
{
    STATUS api_status = ERROR;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;

    api_status = ENGAPIMEDIAPLAYERReleaseAudioResources();
    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("ENGAPIMEDIAPLAYERReleaseAudioResources_Stub Exit"));
    return status;
}

SYSTEM_STATUS ENGAPIMEDIAPLAYERReacquireAudioResources_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg)
{
    STATUS api_status = ERROR;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;

    api_status = ENGAPIMEDIAPLAYERReacquireAudioResources();
    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("ENGAPIMEDIAPLAYERReacquireAudioResources_Stub Exit"));
    return status;
}

SYSTEM_STATUS ENGAPIMEDIAPLAYERGetAudioResourcesReleaseStatus_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg)
{
    SYSTEM_STATUS           status = SERIALIZE_FAILURE;
    STATUS                  api_status = ERROR;
    uint32_t                msg_len = 0u;
    BOOLEAN                 is_released = FALSE;

    EPGE_DBG(("ENGAPIMEDIAPLAYERGetAudioResourcesReleaseStatus_Stub Entry"));

    api_status = ENGAPIMEDIAPLAYERGetAudioResourcesReleaseStatus(&is_released);
    EPGE_DBG(("ENGAPIMEDIAPLAYERGetAudioResourcesReleaseStatus_Stub: ENGAPIMEDIAPLAYERGetAudioResourcesReleaseStatus: "
        "api_status[%d] is_released[%d] ", api_status, is_released));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(BOOLEAN);
    EPGE_DBG(("ENGAPIMEDIAPLAYERGetAudioResourcesReleaseStatus_Stub: msg_len[%d]", msg_len));

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg, (uint8_t *)&is_released, sizeof(BOOLEAN));

    IPCUtil_FreeMessage(&msg);

    EPGE_DBG(("ENGAPIMEDIAPLAYERGetAudioResourcesReleaseStatus_Stub: status[%d]", status));
    EPGE_DBG(("ENGAPIMEDIAPLAYERGetAudioResourcesReleaseStatus_Stub Exit"));
    return status;
}

SYSTEM_STATUS ENGAPIMEDIAPLAYERGetSecureVideoPiplineEnabledStatus_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg)
{
    SYSTEM_STATUS           status = SERIALIZE_FAILURE;
    STATUS                  api_status = ERROR;
    uint32_t                msg_len = 0u;
    BOOLEAN                 is_svp_enabled = FALSE;

    EPGE_DBG(("ENGAPIMEDIAPLAYERGetSecureVideoPiplineEnabledStatus_Stub Entry"));

    api_status = ENGAPIMEDIAPLAYERGetSecureVideoPiplineEnabledStatus(&is_svp_enabled);
    EPGE_DBG(("ENGAPIMEDIAPLAYERGetSecureVideoPiplineEnabledStatus_Stub: ENGAPIMEDIAPLAYERGetSecureVideoPiplineEnabledStatus: "
        "api_status[%d] is_svp_enabled[%d] ", api_status, is_svp_enabled));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(BOOLEAN);
    EPGE_DBG(("ENGAPIMEDIAPLAYERGetSecureVideoPiplineEnabledStatus_Stub: msg_len[%d]", msg_len));

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg, (uint8_t *)&is_svp_enabled, sizeof(BOOLEAN));

    IPCUtil_FreeMessage(&msg);

    EPGE_DBG(("ENGAPIMEDIAPLAYERGetSecureVideoPiplineEnabledStatus_Stub: status[%d]", status));
    EPGE_DBG(("ENGAPIMEDIAPLAYERGetSecureVideoPiplineEnabledStatus_Stub Exit"));
    return status;
}

SYSTEM_STATUS ENGAPIMEDIAPLAYERPlayPcmData_Stub(uint32_t msg_id,
                                                uint8_t *pl,
                                                uint32_t pl_sz,
                                                IPCUtil_Message *msg)
{
    PCM_DATA pcm_data = {0};
    uint32_t status     = OK;
    uint32_t msg_len    = 0;
    const uint8_t *args  = pl;
    UBYTE *shm_data     = NULL;
    UBYTE shm_key [APPENGRPC_SHARED_MEM_KEY_SIZE] = {0};

    EPGE_DBG(("Entering ENGAPIMEDIAPLAYERPlayPcmData_Stub"));

    args = IPCUtil_DeserializeUint16(args, &pcm_data.sample_size);
    args = IPCUtil_DeserializeUint16(args, &pcm_data.sample_rate);
    args = IPCUtil_DeserializeUint16(args, &pcm_data.channels);
    args = IPCUtil_DeserializeUint32(args, (uint32_t *)&pcm_data.length);

    pcm_data.pcm_buffer = (uint8_t *) APIMalloc(pcm_data.length);
    EPGE_DBG(("Out:: PCM{SampleSize=%d SampleRate=%d Channels=%d Length=%d}"
       , pcm_data.sample_size, pcm_data.sample_rate, pcm_data.channels, pcm_data.length ));
    if (pcm_data.pcm_buffer != NULL)
    {
        APPENGRPC_SHARED_MEM_KEY_CREATE(shm_key, EPGE_RPC_FUNC_ID_PLAY_PCM_DATA, 0);
        shm_data = (UBYTE*)APPENGRPC_MapSharedMemory(shm_key, pcm_data.length);

        EPGE_DBG(("Out:: shm_data[0x%x]", shm_data));

        if (shm_data != NULL)
        {
#ifdef SAFEC_LIB_SUPPORT
            memcpy_s ( pcm_data.pcm_buffer, pcm_data.length, shm_data, pcm_data.length );
#else
            memcpy ( pcm_data.pcm_buffer, shm_data, pcm_data.length );
#endif /* SAFEC_LIB_SUPPORT */

            EPGE_DBG(("Out::content[%02x %02x %02x %02x %02x %02x] sample size %d sample rate %d channel %d ",
                pcm_data.pcm_buffer[0], pcm_data.pcm_buffer[1], pcm_data.pcm_buffer[2],
                pcm_data.pcm_buffer[pcm_data.length-3], pcm_data.pcm_buffer[pcm_data.length-2], pcm_data.pcm_buffer[pcm_data.length-1],
                pcm_data.sample_size,pcm_data.sample_rate, pcm_data.channels));

            status = ENGAPIMEDIAPLAYERPlayPcmData(&pcm_data);
            if(OK == status)
            {
                EPGE_DBG((" ENGAPIMEDIAPLAYERPlayPcmData Status: ", status));
            }
            APPENGRPC_UnmapSharedMemory(shm_key);
        }
        else
        {
            EPGE_DBG(("APPENGRPC_MapSharedMemory allocation failed for size: ", pcm_data.length))
        }
      }
      else
      {
          EPGE_DBG(("Memory allocation failed for size: ", pcm_data.length+1));
      }

      if(pcm_data.pcm_buffer != NULL)
      {
          APIFree(pcm_data.pcm_buffer);
      }

      EPGE_DBG(("Exiting ENGAPIMEDIAPLAYERPlayPcmData_Stub"));

    return status;
}

SYSTEM_STATUS ENGAPIMEDIAPLAYERStopPcmPlay_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    STATUS api_status   = ERROR;

    EPGE_DBG(("ENGAPIMEDIAPLAYERStopPcmPlay_Stub"));

    api_status = ENGAPIMEDIAPLAYERStopPcmPlay();

    APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("ENGAPIMEDIAPLAYERStopPcmPlay_Stub Exit"));
    return SERIALIZE_OK;
}


static void FreeVodPlayParam(MEDIAPLAYER_VOD_PARAM *vod_play_param)
{
    switch(vod_play_param->vod_vendor_params.vendor_type)
    {
        case CABLE_VOD_VENDOR_TYPE_HUAWEI:
            if (vod_play_param->vod_vendor_params.vod_vsp.cab_huawei.service_heartbeat_url)
                APIFree(vod_play_param->vod_vendor_params.vod_vsp.cab_huawei.service_heartbeat_url);

            if (vod_play_param->vod_vendor_params.vod_vsp.cab_huawei.vod_qam_ip_addr)
                APIFree(vod_play_param->vod_vendor_params.vod_vsp.cab_huawei.vod_qam_ip_addr);

            if (vod_play_param->vod_vendor_params.vod_vsp.cab_huawei.vod_qam_ip_port_range)
                APIFree(vod_play_param->vod_vendor_params.vod_vsp.cab_huawei.vod_qam_ip_port_range);

            if (vod_play_param->vod_vendor_params.vod_vsp.cab_huawei.http_cookie)
                APIFree(vod_play_param->vod_vendor_params.vod_vsp.cab_huawei.http_cookie);
            break;

        case IP_VOD_VENDOR_TYPE_HUAWEI:
            if (vod_play_param->vod_vendor_params.vod_vsp.ip_huawei.service_heartbeat_url)
                APIFree(vod_play_param->vod_vendor_params.vod_vsp.ip_huawei.service_heartbeat_url);

            if (vod_play_param->vod_vendor_params.vod_vsp.ip_huawei.http_cookie)
                APIFree(vod_play_param->vod_vendor_params.vod_vsp.ip_huawei.http_cookie);
            break;

        case VOD_VENDOR_TYPE_SEACHANGE:
            if (vod_play_param->vod_vendor_params.vod_vsp.seachange.gateway_mac_address )
                APIFree(vod_play_param->vod_vendor_params.vod_vsp.seachange.gateway_mac_address );
            break;

        default:
            break;
    }

    if (vod_play_param->vod_serv_url_ex.vod_server_url)
        APIFree(vod_play_param->vod_serv_url_ex.vod_server_url);
}

static STATUS AddPlayerClientHandleToList(IPC_Client_Version ipc_client_version, MEDIAPLAYER_CLIENT_HANDLE player_client_handle)
{
    int32_t counter = 0;
    STATUS status = OK;

    for ( counter = 0; counter < MAX_MEDIAPLAYER_CLIENTS; counter++ )
    {
        if ( !f_mediaplayer_client_list[counter].in_use )
        {
           EPGE_DBG(("comp_version[0x%x] player_client_handle[0x%x]",ipc_client_version, player_client_handle));
            f_mediaplayer_client_list[counter].in_use = TRUE;
            f_mediaplayer_client_list[counter].ipc_client_version = ipc_client_version;
            f_mediaplayer_client_list[counter].player_client_handle = player_client_handle;
            break;
        }
    }

    if ( counter >= MAX_MEDIAPLAYER_CLIENTS )
    {
        EPGE_ERROR_DBG(( "max num client exceeded \n"));
        return NOT_OK;
    }

    return status;
}

static void RemovePlayerClientHandleFromList(IPC_Client_Version ipc_client_version)
{
    int32_t counter = 0;

    for ( counter= 0; counter < MAX_MEDIAPLAYER_CLIENTS; counter++ )
    {
        if ( (f_mediaplayer_client_list[counter].in_use) &&
           (f_mediaplayer_client_list[counter].ipc_client_version == ipc_client_version ))
        {
            memset(&f_mediaplayer_client_list[counter], 0, sizeof(MEDIAPLAYER_CONNECTED_CLIENT_LIST));
            break;
        }
    }
    return;
}

static IPC_Client_Version GetIPCCompVersionForGivenHandle(MEDIAPLAYER_CLIENT_HANDLE handle)
{
    int32_t counter = 0;
    IPC_Client_Version client_version = INVALID_IPC_CLIENT_VERSION;

    EPGE_DBG(("client_handle[0x%x]", handle));

    for ( counter= 0; counter < MAX_MEDIAPLAYER_CLIENTS; counter++ )
    {
        if ( f_mediaplayer_client_list[counter].player_client_handle == handle )
        {
            EPGE_DBG(("f_appeng_ipc_client_list[i].ipc_comp_version[0x%x]\n",
                                    f_mediaplayer_client_list[counter].ipc_client_version));
            client_version = f_mediaplayer_client_list[counter].ipc_client_version;
            break;
        }
    }

    return client_version;
}

