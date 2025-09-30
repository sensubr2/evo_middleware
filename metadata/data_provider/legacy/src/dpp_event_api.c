/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Data Provider
*  Task/Module Name    : DP Content Query
*  File Name           : dpa_event_api.c
*  Author              : Naval
*  Originated          : 20-May-2015
*
*  Description         : This file provides the event api to VWS
*
******************************************************************************/
/* ANSI Includes */
#include <stdio.h>
#include <time.h>

/* System Includes */
#include "type.h"
#include "apitype.h"
#include "apirtc.h"

/* CMCF Includes */

#include "system_common.h"
#include "memman_api.h"
#include "systemconfig.h"
#include "systemutil_json.h"

/* VWS Includes */
#include "vws_json.h"

/* Threadpool Includes */
#include "threadpool_api.h"

/* SDBM Includes */
#include "device.h"
#include "xtvtypes.h"
#include "locator.h"
#include "apisienq.h"
#include "apisvm.h"
#include "sdbm.h"
#include "sdbm_util.h"

/* DP Includes */
#include "dp_api.h"
#include "dp_log.h"
#include "dp_cfg.h"
#include "dpa_json.h"
#include "dpa_json_util.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"

/* MH.SI Includes */
#include "apimhsi_event.h"

SYSTEM_STATUS DPPEvent_API_GetSchEventInfoByEventID(DVB_EVENT_REF dvb_evt_ref, GRID_EVENT_INFO *event_info,int synopsis_max_size,int event_name_len)
{
    SYSTEM_STATUS  status = DP_API_STATUS_OK;
    MHSI_API_EVENT_INPUT_CRITERIA input_criteria={MHSI_API_EVENT_REQUEST_TYPE_UNDEF};
    MHSI_API_EVENT_INPUT_BY_EVENT_ID by_event_id={{0}};
    MHSI_API_EVENT_OUTPUT output_event={0};
    MHSI_API_EVENT_INFO* mhsi_event_info = NULL;
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;

    DP_DECLARE_FUNCTION("DPPEvent_API_GetSchEventInfoByEventID");
    DP_LOG_FN_ENTRY();

    if(event_info == NULL)
    {
        status=DP_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
    input_criteria.request_type=MHSI_API_EVENT_REQUEST_BY_EVENT_ID;
        input_criteria.criteria.by_event_id = &by_event_id;

        by_event_id.event_id=dvb_evt_ref.event_id;
        by_event_id.service_ref.service_id=dvb_evt_ref.service_id;
        by_event_id.service_ref.ts_id=dvb_evt_ref.transport_stream_id;
        by_event_id.service_ref.network_id=dvb_evt_ref.original_network_id;

        mhsi_event_info=(MHSI_API_EVENT_INFO*)DPA_Malloc(sizeof(MHSI_API_EVENT_INFO));
    if(mhsi_event_info!=NULL)
    {
        output_event.elem.event_info=mhsi_event_info;
        mhsi_status=MHSI_API_GetEventInformation(&input_criteria,&output_event);
        if(MHSI_API_STATUS_OK!=mhsi_status)
                {
                DP_LOG_WARN(("Data Not Available"));
                    status=DP_API_STATUS_NO_DATA;
                }
        else
        {
            event_info->event_duration=mhsi_event_info->duration;
            event_info->start_date_time.mutc=mhsi_event_info->start_date_time;
            event_info->event_rating=mhsi_event_info->event_rating;
                event_info->user_nibble=mhsi_event_info->content_nibbles;       /*genere*/
            if(synopsis_max_size>mhsi_event_info->event_description_length)
            {
                memcpy(event_info->synopsis,mhsi_event_info->event_description,mhsi_event_info->event_description_length);
                }
            else
            {
                memcpy(event_info->synopsis,mhsi_event_info->event_description,synopsis_max_size);
            }
            if(event_name_len>mhsi_event_info->event_name_length)
            {
                memcpy(event_info->event_title,mhsi_event_info->event_name,mhsi_event_info->event_name_length);
                }
            else
            {
                memcpy(event_info->event_title,mhsi_event_info->event_name,event_name_len);
            }
                }
        DPA_Free(mhsi_event_info);
        }
    else
    {
            DP_LOG_WARN(("DPA_Malloc FAILED"));
            status = DP_API_STATUS_NO_DATA;
    }
    }
    DP_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS DPPEvent_API_GetEventLocFromContentInstanceID(_out_ DVB_EVENT_REF *event_ref, _in_ UBYTE  *content_id,
                                                                        _in_ UBYTE  *instance_id)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DPPEvent_API_IsFutureEvent(_in_ UBYTE *content_id, _out_ BOOLEAN *is_future)
{
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DPPEvent_API_GetEventLocFromServiceIDStartTime(
                                        _in_ ULONG service_id,
                                        _in_ ULONG event_start_time,
                                        _out_ DVB_EVENT_REF *event_ref)
{
    return DP_API_STATUS_NOT_OK;
}