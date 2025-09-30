/*****************************************************************************
*  Copyright (c) 2015  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : DBO_PPS
*  File Name         : dbo_pps_if.c
*  Author            : Dilip K
*  Originated        :
*
*  Description       : This is the interface to OD-Manager to initialize and use the functionality
*                      exposed from PPS-Plugin
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -----------------------  --------------------------------
*
******************************************************************************/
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
#include "cdbcomn.h"
#include "cdbconfig.h"

#include "systemitc_common.h"
#include "systemitc_api.h"

#include "dp_api.h"
#include "dp_db_search.h"
#include "dp_db_planner.h"
#include "dbo_plugin_if.h"

#include "dp_db_planner.h"
#include "dbo_plugin_if.h"
#include "dbo_search.h"
#include "dbo_pps_task.h"
#include "dbo_pps_if.h"
#include "dbo_pps_log.h"
#include "pkn_query.h"

/**
 * Global variables
 */
/*This structure contains handlers corresponding to PPS Plugin to be invoked by OD Manager during search*/
DBO_PLUGIN_CLASS g_dbo_plugin_class_pps =  {&g_dbo_pps_queue_handle,
                                            DBO_PPS_ProcessCreateSearchRequest,
                                            DBO_PPS_ProcessPerformSearchRequest,
                                            DBO_PPS_ProcessDestroySearchRequest,
                                            NULL,
                                            NULL,
                                            NULL
                                            };

/**
 * Function implementations
 */
/*******************************************************************************
 *
 *  Function Name : DBO_PPS_Init
 *  Description   : This function initializes DBO-PPS component. First this
 *                  creates an ITC queue and then a task which operates on
 *                  this ITC queue.
 *  Parameters    :
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if component initialized succesfully.
 *                  DP_API_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_PPS_Init(void)
{
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;

    DBO_PPS_DECLARE_FUNCTION(("DBO_PPS_Init"));

    DBO_PPS_RegisterWithDiag();

    ret_status = CreateDBOPPSEventQueue();
    if (DP_API_STATUS_OK == ret_status)
    {
        ret_status = CreateDBOPPSTask();
        if (DP_API_STATUS_OK != ret_status)
        {
            DBO_PPS_LOG_FATAL(("CreateDBOPPSTask : Failed"));
            DestroyDBOPPSEventQueue();
            DBO_PPS_UnregisterWithDiag();
        }
    }
    else
    {
        DBO_PPS_LOG_FATAL(("CreateDBOPPSEventQueue : Failed"));
        DBO_PPS_UnregisterWithDiag();
    }

    DBO_PPS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

