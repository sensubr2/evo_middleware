/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : PPM
*  Task/Module Name    : PPM Timer support
*  File Name           : ppm_timer.c
*  Author              : Shrinivas Kamath M
*  Originated          :
*
*  Description         : System timer / alarm instance creation for PPM
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "type.h"
#include "device.h"

/* cmcf includes */
#include "diag_log.h"
#include "system_common.h"
#include "systemalarm.h"

/* API includes */
#include "apippm.h"

/* PPM Internal includes */
#include "ppm_internal.h"
#include "ppm_agents.h"
#include "ppm_timer.h"
#include "ppm_event.h"
#include "ppm_task.h"
#include "ppm_log.h"
#include "ucos.h"
#include "ndstypes.h"

#define PPM_SYSTIME_IN_MS(sec)                  (1000U * sec)

/* For testing timers we need access to static functions from this file */
/* Any better method please suggest                                     */
#ifdef UNIT_TEST_BUILD
#define static
#endif

/*--------------------- S T A T I C --------------------------*/
static void SecTimer_GetDefaultParams(
                                SYSTEMALARM_ALARM_INFO       *ppm_timer);

/* For fixing Warning Type - [-Wpointer-to-int-cast] */
#ifdef ENABLE_LP64_SUPPORT
static void PPM_SecTimer_ExpiryClBk(
                                SYSTEMALARM_ALARM_HANDLE      handle,
                                uintptr_t                      user_data);
#else
static void PPM_SecTimer_ExpiryClBk(
                                SYSTEMALARM_ALARM_HANDLE      handle,
                                uint32_t                      user_data);
#endif

static SYSTEMALARM_ALARM_HANDLE g_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
static char *g_alarm_user_data = {"PPM_Timer"};
static OS_EVENT* timer_lock = NULL;

/******************************************************************************
*  Function Name : PPM_SecTimer_CreateSemaphore
******************************************************************************/
/*!
*  \brief         Create timer lock for expiry handler.
*
*  \param[in]     None
*
*  \return        None
*
******************************************************************************/
void PPM_SecTimer_CreateSemaphore(void)
{
    timer_lock = OSSemCreate(1);
}

/******************************************************************************
*  Function Name : PPM_SecTimer_Create
******************************************************************************/
/*!
*  \brief         Create 1 sec timer with system util alarm.
*
*  \param[in]     None
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_SecTimer_Create(void)
{
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    SYSTEMALARM_ALARM_INFO ppm_timer = { { { 0 } } };
    NDS_UBYTE sem_status     = NOT_OK;

    OSSemPend(timer_lock, 0, &sem_status);
    SecTimer_GetDefaultParams(&ppm_timer);

    sys_status = SYSTEMALARM_Set(&ppm_timer, &g_alarm_handle);

    OSSemPost(timer_lock);

    int_status = (sys_status == SYSTEMALARM_STATUS_OK) ? PPM_INT_STATUS_OK : PPM_INT_STATUS_NOT_OK;

    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_SecTimer_ExpiryHandler
******************************************************************************/
/*!
*  \brief         Timer expiry handler, in PPM context.
*
*  \param[in]     None
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
void PPM_SecTimer_ExpiryHandler(void)
{
    PPM_SecTimer_Create();
    PPM_Agent_NotifySecExpiry();
}

/* @brief : Create one sec system alaram timer params */
static void SecTimer_GetDefaultParams(
                                SYSTEMALARM_ALARM_INFO       *ppm_timer)
{
    /* relative sys timer params */
    ppm_timer->is_absolute = false;
    ppm_timer->alarm_data.rel_info.callback = PPM_SecTimer_ExpiryClBk;
    ppm_timer->alarm_data.rel_info.is_repeating = false;
    ppm_timer->alarm_data.rel_info.timeout = PPM_SYSTIME_IN_MS(1U);
/* For fixing Warning Type - [-Wpointer-to-int-cast] */
#ifdef ENABLE_LP64_SUPPORT
    ppm_timer->alarm_data.rel_info.user_data = (uintptr_t)g_alarm_user_data;
#else
    ppm_timer->alarm_data.rel_info.user_data = (uint32_t)g_alarm_user_data;
#endif
}

/* @brief : Sec expiry callback from SYSTEMALARM, self post to PPM */

/* For fixing Warning Type - [-Wpointer-to-int-cast] */
#ifdef ENABLE_LP64_SUPPORT
static void PPM_SecTimer_ExpiryClBk(
                                SYSTEMALARM_ALARM_HANDLE      handle,
                                uintptr_t                      user_data)
#else
static void PPM_SecTimer_ExpiryClBk(
                                SYSTEMALARM_ALARM_HANDLE      handle,
                                uint32_t                      user_data)
#endif
{
    NDS_UBYTE sem_status     = NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_SecTimer_ExpiryClBk"));

    if ((handle == g_alarm_handle) &&
/* For fixing Warning Type - [-Wpointer-to-int-cast] */
#ifdef ENABLE_LP64_SUPPORT
        (user_data == (uintptr_t)g_alarm_user_data))
#else
        (user_data == (uint32_t)g_alarm_user_data))
#endif
    {
        OSSemPend(timer_lock, 0, &sem_status);
        PPM_PostEventToPPMTask(PPM_EVENT_TIMER_EXPIRED, NULL, 0U);
        g_alarm_handle = SYSTEMALARM_HANDLE_ILLEGAL;
        OSSemPost(timer_lock);
    }
    else
    {
        /* do nothing */
        PPM_LOG_FATAL(("Unknown timer callback"));
    }
}

