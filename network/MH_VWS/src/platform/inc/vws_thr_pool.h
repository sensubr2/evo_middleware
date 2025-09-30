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

#ifndef VWS_THR_POOL_H
#define VWS_THR_POOL_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include "system_common.h"

/** @cond PRIVATE_API */

/** @defgroup VWS_THR_POOL Generic VWS thread pool
 * @ingroup VWS_COMMON
 *
 * Provides a thread pool implementation
 */

/** @addtogroup VWS_THR_POOL
 * @{
 */

/** Common shutdown event
 *
 * No other event should use this ID.
 */
#define VWS_EV_SHUTDOWN 0xE0000001u

/* Used to terminate event list */
#define VWS_EV_LASTVALUE 0xE0000000u

/** Function prototype for handlers */
typedef void (*VWS_SERVICE_HANDLER)(const void *payload, uint32_t payload_size);

/** Maps events to the handlers that need to be called.
 *
 * Note that the VWS_EV_SHUTDOWN has an implicit entry. If you add an
 * event for VWS_EV_SHUTDOWN, it will override the implicit version.
 */
struct vws_handler
{
    uint32_t event; /** Event ID */
    VWS_SERVICE_HANDLER handler; /** Handler for the event */
};

/** Structure encapsulating vws thread pool.
 */
struct vws_thread_pool
{
    const char *name; /** Name of the thread */
    const struct vws_handler *handlers; /** Event handlers */

    uint32_t initial_thread_count;       /** Initial thread count */
    bool     has_dynamic_thread;         /** false for FUSION */

    uint32_t running_thread_count;       /** Current running thread */

    uint32_t max_thread_count;           /** maximum number of thread can be created only for dynamic thread */
    uint32_t min_idle_thread_count;      /** minimum idle thread maintained, only for dynamic thread */
    uint32_t max_idle_thread_count;      /** maximum idle thread maintained. */
    uint32_t thread_idle_timeout;        /** number of idle seconds past before idle thread is destroyed */
    bool running;

    void *priv;                          /** Private data used by platform-dependent thread library */
};

/** Start a vws thread pool.
 *
 * @param[in] thr - thread parameters. Only \p name and \p handlers need
 *                  to be filled in.
 *
 * @retval 0 Thread pool started.
 *
 * @retval -1 Thread pool not started.
 */
int VWS_ThreadPoolInit(struct vws_thread_pool *thr);

/** Stop a vws thread pool.
 *
 * @param[in] thr - thread to stop.
 *
 * @retval 0 Thread pool terminated cleanly.
 *
 * @retval -1 Thread pool not terminated cleanly.
 */
int VWS_ThreadPoolTerm(struct vws_thread_pool *thr);

/** Post an event to be handled by service thread pool.
 *
 * @param[in] thr - thread to post to
 *
 * @param[in] event - event ID to post
 *
 * @param[in] payload - pointer to payload to post
 *
 * @param[in] payload_size - size of payload
 *
 * @retval 0 Post succeeded.
 *
 * @retval -1 Post failed.
 */
int VWS_ThreadPoolPost(const struct vws_thread_pool *pool,
                       uint32_t event,
                       const void *payload,
                       size_t payload_size);

/** Is the current thread part of this thread pool?
 *
 * @param[in] thr - thread to check.
 *
 * @return true If \p thr is the currently running thread, false
 * otherwise.
 */
bool VWS_ThreadPoolIsCurrent(const struct vws_thread_pool *thr);

/** @} */

/** @endcond */

#endif /* VWS_THR_POOL_H */
