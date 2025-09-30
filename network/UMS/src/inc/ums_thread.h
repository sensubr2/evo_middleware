/*
 * Copyright (c) NDS Limited 2011
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

#ifndef UMS_THREAD_H_INCLUDED
#define UMS_THREAD_H_INCLUDED

#include "system_common.h"
#include "systemutil_thread.h"

/** @cond PRIVATE_API */

/** @defgroup UMS_THREAD Generic thread handling
 * @ingroup UMS_COMMON
 *
 * UMS thread spawning functionality
 */

/** @addtogroup UMS_THREAD
 * @{
 */

/** Creates a thread.
 *
 * Calls the standard SYSTEMUTIL routines to create threads for UMS.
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
 * @retval returns #UMS_STATUS_OK or #UMS_STATUS_FAILED
 */
SYSTEM_STATUS UMS_ThreadCreate(SYSTEMUTIL_THR_Thread_t *thread,
                               const char *thread_name,
                               void *(*start_routine)(void *args),
                               void *arg);

/** Waits for the thread to terminate
 *
 * @param[in] thread - thread identifier
 *
 * @param[in] exit_val - Exit status of thread
 */
SYSTEM_STATUS UMS_ThreadJoin(SYSTEMUTIL_THR_Thread_t *thread,
                             SYSTEM_STATUS *exit_val);

/** @} */

/** @endcond */

#endif /* UMS_THREAD_H_INCLUDED */

