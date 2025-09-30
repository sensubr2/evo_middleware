/*
  Copyright (c) NDS Limited 2007

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

/******************************************************************************\
\******************************************************************************/
/*!
 * \file       NetFrontPeerDebug.c
 * \brief      TBD
 *
 * \copydoc    PeerDebug
 * \addtogroup PeerDebug
 * \ingroup    Peer
 *
 * \brief      TBD
 *
 *
 *    TBD
 *
 * @{
 */
/******************************************************************************\
\******************************************************************************/
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

#include "type.h"
#include "apitype.h"
 #include "api_cmm.h"

#include "nfengine_intf.h"
#include "nfengine_inc.h"

#include "NetFrontP.h"
#include "netappdef.h"
#include "netfrontmemory.h"
#include "netfrontdebug.h"


extern void slimHTTPCacheDebugPrintfPeer( char *in_format, ... );
extern void slimStreamPoolDebugPrintfPeer( char *in_format, ... );
extern void slimHTTPCacheDebugPrintfWPeer( char *in_format, ... );
extern void slimDebugMemoryPeer( int in_code,
                     void *in_addr1,
                     void *in_addr2,
                     int in_sz1,
                     int in_sz2,
                     unsigned int in_from );

extern void slimDebugPrintfEnterPeer( char *in_format, ... );
extern void Netfront_LogMemoryStats(BOOLEAN is_print, BOOLEAN is_ready);
extern void slimDebugPrintfPeer( char *in_format, ... );


/******************************************************************************\
\******************************************************************************/
/*
 *  slimDebugPrintfPeer()
 */
/*!
 *    This function outputs debug information.
 *    The device to which the debug information is output actually depends on the platform.
 *
 * \brief    Outputs debug (with linefeed)
 *
 * \param[in]   in_format
 *                    Formatted string (C string), Conforms to printf function.
 * \param[in]   ...
 *                    Output data
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/
void
slimDebugPrintfPeer( char *in_format, ... )
{
#ifdef SLIM_CONFIG_DEBUG
#if (defined ENABLE_NETFRONT_ENGINE_DEBUG || defined WIN32 || defined BOOT_UP_PERFORMANCE_LEVEL1)

    char    print_buffer[MAX_DEBUG_MSG_SIZE];
    va_list argptr;
    va_start(argptr, in_format);
    APIVsnPrintf(print_buffer, MAX_DEBUG_MSG_SIZE, in_format, (void *)&argptr);
    va_end(argptr);
#ifdef DROID_DEBUG
    DroidLogMessenger_CacheLogs(COMP_ID, "", "", 0, ELOG_SEVERITY_NOTICE, (const char *)print_buffer);
#elif API>=40
    APIDebug(COMP_ID, "", "", 0, ELOG_SEVERITY_NOTICE, (const char *)print_buffer);
#else
    InteractiveSendRs232Info((UBYTE *)print_buffer);
#endif /*DROID_DEBUG*/
#endif
#endif /*SLIM_CONFIG_DEBUG*/
}

#if defined SLIM_CONFIG_DEBUG || defined SLIM_CONFIG_LOG_IN_RELEASE
/******************************************************************************\
\******************************************************************************/
/*
 *  slimDebugPrintfWPeer()
 */
/*!
 *    This function outputs debug information.
 *    The device to which the debug information is output actually depends on the platform.
 *
 * \brief    Outputs debug (without linefeed)
 *
 * \param[in]   in_format
 *                    Formatted string (C string), Conforms to printf function.
 * \param[in]   ...
 *                    Output data
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/
void
slimDebugPrintfWPeer( char *in_format, ... )
{
#if (defined ENABLE_NETFRONT_ENGINE_DEBUG || defined WIN32 || defined BOOT_UP_PERFORMANCE_LEVEL1)

    char    print_buffer[MAX_DEBUG_MSG_SIZE];
    va_list argptr;
    va_start(argptr, in_format);
    APIVsnPrintf(print_buffer, MAX_DEBUG_MSG_SIZE, in_format, (void *)&argptr);
    va_end(argptr);
#ifdef DROID_DEBUG
    DroidLogMessenger_CacheLogs(COMP_ID, "", "", 0, ELOG_SEVERITY_NOTICE, (const char *)print_buffer);
#elif API>=40
    APIDebug(COMP_ID, "", "", 0, ELOG_SEVERITY_NOTICE, (const char *)print_buffer);
#else
    InteractiveSendRs232Info((UBYTE *)print_buffer);
#endif /*DROID_DEBUG*/
#endif
}


/******************************************************************************\
\******************************************************************************/
/*
 *  slimDebugAssertFailPeer()
 */
/*!
 *    This function gives notification that the conditional
 *    expression was not established in an assert macro when using SLIM.
 *    The device to which the debug information is output
 *    and the format of the output actually depend on the platform.
 *    Do not execute abort processes.
 *
 * \brief    Gives notification that assertion failed
 *
 * \param[in]   in_condition
 *                    Conditional expression that was not established (C string)description for this param
 * \param[in]   in_filename
 *                    File containing failed assertion (C string)
 * \param[in]   in_lineno
 *                    Line number with failed assertion
 * \param[in]   in_arg
 *                    Warning level ( >=0 and 0 are supposed to be highest level)
 * \param[in]   in_msg
 *                    Message (C string)
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/
void
slimDebugAssertFailPeer( char *in_condition,
                         char *in_filename,
                         int in_lineno,
                         int in_arg,
                         char *in_msg )
{
    static char debug_str[512]  = { 0 };


    debug_str[0] = '\0';

    sprintf (debug_str,"%s(%d): %s -- assertion failed.\n\t%s\n",in_filename, in_lineno, in_condition, (in_msg!= NULL)  ? in_msg : "(null)");
    slimDebugPrintfPeer(debug_str);

}

#endif /* SLIM_CONFIG_DEBUG ||  SLIM_CONFIG_LOG_IN_RELEASE*/

/******************************************************************************\
\******************************************************************************/
/*
 *  slimStreamPoolDebugPrintfPeer()
 */
/*!
 *    TBD
 *
 * \brief    TBD
 *
 * \param[in]   in_format
 *                    description for this param
 * \param[in]   ...
 *                    description for this param
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/
void
slimStreamPoolDebugPrintfPeer( char *in_format, ... )
{
#ifdef SLIM_CONFIG_DEBUG
#if (defined ENABLE_NETFRONT_ENGINE_DEBUG || defined WIN32 || defined BOOT_UP_PERFORMANCE_LEVEL1)

    char    print_buffer[MAX_DEBUG_MSG_SIZE];
    va_list argptr;
    va_start(argptr, in_format);
    APIVsnPrintf(print_buffer, MAX_DEBUG_MSG_SIZE, in_format, (void *)&argptr);
    va_end(argptr);
#ifdef DROID_DEBUG
    DroidLogMessenger_CacheLogs(COMP_ID, "", "", 0, ELOG_SEVERITY_NOTICE, (const char *)print_buffer);
#elif API>=40
    APIDebug(COMP_ID, "", "", 0, ELOG_SEVERITY_NOTICE, (const char *)print_buffer);
#else
    InteractiveSendRs232Info((UBYTE *)print_buffer);
#endif /*DROID_DEBUG*/
#endif

#endif /*SLIM_CONFIG_DEBUG */
}


/******************************************************************************\
\******************************************************************************/
/*
 *  slimHTTPCacheDebugPrintfPeer()
 */
/*!
 *    TBD
 *
 * \brief    TBD
 *
 * \param[in]   in_format
 *                    description for this param
 * \param[in]   ...
 *                    description for this param
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/
void
slimHTTPCacheDebugPrintfPeer( char *in_format, ... )
{
#ifdef SLIM_CONFIG_DEBUG
#if (defined ENABLE_NETFRONT_ENGINE_DEBUG || defined WIN32 || defined BOOT_UP_PERFORMANCE_LEVEL1)

    char    print_buffer[MAX_DEBUG_MSG_SIZE];
    va_list argptr;
    va_start(argptr, in_format);
    APIVsnPrintf(print_buffer, MAX_DEBUG_MSG_SIZE, in_format, (void *)&argptr);
    va_end(argptr);
#ifdef DROID_DEBUG
    DroidLogMessenger_CacheLogs(COMP_ID, "", "", 0, ELOG_SEVERITY_NOTICE, (const char *)print_buffer);
#elif API>=40
    APIDebug(COMP_ID, "", "", 0, ELOG_SEVERITY_NOTICE, (const char *)print_buffer);
#else
    InteractiveSendRs232Info((UBYTE *)print_buffer);
#endif /*DROID_DEBUG*/
#endif
#endif /*SLIM_CONFIG_DEBUG */
}


/******************************************************************************\
\******************************************************************************/
/*
 *  slimHTTPCacheDebugPrintfWPeer()
 */
/*!
 *    TBD
 *
 * \brief    TBD
 *
 * \param[in]   in_format
 *                    description for this param
 * \param[in]   ...
 *                    description for this param
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/
void
slimHTTPCacheDebugPrintfWPeer( char *in_format, ... )
{
#ifdef SLIM_CONFIG_DEBUG
#if (defined ENABLE_NETFRONT_ENGINE_DEBUG || defined WIN32 || defined BOOT_UP_PERFORMANCE_LEVEL1)

    char print_buffer[MAX_DEBUG_MSG_SIZE];
    va_list argptr;
    va_start(argptr, in_format);
    APIVsnPrintf(print_buffer, MAX_DEBUG_MSG_SIZE, in_format, (void *)&argptr);
    va_end(argptr);
#ifdef DROID_DEBUG
    DroidLogMessenger_CacheLogs(COMP_ID, "", "", 0, ELOG_SEVERITY_NOTICE, (const char *)print_buffer);
#elif API>=40
    APIDebug(COMP_ID, "", "", 0, ELOG_SEVERITY_NOTICE, (const char *)print_buffer);
#else
    InteractiveSendRs232Info((UBYTE *)print_buffer);
#endif /*DROID_DEBUG*/
#endif
#endif /*SLIM_CONFIG_DEBUG*/
}


/******************************************************************************\
\******************************************************************************/
/*
 *  slimDebugMemoryPeer()
 */
/*!
 *    TBD
 *
 * \brief    TBD
 *
 * \param[in]   in_code
 *                    description for this param
 * \param[in]   in_addr1
 *                    description for this param
 * \param[in]   in_addr2
 *                    description for this param
 * \param[in]   in_sz1
 *                    description for this param
 * \param[in]   in_sz2
 *                    description for this param
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/
void
slimDebugMemoryPeer( int in_code,
                     void *in_addr1,
                     void *in_addr2,
                     int in_sz1,
                     int in_sz2,
                     unsigned int in_from )
{
#ifdef SLIM_CONFIG_MEMORY_DEBUG
   NETFRONT_TRACE_ENTER("slimDebugMemoryPeer", NETFRONT_TRACE_HIGH, (NULL));
   NETFRONT_NYI;
   NETFRONT_TRACE_EXIT("slimDebugMemoryPeer", NETFRONT_TRACE_HIGH, (NULL));
#endif
}


/******************************************************************************\
\******************************************************************************/
/*
 *  slimDebugMemoryPeer()
 */
/*!
 *    TBD
 *
 * \brief    TBD
 *
 * \param[in]   in_reset
 *                    description for this param
 *
 * \return    TBD
 *
 */
/******************************************************************************\
\******************************************************************************/
#ifdef SLIM_CONFIG_MEMORY_DEBUG
slim_int
appDebugStackPeerCurrentConsumption( slim_bool in_reset )
{
   NETFRONT_TRACE_ENTER("appDebugStackPeerCurrentConsumption", NETFRONT_TRACE_HIGH, (NULL));
   NETFRONT_NYI;
   NETFRONT_TRACE_EXIT("appDebugStackPeerCurrentConsumption", NETFRONT_TRACE_HIGH, (NULL));
    return 0;
}
#endif


/******************************************************************************\
\******************************************************************************/
/*
 *  slimDebugPrintfEnterPeer()
 */
/*!
 *    TBD
 *
 * \brief    TBD
 *
 * \param[in]   in_format
 *                    description for this param
 * \param[in]   ...
 *                    description for this param
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/
void
slimDebugPrintfEnterPeer( char *in_format, ... )
{
#ifdef SLIM_CONFIG_DEBUG
#if (defined ENABLE_NETFRONT_ENGINE_DEBUG || defined WIN32 || defined BOOT_UP_PERFORMANCE_LEVEL1)

    char print_buffer[MAX_DEBUG_MSG_SIZE];
    va_list argptr;
    va_start(argptr, in_format);
    APIVsnPrintf(print_buffer, MAX_DEBUG_MSG_SIZE, in_format, (void *)&argptr);
    va_end(argptr);
#ifdef DROID_DEBUG
    DroidLogMessenger_CacheLogs(COMP_ID, "", "", 0, ELOG_SEVERITY_NOTICE, (const char *)print_buffer);
#elif API>=40
    APIDebug(COMP_ID, "", "", 0, ELOG_SEVERITY_NOTICE, (const char *)print_buffer);
#else
    InteractiveSendRs232Info((UBYTE *)print_buffer);
#endif /*DROID_DEBUG*/
slimDebugPrintfPeer("\n");
#endif
#endif /*SLIM_CONFIG_DEBUG*/

}


#ifdef SLIM_CONFIG_JS_DEBUG
#define JS_DEBUG_LEVEL_0(params) slimDebugPrintfPeer params
#define JS_DEBUG_LEVEL_1(params) slimDebugPrintfPeer params
#define JS_DEBUG_LEVEL_2(params) /*slimDebugPrintfPeer params*/

static void JSDebugErrorPrint(TJSDebugInfo *in_info)
{
    switch (in_info->uNotifyError.u.Common.fMessageType)
    {
        case SLIM_JSERRMES_BADSYMBOL:
        {
            JS_DEBUG_LEVEL_0(("JSDebug: SLIM_JSDEBUG_NOTIFY_ERROR: Line = %d Type = %d - Bad Symbol - Symbol Type = %d ", in_info->uNotifyError.fLine,
            in_info->uNotifyError.u.Common.fMessageType, in_info->uNotifyError.u.BadSymbol.fMessageType));
            break;
        }

        case SLIM_JSERRMES_INVALIDASSIGN:
        {
            JS_DEBUG_LEVEL_0(("JSDebug: SLIM_JSDEBUG_NOTIFY_ERROR: Line = %d Type = %d - Invalid Assign", in_info->uNotifyError.fLine, in_info->uNotifyError.u.Common.fMessageType));
            break;
        }

        case SLIM_JSERRMES_BADCORRESPOND:
        {
            JS_DEBUG_LEVEL_0(("JSDebug: SLIM_JSDEBUG_NOTIFY_ERROR: Line = %d Type = %d - Bad Correspond", in_info->uNotifyError.fLine, in_info->uNotifyError.u.Common.fMessageType));
            break;
        }

        case SLIM_JSERRMES_NOEXPRESSION:
        {
            JS_DEBUG_LEVEL_0(("JSDebug: SLIM_JSDEBUG_NOTIFY_ERROR: Line = %d Type = %d - No Expression", in_info->uNotifyError.fLine, in_info->uNotifyError.u.Common.fMessageType));
            break;
        }

        case SLIM_JSERRMES_INVALIDRETURN:
        {
            JS_DEBUG_LEVEL_0(("JSDebug: SLIM_JSDEBUG_NOTIFY_ERROR: Line = %d Type = %d - Invalid Return", in_info->uNotifyError.fLine, in_info->uNotifyError.u.Common.fMessageType));
            break;
        }

        case SLIM_JSERRMES_DUPLICATELABEL:
        {
            JS_DEBUG_LEVEL_0(("JSDebug: SLIM_JSDEBUG_NOTIFY_ERROR: Line = %d Type = %d - Duplicate Label", in_info->uNotifyError.fLine, in_info->uNotifyError.u.Common.fMessageType));
            break;
        }

        case SLIM_JSERRMES_NOLABEL:
        {
            JS_DEBUG_LEVEL_0(("JSDebug: SLIM_JSDEBUG_NOTIFY_ERROR: Line = %d Type = %d - No Label", in_info->uNotifyError.fLine, in_info->uNotifyError.u.Common.fMessageType));
            break;
        }

         case SLIM_JSERRMES_NOT_FUNCTION:
        {
            JS_DEBUG_LEVEL_0(("JSDebug: SLIM_JSDEBUG_NOTIFY_ERROR: Line = %d Type = %d - Not Function", in_info->uNotifyError.fLine, in_info->uNotifyError.u.Common.fMessageType));
            break;
        }

        case SLIM_JSERRMES_NOT_CONSTRUCTOR:
        {
            JS_DEBUG_LEVEL_0(("JSDebug: SLIM_JSDEBUG_NOTIFY_ERROR: Line = %d Type = %d - Not Constructor", in_info->uNotifyError.fLine, in_info->uNotifyError.u.Common.fMessageType));
            break;
        }

        case SLIM_JSERRMES_FAIL_TOOBJECT:
        {
            JS_DEBUG_LEVEL_0(("JSDebug: SLIM_JSDEBUG_NOTIFY_ERROR: Line = %d Type = %d - Fail to Object", in_info->uNotifyError.fLine, in_info->uNotifyError.u.Common.fMessageType));
            break;
        }

        case SLIM_JSERRMES_NULL_ACCESS:
        {
            JS_DEBUG_LEVEL_0(("JSDebug: SLIM_JSDEBUG_NOTIFY_ERROR: Line = %d Type = %d - Null Access", in_info->uNotifyError.fLine, in_info->uNotifyError.u.Common.fMessageType));
            break;
        }

        case SLIM_JSERRMES_IN_NOT_OBJECT:
        {
            JS_DEBUG_LEVEL_0(("JSDebug: SLIM_JSDEBUG_NOTIFY_ERROR: Line = %d Type = %d - Not Object", in_info->uNotifyError.fLine, in_info->uNotifyError.u.Common.fMessageType));
            break;
        }

        case SLIM_JSERRMES_INSTANCEOF_NOT_FUNCTION:
        {
            JS_DEBUG_LEVEL_0(("JSDebug: SLIM_JSDEBUG_NOTIFY_ERROR: Line = %d Type = %d - Instance of not function", in_info->uNotifyError.fLine, in_info->uNotifyError.u.Common.fMessageType));
            break;
        }

        case SLIM_JSERRMES_NOT_GENERIC_METHOD:
        {
            JS_DEBUG_LEVEL_0(("JSDebug: SLIM_JSDEBUG_NOTIFY_ERROR: Line = %d Type = %d - Not Generic Method", in_info->uNotifyError.fLine, in_info->uNotifyError.u.Common.fMessageType));
            break;
        }

         case SLIM_JSERRMES_OVER_ARRAY_LENGTH:
        {
            JS_DEBUG_LEVEL_0(("JSDebug: SLIM_JSDEBUG_NOTIFY_ERROR: Line = %d Type = %d - Over Array Length", in_info->uNotifyError.fLine, in_info->uNotifyError.u.Common.fMessageType));
            break;
        }

         case SLIM_JSERRMES_VARIABLE_NOT_DEFINED:
        {
            JS_DEBUG_LEVEL_0(("JSDebug: SLIM_JSDEBUG_NOTIFY_ERROR: Line = %d Type = %d - Variable [%s] Not defined", in_info->uNotifyError.fLine, in_info->uNotifyError.u.Common.fMessageType, TFixedString_Lock(in_info->uNotifyError.u.VariableNotDefined.fID)));
            TFixedString_Unlock(in_info->uNotifyError.u.VariableNotDefined.fID);
            break;
        }

         case SLIM_JSERRMESS:
        {
            JS_DEBUG_LEVEL_0(("JSDebug: SLIM_JSDEBUG_NOTIFY_ERROR: Line = %d Type = %d - General Error", in_info->uNotifyError.fLine, in_info->uNotifyError.u.Common.fMessageType));
            break;
        }


        /* No Message Errors */
        case SLIM_JSERRMES_SYNTAXERROR:
        case SLIM_JSERRMES_EVALERROR:
        case SLIM_JSERRMES_RANGEERROR:
        case SLIM_JSERRMES_REFERENCEERROR:
        case SLIM_JSERRMES_TYPEERROR:
        case SLIM_JSERRMES_URIERROR:
        case SLIM_JSERRMES_ERROR:
        {
            JS_DEBUG_LEVEL_0(("JSDebug: SLIM_JSDEBUG_NOTIFY_ERROR: Line = %d Type = %d - No Message Error", in_info->uNotifyError.fLine, in_info->uNotifyError.u.Common.fMessageType));
            break;
        }

        default:
        {
            JS_DEBUG_LEVEL_0(("JSDebug: SLIM_JSDEBUG_NOTIFY_ERROR: Line = %d Type = %d - Unknown Error", in_info->uNotifyError.fLine, in_info->uNotifyError.u.Common.fMessageType));
            break;
        }
    }
}
#endif /* SLIM_CONFIG_JS_DEBUG */

#ifdef SLIM_CONFIG_JS_DEBUG
static void JSDebugProc(TJSDebugInfo *in_info)
{
    switch (in_info->uBase.fType)
    {
        case SLIM_JSDEBUG_DUMP_CURRENT_SOURCE:
        {
            JS_DEBUG_LEVEL_2(("JSDebug: SLIM_JSDEBUG_DUMP_CURRENT_SOURCE: "));
            break;
        }

        case SLIM_JSDEBUG_DUMP_SCOPE:
        {
            JS_DEBUG_LEVEL_2(("JSDebug: SLIM_JSDEBUG_DUMP_SCOPE: "));
            break;
        }

        case SLIM_JSDEBUG_DUMP_ASSIGN:
        {
            JS_DEBUG_LEVEL_2(("JSDebug: SLIM_JSDEBUG_DUMP_ASSIGN: "));
            break;
        }

        case SLIM_JSDEBUG_NOTIFY_ASSIGN:
        {
            JS_DEBUG_LEVEL_2(("JSDebug: SLIM_JSDEBUG_NOTIFY_ASSIGN: "));
            break;
        }

        case SLIM_JSDEBUG_NOTIFY_BREAKPOINT:
        {
            JS_DEBUG_LEVEL_2(("JSDebug: SLIM_JSDEBUG_NOTIFY_BREAKPOINT: "));
            break;
        }

        case SLIM_JSDEBUG_NOTIFY_CALL:
        {
            if (in_info->uCall.fFuncName != slim_nil)
            {
                slim_char* str = TFixedString_Lock(in_info->uCall.fFuncName);
                JS_DEBUG_LEVEL_1(("JSDebug: SLIM_JSDEBUG_NOTIFY_CALL: Line = %4d Function Name = [%s]", in_info->uCall.fLine, str));
                TFixedString_Unlock(in_info->uCall.fFuncName);
            }
            break;
        }

        case SLIM_JSDEBUG_NOTIFY_RETURN:
        {
            if (in_info->uReturn.fFuncName != slim_nil)
            {
                slim_char* str = TFixedString_Lock(in_info->uReturn.fFuncName);
                JS_DEBUG_LEVEL_1(("JSDebug: SLIM_JSDEBUG_NOTIFY_RETURN: Line = %4d Function Name = [%s]", in_info->uReturn.fLine,str));
                TFixedString_Unlock(in_info->uReturn.fFuncName);
            }
            break;
        }

        case SLIM_JSDEBUG_NOTIFY_OBJECT_GET:
        {
            if ((in_info->uObjectGet.fLen > 0) && (in_info->uObjectGet.fScriptSrc != slim_nil))
            {
                slim_int str_len = in_info->uObjectGet.fLen;
                slim_int str_off = in_info->uObjectGet.fOff;
                slim_char* str = (slim_char*)NetfrontMemory_Malloc(str_len + 1);
                strncpy(str, &in_info->uObjectGet.fScriptSrc[str_off], str_len);
                str[str_len] = '\0';
                JS_DEBUG_LEVEL_2(("JSDebug: SLIM_JSDEBUG_NOTIFY_OBJECT_GET: %s", str));
                NetfrontMemory_Free(str);
            }

            break;
        }

        case SLIM_JSDEBUG_NOTIFY_ERROR:
        {
            JSDebugErrorPrint(in_info);
            break;
        }

        case SLIM_JSDEBUG_NOTIFY_EXECUTE:
        {
            JS_DEBUG_LEVEL_2(("JSDebug: SLIM_JSDEBUG_NOTIFY_EXECUTE: "));
            break;
        }

        case SLIM_JSDEBUGS:
        {
            JS_DEBUG_LEVEL_2(("JSDebug: SLIM_JSDEBUGS: "));
            break;
        }

        default:
        {
            JS_DEBUG_LEVEL_2(("JSDebug: Default: "));
            break;
        }
    }
}
#endif /* SLIM_CONFIG_JS_DEBUG */

#ifdef SLIM_CONFIG_HTTP_STREAM_DEBUG
#define HTTP_DEBUG_LEVEL_0(params) slimDebugPrintfPeer params

void HTTPDebugProc(iTHTTPStream *stream)
{
    HTTP_DEBUG_LEVEL_0(("HTTPDebug: HTTP Debug Callback Function - Not Implemented"));
}
#endif /* SLIM_CONFIG_HTTP_STREAM_DEBUG */


#ifdef SLIM_CONFIG_SSL_DEBUG
#define SSL_DEBUG_LEVEL_0(params) slimDebugPrintfPeer params

void SSLDebugProc(THTTPAuthCache *in_auth)
{
    SSL_DEBUG_LEVEL_0(("SSLDebug: SSL Debug Callback Function - Not Implemented"));
}
#endif /* SLIM_CONFIG_SSL_DEBUG */

void Netfront_SetDebugCallbacks(void)
{
#if defined (SLIM_CONFIG_HTTP_STREAM_DEBUG) || defined (SLIM_CONFIG_SSL_DEBUG)
    TBrowser* browser = NF_ENGINE_API_Front_getBrowser(nfc.engine_instance.appEzFront);
#endif /* SLIM_CONFIG_HTTP_STREAM_DEBUG || SLIM_CONFIG_SSL_DEBUG */

#ifdef SLIM_CONFIG_JS_DEBUG
    /* Enables only Debug Logs */
    /*JSDebug_SetDebugPrintProc(&browser->fJavaScriptCoreClass, slim_nil, JSDebugProc);*/

    /* Enables Debug logs and prints */
    /*JSDebug_SetDebugPrintProc(&browser->fJavaScriptCoreClass, slimDebugPrintfPeer, JSDebugProc);*/
#endif /* SLIM_CONFIG_JS_DEBUG */

#ifdef SLIM_CONFIG_HTTP_STREAM_DEBUG
    HTTPStream_SetDebugProc(TBrowser_HTTPStreamClass(browser), slimDebugPrintfPeer, HTTPDebugProc);
#endif /* SLIM_CONFIG_HTTP_STREAM_DEBUG */

#ifdef SLIM_CONFIG_SSL_DEBUG
    THTTPAuthCache_SetDebugProc(&browser->fHTTPChannelClass.fStreamClass.fAuthCache, slimDebugPrintfPeer, SSLDebugProc);
#endif /* SLIM_CONFIG_SSL_DEBUG */
}

#ifdef MEMORY_TEST
void Netfront_LogMemoryStats(BOOLEAN is_print, BOOLEAN is_ready)
{
    ULONG total_size = 0;
    ULONG current_free_mem = 0, largest_block_size = 0;



    APIHeapGetTotalMemory(&total_size);
    APIHeapGetMemStats(&current_free_mem, &largest_block_size);


    if (is_print == TRUE)
    {
        NF_PRF_DBG(("\n\n\n"));
        NF_PRF_DBG(("Memory Status:"));
        NF_PRF_DBG(("CORE HEAP: Total[%ld KB] Free[%ld KB] LargeAviailBlock[%ld KB]",
            total_size/1024, current_free_mem/1024, largest_block_size/1024));
        NF_PRF_DBG(("NetFront Tank Mem: Total[%ld KB] Free[%ld KB]",
            NetfrontMemory_GetMaxMemorySize()/1024,
            NetfrontMemory_GetFreeMemory()/1024));
    }
}
#endif
/*! @} *//* end of PeerDebug */

