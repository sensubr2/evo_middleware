/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Webkit Browser
*  Task/Module Name    :  Webkit Browser Initialization
*  File Name           :  wkevent.c
*  Author              :
*
*  Description         :
*
******************************************************************************/
/* Debug print level - 0[None], 1[Error, Fatal], 2[Error, Fatal, Debug], 3[Error, Fatal, Debug, Entry, Exit] */
#define WK_DBG_LEVEL 3

#include <stdarg.h>
#include <stdlib.h>
#include <stdint.h>

#include "diag_log.h"

#include "type.h"

#include "wkdebug.h"

#define WK_DEBUG_STR_LEN (1024)

/* WKBE - WebKit Browser Engine Segment Name */
#define WEBKIT_DIAG_SEGMENT_NAME        "WKBE"

/* Static Variables */
/* CMCF DIAG LOG Segment Handle */
static DIAG_LOG_uiSegmentId_t f_dbgWebKitSegmentId;
static bool f_isPrintfEnabled;

#ifdef ENABLE_MULTI_PROCESS
static pid_t f_pid;
#endif 

void WKDEBUG_Init(void) {
    /* Initialize Debug with CMCF Diag or XDebug */
#ifdef ENABLE_MULTI_PROCESS
    f_pid = getpid();
#endif
    const char * dbgEnvVar = getenv("WKDBG");
    f_isPrintfEnabled = dbgEnvVar ? (dbgEnvVar[0] == '1') : 0;
    if (DIAG_LOG_Init() == DIAG_LOG_STATUS_SUCCESS){
        if (DIAG_LOG_RegisterTraceSegment(WEBKIT_DIAG_SEGMENT_NAME,
            (uint32_t)strlen(WEBKIT_DIAG_SEGMENT_NAME)+1U,
            NULL, &f_dbgWebKitSegmentId) == DIAG_LOG_STATUS_SUCCESS) {
            (void)DIAG_LOG_FormatTraceSegment(f_dbgWebKitSegmentId,
                                                "", "", "%p %t %f@%l");
        }
    }
}

void WKDEBUG_Log(int mouldeId, int logLevel, const char* fileName, int lineNo,
    const char* funcName, const char *msg, ...) {

    char debug_str[WK_DEBUG_STR_LEN + 2];
    va_list args;
    debug_str[0] = '\0';

    /* Added below condition to route the debug logs via existing printf method 
    (environment variable "WKDBG" should be 1) or via CMCF DIAG module */
    if (f_isPrintfEnabled) {
        va_start(args, msg);
        vsnprintf(debug_str, WK_DEBUG_STR_LEN, msg, args);
        va_end(args);
        printf("%s: %s\n", funcName, debug_str);
    }
/* DIAG_DEBUG_LEVEL functionalities are copied from diag_log.h since to route 
CMCF debug or XDebug without using DIAG module macros */
#if DIAG_DEBUG_LEVEL > 0
    else {
        int diagModuleSeverity = -1;

        switch ( logLevel ) {
#if DIAG_DEBUG_LEVEL >= 1
            case WkLogLevelFatal: {
                if(DIAG_LOG_ValidTrace(f_dbgWebKitSegmentId,
                    DIAG_CMN_TRACE_FATAL)) {
                    diagModuleSeverity = DIAG_TRACE_FATAL;
                }
            }
            break;
#endif

#if DIAG_DEBUG_LEVEL >= 2
            case WkLogLevelError: {
                if(DIAG_LOG_ValidTrace(f_dbgWebKitSegmentId,
                    DIAG_CMN_TRACE_ERROR)) {
                    diagModuleSeverity = DIAG_TRACE_ERROR;
                }
            }
            break;
#endif

#if DIAG_DEBUG_LEVEL >= 4
            case WkLogLevelInfo: {
                if(DIAG_LOG_ValidTrace(f_dbgWebKitSegmentId,
                    DIAG_CMN_TRACE_INFO)) {
                    diagModuleSeverity = DIAG_TRACE_INFO;
                }
            }
            break;
#endif

#if DIAG_DEBUG_LEVEL >= 7
            case WkLogLevelEntry: {
                if(DIAG_LOG_ValidTrace(f_dbgWebKitSegmentId,
                    DIAG_CMN_TRACE_FN_ENTRY)) {
                    diagModuleSeverity = DIAG_TRACE_FN_ENTRY;
                }
            }
            break;
#endif

#if DIAG_DEBUG_LEVEL >= 6
            case WkLogLevelExit: {
                if(DIAG_LOG_ValidTrace(f_dbgWebKitSegmentId,
                    DIAG_CMN_TRACE_FN_EXIT)) {
                    diagModuleSeverity = DIAG_TRACE_FN_EXIT;
                }
            }
            break;
#endif

            default: {
                diagModuleSeverity = -1;
            }
            break;
        }

        if (diagModuleSeverity >= 0) {
            va_start(args, msg);
            vsnprintf(debug_str, WK_DEBUG_STR_LEN, msg, args);
            va_end(args);
#ifdef ENABLE_MULTI_PROCESS
            CMCF_DIAGDebug((UBYTE)f_dbgWebKitSegmentId, (ULONG)f_pid, 
                (char *)fileName, (char *)funcName, lineNo, diagModuleSeverity,
                debug_str);
#else
            APIDebug((UBYTE)f_dbgWebKitSegmentId, (char *)fileName,
                    (char *)funcName, lineNo, diagModuleSeverity, debug_str);
#endif 
        }
    }
#endif
}

