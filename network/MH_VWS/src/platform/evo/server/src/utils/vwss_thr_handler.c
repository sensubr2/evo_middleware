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

/* VWSS generic thread event handler
 */

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "system_common.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "vws_common.h"
#include "vwss_common.h"

#include "vwss_private.h"
#include "vwss_diag.h"
#include "vws_thread.h"

#include "vwss_thr_handler.h"

/* vwss sv thread priority is not used from vwss.cfg */
#define VWSS_SV_THREAD_PRIORITY (199)

/** Payload for the #VWSS_EV_CALLBACK event */
struct vwss_thr_cb_pl
{
    THREAD_CALLBACK cb; /** Custom callback function */
    void *priv; /** Private data as parameter to the callback function */
};

/*******************/
/* Local functions */
/*******************/

/** Issue the callback for a VWSS_EV_CALLBACK event.
 *
 * @param[in] payload - contains the callback function and its parameter.
 *
 */
static void issue_cb(const void *payload)
{
    const struct vwss_thr_cb_pl *pl = payload;

    if ((pl != NULL) && (pl->cb != NULL))
    {
        pl->cb(pl->priv);
    }
}

/** The main thread function.
 *
 * The thread actually farms out the RPC calls, as well as any
 * internal ITC calls we may implement.
 *
 * @param[in] args - Thread startup arguments.
 */
static void *VWSS_ServiceThread(void *args)
{
    uint32_t payload_buff[SYSTEMITC_API_MAX_PAYLOAD_SIZE / sizeof(uint32_t)];
    struct service_thread *thr = args;
    VWSS_DECLARE_FN();

    thr->running = true;

    while (true == thr->running)
    {
        if (SYSTEM_STATUS_IS_OK(
                SYSTEMITC_API_PendEvent(&thr->queue,
                                        SYSTEMITC_API_PEND_FOREVER)))
        {
#ifdef ENABLE_LP64_SUPPORT
            size_t    payload_size;
            uintptr_t event;
#else
            uint32_t payload_size;
            uint32_t event;
#endif /*ENABLE_LP64_SUPPORT*/

            payload_size = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
            if (SYSTEM_STATUS_IS_OK(SYSTEMITC_API_ReadEvent(&thr->queue,
                                                            &event,
                                                            &payload_buff[0],
                                                            &payload_size)))
            {
                const struct vwss_handler *handler;
                uint32_t *payload;
                handler = thr->handlers;

                VWSS_LOG_EVENT(("[%s] Got ITC event 0x%08x",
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
                    if (event == VWSS_EV_SHUTDOWN)
                    {
                        /* Common shutdown event */
                        thr->running = false;
                    }
                    else if (event == VWSS_EV_CALLBACK)
                    {
                        issue_cb(payload);
                    }
                    else
                    {
                        VWSS_LOG_ERROR(("[%s] Did not handle ITC event 0x%08x",
                                       thr->name, event));
                    }
                }
            }
            else
            {
                VWSS_LOG_ERROR(("[%s] Read from thr->queue returned an error",
                               thr->name));
            }
        }
        else
        {
            VWSS_LOG_ERROR(("[%s] Pend on thr->queue returned an error",
                           thr->name));
        }
    }

    SYSTEMUTIL_THR_Exit((void *)&thr->result);

    return NULL;
}

/**********************/
/* Exported Functions */
/**********************/

SYSTEM_STATUS VWSS_ServiceThreadInit(struct service_thread *thr)
{
    SYSTEM_STATUS status = VWS_STATUS_FAILED;
    VWSS_DECLARE_FN();

    thr->running = false;
    thr->result = VWS_STATUS_OK;

    if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_Init()))
    {
        VWSS_LOG_FATAL(("Failed to initialise SYSTEMITC"));
    }
    else if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_CreateEventQueue(&thr->queue)))
    {
        VWSS_LOG_FATAL(("Failed to create event queue"));
        (void)SYSTEMITC_API_Term();
    }
    else if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_SetPriority(&thr->id, VWSS_SV_THREAD_PRIORITY)))
    {
        VWSS_LOG_FATAL((" Setting priority: %d failed status %d", VWSS_SV_THREAD_PRIORITY, status));
        (void)SYSTEMITC_API_Term();
    }
    else if (VWS_ThreadCreate(&thr->id, thr->name, VWSS_ServiceThread, thr)
             != VWS_STATUS_OK)
    {
        VWSS_LOG_FATAL(("Failed to create thread"));
        (void)SYSTEMITC_API_DeleteEventQueue(&thr->queue);
        (void)SYSTEMITC_API_Term();
    }
    else
    {
        status = VWS_STATUS_OK;
    }

    return status;
}

/* You cannot call this function from the server thread itself. The
 * ThreadJoin will fail (pthread EDEADLK). If we don't clean up after
 * SYSTEMITC we leak resources. If we do clean up then the server
 * thread will crash on its next pend.
 */
SYSTEM_STATUS VWSS_ServiceThreadTerm(struct service_thread *thr)
{
    SYSTEM_STATUS status = VWS_STATUS_FAILED;
    SYSTEM_STATUS exit_val = VWS_STATUS_FAILED;
    VWSS_DECLARE_FN();

    if (!SYSTEM_STATUS_IS_OK(
            SYSTEMITC_API_PostEvent(
                &thr->queue,
                VWSS_EV_SHUTDOWN,
                NULL,
                0u)))
    {
        VWSS_LOG_WARN(("Failed to post shutdown event to [%s]",
                      thr->name));
    }

    if (VWS_ThreadJoin(&thr->id, &exit_val)
             != VWS_STATUS_OK)
    {
        VWSS_LOG_WARN(("VWS_ThreadJoin failed for [%s]",
                      thr->name));
    }
    else if (!SYSTEM_STATUS_IS_OK(exit_val))
    {
        VWSS_LOG_WARN(("[%s] exited with error code 0x%08x",
                      thr->name, exit_val));
        /* Not a problem if the thread itself is complaining */
        status = VWS_STATUS_OK;
    }
    else
    {
        status = VWS_STATUS_OK;
    }

    /* Delete the queue  */
    if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_DeleteEventQueue(&thr->queue)))
    {
        status = VWS_STATUS_FAILED;
        VWSS_LOG_WARN(("Failed to delete server event queue"));
    }

    if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_Term()))
    {
        status = VWS_STATUS_FAILED;
        VWSS_LOG_ERROR(("SYSTEMITC_API_Term failed"));
    }

    return status;
}

SYSTEM_STATUS VWSS_ServiceThreadPost(const struct service_thread *thr,
                                    uint32_t event,
                                    const void *payload,
                                    size_t payload_size)
{
    SYSTEM_STATUS status;
    uint32_t len;

    VWSS_DECLARE_FN();

    if (payload_size <= SYSTEMITC_API_MAX_PAYLOAD_SIZE)
    {
        len = (uint32_t) payload_size;
    }
    else
    {
        VWSS_LOG_ERROR(("[%s] Truncating payload. Event 0x%08x, original size %u",
                       thr->name, event, payload_size));
        len = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
    }

    status = SYSTEMITC_API_PostEvent((SYSTEMITC_API_QUEUE *)&thr->queue, event, payload,
                                     len);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = VWS_STATUS_OK;
    }
    else
    {
        status = VWS_STATUS_FAILED;
    }

    return status;
}

bool VWSS_ServiceThreadIsCurrent(const struct service_thread *thr)
{
    SYSTEMUTIL_THR_Thread_t this;
    bool result = false;

    this = SYSTEMUTIL_THR_Self();

    /* LOCAL result = (SYSTEMUTIL_THR_Equal(&this,
                                   (SYSTEMUTIL_THR_Thread_t *)&thr->id) ==
              SYSTEMUTIL_STATUS_OK); */

    return result;
}

SYSTEM_STATUS VWSS_ServiceThreadCallback(const struct service_thread *thr,
                                        THREAD_CALLBACK fn,
                                        void *priv)
{
    SYSTEM_STATUS status = VWS_STATUS_FAILED;
    struct vwss_thr_cb_pl pl = {0};

    VWSS_DECLARE_FN();

    pl.cb = fn;
    pl.priv = priv;

    status = VWSS_ServiceThreadPost(thr,
                                   VWSS_EV_CALLBACK,
                                   &pl,
                                   sizeof(pl));

    return status;
}

