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
*  Task/Module Name : RAL
*  File Name        : ral_service_list.c
*  Author           : Logeshkumar D
*  Originated       : 07/02/2017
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
#ifdef IP_REF_SI_CLIENT
/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "system_common.h"

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"

/* API includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "xtvtypes.h"
#include "ucos.h"

#include "apitype.h"
#include "apirtc.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisvm.h"
#include "apievent.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apidld.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "dp_common.h"
#include "apixdbg.h"
#include "api_cmm.h"
#include "locator.h"
#include "service_common.h"
#include "content_util.h"
/* Intermodule includes */
#include "cmi_cmm.h"
#include "coretask.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "coredbg.h"
#include "rtc.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "coresock.h"
#include "coreid.h"
#include "enqutils.h"
#include "nwplbsi.h"
#include "mem_obj.h"
#include "crcommon.h"
#include "svmdiags.h"

#include "dp_common.h"
#include "db_client_api.h"
#include "service_internal.h"
#include "event_internal.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include <systemutil_thread.h>
#include <systemstring.h>

/* Intramodule includes */
#include "ref_client_api.h"
#include "ral.h"

#include "dp_api.h"
#include "service_api.h"
#include "dp_internal.h"
#include "service_db_cfg.h"
#include "service_cfg.h"
#include "service_internal.h"
#include "service_db.h"

/***************************/
/*  Macro defines  */
/***************************/

#define MIN(a,b) (a)<(b)?(a):(b)

/******************************************************************************
 *
 *  Function Name : RAL_ServiceListRequest
 *  Description   : Passes service list request to RAL
 *
 *  Params        : [IN] none
 *  Changes       : none
 *  Returns       : STATUS OK     success
 *                         NOT_OK failure
 *
 ******************************************************************************/
void RAL_ServiceListRequest(RAL_REQ_TYPE ral_request_type)
{
    RAL_INFO_REQ ral_info_req;

    ClearRalInfoReq(&ral_info_req);

    ral_info_req.is_synch_req = FALSE;

    /* Set RAL request type */
    ral_info_req.req_type = ral_request_type;

    /* Register callback to be called from REF */
    ral_info_req.callback = RAL_RefServiceListResponseCb;

    ral_info_req.ral_get_service_list_req.last_acq_serv_index = 0;
    ral_info_req.ral_get_service_list_req.num_services_request = (USHORT)MIN(MAX_REF_NUM_SERVICES_SUPPORTED,RAL_MAX_NUMBER_OF_SERVICES); /* when configured < max_ref_supported */
    ral_info_req.ral_get_service_list_req.str_locator = NULL;

    /* Send service list request to REF */
    if(OK != RefServiceListRequest(&ral_info_req))
    {
        RAL_MSG((CORE_SEVERITY_CRITICAL,
                  INS_FILE_LINE,
                  "RAL_ServiceListRequest",
                  "RefInfoRequest failed"));
    }

	return;
}

/******************************************************************************
 *
 *  Function Name : Ral_ResetServiceList
 *  Description   : When servicelist update is received, service list structure
 *                  has to be reset
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void Ral_ResetServiceList(void)
{
    /* TODO: Needs to remove all services */
}

/******************************************************************************
 *
 *  Function Name : RAL_ServicelistTimedout
 *  Description   : Called on service list timeout, passes timeout event to app
 *
 *  Params        : [IN] USHORT bouquet_id
 *  Changes       : none
 *  Returns       : STATUS OK
 *
 ******************************************************************************/
STATUS RAL_ServicelistTimedout(USHORT bouquet_id)
{
    STATUS ret_status = NOT_OK;
    DBS_PL_APP_SVC_LIST_STATUS  svc_list_status = {0};
    SYSTEM_STATUS               system_status = DP_API_STATUS_NOT_OK;

    RAL_MSG((CORE_SEVERITY_NONE,
             INS_FILE_LINE,
             "RAL_ServicelistTimedout",
             "Service list: NIT and BAT timed out bouquet_id %u",
             bouquet_id));

    svc_list_status.bouquet_id = bouquet_id;
    svc_list_status.list_size = 0;
    svc_list_status.serv_list_acq_status = SERVICE_LIST_ACQ_STATUS_TIMEOUT;
    if(!SYSTEM_STATUS_IS_OK(system_status = DBC_NotifyClient(
                                                DP_API_INVALID_HANDLE,
                                                EVENT_DBS_SVC_LIST_STATUS,
                                                (void *)&svc_list_status)))
    {
    }
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : Ral_GetServiceInfo
 *  Description   : Gets the service info from DB
 *  Parameters    : [IN]  const SERVICE_REF *service_ref
 *                  [OUT] SERV_INFO *service_info
 *  Changes       :
 *  Returns       : status    OK
 *                            NOT_OK
 *                            ILLEGAL_PARAMETER
 *
 ******************************************************************************/
STATUS Ral_GetServiceInfo(const SERVICE_REF *service_ref, SERV_INFO *service_info)
{
    STATUS              ret_status = NOT_OK;
    DBS_SERVICE_INFO    svc_info = {{0}, 0};
    DBS_GET_SERVICE_INFO_FILTER filter = {{0},};

    filter.fetch_type_mask = SERVICE_FETCH_MASK_TRIPLET;
    filter.serv_ref = *service_ref;
    if (DP_API_STATUS_OK == DBS_DB_GetServiceInfo(&filter, &svc_info))
    {
        service_info->eitsc_flag = ((svc_info.system_flags & BIT_EIT_SCH_AVAIL)>0?1:0);
        service_info->eitpf_flag = ((svc_info.system_flags & BIT_EIT_PF_AVAIL)>0?1:0);
        service_info->free_ca_mode = ((svc_info.system_flags & BIT_FREE_CA_MODE)>0?1:0);
        service_info->running_status = ((svc_info.system_flags & BIT_RUNNING_STATUS)>>3);

        ret_status = OK;
    }
    return ret_status;
}

#endif /* IP_REF_SI_CLIENT */

