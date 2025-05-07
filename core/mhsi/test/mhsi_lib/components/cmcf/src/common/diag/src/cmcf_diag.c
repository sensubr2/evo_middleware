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
* Author           : Sairam G
* Originated       : 5th Dec 2012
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

extern uint8_t g_diag_init_counter ;

/*#######################################*
 *#######   Global Functions Definitions   *########*
 *#######################################*/

#if defined(CMCF_ENABLE_XDEBUG_SUPPORT) || defined(DEBUG_STRINGS_TO_RS232)
#define DIAG_LOG_CFG_TRACE_BUFFER_LENGTH (30U)

#define DIAG_LOG_CFG_FILE_NAME "diag.cfg"

#define DIAG_LOG_CFG_TRACE_INFO "TRACE_INFO"

SYSTEMCONFIG_HANDLE g_diag_cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;

static void DIAG_LOG_GetTraceLevelFromConfig(const char *comp_name, uint32_t *trace_level);

/******************************************************************************
 *  Function Name : DIAG_LOG_Init
 *****************************************************************************/
 /*!
 *  \brief         Initialize all ressources needed by the client library.
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMSTRING_STATUS_OK Nothing to be done in evolution.
 *
 *****************************************************************************/
SYSTEM_STATUS DIAG_LOG_Init(void)
{
    if(0U == g_diag_init_counter)
    {
        if (SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_Init()))
        {
            SYSTEMCONFIG_OpenFile(DIAG_LOG_CFG_FILE_NAME, &g_diag_cfg_handle);
        }
        CMCF_DiagReset();
    }
    g_diag_init_counter++;

    return (DIAG_LOG_STATUS_SUCCESS);
}

/******************************************************************************
 *  Function Name : DIAG_LOG_RegisterTraceSegment
 *****************************************************************************/
 /*!
 *  \brief         Register segment usig segemnt name provided and return
 *                      segment id
 *
 * \param[in]      pSegmentName - Pointer to a string containing the segment name.
 * \param[in]      uiSegmentLength - Length of the string in bytes, not
 *                      including the null terminator.(zero can be passed for
 *                      evolution)
 * \param[in]      ptRPCTable - NULL (not yet implemented).
 * \param[out]     SegmentId - Segment identifier returned .
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                      DIAG_LOG_STATUS_SUCCESS - A new trace segment have been
 *                          registered. The client is able to output traces.
 *                      DIAG_LOG_STATUS_FAILURE        Registration failed.
 *
 *****************************************************************************/
SYSTEM_STATUS DIAG_LOG_RegisterTraceSegment(const char *pSegmentName,
                                            uint32_t uiSegmentLength,
                                            DIAG_CMN_tRPCTable_t * ptRPCTable,
                                            DIAG_LOG_uiSegmentId_t * puiSegmentId)
{
    SYSTEM_STATUS        return_status = DIAG_LOG_STATUS_FAILURE;
    DIAG_LOG_tSegment_t* diag_segment = NULL;
    DIAG_LOG_tSegment_t* diag_segment_existing = NULL;
    uint32_t             trace_level = DIAG_LOG_DEFAULT_TRACE_LEVEL;
    uint8_t              diag_comp_index = 0U;
    STATUS               status = OK;
    UBYTE                component_id = INVALID_COMP_ID;
    bool                 flag = false;

     /* For MISRA compliance */
    (void)uiSegmentLength;
    (void)ptRPCTable;
    do
    {
        if ((pSegmentName == NULL) || (puiSegmentId == NULL))
        {
#ifdef CDI
            printf("Invalid parameters pSegmentName 0x%X puiSegmentId 0x%X\n", pSegmentName, puiSegmentId);
#endif
            break;
        }

        /* Get a Free segment */
        diag_segment = CMCF_DiagLogGetSegmentById((uint8_t)component_id, &diag_comp_index);

        if (diag_segment == NULL)
        {
#ifdef CDI
            printf("WARNING: No more segment available with DIAG %u: Increase at project Level\n", diag_comp_index);
#endif
            break;
        }

#if defined CORE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT 
        status = APIRegisterCompXDebug(
                               pSegmentName,
                               &component_id,
                               false,
                               CORE_NORMAL_DBG,
                               NULL,
                               NULL); 
#else
        status = APIRegisterCompXDebug(
                               pSegmentName,
                               &component_id,
                               true,
                               CORE_NORMAL_DBG,
                               NULL,
                               NULL); 
#endif

        if(OK == status)
        {
            diag_segment_existing = CMCF_DiagLogGetSegmentById((uint8_t)component_id, &diag_comp_index);

            if(NULL == diag_segment_existing)
            {
                diag_segment->component_id = component_id;
#ifdef CDI
                printf("DIAG Segment %s is registered with component ID 0x%X for First Time diag_comp_index 0x%X\n", pSegmentName, component_id, diag_comp_index);
#endif
            }
            else
            {
#ifdef CDI
                printf("Warning: DIAG Segment %s is registered with component ID 0x%X Again diag_comp_index 0x%X\n", pSegmentName, component_id, diag_comp_index);
#endif
            }
            /* Unique Segment Id is returned as
             *
             *-----------------------------------------------------------*
             *31                            16              8           0*
             *              Unused          *  Array Index  *   Comp Id  */
            *puiSegmentId   = (DIAG_LOG_uiSegmentId_t)((diag_comp_index << CMCF_DIAG_BITS_IN_BYTE) | component_id);
#ifdef CDI
            printf("DIAG Segment %s is registered with component ID 0x%X\n", pSegmentName, *puiSegmentId);
#endif
            DIAG_LOG_GetTraceLevelFromConfig(pSegmentName, &trace_level);
            DIAG_LOG_SetTraceSettings(*puiSegmentId, trace_level);

#ifdef CDI
            printf("DIAG Segment %s is set with Level 0x%X\n", pSegmentName, trace_level);
#endif

            return_status   = DIAG_LOG_STATUS_SUCCESS;
        }
        else
        {
#ifdef CDI
            printf("DIAG Segment %s registeration failed %u\n", pSegmentName, status);
#endif
        }
    }while(flag);

    return return_status;
}

static void DIAG_LOG_GetTraceLevelFromConfig(const char *comp_name, uint32_t *trace_level)
{
    SYSTEM_STATUS status = SYSTEMCONFIG_STATUS_NOT_OK;
    char trace_buffer[DIAG_LOG_CFG_TRACE_BUFFER_LENGTH] = {0};
    char trace_buffer_len = DIAG_LOG_CFG_TRACE_BUFFER_LENGTH;
    char ch;
    uint8_t trace_bufer_indx = 0;

#ifdef CDI
    printf("DIAG: DIAG_LOG_GetTraceLevelFromConfig Entry %s\n", comp_name);
#endif

    if(SYSTEMCONFIG_HANDLE_INVALID != g_diag_cfg_handle)
    {
        status = SYSTEMCONFIG_GetStringValue(g_diag_cfg_handle,
                                             DIAG_LOG_CFG_TRACE_INFO,
                                             comp_name,
                                             &trace_buffer_len,
                                             trace_buffer);

#ifdef CDI
        printf("DIAG: %s Trace Buffer is %s trace_buffer_len %u\n", comp_name, trace_buffer, trace_buffer_len);
#endif

        if(SYSTEM_STATUS_IS_OK(status))
        {
            *trace_level = 0;

            while((ch = trace_buffer[trace_bufer_indx]) && (trace_bufer_indx < trace_buffer_len))
            {
#ifdef CDI
                printf("DIAG: ch %c\n", ch);
#endif
                switch(ch)
                {
                    case ',':
                    {
                        /* Ignore */
                        /* This is not added to default because unnecessarly error will be printed */
                    }
                    break;

                    case 'f':
                    case 'F':
                    {
                        *trace_level |= DIAG_CMN_TRACE_FATAL;
                    }
                    break;

                    case 'e':
                    case 'E':
                    {
                        *trace_level |= DIAG_CMN_TRACE_ERROR;
                    }
                    break;

                    case 'i':
                    case 'I':
                    {
                        *trace_level |= DIAG_CMN_TRACE_INFO;
                    }
                    break;

                    case '{':
                    {
                        *trace_level |= DIAG_CMN_TRACE_FN_ENTRY;
                    }
                    break;

                    case '}':
                    {
                        *trace_level |= DIAG_CMN_TRACE_FN_EXIT;
                    }
                    break;

                    case '-':
                    {
                        *trace_level |= DIAG_CMN_TRACE_EVENT;
                    }
                    break;

                    case 'p':
                    case 'P':
                    {
                        *trace_level |= DIAG_CMN_TRACE_PARAMS;
                    }
                    break;

                    case 'r':
                    case 'R':
                    {
                        *trace_level |= DIAG_CMN_TRACE_RETURN;
                    }
                    break;

                    case 'w':
                    case 'W':
                    {
                        *trace_level |= DIAG_CMN_TRACE_WARN;
                    }
                    break;

                    case 'a':
                    case 'A':
                    {
                        *trace_level |= DIAG_CMN_TRACE_ASSERT;
                    }
                    break;

                    case 'm':
                    case 'M':
                    {
                        *trace_level |= DIAG_CMN_TRACE_MILESTONE;
                    }
                    break;

                    case '[':
                    {
                        *trace_level |= DIAG_CMN_TRACE_API_ENTRY;
                    }
                    break;

                    case ']':
                    {
                        *trace_level |= DIAG_CMN_TRACE_API_EXIT;
                    }
                    break;

                    case '(':
                    {
                        *trace_level |= DIAG_CMN_TRACE_CB_ENTRY;
                    }
                    break;

                    case ')':
                    {
                        *trace_level |= DIAG_CMN_TRACE_CB_EXIT;
                    }
                    break;

                    default:
                    {
#ifdef CDI
                        printf("DIAG: This Level not defined in DIAG %u\n", (int)ch);
#endif
                    }
                    break;
                }
#ifdef CDI
                printf("DIAG: %s Current Level Set is %u\n", comp_name, *trace_level);
#endif
                trace_bufer_indx++;
            }
#ifdef CDI
            printf("DIAG: %s Trace Buffer is %s Level %u\n", comp_name, trace_buffer, *trace_level);
#endif
        }
        else
        {
#ifdef CDI
            printf("DIAG: %s is not defined in diag.cfg\n", comp_name);
#endif
        }
    }
    else
    {
#ifdef CDI
        printf("DIAG: *************** Diag handle is invalid ***********************************************\n");
#endif
    }

#ifdef CDI
    printf("DIAG: DIAG_LOG_GetTraceLevelFromConfig Exit %s\n", comp_name);
#endif
}

#ifdef TEST_CODE
/* The below is test code, can be enabled when any problem is seen */
DIAG_LOG_uiSegmentId_t g_gsr_comp_id;

void TestDiag(void)
{
    DIAG_DECLARE_FUNCTION(("TestDiag"));
    /* DIAG Initialization */
    if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_Init() )
    {
        /* no other way to print this error: may be a problem in HDI */
#ifdef CDI
        printf("DIAG_LOG_Init():Failed \n");
#endif
    }
    else if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_RegisterTraceSegment(
                                                "GSR",
                                                (uint32_t)(strlen("GSR")),
                                                ( DIAG_CMN_tRPCTable_t *) NULL,
                                                &g_gsr_comp_id ))
    {
        /* no other way to print this error: may be a problem in HDI */
#ifdef CDI
        printf("DIAG_LOG_RegistereTraceSegment(): GSR Failed \n");
#endif
    }
    else
    {
        DIAG_LOG_FATAL(g_gsr_comp_id, ("FATAL Comes"));
        DIAG_LOG_ERROR(g_gsr_comp_id, ("ERROR Comes"));
        DIAG_LOG_WARN(g_gsr_comp_id, ("WARN Comes"));
        DIAG_LOG_INFO(g_gsr_comp_id, ("INFO Comes"));
        DIAG_LOG_MIL(g_gsr_comp_id, ("MIL Comes"));
        DIAG_LOG_EVENT(g_gsr_comp_id, ("EVENT Comes"));
        DIAG_LOG_FN_ENTRY(g_gsr_comp_id);
        DIAG_LOG_FN_EXIT(g_gsr_comp_id, 0);
        DIAG_LOG_PARAMS(g_gsr_comp_id, ("PARAMS Comes"));
        DIAG_LOG_RETURN(g_gsr_comp_id, ("RETURN Comes"));
        DIAG_LOG_API_ENTRY(g_gsr_comp_id);
        DIAG_LOG_API_EXIT(g_gsr_comp_id, 0);
        DIAG_LOG_CB_ENTRY(g_gsr_comp_id);
        DIAG_LOG_CB_EXIT(g_gsr_comp_id, 0);
        DIAG_LOG_UnregisterTraceSegment(g_gsr_comp_id);
    }
}
#endif /* TEST_CODE */
#else

/******************************************************************************
 *  Function Name : DIAG_LOG_Init
 *****************************************************************************/
 /*!
 *  \brief         Initialize all ressources needed by the client library.
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMSTRING_STATUS_OK Nothing to be done in evolution.
 *
 *****************************************************************************/
SYSTEM_STATUS DIAG_LOG_Init(void)
{
    return (DIAG_LOG_STATUS_SUCCESS);
}

/******************************************************************************
 *  Function Name : DIAG_LOG_RegisterTraceSegment
 *****************************************************************************/
 /*!
 *  \brief         Register segment usig segemnt name provided and return
 *                      segment id
 *
 *  \param[in]      pSegmentName - Pointer to a string containing the segment name.
 *  \param[in]      uiSegmentLength - Length of the string in bytes, not
 *                      including the null terminator.(zero can be passed for
 *                      evolution)
 *  \param[in]      ptRPCTable - NULL (not yet implemented).
 *  \param[out]     SegmentId - Segment identifier returned .
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                      DIAG_LOG_STATUS_SUCCESS - A new trace segment have been
 *                          registered. The client is able to output traces.
 *                      DIAG_LOG_STATUS_FAILURE        Registration failed.
 *
 *****************************************************************************/
SYSTEM_STATUS DIAG_LOG_RegisterTraceSegment(const char *pSegmentName,
                                            uint32_t uiSegmentLength,
                                            DIAG_CMN_tRPCTable_t * ptRPCTable,
                                            DIAG_LOG_uiSegmentId_t * puiSegmentId)
{
    (void)pSegmentName;
    (void)uiSegmentLength;
    (void)ptRPCTable;
    *puiSegmentId = DIAG_LOG_INVALID_SEGMENTID;
    return (DIAG_LOG_STATUS_SUCCESS);
}

#endif /*! (CMCF_ENABLE_XDEBUG_SUPPORT) || (DEBUG_STRINGS_TO_RS232) */

