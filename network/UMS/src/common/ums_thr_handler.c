/*
 * Copyright (c) NDS Limited 2011
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

/* UMS generic thread event handler
 */

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "system_common.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "ums_common.h"

#include "ums_common_priv.h"
#include "ums_diag.h"
#include "ums_thread.h"

#include "ums_thr_handler.h"

/*******************/
/* Local functions */
/*******************/

/** The main thread function.
 *
 * The thread actually farms out the RPC calls, as well as any
 * internal ITC calls we may implement.
 *
 * @param[in] args - Thread startup arguments.
 */
static void *UMS_ServiceThread(void *args)
{
    uint32_t payload_buff[SYSTEMITC_API_MAX_PAYLOAD_SIZE / sizeof(uint32_t)];
    struct service_thread *thr = args;
    UMS_DECLARE_FN();

    thr->running = true;

    while (true == thr->running)
    {
        if (SYSTEM_STATUS_IS_OK(
                SYSTEMITC_API_PendEvent(&thr->queue,
                                        SYSTEMITC_API_PEND_FOREVER)))
        {
#ifdef ENABLE_LP64_SUPPORT
            size_t payload_size;
            uintptr_t event;
#else
            uint32_t payload_size;
            uint32_t event;
#endif

            payload_size = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
            if (SYSTEM_STATUS_IS_OK(SYSTEMITC_API_ReadEvent(&thr->queue,
                                                            &event,
                                                            &payload_buff[0],
                                                            &payload_size)))
            {
                const struct ums_handler *handler;
                uint32_t *payload;
                handler = thr->handlers;

                UMS_LOG_EVENT(("[%s] Got ITC event 0x%08x",
                               thr->name, event));

                if (payload_size > 0u)
                {
                    payload = &payload_buff[0];
                }
                else
                {
                    payload = NULL;
                }

                /* call handler */
                while (handler->handler != NULL)
                {
                    if (handler->event == event)
                    {
                        (handler->handler)(payload);
                        break;
                    }
                    handler++;
                }

                if (handler->handler == NULL)
                {
                    if (event == UMS_EV_SHUTDOWN)
                    {
                        /* Common shutdown event */
                        thr->running = false;
                    }
                    else
                    {
                        UMS_LOG_ERROR(("[%s] Did not handle ITC event 0x%08x",
                                       thr->name, event));
                    }
                }
            }
            else
            {
                UMS_LOG_ERROR(("[%s] Read from thr->queue returned an error",
                               thr->name));
            }
        }
        else
        {
            UMS_LOG_ERROR(("[%s] Pend on thr->queue returned an error",
                           thr->name));
        }
    }

    SYSTEMUTIL_THR_Exit((void *)&thr->result);

    return NULL;
}

/**********************/
/* Exported Functions */
/**********************/

SYSTEM_STATUS UMS_ServiceThreadInit(struct service_thread *thr)
{
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    UMS_DECLARE_FN();

    thr->running = false;
    thr->result = UMS_STATUS_OK;

    if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_Init()))
    {
        UMS_LOG_FATAL(("Failed to initialise SYSTEMITC"));
    }
    else if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_CreateEventQueue(&thr->queue)))
    {
        UMS_LOG_FATAL(("Failed to create event queue"));
        (void)SYSTEMITC_API_Term();
    }
    else if (UMS_ThreadCreate(&thr->id, thr->name, UMS_ServiceThread, thr)
             != UMS_STATUS_OK)
    {
        UMS_LOG_FATAL(("Failed to create thread"));
        (void)SYSTEMITC_API_DeleteEventQueue(&thr->queue);
        (void)SYSTEMITC_API_Term();
    }
    else
    {
        status = UMS_STATUS_OK;
    }

    return status;
}

/* You cannot call this function from the server thread itself. The
 * ThreadJoin will fail (pthread EDEADLK). If we don't clean up after
 * SYSTEMITC we leak resources. If we do clean up then the server
 * thread will crash on its next pend.
 */
SYSTEM_STATUS UMS_ServiceThreadTerm(struct service_thread *thr)
{
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    SYSTEM_STATUS exit_val = UMS_STATUS_FAILED;
    UMS_DECLARE_FN();

    if (!SYSTEM_STATUS_IS_OK(
            SYSTEMITC_API_PostEvent(
                &thr->queue,
                UMS_EV_SHUTDOWN,
                NULL,
                0u)))
    {
        UMS_LOG_WARN(("Failed to post shutdown event to [%s]",
                      thr->name));
    }

    if (UMS_ThreadJoin(&thr->id, &exit_val)
             != UMS_STATUS_OK)
    {
        UMS_LOG_WARN(("UMS_ThreadJoin failed for [%s]",
                      thr->name));
    }
    else if (!SYSTEM_STATUS_IS_OK(exit_val))
    {
        UMS_LOG_WARN(("[%s] exited with error code 0x%08x",
                      thr->name, exit_val));
        /* Not a problem if the thread itself is complaining */
        status = UMS_STATUS_OK;
    }
    else
    {
        status = UMS_STATUS_OK;
    }

    /* Delete the queue  */
    if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_DeleteEventQueue(&thr->queue)))
    {
        status = UMS_STATUS_FAILED;
        UMS_LOG_WARN(("Failed to delete server event queue"));
    }

    if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_Term()))
    {
        status = UMS_STATUS_FAILED;
        UMS_LOG_ERROR(("SYSTEMITC_API_Term failed"));
    }

    return status;
}

SYSTEM_STATUS UMS_ServiceThreadPost(const struct service_thread *thr,
                                    uint32_t event,
                                    const void *payload,
                                    size_t payload_size)
{
    SYSTEM_STATUS status;
    uint32_t len;

    if (payload_size < UINT32_MAX)
    {
        len = (uint32_t) payload_size;
    }
    else
    {
        len = UINT32_MAX;
    }
#ifdef ENABLE_LP64_SUPPORT
    status = SYSTEMITC_API_PostEvent(&thr->queue, (uintptr_t)event, payload,
                                     (size_t)len);
#else
    status = SYSTEMITC_API_PostEvent(&thr->queue, event, payload,
                                     len);
#endif

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = UMS_STATUS_OK;
    }
    else
    {
        status = UMS_STATUS_FAILED;
    }

    return status;
}

