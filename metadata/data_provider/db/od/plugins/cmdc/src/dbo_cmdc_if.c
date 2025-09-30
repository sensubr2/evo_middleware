/*******************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/
/*! \file dbo_cmdc_if.c
 *  \brief Interfaces exposed from CMDC-Plugin to On-Demand Manager module.
 *
 *  This is the interface to OD-Manager to initialize and use the functionality
 *  exposed from CMDC-Plugin.
 *  \author Nagarjuna Emani
 *
 */
/**
* include files
*/
#include "type.h"
#include "system_common.h"
#include "ucos.h"
#include "xtvtypes.h"
#include "device.h"

/* API40 Includes */
#include "apitype.h"
#include "memcfg.h"
#include "locator.h"
#include "gsa.h"
#include "gs_common.h"
#include "diag_log.h"
#include "cmdc_api_pb.h"
#include "apidbm.h"
#include "apicdb.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apisvm.h"
#include "api_ffs.h"

#include "sqlite3.h"
#include "cdbconfig.h"
#include "cdbcomn.h"


#include "dp_api.h"
#include "dp_db_search.h"
#include "dp_db_event.h"
#include "dbo_cmdc_log.h"
#include "systemitc_common.h"
#include "systemitc_api.h"
#include "dp_db_planner.h"
#include "dbo_plugin_if.h"
#include "dbo_search.h"
#include "dbo_cmdc_task.h"
#include "dbo_cmdc_search.h"
#include "dbo_cmdc_grid_list.h"
#include "dbo_cmdc_db.h"
#include "dbo_cmdc_if.h"
#include "pkn_query.h"

#include "device.h"
#include "apisvm.h"


#include "locator.h"
#include "service_common.h"

#include "db_client_api.h"
#include "appbase.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "service_api.h"
#include "blocked.h"
#include "client_cfg.h"
#include "appbase.h"
#include "transportstream.h"
#include "onsim.h"
#include "favourites.h"
#include "dvbsim.h"
#include "storage.h"
#include "autofav.h"
#include "profile.h"
#include "servicequery.h"
#include "dbutil.h"


/**
 * Global variables
 */
DBO_PLUGIN_CLASS g_dbo_plugin_class_cmdc = {&g_dbo_cmdc_queue_handle,
                                            DBO_CMDC_ProcessCreateSearchRequest,
                                            DBO_CMDC_ProcessPerformSearchRequest,
                                            DBO_CMDC_ProcessDestroySearchRequest,
                                            DBO_CMDC_ProcessStartAutocompleteRequest,
                                            DBO_CMDC_ProcessStopAutocompleteRequest,
                                            DBO_CMDC_ProcessDestroyAutocompleteRequest
                                            };


/**
 * Function implementations
 */
/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_Init
 *  Description   : This function initializes DBO-CMDC component. First this
 *                  creates an ITC queue and then a task which operates on
 *                  this ITC queue.
 *  Parameters    :
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if component initialized succesfully.
 *                  DP_API_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_CMDC_Init(void)
{
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;

    DBO_CMDC_DECLARE_FUNCTION(("DBO_CMDC_Init"));

    DBO_CMDC_RegisterWithDiag();

    ret_status = CreateDBOCMDCEventQueue();
    if(DP_API_STATUS_OK == ret_status)
    {
        ret_status = CreateDBOCMDCTask();
        if(DP_API_STATUS_OK != ret_status)
        {
            DBO_CMDC_LOG_FATAL(("CreateDBOCMDCTask : Failed"));
            DestroyDBOCMDCEventQueue();
            DBO_CMDC_UnregisterWithDiag();
        }
    }
    else
    {
        DBO_CMDC_LOG_FATAL(("CreateDBOCMDCEventQueue : Failed"));
        DBO_CMDC_UnregisterWithDiag();
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}

