/*
   Copyright (c) NDS Limited 2013

   P R O P R I E T A R Y  &  C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

/**************************************************************************************************
 *  INCLUDES                                                                                      *
 **************************************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <errno.h>

/* system includes */
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_ctx.h"
#include "systemutil_common.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "storage_LongLong.h"
#include "memman_api.h"
#include "memman.h"

/* MHC includes */
#include "apimhc.h"
#include "mhc_port.h"
#include "mhc_internal.h"
#include "mhc_utils.h"
#include "mhc_mock_sfm_internal.h"

#define MHC_DIAG_ID     (g_mhc_mock_sfm_logging_id)

/*******************************************************************************
 *  TYPEDEFS AND MACROS                                                        *
 ******************************************************************************/
#define MHC_MOCK_SFM_THREAD_CONFIG_FILE_NAME   ("mhc_test.cfg")
#define MHC_MOCK_SFM_THREAD_CONFIG_SECTION     ("SYSTEMUTIL_THREAD")
#define MHC_MOCK_SFM_THREAD_CONFIG_NAME        ("MHC_MOCK_SFM_THREAD_NAME")
#define MHC_MOCK_SFM_THREAD_STRING_LEN         (25u)

#define MHC_MOCK_SFM_MAX_PAYLOAD_SIZE   (1024)

#define MHC_MOCK_SFM_TASK_PEND_FOREVER  (SYSTEMITC_API_PEND_FOREVER)

/*******************************************************************************
 *   GLOBAL VARIABLES                                                          *
 ******************************************************************************/
SYSTEMUTIL_CTX_Context           g_mhc_mock_sfm_thread_sysutil_context; /**< System util context for mock SFM. */
extern DIAG_LOG_uiSegmentId_t    g_mhc_mock_sfm_logging_id;

/*******************************************************************************
 *  LOCAL VARIABLES                                                            *
 ******************************************************************************/
static SYSTEMITC_API_QUEUE       f_mhc_mock_sfm_queue_handle;           /**< Queue for the mock_SFM_ResponseThread. */
static SYSTEMUTIL_THR_Thread_t   f_mhc_mock_sfm_thread_handle;          /**< The system utils thread object for the SFM mocks thread. */

/**
 * @brief Memory allocate function for creating system util context.
 *
 * @param[in]   size    Number of bytes to allocate.
 *
 * @retval  Pointer to allocated space.
 */
static void *MHC_mock_sfm_thread_Malloc(uint32_t    size)
{
    return malloc((size_t)size);
}

/**
 * @brief Free function for creating system util context.
 *
 * @param[in]   p_free_pointer    Free pointer.
 */
static SYSTEM_STATUS MHC_mock_sfm_thread_Free(void *p_free_pointer)
{
    free(p_free_pointer);
    return MHC_INT_STATUS_OK;
}

/**
 * @brief Mock SFM event handler thread.
 *
 * @param[in]   data    Data passed during thread creation.
 *
 * @return  NULL.
 */
static void *MHC_mock_sfm_thread_Task(void *data)
{
    uint32_t             event_payload;
    bool                 run_for_ever = true;
    uint32_t             when = 0xFFFFFFFFu;
    SYSTEM_STATUS        ret_system_status;
    uint32_t             event;
    uint32_t             payload_size = MHC_MOCK_SFM_MAX_PAYLOAD_SIZE;
    uint32_t             current_time;
    int32_t              timeout;

    MHC_LOG_FN_ENTRY("MHC_mock_sfm_thread_Task");

    /* Stop lint/compiler warning - this parameter is intentionally not used */
    data=data;

    /* Process incoming events */
    while (run_for_ever)
    {
        current_time = MHC_MOCK_SFM_GetCurrentTime();

        if (0xFFFFFFFFu == when)
        {
            timeout = SYSTEMITC_API_PEND_FOREVER;
        }
        else if (when < current_time)
        {
            timeout = (current_time - when);
            if (50 > timeout)
            {
                timeout = 100u;
            }
            else
            {
                timeout = 0u;
            }

            /* Reset when so that next time we don't encounter infinite timeout */
            when = 0xFFFFFFFFu;
        }
        else
        {
            timeout = when - current_time;

            /* Avoid thrashing. */
            if (50 > timeout)
            {
                timeout = 50;
            }
        }

        ret_system_status = SYSTEMITC_API_PendEvent(&f_mhc_mock_sfm_queue_handle,
                                                    timeout);
        if (ret_system_status == SYSTEMITC_TIMEOUT)
        {
            /* This loop is used to handle SFM section requests */
            MHC_MOCK_SFM_ProcessRequestList(&when);
        }
        else if (!SYSTEM_STATUS_IS_OK(ret_system_status))
        {
            MHC_LOG_ERROR(("SYSTEMITC_API_PendEvent()=0x%08X", ret_system_status));
        }
        else
        {
            payload_size = sizeof(event_payload);
            ret_system_status = SYSTEMITC_API_ReadEvent(&f_mhc_mock_sfm_queue_handle,
                                                        &event,
                                                        &event_payload,
                                                        &payload_size);
            if (SYSTEM_STATUS_IS_OK(ret_system_status))
            {
                if (event != MHC_MOCK_SFM_THREAD_EXIT)
                {
                    switch (event)
                    {
                        /* Below mentioned events will be done within callers context */
                        case MHC_MOCK_SFM_SESSION_CREATE:
                        case MHC_MOCK_SFM_SESSION_SUSPEND:
                        case MHC_MOCK_SFM_SESSION_RESUME:
                            break;

                        case MHC_MOCK_SFM_SESSION_DESTROY:
                            MHC_MOCK_SFM_DestroySessionHandle((SFM_API_SESSION_HANDLE)event_payload);
                            break;

                        case MHC_MOCK_SFM_SECTION_REQUEST_CANCEL:
                            MHC_MOCK_SFM_HandleSectionCancel(event_payload);
                            break;

                        case MHC_MOCK_SFM_EVENT_RECALC_TIMEOUT:
                            if (when > event_payload)
                            {
                                when = event_payload;
                            }
                            break;

                        default:
                            MHC_LOG_ERROR(("Event [0x%08X] not handled within MHC_mock_sfm_thread_Task()", event));
                            break;
                    }
                }
                else
                {
                    run_for_ever = false;
                }
            }
            else
            {
                MHC_LOG_ERROR(("MHC Read event failed return status 0x%08X", ret_system_status));
            }
        }
    }

    MHC_LOG_FN_EXITP(NULL);
    return NULL;
}

/** @link MHC_mock_sfm_thread_Init() MHC_mock_sfm_thread_Init() @endlink */
MHC_INT_STATUS MHC_MOCK_SFM_THREAD_Init(void)
{
    char                mhc_mock_thread_name[MHC_MOCK_SFM_THREAD_STRING_LEN] = {0};
    static bool         first_time_through = true;
    MHC_INT_STATUS      status = MHC_INT_STATUS_NOT_OK;
    SYSTEM_STATUS       system_status;
    SYSTEMCONFIG_HANDLE cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t            thread_length;

    MHC_LOG_FN_ENTRY("MHC_MOCK_SFM_THREAD_Init");

    do
    {
        if (first_time_through == true)
        {
            system_status = SYSTEMITC_API_Init();
            if (!SYSTEM_STATUS_IS_OK(system_status))
            {
                MHC_LOG_ERROR(("SYSTEMITC_API_Init()=0x%08X FAILED", system_status));
                break;
            }

            if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_CTX_ContextCreate(&g_mhc_mock_sfm_thread_sysutil_context,
                                                                     MHC_mock_sfm_thread_Malloc,
                                                                     MHC_mock_sfm_thread_Free,
                                                                     NULL,
                                                                     NULL))
            {
                MHC_LOG_ERROR(("SYSTEMUTIL_CTX_ContextCreate() FAILED"));
            }

            system_status = SYSTEMCONFIG_OpenFile(MHC_MOCK_SFM_THREAD_CONFIG_FILE_NAME,
                                                  &cfg_handle);
            if ((!SYSTEM_STATUS_IS_OK(system_status)) ||
                (SYSTEMCONFIG_HANDLE_INVALID == cfg_handle))
            {
                MHC_LOG_ERROR(("MHC Open Config File failed return status %d", system_status));
                status = MHC_INT_STATUS_NOT_OK;
                break;
            }

            thread_length = MHC_MOCK_SFM_THREAD_STRING_LEN;
            system_status = SYSTEMCONFIG_GetStringValue(cfg_handle,
                                                        MHC_MOCK_SFM_THREAD_CONFIG_SECTION,
                                                        MHC_MOCK_SFM_THREAD_CONFIG_NAME,
                                                        &thread_length,
                                                        &mhc_mock_thread_name[0]);
            if (!SYSTEM_STATUS_IS_OK(system_status))
            {
                MHC_LOG_ERROR(("SYSTEMCONFIG_GetStringValue(%s)=0x%08X FAILED", system_status));
                status = MHC_INT_STATUS_NOT_OK;
                break;
            }

            system_status = SYSTEMCONFIG_CloseFile(cfg_handle);
            if (!SYSTEM_STATUS_IS_OK(system_status))
            {
                MHC_LOG_ERROR(("MHC thread config file close failed return status %d", system_status));
                status = MHC_INT_STATUS_NOT_OK;
                break;
            }

            system_status = SYSTEMITC_API_CreateEventQueue(&f_mhc_mock_sfm_queue_handle);
            if (!SYSTEM_STATUS_IS_OK(system_status))
            {
                MHC_LOG_ERROR(("SYSTEMITC_API_CreateEventQueue(&f_mhc_mock_sfm_queue_handle)=0x%08X FAILED", system_status));
            }

            /* Create thread for processing SFM requests */
            system_status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&f_mhc_mock_sfm_thread_handle,
                                                                         MHC_MOCK_SFM_THREAD_CONFIG_FILE_NAME,
                                                                         &mhc_mock_thread_name[0]);
            if (!SYSTEM_STATUS_IS_OK(system_status))
            {
                MHC_LOG_ERROR(("SYSTEMUTIL_THR_InitThreadParamFromConfigFile()=0x%08X FAILED.", system_status));
                status = MHC_INT_STATUS_NOT_OK;
                break;
            }

            system_status = SYSTEMUTIL_THR_Create(&f_mhc_mock_sfm_thread_handle,
                                                  MHC_MOCK_SFM_THREAD_CONFIG_FILE_NAME,
                                                  MHC_mock_sfm_thread_Task,
                                                  NULL,
                                                  g_mhc_mock_sfm_thread_sysutil_context);
            if (!SYSTEM_STATUS_IS_OK(system_status))
            {
                MHC_LOG_ERROR(("SYSTEMUTIL_THR_Create(&f_mhc_mock_sfm_thread_handle)=0x%08X FAILED", system_status));
                break;
            }

            status = MHC_MOCK_SFM_Init();
            if (status != MHC_INT_STATUS_OK)
            {
                MHC_LOG_ERROR(("MHC_MOCK_SFM_Init()=0x%08X FAILED", status));
                break;
            }

            first_time_through = false;
            status = MHC_INT_STATUS_OK;
        }
    } while (0);

    MHC_LOG_FN_EXITX(status);
    return status;
}

/** @link MHC_MOCK_SFM_THREAD_Term() MHC_MOCK_SFM_THREAD_Term() @endlink */
MHC_INT_STATUS MHC_MOCK_SFM_THREAD_Term(void)
{
    MHC_INT_STATUS  status = MHC_INT_STATUS_NOT_OK;
    SYSTEM_STATUS   system_status;
    uint32_t        payload;
    void            *p_thread_return;

    MHC_LOG_FN_ENTRY("MHC_MOCK_SFM_THREAD_Term");

    do
    {
        status = MHC_MOCK_SFM_Term();
        if (status != MHC_INT_STATUS_OK)
        {
            MHC_LOG_ERROR(("MHC_MOCK_SFM_Term()=0x%08X", status));
            break;
        }

        /* Terminate the thread */
        status = MHC_MOCK_SFM_THREAD_PostEvent(MHC_MOCK_SFM_THREAD_EXIT,
                                               &payload,
                                               sizeof(uint32_t));
        if (status != MHC_INT_STATUS_OK)
        {
            MHC_LOG_ERROR(("MHC_MOCK_SFM_THREAD_PostEvent()=0x%08X FAILED", status));
            break;
        }

        /* Wait for thread exit */
        system_status = SYSTEMUTIL_THR_Join(&f_mhc_mock_sfm_thread_handle,
                                            &p_thread_return);
        if (!SYSTEM_STATUS_IS_OK(system_status))
        {
            MHC_LOG_ERROR(("SYSTEMUTIL_THR_Join()=0x%08X FAILED", system_status));
            break;
        }

        system_status = SYSTEMITC_API_DeleteEventQueue(&f_mhc_mock_sfm_queue_handle);
        if (!SYSTEM_STATUS_IS_OK(system_status))
        {
            MHC_LOG_ERROR(("SYSTEMITC_API_DeleteEventQueue(&f_mhc_mock_sfm_queue_handle)=0%08X FAILED", system_status));
            break;
        }

        system_status = SYSTEMUTIL_CTX_ContextDestroy(g_mhc_mock_sfm_thread_sysutil_context);
        if (!SYSTEM_STATUS_IS_OK(system_status))
        {
            MHC_LOG_ERROR(("SYSTEMUTIL_CTX_ContextDestroy(g_mhc_mock_sfm_thread_sysutil_context)=0x%08X FAILED", system_status));
            break;
        }

        system_status = SYSTEMITC_API_Term();
        if (!SYSTEM_STATUS_IS_OK(system_status))
        {
            MHC_LOG_ERROR(("SYSTEMITC_API_Term()=0x%08X FAILED", system_status));
            break;
        }

        status = MHC_INT_STATUS_OK;
    } while(0);

    MHC_LOG_FN_EXITX(status);
    return status;
}

/** @link MHC_MOCK_SFM_THREAD_PostEvent() MHC_MOCK_SFM_THREAD_PostEvent() @endlink */
MHC_INT_STATUS MHC_MOCK_SFM_THREAD_PostEvent(uint32_t       event,
                                             const void    *p_payload,
                                             uint32_t       payload_size)
{
    MHC_INT_STATUS return_status = MHC_INT_STATUS_OK;
    SYSTEM_STATUS  ret_system_status;

    MHC_LOG_FN_ENTRY("MHC_MOCK_SFM_THREAD_PostEvent");

    ret_system_status = SYSTEMITC_API_PostEvent(&f_mhc_mock_sfm_queue_handle,
                                                event,
                                                p_payload,payload_size);
    if (!SYSTEM_STATUS_IS_OK(ret_system_status))
    {
        MHC_LOG_ERROR(("MHC post to event queue failed return status %d event 0x%08X",
                       ret_system_status,
                       event));
        return_status = MHC_INT_STATUS_NOT_OK;
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

