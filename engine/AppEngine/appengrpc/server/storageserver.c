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
*  Task/Module Name    :  Storage settings                                    *
*  File Name           :  storageserver.c                                     *
*  Author              :   VamsiU                                             *
*  Originated          :                                                      *
*                                                                             *
*  Description         :								                      *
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
#include "nds/xstd.h"

#include "hditype.h"
#include "device.h"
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
#include "apiofs.h"
#include "api_ffs.h"
#include "apiprov.h"
#include "apiinit.h"
#include "apiipc.h"
#include "locator.h"

/* AppEngine Specefic */
#include "appbase.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "appbase.h"
#include "storage.h"

#include "appengrpc.h"
#include "storageserver.h"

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

SYSTEM_STATUS ENGAPIStorageResetSettings_Stub(uint32_t msg_id,
                                          uint8_t *pl,
                                          uint32_t pl_sz,
                                          IPCUtil_Message *msg)
{
    SYSTEM_STATUS           status = SERIALIZE_OK;
    STATUS                  api_status = ERROR;
    USHORT                  itemCount = 0;
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_RESET_SETTINGS    resetSettings[E_NV_MAX_ITEM] = {{0}};
#else
    NVRAM_RESET_SETTINGS    resetSettings[NV_MAX_ITEM] = {{0}};
    MAPPER_STRUCT_ITEM_ARRAY_INFO   mapper_reset_item_list[NV_MAX_ITEM] = {{0}};
    USHORT                  *shm_data_ex = NULL;
#endif
    UBYTE*                  shm_data = NULL;
    UBYTE                   shm_key[APPENGRPC_SHARED_MEM_KEY_SIZE] = {0};
    ULONG                   shm_size = 0;
    ULONG                   shm_size_ex = 0;

    EPGE_DBG((" ENGAPIStorageResetSettings_Stub : START"));
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&shm_size);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&shm_size_ex);

    APPENGRPC_SHARED_MEM_KEY_CREATE(shm_key, EPGE_RPC_FUNC_ID_RESET_SETTINGS,0);
    shm_data = (UBYTE*)APPENGRPC_MapSharedMemory((const UBYTE *)shm_key, (ULONG)(shm_size+shm_size_ex));
    if (shm_data != NULL)
    {
        memcpy(resetSettings, shm_data, shm_size);

#ifndef FEATURE_EPGE_NVRAM_TLV_FORMAT
        if(0 < shm_size_ex)
        {
            shm_data_ex = (USHORT *)(&shm_data[shm_size]);
            for (itemCount=0; itemCount < NV_MAX_ITEM; itemCount++)
            {
                if(NULL == resetSettings[itemCount].reset_item_list)
                    continue;
                if(0 < shm_data_ex[0])
                {
                    mapper_reset_item_list[itemCount].list_size = shm_data_ex[0];
                    mapper_reset_item_list[itemCount].list_array = (USHORT *)&shm_data_ex[1];
                    resetSettings[itemCount].reset_item_list = &mapper_reset_item_list[itemCount];
                }
                else
                {
                    mapper_reset_item_list[itemCount].list_size = 0;
                    mapper_reset_item_list[itemCount].list_array = (USHORT *)NULL;
                    resetSettings[itemCount].reset_item_list = &mapper_reset_item_list[itemCount];
                }
                shm_data_ex = (USHORT *)(&shm_data_ex[shm_data_ex[0]+1]);
            }
        }
#endif/* not define FEATURE_EPGE_NVRAM_TLV_FORMAT */
        api_status = ENGAPIStorageResetSettings(resetSettings);
       /* Unmap, don't delete shared memory link */
        APPENGRPC_UnmapSharedMemory(shm_key);
    }
    else
    {
        api_status = ERROR;
        EPGE_DBG(("ENGAPIStorageResetSettings_Stub: Shared Memory Allocation Failed. size [%lu]", (shm_size+shm_size_ex)));
    }

    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("Called ENGAPIStorageResetSettings_Stub function and status %d", api_status));
    return status;
}

SYSTEM_STATUS ENGAPIStorageSetAudVolBasedOnCurrentVol_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_OK;
    STATUS api_status       = ERROR;
    USHORT volume           = 0;
    BOOLEAN force_unmute    = 0;

    EPGE_DBG((" ENGAPIStorageSetAudVolBasedOnCurrentVol_Stub : START"));
    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &volume);
    pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, (uint8_t *)&force_unmute);

    api_status = ENGAPIStorageSetAudVolBasedOnCurrentVol(volume, force_unmute);

    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("Called ENGAPIStorageSetAudVolBasedOnCurrentVol_Stub function and status %d", api_status));
    return status;
}

SYSTEM_STATUS ENGAPIStorageSetAudioVolume_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_OK;
    STATUS api_status       = ERROR;
    USHORT volume           = 0;
    BOOLEAN force_unmute    = 0;

    EPGE_DBG((" ENGAPIStorageSetAudioVolume_Stub : START"));
    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &volume);
    pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, (uint8_t *)&force_unmute);

    api_status = ENGAPIStorageSetAudioVolume(volume, force_unmute);

    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("Called ENGAPIStorageSetAudioVolume_Stub function and status %d", api_status));
    return status;
}

SYSTEM_STATUS ENGAPIStorageGetAudioVolume_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg)
{
    uint32_t msg_len = 0u;
    SYSTEM_STATUS status = SERIALIZE_OK;
    STATUS api_status = ERROR;
    uint16_t percentage_level = 0;

    EPGE_DBG((" ENGAPIStorageGetAudioVolume_Stub : START"));
    api_status = ENGAPIStorageGetAudioVolume(&percentage_level);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint16();
    IPCUtil_AllocateMessage(msg, msg_len, 0);
    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint16(msg, percentage_level);

    EPGE_DBG(("Called ENGAPIStorageGetAudioVolume function and status %d", api_status));
    return status;
}

SYSTEM_STATUS ENGAPIStorageGetVideoGuardControl_Stub(uint32_t msg_id,
                                                     uint8_t *pl,
                                                     uint32_t pl_sz,
                                                     IPCUtil_Message *msg)
{
    uint32_t msg_len     = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status    = ERROR;
    PERSISTENT_VIDEOGUARD_CONTROL video_guard_control = {{{{0}}}};

    EPGE_ENTRY_DBG(("ENGAPIStorageGetVideoGuardControl_Stub"));

    api_status = ENGAPIStorageGetVideoGuardControl(&video_guard_control);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(PERSISTENT_VIDEOGUARD_CONTROL);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg, (uint8_t*)&video_guard_control,
                                    sizeof(PERSISTENT_VIDEOGUARD_CONTROL));

    EPGE_EXIT_DBG(("ENGAPIStorageGetVideoGuardControl_Stub"));

    return status;
}

#ifdef ENABLE_ADV_REMIND_SUPPORT
SYSTEM_STATUS ENGAPIStorageSetReminderAttributes_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg)
{
    STATUS api_status       = ERROR;
    STORAGE_NVRAM_REMINDER_ATTRIBUTES reminder_attributes = {0};

    EPGE_DBG((" ENGAPIStorageSetReminderAttributes_Stub : START"));
    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&reminder_attributes, sizeof(STORAGE_NVRAM_REMINDER_ATTRIBUTES));

    api_status = ENGAPIStorageSetReminderAttributes(&reminder_attributes);

    APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("Called ENGAPIStorageSetReminderAttributes function and status %d", api_status));

    return SYSTEM_STATUS_OK;
}

SYSTEM_STATUS ENGAPIStorageGetReminderAttributes_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg)
{
    uint32_t msg_len = 0u;
    STATUS api_status = ERROR;
    STORAGE_NVRAM_REMINDER_ATTRIBUTES reminder_attributes = {0};

    EPGE_DBG((" ENGAPIStorageGetReminderAttributes_Stub : START"));
    api_status = ENGAPIStorageGetReminderAttributes(&reminder_attributes);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(STORAGE_NVRAM_REMINDER_ATTRIBUTES);
    IPCUtil_AllocateMessage(msg, msg_len, 0);
    IPCUtil_SerializeUint32(msg, api_status);
    IPCUtil_SerializeData(msg,(uint8_t *)&reminder_attributes, sizeof(STORAGE_NVRAM_REMINDER_ATTRIBUTES));

    EPGE_DBG(("Called ENGAPIStorageGetReminderAttributes function and status %d", api_status));

    return SERIALIZE_OK;
}
#endif

SYSTEM_STATUS ENGAPIStorageGetAudioControl_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    SYSTEM_STATUS               status = SERIALIZE_FAILURE;
    STATUS                      api_status = ERROR;
    uint32_t                    msg_len = 0u;
    PERSISTENT_AUDIO_CONTROL    audio_control = {{{{0}}}};

    EPGE_DBG((" ENGAPIStorageGetAudioControl_Stub : START"));
    api_status = ENGAPIStorageGetAudioControl(&audio_control);
    EPGE_DBG(("prefAudioLang[%.3s]\n", audio_control.prefAudioLang[0].lang));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(PERSISTENT_AUDIO_CONTROL);
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status  = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg, (uint8_t *)&audio_control, sizeof(PERSISTENT_AUDIO_CONTROL));

    EPGE_DBG(("Called ENGAPIStorageGetAudioControl_Stub function and status %d", api_status));
    return status;
}

SYSTEM_STATUS ENGAPIStorageSetAudioControl_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    SYSTEM_STATUS               status = SERIALIZE_FAILURE;
    STATUS                      api_status = ERROR;
    const uint8_t               *arg = pl;
    PERSISTENT_AUDIO_CONTROL    audio_control = {{{{0}}}};

    EPGE_DBG((" ENGAPIStorageSetAudioControl_Stub : START"));

    arg = IPCUtil_DeSerializeData(arg, (uint8_t *)&audio_control, sizeof(PERSISTENT_AUDIO_CONTROL));
    EPGE_DBG(("prefAudioLang[%.3s]\n", audio_control.prefAudioLang[0].lang));
    api_status = ENGAPIStorageSetAudioControl(&audio_control);

    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("Called ENGAPIStorageSetAudioControl_Stub function and status %d", status));
    return status;
}

SYSTEM_STATUS ENGAPIStorageGetOSDControl_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    SYSTEM_STATUS               status = SERIALIZE_FAILURE;
    STATUS                      api_status = ERROR;
    uint32_t                    msg_len = 0u;
    PERSISTENT_OSD_CONTROL      osd_control = {{{0}}};

    EPGE_DBG((" ENGAPIStorageGetOSDControl_Stub : START"));
    api_status = ENGAPIStorageGetOSDControl(&osd_control);
    EPGE_DBG(("displayLanguage[%.3s]\n", osd_control.displayLanguage.lang));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(PERSISTENT_OSD_CONTROL);
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status  = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg, (uint8_t *)&osd_control, sizeof(PERSISTENT_OSD_CONTROL));

    EPGE_DBG(("Called ENGAPIStorageGetOSDControl_Stub function and status %d", api_status));
    return status;
}

SYSTEM_STATUS ENGAPIStorageSetOSDControl_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    SYSTEM_STATUS               status = SERIALIZE_FAILURE;
    STATUS                      api_status = ERROR;
    const uint8_t               *arg = pl;
    PERSISTENT_OSD_CONTROL      osd_control = {{{0}}};

    EPGE_DBG((" ENGAPIStorageSetOSDControl_Stub : START"));

    arg = IPCUtil_DeSerializeData(arg, (uint8_t *)&osd_control, sizeof(PERSISTENT_OSD_CONTROL));
    EPGE_DBG(("displayLanguage[%.3s]\n", osd_control.displayLanguage.lang));
    api_status = ENGAPIStorageSetOSDControl(&osd_control);

    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("Called ENGAPIStorageSetOSDControl_Stub function and status %d", status));
    return status;
}

#ifdef FEATURE_SELECT_NETWORK_INTERFACE
SYSTEM_STATUS ENGAPIStorageGetReturnPathConfiguration_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    SYSTEM_STATUS                status = SERIALIZE_FAILURE;
    STATUS                       api_status = ERROR;
    uint32_t                     msg_len = 0u;
    PERSISTENT_RETURNPATH_CONFIG retpath_config = {0};

    EPGE_DBG((" ENGAPIStorageGetReturnPathConfiguration_Stub : START"));
    api_status = ENGAPIStorageGetReturnPathConfiguration(&retpath_config);
    EPGE_DBG(("device_type[%d] port_index[%d]\n", retpath_config.device_type, retpath_config.port_index));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(PERSISTENT_RETURNPATH_CONFIG);
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status  = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint8(msg, retpath_config.device_type);
    status |= IPCUtil_SerializeUint16(msg, retpath_config.port_index);

    EPGE_DBG(("Called ENGAPIStorageGetReturnPathConfiguration_Stub function and status %d", api_status));
    return status;
}

SYSTEM_STATUS ENGAPIStorageSetReturnPathConfiguration_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    SYSTEM_STATUS                status = SERIALIZE_FAILURE;
    STATUS                       api_status = ERROR;
    const uint8_t                *arg = pl;
    PERSISTENT_RETURNPATH_CONFIG retpath_config = {0};

    EPGE_DBG((" ENGAPIStorageSetReturnPathConfiguration_Stub : START"));

    arg = IPCUtil_DeserializeUint8(arg, (uint8_t *)&retpath_config.device_type);
    arg = IPCUtil_DeserializeUint16(arg, (uint16_t *)&retpath_config.port_index);
    EPGE_DBG(("device_type[%d] port_index[%d]\n", retpath_config.device_type, retpath_config.port_index));

    api_status = ENGAPIStorageSetReturnPathConfiguration(&retpath_config);

    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("Called ENGAPIStorageSetReturnPathConfiguration_Stub function and status %d", status));
    return status;
}
#endif

SYSTEM_STATUS ENGAPIStorageSetLastTunedChannel_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    STATUS apiStatus   = ERROR;
    uint32_t msgLen    = 0u;
    const uint8_t *arg = pl;

    SERVICE_CHANNEL_NUM last_tuned_channel;

    EPGE_DBG(("ENGAPIStorageSetLastTunedChannel_Stub"));

    arg = IPCUtil_DeSerializeData(arg, (uint8_t *)&last_tuned_channel, sizeof(SERVICE_CHANNEL_NUM));
    apiStatus = ENGAPIStorageSetLastTunedChannel(last_tuned_channel);


    msgLen += IPCUtil_SizeofUint32();
    IPCUtil_AllocateMessage(msg, msgLen, 0);

    status = IPCUtil_SerializeUint32(msg, apiStatus);
    EPGE_DBG(("ENGAPIStorageSetLastTunedChannel_Stub apiStatus=%d",apiStatus));

    return status;
}

SYSTEM_STATUS ENGAPIStorageGetLastTunedChannel_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    STATUS apiStatus   = ERROR;
    uint32_t msgLen    = 0u;
    SERVICE_CHANNEL_NUM last_tuned_channel;

    EPGE_DBG(("ENGAPIStorageGetLastTunedChannel_Stub"));
    apiStatus = ENGAPIStorageGetLastTunedChannel(&last_tuned_channel);

    msgLen += IPCUtil_SizeofUint32();
    msgLen += sizeof(SERVICE_CHANNEL_NUM);
    IPCUtil_AllocateMessage(msg, msgLen, 0);

    status = IPCUtil_SerializeUint32(msg, apiStatus);
    if (OK == apiStatus)
    {
        IPCUtil_SerializeData(msg, (uint8_t *)&last_tuned_channel, sizeof(SERVICE_CHANNEL_NUM));
    }
    EPGE_DBG(("ENGAPIStorageGetLastTunedChannel_Stub last_tuned_channel=%d apiStatus=%d.\n ",last_tuned_channel,apiStatus));
    return status;
}

#ifdef FEATURE_IP_SUPPORT

SYSTEM_STATUS ENGAPIStorageSetIPConfigControl_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    STATUS apiStatus   = ERROR;
    const uint8_t *arg = (const uint8_t *)pl;
    PERSISTENT_IPCONFIG_CONTROL ip_config_control = {0};

    arg = IPCUtil_DeSerializeData(arg, (uint8_t *)&ip_config_control, sizeof(PERSISTENT_IPCONFIG_CONTROL));
    apiStatus = ENGAPIStorageSetIPConfigControl(&ip_config_control);

    status = APPENGRPC_FillReturnStatus(msg, apiStatus);
    return status;
}

SYSTEM_STATUS ENGAPIStorageGetIPConfigControl_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    STATUS apiStatus   = ERROR;
    uint32_t msgLen    = 0u;

    PERSISTENT_IPCONFIG_CONTROL ip_config_control = {0};
    apiStatus = ENGAPIStorageGetIPConfigControl(&ip_config_control);

    msgLen += IPCUtil_SizeofUint32();
    msgLen += sizeof(PERSISTENT_IPCONFIG_CONTROL);
    IPCUtil_AllocateMessage(msg, msgLen, 0);
    status = IPCUtil_SerializeUint32(msg, apiStatus);
    if (OK == apiStatus)
    {
        IPCUtil_SerializeData(msg, (uint8_t *)&ip_config_control, sizeof(PERSISTENT_IPCONFIG_CONTROL));
    }

    return status;
}

#endif

SYSTEM_STATUS ENGAPIStorageGetStartupEntryPointIndex_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    STATUS apiStatus   = ERROR;
    uint32_t msgLen    = 0u;
    ULONG front_end_type;
    USHORT entry_point_index;
    const uint8_t *arg  = pl;

    arg = IPCUtil_DeserializeUint32(arg, (uint32_t *)&front_end_type);

    apiStatus = ENGAPIStorageGetStartupEntryPointIndex(&entry_point_index, front_end_type);
    msgLen += IPCUtil_SizeofUint32();
    msgLen += IPCUtil_SizeofUint16();

    IPCUtil_AllocateMessage(msg, msgLen, 0);

    status = IPCUtil_SerializeUint32(msg, apiStatus);
    if (OK == apiStatus)
    {
        IPCUtil_SerializeUint16(msg, entry_point_index);
    }

    return status;
}

SYSTEM_STATUS ENGAPIStorageGetDeliveryDescriptor_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    STATUS apiStatus   = ERROR;
    uint32_t msgLen    = 0u;
    USHORT nvram_index;
    ULONG front_end_type;
    DELIVERY_DESC delivery_descriptor;
    const uint8_t *arg  = pl;

    arg = IPCUtil_DeserializeUint16(arg, (uint16_t *)&nvram_index);
    arg = IPCUtil_DeserializeUint32(arg, (uint32_t *)&front_end_type);

    apiStatus = ENGAPIStorageGetDeliveryDescriptor(nvram_index, &delivery_descriptor, front_end_type);
    msgLen += IPCUtil_SizeofUint32();
    msgLen += sizeof(DELIVERY_DESC);

    IPCUtil_AllocateMessage(msg, msgLen, 0);

    status = IPCUtil_SerializeUint32(msg, apiStatus);
    if (OK == apiStatus)
    {
        IPCUtil_SerializeData(msg, (uint8_t *)&delivery_descriptor, sizeof(DELIVERY_DESC));
    }

    return status;
}

SYSTEM_STATUS ENGAPIStorageGetPreferenceLanguage_Stub(uint32_t msg_id,
                                             uint8_t *pl,
                                             uint32_t pl_sz,
                                             IPCUtil_Message *msg)
{
    LANG_TYPE langType = 0;
    LANG_PREF lang_pref;
    ISO639 lang = {{0}};
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    ULONG msg_len = 0u;
    STATUS api_status = ERROR;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&langType);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&lang_pref);
    EPGE_DBG(("ENGAPIStorageGetPreferenceLanguage_Stub: langType=%d", langType));

    api_status = ENGAPIStorageGetPreferenceLanguage(langType, lang_pref, &lang);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(ISO639);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg, (uint8_t *)&lang, sizeof(ISO639));

    EPGE_DBG(("ENGAPIStorageGetPreferenceLanguage_Stub Exit"));
    return status;
}

SYSTEM_STATUS ENGAPIStorageGetBookedProgramAlertTime_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    uint32_t msg_len = 0u;
    STATUS api_status = ERROR;
    USHORT booked_program_alert_time = 0;

    api_status = ENGAPIStorageGetBookedProgramAlertTime(&booked_program_alert_time);
    EPGE_DBG(("STORAGE_GetBookedProgramAlertTime: api_status[%d]", api_status));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint16();

    IPCUtil_AllocateMessage(msg, msg_len, 0);
    status = IPCUtil_SerializeUint32(msg, api_status);

    if (OK == api_status)
    {
        status |= IPCUtil_SerializeUint16(msg, booked_program_alert_time);
    }
    return status;
}

SYSTEM_STATUS ENGAPIStorageSetBookedProgramAlertTime_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    STATUS api_status = ERROR;
    const uint8_t *arg   = pl;
    USHORT booked_program_alert_time = 0;

    arg = IPCUtil_DeserializeUint16(arg, &booked_program_alert_time);

    api_status = ENGAPIStorageSetBookedProgramAlertTime(booked_program_alert_time);
    EPGE_DBG(("STORAGE_SetBookedProgramAlertTime_Stub: api_status[%d]", api_status));

    status = APPENGRPC_FillReturnStatus(msg, api_status);
    return status;
}

SYSTEM_STATUS ENGAPIStorageSetAudioDeviceOutputPref_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    STATUS api_status       = ERROR;
	DIGITAL_AUDIO_DEVICE audioDeviceType;
	DIGITAL_AUDIO_FORMAT_PREFERNCE audioFormatPref;

    EPGE_DBG((" ENGAPIStorageSetAudioDeviceOutputPref_Stub : START"));
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&audioDeviceType);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&audioFormatPref);

    api_status = ENGAPIStorageSetAudioDeviceOutputPref(audioDeviceType, audioFormatPref);

    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("Called ENGAPIStorageSetAudioDeviceOutputPref_Stub function and status %d,audioDeviceType:%d,audioFormatPref:%d", api_status,audioDeviceType,audioFormatPref));
    return status;
}

SYSTEM_STATUS ENGAPIStorageGetAudioDeviceOutputPref_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg)
{
    SYSTEM_STATUS status    = SYSTEM_STATUS_OK;
	DIGITAL_AUDIO_DEVICE audioDeviceType;
    DIGITAL_AUDIO_FORMAT_PREFERNCE audioFormatPref;
    STATUS api_status       = ERROR;
    uint32_t msg_len        = 0u;

    EPGE_DBG((" ENGAPIStorageGetAudioDeviceOutputPref_Stub : START"));

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&audioDeviceType);

    api_status = ENGAPIStorageGetAudioDeviceOutputPref(audioDeviceType, &audioFormatPref);

    EPGE_DBG(("MW ENGAPIStorageGetAudioDeviceOutputPref status: %d, audioDeviceType:%d,audioFormatPref:%d\n", api_status,audioDeviceType, audioFormatPref));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint32(msg, (uint32_t)audioFormatPref);

    EPGE_DBG((" ENGAPIStorageGetAudioDeviceOutputPref_Stub : END"));
    return status;
}

SYSTEM_STATUS ENGAPIStorageSetAudioRouting_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    STATUS api_status       = ERROR;
    UBYTE routing_value    = 0;

    EPGE_DBG((" ENGAPIStorageSetAudioRouting_Stub : START"));
    IPCUtil_DeserializeUint8(pl, &routing_value);

    api_status = ENGAPIStorageSetAudioRouting(routing_value);

    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("Called ENGAPIStorageSetAudioRouting function and status %d", api_status));
    return status;
}

SYSTEM_STATUS ENGAPIStorageGetAudioRouting_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
	uint32_t msg_len = 0u;
	STATUS api_status = ERROR;
	UBYTE routing_value    = 0;

	EPGE_DBG((" ENGAPIStorageGetAudioRouting_Stub : START"));
	api_status = ENGAPIStorageGetAudioRouting(&routing_value);

	msg_len += IPCUtil_SizeofUint32();
	msg_len += IPCUtil_SizeofUint8();
	IPCUtil_AllocateMessage(msg, msg_len, 0);
	status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint8(msg, routing_value);

	EPGE_DBG(("Called ENGAPIStorageGetAudioRouting function and status %d", api_status));
	return status;
}

SYSTEM_STATUS ENGAPIStorageSetVideoOutputGroupSettings_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    STATUS api_status       = ERROR;
	VIDEO_OUTPUT_TYPE video_output_type;
    PERSISTENT_VIDEO_OUTPUT_GROUP_SETTINGS video_output_group_settings;

    EPGE_DBG((" ENGAPIStorageSetAudioRouting_Stub : START"));
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&video_output_type);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&video_output_group_settings.display_format);
    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl,(uint16_t *)&video_output_group_settings.aspect_ratio);

    api_status = ENGAPIStorageSetVideoOutputGroupSettings(video_output_type,video_output_group_settings);

    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("Called ENGAPIStorageSetAudioRouting function and status %d", api_status));
    return status;

}

#ifdef FEATURE_HDSUPPORT
SYSTEM_STATUS ENGAPIStorageGetHDPort_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg)
{
	SYSTEM_STATUS stat	= SERIALIZE_FAILURE;
	uint32_t msg_len	= 0u;
	STATUS api_status   = ERROR;
	PERSISTENT_HD_PORT hd_port = {{0}};

	EPGE_DBG((" ENGAPIStorageGetHDPort_Stub "));

    pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, (uint8_t *)&hd_port.port_type);

	api_status = ENGAPIStorageGetHDPort(&hd_port);

	msg_len += IPCUtil_SizeofUint32();
	msg_len += sizeof(PERSISTENT_HD_PORT);

	IPCUtil_AllocateMessage(msg, msg_len, 0);

    stat = IPCUtil_SerializeUint32(msg, api_status);
	stat |= IPCUtil_SerializeData(msg, (uint8_t *)hd_port.pref_res,
		SAFE_ARRAY_SIZE(EPGE_NV_MAX_USER_VIDEO_MODES));
	stat |= IPCUtil_SerializeUint8(msg, hd_port.active_video_mode);
	stat |= IPCUtil_SerializeUint8(msg, hd_port.display_format);
	stat |= IPCUtil_SerializeUint8(msg, hd_port.aspect_ratio);
	stat |= IPCUtil_SerializeUint8(msg, hd_port.port_type);
	stat |= IPCUtil_SerializeUint8(msg, hd_port.enabled);
	stat |= IPCUtil_SerializeUint8(msg, hd_port.commit_mask);

	EPGE_DBG(("Called Client_SendMsg function and returned status %d.\n", api_status));
	return stat;
}

SYSTEM_STATUS ENGAPIStorageSetHDPort_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg)
{
	SYSTEM_STATUS stat	= SERIALIZE_FAILURE;
	STATUS api_status   = ERROR;
    const uint8_t *arg   = pl;
	PERSISTENT_HD_PORT hd_port = {{0}};

	EPGE_DBG((" ENGAPIStorageSetHDPort_Stub "));

	arg = IPCUtil_DeSerializeData(arg, (uint8_t *)hd_port.pref_res,
								SAFE_ARRAY_SIZE(EPGE_NV_MAX_USER_VIDEO_MODES));
	arg = IPCUtil_DeserializeUint8(arg, (uint8_t *)&hd_port.active_video_mode);
	arg = IPCUtil_DeserializeUint8(arg, (uint8_t *)&hd_port.display_format);
	arg = IPCUtil_DeserializeUint8(arg, (uint8_t *)&hd_port.aspect_ratio);
	arg = IPCUtil_DeserializeUint8(arg, (uint8_t *)&hd_port.port_type);
	arg = IPCUtil_DeserializeUint8(arg, (uint8_t *)&hd_port.enabled);
	arg = IPCUtil_DeserializeUint8(arg, (uint8_t *)&hd_port.commit_mask);

    api_status = ENGAPIStorageSetHDPort(&hd_port);

    stat= APPENGRPC_FillReturnStatus(msg, api_status);

	EPGE_DBG(("Called Client_SendMsg function and returned status %d", api_status));
	return stat;
}

SYSTEM_STATUS ENGAPIStorageSetActiveVideoOutputPorts_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    STATUS api_status = ERROR;
    const uint8_t *arg   = pl;
    USHORT video_port_mask = 0;

    arg = IPCUtil_DeserializeUint16(arg, &video_port_mask);
    api_status = ENGAPIStorageSetActiveVideoOutputPorts(video_port_mask);
    EPGE_DBG(("ENGAPIStorageSetActiveVideoOutputPorts_Stub: api_status[%d]", api_status));

    status = APPENGRPC_FillReturnStatus(msg, api_status);

    return status;
}

SYSTEM_STATUS ENGAPIStorageGetActiveVideoOutputPorts_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    uint32_t msg_len = 0u;
    STATUS api_status = ERROR;
    USHORT video_port_mask = 0;

    api_status = ENGAPIStorageGetActiveVideoOutputPorts(&video_port_mask);
    EPGE_DBG(("ENGAPIStorageGetActiveVideoOutputPorts_Stub: api_status[%d]", api_status));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint16();

    IPCUtil_AllocateMessage(msg, msg_len, 0);
    status = IPCUtil_SerializeUint32(msg, api_status);

    if (OK == api_status)
    {
        status |= IPCUtil_SerializeUint16(msg, video_port_mask);
    }
    return status;
}

#endif

SYSTEM_STATUS ENGAPIStorageSetVideoControl_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg)
{
	uint16_t idx;
	SYSTEM_STATUS stat	= SERIALIZE_FAILURE;
	STATUS api_status   = ERROR;
    const uint8_t *arg   = pl;
	PERSISTENT_VIDEO_CONTROL video_control;

	EPGE_DBG((" ENGAPIStorageSetVideoControl_Stub \n"));

	for (idx=0; idx<MAX_AUDIO_PREF_LANG; idx++)
		arg = IPCUtil_DeSerializeData(arg, (uint8_t *)video_control.subtitleLang[idx].lang,3);
	arg = IPCUtil_DeserializeUint16(arg, (uint16_t *)&video_control.commitMask);
	arg = IPCUtil_DeserializeUint32(arg, (uint32_t *)&video_control.tvAspectRatio);
	arg = IPCUtil_DeserializeUint8(arg, (uint8_t *)&video_control.autoTuneBookedProgram);

	arg = IPCUtil_DeserializeUint32(arg, (uint32_t *)&video_control.compositeVideoChannelMode);
	arg = IPCUtil_DeserializeUint8(arg, (uint8_t *)&video_control.compositeVideoChannelNumber);
	arg = IPCUtil_DeserializeUint8(arg, (uint8_t *)&video_control.compositeVideoSupported);
	arg = IPCUtil_DeserializeUint8(arg, (uint8_t *)&video_control.urgentMailEnable);

	arg = IPCUtil_DeserializeUint8(arg, (uint8_t *)&video_control.subtitleOnSameInputEnable);
	arg = IPCUtil_DeserializeUint32(arg, (uint32_t *)&video_control.videoStandardType);
	arg = IPCUtil_DeserializeUint32(arg, (uint32_t *)&video_control.displayModeType);
	arg = IPCUtil_DeserializeUint8(arg, (uint8_t *)&video_control.tv_type);

    api_status = ENGAPIStorageSetVideoControl(&video_control);

    stat = APPENGRPC_FillReturnStatus(msg, api_status);

	EPGE_DBG(("Called Client_SendMsg function and returned status %d", api_status));
	return stat;
}

SYSTEM_STATUS ENGAPIStorageGetVideoControl_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg)
{
	uint16_t idx;
	STATUS api_status   = ERROR;
	PERSISTENT_VIDEO_CONTROL video_control;
	SYSTEM_STATUS stat	= SERIALIZE_FAILURE;
	uint32_t msg_len	= 0u;

	EPGE_DBG((" ENGAPIStorageGetVideoControl \n"));

	api_status = ENGAPIStorageGetVideoControl(&video_control);

    msg_len += IPCUtil_SizeofUint32();
	msg_len += sizeof(PERSISTENT_VIDEO_CONTROL);

	IPCUtil_AllocateMessage(msg, msg_len, 0);

    stat = IPCUtil_SerializeUint32(msg, api_status);
	for (idx=0; idx<MAX_AUDIO_PREF_LANG; idx++)
	{
		stat |= IPCUtil_SerializeData(msg, (uint8_t *)video_control.subtitleLang[idx].lang,3);
	}
	stat |= IPCUtil_SerializeUint16(msg, video_control.commitMask);
	stat |= IPCUtil_SerializeUint32(msg, video_control.tvAspectRatio);
	stat |= IPCUtil_SerializeUint8(msg, video_control.autoTuneBookedProgram);
	stat |= IPCUtil_SerializeUint32(msg, video_control.compositeVideoChannelMode);
	stat |= IPCUtil_SerializeUint8(msg, video_control.compositeVideoChannelNumber);
	stat |= IPCUtil_SerializeUint8(msg, video_control.compositeVideoSupported);
	stat |= IPCUtil_SerializeUint8(msg, video_control.urgentMailEnable);
	stat |= IPCUtil_SerializeUint8(msg, video_control.subtitleOnSameInputEnable);
	stat |= IPCUtil_SerializeUint32(msg, video_control.videoStandardType);
	stat |= IPCUtil_SerializeUint32(msg, video_control.displayModeType);
	stat |= IPCUtil_SerializeUint8(msg, video_control.tv_type);

	EPGE_DBG(("Called Client_SendMsg function and returned status %d.\n", api_status));
	return stat;
}

SYSTEM_STATUS ENGAPIStorageSetVideoGuardControl_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_OK;
    const uint8_t *arg   = pl;
    uint32_t msg_len    = 0u;
    STATUS api_status   = ERROR;

    PERSISTENT_VIDEOGUARD_CONTROL video_guard_control;

    arg = IPCUtil_DeSerializeData(arg, (uint8_t *)&video_guard_control, sizeof(PERSISTENT_VIDEOGUARD_CONTROL));

    api_status = ENGAPIStorageSetVideoGuardControl(&video_guard_control);

    msg_len += IPCUtil_SizeofUint32();
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);

    return status;
}

SYSTEM_STATUS ENGAPIStorageGetActiveUser_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    uint32_t msg_len = 0u;
    STATUS api_status = ERROR;
    USHORT userID = 0;

    api_status = ENGAPIStorageGetActiveUser(&userID);

    EPGE_DBG(("ENGAPIStorageGetActiveUser: api_status[%d]", api_status));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint16();

    IPCUtil_AllocateMessage(msg, msg_len, 0);
    status = IPCUtil_SerializeUint32(msg, api_status);

    if (OK == api_status)
    {
        status |= IPCUtil_SerializeUint16(msg, userID);
    }
    return status;
}

#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
SYSTEM_STATUS ENGAPIStorageGetUpnpDeviceSettings_Stub(uint32_t msg_id,
                                          uint8_t *pl,
                                          uint32_t pl_sz,
                                          IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    STATUS api_status   = ERROR;
    STORAGE_UPNP_DEVICE_SETTINGS upnp_settings = {0};

    api_status = ENGAPIStorageGetUpnpDeviceSettings(&upnp_settings);

    EPGE_DBG(("ENGAPIStorageGetUpnpDeviceSettings: api_status[%d]", api_status));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(STORAGE_UPNP_DEVICE_SETTINGS);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint32(msg, upnp_settings.enabled_services);
    status |= IPCUtil_SerializeUint16(msg, upnp_settings.commit_mask);
    status |= IPCUtil_SerializeUint8(msg, upnp_settings.is_user_set_friendly_name);
    status |= IPCUtil_SerializeData(msg, (uint8_t *)upnp_settings.friendly_name,
                                    SAFE_ARRAY_SIZE(EPGE_NV_MAX_FRIENDLY_NAME_SIZE));

    return status;
}
#endif /* FEATURE_EPGE_UPNP_DEVICE_SETTINGS */

SYSTEM_STATUS ENGAPIStorageGetLocaleControl_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    STATUS api_status   = ERROR;
    PERSISTENT_LOCALE_CONTROL localeControl = {0};

    api_status = ENGAPIStorageGetLocaleControl(&localeControl);

    EPGE_DBG(("ENGAPIStorageGetLocaleControl: api_status[%d]", api_status));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(PERSISTENT_LOCALE_CONTROL);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint16(msg, localeControl.timeZoneOffset);
    status |= IPCUtil_SerializeUint16(msg, localeControl.regionID);
    status |= IPCUtil_SerializeData(msg, (uint8_t *)&localeControl.boxLanguage, sizeof(ISO639));

    return status;
}

SYSTEM_STATUS ENGAPIStorageSetLocaleControl_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg)
{
    SYSTEM_STATUS status   = SERIALIZE_FAILURE;
    STATUS api_status      = ERROR;
    const uint8_t *arg     = pl;
    uint32_t msg_len       = 0u;
    PERSISTENT_LOCALE_CONTROL localeControl = {0};

    arg = IPCUtil_DeSerializeData(arg, (uint8_t *)&localeControl, sizeof(PERSISTENT_LOCALE_CONTROL));
    api_status = ENGAPIStorageSetLocaleControl(&localeControl);

    EPGE_DBG(("ENGAPIStorageSetLocaleControl: api_status[%d]", api_status));

    status = APPENGRPC_FillReturnStatus(msg, api_status);

    return status;
}

