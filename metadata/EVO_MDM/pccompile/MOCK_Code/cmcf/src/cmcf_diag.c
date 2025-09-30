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
 * \brief Initialize all ressources needed by the client library.
 *
 * \param[in] None.
 *
 * \retval  #DIAG_LOG_STATUS_SUCCESS Nothing to be done in evolution.
 *                                   Just return success.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS DIAG_LOG_Init(void)
{
    return (DIAG_LOG_STATUS_SUCCESS);
}
/*===========================================================================*/
/**
 * \brief Destroy all ressources needed by the client library.
 *
 * \param[in] None.
 *
 * \retval  #DIAG_LOG_STATUS_SUCCESS Nothing to be done in evolution.
 *                                   Just return success.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS DIAG_LOG_Term(void)
{
    return (DIAG_LOG_STATUS_SUCCESS);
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

/*===========================================================================*/
/**
 * \brief Remove an existing segment name from the database of registered client.
 *
 * \param[in] uiSegmentId Identifier of the segment being examined obtained by
 *            DIAG_LOG_RegisterTraceSegment() call.
 *
 * \retval  #DIAG_LOG_STATUS_SUCCESS Nothing to be done in evolution.
 *                                   Just return success.
 *
 * This method unregisters a segment identifier from the client database.
 * The segment becomes unknown for the DIAG component.
 */
/*===========================================================================*/
SYSTEM_STATUS DIAG_LOG_UnregisterTraceSegment(DIAG_LOG_uiSegmentId_t uiSegmentId)
{
    (void)uiSegmentId;
    return (DIAG_LOG_STATUS_SUCCESS);
}

/*===========================================================================*/
/**
 * \brief Set bit pattern for enabled traces.
 *
 * The value in \a puiTraceBitPattern will be made up from DIAG_CMN_TRACE_X bit-values.
 *
 * \param[in] uiSegmentId		Identifier of the segment being examined obtained by DIAG_LOG_RegisterTraceSegment() call.
 * \param[in] uiTraceBitPattern		Traces to enable.
 *
 * \par Overriding trace level in configuration file
 *
 * It is possible to override trace level per segment name.
 * To override it, put this section in the configuration file <b>diag.cfg</b> :
 *
 * \code
 * [OVERRIDDEN_VALUES]
 * TRACE_LEVEL_MEMMAN = "FEW"
 * TRACE_LEVEL_FDM = "FEWIW!<>M"
 * \endcode
 *
 * The different levels available are:
 * - F Fatal
 * - E Error
 * - W warn
 * - P Parameter
 * - R Return
 * - I Information
 * - ! Event
 * - > Function entry
 * - < Function exit
 * - M Milestone
 * - ] API entry
 * - [ API exit
 * - ] CB entry
 * - [ CB exit
 *
 * \retval  #DIAG_LOG_STATUS_SUCCESS		Trace settings successfully modified.
 * \retval  #DIAG_LOG_STATUS_QUERY_FAILURE	Client not found into database (e.g. invalid identifier).
 *
 */
/*===========================================================================*/
SYSTEM_STATUS DIAG_LOG_SetTraceSettings(DIAG_LOG_uiSegmentId_t uiSegmentId,
                                          uint32_t uiTraceBitPattern)
{
    (void)uiSegmentId;
    (void)uiTraceBitPattern;
    return (DIAG_LOG_STATUS_SUCCESS);
}

/*===========================================================================*/
/**
 * \brief	Format trace string to print optional informations (thread identifier, source line number...) about a component.
 *		The expanded string is in the trace header fragment.
 *
 * \param[in] uiSegmentId	Identifier of the segment being examined obtained by DIAG_LOG_RegisterTraceSegment() call.
 * \param[in] pProcessName	Name of the current process (used to distinguish traces from a same component in several processes : i.e. "MW", "SCD", "SC"...).
 * \param[in] pModuleName	Module/class of a component (i.e : API, SYS, MGR...).
 * \param[in] pFormat		String format
 *
 * \retval  #DIAG_LOG_STATUS_SUCCESS		The string pattern is valid and will be used to format traces.
 * \retval  #DIAG_LOG_STATUS_PARAM_FAILURE        One or more parameter(s) is(are) invalid (e.g. NULL-pointer).
 *
 * \par About the trace format
 *
 * The string format uses the following key to (optionally) display component information:
 *	- %m	: file name 			(string is truncated after 32 characters),
 *	- %f	: function name			(string is truncated after 32 characters),
 *	- %p	: process identifier	(hexadecimal format),
 *	- %P	: print process name	(string is truncated to 16 chars)
 *	- %t	: thread identifier		(hexadecimal format),
 *	- %T	: thread name		    (string, available only when thread is created using SYSTEMUTIL),
 *	- %l	: source line number	(decimal number),
 *	- %%	: print '%' character.
 *
 * The following string format :
 *	- "%P %p" becomes "P:SCD P:0x12345678",
 *	- "%P,%p" becomes "P:SCD,P:0x12345678",
 *	- "%P %p %t %f@%m@%l" becomes "P:SCD p:0x12345678 t:0xDEADBEEF F:foobar.c@M:COMP_API_MyFunc@L:124".
 *
 * \code
 * DIAG_LOG_uiSegmentId_t mySegmentId;
 * [...]
 * DIAG_LOG_RegisterTraceSegment("COMP", 4, , NULL, &mySegmentId);
 * DIAG_LOG_FormatTraceSegment(mySegmentId, "SCD", "API", "%p %t %m %f@%l"); // Full debug
 * DIAG_LOG_FormatTraceSegment(mySegmentId, "SCD", "API", ""); // No extra information, only segment name & timestamp will be displayed
 * [...]
 * \endcode
 *
 * \par Overriding trace format for all segments
 *
 * It is possible to override trace format for all components and thus have a more coherent trace output.
 * To override it, put this section in the configuration file <b>diag.cfg</b> :
 *
 * \code
 * [OVERRIDDEN_VALUES]
 * TRACE_FORMAT_FOR_ALL=" %p %t %P %T %m %f %l "
 * \endcode
 *
 * \return DIAG_LOG_STATUS_SUCCESS	Optional header trace format successfully set.
 */
/*===========================================================================*/
SYSTEM_STATUS DIAG_LOG_FormatTraceSegment(DIAG_LOG_uiSegmentId_t uiSegmentId,
                                            const char *pProcessName,
                                            const char *pModuleName,
                                            const char *pFormat)
{
    (void)uiSegmentId;
    (void)pProcessName;
    (void)pModuleName;
    (void)pFormat;
    return (DIAG_LOG_STATUS_SUCCESS);
}

