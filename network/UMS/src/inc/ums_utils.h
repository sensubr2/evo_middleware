/*
 * Copyright (c) NDS Limited 2012
 *
 * P R O P R I E T A R Y   &   C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

#ifndef UMS_UTILS_H
#define UMS_UTILS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @cond PRIVATE_API */

/** @defgroup UMS_UTILS General Utilities
 * @ingroup UMS_COMMON
 *
 * This module contains generally useful functions, which might be used on
 * server side.
 */

/** @addtogroup UMS_UTILS
 * @{
 */

/** Do nothing for time period with mS resolution
 *
 * @param[in] mS - Required delay in milliseconds.
 *
 * @return 0 if success and -1 on failure (i.e. sleep interrupted by a signal).
 */
int UMS_milliSecSleep(uint32_t mS);

/** @} */

/** @endcond */

#ifdef __cplusplus
}
#endif

#endif /* SCM_UTILS_H */
