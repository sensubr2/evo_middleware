/*****************************************************************************
*  Copyright (c) 2015  : Cisco
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems Inc. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************/

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "hsa_int.h"
#include "hsa_diag_util.h"

#include "system_common.h"
#include "sqlite3.h"
#include "diag_log.h"
#include "apixdbg.h"

#define HSA_COMP_NAME                          ("HSA")

static bool f_hsa_diag_init_done  = false;

static DIAG_LOG_uiSegmentId_t  f_hsa_diag_segment_id = DIAG_LOG_INVALID_SEGMENTID;

static DIAG_CMN_eTraceLevel_t GetCmcfTraceLevel (int hsa_diag_level);


/*******************************************************************************
 *
 *  Function Name : HSA_DIAG_UTIL_Init
 *  Description   : Initialized HSA diagonastics
 *  Parameters    : 
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
void HSA_DIAG_UTIL_Init (void)
{
    SYSTEM_STATUS status = DIAG_LOG_STATUS_FAILURE;
    
    if(f_hsa_diag_init_done == false)
    {
        if(!SYSTEM_STATUS_IS_OK(status = DIAG_LOG_Init()))
        {
            printf("HSA_DIAG_UTIL_Init. DIAG_LOG_Init failed with status: %u\n", status);

        }
        else if (!SYSTEM_STATUS_IS_OK(status = DIAG_LOG_RegisterTraceSegment(
                                                    (const char *)HSA_COMP_NAME,
                                                    (ULONG)strlen((const char *)HSA_COMP_NAME),
                                                    NULL,
                                                    &f_hsa_diag_segment_id)))
        {
            printf("HSA_DIAG_UTIL_Init. DIAG_LOG_RegisterTraceSegment failed with status: %u\n", status);
        }
        else
        {
            status =  DIAG_LOG_STATUS_SUCCESS;
            f_hsa_diag_init_done = true;
        }
    }
}


/*******************************************************************************
 *
 *  Function Name : HSA_DIAG_UTIL_Term
 *  Description   : Terminates HSA diagonastics
 *  Parameters    : 
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
void HSA_DIAG_UTIL_Term (void)
{
    /* Nothing to do here as CMCF Diagnostics do not provide facility to terminate. */
}


/*******************************************************************************
 *
 *  Function Name : HSA_DIAG_UTIL_LogMsg
 *  Description   : Frames and routes the HSA Log message to API Debug
 *  Parameters    : 
 *  Changes       : None
 *  Returns       : void
 *
 ******************************************************************************/
void HSA_DIAG_UTIL_LogMsg (int log_level, char * function, const char * file_name , int line, char *msg,...)
{
    char buffer[DIAG_CMN_USERMSG_STRLEN] = "";
    va_list argptr;
    int bufferlen=0;
    DIAG_CMN_eTraceLevel_t cmcf_level = DIAG_CMN_TRACE_NONE;

    cmcf_level = GetCmcfTraceLevel(log_level);

    if (DIAG_LOG_ValidTrace(f_hsa_diag_segment_id, cmcf_level))
    {
        va_start(argptr, msg);
        (void)vsprintf(buffer+bufferlen, msg, argptr);
        va_end(argptr);
        strcat(buffer, "\r\n");
        (void)APIDebug(f_hsa_diag_segment_id, (char*) file_name, function, line, (ULONG)cmcf_level, buffer);
    }
}


/*******************************************************************************
 *
 *  Function Name : GetCmcfTraceLevel
 *  Description   : Gets the corresponding CMCF trace level for the hsa level
 *  Parameters    : 
 *  Changes       : None
 *  Returns       : DIAG_CMN_eTraceLevel_t
 *
 ******************************************************************************/
static DIAG_CMN_eTraceLevel_t GetCmcfTraceLevel (int hsa_diag_level)
{
    DIAG_CMN_eTraceLevel_t cmcf_level = DIAG_CMN_TRACE_NONE;
    
    switch(hsa_diag_level)
    {
        case HSA_DIAG_ERROR_LOG_LEVEL:

            cmcf_level = DIAG_CMN_TRACE_ERROR;
            break;
            
        case HSA_DIAG_WARN_LOG_LEVEL:

            cmcf_level = DIAG_CMN_TRACE_WARN;
            break;
            
        case HSA_DIAG_DBG_HIGH_LOG_LEVEL:

            cmcf_level = DIAG_CMN_TRACE_INFO;
            break;
            
        case HSA_DIAG_DBG_LOW_LOG_LEVEL:

            cmcf_level = DIAG_CMN_TRACE_INFO;
            break;
            
        case HSA_DIAG_EXIT_LOG_LEVEL:

            cmcf_level = DIAG_CMN_TRACE_FN_EXIT;
            break;
            
        case HSA_DIAG_ENTRY_LOG_LEVEL:

            cmcf_level = DIAG_CMN_TRACE_FN_ENTRY;
            break;

        default: 

            cmcf_level = DIAG_CMN_TRACE_NONE;
            break;
    }

    return cmcf_level;
}

