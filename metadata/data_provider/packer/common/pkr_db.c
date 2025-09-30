/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Data Provider
*  Task/Module Name    : D Packer
*  File Name           : pkr_db.c
*  Author              : Mazahir Andaleeb
*  Originated          : 04-August-2015
*
*  Description         : This module will be responsible for registering with EMD
*                        exposing db handles to be used by other urility modules
*                        (service / event etc).
*
******************************************************************************/
#ifdef __cplusplus

    extern "C" {

#endif

/* ANSI Includes */
#include <stdio.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"

/* API includes */
#include "apitype.h"
#include "locator.h"
#include "apisienq.h"

/* CMCF Includes */
#include "system_common.h"

/* Intramodule includes */
#include "db_client_api.h"
#include "dp_api.h"
#include "dp_log.h"
#include "dpp_event_api.h"
#include "pkr_db.h"


#define DP_PKR_COMP_NAME "DPP PKR"

static DBC_CLIENT_HANDLE f_dppe_client_handle = DP_API_INVALID_HANDLE;

static void ProcessClientCallback(DBC_CLIENT_HANDLE handle, ULONG event, void *payload);

SYSTEM_STATUS PKR_DB_Init(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    DBC_CLIENT_INFO     client_info = {{0}};

    DP_DECLARE_FUNCTION("PKR_DB_Init");
    DP_LOG_FN_ENTRY();

    client_info.callback = (DBC_CallbackFunction)ProcessClientCallback;
    sprintf((char*)&client_info.name[0], DP_PKR_COMP_NAME);

    if (!SYSTEM_STATUS_IS_OK(return_status = DBC_RegisterClient(
                                        &client_info,
                                        &f_dppe_client_handle)))
    {
        DP_LOG_FATAL(("DBC_RegisterClient(Comp name: '%s') failed with 0x%08X",
            DP_PKR_COMP_NAME, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }

    DP_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS PKR_DB_Term( void )
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DP_DECLARE_FUNCTION("PKR_DB_Term");
    DP_LOG_FN_ENTRY();

    if (DP_API_STATUS_NOT_OK ==
        (status = DBC_DeRegisterClient(f_dppe_client_handle)))
    {
        DP_LOG_ERROR(("DBC_DeRegisterClient Failed.."));
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

DBC_CLIENT_HANDLE PKR_DB_GetDBHandle( void )
{
    return f_dppe_client_handle;
}


/*****************************************************************************
* Function Name : ProcessClientCallback
* Description   : Processes callback events from event DB
* Parameters    : DBC_CLIENT_HANDLE , event, payload
* Returns       : none
*****************************************************************************/
static void ProcessClientCallback(DBC_CLIENT_HANDLE handle, ULONG event, void *payload)
{
    DP_DECLARE_FUNCTION("ProcessClientCallback");
    DP_LOG_FN_ENTRY();

    switch(event)
    {
        case EVENT_DBE_DB_OPENED:
            DP_LOG_INFO1(("EVENT_DBE_OPENED NOTIFICATION"));
            break;
#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
        case EVENT_IBSI_DB_LANG_CHANGE:
#endif
        case EVENT_DBE_DB_CLOSED:
            DP_LOG_INFO1(("EVENT_DBE_DB_CLOSED NOTIFICATION"));
            if (!SYSTEM_STATUS_IS_OK(DPPEvent_FreeAllPreparedStatements()))
            {
                DP_LOG_FATAL(("DPPEvent_FreeAllPreparedStatements failed.."));
            }
            break;

        default:
            DP_LOG_INFO1(("OTHER NOTIFICATION : [%lu]", event));
            break;
    }

    DP_LOG_FN_EXIT(DP_API_STATUS_OK);
}

#ifdef __cplusplus

}

#endif
