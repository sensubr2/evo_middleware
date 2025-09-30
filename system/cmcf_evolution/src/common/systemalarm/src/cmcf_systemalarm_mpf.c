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
* Project Name     : System Alarm
* Task/Module Name : Common Middleware Components Framework.
* File Name        : cmcf_systemalarm.c
* Author           : Sairam G
* Originated       :
*
* Description      : Interface related to alarm .
*
******************************************************************************/
/* ANSI includes */
/*lint -e129 -e745 -e578 -e10 -e101 -e132 */
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
/*lint +e129 +e745 +e578 +e10 +e101 +e132 */

/* Intermodule includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemutil_thread.h"

/* Intramodule includes */
#include "systemalarm.h"
#include "systemalarm_private.h"

/******************************************************************************
 *****************************Defines******************************************
 ******************************************************************************/

/*!< \brief Name of the SYSTEMALARM component */
#define SYSTEMALARM_NAME "SYSTEMALARM"
/*!< \brief Version of the SYSTEMALARM component */
#define SYSTEMALARM_VERSION_STR "1.0.0"

#define CMCF_ALARM_THREAD_NAME "ALARM"

#define CMCF_ALARM_CONFIG_FILE "systemalarm.cfg"


/******************************************************************************
 *****************************Static Variables*************************************
 ******************************************************************************/

/*!< \brief Component id for debug logs */
uint8_t                      g_alarm_logging_id;
/*!< \brief alarm initialization should happen only once */
static uint8_t                      f_alarm_init_cnt = 0U;

/*!< \brief alarm thread */
static SYSTEMUTIL_THR_Thread_t      f_cmcf_alarm_thread = SYSTEMUTIL_THR_INITIALIZER;

/*******************************STATIC FUNCTIONS******************************************/

static SYSTEM_STATUS SYSTEM_ALARM_InitDiag(void);

/******************************************************************************
 *  Function Name : SYSTEM_ALARM_InitDiag
 *****************************************************************************/
 /*!
 *  \brief         This function Registers with DIAG
 *
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  DIAG_LOG_STATUS_SUCCESS - Diag registered successfully.
 *                  DIAG_LOG_STATUS_FAILURE - Failed to register.
 *
 *  \pre           System Alarm should not be intialized
 *
 *  \post          System Alarm should register with DIAG
 *****************************************************************************/
static SYSTEM_STATUS SYSTEM_ALARM_InitDiag(void)
{
    SYSTEM_STATUS status = DIAG_LOG_STATUS_SUCCESS;
    uint32_t      alarm_logging_id = SYSTEMALARM_COMP_ID;

    DIAG_DECLARE_FUNCTION("SYSTEM_ALARM_InitDiag");
    DIAG_LOG_FN_ENTRY(g_alarm_logging_id);

    if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_Init())
    {
        DIAG_LOG_ERROR(g_alarm_logging_id, ("DIAG_LOG_Init Failed"));
    }
    else
    {
        status = DIAG_LOG_RegisterTraceSegment(
                                        (const char*)"CMCF_Systemalarm",
                                        0U,
                                        NULL,
                                        &alarm_logging_id );
        if(DIAG_LOG_STATUS_SUCCESS == status)
        {
            g_alarm_logging_id = (uint8_t)alarm_logging_id;
        }
        else
        {
            DIAG_LOG_ERROR(g_alarm_logging_id, ("DIAG_LOG_RegisterTraceSegment Failed"));
            status = DIAG_LOG_STATUS_FAILURE;
        }
    }

    return (status);
}

/******************************************************************************
 *  Function Name : SYSTEMALARM_Set
 *****************************************************************************/
 /*!
 *  \brief         This function Sets Alarm with RTC in milli seconds
 *
 *  \param[in]     info - The Alarm Info is stored in this
 *  \param[out]    handle - Unique Alarm handle returned by RTC
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMALARM_STATUS_OK - The alarm was set successfully.
 *                  SYSTEMALARM_LIMIT_REACHED - There are no free alarms available
 *                                          in the system.
 *                  SYSTEMALARM_TIME_NOT_AVAILABLE - System time is not
 *                                          available (for absolute alarms).
 *                  SYSTEMALARM_STATUS_FAILED - The function has failed for a
 *                                          different reason.
 *                  SYSTEMALARM_STATUS_INVALID_PARAMS - Invalid parameters passed
 *
 *  \pre           System Alarm should be intialized
 *
 *  \post          Alarm will be set with RTC
 *****************************************************************************/
SYSTEM_STATUS SYSTEMALARM_Set (
                        const SYSTEMALARM_ALARM_INFO *info,
                        SYSTEMALARM_ALARM_HANDLE *handle )
{
    SYSTEM_STATUS       status = SYSTEMALARM_STATUS_OK;
    SYSTEMTIME_TIMEDATE current_time = 0U;
    ALARM_STATUS        timer_status = ALARM_NOT_OK;
    uint32_t            timeout = 0U;
    bool                loop_ctrl_flag = false;/* Do not alter */

    DIAG_DECLARE_FUNCTION("SYSTEMALARM_Set");
    DIAG_LOG_FN_ENTRY(g_alarm_logging_id);

    do
    {
        /* Check if alarm module is initialized */
        if(!f_alarm_init_cnt)
        {
            status = SYSTEMALARM_STATUS_FAILED;
            DIAG_LOG_ERROR(g_alarm_logging_id, ("Alarm Not Initialized"));
            break;
        }

        /* Check if input is valid */
        if((NULL == info) || (NULL == handle))
        {
            status = SYSTEMALARM_STATUS_INVALID_PARAMS;
            DIAG_LOG_ERROR(g_alarm_logging_id, ("Invalid input"));
            break;
        }

        if(true == info->is_absolute)
        {
            status = SYSTEMTIME_GetTime(&current_time);    /* Get current time */

            if(SYSTEMTIME_STATUS_OK != status)
            {
                status = SYSTEMALARM_TIME_NOT_AVAILABLE;
                DIAG_LOG_ERROR(g_alarm_logging_id, ("Time is not available"));
                break;
            }

            if(info->alarm_data.abs_info.timeout < current_time)
            {
                status = SYSTEMALARM_STATUS_FAILED;
                DIAG_LOG_ERROR(g_alarm_logging_id, ("Alarm set to past time"));
                break;
            }

            /* convert abs time to ticks */
            timeout = (info->alarm_data.abs_info.timeout - current_time);
            /* Actual alarm set call */
            timer_status = SetTimerCallbackWithUserData(timeout,
                                               (ALARM_TAG)info->alarm_data.abs_info.user_data,
                                               (CMCF_TIMER_CALLBACK)(info->alarm_data.abs_info.callback),
                                               handle);

            if(ALARM_OK != timer_status)
            {
                if(ALARM_TIMER_NOT_SET == timer_status)
                {
                    status = SYSTEMALARM_LIMIT_REACHED;
                }
                else
                {
                    status = SYSTEMALARM_STATUS_FAILED;
                }
                /* Increase alarm array size (NUM_OF_TIMERS) in rtc.h */
                DIAG_LOG_ERROR(g_alarm_logging_id,
                            ("SetTimerCallbackWithUserData failed status 0x%X", timer_status));
                break;
            }
        }
        else    /* Relative alarm */
        {
            /* This gets time in ticks */
            timeout = info->alarm_data.rel_info.timeout;       /* convert msec to ticks */

            timer_status = SetTimerCallbackWithUserData(timeout,
                                               (ALARM_TAG)info->alarm_data.rel_info.user_data,
                                               (CMCF_TIMER_CALLBACK)(info->alarm_data.rel_info.callback),
                                               handle);

            if(ALARM_OK != timer_status)
            {
                if(ALARM_TIMER_NOT_SET == timer_status)
                {
                    status = SYSTEMALARM_LIMIT_REACHED;
                }
                else
                {
                    status = SYSTEMALARM_STATUS_FAILED;
                }
                /* Increase alarm array size (NUM_OF_TIMERS) in rtc.h */
                DIAG_LOG_ERROR(g_alarm_logging_id,
                            ("SetTimerCallbackWithUserData failed status 0x%X", timer_status));
                break;
            }
        }
    }while(loop_ctrl_flag);

    DIAG_LOG_FN_EXIT(g_alarm_logging_id, status);

    return(status);
}

/******************************************************************************
 *  Function Name : SYSTEMALARM_Cancel
 *****************************************************************************/
 /*!
 *  \brief         This function Sets Alarm with RTC in milli seconds
 *
 *  \param[in]     info - The Alarm Info is stored in this
 *  \param[out]    handle - Unique Alarm handle returned by RTC
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMALARM_STATUS_OK - The alarm was cancelled successfully
 *                  SYSTEMALARM_INVALID_HANDLE - The alarm handle passed is invalid.
 *
 *  \pre           System Alarm should be intialized
 *
 *  \post          Alarm will be set with RTC
 *****************************************************************************/
SYSTEM_STATUS SYSTEMALARM_Cancel(SYSTEMALARM_ALARM_HANDLE handle)
{
    SYSTEM_STATUS status = SYSTEMALARM_STATUS_OK;
    ALARM_STATUS  timer_status = ALARM_NOT_OK;
    bool          loop_ctrl_flag = false;

    DIAG_DECLARE_FUNCTION("SYSTEMALARM_Cancel");
    DIAG_LOG_FN_ENTRY(g_alarm_logging_id);

    do
    {
        /* Check if alarm module is initialized */
        if(!f_alarm_init_cnt)
        {
            status = SYSTEMALARM_STATUS_FAILED;
            DIAG_LOG_ERROR(g_alarm_logging_id, ("Alarm Not Initialized"));
            break;
        }

        /* Check if input is valid */
        DIAG_LOG_INFO(g_alarm_logging_id, ("Handle Req For Cancel 0x%X", handle));

        if(ALARM_OK != (timer_status = CancelAlarmWithUserData((uint32_t)handle)))
        {
            DIAG_LOG_ERROR(g_alarm_logging_id, ("Timer Cancel Failed 0x%X status %u",
                                    handle, timer_status));
            status = SYSTEMALARM_INVALID_HANDLE;
        }
    }while(loop_ctrl_flag);

    DIAG_LOG_FN_EXIT(g_alarm_logging_id, status);

    return (status);
}

/******************************************************************************
 *  Function Name : SYSTEMALARM_Init
 *****************************************************************************/
 /*!
 *  \brief         This function Initializes System Alarm
 *
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMALARM_STATUS_OK if completed successfully.
 *                  SYSTEMALARM_STATUS_FAILED The function has failed.
 *
 *  \pre           System Alarm may not have been intialized
 *
 *  \post          System Alarm should be intialized if not
 *****************************************************************************/
SYSTEM_STATUS SYSTEMALARM_Init(void)
{
    SYSTEM_STATUS status = SYSTEMALARM_STATUS_FAILED;

    DIAG_DECLARE_FUNCTION("SYSTEMALARM_Init");
    DIAG_LOG_FN_ENTRY (g_alarm_logging_id);

    if(!f_alarm_init_cnt)
    {
        if(DIAG_LOG_STATUS_SUCCESS != (status = SYSTEM_ALARM_InitDiag()))
        {
#ifdef CDI
            printf("SYSTEMALARM_InitDiag Failed 0x%X\n", status);
#endif
        }
        else if(SYSTEMUTIL_STATUS_OK != (status = SYSTEMUTIL_THR_Init()))
        {
            DIAG_LOG_FATAL(g_alarm_logging_id, ("SYSTEMUTIL_THR_Init Failed 0x%X", status));
        }
        else if(SYSTEMUTIL_STATUS_OK != (status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(
                                                  &f_cmcf_alarm_thread,
                                                  CMCF_ALARM_CONFIG_FILE,
                                                  CMCF_ALARM_THREAD_NAME)))
        {
            DIAG_LOG_FATAL(g_alarm_logging_id, ("SYSTEMUTIL_THR_InitThreadParamFromConfigFile Failed 0x%X", status));
        }
        else if(SYSTEMUTIL_STATUS_OK != (status = SYSTEMUTIL_THR_Create(
                                                  &f_cmcf_alarm_thread,
                                                  CMCF_ALARM_THREAD_NAME,
                                                  AlarmThread,
                                                  NULL,
                                                  NULL)))
        {
            DIAG_LOG_FATAL(g_alarm_logging_id, ("SYSTEMUTIL_THR_Create Failed 0x%X", status));
        }
        else
        {
            f_alarm_init_cnt = 1;

            status = SYSTEMALARM_STATUS_OK;
        }
    }
    else
    {
        status = SYSTEMALARM_STATUS_OK;
        f_alarm_init_cnt++;
    }

    DIAG_LOG_FN_EXIT(g_alarm_logging_id, status);
    return (status);
}

/******************************************************************************
 *  Function Name : SYSTEMALARM_Term
 *****************************************************************************/
 /*!
 *  \brief         This function Initializes System Alarm
 *
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMALARM_STATUS_OK if completed successfully.
 *                  SYSTEMALARM_STATUS_FAILED The function has failed.
 *
 *  \pre           System Alarm should be intialized
 *
 *  \post          It just terminates DIAG
 *****************************************************************************/
SYSTEM_STATUS SYSTEMALARM_Term(void)
{
    SYSTEM_STATUS status = SYSTEMALARM_STATUS_FAILED;

    DIAG_DECLARE_FUNCTION("SYSTEMALARM_Term");
    DIAG_LOG_FN_ENTRY(g_alarm_logging_id);

    if(f_alarm_init_cnt > 0)
    {
        f_alarm_init_cnt--;

        if(!f_alarm_init_cnt)
        {
            if(DIAG_LOG_STATUS_SUCCESS != (status = DIAG_LOG_UnregisterTraceSegment(g_alarm_logging_id)))
            {
                DIAG_LOG_ERROR(g_alarm_logging_id, ("DIAG_LOG_UnregisterTraceSegment Failed 0x%X", status));
            }
            else if(DIAG_LOG_STATUS_SUCCESS != (status = DIAG_LOG_Term()))
            {
                DIAG_LOG_ERROR(g_alarm_logging_id, ("DIAG_LOG_Term Failed 0x%X", status));
            }
            else
            {
                status = SYSTEMALARM_STATUS_OK;
            }
        }
        else
        {
            status = SYSTEMALARM_STATUS_OK;
        }
    }
    DIAG_LOG_FN_EXIT(g_alarm_logging_id, status);
    return (status);
}

/******************************************************************************
 *  Function Name : SYSTEMALARM_GetVersionString
 *****************************************************************************/
 /*!
 *  \brief         This function gets version string
 *
 *  \param[out]    version_string - version string will be returned
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMALARM_STATUS_OK if completed successfully.
 *                  SYSTEMALARM_STATUS_INVALID_PARAMS Invalid params are given.
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMALARM_GetVersionString(char *version_string)
{
    SYSTEM_STATUS status = SYSTEMALARM_STATUS_OK;

    if (version_string != NULL )
    {
        CREATE_VERSION_STRING(SYSTEMALARM_NAME, __DATE__, SYSTEMALARM_VERSION_STR, version_string);
    }
    else
    {
        status = SYSTEMALARM_STATUS_INVALID_PARAMS;
    }

    return (status);
}

