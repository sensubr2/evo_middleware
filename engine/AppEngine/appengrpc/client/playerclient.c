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
*  Task/Module Name    :  Player client Interface
*  File Name           :  playerclient.c
*  Author              :  Karthiraman R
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

/* AppEngine includes */
#include "appmgr.h"
#include "appbase.h"
#include "transportstream.h"
#include "networksearch.h"
#include "player.h"


#include "appengrpc.h"
#include "appengrpcclient.h"
#include "appvod.h"

#if(defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
#else
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
#endif

void PLAYERCLIENT_HandlePlayerUpdateStub(_in_ void *payload, _in_ void *clbk_fp)
{
    uint32_t player_update;
    uint32_t userdata;
    const uint8_t *arg = payload;

    if( clbk_fp != NULL )
    {
        arg = IPCUtil_DeserializeUint32(arg, &userdata);
        arg = IPCUtil_DeserializeUint32(arg, &player_update);

        ((PLAYER_CALLBACK)clbk_fp)((void*)userdata,player_update);
    }

    EPGE_DBG((" PLAYERCLIENT_HandlePlayerUpdateStub userdata[%#X] player_update[%u]",userdata,player_update));

    return;
}

STATUS ENGAPIPlayerStop(_in_ PLAYER_INSTANCE player_instance)
{
    SYSTEM_STATUS stat   = SERIALIZE_FAILURE;
    IPCUtil_Message msg  = {0};
    uint32_t msg_len     = 0u;
    uint32_t msg_out_len = 0;
    const uint8_t *args  = NULL;
    uint32_t status      = ERROR;

    msg_len += IPCUtil_SizeofUint32();
    msg_out_len += IPCUtil_SizeofUint32();
    IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

    stat = IPCUtil_SerializeUint32(&msg, player_instance);
    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_PLAYER_STOP;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }

    EPGE_DBG((" ENGAPIPlayerStop status: player_instance[%#X] status[%#x]",player_instance,status));
    IPCUtil_FreeMessage(&msg);
    return status;
}

void ENGAPIPlayerDestroy(_in_ PLAYER_INSTANCE player_instance)
{
    SYSTEM_STATUS stat   = SERIALIZE_FAILURE;
    IPCUtil_Message msg  = {0};
    uint32_t msg_len     = 0u;
    uint32_t msg_out_len = 0;
    const uint8_t *args  = NULL;
    uint32_t status      = ERROR;

    msg_len += IPCUtil_SizeofUint32();
    msg_out_len += IPCUtil_SizeofUint32();
    IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

    stat = IPCUtil_SerializeUint32(&msg, player_instance);
    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_PLAYER_DESTROY;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }

    EPGE_DBG((" ENGAPIPlayerDestroy:status[%#x]", status));
    IPCUtil_FreeMessage(&msg);
}

PLAYER_INSTANCE ENGAPIPlayerCreateInstance(_in_ void *user_data, _in_ PLAYER_CALLBACK clbk)
{
    SYSTEM_STATUS stat   = SERIALIZE_FAILURE;
    IPCUtil_Message msg  = {0};
    IPCUtil_Message msg_reg  = {0};
    uint32_t msg_len     = 0u;
    uint32_t msg_out_len = 0;
    const uint8_t *args  = NULL;
    uint32_t status      = ERROR;
    PLAYER_INSTANCE player_instance = PLAYER_INSTANCE_INVALID;

    msg_len += 2 * IPCUtil_SizeofUint32();
    msg_out_len += IPCUtil_SizeofUint32();
    msg_out_len += IPCUtil_SizeofUint32();
    IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

    stat = IPCUtil_SerializeUint32(&msg, user_data);
    stat |= IPCUtil_SerializeUint32(&msg, clbk);

    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_PLAYER_CREATE_INSTANCE;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (status == OK)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint32(args, &player_instance);
        }

        if(player_instance != PLAYER_INSTANCE_INVALID)
        {
            msg_len = IPCUtil_SizeofUint32();
            msg_len += IPCUtil_SizeofUint8();
            msg_len += IPCUtil_SizeofUint32();
            IPCUtil_AllocateMessage(&msg_reg, msg_len, 0);

            stat = IPCUtil_SerializeUint32(&msg_reg, EPGE_EVENT_ID_IP_PLAYER_UPDATE);
            stat |= IPCUtil_SerializeUint8(&msg_reg, TRUE);
            stat |= IPCUtil_SerializeUint32(&msg_reg, player_instance);

            if (SERIALIZE_OK == stat)
            {
                *(msg_reg.msg_id) = EPGE_RPC_FUNC_ID_REG_CLBK;
                status = APPLISTENER_RegisterCallbackWithInfo(EPGE_EVENT_ID_IP_PLAYER_UPDATE, clbk,&msg_reg);
            }
            IPCUtil_FreeMessage(&msg_reg);            
        }
    }

    IPCUtil_FreeMessage(&msg);
    EPGE_DBG((" ENGAPIPlayerCreateInstance:player_instance[%#X] status[%#X]",player_instance,status));

    return player_instance;
}

void* ENGAPIPlayerGetUserData(_in_ PLAYER_INSTANCE player_instance)
   {
    SYSTEM_STATUS stat   = SERIALIZE_FAILURE;
    IPCUtil_Message msg  = {0};
    uint32_t msg_len     = 0u;
    uint32_t msg_out_len = 0;
    const uint8_t *args  = NULL;
    uint32_t status      = ERROR;
    void *user_data      = NULL;

    msg_len += IPCUtil_SizeofUint32();
    msg_out_len +=IPCUtil_SizeofUint32();
    msg_out_len += IPCUtil_SizeofUint32();
    IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

    stat = IPCUtil_SerializeUint32(&msg, player_instance);
    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_PLAYER_GET_USERDATA;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (status == OK)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint32(args, &user_data);
        }
    }
    IPCUtil_FreeMessage(&msg);
    EPGE_DBG((" ENGAPIPlayerGetUserData:user_data[%#X]",user_data));
    return user_data;
}

STATUS ENGAPIPlayerSetSource(_in_ PLAYER_INSTANCE player_instance, _in_ SOURCE_DATA* source_data)
{
    SYSTEM_STATUS stat   = SERIALIZE_FAILURE;
    IPCUtil_Message msg  = {0};
    uint32_t msg_len     = 0u;
    uint32_t msg_out_len = 0;
    const uint8_t *args  = NULL;
    uint32_t status      = ERROR;
    UBYTE*              shm_data = NULL;
    UBYTE               shm_key [APPENGRPC_SHARED_MEM_KEY_SIZE] = {0};
    ULONG               shm_size;

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();

    shm_size = ( strlen(source_data->data.url) + 1 );

    EPGE_DBG((" ENGAPIPlayerSetSource:Data_url[%s]",source_data->data.url));

    msg_out_len += IPCUtil_SizeofUint32();
    IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

    APPENGRPC_SHARED_MEM_KEY_CREATE(shm_key, EPGE_RPC_FUNC_ID_PLAYER_SET_SOURCE, player_instance);

    shm_data = (UBYTE*)APPENGRPC_AllocSharedMemory((const UBYTE *)shm_key, (ULONG)shm_size);

    EPGE_DBG((" ENGAPIPlayerSetSource: shm_key[%s] shm_data[%#X] shm_size[%u]",
    shm_key, shm_data, shm_size));

    if(shm_data != NULL)
    {
        stat = IPCUtil_SerializeUint32(&msg, player_instance);
        stat |= IPCUtil_SerializeUint32(&msg, source_data->type);
        stat |= IPCUtil_SerializeUint32(&msg, shm_size);

        memset(shm_data,0,shm_size);
        memcpy(shm_data,source_data->data.url,(shm_size-1));

        /* Flush shared memory to avoid coherence */
        APPENGRPC_FlushSharedMemory(shm_data, shm_size);

        EPGE_DBG((" ENGAPIPlayerSetSource: SHM URL[%s]",shm_data));

        if (SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_PLAYER_SET_SOURCE;
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        }

        APPENGRPC_FreeSharedMemory((const UBYTE *)shm_key);
    }

    IPCUtil_FreeMessage(&msg);
    EPGE_DBG((" ENGAPIPlayerSetSource:status[%#X]",status));
    return status;
}

STATUS ENGAPIPlayerPlay(_in_ PLAYER_INSTANCE player_instance, _in_ SHORT speed_num, USHORT speed_den)
{
    SYSTEM_STATUS stat   = SERIALIZE_FAILURE;
    IPCUtil_Message msg  = {0};
    uint32_t msg_len     = 0u;
    uint32_t msg_out_len = 0;
    const uint8_t *args  = NULL;
    uint32_t status      = ERROR;

    msg_len += IPCUtil_SizeofUint32();
    msg_len += 2 * IPCUtil_SizeofUint16();
    msg_out_len += IPCUtil_SizeofUint32();
    IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

    stat = IPCUtil_SerializeUint32(&msg, player_instance);
    stat |= IPCUtil_SerializeUint16(&msg, speed_num);
    stat |= IPCUtil_SerializeUint16(&msg, speed_den);
    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_PLAYER_PLAY;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }

    IPCUtil_FreeMessage(&msg);
    EPGE_DBG((" ENGAPIPlayerPlay:status[%#X]",status));
    return status;
}

STATUS ENGAPIPlayerSeek(_in_ PLAYER_INSTANCE player_instance, _in_ ULONG position, _in_ SEEK_POS seek_pos)
{
    SYSTEM_STATUS stat   = SERIALIZE_FAILURE;
    IPCUtil_Message msg  = {0};
    uint32_t msg_len     = 0u;
    uint32_t msg_out_len = 0;
    const uint8_t *args  = NULL;
    uint32_t status      = ERROR;

    msg_len += IPCUtil_SizeofUint32();
    msg_len += 2 * IPCUtil_SizeofUint32();
    msg_out_len += IPCUtil_SizeofUint32();
    IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

    stat = IPCUtil_SerializeUint32(&msg, player_instance);
    stat |= IPCUtil_SerializeUint32(&msg, position);
    stat |= IPCUtil_SerializeUint32(&msg, seek_pos);
    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_PLAYER_SEEK;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }

    IPCUtil_FreeMessage(&msg);
    EPGE_DBG((" ENGAPIPlayerSeek:status[%#X]",status));
    return status;
}

STATUS ENGAPIPlayerGetDuration(_in_ PLAYER_INSTANCE player_instance, _out_ ULONG* duration)
{
    SYSTEM_STATUS stat   = SERIALIZE_FAILURE;
    IPCUtil_Message msg  = {0};
    uint32_t msg_len     = 0u;
    uint32_t msg_out_len = 0;
    const uint8_t *args  = NULL;
    uint32_t status      = ERROR;

    msg_len += IPCUtil_SizeofUint32();
    msg_out_len += IPCUtil_SizeofUint32();
    IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

    stat = IPCUtil_SerializeUint32(&msg, player_instance);
    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_PLAYER_GET_DURATION;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (status == OK)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeInt32(args, duration);
        }
    }

    IPCUtil_FreeMessage(&msg);
    EPGE_DBG((" ENGAPIPlayerGetDuration:status[%#X] duration[%u]", status, *duration));
    return status;
}

STATUS ENGAPIPlayerGetPosition(_in_ PLAYER_INSTANCE player_instance, _out_ ULONG* position)
{
    SYSTEM_STATUS stat   = SERIALIZE_FAILURE;
    IPCUtil_Message msg  = {0};
    uint32_t msg_len     = 0u;
    uint32_t msg_out_len = 0;
    const uint8_t *args  = NULL;
    uint32_t status      = ERROR;

    msg_len += IPCUtil_SizeofUint32();
    msg_out_len += IPCUtil_SizeofUint32();
    IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

    stat = IPCUtil_SerializeUint32(&msg, player_instance);
    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_PLAYER_GET_POSITION;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (status == OK)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeInt32(args, position);
        }
    }

    IPCUtil_FreeMessage(&msg);
    EPGE_DBG((" ENGAPIPlayerGetPosition:status[%#X]",status));
    return status;
}

APP_PLAYER_STATE ENGAPIPlayerGetState(_in_ PLAYER_INSTANCE player_instance)
{
    SYSTEM_STATUS stat   = SERIALIZE_FAILURE;
    IPCUtil_Message msg  = {0};
    uint32_t msg_len     = 0u;
    uint32_t msg_out_len = 0;
    const uint8_t *args  = NULL;
    uint32_t status      = ERROR;
    APP_PLAYER_STATE player_state = APP_PLAYER_STATE_ERROR;

    EPGE_DBG((" ENGAPIPlayerGetState:player_state:player_instance[%#X]",player_instance));

    msg_len += IPCUtil_SizeofUint32();
    msg_out_len += IPCUtil_SizeofUint32();
    IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

    stat = IPCUtil_SerializeUint32(&msg, player_instance);
    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_PLAYER_GET_STATE;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (status == OK)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeInt32(args, &player_state);
        }
    }

    IPCUtil_FreeMessage(&msg);
    EPGE_DBG((" ENGAPIPlayerGetState:player_state[%u]",player_state));
    return player_state;
}

STATUS ENGAPIPlayerGetError(_in_ PLAYER_INSTANCE player_instance)
{
    SYSTEM_STATUS stat   = SERIALIZE_FAILURE;
    IPCUtil_Message msg  = {0};
    uint32_t msg_len     = 0u;
    uint32_t msg_out_len = 0;
    const uint8_t *args  = NULL;
    uint32_t status      = ERROR;
    APP_PLAYER_STATE player_error = APP_PLAYER_STATE_ERROR;

    msg_len += IPCUtil_SizeofUint32();
    msg_out_len += IPCUtil_SizeofUint32();
    IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

    stat = IPCUtil_SerializeUint32(&msg, player_instance);
    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_PLAYER_GET_ERROR;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (status == OK)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeInt32(args, &player_error);
        }
    }

    IPCUtil_FreeMessage(&msg);
    EPGE_DBG((" ENGAPIPlayerGetPosition:player_error[%#X]",player_error));
    return player_error;
}
#endif /* defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK) */


