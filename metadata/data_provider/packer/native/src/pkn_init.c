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
*  Project Name        : Native Data Provider
*  Task/Module Name    : D Packer
*  File Name           : pkn_init.c
*  Author              : Raghu Gundurao Khatokar
*  Originated          : 16-Dec-2013
*
*  Description         : This file provides the public interfaces & enums
*                           required by the internal & external clients
*                           of data provider.
*
******************************************************************************/
#ifdef __cplusplus

    extern "C" {

#endif

/* ANSI Includes */
#include <stdio.h>
#include <string.h>

/* General Includes */
#include "type.h"

/* CMCF Includes */
#include "system_common.h"
#include "dbengine_api.h"

/* EMD Includes */
#include "pkn_log.h"
#include "dp_api.h"
#include "db_client_api.h"
#include "pkn_internal.h"
#include "pkn_query.h"

#ifdef ENABLE_RCE_SUPPORT
#include "bookmark_db.h"
#include "bookmark_pkn.h"
#endif




/* Global Diag id */
DIAG_LOG_uiSegmentId_t      g_pkn_logging_id;

/* Client handle for native code */
static DBC_CLIENT_HANDLE    f_pkn_client_handle = DP_API_INVALID_HANDLE;

static void PKN_ClientCallback(
                DBC_CLIENT_HANDLE   client_handle,
                uint32_t            event,
                void *              payload);

SYSTEM_STATUS PKN_Init(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    DBC_CLIENT_INFO     client_info;

    PKN_DECLARE_FUNCTION("PKN_Init");
    PKN_LOG_FN_ENTRY();

    client_info.callback = PKN_ClientCallback;
    client_info.db_mask = DBC_DB_SERVICE_MASK;
    sprintf((char*)&client_info.name[0], "NATIVE PACKER");
    if (!SYSTEM_STATUS_IS_OK((return_status = DIAG_LOG_Init())))
    {
        PKN_LOG_FATAL(("DIAG_LOG_Init() failed with 0x%08X", return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = DIAG_LOG_RegisterTraceSegment(
                                            (const char*)PKN_COMP_NAME,
                                            (uint32_t)strlen((const char*)PKN_COMP_NAME),
                                            NULL,
                                            &g_pkn_logging_id))))
    {
        PKN_LOG_FATAL(("DIAG_LOG_RegisterTraceSegment(Comp name: '%s') failed with 0x%08X",
            PKN_COMP_NAME, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }

#ifdef ENABLE_EMD_SUPPORT
    else if (!SYSTEM_STATUS_IS_OK(return_status = DBC_RegisterClient(
                                        &client_info,
                                        &f_pkn_client_handle)))
    {
        PKN_LOG_FATAL(("DBC_RegisterClient(Comp name: '%s') failed with 0x%08X",
            PKN_COMP_NAME, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
#endif /*End of FEATURE_EMD_SUPPORT*/

#ifdef ENABLE_RCE_SUPPORT
    else if (!SYSTEM_STATUS_IS_OK(return_status = PKNB_Init()))
    {
        PKN_LOG_FATAL(("PKNB_Init(Comp name: '%s') failed with 0x%08X",
            PKN_COMP_NAME, return_status));
        return_status = DP_API_STATUS_NOT_OK;
    }
#endif

#ifdef ENABLE_FEATURE_VOD_PHASE3
    else if (!SYSTEM_STATUS_IS_OK(return_status = DPVODDB_Init()))
    {
        PKN_LOG_FATAL(("DPVODDB_Init(Comp name: '%s') failed with 0x%08X",
            PKN_COMP_NAME, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
#ifndef ENABLE_EMD_SUPPORT
    else if (!SYSTEM_STATUS_IS_OK(return_status = DPGLOBALSEARCH_Init()))
    {
        PKN_LOG_FATAL(("DPGLOBALSEARCH_Init(Comp name: '%s') failed with 0x%08X",
            PKN_COMP_NAME, return_status));
        return_status = DP_API_STATUS_NOT_OK;
    }
#endif /* ENABLE_EMD_SUPPORT */
    else if (!SYSTEM_STATUS_IS_OK(return_status = DPMDM_Init()))
    {
        PKN_LOG_FATAL(("DPMDM_Init(Comp name: '%s') failed with 0x%08X",
            PKN_COMP_NAME, return_status));
        return_status = DP_API_STATUS_NOT_OK;
    }
#endif /* ENABLE_FEATURE_VOD_PHASE3 */

    PKN_LOG_FN_EXIT(return_status);
    return (return_status);
}

DBC_CLIENT_HANDLE PKN_GetClientHandle(void)
{
    return f_pkn_client_handle;
}

static void PKN_ClientCallback(
                DBC_CLIENT_HANDLE   client_handle,
                uint32_t            event,
                void *              payload)
{
    PKN_DECLARE_FUNCTION("PKN_ClientCallback");
    PKN_LOG_FN_ENTRY();

    switch (event)
    {
#ifndef ENABLE_FEATURE_VOD_PHASE3
#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
        case EVENT_IBSI_DB_LANG_CHANGE:
#endif
        case EVENT_DBE_DB_CLOSED:
        {
            if (!SYSTEM_STATUS_IS_OK(PKN_FreeAllEventDBStatements()))
            {
                PKN_LOG_FATAL(("PKN_ClientCallback --> PKN_FreeAllEventDBStatements failed.."));
            }
        }
            break;

        case EVENT_DBS_SDT_UPDATED:
        case EVENT_DBS_BAT_UPDATED:
        case EVENT_DBS_EITREF_UPDATED:
        case EVENT_DBS_EITSCH_UPDATED:
        {
            if (!SYSTEM_STATUS_IS_OK(PKN_ResetServiceStatements(event, payload)))
            {
                PKN_LOG_FATAL(("PKN_ClientCallback --> PKN_ResetServiceStatements failed.."));
            }
        }
            break;
#endif /* ENABLE_FEATURE_VOD_PHASE3 */

        default:
        {
            PKN_LOG_WARN(("PKN_ClientCallback --> Un handled event [%d]", event));
        }
            break;
    }


    PKN_LOG_FN_EXIT(DP_API_STATUS_OK);
}

