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

#ifndef _CMDC_API_COMMON_H
#define _CMDC_API_COMMON_H

#include <system_common.h>

#include "systemstring.h"

/**
  *@addtogroup  CMDC_api_common
  *
  @par Overview
    Common interfaces of SB and PB
  *@{
*/

/***************/
/* Definitions */
/***************/

#define  CMDC_IF_ID  (1U)                /*!< @brief CMDC Interface Id. */

/** @brief handle Content Metadata request and response
*/

#define CMDC_API_CATALOG_ID_UNDEFINED                       0XFFFFFFFFU              /*!< @brief Macro to flag unavailability of the catalog Id */

/* SYSTEM_STATUS return values.
 * These are returned by the functions specified in this document.
 */
#define CMDC_API_STATUS_OK                           (SYSTEM_MAKE_COMPONENT_STATUS(CMDC_COMP_ID, CMDC_IF_ID, SEVERITY_NONE,     0U))      /*!< @brief Success status for CMDC  */
#define CMDC_API_STATUS_INVALID_PARAMETER            (SYSTEM_MAKE_COMPONENT_STATUS(CMDC_COMP_ID, CMDC_IF_ID, SEVERITY_SEVERE,   1U))      /*!< @brief Invalid parameter */
#define CMDC_API_STATUS_NOT_SUPPORTED                (SYSTEM_MAKE_COMPONENT_STATUS(CMDC_COMP_ID, CMDC_IF_ID, SEVERITY_SEVERE,   2U))      /*!< @brief Requested feature is not supported */
#define CMDC_API_STATUS_TIMEOUT                      (SYSTEM_MAKE_COMPONENT_STATUS(CMDC_COMP_ID, CMDC_IF_ID, SEVERITY_SEVERE,   3U))      /*!< @brief A timeout occurs during the call */
#define CMDC_API_STATUS_FAILED                       (SYSTEM_MAKE_COMPONENT_STATUS(CMDC_COMP_ID, CMDC_IF_ID, SEVERITY_SEVERE,   4U))      /*!< @brief No mathcing element is found */
#define CMDC_API_STATUS_PARTIAL                      (SYSTEM_MAKE_COMPONENT_STATUS(CMDC_COMP_ID, CMDC_IF_ID, SEVERITY_NONE,     5U))      /*!< @brief Returned in case of partial retrieval of response */
#define CMDC_API_STATUS_MEMORY_UNAVAILABLE           (SYSTEM_MAKE_COMPONENT_STATUS(CMDC_COMP_ID, CMDC_IF_ID, SEVERITY_SEVERE,   6U))      /*!< @brief Returned in case of partial retrieval of response */
#define CMDC_API_STATUS_REQUEST_IN_PROGRESS          (SYSTEM_MAKE_COMPONENT_STATUS(CMDC_COMP_ID, CMDC_IF_ID, SEVERITY_NONE,     7U))      /*!< @brief Returned when a request is already in progress for the same request handle */
#define CMDC_API_STATUS_PARSER_ERROR                 (SYSTEM_MAKE_COMPONENT_STATUS(CMDC_COMP_ID, CMDC_IF_ID, SEVERITY_SEVERE,   8U))      /*!< @brief Returned in case of JSON PARSING Error */
#define CMDC_API_STATUS_HTTP_COMM_ERROR              (SYSTEM_MAKE_COMPONENT_STATUS(CMDC_COMP_ID, CMDC_IF_ID, SEVERITY_SEVERE,   9U))      /*!< @brief Returned when error occured during HTTP communication or internal error in HTTP */
#define CMDC_API_STATUS_SERVER_ERROR                 (SYSTEM_MAKE_COMPONENT_STATUS(CMDC_COMP_ID, CMDC_IF_ID, SEVERITY_SEVERE,  10U))      /*!< @brief Returned in case CMDC server throws an error while serving the request */
#define CMDC_API_STATUS_UNAVAILABLE                  (SYSTEM_MAKE_COMPONENT_STATUS(CMDC_COMP_ID, CMDC_IF_ID, SEVERITY_NONE,    11U))      /*!< @brief Returned when a CMDC-C is configured as  unavailabe  */
#define CMDC_API_STATUS_ALREADY_EXIST                (SYSTEM_MAKE_COMPONENT_STATUS(CMDC_COMP_ID, CMDC_IF_ID, SEVERITY_NONE,    12U))      /*!< @brief Returned when a requested property is already been created for the same request handle,Presently internal to CMDC not exposed to clients yet.*/


/*Below API Util Status is required only for CMDC_API_Util_GetContentEntitlementStatus done for WP2664*/
#define CMDC_API_UTIL_STATUS_ENTITLED_OFFERS_NOT_SET      (SYSTEM_MAKE_COMPONENT_STATUS(CMDC_COMP_ID, CMDC_IF_ID, SEVERITY_SEVERE,  12U))     /*!< @brief Returned when entitled offer list is not set by client*/
#define CMDC_API_UTIL_STATUS_CONTENT_OFFERS_NOT_PRESENT   (SYSTEM_MAKE_COMPONENT_STATUS(CMDC_COMP_ID, CMDC_IF_ID, SEVERITY_SEVERE,  13U))     /*!< @brief Returned when CMDC-C doesn't have any content offers present*/


/**  @brief Handles used in CMDC interfaces
*/

typedef uint32_t CMDC_API_Client_Handle;                 /*!< @brief client register handle */
typedef uint32_t CMDC_ClientRegister_Handle;             /*!< @brief client register handle */
typedef uint32_t CMDC_API_PropertyCollection_Handle;     /*!< @brief Handle for a CMDC Object's property collection. This handle has the collection of  properties in 'cmdc_property.h'  and other unknown properties */
typedef uint32_t CMDC_API_Object_Handle;                 /*!< @brief Handle for a CMDC Object */
#ifdef ENABLE_LP64_SUPPORT
typedef uintptr_t CMDC_API_UserTag;
#else
typedef uint32_t CMDC_API_UserTag;                       /*!< @brief Identifier to match aysnchronous reponses with their requests */
#endif
typedef uint32_t CMDC_API_Request_Handle;                /*!< @brief Handle of a request */

/*
*******************************************************************************************
*******************************************************************************************
*/

/**  @brief type of CMDC Client Request/Response Type
*/
typedef enum
{
    CMDC_API_RETRIEVAL_TYPE_UNDEF = 0,                               /*!< @brief Undefined value */

    CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL,                   /*!< @brief Classification detail request/response type */
    CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY,                /*!< @brief Classification hierarchy request/response type */
    CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_SEARCH,                   /*!< @brief Classifaction seach associated with channel request/response type */

    CMDC_API_RETRIEVAL_TYPE_CONTENT_DETAIL,                          /*!< @brief Content detail request/response type */
    CMDC_API_RETRIEVAL_TYPE_CONTENT_DELIVERY,                        /*!< @brief Content delivery request/response type */
    CMDC_API_RETRIEVAL_TYPE_CONTENT_GROUP_MEMBER,                    /*!< @brief Content group member request/response type */
    CMDC_API_RETRIEVAL_TYPE_CONTENT_NEXT_GROUP_MEMBER,               /*!< @brief Content next group member request/response type */
    CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST,                            /*!< @brief Content list request/response type */
    CMDC_API_RETRIEVAL_TYPE_CONTENT_SEARCH,                          /*!< @brief Content search request/response type */
    CMDC_API_RETRIEVAL_TYPE_CONTENT_SUGGESTION,                      /*!< @brief Content suggestion request/response type */
    CMDC_API_RETRIEVAL_TYPE_CONTENT_BOOKMARK,                        /*!< @brief Content bookmark request/response type */
    CMDC_API_RETRIEVAL_TYPE_PRODUCT_CONTENT_LIST,                    /*!< @brief Product ccontent  request/response type */

    CMDC_API_RETRIEVAL_TYPE_POPULAR_SEARCHES,                        /*!< @brief Popular searches request/response type */

    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_PREFERENCE,         /*!< @brief Preference based Recommend content request/response type */
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_CONTEXT,            /*!< @brief Context based Recommend content request/response type */
    CMDC_API_RETRIEVAL_TYPE_CONTENT_RATING,                          /*!< @brief Rate content request/response type (only used by astro in v2)*/

    CMDC_API_RETRIEVAL_TYPE_REDEEM_COUPON,                           /*!< @brief Redeem coupon request/response type */
    CMDC_API_RETRIEVAL_TYPE_BUNDLE_PROPOSAL,                         /*!< @brief Bundle proposal request/response */
    CMDC_API_RETRIEVAL_TYPE_GET_MESSAGE,                             /*!< @brief Get Messages request/response type */
    CMDC_API_RETRIEVAL_TYPE_CLICK_MESSAGE,                           /*!< @brief Click Message request/response type */
    CMDC_API_RETRIEVAL_TYPE_PROMOTION_MESSAGE,                       /*!< @brief Message promotion request/response type */

    CMDC_API_RETRIEVAL_TYPE_PRODUCT_DETAIL,                          /*!< @brief Product detail request/response type */
    CMDC_API_RETRIEVAL_TYPE_CHANNEL_PRODUCT_LIST,                    /*!< @brief Channel product list request/response type */
    CMDC_API_RETRIEVAL_TYPE_CONTENT_PRODUCT_LIST,                    /*!< @brief Content product list request/response type */
    CMDC_API_RETRIEVAL_TYPE_PURCHASE_PRODUCT,                        /*!< @brief Purchase product request/response type */
    CMDC_API_RETRIEVAL_TYPE_PURCHASED_PRODUCT_LIST,                  /*!< @brief Purchased product list request/response type */
    CMDC_API_RETRIEVAL_TYPE_RESERVE_PRODUCT,                         /*!< @brief Reserve product request/response type */

    CMDC_API_RETRIEVAL_TYPE_SERVICE_LIST,                            /*!< @brief Service-list request/response type */
    CMDC_API_RETRIEVAL_TYPE_GRID_LIST,                               /*!< @brief Grid request/response type */

    CMDC_API_RETRIEVAL_TYPE_TIME_DETAIL_INFO,                        /*!< @brief Detailed time-info request/response type */

    CMDC_API_RETRIEVAL_TYPE_CONTENT_MEDIA_LIST,                      /*!< @brief Content Media list request/response type */
    CMDC_API_RETRIEVAL_TYPE_OFFER_CONTENT_LIST,                      /*!< @brief Offer Content List request/response type - for V2 clients */

    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_RELATED_CONTENT,    /*!< @brief Context based Related Content Recommendation */

    CMDC_API_RETRIEVAL_TYPE_CONTENT_OFFER_LIST,                      /*!< @brief Content Offer List request/response type */
    CMDC_API_RETRIEVAL_TYPE_OFFER_PROPERTIES,                        /*!< @brief Offer Properties request/response type */

    CMDC_API_RETRIEVAL_TYPE_CATALOGUE,                               /*!< @brief Offer Content List request/response type */

    CMDC_API_RETRIEVAL_TYPE_PROVIDER_GROUP_LIST,                     /*!< @brief Provider Group List request/response type */
    CMDC_API_RETRIEVAL_TYPE_SERVER_STATUS,                           /*!< @brief Server Status request/response type */

    CMDC_API_RETRIEVAL_TYPE_MARKETING_TARGET,                        /*!< @brief Marketing target for it's delivery region request/response type*/

    CMDC_API_RETRIEVAL_TYPE_OOB_TUNNEL,                              /*!< @brief System configuration information for services which are provided out of band  request/response type*/

    CMDC_API_RETRIEVAL_TYPE_SERVICE_OFFER_LIST,                      /*!< @brief Purchase options for the offers associated with a specific service request/response type*/

    CMDC_API_RETRIEVAL_TYPE_ENTITLED_CONTENT_LIST,                   /*!< @brief Retrieve a content list through all offers presently entitled to that client request/response type*/

    CMDC_API_RETRIEVAL_TYPE_REGION_INFORMATION,                      /*!< @brief This API allows a client to retrieve information for it's region, including a relatedService list and a catalogueId request/response type*/

    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_PREFERENCE,      /*!< @brief Recommendation API by preference. Returns key valued response */

    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_CONTEXT,         /*!< @brief Recommendation API by context. Returns key valued response */

    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_RELATED_CONTENT, /*!< @brief Recommendation API by related content. Returns key valued response*/

    CMDC_API_RETRIEVAL_TYPE_CONTENT_MULTIWORD_SUGGESTION,            /*!< @brief Content Multiword suggestion , Retrurns Key valued response*/

    CMDC_API_RETRIEVAL_TYPE_CONTENT_CHAPTERS,                        /*!< @brief This API will retrieve a set of Chapters for a given Content*/

    CMDC_API_RETRIEVAL_TYPE_CONTENT_RATING_POST,                     /*!< @brief Rate content request/response type this use http post method*/

    CMDC_API_RETRIEVAL_TYPE_CONTENT_LABELED_MULTIWORD_SUGGESTION,   /*!< @brief This API will retrieve suggestions with respective labels. The current labels are title, cast, keyword*/

    CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_ID_LOOKUP,                /*!< @brief This type is used to retrieve list of classification ID's belongs to a classification key */

    CMDC_API_RETRIEVAL_TYPE_LAST                                     /*!< @brief Last value */
}CMDC_API_Retrieval_Type_t;

/* Deprecated use CMDC_API_RETRIEVAL_TYPE_GRID_LIST instead */
#define CMDC_API_RETRIEVAL_TYPE_SCHEDULE_INFO       CMDC_API_RETRIEVAL_TYPE_GRID_LIST  /*!< @brief Schedule-info request/response type */

/**  @brief Declaration of CMDC_API_Boolean_Type_t
*/
typedef enum
{
    CMDC_API_BOOLEAN_UNDEF = -1,    /*!< @brief Undefined value */
    CMDC_API_BOOLEAN_FALSE,         /*!< @brief False Boolean value */
    CMDC_API_BOOLEAN_TRUE,          /*!< @brief True Boolean value */
    CMDC_API_BOOLEAN_LAST           /*!< @brief Last value */
}CMDC_API_Boolean_Type_t;

/***********************************************
************* CMDC Client API Error**********
************************************************/

/**  @brief CMDC Error Ids
*/
typedef enum
{
    CMDC_API_ERROR_ID_UNDEF     = -1,               /*!< @brief Undefined value */
    CMDC_API_ERROR_ID_GENERAL,                      /*!< @brief Indicates an unknown and unrecoverable error occurred */
    CMDC_API_ERROR_ID_BAD_REQUEST,                  /*!< @brief Indicates the request contained incorrect or missing mandatory parameters. */
    CMDC_API_ERROR_ID_DATA_COMMS_ERROR,             /*!< @brief Indicates an error occurred when CMDC tried to communicate with external systems. */
    CMDC_API_ERROR_ID_DATA_UNAVAILABLE,             /*!< @brief Indicates the request was for an unknown resource. */
    CMDC_API_ERROR_ID_REDEEM_COUPON_GENERAL_ERROR,  /*!< @brief Indicates The request failed to be executed on the PENG. */
    CMDC_API_ERROR_ID_OFFER_EXPIRED,                /*!< @brief Indicates offer price expired. */
    CMDC_API_ERROR_ID_OFFER_ALREADY_RESERVED,       /*!< @brief Indicates offer already reserved . */
    CMDC_API_ERROR_ID_OFFER_ALREADY_ENTITLED,       /*!< @brief Indicates offer already entitled */
    CMDC_API_ERROR_ID_SERVER_TOO_BUSY,              /*!< @brief Indicates Server too busy */
    CMDC_API_ERROR_ID_LAST                          /*!< @brief Last value */
}CMDC_API_Error_Id_t;


/**  @brief CMDC Error Sources
*/
typedef enum
{
    CMDC_API_ERROR_SOURCE_UNDEF     = -1,   /*!< @brief Undefined value */
    CMDC_API_ERROR_SOURCE_CMDC,             /*!< @brief Indicates the source of the failure is either internal to CMDC. */
    CMDC_API_ERROR_SOURCE_TWC,              /*!< @brief Indicates the source of the failure is the Two Way Catalogue. */
    CMDC_API_ERROR_SOURCE_PENG,             /*!< @brief Indicates the source of the failure is the promotions engine. */
    CMDC_API_ERROR_SOURCE_RENG,             /*!< @brief Indicates the source of the failure is the recommendations engine. */
    CMDC_API_ERROR_SOURCE_TRAXIS_WEB,       /*!< @brief Indicates the source of the failure is Traxis.Web. */
    CMDC_API_ERROR_SOURCE_HEP,              /*!< @brief Indicates the source of the failure is HEP. */
    CMDC_API_ERROR_SOURCE_UPM,              /*!< @brief Indicates the source of the failure is UPM. */
    CMDC_API_ERROR_SOURCE_LAST              /*!< @brief Last value */
}CMDC_API_Error_Source_t;

/**  @brief CMDC Error Response fields
*/
typedef struct
{
    CMDC_API_Error_Id_t         errorId;                /*!< @brief Error Id */
    CMDC_API_Error_Source_t     errorSource;            /*!< @brief Error Source */
    uint32_t                    num_of_description;     /*!< @brief Number of error descriptions */
    SYSTEMSTRING_Handle         *description;           /*!< @brief array of error Descriptions*/
}CMDC_API_Error_Response_t;




/** @cond PUBLIC_API */
/*!
* @brief
*  This is callback which CMDC client library exposes to the client to facilitate the retrieval of CMDC error
*  from the CMDC server asynchronously
*
* @param[out]
*  response A pointer to the response structure
*  CMDC Client library shall allocate & construct the structure as per the response.
*  CMDC's client should copy the structure in its own memory based upon the response type.
*  After the callback returns CMDC client library shall deallocate the resources
*
* @param[out]
*  httpResonseCode Response code retrived from the http driver
*
* @param[out]
*  compName component name causes the error.
*
* @pre     CMDC_API_Init() & CMDC_API_SetErrorMonitorCallback()  must have been called before.
*/
typedef void(*CMDC_API_MonitorErrorCallback)(   CMDC_API_Error_Response_t *errResponse,      /* Decoded Error */
                                                uint32_t                  httpResonseCode,   /* http Response Code */
                                                uint8_t                   *compName);        /* Component Name */
/** @endcond */

/** @cond PUBLIC_API */
/*!
* @brief
*  It will set the error callback function which will be called during CMDC error
*  from the server asynchronously
*
* @param[in]
*  monitorErrCallback callback function which will be called during error in CMDC
*
* @retval  CMDC_API_STATUS_OK                   CMDC_API_SetErrorMonitorCallback() is successful
* @retval  CMDC_API_STATUS_FAILED               CMDC_API_SetErrorMonitorCallback() failed
* @retval  CMDC_API_STATUS_INVALID_PARAMETER    if mandatory parameters are missing
*
* @pre     CMDC_API_Init() must have been called before.
*/
SYSTEM_STATUS CMDC_API_SetErrorMonitorCallback(CMDC_API_MonitorErrorCallback monitorErrCallback);


/*!
* @brief
*  It will reset the registered error callback in CMDC
*
* @retval  CMDC_API_STATUS_OK       CMDC_API_UnsetErrorMonitorCallback() is successful
* @retval  CMDC_API_STATUS_FAILED   CMDC_API_UnsetErrorMonitorCallback() failed
*
* @pre     CMDC_API_Init() & CMDC_API_SetErrorMonitorCallback() must have been called before.
*/
SYSTEM_STATUS CMDC_API_UnsetErrorMonitorCallback(void);

/** @endcond */

/*!
 * @brief
 * CMDC availbility state
 */

typedef enum
{
    CMDC_API_UNDEF = 0,
    CMDC_API_AVAILABLE,                     /*!< @brief value used to  Enable the CMDC-C */
    CMDC_API_UNAVAILABLE                    /*!< @brief value used to Disable the CMDC-C , althoough the cleanup of the existing requests and response is clients responsibility*/
}CMDC_API_AvailabilityStatus_t;


/** @cond PUBLIC_API */
/*!
 * @brief
 *  This API is used Enable/Disable the CMDC-C  at run-time.
 * Please note during Disbaling the CMDC-C, it is the clients responsibilty to clean up all the resources of the existing request and response.
 * @param[in]
 *  availableStatus : The Client can enable the CMDC-C by passing the enum CMDC_API_AVAILABLE  which will enable the CMDC-C , if the Client passes the enum #CMDC_API_UNAVAILABLE it will be disabled
 *  @retval CMDC_API_STATUS_OK     if CMDC_API_Enable is successful.
 *  @retval CMDC_API_STATUS_FAILED if CMDC_API_Enable is Failed

 */
SYSTEM_STATUS CMDC_API_SetAvailability(CMDC_API_AvailabilityStatus_t  availableStatus );
/** @endcond */

/**
 *@}
 * End of group
*/

#endif
