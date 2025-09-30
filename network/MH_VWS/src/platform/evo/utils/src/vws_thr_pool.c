/*
 * Copyright (c) Cisco Systems, Inc. 2013
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Cisco and may not be used except in accordance with the terms of
 * the licence that you have entered into with Cisco.  Use of
 * this material without an express licence from Cisco shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

/* VWS generic thread pool
 */

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "system_common.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "vws_common.h"

#include "vwss_private.h"
#include "vwss_diag.h"
#include "vws_thread.h"
#include "vws_mem.h"

#include "vws_cmn_cfg.h"
#include "vws_thr_pool.h"
#include "vws_context.h"

struct vws_thread_pool_priv;

struct vws_thread_priv
{
    bool running;
    SYSTEMUTIL_THR_Thread_t id;
    uint32_t index;
    struct vws_thread_pool *pool;
    struct vws_thread_pool_priv *pool_priv;
    int result;
};

struct vws_thread_pool_priv
{
    SYSTEMITC_API_QUEUE queue;
    SYSTEMUTIL_THR_Mutex_t mutex;
    uint32_t max_num_threads;
    struct vws_thread_priv *threads;
    SYSTEMUTIL_CTX_Context ctx;
};

/** VWS configuration file */
static const char f_vws_config_filename[] = "vwss.cfg";

/*******************/
/* Local functions */
/*******************/

/** Read thread pool configuration */
static SYSTEM_STATUS VWS_ThreadPoolInitConfiguration(struct vws_thread_pool *pool)
{
    SYSTEM_STATUS status = VWS_STATUS_FAILED;

    char setting_name[80];
    struct vws_cfg_element cfg_elem = { "VWS_THREAD_POOL", setting_name, VWS_CFG_EL_TYPE_INTEGER, &pool->initial_thread_count };

    snprintf(setting_name, sizeof(setting_name), "%s_INITIAL_THREADS", pool->name);

    if (VWS_CMN_ReadConfiguration(f_vws_config_filename, &cfg_elem, 1) == VWS_STATUS_OK)
    {
		status = VWS_STATUS_OK;
    }

    return status;
}


/** The main thread function.
 *
 * The thread actually farms out the RPC calls, as well as any
 * internal ITC calls we may implement.
 *
 * @param[in] args - Thread startup arguments.
 */
static void *VWS_ServiceThread(void *args)
{
    uint32_t payload_buff[SYSTEMITC_API_MAX_PAYLOAD_SIZE / sizeof(uint32_t)];
    struct vws_thread_priv *thr = args;
    VWSS_DECLARE_FN();

    thr->running = true;

    struct vws_thread_pool_priv *pool_priv = thr->pool_priv;
    struct vws_thread_pool *pool = thr->pool;

    VWSS_LOG_WARN(("Thread Pool %s Thread %u Entering", pool->name, thr->index));

    (void)SYSTEMUTIL_THR_MutexLock(&pool_priv->mutex);

    while (true == pool->running)
    {
        VWSS_LOG_WARN(("Thread Pool %s Thread %u Waiting for event", pool->name, thr->index));
        if (SYSTEM_STATUS_IS_OK(
                SYSTEMITC_API_PendEvent(&pool_priv->queue,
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
            if (SYSTEM_STATUS_IS_OK(SYSTEMITC_API_ReadEvent(&pool_priv->queue,
                                                            &event,
                                                            &payload_buff[0],
                                                            &payload_size)))
            {
                const struct vws_handler *handler;
                uint32_t *payload;
                handler = pool->handlers;

                VWSS_LOG_EVENT(("[%s] Got ITC event 0x%08x",
                               pool->name, event));

                if (payload_size > 0u)
                {
                    payload = &payload_buff[0];
                }
                else
                {
                    payload = NULL;
                }

                VWSS_LOG_WARN(("Thread Pool %s Thread %u got event %u", pool->name, thr->index, event));

                if (event == VWS_EV_SHUTDOWN)
                {
                    /* Common shutdown event */
                    pool->running = false;
                }
                else
                {
                    /* call handler */
                    while (handler->handler != NULL)
                    {
                        if (handler->event == event)
                        {
                            (void)SYSTEMUTIL_THR_MutexUnlock(&pool_priv->mutex);

                            (handler->handler)(payload, payload_size);

                            (void)SYSTEMUTIL_THR_MutexLock(&pool_priv->mutex);

                            break;
                        }
                        handler++;
                    }

                    if (handler->handler == NULL)
                    {
                        VWSS_LOG_ERROR(("[%s] Did not handle ITC event 0x%08x",
                                       pool->name, event));
                    }
                }
            }
            else
            {
                VWSS_LOG_ERROR(("[%s] Read from thr->queue returned an error",
                               pool->name));
            }
        }
        else
        {
            VWSS_LOG_ERROR(("[%s] Pend on thr->queue returned an error",
                           pool->name));
        }
    }

    (void)SYSTEMUTIL_THR_MutexUnlock(&pool_priv->mutex);

    thr->running = false;

    SYSTEMUTIL_THR_Exit((void *)&thr->result);

    return NULL;
}

/**********************/
/* Exported Functions */
/**********************/

int VWS_ThreadPoolInit(struct vws_thread_pool *pool)
{
    SYSTEM_STATUS status = VWS_STATUS_FAILED;
    struct vws_thread_pool_priv *pool_info;

    VWSS_DECLARE_FN();

    pool->running = false;
    pool->initial_thread_count = 1; // default pool size
    pool->has_dynamic_thread = false;

    VWS_ThreadPoolInitConfiguration(pool);

    if (!(pool_info=(struct vws_thread_pool_priv*)VWS_alloc(sizeof(struct vws_thread_pool_priv))))
    {
        VWSS_LOG_FATAL(("Failed to alloc memory"));
    }
    else if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_CreateEventQueue(&pool_info->queue)))
    {
        VWSS_LOG_FATAL(("Failed to create event queue"));
    }
    else if (!SYSTEM_STATUS_IS_OK(VWS_ctxGet(&pool_info->ctx)))
    {
        VWSS_LOG_FATAL(("Failed to get ctx"));
    }
    else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexInit(&pool_info->mutex, NULL, pool_info->ctx)))
    {
        VWSS_LOG_FATAL(("Failed to create mutex"));
    }
    else
    {
        pool->priv = pool_info;
        pool_info->max_num_threads = pool->initial_thread_count;

        VWSS_LOG_WARN(("about to create %u of %u thread for %s", pool->initial_thread_count, pool_info->max_num_threads, pool->name));

        pool_info->threads = (struct vws_thread_priv*)VWS_alloc(sizeof(struct vws_thread_priv)*pool_info->max_num_threads);

        if (pool_info->threads)
        {
            uint32_t i;

            status = VWS_STATUS_OK;

            pool->running = true;

            for (i=0;i<pool->initial_thread_count;i++)
            {
                char thr_name[80];
                pool_info->threads[i].index = i;
                pool_info->threads[i].running = false;
                snprintf(thr_name, sizeof(thr_name), "%s%u", pool->name, i);
                pool_info->threads[i].pool = pool;
                pool_info->threads[i].pool_priv = pool_info;

                if (SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&pool_info->threads[i].id, "vws.cfg", pool->name) != SYSTEMUTIL_STATUS_OK)
                {
                    VWSS_LOG_ERROR(("Failed to initialise thread %s %u", pool->name, i));
                    status = VWS_STATUS_FAILED;
                }
                else if (VWS_ThreadCreate(&pool_info->threads[i].id, thr_name, VWS_ServiceThread, &pool_info->threads[i]) != VWS_STATUS_OK)
                {
                    VWSS_LOG_ERROR(("Failed to create thread %s %u", pool->name, i));
                    status = VWS_STATUS_FAILED;
                }
            }
        }
        else
        {
            VWSS_LOG_ERROR(("Failed to allocate thread"));
        }
    }

    return status;
}

/* You cannot call this function from the server thread itself. The
 * ThreadJoin will fail (pthread EDEADLK). If we don't clean up after
 * SYSTEMITC we leak resources. If we do clean up then the server
 * thread will crash on its next pend.
 */
int VWS_ThreadPoolTerm(struct vws_thread_pool *pool)
{
    SYSTEM_STATUS status = VWS_STATUS_FAILED;
    SYSTEM_STATUS exit_val = VWS_STATUS_FAILED;
    VWSS_DECLARE_FN();

    struct vws_thread_pool_priv *pool_info=pool->priv;
    uint32_t i;

    if (!SYSTEM_STATUS_IS_OK(
            SYSTEMITC_API_PostEvent(
                &pool_info->queue,
                VWS_EV_SHUTDOWN,
                NULL,
                0u)))
    {
        VWSS_LOG_WARN(("Failed to post shutdown event to [%s]",
                      pool->name));
    }

    for (i=0;i<pool->initial_thread_count;i++)
    {
        if (VWS_ThreadJoin(&pool_info->threads[i].id, &exit_val)
             != VWS_STATUS_OK)
        {
            VWSS_LOG_WARN(("VWS_ThreadJoin failed for [%s:%u]",
                          pool->name, i));
        }
        else if (!SYSTEM_STATUS_IS_OK(exit_val))
        {
            VWSS_LOG_WARN(("[%s:%u] exited with error code 0x%08x",
                      pool->name, i, exit_val));
            /* Not a problem if the thread itself is complaining */
            status = VWS_STATUS_OK;
        }
    }

    /* Delete the queue  */
    if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_DeleteEventQueue(&pool_info->queue)))
    {
        status = VWS_STATUS_FAILED;
        VWSS_LOG_WARN(("Failed to delete server event queue"));
    }

    /* Destroy the Mutex  */
    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexDestroy(&pool_info->mutex)))
    {
        status = VWS_STATUS_FAILED;
        VWSS_LOG_WARN(("Failed to delete server mutex"));
    }

    VWS_ctxRelease();

    VWS_free(pool_info->threads);
    VWS_free(pool_info);
    pool->priv = NULL;

    return status;
}

int VWS_ThreadPoolPost(const struct vws_thread_pool *pool,
                       uint32_t event,
                       const void *payload,
                       size_t payload_size)
{
    SYSTEM_STATUS status;
    uint32_t len;
    struct vws_thread_pool_priv *pool_info=pool->priv;

    VWSS_DECLARE_FN();

    if (payload_size <= SYSTEMITC_API_MAX_PAYLOAD_SIZE)
    {
        len = (uint32_t) payload_size;
    }
    else
    {
        VWSS_LOG_ERROR(("[%s] Truncating payload. Event 0x%08x, original size %u",
                       pool->name, event, payload_size));
        len = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
    }

    status = SYSTEMITC_API_PostEvent(&pool_info->queue, event, payload,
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

#if 0
bool VWS_ServiceThreadIsCurrent(const struct vws_thread_pool *thr)
{
    SYSTEMUTIL_THR_Thread_t this;
    bool result;

    this = SYSTEMUTIL_THR_Self();

    result = (SYSTEMUTIL_THR_Equal(&this,
                                   (SYSTEMUTIL_THR_Thread_t *)&thr->id) ==
              SYSTEMUTIL_STATUS_OK);

    return result;
}
#endif

