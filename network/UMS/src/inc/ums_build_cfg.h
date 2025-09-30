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

#ifndef UMS_BUILD_CFG_H_
#define UMS_BUILD_CFG_H_

#include <stdint.h>


/** @cond PRIVATE_API */

/** @defgroup UMS_BLD_CFG Build Configuration
 * @ingroup UMS_COMMON
 *
 * This is a set of wrappers around the project build options provided by
 * PROJECT_DEFINES. They perform the appropriate type conversion etc.
 */

/** @addtogroup UMS_BLD_CFG
 * @{
 */

/** @brief Returns maximum number of properties(CDS & SRS) supported by project.
 *
 * Configured via PROJECT_DEFINES in build system.
 */
uint32_t UMS_BCFG_MaxNumProps(void);

/** @brief Returns maximum number of CDS properties supported by project.
 *
 * Configured via PROJECT_DEFINES in build system.
 */
uint32_t UMS_BCFG_MaxNumCDSProps(void);

/** @} */

/** @endcond */

#endif /* UMS_BUILD_CFG_H_ */
