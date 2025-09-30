/*
    Copyright (c) NDS Limited 2011

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef SSM_H
#define SSM_H

#include "system_common.h"

/** @cond PRIVATE_API */

/** @defgroup SSM
    @{
*/

/** @brief Returns the SSM version string.
  * @param[out] pStaticVersionString null terminated version string.
  * @retval #SSM_STATUS_OK
  *
  * Retrieves the standard component version string, whose length cannot
  * exceed COMPONENT_MAX_VERSION_STRING_LENGTH.
  */
SYSTEM_STATUS SSM_GetVersionString(char *pStaticVersionString);

/** @}
  * End of group SSM belonging
  */

/** @endcond PRIVATE_API */

#endif /* SSM_H */
