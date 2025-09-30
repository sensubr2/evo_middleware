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
*  Task/Module Name  : DBO_HEP
*  File Name         : dbo_hep_if.c
*  Author            : Amit Katyal
*  Originated        :
*
*  Description       : This is the interface to OD-Manager to initialize and use the functionality
*                      exposed from HEP-Plugin
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -----------------------  --------------------------------
*
******************************************************************************/
/**
* include files
*/
#include "type.h"
/* API40 Includes */
#include "apitype.h"
#include "memcfg.h"
#include "locator.h"
#include "gsa.h"
#include "gs_common.h"
#include "diag_log.h"
#include "sqlite3.h"
#include "dp_api.h"
#include "systemitc_common.h"
#include "systemitc_api.h"
/* HEPC include */
#include "cmdc_hep_api.h"
#include "cmdc_hep_api_common.h"
#include "dbo_hep_log.h"
#include "dp_db_search.h"
#include "dp_db_planner.h"
#include "dbo_plugin_if.h"
#include "dbo_search.h"
#include "dbo_hep_search_handler.h"
#include "dbo_hep_if.h"


/* hep context handle */
extern SYSTEMITC_API_QUEUE g_dbo_hep_queue_handle;

/* global variable */
DBO_PLUGIN_CLASS g_dbo_plugin_class_hep = {&g_dbo_hep_queue_handle,
                                           DBO_HEP_StartSearch,
                                           DBO_HEP_RetrieveSearchResults,
                                           DBO_HEP_DestroySearchRequest,
                                           NULL,
                                           NULL,
                                           NULL
                                          };
/**
 * Function implementations
 */
/*******************************************************************************
 *
 *  Function Name : DBO_HEP_Init
 *  Description   : This function initializes DBO-HEP component.
 *  Parameters    :
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if component initialized successfully.
 *                  DP_API_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_HEP_Init(void)
{
    SYSTEM_STATUS   ret_status = DP_API_STATUS_OK;
    
    DBO_HEP_DECLARE_FUNCTION(__FUNCTION__);
	DBO_HEP_LOG_FN_ENTRY();

    DBO_HEP_RegisterWithDiag();

    ret_status = CreateDBOHEPEventQueue();
    if (DP_API_STATUS_OK == ret_status)
    {
        ret_status = CreateDBOHEPTask();
        if (DP_API_STATUS_OK != ret_status)
        {
            DBO_HEP_LOG_FATAL(("CreateDBOHEPTask : Failed"));
            DestroyDBOHEPEventQueue();
            DBO_HEP_UnregisterWithDiag();
        }
    }
    else
    {
        DBO_HEP_LOG_FATAL(("CreateDBOHEPEventQueue : Failed"));
        DBO_HEP_UnregisterWithDiag();
    }
    DBO_HEP_LOG_FN_EXIT(ret_status);
   
    return ret_status;
}