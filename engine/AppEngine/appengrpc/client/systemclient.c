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
*  Task/Module Name    :  System setting Module
*  File Name           :  systemclient.c
*  Author              :  Vamsi Kalyan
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
#include "hditype.h"
#include "device.h"
#include <nds/xstd.h>
#include "xtv1_037.h"

#include "apitype.h"
#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apinvram.h"
#include "apievent.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apiipc.h"
#include "apidld.h"
#include "apiprov.h"
#include "apiinit.h"
#include "apiinit.h"
#include "apimodem.h"
#include "apicontext.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "memman_api.h"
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

/******************************** Declarations ****************************/

typedef void (*StandByStatusCalbk)(UBYTE mode);

void SYSTEMCLIENT_StandByModeHandlerStub(_in_ void *payload, _in_ void *clbk_fp);

WindowArea f_outputVideoWindowArea = {0};

/******************************** Definitions ******************************/

STATUS ENGAPISystemAPIGetVideoOutputGroups( _out_ AVAILABLE_VIDEO_OUTPUT_GROUPS * pvideo_output_groups)
{
	uint32_t		api_status	= ERROR;
	uint32_t		msg_out_len = 0u;
	IPCUtil_Message msg 		= {0};
	const uint8_t	*args		= NULL;
	uint16_t        idx;

	EPGE_DBG((" ENGAPISystemAPIGetVideoOutputGroups : -START "));

	if (NULL !=  pvideo_output_groups)
	{
		msg_out_len += sizeof(AVAILABLE_VIDEO_OUTPUT_GROUPS);

		IPCUtil_AllocateMessage(&msg, 0, msg_out_len);

		*(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_VIDEO_OUT_GROUPS;

		api_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

		if (OK == api_status)
		{
			args = IPCUtil_GetOutBuffer(&msg);
			args = IPCUtil_DeserializeUint8(args, &pvideo_output_groups->num_video_out_groups);
			for (idx = 0; idx<MAX_VIDEO_OUT_GROUPS; idx++)
			{
				args = IPCUtil_DeserializeUint16(args, &pvideo_output_groups->video_out_group[idx].video_out_group_id);
				args = IPCUtil_DeserializeUint16(args, &pvideo_output_groups->video_out_group[idx].ports_connected);
				args = IPCUtil_DeserializeUint32(args, (uint32_t *)&pvideo_output_groups->video_out_group[idx].video_out_group_type);
			}
		}
		IPCUtil_FreeMessage(&msg);
	}

	EPGE_DBG((" ENGAPISystemAPIGetVideoOutputGroups : -- END "));
	return api_status;
}

STATUS ENGAPISystemGetCurrentAspectRatioDisplayFormat(_in_ UBYTE video_out_group_id, _out_ UBYTE *p_aspect_ratio,
			_out_ DisplayFormatType *p_display_format)
{
    SYSTEM_STATUS   status      = SERIALIZE_FAILURE;
    uint32_t        api_status  = ERROR;
    uint32_t        msg_in_len  = 0u;
    uint32_t        msg_out_len = 0u;
    IPCUtil_Message msg         = {0};
    const uint8_t   *args       = NULL;

    EPGE_DBG((" ENGAPISystemGetCurrentAspectRatioDisplayFormat : -START video_out_group_id:%d", video_out_group_id));

    if (NULL !=  p_aspect_ratio && NULL !=  p_display_format)
    {
        msg_in_len += IPCUtil_SizeofUint8();

        msg_out_len += IPCUtil_SizeofUint8();
        msg_out_len += IPCUtil_SizeofUint32();

        IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);
        status = IPCUtil_SerializeUint8(&msg, video_out_group_id);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_AR_DF;

		if (status == SERIALIZE_OK)
			api_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == api_status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint8(args,p_aspect_ratio);
            args = IPCUtil_DeserializeUint32(args, (uint32_t *)p_display_format);
        }

        IPCUtil_FreeMessage(&msg);
    }
    EPGE_DBG((" ENGAPISystemGetCurrentAspectRatioDisplayFormat : -- END "));
    return api_status;
}

STATUS ENGAPISystemSetAspectRatioDisplayFormat(_in_ UBYTE video_out_group_id,_in_ UBYTE aspect_ratio,
		_in_ DisplayFormatType display_format)
{
	SYSTEM_STATUS stat	= SERIALIZE_FAILURE;
	IPCUtil_Message msg = {0};
	uint32_t msg_len	= 0u;
	STATUS status		= ERROR;

	EPGE_DBG((" ENGAPISystemSetAspectRatioDisplayFormat "));

	msg_len += IPCUtil_SizeofUint8();
	msg_len += IPCUtil_SizeofUint8();
	msg_len += IPCUtil_SizeofUint32();

	IPCUtil_AllocateMessage(&msg, msg_len, IPCUtil_SizeofUint32());

	stat = IPCUtil_SerializeUint8(&msg, video_out_group_id);
	stat |= IPCUtil_SerializeUint8(&msg, aspect_ratio);
	stat |= IPCUtil_SerializeUint32(&msg, display_format);


	*(msg.msg_id) = EPGE_RPC_FUNC_ID_SET_AR_DF;

	if (stat == SERIALIZE_OK)
		status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

	EPGE_DBG(("Called Client_SendMsg function and returned status %d.", status));
	IPCUtil_FreeMessage(&msg);
	return status;
}

STATUS ENGAPISystemGetSTBOpertingMode(OPERATING_MODES *stbMode)
{
    uint32_t status         = ERROR;
    uint32_t msg_out_len    = 0u;
    IPCUtil_Message msg     = {0};
    const uint8_t *args     = 0;

    EPGE_DBG((" ENGAPISystemGetSTBOpertingMode START"));

    if (NULL != stbMode)
    {
        msg_out_len += IPCUtil_SizeofUint32();
        msg_out_len += IPCUtil_SizeofUint32();

        IPCUtil_AllocateMessage(&msg, 0, msg_out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_STB_OPERATING_MODE;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint32(args, stbMode);
            EPGE_DBG(("ENGAPISystemGetSTBOpertingMode: stbMode=%d", *stbMode));
        }
        IPCUtil_FreeMessage(&msg);
    }
    EPGE_DBG((" ENGAPISystemGetSTBOpertingMode END"));
    return status;
}

STATUS ENGAPISystemSetSTBOperatingMode(OPERATING_MODES operating_mode)
{
    IPCUtil_Message msg = {0};
    STATUS status       = ERROR;
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;

    EPGE_DBG((" ENGAPISystemSetSTBOperatingMode START"));

    IPCUtil_AllocateMessage(&msg, IPCUtil_SizeofUint32(), IPCUtil_SizeofUint32());

    stat = IPCUtil_SerializeUint32(&msg, operating_mode);

    *(msg.msg_id) = EPGE_RPC_FUNC_ID_SET_STB_OPERATING_MODE;

	if (stat == SERIALIZE_OK)
	    status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

    IPCUtil_FreeMessage(&msg);
    EPGE_DBG(("Called Client_SendMsg function and returned status %d.", status));
    return status;
}

void ENGAPISystemSetWaitingRoomIsDisplayedToUser(BOOLEAN is_displayed_to_user)
{
    IPCUtil_Message msg = {0};
    uint32_t msg_len    = 0u;
    STATUS status       = ERROR;
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;

    msg_len += IPCUtil_SizeofUint8();
    IPCUtil_AllocateMessage(&msg, msg_len, IPCUtil_SizeofUint32());

    stat = IPCUtil_SerializeUint8(&msg, is_displayed_to_user);
    *(msg.msg_id) = EPGE_RPC_FUNC_ID_SET_WAITING_ROOM_IS_DISPLAYED_TO_USER;
    if (stat == SERIALIZE_OK)
    {
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }
    IPCUtil_FreeMessage(&msg);
    return;
}

void ENGAPISystemResetSTB(void)
{
     IPCUtil_Message msg = {0};

     EPGE_DBG((" ENGAPISystemResetSTB START"));

     IPCUtil_AllocateMessage(&msg, 0, 0);
     *(msg.msg_id) = EPGE_RPC_FUNC_ID_RESET_STB;

     APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

     IPCUtil_FreeMessage(&msg);
     EPGE_DBG((" ENGAPISystemResetSTB END"));
     return;
}

void ENGAPISystemExitItvApp(void)
{
     IPCUtil_Message msg = {0};

     EPGE_DBG((" ENGAPISystemExitItvApp START"));

     IPCUtil_AllocateMessage(&msg, 0, 0);
     *(msg.msg_id) = EPGE_RPC_FUNC_ID_EPG_REQUEST_TO_EXIT_APP;

     APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

     IPCUtil_FreeMessage(&msg);
     EPGE_DBG((" ENGAPISystemExitItvApp END"));
     return;
}

STATUS ENGAPISystemSecureNvramClear(void)
{
    IPCUtil_Message msg = {0};
    STATUS status       = ERROR;

    EPGE_DBG((" ENGAPISystemSecureNvramClear START"));

    IPCUtil_AllocateMessage(&msg, 0, 0);
    *(msg.msg_id) = EPGE_RPC_FUNC_ID_SECURE_NVRAM_CLEAR;

    status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

    IPCUtil_FreeMessage(&msg);
    EPGE_DBG(("Called Client_SendMsg function and returned status %d.", status));

    EPGE_DBG((" ENGAPISystemSecureNvramClear END"));

    return status;
}

STATUS ENGAPISystemBleep(_in_ UBYTE duration)
{
    IPCUtil_Message msg = {0};
    STATUS status       = ERROR;
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;

    EPGE_DBG((" ENGAPISystemBleep"));

    IPCUtil_AllocateMessage(&msg, IPCUtil_SizeofUint8(), IPCUtil_SizeofUint32());

    stat = IPCUtil_SerializeUint8(&msg, duration);

    *(msg.msg_id) = EPGE_RPC_FUNC_ID_BLEEP;

    if (stat == SERIALIZE_OK)
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

    IPCUtil_FreeMessage(&msg);
    EPGE_DBG(("Called Client_SendMsg function and returned status %d.", status));

    return status;
}

STATUS ENGAPISystemSetMuteState(_in_ BOOLEAN is_mute, _in_ BOOLEAN reset)
{
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    IPCUtil_Message msg = {0};
    uint32_t msg_len    = 0u;
    STATUS status       = ERROR;

    EPGE_DBG((" ENGAPISystemSetMuteState "));

    msg_len += IPCUtil_SizeofUint8();
    msg_len += IPCUtil_SizeofUint8();

    IPCUtil_AllocateMessage(&msg, msg_len, IPCUtil_SizeofUint32());

    stat = IPCUtil_SerializeUint8(&msg, is_mute);
    stat |= IPCUtil_SerializeUint8(&msg, reset);

    *(msg.msg_id) = EPGE_RPC_FUNC_ID_SET_MUTE_STATE;

	if (stat == SERIALIZE_OK)
	    status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

    EPGE_DBG(("Called Client_SendMsg function and returned status %d.", status));
    IPCUtil_FreeMessage(&msg);
    return status;
}

STATUS ENGAPISystemCheckPassThroughAudioOnHDMI(_out_ BOOLEAN *is_pass_through_audio)
{
    IPCUtil_Message msg = {0};
    const uint8_t *args = NULL;
    uint32_t msg_out_len= 0u;
    uint32_t status     = ERROR;

    if (NULL != is_pass_through_audio)
    {
        msg_out_len += IPCUtil_SizeofUint32();

        EPGE_DBG((" ENGAPISystemCheckPassThroughAudioOnHDMI Size of msg : %d", msg_out_len));

        IPCUtil_AllocateMessage(&msg, 0, msg_out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_PASS_THROUGH_AUDIO_STATUS;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint8(args, (uint8_t *)is_pass_through_audio);
        }
        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG(("Called Client_SendMsg function and returned status %d.", status));
    return status;
}

STATUS ENGAPISystemGetMuteState(_out_ BOOLEAN *is_mute)
{
    IPCUtil_Message msg = {0};
    const uint8_t *args = NULL;
    uint32_t msg_out_len= IPCUtil_SizeofUint32();
    uint32_t status     = ERROR;

    if (NULL != is_mute)
    {
        msg_out_len += IPCUtil_SizeofUint8();

        EPGE_DBG((" ENGAPISystemGetMuteState Size of msg : %d", msg_out_len));

        IPCUtil_AllocateMessage(&msg, 0, msg_out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_MUTE_STATE;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint8(args, (uint8_t *)is_mute);
        }
        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG(("Called Client_SendMsg function and returned status %d.", status));
    return status;
}

STATUS ENGAPISystemSetInputVideoWindow(USHORT x, USHORT y, USHORT w, USHORT h )
{
    SYSTEM_STATUS stat   = SERIALIZE_FAILURE;
    IPCUtil_Message msg  = {0};
    uint32_t msg_len     = 0u;
    STATUS status        = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISystemSetInputVideoWindow"));

    msg_len += IPCUtil_SizeofUint16();
    msg_len += IPCUtil_SizeofUint16();
    msg_len += IPCUtil_SizeofUint16();
    msg_len += IPCUtil_SizeofUint16();

    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    stat = IPCUtil_SerializeUint16(&msg, x);
    stat |= IPCUtil_SerializeUint16(&msg, y);
    stat |= IPCUtil_SerializeUint16(&msg, w);
    stat |= IPCUtil_SerializeUint16(&msg, h);
    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_SET_INPUT_VIDEO_WINDOW;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        EPGE_DBG(("Called Client_SendMsg function and returned status %d.", status));
    }

    IPCUtil_FreeMessage(&msg);
    EPGE_EXIT_DBG(("ENGAPISystemSetInputVideoWindow"));
    return status;
}
STATUS ENGAPISystemSetOutputVideoWindow(USHORT x, USHORT y, USHORT w, USHORT h)
{
    SYSTEM_STATUS stat   = SERIALIZE_FAILURE;
    IPCUtil_Message msg  = {0};
    uint32_t msg_len     = 0u;
    STATUS status        = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISystemSetOutputVideoWindow"));

    msg_len += IPCUtil_SizeofUint16();
    msg_len += IPCUtil_SizeofUint16();
    msg_len += IPCUtil_SizeofUint16();
    msg_len += IPCUtil_SizeofUint16();

    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    stat = IPCUtil_SerializeUint16(&msg, x);
    stat |= IPCUtil_SerializeUint16(&msg, y);
    stat |= IPCUtil_SerializeUint16(&msg, w);
    stat |= IPCUtil_SerializeUint16(&msg, h);
    if (SERIALIZE_OK == stat)
    {
        *msg.msg_id = EPGE_RPC_FUNC_ID_SET_OUTPUT_VIDEO_WINDOW;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        EPGE_DBG(("Called Client_SendMsg function and returned status %d.", status));
    }
    f_outputVideoWindowArea.x = (SHORT)x;
    f_outputVideoWindowArea.y = (SHORT)y;
    f_outputVideoWindowArea.width= (USHORT)w;
    f_outputVideoWindowArea.height= (USHORT)h;

    IPCUtil_FreeMessage(&msg);
    EPGE_EXIT_DBG(("ENGAPISystemSetInputVideoWindow"));
    return status;
}
STATUS ENGAPISystemGetOutputVideoWindow(WindowArea *videoWindow)
{
    STATUS status = OK;
    EPGE_ENTRY_DBG(("ENGAPISystemGetOutputVideoWindow"));
    if(videoWindow)
        *videoWindow = f_outputVideoWindowArea;
    else
        status = ERROR;
    EPGE_DBG(("ENGAPISystemGetOutputVideoWindow():VideoWindowArea %d %d %d %d, status %d", f_outputVideoWindowArea.x,
                                                                                        f_outputVideoWindowArea.y,
                                                                                        f_outputVideoWindowArea.width,
                                                                                        f_outputVideoWindowArea.height,
                                                                                        status));
    EPGE_EXIT_DBG(("ENGAPISystemGetOutputVideoWindow"));
    return status;
}
STATUS ENGAPISystemEnableIOVideoWindows(BOOLEAN haveInputWindow,
                                        BOOLEAN haveOutputWindow)
{
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    IPCUtil_Message msg = {0};
    uint32_t msg_len    = 0u;
    STATUS status       = ERROR;

    EPGE_ENTRY_DBG((" ENGAPISystemEnableIOVideoWindows"));
    /* Update Input and Output Video window parameters with Core*/
    msg_len += sizeof(BOOLEAN);
    msg_len += sizeof(BOOLEAN);

    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    stat = IPCUtil_SerializeData(&msg, (uint8_t *)&haveInputWindow,
                                   sizeof(BOOLEAN));
    stat |= IPCUtil_SerializeData(&msg, (uint8_t *)&haveOutputWindow,
                                   sizeof(BOOLEAN));
    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_ENABLE_IO_VIDEO_WINDOWS;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        EPGE_DBG(("Called Client_SendMsg function and returned status %d.", status));
    }

    IPCUtil_FreeMessage(&msg);
    EPGE_EXIT_DBG(("ENGAPISystemEnableIOVideoWindows"));
    return status;
}

void ENGAPISystemGetIOVideoWindowsEnableStatus(BOOLEAN *input_window_enabled,
                                               BOOLEAN *output_window_enabled)
{
    const uint8_t *args  = NULL;
    IPCUtil_Message msg  = {0};
    uint32_t msg_out_len = 0;
    STATUS status        = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISystemGetIOVideoWindowsEnableStatus"));

    if ((NULL != input_window_enabled) && (NULL != output_window_enabled))
    {
        msg_out_len += sizeof(BOOLEAN);
        msg_out_len += sizeof(BOOLEAN);

        IPCUtil_AllocateMessage(&msg, 0, msg_out_len);

        *msg.msg_id = EPGE_RPC_FUNC_ID_GET_VIDEO_WINDOW_ENABLE_STATUS;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeSerializeData(args, (uint8_t *)input_window_enabled,
                                           sizeof(BOOLEAN));
            args = IPCUtil_DeSerializeData(args, (uint8_t *)output_window_enabled,
                                           sizeof(BOOLEAN));
        }
    }

    EPGE_EXIT_DBG(("ENGAPISystemGetIOVideoWindowsEnableStatus"));
    IPCUtil_FreeMessage(&msg);
}

STATUS ENGAPISystemEnableVideoPlane(BOOLEAN state)
{
    SYSTEM_STATUS stat   = SERIALIZE_FAILURE;
    IPCUtil_Message msg  = {0};
    uint32_t msg_out_len = 0;
    uint32_t msg_len     = 0u;
    STATUS status        = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISystemEnableVideoPlane"));

    msg_len += sizeof(BOOLEAN);

    IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

    stat = IPCUtil_SerializeData(&msg, (uint8_t *)&state, sizeof(BOOLEAN));
    if (SERIALIZE_OK == stat)
    {
    /* Update Video window enable status with Engine and Core*/
        *msg.msg_id = EPGE_RPC_FUNC_ID_ENABLE_VIDEO_PLANE;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        EPGE_DBG(("Called Client_SendMsg function and returned status %d.", status));
    }
    IPCUtil_FreeMessage(&msg);
    EPGE_EXIT_DBG(("ENGAPISystemEnableVideoPlane"));
    return status;
}

STATUS ENGAPISystemGetVideoPlaneEnableStatus(BOOLEAN * pvideo_plane_enabled)
{
    IPCUtil_Message msg  = {0};
    const uint8_t *args  = NULL;
    uint32_t msg_out_len = 0;
    STATUS status        = ERROR;
    EPGE_ENTRY_DBG(("ENGAPISystemGetVideoPlaneEnableStatus"));

    if (NULL != pvideo_plane_enabled)
    {
        msg_out_len += sizeof(BOOLEAN);

        IPCUtil_AllocateMessage(&msg, 0, msg_out_len);

        *msg.msg_id = EPGE_RPC_FUNC_ID_GET_ENABLE_VIDEO_PLANE_STATUS;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (status == OK)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeSerializeData(args, (uint8_t*)pvideo_plane_enabled, sizeof(BOOLEAN));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPISystemGetVideoPlaneEnableStatus: IPC SendSyncMse Failed status[%d]", status));
        }
        IPCUtil_FreeMessage(&msg);
    }

    EPGE_EXIT_DBG(("ENGAPISystemGetVideoPlaneEnableStatus"));
    return status;
}

STATUS ENGAPISystemGetProxyServerSetting(_out_ ENG_PROXY_SETTING *proxy_setting)
{
    IPCUtil_Message msg  = {0};
    const uint8_t *args  = NULL;
    uint32_t msg_out_len = 0;
    STATUS status        = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISystemGetProxyServerSetting"));

    if (NULL != proxy_setting)
    {
        msg_out_len += sizeof(ENG_PROXY_SETTING);

        IPCUtil_AllocateMessage(&msg, 0, msg_out_len);

        *msg.msg_id = EPGE_RPC_FUNC_ID_GET_PROXY_SERVER_SETTING;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (status == OK)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeSerializeData(args, (uint8_t*)proxy_setting,
                                           sizeof(ENG_PROXY_SETTING));
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_EXIT_DBG(("ENGAPISystemGetProxyServerSetting"));
    return status;
}

STATUS ENGAPISYSTEMSetTransientDisplayFormat (_in_ UBYTE display_mode)
{
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    IPCUtil_Message msg = {0};
    uint32_t msg_len    = 0u;
    STATUS status       = ERROR;

    EPGE_DBG((" ENGAPISYSTEMSetTransientDisplayFormat "));

    msg_len += IPCUtil_SizeofUint8();

    IPCUtil_AllocateMessage(&msg, msg_len, IPCUtil_SizeofUint32());

    stat = IPCUtil_SerializeUint8(&msg, display_mode);

    *(msg.msg_id) = EPGE_RPC_FUNC_ID_SET_TRANSIENT_DISPLAY_FORMAT;

	if (stat == SERIALIZE_OK)
    	status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

    EPGE_DBG(("Called Client_SendMsg function and returned status %d.", status));
    IPCUtil_FreeMessage(&msg);
    return status;
}


STATUS ENGAPISYSTEMGetTransientDisplayFormat (_out_ UBYTE *pdisplay_mode)
{
    IPCUtil_Message msg  = {0};
    const uint8_t *args  = NULL;
    uint32_t msg_out_len = 0;
    STATUS status        = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISYSTEMGetTransientDisplayFormat"));

    if (NULL != pdisplay_mode)
    {
        msg_out_len += IPCUtil_SizeofUint8();

        IPCUtil_AllocateMessage(&msg, 0, msg_out_len);

        *msg.msg_id = EPGE_RPC_FUNC_ID_GET_TRANSIENT_DISPLAY_FORMAT;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (status == OK)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint8(args, (uint8_t*)pdisplay_mode);
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPISYSTEMGetTransientDisplayFormat: IPC SendSyncMse Failed status[%d]", status));
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_EXIT_DBG(("ENGAPISYSTEMGetTransientDisplayFormat"));
    return status;
}


USHORT ENGAPIClientGetDefaultTuningDataListSize(USHORT tag)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;

    USHORT inLen   = 0;
    USHORT outSize = 0;
    EPGE_DBG(("ENGAPIClientGetDefaultTuningDataListSize"));

    inLen += IPCUtil_SizeofUint16();
    IPCUtil_AllocateMessage(&msg, inLen, 0);
    *(msg.msg_id) = EPGE_RPC_FUNC_ID_CLIENT_GET_DEFAULTTUNINGDATALISTSIZE;

    /*Serialize tag*/
    stat = IPCUtil_SerializeUint16(&msg, tag);

	if (stat == SERIALIZE_OK)
	    outSize = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
	IPCUtil_FreeMessage(&msg);
	EPGE_DBG(("ENGAPIClientGetDefaultTuningDataListSize Exit, outSize=%u", outSize));

    /* this method will return the actual size instead of status */
    return outSize;
}

STATUS ENGAPIClientGetDefaultTuningData(_in_ USHORT entry_point_index, _out_ DELIVERY_DESC *delivery_desc)
{
    uint32_t status     = ERROR;
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    IPCUtil_Message msg = {0};
    const uint8_t *args = NULL;
    uint32_t inLen    = 0u;
    uint32_t outLen    = 0u;

    EPGE_DBG(("ENGAPIClientGetDefaultTuningData, enter"));
    if (NULL != delivery_desc)
    {
        inLen += IPCUtil_SizeofUint16();
        outLen += sizeof(DELIVERY_DESC);

        IPCUtil_AllocateMessage(&msg, inLen, outLen);
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_CLIENT_GET_DEFAULTTUNINGDATALISTSIZE;


        stat = IPCUtil_SerializeUint16(&msg, entry_point_index);
		if (stat == SERIALIZE_OK)
	        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeSerializeData(args,(uint8_t *)delivery_desc, sizeof(DELIVERY_DESC));

        }

		IPCUtil_FreeMessage(&msg);
    }

    return status;
}

void ENGAPISystemGetSubtitleDisplayState(BOOLEAN* state)
{
    const uint8_t *args  = NULL;
    IPCUtil_Message msg  = {0};
    uint32_t msg_out_len = 0;
    STATUS status        = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISystemGetSubtitleDisplayState"));

    if (NULL != state)
    {
        msg_out_len += sizeof(BOOLEAN);

        IPCUtil_AllocateMessage(&msg, 0, msg_out_len);

        *msg.msg_id = EPGE_RPC_FUNC_ID_GET_SUBTITLE_DISPLAY_STATE;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeSerializeData(args, (uint8_t *)state,
                                           sizeof(BOOLEAN));
        }
    }

    EPGE_EXIT_DBG(("ENGAPISystemGetSubtitleDisplayState"));
    IPCUtil_FreeMessage(&msg);
}

/*
 * This API is tested only for ENABLE_INTERACTIVE_APPS_SUBTITLES.
 */
STATUS ENGAPISystemSetCoreConfigParam(_in_ CORE_CONFIG_PARAM param, _in_ TAG config_data)
{
    SYSTEM_STATUS stat   = SERIALIZE_FAILURE;
    IPCUtil_Message msg  = {0};
    uint32_t msg_len     = 0;
    uint32_t status      = ERROR;

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUintptr_t();

    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    stat = IPCUtil_SerializeUint32(&msg, param);
    stat |=  IPCUtil_SerializeUintptr_t(&msg, (uintptr_t)config_data);

    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_SET_CORE_CONFIG;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }

    EPGE_DBG((" ENGAPISystemSetCoreConfigParam:status[%#X]",status));

    IPCUtil_FreeMessage(&msg);
    return status;
}

void ENGAPISystemRegisterStandbyHandler(_in_ STATUS (*handler)(UBYTE stand_by_mode))
{
    EPGE_DBG(("ENGAPISystemRegisterStandbyHandler"));

    APPLISTENER_RegisterCallback(EPGE_EVENT_ID_SYSTEM_STANDBY_MODE, handler);

    EPGE_DBG(("ENGAPISystemRegisterStandbyHandler Exit"));
}

void SYSTEMCLIENT_StandByModeHandlerStub(void *payload, void *clbk_fp)
{
    const uint8_t *arg = payload;
    UBYTE mode;

    arg = IPCUtil_DeserializeUint8(arg, &mode);

    ((StandByStatusCalbk)clbk_fp)(mode);
}

STATUS ENGAPISystemGetVideoDecoderConfig(_out_ VIDEO_CONFIG *video_config)
{
    uint32_t status     = ERROR;
    IPCUtil_Message msg = {0};
    const uint8_t *args = NULL;
    uint32_t inLen    = 0u;
    uint32_t outLen    = 0u;

    EPGE_DBG(("ENGAPISystemGetVideoDecoderConfig, enter"));
    if (NULL != video_config)
    {
        outLen += sizeof(VIDEO_CONFIG);

        IPCUtil_AllocateMessage(&msg, inLen, outLen);
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_SYSTEM_GET_VIDEO_DECODER_CONFIG;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeSerializeData(args, (uint8_t *)video_config, sizeof(VIDEO_CONFIG));
        }
        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG((" ENGAPISystemGetVideoDecoderConfig:status[%#X]",status));

    return status;
}

 /* Get connectivity state from NWM
   * Note: Application needs to use this funciton only initial bootup.*/
STATUS ENGAPISystemGetConnectivityState(int *connectivity_state)
{
    uint32_t status         = ERROR;
    uint32_t msg_out_len    = 0u;
    IPCUtil_Message msg     = {0};
    const uint8_t *args     = 0;

    EPGE_DBG((" ENGAPISystemGetConnectivityState START"));

    if (NULL != connectivity_state)
    {
        msg_out_len += IPCUtil_SizeofUint32();
        msg_out_len += IPCUtil_SizeofUint32();

        IPCUtil_AllocateMessage(&msg, 0, msg_out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_NWM_CONNECTION_STATE;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint32(args, connectivity_state);
            EPGE_DBG(("ENGAPISystemGetConnectivityState:[%d]", *connectivity_state));
        }

        IPCUtil_FreeMessage(&msg);
    }
    EPGE_DBG((" ENGAPISystemGetConnectivityState END"));
    return status;
}

STATUS ENGAPISystemGetMgwClientState(UBYTE *mgw_client_state)
{
    STATUS status           = ERROR;
    uint32_t msg_out_len    = 0u;
    IPCUtil_Message msg     = {0};
    const uint8_t *args     = 0;

    if (NULL != mgw_client_state)
    {
        msg_out_len += IPCUtil_SizeofUint8();

        IPCUtil_AllocateMessage(&msg, 0, msg_out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_MGW_CLIENT_STATE;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint8(args, (uint8_t *)mgw_client_state);
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG((" ENGAPISystemGetMgwClientState : mgw_client_state %d", *mgw_client_state));
    return status;

}

STATUS ENGAPISystemCloseAllMediaDevice()
{
    IPCUtil_Message msg = {0};
    STATUS status = ERROR;

    EPGE_DBG((" ENGAPISystemCloseAllMediaDevice - Client START"));

    IPCUtil_AllocateMessage(&msg, 0, IPCUtil_SizeofUint32());

    *(msg.msg_id) = EPGE_RPC_FUNC_ID_CLOSE_MEDIA_DEVICE;

    status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

    IPCUtil_FreeMessage(&msg);

    EPGE_DBG(("ENGAPISystemCloseAllMediaDevice Client END ", status));
    return status;
}


/*
* Description : Set the required STB system mode as external app to the System mode library.
* Prerequisites : The API library has been initialized.
* Parameters : None
*
* Return :      0 to indicate success, or -1 to indicate an error with errno
*               set to one of the following error conditions:

*               ENOMEM - Insufficient memory to complete the operation.
*
* Note: if the same systemMode is called again, with current code, we are sending it to helpers.
*
*/
STATUS ENGAPISystemSwitchXSystemModeExternal(void)
{
    IPCUtil_Message msg = {0};
    STATUS status = ERROR;

    EPGE_DBG((" ENGAPISystemSwitchXSystemModeExternal - Client START"));

    IPCUtil_AllocateMessage(&msg, 0, IPCUtil_SizeofUint32());

    *(msg.msg_id) = EPGE_RPC_FUNC_ID_SWITCH_XSYSTEM_HELPER_MODE_EXTERNAL;

    status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

    IPCUtil_FreeMessage(&msg);

    EPGE_DBG(("ENGAPISystemSwitchXSystemModeExternal status: %d  Client END ", status));

    return status;
}

/*
* Description : Set the required STB system mode to IUX App to the System mode library.
* Prerequisites : The API library has been initialized.
* Parameters : None
*
* Return :      0 to indicate success, or -1 to indicate an error with errno
*               set to one of the following error conditions:

*               ENOMEM - Insufficient memory to complete the operation.
*
* Note: if the same systemMode is called again, with current code, we are sending it to helpers.
*
*/
STATUS ENGAPISystemSwitchXSystemModeApp(void)
{
    IPCUtil_Message msg = {0};
    STATUS status = ERROR;

    EPGE_DBG((" ENGAPISystemSwitchXSystemModeExternal - Client START"));

    IPCUtil_AllocateMessage(&msg, 0, IPCUtil_SizeofUint32());

    *(msg.msg_id) = EPGE_RPC_FUNC_ID_SWITCH_XSYSTEM_HELPER_MODE_APP;

    status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

    IPCUtil_FreeMessage(&msg);

    EPGE_DBG(("ENGAPISystemSwitchXSystemModeExternal status:%d Client END ", status));

    return status;
}


STATUS ENGAPISystemOpenAllMediaDevice()
{
    IPCUtil_Message msg = {0};
    STATUS status = ERROR;

    EPGE_DBG((" ENGAPISystemOpenAllMediaDevice Client START"));

    IPCUtil_AllocateMessage(&msg, 0, IPCUtil_SizeofUint32());

    *(msg.msg_id) = EPGE_RPC_FUNC_ID_OPEN_MEDIA_DEVICE;

    status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

    IPCUtil_FreeMessage(&msg);

    EPGE_DBG(("ENGAPISystemOpenAllMediaDevice Client END"));
    return status;
}

STATUS ENGAPISystemStartMonitoringSE()
{
    IPCUtil_Message msg = {0};
    STATUS status = ERROR;

    EPGE_DBG((" ENGAPISystemStartMonitoringSE Client START"));

    IPCUtil_AllocateMessage(&msg, 0, IPCUtil_SizeofUint32());

    *(msg.msg_id) = EPGE_RPC_FUNC_ID_REGISTER_SE;

    status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

    IPCUtil_FreeMessage(&msg);

    EPGE_DBG(("ENGAPISystemStartMonitoringSE Client END"));
    return status;
}

STATUS ENGAPISystemRegisterApplicationActiveStatus(_in_ BOOLEAN app_status)
{
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    IPCUtil_Message msg = {0};
    uint32_t msg_len    = 0u;
    STATUS status       = ERROR;

    EPGE_DBG((" ENGAPISystemRegisterApplicationActiveStatus Client START"));

    msg_len += IPCUtil_SizeofUint8();

    IPCUtil_AllocateMessage(&msg, msg_len, IPCUtil_SizeofUint32());

    stat = IPCUtil_SerializeUint8(&msg, app_status);

    *(msg.msg_id) = EPGE_RPC_FUNC_ID_REGISTER_APP_ACTIVE_STATUS;

    if (stat == SERIALIZE_OK)
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

    IPCUtil_FreeMessage(&msg);

    EPGE_DBG(("ENGAPISystemRegisterApplicationActiveStatus Client END stat[0x%X] status[0x%X] app_status[%d]", stat, status, app_status));
    return status;
}

STATUS ENGAPISystemEnableGFXClients(_in_ BOOLEAN enable)
{
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    IPCUtil_Message msg = {0};
    uint32_t msg_len    = 0u;
    STATUS status       = ERROR;

    EPGE_DBG((" ENGAPISystemEnableGFXClients Client START"));

    msg_len += IPCUtil_SizeofUint8();

    IPCUtil_AllocateMessage(&msg, msg_len, IPCUtil_SizeofUint32());

    stat = IPCUtil_SerializeUint8(&msg, enable);

    *(msg.msg_id) = EPGE_RPC_FUNC_ID_ENABLE_GFX_CLIENTS;

    if (stat == SERIALIZE_OK)
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

    IPCUtil_FreeMessage(&msg);

    EPGE_DBG(("ENGAPISystemEnableGFXClients Client END stat[0x%X] status[0x%X] enable[%d]", stat, status, enable));
    return status;
}

STATUS ENGAPISystemUIStart(void)
{
    IPCUtil_Message msg = {0};
    STATUS status = ERROR;

    EPGE_DBG(("ENGAPISystemUIStart Client START"));
    IPCUtil_AllocateMessage(&msg, 0, IPCUtil_SizeofUint32());
    *(msg.msg_id) = EPGE_RPC_FUNC_ID_SYSTEMUI_START;
    status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    IPCUtil_FreeMessage(&msg);

    EPGE_DBG(("ENGAPISystemUIStart Client END"));
    return status;
}

STATUS ENGAPISystemUIStop(void)
{
    IPCUtil_Message msg = {0};
    STATUS status = ERROR;

    EPGE_DBG(("ENGAPISystemUIStop Client START"));
    IPCUtil_AllocateMessage(&msg, 0, IPCUtil_SizeofUint32());
    *(msg.msg_id) = EPGE_RPC_FUNC_ID_SYSTEMUI_STOP;
    status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    IPCUtil_FreeMessage(&msg);

    EPGE_DBG(("ENGAPISystemUIStop Client END"));
    return status;
}

STATUS ENGAPISystemUISetVisible(BOOLEAN visibility)
{
    IPCUtil_Message msg = {0};
    STATUS status       = ERROR;

    EPGE_DBG(("ENGAPISystemSetVisiblilityOfSystemUI Client START"));
    IPCUtil_AllocateMessage(&msg, IPCUtil_SizeofUint8(), IPCUtil_SizeofUint32());
    if (SERIALIZE_OK == IPCUtil_SerializeUint8(&msg, visibility))
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_SYSTEMUI_SET_VISIBILITY;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }
    IPCUtil_FreeMessage(&msg);

    EPGE_DBG(("ENGAPISystemUISetVisible Client END status[0x%X] visibility[%d]", status, visibility));
    return status;
}


BOOLEAN ENGAPISystemIsTimeValid(void)
{
    IPCUtil_Message msg = {0};
    const uint8_t *args = NULL;
    uint32_t msg_out_len= IPCUtil_SizeofUint32();
    uint32_t status     = ERROR;
    BOOLEAN is_valid = FALSE;

    msg_out_len += IPCUtil_SizeofUint8();

    EPGE_DBG(("ENGAPISystemIsTimeValid Size of msg : %d", msg_out_len));

    IPCUtil_AllocateMessage(&msg, 0, msg_out_len);

    *(msg.msg_id) = EPGE_RPC_FUNC_ID_IS_TIME_VALID;

    status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

    if (OK == status)
    {
        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeserializeUint8(args, (uint8_t *)&is_valid);
    }
    IPCUtil_FreeMessage(&msg);

    EPGE_DBG(("ENGAPISystemIsTimeValid: status[%d] is_valid[%d]", status, is_valid));
    return is_valid;
}

STATUS ENGAPISystemSetAppExclusiveArea(_in_ OSD_WINDOW *exclusive_area)
{
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    IPCUtil_Message msg = {0};
    uint32_t msg_len    = 0u;
    STATUS status       = ERROR;

    EPGE_DBG((" ENGAPISystemSetAppExclusiveArea "));

    if(exclusive_area != NULL)
    {
        msg_len += sizeof(OSD_WINDOW);

        if (MEMMAN_API_STATUS_OK == IPCUtil_AllocateMessage(&msg, msg_len, IPCUtil_SizeofUint32() ) )
        {
            stat = IPCUtil_SerializeData(&msg,(uint8_t *)exclusive_area, sizeof(OSD_WINDOW));

            if (stat == SERIALIZE_OK)
            {
                *(msg.msg_id) = EPGE_RPC_FUNC_ID_SET_APP_EXCLUSIVE_AREA;
                status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
            }

            EPGE_DBG(("Called Client_SendMsg function and returned status %d.", status));

            IPCUtil_FreeMessage(&msg);
        }
    }

    EPGE_DBG(("ENGAPISystemSetAppExclusiveArea: status[%d]", status));

    return status;
}

STATUS ENGAPISystemRegisterBatteryStatus(_in_ BOOLEAN battery_status)
{
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    IPCUtil_Message msg = {0};
    uint32_t msg_len    = 0u;
    STATUS status       = ERROR;

    EPGE_DBG(("ENGAPISystemRegisterBatteryStatus Client START"));

    msg_len += IPCUtil_SizeofUint8();

    IPCUtil_AllocateMessage(&msg, msg_len, IPCUtil_SizeofUint32());

    stat = IPCUtil_SerializeUint8(&msg, battery_status);

    *(msg.msg_id) = EPGE_RPC_FUNC_ID_REGISTER_BATTERY_STATUS;

    if (stat == SERIALIZE_OK)
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

    IPCUtil_FreeMessage(&msg);

    EPGE_DBG(("ENGAPISystemRegisterBatteryStatus Client END stat[0x%X] status[0x%X] "
            "battery_status[%d]", stat, status, battery_status));
    return status;
}

STATUS ENGAPISystemUIAnimCreate(void)
{
    IPCUtil_Message msg = {0};
    STATUS status = ERROR;

    EPGE_DBG(("ENGAPISystemUIAnimCreate Client START"));
    IPCUtil_AllocateMessage(&msg, 0, IPCUtil_SizeofUint32());
    *(msg.msg_id) = EPGE_RPC_FUNC_ID_SYSTEMUI_ANIM_CREATE;
    status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    IPCUtil_FreeMessage(&msg);

    EPGE_DBG(("ENGAPISystemUIAnimCreate Client END"));
    return status;
}

STATUS ENGAPISystemUIAnimDestroy(void)
{
    IPCUtil_Message msg = {0};
    STATUS status = ERROR;

    EPGE_DBG(("ENGAPISystemUIAnimDestroy Client START"));
    IPCUtil_AllocateMessage(&msg, 0, IPCUtil_SizeofUint32());
    *(msg.msg_id) = EPGE_RPC_FUNC_ID_SYSTEMUI_ANIM_DESTROY;
    status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    IPCUtil_FreeMessage(&msg);

    EPGE_DBG(("ENGAPISystemUIAnimDestroy Client END"));
    return status;
}

STATUS ENGAPISystemUIAnimSetVisible(BOOLEAN visibility)
{
    IPCUtil_Message msg = {0};
    STATUS status       = ERROR;

    EPGE_DBG(("ENGAPISystemUIAnimSetVisible Client START"));
    IPCUtil_AllocateMessage(&msg, IPCUtil_SizeofUint8(), IPCUtil_SizeofUint32());
    if (SERIALIZE_OK == IPCUtil_SerializeUint8(&msg, visibility))
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_SYSTEMUI_ANIM_SET_VISIBILITY;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }
    IPCUtil_FreeMessage(&msg);

    EPGE_DBG(("ENGAPISystemUIAnimSetVisible Client END status[0x%X] visibility[%d]", status, visibility));
    return status;
}

STATUS ENGAPISystemRegisterVwsEventStatus(_in_ BOOLEAN vws_event_status)
{
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    IPCUtil_Message msg = {0};
    uint32_t msg_len    = 0u;
    STATUS status       = ERROR;

    EPGE_DBG(("ENGAPISystemRegisterVwsEventStatus Client START"));

    msg_len += IPCUtil_SizeofUint8();

    IPCUtil_AllocateMessage(&msg, msg_len, IPCUtil_SizeofUint32());

    stat = IPCUtil_SerializeUint8(&msg, vws_event_status);

    *(msg.msg_id) = EPGE_RPC_FUNC_ID_REGISTER_VWS_EVENT_STATUS;

    if (stat == SERIALIZE_OK)
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

    IPCUtil_FreeMessage(&msg);

    EPGE_DBG(("ENGAPISystemRegisterVwsEventStatus Client END stat[0x%X] status[0x%X] "
            "vws_event_status[%d]", stat, status, vws_event_status));
    return status;
}

STATUS ENGAPISystemSetSTBHouseholdId(const char* household_id)
{
    uint32_t    status       = ERROR;
    IPCUtil_Message msg      = {0};
    uint32_t    out_len      = 0u;
    uint32_t    event_length = 0u;
    SYSTEM_STATUS   stat     = SERIALIZE_FAILURE;

    if (household_id != NULL)
    {
        event_length = strnlen_s(household_id, ENG_HOUSEHOLD_ID_MAXSIZE);

        IPCUtil_AllocateMessage(&msg, (event_length+1), out_len);
        stat = IPCUtil_SerializeString(&msg, household_id);
        if(SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_SEND_STB_HOUSEHOLD_ID;
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
            if (OK != status)
            {
                EPGE_DBG(("ENGAPISystemSetSTBHouseholdId: APPENGRPCCLIENT_SendMsgToServer: status[%d]", status));
            }
        }
        else
        {
            EPGE_DBG(("ENGAPISystemSetSTBHouseholdId:SERIALIZE_Failed value[%d]", stat));
        }
        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG(("ENGAPIPREINTOTTAPPSendApplaunchFailureEvent: status[%d]", status));
    return status;


}

STATUS ENGAPISystemGetCommercialIconInfo(SYSTEM_COMMERCIAL_ICON_INFO *commercial_icon_info)
{
    IPCUtil_Message msg  = {0};
    const uint8_t *args  = NULL;
    uint32_t msg_out_len = 0;
    STATUS status        = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISystemGetCommercialIconInfo"));

    if (NULL != commercial_icon_info)
    {
        msg_out_len += sizeof(SYSTEM_COMMERCIAL_ICON_INFO);

        IPCUtil_AllocateMessage(&msg, 0, msg_out_len);

        *msg.msg_id = EPGE_RPC_FUNC_ID_GET_COMMERICAL_ICON_INFO;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (status == OK)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeSerializeData(args, (uint8_t*)commercial_icon_info,
                                           sizeof(SYSTEM_COMMERCIAL_ICON_INFO));
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_EXIT_DBG(("ENGAPISystemGetCommercialIconInfo"));
    return status;
}

