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

/* Standard interfaces - headers */
#include <stdint.h>
#include <stdbool.h>
#include <nds/xstd.h>

/* System Util interfaces - headers */
#include "system_common.h"
#include "systemstring.h"
#include "systemlang.h"
#include "systemtime.h"
#include "systemlocator.h"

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
#define CMDC_HEP_API_STATUS_ALREADY_EXIST                (SYSTEM_MAKE_COMPONENT_STATUS(CMDC_HEP_COMP_ID, CMDC_HEP_IF_ID, SEVERITY_NONE,     8U))      /*!< @brief Returned when a requested property  is already in been created for the same request handle,Presently internal to HEP not exposed to HEP yet.*/

#define CMDC_HEP_API_INVALID_PROPERTY_VALUE             (0x0)

/**  @brief All CMDC HEP related invalid or undefined values - placed here
*/
#define CMDC_HEP_API_INVALID_HANDLE                      NULL  /*!< @brief Invalid Handle */
#define CMDC_HEP_API_ROOT_OBJECT_HANDLE                  0xFFFFFFFFU

/**  @brief Type of CMDC_HEP Client Purchase Status
*/

#define CMDC_HEP_API_PURCHASE_STATUS_INVALID            (CMDC_HEP_API_INVALID_PROPERTY_VALUE) /*!< @brief CMDC_HEP Purchase Status Invalid. */
#define CMDC_HEP_API_PURCHASE_STATUS_PURCHASED          (0x1) /*!< @brief CMDC_HEP Only Purchased records. */
#define CMDC_HEP_API_PURCHASE_STATUS_CANCELLED          (0x2) /*!< @brief CMDC_HEP Only cancelled records. */
#define CMDC_HEP_API_PURCHASE_STATUS_SWAPPED            (0x3) /*!< @brief CMDC_HEP Only Swapped records. */
#define CMDC_HEP_API_PURCHASE_STATUS_ALL                (0x4) /*!< @brief CMDC_HEP All records. */

/**  @brief Type of CMDC_HEP Client Purchase Transition Status
*/

#define CMDC_HEP_API_PURCHASE_TRANSITION_STATUS_INVALID            (CMDC_HEP_API_INVALID_PROPERTY_VALUE) /*!< @brief CMDC_HEP Purchase Transition Status Invalid. */
#define CMDC_HEP_API_PURCHASE_TRANSITION_STATUS_STARTED            (0x1) /*!< @brief CMDC_HEP Purchase Transition started */
#define CMDC_HEP_API_PURCHASE_TRANSITION_STATUS_COMPLETED          (0x2) /*!< @brief CMDC_HEP Purchase completed. */


/**  @brief Type of CMDC_HEP Client Expiration Status
*/

#define CMDC_HEP_API_EXPIRATION_STATUS_INVALID          (CMDC_HEP_API_INVALID_PROPERTY_VALUE) /*!< @brief CMDC_HEP Expiration Status Invalid. */
#define CMDC_HEP_API_EXPIRATION_STATUS_ACTIVE           (0x1) /*!< @brief CMDC_HEP Only Active records. */
#define CMDC_HEP_API_EXPIRATION_STATUS_EXPIRED          (0x2) /*!< @brief CMDC_HEP Only Expired records. */
#define CMDC_HEP_API_EXPIRATION_STATUS_ALL              (0x3) /*!< @brief CMDC_HEP All records. */

/**  @brief Type of CMDC_HEP Client Payment type
*/

#define CMDC_HEP_API_PAYMENT_TYPE_INVALID             (CMDC_HEP_API_INVALID_PROPERTY_VALUE) /*!< @brief CMDC_HEP Payment Type Invalid. */
#define CMDC_HEP_API_PAYMENT_TYPE_CREDIT              (0x1) /*!< @brief CMDC_HEP Payment type by Credit */
#define CMDC_HEP_API_PAYMENT_TYPE_CONFIRMATION        (0x2) /*!< @brief CMDC_HEP Payment type by Confirmation  */
#define CMDC_HEP_API_PAYMENT_TYPE_DEBIT               (0x3) /*!< @brief CMDC_HEP Payment type by Debit */
#define CMDC_HEP_API_PAYMENT_TYPE_MICRO_PAYMENT       (0x4) /*!< @brief CMDC_HEP Payment type by Micro Payment */
#define CMDC_HEP_API_PAYMENT_TYPE_RESERVED            (0x5) /*!< @brief CMDC_HEP Payment type - Reserved for future use */

/**  @brief Type of CMDC_HEP Client Authorization type
*/

#define CMDC_HEP_API_AUTHORIZATION_TYPE_INVALID            (CMDC_HEP_API_INVALID_PROPERTY_VALUE) /*!< @brief CMDC_HEP Authorization Type Invalid. */
#define CMDC_HEP_API_AUTHORIZATION_TYPE_SUBSCRIPTION       (0x1) /*!< @brief CMDC_HEP Authorization type as Subscription */
#define CMDC_HEP_API_AUTHORIZATION_TYPE_BUNDLE             (0x2) /*!< @brief CMDC_HEP Authorization type as Bundle */
#define CMDC_HEP_API_AUTHORIZATION_TYPE_SVOD               (0x3) /*!< @brief CMDC_HEP Authorization type as SVOD */
#define CMDC_HEP_API_AUTHORIZATION_TYPE_PPV                (0x4) /*!< @brief CMDC_HEP Authorization type as PPV */
#define CMDC_HEP_API_AUTHORIZATION_TYPE_TVOD               (0x5) /*!< @brief CMDC_HEP Authorization type as TVOD */


/**  @brief Handles used in CMDC_HEP interfaces
*/
typedef uint32_t CMDC_HEP_API_ClientHandle_t;                 /*!< @brief client register handle */
typedef void *   CMDC_HEP_API_ObjectHandle_t;                 /*!< @brief Handle for a CMDC_HEP Object */
typedef uint32_t CMDC_HEP_API_UserTag_t;                      /*!< @brief Identifier to match asynchronous responses with their requests */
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
    CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION,                    /*!< @brief Purchase Transaction for the given offerID (Encode Request) */
    CMDC_HEP_API_RETRIEVAL_TYPE_VIEWED_EVENT,                            /*!< @brief Set Viewed Event status for the purchaseID (Encode Request)  */
    CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_OPTIONS,                        /*!< @brief Purchase Options retrieval for the given offerID (Encode Request) */
    CMDC_HEP_API_RETRIEVAL_TYPE_AUTHORIZATION,                           /*!< @brief Authorization status retrieval (Configure Request by filter/sort params; No Encoding) */
    CMDC_HEP_API_RETRIEVAL_TYPE_COMMIT_PURCHASE,                         /*!< @brief Commit the Purchase for the given purchaseID (Configure Request by filter/sort params; No Encoding) */
    CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_HISTORY,                        /*!< @brief Purchase history retrieval for the given householdID (Configure Request by filter/sort params; No Encoding) */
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

/*!
 * @brief
 * CMDC_HEP notificaiton structure- This would be filled by the CMDC_HEP client and notified to the used during the callback
 */
typedef struct
{
    CMDC_HEP_API_RequestHandle_t    request_handle;       /*!< @brief Request handle - Unique identifier to track the request */
    CMDC_HEP_API_ObjectHandle_t     response_handle;      /*!< @brief * Response handle - Unique identifier to track the response.
                                                                            * Response handle is the list handle for the top level objects of the request type (eg., Purchase, etc.,) */
    CMDC_HEP_API_RetrievalType_t    response_type;         /*!< @brief type of CMDC_HEP Client Response Type */
    CMDC_HEP_API_UserTag_t          user_tag;             /*!< @brief Client user tag */
    SYSTEM_STATUS                   status;               /*!< @brief
                                                              status of the response
                                                              *  CMDC_HEP_API_STATUS_OK                     If response retrieval is successful
                                                              *  CMDC_HEP_API_STATUS_PARTIAL                If retrieval is partial, HEP server returns a top level error with partial response
                                                              *  CMDC_HEP_API_STATUS_TIMEOUT                If HTTP response times out
                                                              *  CMDC_HEP_API_STATUS_FAILED                 If response retrieval fails
                                                              *  CMDC_HEP_API_STATUS_INVALID_PARAMETER      If response retrieval fails due to bad requests
                                                              *  CMDC_HEP_API_STATUS_MEMORY_UNAVAILABLE     If response retrieval fails due to memory unavailability
                                                              */
    CMDC_HEP_API_ErrorResponse_t    *error_response;       /*!< @brief This is valid only when SYSTEM_STATUS returned in the response callback is CMDC_HEP_API_STATUS_FAILED or CMDC_HEP_API_STATUS_PARTIAL.
                                                            *   The HEP server error schema will be mapped in  error_response structure */

}CMDC_HEP_API_NotifyResponse_t;

/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is callback which CMDC_HEP client calls to indicate that the CMDC_HEP response is now available for retrieval by client
 *
 * @param[out]
 *  response A pointer to the response structure contains the response handle, usertag, status and hep error struture.
 *  CMDC_HEP Client library shall allocate & construct the structure as per the response.
 *  CMDC_HEP's client should copy the structure in its own memory based upon the response type.
 *  After the callback returns CMDC_HEP client library may deallocate the resources
 */

typedef void(*CMDC_HEP_API_ResponseListenerCb)(CMDC_HEP_API_NotifyResponse_t *response);
/** @endcond */


/*!
 * @brief
 * Parameters to configure the request.
 *
 */

typedef struct
{
    CMDC_HEP_API_RetrievalType_t             req_id;                      /*!< @brief As per spec: what sort of request: maps to the field set in the outgoing request from STB */
    CMDC_HEP_API_UserTag_t                   user_tag;                    /*!< @brief Client user tag */
    CMDC_HEP_API_ResponseListenerCb          callback;                    /*!< @brief Callback to invoke when the request is complete or response is received or timeout */
}CMDC_HEP_API_RequestConfigParams_t;

/*!
 * @brief
 * Type of Parameters to configure the request.
 * This can be extended with new type & corresponding structure - if any new request configuration parameters are added in the future.
 */

typedef enum
{
    CMDC_HEP_API_REQUEST_CONFIG_PARAMS, /*!< @brief Config parameter type of the structure #CMDC_HEP_API_Request_Config_Params_t */
    CMDC_HEP_API_CONFIG_PARAM_END
}CMDC_HEP_API_Config_Parameter_Name_t;


#endif /* _CMDC_HEP_API_COMMON_H */
