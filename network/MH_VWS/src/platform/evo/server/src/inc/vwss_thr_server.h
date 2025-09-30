/*
 * Copyright (c) NDS Limited 2009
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

/* VWSS Server inter thread communication
 *
 * This module encapsulates the thread that handles internal calls, as
 * well as RPC calls. The RPC calls are farmed out to vwss_rpc_server.c
 */

#ifndef VWSS_THR_SERVER_H
#define VWSS_THR_SERVER_H

#include <stddef.h>
#include "system_common.h"
#include "vwss_itc_types.h"

/** @cond PRIVATE_API */

/** @defgroup VWSS_THR_SERVER Main thread instance
 * @ingroup VWSS_INTERNAL
 *
 * Main thread for the server side of the component.
 *
 * The main thread tends to deal mainly with the following:
 * @li component initialisation
 * @li component termination
 * @li Runlevel changes
 * @li RPC communication with the client
 */

/** @addtogroup VWSS_THR_SERVER
 * @{
 */

#define VWSS_CDS_S_ITC_EV_START                  0x80u
#define VWSS_CDS_S_ITC_EV_UPDATE_ALARM           (VWSS_CDS_S_ITC_EV_START + 0u)
#define VWSS_CDS_S_ITC_EV_UPDATE_EVENT           (VWSS_CDS_S_ITC_EV_START + 1u)

#define VWSS_CDS_S_ITC_EV_CB_ASYNC_ACTION        (VWSS_CDS_S_ITC_EV_START + 10u)
#define VWSS_CDS_S_ITC_EV_SIM_MESSAGE            (VWSS_CDS_S_ITC_EV_START + 13u)
#define VWSS_CDS_S_ITC_EV_CB_BOOKING_STATUS      (VWSS_CDS_S_ITC_EV_START + 16u)
#define VWSS_CDS_S_ITC_EV_CB_ACT_DUR_RETRIEVED   (VWSS_CDS_S_ITC_EV_START + 17u)
#define VWSS_CDS_S_ITC_EV_CB_UPNP_START          (VWSS_CDS_S_ITC_EV_START + 18u)
#define VWSS_CDS_S_ITC_EV_CB_UPNP_STOP           (VWSS_CDS_S_ITC_EV_START + 19u)
#define VWSS_CDS_S_ITC_EV_REMOTE_SERVER_CHANGE   (VWSS_CDS_S_ITC_EV_START + 20u)
#define VWSS_CDS_S_ITC_EV_VGC_NOTIFY             (VWSS_CDS_S_ITC_EV_START + 21u)


/** Create a thread to handle calls
 *
 * @retval #VWS_STATUS_OK - thread created
 *
 * @retval #VWS_STATUS_FAILED - thread not created
 */
SYSTEM_STATUS VWSS_SV_THR_Init(void);

/** Destroy the thread
 *
 * @retval #VWS_STATUS_OK - thread destroyed
 *
 * @retval #VWS_STATUS_FAILED - thread not destroyed
 */
SYSTEM_STATUS VWSS_SV_THR_Term(void);

/* Post an ITC event
 *
 * Pass an event to the main thread to handle.
 *
 * @param[in] buf - data.
 *
 * @param[in] length - size of \p buf in bytes.
 *
 * @retval #VWS_STATUS_OK - post event succeeded.
 *
 * @retval #VWS_STATUS_FAILED - post event failed.
 *
 */
SYSTEM_STATUS VWSS_SV_THR_PostEvent(uint32_t event, const void *buf, size_t length);

/** Post an RPC event.
 *
 * An RPC event can be a response (or call) from the server.
 *
 * The caller should not free the data pointed to by the input parameter. It
 * must be deallocated by the event handler.
 *
 * @param[in] buf - RPC data: must contain a reference to a pointer to be
 * double dereferenced by the event handler.
 *
 * @retval #VWS_STATUS_OK - post RPC event succeeded.
 *
 * @retval #VWS_STATUS_FAILED - post RPC event failed.
 *
 */
SYSTEM_STATUS VWSS_SV_THR_PostRPCEvent(const void *buf);

/** @} */

/** @endcond */

#endif /* VWSS_THR_SERVER_H */
