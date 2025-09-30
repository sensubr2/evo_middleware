/*****************************************************************************
*  Copyright (c) 2004  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    NDS Core
*  Task/Module Name    :    Xdebug interface for application
*  File Name           :    apixdbg.h
*  Author              :
*  Creation Date       :    17/10/08
*
*  Description         :    This header file contains severity levels and
*                           functions prototypes
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.1  $$Author:              $$Date:   oct 17 2008 13:00:00  $
*
******************************************************************************/
#ifndef APIXDBG_INCLUDED
#define APIXDBG_INCLUDED

/*! \file apixdbg.h
 *  \brief Interface to application for Xdebug.
 *
 *  This file contains the severity levels and funtion prototypes required
 *  for application for Xdebug
 *
 */

typedef void* var_list;

#ifndef APITYPE_H
typedef USHORT STATUS;
#endif

 /******************
 * Severity Levels *
 ******************/
 /*!  \ingroup apixdbg_severity_levels
 *  @{
 */
/* these are Xdebug severity levels */
#define CORE_SEVERITY_FATAL         ((ULONG)(0x0)) /* Anything from which the STB cannot recover */
#define CORE_SEVERITY_CRITICAL      ((ULONG)(0x1)) /* Critical errors from which there is no recovery code */
#define CORE_SEVERITY_WARNING       ((ULONG)(0x2)) /* Intended for errors from which the component can recover */
#define CORE_SEVERITY_CAUTION       ((ULONG)(0x3)) /* Should be used for any unexpected flow */
#define CORE_SEVERITY_MILESTONE     ((ULONG)(0x4)) /* To report major events in normal flow (this is called NOTICE) */
#define CORE_SEVERITY_LOW_REPORT    ((ULONG)(0x5)) /* For normal trace messages (this is called DEBUG) */
#define CORE_SEVERITY_HIGH_REPORT   ((ULONG)(0x6)) /* For normal trace messages (this is called API) */
#define CORE_SEVERITY_LEVEL_ALL_OLD ((ULONG)(0x7))
#define CORE_SEVERITY_LEVEL_MSG     ((ULONG)(0x8)) /* Asyncronous Message */
#define CORE_SEVERITY_LEVEL_API     ((ULONG)(0x9)) /* API Flow */
#define CORE_SEVERITY_LEVEL_EVN     ((ULONG)(0xA)) /* Events */
#define CORE_SEVERITY_LEVEL_UD_0    ((ULONG)(0xB)) /* Per internal User Definition */
#define CORE_SEVERITY_LEVEL_UD_1    ((ULONG)(0xC))
#define CORE_SEVERITY_LEVEL_UD_2    ((ULONG)(0xD))
#define CORE_SEVERITY_LEVEL_UD_3    ((ULONG)(0xE))
#define CORE_SEVERITY_LEVEL_UD_4    ((ULONG)(0xF))

/* CORE makes use of UD severity levels as the internal levels are not mathcing with any other and
 * Xdebug is providing the User Defined severity levels. So, we can make use of them            */
/* CORE internally used severity levels */
#define CORE_SEVERITY_NONE          CORE_SEVERITY_LEVEL_ALL_OLD   /* This is to use when no other severity level matches */
#define CORE_SEVERITY_ENTRY         CORE_SEVERITY_HIGH_REPORT     /* Entry level for CORE */
#define CORE_SEVERITY_EXIT          CORE_SEVERITY_HIGH_REPORT     /* Exit level for CORE */

#define    XDBG_BIT_ID(g)        ( ((ULONG)1) << g )
 /*! @}  */

 /**********
 * defines *
 ***********/
 /*!  \ingroup apixdbg_defines
 *  @{
 */
 #define INVALID_COMP_ID 0xFF
/* Level Flags */
/* These flags are ORed with flags parameter in APIDebug function(flags parameter is combination of severity level and level flag) */
#define CORE_BINARY_DATA_FLAG           (0x80000000uL)    /* Binary data will be printed specially (eventually UDP
                                                                                                   for the Milestones -- currently, it's dumped to the serial port */
#define CORE_UART_MSG_FLAG              (0x40000000uL)    /* If this flag is set in msg_flag, it will be written also to UART (it is important in case D2D is used) */

#define CORE_NO_ENCRYPT_FLAG            (0x20000000uL)    /* If this flag is set, do not encrypt this message */

#define CORE_NO_STACK_CK_FLAG           (0x10000000uL)    /* If this flag is set, do no stack check will be done */

#define CORE_POPUP_EPG_FLAG             (0x10000000uL)    /* In case of EPG only, will be used for POPUP usage */

#define CORE_ENCRYP_DONE_FLAG           (0x08000000uL)    /* Encryption was done on this msg */

#define CORE_LABU_MSG_FLAG              (0x04000000uL)    /* like CORE_UART_MSG_FLAG, but only in case of LAB debugging, while CORE_UART_MSG_FLAG will be used in the field as well. (for example for "WAD" EPG msgs) */

#define CORE_TO_DO_ENCRYPTION           (CORE_NO_ENCRYPT_FLAG | CORE_ENCRYP_DONE_FLAG)

#define CORE_RAW_MSG_FLAG               (0x02000000uL)    /* This msg shuld be printed RAW - no new lines or headers */

#define CORE_TIME_STAMP_FLAG            (0x01000000uL)    /* This msg has the time stamp info */

#define CORE_ABORT_FLAG                 (0x00800000uL)  /* This message is an abort */

#define CORE_KERNEL_CONTEXT_FLAG        (0x00400000uL)  /* The message is coming in the kernel context; don't use reentrent protection */

/* Useful Shortcuts for registration. Fatal is always enabled. */
/* EWCM------ */
#define IMPORTANT_DBG \
    (XDBG_BIT_ID(CORE_SEVERITY_CRITICAL) | XDBG_BIT_ID(CORE_SEVERITY_WARNING) | XDBG_BIT_ID(CORE_SEVERITY_CAUTION) | XDBG_BIT_ID(CORE_SEVERITY_MILESTONE))

/* EWCML----- */
#define NORMAL_DBG \
    (XDBG_BIT_ID(CORE_SEVERITY_CRITICAL) | XDBG_BIT_ID(CORE_SEVERITY_WARNING) | XDBG_BIT_ID(CORE_SEVERITY_CAUTION) | XDBG_BIT_ID(CORE_SEVERITY_MILESTONE) | XDBG_BIT_ID(CORE_SEVERITY_LOW_REPORT))

/* EWCMLH---- */
#define EXTRA_DBG \
    (XDBG_BIT_ID(CORE_SEVERITY_CRITICAL) | XDBG_BIT_ID(CORE_SEVERITY_WARNING) | XDBG_BIT_ID(CORE_SEVERITY_CAUTION) | XDBG_BIT_ID(CORE_SEVERITY_MILESTONE) | XDBG_BIT_ID(CORE_SEVERITY_LOW_REPORT) | XDBG_BIT_ID(CORE_SEVERITY_HIGH_REPORT))

 /*! @}  */
#ifdef BOOTUP_PROFILING_ENABLED
#define MAX_FUNC_NAME_LENGTH      (40)

typedef struct _init_tasks
{
    UBYTE fun_name[MAX_FUNC_NAME_LENGTH];
    USHORT time_taken;
}INIT_TASKS;

#endif

typedef enum mw_services_component_id
{
    MW_SERVICES_NONE = 0,
    MW_SERVICES_FLM,
    MW_SERVICES_NW_WRAPPER,
    MW_SERVICES_RTSP,
    MW_SERVICES_UPNP,
    MW_SERVICES_NAV,
    MW_SERVICES_PARAMBAG
}MW_SERVICES_COMPONENT_ID;

 /*********
 * Protos *
 **********/
  /*! \ingroup apixdbg_functions
 * @{
 */

 /*****************************************************************************
 *
 *  Function Name : APIRegisterCompXDebug
 *
 *****************************************************************************/
 /*!
 * \brief              This is an interface API to register the components with
 *                     XDEBUG module for logging the debugs into HDD.
 *
 * \param[in]          comp_name         Name of the component to be registered
 * \param[out]         comp_id           Component ID(returned by XDEBUG module
 *                                       after registration)
 * \param[in]          enabled           The XDEBUG status of the  component
 * \param[in]          default_levels    The default severity level
 * \param[in]          version_string    Reserved for future use
 * \param[in]          unit_test_cb      Reserved for future use
 * \todo               version_string and unit_test_cb
 *
 * \return             STATUS            OK - if component_id and component_name
 *                                                                  are not NULL
 *                                       INVALID_PARAMETER - if component_id and
 *                                                           component_name NULL
 * \sa                   xdbg_if_severity_levels
 *
 ******************************************************************************/

STATUS APIRegisterCompXDebug(const char *comp_name, UBYTE *comp_id, UBYTE enabled, ULONG default_levels, const char *version_string, void *unit_test_cb);

 /*****************************************************************************
 *
 *  Function Name : APISnPrintf
 *
 *****************************************************************************/
 /*!
 * \brief           This API is used to copy a formatted string to an allocated
 *                  buffer of specified length. It takes the input format string
 *                  and argument list, converts them into a single string and
 *                  then copies it into the input buffer.The API returns the
 *                  length of the formatted string actually copied to the buffer.
 *                  If the converted string size is greater than the buffer size
 *                  then the return value is the length that would have been
 *                  copied if the buffer was sufficiently large.
 *
 * \param[in]       buffer           text to be copied
 * \param[in]       max_len          max length of the buffer
 * \param[in]       format, ...      variable number of arguments
 *
 * \return          number of characters copied to the buffer
 *
 ******************************************************************************/

LONG APISnPrintf(char *buffer, size_t max_len, const char *format, ...);

/*****************************************************************************
 *
 *  Function Name : APIVsnPrintf
 *
 *****************************************************************************/
 /*!
 * \brief           This API is used to copy a formatted string to an allocated
 *                  buffer of specified length. It takes the input format string
 *                  and argument list, converts them into a single string and
 *                  then copies it into the input buffer.The API returns the
 *                  length of the formatted string actually copied to the buffer.
 *                  If the converted string size is greater than the buffer size
 *                  then the return value is the length that would have been
 *                  copied if the buffer was sufficiently large.
 *
 * \param[in]          buffer           text to be copied
 * \param[in]          max_len          max length of the buffer
 * \param[in]          format           format string and specifiers
 *                     args             address of va_list of arguments
 *
 * \return             number of characters copied to the buffer
 *
 ******************************************************************************/

LONG APIVsnPrintf(char *buffer, size_t max_len, const char *format, var_list args);

 /*****************************************************************************
 *
 *  Function Name : APIDebug
 *
 *****************************************************************************/
 /*!
 * \brief              This API takes the debug information from application
 *                     and logs the same onto RS232 or HDD.
 *
 * \param[in]          comp_id           The ID of the component which gives
 *                                       the log
 * \param[in]          file_name         Name of the file from where log is
 *                                       captured
 * \param[in]          func_name         Name of the function from where log
 *                                       is captured
 * \param[in]          line              Line number of the debug statement
 * \param[in]          flags             Flag specifies the severity level and
 *                                       the format info. Refer the Action
 *                                       below for more info.
 * \param[in]          format, …         Debug information.
 *
 * \return             STATUS            OK - if component_id valid
 *                                       INVALID_PARAMETER - If comp_id is INVALID_COMP_ID
 * \sa                   xdbg_if_severity_levels and xdbg_if_defines
 *
 ******************************************************************************/

STATUS APIDebug(UBYTE comp_id, char * file_name, char * func_name, ULONG line, ULONG flags, const char *format, ...);

 /*****************************************************************************
 *
 *  Function Name : MWServicesDebug
 *
 *****************************************************************************/
 /*!
 * \brief              This function takes the debug information from FLM,RTSP,NW Wrapper,...etc
 *                     and logs the same onto RS232 or HDD.
 *
 * \param[in]          mw_comp_id        Name of the component from where log is captured.
 * \param[in]          file_name        Name of the file from where log is
 *                                       captured
 * \param[in]          line              Line number of the debug statement
 * \param[in]          func_name         Name of the function from where log
 *                                       is captured
 * \param[in]          msg, …         Debug information.
 *
 * \return             None.
 *
 ******************************************************************************/
void MWServicesDebug(MW_SERVICES_COMPONENT_ID mw_comp_id, const char* file_name, long line, const char * fun_name, const char *msg, ...);

 /*! @}  */

#ifdef BOOTUP_PROFILING_ENABLED


/*****************************************************************************
 *
 *  Function Name : DEBUG_UpdateBootupTime
 *
 *****************************************************************************/
 /*!
 * \brief              This API takes the bootup events information from core 
 *                     and updates the structure allocated for bootup details.
 *
 *
 * \param[in]          boot_up_event     Name of the events.
 *                                     
 * \param[in]          comp_name         Name of the respective component
 *
 ******************************************************************************/

void Debug_UpdateBootupTime(UBYTE* boot_up_event, UBYTE* comp_name);


/*****************************************************************************
 *
 *  Function Name : API_SetApplicationDataToCore
 *
 *****************************************************************************/
 /*!
 * \brief              This API takes the bootup events information from Application  
 *                     and updates the respective structure allocated.
 *
 *
 * \param[in]          no_of_function     Total Number of functions profiled in application 
 *                                     
 * \param[in]          init_functions         Array of structure havingName of the functions 
 *                                                       and the time taken for their execution.
 ******************************************************************************/

void API_SetApplicationDataToCore(USHORT no_of_function,struct _init_tasks *init_functions);

#endif

#endif /* APIXDBG_INCLUDED */

