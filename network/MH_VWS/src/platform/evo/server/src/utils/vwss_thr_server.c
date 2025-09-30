/*
 * Copyright (c) NDS Limited 2012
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

/* VWSS Server thread functionality
 *
 * This module encapsulates the thread that handles the RPC calls
 * (received via IPC). It provides simple functions that allow the
 * other modules in this component to access the functionality without
 * exposing unnecessary details.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "system_common.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "vwss_common.h"

#include "vwss_private.h"
#include "vwss_diag.h"
#include "vws_thread.h"
#include "vwss_thr_handler.h"
#include "vwss_itc_types.h"
#include "vwss_server.h"

/* Headers defining function prototypes */
#include "vwss_thr_server.h"

/*******************/
/* Local Variables */
/*******************/

const struct vwss_handler f_svr_handlers[] =
{
#ifndef EVO_STACK
    { VWSS_SV_ITC_EV_CHANGE_RUNLEVEL, VWSS_DoRunLevelRequest },
    { VWSS_CDS_S_ITC_EV_SIM_MESSAGE,  VWSS_HandleSimMessage },
#endif
    { VWSS_SV_ITC_EV_RESTFUL_REQUEST, VWSS_ProcessRestfulRequest },

    /* terminate list */
    { VWSS_EV_LASTVALUE, NULL }
};

static struct service_thread f_svr_thread =
{
    "VWSS_SV",
    &f_svr_handlers[0]
};

/**********************/
/* Exported Functions */
/**********************/

SYSTEM_STATUS VWSS_SV_THR_PostEvent(uint32_t event, const void *buf, size_t length)
{
    SYSTEM_STATUS status;

    status = VWSS_ServiceThreadPost(&f_svr_thread, event, buf, length);

    return status;
}

SYSTEM_STATUS VWSS_SV_THR_PostRPCEvent(const void *buf)
{
    SYSTEM_STATUS status;

    status = VWSS_SV_THR_PostEvent(VWSS_SV_ITC_EV_RPC, &buf, sizeof(buf));

    return status;
}

SYSTEM_STATUS VWSS_SV_THR_Init(void)
{
    SYSTEM_STATUS status;

    status = VWSS_ServiceThreadInit(&f_svr_thread);

    return status;
}

/* You cannot call this function from the server thread itself. The
 * ThreadJoin will fail (pthread EDEADLK). If we don't clean up after
 * SYSTEMITC we leak resources. If we do clean up then the server
 * thread will crash on its next pend.
 */
SYSTEM_STATUS VWSS_SV_THR_Term(void)
{
    SYSTEM_STATUS status;

    status = VWSS_ServiceThreadTerm(&f_svr_thread);

    return status;
}
