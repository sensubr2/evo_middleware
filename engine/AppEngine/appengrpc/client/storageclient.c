/******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  SARFTEngine                                         *
*  Task/Module Name    :  Native Part of storage setting Module               *
*  File Name           :  storageclient.c                                     *
*  Author              :  Vamsi
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Storge Module                *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.00  $$Author:   mitritiusj  $$Date:   May 9 2012 18:49:02  $ *
*                                                                             *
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
#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apinvram.h"
#include "apievent.h"
#include "apitype.h"
#include "apinvram.h"
#include "apievent.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apiprov.h"
#include "apiinit.h"
#include "apiipc.h"
#include "locator.h"

#include "appbase.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "appbase.h"
#include "storage.h"

#include "appengrpc.h"
#include "appengrpcclient.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
    #define EPGE_ENTRY_DBG(params)
    #define EPGE_EXIT_DBG(params)
#else
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
    #define EPGE_ENTRY_DBG(params)
    #define EPGE_EXIT_DBG(params)
#endif

/* Resets the settings based on the input nv items array */
STATUS ENGAPIStorageResetSettings(_in_ NVRAM_RESET_SETTINGS *reset_item_list)
{
    STATUS              status  = ERROR;
    SYSTEM_STATUS       stat    = SERIALIZE_FAILURE;
    IPCUtil_Message     msg     = {0};
    uint32_t            msg_len = 0u;
    UBYTE*              shm_data = NULL;
    UBYTE               shm_key [APPENGRPC_SHARED_MEM_KEY_SIZE] = {0};
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    ULONG               shm_size= (E_NV_MAX_ITEM*sizeof(NVRAM_RESET_SETTINGS));
#else
    USHORT              itemCount = 0;
    ULONG               shm_size= (NV_MAX_ITEM*sizeof(NVRAM_RESET_SETTINGS));
    USHORT              *shm_data_ex = NULL;
#endif
    ULONG               shm_size_ex = 0;

    EPGE_ENTRY_DBG(("ENGAPIStorageResetSettings"));
    if (NULL != reset_item_list)
    {
        APPENGRPC_SHARED_MEM_KEY_CREATE(shm_key, EPGE_RPC_FUNC_ID_RESET_SETTINGS,0);
#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
        for (itemCount=0; itemCount < NV_MAX_ITEM; itemCount++) /*MAPPER_STRUCT_ITEM_ARRAY_INFO*/
        {
            if(NULL != reset_item_list[itemCount].reset_item_list)
            {
                shm_size_ex += (reset_item_list[itemCount].reset_item_list->list_size)*sizeof(USHORT);/*for item list_array*/
                shm_size_ex += sizeof(USHORT);/*for item list size*/
            }
        }
#endif/* not define FEATURE_EPGE_NVRAM_TLV_FORMAT */
        shm_data = (UBYTE*)APPENGRPC_AllocSharedMemory((const UBYTE *)shm_key, (ULONG)(shm_size+shm_size_ex));
        if (shm_data != NULL)
        {
            msg_len += sizeof(ULONG);/*shm_size*/
            msg_len += sizeof(ULONG);/*shm_size_ex*/
            IPCUtil_AllocateMessage(&msg, msg_len, 0);

            stat = IPCUtil_SerializeUint32(&msg, shm_size);
            stat = IPCUtil_SerializeUint32(&msg, shm_size_ex);
            if(SERIALIZE_OK == stat)
            {
                *(msg.msg_id) = EPGE_RPC_FUNC_ID_RESET_SETTINGS;

                /* Copy from user memory to shared memory */
                memcpy(shm_data, reset_item_list, shm_size);
#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
                if(0 < shm_size_ex)
                {
                    shm_data_ex = (USHORT *)(&shm_data[shm_size]);
                    for (itemCount=0; itemCount < NV_MAX_ITEM; itemCount++)
                    {
                        if(NULL == reset_item_list[itemCount].reset_item_list)
                            continue;

                        if((NULL != reset_item_list[itemCount].reset_item_list->list_array) && (0 < reset_item_list[itemCount].reset_item_list->list_size))
                        {
                            shm_data_ex[0] = reset_item_list[itemCount].reset_item_list->list_size;
                            memcpy((char *)(&shm_data_ex[1]), (char *)reset_item_list[itemCount].reset_item_list->list_array, (*shm_data_ex)*sizeof(USHORT));
                        }
                        else
                        {
                            shm_data_ex[0] = 0;
                        }
                        shm_data_ex = (USHORT *)(&shm_data_ex[shm_data_ex[0]+1]);
                    }
                }
#endif/* not define FEATURE_EPGE_NVRAM_TLV_FORMAT */

                /* Flush shared memory, so that reader don't find any coherance */
                APPENGRPC_FlushSharedMemory(shm_data, (shm_size+shm_size_ex));
                status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
            }
            IPCUtil_FreeMessage(&msg);
            APPENGRPC_FreeSharedMemory((const UBYTE *)shm_key);
        }
        else
        {
            status = ERROR;
            EPGE_ERROR_DBG(("ENGAPIStorageResetSettings: Shared Memory Allocation Failed. size [%lu]", (shm_size+shm_size_ex)));
        }
    }
    else
    {
        EPGE_DBG(("ENGAPIStorageResetSettings input is NULL"));
        status = ERROR;
    }

    EPGE_EXIT_DBG(("ENGAPIStorageResetSettings"));
    return status;
}

STATUS ENGAPIStorageSetAudVolBasedOnCurrentVol(_in_ USHORT  volume, _in_ BOOLEAN force_unmute)
{
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    IPCUtil_Message msg = {0};
    uint32_t msg_len    = 0u;
    STATUS status       = ERROR;

    EPGE_DBG((" ENGAPIStorageSetAudVolBasedOnCurrentVol "));
    msg_len += IPCUtil_SizeofUint16();
    msg_len += IPCUtil_SizeofUint8();
    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    stat = IPCUtil_SerializeUint16(&msg, volume);
    stat |= IPCUtil_SerializeUint8(&msg, force_unmute);
    if(SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_SET_AUDIO_VOLUME_BASED_ON_CURRENT_VOL;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }
    EPGE_DBG(("Called Client_SendMsg function and returned status %d.", status));
    IPCUtil_FreeMessage(&msg);
    return status;
}


STATUS ENGAPIStorageSetAudioVolume(_in_ USHORT  volume, _in_ BOOLEAN force_unmute)
{
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    IPCUtil_Message msg = {0};
    uint32_t msg_len    = 0u;
    STATUS status       = ERROR;

    EPGE_DBG((" ENGAPIStorageSetAudioVolume "));
    msg_len += IPCUtil_SizeofUint16();
    msg_len += IPCUtil_SizeofUint8();
    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    stat = IPCUtil_SerializeUint16(&msg, volume);
    stat |= IPCUtil_SerializeUint8(&msg, force_unmute);
    if(SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_SET_AUDIO_VOLUME;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }

    EPGE_DBG(("Called Client_SendMsg function and returned status %d.", status));
    IPCUtil_FreeMessage(&msg);
    return status;
}

STATUS ENGAPIStorageGetAudioVolume(_out_ USHORT *percentage_level)
{
    IPCUtil_Message msg = {0};
    uint32_t msg_out_len= 0;
    const uint8_t *args = NULL;
    uint32_t status     = ERROR;

    EPGE_DBG((" ENGAPIStorageGetAudioVolume "));

    if (percentage_level != NULL)
    {
        msg_out_len += sizeof(USHORT);
        IPCUtil_AllocateMessage(&msg, 0, msg_out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_AUDIO_VOLUME;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint16(args, percentage_level);
        }
        IPCUtil_FreeMessage(&msg);
    }
    EPGE_DBG(("Called Client_SendMsg function and returned status %d ", status));
    return status;
}

STATUS ENGAPIStorageGetVideoGuardControl(_out_ PERSISTENT_VIDEOGUARD_CONTROL* video_guard_control)
{
    IPCUtil_Message msg  = {0};
    uint32_t msg_out_len = 0;
    const uint8_t *args  = NULL;
    STATUS status      = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStorageGetVideoGuardControl"));

    if (NULL != video_guard_control)
    {
        msg_out_len += sizeof(PERSISTENT_VIDEOGUARD_CONTROL);

        IPCUtil_AllocateMessage(&msg, 0, msg_out_len);

        *msg.msg_id = EPGE_RPC_FUNC_ID_GET_TV_CONTROL_PARAMS;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeSerializeData(args, (uint8_t*)video_guard_control,
                                           sizeof(PERSISTENT_VIDEOGUARD_CONTROL));
        }

        IPCUtil_FreeMessage(&msg);
    }
    EPGE_EXIT_DBG((" ENGAPIStorageGetVideoGuardControl"));
    return status;
}

#ifdef ENABLE_ADV_REMIND_SUPPORT
STATUS ENGAPIStorageSetReminderAttributes(_in_ STORAGE_NVRAM_REMINDER_ATTRIBUTES * rem_attributes)
{
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    IPCUtil_Message msg = {0};
    STATUS status       = ERROR;

    EPGE_DBG((" ENGAPIStorageSetReminderAttributes "));

    if (NULL != rem_attributes)
    {
        IPCUtil_AllocateMessage(&msg, sizeof(STORAGE_NVRAM_REMINDER_ATTRIBUTES), 0);

        stat = IPCUtil_SerializeData(&msg, (uint8_t *)rem_attributes, sizeof(STORAGE_NVRAM_REMINDER_ATTRIBUTES));

        if (stat == SERIALIZE_OK)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_STORAGE_SET_REMINDER_ATTRIBUTES;

            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        }
        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG(("Called Client_SendMsg function and returned status %d", status));
    return status;
}

STATUS ENGAPIStorageGetReminderAttributes(_out_ STORAGE_NVRAM_REMINDER_ATTRIBUTES * rem_attributes)
{
    IPCUtil_Message msg = {0};
    uint32_t msg_out_len= 0;
    const uint8_t *args = NULL;
    uint32_t status     = ERROR;

    EPGE_DBG((" ENGAPIStorageGetReminderAttributes "));

    if (NULL != rem_attributes)
    {
        msg_out_len += sizeof(STORAGE_NVRAM_REMINDER_ATTRIBUTES);
        IPCUtil_AllocateMessage(&msg, 0, msg_out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_STORAGE_GET_REMINDER_ATTRIBUTES;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeSerializeData(args, (uint8_t *)rem_attributes, sizeof(STORAGE_NVRAM_REMINDER_ATTRIBUTES));
        }
        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG(("Called Client_SendMsg function and returned status %d ", status));
    return status;
}
#endif

STATUS ENGAPIStorageGetAudioControl(_out_ PERSISTENT_AUDIO_CONTROL *audio_control)
{
    IPCUtil_Message     msg = {0};
    uint32_t            status = ERROR;
    uint32_t            msg_out_len = 0u;
    const uint8_t       *args = NULL;

    EPGE_DBG(("ENGAPIStorageGetAudioControl Enter"));

    if(NULL != audio_control)
    {
        msg_out_len += sizeof(PERSISTENT_AUDIO_CONTROL);

        IPCUtil_AllocateMessage(&msg, 0, msg_out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_STORAGE_GET_AUDIO_CONTROL;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeSerializeData(args, (uint8_t *)audio_control, sizeof(PERSISTENT_AUDIO_CONTROL));
            EPGE_DBG(("prefAudioLang[%.3s]\n", audio_control->prefAudioLang[0].lang));
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG(("ENGAPIStorageGetAudioControl:EXIT "));
    return status;
}

STATUS ENGAPIStorageSetAudioControl(_in_ PERSISTENT_AUDIO_CONTROL *audio_control)
{
    IPCUtil_Message     msg = {0};
    SYSTEM_STATUS       stat  = SERIALIZE_FAILURE;
    uint32_t            status = ERROR;
    uint32_t            msg_in_len = 0u;

    EPGE_DBG(("ENGAPIStorageGetAudioControl Enter"));
    if(NULL != audio_control)
    {
        msg_in_len += sizeof(PERSISTENT_AUDIO_CONTROL);
        IPCUtil_AllocateMessage(&msg, msg_in_len, 0);
        EPGE_DBG(("prefAudioLang[%.3s]\n", audio_control->prefAudioLang[0].lang));
        stat = IPCUtil_SerializeData(&msg, (uint8_t *)audio_control, sizeof(PERSISTENT_AUDIO_CONTROL));
        if(SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_STORAGE_SET_AUDIO_CONTROL;

            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
            if (OK != status)
            {
                EPGE_ERROR_DBG(("status[%d]\n", status));
            }
        }
        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG(("ENGAPIStorageGetAudioControl:EXIT "));
    return status;
}

STATUS ENGAPIStorageGetOSDControl (_out_ PERSISTENT_OSD_CONTROL* osd_control)
{
    IPCUtil_Message     msg = {0};
    uint32_t            status = ERROR;
    uint32_t            msg_out_len = 0u;
    const uint8_t       *args = NULL;

    EPGE_DBG(("ENGAPIStorageGetOSDControl Enter"));

    if(NULL != osd_control)
    {
        msg_out_len += sizeof(PERSISTENT_OSD_CONTROL);

        IPCUtil_AllocateMessage(&msg, 0, msg_out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_STORAGE_GET_OSD_CONTROL;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeSerializeData(args, (uint8_t *)osd_control, sizeof(PERSISTENT_OSD_CONTROL));
            EPGE_DBG(("displayLanguage[%.3s]\n", osd_control->displayLanguage.lang));
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG(("ENGAPIStorageGetOSDControl:EXIT "));
    return status;
}

STATUS ENGAPIStorageSetOSDControl (_in_ PERSISTENT_OSD_CONTROL* osd_control)
{
    IPCUtil_Message     msg = {0};
    SYSTEM_STATUS       stat  = SERIALIZE_FAILURE;
    STATUS              status = ERROR;
    uint32_t            msg_in_len = 0u;

    EPGE_DBG(("ENGAPIStorageSetOSDControl Enter"));

    if(NULL != osd_control)
    {
        msg_in_len += sizeof(PERSISTENT_OSD_CONTROL);
        IPCUtil_AllocateMessage(&msg, msg_in_len, 0);
        EPGE_DBG(("displayLanguage[%.3s]\n", osd_control->displayLanguage.lang));
        stat = IPCUtil_SerializeData(&msg, (uint8_t *)osd_control, sizeof(PERSISTENT_OSD_CONTROL));
        if(SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_STORAGE_SET_OSD_CONTROL;

            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
            if (OK != status)
            {
                EPGE_ERROR_DBG(("status[%d]\n", status));
            }
        }
        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG(("ENGAPIStorageSetOSDControl:EXIT "));
    return status;
}

#ifdef FEATURE_SELECT_NETWORK_INTERFACE
STATUS ENGAPIStorageGetReturnPathConfiguration(_out_ PERSISTENT_RETURNPATH_CONFIG *retpath_config)
{
    IPCUtil_Message     msg = {0};
    STATUS              status = ERROR;
    uint32_t            msg_out_len = 0u;
    const uint8_t       *args = NULL;

    EPGE_DBG(("ENGAPIStorageGetReturnPathConfiguration Enter"));

    if(NULL != retpath_config)
    {
        msg_out_len += sizeof(PERSISTENT_RETURNPATH_CONFIG);

        IPCUtil_AllocateMessage(&msg, 0, msg_out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_STORAGE_GET_RETURN_PATH_CONFIG;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint8(args, (uint8_t *)&retpath_config->device_type);
            args = IPCUtil_DeserializeUint16(args, (uint16_t *)&retpath_config->port_index);
            EPGE_DBG(("device_type[%d] port_index[%d]\n", retpath_config->device_type, retpath_config->port_index));
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG(("ENGAPIStorageGetReturnPathConfiguration:EXIT "));
    return status;
}

STATUS ENGAPIStorageSetReturnPathConfiguration(_in_ PERSISTENT_RETURNPATH_CONFIG* retpath_config)
{
    IPCUtil_Message     msg = {0};
    SYSTEM_STATUS       stat  = SERIALIZE_FAILURE;
    STATUS              status = ERROR;
    uint32_t            msg_in_len = 0u;

    EPGE_DBG(("ENGAPIStorageSetReturnPathConfiguration Enter"));

    if(NULL != retpath_config)
    {
        msg_in_len += sizeof(PERSISTENT_RETURNPATH_CONFIG);
        IPCUtil_AllocateMessage(&msg, msg_in_len, 0);
        EPGE_DBG(("device_type[%d] port_index[%d]\n", retpath_config->device_type, retpath_config->port_index));

        stat  = IPCUtil_SerializeUint8(&msg, retpath_config->device_type);
        stat |= IPCUtil_SerializeUint16(&msg, retpath_config->port_index);
        if(SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_STORAGE_SET_RETURN_PATH_CONFIG;

            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
            if (OK != status)
            {
                EPGE_ERROR_DBG(("status[%d]\n", status));
            }
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG(("ENGAPIStorageSetReturnPathConfiguration:EXIT "));
    return status;
}
#endif

STATUS ENGAPIStorageSetLastTunedChannel(_in_ SERVICE_CHANNEL_NUM last_tuned_channel)
{
    uint32_t status     = ERROR;
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    IPCUtil_Message msg = {0};
    uint32_t inLen    = 0u;

    EPGE_DBG(("ENGAPIStorageSetLastTunedChannel  last_tuned_channel=%d ",last_tuned_channel));

    inLen += sizeof(SERVICE_CHANNEL_NUM);

    IPCUtil_AllocateMessage(&msg, inLen, 0);
    *(msg.msg_id) = EPGE_RPC_FUNC_ID_STORAGE_SET_LASTTUNED_CHANNEL;
    stat = IPCUtil_SerializeData(&msg, (uint8_t *)&last_tuned_channel, sizeof(SERVICE_CHANNEL_NUM));
    if(SERIALIZE_OK == stat)
    {
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }
    EPGE_DBG(("ENGAPIStorageSetLastTunedChannel status=%d\n",status));
    IPCUtil_FreeMessage(&msg);
    return status;
}


STATUS ENGAPIStorageGetLastTunedChannel(_out_ SERVICE_CHANNEL_NUM *last_tuned_channel)
{
    uint32_t status     = ERROR;
    IPCUtil_Message msg = {0};
    const uint8_t *args = NULL;
    uint32_t outLen    = 0u;


    EPGE_DBG(("ENGAPIStorageGetLastTunedChannel \n"));
    if (NULL!= last_tuned_channel)
    {
        *last_tuned_channel =0;
        outLen += sizeof(SERVICE_CHANNEL_NUM);

        IPCUtil_AllocateMessage(&msg, 0, outLen);
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_STORAGE_GET_LASTTUNED_CHANNEL;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        EPGE_DBG(("APPENGRPCCLIENT_SendMsgToServer status=%d \n",status));
        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeSerializeData(args, (uint8_t *)last_tuned_channel, sizeof(SERVICE_CHANNEL_NUM));
        }

        IPCUtil_FreeMessage(&msg);
    }
    EPGE_DBG(("ENGAPIStorageGetLastTunedChannel last_tuned_channel =%d status=%d\n",*last_tuned_channel,status));
    return status;
}

#ifdef FEATURE_IP_SUPPORT

STATUS ENGAPIStorageSetIPConfigControl(_in_ PERSISTENT_IPCONFIG_CONTROL *ip_config_control)
{
    uint32_t status     = ERROR;
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    IPCUtil_Message msg = {0};
    uint32_t inLen    = 0u;

    EPGE_DBG(("ENGAPIStorageSetIPConfigControl \n"));
    if(NULL != ip_config_control)
    {
        inLen += sizeof(PERSISTENT_IPCONFIG_CONTROL);

        IPCUtil_AllocateMessage(&msg, inLen, 0);
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_STORAGE_SET_IPCONFIG_CONTROL;
        stat = IPCUtil_SerializeData(&msg, (uint8_t *)ip_config_control, sizeof(PERSISTENT_IPCONFIG_CONTROL));
        if(SERIALIZE_OK == stat)
        {
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG(("ENGAPIStorageSetIPConfigControl status=%d\n",status));
    return status;
}


STATUS ENGAPIStorageGetIPConfigControl(_out_ PERSISTENT_IPCONFIG_CONTROL *ip_config_control)
{
    uint32_t status     = ERROR;
    IPCUtil_Message msg = {0};
    const uint8_t *args = NULL;
    uint32_t outLen    = 0u;

    EPGE_DBG(("ENGAPIStorageGetIPConfigControl \n"));
    if(NULL != ip_config_control)
    {
        outLen += sizeof(PERSISTENT_IPCONFIG_CONTROL);

        IPCUtil_AllocateMessage(&msg, 0, outLen);
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_STORAGE_GET_IPCONFIG_CONTROL;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeSerializeData(args, (uint8_t *)ip_config_control, sizeof(PERSISTENT_IPCONFIG_CONTROL));
        }

        IPCUtil_FreeMessage(&msg);
    }
    EPGE_DBG(("ENGAPIStorageGetIPConfigControl  status%d\n",status));
    return status;
}

#endif

STATUS ENGAPIStorageGetStartupEntryPointIndex (_out_ USHORT* entry_point_index, _in_ ULONG front_end_type)
{
    uint32_t status     = ERROR;
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    IPCUtil_Message msg = {0};
    uint32_t in_len= 0;
    uint32_t out_len= 0;
    const uint8_t *args = NULL;

    EPGE_DBG((" ENGAPIStorageGetStartupEntryPointIndex, ENTER "));

    if (entry_point_index != NULL)
    {
            in_len += IPCUtil_SizeofUint32();
            out_len += sizeof(USHORT);
            IPCUtil_AllocateMessage(&msg, in_len, out_len);

            *(msg.msg_id) = EPGE_RPC_FUNC_ID_STORAGE_GET_STARTUPENTRYPOINTINDEX;
            stat = IPCUtil_SerializeUint32(&msg, front_end_type);
            if(SERIALIZE_OK == stat)
            {
                status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

                if (OK == status)
                {
                    args = IPCUtil_GetOutBuffer(&msg);
                    args = IPCUtil_DeserializeUint16(args, entry_point_index);
                    EPGE_DBG(("ENGAPIStorageGetStartupEntryPointIndex(), entry_point_index [%d].",*entry_point_index));
                }
            }

            IPCUtil_FreeMessage(&msg);
    }
    EPGE_DBG(("ENGAPIStorageGetStartupEntryPointIndex, status %d ", status));
    return status;

}

STATUS ENGAPIStorageGetDeliveryDescriptor(_in_ USHORT nvram_index,
    _out_ DELIVERY_DESC *delivery_descriptor, _in_ ULONG front_end_type)
{
    uint32_t status     = ERROR;
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    IPCUtil_Message msg = {0};
    uint32_t in_len= 0;
    uint32_t out_len= 0;
    const uint8_t *args = NULL;

    EPGE_DBG((" ENGAPIStorageGetDeliveryDescriptor,ENTER "));

    if (delivery_descriptor != NULL)
    {
        in_len += IPCUtil_SizeofUint16();
        in_len += IPCUtil_SizeofUint32();
        out_len += sizeof(DELIVERY_DESC);
        IPCUtil_AllocateMessage(&msg, in_len, out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_STORAGE_GET_DELIVERYDESCRIPTOR;
        stat  = IPCUtil_SerializeUint16(&msg, nvram_index);
        stat |= IPCUtil_SerializeUint32(&msg, front_end_type);
        if(SERIALIZE_OK == stat)
        {
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeSerializeData(args, (uint8_t *)delivery_descriptor, sizeof(DELIVERY_DESC));
                EPGE_DBG(("ENGAPIStorageGetDeliveryDescriptor(), delivery_descriptor [0x%08x, 0x%08x, 0x%08x].",
                        delivery_descriptor->network.cable.frequency,
                        delivery_descriptor->network.cable.symbol_rate,
                        delivery_descriptor->network.cable.modulation));
            }
        }

        IPCUtil_FreeMessage(&msg);
    }
    EPGE_DBG(("ENGAPIStorageGetDeliveryDescriptor, status %d ", status));
    return status;
}


STATUS ENGAPIStorageGetBookedProgramAlertTime( _out_ USHORT* booked_program_alert_time)
{
    IPCUtil_Message msg = {0};
    uint32_t out_len = 0;
    const uint8_t *args = NULL;
    uint32_t status = ERROR;

    if (NULL != booked_program_alert_time)
    {
        out_len += IPCUtil_SizeofUint16();
        IPCUtil_AllocateMessage(&msg, 0, out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_STORAGE_GET_BOOKED_PROGRAM_ALERT_TIME;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint16(args, booked_program_alert_time);
            EPGE_DBG(("ENGAPIStorageGetBookedProgramAlertTime:  booked_program_alert_time[%d] ", *booked_program_alert_time));
        }
        IPCUtil_FreeMessage(&msg);
    }

    return status;
}

STATUS ENGAPIStorageSetBookedProgramAlertTime( _in_ USHORT booked_program_alert_time)
{
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    IPCUtil_Message msg = {0};
    uint32_t msg_len = 0;
    uint32_t status = ERROR;

    msg_len += IPCUtil_SizeofUint16();
    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    stat = IPCUtil_SerializeUint16(&msg, booked_program_alert_time);
    if(SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_STORAGE_SET_BOOKED_PROGRAM_ALERT_TIME;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }

    IPCUtil_FreeMessage(&msg);

    return status;
}

STATUS ENGAPIStorageGetPreferenceLanguage(_in_ LANG_TYPE langType, _in_ LANG_PREF lang_pref,
                                                    _out_ ISO639* lang)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    uint32_t out_len    = 0u;
    const uint8_t *args = NULL;
    uint32_t status     = ERROR;

    EPGE_DBG(("ENGAPIStorageGetPreferenceLanguage"));

    if (NULL != lang)
    {
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();

        out_len += sizeof(ISO639);

        EPGE_DBG(("ENGAPIStorageGetPreferenceLanguage: msg_len=%d, out_len=%d", msg_len, out_len));

        IPCUtil_AllocateMessage(&msg, msg_len, out_len);

        stat = IPCUtil_SerializeUint32(&msg, langType);
        stat |= IPCUtil_SerializeUint32(&msg, lang_pref);
        if(SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_PREFERENCE_LANGUAGE;

            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeSerializeData(args, (uint8_t *)lang, sizeof(ISO639));
            }
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG(("ENGAPIStorageGetPreferenceLanguage Exit"));
    return status;
}

STATUS ENGAPIStorageSetAudioDeviceOutputPref(_in_ DIGITAL_AUDIO_DEVICE audioDeviceType,
    _in_ DIGITAL_AUDIO_FORMAT_PREFERNCE audioFormatPref)
{
	SYSTEM_STATUS stat	= SERIALIZE_FAILURE;
	IPCUtil_Message msg = {0};
	uint32_t msg_len	= 0u;
	STATUS status		= ERROR;

	EPGE_DBG((" ENGAPIStorageSetAudioDeviceOutputPref "));

	msg_len += IPCUtil_SizeofUint32();
	msg_len += IPCUtil_SizeofUint32();
	IPCUtil_AllocateMessage(&msg, msg_len, IPCUtil_SizeofUint32());

	stat = IPCUtil_SerializeUint32(&msg, audioDeviceType);
	stat |= IPCUtil_SerializeUint32(&msg, audioFormatPref);
    if(SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_STORAGE_SET_AUDIO_OUTPUT_PREF;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }

	EPGE_DBG(("Called Client_SendMsg function and returned status %d", status));
	IPCUtil_FreeMessage(&msg);
	return status;
}

STATUS ENGAPIStorageGetAudioDeviceOutputPref(_in_ DIGITAL_AUDIO_DEVICE audioDeviceType,
    _out_ DIGITAL_AUDIO_FORMAT_PREFERNCE* audioFormatPref)
{
    SYSTEM_STATUS   status      = SERIALIZE_FAILURE;
    uint32_t        api_status  = ERROR;
    uint32_t        msg_in_len  = 0u;
    uint32_t        msg_out_len = 0u;
    IPCUtil_Message msg         = {0};
    const uint8_t   *args       = NULL;

    EPGE_DBG((" ENGAPIStorageGetAudioDeviceOutputPref audioDeviceType:%d -START ",audioDeviceType));

    if (NULL !=  audioFormatPref)
    {
        msg_in_len += IPCUtil_SizeofUint32();
        msg_out_len += IPCUtil_SizeofUint32();
        msg_out_len += IPCUtil_SizeofUint32();

        IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);
        status = IPCUtil_SerializeUint32(&msg, audioDeviceType);
        if(SERIALIZE_OK == status)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_STORAGE_GET_AUDIO_OUTPUT_PREF;

            api_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (OK == api_status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeserializeUint32(args, (uint32_t *)audioFormatPref);
            }
        }

        IPCUtil_FreeMessage(&msg);
    }
    EPGE_DBG((" ENGAPIStorageGetAudioDeviceOutputPref : -- END "));
    return api_status;
}

STATUS ENGAPIStorageSetAudioRouting(_in_ UBYTE routing_value)
{
	SYSTEM_STATUS stat	= SERIALIZE_FAILURE;
	IPCUtil_Message msg = {0};
	uint32_t msg_len	= 0u;
	STATUS status		= ERROR;

	EPGE_DBG((" ENGAPIStorageSetAudioRouting "));

	msg_len += IPCUtil_SizeofUint8();
	IPCUtil_AllocateMessage(&msg, msg_len, IPCUtil_SizeofUint32());

	stat = IPCUtil_SerializeUint8(&msg, routing_value);
    if(SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_STORAGE_SET_AUDIO_ROUTE;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }

	EPGE_DBG(("Called Client_SendMsg function and returned status %d.", status));
	IPCUtil_FreeMessage(&msg);
	return status;
}

STATUS ENGAPIStorageGetAudioRouting(_out_ UBYTE *routing_value)
{
    IPCUtil_Message msg = {0};
    uint32_t msg_out_len= 0;
    const uint8_t *args = NULL;
    uint32_t status     = ERROR;

    EPGE_DBG(("ENGAPIStorageGetAudioRouting start"));

    if (routing_value != NULL)
    {
        msg_out_len += IPCUtil_SizeofUint32();
        msg_out_len += sizeof(UBYTE);
        IPCUtil_AllocateMessage(&msg, 0, msg_out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_STORAGE_GET_AUDIO_ROUTE;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint8(args, routing_value);
        }
        IPCUtil_FreeMessage(&msg);
    }
    EPGE_DBG(("Called Client_SendMsg function and returned status %d ", status));
    return status;
}

#ifdef FEATURE_HDSUPPORT
STATUS ENGAPIStorageGetHDPort(_out_ PERSISTENT_HD_PORT *hd_port)
{
	SYSTEM_STATUS stat	= SERIALIZE_FAILURE;
	IPCUtil_Message msg = {0};
	uint32_t msg_len	= 0u;
	STATUS status		= ERROR;
    const uint8_t *args = NULL;

	EPGE_DBG((" ENGAPIStorageSetHDPort "));

	if (NULL != hd_port)
	{
		msg_len += sizeof(PERSISTENT_HD_PORT);

		IPCUtil_AllocateMessage(&msg, IPCUtil_SizeofUint8(), msg_len);
		stat = IPCUtil_SerializeUint8(&msg, hd_port->port_type);

        if(SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_STORAGE_GET_HD_PORT;

            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeSerializeData(args, (uint8_t *)hd_port->pref_res,
                                        SAFE_ARRAY_SIZE(EPGE_NV_MAX_USER_VIDEO_MODES));
                args = IPCUtil_DeserializeUint8(args, &hd_port->active_video_mode);
                args = IPCUtil_DeserializeUint8(args, &hd_port->display_format);
                args = IPCUtil_DeserializeUint8(args, &hd_port->aspect_ratio);
                args = IPCUtil_DeserializeUint8(args, &hd_port->port_type);
                args = IPCUtil_DeserializeUint8(args, &hd_port->enabled);
                args = IPCUtil_DeserializeUint8(args, &hd_port->commit_mask);
            }
        }
		IPCUtil_FreeMessage(&msg);
	}
	EPGE_DBG(("Called Client_SendMsg function and returned status %d.", status));
	return status;
}

STATUS ENGAPIStorageSetHDPort(_in_ PERSISTENT_HD_PORT *hd_port)
{
	SYSTEM_STATUS stat	= SERIALIZE_FAILURE;
	IPCUtil_Message msg = {0};
	uint32_t msg_len	= 0u;
	STATUS status		= ERROR;

	EPGE_DBG((" ENGAPIStorageSetHDPort "));

	msg_len += sizeof(PERSISTENT_HD_PORT);

	IPCUtil_AllocateMessage(&msg, msg_len, IPCUtil_SizeofUint32());

	stat = IPCUtil_SerializeData(&msg, (uint8_t *)hd_port->pref_res,
		SAFE_ARRAY_SIZE(EPGE_NV_MAX_USER_VIDEO_MODES));
	stat |= IPCUtil_SerializeUint8(&msg, hd_port->active_video_mode);
	stat |= IPCUtil_SerializeUint8(&msg, hd_port->display_format);
	stat |= IPCUtil_SerializeUint8(&msg, hd_port->aspect_ratio);
	stat |= IPCUtil_SerializeUint8(&msg, hd_port->port_type);
	stat |= IPCUtil_SerializeUint8(&msg, hd_port->enabled);
	stat |= IPCUtil_SerializeUint8(&msg, hd_port->commit_mask);
    if(SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_STORAGE_SET_HD_PORT;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }

	EPGE_DBG(("Called Client_SendMsg function and returned status %d.", status));
	IPCUtil_FreeMessage(&msg);
	return status;
}

STATUS ENGAPIStorageSetActiveVideoOutputPorts(_in_ USHORT video_port_mask)
{
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    IPCUtil_Message msg = {0};
    uint32_t msg_len = 0;
    uint32_t status = ERROR;

    msg_len += IPCUtil_SizeofUint16();
    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    stat = IPCUtil_SerializeUint16(&msg, video_port_mask);
    if(SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_STORAGE_SET_ACTIVE_VIDEO_OUTPUT_PORTS;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }

    EPGE_DBG(("ENGAPIStorageSetActiveVideoOutputPorts: status %d.", status));
    IPCUtil_FreeMessage(&msg);

    return status;
}

STATUS ENGAPIStorageGetActiveVideoOutputPorts(_out_ USHORT *video_port_mask)
{
    IPCUtil_Message msg = {0};
    uint32_t out_len = 0;
    const uint8_t *args = NULL;
    uint32_t status = ERROR;

    if (NULL != video_port_mask)
    {
        out_len += IPCUtil_SizeofUint16();
        IPCUtil_AllocateMessage(&msg, 0, out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_STORAGE_GET_ACTIVE_VIDEO_OUTPUT_PORTS;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint16(args, video_port_mask);
            EPGE_DBG(("ENGAPIStorageGetActiveVideoOutputPorts:  video_port_mask[%d] ", *video_port_mask));
        }
        IPCUtil_FreeMessage(&msg);
    }

    return status;
}

#endif

STATUS ENGAPIStorageSetVideoOutputGroupSettings(_in_ VIDEO_OUTPUT_TYPE video_output_type,
    _in_ PERSISTENT_VIDEO_OUTPUT_GROUP_SETTINGS video_output_group_settings)
{
	SYSTEM_STATUS stat	= SERIALIZE_FAILURE;
	IPCUtil_Message msg = {0};
	uint32_t msg_len	= 0u;
	STATUS status		= ERROR;

	EPGE_DBG((" ENGAPIStorageSetVideoOutputGroupSettings "));

	msg_len += IPCUtil_SizeofUint32();
	msg_len += IPCUtil_SizeofUint32();
	msg_len += IPCUtil_SizeofUint16();
	IPCUtil_AllocateMessage(&msg, msg_len, 0);

	stat = IPCUtil_SerializeUint32(&msg, video_output_type);
	stat |= IPCUtil_SerializeUint32(&msg, video_output_group_settings.display_format);
	stat |= IPCUtil_SerializeUint16(&msg, video_output_group_settings.aspect_ratio);
    if(SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_STORAGE_SET_VOG_SETTINGS;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }

	EPGE_DBG(("Called Client_SendMsg function and returned status %d.", status));
	IPCUtil_FreeMessage(&msg);
	return status;
}

STATUS ENGAPIStorageSetVideoControl(_in_ PERSISTENT_VIDEO_CONTROL* video_control)
{
	SYSTEM_STATUS stat	= SERIALIZE_FAILURE;
	IPCUtil_Message msg = {0};
	uint32_t msg_len	= 0u;
	STATUS status		= ERROR;
	uint16_t idx;

	EPGE_DBG((" ENGAPIStorageSetVideoControl "));

	if (NULL != video_control)
	{
		msg_len += sizeof(PERSISTENT_VIDEO_CONTROL);
		IPCUtil_AllocateMessage(&msg, msg_len, IPCUtil_SizeofUint32());

		for (idx=0; idx<MAX_AUDIO_PREF_LANG; idx++)
		{
			stat = IPCUtil_SerializeData(&msg, (uint8_t *)video_control->subtitleLang[idx].lang,3);
		}
		stat |= IPCUtil_SerializeUint16(&msg, video_control->commitMask);
		stat |= IPCUtil_SerializeUint32(&msg, video_control->tvAspectRatio);
		stat |= IPCUtil_SerializeUint8(&msg, video_control->autoTuneBookedProgram);
		stat |= IPCUtil_SerializeUint32(&msg, video_control->compositeVideoChannelMode);
		stat |= IPCUtil_SerializeUint8(&msg, video_control->compositeVideoChannelNumber);
		stat |= IPCUtil_SerializeUint8(&msg, video_control->compositeVideoSupported);
		stat |= IPCUtil_SerializeUint8(&msg, video_control->urgentMailEnable);
		stat |= IPCUtil_SerializeUint8(&msg, video_control->subtitleOnSameInputEnable);
		stat |= IPCUtil_SerializeUint32(&msg, video_control->videoStandardType);
		stat |= IPCUtil_SerializeUint32(&msg, video_control->displayModeType);
		stat |= IPCUtil_SerializeUint8(&msg, video_control->tv_type);

        if(SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_STORAGE_SET_VIDEO_CONTROL;

            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        }

		EPGE_DBG(("Called Client_SendMsg function and returned status %d.", status));
		IPCUtil_FreeMessage(&msg);
	}
	return status;
}

STATUS ENGAPIStorageGetVideoControl(_out_ PERSISTENT_VIDEO_CONTROL* video_control)
{
	IPCUtil_Message msg = {0};
	uint32_t msg_len	= 0u;
	STATUS status		= ERROR;
    const uint8_t *args = NULL;
	uint16_t idx;

	EPGE_DBG((" ENGAPIStorageGetVideoControl "));

	if (NULL != video_control)
	{
		msg_len += sizeof(PERSISTENT_VIDEO_CONTROL);

		IPCUtil_AllocateMessage(&msg, 0, msg_len);

		*(msg.msg_id) = EPGE_RPC_FUNC_ID_STORAGE_GET_VIDEO_CONTROL;

		status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

		if (OK == status)
		{
			args = IPCUtil_GetOutBuffer(&msg);
			for (idx=0; idx<MAX_AUDIO_PREF_LANG; idx++)
				args = IPCUtil_DeSerializeData(args, (uint8_t *)video_control->subtitleLang[idx].lang,3);
			args = IPCUtil_DeserializeUint16(args, (uint16_t *)&video_control->commitMask);
			args = IPCUtil_DeserializeUint32(args, (uint32_t *)&video_control->tvAspectRatio);
			args = IPCUtil_DeserializeUint8(args, (uint8_t *)&video_control->autoTuneBookedProgram);

			args = IPCUtil_DeserializeUint32(args, (uint32_t *)&video_control->compositeVideoChannelMode);
			args = IPCUtil_DeserializeUint8(args, (uint8_t *)&video_control->compositeVideoChannelNumber);
			args = IPCUtil_DeserializeUint8(args, (uint8_t *)&video_control->compositeVideoSupported);
			args = IPCUtil_DeserializeUint8(args, (uint8_t *)&video_control->urgentMailEnable);

			args = IPCUtil_DeserializeUint8(args, (uint8_t *)&video_control->subtitleOnSameInputEnable);
			args = IPCUtil_DeserializeUint32(args, (uint32_t *)&video_control->videoStandardType);
			args = IPCUtil_DeserializeUint32(args, (uint32_t *)&video_control->displayModeType);
			args = IPCUtil_DeserializeUint8(args, (uint8_t *)&video_control->tv_type);
		}
		IPCUtil_FreeMessage(&msg);
	}
	EPGE_DBG(("Called Client_SendMsg function and returned status %d.", status));
	return status;

}

/*  Sets the videoGuardControl object to NVRAM  */
STATUS ENGAPIStorageSetVideoGuardControl(_in_ PERSISTENT_VIDEOGUARD_CONTROL* video_guard_control)
{
    IPCUtil_Message msg 	= {0};
    SYSTEM_STATUS status	= SERIALIZE_FAILURE;
    uint32_t msg_in_len 	= 0u;
    uint32_t msg_out_len	= 0u;
    uint32_t api_status 	= ERROR;

    if( NULL !=  video_guard_control )
    {
        msg_in_len += sizeof(PERSISTENT_VIDEOGUARD_CONTROL);

        IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);

        status = IPCUtil_SerializeData(&msg, (uint8_t *)video_guard_control, sizeof(PERSISTENT_VIDEOGUARD_CONTROL) );
        if(SERIALIZE_OK == status)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_STORAGE_SET_VG_CTRL;

            api_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        }
        IPCUtil_FreeMessage(&msg);
    }

	return api_status;
}

/* Gets the active user */
STATUS ENGAPIStorageGetActiveUser (_out_ USHORT* userID)
{
    IPCUtil_Message msg = {0};
    uint32_t out_len = 0;
    const uint8_t *args = NULL;
    uint32_t status = ERROR;

    if (NULL != userID)
    {
        out_len += IPCUtil_SizeofUint16();
        IPCUtil_AllocateMessage(&msg, 0, out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_STORAGE_GET_ACTIVE_USER;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint16(args, userID);
            EPGE_DBG(("ENGAPIStorageGetActiveUser:  userID[%d] ", *userID));
        }
        IPCUtil_FreeMessage(&msg);
    }

    return status;
}

#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
/* Gets UPNP device settings */
STATUS ENGAPIStorageGetUpnpDeviceSettings(_out_ STORAGE_UPNP_DEVICE_SETTINGS *upnp_settings)
{
    IPCUtil_Message msg = {0};
    uint32_t msg_len    = 0u;
    STATUS status       = ERROR;
    const uint8_t *args = NULL;

    EPGE_DBG((" ENGAPIStorageGetUpnpDeviceSettings "));

    if (NULL != upnp_settings)
    {
        msg_len += sizeof(STORAGE_UPNP_DEVICE_SETTINGS);

        IPCUtil_AllocateMessage(&msg, 0, msg_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_STORAGE_GET_UPNP_DEVICE_SETTINGS;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint32(args, (uint32_t *)&upnp_settings->enabled_services);
            args = IPCUtil_DeserializeUint16(args, (uint16_t *)&upnp_settings->commit_mask);
            args = IPCUtil_DeserializeUint8(args, (uint8_t *)&upnp_settings->is_user_set_friendly_name);
            args = IPCUtil_DeSerializeData(args, (uint8_t*)&upnp_settings->friendly_name, SAFE_ARRAY_SIZE(EPGE_NV_MAX_FRIENDLY_NAME_SIZE));
        }
        IPCUtil_FreeMessage(&msg);
    }
    EPGE_DBG(("Called Client_SendMsg function and returned status %d.", status));
    return status;
}
#endif /* FEATURE_EPGE_UPNP_DEVICE_SETTINGS */

/* Sets Locale control */
STATUS ENGAPIStorageSetLocaleControl(_in_ PERSISTENT_LOCALE_CONTROL* localeControl)
{
    IPCUtil_Message msg     = {0};
    SYSTEM_STATUS stat    = SERIALIZE_FAILURE;
    uint32_t msg_in_len     = 0u;
    STATUS status     = ERROR;

    if( NULL !=  localeControl )
    {
        msg_in_len += sizeof(PERSISTENT_LOCALE_CONTROL);
        IPCUtil_AllocateMessage(&msg, msg_in_len, 0);
        stat = IPCUtil_SerializeData(&msg, (uint8_t *)localeControl, sizeof(PERSISTENT_LOCALE_CONTROL) );

        if(SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_SET_LOCALE_CONTROL;
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        }
        IPCUtil_FreeMessage(&msg);
    }
    return status;
}

/* Gets Locale control */
STATUS ENGAPIStorageGetLocaleControl(_out_ PERSISTENT_LOCALE_CONTROL* localeControl)
{
    IPCUtil_Message msg = {0};
    uint32_t msg_len    = 0u;
    STATUS status       = ERROR;
    const uint8_t *args = NULL;

    if (NULL != localeControl)
    {
        msg_len += sizeof(PERSISTENT_LOCALE_CONTROL);
        IPCUtil_AllocateMessage(&msg, 0, msg_len);
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_LOCALE_CONTROL;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint16(args, (uint16_t *)&localeControl->timeZoneOffset);
            args = IPCUtil_DeserializeUint16(args, (uint16_t *)&localeControl->regionID);
            args = IPCUtil_DeSerializeData(args, (uint8_t*)&localeControl->boxLanguage, sizeof(ISO639));
        }
        IPCUtil_FreeMessage(&msg);
    }
    return status;
}
