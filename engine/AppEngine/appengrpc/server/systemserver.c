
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
*  Task/Module Name    :  Native Part of SYSTEM setting Module               *
*  File Name           :
*  Author              :  Vamsi Kalyan									      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with System Module                *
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
#include "apiipc.h"
#include "apidld.h"
#include "apicontext.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apiprov.h"
#include "apiinit.h"
#include "apimodem.h"
#include "locator.h"

/* AppEngine */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "appbase.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"

#include "appengrpc.h"
#include "appengrpcserver.h"
#include "systemserver.h"

#include "safe_lib.h"

#if(defined _DEBUG  || defined WIN32)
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

static void NotifyStandByModeToClient(_in_ UBYTE mode);

SYSTEM_STATUS ENGAPISystemAPIGetVideoOutputGroups_Stub(uint32_t msg_id,
                                                  uint8_t *pl,
                                                  uint32_t pl_sz,
                                                  IPCUtil_Message *msg)
{
	SYSTEM_STATUS status	= SERIALIZE_OK;
	STATUS api_status		= ERROR;
	uint32_t msg_len		= 0u;
	AVAILABLE_VIDEO_OUTPUT_GROUPS video_output_groups;
	uint16_t idx;

	EPGE_DBG((" ENGAPISystemAPIGetVideoOutputGroups_stub : START"));

	api_status = ENGAPISystemAPIGetVideoOutputGroups(&video_output_groups);

	msg_len += IPCUtil_SizeofUint32();
	msg_len += sizeof(AVAILABLE_VIDEO_OUTPUT_GROUPS);

	IPCUtil_AllocateMessage(msg, msg_len, 0);

	status = IPCUtil_SerializeUint32(msg, api_status);
	status |= IPCUtil_SerializeUint8(msg, video_output_groups.num_video_out_groups);
	for (idx=0; idx<MAX_VIDEO_OUT_GROUPS;idx++){
		status |= IPCUtil_SerializeUint16(msg, video_output_groups.video_out_group[idx].video_out_group_id);
		status |= IPCUtil_SerializeUint16(msg, video_output_groups.video_out_group[idx].ports_connected);
		status |= IPCUtil_SerializeUint32(msg, video_output_groups.video_out_group[idx].video_out_group_type);
	}
	EPGE_DBG((" ENGAPISystemAPIGetVideoOutputGroups_stub : END"));
	return status;
}

SYSTEM_STATUS ENGAPISystemGetCurrentAspectRatioDisplayFormat_Stub(uint32_t msg_id,
                                                  uint8_t *pl,
                                                  uint32_t pl_sz,
                                                  IPCUtil_Message *msg)
{
	SYSTEM_STATUS status	= SERIALIZE_OK;
	STATUS api_status		= ERROR;
	uint32_t msg_len		= 0u;
	uint8_t video_out_group_id	= 0;
	uint8_t aspect_ratio;
	DisplayFormatType display_format;

	EPGE_DBG((" ENGAPISystemGetCurrentAspectRatioDisplayFormat_stub : START"));

	pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, &video_out_group_id);

	api_status = ENGAPISystemGetCurrentAspectRatioDisplayFormat(video_out_group_id, &aspect_ratio, &display_format);

	msg_len += IPCUtil_SizeofUint32();
	msg_len += IPCUtil_SizeofUint8();
	msg_len += IPCUtil_SizeofUint32();

	IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
	status |= IPCUtil_SerializeUint8(msg, aspect_ratio);
	status |= IPCUtil_SerializeUint32(msg, display_format);


	EPGE_DBG((" ENGAPISystemGetCurrentAspectRatioDisplayFormat_stub : END"));
	return status;
}

SYSTEM_STATUS ENGAPISystemSetAspectRatioDisplayFormat_Stub(uint32_t msg_id,
                                                  uint8_t *pl,
                                                  uint32_t pl_sz,
                                                  IPCUtil_Message *msg)
{
	STATUS api_status				= ERROR;
	UBYTE video_out_group_id;
	UBYTE aspect_ratio;
	DisplayFormatType display_format;

	EPGE_DBG((" ENGAPISystemSetAspectRatioDisplayFormat_stub : START"));

	pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, &video_out_group_id);
	pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, &aspect_ratio);
	pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&display_format);

	api_status = ENGAPISystemSetAspectRatioDisplayFormat(video_out_group_id,aspect_ratio,display_format);

	APPENGRPC_FillReturnStatus(msg, api_status);

	EPGE_DBG(("Calling ENGAPISystemSetAspectRatioDisplayFormat_stub: END"));
	return api_status;
}

SYSTEM_STATUS ENGAPISystemGetSTBOpertingMode_Stub(uint32_t msg_id,
                                                  uint8_t *pl,
                                                  uint32_t pl_sz,
                                                  IPCUtil_Message *msg)
{
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    uint32_t msg_len        = 0u;
    STATUS api_status       = ERROR;
    OPERATING_MODES stbMode = NORMAL_MODE;

    EPGE_DBG((" ENGAPISystemGetSTBOpertingMode_Stub : START"));

    api_status = ENGAPISystemGetSTBOpertingMode(&stbMode);

    EPGE_DBG(("Called ENGAPISystemGetSTBOpertingMode function and status %d & stbMode = %d", api_status, stbMode));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint32(msg, stbMode);

    EPGE_DBG((" ENGAPISystemGetSTBOpertingMode_Stub : END"));
    return status;
}

SYSTEM_STATUS ENGAPISystemSetSTBOperatingMode_Stub(uint32_t msg_id,
                                                   uint8_t *pl,
                                                   uint32_t pl_sz,
                                                   IPCUtil_Message *msg)
{
    OPERATING_MODES operating_mode  = NORMAL_MODE;
    STATUS api_status               = ERROR;

    EPGE_DBG((" ENGAPISystemSetSTBOperatingMode_Stub : START"));

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, &operating_mode);
    api_status = ENGAPISystemSetSTBOperatingMode(operating_mode);
    APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("Calling ENGAPISystemSetSTBOperatingMode function for operating_mode %d api_status %d", operating_mode, api_status));
    return IPCUTIL_STATUS_OK;
}

SYSTEM_STATUS ENGAPISystemSetWaitingRoomIsDisplayedToUser_Stub(uint32_t msg_id,
                                                   uint8_t *pl,
                                                   uint32_t pl_sz,
                                                   IPCUtil_Message *msg)
{
    BOOLEAN is_displayed_to_user  = 0;

    pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, &is_displayed_to_user);
    ENGAPISystemSetWaitingRoomIsDisplayedToUser(is_displayed_to_user);

    return SERIALIZE_OK;
}

SYSTEM_STATUS ENGAPISystemResetSTB_Stub(uint32_t msg_id,
                                        uint8_t *pl,
                                        uint32_t pl_sz,
                                        IPCUtil_Message *msg)
{
    EPGE_DBG((" ENGAPISystemResetSTB_Stub : START"));

    ENGAPISystemResetSTB();
    /* Non-Executable code */
    return SERIALIZE_OK;
}

SYSTEM_STATUS ENGAPISystemExitItvApp_Stub(uint32_t msg_id,
                                        uint8_t *pl,
                                        uint32_t pl_sz,
                                        IPCUtil_Message *msg)
{
    EPGE_DBG((" ENGAPISystemResetSTB_Stub : START"));

    ENGAPISystemExitItvApp();
    /* Non-Executable code */
    return SERIALIZE_OK;
}

SYSTEM_STATUS ENGAPISystemCheckPassThroughAudioOnHDMI_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    SYSTEM_STATUS status                   = SERIALIZE_FAILURE;
    uint32_t msg_len                       = 0u;
    STATUS api_status                      = ERROR;
    BOOLEAN pass_through_audio_status      = 0;

    EPGE_DBG(("ENGAPISystemCheckPassThroughAudioOnHDMI_Stub  : START"));

    api_status = ENGAPISystemCheckPassThroughAudioOnHDMI(&pass_through_audio_status);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint8();

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint8(msg, pass_through_audio_status);

    EPGE_DBG(("Called ENGAPISystemCheckPassThroughAudioOnHDMI_Stub function and status %d", api_status));
    return status;
}

SYSTEM_STATUS ENGAPISystemSetMuteState_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    STATUS api_status       = ERROR;
    BOOLEAN mute_state      = 0;
    BOOLEAN reset           = 0;

    EPGE_DBG((" ENGAPISystemSetMuteState_Stub : START"));

    pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, (uint8_t *)&mute_state);
    pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, (uint8_t *)&reset);

    api_status = ENGAPISystemSetMuteState(mute_state, reset);

    APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG((" ENGAPISystemSetMuteState_Stub : END"));
    return status;
}

SYSTEM_STATUS ENGAPISystemGetMuteState_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    uint32_t msg_len        = 0u;
    STATUS api_status       = ERROR;
    BOOLEAN mute_state      = 0;

    EPGE_DBG((" ENGAPISystemGetMuteState_Stub : START"));

    api_status = ENGAPISystemGetMuteState(&mute_state);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint8();

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint8(msg, mute_state);

    EPGE_DBG(("Called ENGAPISystemGetMuteState function and status %d", api_status));
    return status;
}

SYSTEM_STATUS ENGAPISystemSetInputVideoWindow_Stub(uint32_t msg_id,
                                                   uint8_t *pl,
                                                   uint32_t pl_sz,
                                                   IPCUtil_Message *msg)
{
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    STATUS api_status       = ERROR;
    uint16_t    x = 0,
                y = 0,
                width = 0,
                height = 0;

    EPGE_ENTRY_DBG(("ENGAPISystemSetInputVideoWindow_Stub"));

    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &x);
    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &y);
    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &width);
    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &height);

    api_status = ENGAPISystemSetInputVideoWindow(x, y, width, height);

    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_EXIT_DBG(("ENGAPISystemSetInputVideoWindow_Stub"));
    return status;
}

SYSTEM_STATUS ENGAPISystemSetOutputVideoWindow_Stub(uint32_t msg_id,
                                                    uint8_t *pl,
                                                    uint32_t pl_sz,
                                                    IPCUtil_Message *msg)
{
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    STATUS api_status       = ERROR;
    uint16_t    x = 0,
                y = 0,
                width = 0,
                height = 0;

    EPGE_ENTRY_DBG(("ENGAPISystemSetOutputVideoWindow_Stub"));

    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &x);
    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &y);
    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &width);
    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &height);

    api_status = ENGAPISystemSetOutputVideoWindow(x, y, width, height);

    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_EXIT_DBG(("ENGAPISystemSetOutputVideoWindow_Stub"));
    return status;
}

SYSTEM_STATUS ENGAPISystemEnableIOVideoWindows_Stub(uint32_t msg_id,
                                                    uint8_t *pl,
                                                    uint32_t pl_sz,
                                                    IPCUtil_Message *msg)
{
    SYSTEM_STATUS status     = SERIALIZE_FAILURE;
    STATUS api_status        = ERROR;
    BOOLEAN haveInputWindow  = FALSE,
            haveOutputWindow = FALSE;

    EPGE_ENTRY_DBG(("ENGAPISystemEnableIOVideoWindows_Stub"));

    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&haveInputWindow,
                                            sizeof(BOOLEAN));
    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&haveOutputWindow,
                                            sizeof(BOOLEAN));
    api_status = ENGAPISystemEnableIOVideoWindowsWithCore(haveInputWindow,
                                                  haveOutputWindow);

    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_EXIT_DBG(("ENGAPISystemEnableIOVideoWindows_Stub"));
    return status;
}

SYSTEM_STATUS ENGAPISystemGetVideoWindowEnableStatus_Stub(uint32_t msg_id,
                                                          uint8_t *pl,
                                                          uint32_t pl_sz,
                                                          IPCUtil_Message *msg)
{
    SYSTEM_STATUS status      = SERIALIZE_OK;
    uint32_t msg_len          = 0u;
    STATUS api_status         = OK;

    BOOLEAN cur_input_window  = FALSE,
            cur_output_window = FALSE;

    EPGE_ENTRY_DBG(("ENGAPISystemGetVideoWindowEnableStatus_Stub"));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(BOOLEAN);
    msg_len += sizeof(BOOLEAN);

    ENGAPISystemGetIOVideoWindowsEnableStatus(&cur_input_window, &cur_output_window);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg, (uint8_t *)&cur_input_window, sizeof(BOOLEAN));
    status |= IPCUtil_SerializeData(msg, (uint8_t *)&cur_output_window, sizeof(BOOLEAN));

    EPGE_EXIT_DBG(("ENGAPISystemGetVideoWindowEnableStatus_Stub"));
    return status;
}

SYSTEM_STATUS ENGAPISystemEnableVideoPlane_Stub(uint32_t msg_id,
                                                uint8_t *pl,
                                                uint32_t pl_sz,
                                                IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status    = ERROR;
    BOOLEAN state        = FALSE;

    EPGE_ENTRY_DBG(("ENGAPISystemEnableVideoPlane_Stub"));

    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&state,
                                            sizeof(BOOLEAN));
    api_status = ENGAPISystemEnableVideoPlaneWithCore(state);
    status = APPENGRPC_FillReturnStatus(msg, api_status);
    EPGE_EXIT_DBG(("ENGAPISystemEnableVideoPlane_Stub"));
    return status;
}

SYSTEM_STATUS ENGAPISystemGetVideoPlaneEnableStatus_Stub(uint32_t msg_id,
                                                          uint8_t *pl,
                                                          uint32_t pl_sz,
                                                          IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    ULONG msg_len = 0u;
    STATUS api_status = ERROR;
    BOOLEAN video_plane_enabled = 0;

    EPGE_DBG((" ENGAPISystemGetVideoPlaneEnableStatus_Stub : START"));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(BOOLEAN);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    api_status = ENGAPISystemGetVideoPlaneEnableStatus(&video_plane_enabled);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg, (uint8_t*)&video_plane_enabled, sizeof(BOOLEAN));

    EPGE_DBG((" ENGAPISystemGetVideoPlaneEnableStatus_Stub : END, api_status=%d", api_status));
    return status;
}

SYSTEM_STATUS ENGAPISystemGetProxyServerSetting_Stub(uint32_t msg_id,
                                                     uint8_t *pl,
                                                     uint32_t pl_sz,
                                                     IPCUtil_Message *msg)
{
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    uint32_t msg_len        = 0u;
    STATUS api_status       = ERROR;
    ENG_PROXY_SETTING proxy_setting = {{0}};

    EPGE_ENTRY_DBG(("ENGAPISystemGetProxyServerSetting_Stub"));

    api_status = ENGAPISystemGetProxyServerSetting(&proxy_setting);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(ENG_PROXY_SETTING);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg, (uint8_t*)&proxy_setting,
                                    sizeof(ENG_PROXY_SETTING));

    EPGE_EXIT_DBG(("ENGAPISystemGetProxyServerSetting_Stub"));
    return status;
}

SYSTEM_STATUS ENGAPISYSTEMSetTransientDisplayFormat_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    STATUS api_status       = ERROR;
    UBYTE display_mode;

    EPGE_DBG((" ENGAPISYSTEMSetTransientDisplayFormat_Stub : START"));

    pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, (uint8_t *)&display_mode);

    api_status = ENGAPISYSTEMSetTransientDisplayFormat(display_mode);

    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG((" ENGAPISYSTEMSetTransientDisplayFormat_Stub : END, api_status=%d", api_status));
    return status;
}

SYSTEM_STATUS ENGAPISYSTEMGetTransientDisplayFormat_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    ULONG msg_len = 0u;
    STATUS api_status = ERROR;
    UBYTE display_mode = 0;

    EPGE_DBG((" ENGAPISYSTEMGetTransientDisplayFormat_Stub : START"));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint8();

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    api_status = ENGAPISYSTEMGetTransientDisplayFormat(&display_mode);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint8(msg, display_mode);

    EPGE_DBG((" ENGAPISYSTEMGetTransientDisplayFormat_Stub : END, api_status=%d", api_status));
    return status;
}

SYSTEM_STATUS ENGAPIClientGetDefaultTuningDataListSize_Stub(uint32_t msg_id,
                                                          uint8_t *pl,
                                                          uint32_t pl_sz,
                                                          IPCUtil_Message *msg)
{
	SYSTEM_STATUS status= SERIALIZE_FAILURE;
    USHORT tag = 0;
    USHORT size = 0;
    const uint8_t *arg  = pl;

    arg = IPCUtil_DeserializeUint16(arg, &tag);

    size = ENGAPIClientGetDefaultTuningDataListSize(tag);

	APPENGRPC_FillReturnStatus(msg, size);

	return status;
}

SYSTEM_STATUS ENGAPIClientGetDefaultTuningData_Stub(uint32_t msg_id,
                                                          uint8_t *pl,
                                                          uint32_t pl_sz,
                                                          IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    STATUS apiStatus   = ERROR;
    uint32_t msgLen    = 0u;

    USHORT entry_point_index = 0;
    DELIVERY_DESC delivery_desc = {0};
    const uint8_t *arg  = pl;

    arg = IPCUtil_DeserializeUint16(arg, &entry_point_index);


    apiStatus = ENGAPIClientGetDefaultTuningData(entry_point_index, &delivery_desc);
    msgLen += IPCUtil_SizeofUint32();
    msgLen += sizeof(DELIVERY_DESC);

    IPCUtil_AllocateMessage(msg, msgLen, 0);

    status = IPCUtil_SerializeUint32(msg, apiStatus);
    if (OK == apiStatus)
    {
        IPCUtil_SerializeData(msg, (uint8_t *)&delivery_desc, sizeof(DELIVERY_DESC));
    }

    return status;
}

SYSTEM_STATUS ENGAPISystemGetSubtitleDisplayState_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_OK;
    uint32_t msg_len = 0;
    BOOLEAN state = 0;
    STATUS apiStatus = OK;

    ENGAPISystemGetSubtitleDisplayState(&state);

    msg_len += IPCUtil_SizeofUint32();
    msg_len +=  sizeof(BOOLEAN);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, apiStatus);
    status |= IPCUtil_SerializeData(msg, (uint8_t *)&state,
                                    sizeof(BOOLEAN));

    EPGE_DBG((" ENGAPISystemGetSubtitleDisplayState function "));
    return status;
}

SYSTEM_STATUS ENGAPISystemSetCoreConfigParam_Stub(uint32_t msg_id,
                                                  uint8_t *pl,
                                                  uint32_t pl_sz,
                                                  IPCUtil_Message *msg)
{
    uint32_t msg_len        = 0;
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    STATUS api_status       = ERROR;
    TAG config_data = 0;
    CORE_CONFIG_PARAM param;


    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, &param);
    pl = (uint8_t *) IPCUtil_DeserializeUintptr_t(pl, (uintptr_t *)&config_data);

    EPGE_DBG(("ENGAPISystemSetCoreConfigParam_Stub:config_data[%#X] param[%d]", config_data,param));
    api_status =  ENGAPISystemSetCoreConfigParam(param,config_data);

    msg_len += IPCUtil_SizeofUint32();
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);

    EPGE_DBG(("ENGAPISystemSetCoreConfigParam_Stub:status[%#X]", status));
    return status;
}

SYSTEM_STATUS ENGAPISystemRegisterStandbyHandler_Stub(BOOLEAN reg,
                                                        uint8_t *pl,
                                                        uint32_t pl_sz,
                                                        IPCUtil_Message *msg)
{
    if(TRUE == reg)
    {
        ENGAPISystemRegisterStandbyHandler(NotifyStandByModeToClient);
    }
    else
    {
        ENGAPISystemRegisterStandbyHandler(NULL);
    }

    return SYSTEM_STATUS_OK;
}

static void NotifyStandByModeToClient(_in_ UBYTE mode)
{
    uint32_t msg_len = 0u;
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint8();

    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    stat = IPCUtil_SerializeUint32(&msg, EPGE_EVENT_ID_SYSTEM_STANDBY_MODE);
    stat |= IPCUtil_SerializeUint8(&msg, mode);

    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_NOTIFY_EVENT;
        APPENGRPCSERVER_SendMsgToClient(IPC_MSG_TYPE_ASYNC, &msg);
    }
    IPCUtil_FreeMessage(&msg);
}

SYSTEM_STATUS ENGAPISystemGetVideoDecoderConfig_Stub(uint32_t msg_id,
                                                          uint8_t *pl,
                                                          uint32_t pl_sz,
                                                          IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    STATUS api_status   = ERROR;
    uint32_t msgLen    = 0u;
    VIDEO_CONFIG video_config = {0};

    EPGE_DBG((" ENGAPISystemGetVideoDecoderConfig_Stub : START"));

    api_status = ENGAPISystemGetVideoDecoderConfig(&video_config);

    msgLen += IPCUtil_SizeofUint32();
    if (OK == api_status)
    {
        msgLen += sizeof(VIDEO_CONFIG);
    }

    IPCUtil_AllocateMessage(msg, msgLen, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    if (OK == api_status)
    {
        status |= IPCUtil_SerializeData(msg, (uint8_t *)&video_config, sizeof(VIDEO_CONFIG));
    }

    EPGE_DBG((" ENGAPISystemGetVideoDecoderConfig_Stub : END, api_status=%d", api_status));
    return status;
}

STATUS ENGAPISystemGetConnectivityState_Stub(uint32_t msg_id,
                                                  uint8_t *pl,
                                                  uint32_t pl_sz,
                                                  IPCUtil_Message *msg)
{
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    uint32_t msg_len        = 0u;
    STATUS api_status       = OK;
    int connectionstate = 0;

    EPGE_DBG((" ENGAPISystemGetConnectivityState_Stub : START"));

    api_status = ENGAPISystemGetConnectivityState(&connectionstate);

    EPGE_DBG(("Called ENGAPISystemGetConnectivityState_Stub function and status=%d & state=%d", api_status, connectionstate));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint32(msg, connectionstate);

    EPGE_DBG((" ENGAPISystemGetConnectivityState_Stub : END"));
    return status;
}


SYSTEM_STATUS ENGAPISystemGetMgwClientState_Stub( uint32_t msg_id,
                                                            uint8_t *pl,
                                                            uint32_t pl_sz,
                                                            IPCUtil_Message *msg)
{
    SYSTEM_STATUS status        = SERIALIZE_FAILURE;
    uint32_t msg_len            = 0u;
    STATUS api_status           = ERROR;
    UBYTE   mgw_client_state    = 0;

    api_status = ENGAPISystemGetMgwClientState(&mgw_client_state);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint8();

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint8(msg, mgw_client_state);

    EPGE_DBG(("ENGAPISystemGetMgwClientState_Stub : mgw client state %d and status %d", mgw_client_state, api_status));
    return status;

}

SYSTEM_STATUS ENGAPISystemCloseAllMediaDevice_Stub(uint32_t msg_id,
                                                   uint8_t *pl,
                                                   uint32_t pl_sz,
                                                   IPCUtil_Message *msg)
{
    STATUS api_status = ERROR;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;

    EPGE_DBG((" ENGAPISystemCloseAllMediaDevice_Stub : START"));

    api_status = ENGAPISystemCloseAllMediaDevice();
    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("ENGAPISystemCloseAllMediaDevice_Stub END"));
    return status;
}

SYSTEM_STATUS ENGAPISystemOpenAllMediaDevice_Stub(uint32_t msg_id,
                                                   uint8_t *pl,
                                                   uint32_t pl_sz,
                                                   IPCUtil_Message *msg)
{
    STATUS api_status = ERROR;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;

    EPGE_DBG((" ENGAPISystemOpenAllMediaDevice_Stub : START"));

    api_status = ENGAPISystemOpenAllMediaDevice();
    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG((" ENGAPISystemOpenAllMediaDevice_Stub : END"));
    return status;
}

SYSTEM_STATUS ENGAPISystemSwitchXSystemModeExternal_Stub(uint32_t msg_id,
                                                   uint8_t *pl,
                                                   uint32_t pl_sz,
                                                   IPCUtil_Message *msg)
{
    STATUS api_status = ERROR;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;

    EPGE_DBG((" ENGAPISystemSwitchXSystemModeExternal_Stub : START"));

    api_status = ENGAPISystemSwitchXSystemModeExternal();
    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("ENGAPISystemSwitchXSystemModeExternal_Stub END"));
    return status;
}

SYSTEM_STATUS ENGAPISystemSwitchXSystemModeApp_Stub(uint32_t msg_id,
                                                   uint8_t *pl,
                                                   uint32_t pl_sz,
                                                   IPCUtil_Message *msg)
{
    STATUS api_status = ERROR;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;

    EPGE_DBG((" ENGAPISystemSwitchXSystemModeApp_Stub : START"));

    api_status = ENGAPISystemSwitchXSystemModeApp();
    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("ENGAPISystemSwitchXSystemModeApp_Stub END"));
    return status;
}


SYSTEM_STATUS ENGAPISystemBleep_Stub(uint32_t msg_id,
                               uint8_t *pl,
                               uint32_t pl_sz,
                               IPCUtil_Message *msg)
{
    STATUS api_status = ERROR;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    UBYTE duration = 0U;

    pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, (uint8_t *)&duration);

    EPGE_DBG((" ENGAPISystemBleep_Stub : Duration[%d]", duration));

    api_status = ENGAPISystemBleep(duration);
    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG((" ENGAPISystemBleep_Stub : Status[%x]", status));
    return status;
}

SYSTEM_STATUS ENGAPISystemStartMonitoringSE_Stub(uint32_t msg_id,
                               uint8_t *pl,
                               uint32_t pl_sz,
                               IPCUtil_Message *msg)
{
    STATUS api_status = ERROR;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;

    api_status = ENGAPISystemStartMonitoringSE();
    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG((" ENGAPISystemStartMonitoringSE_Stub : Status[%x]", status));
    return status;
}

SYSTEM_STATUS ENGAPISystemSecureNvramClear_Stub(uint32_t msg_id,
                                        uint8_t *pl,
                                        uint32_t pl_sz,
                                        IPCUtil_Message *msg)
{
    STATUS api_status = OK;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;

    EPGE_DBG((" ENGAPISystemSecureNvramClear_Stub : START"));

#ifdef FEATURE_SECURE_NVRAM_CLEAR_FROM_EPG
    ENGAPISystemSecureNvramClear();
#else
    EPGE_ERROR_DBG((" NVRAM clear feature is not supported"));
#endif /*FEATURE_SECURE_NVRAM_CLEAR_FROM_EPG*/

    /* Non-Executable code because nvramclear will reboot box */
    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG((" ENGAPISystemSecureNvramClear_Stub : END"));
    return status;
}

SYSTEM_STATUS ENGAPISystemRegisterApplicationActiveStatus_Stub(uint32_t msg_id,
                                        uint8_t *pl,
                                        uint32_t pl_sz,
                                        IPCUtil_Message *msg)
{
    STATUS api_status = ERROR;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    BOOLEAN active_status = 0U;

    EPGE_DBG(("ENGAPISystemRegisterApplicationActiveStatus_Stub : START"));

    pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, (uint8_t *)&active_status);

    EPGE_DBG(("ENGAPISystemRegisterApplicationActiveStatus : active_status[%d]", active_status));

    api_status = ENGAPISystemRegisterApplicationActiveStatus(active_status);
    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("ENGAPISystemRegisterApplicationActiveStatus_Stub : END"));
    return status;
}

SYSTEM_STATUS ENGAPISystemEnableGFXClients_Stub(uint32_t msg_id,
                                        uint8_t *pl,
                                        uint32_t pl_sz,
                                        IPCUtil_Message *msg)
{
    STATUS api_status = ERROR;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    BOOLEAN enable = 0U;

    EPGE_DBG(("ENGAPISystemEnableGFXClients_Stub : START"));

    pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, (uint8_t *)&enable);

    EPGE_DBG(("ENGAPISystemEnableGFXClients_Stub : enable[%d]", enable));

    api_status = ENGAPISystemEnableGFXClients(enable);
    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("ENGAPISystemEnableGFXClients_Stub : END"));
    return status;
}

SYSTEM_STATUS ENGAPISystemUIStart_Stub(uint32_t msg_id,
                                        uint8_t *pl,
                                        uint32_t pl_sz,
                                        IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;

    EPGE_DBG(("ENGAPISystemUIStart_Stub : START"));
    status = APPENGRPC_FillReturnStatus(msg, ENGAPISystemUIStart());
    EPGE_DBG(("ENGAPISystemUIStart_Stub : status[0x%X]", status));

    EPGE_DBG(("ENGAPISystemUIStart_Stub : END"));
    return status;
}

SYSTEM_STATUS ENGAPISystemUIStop_Stub(uint32_t msg_id,
                                        uint8_t *pl,
                                        uint32_t pl_sz,
                                        IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;

    EPGE_DBG(("ENGAPISystemUIStop_Stub : START"));
    status = APPENGRPC_FillReturnStatus(msg, ENGAPISystemUIStop());
    EPGE_DBG(("ENGAPISystemUIStop_Stub : status[0x%X]", status));

    EPGE_DBG(("ENGAPISystemUIStop_Stub : END"));
    return status;
}

SYSTEM_STATUS ENGAPISystemUISetVisible_Stub(uint32_t msg_id,
                                        uint8_t *pl,
                                        uint32_t pl_sz,
                                        IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    BOOLEAN visibility = 0U;

    EPGE_DBG(("ENGAPISystemUISetVisible_Stub : START"));
    pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, (uint8_t *)&visibility);
    status = APPENGRPC_FillReturnStatus(msg, ENGAPISystemUISetVisible(visibility));
    EPGE_DBG(("ENGAPISystemUISetVisible_Stub : visibility[%d] status[0x%X]", visibility, status));

    EPGE_DBG(("ENGAPISystemUISetVisible_Stub : END"));
    return status;
}


SYSTEM_STATUS ENGAPISystemIsTimeValid_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    uint32_t msg_len        = 0u;
    STATUS api_status       = OK;
    BOOLEAN is_time_valid   = 0;

    EPGE_DBG(("ENGAPISystemIsTimeValid_Stub: START"));

    is_time_valid = ENGAPISystemIsTimeValid();

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint8();

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint8(msg, is_time_valid);

    EPGE_DBG(("ENGAPISystemIsTimeValid_Stub: status: %d is_time_valid: %d",
                status, is_time_valid));

    return status;
}

SYSTEM_STATUS ENGAPISystemSetAppExclusiveArea_Stub(uint32_t msg_id, uint8_t * pl, uint32_t pl_sz, IPCUtil_Message * msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;
    STATUS api_status   = ERROR;
    OSD_WINDOW exclusive_area = {0};

    EPGE_DBG(("ENGAPISystemSetAppExclusiveArea_Stub : START"));

    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&exclusive_area, sizeof(OSD_WINDOW) );

    EPGE_DBG(("ENGAPISystemSetAppExclusiveArea_Stub(): exclusive_area: (x,y) = (%d, %d); (w, h) = (%d, %d)", exclusive_area.x, exclusive_area.y, exclusive_area.width, exclusive_area.height));

    api_status = ENGAPISystemSetAppExclusiveArea(&exclusive_area);

    msg_len += IPCUtil_SizeofUint32();
    IPCUtil_AllocateMessage(msg, msg_len, 0);
    status = IPCUtil_SerializeUint32(msg, api_status);

    EPGE_DBG(("ENGAPISystemSetAppExclusiveArea_Stub : END: status: %d", status));

    return status;
}

SYSTEM_STATUS ENGAPISystemRegisterBatteryStatus_Stub(uint32_t msg_id,
                                        uint8_t *pl,
                                        uint32_t pl_sz,
                                        IPCUtil_Message *msg)
{
    STATUS api_status = ERROR;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    BOOLEAN battery_status = 0U;

    EPGE_DBG(("ENGAPISystemRegisterBatteryStatus_Stub: START"));

    pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, (uint8_t *)&battery_status);

    EPGE_DBG(("ENGAPISystemRegisterBatteryStatus: battery_status[%d]", battery_status));

    api_status = ENGAPISystemRegisterBatteryStatus(battery_status);
    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("ENGAPISystemRegisterBatteryStatus_Stub : END"));
    return status;
}

SYSTEM_STATUS ENGAPISystemUIAnimCreate_Stub(uint32_t msg_id,
                                        uint8_t *pl,
                                        uint32_t pl_sz,
                                        IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;

    EPGE_DBG(("ENGAPISystemUIAnimCreate_Stub : START"));
    status = APPENGRPC_FillReturnStatus(msg, ENGAPISystemUIAnimCreate());
    EPGE_DBG(("ENGAPISystemUIAnimCreate_Stub : status[0x%X]", status));

    EPGE_DBG(("ENGAPISystemUIAnimCreate_Stub : END"));
    return status;
}

SYSTEM_STATUS ENGAPISystemUIAnimDestroy_Stub(uint32_t msg_id,
                                        uint8_t *pl,
                                        uint32_t pl_sz,
                                        IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;

    EPGE_DBG(("ENGAPISystemUIAnimDestroy_Stub : START"));
    status = APPENGRPC_FillReturnStatus(msg, ENGAPISystemUIAnimDestroy());
    EPGE_DBG(("ENGAPISystemUIAnimDestroy_Stub : status[0x%X]", status));

    EPGE_DBG(("ENGAPISystemUIAnimDestroy_Stub : END"));
    return status;
}

SYSTEM_STATUS ENGAPISystemUIAnimSetVisible_Stub(uint32_t msg_id,
                                        uint8_t *pl,
                                        uint32_t pl_sz,
                                        IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    BOOLEAN visibility = 0U;

    EPGE_DBG(("ENGAPISystemUIAnimSetVisible_Stub : START"));
    pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, (uint8_t *)&visibility);
    status = APPENGRPC_FillReturnStatus(msg, ENGAPISystemUIAnimSetVisible(visibility));
    EPGE_DBG(("ENGAPISystemUIAnimSetVisible_Stub : visibility[%d] status[0x%X]", visibility, status));

    EPGE_DBG(("ENGAPISystemUIAnimSetVisible_Stub : END"));
    return status;
}

SYSTEM_STATUS ENGAPISystemRegisterVwsEventStatus_Stub(uint32_t msg_id,
                                        uint8_t *pl,
                                        uint32_t pl_sz,
                                        IPCUtil_Message *msg)
{
    STATUS api_status = ERROR;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    BOOLEAN vws_event_status = 0U;

    EPGE_DBG(("ENGAPISystemRegisterVwsEventStatus_Stub: START"));

    pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, (uint8_t *)&vws_event_status);

    EPGE_DBG(("ENGAPISystemRegisterVwsEventStatus_Stub: vws_event_status[%d]", vws_event_status));

    api_status = ENGAPISystemRegisterVwsEventStatus(vws_event_status);
    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("ENGAPISystemRegisterVwsEventStatus_Stub : END"));
    return status;
}

SYSTEM_STATUS ENGAPISystemSetSTBHouseholdId_Stub(uint32_t msg_id,
             uint8_t            *pl,
             uint32_t           pl_sz,
             IPCUtil_Message    *msg)
{
    SYSTEM_STATUS           status = SERIALIZE_FAILURE;
    STATUS                  api_status = ERROR;
    UBYTE hhid[ENG_HOUSEHOLD_ID_MAXSIZE] = {0};

    pl = (uint8_t *)IPCUtil_DeSerializeString(pl, hhid);
    EPGE_DBG(("ENGAPISystemSetSTBHouseholdId_Stub: event_details[%s]", hhid));

    api_status = ENGAPISystemSetSTBHouseholdId(hhid);

    status = APPENGRPC_FillReturnStatus(msg, api_status);
    EPGE_DBG(("ENGAPISystemSetSTBHouseholdId_Stub: status[%d]", status));
    return status;
}

SYSTEM_STATUS ENGAPISystemGetCommercialIconInfo_Stub(uint32_t msg_id,
                                                     uint8_t *pl,
                                                     uint32_t pl_sz,
                                                     IPCUtil_Message *msg)
{
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    uint32_t msg_len        = 0u;
    STATUS api_status       = ERROR;
    SYSTEM_COMMERCIAL_ICON_INFO commercial_icon;

    EPGE_ENTRY_DBG(("ENGAPISystemGetCommercialIconInfo_Stub"));

    memset_s(&commercial_icon, sizeof(SYSTEM_COMMERCIAL_ICON_INFO), 0, sizeof(SYSTEM_COMMERCIAL_ICON_INFO));
    api_status = ENGAPISystemGetCommercialIconInfo(&commercial_icon);

    msg_len += (uint32_t) IPCUtil_SizeofUint32();
    msg_len += (uint32_t) sizeof(SYSTEM_COMMERCIAL_ICON_INFO);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg, (uint8_t*)&commercial_icon,
                                    (uint16_t)(sizeof(SYSTEM_COMMERCIAL_ICON_INFO)));

    EPGE_EXIT_DBG(("ENGAPISystemGetCommercialIconInfo_Stub"));
    return status;
}

