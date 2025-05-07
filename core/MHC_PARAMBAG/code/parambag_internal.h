/*****************************************************************************
*  Copyright (c) 2001       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : MH Core
*  Task/Module Name    : Navigator Internal header file
*  File Name           : Navigator_internal.h
*  Author              : Chandrashekar D Kadlajji 
*  Originated          : 05/11/2008
*
*  Description         : All NAV Internal defines, enums, structures and
*                        function prototype
*
******************************************************************************/

#ifndef __INC_NAVIGATOR_INTERNAL__
#define __INC_NAVIGATOR_INTERNAL__

/* Component id for debug logs */
extern PARAMBAG_ULONG g_PARAMBAG_logging_id;

/* Function name declarations only if debug is enabled */
#if PARAMBAG_DEBUG_LEVEL > 0
#define PARAMBAG_FUNCTION_NAME                   PARAMBAG_function_name
#define PARAMBAG_LOG_DECLARE_FUNCTION(function)  char *PARAMBAG_function_name = function
#else
#define PARAMBAG_FUNCTION_NAME
#define PARAMBAG_LOG_DECLARE_FUNCTION(function)
#endif



/*! \brief Internal macros to increase readability. */
#define PARAMBAG_TRACE_INFO              PARAMBAG_FILE_NAME,PARAMBAG_FUNCTION_NAME, PARAMBAG_LINE_NUMBER
#define PARAMBAG_TRACE_INFO_FATAL        PARAMBAG_TRACE_INFO, PARAMBAG_TRACE_FATAL
#define PARAMBAG_TRACE_INFO_CRITICAL     PARAMBAG_TRACE_INFO, PARAMBAG_TRACE_CRITICAL
#define PARAMBAG_TRACE_INFO_WARNING      PARAMBAG_TRACE_INFO, PARAMBAG_TRACE_WARNING
#define PARAMBAG_TRACE_INFO_CAUTION      PARAMBAG_TRACE_INFO, PARAMBAG_TRACE_CAUTION
#define PARAMBAG_TRACE_INFO_MILESTONE    PARAMBAG_TRACE_INFO, PARAMBAG_TRACE_MILESTONE
#define PARAMBAG_TRACE_INFO_HIGH_REPORT  PARAMBAG_TRACE_INFO, PARAMBAG_TRACE_HIGH_REPORT
#define PARAMBAG_TRACE_INFO_LOW_REPORT   PARAMBAG_TRACE_INFO, PARAMBAG_TRACE_LOW_REPORT


/*! \brief Log for function entry. */
#if PARAMBAG_DEBUG_LEVEL >= 9
#define PARAMBAG_LOG_ENTRY() \
            PARAMBAG_LOG_TRACE((PARAMBAG_TRACE_INFO, PARAMBAG_TRACE_ENTRY, "Entry"))
#else
#define PARAMBAG_LOG_ENTRY()
#endif

/*! \brief Logs for function exit with return status. */
#if PARAMBAG_DEBUG_LEVEL >= 8
#define PARAMBAG_LOG_EXIT() \
            PARAMBAG_LOG_TRACE((PARAMBAG_TRACE_INFO, PARAMBAG_TRACE_EXIT, "Exit"))
            
#else
#define PARAMBAG_LOG_EXIT()
#endif


/*! \brief  Logs for highseverity. */
#if PARAMBAG_DEBUG_LEVEL >= 6
#define PARAMBAG_LOG_HIGH_REPORT(message)  PARAMBAG_LOG_TRACE(message)
#else
#define PARAMBAG_LOG_HIGH_REPORT(message)
#endif

/*! \brief  Logs for less severity. */
#if PARAMBAG_DEBUG_LEVEL >= 5
#define PARAMBAG_LOG_LOW_REPORT(message)  PARAMBAG_LOG_TRACE(message)
#else
#define PARAMBAG_LOG_LOW_REPORT(message)
#endif

/*! \brief  Logs for cautious case. */
#if PARAMBAG_DEBUG_LEVEL >= 4
#define PARAMBAG_LOG_CAUTION(message)     PARAMBAG_LOG_TRACE(message)
#else
#define PARAMBAG_LOG_CAUTION(message)
#endif

/*! \brief  Log for warning case. */
#if PARAMBAG_DEBUG_LEVEL >= 3
#define PARAMBAG_LOG_WARNING(message)     PARAMBAG_LOG_TRACE(message)
#else
#define PARAMBAG_LOG_WARNING(message)
#endif

/*! \brief  Logs for vital case. */
#if PARAMBAG_DEBUG_LEVEL >= 2
#define PARAMBAG_LOG_CRITICAL(message)    PARAMBAG_LOG_TRACE(message)
#else
#define PARAMBAG_LOG_CRITICAL(message)
#endif

/*! \brief  Log for deadly case. */
#if PARAMBAG_DEBUG_LEVEL >= 1
#define PARAMBAG_LOG_FATAL(message)       PARAMBAG_LOG_TRACE(message)
#else
#define PARAMBAG_LOG_FATAL(message)
#endif


/***************************Navigator Events**************************/

#define PARAMBAG_EV_NEW_WORK                                      (1)


/***************************Navigator Task **************************/

typedef enum _PARAMBAG_INT_payload_type_
{
    PARAMBAG_INT_PAYLOAD_TYPE_INVALID,
    PARAMBAG_INT_PAYLOAD_TYPE_START_DEVICE_DISCOVERY,
    PARAMBAG_INT_PAYLOAD_TYPE_STOP_DEVICE_DISCOVERY
}PARAMBAG_INT_PAYLOAD_TYPE;



typedef void (*PARAMBAG_INT_EventHandler) (void* pHandler_param);


/* Definitions of the payload structures */
typedef struct _PARAMBAG_int_payload_
{
    PARAMBAG_INT_PAYLOAD_TYPE type;
    void* pHandler_param;    
    PARAMBAG_INT_EventHandler handler;
}PARAMBAG_INT_PAYLOAD;

#endif

