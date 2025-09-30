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

#ifndef VWS_CONTEXT_H_INCLUDED
#define VWS_CONTEXT_H_INCLUDED

#include "system_common.h"
#include "systemutil_ctx.h"

#if 0 /* g_vws_ctx is no-where defined ..Needs to taken up in clean-up activity.*/
extern SYSTEMUTIL_CTX_Context g_vws_ctx;
#endif /* g_vws_ctx is no-where defined ..Needs to taken up in clean-up activity.*/
/** @cond PRIVATE_API */

/** @defgroup VWS_CTX Reusable SYSTEMUTIL context
 * @ingroup VWS_COMMON
 *
 * VWS common context.
 *
 * This module manages a shared context for VWS per process. On the
 * first call we create the SYSTEMUTIL context. Further calls recieve
 * a pointer to that context.
 *
 * When the callers are finished with the context, they call
 * #VWS_ctxRelease. After all callers have released, we free the
 * SYSTEMUTIL context.
 */

/** @addtogroup VWS_CTX
 * @{
 */

/** Gets a SYSTEMUTIL context.
 *
 * The context is kept and shared with other modules that may need a
 * context until all callers release the context.
 *
 * @param[out] ctx - context that the caller can pass to SYSTEMUTIL
 * functions.
 *
 * @retval #VWS_STATUS_OK context allocated and returned.
 *
 * @retval #VWS_STATUS_FAILED context could not be allocated.
 */
SYSTEM_STATUS VWS_ctxGet(SYSTEMUTIL_CTX_Context *ctx);

/** Releases the context, allowing it to be freed */
void VWS_ctxRelease(void);

/** @} */

/** @endcond */

#endif /* VWS_CONTEXT_H_INCLUDED */
