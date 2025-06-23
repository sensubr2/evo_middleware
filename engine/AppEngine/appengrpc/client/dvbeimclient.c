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
*  Task/Module Name    :  dvbeim
*  File Name           :
*  Author              :  Mei, Frank
*  Originated          :                                                      *
*                                                                             *
*  Description         :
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

#include "apitype.h"
#include "apinvram.h"
#include "apievent.h"

#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiipc.h"

/* AppEngine Specefic */
#include "appbase.h"
#include "cfg.h"
#include "memcfg.h"
#include "dvbsim.h"
#include "dvbeim.h"

#include "appengrpc.h"
#include "appengrpcclient.h"

/*******************************************************************************/
#ifdef _DEBUG
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
#else
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
#endif

/*******************************************************************************/

STATUS ENGAPIDvbEimGetDVBEitPFProgramEventInfo(_in_ SERVICE_REF *srv_ref,
                                               _in_ UBYTE present_following,
                                               _out_ PROGRAM_EVENT_INFO *program_event_info)
{
    IPCUtil_Message msg     = {0};
    SYSTEM_STATUS   stat    = SERIALIZE_FAILURE;
    uint32_t msg_len        = 0u;
    uint32_t out_len        = 0u;
    const uint8_t *args     = NULL;
    uint32_t status         = ERROR;

    if ((NULL != srv_ref) && (NULL != program_event_info))
    {
        msg_len += sizeof(SERVICE_REF);
        msg_len += IPCUtil_SizeofUint8();
        out_len += IPCUtil_SizeofUint32();
        out_len += sizeof(PROGRAM_EVENT_INFO);

        IPCUtil_AllocateMessage(&msg, msg_len, out_len);

        stat = IPCUtil_SerializeUint16(&msg, srv_ref->service_id);
        stat |= IPCUtil_SerializeUint16(&msg, srv_ref->transport_stream_id);
        stat |= IPCUtil_SerializeUint16(&msg, srv_ref->original_network_id);
        stat |= IPCUtil_SerializeUint8(&msg, present_following);

        if (SERIALIZE_OK == stat)
        {
            EPGE_DBG(("ENGAPIDvbEimGetDVBEitPFProgramEventInfo: srv_ref[%d %d %d], present_following[%d]",
                srv_ref->service_id, srv_ref->transport_stream_id, srv_ref->original_network_id, present_following));

            *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_PF_EVENT_INFO;

            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeserializeUint16(args, &program_event_info->event_id);
                args = IPCUtil_DeSerializeData(args, program_event_info->event_name, EPGE_NV_MAX_EVENT_NAME_SIZE + 1);
                args = IPCUtil_DeSerializeData(args, program_event_info->event_synopsis, SYNOPSIS_MAX_SIZE);
                args = IPCUtil_DeserializeUint32(args, (uint32_t *)&program_event_info->event_startTime);
                args = IPCUtil_DeserializeUint32(args, (uint32_t *)&program_event_info->event_duration);
                /* args = MHC_SERIALIZE_DeserializeData(args, program_event_info->event_language_code, MAX_LANGUAGE_CODE_LENGTH); */
                args = IPCUtil_DeserializeUint8(args, &program_event_info->event_content);
                args = IPCUtil_DeserializeUint8(args, &program_event_info->user_nibbles);
                args = IPCUtil_DeserializeUint8(args, &program_event_info->event_freeCAmode);

                EPGE_DBG(("ENGAPIDvbEimGetDVBEitPFProgramEventInfo: event_id[%d], event_name[%s], event_synopsis[%s], \
                                    event_startTime[%u], event_duration[%u], event_content[%d], user_nibbles[%d], event_freeCAmode[%d]",
                                    program_event_info->event_id, program_event_info->event_name, program_event_info->event_synopsis,
                                    program_event_info->event_startTime, program_event_info->event_duration, program_event_info->event_content,
                                    program_event_info->user_nibbles, program_event_info->event_freeCAmode));
            }
        }
        IPCUtil_FreeMessage(&msg);
    }
    return status;
}

