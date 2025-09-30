/*
    Copyright (c) NDS Limited 2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef SSM_COMMON_H
#define SSM_COMMON_H

/** @cond PUBLIC_API */

/** @addtogroup SSM_API
    @{
*/


#include "system_common.h"
#include "stdint.h"

/* the following are defined by SSM in FUSION DMS build */

#define SSM_UPNP_API (1U)

#ifndef SSM_UPNP_COMP_ID
#define SSM_UPNP_COMP_ID 100U
#endif

/** @brief Status returned when the function completed successfully and
  * all output parameters are valid.
  */
#define SSM_STATUS_OK (SYSTEM_MAKE_COMPONENT_STATUS(SSM_UPNP_COMP_ID, SSM_UPNP_API, SEVERITY_NONE,0U))
#define SSM_UPNP_STATUS_OK SSM_STATUS_OK        /**< Status ok */


#define SSM_UPNP_STATUS_WARNING (SYSTEM_MAKE_COMPONENT_STATUS(SSM_UPNP_COMP_ID, SSM_UPNP_API, SEVERITY_WARNING,100U))

/* ERROR SYSTEM STATUS error codes */
/** @brief Status returned when the function did not complete successfully due to an error
  */
#define SSM_UPNP_STATUS_ERROR (SYSTEM_MAKE_COMPONENT_STATUS(SSM_UPNP_COMP_ID, SSM_UPNP_API, SEVERITY_SEVERE,200U))

#define SSM_UPNP_STATUS_FATAL (SYSTEM_MAKE_COMPONENT_STATUS(SSM_UPNP_COMP_ID, SSM_UPNP_API, SEVERITY_FATAL,300U))   /**< Status fatal */

/** @}
  * End of group SSM_COMMON belonging
  */

/** @endcond PRIVATE_API */


/** @}
  * End of group SSM_API belonging
  */


#endif /* SSM_COMMON_H */

