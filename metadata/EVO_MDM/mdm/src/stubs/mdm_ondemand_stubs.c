/*!******************************************************************************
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
*  Project Name         : MDM
*  Task/Module Name     : Stubs for the functions & variables of On Demand API.
*  File Name            : mdm_ondemand_stubs.c
*  Author               : Mahind PG
*  Originated           :
*
*  Description          : Stubs for the functions & variables of On Demand API.
*
*******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830*/
/* ANSI Includes */
#include <string.h>
#include <stdbool.h>
#include <nds/xstd.h>

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "memman_api.h"
#include "diag_log.h"

/* MDM API Includes */
#include "apimdm.h"

/* MDM Internal Includes */
#include "mdm_internal.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830*/


/******************************************************************************
 *  Function Name : MDM_RMD_OndemandAgentInit
 *****************************************************************************/
 /*!
 *  \brief            Initialising the ON Deamnd Agents
 *
 *  \param[in]        feature_enabled_mask - feature_enabled_mask.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre              MDM is initialised
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_RMD_OndemandAgentInit(uint32_t feature_enabled_mask)
{
    return (MDM_INT_STATUS_NOT_OK);
}


/******************************************************************************
 *  Function Name : APIMdmRegisterClientInfo
 *****************************************************************************/
 /*!
 *  \brief            This API is used to register the client information by the
 *                    caller with MDM
 *
 *  \param[in]        stb_id        -  STB serial ID
 *  \param[in]        household_id  -  unique identifier for a customer
 *  \param[in]        profile_id    -  unique identifier for a customer's user
 *                                     profile.
 *
 *  \return           Returns the status of the request as API_MDM_STATUS.
 *                    Possible values are
 *                    API_MDM_STATUS_OK - Request executed successfully.
 *                    API_MDM_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre              MDM is initialised
 *
 *  \post             The client information is registerd with MDM
 *
 *****************************************************************************/
API_MDM_STATUS APIMdmRegisterClientInfo(API_MDM_CLIENT_INFO client_info)
{
    return (API_MDM_STATUS_NOT_OK);
}

/******************************************************************************
 *  Function Name : APIMdmCreateMetaDataSet
 *****************************************************************************/
 /*!
 *  \brief            This API creates a set of metadata properties provided by
 *                    application. As per the caller requirement, the caller can
 *                    ask for any number of metadata properties as defined in the
 *                    property list. The metadata property can also be a string,
 *                    provided the caller knows the schema and property name
 *                    required. Also a mix of enums and strings are also possible.
 *                    Each metadata in this set can be specified by providing the
 *                    id specified in API_MDM_METADATA_PROPERTIES.
 *                    If any new property is added which is not a part of
 *                    API_MDM_METADATA_PROPERTIES, the same API can be used to
 *                    create the dataset in the format of: "BASE_OBJECT_AME:PROPERTY_NAME"
 *                    and limited to API_MDM_MAX_STRING_LEN
 *                    The function returns the Metadata handle, which is the handle
 *                    to the data set created.
 *                    This API is the entry point to metadata request and retrieval
 *                    for known properties.
 *                    All clients of MDM need to create a data set handle before
 *                    proceeding to call any other APIs for the known properties.
 *                    This metadata handle is used to configure the metadata,
 *                    set the filter requirements and the sort requirements for
 *                    the dataset created by the caller
 *                    This API call is not required in cases of caller using
 *                    only "NAMES" of schema. In such cases caller can use the
 *                    APIMdmConfigureRequest for configuring the request.
 *
 *  \param[in]        num_of_items                 -  Number Of Items in the Metadata List
 *  \param[in]        p_metadata_list              -  List Of Defined Properties
 *  \param[in]        num_strings                  -  Num Of strings
 *  \param[in]        p_metadata_property_name     -  String Property OR any new property
 *  \param[out]       p_metadata_handle            -  Handle To the Metadata Set Created
 *
 *  \return           Returns the status of the request as API_MDM_STATUS.
 *                    Possible values are
 *                    API_MDM_STATUS_OK - Request executed successfully.
 *                    API_MDM_STATUS_NOT_OK - Unknown error occurred.
 *                    API_MDM_STATUS_INVALID_PARAMETER - Invalid parameter
 *                    API_MDM_STATUS_NOT_INITIALISED - MDM is not initialised
 *
 *  \pre              MDM is initialised
 *
 *  \post             The dataset is created
 *
 *****************************************************************************/
API_MDM_STATUS APIMdmCreateMetaDataSet(
                                        uint32_t                     num_of_items,
                                        API_MDM_METADATA_PROPERTIES  *p_metadata_list,
                                        uint32_t                     num_strings,
                                        uint8_t                      **p_metadata_property_name,
                                        API_MDM_MetadataSet_Handle   *p_metadata_handle)
{
    return (API_MDM_STATUS_NOT_OK);
}


/******************************************************************************
 *  Function Name : APIMdmDestroyMetaDataSet
 *****************************************************************************/
 /*!
 *  \brief            This API destroys a set of metadata provided by caller.
 *                    Before calling this API, it is assumed that the metadata handle
 *                    is already created. Destroying the dataset handle, will release
 *                    all the memory used and associated with the dataset.
 *                    Also after this call is success, the dataset handle is invalid,
 *                    and should not be used for any further calls.
 *                    Every APIMdmCreateMetaDataSet() API call should have a corresponding
 *                    APIMdmDestroyMetaDataSet() to avoid memory loss.
 *
 *  \param[in]        metadata_handle  -  Handle To the Metadata Set that has to be destroyed
 *
 *  \return           Returns the status of the request as API_MDM_STATUS.
 *                    Possible values are
 *                    API_MDM_STATUS_OK - Request executed successfully.
 *                    API_MDM_STATUS_NOT_OK - Unknown error occurred.
 *                    API_MDM_STATUS_NOT_INITIALISED - MDM is not initialised
 *                    API_MDM_STATUS_INVALID_PARAMETER - Invalid parameter
 *
 *  \pre              MDM is initialised and the dataset is created
 *
 *  \post             The dataset registered for the metadat_handle will be cleared
 *
 *****************************************************************************/
API_MDM_STATUS APIMdmDestroyMetaDataSet(API_MDM_MetadataSet_Handle metadata_handle)
{
    return (API_MDM_STATUS_NOT_OK);
}



/******************************************************************************
 *  Function Name : APIMdmCreateRequest
 *****************************************************************************/
 /*!
 *  \brief            This API returns a unique request handle.
 *                    This is the step 1 procedure for sending a request to the server.
 *                    This request handle should be maintained by the caller for
 *                    subsequent request related operations
 *
 *  \param[out]       p_request_handle  -  Request Handle
 *
 *  \return           Returns the status of the request as API_MDM_STATUS.
 *                    Possible values are
 *                    API_MDM_STATUS_OK - Request executed successfully.
 *                    API_MDM_STATUS_NOT_OK - Unknown error occurred.
 *                    API_MDM_STATUS_NOT_INITIALISED - MDM is not initialised
 *                    API_MDM_STATUS_INVALID_PARAMETER - Invalid parameter
 *
 *  \pre              The dataset is created
 *
 *  \post             The caller associates the unique request_handle with the
 *                    dataset created
 *
 *****************************************************************************/
API_MDM_STATUS APIMdmCreateRequest(API_MDM_Request_Handle *p_request_handle)
{
    return (API_MDM_STATUS_NOT_OK);
}


/******************************************************************************
 *  Function Name : APIMdmConfigureRequest
 *****************************************************************************/
 /*!
 *  \brief            This API is used to configure the request that is to be
 *                    placed for each metadata handle/ dataset id for the specified
 *                    request handle . Here the caller is required to mention the
 *                    type of retrieval and register the response callback.
 *                    An already created request handle can be re-configured with
 *                    new config params, if required.
 *
 *  \param[in]       request_handle  -  Request Handle To the Metadata Set that
 *                                      is already created
 *  \param[in]       p_config_params  -   Configuration details based on the type
 *
 *  \return           Returns the status of the request as API_MDM_STATUS.
 *                    Possible values are
 *                    API_MDM_STATUS_OK - Request executed successfully.
 *                    API_MDM_STATUS_NOT_OK - Unknown error occurred.
 *                    API_MDM_STATUS_NOT_INITIALISED - MDM is not initialised
 *                    API_MDM_STATUS_INVALID_PARAMETER - Invalid parameter
 *
 *  \pre              The dataset is created and request handle i s associated with the same
 *
 *  \post             The configuration for the dataset is complete
 *
 *****************************************************************************/
API_MDM_STATUS APIMdmConfigureRequest(
                                    API_MDM_Request_Handle              request_handle,
                                    API_MDM_REQUEST_CONFIG_PARAMS_INFO  *p_config_params)
{
    return (API_MDM_STATUS_NOT_OK);
}


/******************************************************************************
 *  Function Name : APIMdmConfigureFilterParams
 *****************************************************************************/
 /*!
 *  \brief            This API is used to set and clear the filter params of the
 *                    request that is to be placed for the dataset configured.
 *                    Both setting and resetting of the filter parameters is done
 *                    using this API by making use of API_MDM_SET_TYPE in API_MDM_FILTER_CONFIG_PARAMS.
 *                    While setting the filter params, if the filter was already
  *                   configured for the request_handle with filter_type & value
 *                    and the same filter type is given again in the next API call,
 *                    the value will be overwritten with the given latest value.
 *                    While setting the filter params, if the filter was already
 *                    configured for the request_handle with filter_type & value
 *                    and a different filter type is given again in the next API call,
 *                    the new filter type will be appended to the already existing one.
 *                    For resetting, if the num_filters is 0,
 *                    all the filters associated with the request_handle are cleared.
 *                    Otherwise based on the num_filters and the filter type;
 *                    the filters associated with the request_handle are cleared.
 *
 *  \param[in]       request_handle    -  Request Handle To the Metadata Set that
 *                                      is already created
 *  \param[in]       num_filters       -  number of filters to be configured
 *  \param[in]       p_filter_params   -  filter parameters for configuration
 *
 *  \return           Returns the status of the request as API_MDM_STATUS.
 *                    Possible values are
 *                    API_MDM_STATUS_OK - Request executed successfully.
 *                    API_MDM_STATUS_NOT_OK - Unknown error occurred.
 *                    API_MDM_STATUS_NOT_INITIALISED - MDM is not initialised
 *                    API_MDM_STATUS_INVALID_PARAMETER - Invalid parameter
 *
 *  \pre              The dataset is created and request handle i s associated with the same
 *
 *  \post             The filter configuration for the dataset created is complete.
 *                    The request is now ready to be sent to the Server to get the response
 *
 *****************************************************************************/
API_MDM_STATUS APIMdmConfigureFilterParams(
                                        API_MDM_Request_Handle       request_handle,
                                        uint32_t                     num_filters,
                                        API_MDM_FILTER_CONFIG_PARAMS *p_filter_params)
{
    return (API_MDM_STATUS_NOT_OK);
}


/******************************************************************************
 *  Function Name : APIMdmConfigureSortParams
 *****************************************************************************/
 /*!
 *  \brief            This API is used to set and clear the sort params of the
 *                    request that is to be placed for the dataset configured.
 *                    Both setting and resetting of the sort parameters is done
 *                    using this API by making use of API_MDM_SET_TYPE in API_MDM_FILTER_CONFIG_PARAMS.
 *                    While setting the filter params, if the request_handle already holds the
 *                    filter_type & value and the same filter type is given again in the next API call
 *                    it'll be overwritten with the given latest value.
 *                    While setting the filter params, if the filter was already configured for the
 *                    request_handle with filter_type & value and a different filter type is given
 *                    again in the next API call, the new filter type will be appended to the already existing one
 *
 *                    While Clearing, if num_filters = 0, then all the filters associated with the request_handle
 *                    are deleted. Otherwise based on the num_filters and the filter type, the filters
 *                    associated with the request_handle are cleared
 *
 *  \param[in]       request_handle    -  Request Handle To the Metadata Set that
 *                                      is already created
 *  \param[in]       num_sort_params   -  number of sort params to be configured
 *  \param[in]       p_sort_params     -  sort parameters for configuration
 *
 *  \return           Returns the status of the request as API_MDM_STATUS.
 *                    Possible values are
 *                    API_MDM_STATUS_OK - Request executed successfully.
 *                    API_MDM_STATUS_NOT_OK - Unknown error occurred.
 *                    API_MDM_STATUS_NOT_INITIALISED - MDM is not initialised
 *                    API_MDM_STATUS_INVALID_PARAMETER - Invalid parameter
 *
 *  \pre              The dataset is created and request handle i s associated with the same
 *
 *  \post             The sort configuration for the dataset is complete.
 *                    The request is now ready to be sent to the Server to get the response
 *
 *****************************************************************************/
API_MDM_STATUS APIMdmConfigureSortParams(
                                        API_MDM_Request_Handle     request_handle,
                                        uint32_t                   num_sort_params,
                                        API_MDM_SORT_CONFIG_PARAMS *p_sort_params)
{
    return (API_MDM_STATUS_NOT_OK);
}


/******************************************************************************
 *  Function Name : APIMdmPerformRequest
 *****************************************************************************/
 /*!
 *  \brief            This API initiates the data acquisition for the data set
 *                    created and configured to the server.
 *                    Only if this API is invocated, the actual data acquisition is started.
 *
 *  \param[in]       request_handle  -  Request Handle To the Metadata Set that
 *                                      is already created
 *
 *  \return           Returns the status of the request as API_MDM_STATUS.
 *                    Possible values are
 *                    API_MDM_STATUS_OK - Request executed successfully.
 *                    API_MDM_STATUS_NOT_OK - Unknown error occurred.
 *                    API_MDM_STATUS_NOT_INITIALISED - MDM is not initialised
 *                    API_MDM_STATUS_INVALID_PARAMETER - Invalid parameter
 *
 *  \pre              The dataset is created and and configured appropriately
 *
 *
 *  \post             The data for the request dataset will be retrieved from the server
 *
 *****************************************************************************/
API_MDM_STATUS APIMdmPerformRequest(API_MDM_Request_Handle request_handle)
{
    return (API_MDM_STATUS_NOT_OK);
}


/******************************************************************************
 *  Function Name : APIMdmCancelRequest
 *****************************************************************************/
 /*!
 *  \brief            This API cancels the data acquisition initiated already.
 *                    Also, this has to be called before response callback is initiated from MDM.
 *                    After cancelling the request, the request handle will be retained with the MDM,
 *                    so that the caller can initiate the request later.
 *                    If the cancel request is made after the response, the API will fail.
 *                    But the caller can still use the response for further querying if required.
 *                    And it is caller's responsibility to clear the response once not required.

 *
 *  \param[in]       request_handle  -  Request Handle To the Metadata Set that
 *                                      is already created
 *
 *  \return           Returns the status of the request as API_MDM_STATUS.
 *                    Possible values are
 *                    API_MDM_STATUS_OK - Request executed successfully.
 *                    API_MDM_STATUS_NOT_OK - Unknown error occurred.
 *                    API_MDM_STATUS_NOT_INITIALISED - MDM is not initialised
 *                    API_MDM_STATUS_INVALID_PARAMETER - Invalid parameter
 *
 *  \pre              The request for the dataset is in Progress
 *
 *
 *  \post            If the cancel request is successful, the caller cannot get any
 *                   response for the dataset cancelled
 *                   If the cancel request is made after the response, the API will fail.
 *****************************************************************************/
API_MDM_STATUS APIMdmCancelRequest(API_MDM_Request_Handle request_handle)
{
    return (API_MDM_STATUS_NOT_OK);
}



/******************************************************************************
 *  Function Name : APIMdmDestroyRequest
 *****************************************************************************/
 /*!
 *  \brief            This API destroys the acquisition request that is already placed.
 *                    This API can be called before and after the response.
 *                    All create request should be associated with a corresponding
 *                    delete request. It will clear all the memory associated with
 *                    the request handle including the response memory if available.
 *                    After a successful destroys call, the caller is not expected
 *                    to use the handle anymore for any further usage.
 *                    If the destroy request is initiated without cancelling the request,
 *                    this API will implicitly cancels the request and destroys the request.
 *
 *  \param[in]       request_handle  -  Request Handle To the Metadata Set that
 *                                      is already created
 *
 *  \return           Returns the status of the request as API_MDM_STATUS.
 *                    Possible values are
 *                    API_MDM_STATUS_OK - Request executed successfully.
 *                    API_MDM_STATUS_NOT_OK - Unknown error occurred.
 *                    API_MDM_STATUS_NOT_INITIALISED - MDM is not initialised
 *                    API_MDM_STATUS_INVALID_PARAMETER - Invalid parameter
 *
 *  \pre              The dataset is created and configured appropriately
 *
 *  \post             TIt will clear all the memory associated with
 *                    the request handle including the response memory if available
 *
 *****************************************************************************/
API_MDM_STATUS APIMdmDestroyRequest(API_MDM_Request_Handle request_handle)
{
    return (API_MDM_STATUS_NOT_OK);
}


/******************************************************************************
 *  Function Name : APIMdmGetNumDataSet
 *****************************************************************************/
 /*!
 *  \brief            This API is the entry point to data retrieval.The caller is
 *                    required to pass the response handle received from the response
 *                    callback to start the first query. After that subsequent object
 *                    handles can be passed to get the appropriate number of object
 *                    count of the required property.
 *                    This API helps the caller to calculate the amount of memory
 *                    that is required to retrieve the metadata of the corresponding property
 *
 *  \param[in]       generic_handle      -  handle to get the info
 *  \param[in]       metadata_prop_type  -  Metadata property
 *  \param[in]       metadata_retrieval_type - Metadata Retrieval Type
 *  \param[out]      p_num_objects         -  Num of objects for "metadata_prop_type"
 *
 *  \return           Returns the status of the request as API_MDM_STATUS.
 *                    Possible values are
 *                    API_MDM_STATUS_OK - Request executed successfully.
 *                    API_MDM_STATUS_NOT_OK - Unknown error occurred.
 *                    API_MDM_STATUS_NOT_INITIALISED - MDM is not initialised
 *                    API_MDM_STATUS_INVALID_PARAMETER - Invalid parameter
 *
 *  \pre              The response for the dataset is intimated to the caller
 *
 *  \post             The data will retrieved for the mentioned data property
 *
 *****************************************************************************/
API_MDM_STATUS APIMdmGetNumDataSet(
                                    API_MDM_Object_Handle         generic_handle,
                                    API_MDM_METADATA_PROPERTIES   metadata_prop_type,
                                    API_MDM_RETRIEVAL_TYPE        metadata_retrieval_type,
                                    uint32_t                      *p_num_objects)
{
    return (API_MDM_STATUS_NOT_OK);
}


/******************************************************************************
 *  Function Name : APIMdmGetDataSetHandles
 *****************************************************************************/
 /*!
 *  \brief           Each Metadata object is associated with a handle.
 *                   This API is used to retrieve the metadata sub property handle
 *                   from the associated parent object. From the number of objects
 *                   retrieved from the APIMdmGetNumDataSet () API, the required number
 *                   of metadata handles can be retrieved
 *
 *  \param[in]       parent_handle           -  Parent handle
 *  \param[in]       metadata_retrieval_type -  Metadata  Retrieval Type
 *  \param[in]       metadata_sub_property   -  Sub Metadata property
 *  \param[in]       start_index             -  Start index to retrieve the handle from
 *  \param[in/out]   p_num_handle_requested  -  total handles required
 *  \param[out]      p_metadata_sub_handle   -  metadata_sub_handle
 *
 *  \return           Returns the status of the request as API_MDM_STATUS.
 *                    Possible values are
 *                    API_MDM_STATUS_OK - Request executed successfully.
 *                    API_MDM_STATUS_NOT_OK - Unknown error occurred.
 *                    API_MDM_STATUS_NOT_INITIALISED - MDM is not initialised
 *                    API_MDM_STATUS_INVALID_PARAMETER - Invalid parameter
 *
 *  \pre              The response for the dataset is intimated to the caller
 *
 *  \post             The data will retrieved for the mentioned data property
 *
 *****************************************************************************/
API_MDM_STATUS APIMdmGetDataSetHandles(
                                    API_MDM_Object_Handle         parent_handle,
                                    API_MDM_METADATA_PROPERTIES   metadata_sub_property,
                                    API_MDM_RETRIEVAL_TYPE        metadata_retrieval_type,
                                    uint32_t                      start_index,
                                    uint32_t                      *p_num_handle_requested,
                                    API_MDM_Object_Handle         *p_metadata_sub_handle)
{
    return (API_MDM_STATUS_NOT_OK);
}


/******************************************************************************
 *  Function Name : APIMdmRetrieveMetaData
 *****************************************************************************/
 /*!
 *  \brief           The functionality of this API is to return the data received.
 *                   It is expected that the caller has received the response callback
 *                   before proceeding with this request. The caller can pass the
 *                   list of object handles received from the API APIMdmGetDataSetHandles (),
 *                   with the start index of the required element and the number of
 *                   elements from the start index. For cases where there is only one
 *                   object handle, the start index can be zero and num elements one.
 *                   The caller is expected to give the corresponding object memory as
 *                   per the type of property that is requested
 *
 *  \param[in]       p_object_handle  - object handle
 *  \param[in]       start_index    - Start index to retrieve the data from
 *  \param[in/out    num_elements   - total number of elements
 *  \param[out]      data           - data related to the object handle
 *
 *  \return           Returns the status of the request as API_MDM_STATUS.
 *                    Possible values are
 *                    API_MDM_STATUS_OK - Request executed successfully.
 *                    API_MDM_STATUS_NOT_OK - Unknown error occurred.
 *                    API_MDM_STATUS_NOT_INITIALISED - MDM is not initialised
 *                    API_MDM_STATUS_INVALID_PARAMETER - Invalid parameter
 *
 *  \pre              The response for the dataset is intimated to the caller
 *
 *  \post             The data will retrieved for the mentioned data property
 *
 *****************************************************************************/
API_MDM_STATUS APIMdmRetrieveMetaData(
                                    API_MDM_Object_Handle  *p_object_handle,
                                    uint32_t                start_index,
                                    uint32_t                *p_num_elements,
                                    API_MDM_DATA            *p_data)
{
    return (API_MDM_STATUS_NOT_OK);
}


/******************************************************************************
 *  Function Name : APIMdmRetrieveMetaDataByName
 *****************************************************************************/
 /*!
 *  \brief           This API is used to retrieve metadata property by name.
 *                   It is assumed that the caller is well aware of the required property name.
 *                   The corresponding property is returned back in the data pointer.
 *                   The caller is required to allocate memory for the data pointer as
 *                   per the property requested.The property name is in the format of
 *                   "BASE_OBJECT_NAME:PROPERTY_NAME"
 *                   and is limited to size of API_MDM_MAX_STRING_LEN.
 *
 *  \param[in]       object_handle  -  object handle
 *  \param[in]       property_name  -  Property name for which the data has to be retrieved
 *  \param[in]       property_type  -  Property type
 *  \param[out]      data           -  data
 *
 *  \return           Returns the status of the request as API_MDM_STATUS.
 *                    Possible values are
 *                    API_MDM_STATUS_OK - Request executed successfully.
 *                    API_MDM_STATUS_NOT_OK - Unknown error occurred.
 *                    API_MDM_STATUS_NOT_INITIALISED - MDM is not initialised
 *                    API_MDM_STATUS_INVALID_PARAMETER - Invalid parameter
 *
 *  \pre              The response for the dataset is intimated to the caller
 *
 *  \post             The data will retrieved for the mentioned data property
 *
 *****************************************************************************/
API_MDM_STATUS APIMdmRetrieveMetaDataByName(
                                          API_MDM_Object_Handle   object_handle,
                                          uint8_t                 *p_property_name,
                                          API_MDM_DATA_TYPE       property_type,
                                          void                    *p_data)
{
    return (API_MDM_STATUS_NOT_OK);
}


/******************************************************************************
 *  Function Name : APIMdmClearResponse
 *****************************************************************************/
 /*!
 *  \brief           The functionality of this API is clear the response data
 *                   associated with the request.
 *                   This must be called after every data retrieval and the
 *                   data is no more needed by application
 *
 *  \param[in]       response_handle  -  handle to the response which has to be cleared
 *
 *  \return           Returns the status of the request as API_MDM_STATUS.
 *                    Possible values are
 *                    API_MDM_STATUS_OK - Request executed successfully.
 *                    API_MDM_STATUS_NOT_OK - Unknown error occurred.
 *                    API_MDM_STATUS_NOT_INITIALISED - MDM is not initialised
 *                    API_MDM_STATUS_INVALID_PARAMETER - Invalid parameter
 *
 *  \pre              The response for the dataset is intimated to the caller.
 *                    The data from the response is retrieved by the user
 *
 *  \post             Response will be cleared.
 *
 *****************************************************************************/
API_MDM_STATUS APIMdmFreeResponse(API_MDM_Response_Handle response_handle)
{
    return (API_MDM_STATUS_NOT_OK);
}

/*****************************************************************************
 *  Function Name : MDM_RMD_ProcessMsg
 *****************************************************************************/
 /*!
 *  \brief          Action handler for RMD events. This api will call
 *                  corresponding function based on given  received message event
 *
 *  \param[in]      event           - message event value.
 *  \param[in]      event_payload   - event payload.
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_RMD_ProcessMsg(
                                uint32_t    event,
                                void *      event_payload,
                                uint32_t    payload_size)
{
    return (MDM_INT_STATUS_NOT_OK);
}

