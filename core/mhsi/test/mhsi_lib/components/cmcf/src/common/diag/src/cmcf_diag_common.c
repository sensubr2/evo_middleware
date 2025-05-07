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
* File Name        : cmcf_diag_common.c
* Author           : Devendar R
* Originated       : 17th May 2013
*
* Description      : Diagnostics
*                    Enable traces, traces are output into standard output or
*                    routed via the Controller.
*
*
******************************************************************************/
/* ANSI includes */
/*lint -e129 -e745 -e578 -e10 -e101 -e132 */
#include <stdio.h>
#include <stdint.h>
#include <stdarg.h>
#include "stdbool.h"
#include "type.h"
/*lint +e129 +e745 +e578 +e10 +e101 +e132 */

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intramodule includes */
#include "systemconfig.h"
#include "diag_log.h"

/* Intermodule includes */
#include "coredbg.h"

#include "cmcf_diag_internal.h"

#if defined(CMCF_ENABLE_XDEBUG_SUPPORT) || defined(DEBUG_STRINGS_TO_RS232)
/*#######################################*
 *#######       Defines     *############*
 *#######################################*/

/*! \brief get component Index of segment in global diag segment list */
#define CMCF_DIAG_GET_COMPONENT_INDEX(segment_id)   ((segment_id & 0x0000FF00U) >> CMCF_DIAG_BITS_IN_BYTE)

/*! \brief get component ID of segment in global diag segment list */
#define CMCF_DIAG_GET_COMPONENT_ID(segment_id)      (segment_id & 0x000000FFU)

/*! \brief set component ID of segment in global diag segment list */
#define CMCF_DIAG_SET_COMPONENT_ID(diag_component_index, component_id_value)      (f_diag_segment_info[diag_component_index].component_id = component_id_value)

/*! \brief set trace level of segment in global diag segment list */
#define CMCF_DIAG_SET_TRACE_LEVEL(diag_component_index, trace_level)        (f_diag_segment_info[diag_component_index].trace_levels = trace_level)

/*#######################################*
 *#######        Global Varibale     *############*
 *#######################################*/
uint8_t g_diag_init_counter = 0U;

/*#######################################*
 *#######   Static Variables    *########*
 *#######################################*/
/*!< \brief diag segment info of all components */
static DIAG_LOG_tSegment_t f_diag_segment_info[CMCF_DIAG_LOG_MAX_COMPONENTS];

/*!< \brief buffer to store trace information */
static char f_log_buffer[DIAG_CMN_USERMSG_STRLEN] = {0};

#ifndef ENABLE_MULTI_PROCESS_SUPPORT
extern SYSTEMCONFIG_HANDLE g_diag_cfg_handle;
#endif /* ENABLE_MULTI_PROCESS_SUPPORT */
/******************************************************************************
 *  Function Name : __ExpandLog
 *****************************************************************************/
 /*!
 *  \brief         Store user trace buffer into internal buffer.
 *
 *  param[in]      traceBuffer   user trace buffer.
 *
 *  \return        pointer to buffer containing trace info.
 *
 *****************************************************************************/
char* __ExpandLog(const char * traceBuffer, ...)
{

    /* Expand log buffer */
    if (traceBuffer == NULL)
    {
        (void) snprintf(f_log_buffer, DIAG_CMN_USERMSG_STRLEN, "<null>");
    }
    else
    {
        va_list l;
        va_start(l, traceBuffer);
        (void) vsnprintf(f_log_buffer, DIAG_CMN_USERMSG_STRLEN, traceBuffer, l);
        va_end(l);
    }
    return (f_log_buffer);
}

/******************************************************************************
 *  Function Name : CMCF_DiagLogGetSegmentById
 *****************************************************************************/
 /*!
 *  \brief         Get Segment by Id and return the index of the segment
 *
 *  param[in]      component_id - Identifier of the segment being examined
 *                      obtained by DIAG_LOG_RegisterTraceSegment() call.
 *  param[out]     diag_comp_index - component id matched index in global list
 *
 *  \return        Returns NULL or matched diag segment
 *
 *****************************************************************************/
DIAG_LOG_tSegment_t* CMCF_DiagLogGetSegmentById(uint8_t component_id, uint8_t *diag_comp_index)
{
    DIAG_LOG_tSegment_t* diag_segment = NULL;
    uint8_t              diag_component_index;

    for(diag_component_index = 0U; diag_component_index < CMCF_DIAG_LOG_MAX_COMPONENTS; diag_component_index++)
    {
        if(f_diag_segment_info[diag_component_index].component_id == component_id)
        {
            diag_segment = &(f_diag_segment_info[diag_component_index]);
            *diag_comp_index   = diag_component_index;
            break;
        }
    }

    return diag_segment;
}

/******************************************************************************
 *  Function Name : CMCF_DiagReset
 *****************************************************************************/
 /*!
 *  \brief         Reset the internal structures to default
 *
 *****************************************************************************/
void CMCF_DiagReset(void)
{
    uint8_t diag_component_index;

    for(diag_component_index = 0U; diag_component_index < CMCF_DIAG_LOG_MAX_COMPONENTS; diag_component_index++)
    {
        /* Initialize to invalid component ID */
        CMCF_DIAG_SET_COMPONENT_ID(diag_component_index, INVALID_COMP_ID);
        /* Initialize to default trace level to o/p all debugs */
        CMCF_DIAG_SET_TRACE_LEVEL(diag_component_index, DIAG_LOG_DEFAULT_TRACE_LEVEL);
    }

    g_diag_init_counter++;
}

/******************************************************************************
 *  Function Name : DIAG_LOG_Term
 *****************************************************************************/
 /*!
 *  \brief         Destroy all ressources needed by the client library
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMSTRING_STATUS_OK Nothing to be done in evolution.
 *
 *****************************************************************************/
SYSTEM_STATUS DIAG_LOG_Term(void)
{
    g_diag_init_counter--;
    if(0U == g_diag_init_counter)
    {
#ifndef ENABLE_MULTI_PROCESS_SUPPORT
        /* Need not worry on return status of close and term */
        (void)SYSTEMCONFIG_CloseFile(g_diag_cfg_handle);
        (void)SYSTEMCONFIG_Term();
#endif /* ENABLE_MULTI_PROCESS_SUPPORT */
        CMCF_DiagReset();
    }

    return (DIAG_LOG_STATUS_SUCCESS);
}

/******************************************************************************
 *  Function Name : DIAG_LOG_UnregisterTraceSegment
 *****************************************************************************/
 /*!
 *  \brief         Remove an existing segment name from the database of registered client.
 *
 * \param[In]      uiSegmentId - Identifier of the segment being examined obtained by
 *                      DIAG_LOG_RegisterTraceSegment() call.
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                      DIAG_LOG_STATUS_SUCCESS - no action take in evolution to
 *                      get failure
 *
 *****************************************************************************/
SYSTEM_STATUS DIAG_LOG_UnregisterTraceSegment(DIAG_LOG_uiSegmentId_t uiSegmentId)
{
    uint8_t diag_component_index = (uint8_t)CMCF_DIAG_GET_COMPONENT_INDEX(uiSegmentId);

    if(CMCF_DIAG_LOG_MAX_COMPONENTS > diag_component_index)
    {
        /* Initialize to invalid component ID */
        CMCF_DIAG_SET_COMPONENT_ID(diag_component_index, INVALID_COMP_ID);
        /* Initialize to default trace level to o/p all debugs */
        CMCF_DIAG_SET_TRACE_LEVEL(diag_component_index, DIAG_LOG_DEFAULT_TRACE_LEVEL);
    }

    return (DIAG_LOG_STATUS_SUCCESS);
}

/******************************************************************************
 *  Function Name : DIAG_LOG_SetTraceSettings
 *****************************************************************************/
 /*!
 *  \brief         Set bit pattern for enabled traces.
 *
 * \param[in]      uiSegmentId - Identifier of the segment being examined
 *                      obtained by DIAG_LOG_RegisterTraceSegment() call.
 * \param[in]      uiTraceBitPattern - Traces to enable.
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                      DIAG_LOG_STATUS_SUCCESS - Trace settings successfully
 *                          modified.
 *                      DIAG_LOG_STATUS_QUERY_FAILURE - Client not found into
 *                          database (e.g. invalid identifier).
 *
 *****************************************************************************/
SYSTEM_STATUS DIAG_LOG_SetTraceSettings(DIAG_LOG_uiSegmentId_t uiSegmentId,
                                          uint32_t uiTraceBitPattern)
{
    SYSTEM_STATUS        return_status = DIAG_LOG_STATUS_FAILURE;
    uint8_t              diag_comp_index;
    DIAG_LOG_tSegment_t* diag_segment = NULL;
    uint8_t              component_id = (uint8_t)CMCF_DIAG_GET_COMPONENT_ID(uiSegmentId);

    diag_segment = CMCF_DiagLogGetSegmentById(component_id, &diag_comp_index);

    if (NULL != diag_segment)
    {
        diag_segment->trace_levels = uiTraceBitPattern;
        return_status = DIAG_LOG_STATUS_SUCCESS;
    }

    return return_status;
}

/******************************************************************************
 *  Function Name : DIAG_LOG_FormatTraceSegment
 *****************************************************************************/
 /*!
 *  \brief         Format trace string to print optional informations (thread
 *                      identifier, source line number...) about a component.
 *                      The expanded string is in the trace header fragment.
 *
 * \param[in]      uiSegmentId - Identifier of the segment being examined
 *                      obtained by DIAG_LOG_RegisterTraceSegment() call.
 * \param[in]      pProcessName - Name of the current process (used to
 *                      distinguish traces from a same component in several
 *                      processes : i.e. "MW", "SCD", "SC"...).
 * \param[in]      pModuleName - Module/class of a component
 *                      (i.e : API, SYS, MGR...).
 * \param[in]      pFormat - String format
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                      DIAG_LOG_STATUS_SUCCESS - Nothing for Evolution,
 *                          so success
 *
 *****************************************************************************/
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

/******************************************************************************
 *  Function Name : DIAG_LOG_ValidTrace
 *****************************************************************************/
 /*!
 *  \brief         Find out whether the level if set for this component or not
 *
 * \param[in]      uiSegmentId - Segment identifier.
 * \param[in]      eLevel - Trace level.
 *
 *  \return        Returns the status of the request as bool.
 *                      true - if valid trace is found
 *                      false - if valid trace is not found
 *
 *****************************************************************************/
bool DIAG_LOG_ValidTrace( DIAG_LOG_uiSegmentId_t uiSegmentId,
                          DIAG_CMN_eTraceLevel_t eLevel)
{
    /* Check and see that it is still within the right range */
    /* and then check that the trace pattern is enabled */
    /* Check independently the grouping and the detail levels */

    DIAG_LOG_tSegment_t *diag_segment = NULL;
    uint32_t             trace_levels;
    uint8_t              diag_comp_index;
    uint8_t              component_id = (uint8_t)CMCF_DIAG_GET_COMPONENT_ID(uiSegmentId);
    bool                 segment_found = false;

    /* Retrieve the index of the segment in the registry array */
    diag_segment = CMCF_DiagLogGetSegmentById(component_id, &diag_comp_index);

    if(diag_segment != NULL)
    {
        trace_levels = diag_segment->trace_levels;

        /* Check trace levels */
        if((trace_levels & (uint32_t)eLevel))
        {
            segment_found = true;
        }
    }

    return (segment_found);
}

/******************************************************************************
 *  Function Name : DIAG_LOG_FormatAndLogTraceBuffer
 *****************************************************************************/
 /*!
 *  \brief         Output trace buffer.
 *
 *  \param[in]      uiSegmentId - Segment identifier.
 *  \param[in]      pFileName - Source file name.
 *  \param[in]      pFunction - Current function.
 *  \param[in]      uiLine - Current line in the source file.
 *  \param[in]      eTraceLevel - Trace level.
 *  \param[in]      uiBufferIndex - Buffer index returns by
 *                  DIAG_LOG_GetExpandedTraceBufferIdx().
 *
 *  \return        Nothing to be done in evolution.
 *
 *****************************************************************************/
void DIAG_LOG_FormatAndLogTraceBuffer( uint32_t uiSegmentId, char *pFilename,
                                       char *pFunction, uint32_t uiLine,
                                       DIAG_CMN_eTraceLevel_t eTraceLevel,
                                       uint32_t uiBufferIdx)
{
    (void)uiSegmentId;
    (void)pFilename;
    (void)pFunction;
    (void)uiLine;
    (void)eTraceLevel;
    (void)uiBufferIdx;
}

/******************************************************************************
 *  Function Name : DIAG_LOG_FormatAndLogTraceBuffer
 *****************************************************************************/
 /*!
 *  \brief         Output trace buffer.
 *
 *  \param[in]     puiTraceBuffer - String format as printf() function.
 *
 *  \return        DIAG_LOG_STATUS_SUCCESS Nothing to be done in evolution.
 *                                   Just return success.
 *
 *****************************************************************************/
uint32_t DIAG_LOG_GetExpandedTraceBufferIdx(const char *puiTraceFmtBuffer, ...)
{
    (void)puiTraceFmtBuffer;

    return (DIAG_LOG_STATUS_SUCCESS);
}

#else


/******************************************************************************
 *  Function Name : DIAG_LOG_Term
 *****************************************************************************/
 /*!
 *  \brief         Destroy all ressources needed by the client library
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMSTRING_STATUS_OK Nothing to be done in evolution.
 *
 *****************************************************************************/
SYSTEM_STATUS DIAG_LOG_Term(void)
{
    return (DIAG_LOG_STATUS_SUCCESS);
}

/******************************************************************************
 *  Function Name : DIAG_LOG_UnregisterTraceSegment
 *****************************************************************************/
 /*!
 *  \brief         Remove an existing segment name from the database of registered client.
 *
 * \param[In]      uiSegmentId - Identifier of the segment being examined obtained by
 *                      DIAG_LOG_RegisterTraceSegment() call.
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                      DIAG_LOG_STATUS_SUCCESS - no action take in evolution to
 *                      get failure
 *
 *****************************************************************************/
SYSTEM_STATUS DIAG_LOG_UnregisterTraceSegment(DIAG_LOG_uiSegmentId_t uiSegmentId)
{
    (void)uiSegmentId;
    return (DIAG_LOG_STATUS_SUCCESS);
}

/******************************************************************************
 *  Function Name : DIAG_LOG_SetTraceSettings
 *****************************************************************************/
 /*!
 *  \brief         Set bit pattern for enabled traces.
 *
 * \param[in]      uiSegmentId - Identifier of the segment being examined
 *                      obtained by DIAG_LOG_RegisterTraceSegment() call.
 * \param[in]      uiTraceBitPattern - Traces to enable.
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                      DIAG_LOG_STATUS_SUCCESS - Trace settings successfully
 *                          modified.
 *                      DIAG_LOG_STATUS_QUERY_FAILURE - Client not found into
 *                          database (e.g. invalid identifier).
 *
 *****************************************************************************/
SYSTEM_STATUS DIAG_LOG_SetTraceSettings(DIAG_LOG_uiSegmentId_t uiSegmentId,
                                          uint32_t uiTraceBitPattern)
{
    (void)uiSegmentId;
    (void)uiTraceBitPattern;
    return (DIAG_LOG_STATUS_SUCCESS);
}

/******************************************************************************
 *  Function Name : DIAG_LOG_FormatTraceSegment
 *****************************************************************************/
 /*!
 *  \brief         Format trace string to print optional informations (thread
 *                      identifier, source line number...) about a component.
 *                      The expanded string is in the trace header fragment.
 *
 * \param[in]      uiSegmentId - Identifier of the segment being examined
 *                      obtained by DIAG_LOG_RegisterTraceSegment() call.
 * \param[in]      pProcessName - Name of the current process (used to
 *                      distinguish traces from a same component in several
 *                      processes : i.e. "MW", "SCD", "SC"...).
 * \param[in]      pModuleName - Module/class of a component
 *                      (i.e : API, SYS, MGR...).
 * \param[in]      pFormat - String format
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                      DIAG_LOG_STATUS_SUCCESS - Nothing for Evolution,
 *                          so success
 *
 *****************************************************************************/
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

/******************************************************************************
 *  Function Name : DIAG_LOG_ValidTrace
 *****************************************************************************/
 /*!
 *  \brief         Find out whether the level if set for this component or not
 *
 * \param[in]      uiSegmentId - Segment identifier.
 * \param[in]      eLevel - Trace level.
 *
 *  \return        Returns the status of the request as bool.
 *                      true - if valid trace is found
 *                      false - if valid trace is not found
 *
 *****************************************************************************/
bool DIAG_LOG_ValidTrace( DIAG_LOG_uiSegmentId_t uiSegmentId,
                          DIAG_CMN_eTraceLevel_t eLevel)
{
    (void)uiSegmentId;
    (void)eLevel;
    return (false);
}

/******************************************************************************
 *  Function Name : DIAG_LOG_FormatAndLogTraceBuffer
 *****************************************************************************/
 /*!
 *  \brief         Output trace buffer.
 *
 *  \param[in]      uiSegmentId - Segment identifier.
 *  \param[in]      pFileName - Source file name.
 *  \param[in]      pFunction - Current function.
 *  \param[in]      uiLine - Current line in the source file.
 *  \param[in]      eTraceLevel - Trace level.
 *  \param[in]      uiBufferIndex - Buffer index returns by
 *                  DIAG_LOG_GetExpandedTraceBufferIdx().
 *
 *  \return        Nothing to be done in evolution.
 *
 *****************************************************************************/
void DIAG_LOG_FormatAndLogTraceBuffer( uint32_t uiSegmentId, char *pFilename,
                                       char *pFunction, uint32_t uiLine,
                                       DIAG_CMN_eTraceLevel_t eTraceLevel,
                                       uint32_t uiBufferIdx)
{
    (void)uiSegmentId;
    (void)pFilename;
    (void)pFunction;
    (void)uiLine;
    (void)eTraceLevel;
    (void)uiBufferIdx;
}

/******************************************************************************
 *  Function Name : DIAG_LOG_FormatAndLogTraceBuffer
 *****************************************************************************/
 /*!
 *  \brief         Output trace buffer.
 *
 *  \param[in]     puiTraceBuffer - String format as printf() function.
 *
 *  \return        DIAG_LOG_STATUS_SUCCESS Nothing to be done in evolution.
 *                                   Just return success.
 *
 *****************************************************************************/
uint32_t DIAG_LOG_GetExpandedTraceBufferIdx(const char *puiTraceFmtBuffer, ...)
{
    (void)puiTraceFmtBuffer;

    return (DIAG_LOG_STATUS_SUCCESS);
}

/******************************************************************************
 *  Function Name : __ExpandLog
 *****************************************************************************/
 /*!
 *  \brief         Store user trace buffer into internal buffer.
 *
 *  param[in]      traceBuffer   user trace buffer.
 *
 *  \return        pointer to buffer containing trace info.
 *
 *****************************************************************************/
char* __ExpandLog(const char * traceBuffer, ...)
{
    return (NULL);
}

#endif /*! (CMCF_ENABLE_XDEBUG_SUPPORT) || (DEBUG_STRINGS_TO_RS232) */


