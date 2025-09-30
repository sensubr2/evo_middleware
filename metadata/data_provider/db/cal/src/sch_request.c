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
*  Author           : Rohit Ballurgi
*  Originated       : 28/6/2011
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

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

#include "device.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apirtc.h"

/* Intermodule includes */
#ifdef IP_CMDC_SI_CLIENT 
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#endif /* IP_CMDC_SI_CLIENT */
#include "coretask.h"

#include "rtc.h"
#include "coredbg.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "enqutils.h"
#include "oob.h"
#include "cal_sienq.h"

#include "dp_common.h"

#ifdef IP_CMDC_SI_CLIENT 
/* Intramodule includes */
#include "cal_cmdc_common_pb.h"
#include "cal.h"

/* Function declaration */
static STATUS CmdcInbandScheduleRequest(CAL_INFO_REQ *cal_info_req) ;
static void InbandRequest_SetCalInfoReq(CAL_EVENT_INFO_REQ *cal_ev_info_req, CAL_INFO_REQ *cal_info_req);
static void InbandRequest_SetServiceRef(CAL_EVENT_INFO_REQ *cal_ev_info_req,
                                        CAL_INFO_REQ *cal_info_req);
static STATUS PostInbandRequest(PL_CAL_INFO_REQ *payload, UBYTE payloadSize, CAL_SESSION *calSessionObj);




/******************************************************************************
 *
 *  Function Name : InbandScheduleRequest
 *
 *  Description   : Requests eit from cmdc server which will be cached
 *
 *  Params        : [IN] USHORT bouquet_id, 
 *                  [IN] ULONG window_start_time,
 *                  [IN] ULONG window_end_time,
 *                  [IN] const ULONG *cmdc_service_id,
 *                  [IN] USHORT num_of_Service
 *  Changes       : none
 *  Returns       : STATUS OK      success
 *                         NOT_OK  failure
 *
 ******************************************************************************/
STATUS InbandScheduleRequest(CAL_EVENT_INFO_REQ *cal_ev_info_req)
{
    STATUS ret_status= OK;
    CAL_INFO_REQ cal_info_req;
    
    ClearCalInfoReq(&cal_info_req);
	
    InbandRequest_SetCalInfoReq(cal_ev_info_req, &cal_info_req) ;
    
    /* Send service list request to CMDC */
    if(OK != CmdcInbandScheduleRequest(&cal_info_req))
    {
        ret_status = NOT_OK;

        CAL_MSG((CORE_SEVERITY_CRITICAL,
                  INS_FILE_LINE,
                  "InbandScheduleRequest",
                  "CmdcInfoRequest failed"));
    }

    return ret_status;
}


/****************************************************************************
*
*  Function Name:  InbandRequest_SetCalInfoReq   
*  Description   : Set CAL_INFO_REQ for inbnad request
*  Parameters    :
*  Returns       : none
*    
*****************************************************************************/
static void InbandRequest_SetCalInfoReq(CAL_EVENT_INFO_REQ *cal_ev_info_req, CAL_INFO_REQ *cal_info_req)
{
    /* Set request type, ULive01721935 */
    cal_info_req->req_type = INBAND_REQ;
    
    cal_info_req->callback = CAL_CmdcInbandResponseCb;
    cal_info_req->synch = FALSE;

    /* Window size */
    cal_info_req->info_req.cmdc_req.get_inband_sch_req.window_start = cal_ev_info_req->window_start_time;
    cal_info_req->info_req.cmdc_req.get_inband_sch_req.window_end = cal_ev_info_req->window_end_time;

    /* Number of requesting services */
    cal_info_req->info_req.cmdc_req.get_inband_sch_req.num_of_service = cal_ev_info_req->num_of_services;

    CAL_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"InbandRequest_SetCaInfoReq",
             "window_start_time %u window_end_time %u num_of_Service %u",
             cal_info_req->info_req.cmdc_req.get_inband_sch_req.window_start,
             cal_info_req->info_req.cmdc_req.get_inband_sch_req.window_end,
             cal_info_req->info_req.cmdc_req.get_inband_sch_req.num_of_service));

    /* CQ 1490697 - Change interpretation of CMDC service id from Int to string */
    /* Requesting service references */
    InbandRequest_SetServiceRef(cal_ev_info_req, cal_info_req) ;
}


/****************************************************************************
*
*  Function Name:  InbandRequest_SetCmdcServiceId   
*  Description   : Set CMDC service id for services for which inband is to be acquired
*  Parameters    :
*  Returns       : none
*    
*****************************************************************************/
static void InbandRequest_SetServiceRef(CAL_EVENT_INFO_REQ *cal_ev_info_req,
                                                    CAL_INFO_REQ *cal_info_req)
{
    /* CQ 1490697 - Change interpretation of CMDC service id from Int to string */
    CopyServiceRefFromSourceToDest(&(cal_info_req->info_req.cmdc_req.get_inband_sch_req.service_ref),
                                     &(cal_ev_info_req->service_ref),
                                     cal_ev_info_req->num_of_services);
}


/****************************************************************************
*
*  Function Name:  CmdcInbandScheduleRequest   
*  Description   : Make request for inband schedule
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
static STATUS CmdcInbandScheduleRequest(CAL_INFO_REQ *cal_info_req)
{
    CAL_SESSION *calSessionObj = NULL;
    PL_CAL_INFO_REQ pl_cal_info_req;
    STATUS retStatus = NOT_OK;
    
    /* Create CAL session */
    if(OK == (retStatus = RequestCalSessionObj(cal_info_req,
                                                   &calSessionObj)))                                                 
    {
        pl_cal_info_req.cal_req_id = cal_info_req->cal_req_id;

        CAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CmdcInbandScheduleRequest","Cal Request Id is %d",cal_info_req->cal_req_id));
	 
        retStatus = PostInbandRequest(&pl_cal_info_req, sizeof(pl_cal_info_req), calSessionObj);
    }
    else
    {
        CAL_MSG((CORE_SEVERITY_CRITICAL,
                  INS_FILE_LINE,
                  "CmdcInbandScheduleRequest",
                  "CAL Session Request Failed"));
    }

    return retStatus;
}


/****************************************************************************
*
*  Function Name:  PostInbandRequest   
*  Description   : Post inband schedule request to CAL task
*  Parameters    :
*  Returns       : OK/NOT_OK
*    
*****************************************************************************/
static STATUS PostInbandRequest(PL_CAL_INFO_REQ *payload, UBYTE payloadSize, CAL_SESSION *calSessionObj)
{
    STATUS retStatus = NOT_OK;
    
    if(OK != (retStatus = OSQEasyPost((void *)payload,
                                         payloadSize,
                                         CAL_EV_QUEUE,
                                         OSGetTaskID(),
                                         CAL_TASK,
                                         CAL_EV_SCH_INBAND_REQUEST)))
    {
        CAL_MSG((CORE_SEVERITY_CRITICAL,
              INS_FILE_LINE,
              "PostInbandRequest",
              "OSQEasyPost Failed"));

        /* Release session sem and session object */
        (void)ReleaseCalSessionObj(calSessionObj);              
    }

    return retStatus ;
}


#endif /* IP_CMDC_SI_CLIENT */


