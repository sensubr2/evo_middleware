/*****************************************************************************
*  Copyright (c) 2006  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :
*  File Name           :  debug.c
*  Author              :  PramodK
*  Originated          :
*
*  Description         :
*
*
*                      :
*
******************************************************************************
*
*  Last Modification
*  -------------------------------------------------------
*  $Revision:   $$Author:     $$Date:     $
*
******************************************************************************/


#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "type.h"

/* Middleware specific headers */

#include "apitype.h"
#include "apixdbg.h"
#include "apigui.h"

#include "appdebug.h"
#include "applog.h"
#ifdef DROID_DEBUG
#include "droidlogmessenger.h"
#endif

#if ( defined _DEBUG || defined WIN32 || defined BOOT_UP_PERFORMANCE_LEVEL1 || defined ENG_IEX_LOGS || defined LIVESTREAMING_MILESTONE_DEBUG)
static char * parse_fileName(const char* szFilename);
static char g_file_name[MAX_FILE_NAME_SIZE]     = {0};
static char g_func_name[MAX_FUNC_NAME_SIZE]     = {0};
static ULONG g_line_no           = 0;
static ULONG g_severity_flags    = 0;
static UBYTE g_comp_id           = 0;
#endif

extern void InteractiveSendRs232Info(UBYTE *debug_str);

/*******************************************************************************************
                                STATIC FUNCTIONS
 *****************************************************************************************/
#if ( defined _DEBUG || defined WIN32 || defined BOOT_UP_PERFORMANCE_LEVEL1 || defined ENG_IEX_LOGS || defined LIVESTREAMING_MILESTONE_DEBUG)
static char* parse_fileName(const char* szFilename)
    {
        USHORT  length      = 0     ;
        char * dest     = NULL  ;

        for (length = strlen(szFilename); length > 0 ; length--)
        {
            if((szFilename[length] == '\\')||(szFilename[length] == '/'))
                break;
        }

        dest = (char *)(szFilename + length + 1) ;
        return dest;
    }
#endif

/* Registers the AppManager component with XDebug module and returns the component id*/
STATUS
    APPDebugRegisterCompXDebug(const char* compName, UBYTE *compId)
    {
        STATUS      status              = ERROR;
#if API>=40
    #ifdef FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT
        BOOLEAN     debugEnable			= FALSE;
    #else
        BOOLEAN     debugEnable			= TRUE;
    #endif
        USHORT      default_severity    = ELOG_NORMAL_DBG;
        char        *version_string     = NULL;
        ULONG       unit_test_cb        = 0;

        status = APIRegisterCompXDebug(compName, compId, debugEnable, default_severity, version_string, &unit_test_cb);
#endif

        return status;
    }

void
    EngineDebugHeader (ULONG  severityFlags, const UBYTE compId, const char* fileName, const char* funcName, ULONG nLine)
    {
#if ( defined _DEBUG || defined WIN32 || defined BOOT_UP_PERFORMANCE_LEVEL1 || defined ENG_IEX_LOGS || defined LIVESTREAMING_MILESTONE_DEBUG)
        char * file_name    = NULL;

        file_name  = parse_fileName(fileName);
        APIStrnCpy((UBYTE *)g_file_name, (const UBYTE *)file_name, MAX_FILE_NAME_SIZE);
        APIStrnCpy((UBYTE *)g_func_name, (const UBYTE *)funcName, MAX_FUNC_NAME_SIZE);
        g_line_no           = nLine;
        g_comp_id           = compId;
        g_severity_flags    = severityFlags;
#endif
    }

void
    EngineDebug (const char *msg, ...)
    {
#if ( defined _DEBUG || defined WIN32 || defined BOOT_UP_PERFORMANCE_LEVEL1 || defined ENG_IEX_LOGS || defined LIVESTREAMING_MILESTONE_DEBUG)
        char print_buffer[MAX_DEBUG_MSG_SIZE];
        va_list argptr;

        /* Error message */

        va_start(argptr, msg);

        APIVsnPrintf(print_buffer, MAX_DEBUG_MSG_SIZE, msg, (void *)&argptr);

        va_end(argptr);
#ifdef DROID_DEBUG
        APIDebug(g_comp_id,g_file_name,g_func_name,g_line_no,g_severity_flags,(const char *)print_buffer);
#elif API>=40
        APIDebug(g_comp_id,g_file_name,g_func_name,g_line_no,g_severity_flags,(const char *)print_buffer);
#else
		InteractiveSendRs232Info((UBYTE *)print_buffer);
#endif /*DROID_DEBUG*/

        /*Clear the buffers*/
        g_comp_id  = 0;
        g_line_no  = 0;
        g_severity_flags = ELOG_SEVERITY_NONE;
#endif
    }


