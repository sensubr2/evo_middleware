/******************************************************************************
*           Copyright (c) 2011       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name         :  DynamicLite                                        *
*  Task/Module Name     :  DynamicLite                                        *
*  File Name            :  dllog.h                                            *
*  Author               :  Rajendra R                                         *
*  Originated           :  Jun 09 2011                                        *
*                                                                             *
*  Description          :  Interface to define macros for logging             *
*                       :                                                     *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:         $$Author:          $$Date:                              *
*                                                                             *
******************************************************************************/

#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "type.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apixdbg.h"
#include "apigui.h"

#include "dllog.h"

#if ( defined _DEBUG || defined WIN32 )
static char f_file_name[DL_MAX_FILE_NAME_SIZE]     = {0};
static char f_func_name[DL_MAX_FUNC_NAME_SIZE]     = {0};
static ULONG f_line_no           = 0;
static ULONG f_severity_flags    = 0;
static UBYTE f_comp_id           = 0;
#endif

/*******************************************************************************
                                    FUNCTIONS
********************************************************************************/
STATUS DLDebugRegisterCompXDebug(const char* compName, UBYTE *compId)
{
    STATUS  status              = ERROR;
    BOOLEAN dubugEnable         = TRUE;
    USHORT  default_severity    = DL_LOG_NORMAL_DBG;
    char    *version_string     = NULL;
    ULONG   unit_test_cb        = 0;

    status = APIRegisterCompXDebug(compName, compId, dubugEnable,
                                default_severity,version_string, &unit_test_cb);

    return status;
}

void DLDebugHeader(ULONG severityFlags, const UBYTE compId,
                    const char* fileName, const char* funcName, ULONG nLine)
{
#if ( defined _DEBUG || defined WIN32 )
    char * file_name    = NULL;
    USHORT  length      = 0;
    char * dest         = NULL;

    /* Extract File Name */
    length = strlen(fileName);
    for ( ; length > 0; length--)
    {
        if((fileName[length] == '\\')||(fileName[length] == '/'))
            break;
    }

    file_name = (char *)(fileName + length + 1) ;

    APIStrnCpy((UBYTE *)f_file_name, (const UBYTE *)file_name, DL_MAX_FILE_NAME_SIZE);
    APIStrnCpy((UBYTE *)f_func_name, (const UBYTE *)funcName, DL_MAX_FUNC_NAME_SIZE);
    f_line_no           = nLine;
    f_comp_id           = compId;
    f_severity_flags    = severityFlags;
#endif
}

void DLDebug(const char *msg, ...)
{
#if ( defined _DEBUG || defined WIN32 )
    char print_buffer[DL_MAX_DEBUG_MSG_SIZE];
    va_list argptr;

    /* Error message */
    va_start(argptr, msg);
    APIVsnPrintf(print_buffer, DL_MAX_DEBUG_MSG_SIZE, msg, (void *)&argptr);
    va_end(argptr);

    APIDebug(f_comp_id, f_file_name, f_func_name,
                f_line_no, f_severity_flags,(const char *)print_buffer);

    /*Clear the buffers*/
    f_comp_id  = 0;
    f_line_no  = 0;
    f_severity_flags = DL_LOG_SEVERITY_NONE;
#endif
}

