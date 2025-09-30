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
*  File Name         : dbo_pps_log.c
*  Author            : Dilip K
*  Originated        :
*
*  Description       : DIAG module for DBO PPS Component
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -----------------------  --------------------------------
*
******************************************************************************/
#include "type.h"
#include "system_common.h"
#include "dp_api.h"
#include "diag_log.h"
#include "dbo_pps_log.h"

/**
 * local defines
 */
#define DBO_PPS_COMP_NAME          ("DBO_PPS")
#define DBO_PPS_COMP_NAME_LEN      (strlen(DBO_PPS_COMP_NAME))

/**
 * variables exposed out-side
 */
DIAG_LOG_uiSegmentId_t g_dbo_pps_logging_id = DIAG_LOG_INVALID_SEGMENTID;

/*******************************************************************************
 *
 *  Function Name : DBO_PPS_RegisterWithDiag
 *  Description   : This function initializes DIAG module, and registers DBO
 *                  PPS module as one component to DIAG.
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if registeration with DIAG succesful.
 *                  DP_API_STATUS_NOT_OK - incase of failure.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_PPS_RegisterWithDiag(void)
{
    SYSTEM_STATUS   diag_status = DIAG_LOG_STATUS_FAILURE;
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;

    diag_status = DIAG_LOG_Init();
    if (DIAG_LOG_STATUS_SUCCESS == diag_status)
    {
        diag_status = DIAG_LOG_RegisterTraceSegment(DBO_PPS_COMP_NAME,
                                                    DBO_PPS_COMP_NAME_LEN,
                                                    NULL,
                                                    &g_dbo_pps_logging_id);
        if (DIAG_LOG_STATUS_SUCCESS == diag_status)
        {
            ret_status = DP_API_STATUS_OK;
        }
        else
        {
            DIAG_LOG_Term();
        }
    }

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : DBO_PPS_UnregisterWithDiag
 *  Description   : This function deregisters DBO PPS module from DIAG, and
 *                  terminates the DIAG module interface.
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if deregisteration with DIAG succesful.
 *                  DP_API_STATUS_NOT_OK - incase of failure.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_PPS_UnregisterWithDiag(void)
{
    SYSTEM_STATUS   diag_status = DIAG_LOG_STATUS_FAILURE;
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;

    if (DIAG_LOG_INVALID_SEGMENTID != g_dbo_pps_logging_id)
    {
        diag_status = DIAG_LOG_UnregisterTraceSegment(g_dbo_pps_logging_id);
        if (DIAG_LOG_STATUS_SUCCESS == diag_status)
        {
            g_dbo_pps_logging_id = DIAG_LOG_INVALID_SEGMENTID;
            diag_status = DIAG_LOG_Term();
            if (DIAG_LOG_STATUS_SUCCESS == diag_status)
            {
                ret_status = DP_API_STATUS_OK;
            }
        }
    }

    return ret_status;
}

