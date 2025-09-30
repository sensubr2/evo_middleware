/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : IVP/BYOUX
*  Task/Module Name    : Task Interfaces Implementation
*  File Name           : dpa_json_ref_ibsi_qc_task.c
*  Author              : :)
*  Originated          :
*
*  Description         : Implementation of Task interfaces.
*
******************************************************************************/
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>

/* cmcf includes */
#include "diag_log.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemitc_common.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemalarm.h"

/* API includes */
#include "apitype.h"

#include "ucos.h"
#include "coretask.h"
/* API includes */
#include "dpa_json_ref_common.h"
#include "apievent.h"
#include "dp_api.h"
#include "db_client_api.h"
#include "dpa_json_ref_ibsi_qc.h"
#include "dpa_json_ref_ibsi_qc_task.h"

#ifndef DP_IBSI_TASK_STACK_SIZE
#define DP_IBSI_TASK_STACK_SIZE             (8192U)
#endif /* DP_IBSI_TASK_STACK_SIZE */

#define DP_IBSI_TASK_PRIORITY               (225U)
#define DP_IBSI_MAX_PAYLOAD_SIZE            (SYSTEMITC_API_MAX_PAYLOAD_SIZE)

static SYSTEMUTIL_CTX_Context   g_ibsi_sysutil_context;
static SYSTEMITC_API_QUEUE      f_ibsi_ev_queue;
static SYSTEMUTIL_THR_Thread_t  f_ibsi_task_handle = SYSTEMUTIL_THR_INITIALIZER;

#define LOG_INFO(msg)       DIAG_LOG_INFO(g_dp_diag_segment_id, msg)
#define LOG_WARN(msg)       DIAG_LOG_WARN(g_dp_diag_segment_id, msg)
#define LOG_ERROR(msg)      DIAG_LOG_ERROR(g_dp_diag_segment_id, msg)
#define LOG_FATAL(msg)      DIAG_LOG_FATAL(g_dp_diag_segment_id, msg)
#define LOG_FN_ENTRY()      DIAG_DECLARE_FUNCTION(__func__); DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id)
#define LOG_FN_EXIT(status) DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status)

/******************* static functions declarations ***************************/

static void* DP_IBSI_Task(void);

static SYSTEM_STATUS DP_IBSI_CreateQueue(void);

static SYSTEM_STATUS DP_IBSI_CreateTask(void);

/******************* External functions declarations ***************************/

SYSTEM_STATUS DP_IBSI_TaskInit(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    LOG_FN_ENTRY();

    if (DP_API_STATUS_OK != DP_IBSI_CreateQueue())
    {
        LOG_ERROR(("Queue Creation failed"));
    }
    else if (DP_API_STATUS_OK != DP_IBSI_CreateTask())
    {
        LOG_ERROR(("Task Creation failed"));
    }
    else
    {
        status = DP_API_STATUS_OK;
    }

    LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS DP_IBSI_PostEventToDPTask(
                        uint32_t     event,
                        const void*  payload,
                        uint32_t     payload_length)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    LOG_FN_ENTRY();

    LOG_INFO(("event 0x%X, payload_length = %d, payload 0x%p",
                    event, payload_length, payload));

    if (SYSTEMITC_OK != (status = SYSTEMITC_API_PostEvent(&f_ibsi_ev_queue,
                                            event, payload, payload_length)))
    {
        LOG_ERROR(("Posting event Failed with status = %d", status));
        status = DP_API_STATUS_NOT_OK;
    }

    LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS DP_IBSI_CreateQueue(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    LOG_FN_ENTRY();

    if (SYSTEMITC_OK != (status = SYSTEMITC_API_Init()))
    {
        LOG_ERROR(("SYSTEMITC_Init failed satus = 0x%x", status));
    }
    else if (SYSTEMITC_OK != (status = SYSTEMITC_API_CreateEventQueue(
                                                    &f_ibsi_ev_queue)))
    {
        LOG_ERROR(("Queue creation Failed with status = 0x%x", status));
    }
    else
    {
        status = DP_API_STATUS_OK;
    }

    LOG_FN_EXIT(status);
    return(status);
}

static SYSTEM_STATUS DP_IBSI_CreateTask(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    void *ibsi_task_stack = NULL;

    LOG_FN_ENTRY();

    if (SYSTEMUTIL_STATUS_OK != (status = SYSTEMUTIL_THR_SetPriority(
                                                &f_ibsi_task_handle,
                                                DP_IBSI_TASK_PRIORITY)))
    {
        LOG_ERROR(("Failed to Set Task priority status 0x%x", status));
    }
    else if (NULL == (ibsi_task_stack = (void *)DPA_JSON_Malloc(DP_IBSI_TASK_STACK_SIZE)))
    {
        LOG_ERROR(("Failed to allocate stack memory"));
    }
    else if (SYSTEMUTIL_STATUS_OK != (status = SYSTEMUTIL_THR_SetStack(
                                                &f_ibsi_task_handle,
                                                DP_IBSI_TASK_STACK_SIZE,
                                                ibsi_task_stack)))
    {
        LOG_ERROR(("Failed to Set stack status 0x%x", status));
    }
    else if (SYSTEMUTIL_STATUS_OK != (status = SYSTEMUTIL_THR_Create(
                                                &f_ibsi_task_handle,
                                                 "DP_IBSI_TASK",
                                                 (void *)DP_IBSI_Task,
                                                 NULL,
                    (SYSTEMUTIL_CTX_Context)g_ibsi_sysutil_context)))
    {
        LOG_ERROR(("Failed to create task status 0x%x", status));
    }
    else
    {
        status = DP_API_STATUS_OK;
    }

    LOG_FN_EXIT(status);
    return(status);
}

static void* DP_IBSI_Task(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    uint8_t event_payload[DP_IBSI_MAX_PAYLOAD_SIZE];
    size_t payload_size;
    uintptr_t event = 0U;
    uint8_t task_flag = 1U;
    DBC_IBSI_INFO *ibsi_info  = {0};

    LOG_FN_ENTRY();

    while (task_flag)
    {
        if (SYSTEMITC_OK != (status = SYSTEMITC_API_PendEvent(
                        &f_ibsi_ev_queue, SYSTEMITC_API_PEND_FOREVER)))
        {
            LOG_ERROR(("Pending on Event Failed. status = 0x%X", status ));
            (void)sleep(2U);
            continue;
        }

        LOG_INFO(("GOT some EVENT processing it ......"));

        payload_size = DP_IBSI_MAX_PAYLOAD_SIZE;
        if (SYSTEMITC_OK != (status = SYSTEMITC_API_ReadEvent(&f_ibsi_ev_queue,
                                             &event,
                                             &event_payload,
                                             &payload_size)))
        {
            LOG_ERROR(("Failed to read event status = 0x%X", status));
            continue;
        }

        /* need to refactor by removing conditions */
        ibsi_info = (DBC_IBSI_INFO *)event_payload;

        if (EVENT_IBSI_DB_OPENED == event)
        {
            DPA_JSON_REF_IBSI_HandleOpenDB(ibsi_info);
        }
        else if (EVENT_IBSI_DB_CLOSED == event)
        {
            DPA_JSON_REF_IBSI_HandleCloseDB(ibsi_info);
        }
#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
        else if (EVENT_IBSI_DB_LANG_CHANGE == event)
        {
            DPA_JSON_REF_IBSI_HandleCloseLangDB(ibsi_info);
        }
#endif
        else
        {
            LOG_ERROR(("got invalid event(0x%X) to process..", event));
        }
    }

    LOG_FN_EXIT(DP_API_STATUS_OK);
    return (void*)NULL;
}
