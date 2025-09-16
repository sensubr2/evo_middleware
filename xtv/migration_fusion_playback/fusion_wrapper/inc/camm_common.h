/*
    Copyright (c) NDS Limited 2005-2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material
*/

#ifndef CAMM_CMON_H_
#define CAMM_CMON_H_

/**
 * @if STANDALONE_ICD
 * @mainpage CAMM ICD Main Page
 * @par Darwin Platform Components
 * - @ref CAMM_API
 * @endif
 */

#include <camm.h>

#include <diag_log.h>

#include <stdint.h>
#include "system_common.h"

/**
 * @defgroup CAMM_API CAMM_API: CAMM API functions
 *
 * The CA Module Management component defines a unified CA interface on which the middleware services components rely
 * and exposes a unique contact point to CA within the system. \n
 * It provides support for a powerful integration of the NDS VideoGuard CA System. \n
 * The CA Module Management component is twofold:
 * @li It abstracts the middleware from the CA System (hereafter referred to as a CA Module).
 * @li The other way around, it also abstracts the CA Module from the middleware.
 *
 * @addtogroup CAMM_API
 * @{
 *   @defgroup CAMM_API_COMMON    CAMM_API_COMMON: Declaration of CAMM common defintions.
 *   @defgroup CAMM_API_TYPES     CAMM_API_TYPES: Shared CAMM types between the CAMM server and the client library.
 *   @defgroup CAMM_API_DEVICEMAN CAMM_API_DEVICEMAN: Declaration of CAMM Device Manager functions.
 *   @defgroup CAMM_API_CTRL      CAMM_API_CTRL: CAMM Component Control.
 *   @defgroup CAMM_API_MNGT      CAMM_API_MNGT CAMM: Declaration of CAMM management funtions.
 *   @defgroup CAMM_API_MODULE    CAMM_API_MODULE: Declaration of CAMM CA Module functions.
 *   @defgroup CAMM_API_CLIENT    CAMM_API_CLIENT: Declaration of CAMM client functions.
 *   @defgroup CAMM_API_MCI       CAMM_API_MCI: CAMM MCI interface.
 *
 *   @ingroup CAMM_API
 * @}
 */

/**
 * @addtogroup CAMM_API_COMMON
 * @{
 */

#define CAMM_NAME    "CAMM"			
/*!< @brief CAMM component name	*/

#define CAMM_API_ID 1U
/*!< @brief Creates CAMM API ID */

#define CAMM_STATUS_OK (SYSTEM_MAKE_COMPONENT_STATUS(CAMM_COMP_ID, CAMM_API_ID, SEVERITY_NONE, 0U))
/*!< @brief OK status. */
#define CAMM_STATUS_INVALID_PARAMETER (SYSTEM_MAKE_COMPONENT_STATUS(CAMM_COMP_ID, CAMM_API_ID, SEVERITY_SEVERE, 1U))
/*!< @brief Invalid parameter passed in. */
#define CAMM_STATUS_CAM_NOT_FOUND (SYSTEM_MAKE_COMPONENT_STATUS(CAMM_COMP_ID, CAMM_API_ID, SEVERITY_WARNING, 2U))
/*!< @brief No CA Module matching the provider Id. */
#define CAMM_STATUS_INVALID_SESSION (SYSTEM_MAKE_COMPONENT_STATUS(CAMM_COMP_ID, CAMM_API_ID, SEVERITY_SEVERE, 3U))
/*!< @brief Invalid Session Id. */
#define CAMM_STATUS_MSO_MISSING (SYSTEM_MAKE_COMPONENT_STATUS(CAMM_COMP_ID, CAMM_API_ID, SEVERITY_SEVERE, 4U))
/*!< @brief No MSO reveived yet. */
#define CAMM_STATUS_NOT_SUPPORTED (SYSTEM_MAKE_COMPONENT_STATUS(CAMM_COMP_ID, CAMM_API_ID, SEVERITY_SEVERE, 5U))
/*!< @brief Operation not supported. */
#define CAMM_STATUS_NOT_OK (SYSTEM_MAKE_COMPONENT_STATUS(CAMM_COMP_ID, CAMM_API_ID, SEVERITY_SEVERE, 6U))
/*!< @brief Not OK status. */
#define CAMM_STATUS_DEVICE_IN_USE (SYSTEM_MAKE_COMPONENT_STATUS(CAMM_COMP_ID, CAMM_API_ID, SEVERITY_SEVERE, 7U))
/*!< @brief Device in use. */
#define CAMM_STATUS_FATAL (SYSTEM_MAKE_COMPONENT_STATUS(CAMM_COMP_ID, CAMM_API_ID, SEVERITY_FATAL, 0xFFU))
/*!< @brief Unable to start/term CAMM. */

/**
 * @brief CA Provider Id.
 */
typedef uint32_t CAMM_CAProviderId;

/* @} */

#endif /* CAMM_CMON_H_ */


