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
*  Originated       : 8/5/2012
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
#ifdef CAL_CONFIG_DOC_SUPPORT
/* General includes */
#include "type.h"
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
#include "coredbg.h"
#include "database.h"
#include "systemlocator.h"
#include "systemstring.h"
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "system_common.h"
#include "cmdc_api_common.h"
#include "rtc.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#include "coretask.h"

/*Intramodule Includes*/
#include "cal_cmdc_common_pb.h"
#include "cal.h"

#ifdef IP_CMDC_SI_CLIENT
/* CQ1266623 */
extern OS_EVENT *CAL_EV_QUEUE;

static STATUS CmdcConfigDocRequest(CAL_INFO_REQ *cal_info_req);

/*
static STATUS CmdcConfigDocRequest(CAL_INFO_REQ *cal_info_req, 
                                     MEMORY_TAG  cal_info_resp_tag,
                                     BOOLEAN oob);
*/

STATUS CAL_ConfigDocRequest(void)
{
    CAL_INFO_REQ cal_info_req = {0};
    STATUS status;

    cal_info_req.synch = FALSE;

    /* Set request type, ULive01721935*/
    cal_info_req.req_type = CONFIG_DOC_REQ;


    /*Callback function to be called on getting the response from CMDC server */
    cal_info_req.callback = CAL_CmdcConfigDocResponseCb;

    status = CmdcConfigDocRequest(&cal_info_req);

    return status;
}

static STATUS CmdcConfigDocRequest(CAL_INFO_REQ *cal_info_req)
{
    CAL_SESSION *cal_session_obj = NULL;
    PL_CAL_INFO_REQ pl_cal_info_req;
    STATUS status = NOT_OK;
    if (OK  == RequestCalSessionObj(cal_info_req, 
                           &cal_session_obj))
                           
    {
        pl_cal_info_req.cal_req_id = cal_info_req->cal_req_id;

        if ( OK != (status = OSQEasyPost((void *) &pl_cal_info_req, 
                                sizeof(pl_cal_info_req), 
                                CAL_EV_QUEUE, 
                                OSGetTaskID(), 
                                CAL_TASK, 
                                CAL_EV_CONFIG_DOC_REQUEST)))
        {
            status = ReleaseCalSessionObj(cal_session_obj);
            CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CmdcConfigDocRequest","OSQEasyPost failed"));
        }
    }
    else
    {
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CmdcConfigDocRequest","RequestCalSessionObj Failed" ));
    }
    return status;  
}
#endif /*IP_CMDC_SI_CLIENT*/

#endif /* CAL_CONFIG_DOC_SUPPORT*/
