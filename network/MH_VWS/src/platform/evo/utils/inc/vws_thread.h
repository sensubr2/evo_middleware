/*
 * Copyright (c) Cisco Systems, Inc. 2013
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Cisco and may not be used except in accordance with the terms of
 * the licence that you have entered into with Cisco.  Use of
 * this material without an express licence from Cisco shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

#ifndef VWS_THREAD_H_INCLUDED
#define VWS_THREAD_H_INCLUDED

#include "system_common.h"
#include "systemutil_thread.h"

/** @cond PRIVATE_API */

/** @defgroup VWS_THREAD Generic thread handling
 * @ingroup VWS_COMMON
 *
 * VWSS thread spawning functionality
 */

/** @addtogroup VWSS_THREAD
 * @{
 */

/** Creates a thread.
 *
 * Calls the standard SYSTEMUTIL routines to create threads for VWSS.
 * The thread is always created in the JOINABLE state.
 *
 * @param[in] thread - thread identifier
 *
 * @param[in] thread_name - thread name
 *
 * @param[in] start_routine - thread routine
 *
 * @param[in] *arg - Arguments to be passed to thread routine
 *
 * @retval returns #VWS_STATUS_OK or #VWS_STATUS_FAILED
 */
SYSTEM_STATUS VWS_ThreadCreate(SYSTEMUTIL_THR_Thread_t *thread,
                               const char *thread_name,
                               void *(*start_routine)(void *args),
                               void *arg);

/** Waits for the thread to terminate
 *
 * @param[in] thread - thread identifier
 *
 * @param[in] exit_val - Exit status of thread
 */
SYSTEM_STATUS VWS_ThreadJoin(SYSTEMUTIL_THR_Thread_t *thread,
                             SYSTEM_STATUS *exit_val);

/** @} */

/** @endcond */

#endif /* VWS_THREAD_H_INCLUDED */
