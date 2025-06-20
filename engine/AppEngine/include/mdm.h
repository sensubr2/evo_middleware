/*******************************************************************************
 *  Copyright (c) NDS Limited 2011-2012
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this code and related documentation together with
 *  any other associated intellectual property rights are vested in
 *  NDS Limited and may not be used except in accordance with the terms
 *  of the license that you have entered into with NDS Limited.
 *  Use of this material without an express license from NDS Limited
 *  shall be an infringement of copyright and any other intellectual
 *  property rights that may be incorporated with this material.
 ********************************************************************************
 *
 *  Project Name         : Rich Metadata
 *  Task/Module Name     : Rich Metadata
 *  File Name            : metadata.h
 *  Author               : Abhoy Goyal
 *  Originated           : 06-09-2011
 *
 *  Description          : AppEngine header file for rich metadata module.
 *
 *******************************************************************************/

#ifndef _METADATA_H_
#define _METADATA_H_

#ifdef FEATURE_HEP_BILL_ON_VIEW
#define MAX_VIEW_REPORT_BUFFER_SIZE (16)
#endif

/* RMD request events. */
typedef enum _MDM_EVENT
{
    MDM_EV_INVALID = 0,
    MDM_EV_REQUEST = 1
} MDM_EVENT;

typedef struct _REQUEST_INFO
{
    USHORT num_of_filters;
    ULONG num_sort_params;
    API_MDM_RETRIEVAL_TYPE request_type;
    API_MDM_FILTER_CONFIG_PARAMS *filter_params;
    API_MDM_SORT_CONFIG_PARAMS *sort_params;
} REQUEST_INFO;

typedef enum _MDM_MODULE_TAG
{
    MDM_MODULE_TAG_NATIVE,
    MDM_MODULE_TAG_DATARETRIEVER,
    MDM_MODULE_TAG_MAX
}MDM_MODULE_TAG;

/* Payload for Rich MetaData module self posted notifications. */
typedef struct _AP_PL_METADATA_EVENT
{
    MDM_EVENT event;

    union
    {
        API_MDM_NOTIFY_RESPONSE pl_md_resp;
    } data;
} AP_PL_METADATA_EVENT;

typedef void(*MetadataResponseCallbackHandler)(_in_ API_MDM_Request_Handle request_handle,
    _in_ UBYTE request_status, _in_ API_MDM_RETRIEVAL_TYPE request_type,
    _in_ API_MDM_ERROR_RESPONSE *error_response,
    _in_ API_MDM_Response_Handle response_handle);

/*****************************************************************************
*
* Function Name :   ENGAPIMDMCreateMetadataSet
* Description   :   Function to create the dataset handle for the property set
*                   provided by application.
* Parameters    :   API_MDM_METADATA_PROPERTIES *integer_property_array - integer property array.
*                   USHORT integer_param_len - integer property array length.
*                   UBYTE **string_property_array - string property array.
*                   USHORT string_property_len - string property array length.
*                   API_MDM_MetadataSet_Handle *dataset_handle - dataset handle.
*
* Returns       :   STATUS - OK if dataset handle creation is successful.
*                            ERROR if input parameters are invalid or creating the dataset
*                                  handle with MDM failed.
*
*****************************************************************************/
STATUS ENGAPIMDMCreateMetadataSet(_in_ API_MDM_METADATA_PROPERTIES *integer_property_array,
    _in_ USHORT integer_param_len, _in_ UBYTE **string_property_array,
    _in_ USHORT string_property_len, _out_ API_MDM_MetadataSet_Handle *dataset_handle);

/*****************************************************************************
*
* Function Name :   ENGAPIMDMDestroyMetaDataSet
* Description   :   Function to destroy the dataset handle when no more required
*                   by application.
* Parameters    :   API_MDM_MetadataSet_Handle dataset_handle - dataset handle
*                                                               that need to be
*                                                               destroyed.
*
* Returns       :   STATUS - OK if dataset handle destruction is successful.
*                            ERROR if input parameters are invalid or destroying
*                                  the dataset handle with MDM failed.
*
*****************************************************************************/
STATUS ENGAPIMDMDestroyMetaDataSet(_in_ API_MDM_MetadataSet_Handle dataset_handle);

/*****************************************************************************
*
* Function Name :   ENGAPIMDMCreateRequest
* Description   :   Function to create the request handle.
* Parameters    :   API_MDM_Request_Handle *request_handle - request handle.
*
* Returns       :   STATUS - OK if request handle creation is successful.
*                            ERROR if creating the request handle with MDM failed.
*
*****************************************************************************/
STATUS ENGAPIMDMCreateRequest(_in_out_ API_MDM_Request_Handle *request_handle);

/*****************************************************************************
*
* Function Name :   ENGAPIMDMConfigureRequest
* Description   :   Function to configure the request.
* Parameters    :   API_MDM_Request_Handle request_handle - request handle.
*                   ULONG request_type - Request type i.e. whether this request
*                                        is for Content Detail or Offer list etc.
*                   API_MDM_MetadataSet_Handle dataset_handle - Dataset Handle
*                                                               holding the property
*                                                               Identifiers required
*                                                               by application.
                    MDM_MODULE_TAG : - module tag -This information is associated with 
                                                   user tag value to identify the metadata requester while receiving
                                                   the responses, if more than one requests initiated from different module.
*
* Returns       :   STATUS - OK if configuring request is successful.
*                            ERROR if configuring request with MDM failed.
*
*****************************************************************************/
STATUS ENGAPIMDMConfigureRequest(MDM_MODULE_TAG module_tag,
    _in_ API_MDM_Request_Handle request_handle, _in_ ULONG request_type,
    _in_ API_MDM_MetadataSet_Handle dataset_handle);

/*****************************************************************************
*
* Function Name :   ENGAPIMDMPerformRequest
* Description   :   Function to perform the request with the creviously created
*                   request handle and dataset handle.
* Parameters    :   REQUEST_INFO *request_info - input structure holding the
*                                                filter parameters.
*                   ULONG request_handle - request handle.
*
* Returns       :   STATUS - OK if operation is successful.
*                            ERROR if input parameters are invalid or performing
*                                  the request with MDM failed.
*
*****************************************************************************/
STATUS ENGAPIMDMPerformRequest(_in_ REQUEST_INFO *request_info,
    _in_ ULONG request_handle);

/*****************************************************************************
*
* Function Name :   ENGAPIMDMCancelRequest
* Description   :   Function to cancel the request with the previously created
*                   with request handle and dataset handle.
* Parameters    :   ULONG request_handle - request handle.
*
* Returns       :   STATUS - OK if operation is successful.
*                            ERROR if cancelling the request with MDM failed.
*
*****************************************************************************/
STATUS ENGAPIMDMCancelRequest(_in_ ULONG request_handle);

/*****************************************************************************
*
* Function Name :   ENGAPIMDMDestroyRequest
* Description   :   Function to destroy the request which was previously created
*                   with request handle and dataset handle.
* Parameters    :   ULONG request_handle - request handle.
*
* Returns       :   STATUS - OK if operation is successful.
*                            ERROR if destroying the request with MDM failed.
*
*****************************************************************************/
STATUS ENGAPIMDMDestroyRequest(_in_ ULONG request_handle);

/*****************************************************************************
*
* Function Name :   ENGAPIMDMGetListSize
* Description   :   Function to get the list size for the passed property type.
* Parameters    :   ULONG object_handle - object handle.
*                   ULONG property_type - Property ttype for which to retrieve
*                                         the list size.
*                   ULONG request_type - Request Type i.e. CONTENT_DETAIL or
*                                        CLASSIFICATION_DETAIL etc.
*                   ULONG *list_size - Output pointer where the list size will
*                                      be filled.
*
* Returns       :   STATUS - OK if operation is successful.
*                            ERROR if operation is un-successful.
*
*****************************************************************************/
STATUS ENGAPIMDMGetListSize(_in_ ULONG object_handle, _in_ ULONG property_type,
    _in_ ULONG request_type, _in_out_ ULONG *list_size);

/*****************************************************************************
*
* Function Name :   ENGAPIMDMGetDataSetHandles
* Description   :   Function to get the list object handles.
* Parameters    :   API_MDM_Object_Handle parent_handle - parent handle.
*                   ULONG requested_size - Number of handles requested.
*                   ULONG property_type - Property for which the handles array
*                                         is requested.
*                   ULONG request_type - Request Type i.e. CONTENT_DETAIL or
*                                        CLASSIFICATION_DETAIL etc.
*                   ULONG start_index - Index from which to retrieve the handles.
*                   API_MDM_Object_Handle *data_handle_array - Pointer to the array,
*                                                              where the handles will
*                                                              be filled.
*
* Returns       :   STATUS - OK if operation is successful.
*                            ERROR if operation is un-successful.
*
*****************************************************************************/
STATUS ENGAPIMDMGetDataSetHandles(_in_ API_MDM_Object_Handle parent_handle,
    _in_ ULONG requested_size, _in_ ULONG property_type, _in_ ULONG request_type,
    _in_ ULONG start_index, _in_out_ API_MDM_Object_Handle *data_handle_array);

/*****************************************************************************
*
* Function Name :   ENGAPIMDMDestroyResponse
* Description   :   Function to destroy the response memory which was got as a
*                   result of response to the previous perform request call.
* Parameters    :   ULONG response_handle - response handle.
*
* Returns       :   STATUS - OK if operation is successful.
*                            ERROR if cancelling the request with MDM failed.
*
*****************************************************************************/
STATUS ENGAPIMDMDestroyResponse(_in_ ULONG response_handle);

/*****************************************************************************
*
* Function Name :   ENGAPIMDMRetrieveMetadata
* Description   :   Function to start the Global Search operation.
* Parameters    :   API_MDM_Object_Handle *object_handle - Pointer to list of Object
*                                                          handle
*                   ULONG start_index - Start index from where to retrieve the
*                                       metadata for.
*                   ULONG num_of_data - Number of metadata to be retrieved at one
*                                       shot starting from the index specified above.
*                   API_MDM_DATA *req_metadata - output memory where the data will
*                                                be filled by MDM.
*
* Returns       :   STATUS - OK if retrieval of metadata is successful.
*                            ERROR if input parameters are invalid or retrieval is
*                                  failed with MDM.
*
*****************************************************************************/
STATUS ENGAPIMDMRetrieveMetadata(_in_ API_MDM_Object_Handle *object_handle,
        _in_ ULONG start_index, _in_ ULONG num_of_data, _in_out_ API_MDM_DATA *req_metadata);

/*****************************************************************************
*
* Function Name :   ENGAPIMDMRetrieveMetadataByName
* Description   :   Function to start the Global Search operation.
* Parameters    :   API_MDM_Object_Handle object_handle - Object handle
*                   UBYTE *property_name - Property name as per the schema type.
*                   USHORT property_data_type - Property data type for which the metadata
*                                          need to be retrieved for.
*                   API_MDM_DATA *metadata - output memory where the data will be filled.
*
* Returns       :   STATUS - OK if retrieval of metadata is successful.
*                            ERROR if input parameters are invalid or retrieval is
*                                  failed with MDM.
*
*****************************************************************************/
STATUS ENGAPIMDMRetrieveMetadataByName(_in_ API_MDM_Object_Handle object_handle,
    _in_ UBYTE *property_name, _in_ ULONG property_data_type,
    _in_out_ API_MDM_DATA *metadata);

/*****************************************************************************
*
* Function Name :   ENGAPIMDMRegisterResponseListener
* Description   :   Register a Metadata Response handler for recieving the
*                   Metadata response status events. Application will be notified
*                   of Metadata query status events only if this is registered.
* Parameters    :   MetadataResponseCallbackHandler handler - Metadata response Handler
*
* Returns       :   void.
*
*****************************************************************************/
void ENGAPIMDMRegisterResponseListener(_in_ MDM_MODULE_TAG module_tag,
                                    _in_ MetadataResponseCallbackHandler handler);

/*****************************************************************************
*
* Function Name :   ENGAPIMDMRequestCacheInfo
* Description   :   Function to request the metadata for the content indicated 
*                   as part of input cache request info. 
* Parameters    :   [OUT] API_MDM_Request_Handle *req_handle - request handle.
*                   [IN/OUT] API_MDM_CACHE_REQUEST_INFO* req_info - Cache Request informations.
*
* Returns       :   STATUS - MDM_STATUS_OK if request is successful.
*                            MDM_STATUS_INVALID_PARAMETER if invalid input.
*                            MDM_STATUS_NOT_OK if error while requesting with MDM.
*****************************************************************************/
STATUS ENGAPIMDMRequestCacheInfo(_out_ API_MDM_Request_Handle* req_handle, 
    _in_out_ API_MDM_CACHE_REQUEST_INFO* req_info);

/*****************************************************************************
*
* Function Name :   ENGAPIMDMRetrieveCacheInfo
* Description   :   Function to retrieve the Metadata synchronously from the 
*                   cached database.
* Parameters    :   [IN] API_MDM_Request_Handle req_handle - Request Handle
*                   [IN] ULONG start_index - Start index from where to retrieve the
*                                       metadata for.
*                   [IN/OUT] ULONG *num_of_data - Number of metadata to be retrieved at one
*                                       shot starting from the index specified above.
*                   [IN/OUT] API_MDM_DATA *req_metadata - output memory where the data will
*                                                be filled by MDM.
*
* Returns       :   STATUS - MDM_STATUS_OK if retrieval of metadata is successful.
*                            MDM_STATUS_INVALID_PARAMETER if invalid input.
*                            MDM_STATUS_NOT_OK if retrieval is
*                                  failed with MDM.
*
*****************************************************************************/
STATUS ENGAPIMDMRetrieveCacheInfo(_in_ API_MDM_Request_Handle req_handle,
        _in_ ULONG start_index, _in_out_ ULONG* num_of_data, 
        _in_out_ API_MDM_DATA *req_metadata);

/*****************************************************************************
*
* Function Name :   ENGAPIMDMDestroyCacheRequest
* Description   :   Function to destroy the request memory which was got as a
*                   result of ENGAPIMDMRequestCacheInfo().
* Parameters    :   [IN] API_MDM_Request_Handle req_handle - Request handle.
*
* Returns       :   STATUS - MDM_STATUS_OK if operation is successful.
*                            MDM_STATUS_INVALID_PARAMETER if invalid input.
*                            MDM_STATUS_NOT_OK if destroying the request with MDM failed.
*
*****************************************************************************/
STATUS ENGAPIMDMDestroyCacheRequest(_in_ API_MDM_Request_Handle req_handle);

/*****************************************************************************
*
* Function Name :   MDM_InitGlobals
* Description   :   Initialize all the global vairables of the module.
*
* Parameters    :   None
* Returns       :   void
*
*****************************************************************************/
void MDM_InitGlobals(void);

/*****************************************************************************
*
* Function Name :   MDM_Init
* Description   :   Initialize all the MDM module.
*
* Parameters    :   None
* Returns       :   void
*
*****************************************************************************/
void MDM_Init(void);

/*****************************************************************************
*
* Function Name :   MDM_Handler
* Description   :   Handler EPGE Self-posted notifications in RMD module.
*
* Parameters    :   ULONG event - Notification event to be handled
*                   void *payload - pointer for self-posted payload structure
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS MDM_Handler(_in_ ULONG event, _in_ void* payload);

#ifdef FEATURE_DEBUG_DIAGNOSTICS
/*****************************************************************************
*
* Function Name :   ENGAPIMDMGetDiagnosticInfo
* Description   :   Gets the MDM diagnostic information.
*
* Parameters    :   _in_ ULONG featureId,
*                   _out_ UBYTE * diaginfo_buffer,
*                   _in_ USHORT buffer_size
*
* Returns       :   STATUS
*
*****************************************************************************/
STATUS ENGAPIMDMGetDiagnosticInfo(_in_ ULONG feature_id, 
                            _out_ UBYTE * diaginfo_buffer, _in_ USHORT buffer_size);
#endif
#ifdef FEATURE_SYSTEM_HEALTH_REPORT
STATUS ENGAPIMDMSystemReportCreateURL(_in_ APP_SYS_REPORT_PARAMS *params,
                                      _out_ ULONG *request_id,
                                      _out_ UBYTE **url);
#endif /* FEATURE_SYSTEM_HEALTH_REPORT */
#endif /* _METADATA_H_ */

