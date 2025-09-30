/*
   Copyright (c) NDS Limited 2011

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#ifndef _CMDC_HEP_API_COMMON_H
#define _CMDC_HEP_API_COMMON_H

#include <system_common.h>

#include <systemstring.h>

/**
 * @defgroup CMDC_HEP   CMDC_HEP: CMDC_HEP UTIL API Functions
 */


/**
    @addtogroup  CMDC_HEP
 * @{
 */
 
/***************/
/* Definitions */
/***************/

#define  CMDC_HEP_COMP_ID        CMDC_COMP_ID

#define  CMDC_HEP_IF_ID          (1U)                /*!< @brief CMDC_HEP Interface Id. */

/* SYSTEM_STATUS return values.
 * These are returned by the functions specified in this document.
 */
/**  @brief SYSTEM_STATUS return values. These are returned by the functions specified in this document.
*/
#define CMDC_HEP_API_STATUS_OK                           (SYSTEM_MAKE_COMPONENT_STATUS(CMDC_HEP_COMP_ID, CMDC_HEP_IF_ID, SEVERITY_NONE,     0U))      /*!< @brief Success status for CMDC_HEP  */
#define CMDC_HEP_API_STATUS_INVALID_PARAMETER            (SYSTEM_MAKE_COMPONENT_STATUS(CMDC_HEP_COMP_ID, CMDC_HEP_IF_ID, SEVERITY_SEVERE,   1U))      /*!< @brief Invalid parameter */
#define CMDC_HEP_API_STATUS_NOT_SUPPORTED                (SYSTEM_MAKE_COMPONENT_STATUS(CMDC_HEP_COMP_ID, CMDC_HEP_IF_ID, SEVERITY_SEVERE,   2U))      /*!< @brief Requested feature is not supported */
#define CMDC_HEP_API_STATUS_TIMEOUT                      (SYSTEM_MAKE_COMPONENT_STATUS(CMDC_HEP_COMP_ID, CMDC_HEP_IF_ID, SEVERITY_SEVERE,   3U))      /*!< @brief A timeout occurs during the call */
#define CMDC_HEP_API_STATUS_FAILED                       (SYSTEM_MAKE_COMPONENT_STATUS(CMDC_HEP_COMP_ID, CMDC_HEP_IF_ID, SEVERITY_SEVERE,   4U))      /*!< @brief No matching element is found */
#define CMDC_HEP_API_STATUS_PARTIAL                      (SYSTEM_MAKE_COMPONENT_STATUS(CMDC_HEP_COMP_ID, CMDC_HEP_IF_ID, SEVERITY_NONE,     5U))      /*!< @brief Returned in case of partial retrieval of response */
#define CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE           (SYSTEM_MAKE_COMPONENT_STATUS(CMDC_HEP_COMP_ID, CMDC_HEP_IF_ID, SEVERITY_SEVERE,   6U))      /*!< @brief Returned in case of partial retrieval of response */
#define CMDC_HEP_API_STATUS_REQUEST_IN_PROGRESS          (SYSTEM_MAKE_COMPONENT_STATUS(CMDC_HEP_COMP_ID, CMDC_HEP_IF_ID, SEVERITY_NONE,     7U))      /*!< @brief Returned when a request is already in progress for the same request handle */


/**  @brief Handles used in CMDC_HEP interfaces
*/
typedef uint32_t CMDC_HEP_API_ClientHandle_t;                 /*!< @brief client register handle */
typedef uint32_t CMDC_HEP_API_ObjectHandle_t;                 /*!< @brief Handle for a CMDC_HEP Object */
typedef uint32_t CMDC_HEP_API_UserTag_t;                       /*!< @brief Identifier to match asynchronous responses with their requests */
typedef uint32_t CMDC_HEP_API_RequestHandle_t;                /*!< @brief Handle of a request */


/*
*******************************************************************************************
*******************************************************************************************
*/

/**  @brief Type of CMDC_HEP Client Request/Response Type
*/
typedef enum
{
    CMDC_HEP_API_RETRIEVAL_TYPE_UNDEF = 0,                               /*!< @brief Undefined value */
    CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION,                    /*!< @brief Purchase Transaction retrieval */
    CMDC_HEP_API_RETRIEVAL_TYPE_VIEWED_EVENT,                            /*!< @brief Viewed Event retrieval */
    CMDC_HEP_API_RETRIEVAL_TYPE_LAST                                     /*!< @brief Last value */
}CMDC_HEP_API_RetrievalType_t;

/**  @brief Declaration of CMDC_HEP_API_BooleanType_t
*/
typedef enum
{
    CMDC_HEP_API_BOOLEAN_UNDEF = -1,    /*!< @brief Undefined value */
    CMDC_HEP_API_BOOLEAN_FALSE,         /*!< @brief False Boolean value */
    CMDC_HEP_API_BOOLEAN_TRUE,          /*!< @brief True Boolean value */
    CMDC_HEP_API_BOOLEAN_LAST           /*!< @brief Last value */
}CMDC_HEP_API_BooleanType_t;

/***********************************************
************* CMDC_HEP Client API Error**********
************************************************/


/**  @brief CMDC_HEP Error Data fields
*/
typedef struct
{
    SYSTEMSTRING_Handle  error_name;     /*!< @brief Error Name */
    SYSTEMSTRING_Handle  error_value;    /*!< @brief Error Value */
}CMDC_HEP_ErrorData_t;

/**  @brief CMDC_HEP Error Response fields
*/
typedef struct
{
    uint32_t                   error_id;             /*!< @brief Error Id */
    SYSTEMSTRING_Handle        error_message;        /*!< @brief Error Source */
    uint32_t                   num_of_error_data;   /*!< @brief Number of error descriptions */
    CMDC_HEP_ErrorData_t      *error_data;          /*!< @brief array of error Descriptions*/
}CMDC_HEP_API_ErrorResponse_t;
/* @} */

#endif /* _CMDC_HEP_API_COMMON_H */
