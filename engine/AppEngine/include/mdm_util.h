/*******************************************************************************
 *  Copyright (c) NDS Limited 2012-2013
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
 *  Project Name         : AppEngine
 *  Task/Module Name  : Metadata
 *  File Name               : mdm_util.h
 *  Author                   : Kartikay Singh
 *  Originated             : 08.12.2012
 *  Description            :  Contains util function declarations needed for MDM util module.
 *******************************************************************************/

#ifndef _MDM_UTIL_H_
#define _MDM_UTIL_H_

/***********************************************************************
*
* Function Name     : ENGAPIMdmUtilSetStringFilterParams
* Description          : Function to set the string filter parameters.
* Parameters          : _IN_ string - UBYTE pointer to string to be set.
*                          : _IN_OUT_ filter_param - pointer to API_MDM_FILTER_CONFIG_PARAMS.
*
* Returns               : STATUS -
                              OK if setting filter param request is successful.
*                            ERROR if input parameters are invalid or creation of DR request gets failed.
*
*****************************************************************************/
STATUS ENGAPIMdmUtilSetStringFilterParams(_in_ UBYTE *string ,
    _in_out_ API_MDM_FILTER_CONFIG_PARAMS *filter_param);

/***********************************************************************
*
* Function Name     : ENGAPIMdmUtilSetLongFilterParams
* Description          : Function to set the Long data type filter parameters.
* Parameters          : _IN_ request - pointer to DR_REQUEST
*                          : _IN_OUT_ filter_param - pointer to API_MDM_FILTER_CONFIG_PARAMS.
*
* Returns               :  STATUS -
                              OK if setting filter param request is successful.
*                            ERROR if input parameters are invalid or creation of DR request gets failed.
*****************************************************************************/
STATUS ENGAPIMdmUtilSetLongFilterParams(_in_ uint32_t *req_filter ,
    _in_out_ API_MDM_FILTER_CONFIG_PARAMS *filter_param);

/***********************************************************************
*
* Function Name     : ENGAPIMdmUtilGetBasePropertyType
* Description          : Function to get the base property type based on the given request type.
* Parameters          : _IN_ requestType -MDM retrieval type
*
* Returns               : ULONG - base property type
*
*****************************************************************************/
ULONG ENGAPIMdmUtilGetBasePropertyType(_in_ ULONG request_type);

/***********************************************************************
*
* Function Name     : ENGAPIMdmUtilIsListProperty
* Description          : Function to check whether property being fetched is list property or not.
* Parameters          : _IN_ propertyType -MDM property type
*
* Returns               : BOOLEAN - TRUE if list property.
*
*****************************************************************************/
BOOLEAN ENGAPIMdmUtilIsListProperty(_in_ ULONG property_type);

/***********************************************************************
*
* Function Name     : ENGAPIMdmUtilMapPropertyTypeToReqType
* Description          : Function to get the retrieval type based on property type.
* Parameters          : _IN_ propertyType -MDM property type
*
* Returns               : API_MDM_RETRIEVAL_TYPE - MDM retrieval type
*
*****************************************************************************/
API_MDM_RETRIEVAL_TYPE ENGAPIMdmUtilMapPropertyTypeToReqType
    (_in_ API_MDM_METADATA_PROPERTIES property);

/***********************************************************************
*
* Function Name     : ENGAPIMdmUtilSetFilterData
* Description          : Function to set the filter data before performing MDM request.
* Parameters          :  _IN_ filter_data - void pointer to filter data.
*                          : _IN_OUT_ filter_param - pointer to API_MDM_FILTER_CONFIG_PARAMS.
*
* Returns               : STATUS -
                              OK if request of setting filter param is successful.
*                            ERROR if input parameters are invalid or request of setting filter param gets failed.
*
*****************************************************************************/
STATUS ENGAPIMdmUtilSetFilterData(_in_ void *filter_data ,
    _in_out_ API_MDM_FILTER_CONFIG_PARAMS *filter_param);

/***********************************************************************
*
* Function Name     : ENGAPIMdmUtilMapIPContentType
* Description          : Function to map mdm PDL content tpe to EVENT_CONTENT_TYPE types.
* Parameters          :  _IN_ mdm_content_type - mdm content type.
*
* Returns               : EVENT_CONTENT_TYPE.
*
*****************************************************************************/
EVENT_CONTENT_TYPE ENGAPIMdmUtilMapIPContentType(_in_ ULONG mdm_content_type);

/***********************************************************************
*
* Function Name     : ENGAPIMdmUtilFreeMetadataResource
* Description          : Function to free metadata resources which were being allocated while creating
                              the property data.
* Parameters          :  _IN_ data_list - pointer to the API_MDM_DATA.
*                          : _IN_ num_of_dataset - number of API_MDM_DATA informations.
                            :_IN_. num_of_entry_per_dataset - number of entries per API_MDM_DATA info.
* Returns               :  void
*
*****************************************************************************/
void ENGAPIMdmUtilFreeMetadataResource(_in_ API_MDM_DATA *data_list,
    _in_ ULONG num_of_dataset, _in_ ULONG num_of_entry_per_dataset, _in_ ULONG property_type);

/***********************************************************************
*
* Function Name     : ENGAPIMdmUtilAllocateMetadataResource
* Description          : Function to allocate and initialize the memory for the mdm properties
                             API_MDM_METADATA_PROPERTIES.

* Parameters          : _IN_ property_type -mdm property type
*                          : _IN_OUT_ request_data - mdm data pointer for which memory is allocated based
                                            on property type passed.
* Returns               : STATUS -
                              OK if request of request is successful.
*                            ERROR if request is not successful.
*
*****************************************************************************/
STATUS ENGAPIMdmUtilAllocateMetadataResource(_in_ API_MDM_METADATA_PROPERTIES property_type,
    _in_out_ API_MDM_DATA *request_data);

/***********************************************************************
*
* Function Name     : ENGAPIMdmUtilFreeFilterParams
* Description          : Function to free the allocated memory for filter parameters which were allocated
                              at the time of performing the request.

* Parameters          : _IN_ req_info -pointer to REQUEST_INFO.
*
* Returns               : void.
*
*****************************************************************************/
void ENGAPIMdmUtilFreeFilterParams(_in_ REQUEST_INFO *req_info);

/***********************************************************************
*
* Function Name     : ENGAPIMDMUtilGetResourceForListProp
* Description          : Function to allocate and initialize the memory for the mdm list properties
*
* Parameters          : _IN_ property_type -mdm property type
*                          : _IN_ num_of_data_set : number of API_MDM_DATA buffers.
*                          : _IN_ num_of_entry_per_data_set : number of list buffers per API_MDM_DATA.
*
*                          : _OUT_ data_list - pointer to API_MDM_DATA output buffer.
* Returns               : STATUS -
                              OK if request of request is successful.
*                            ERROR if request is not successful.
*
*****************************************************************************/
STATUS
ENGAPIMDMUtilGetResourceForListProp(_in_ API_MDM_METADATA_PROPERTIES mdm_property,
                                                 _in_ ULONG num_of_data_set,
                                                 _in_ ULONG num_of_entry_per_data_set,
                                                 _out_ API_MDM_DATA *data_list);

/***********************************************************************
*
* Function Name     : ENGAPIMdmUtilGetListPropInfo
* Description          : Function to get information of mdm list properties.
*
* Parameters          : _IN_ property_type -mdm property type
*                          : _IN_ list_size : size of list returned from mdm request.
*                          : _OUT_ num_of_data_set : number of API_MDM_DATA buffers.
*                          : _OUT_ num_of_entry_per_data_set :number of list buffers per API_MDM_DATA.
*                          : _OUT_ is_handle_fetch_required - This informs whether given property required
                                                                             stiil requires to fetch dataset handles for it or not.
*
* Returns               .void
*****************************************************************************/
void ENGAPIMdmUtilGetListPropInfo( _in_ API_MDM_METADATA_PROPERTIES mdm_property,
                                            _in_ ULONG list_size,
                                            _out_ ULONG *num_of_data_set,
                                            _out_ ULONG *num_of_entry_per_data_set,
                                            _out_ BOOLEAN *is_handle_fetch_required);

/***********************************************************************
*
* Function Name     : ENGAPIMdmUtilSetSystemStringFilterParams
* Description          : Function to set the system string filter parameters.
*
* Parameters          : _IN_string - UBYTE pointer to string to be set.
*                          : _IN_OUT_ filter_param - pointer to API_MDM_FILTER_CONFIG_PARAMS.
*                          : 
* Returns               : STATUS -
*                           OK if setting filter param request is successful.
*                            ERROR if input parameters are invalid or if handle is not got from a String
*
*
*****************************************************************************/
STATUS ENGAPIMdmUtilSetSystemStringFilterParams(_in_ UBYTE*string_data,
    _in_out_ API_MDM_FILTER_CONFIG_PARAMS *filter_param);

/***********************************************************************
*
* Function Name     : ENGAPIMdmUtilSetSystemLangFilterParams
* Description          : Function to set the system lang filter parameters.
*
* Parameters          : _IN_string - UBYTE pointer to string to be set.
*                          : _IN_OUT_ filter_param - pointer to API_MDM_FILTER_CONFIG_PARAMS.
*                          : 
* Returns               : STATUS -
*                           OK if setting filter param request is successful.
*                            ERROR if input parameters are invalid or if handle is not got from a String
*
*
*****************************************************************************/
STATUS ENGAPIMdmUtilSetSystemLangFilterParams(_in_ UBYTE*string_data,
    _in_out_ API_MDM_FILTER_CONFIG_PARAMS *filter_param);
#endif /* MDM_UTIL_H */

