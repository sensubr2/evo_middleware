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

#ifndef UMS_THR_HANDLER_H
#define UMS_THR_HANDLER_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include "system_common.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"

/** @cond PRIVATE_API */

/** @defgroup UMS_THR_HANDLER Generic thread handler
 * @ingroup UMS_COMMON
 *
 * Provides a default handler function for threads which simply need
 * to dispatch events. The events that needs to be dispatched (and the
 * associated callback functions) are defined in the call to
 * #UMS_ServiceThreadInit. Events can be posted to the thread with
 * #UMS_ServiceThreadPost. The thread will be terminated by a call to
 * #UMS_ServiceThreadTerm.
 */

/** @addtogroup UMS_THR_HANDLER
 * @{
 */

/** Common shutdown event
 *
 * No other event should use this ID.
 */
#define UMS_EV_SHUTDOWN 0xE0000001u

/* Used to terminate event list */
#define UMS_EV_LASTVALUE 0xE0000000u

/** Function prototype for handlers */
typedef void (*SERVICE_HANDLER)(const void *payload);

/** Maps events to the handlers that need to be called.
 *
 * Note that the UMS_EV_SHUTDOWN has an implicit entry. If you add an
 * event for UMS_EV_SHUTDOWN, it will override the implicit version.
 */
struct ums_handler
{
    uint32_t event; /** Event ID */
    SERVICE_HANDLER handler; /** Handler for the event */
};

/** Structure encapsulating service thread.
 */
struct service_thread
{
    const char *name; /** Name of the thread */
    const struct ums_handler *handlers; /** Event handlers */

    SYSTEMITC_API_QUEUE queue;
    SYSTEMUTIL_THR_Thread_t id;
    bool running;
    SYSTEM_STATUS result;
};

/** Start a service thread.
 *
 * @param[in] thr - thread parameters. Only \p name and \p handlers need
 *                  to be filled in.
 *
 * @retval UMS_STATUS_OK Thread started.
 *
 * @retval UMS_STATUS_FAILED Thread not started.
 */
SYSTEM_STATUS UMS_ServiceThreadInit(struct service_thread *thr);

/** Stop a service thread.
 *
 * @param[in] thr - thread to stop.
 *
 * @retval UMS_STATUS_OK Thread terminated cleanly.
 *
 * @retval UMS_STATUS_FAILED Thread not terminated cleanly.
 */
SYSTEM_STATUS UMS_ServiceThreadTerm(struct service_thread *thr);

/** Post an event to the service thread.
 *
 * @param[in] thr - thread to post to
 *
 * @param[in] event - event ID to post
 *
 * @param[in] payload - pointer to payload to post
 *
 * @param[in] payload_size - size of payload
 *
 * @retval UMS_STATUS_OK Post succeeded.
 *
 * @retval UMS_STATUS_FAILED Post failed.
 */
SYSTEM_STATUS UMS_ServiceThreadPost(const struct service_thread *thr,
                                    uint32_t event,
                                    const void *payload,
                                    size_t payload_size);

/** @} */

/** @endcond */

#endif /* UMS_THR_HANDLER_H */

