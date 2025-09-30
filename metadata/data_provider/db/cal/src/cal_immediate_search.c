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
*  Originated       : 17/10/2012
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
#include "dp_common.h"

/*Intramodule Includes*/
#include "cal_cmdc_common_pb.h"
#include "cal.h"

/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */

static STATUS CMDCImmediateSearchRequest(CAL_INFO_REQ *cal_info_req, CAL_SESSION *cal_session);
static void PopulateCalInfoRequest(CAL_INFO_REQ *cal_info_req, MEMORY_OBJECT *mem_object, SRS_REQUEST_ITEM  *request_item);
static void CalSetImmediateSearchTimer(CAL_SESSION *cal_session);
static void UpdateNumMembers(CMDC_SI_GET_GROUP_MEMBER_REQ *si_group_member_req, CAL_SESSION *cal_session_obj, STATUS status);

/****************************************************************************
*
*  Function Name    :   CalRequestGroupMembers
*  Description      :   Initiates the Request for group members
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
STATUS CalRequestGroupMembers(MEMORY_OBJECT *mem_object, SRS_REQUEST_ITEM  *request_item, CMDC_SI_GET_GROUP_MEMBER_REQ *si_group_member_req)
{
	CAL_SESSION *cal_session_obj = NULL;
	CAL_INFO_REQ cal_info_req ;
	STATUS status = NOT_OK;
	
	ClearCalInfoReq(&cal_info_req);

	PopulateCalInfoRequest(&cal_info_req, mem_object, request_item);

	status = RequestCalSessionObj(&cal_info_req,&cal_session_obj);

	if (OK == status)
	{
		CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CalRequestGroupMembers","Cal Request Id is %d",cal_info_req.cal_req_id));

		if (OK == CMDCImmediateSearchRequest(&cal_info_req, cal_session_obj))
		{
			CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, "CalRequestGroupMembers", "Pendign on Semaphore %x cal req id %d", cal_session_obj->cal_session_sem, cal_session_obj->req_id));
			
			PendOnCalSyncSem(cal_info_req.cal_req_id);

			status = cal_session_obj->cal_status;

			UpdateNumMembers(si_group_member_req, cal_session_obj, status);
		}
		/*Releases cal session obj*/
		(void)ReleaseCalSessionObj(cal_session_obj);
	}
	CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CalRequestGroupMembers", "Status is [%d]", status));

	return status;
}

/****************************************************************************
*
*  Function Name    :   UpdateNumMembers
*  Description      :   Updates Num members
*  Parameters       :
*  Returns          :   None
*
*****************************************************************************/
static void UpdateNumMembers(CMDC_SI_GET_GROUP_MEMBER_REQ *si_group_member_req, CAL_SESSION *cal_session_obj, STATUS status)
{
	if (OK == status)
	{
		si_group_member_req->num_members = cal_session_obj->cal_info_request.info_req.cmdc_req.get_immd_search_info.count;
	}
}

/****************************************************************************
*
*  Function Name    :   CMDCImmediateSearchRequest
*  Description      :   Post an event to CAL Task to start Request to CMDC
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static STATUS CMDCImmediateSearchRequest(CAL_INFO_REQ *cal_info_req, CAL_SESSION *cal_session)
{
	PL_CAL_INFO_REQ pl_cal_info_req;
	STATUS status = NOT_OK;

	CalSetImmediateSearchTimer(cal_session);

	pl_cal_info_req.cal_req_id = cal_info_req->cal_req_id;

	if (OK != (status = OSQEasyPost((void *) &pl_cal_info_req,
								   sizeof(pl_cal_info_req),
								   CAL_EV_QUEUE,
								   OSGetTaskID(),
								   CAL_TASK,
								   CAL_EV_IMMEDIATE_SEARCH_REQUEST)))
	{
		CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CMDCImmediateSearchRequest", "OSQEasyPostFailed"));
	}
	return status;
}

/****************************************************************************
*
*  Function Name    :   CalSetImmediateSearchTimer
*  Description      :   Sets the timer
*  Parameters       :
*  Returns          :   None
*
*****************************************************************************/
static void CalSetImmediateSearchTimer(CAL_SESSION *cal_session)
{
	Cal_SetTimer(CAL_IMMEDIATE_SEARCH_TIMEOUT,
				 CAL_EV_IMMEDIATE_SEARCH_REQ_TIMEOUT,
				 cal_session);
}

/****************************************************************************
*
*  Function Name    :   PopulateCalInfoRequest
*  Description      :   Populates CAL Info Request Structure
*  Parameters       :
*  Returns          :   None
*
*****************************************************************************/
static void PopulateCalInfoRequest(CAL_INFO_REQ *cal_info_req, MEMORY_OBJECT *mem_object, SRS_REQUEST_ITEM  *request_item)
{
    cal_info_req->callback = CAL_CmdcImmediateSearchResponseCb;

    cal_info_req->synch = TRUE;

    cal_info_req->req_type = IMMEDIATE_SEARCH_REQ;

    cal_info_req->info_req.cmdc_req.get_immd_search_info.memory_object = mem_object;

    cal_info_req->info_req.cmdc_req.get_immd_search_info.series_id = request_item->crid_id;
}
