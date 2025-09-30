/*****************************************************************************
*  Copyright (c) 2013  : Cisco Video Technologies Pvt Ltd.,
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : DP
*  Task/Module Name : CAL
*  File Name        :
*  Author           : Dhinakaran K
*  Originated       : 11/7/2016
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/

#include <stdio.h>
#include <string.h>
#include <stdint.h>
/* General includes */
#include "ucos.h"
#include "xtvtypes.h"
#include "device.h"

/*API Includes*/
#include "apitype.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apirtc.h"
/*Intermodule Includes*/
#include "crcommon.h"
#include "coretask.h"
#include "coredbg.h"
#include "database.h"
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "rtc.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "mem_obj.h"
#include "vws_mem.h"
#include "cal_common.h"
#include "dp_common.h"
#include "dp_mem.h"

/*Intramodule Includes*/
#include "cal_cmdc_common_pb.h"
#include "cal.h"
#include "cal_event.h"

static void PopulateCalInfoRequest(SERVICE_REF *service_ref, USHORT event_id, CAL_INFO_REQ *cal_info_req, MEMORY_OBJECT *mem_obj);
static STATUS Cal_ProceedOOBEventInfoRequest(CAL_EVENT_INFO *event_info, CAL_INFO_REQ *cal_info_req, CAL_SESSION *cal_session_obj);
static STATUS RequestExtendedInfoMemory(MEMORY_OBJECT *mem_obj);
static void PopulateOOBEventInfo(CAL_EVENT_INFO *event_info, CAL_SESSION *cal_session);
static STATUS CalOOBEventInfoRequest(CAL_INFO_REQ *cal_info_req, CAL_SESSION *cal_session_obj);
static void CalSetExtendedEventInfoTimer(CAL_SESSION *cal_session);
static void ReleaseExtendedInfoMemory(MEMORY_OBJECT *mem_obj);

/****************************************************************************
*
*  Function Name    :   Cal_GetOOBExtendedEventInfo
*  Description      :   Initiates Extended Info Request
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
STATUS Cal_GetOOBEventInfo(CAL_EVENT_INFO *event_info, SERVICE_REF *service_reference, USHORT event_id)
{
    CAL_INFO_REQ cal_info_req;
    CAL_SESSION *cal_session_obj = NULL;
    MEMORY_OBJECT mem_obj = {0};
    STATUS ret_status = NOT_OK;

    ClearCalInfoReq(&cal_info_req);

    if (OK == RequestExtendedInfoMemory(&mem_obj))
    {
        PopulateCalInfoRequest(service_reference, event_id, &cal_info_req, &mem_obj);

        if (OK == RequestCalSessionObj(&cal_info_req, &cal_session_obj))
        {
            CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cal_GetOOBEventInfo","Cal Request Id is %d",cal_info_req.cal_req_id));

            ret_status = Cal_ProceedOOBEventInfoRequest(event_info, &cal_info_req, cal_session_obj);

            ReleaseCalSessionObj(cal_session_obj);
        }

        ReleaseExtendedInfoMemory(&mem_obj);
    }

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cal_GetOOBExtendedEventInfo", "Return status is [%d]", ret_status));

    return ret_status;
}

/****************************************************************************
*
*  Function Name    :   Cal_ProceedExtendedInfoRequest
*  Description      :   Proceeds with Extended Event Info Request
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static STATUS Cal_ProceedOOBEventInfoRequest(CAL_EVENT_INFO *event_info, CAL_INFO_REQ *cal_info_req, CAL_SESSION *cal_session_obj)
{
    STATUS ret_status = NOT_OK;

    if (OK == CalOOBEventInfoRequest(cal_info_req, cal_session_obj))
    {
        CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cal_ProceedExtendedInfoRequest", "Pendign on Semaphore %x cal req id %d", cal_session_obj->cal_session_sem, cal_session_obj->req_id));

        PendOnCalSyncSem(cal_info_req->cal_req_id);

        if (OK == cal_session_obj->cal_status)
        {
            PopulateOOBEventInfo(event_info, cal_session_obj);
            ret_status = OK;
        }
    }
    return ret_status;
}

/****************************************************************************
*
*  Function Name    :   RequestExtendedInfoMemory
*  Description      :   Allocates Memory For the Extended Info Straurcture and Members
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static STATUS RequestExtendedInfoMemory(MEMORY_OBJECT *mem_obj)
{
    STATUS ret_status = NOT_OK;

    mem_obj->size = sizeof(CAL_EVENT_INFO);

    if (OK == RequestMemory(mem_obj))
    {
        memset(mem_obj->ptr, 0, mem_obj->size);
        ret_status = OK;
    }
    return ret_status;
}


/****************************************************************************
*
*  Function Name    :   ReleaseExtendedInfoMemory
*  Description      :   Releases Extended Info Memory
*  Parameters       :
*  Returns          :   void
*
*****************************************************************************/
static void ReleaseExtendedInfoMemory(MEMORY_OBJECT *mem_obj)
{
    /* Synopsis block is allocated during response parsing.
     * Deallocation done here, as data is already copied.
     */
    if( ((CAL_EVENT_INFO *)(mem_obj->ptr))->media_obj != NULL )
    {
        DP_Free( ((CAL_EVENT_INFO *)(mem_obj->ptr))->media_obj);
        ((CAL_EVENT_INFO *)(mem_obj->ptr))->media_obj = NULL;
    }

    ReleaseMemory(&((CAL_EVENT_INFO *)(mem_obj->ptr))->synopsis_mem_block);
    ReleaseMemory(mem_obj);
}

/****************************************************************************
*
*  Function Name    :   PopulateExtendedEventInfo
*  Description      :   Populates Extended Info Members
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static void PopulateOOBEventInfo(CAL_EVENT_INFO *event_info, CAL_SESSION *cal_session)
{
    CAL_EVENT_INFO *cal_event_info_block = NULL;

    cal_event_info_block = (CAL_EVENT_INFO *)(cal_session->cal_info_request.info_req.cmdc_req.get_extended_event_info.memory_obj->ptr);

    event_info->event_id = cal_event_info_block->event_id;

    (cal_event_info_block->event_title_length<=MAX_TITLE_LEN)?                                  \
        (cal_event_info_block->event_title_length=cal_event_info_block->event_title_length):    \
        (cal_event_info_block->event_title_length=MAX_TITLE_LEN);

    (void)memcpy(event_info->event_name, cal_event_info_block->event_name, cal_event_info_block->event_title_length);
    event_info->event_title_length = cal_event_info_block->event_title_length;

    event_info->event_start_day= cal_event_info_block->event_start_day;
    event_info->event_start_time = cal_event_info_block->event_start_time;
    event_info->event_duration = cal_event_info_block->event_duration;

    if (event_info->synopsis_mem_block.ptr != NULL)
    {
        (void)memcpy(event_info->synopsis_mem_block.ptr, cal_event_info_block->synopsis_mem_block.ptr, cal_event_info_block->synopsis_length);
        event_info->synopsis_length = cal_event_info_block->synopsis_length;
    }

    event_info->event_content = cal_event_info_block->event_content;
    event_info->event_genre = cal_event_info_block->event_genre;
    event_info->event_rating = cal_event_info_block->event_rating;

    event_info->crid_info.series_id = cal_event_info_block->crid_info.series_id;
    event_info->crid_info.series_exp_date = cal_event_info_block->crid_info.series_exp_date;
}


/****************************************************************************
*
*  Function Name    :   CalOOBEventInfoRequest
*  Description      :   Initiates Extended Info Request
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static STATUS CalOOBEventInfoRequest(CAL_INFO_REQ *cal_info_req, CAL_SESSION *cal_session_obj)
{
    PL_CAL_INFO_REQ pl_cal_info_req = {0};
    STATUS status = NOT_OK;

    CalSetExtendedEventInfoTimer(cal_session_obj);

    pl_cal_info_req.cal_req_id = cal_info_req->cal_req_id;

    if (OK != (status = OSQEasyPost((void *)&pl_cal_info_req,
                                        sizeof(pl_cal_info_req),
                                        CAL_EV_QUEUE,
                                        OSGetTaskID(),
                                        CAL_TASK,
                                        CAL_EV_OOB_EVENT_INFO_REQUEST)))
    {
        CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CalOOBEventInfoRequest", "OSQEasyPostFailed"));
    }

    return status;
}


/****************************************************************************
*
*  Function Name    :   CalSetExtendedEventInfoTimer
*  Description      :   Sets teh Timer
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static void CalSetExtendedEventInfoTimer(CAL_SESSION *cal_session)
{
    Cal_SetTimer(CAL_OOB_EXTENDED_INFO_TIMEOUT,
                    CAL_EV_OOB_EVENT_INFO_TIMEOUT,
                    cal_session);
}


/****************************************************************************
*
*  Function Name    :   PopulateCalInfoRequest
*  Description      :   Populates Cal Info Request
*  Parameters       :
*  Returns          :   Void
*
*****************************************************************************/
static void PopulateCalInfoRequest(SERVICE_REF *service_ref, USHORT event_id, CAL_INFO_REQ *cal_info_req, MEMORY_OBJECT *mem_obj)
{
    cal_info_req->callback = CAL_OOBEventInfoResponseCb;
    cal_info_req->synch = TRUE;
    cal_info_req->req_type = EXTENDED_EVENT_INFO_REQ;
    (void)memcpy(&(cal_info_req->info_req.cmdc_req.get_extended_event_info.service_reference), service_ref, sizeof(SERVICE_REF));
    cal_info_req->info_req.cmdc_req.get_extended_event_info.event_id = event_id;

    cal_info_req->info_req.cmdc_req.get_extended_event_info.memory_obj = mem_obj;
}
