/*!******************************************************************************
*  Copyright (c) NDS Limited 2011-2012
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name         : RMD
*  Task/Module Name     : MDA interface to internal CMDC agent
*  File Name            : rmd_mda_pvr.c
*  Author               : Sirajbabu S
*  Originated           :
*  Description          : This file will have all the internal RMD implementation
*                         for Local PVR Agent - Request and Retrieval of data
*                         for metadata object and other metadata properties.
*
*******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830*/
/* Std includes */
/* Std includes */
#include "type.h"

#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <nds/xstd.h>
#include <semaphore.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apirtc.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apicontext.h"
#include "content_util.h"
#include "service_common.h"

#include "memcfg.h"

#include "system_common.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "appevent.h"
#include "applog.h"

#include "dp_api.h"
#include "db_client_api.h"
#include "dp_internal.h"
#include "dp_db_planner.h"
#include "pvr_internal.h"
#include "pvr_db.h"
#include "pvrqueryutil.h"
#include "pkr_task.h"
#include "dp_event.h"
#include "dp_mdm.h"
#include "pvrquery.h"
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"

#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"

#include "dp_mdm_internal.h"
#include "rmd_mda_interface.h"
#include "rmd_mda_cmdc.h"
#include "diag_log.h"
#include "rmd_log.h"
#include "rmd_mda_pvr.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830*/


DP_RMD_STATUS RMD_MDA_PVR_DestroyRequest(
                                    DP_RMD_REQUEST_INFO_NODE *  request_node)
{
    DP_RMD_STATUS       return_status   = DP_RMD_STATUS_NOT_OK;
    DP_PKR_PAYLOAD      pvr_req_payload = {0};
    SYSTEM_STATUS       int_status = SYSTEM_STATUS_NOT_OK;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    if(NULL != request_node)
    {
        return_status = DP_RMD_STATUS_OK;

        pvr_req_payload.caller_handler = MDM_PKR_Handler;
        pvr_req_payload.request_param = request_node;
        pvr_req_payload.response_param = NULL;

        RMD_LOG_INFO1(("Message posted to PVR task to destroy request_handle:0x%X",
                                                            request_node->request_handle));

        /* Handle the request in DP context */
        if (!SYSTEM_STATUS_IS_OK(int_status = DP_PostEventToDPTask(DP_EVENT_MDM_DESTROY,
                                                  (const void *)&pvr_req_payload,
                                                  sizeof(DP_PKR_PAYLOAD))))
        {
            RMD_LOG_ERROR(("DP_PostEventToDPTask() failed, int_status = 0x%08X", int_status));
        }
    }

    RMD_LOG_FN_EXIT(return_status);
    return return_status;
}


