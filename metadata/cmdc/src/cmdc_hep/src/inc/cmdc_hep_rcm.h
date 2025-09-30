/*
   Copyright (c) NDS Limited 2006

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#ifndef _CMDC_HEP_RCM_H
#define _CMDC_HEP_RCM_H

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

#include <http_api.h>
#include "cmdc_hep_parambag.h"

#if 0
typedef enum
{
    CMDC_HEP_API_REQUEST_CONFIG_PARAMS, /*!< @brief Config parameter type of the structure #CMDC_HEP_API_RequestConfigParams_t */
    CMDC_HEP_API_CONFIG_PARAM_END
}CMDC_HEP_API_Config_Parameter_Name_t;
#endif
/**
@if STANDALONE_ICD
@mainpage CMDC_HEP ICD Main Page
@par Misc Libraies
    @ref CMDC_HEP
@endif
*/

typedef struct cmdc_hep_request_data_instance
{
    CMDC_HEP_API_ClientHandle_t          clientHdl;               /*!< @brief - Client handle assoicated with the request */
    CMDC_HEP_API_RequestConfigParams_t   req_config_params;       /*!< @brief - Request config params for a specific request */
    CMDC_HEP_API_RequestHandle_t         request_handle;          /*!< @brief - Request handle corresponding to a request */
    CMDC_HEP_PARAMBAG_PARAMETER_BAG      filter_param_handle;     /*!< @brief - Filter parambag handle for the request */
    CMDC_HEP_PARAMBAG_PARAMETER_BAG      sort_param_handle;       /*!< @brief - Sort parambag handle for the request */
    void                                 *rootNode;
    HTTP_API_Handle_t                    *httpSessionHdl;         /*!< @brief - HTTP session handle associated to the request - for sending the request and receiving the response */
}CMDC_HEP_Request_Data_Instance;


/**
 * @defgroup CMDC_HEP: CMDC_HEP RCM Functions
 */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Initialize CMDC_HEP Request Configurator Manager Module
 *  This should be called when CMDC_HEP client is initialized.
 *
 *
 * @retval  CMDC_HEP_API_STATUS_OK   CMDC_HEP_RCM_Init() is successful
 * @retval  CMDC_HEP_API_STATUS_FAILED   CMDC_HEP_RCM_Init() failed
 */

SYSTEM_STATUS CMDC_HEP_RCM_Init(void);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Terminate CMDC_HEP RCM module
 *
 * @retval  CMDC_HEP_API_STATUS_OK   CMDC_HEP_RCM_Terminate() is successful
 * @retval  CMDC_HEP_API_STATUS_FAILED   CMDC_HEP_RCM_Terminate() failed
 */

SYSTEM_STATUS CMDC_HEP_RCM_Terminate(void);
/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 * The  request handle could be used for subsequent configuration or requests. For each request
 * we have to create the request_handle
 *
 * @param[in]
 * client_handle - Client's Handle registered with CMDC_HEP
 *
 * @param[out]
 * request_handle - Request handle to be used for performing the CMDC_HEP request further
 *
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK -    if Creating the request handle is successful.
 * @retval CMDC_HEP_API_STATUS_FAILED - if Creating the request handle is failed. */

SYSTEM_STATUS CMDC_HEP_RCM_Create_Request_Handle(CMDC_HEP_API_ClientHandle_t client_handle, CMDC_HEP_API_RequestHandle_t *request_handle);
/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 * Configure the request by providing PropCollectionHandle and/or Property Set ID.
 * and Other Params eg., RetrievalType, Callback.
 *
 * Called from CMDC_HEP_API_Configure_Request().
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC_HEP
 * configPropName - currently possible value is CMDC_HEP_API_REQUEST_CONFIG_PARAMS.
 * configPropValue - Reference to the structure of CMDC_HEP_API_RequestConfigParams_t
 *
 * @param[out]
 *
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK -    if configuring the request for the request_handle is successful.
 * @retval CMDC_HEP_API_STATUS_FAILED - if configuring is failed due to invalid/NULL values for request_handle or configPropName or configPropValue. */

SYSTEM_STATUS CMDC_HEP_RCM_Request_Configure(CMDC_HEP_API_RequestHandle_t request_handle,
                                        CMDC_HEP_API_Config_Parameter_Name_t configPropName,
                                        const void *configPropValue);

/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 * initialize the info on to the request handle.
 * it is recommended to use this function before CMDC_HEP_RCM_UpdateRequestInfo to
 * set invalid values to request_data_instance, then user need to override
 * required parameters with valid values
 *
 * @param[in]
 * request_data_instance - Data associated to the request.
 *
 * @param[out]
 *
 *
 * @retval void
 */
/* This is intenal function so no NULL check is done */
void CMDC_HEP_RCM_InitializeRequestInfo(CMDC_HEP_Request_Data_Instance *request_data_instance);

/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 *
 * Update the info on to the request handle.
 * it is recommended to use this function before CMDC_HEP_RCM_InitializeRequestInfo, which initializes
 * all the values to invalid values, then client can set only required values.
 * This API updates only the valid values, ignores the invalid values.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC_HEP
 * request_data_instance - Data associated to the request.
 *
 * @param[out]
 *
 * @retval CMDC_HEP_API_STATUS_OK -    if Setting the filter parameters bag hanlde is successful.
 * @retval CMDC_HEP_API_STATUS_FAILED - if request handle is invalid. */

SYSTEM_STATUS CMDC_HEP_RCM_UpdateRequestInfo(CMDC_HEP_API_RequestHandle_t request_handle,
                                         const CMDC_HEP_Request_Data_Instance *request_data_instance);

/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Get the info related to the request handle
 *  1) Getss the client's info associated to the request. eg., retrieval_type, user_tag, callback
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC_HEP
 * sort_parambag_handle - sort parambag handle for the request.
 *
 * @param[out]
 * request_data_info - Data associated for the request
 *
 * @retval CMDC_HEP_API_STATUS_OK -    if Setting the sort parameters bag hanlde is successful.
 * @retval CMDC_HEP_API_STATUS_FAILED - if request handle is invalid. */

SYSTEM_STATUS CMDC_HEP_RCM_GetRequestInfo(CMDC_HEP_API_RequestHandle_t request_handle,
                                      CMDC_HEP_Request_Data_Instance **request_data_info);

/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * 1) Destroys a created/performed/cancelled request.
 * 2) Releases all resources associted with the request_handle internally in CMDC_HEP.
 * 3) If the request is performed, but not cancelled yet:
 *   This API implicitly cancels the request and destroys the request
 * 4) request_handle and response_handle are independant / seperable entities.
 *   So, anyone can be freed - by not bothering about the other one.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC_HEP
 *
 *
 * @retval CMDC_HEP_API_STATUS_OK - if request is destroyed successfully.
 * @retval CMDC_HEP_API_STATUS_FAILED - if destroy is failed, because if the request is already destroyed
 *                                or if a request handle is invalid.
 */

SYSTEM_STATUS CMDC_HEP_RCM_Request_Destroy(CMDC_HEP_API_RequestHandle_t request_handle);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief Destroys request handles related to client handle
 *
 * @param[in]
 * clientHdl - client handle whose request handles need to be destroyed
 *
 * @retval CMDC_HEP_API_STATUS_OK - if request is destroyed successfully.
 * @retval CMDC_HEP_API_STATUS_FAILED - if destroy is failed, because if the request is already destroyed
 *                                or if a request handle is invalid.
 */

SYSTEM_STATUS CMDC_HEP_RCM_ClientRequestList_Destroy(CMDC_HEP_API_ClientHandle_t clientHdl);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief Checks if Device info and localization info is required for the request encoding.
 * these values shall be set by Client.
 * @param[in]
 * request_handle -  request handles need to be encoded
 *
 * @retval CMDC_HEP_API_STATUS_OK - if request is requires device info encoded with the request.
 * @retval CMDC_HEP_API_STATUS_FAILED - if the node not found or device info is not required.
 */
SYSTEM_STATUS CMDC_HEP_RCM_isDeviceInfoNeeded(CMDC_HEP_API_RequestHandle_t request_handle);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief Request for setting filter parameters for the requset
 *
 * @param[in]
 * request_handle - client handle whose request handles need to be destroyed
 * num_filters - Number of filter parameters
 * filter_info - filter information
 *
 * @retval CMDC_HEP_API_STATUS_OK - if request is destroyed successfully.
 * @retval CMDC_HEP_API_STATUS_FAILED - if destroy is failed, because if the request is already destroyed
 *                                or if a request handle is invalid.
 */

SYSTEM_STATUS CMDC_HEP_RCM_Set_FilterParams(CMDC_HEP_API_RequestHandle_t    request_handle,
                                            CMDC_HEP_API_Filter_Info_t*     filter_info);
/** @endcond */

SYSTEM_STATUS CMDC_HEP_Clear_Filter(
                                        CMDC_HEP_API_RequestHandle_t request_handle,
                                        CMDC_HEP_API_Filter_Params_t filter_param);

SYSTEM_STATUS CMDC_HEP_RCM_Set_SortParams(
                                            CMDC_HEP_API_RequestHandle_t    request_handle,
                                            CMDC_HEP_API_Sort_Info_t*       sort_info);

SYSTEM_STATUS CMDC_HEP_RCM_Clear_Sort(
                                    CMDC_HEP_API_RequestHandle_t request_handle,
                                    CMDC_HEP_API_Sort_Type_t     sort_param);

SYSTEM_STATUS CMDC_HEP_RCM_Handle_Request_Destroy(CMDC_HEP_API_RequestHandle_t request_handle);

SYSTEM_STATUS CMDC_HEP_Rcm_GetRequestDataInstanceByHttpHandle(HTTP_API_Handle_t *httpSessionHdl,
                                                              CMDC_HEP_Request_Data_Instance **lReqDataInstance);

SYSTEM_STATUS CMDC_HEP_Rcm_GetRequestDataInstance(CMDC_HEP_API_RequestHandle_t request_handle, CMDC_HEP_Request_Data_Instance **lReqNode);

#ifdef __cplusplus
}
#endif
/* @} */


#endif/* _CMDC_HEP_RCM_H */

