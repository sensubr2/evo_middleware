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
#include "coretask.h"
#include "coredbg.h"
#include "database.h"
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "rtc.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "ca_core.h"
#include "cal_sienq.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "mem_obj.h"
#include "crcommon.h"
#include "cal_common.h"
#include "dp_common.h"

/*Intramodule Includes*/
#include "cal_cmdc_common_pb.h"
#include "cal.h"

/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static STATUS CMDCCRIDInfoRequest(CAL_INFO_REQ *cal_info_req, CAL_SESSION *cal_session_obj);
static void PopulateCridInfo(CRID_INFO *crid_info, CRID_INFO *cal_crid_info, STATUS status);
static void PopulateCalInfoReq(DVB_EVENT_REF *event_ref, CAL_INFO_REQ *cal_info_req);
static void CalSetCridInfoTimer(CAL_SESSION *cal_session);

/****************************************************************************
*
*  Function Name    :   CALCridInfoRequest
*  Description      :   Initiates Crid Info Request to the cmdc server
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
STATUS CALCridInfoRequest(DVB_EVENT_REF *event_ref, CRID_INFO *crid_info)
{
    CAL_INFO_REQ cal_info_req;
    CAL_SESSION *cal_session_obj = NULL;
    STATUS status = NOT_OK;

    ClearCalInfoReq(&cal_info_req);

    /*Populates the memory tag and the event ref*/
    PopulateCalInfoReq(event_ref, &cal_info_req);

    status = RequestCalSessionObj(&cal_info_req, &cal_session_obj);

    if (OK == status)
    {
        CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CALCridInfoRequest","Cal Request Id is %d",cal_info_req.cal_req_id));

        if (OK == CMDCCRIDInfoRequest(&cal_info_req, cal_session_obj))
        {           
            CAL_MSG_L3((CORE_SEVERITY_NONE, INS_FILE_LINE, "CALCridInfoRequest", "Pendign on Semaphore %x cal req id %d", cal_session_obj->cal_session_sem, cal_session_obj->req_id));

            PendOnCalSyncSem(cal_info_req.cal_req_id);

            status = cal_session_obj->cal_status;

            PopulateCridInfo(crid_info, &cal_session_obj->cal_info_request.info_req.cmdc_req.get_crid_info_req.crid_info, status);
        }

        (void)ReleaseCalSessionObj(cal_session_obj);
    }

    CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CALCridInfoRequest","status is [%d]",status));

    return status;
}

/****************************************************************************
*
*  Function Name    :   CMDCCRIDInfoRequest
*  Description      :   Posts an event to the CAL to send the CAL Request
*  Parameters       :
*  Returns          :   OK/NOT_OK
*
*****************************************************************************/
static STATUS CMDCCRIDInfoRequest(CAL_INFO_REQ *cal_info_req, CAL_SESSION *cal_session_obj)
{
	PL_CAL_INFO_REQ pl_cal_info_req = {0};
       STATUS status = NOT_OK;
	/*Sets the Timer */
	CalSetCridInfoTimer(cal_session_obj);

	pl_cal_info_req.cal_req_id = cal_info_req->cal_req_id;

	if (OK != (status = OSQEasyPost((void *) &pl_cal_info_req,
								   sizeof(pl_cal_info_req),
								   CAL_EV_QUEUE,
								   OSGetTaskID(),
								   CAL_TASK,
								   CAL_EV_CRID_INFO_REQUEST)))
	{
		CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "CMDCCRIDInfoRequest", "OSQEasyPostFailed"));
	}

	return status;
}

/****************************************************************************
*
*  Function Name    :   CalSetCridInfoTimer
*  Description      :   Sets the timer for the Crid Info Request
*  Parameters       :
*  Returns          :  None
*
*****************************************************************************/
static void CalSetCridInfoTimer(CAL_SESSION *cal_session)
{
	Cal_SetTimer(CAL_CRID_INFO_TIMEOUT,
				 CAL_EV_CRID_INFO_REQ_TIMEOUT,
				 cal_session);
}

/****************************************************************************
*
*  Function Name    :   PopulateCalInfoReq
*  Description      :   Populates the CalInfoRequest Structure
*  Parameters       :
*  Returns          :   None
*
*****************************************************************************/
static void PopulateCalInfoReq(DVB_EVENT_REF *event_ref, CAL_INFO_REQ *cal_info_req)
{
    cal_info_req->callback = CAL_CmdcCridInfoResponseCb;
    cal_info_req->synch = TRUE;
    cal_info_req->req_type = CRID_INFO_REQ;

    (void)memcpy((void *)&(cal_info_req->info_req.cmdc_req.get_crid_info_req.event_ref),
            (void *)event_ref,
            sizeof(DVB_EVENT_REF));

}

/****************************************************************************
*
*  Function Name    :   PopulateCridInfo
*  Description      :   Populates the Crid Data Structure
*  Parameters       :
*  Returns          :   none
*
*****************************************************************************/
static void PopulateCridInfo(CRID_INFO *crid_info, CRID_INFO *cal_crid_info, STATUS status)
{
    if (OK == status)
    {
        crid_info->series_id = cal_crid_info->series_id;
        crid_info->series_exp_date = cal_crid_info->series_exp_date;
        crid_info->upid = cal_crid_info->upid;
        crid_info->upid_exp_date = cal_crid_info->upid_exp_date;
    }
}
