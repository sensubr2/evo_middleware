/*****************************************************************************
*  Copyright (c) 1997-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : CAL
*  File Name        :
*  Author           : Deepika Kini
*  Originated       : 12/10/2012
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
#include "cal_common.h"

/*Intramodule Includes*/
#include "cal_cmdc_common_pb.h"
#include "cal.h"

/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static void PopulateCalInfoRequest(SERVICE_REF *service_ref, USHORT event_id, CAL_INFO_REQ *cal_info_req, MEMORY_OBJECT *mem_obj);
static STATUS Cal_ProceedExtendedInfoRequest(EXTENDED_EVENT_INFO *event_info, CAL_INFO_REQ *cal_info_req, CAL_SESSION *cal_session_obj);
static STATUS RequestExtendedInfoMemory(MEMORY_OBJECT *mem_obj, MEMORY_OBJECT *event_synopsis_block, MEMORY_OBJECT*event_title_block );
static void PopulateExtendedEventInfo(EXTENDED_EVENT_INFO *event_info, CAL_SESSION *cal_session);
static STATUS CMDCExtendedEventInfoRequest(CAL_INFO_REQ *cal_info_req, CAL_SESSION *cal_session_obj);
static void CalSetExtendedEventInfoTimer(CAL_SESSION *cal_session);
static void ReleaseExtendedInfoMemory(MEMORY_OBJECT *mem_obj, MEMORY_OBJECT *event_synopsis_block, MEMORY_OBJECT*event_title_block);
static void PopulateExtendedEventInfobyEventID(GENRE_SCH_GRID_EVENT *event_info, CAL_SESSION *cal_session, UBYTE max_size);
static STATUS Cal_ProceedExtendedInfoRequestbyEventID(GENRE_SCH_GRID_EVENT *event_info, CAL_INFO_REQ *cal_info_req, CAL_SESSION *cal_session_obj, UBYTE max_size);
static STATUS Cal_ProceedEventDescription(UBYTE *event_description, CAL_INFO_REQ *cal_info_req, CAL_SESSION *cal_session_obj, UBYTE *max_size);
static void PopulateEventDescription(UBYTE *event_description, UBYTE *max_size, CAL_SESSION *cal_session_obj);
static STATUS Cal_ProceedEventInfoByEventIdCALOOB(GRID_EVENT_INFO *p_event_info, CAL_INFO_REQ *cal_info_req, CAL_SESSION *cal_session_obj);
static void PopulateExtendedEventInfoCALOOB(GRID_EVENT_INFO *p_event_info, CAL_SESSION *cal_session);


/****************************************************************************
*
*  Function Name    :   Cal_GetOOBExtendedEventInfo
*  Description      :   Initiates Extended Info Request
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
STATUS Cal_GetOOBExtendedEventInfo(EXTENDED_EVENT_INFO *event_info, SERVICE_REF *service_reference, USHORT event_id)
{
	CAL_INFO_REQ cal_info_req;
	CAL_SESSION *cal_session_obj = NULL;
	MEMORY_OBJECT mem_obj = {0};
	MEMORY_OBJECT event_synopsis_block = {0};
	MEMORY_OBJECT event_title_block = {0};
	STATUS ret_status = NOT_OK;

	ClearCalInfoReq(&cal_info_req);

	if (OK == RequestExtendedInfoMemory(&mem_obj, &event_synopsis_block, &event_title_block))
	{
		PopulateCalInfoRequest(service_reference, event_id, &cal_info_req, &mem_obj);

		if (OK == RequestCalSessionObj(&cal_info_req, &cal_session_obj))
		{
			CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cal_GetOOBExtendedEventInfo","Cal Request Id is %d",cal_info_req.cal_req_id));

			ret_status = Cal_ProceedExtendedInfoRequest(event_info, &cal_info_req, cal_session_obj);

			ReleaseCalSessionObj(cal_session_obj);
		}

		ReleaseExtendedInfoMemory(&mem_obj, &event_synopsis_block, &event_title_block);
	}

	CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cal_GetOOBExtendedEventInfo", "Return status is [%d]", ret_status));

	return ret_status;
}


/****************************************************************************
*
*  Function Name    :  Cal_GetOOBExtendedEventInfobyEventID
*  Description      :   Initiates Extended Info Request
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
STATUS Cal_GetOOBExtendedEventInfobyEventID(GENRE_SCH_GRID_EVENT *event_info,
                                            SERVICE_REF * service_reference,
                                            USHORT event_id,
                                            UBYTE max_size)
{
    CAL_INFO_REQ cal_info_req ;
    CAL_SESSION *cal_session_obj = NULL;
    MEMORY_OBJECT mem_obj = {0};
    MEMORY_OBJECT event_synopsis_block = {0};
    MEMORY_OBJECT event_title_block = {0};
    STATUS ret_status = NOT_OK;

    ClearCalInfoReq(&cal_info_req);

    if (OK ==  RequestExtendedInfoMemory(&mem_obj, &event_synopsis_block, &event_title_block))
    {
        PopulateCalInfoRequest(service_reference, event_id, &cal_info_req, &mem_obj);

        if (OK == RequestCalSessionObj(&cal_info_req, &cal_session_obj))
        {
            CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cal_GetOOBExtendedEventInfobyEventID","Cal Request Id is %d",cal_info_req.cal_req_id));

            ret_status = Cal_ProceedExtendedInfoRequestbyEventID(event_info, &cal_info_req, cal_session_obj, max_size);

            ReleaseCalSessionObj(cal_session_obj);
        }

        ReleaseExtendedInfoMemory(&mem_obj, &event_synopsis_block, &event_title_block);
    }

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cal_GetOOBExtendedEventInfobyEventID", "Return status is [%d]", ret_status));

    return ret_status;

}
/****************************************************************************
*
*  Function Name    :  GetEventInfoByEventIdCALOOB
*  Description      :
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
STATUS GetEventInfoByEventIdCALOOB(DVB_EVENT_REF *dvb_event_ref, GRID_EVENT_INFO *p_event_info)
{
    CAL_INFO_REQ cal_info_req;
    CAL_SESSION *cal_session_obj = NULL;
    MEMORY_OBJECT mem_obj = {0};
    MEMORY_OBJECT event_synopsis_block = {0};
    MEMORY_OBJECT event_title_block = {0};
    STATUS ret_status = NOT_OK;
    SERVICE_REF service_ref = {0};

    ClearCalInfoReq(&cal_info_req);

    if (OK == RequestExtendedInfoMemory(&mem_obj, &event_synopsis_block, &event_title_block))
    {
        DvbEventRefToServiceRef(&service_ref, dvb_event_ref);

        PopulateCalInfoRequest(&service_ref, dvb_event_ref->event_id, &cal_info_req, &mem_obj);

        if (OK == RequestCalSessionObj(&cal_info_req, &cal_session_obj))
        {
             CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetEventInfoByEventIdCALOOB","Cal Request Id is %d",cal_info_req.cal_req_id));

             ret_status = Cal_ProceedEventInfoByEventIdCALOOB(p_event_info, &cal_info_req, cal_session_obj);

             ReleaseCalSessionObj(cal_session_obj);
        }

        ReleaseExtendedInfoMemory(&mem_obj, &event_synopsis_block, &event_title_block);
    }

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetEventInfoByEventIdCALOOB", "Return status is [%d]", ret_status));

    return ret_status;

}

/****************************************************************************
*
*  Function Name    :  CalGetEventDescriptionOOB
*  Description      :   Gets EVent Description from OOB
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
/*ULive01720135*/
STATUS CalGetEventDescriptionOOB(UBYTE *event_description, SERVICE_REF *service_ref, USHORT event_id, UBYTE *max_size)
{
	MEMORY_OBJECT mem_obj = {0};
	MEMORY_OBJECT event_synopsis_block ={0};
	MEMORY_OBJECT event_title_block = {0};
	CAL_INFO_REQ cal_info_req = {0};
	CAL_SESSION *cal_session_obj = NULL;
	STATUS ret_status = NOT_OK;

	if (OK == RequestExtendedInfoMemory(&mem_obj, &event_synopsis_block, &event_title_block))
	{
		PopulateCalInfoRequest(service_ref,event_id, &cal_info_req, &mem_obj);

		if (OK == RequestCalSessionObj(&cal_info_req, &cal_session_obj))
		{
			CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CalGetEventDescriptionOOB","Cal Request Id is %d",cal_info_req.cal_req_id));

			ret_status = Cal_ProceedEventDescription(event_description, &cal_info_req, cal_session_obj, max_size);

			ReleaseCalSessionObj(cal_session_obj);
		}

		ReleaseExtendedInfoMemory(&mem_obj, &event_synopsis_block, &event_title_block);
	}

	CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cal_GetOOBExtendedEventInfobyEventID", "Return status is [%d]", ret_status));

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
static STATUS Cal_ProceedExtendedInfoRequest(EXTENDED_EVENT_INFO *event_info, CAL_INFO_REQ *cal_info_req, CAL_SESSION *cal_session_obj)
{
	STATUS ret_status = NOT_OK;

	if (OK == CMDCExtendedEventInfoRequest(cal_info_req, cal_session_obj))
	{
		CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cal_ProceedExtendedInfoRequest", "Pendign on Semaphore %x cal req id %d", cal_session_obj->cal_session_sem, cal_session_obj->req_id));

		PendOnCalSyncSem(cal_info_req->cal_req_id);

		if (OK == cal_session_obj->cal_status)
		{
			PopulateExtendedEventInfo(event_info, cal_session_obj);
			ret_status = OK;
		}
	}
	return ret_status;
}


/****************************************************************************
*
*  Function Name    :   Cal_ProceedExtendedInfoRequestbyEventID
*  Description      :  Proceeds with Extended Event Info Request
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static STATUS Cal_ProceedExtendedInfoRequestbyEventID(GENRE_SCH_GRID_EVENT *event_info,
                                                    CAL_INFO_REQ *cal_info_req,
                                                    CAL_SESSION *cal_session_obj,
                                                    UBYTE max_size)
{
	STATUS ret_status = NOT_OK;

	if (OK == CMDCExtendedEventInfoRequest(cal_info_req, cal_session_obj))
	{
		CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cal_ProceedExtendedInfoRequestbyEventID", "Pendign on Semaphore %x cal req id %d", cal_session_obj->cal_session_sem, cal_session_obj->req_id));

		PendOnCalSyncSem(cal_info_req->cal_req_id);

		if (OK == cal_session_obj->cal_status)
		{
			PopulateExtendedEventInfobyEventID(event_info, cal_session_obj, max_size);
			ret_status = OK;
		}
	}
	return ret_status;
}

static STATUS Cal_ProceedEventInfoByEventIdCALOOB(GRID_EVENT_INFO *p_event_info, CAL_INFO_REQ *cal_info_req, CAL_SESSION *cal_session_obj)
{
	STATUS ret_status = NOT_OK;

	if (OK == CMDCExtendedEventInfoRequest(cal_info_req, cal_session_obj))
	{
		CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, "Cal_ProceedExtendedInfoRequestbyEventID", "Pendign on Semaphore %x cal req id %d", cal_session_obj->cal_session_sem, cal_session_obj->req_id));

		PendOnCalSyncSem(cal_info_req->cal_req_id);

		if (OK == cal_session_obj->cal_status)
		{
			PopulateExtendedEventInfoCALOOB(p_event_info, cal_session_obj);
			ret_status = OK;
		}
	}

	return ret_status;
}

/****************************************************************************
*
*  Function Name    :   Cal_ProceedEventDescription
*  Description      :  Proceeds with Extended Event Info Request
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
/*ULive01720135*/
static STATUS Cal_ProceedEventDescription(UBYTE *event_description, CAL_INFO_REQ *cal_info_req, CAL_SESSION *cal_session_obj, UBYTE *max_size)
{
	STATUS ret_status = NOT_OK;

	if (OK == CMDCExtendedEventInfoRequest(cal_info_req, cal_session_obj))
	{
		PendOnCalSyncSem(cal_info_req->cal_req_id);

		if (OK == cal_session_obj->cal_status)
		{
			PopulateEventDescription(event_description, max_size, cal_session_obj);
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
static STATUS RequestExtendedInfoMemory(MEMORY_OBJECT *mem_obj, MEMORY_OBJECT *event_synopsis_block, MEMORY_OBJECT*event_title_block )
{
    STATUS ret_status = NOT_OK;

    mem_obj->size = sizeof(CAL_EXTENDED_EVENT_INFO);

    if (OK == RequestMemory(mem_obj))
    {
        memset(mem_obj->ptr, 0, mem_obj->size);

        event_synopsis_block->size = MAX_SYNOPSIS_LEN;

        if (OK == RequestMemory(event_synopsis_block))
        {
             memset(event_synopsis_block->ptr, 0, event_synopsis_block->size);

            ((CAL_EXTENDED_EVENT_INFO *)(mem_obj->ptr))->event_synopsis = event_synopsis_block->ptr;

            event_title_block->size = MAX_TITLE_LEN;

            if (OK == RequestMemory(event_title_block))
            {
                memset(event_title_block->ptr, 0, event_title_block->size);

                ((CAL_EXTENDED_EVENT_INFO *)(mem_obj->ptr))->event_title = event_title_block->ptr;
                ret_status = OK;
            }
            else
            {
                ReleaseMemory(event_synopsis_block);
                ReleaseMemory(mem_obj);
            }
        }
        else
        {
            ReleaseMemory(mem_obj);
        }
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
static void ReleaseExtendedInfoMemory(MEMORY_OBJECT *mem_obj, MEMORY_OBJECT *event_synopsis_block, MEMORY_OBJECT*event_title_block)
{
    ReleaseMemory(event_synopsis_block);
    ReleaseMemory(event_title_block);
    ReleaseMemory(mem_obj);
}

/****************************************************************************
*
*  Function Name    :   PopulateEventDescription
*  Description      :   Populates Event Description
*  Parameters       :
*  Returns          :   void
*
*****************************************************************************/
/*ULive01720135*/
static void PopulateEventDescription(UBYTE *event_description, UBYTE *max_size, CAL_SESSION *cal_session_obj)
{
    CAL_EXTENDED_EVENT_INFO *cal_extended_event_info = NULL ;
    USHORT dest_length = *max_size;

    cal_extended_event_info = (CAL_EXTENDED_EVENT_INFO *)cal_session_obj->cal_info_request.info_req.cmdc_req.get_extended_event_info.memory_obj->ptr;

    if ((event_description != NULL) && (max_size != NULL) && (cal_extended_event_info != NULL))
    {
        memset(event_description, 0, *max_size);

        CopyStringFromSourceToDestBuffer(cal_extended_event_info->event_synopsis, event_description, (USHORT)cal_extended_event_info->event_synopsis_length, &dest_length);

        *max_size = (UBYTE)dest_length;
    }
}

/****************************************************************************
*
*  Function Name    :   PopulateExtendedEventInfo
*  Description      :   Populates Extended Info Members
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static void PopulateExtendedEventInfo(EXTENDED_EVENT_INFO *event_info, CAL_SESSION *cal_session)
{
	CAL_EXTENDED_EVENT_INFO *cal_event_info_block = NULL;

	cal_event_info_block = (CAL_EXTENDED_EVENT_INFO *)(cal_session->cal_info_request.info_req.cmdc_req.get_extended_event_info.memory_obj->ptr);

	if (event_info->event_synopsis != NULL)
	{
		(void)memcpy(event_info->event_synopsis, cal_event_info_block->event_synopsis, cal_event_info_block->event_synopsis_length);
		event_info->event_synopsis_length = cal_event_info_block->event_synopsis_length;
	}

	if (event_info->event_title != NULL)
	{
		(void)memcpy(event_info->event_title, cal_event_info_block->event_title, cal_event_info_block->event_title_length);
		event_info->event_title_length = cal_event_info_block->event_title_length;
	}

	event_info->event_content = cal_event_info_block->event_content;
	event_info->event_duration = cal_event_info_block->event_duration;
	event_info->event_genre = cal_event_info_block->event_genre;
	event_info->event_rating = cal_event_info_block->event_rating;

}


/****************************************************************************
*
*  Function Name    :   PopulateExtendedEventInfobyEventID
*  Description      :   Populates Extended Info Members
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static void PopulateExtendedEventInfobyEventID(GENRE_SCH_GRID_EVENT *event_info, CAL_SESSION *cal_session, UBYTE max_size)
{
    CAL_EXTENDED_EVENT_INFO *cal_event_info_block = NULL;
    UBYTE event_title_length = 0;

    cal_event_info_block = (CAL_EXTENDED_EVENT_INFO *)(cal_session->cal_info_request.info_req.cmdc_req.get_extended_event_info.memory_obj->ptr);

    if (event_info->event_name != NULL)
    {
            /*CQ1755385*/
            event_title_length = (max_size < cal_event_info_block->event_title_length)? max_size:cal_event_info_block->event_title_length;
            memcpy(event_info->event_name, cal_event_info_block->event_title, event_title_length);
    }
    event_info->event_start_day = cal_event_info_block->event_start_day;
    event_info->event_start_time = cal_event_info_block->event_start_time;

    event_info->event_duration = cal_event_info_block->event_duration;
    event_info->event_id = cal_event_info_block->event_id;

    event_info->event_genre = cal_event_info_block->event_genre;
    event_info->event_content = cal_event_info_block->event_content;
    event_info->event_rating = cal_event_info_block->event_rating;
}

static void PopulateExtendedEventInfoCALOOB(GRID_EVENT_INFO *p_event_info, CAL_SESSION *cal_session)
{
    CAL_EXTENDED_EVENT_INFO *cal_event_info_block = NULL;
    USHORT dest_len = 0;

    cal_event_info_block = (CAL_EXTENDED_EVENT_INFO *)(cal_session->cal_info_request.info_req.cmdc_req.get_extended_event_info.memory_obj->ptr);

    p_event_info->start_date_time.mjd = cal_event_info_block->event_start_day;
    p_event_info->start_date_time.mutc = cal_event_info_block->event_start_time;
    p_event_info->event_duration = cal_event_info_block->event_duration;

    if (p_event_info->event_title != NULL)
    {
            dest_len = MAX_DVB_TITLE;

            CopyStringFromSourceToDestBuffer
                (cal_event_info_block->event_title, p_event_info->event_title, cal_event_info_block->event_title_length, &dest_len);
    }

    if (p_event_info->synopsis != NULL)
    {
        dest_len = MAX_DVB_SYNOPSIS;

        CopyStringFromSourceToDestBuffer(cal_event_info_block->event_synopsis,
                                            p_event_info->synopsis,
                                            cal_event_info_block->event_synopsis_length,
                                            &dest_len);
    }

    p_event_info->event_crid_info->series_id = cal_event_info_block->crid_info.series_id;
    p_event_info->event_crid_info->series_exp_date = cal_event_info_block->crid_info.series_exp_date;
    p_event_info->event_crid_info->upid = cal_event_info_block->crid_info.upid;
    p_event_info->event_crid_info->upid_exp_date = cal_event_info_block->crid_info.upid_exp_date;

    p_event_info->user_nibble = cal_event_info_block->event_genre;
    p_event_info->event_content = cal_event_info_block->event_content;
    p_event_info->event_rating = cal_event_info_block->event_rating;

}

/****************************************************************************
*
*  Function Name    :   CMDCExtendedEventInfoRequest
*  Description      :   Initiates Extended Info Request
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static STATUS CMDCExtendedEventInfoRequest(CAL_INFO_REQ *cal_info_req, CAL_SESSION *cal_session_obj)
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
						   CAL_EV_EXTENDED_INFO_REQUEST)))
	{
		CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CMDCExtendedEventInfoRequest", "OSQEasyPostFailed"));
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
				  CAL_EV_EXTENDED_INFO_REQ_TIMEOUT,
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
	cal_info_req->callback = CAL_CmdcOOBExtendedEventInfo;
	cal_info_req->synch = TRUE;
	cal_info_req->req_type = EXTENDED_EVENT_INFO_REQ;
	(void)memcpy(&(cal_info_req->info_req.cmdc_req.get_extended_event_info.service_reference), service_ref, sizeof(SERVICE_REF));
	cal_info_req->info_req.cmdc_req.get_extended_event_info.event_id = event_id;

	cal_info_req->info_req.cmdc_req.get_extended_event_info.memory_obj = mem_obj;
}
