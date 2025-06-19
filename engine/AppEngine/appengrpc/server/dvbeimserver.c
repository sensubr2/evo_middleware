/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  dvbeim stub Module
*  File Name           :
*  Author              :  Mei, Frank
*  Originated          :                                                      *
*                                                                             *
*  Description         :  EPG stub
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.47  $$Author:   dipankard  $$Date:   Jul 19 2007 17:17:54 $ *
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
#include "apievent.h"
#include "apiipc.h"

/* AppEngine Specefic */
#include "cfg.h"
#include "appbase.h"
#include "memcfg.h"
#include "dvbsim.h"
#include "dvbeim.h"

#include "dvbeimserver.h"

#ifdef _DEBUG
#define EPGE_DBG(x)
#define EPGE_ERROR_DBG(x)
#else
#define EPGE_DBG(x)
#define EPGE_ERROR_DBG(x)
#endif

/********************* Functions definition *********************/

SYSTEM_STATUS ENGAPIDvbEimGetDVBEitPFProgramEventInfo_Stub(uint32_t msg_id,
                                                           uint8_t *pl,
                                                           uint32_t pl_sz,
                                                           IPCUtil_Message *msg)
{
    PROGRAM_EVENT_INFO program_event_info   = {0};
    SERVICE_REF  srv_ref                    = {0};
    SYSTEM_STATUS status                    = IPCUTIL_STATUS_ERROR;
    uint32_t msg_len                        = 0u;
    STATUS api_status                       = ERROR;
    UBYTE present_following                 = 0;

    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &srv_ref.service_id);
    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &srv_ref.transport_stream_id);
    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &srv_ref.original_network_id);
    pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, &present_following);

    EPGE_DBG(("ENGAPIDvbEimGetDVBEitPFProgramEventInfo_Stub: srv_ref[%d %d %d], present_following[%d]",
        srv_ref.service_id, srv_ref.transport_stream_id, srv_ref.original_network_id, present_following));

    api_status = ENGAPIDvbEimGetDVBEitPFProgramEventInfo(&srv_ref, present_following, &program_event_info);

    EPGE_DBG(("ENGAPIDvbEimGetDVBEitPFProgramEventInfo_Stub: event_id[%d], event_name[%s], event_synopsis[%s], \
            event_startTime[%u], event_duration[%u], event_content[%d], user_nibbles[%d], event_freeCAmode[%d]",
            program_event_info.event_id, program_event_info.event_name, program_event_info.event_synopsis,
            program_event_info.event_startTime, program_event_info.event_duration, program_event_info.event_content,
            program_event_info.user_nibbles, program_event_info.event_freeCAmode));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(PROGRAM_EVENT_INFO);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    /* serialize the parameters into the serialized message object */
    status = IPCUtil_SerializeUint32(msg, api_status);

    if (OK == api_status)
    {
        status |= IPCUtil_SerializeUint16(msg, program_event_info.event_id);
        status |= IPCUtil_SerializeData(msg, program_event_info.event_name, EPGE_NV_MAX_EVENT_NAME_SIZE + 1);
        status |= IPCUtil_SerializeData(msg, program_event_info.event_synopsis, SYNOPSIS_MAX_SIZE);
        status |= IPCUtil_SerializeUint32(msg, program_event_info.event_startTime);
        status |= IPCUtil_SerializeUint32(msg, program_event_info.event_duration);
        //status |= IPCUtil_SerializeData(msg, program_event_info.event_language_code, MAX_LANGUAGE_CODE_LENGTH);
        status |= IPCUtil_SerializeUint8(msg, program_event_info.event_content);
        status |= IPCUtil_SerializeUint8(msg, program_event_info.user_nibbles);
        status |= IPCUtil_SerializeUint8(msg, program_event_info.event_freeCAmode);
    }

    return status;
}

