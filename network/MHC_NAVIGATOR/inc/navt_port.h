/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MH Core Service Layer
*  Task/Module Name    :  NAVIGATOR TOOLS
*  File Name           :  navt_port.h
*  Author              :  Raghavendra Vemappa
*  Originated          :  4/12/2012
*
*  Description         :  Prototypes of the api for MH Core Navigator Tools module
*
*****************************************************************************/


#ifndef _INCLUDE_API_NAVIGATOR_PORT_H_DEFINED
#define _INCLUDE_API_NAVIGATOR_PORT_H_DEFINED

/*extern void CoreDebugLog ( unsigned long  severity, const char* szFilename, long nLine, const char * fun_name, const char *msg, ...);*/

typedef unsigned int  NAVT_UINT32;
typedef int  NAVT_INT32;
typedef signed char NAVT_BYTE;
typedef signed short  NAVT_SHORT;
typedef unsigned char NAVT_UBYTE;
typedef unsigned short NAVT_USHORT;

typedef signed long NAVT_LONG;
typedef unsigned long NAVT_ULONG;
typedef unsigned long long NAVT_UINT64;


/*CQ1477913 : RootContainerBrowse*/
typedef struct navt_string_
{
    NAVT_ULONG  strlen;
    NAVT_UBYTE* strbuf;
} NAVT_STRING;
#define NAVT_IN
#define NAVT_OUT
#define NAVT_IN_OUT

 /*! \brief  navigator boolean types */
 typedef enum navt_bool
 {
     NAVT_FALSE,
     NAVT_TRUE
 } NAVT_BOOL;

/*###############################################################################
#               NAVIGATOR Diagnostics Configuration Area                            #
###############################################################################
******************************************************************************/
/*!
 *  \brief   This section lists the defines that will be used to diagnosis purpose.
 *           All of this defines are optional and are required only if debug
 *           level is greater than 0 (NAV_DEBUG_LEVEL > 0).
 *           The values of the following defines can be overridden through
 *           NAV_config.h file of middleware.
 */


/*!
*  \brief   This is the lowest priority (trace / severity) level of the logs.
*           Default value is 0.
*/
#ifndef NAVT_TRACE_NONE
#define NAVT_TRACE_NONE (0)          /*!< No severity is required. */
#endif

/*!
 *  \brief   This is the entry level (trace / severity) of the logs.
 *           This level is used to log function entry prints.
 *           In combination with exit logs, can be used to check the complete
 *           functional flow with in MHC.Default value is 1.
 */
#ifndef NAVT_TRACE_ENTRY
#define NAVT_TRACE_ENTRY (0x1)       /*!< Entry level. */
#endif

/*!
 *  \brief   This is the exit level (trace / severity) of the logs.
 *           This level is used to log function exit prints.
 *           It would print the final status returned by the function.
 *           In combination with entry logs, can be used to check the complete
 *           functional flow with in MHC.Default value is 2.
 */
#ifndef NAVT_TRACE_EXIT
#define NAVT_TRACE_EXIT (0x2)        /*!< Exit level. */
#endif

/*!
 *  \brief   This is the high report level (trace / severity) of the logs.
 *           This level is used to log high priority information.
 *           Default value is 3.
 */
#ifndef NAVT_TRACE_HIGH_REPORT
#define NAVT_TRACE_HIGH_REPORT (0x3) /*!< High prioriy information messages. */
#endif

/*!
 *  \brief   This is the low report level (trace / severity) of the logs.
 *           This level is used to log low priority information.Default value 4.
 */
#ifndef NAVT_TRACE_LOW_REPORT
#define NAVT_TRACE_LOW_REPORT (0x4)  /*!< Low prioriy information messages.  */
#endif

/*!
 *  \brief   This is the milestone level (trace / severity) of the logs.
 *           This level is used to log major state change or flow change.
 *           Default value is 5.
 */
#ifndef NAVT_TRACE_MILESTONE
#define NAVT_TRACE_MILESTONE (0x5)   /*!< To report major events in normal
                                         flow.*/
#endif

/*!
 *  \brief   This is the caution level (trace / severity) of the logs.
 *           This level is used to log low priority warnings in the code flow.
 *           Default value is 6.
 */
#ifndef NAVT_TRACE_CAUTION
#define NAVT_TRACE_CAUTION (0x6)     /*!< Should be used for any unexpected
                                         flow.*/
#endif

/*!
 *  \brief   This is the caution level (trace / severity) of the logs.
 *           This level is used to log warnings in the code flow.
 *           Intended for errors from which the component can recover
 *           Default value is 7.
 */
#ifndef NAVT_TRACE_WARNING
#define NAVT_TRACE_WARNING (0x7)     /*!< Intended for errors from which the
                                         component can recover. */
#endif

/*!
 *  \brief   This is the error level (trace / severity) of the logs.
 *           This level is used to log error in the code flow.
 *           Critical errors from which there is no recovery code.
 *           Default value is 8.
 */
#ifndef NAVT_TRACE_CRITICAL
#define NAVT_TRACE_CRITICAL (0x8)    /*!< Critical errors from which there is no
                                         recovery code. */
#endif

/*!
 *  \brief   This is the fatal level (trace / severity) of the logs.
 *           This level is used to log fatal errors in the code flow.
 *           Critical error due to which, MHC cannot proceed further.
 *           Default value is 9.
 */

#ifndef NAVT_TRACE_FATAL
#define NAVT_TRACE_FATAL (0x9)       /*!< Anything from which the STB cannot
                                         recover. */
#endif

/*!
 *  \brief   Define to get file name as string.
 *           Default value is __FILE__ as support by most of the compilers.
 */
#ifndef NAVT_FILE_NAME
#define NAVT_FILE_NAME __FILE__      /*!< Get the file name as string. */
#endif

/*!
 *  \brief   Define to get line number.
 *           Default value is __LINE__ as support by most of the compilers.
 */
#ifndef NAVT_LINE_NUMBER
#define NAVT_LINE_NUMBER __LINE__    /*!< Get the line number. */
#endif


/*!
 *  \brief   NAV_LOG_TRACE should be defined to print all trace logs.
 *           It must point to the function which has following syntax.
 *           Functionn Syntax:
 *               void MHCDebug (
 *                    UBYTE comp_id,
 *                    UBYTE * file_name,
 *                    UBYTE * func_name,
 *                    ULONG line,
 *                    ULONG flags,
 *                    const char *format,
 *                    ...);
 *                comp_id   - Number: Component id.
 *                file_name - String: File name.
 *                func_name - String: Function name
 *                line      - Number: Line number.
 *                Flags     - Number: It has trace levels.
 *                log message - String: Log message followed by the  data of
 *                              variable parameter list.Variable length data as
 *                              per format string.
 *
 *           Note:
 *           If debug level is greater than 0 then this defines is
 *           mandatory, otherwise it is optional.
 */
#ifndef NAVT_LOG_TRACE
#define NAVT_LOG_TRACE(__X__) NAVT_Debug __X__
#endif

/*!
  *  Navigator toosl Log declarations */

/* Function name declarations only if debug is enabled */
/*lint -e553*/
#if NAV_DEBUG_LEVEL > 0
#define NAVT_FUNCTION_NAME                                 nav_function_name
#define NAVT_LOG_DECLARE_FUNCTION(function)    char *nav_function_name = function
#else
#define NAVT_FUNCTION_NAME
#define NAVT_LOG_DECLARE_FUNCTION(function)
#endif

/*! \brief Internal macros to increase readability. */
#define NAVT_TRACE_INFO                      NAVT_FILE_NAME,NAVT_FUNCTION_NAME, NAVT_LINE_NUMBER
#define NAVT_TRACE_INFO_FATAL                NAVT_TRACE_INFO, NAVT_TRACE_FATAL
#define NAVT_TRACE_INFO_CRITICAL             NAVT_TRACE_INFO, NAVT_TRACE_CRITICAL
#define NAVT_TRACE_INFO_WARNING              NAVT_TRACE_INFO, NAVT_TRACE_WARNING
#define NAVT_TRACE_INFO_CAUTION              NAVT_TRACE_INFO, NAVT_TRACE_CAUTION
#define NAVT_TRACE_INFO_MILESTONE            NAVT_TRACE_INFO, NAVT_TRACE_MILESTONE
#define NAVT_TRACE_INFO_HIGH_REPORT          NAVT_TRACE_INFO, NAVT_TRACE_HIGH_REPORT
#define NAVT_TRACE_INFO_LOW_REPORT           NAVT_TRACE_INFO, NAVT_TRACE_LOW_REPORT


/*! \brief Log for function entry. */
#if NAVT_DEBUG_LEVEL >= 9
#define NAVT_LOG_ENTRY() \
            NAVT_LOG_TRACE((NAVT_TRACE_INFO, NAV_TRACE_ENTRY, "Entry"))
#else
#define NAVT_LOG_ENTRY()
#endif

/*! \brief Logs for function exit with return status. */
#if NAVT_DEBUG_LEVEL >= 8
#define NAVT_LOG_EXIT() \
            NAVT_LOG_TRACE((NAVT_TRACE_INFO, NAV_TRACE_ENTRY, "Exit"))

#else
#define NAVT_LOG_EXIT(status)
#endif

/*! \brief  Logs for high severity. */
#if NAVT_DEBUG_LEVEL >= 6
#define NAVT_LOG_HIGH_REPORT(message)     NAVT_LOG_TRACE(message)
#else
#define NAVT_LOG_HIGH_REPORT(message)
#endif

/*! \brief  Logs for less severity. */
#if NAVT_DEBUG_LEVEL >= 5
#define NAVT_LOG_LOW_REPORT(message)      NAVT_LOG_TRACE(message)
#else
#define NAVT_LOG_LOW_REPORT(message)
#endif

/*! \brief  Logs for cautious case. */
#if NAVT_DEBUG_LEVEL >= 4
#define NAVT_LOG_CAUTION(message)           NAVT_LOG_TRACE(message)
#else
#define NAVT_LOG_CAUTION(message)
#endif

/*! \brief  Log for warning case. */
#if NAVT_DEBUG_LEVEL >= 3
#define NAVT_LOG_WARNING(message)           NAVT_LOG_TRACE(message)
#else
#define NAVT_LOG_WARNING(message)
#endif

/*! \brief  Logs for vital case. */
#if NAVT_DEBUG_LEVEL >= 2
#define NAVT_LOG_CRITICAL(message)           NAVT_LOG_TRACE(message)
#else
#define NAVT_LOG_CRITICAL(message)
#endif

/*! \brief  Log for deadly case. */
#if NAVT_DEBUG_LEVEL >= 1
#define NAVT_LOG_FATAL(message)                NAVT_LOG_TRACE(message)
#else
#define NAVT_LOG_FATAL(message)
#endif

void* NAVT_PORT_malloc(NAVT_ULONG num_of_bytes);

void NAVT_PORT_free(void *mem_addr);

#endif
