/*
  Copyright (c) Cisco Systems, Inc. 2013-

  P R O P R I E T A R Y & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/
#ifndef VWS_COMMON_H
#define VWS_COMMON_H

#include "system_common.h"

#ifdef __cplusplus
#define EXTERN_C_BEGIN extern "C" {
#define EXTERN_C_END }
#else
#define EXTERN_C_BEGIN
#define EXTERN_C_END
#endif

EXTERN_C_BEGIN

#ifndef VWS_COMP_ID
#define VWS_COMP_ID  103
#endif /* !VWS_COMP_ID */
/**
 *  @defgroup VWS_TYPES VWS_TYPES : Videoscape Web Service Types
 *
 *  @{
 */

/* SYSTEM_STATUS return values.
 * These are returned by the functions specified in this document.
 */
#define VWS_STATUS_MACRO(VALUE, SEVERITY) \
(SYSTEM_MAKE_COMPONENT_STATUS(VWS_COMP_ID, 0, SEVERITY, VALUE)) /*!< @brief MACRO to generate return status for VWS  */

#define VWS_STATUS_OK                \
(VWS_STATUS_MACRO(0, SEVERITY_NONE)) /*!< @brief Success status for VWS  */

#define VWS_STATUS_INVALID_PARAMETER \
(VWS_STATUS_MACRO(1, SEVERITY_SEVERE)) /*!< @brief Invalid parameter */

#define VWS_STATUS_ERROR             \
(VWS_STATUS_MACRO(2, SEVERITY_SEVERE)) /*!< @brief Requested feature generated an internal error */

#define VWS_STATUS_NOT_IMPLEMENTED   \
(VWS_STATUS_MACRO(3, SEVERITY_SEVERE)) /*!< @brief the interface not implemented error */

#define VWS_STATUS_HANDLED           \
(VWS_STATUS_MACRO(4, SEVERITY_NONE)) /*!< @brief Successfully handled for VWSS  */

#define VWS_STATUS_BAD_HTTP_METHOD   \
(VWS_STATUS_MACRO(5, SEVERITY_SEVERE)) /*!< @brief Bad HTTP method */

#define VWS_STATUS_FAILED             \
(VWS_STATUS_MACRO(6, SEVERITY_SEVERE)) /*!< @brief Generic failure, unknown reason */

#define VWS_STATUS_TIMEOUT             \
(VWS_STATUS_MACRO(7, SEVERITY_SEVERE)) /*!< @brief The asynchronous request has timed out */

#define VWS_STATUS_MEM_ALLOC_FAILED    \
(VWS_STATUS_MACRO(8, SEVERITY_SEVERE)) /*!< @brief Failed to allocate memory */

#define VWS_STATUS_CONTENT_NOT_FOUND   \
(VWS_STATUS_MACRO(9, SEVERITY_SEVERE)) /*!< @brief the content has not been found or the set top box preferences have not been set to allow content sharing */

#define VWS_STATUS_FILE_NOT_FOUND      \
(VWS_STATUS_MACRO(10, SEVERITY_SEVERE)) /*!< @brief file could not be opened */

#define VWS_STATUS_SETTING_NOT_FOUND   \
(VWS_STATUS_MACRO(11, SEVERITY_SEVERE)) /*!< @brief A particular setting could not be found */

#define VWS_STATUS_FILE_NOT_CLOSED     \
(VWS_STATUS_MACRO(12, SEVERITY_SEVERE)) /*!< @brief file could not be closed  */

#define VWS_STATUS_PROVISIONING_DATA_NOT_READY     \
(VWS_STATUS_MACRO(13, SEVERITY_SEVERE)) /*!< @brief file could not be closed  */

/*!< @brief Maximum length of strings returned by the VWS. This includes the terminating null character. */
#define VWS_MAX_STRING_LENGTH   COMPONENT_MAX_VERSION_STRING_LENGTH

#define VWS_MAX_URI_LEN             (256U)

/** @} */

EXTERN_C_END

#endif   /*VWS_COMMON_H*/




