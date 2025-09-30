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

#ifndef _CMDC_RCM_H
#define _CMDC_RCM_H

#include "cmdc_statemachine.h"
#include "cmdc_parambag.h"
#include "cmdc_communication.h"
/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/**
@if STANDALONE_ICD
@mainpage CMDC ICD Main Page
@par Misc Libraies
    @ref CMDC
@endif
*/

typedef struct cmdc_request_data_instance
{
    CMDC_API_Client_Handle             clientHdl;               /*!< @brief - Client handle assoicated with the request */
    CMDC_API_Request_Config_Params_t   req_config_params;       /*!< @brief - Request config params for a specific request */
    CMDC_API_Request_Config_Randomize_Params_t req_random_config_params; /*!< @brief - Request random config params for a specific request */
    CMDC_API_Request_Handle            request_handle;          /*!< @brief - Request handle corresponding to a request */
    CMDC_PARAMBAG_PARAMETER_BAG        filter_param_handle;     /*!< @brief - Filter parambag handle for the request */
    CMDC_PARAMBAG_PARAMETER_BAG        sort_param_handle;       /*!< @brief - Sort parambag handle for the request */
    HTTP_API_Handle_t                  *httpSessionHdl;         /*!< @brief - HTTP session handle associated to the request - for sending the request and receiving the response */
    CMDC_API_Extended_Error_Response_t *ExtndErrorInfo;         /*!< @brief - Holds detailed error information in-case of error while servicing the request */
    uint32_t                            numCommOptions;         /*!< @brief - Number of communication options - total elements in commOptions struct */
    CMDC_API_Comm_Options_t             *commOptions;           /*!< @brief - Holds HTTP communication related settings information */
    HTTP_API_Slist_t                    *commOptionsHeaderList; /*!<@brief - linked list of HTTP communication setting,
    used by HTTP component*/
    CMDC_STATEMACHINE                   state;                  /*!< @brief - Holds detailed state information while servicing the request */
    CMDC_CookieType_t                   cookie;                 /*!< @brief if cookie is available, then this will be set
                                                                     to the type of cookie intialized.*/
    void                                *rootNode;              /*!< @brief - the root node of request payload. */

}CMDC_Request_Data_Instance;


typedef struct delayed_request
{
    CMDC_API_Request_Handle request_handle;          /*!< @brief - Request handle corresponding to a request */
    SYSTEMTIME_TIMEDATE     executionTime;           /*!< @brief - time of request execution */
}CMDC_Delayed_Request;



/**
 * @defgroup CMDC: CMDC RCM Functions
 */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Initialize CMDC Request Configurator Manager Module
 *  This should be called when CMDC client is initialized.
 *
 *
 * @retval  CMDC_API_STATUS_OK   CMDC_RCM_Init() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_RCM_Init() failed
 */

SYSTEM_STATUS CMDC_RCM_Init(void);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Terminate CMDC RCM module
 *
 * @retval  CMDC_API_STATUS_OK   CMDC_RCM_Terminate() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_RCM_Terminate() failed
 */

SYSTEM_STATUS CMDC_RCM_Terminate(void);
/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 * The  request handle could be used for subsequent configuration or requests. For each request
 * we have to create the request_handle
 *
 * @param[in]
 * client_handle - Client's Handle registered with CMDC
 *
 * @param[out]
 * request_handle - Request handle to be used for performing the CMDC request further
 *
 *
 *
 * @retval CMDC_API_STATUS_OK -    if Creating the request handle is successful.
 * @retval CMDC_API_STATUS_FAILED - if Creating the request handle is failed. */

SYSTEM_STATUS CMDC_RCM_Create_Request_Handle(CMDC_API_Client_Handle client_handle, CMDC_API_Request_Handle *request_handle);
/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 * Retrieve the request config params set by CMDC_RCM_Request_Configure()
 *
 * 1) If config params are not set, CMDC client will fill up all invalid values for each params
 *
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC
 * configPropName - currently possible value is CMDC_API_REQUEST_CONFIG_PARAMS.
 *
 * @param[in/out]
 * configPropValue - Reference to the structure of CMDC_API_Request_Config_Params_t
 *
 *
 *
 * @retval CMDC_API_STATUS_OK -    if configuring the request for the request_handle is successful.
 * @retval CMDC_API_STATUS_FAILED - if configuring is failed due to invalid/NULL values for request_handle or configPropName or configPropValue. */

SYSTEM_STATUS CMDC_RCM_Retrieve_Request_Params(CMDC_API_Request_Handle request_handle,
                                               CMDC_API_Config_Parameter_Name_t configPropName,
                                               void *configPropValue);
/** @endcond */




/** @cond PUBLIC_API */
/*!
 * @brief
 * initialize the info on to the request handle.
 * it is recommended to use this function before CMDC_RCM_UpdateRequestInfo to
 * set invalid values to request_data_instance, then user need to override
 * required parameters with valid values
 *
 * @param[in]
 * request_data_instance - Data associated to the request. */

void CMDC_RCM_InitializeRequestInfo(CMDC_Request_Data_Instance *req_data_instance);

/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 *
 * Update the info on to the request handle.
 * it is recommended to use this function before CMDC_RCM_InitializeRequestInfo, which initializes
 * all the values to invalid values, then client can set only required values.
 * This API updates only the valid values, ignores the invalid values.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC
 * request_data_instance - Data associated to the request.
 *
 * @param[out]
 *
 * @retval CMDC_API_STATUS_OK -    if Setting the filter parameters bag hanlde is successful.
 * @retval CMDC_API_STATUS_FAILED - if request handle is invalid. */

SYSTEM_STATUS CMDC_RCM_UpdateRequestInfo(CMDC_API_Request_Handle request_handle,
                                         const CMDC_Request_Data_Instance *request_data_instance);

/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * Get the info related to the request handle
 *  1) Getss the client's info associated to the request. eg., retrieval_type, user_tag, callback
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC
 * sort_parambag_handle - sort parambag handle for the request.
 *
 * @param[out]
 * request_data_info - Data associated for the request
 *
 * @retval CMDC_API_STATUS_OK -    if Setting the sort parameters bag hanlde is successful.
 * @retval CMDC_API_STATUS_FAILED - if request handle is invalid. */

SYSTEM_STATUS CMDC_RCM_GetRequestInfo(CMDC_API_Request_Handle request_handle,
                                      CMDC_Request_Data_Instance **request_data_info);

/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 * 1) Destroys a created/performed/cancelled request.
 * 2) Releases all resources associted with the request_handle internally in CMDC.
 * 3) If the request is performed, but not cancelled yet:
 *   This API implicitly cancels the request and destroys the request
 * 4) request_handle and response_handle are independant / seperable entities.
 *   So, anyone can be freed - by not bothering about the other one.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC
 *
 *
 * @retval CMDC_API_STATUS_OK - if request is destroyed successfully.
 * @retval CMDC_API_STATUS_FAILED - if destroy is failed, because if the request is already destroyed
 *                                or if a request handle is invalid.
 */

SYSTEM_STATUS CMDC_RCM_Request_Destroy(CMDC_API_Request_Handle request_handle);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief Destroys request handles related to client handle
 *
 * @param[in]
 * clientHdl - client handle whose request handles need to be destroyed
 *
 * @retval CMDC_API_STATUS_OK - if request is destroyed successfully.
 * @retval CMDC_API_STATUS_FAILED - if destroy is failed, because if the request is already destroyed
 *                                or if a request handle is invalid.
 */

SYSTEM_STATUS CMDC_RCM_ClientRequestList_Destroy(CMDC_API_Client_Handle clientHdl);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Clones the request handle
 *
 * 1) Creates new request handle
 * 2) Copies all the filter, sort and configuration info from from the source request to destination request handle
 * 3) clones the systemlocators and systemstrings
 *
 * @param[in]
 * request_handle - Request which is already created and configured
 * @param[out]
 * cloned_request_handle - pointer to cloned request handle
 * @retval  CMDC_API_STATUS_OK   CMDC_RCM_Clone_Request() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_RCM_Clone_Request() failed
 */
SYSTEM_STATUS CMDC_RCM_Clone_Request(CMDC_API_Request_Handle request_handle,
                                     CMDC_API_Request_Handle *cloned_request_handle);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Execute the request with a random delay
 *
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC
 * @param[in]
 * randomPeriod - max delay of the request
 * @param[out]
 * executionTime - time of execution of the request
 * @retval  CMDC_API_STATUS_OK   CMDC_RCM_AddRequest_To_Delay_List() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_RCM_AddRequest_To_Delay_List() failed
 */
SYSTEM_STATUS CMDC_RCM_AddRequest_To_Delay_List(CMDC_API_Request_Handle request_handle,
                                                uint32_t randomPeriod,
                                                SYSTEMTIME_TIMEDATE *executionTime);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Gets number of values for a filter param for a particular the request handle
 *
 * @param[in]
 * request_handle - Request handle associated filter parameter
 * filter_param_id - filter parameter, whose value count to be retireved
 * @param[out]
 * numOfValues - Number of values associated with this filter
 * @retval  CMDC_API_STATUS_OK   CMDC_RCM_Get_NumberOfFilterParamValues() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_RCM_Get_NumberOfFilterParamValues() failed
 */
SYSTEM_STATUS CMDC_RCM_Get_NumberOfFilterParamValues(CMDC_API_Request_Handle request_handle,
                                                     CMDC_API_Filter_Params_t filter_param_id,
                                                     uint32_t *num_of_values);
/** @endcond */


SYSTEM_STATUS CMDC_RCM_Set_ExtndInternalError(CMDC_Request_Data_Instance *pReqInfo,
                                              SYSTEM_STATUS cmdcStatus);


SYSTEM_STATUS CMDC_RCM_Set_ExtndComunicationError(CMDC_Request_Data_Instance *pReqInfo,
                                                  SYSTEM_STATUS httpStatus);


SYSTEM_STATUS CMDC_RCM_Set_ExtndServerError(CMDC_Request_Data_Instance *pReqInfo,
                                            SYSTEM_STATUS httpStatus,
                                            uint32_t httpCode,
                                            CMDC_API_Error_Response_t *errPayload);


SYSTEM_STATUS CMDC_RCM_Free_ExtndErrorInfo(CMDC_API_Extended_Error_Response_t *errResp);


SYSTEM_STATUS CMDC_RCM_Get_ExtendedErrorInfo(CMDC_API_Request_Handle requestHndl,
                                             CMDC_API_Extended_Error_Response_t *extndErrInfo);


/** @cond PUBLIC_API */
/*!
 * @brief
 *  Gets all the values set for the filter param
 *
 * @param[in]
 * request_handle - Request handle associated filter parameter
 * filter_param_id - filter parameter, whose values to be retireved
 * uiIndex - indicates from which index the retrieval should start
 * num_of_values - number of values to be retrieved
 * @param[out]
 * values - pointer to array of values
 * @retval  CMDC_API_STATUS_OK   CMDC_RCM_Get_FilterParam() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_RCM_Get_FilterParam() failed
 */
SYSTEM_STATUS CMDC_RCM_Get_FilterParam(CMDC_API_Request_Handle request_handle,
                                       CMDC_API_Filter_Params_t filter_param_id,
                                       uint32_t uiIndex,
                                       uint32_t num_of_values,
                                       CMDC_API_Filter_Sort_Value_t *values);

/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Gets number of values for a filter param for a particular the request handle
 *
 * @param[in]
 * request_handle - Request handle associated sort parameter
 * sort_criteria - sort criteria, whose value count to be retireved
 * @param[out]
 * numOfValues - ponter to cloned request handle
 * @retval  CMDC_API_STATUS_OK   CMDC_RCM_Get_NumberSortParamValues() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_RCM_Get_NumberSortParamValues() failed
 */
SYSTEM_STATUS CMDC_RCM_Get_NumberOfSortParamValues(CMDC_API_Request_Handle request_handle,
                                                   CMDC_API_PB_Sort_Type_t sort_criteria,
                                                   uint32_t *num_of_values);
/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Gets all the values set for the sort parameter
 *
 * @param[in]
 * request_handle - Request handle associated filter parameter
 * sort_criteria - sort parameter, whose values to be retireved
 * uiIndex - indicates from which index the retrieval should start
 * num_of_values - number of values to be retrieved
 * @param[out]
 * sort_direction - sort direction is filled
 * values - pointer to array of values
 *
 * @retval  CMDC_API_STATUS_OK   CMDC_RCM_Get_SortParam() is successful
 * @retval  CMDC_API_STATUS_FAILED   CMDC_RCM_Get_SortParam() failed
 */
SYSTEM_STATUS CMDC_RCM_Get_SortParam(CMDC_API_Request_Handle request_handle,
                                     CMDC_API_PB_Sort_Type_t sort_criteria,
                                     uint32_t uiIndex,
                                     CMDC_API_PB_Direction_t *sort_direction,
                                     uint32_t num_of_values,
                                     CMDC_API_Filter_Sort_Value_t *values);

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Gets request data instance viz requesthandle
 *
 * @param[in]
 * request_handle - Request handle
 * @param[out]
 * lReqDataInstance
 * @retval  CMDC_API_STATUS_OK    successful
 * @retval  CMDC_API_STATUS_FAILED   failed
 */

SYSTEM_STATUS Cmdc_Rcm_GetRequestDataInstance(CMDC_API_Request_Handle request_handle,
                                              CMDC_Request_Data_Instance **lReqDataInstance);

SYSTEM_STATUS Cmdc_Rcm_GetRequestHandleByHttpHandle(HTTP_API_Handle_t *httpSessionHdl,
                                                          CMDC_API_Request_Handle *lReqHdl);
SYSTEM_STATUS Cmdc_Rcm_SetReqState(CMDC_API_Request_Handle request_handle,CMDC_STATE stateVariable);
SYSTEM_STATUS Cmdc_Rcm_GetReqState(CMDC_API_Request_Handle request_handle, CMDC_STATE *stateVariable);
SYSTEM_STATUS Cmdc_Rcm_getReqhttpSessionHdl(CMDC_API_Request_Handle request_handle, HTTP_API_Handle_t **phttpSessionHdl);
SYSTEM_STATUS Cmdc_Rcm_setReqhttpSessionHdl(CMDC_API_Request_Handle request_handle, const void *phttpSessionHdl);
SYSTEM_STATUS Cmdc_Rcm_ResetRequestHttpHandle(CMDC_API_Request_Handle request_handle, const HTTP_API_Handle_t *httpSessionHdl);


/** @endcond */

/** @cond PUBLIC_API */
/*!
 * @brief
 *  Removes a request from the delayed requests list
 *
 * @param[in]
 * request_handle - Request handle associated filter parameter
 *
 * @retval  CMDC_API_STATUS_OK   Request was found in the list and was removed.
 * @retval  CMDC_API_STATUS_FAILED   Request was not found in the list
 */

SYSTEM_STATUS CMDC_RCM_RemoveRequestFromDelayList(CMDC_API_Request_Handle request_handle);
/** @endcond */

void* Cmdc_DelayedRequestThread(void* args);

SYSTEM_STATUS CMDC_RCM_GetCommOptionHostHeaderValue(uint32_t numCommOptions,
                                                    const CMDC_API_Comm_Options_t *commOptions,
                                                    SYSTEMSTRING_Handle *value);

SYSTEM_STATUS CMDC_RCM_SetCommunicationParams(CMDC_API_Request_Handle request_handle,
                                              uint32_t num_options,
                                              const CMDC_API_Comm_Options_t *options);

/*! **************************************************************
* @brief
*  CMDC_API_ wrappers, these are specific to PB API's
******************************************************************/
SYSTEM_STATUS CMDC_Configure_Request(CMDC_API_Request_Handle request_handle,
                                     CMDC_API_Config_Parameter_Name_t configPropName,
                                     void * configPropValue);
SYSTEM_STATUS CMDC_Set_FilterParams(CMDC_API_Request_Handle request_handle,
                                    uint32_t num_filters,
                                    CMDC_API_Filter_Info_t *filter_info );
SYSTEM_STATUS CMDC_Set_SortParams(CMDC_API_Request_Handle request_handle,
                                  uint32_t num_sort_criteria,
                                  CMDC_API_Sort_Info_t *sort_info );
SYSTEM_STATUS CMDC_Clear_Filter(CMDC_API_Request_Handle request_handle,
                                uint32_t num_filters,
                                CMDC_API_Filter_Params_t *filter_params);
SYSTEM_STATUS CMDC_Clear_Sort(CMDC_API_Request_Handle request_handle,
                              uint32_t num_sort_criteria,
                              CMDC_API_PB_Sort_Type_t *sort_params);
SYSTEM_STATUS CMDC_Cancel_Request(CMDC_API_Request_Handle request_handle);
SYSTEM_STATUS CMDC_Destroy_Request(CMDC_API_Request_Handle request_handle);
#ifdef __cplusplus
}
#endif
/* @} */


#endif/* _CMDC_RCM_H */

