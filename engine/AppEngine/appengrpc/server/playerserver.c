/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  App Engine
*  Task/Module Name    :  Player server Interface
*  File Name           :  playerserver.c
*  Author              :  karthiraman R
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#include "type.h"
#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
#include "hditype.h"
#include "device.h"
#include <nds/xstd.h>
#include "xtv1_037.h"

/* API includes */
#include "hditype.h"
#include "apitype.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiipc.h"
#include "api_cmm.h"
#include "apigui.h"
#include "apievent.h"
#include "apiplay.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apimodem.h"
#include "apidld.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"


#include "appmgr.h"
#include "appbase.h"
#include "transportstream.h"
#include "networksearch.h"
#include "player.h"

#include "appengrpc.h"
#include "playerserver.h"

#if(defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
#else
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
#endif

static void IpCallback(void* user_data, PLAYER_UPDATE player_update);

SYSTEM_STATUS ENGAPIPlayerStop_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    uint32_t msg_len        = 0u;
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    STATUS api_status       = ERROR;
    PLAYER_INSTANCE player_instance = 0;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&player_instance);

    EPGE_DBG(("ENGAPIPlayerStop_Stub:player_instance[%#X]",player_instance));

    api_status = ENGAPIPlayerStop(player_instance);

    msg_len += IPCUtil_SizeofUint32();

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);

    EPGE_DBG(("ENGAPIPlayerStop_Stub:status[%#X]",status));

    return status;
}

SYSTEM_STATUS ENGAPIPlayerDestroy_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    uint32_t msg_len        = 0u;
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    STATUS api_status       = OK;
    PLAYER_INSTANCE player_instance = 0;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&player_instance);

    EPGE_DBG(("ENGAPIPlayerDestroy_Stub:player_instance[%#X]",player_instance));

    ENGAPIPlayerDestroy(player_instance);

    msg_len += IPCUtil_SizeofUint32();
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);

    EPGE_DBG(("ENGAPIPlayerDestroy_Stub:status[%#X]",status));

    return status;
}

SYSTEM_STATUS ENGAPIPlayerCreateInstance_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    uint32_t msg_len        = 0u;
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    STATUS api_status       = OK;
    PLAYER_INSTANCE player_instance = PLAYER_INSTANCE_INVALID;
    void* user_data = NULL;
    PLAYER_CALLBACK clbk;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&user_data);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&clbk);

    EPGE_DBG(("ENGAPIPlayerCreateInstance_Stub:user_data[%#X] clbk[%#X]",user_data,clbk));

    player_instance = ENGAPIPlayerCreateInstance(user_data, NULL);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status |= IPCUtil_SerializeUint32(msg, api_status);
    status  = IPCUtil_SerializeUint32(msg, player_instance);

    EPGE_DBG(("ENGAPIPlayerCreateInstance_Stub:status[%#X] player_instance[%#X]",
        status, player_instance));

    return status;
}

SYSTEM_STATUS ENGAPIPlayerGetUserData_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    uint32_t msg_len        = 0u;
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    STATUS api_status       = OK;
    PLAYER_INSTANCE player_instance = 0;
    void* user_data = 0;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&player_instance);

    EPGE_DBG(("ENGAPIPlayerGetUserData_Stub:player_instance[%#X]", player_instance));

    user_data = ENGAPIPlayerGetUserData(player_instance);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint32(msg, user_data);

    EPGE_DBG(("ENGAPIPlayerGetUserData_Stub:user_data[%#X] status[%#X]",user_data,status));

    return status;
}

SYSTEM_STATUS ENGAPIPlayerSetSource_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    uint32_t msg_len        = 0u;
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    STATUS api_status       = ERROR;
    PLAYER_INSTANCE player_instance = 0;
    SOURCE_DATA source_data = {0};
    int16_t     msg_data_len = 0;
    UBYTE*                      shm_data = NULL;
    UBYTE                       shm_key [APPENGRPC_SHARED_MEM_KEY_SIZE];
    ULONG                       shm_size = 0;

    EPGE_DBG(("ENGAPIPlayerSetSource_Stub"));

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&player_instance);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&source_data.type);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&shm_size);

    APPENGRPC_SHARED_MEM_KEY_CREATE(shm_key, EPGE_RPC_FUNC_ID_PLAYER_SET_SOURCE, player_instance);

    shm_data = (UBYTE*)APPENGRPC_MapSharedMemory((const UBYTE *)shm_key, (ULONG)shm_size);

    if(shm_data != NULL)
    {
        source_data.data.url = shm_data;

        EPGE_DBG(("ENGAPIPlayerSetSource_Stub: shm_key[%s] player_instance[%#X] Source_Type[%u] data_url[%s]",
            shm_key, player_instance, source_data.type, source_data.data.url));

    api_status = ENGAPIPlayerSetSource(player_instance, &source_data);

        /* Unmap, don't delete shared memory link */
         APPENGRPC_UnmapSharedMemory((const UBYTE *)shm_key);

    msg_len += IPCUtil_SizeofUint32();
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    }

    EPGE_DBG((" ENGAPIPlayerSetSource_Stub:status:[%#x] api_status[%#X] ", status,api_status));

    return status;
    }

SYSTEM_STATUS ENGAPIPlayerPlay_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    uint32_t msg_len        = 0u;
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    STATUS api_status       = ERROR;
    PLAYER_INSTANCE player_instance = 0;
    USHORT speed_num = 0;
    USHORT speed_den = 0;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&player_instance);
    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, (uint16_t *)&speed_num);
    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, (uint16_t *)&speed_den);

    EPGE_DBG(("ENGAPIPlayerPlay_Stub:player_instance[%#X] speed_num[%d] speed_den[%d]", player_instance,speed_num,speed_den));

    api_status = ENGAPIPlayerPlay(player_instance, speed_num, speed_den);

    msg_len += IPCUtil_SizeofUint32();
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);

    EPGE_DBG(("ENGAPIPlayerPlay_Stub:status[%#X]", status));

    return status;
}

SYSTEM_STATUS ENGAPIPlayerSeek_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    uint32_t msg_len        = 0u;
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    STATUS api_status       = ERROR;
    PLAYER_INSTANCE player_instance = 0;
    ULONG position = 0;
    SEEK_POS seek_pos = 0;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&player_instance);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&position);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&seek_pos);

    EPGE_DBG((" ENGAPIPlayerSeek_Stub:player_instance[%#X] position[%u] seek_pos[%u]",
        player_instance, position, seek_pos));

    api_status = ENGAPIPlayerSeek(player_instance, position, seek_pos);

    msg_len += IPCUtil_SizeofUint32();
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);

    EPGE_DBG(("ENGAPIPlayerSeek_Stub:status[%#X] ", status));

    return status;
}

SYSTEM_STATUS ENGAPIPlayerGetDuration_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    uint32_t msg_len        = 0u;
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    STATUS api_status       = ERROR;
    PLAYER_INSTANCE player_instance = 0;
    ULONG duration = 0;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&player_instance);

    EPGE_DBG(("ENGAPIPlayerGetDuration:player_instance[%#X]",player_instance));

    api_status = ENGAPIPlayerGetDuration(player_instance, &duration);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint32(msg, duration);

    EPGE_DBG((" ENGAPIPlayerGetDuration_Stub:duration[%u] status[%#X]",duration,status));

    return status;
}

SYSTEM_STATUS ENGAPIPlayerGetPosition_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    uint32_t msg_len        = 0u;
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    STATUS api_status       = ERROR;
    PLAYER_INSTANCE player_instance = 0;
    ULONG position = 0;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&player_instance);

    api_status = ENGAPIPlayerGetPosition(player_instance, &position);

    EPGE_DBG((" ENGAPIPlayerGetPosition_Stub:player_instance[%#X]",player_instance));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint32(msg, position);

    EPGE_DBG((" ENGAPIPlayerGetPosition_Stub:position[%u] status[%#x] ",position,status));

    return status;
}

SYSTEM_STATUS ENGAPIPlayerGetState_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    uint32_t msg_len        = 0u;
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    STATUS api_status       = OK;
    PLAYER_INSTANCE player_instance = 0;
    APP_PLAYER_STATE player_state = APP_PLAYER_STATE_ERROR;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&player_instance);

    EPGE_DBG((" ENGAPIPlayerGetState:player_instance[%#X]",player_instance));

    player_state = ENGAPIPlayerGetState(player_instance);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint32(msg, player_state);

    EPGE_DBG((" ENGAPIPlayerGetState_Stub:status :player_state[%u] status[%#x]", player_state,status));

    return status;
}

SYSTEM_STATUS ENGAPIPlayerGetError_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    uint32_t msg_len        = 0u;
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    STATUS api_status       = OK;
    PLAYER_INSTANCE player_instance = 0;
    APP_PLAYER_STATE player_error = APP_PLAYER_STATE_ERROR;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&player_instance);

    player_error = ENGAPIPlayerGetError(player_instance);

    EPGE_DBG((" ENGAPIPlayerGetError_Stub:player_instance[%#X]",player_instance));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint32(msg, player_error);

    EPGE_DBG((" ENGAPIPlayerGetError_Stub:player_error[%#X] status[%#X]", player_error,status));

    return status;
}

SYSTEM_STATUS ENGAPIPlayerServerRegistercallback_Stub(uint32_t msg_id,
                                                      uint8_t *pl,
                                                      uint32_t pl_sz,
                                                      IPCUtil_Message *msg)
{
    PLAYER_INSTANCE player_instance = 0;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&player_instance);

    EPGE_DBG((" ENGAPIPlayerServerRegistercallback_Stub:player_instance[%#X]",player_instance));

    ENGAPIRegisterPlayercallback(player_instance,(PLAYER_CALLBACK)IpCallback);
    return SYSTEM_STATUS_OK;
}

static void IpCallback(void* user_data, PLAYER_UPDATE player_update)
{
    IPCUtil_Message msg     = {0};
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    uint32_t msg_len        = 0u;

    EPGE_DBG(("IpCallback:user_data[%#X] player_update[%u]",user_data,player_update));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();

    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(&msg, EPGE_EVENT_ID_IP_PLAYER_UPDATE);
    status |= IPCUtil_SerializeUint32(&msg, user_data);
    status |= IPCUtil_SerializeUint32(&msg, player_update);

    if (status == SERIALIZE_OK )
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_NOTIFY_EVENT;
        status = APPENGRPCSERVER_SendMsgToClient(IPC_MSG_TYPE_ASYNC, &msg);
    }

    IPCUtil_FreeMessage(&msg);
    EPGE_DBG(("IpCallback:status[%#X]",status));
}

#endif /* defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK) */

