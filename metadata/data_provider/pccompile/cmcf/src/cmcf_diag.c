/*****************************************************************************
* Copyright (c) NDS Limited 2005
*
* P R O P R I E T A R Y  & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with NDS Limited.
* Use of this material without an express licence from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
* Project Name     : MH Core
* Task/Module Name : Common Middleware Components Framework.
* File Name        : cmcf_diag.c
* Author           : SriLakshmiKanthi.S
* Originated       :
*
* Description      : Diagnostics
*                    Enable traces, traces are output into standard output or
*                    routed via the Controller.
*
*
******************************************************************************/
/* ANSI includes */
#include <stdio.h>
#include <stdint.h>
#include <stdarg.h>
#include "stdbool.h"

/* Intermodule includes */
#include "diag_log.h"

/* Intramodule includes */
#include "coredbg.h"

/*!< \brief buffer to store trace information */
char log_buffer[DIAG_CMN_USERMSG_STRLEN]={0};

/*===========================================================================*/
/**
 * \brief  Store user trace buffer into internal buffer.
 * \param[in]   traceBuffer   user trace buffer.
 * \param[out]  pointer to buffer containing trace info.
 */
/*===========================================================================*/
char* __ExpandLog(const char * traceBuffer, ...)
{

    /* Expand log buffer */
    if (traceBuffer == NULL)
    {
        (void) snprintf(log_buffer, DIAG_CMN_USERMSG_STRLEN, "<null>");
    }
    else
    {
        va_list l;
        va_start(l, traceBuffer);
        (void) vsnprintf(log_buffer, DIAG_CMN_USERMSG_STRLEN, traceBuffer, l);
        va_end(l);
    }
    return (log_buffer);
}

/*===========================================================================*/
/**
 * \brief   Add a segment name into the database of registered clients and returns a trace segment identifier <b>SegmentId</b>.
 *
 * \param[in]   pSegmentName    Pointer to a string containing the segment name.
 * \param[in]   uiSegmentLength Length of the string in bytes, not including the null terminator.(zero can be passed for evolution)
 * \param[in]   ptRPCTable   NULL (not yet implemented).
 * \param[out]  SegmentId   Segment identifier returned .
 *
 * \retval  #DIAG_LOG_STATUS_SUCCESS        A new trace segment have been registered. The client is able to output traces.
 * \retval  #DIAG_LOG_STATUS_FAILURE        Registration failed.
 * \pre
 * Segment does not exist.
 * \post Segment is added to the list of available tracing regions.
 *
 * This method registers a name with the Diagnostics Library that is used to output trace. It returns
 * a handle ( <b>SegmentId</b> )that will be used to configure and output the traces.
 * All the traces output with a segment id will  be printed using the segment name associated with its identifier.
 */
/*===========================================================================*/
SYSTEM_STATUS DIAG_LOG_RegisterTraceSegment (
                            const char * pSegmentName,
                            uint32_t uiSegmentLength,
                            DIAG_CMN_tRPCTable_t * ptRPCTable,
                            DIAG_LOG_uiSegmentId_t * SegmentId )
{
    SYSTEM_STATUS status = DIAG_LOG_STATUS_FAILURE;

     /* For MISRA compliance */
    (void)uiSegmentLength;
    (void)ptRPCTable;

    status = APIRegisterCompXDebug (
                            pSegmentName,
                           (UBYTE *)SegmentId, true,
                           CORE_NORMAL_DBG,
                           NULL,
                           NULL);

    /* In release mode APIRegisterCompXDebug returns ILLEGAL_FEATURE . */
    if((status == OK)||(status == ILLEGAL_FEATURE))
    {
        status = DIAG_LOG_STATUS_SUCCESS;
    }
    else
    {
        status = DIAG_LOG_STATUS_FAILURE;
    }

    return(status);
}

SYSTEM_STATUS DIAG_LOG_Init(void)
{
    return (DIAG_LOG_STATUS_SUCCESS);
}

SYSTEM_STATUS DIAG_LOG_Term(void)
{
    return (DIAG_LOG_STATUS_SUCCESS);
}


