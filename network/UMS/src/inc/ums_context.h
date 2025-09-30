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

#ifndef UMS_CONTEXT_H_INCLUDED
#define UMS_CONTEXT_H_INCLUDED

#include "system_common.h"
#include "systemutil_ctx.h"

/** @cond PRIVATE_API */

/** @defgroup UMS_CTX Reusable SYSTEMUTIL context
 * @ingroup UMS_COMMON
 *
 * UMS common context.
 *
 * This module manages a shared context for UMS per process. On the
 * first call we create the SYSTEMUTIL context. Further calls recieve
 * a pointer to that context.
 *
 * When the callers are finished with the context, they call
 * #UMS_ctxRelease. After all callers have released, we free the
 * SYSTEMUTIL context.
 */

/** @addtogroup UMS_CTX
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
 * @retval #UMS_STATUS_OK context allocated and returned.
 *
 * @retval #UMS_STATUS_FAILED context could not be allocated.
 */
SYSTEM_STATUS UMS_ctxGet(SYSTEMUTIL_CTX_Context *ctx);

/** Releases the context, allowing it to be freed */
void UMS_ctxRelease(void);

/** @} */

/** @endcond */

#endif /* UMS_CONTEXT_H_INCLUDED */
