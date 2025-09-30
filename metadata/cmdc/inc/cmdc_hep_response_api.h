/*
   Copyright (c) Cisco Video Technologies Limited 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   Cisco Video Technologies Limited and may not be used except
   in accordance with the terms of the licence that
   you have entered into with Cisco Video Technologies Limited.
   Use of this material without an express licence from
   Cisco Video Technologies Limited shall be an infringement
   of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#ifndef _CMDC_HEP_RESPONSE_API_H
#define _CMDC_HEP_RESPONSE_API_H

#include "system_common.h"
#include "systemstring.h"
#include "systemlang.h"
#include "systemtime.h"
#include "systemlocator.h"

#include "cmdc_hep_api_common.h"

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif


/* the below set of error codes are defined as per Http standard error codes values */
#define HTTP_RESPONSE_STATUS_OK              200
#define HTTP_RESPONSE_STATUS_CREATED         201
#define HTTP_RESPONSE_STATUS_SUCCESS_RESP_EMPTY         204
#define HTTP_RESPONSE_STATUS_SEE_OTHER              303
#define HTTP_RESPONSE_STATUS_BAD_REQUEST     400
#define HTTP_RESPONSE_STATUS_FORBIDDEN       403
#define HTTP_RESPONSE_STATUS_NOT_FOUND       404
#define HTTP_RESPONSE_STATUS_SERVER_ERROR    500
#define HTTP_RESPONSE_STATUS_SERVER_BUSY     503

/* the below set of error codes are defined as per HEP ICD Doc CHLIN-ICD-2761 HEP ICD.docx*/
#define HEP_ERROR_ID_INVALID_PARAMETER              1
#define HEP_ERROR_ID_MISSING_PARAMETER              2
#define HEP_ERROR_ID_INVALID_PARAMETER_FORMAT       3
#define HEP_ERROR_ID_UNDEFINED_ERROR                10
#define HEP_ERROR_ID_AUTHENTICATION_FAILED          11
#define HEP_ERROR_ID_MEDIA_TYPE_NOT_SUPPORTED       12
#define HEP_ERROR_ID_NOT_IMPLEMENTED                13

#define HEP_ERROR_ID_PARAM_VALUE_INVALID       100
#define HEP_ERROR_ID_OFFER_NOT_FOUND                101
#define HEP_ERROR_ID_PURCHASE_OPTION_NOT_FOUND      102
#define HEP_ERROR_ID_OFFER_NOT_FOUND_FOR_DEVICE     103
#define HEP_ERROR_ID_HOUSEHOLD_NOT_FOUND_FOR_DEVICE 104
#define HEP_ERROR_ID_HOUSEHOLD_NOT_ACTIVATED        105
#define HEP_ERROR_ID_HOUSEHOLD_NOT_FOUND            106
#define HEP_ERROR_ID_USER_PROFILE_NOT_FOUND         107
#define HEP_ERROR_ID_ASSET_NOT_FOUND                108
#define HEP_ERROR_ID_PURCHASE_NOT_FOUND             109
#define HEP_ERROR_ID_INCONSISTENT_IDENTIFICATION    110
#define HEP_ERROR_ID_CREDIT_LIMIT_EXCEEDED          111
#define HEP_ERROR_ID_HOUSEHOLD_CANNOT_PURCHASE          112
#define HEP_ERROR_ID_AUTH_TYPE_NOT_MATCHING          113
#define HEP_ERROR_ID_SERVICE_TYPES_MIXED          114
#define HEP_ERROR_ID_NO_USERMGT_ADDRESSING          115
#define HEP_ERROR_ID_REQ_AFTER_OFFER_EXPIRY          116

#define HEP_ERROR_ID_SMS_ERROR1          1001
#define HEP_ERROR_ID_SMS_ERROR2          1002
#define HEP_ERROR_ID_SMS_ERROR3          1003
#define HEP_ERROR_ID_SMS_ERROR4          1004
#define HEP_ERROR_ID_SMS_ERROR5          1005
#define HEP_ERROR_ID_SMS_ERROR6          1006
#define HEP_ERROR_ID_SMS_ERROR7          1007
#define HEP_ERROR_ID_SMS_ERROR8          1008
#define HEP_ERROR_ID_SMS_ERROR9          1009
#define HEP_ERROR_ID_SMS_ERROR10          1010
#define HEP_ERROR_ID_SMS_ERROR11          1011
#define HEP_ERROR_ID_SMS_ERROR12          1012
#define HEP_ERROR_ID_SMS_ERROR13          1013



typedef enum hep_error_reason
{
    HEPC_ERROR_REASON_NOT_VALID_ERROR, /* not valid error */
    HEPC_ERROR_REASON_CREDIT_LIMIT_EXCEEDED,       /* HTTP status 403 - Purchase price exceeds credit limit  */
    HEPC_ERROR_REASON_OFFER_NOT_FOUND,
    HEPC_ERROR_REASON_ACCOUNT_NOT_IN_SERVICE,
    HEPC_ERROR_REASON_PARAM_VALUE_INVALID,
    HEPC_ERROR_REASON_DEVICE_NOT_AUTHORIZED,

    /* according to HEP ICD Doc CHLIN-ICD-2761 HEP ICD.docx, but not used current by CASM or client */
    HEPC_ERROR_REASON_UNDEFINED_ERROR,
    HEPC_ERROR_REASON_AUTHENTICATION_FAILED,
    HEPC_ERROR_REASON_MEDIA_TYPE_NOT_SUPPORTED,
    HEPC_ERROR_REASON_NOT_IMPLEMENTED,
    HEPC_ERROR_REASON_HH_CANNOT_PURCHASE,
    HEPC_ERROR_REASON_SERVICE_TYPES_MIXED,
    HEPC_ERROR_REASON_NO_USERMGT_ADDRESSING,
    HEPC_ERROR_REASON_REQ_AFTER_OFFER_EXPIRY,

    /* SMS related error, the meaning/usage of this sms eror code project specific */
    HEPC_ERROR_REASON_SMS_ERROR1,
    HEPC_ERROR_REASON_SMS_ERROR2,
    HEPC_ERROR_REASON_SMS_ERROR3,
    HEPC_ERROR_REASON_SMS_ERROR4,
    HEPC_ERROR_REASON_SMS_ERROR5,
    HEPC_ERROR_REASON_SMS_ERROR6,
    HEPC_ERROR_REASON_SMS_ERROR7,
    HEPC_ERROR_REASON_SMS_ERROR8,
    HEPC_ERROR_REASON_SMS_ERROR9,
    HEPC_ERROR_REASON_SMS_ERROR10,
    HEPC_ERROR_REASON_SMS_ERROR11,
    HEPC_ERROR_REASON_SMS_ERROR12,
    HEPC_ERROR_REASON_SMS_ERROR13,

    /* direct http related error */
    HEPC_ERROR_REASON_ALREADY_UPDATED, /* HTTP status 201 - already created */
    HEPC_ERROR_REASON_COMMUNICATION_ERROR, /* HTTP status 500 - server error */
    HEPC_ERROR_REASON_SERVER_BUSY, /* HTTP status 503 - server busy */

    /* Misc - internal hepc errors */
    HEPC_ERROR_REASON_TIMEOUT, /* to be handled in CMDC_HEP_ConvertResponseErrorCode */
    HEPC_ERROR_REASON_ALREADY_EXPIRED, /* to be handled in CMDC_HEP_ConvertResponseErrorCode */
    HEPC_ERROR_REASON_UNKNOWN_ERROR, /* all unhandled cases */
    HEPC_ERROR_REASON_MAX
}HEP_ERROR_REASON;
/*!
 * @brief
 * Retrieval of response:
 *
 * STEP-01:
 * Once response is received, caller can retrieve properties of the top-level object
 * The functions for retrieval of a property are the same whether the object is the
 * top-level one or not.
 *
 * For example, if the top-level object is a list of contents, it can be retrieved as
 * an array of properties having ID PURCHASE_INFO.
 *        If caller knows that a property is a "singleton" not an array, then there is no need
 *        to call CMDC_HEP_API_Get_PropertyCount().
 *        User can go to STEP-02.
 */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns number of elements for the given property in the object
 *
 *
 * @param[in]
 * object_handle    - Handle to the object at any level in the heirarchy
 *                    (eg., PurchaseInfo, Offer, PurchaseOption)
 *
 * @param[in]
 * propID           - One of the property in cmdc_hep_property.h
 *
 * @param[out]
 * numElmts         - Number of elements for the specified property in the object_handle
 *

 * @retval CMDC_HEP_API_STATUS_OK - if the count is retrieved successfully for the list_handle.
 * @retval CMDC_HEP_API_STATUS_FAILED - if invalid / NULL values for list_handle, numElmts.
 *
 */

SYSTEM_STATUS CMDC_HEP_API_Get_PropertyCount(CMDC_HEP_API_ObjectHandle_t object_handle, uint32_t propID, uint32_t *numElmts);
/** @endcond */

/*!
 * @brief
 * Retrieval of response:
 *
 * STEP-02: Retrieve the values of the property using any one of the GetPropertyByType() APIs listed below.
 *
 */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns single or array of bool values of the property listed in 'cmdc_hep_property.h'
 *
 *
 * @param[in]
 * object_handle - Handle to the object at any level in the heirarchy
 *                    (eg., PurchaseInfo, Offer, PurchaseOption)
 * @param[in]
 * property_id   - One of the property ID in cmdc_hep_property.h
 * @param[in]
 * uiIndex  - Index to begin within the list of values
 *
 *
 * @param[in,out]
 * numElmts -[in] Number of values - which caller requests HEP-Client - to fill in 'values'
 *          -[out] Number of values - so far filled by HEP-Client
 *
 * @param[out]
 * values - single or array of bool values for the specified property in the object_handle.
 *      - Must be allocated by caller.
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK - if the value is retrieved successfully for the object_handle.
 * @retval CMDC_HEP_API_STATUS_FAILED - if invalid / NULL values for object_handle, uiIndex, numElmts, values
 *
 */

SYSTEM_STATUS CMDC_HEP_API_Get_PropertyBool(CMDC_HEP_API_ObjectHandle_t object_handle,
                                        uint32_t property_id,
                                        uint32_t uiIndex,
                                        uint32_t *numElmts,
                                        CMDC_HEP_API_BooleanType_t *values);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns single or array of object handles of the Object Property listed in 'cmdc_hep_property.h'
 *
 *
 * @param[in]
 * object_handle - Handle to the object at any level in the heirarchy
 *                    (eg., PurchaseInfo, Offer, PurchaseOption)
 *
 * @param[in]
 * property_id - One of the Object property ID in 'cmdc_hep_property.h'
 *
 * @param[in]
 * uiIndex - Index to begin within the list of values
 *
 * @param[in,out]
 * numElmts  -[in] Number of values - which caller requests HEP-Client - to fill in 'values'
 *           -[out] Number of values - so far filled by HEP-Client
 *
 * @param[out]
 * values - single or array of object handles for the specified object property in the object_handle.
 *      - Must be allocated by caller.
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK - if the value is retrieved successfully for the object_handle.
 * @retval CMDC_HEP_API_STATUS_FAILED - if invalid / NULL values for object_handle, uiIndex, numElmts, values
 *
 */

SYSTEM_STATUS CMDC_HEP_API_Get_PropertyObject(CMDC_HEP_API_ObjectHandle_t object_handle,
                                          uint32_t property_id,
                                          uint32_t uiIndex,
                                          uint32_t *numElmts,
                                          CMDC_HEP_API_ObjectHandle_t *values);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns single or array of SYSTEMSTRING_Handle of the property listed in #'cmdc_hep_property.h'
 * HEP-Client will make a clone of SYSTEMSTRING_Handle (from the source SYSTEMSTRING_Handle of HEP-Client) and pass it to the caller.
 * It is responsibility of caller of this function to destroy the system string handles retuned.
 *
 * @param[in]
 * object_handle - Handle to the object at any level in the heirarchy
 *                    (eg., PurchaseInfo, Offer, PurchaseOption)
 *
 * @param[in]
 * property_id   - One of the String property ID in 'cmdc_hep_property.h'
 *
 * @param[in]
 * uiIndex  - Index to begin within the list of values
 *
 *
 * @param[in,out]
 * numElmts -[in] Number of values - which caller requests HEP-Client - to fill in 'values'
 *          -[out] Number of values - so far filled by HEP-Client
 *
 * @param[out]
 * values - single or array of SYSTEMSTRING_Handle for the specified property in the object_handle.
 *        - Must be allocated by caller.
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK - if the value is retrieved successfully for the object_handle.
 * @retval CMDC_HEP_API_STATUS_FAILED - if invalid / NULL values for object_handle, uiIndex, numElmts, values
 *
 */

SYSTEM_STATUS CMDC_HEP_API_Create_PropertyString(CMDC_HEP_API_ObjectHandle_t object_handle,
                                             uint32_t property_id,
                                             uint32_t uiIndex,
                                             uint32_t *numElmts,
                                             SYSTEMSTRING_Handle *values);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns single or array of SYSTEMLOCATOR_Handle of the property listed in 'cmdc_hep_property.h'
 * HEP-Client will make a clone of SYSTEMLOCATOR_Handle (from the source SYSTEMLOCATOR_Handle of HEP-Client) and pass it to the caller.
 * It is responsibility of caller of this function to destroy the system locator handles retuned.
 *
 * @param[in]
 * object_handle - Handle to the object at any level in the heirarchy
 *                    (eg., PurchaseInfo, Offer, PurchaseOption)
 *
 * @param[in]
 * property_id        - One of the String property ID in 'cmdc_hep_property.h'
 *
 * @param[in]
 * uiIndex       - Index to begin within the list of values
 *
 * @param[in,out]
 * numElmts -[in] Number of values - which caller requests HEP-Client - to fill in 'values'
 *          -[out] Number of values - so far filled by HEP-Client
 *
 * @param[out]
 * values  - single or array of SYSTEMLOCATOR_Handle for the specified property in the object_handle.
 *         - Must be allocated by caller.
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK - if the value is retrieved successfully for the object_handle.
 * @retval CMDC_HEP_API_STATUS_FAILED - if invalid / NULL values for object_handle, uiIndex, numElmts, values
 *
 */

SYSTEM_STATUS CMDC_HEP_API_Create_PropertyLocator(CMDC_HEP_API_ObjectHandle_t object_handle,
                                              uint32_t property_id,
                                              uint32_t uiIndex,
                                              uint32_t *numElmts,
                                              SYSTEMLOCATOR_Handle *values);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns single or array of SYSTEMLANG_ISO639 of the property listed in 'cmdc_hep_property.h'
 * HEP-Client will make a clone of SYSTEMLANG_ISO639 (from the source SYSTEMLANG_ISO639 of HEP-Client) and pass it to the caller.
 *
 * @param[in]
 * object_handle - Handle to the object at any level in the heirarchy
 *                    (eg., PurchaseInfo, Offer, PurchaseOption)
 *
 * @param[in]
 * property_id - One of the String property ID in 'cmdc_hep_property.h'
 *
 * @param[in]
 * uiIndex - Index to begin within the list of values
 *
 * @param[in,out]
 * numElmts  -[in] Number of values - which caller requests HEP-Client - to fill in 'values'
 *           -[out] Number of values - so far filled by HEP-Client
 *
 * @param[out]
 * values - single or array of SYSTEMLANG_ISO639 for the specified property in the object_handle.
 *        - Must be allocated by caller.
 *
 * @retval CMDC_HEP_API_STATUS_OK - if the value is retrieved successfully for the object_handle.
 * @retval CMDC_HEP_API_STATUS_FAILED - if invalid / NULL values for object_handle, uiIndex, numElmts, values
 *
 */

SYSTEM_STATUS CMDC_HEP_API_Create_PropertyLang(CMDC_HEP_API_ObjectHandle_t object_handle,
                                           uint32_t property_id,
                                           uint32_t uiIndex,
                                           uint32_t *numElmts,
                                           SYSTEMLANG_ISO639 *values);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns single or array of SYSTEMTIME_TIMEDATE of the property listed in 'cmdc_hep_property.h'
 * HEP-Client will make copy of SYSTEMTIME_TIMEDATE (from the source SYSTEMTIME_TIMEDATE of HEP-Client) and pass it to the caller.
 *
 * @param[in]
 * object_handle - Handle to the object at any level in the heirarchy
 *                    (eg., PurchaseInfo, Offer, PurchaseOption)
 *
 * @param[in]
 * property_id - One of the String property ID in 'cmdc_hep_property.h'
 *
 * @param[in]
 * uiIndex - Index to begin within the list of values
 *
 * @param[in,out]
 * numElmts -[in] Number of values - which caller requests HEP-Client - to fill in 'values'
 *          -[out] Number of values - so far filled by HEP-Client
 *
 * @param[out]
 * values - single or array of SYSTEMTIME_TIMEDATE for the specified property in the object_handle.
 *        - Must be allocated by caller.
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK - if the value is retrieved successfully for the object_handle.
 * @retval CMDC_HEP_API_STATUS_FAILED - if invalid / NULL values for object_handle, uiIndex, numElmts, values
 *
 */

SYSTEM_STATUS CMDC_HEP_API_Create_PropertyTime(CMDC_HEP_API_ObjectHandle_t object_handle,
                                           uint32_t property_id,
                                           uint32_t uiIndex,
                                           uint32_t *numElmts,
                                           SYSTEMTIME_TIMEDATE *values);
/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns single or array of integer values of the property listed in 'cmdc_hep_property.h'
 *
 *
 * @param[in]
 * object_handle - Handle to the object at any level in the heirarchy
 *                    (eg., PurchaseInfo, Offer, PurchaseOption)
 *
 * @param[in]
 * property_id - One of the property ID in 'cmdc_hep_property.h'
 *
 * @param[in]
 * uiIndex - Index to begin within the list of values
 *
 * @param[in,out]
 * numElmts -[in] Number of values - which caller requests HEP-Client - to fill in 'values'
 *          -[out] Number of values - so far filled by HEP-Client
 *
 * @param[out]
 * values - single or array of 32 bit unsigned integer values for the specified property in the object_handle.
 *        - Must be allocated by caller.
 *
 * @retval CMDC_HEP_API_STATUS_OK - if the value is retrieved successfully for the object_handle.
 * @retval CMDC_HEP_API_STATUS_FAILED - if invalid / NULL values for object_handle, uiIndex, numElmts, values
 *
 */

SYSTEM_STATUS CMDC_HEP_API_Get_PropertyInt(CMDC_HEP_API_ObjectHandle_t object_handle,
                                       uint32_t property_id,
                                       uint32_t uiIndex,
                                       uint32_t *numElmts,
                                       uint32_t *values);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Returns single or array of integer values of the property listed in 'cmdc_hep_property.h'
 *
 *
 * @param[in]
 * object_handle - Handle to the object at any level in the heirarchy
 *                    (eg., PurchaseInfo, Offer, PurchaseOption)
 *
 * @param[in]
 * property_id - One of the property ID in 'cmdc_hep_property.h'
 *
 * @param[in]
 * uiIndex - Index to begin within the list of values
 *
 * @param[in,out]
 * numElmts -[in] Number of values - which caller requests HEP-Client - to fill in 'values'
 *          -[out] Number of values - so far filled by HEP-Client
 *
 * @param[out]
 * values - single or array of 64 bit integer values for the specified property in the object_handle.
 *        - Must be allocated by caller.
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK - if the value is retrieved successfully for the object_handle.
 * @retval CMDC_HEP_API_STATUS_FAILED - if invalid / NULL values for object_handle, uiIndex, numElmts, values
 *
 */

SYSTEM_STATUS CMDC_HEP_API_Get_PropertyInt64(CMDC_HEP_API_ObjectHandle_t object_handle,
                                         uint32_t property_id,
                                         uint32_t uiIndex,
                                         uint32_t *numElmts,
                                         xuint64_t *values);
/** @endcond */


/*!
 * @brief
 * Pseudo Code for ----------------PURCHASE HISTORY RESPONSE -----------------:

   uint32_t notify_handle;
   unit32_t record_count;

   void TestResponseCallback(CMDC_HEP_API_NotifyResponse_t  *response)
   {

 // -- STEP-1

     // CMDC_HEP_API_ResponseListenerCb() is happening in HEP Context.
         So, Copy the required and come out of HEP context.
     // Copy notify_handle
     // Copy other fields from CMDC_HEP_API_NotifyResponse_t - if required.

     notify_handle = response->response_handle;
   }


// Caller's Context.

    Test_RetrieveResponse()
    {

      // For example, response has 2 purchase records;
      //            Each purchase record has 1 Metadata, 2 Payment Info


     CMDC_API_Object_Handle record_handles[2], metadata_handles[2];
     SYSTEMSTRING_Handle offerHandle, criticsHandle;

     uint32_t iterator, resp_count, record_count, price_count, price_indx, price_value, offer_indx;
     uint32_t metadata_indx, metadata_count;

 // -- STEP-2 [[Data Retrieval]]

     // Get the count for 'PurchaseRecords'

     CMDC_HEP_API_Get_PropertyCount(notify_handle, CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_OBJECT, &record_count);

     // record_count is returned as 1.

     CMDC_HEP_API_Get_PropertyObject(notify_handle, CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_OBJECT, 0, content_count, record_handles);

     // Iterate through the Purchase Record to read property & values available in the Purchase_Record object

      for(iterator = 0; iterator < record_count; iterator++)
      {

 // -- STEP-3 [[Known Properties]]

         // Get the count for list of known propery IDs in 'cmdc_hep_response_property.h'.

         CMDC_HEP_API_Get_PropertyCount(record_handles[iterator], CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_I_PRICE, &price_count);

         // Get the values for list of known propery IDs in 'cmdc_hep_response_property.h'.

         for(price_indx = 0; price_indx  < score_count; price_indx ++)
         {
           CMDC_HEP_API_Get_PropertyInt(record_handles[iterator], CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_I_PRICE, price_indx, 1, &price_value);
         }

         // Get the count for Offer ID

         CMDC_HEP_API_Get_PropertyCount(record_handles[iterator], CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_S_OFFER_ID, &offer_count);

         // Get the value for Title

         for(offer_indx = 0; offer_indx < offer_count; offer_indx++)
         {
           CMDC_HEP_API_Create_PropertyString(record_handles[iterator], CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_S_OFFER_ID, offer_indx, 1, &offerHandle);
         }

 // -- STEP-4 [[Known Objects]]

        // Get the count of sub level objects (Metadata List or Payment Info List) within the Purchase Record

         CMDC_HEP_API_Get_PropertyCount(record_handles[iterator], CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_OBJECT_PURCHASE_METADATA, &metadata_count);

        // Get the list of object handles if the Purchase Record has list of sub level objects (Metadata List or Payment Info List) in it.

         CMDC_HEP_API_Get_PropertyObject(record_handles[iterator], CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_OBJECT_PURCHASE_METADATA, 0, metadata_count, metadata_handles);

         for(metadata_indx = 0; metadata_indx < metadata_count; metadata_indx++)
         {

 // -- STEP-5 [[Known Properties in Known Objects]]

            // Iterate within the Media List to read the properties of Media Object.

            // Read CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_S_PRODUCT_NAME and CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_I_DISPLAY_PRICE for each Metadata object here.
         }

      } // End of Iterator

    }


 */



#ifdef __cplusplus
}
#endif

#endif/* _CMDC_HEP_RESPONSE_API_H */

