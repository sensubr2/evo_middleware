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
*  Project Name        :  SARFT Engine                                         *
*  Task/Module Name    :  Hidef setting Module                 				  *
*  File Name           :  hidefstub.c
*  Author              :  Vamsi Korada									      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  										              *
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
#include "apihdtv.h"
#include "apinvram.h"
#include "apievent.h"
#include "apiipc.h"
#include "apiofs.h"
#include "api_ffs.h"

/* AppEngine Specefic */
#include "appbase.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "hidef.h"

#include "appengrpc.h"
#include "appengrpcserver.h"
#include "hidefserver.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DGE(params)
    #define EPGE_DGE(params)
#else
    #define EPGE_DGE(params)
    #define EPGE_DGE(params)
#endif

SYSTEM_STATUS ENGAPIHIDEFGetHDPortList_Stub(uint32_t msg_id,
                                                     uint8_t *pl,
                                                     uint32_t pl_sz,
                                                     IPCUtil_Message *msg)
{
    SYSTEM_STATUS status    = SERIALIZE_OK;
#ifdef FEATURE_HDSUPPORT
	uint32_t msg_len = 0u;
	STATUS api_status = ERROR;
	uint16_t port_list = 0;
		
	EPGE_DGE((" ENGAPIHIDEFGetHDPortList_Stub : START"));
	api_status = ENGAPIHIDEFGetHDPortList(&port_list);
			
	msg_len += IPCUtil_SizeofUint32();
	msg_len += IPCUtil_SizeofUint16();
	IPCUtil_AllocateMessage(msg, msg_len, 0);
	status = IPCUtil_SerializeUint32(msg, api_status);
	status |= IPCUtil_SerializeUint16(msg, port_list);
		
	EPGE_DGE(("ENGAPIHIDEFGetHDPortList_Stub function and status %d :END", api_status));
#endif	
	return status;
}

SYSTEM_STATUS ENGAPIHIDEFSetEnable_Stub(uint32_t msg_id,
                                                     uint8_t *pl,
                                                     uint32_t pl_sz,
                                                     IPCUtil_Message *msg)
{
#ifdef FEATURE_HDSUPPORT
		BOOLEAN enable			= FALSE;
		uint8_t port			= 0;
		STATUS api_status		= ERROR;
	
		EPGE_DGE((" ENGAPIHIDEFSetEnable_Stub : START"));
		pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, &port);
		pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, (uint8_t *)&enable);
	
		api_status = ENGAPIHIDEFSetEnable(port, enable);
	
		APPENGRPC_FillReturnStatus(msg, api_status);
		EPGE_DGE((" ENGAPIHIDEFSetEnable_Stub : END"));
#endif
		return IPCUTIL_STATUS_OK;

}


SYSTEM_STATUS ENGAPIHIDEFGetSupportedResolution_Stub(uint32_t msg_id,
                                                     uint8_t *pl,
                                                     uint32_t pl_sz,
                                                     IPCUtil_Message *msg)
{
    SYSTEM_STATUS status    = SERIALIZE_OK;
#ifdef FEATURE_HDSUPPORT
    VIDEO_MODE_EXT video_mode_ext[MAX_DISPLAY_RESOLUTIONS] = {{{0},0}};
    STATUS api_status       = ERROR;
    uint32_t msg_len        = 0u;
    uint8_t port            = 0;
    uint8_t video_index     = 0;

    EPGE_DGE((" ENGAPIHIDEFGetSupportedResolution_Stub : START"));
    pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, &port);

    api_status = ENGAPIHIDEFGetSupportedResolution(port, (VIDEO_MODE_EXT *)&video_mode_ext);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(video_mode_ext);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);

	if (status == SERIALIZE_OK)
	{
    	for (video_index = 0; video_index < MAX_DISPLAY_RESOLUTIONS; video_index++)
    	{
        	status = IPCUtil_SerializeUint32(msg, video_mode_ext[video_index].video_mode.resolution);
	        status |= IPCUtil_SerializeUint32(msg, video_mode_ext[video_index].video_mode.refresh_rate);
    	    status |= IPCUtil_SerializeUint32(msg, video_mode_ext[video_index].optimal_mode);
	        EPGE_DGE((" ENGAPIHIDEFGetSupportedResolution : video_index[%d] OPTIMAL_MODE[%d] RESOLUTION[%d] REFRESH_RATE [%d]",
                                video_index,
                                video_mode_ext[video_index].optimal_mode,
                                video_mode_ext[video_index].video_mode.resolution,
                                video_mode_ext[video_index].video_mode.refresh_rate));
    	}
    }

    EPGE_DGE((" ENGAPIHIDEFGetSupportedResolution_Stub : END"));

#endif
    return status;
}

SYSTEM_STATUS ENGAPIHIDEFSetActiveResolution_Stub(uint32_t msg_id,
                                                  uint8_t *pl,
                                                  uint32_t pl_sz,
                                                  IPCUtil_Message *msg)
{
#ifdef FEATURE_HDSUPPORT
    VIDEO_MODE video_mode   = {0};
    STATUS api_status       = ERROR;
    uint8_t port            = 0;

    EPGE_DGE((" ENGAPIHIDEFSetActiveResolution_Stub : START"));
    pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, &port);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, &video_mode.resolution);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, &video_mode.refresh_rate);

    api_status = ENGAPIHIDEFSetActiveResolution(port, &video_mode);

    APPENGRPC_FillReturnStatus(msg, api_status);
    EPGE_DGE((" ENGAPIHIDEFSetActiveResolution_Stub : END"));
#endif
    return IPCUTIL_STATUS_OK;
}

SYSTEM_STATUS ENGAPIHIDEFGetActiveResolution_Stub(uint32_t msg_id,
                                                  uint8_t *pl,
                                                  uint32_t pl_sz,
                                                  IPCUtil_Message *msg)
{
    SYSTEM_STATUS status    = SERIALIZE_OK;
#ifdef FEATURE_HDSUPPORT
    VIDEO_MODE video_mode   = {0};
    STATUS api_status       = ERROR;
    uint32_t msg_len        = 0u;
    uint8_t port            = 0;

    EPGE_DGE((" ENGAPIHIDEFGetActiveResolution_Stub : START"));

    pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, &port);

    api_status = ENGAPIHIDEFGetActiveResolution(port, &video_mode);

    EPGE_DGE((" CALLED ENGAPIHIDEFGetActiveResolution FUNCTION and status %d", api_status));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(VIDEO_MODE);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint32(msg, video_mode.resolution);
    status |= IPCUtil_SerializeUint32(msg, video_mode.refresh_rate);

    EPGE_DGE((" ENGAPIHIDEFGetActiveResolution_Stub : END"));
#endif
    return status;
}

SYSTEM_STATUS ENGAPIHIDEFGetPortStatus_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_OK;
#ifdef FEATURE_HDSUPPORT
    uint32_t msg_len    = 0u;
    STATUS api_status   = ERROR;
    BOOLEAN enable      = 0;
    UBYTE active_port   = 0;

    EPGE_DGE((" ENGAPIHIDEFGetPortStatus_Stub : START"));
    pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, &active_port);

    api_status = ENGAPIHIDEFGetPortStatus(active_port, &enable);
    EPGE_DGE((" CALLED ENGAPIHIDEFGetPortStatus FUNCTION and status %d", api_status));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(BOOLEAN);
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeUint8(msg, enable);

    EPGE_DGE((" ENGAPIHIDEFGetPortStatus_Stub : END"));
#endif
    return status;
}

SYSTEM_STATUS ENGAPIHIDEFGetNumAVPortVideoModes_Stub(uint32_t msg_id,
                                                     uint8_t *pl,
                                                     uint32_t pl_sz,
                                                     IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_OK;
#ifdef FEATURE_HDSUPPORT
    uint32_t msg_len    = 0u;
    STATUS api_status   = ERROR;
    uint16_t size       = 0;
    uint8_t jport       = 0;

    EPGE_DGE((" ENGAPIHIDEFGetNumAVPortVideoModes_Stub : START"));
    pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, &jport);

    api_status = ENGAPIHIDEFGetNumAVPortVideoModes(jport, &size);
    EPGE_DGE((" CALLED ENGAPIHIDEFGetNumAVPortVideoModes FUNCTION and status %d", api_status));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint16();
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status = IPCUtil_SerializeUint16(msg, size);
    EPGE_DGE((" ENGAPIHIDEFGetNumAVPortVideoModes_Stub : END"));
#endif
    return status;
}

SYSTEM_STATUS ENGAPIHIDEFGetAVPortEDID_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    UBYTE edid_buffer[MAX_EDID_SIZE_IN_BYTES];
    SYSTEM_STATUS status        = SERIALIZE_FAILURE;
    STATUS api_status           = ERROR;
    UBYTE* shm_data             = NULL;
    UBYTE shm_key [APPENGRPC_SHARED_MEM_KEY_SIZE] = {0};
    ULONG unique_key = 0;
    uint32_t msg_len    = 0u;
    AV_OUTPUT_PORT av_port = 0;
    USHORT shm_buffer_len = 0;
    USHORT buffer_len = MAX_EDID_SIZE_IN_BYTES;

#ifdef FEATURE_HDSUPPORT

    EPGE_DGE(("ENGAPIHIDEFGetAVPortEDID_Stub START"));

    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&av_port, sizeof(AV_OUTPUT_PORT));
    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&unique_key, sizeof(ULONG));
    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&shm_buffer_len, sizeof(USHORT));
    APPENGRPC_SHARED_MEM_KEY_CREATE(shm_key, EPGE_RPC_FUNC_ID_GET_EDID, (unsigned int)unique_key);
    shm_data = APPENGRPC_MapSharedMemory(shm_key, (ULONG)shm_buffer_len);

    /* Output Parameters */
    msg_len += IPCUtil_SizeofUint32();        /* api_status */
    msg_len += IPCUtil_SizeofUint16();        /* Buffer length into shared memory */
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    if (shm_data != NULL)
    {
        api_status = ENGAPIHIDEFGetAVPortEDID(av_port,edid_buffer, &buffer_len);

        /* The requested EDID Buffer Length Should be of length MAX_EDID_SIZE_IN_BYTES or more */
        if((api_status == OK) && (buffer_len <= shm_buffer_len))
        {
            memcpy((uint8_t *)shm_data, (uint8_t *)edid_buffer, buffer_len);

            /* Flush shared memory, so that reader don't find any coherance */
            APPENGRPC_FlushSharedMemory(shm_data, buffer_len);
        }
        else
        {
            EPGE_DGE(("ENGAPIHIDEFGetAVPortEDID, api_status:%d. buffer_len: %d, shm_buffer_len: %d", api_status, buffer_len, shm_buffer_len));
            api_status = ERROR;
            buffer_len = 0;
        }

        /* Unmap, don't delete shared memory link */
        APPENGRPC_UnmapSharedMemory(shm_key);
    }
    else
    {
        api_status = ERROR;
        buffer_len = 0;
        EPGE_DGE(("ENGAPIHIDEFGetAVPortEDID_Stub: Shared Memory Mapping Failed. size [%lu]", shm_buffer_len));
    }

    status = IPCUtil_SerializeUint32(msg, api_status);
    status = IPCUtil_SerializeUint16(msg, buffer_len);

    EPGE_DGE(("ENGAPIHIDEFGetAVPortEDID_Stub END"));

#endif
    return status;

}

