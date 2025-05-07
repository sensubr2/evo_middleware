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
 * @brief SYSTEMUTIL common definitions
 *
 */

#ifndef SYSTEMUTIL_COMMON_H_
#define SYSTEMUTIL_COMMON_H_

#ifndef MH_CORE_4_0_TTXT
#include <stdint.h>
#endif

#ifdef __cplusplus
extern  "C"
{
#endif

/**
 * @if STANDALONE_ICD
 * @mainpage SYSTEMUTIL ICD Main Page
 *
 * SYSTEMUTIL Common Header File
 *
 * @author David Rhodes
 * @version F18.3.REL
 * @date 12/03/2008
 *
 * @endif
 */

#define SYSTEMUTIL_IF_ID     (1)

/*
 Success or failure values for exit status of SYSTEMUTIL methods.
*/
#define SYSTEMUTIL_STATUS_OK                (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMUTIL_COMP_ID, SYSTEMUTIL_IF_ID, SEVERITY_NONE,    0))
/*!< @brief Success status for SYSTEMUTIL. */
#define SYSTEMUTIL_STATUS_FAILED            (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMUTIL_COMP_ID, SYSTEMUTIL_IF_ID, SEVERITY_SEVERE,  1))
/*!< @brief Failure status for SYSTEMUTIL. */
#define SYSTEMUTIL_STATUS_NO_MEMORY         (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMUTIL_COMP_ID, SYSTEMUTIL_IF_ID, SEVERITY_SEVERE,  2))
/*!< @brief No more memory available. */
#define SYSTEMUTIL_STATUS_INVALID_PARAMETER (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMUTIL_COMP_ID, SYSTEMUTIL_IF_ID, SEVERITY_SEVERE,  3))
/*!< @brief Invalid parameter. */
#define SYSTEMUTIL_STATUS_NULL_POINTER      (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMUTIL_COMP_ID, SYSTEMUTIL_IF_ID, SEVERITY_SEVERE,  4))
/*!< @brief Null pointer. */
#define SYSTEMUTIL_STATUS_EMPTY             (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMUTIL_COMP_ID, SYSTEMUTIL_IF_ID, SEVERITY_SEVERE,  5))
/*!< @brief Object is empty. */
#define SYSTEMUTIL_STATUS_NOT_IMPLEMENTED   (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMUTIL_COMP_ID, SYSTEMUTIL_IF_ID, SEVERITY_SEVERE,  6))
/*!< @brief Not Implemented. */
#define SYSTEMUTIL_STATUS_NO_SPACE          (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMUTIL_COMP_ID, SYSTEMUTIL_IF_ID, SEVERITY_SEVERE,  7))
/*!< @brief No more space or resources available. */
#define SYSTEMUTIL_STATUS_NOT_EMPTY         (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMUTIL_COMP_ID, SYSTEMUTIL_IF_ID, SEVERITY_SEVERE,  8))
/*!< @brief Object is not empty. */
#define SYSTEMUTIL_STATUS_IN_USE            (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMUTIL_COMP_ID, SYSTEMUTIL_IF_ID, SEVERITY_SEVERE,  9))
/*!< @brief Object is in use. */
#define SYSTEMUTIL_STATUS_FULL              (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMUTIL_COMP_ID, SYSTEMUTIL_IF_ID, SEVERITY_SEVERE,  10))
/*!< @brief Object is full. */
#define SYSTEMUTIL_STATUS_INVALID_OBJECT   (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMUTIL_COMP_ID, SYSTEMUTIL_IF_ID, SEVERITY_SEVERE,  11))
/*!< @brief Invalid object. */
#define SYSTEMUTIL_STATUS_ALREADY_DONE      (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMUTIL_COMP_ID, SYSTEMUTIL_IF_ID, SEVERITY_SEVERE,  12))
/*!< @brief Already done. */
#define SYSTEMUTIL_STATUS_TIMEDOUT          (SYSTEM_MAKE_COMPONENT_STATUS(SYSTEMUTIL_COMP_ID, SYSTEMUTIL_IF_ID, SEVERITY_SEVERE,  13))
/*!< @brief Timed out. */

#ifdef __cplusplus
};
#endif

#endif         /* SYSTEMUTIL_COMMON_H_ */
