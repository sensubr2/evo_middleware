/**
 * @verbatim
 *
 * Copyright (c) NDS Limited 2005-2008
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 * 
 * @endverbatim
 *
 * @brief SYSTEMUTIL component
 */

#ifndef SYSTEMUTIL_H_
#define SYSTEMUTIL_H_

#include "system_common.h"

#ifdef __cplusplus
extern  "C"
{
#endif

/**
 * @defgroup SYSTEMUTIL SYSTEMUTIL LIBRARIES
 * @addtogroup SYSTEMUTIL
 * @{
 *    @defgroup SYSTEMUTIL_HDL     SYSTEMUTIL_HANDLE
 *    @defgroup SYSTEMUTIL_LIBC    SYSTEMUTIL_LIBC
 *    @ingroup SYSTEMUTIL
 * @}
 */

/** @addtogroup SYSTEMUTIL
  *  @{
  */

/**  @brief Returns component version string
  *  @param[out] pStaticVersionString null terminated version string 
  *
  *  @retval #SYSTEMUTIL_STATUS_OK 
  *
  *  Retrieves the standard component's version string, whose length cannot 
  *  exceed COMPONENT_MAX_VERSION_STRING_LENGTH
  */
    SYSTEM_STATUS SYSTEMUTIL_GetVersionString(char *pStaticVersionString);

/** @} */

#ifdef __cplusplus
};
#endif

#endif         /* SYSTEMUTIL_H_ */
