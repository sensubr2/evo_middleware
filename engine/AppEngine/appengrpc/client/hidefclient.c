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
*  Project Name        :  SARFT Engine                                        *
*  Task/Module Name    :  Hidef setting
*  File Name           :
*  Author              :  Vamsi Korada
*  Originated          :                                                      *
*                                                                             *
*  Description         :
*                      :                                                      *
*                                                                             *
*******************************************************************************/

#include "type.h"
#ifdef FEATURE_HDSUPPORT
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
#include "apihdtv.h"
#include "apinvram.h"
#include "apievent.h"
#include "apiipc.h"
#include "apiofs.h"
#include "api_ffs.h"

#include "appbase.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "hidef.h"

#include "appengrpc.h"
#include "appengrpcclient.h"
#include "applistener.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DGE(params)
    #define EPGE_ERROR_DBG(params)
#else
    #define EPGE_DGE(params)
    #define EPGE_ERROR_DBG(params)
#endif

STATUS ENGAPIHIDEFGetHDPortList(_out_ USHORT *port_list)
{
    IPCUtil_Message msg = {0};
    uint32_t msg_out_len= 0;
    const uint8_t *args = NULL;
    uint32_t status     = ERROR;

    EPGE_DGE((" ENGAPIHIDEFGetHDPortList "));

    if (port_list != NULL)
    {
        msg_out_len += sizeof(USHORT);
        IPCUtil_AllocateMessage(&msg, 0, msg_out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_PORT_LIST;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint16(args, port_list);
        }
        IPCUtil_FreeMessage(&msg);
    }
    EPGE_DGE(("Called Client_SendMsg function and returned status %d\n", status));
    return status;
}

STATUS ENGAPIHIDEFSetEnable(_in_ UBYTE port, _in_ BOOLEAN enable)
{
	SYSTEM_STATUS stat	= SERIALIZE_FAILURE;
	IPCUtil_Message msg = {0};
	uint32_t msg_len	= 0u;
	STATUS status		= ERROR;
	
	EPGE_DGE((" ENGAPIHIDEFSetEnable "));
	
	msg_len += IPCUtil_SizeofUint8();
	msg_len += IPCUtil_SizeofUint8();
	IPCUtil_AllocateMessage(&msg, msg_len, 0);
	
	stat = IPCUtil_SerializeUint8(&msg, port);
	stat |= IPCUtil_SerializeUint8(&msg, enable);
	
	*(msg.msg_id) = EPGE_RPC_FUNC_ID_SET_PORT_STATE;

	if (stat == SERIALIZE_OK)
		status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
	

	EPGE_DGE(("Called Client_SendMsg function and returned status %d.\n", status));
	IPCUtil_FreeMessage(&msg);
	return status;
}


STATUS ENGAPIHIDEFGetSupportedResolution(_in_ UBYTE port, _out_ VIDEO_MODE_EXT *video_mode_ext)
{
    SYSTEM_STATUS   status      = SERIALIZE_FAILURE;
    uint32_t        api_status  = ERROR;
    uint32_t        msg_in_len  = 0u;
    uint32_t        msg_out_len = 0u;
    IPCUtil_Message msg         = {0};
    const uint8_t   *args       = NULL;
    uint8_t         video_index = 0;

    EPGE_DGE((" ENGAPIHIDEFGetSupportedResolution : -START "));

    if (NULL !=  video_mode_ext)
    {
        msg_in_len += IPCUtil_SizeofUint8();
        msg_out_len += IPCUtil_SizeofUint32();
        msg_out_len += (MAX_DISPLAY_RESOLUTIONS * sizeof(VIDEO_MODE_EXT));

        IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);
        status = IPCUtil_SerializeUint8(&msg, port);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_SUPPORTED_RESOLUTION;

  		if (status == SERIALIZE_OK)
			api_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == api_status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            for (video_index = 0; video_index < MAX_DISPLAY_RESOLUTIONS; video_index++)
            {
                args = IPCUtil_DeserializeInt32(args, (int32_t *)&(video_mode_ext + video_index)->video_mode.resolution);
                args = IPCUtil_DeserializeInt32(args, (int32_t *)&(video_mode_ext + video_index)->video_mode.refresh_rate);
                args = IPCUtil_DeserializeInt32(args, (int32_t *)&(video_mode_ext + video_index)->optimal_mode);
                EPGE_DGE((" ENGAPIHIDEFGetSupportedResolution : video_index[%d] OPTIMAL_MODE[%d] RESOLUTION[%d] REFRESH_RATE [%d]",
                                video_index,
                                (video_mode_ext + video_index)->optimal_mode,
                                (video_mode_ext + video_index)->video_mode.resolution,
                                (video_mode_ext + video_index)->video_mode.refresh_rate));
            }
        }

        IPCUtil_FreeMessage(&msg);
    }
    EPGE_DGE((" ENGAPIHIDEFGetSupportedResolution : -- END "));
    return api_status;
}

STATUS ENGAPIHIDEFSetActiveResolution(_in_ UBYTE port, _in_ VIDEO_MODE *video_mode)
{
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    uint32_t msg_in_len     = 0u;
    IPCUtil_Message msg     = {0};
    STATUS api_status       = ERROR;

    EPGE_DGE((" ENGAPIHIDEFSetActiveResolution : -START "));
    if (NULL != video_mode)
    {
        msg_in_len += IPCUtil_SizeofUint8();
        msg_in_len += sizeof(VIDEO_MODE);

        IPCUtil_AllocateMessage(&msg, msg_in_len, IPCUtil_SizeofUint32());

        status = IPCUtil_SerializeUint8(&msg, port);
        status |= IPCUtil_SerializeInt32(&msg, video_mode->resolution);
        status |= IPCUtil_SerializeInt32(&msg, video_mode->refresh_rate);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_SET_ACTIVE_RESOLUTION;

  		if (status == SERIALIZE_OK)
	        api_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DGE((" ENGAPIHIDEFSetActiveResolution : -END	"));
    return api_status;
}

STATUS ENGAPIHIDEFGetActiveResolution(_in_ UBYTE port, _out_ VIDEO_MODE *video_mode)
{
    IPCUtil_Message msg     = {0};
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    uint32_t msg_in_len     = 0u;
    uint32_t msg_out_len    = IPCUtil_SizeofUint32();
    const uint8_t *args     = NULL;
    uint32_t api_status     = ERROR;

    EPGE_DGE((" ENGAPIHIDEFGetActiveResolution : START  "));
    if (NULL != video_mode)
    {
        msg_in_len += IPCUtil_SizeofUint8();
        msg_out_len += sizeof(VIDEO_MODE);

        IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);

        status = IPCUtil_SerializeUint8(&msg, port);

        *msg.msg_id = EPGE_RPC_FUNC_ID_GET_ACTIVE_SUPPORTED_RESOLUTION;

  		if (status == SERIALIZE_OK)
        	api_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == api_status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint32(args, &video_mode->resolution);
            args = IPCUtil_DeserializeUint32(args, &video_mode->refresh_rate);
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DGE((" ENGAPIHIDEFGetActiveResolution : -END	 "));
    return api_status;
}

STATUS ENGAPIHIDEFGetPortStatus(_in_ UBYTE active_port, _out_ BOOLEAN *enable)
{
    IPCUtil_Message msg     = {0};
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    uint32_t msg_in_len     = 0u;
    uint32_t msg_out_len    = 0;
    const uint8_t *args     = NULL;
    uint32_t api_status     = ERROR;

    EPGE_DGE((" ENGAPIHIDEFGetPortStatus : -START  "));
    if (NULL != enable)
    {
        msg_in_len += IPCUtil_SizeofUint8();
        msg_out_len += sizeof(BOOLEAN);

        IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);

        status = IPCUtil_SerializeUint8(&msg, active_port);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_PORT_STATUS;

  		if (status == SERIALIZE_OK)
        	api_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == api_status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint8(args, (uint8_t *)enable);
            EPGE_DGE((" ENGAPIHIDEFGetPortStatus return with port enable state = %d", *enable));
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DGE((" ENGAPIHIDEFGetPortStatus : -END	"));
    return api_status;
}

STATUS ENGAPIHIDEFGetNumAVPortVideoModes(_in_ UBYTE jPort , _out_ USHORT *size)
{
    IPCUtil_Message msg     = {0};
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    uint32_t msg_out_len    = 0;
    const uint8_t *args     = NULL;
    uint32_t api_status     = ERROR;

    EPGE_DGE((" ENGAPIHIDEFGetNumAVPortVideoModes : -START  "));

    if (NULL != size)
    {
        msg_out_len += sizeof(USHORT);
        IPCUtil_AllocateMessage(&msg, IPCUtil_SizeofUint8(), msg_out_len);
        status = IPCUtil_SerializeUint8(&msg, jPort);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_NUM_AV_PORT_VIDEO_MODES;

  		if (status == SERIALIZE_OK)
        	api_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == api_status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint16(args, size);
            EPGE_DGE((" ENGAPIHIDEFGetNumAVPortVideoModes return with size = %d", *size));
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DGE((" ENGAPIHIDEFGetNumAVPortVideoModes : -END	"));
    return api_status;
}

STATUS 	ENGAPIHIDEFGetAVPortEDID (_in_ AV_OUTPUT_PORT port, _out_ UBYTE *edid_buffer, _in_out_ USHORT *pBuffer_len)
{
    IPCUtil_Message msg  = {0};
    STATUS status        = ERROR;
    SYSTEM_STATUS stat   = SERIALIZE_FAILURE;
    UBYTE*              shm_data = NULL;
    UBYTE shm_key [APPENGRPC_SHARED_MEM_KEY_SIZE] = {0};
    ULONG unique_key = 0;
    uint32_t out_msg    = 0;
    uint32_t in_msg     = 0;
    const uint8_t *args = NULL;

    EPGE_DGE(("ENGAPIHIDEFGetAVPortEDID START"));

    if (NULL != edid_buffer && pBuffer_len != NULL)
    {
        /* Allocate shared memory for RPC server to copy EDID */
        APPENGRPC_GetUniqueSharedMemoryKey(&unique_key);
        APPENGRPC_SHARED_MEM_KEY_CREATE(shm_key, EPGE_RPC_FUNC_ID_GET_EDID, (unsigned int)unique_key);
        shm_data = (UBYTE*)APPENGRPC_AllocSharedMemory(shm_key, (ULONG)(*pBuffer_len));
        if (shm_data != NULL)
        {
            in_msg = sizeof(AV_OUTPUT_PORT); /* port */
            in_msg += sizeof(ULONG);         /* shm_key */
            in_msg += sizeof(USHORT);        /* maximum buffer_len in shared memory */

            out_msg = sizeof(USHORT);        /* buffer len copied in shared memory */
            IPCUtil_AllocateMessage(&msg, in_msg, out_msg);

            stat = IPCUtil_SerializeData(&msg, (uint8_t *)&port, sizeof(AV_OUTPUT_PORT));
            stat = IPCUtil_SerializeData(&msg, (uint8_t *)&unique_key, sizeof(ULONG));
            stat = IPCUtil_SerializeData(&msg, (uint8_t *)pBuffer_len, sizeof(USHORT));

            if (stat == SERIALIZE_OK)
            {
                *msg.msg_id = EPGE_RPC_FUNC_ID_GET_EDID;

                status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

                if (OK == status)
                {
                    args = IPCUtil_GetOutBuffer(&msg);
                    args = IPCUtil_DeserializeUint16(args, pBuffer_len);
                    memcpy((uint8_t *)edid_buffer, (uint8_t *)shm_data, *pBuffer_len);
                }
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIHIDEFGetAVPortEDID . IPCUtil_SerializeData() failed with stat= %d", stat));
            }
            IPCUtil_FreeMessage(&msg);
            APPENGRPC_FreeSharedMemory(shm_key);
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIHIDEFGetAVPortEDID: Shared Memory Allocation Failed. size [%lu]", sizeof(DIAGNOSTICS_CA)));
        }
    }

    EPGE_DGE((" ENGAPIHIDEFGetAVPortEDID END"));
    return status;
}

#endif /* FEATURE_HDSUPPORT */

