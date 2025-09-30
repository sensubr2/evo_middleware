/*
   Copyright (c) NDS Limited 2012

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#ifndef _CMDC_HEP_API_H
#define _CMDC_HEP_API_H

#include "system_common.h"
#include "systemstring.h"
#include "systemlang.h"
#include "systemtime.h"
#include "systemlocator.h"

#include "cmdc_hep_api_common.h"
#include "cmdc_hep_util.h"
#include "cmdc_hep_encoder_api.h"
#include "cmdc_hep_property.h"
#include "cmdc_hep_device_config.h"

/* HEP Request Configuring interfaces - headers */
#include "cmdc_hep_filter_sort.h"

/* HEP (Decoding) Response properties and interfaces - headers */
#include "cmdc_hep_response_api.h"
#include "cmdc_hep_response_property.h"

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/**
@mainpage CMDC_HEP[Head End Purchase] ICD Main Page
@par Misc Libraries
    @ref CMDC_HEP
*/


/**
 * @defgroup CMDC_HEP   CMDC_HEP: CMDC_HEP API Functions
 */


/**
    @addtogroup  CMDC_HEP

    @par Overview
    A library to handle Head End Purchase request and response.


    @par Usage
    Ensure that you call CMDC_HEP_API_Init() before any of the other methods in this interface.
    CMDC_HEP_API_Register_Client() needs to be called by each client to register themselves with
    CMDC_HEP client before making any CMDC_HEP request
 * @{
 */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Initialize CMDC_HEP Client library
 *  This should be called before any call made from the CMDC_HEP client.
 *
 * @retval  CMDC_HEP_API_STATUS_OK   CMDC_HEP_API_Init() is successful
 * @retval  CMDC_HEP_API_STATUS_FAILED   CMDC_HEP_API_Init() failed
 */

SYSTEM_STATUS CMDC_HEP_API_Init(void);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Terminate CMDC_HEP Client library
 *
 * @retval  CMDC_HEP_API_STATUS_OK   CMDC_HEP_API_Terminate() is successful
 * @retval  CMDC_HEP_API_STATUS_FAILED   CMDC_HEP_API_Terminate() failed
 * @pre     CMDC_HEP_API_Init() must have been called before.
 */

SYSTEM_STATUS CMDC_HEP_API_Terminate(void);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is called by client of CMDC_HEP to set server location
 *
 * @param[in]
 *  location Unique identifier to track the request
 * @retval  CMDC_HEP_API_STATUS_OK         CMDC_HEP_API_SetServerLocation() is successful
 * @retval  CMDC_HEP_API_STATUS_FAILED     CMDC_HEP_API_SetServerLocation() failed
 * @pre     CMDC_HEP_API_Init() must have been called before.
 */

SYSTEM_STATUS CMDC_HEP_API_SetServerLocation(SYSTEMSTRING_Handle location);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is used to set the device config params.
 *
 * @param[in]
 * num_config_params No of device config params.
 *
 * @param[in]
 * device_config_params It holds list of device config params.
 *
 * @retval  CMDC_HEP_API_STATUS_OK         CMDC_HEP_API_SetDeviceInfo() is successful
 * @retval  CMDC_HEP_API_STATUS_FAILED     CMDC_HEP_API_SetDeviceInfo() failed
 * @pre     CMDC_HEP_API_Init() must have been called before.
 */

SYSTEM_STATUS CMDC_HEP_API_SetDeviceInfo(uint32_t num_config_params,
                                         CMDC_HEP_API_DeviceInfo_t *device_config_params);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is registration of client with CMDC_HEP client library. Before making any CMDC_HEP request client must register.
 *  And the registered handle should be passed to all the CMDC_HEP request creation API.
 *
 * @param[in]
 * component_name Name of the component: only used for debugging purposes
 *
 * @param[out]
 * client_handle The registered client handle will be returned from CMDC_HEP as output parameter
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK     if CMDC_HEP_API_Register_Client() is successful.
 * @retval CMDC_HEP_API_STATUS_FAILED if CMDC_HEP_API_Register_Client() is Failed
 * @pre     CMDC_HEP_API_Init() must have been called before.
 */

SYSTEM_STATUS CMDC_HEP_API_RegisterClient(char *component_name,
                                           CMDC_HEP_API_ClientHandle_t *client_handle);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  This is unregistered the client from the CMDC_HEP client library.
 *  This will eventually release all the resources associated to the
 *  the client.
 *
 * @param[in]
 *  client_handle The registered client handle.
 *  @retval CMDC_HEP_API_STATUS_OK     if CMDC_HEP_API_UnRegisterClient is successful.
 *  @retval CMDC_HEP_API_STATUS_FAILED if CMDC_HEP_API_UnRegisterClient is Failed
  * @pre     CMDC_HEP_API_Init() & CMDC_HEP_API_Register_Client() must have been called before.
 */

SYSTEM_STATUS CMDC_HEP_API_UnRegisterClient(CMDC_HEP_API_ClientHandle_t client_handle);
/** @endcond */




/** @cond PUBLIC_API */
/*!
 * @brief
 * Function is used to create a request handle for the HEP Client.
 * Before creating a request, HEP needs to be initialized and client needs to be registered with HEP :)
 * In particular,the function will give a request handle which will be used for request configuration.
 * For each request, individual handles need to be created.
 *
 * This API should be used by the clients - who control the entire JSON generation.
 *
 * If the clients are not interested in controlling the HEP request JSON generation,
 * they may as well use CMDC_HEP_API_CreatePurchaseRequest(),
 * CMDC_HEP_API_GetPurchaseResponse() and CMDC_HEP_API_CreateViewedEventRequest().
 *
 * @param[in]
 * client_handle - Client's handle registered with CMDC_HEP
 * @param[out]
 * request_handle - Newly created request_handle to the client
 *
 * @retval CMDC_HEP_API_STATUS_OK -    if creating the request handle is successful.
 * @retval CMDC_HEP_API_STATUS_FAILED - if creating the request handle fails. */

SYSTEM_STATUS CMDC_HEP_API_Create_RequestHandle(CMDC_HEP_API_ClientHandle_t client_handle,
                                                CMDC_HEP_API_RequestHandle_t *request_handle);


/*!
 * @brief
 * Function is used to configure the request parameters for particular request.
 * The function will be taking request handle as an argument which will be used
 * for setting configuration parameters for this request.
 * Each request needs to get configured with the retrieval type, callback and
 * user tag for the request
 *
 * @param[in]
 * request_handle - passed created request_handle to the client
 * @param[in]
 * configPropName - configuration parameters which will be set to the request
 *
 * @retval CMDC_HEP_API_STATUS_OK -    if configuration parameters have been set successfully.
 * @retval CMDC_HEP_API_STATUS_FAILED - if configuration parameters have not been set. */

SYSTEM_STATUS CMDC_HEP_API_Configure_Request(CMDC_HEP_API_RequestHandle_t request_handle,
                                             CMDC_HEP_API_Config_Parameter_Name_t configPropName,
                                             const void *configPropValue);



/** @cond PUBLIC_API */
/*!
 * @brief
 * Causes the actual request like purchase,createviewed event to be performed.
 * 1) Validate all the above parameters at each API level and here as well - if required
 * 2) Build the request string for HEP Server.
 * 3) Perform the request - which is: Send the request to HEP Server.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC_HEP
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK -  if perform successfull with valid request.The request will be send to the HTTP module, as it is asynchronous - there is still not sure request reached the HEP server.
 *                                   But any notification will be via the registered callback.
 * @retval CMDC_HEP_API_STATUS_FAILED - if request is failed, because if parameters are not good or if CMDC_HEP is sleeping
 *                                      or if a request is already going on for the same request_handle.
 * @retval CMDC_HEP_API_STATUS_REQUEST_IN_PROGRESS - if the same request_handle is already requested to 'Perform' and in progress for send / receive.
 */

SYSTEM_STATUS CMDC_HEP_API_PerformRequest(CMDC_HEP_API_RequestHandle_t request_handle);
/** @endcond */




/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * 1) Destroys a created/performed request.
 * 2) Releases all resources associated with the request_handle internally in CMDC_HEP.
 * 3) request_handle and response_handle are dependent entities.
 *   i) So, to receive the response, Client should retain the request - until it gets callback from CMDC_HEP.
 *   ii) If Caller destroys the request - before it receives callback, then CMDC_HEP will destroy - both the request and response.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC_HEP
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK - if request is destroyed successfully.
 * @retval CMDC_HEP_API_STATUS_FAILED - if destroy is failed, because if the request is already destroyed
 *                                or if a request handle is invalid.
 */

SYSTEM_STATUS CMDC_HEP_API_DestroyRequest(CMDC_HEP_API_RequestHandle_t request_handle);
/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 *  Destroy Response associated to the CMDC_HEP Client's response handle given to the caller
 *
 * 1) Destroying the response will clean up the response alone. It does not impact anything related to the request.
 * 2) request_handle and response_handle are dependent entities.
 *   i) So, to receive the response, Client should retain the request - until it gets callback from CMDC_HEP.
 *   ii) If caller destroys the request - before it receives callback, then CMDC_HEP will  destroy - both the request and response.
 *
 * @param[in]
 * response_handle - Handle to the response given to the caller in the CMDC_HEP_API_ResponseListenerCb()
 *
 * @retval  CMDC_HEP_API_STATUS_OK       CMDC_HEP_API_Destroy_Response() is successful
 * @retval  CMDC_HEP_API_STATUS_FAILED   CMDC_HEP_API_Destroy_Response() failed
 */

SYSTEM_STATUS CMDC_HEP_API_DestroyResponse(CMDC_HEP_API_ObjectHandle_t response_handle);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Configure the filter parameters for the request handle.
 *
 * @param[in]
 * request_handle   - Client's request Handle registered with HEP Client
 * @param[in]
 * filter_info      - Filter param of the type 'CMDC_HEP_API_Filter_Params_t' & corresponding filter values
 *                  - if the request_handle already holds the Filter_type & value and the same filter type is given again in the next API call:
 *                    it'll be overwritten with the given latest value.
 *
 * @retval CMDC_HEP_API_STATUS_OK -    if Setting the filter parameter is successful.
 * @retval CMDC_HEP_API_STATUS_FAILED - if Setting the filter parameter is failed due to invalid / NULL values for request_handle, filter_info 
 */
SYSTEM_STATUS CMDC_HEP_API_Set_FilterParam(
                                            CMDC_HEP_API_RequestHandle_t    request_handle,
                                            CMDC_HEP_API_Filter_Info_t*     filter_info);

/** @cond PUBLIC_API */
/*!
 * @brief
 * Clear the filter parameter for the request handle.
 * 1) Passing invalid request handle or request handle that is not present - CMDC_API_STATUS_FAILED.
 * 2) Clearing a filter parameter that is not present/set in request's filter param-bag - CMDC_API_STATUS_OK.
 * 3) Failed to clear a filter parameter a.k.a deletion of resources like system-string/system-locator/param-bag that is present/set in request's filter parambag - CMDC_API_STATUS_FAILED.
 *
 * @param[in]
 * request_handle   - Client's request Handle registered with HEP
 * @param[in]
 * filter_params    - filter params of the type 'CMDC_HEP_API_Filter_Params_t'
 *
 * @retval CMDC_HEP_API_STATUS_OK -    if Clearing filter parameter is successful.
 * @retval CMDC_HEP_API_STATUS_FAILED - if Clearing filter parameter failed
 *
*/
SYSTEM_STATUS CMDC_HEP_API_Clear_Filter(
                                        CMDC_HEP_API_RequestHandle_t request_handle,
                                        CMDC_HEP_API_Filter_Params_t filter_param);


/** @cond PUBLIC_API */
/*!
 * @brief
 * Configure the sort parameters for the request handle.
 *
 * @param[in]
 * request_handle       - Client's request Handle registered with HEP
 * @param[in]
 * sort_info            - List of sort params of the type 'CMDC_HEP_API_Sort_Parameters_t' & corresponding sort values.
 *                      - if the request_handle already holds the Sort_Type & value and the same sort type is given again in the next API call:
 *                        it'll be overwritten with the given latest value.
 * @retval CMDC_HEP_API_STATUS_OK -    if Setting the sort parameter is successful.
 * @retval CMDC_HEP_API_STATUS_FAILED - if Setting the sort params is failed due to invalid / NULL values for request_handle, sort_info 
 */
SYSTEM_STATUS CMDC_HEP_API_Set_SortParam(
                                        CMDC_HEP_API_RequestHandle_t request_handle,
                                        CMDC_HEP_API_Sort_Info_t *sort_info);

/** @cond PUBLIC_API */
/*!
 * @brief
 * Clear the sort parameter provided parameter for the request handle.
 * 1) Passing invalid request handle or request handle that is not present - CMDC_HEP_API_STATUS_FAILED.
 * 2) Clearing a filter parameter that is not present/set in request's filter param-bag - CMDC_HEP_API_STATUS_OK.
 * 4) Failed to clear a filter parameter a.k.a deletion of resources like system-string/system-locator/param-bag that is present/set in request's filter parambag - CMDC_API_STATUS_FAILED.
 *
 *
 * @param[in]
 * request_handle   - Client's request Handle registered with HEP
 * @param[in]
 * sort_param       - sort param of the type 'CMDC_HEP_API_Sort_Type_t'
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK -    if Clearing all filter parameters is successful.
 * @retval CMDC_HEP_API_STATUS_FAILED - if Clearing atleast one filter params failed
 *
*/
SYSTEM_STATUS CMDC_HEP_API_Clear_Sort(CMDC_HEP_API_RequestHandle_t request_handle,
                                      CMDC_HEP_API_Sort_Type_t    sort_param);


/*!
 * @brief
 * Pseudo Code for ----------------ENCODING OF PURCHASE TRANSACTION REQUEST -----------------:
 *
 *
 * cmdc_hep_response_listener_Cb;
 *
 *
 *
 * cmdc_hep_test_purchase_request_using_encoding_apis_for_purchaseTransaction()
 * {
    SYSTEM_STATUS                   status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t config_param;
    CMDC_HEP_API_RequestHandle_t          request_handle = 0;
    CMDC_HEP_API_ObjectHandle_t lObject_handle ;
    CMDC_HEP_API_ObjectHandle_t lOffer_handle;
    CMDC_HEP_API_ObjectHandle_t lPurchaseOption_handle;
    CMDC_HEP_API_ObjectHandle_t lmonetory_handle[2]={0};
    char* string = "123456";
    char string1[] = "abcde";
    SYSTEMSTRING_Handle sysStrHandle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle sysStrHandle_1[2];
    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    SYSTEMLANG_ISO639       cmdc_hep_default_lang;
    uint8_t                 str[256] = "";
    bool                    clonable = true;
    SYSTEMSTRING_Handle     handle;
    uint32_t                num_value = 1234974;
    uint32_t                num_array[] = {1,3,4,5};



 // -- STEP-1
    // CONFIGURE REQUEST - with retrieval type, callback and user_tag.
    config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION;
    config_param.callback = cmdc_hep_response_listener_Cb;
    config_param.user_tag = 10;

 // -- STEP-2
    // Create request handle at the first place with the client handle.
     status = CMDC_HEP_API_Create_RequestHandle(g_cmdc_hep_client_handle, &request_handle);
     CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

 // -- STEP-3
     status = CMDC_HEP_API_Configure_Request(request_handle, &config_param);
     CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

 // -- STEP-4
     // Set Language type of to be used, create systemstring handle for string to be passed
        in set_string encoding.
     if (SYSTEMLANG_MapIso639(lang_buf, &cmdc_hep_default_lang) != SYSTEMLANG_STATUS_OK)
      {
          CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
      }
      else
      {
          CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 success"));
      }

      if (SYSTEMSTRING_CreateLong(str, strlen((char *)str), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, clonable, &handle) != SYSTEMSTRING_STATUS_OK)
      {
          CMDC_HEP_TEST_ERROR(("Cannot Create System String"));
      }
      else
      {
  // -- STEP-5
      // Set server location[ it will be intialized only once globally]
         status = CMDC_HEP_API_SetServerLocation(handle);
         CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
         if(CMDC_HEP_API_STATUS_OK == status)
        {
             CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetServerLocation success"));
        }
         else
        {
             CMDC_HEP_TEST_ERROR(("CMDC_HEP_API_SetServerLocation failed"));
         }
         SYSTEMSTRING_Destroy(handle);
    }
        if (SYSTEMLANG_MapIso639(lang_buf, &cmdc_hep_default_lang) != SYSTEMLANG_STATUS_OK)
        {
            CMDC_HEP_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
        }
     if (SYSTEMSTRING_CreateLong(string, (uint16_t)strlen((char *)string), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, &sysStrHandle) != SYSTEMSTRING_STATUS_OK)
     {
         CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
         status = CMDC_HEP_API_STATUS_FAILED;
     }
     if (SYSTEMSTRING_CreateLong(string, (uint16_t)strlen((char *)string), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, &sysStrHandle_1[0]) != SYSTEMSTRING_STATUS_OK)
     {
         CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
         status = CMDC_HEP_API_STATUS_FAILED;
     }
     if (SYSTEMSTRING_CreateLong(string1, (uint16_t)strlen((char *)string1), SYSTEMSTRING_ENCODING_UTF8, cmdc_hep_default_lang, true, &sysStrHandle_1[1]) != SYSTEMSTRING_STATUS_OK)
     {
         CMDC_HEP_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
         status = CMDC_HEP_API_STATUS_FAILED;
     }

// -- STEP-6
     //Initially create root object with passing CMDC_HEP_API_ENCODE_CREATE_ROOT_HANDLE,
       next property and num_elemt need to be passed. Object_handle memory should be client given
     status = CMDC_HEP_API_Create_Object(request_handle,
                                         CMDC_HEP_API_ENCODE_CREATE_ROOT_HANDLE,
                                        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT_PURCHASE,
                                            1,
                                            &lObject_handle);
        CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
// -- STEP-7
     //Create child objects by using parent object handle created earlier using CMDC_HEP_API_Create_Object
       here parrent object handle is lObject_handle(created for purchaseTransaction).
       status = CMDC_HEP_API_Create_Object(request_handle,
                                        lObject_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_OFFER_OBJECT,
                                        1,
                                        &lOffer_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
// -- STEP-8
       //Set String property within the object handle created for particular object
         eg.
         "offer": [
                        {
                             "offerID": "123456",
                        },
                        ....
              ]
      // pass offer_handle to create offerID property internal to offer
      status = CMDC_HEP_API_Set_String(lOffer_handle,
                                          CMDC_HEP_API_ENCODE_PROPERTY_OFFER_S_OFFER_ID,
                                          1,
//num of elements in array
                                          &sysStrHandle);


// -- STEP-9
    //create internal object again with purchaseObject property.
    status = CMDC_HEP_API_Create_Object(request_handle,
                                        lObject_handle,
                                        CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_OBJECT,
                                        1,//num of elements in array
                                       &lPurchaseOption_handle);
    CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
// -- STEP-10
      //Set integer property within the object handle created for particular object
    status = CMDC_HEP_API_Set_Integer(lPurchaseOption_handle,
                                         CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_I_LISTED_PRICE,
                                        1,
                                         &num_value
                                         );
     CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
// -- STEP-11
        //creating child object
     status = CMDC_HEP_API_Create_Object(request_handle,
                                             lPurchaseOption_handle,
                                             CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_OBJECT,
                                             2,//num of elements in array
                                             lmonetory_handle);
      CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
// -- STEP-12
       //creating string within child object
      status = CMDC_HEP_API_Set_String(lmonetory_handle[0],
                                          CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_S_TYPE,
                                          1,
                                          &sysStrHandle);
      CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
// -- STEP-13
       //creating integer within child object
     status = CMDC_HEP_API_Set_Integer(lmonetory_handle[1],
                                          CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_I_PROMOTION,
                                          1,
                                          &num_value);
      CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

// -- STEP-14
       //creating integer within child object *
     status = CMDC_HEP_API_Set_Integer(lmonetory_handle[0],
                                          CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_I_PROMOTION,
                                          4,
                                         num_array);
      CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);
 // -- STEP-15
       //creating string within child object
     status = CMDC_HEP_API_Set_String(lmonetory_handle[1],
                                          CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_S_TYPE,
                                         2,
                                          sysStrHandle_1);
      CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

       (void)SYSTEMSTRING_Destroy(sysStrHandle);
// -- STEP-16
       //perform Request will encode/render json created and will POST HTTP request to the
         server location set for HEP.
      CMDC_HEP_API_PerformRequest(request_handle);

    cmdc_hep_test_destroy_all();
    CMDC_HEP_TEST_FUNC_EXIT(0);


 *  }
 *  ..........REQUEST ENCODED IN JSON.............
 *  [
 *      {
 *          "purchase": [
 *              {
 *                  "offer": {
 *                      "offerId": "123456"
 *                  },
 *                  "purchaseOption": {
 *                      "listedPrice": 1234974,
 *                      "monetary": [
 *                          {
 *                            "type": "123456",
 *                            "promotion": [
 *                                  1,
 *                                  3,
 *                                  4,
 *                                  5
 *                              ]
 *                          },
 *                          {
 *                              "promotion": 1234974,
 *                              "type": [
 *                                  "123456",
 *                                  "abcde"
 *                              ]
 *                          }
 *                    ]
 *                }
            }
        ]
    }
*  ]
*/
/**
 *@}
 * End of group
*/

/*!
 * @brief
 * Pseudo Code for ----------------Configuring the HEP Request URI parameters (No Encoding)-----------------:
 *
 *

CMDC_HEP_API_ClientHandle_t g_cmdc_hep_client_handle;
CMDC_HEP_API_ResponseListenerCb cmdc_hep_response_listener_Cb;

SYSTEM_STATUS Test_HEP_Get_Purchase_History()
{
    SYSTEM_STATUS                   status = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_RequestConfigParams_t config_param;
    CMDC_HEP_API_RequestHandle_t          request_handle = 0;

    SYSTEMSTRING_Handle sysStrHandle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle sysStrHandle_1[2];
    CMDC_HEP_API_Filter_Info_t   filter_info;
    CMDC_HEP_API_Sort_Info_t     sort_info;
    uint32_t purchase_status = CMDC_HEP_API_PURCHASE_STATUS_INVALID;


 // -- STEP-1

     // Register the client - if not registered yet.
     CMDC_HEP_API_RegisterClient("Test", &g_cmdc_hep_client_handle);


 // -- STEP-2
    // Create request handle at the first place with the client handle.
     status = CMDC_HEP_API_Create_RequestHandle(g_cmdc_hep_client_handle, &request_handle);
     CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

 // -- STEP-3

     //Init Filter params.
     filter_info.filter_param_id = CMDC_HEP_API_FILTER_I_PURCHASE_STATUS;
     filter_info.num_of_values = 1;

     filter_info.value.int_value = &purchase_status;

     // Set Filter param.
     CMDC_HEP_API_Set_FilterParam(request_handle, &filter_info);

 // -- STEP-4

     //Init Sort params. Sort by time.

     sort_info.sort_criteria = CMDC_HEP_API_SORT_TYPE_PURCHASE_DATE;
     sort_info.sort_direction = CMDC_HEP_API_SORT_DIRECTION_ASCENDING;

     sort_info.num_of_values = 0;

     // Set Sort params.
     CMDC_HEP_API_Set_SortParam(request_handle, &sort_info);


 // -- STEP-5

     // CONFIGURE REQUEST - with retrieval type, callback and user_tag.

     config_param.req_id = CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_HISTORY;
     config_param.callback = cmdc_hep_response_listener_Cb;
     config_param.user_tag = 10;

     status = CMDC_HEP_API_Request_Configure(request_handle, &config_param);
     CU_ASSERT_EQUAL(status, CMDC_HEP_API_STATUS_OK);

 // -- STEP-6

     //Perform the request.
     CMDC_HEP_API_Perform_Request(request_handle);

}
 */

#ifdef __cplusplus
}
#endif
/* @} */


#endif/* _CMDC_HEP_API_H */

