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
*  Task/Module Name    : DP API
*  File Name           : dp_api.c
*  Author              : Naveen N
*  Originated          : 07-Apr-2015
*
*  Description         : This file provides the interfaces for initialization/
*                        termination of data provider module
*
******************************************************************************/

/* ANSI Includes */
#include <stdio.h>
#include <time.h>

/* System Includes */
#include "type.h"
#include "apitype.h"

/* CMCF Includes */
#include "system_common.h"
#include "systemstring.h"

/* Threadpool Includes */
#include "threadpool_api.h"

/* DP Includes */
#include "dp_api.h"
#include "dp_log.h"
#include "dp_cfg.h"
#include "dpa_json.h"

/* Global Diag log ID */
DIAG_LOG_uiSegmentId_t g_dp_logging_id;
BOOLEAN g_is_dp_initialized = FALSE;

extern int OS_GetClockTime(ULONG *ulSecs, ULONG *ulNSecs);

/******************************************************************************
 *  Function Name : DP_API_Init
 *****************************************************************************/
 /*!
 *  \brief          This function provides an interface to the client to
 *                  start the initialization of the Data Provider Agent.
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            None.
 *
 *  \post           Data Provider is initialized.
 *
 *****************************************************************************/
SYSTEM_STATUS DP_API_Init(void)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;

    DP_DECLARE_FUNCTION (("DP_API_Init"));
    DP_LOG_FN_ENTRY();

    do
    {
        if (!SYSTEM_STATUS_IS_OK((return_status = DIAG_LOG_Init())))
        {
            /*
             * Can't use diag here, as diag init might have failed.
             * THIS ERROR IS NEVER EXPECTED.
             */
            printf("\nDIAG_LOG_Init() failed with 0x%08X\n", return_status);
            break;
        }

        if (!SYSTEM_STATUS_IS_OK((return_status = DIAG_LOG_RegisterTraceSegment(
                                            (const char*)DP_COMP_NAME,
                                            (uint32_t)strlen((const char*)DP_COMP_NAME),
                                            NULL,
                                            &g_dp_logging_id))))
        {
            printf("\nDIAG_LOG_RegisterTraceSegment(Comp name: '%s') failed with 0x%08X\n",
                        DP_COMP_NAME, return_status);
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(return_status = SYSTEMSTRING_Init()))
        {
            DP_LOG_FATAL(("SYSTEMSTRING_Init() failed with status: 0x%08X", return_status));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(return_status = DPA_JSON_Init()))
        {
            DP_LOG_FATAL(("DPA_JSON_Init() failed with status: 0x%08X", return_status));
            break;
        }

        g_is_dp_initialized = TRUE;

    } while (0);

    DP_LOG_FN_EXIT(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : DP_API_Term
 *****************************************************************************/
 /*!
 *  \brief          An interface to terminate DP interface. Once all the
 *                  interface are terminated, DP shall destroy all the
 *                  system resources.
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_INITIALIZED - Is DP was not initialized.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            Data Provider is initialized.
 *
 *  \post           Data Provider is uninitialized.
 *
 *****************************************************************************/
SYSTEM_STATUS DP_API_Term(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    DP_DECLARE_FUNCTION (("DP_API_Term"));
    DP_LOG_FN_ENTRY();

    do
    {
        if (!SYSTEM_STATUS_IS_OK(return_status = DPA_JSON_Term()))
        {
            DP_LOG_FATAL(("DPA_JSON_Term() failed with status: 0x%08X", return_status));
            break;
        }
    } while(0);

    DP_LOG_FN_EXIT(return_status);
    return (return_status);
}

uint32_t DP_API_GetMilliSeconds(void)
{
    uint32_t    milli_seconds = 0;
    uint32_t    ul_secs, ul_nsecs;
    int32_t     retval;

    DP_DECLARE_FUNCTION (("DP_API_GetMilliSeconds"));
    DP_LOG_FN_ENTRY();

    retval = OS_GetClockTime((ULONG*)&ul_secs, (ULONG*)&ul_nsecs);
    if (retval != -1)
    {
         milli_seconds  = ul_secs * 1000;
         milli_seconds += (ul_nsecs / 1000000);
    }
    else
    {
        DP_LOG_ERROR(("OS_GetClockTime() failed with errno = %d \n", retval));
    }

    DP_LOG_FN_EXIT(DP_API_STATUS_OK);
    return (milli_seconds);
}

