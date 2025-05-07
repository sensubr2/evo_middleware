/*
    Copyright (c) NDS Limited 2005

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef CAPTRANS_COMMON_H_
#define CAPTRANS_COMMON_H_

#include <stdint.h>
#include "captrans.h"

/** @cond PUBLIC_API */


/**
 * @defgroup CAPTRANS_TYPES CAPTRANS Common Types
 *
 * @{
 */

/** @brief Standard function return values
  * @sa #CAPTRANS_STATUS_OK
  * @sa #CAPTRANS_STATUS_NOT_OK
  * @sa #CAPTRANS_STATUS_PARAMETER_ERROR
  * @sa #CAPTRANS_STATUS_HARDWARE_ERROR
  * @sa #CAPTRANS_STATUS_NOT_IMPLEMENTED
  */
typedef SYSTEM_STATUS CAPTRANS_STATUS;

#define CAPTRANS_STATUS_OK              (SYSTEM_MAKE_COMPONENT_STATUS(CAPTRANS_COMP_ID, 0U, SEVERITY_NONE,   0U))   /*!< @brief Operation completed successfully */
#define CAPTRANS_STATUS_NOT_OK          (SYSTEM_MAKE_COMPONENT_STATUS(CAPTRANS_COMP_ID, 0U, SEVERITY_SEVERE, 1U))   /*!< @brief Operation failed */
#define CAPTRANS_STATUS_PARAMETER_ERROR (SYSTEM_MAKE_COMPONENT_STATUS(CAPTRANS_COMP_ID, 0U, SEVERITY_SEVERE, 2U))   /*!< @brief One or more parameters was not correct */
#define CAPTRANS_STATUS_HARDWARE_ERROR  (SYSTEM_MAKE_COMPONENT_STATUS(CAPTRANS_COMP_ID, 0U, SEVERITY_SEVERE, 3U))   /*!< @brief Operation failed due to CDI error */
#define CAPTRANS_STATUS_NOT_IMPLEMENTED (SYSTEM_MAKE_COMPONENT_STATUS(CAPTRANS_COMP_ID, 0U, SEVERITY_SEVERE, 4U))   /*!< @brief Function has not been implemented */
#define CAPTRANS_STATUS_OUT_OF_MEMORY   (SYSTEM_MAKE_COMPONENT_STATUS(CAPTRANS_COMP_ID, 0U, SEVERITY_SEVERE, 5U))   /*!< @brief Operation failed due to insufficient memory */


/* @} */

/** @endcond PUBLIC_API */

#endif

