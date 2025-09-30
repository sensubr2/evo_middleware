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

#ifndef SSM_UPNP_COMMON_H
#define SSM_UPNP_COMMON_H

/** @cond PUBLIC_API */

/** @addtogroup SSM_API
    @{
*/


#include "system_common.h"
#include "stdint.h"
#include "ssm_upnp_exception.h"

#include "ssm_common.h"

#define SSM_UPNP_STATUS_BAD_PARAMETER_WARNING                (SSM_UPNP_STATUS_WARNING + 1U)   /*!< @brief Bad parameter warning */

#define SSM_UPNP_STATUS_UPNP_MALLOC_ERROR                    (SSM_UPNP_STATUS_ERROR + 1U)     /*!< @brief Memory allocation error */
#define SSM_UPNP_STATUS_UPNP_INIT_ERROR                      (SSM_UPNP_STATUS_ERROR + 23U)    /*!< @brief UPNP Init error */
#define SSM_UPNP_STATUS_UPNP_TERM_ERROR                      (SSM_UPNP_STATUS_ERROR + 24U)    /*!< @brief UPNP Term error */
#define SSM_UPNP_STATUS_UPNP_START_ERROR                     (SSM_UPNP_STATUS_ERROR + 25U)    /*!< @brief UPNP Start error */
#define SSM_UPNP_STATUS_UPNP_STOP_ERROR                      (SSM_UPNP_STATUS_ERROR + 26U)    /*!< @brief UPNP Stop error */
#define SSM_UPNP_STATUS_UPNP_NETWORK_UNAVAILABLE_ERROR       (SSM_UPNP_STATUS_ERROR + 27U)    /*!< @brief Network not available */
#define SSM_UPNP_STATUS_UPNP_NOT_IMPLEMENTED_ERROR           (SSM_UPNP_STATUS_ERROR + 28U)    /*!< @brief UPNP function not implemented */

#define SSM_UPNP_STATUS_FATAL_INIT_FAILURE                   (SSM_UPNP_STATUS_FATAL+3U)       /*!< @brief Init failure */
#define SSM_UPNP_STATUS_FATAL_TERM_FAILURE                   (SSM_UPNP_STATUS_FATAL+4U)       /*!< @brief Term failure */

/** @}
  * End of group SSM_COMMON belonging
  */

/** @endcond PRIVATE_API */


/** @}
  * End of group SSM_API belonging
  */


#endif /* SSM_UPNP_COMMON_H */


