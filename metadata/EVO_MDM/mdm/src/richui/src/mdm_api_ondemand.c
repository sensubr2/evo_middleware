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
*  Task/Module Name     : MDM API Implementation
*  File Name            : mdm_api_ondemand.c
*  Author               : Pooja S
*  Originated           : 22/09/11
*
*  Description          : This file will have all the APi's exposed
*                          to Client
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
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "diag_log.h"

/* MDM API Includes  */
#include "apimdm.h"
#include "apiofs.h"

/* MDM External Includes */
#include "content_util.h"

/* Intermodule includes */
#include "mdm_internal.h"
#include "mdm_interface.h"
#include "dbengine_api.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_client_interface.h"
#include "mdm_mda_interface.h"
#include "mdm_mdxcim_interface.h"

#include "mdm_log.h"
#include "mdm_mda_cmdc.h"
#include "mdm_rmd_client.h"
#include "mdm_rmd_client_internal.h"


/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830*/
/* Global Variable */

/* Flag to determine whether the MDM component is initialised or not */
extern bool  g_mdm_initialised;

/*===========================================================================*/
/*========================== Static Functions ===============================*/
/*===========================================================================*/

static MDM_INT_STATUS MDM_ValidateConfigParams(
                API_MDM_REQUEST_CONFIG_PARAMS_INFO * p_config_params);

static MDM_INT_STATUS MDM_ValidateFilterParams(
                API_MDM_FILTER_CONFIG_PARAMS *  filter_params);

static MDM_INT_STATUS MDM_ValidateSortParams(
                API_MDM_SORT_CONFIG_PARAMS *sort_params);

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
    API_MDM_STATUS api_mdm_status = API_MDM_STATUS_NOT_INITIALISED;
    MDM_INT_STATUS   mdm_status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("APIMdmRegisterClientInfo");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("stb id 0x%X household id 0x%X", client_info.household_id, client_info.stb_id));

    if(g_mdm_initialised)
    {
        mdm_status= MDM_MDA_RegisterClientInfoToCMDC(client_info);
        if(MDM_INT_STATUS_OK == mdm_status)
        {
            api_mdm_status = API_MDM_STATUS_OK;
        }
    }

    MDM_LOG_INFO1(("api_mdm_status 0x%X",api_mdm_status));

    MDM_LOG_FN_EXIT(api_mdm_status);
    return (api_mdm_status);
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
   API_MDM_STATUS api_mdm_status = API_MDM_STATUS_NOT_OK;
   MDM_INT_STATUS   mdm_status = MDM_INT_STATUS_NOT_OK;

   MDM_DECLARE_FUNCTION("APIMdmCreateMetaDataSet");
   MDM_LOG_FN_ENTRY();

   MDM_LOG_PARAMS(("num_of_items 0x%X p_metadata_list 0x%X num_strings 0x%X p_metadata_property_name 0x%X",
                     num_of_items, p_metadata_list,num_strings,p_metadata_property_name));

   if(!g_mdm_initialised)
   {
      api_mdm_status = API_MDM_STATUS_NOT_INITIALISED;
   }
   else if(((0U == num_of_items) && (0U == num_strings)) ||
          ((0U != num_of_items) && (NULL == p_metadata_list)) ||
          ((0U != num_strings) && (NULL == p_metadata_property_name)) ||
          (NULL == p_metadata_handle))
   {
      api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
   }
   else
   {
      mdm_status = MDM_RMD_CreateDatasetHandle(
                                       num_of_items,
                                       p_metadata_list,
                                       num_strings,
                                       p_metadata_property_name,
                                       p_metadata_handle);
      if(MDM_INT_STATUS_OK == mdm_status)
      {
         api_mdm_status = API_MDM_STATUS_OK;
         MDM_LOG_INFO1(("Metadata handle 0x%X",*p_metadata_handle));
      }
   }

   MDM_LOG_FN_EXIT(api_mdm_status);

   return (api_mdm_status);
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
   API_MDM_STATUS api_mdm_status = API_MDM_STATUS_NOT_OK;
   MDM_INT_STATUS   mdm_status = MDM_INT_STATUS_NOT_OK;

   MDM_DECLARE_FUNCTION("APIMdmDestroyMetaDataSet");
   MDM_LOG_FN_ENTRY();

   MDM_LOG_PARAMS(("metadata_handle 0x%X",metadata_handle));

   if(!g_mdm_initialised)
   {
      api_mdm_status = API_MDM_STATUS_NOT_INITIALISED;
   }
   else if(API_MDM_INVALID_HANDLE == metadata_handle)
   {
      api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
   }
   else
   {
      mdm_status = MDM_RMD_DestroyMetadataSet(metadata_handle);
      if(MDM_INT_STATUS_OK == mdm_status)
      {
         api_mdm_status = API_MDM_STATUS_OK;
      }
   }

   MDM_LOG_FN_EXIT(api_mdm_status);

   return (api_mdm_status);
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
   API_MDM_STATUS api_mdm_status = API_MDM_STATUS_NOT_OK;
   MDM_INT_STATUS   mdm_status = MDM_INT_STATUS_NOT_OK;

   MDM_DECLARE_FUNCTION("APIMdmCreateRequest");
   MDM_LOG_FN_ENTRY();

   if(!g_mdm_initialised)
   {
      api_mdm_status = API_MDM_STATUS_NOT_INITIALISED;
   }
   else if(NULL == p_request_handle)
   {
      api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
   }
   else
   {
      mdm_status = MDM_RMD_CreateRequestHandle(p_request_handle);
      if(MDM_INT_STATUS_OK == mdm_status)
      {
         api_mdm_status = API_MDM_STATUS_OK;
         MDM_LOG_INFO1(("Request handle 0x%X",*p_request_handle));
      }
   }

   MDM_LOG_FN_EXIT(api_mdm_status);

   return (api_mdm_status);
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
   API_MDM_STATUS api_mdm_status = API_MDM_STATUS_NOT_OK;
   MDM_INT_STATUS   mdm_status = MDM_INT_STATUS_NOT_OK;

   MDM_DECLARE_FUNCTION("APIMdmConfigureRequest");
   MDM_LOG_FN_ENTRY();

   MDM_LOG_PARAMS(("request_handle 0x%X",request_handle));

   if(!g_mdm_initialised)
   {
      api_mdm_status = API_MDM_STATUS_NOT_INITIALISED;
   }
   else if((API_MDM_INVALID_HANDLE == request_handle) ||
            (NULL == p_config_params) ||
            (MDM_INT_STATUS_NOT_OK == (MDM_ValidateConfigParams(p_config_params))))
   {
      api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
   }
   else
   {
      mdm_status = MDM_RMD_ConfigureRequest(
                                            request_handle,
                                            p_config_params);
      if(MDM_INT_STATUS_OK == mdm_status)
      {
         api_mdm_status = API_MDM_STATUS_OK;
      }
   }

   MDM_LOG_FN_EXIT(api_mdm_status);

   return (api_mdm_status);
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
   API_MDM_STATUS api_mdm_status = API_MDM_STATUS_NOT_OK;
   MDM_INT_STATUS   mdm_status = MDM_INT_STATUS_NOT_OK;

   MDM_DECLARE_FUNCTION("APIMdmConfigureFilterParams");
   MDM_LOG_FN_ENTRY();

   MDM_LOG_PARAMS(("request_handle 0x%X num_filters 0x%X p_filter_params 0x%X",
      request_handle,num_filters,p_filter_params));

   if(!g_mdm_initialised)
   {
      api_mdm_status = API_MDM_STATUS_NOT_INITIALISED;
   }
   else if((API_MDM_INVALID_HANDLE == request_handle) ||
           ((num_filters > 0 ) && (NULL == p_filter_params)) ||
           ((num_filters > 0 ) && (MDM_INT_STATUS_NOT_OK == MDM_ValidateFilterParams(p_filter_params))) ||
           ((num_filters == 0) &&
            (API_MDM_SET_TYPE_SET == p_filter_params->config_info.type)))
   {
      api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
   }
   else
   {
      mdm_status = MDM_RMD_ConfigureFilterParams(
                                              request_handle,
                                              num_filters,
                                              p_filter_params);
      if(MDM_INT_STATUS_OK == mdm_status)
      {
         api_mdm_status = API_MDM_STATUS_OK;
      }
   }

   MDM_LOG_FN_EXIT(api_mdm_status);

   return (api_mdm_status);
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
   API_MDM_STATUS api_mdm_status = API_MDM_STATUS_NOT_OK;
   MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;

   MDM_DECLARE_FUNCTION("APIMdmConfigureSortParams");
   MDM_LOG_FN_ENTRY();

   MDM_LOG_PARAMS(("request_handle 0x%X num_sort_params 0x%X p_sort_params 0x%X",
      request_handle,num_sort_params,p_sort_params));

   if(!g_mdm_initialised)
   {
      api_mdm_status = API_MDM_STATUS_NOT_INITIALISED;
   }
   else if((API_MDM_INVALID_HANDLE == request_handle) ||
           ((num_sort_params > 0 ) && (NULL == p_sort_params)) ||
           ((num_sort_params > 0 ) && (MDM_INT_STATUS_NOT_OK == MDM_ValidateSortParams(p_sort_params))) ||
           ((num_sort_params == 0) &&
            (API_MDM_SET_TYPE_SET == p_sort_params->sort_config_info.type)))
   {
      api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
   }
   else
   {
      mdm_status = MDM_RMD_ConfigureSortParams(
                                  request_handle,
                                  num_sort_params,
                                  p_sort_params);
      if(MDM_INT_STATUS_OK == mdm_status)
      {
         api_mdm_status = API_MDM_STATUS_OK;
      }
   }

   MDM_LOG_FN_EXIT(api_mdm_status);

   return (api_mdm_status);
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
   API_MDM_STATUS api_mdm_status = API_MDM_STATUS_NOT_OK;
   MDM_INT_STATUS   mdm_status = MDM_INT_STATUS_NOT_OK;

   MDM_DECLARE_FUNCTION("APIMdmPerformRequest");
   MDM_LOG_FN_ENTRY();

   MDM_LOG_PARAMS(("request_handle 0x%X ",request_handle));

   if(!g_mdm_initialised)
   {
      api_mdm_status = API_MDM_STATUS_NOT_INITIALISED;
   }
   else if(API_MDM_INVALID_HANDLE == request_handle)
   {
      api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
   }
   else
   {
      mdm_status = MDM_RMD_PerformRequest(request_handle);
      if(MDM_INT_STATUS_OK == mdm_status)
      {
         api_mdm_status = API_MDM_STATUS_OK;
      }
   }

   MDM_LOG_FN_EXIT(api_mdm_status);

   return (api_mdm_status);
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
   API_MDM_STATUS api_mdm_status = API_MDM_STATUS_NOT_OK;
   MDM_INT_STATUS   mdm_status = MDM_INT_STATUS_NOT_OK;
   uint32_t        msg_event = 0u;
   MDM_PL_EV_METADATA_CANCEL_REQUEST payload;

   MDM_DECLARE_FUNCTION("APIMdmCancelRequest");
   MDM_LOG_FN_ENTRY();

   MDM_LOG_PARAMS(("request_handle 0x%X ",request_handle));

   if(!g_mdm_initialised)
   {
      api_mdm_status = API_MDM_STATUS_NOT_INITIALISED;
   }
   else if(API_MDM_INVALID_HANDLE == request_handle)
   {
      api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
   }
   else
   {
        msg_event = MDM_INT_EV_METADATA_CANCEL_REQUEST;

        /* set the client type in mda_event */
        MDM_SET_CLIENT_TYPE(
                msg_event,(uint32_t)MDM_CM_CLIENT_TYPE_METADATA);

        /* set the priority */
        MDM_SET_PRIORITY(msg_event, MDM_EVENT_PRIORITY_TYPE_HIGH);
        payload.request_handle = request_handle;

        mdm_status = MDM_PostEventToMDM( msg_event,
                                    &payload,
                                    sizeof(MDM_PL_EV_METADATA_CANCEL_REQUEST));
                        
        if(MDM_INT_STATUS_OK == mdm_status)
        {
            api_mdm_status = API_MDM_STATUS_OK;
        }
   }

   MDM_LOG_FN_EXIT(api_mdm_status);

   return (api_mdm_status);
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
   API_MDM_STATUS api_mdm_status = API_MDM_STATUS_NOT_OK;
   MDM_INT_STATUS   mdm_status = MDM_INT_STATUS_NOT_OK;
   uint32_t        msg_event = 0u;
   MDM_PL_EV_METADATA_DESTROY_REQUEST payload;

   MDM_DECLARE_FUNCTION("APIMdmDestroyRequest");
   MDM_LOG_FN_ENTRY();

   MDM_LOG_PARAMS(("request_handle 0x%X ",request_handle));

   if(!g_mdm_initialised)
   {
      api_mdm_status = API_MDM_STATUS_NOT_INITIALISED;
   }
   else if(API_MDM_INVALID_HANDLE == request_handle)
   {
      api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
   }
   else
   {
        msg_event = MDM_INT_EV_METADATA_DESTROY_REQUEST;

        /* set the client type in mda_event */
        MDM_SET_CLIENT_TYPE(
                msg_event,(uint32_t)MDM_CM_CLIENT_TYPE_METADATA);

        /* set the priority */
        MDM_SET_PRIORITY(msg_event, MDM_EVENT_PRIORITY_TYPE_HIGH);
        payload.request_handle = request_handle;

        mdm_status = MDM_PostEventToMDM( msg_event,
                        &payload,
                        sizeof(MDM_PL_EV_METADATA_DESTROY_REQUEST));

        if(MDM_INT_STATUS_OK == mdm_status)
        {
            api_mdm_status = API_MDM_STATUS_OK;
        }
   }

   MDM_LOG_FN_EXIT(api_mdm_status);

   return (api_mdm_status);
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
   API_MDM_STATUS           api_mdm_status = API_MDM_STATUS_NOT_OK;
   MDM_INT_STATUS           mdm_status = MDM_INT_STATUS_NOT_OK;

   MDM_DECLARE_FUNCTION("APIMdmGetNumDataSet");
   MDM_LOG_FN_ENTRY();

   MDM_LOG_PARAMS(("generic_handle 0x%X metadata_prop_type 0x%X",
                    generic_handle,metadata_prop_type));

   if(!g_mdm_initialised)
   {
      api_mdm_status = API_MDM_STATUS_NOT_INITIALISED;
   }
   else if((API_MDM_INVALID_HANDLE == generic_handle) ||
           ((metadata_prop_type <= API_MDM_METADATA_PROPERTIES_START) ||
             (metadata_prop_type >= API_MDM_METADATA_PROPERTIES_LAST_VALUE)) ||
            (NULL == p_num_objects))
   {
      api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
   }
   else
   {
      mdm_status = MDM_RMD_GetNumberOfPropertyObjects(
                                                      generic_handle,
                                                      metadata_retrieval_type,
                                                      metadata_prop_type,
                                                      p_num_objects);
      if(MDM_INT_STATUS_OK == mdm_status)
      {
         api_mdm_status = API_MDM_STATUS_OK;
         MDM_LOG_INFO1(("Number of objects for handle 0x%X is 0x%X",
                                       generic_handle,*p_num_objects));
      }
   }

   MDM_LOG_FN_EXIT(api_mdm_status);

   return (api_mdm_status);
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
   API_MDM_STATUS api_mdm_status = API_MDM_STATUS_NOT_OK;
   MDM_INT_STATUS   mdm_status = MDM_INT_STATUS_NOT_OK;

   MDM_DECLARE_FUNCTION("APIMdmGetDataSetHandles");
   MDM_LOG_FN_ENTRY();

   MDM_LOG_PARAMS(("parent_handle 0x%X metadata_sub_property 0x%X start_index 0x%X p_num_handle_requested 0x%X p_metadata_sub_handle 0x%X",
               parent_handle,metadata_sub_property,start_index,*p_num_handle_requested,p_metadata_sub_handle));

   if(!g_mdm_initialised)
   {
      api_mdm_status = API_MDM_STATUS_NOT_INITIALISED;
   }
   else if((API_MDM_INVALID_HANDLE == parent_handle) ||
           ((metadata_sub_property <= API_MDM_METADATA_PROPERTIES_START) ||
             (metadata_sub_property >= API_MDM_METADATA_PROPERTIES_LAST_VALUE)) ||
             (NULL == p_num_handle_requested) ||
           (0U == *p_num_handle_requested) ||
           (NULL == p_metadata_sub_handle))
   {
      api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
   }
   else
   {
      mdm_status = MDM_RMD_GetDataSetSubHandles(
                                           parent_handle,
                                           metadata_retrieval_type,
                                           metadata_sub_property,
                                           start_index,
                                           p_num_handle_requested,
                                           p_metadata_sub_handle);
      if(MDM_INT_STATUS_OK == mdm_status)
      {
         api_mdm_status = API_MDM_STATUS_OK;
         MDM_LOG_INFO1(("Number of handles for parent handle 0x%X is 0x%X",
                                       parent_handle,*p_num_handle_requested));
      }
   }

   MDM_LOG_FN_EXIT(api_mdm_status);

   return (api_mdm_status);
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
   API_MDM_STATUS api_mdm_status = API_MDM_STATUS_NOT_OK;
   MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;

   MDM_DECLARE_FUNCTION("APIMdmRetrieveMetaData");
   MDM_LOG_FN_ENTRY();

   MDM_LOG_PARAMS(("p_object_handle 0x%X start_index 0x%X p_num_elements 0x%X",
               *p_object_handle,start_index,*p_num_elements));

   if(!g_mdm_initialised)
   {
      api_mdm_status = API_MDM_STATUS_NOT_INITIALISED;
   }
   else if((NULL == p_object_handle) ||
           (NULL == p_num_elements) ||
           (0U == *p_num_elements) ||
           (NULL == p_data))
   {
      api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
   }
   else
   {
      mdm_status = MDM_RMD_RetrieveMetadata(
                               p_object_handle,
                               start_index,
                               p_num_elements,
                               p_data);
      if(MDM_INT_STATUS_OK == mdm_status)
      {
         api_mdm_status = API_MDM_STATUS_OK;
      }
   }

   MDM_LOG_FN_EXIT(api_mdm_status);
   return (api_mdm_status);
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
   API_MDM_STATUS api_mdm_status = API_MDM_STATUS_NOT_OK;
   MDM_INT_STATUS   mdm_status = MDM_INT_STATUS_NOT_OK;

   MDM_DECLARE_FUNCTION("APIMdmRetrieveMetaDataByName");
   MDM_LOG_FN_ENTRY();

   MDM_LOG_PARAMS(("object_handle 0x%X p_property_name 0x%X property_type 0x%X p_data 0x%X",
               object_handle,p_property_name,property_type,p_data));

   if(!g_mdm_initialised)
   {
      api_mdm_status = API_MDM_STATUS_NOT_INITIALISED;
   }
   else if((API_MDM_INVALID_HANDLE == object_handle) ||
           (NULL == p_property_name) ||
           ((property_type <= API_MDM_DATA_TYPE_UNDEF) ||
            (property_type >= API_MDM_DATA_TYPE_LAST_VALUE)) ||
           (NULL == p_data))
   {
      api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
   }
   else
   {
      mdm_status = MDM_RMD_RetrieveMetadataByName(
                                         object_handle,
                                         p_property_name,
                                         property_type,
                                         p_data);
      if(MDM_INT_STATUS_OK == mdm_status)
      {
         api_mdm_status = API_MDM_STATUS_OK;
      }
   }

   MDM_LOG_FN_EXIT(api_mdm_status);

   return (api_mdm_status);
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
   API_MDM_STATUS api_mdm_status = API_MDM_STATUS_NOT_OK;
   MDM_INT_STATUS   mdm_status = MDM_INT_STATUS_NOT_OK;
   uint32_t        msg_event = 0u;
   MDM_PL_EV_METADATA_DESTROY_RESPONSE payload;

   MDM_DECLARE_FUNCTION("APIMdmFreeResponse");
   MDM_LOG_FN_ENTRY();

   MDM_LOG_PARAMS(("response_handle 0x%X ", response_handle));

   if(!g_mdm_initialised)
   {
      api_mdm_status = API_MDM_STATUS_NOT_INITIALISED;
   }
   else if(API_MDM_INVALID_HANDLE == response_handle)
   {
      api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
   }
   else
   {
        msg_event = MDM_INT_EV_METADATA_DESTROY_RESPONSE;
        
        /* set the client type in mda_event */
        MDM_SET_CLIENT_TYPE(
                msg_event,(uint32_t)MDM_CM_CLIENT_TYPE_METADATA);

        /* set the priority */
        MDM_SET_PRIORITY(msg_event, MDM_EVENT_PRIORITY_TYPE_HIGH);
        payload.response_handle = response_handle;

        mdm_status = MDM_PostEventToMDM( msg_event,
                                    &payload,
                                    sizeof(MDM_PL_EV_METADATA_DESTROY_RESPONSE));

        if(MDM_INT_STATUS_OK == mdm_status)
        {
            api_mdm_status = API_MDM_STATUS_OK;
        }
   }

   MDM_LOG_FN_EXIT(api_mdm_status);

   return (api_mdm_status);
}

  

/******************************************************************************
 *  Function Name : APIMdmRequestCacheInfo
 *****************************************************************************/
 /*!
 * @Brief   This function is used for getting the response handle for
 *          retrieving the Cache MetaData.
 *
 *          MDM client shall use this function to retrieve the MetaData for
 *          given filter params. MDM will request to the Source of Cache MetaData
 *          to get the response_handle for requested filter params.
 *          MDM client shall request the response handle for request_count starts
 *          from request_index. MDM will returns the Actual No of Objects available
 *          in the response in actual_count & Total No of objects matching
 *          the request in the database(total_count).
 *
 *          Eg. If request count in first query is 100 and request_index = 0 &
 *              total results count = 50 and actual returned is 30
 *              Then next request will have request_count can be 70 and
 *              request_index will be 30
 *
 *          MDM client has to destroy the returned response_handle by using
 *          APIMdmDestroyCacheResponse().
 *
 * @Params:
 *             [IN] :  cache_request_info   Pointer to the  Cache Request Info
 *                                          i.e., API_MDM_CACHE_REQUEST_INFO.
 *
 *             [OUT]:  response_handle      Response Handle which will be used for
 *                                          retrieving the Cache MetaData.
 *
 *@return:
 *          API_MDM_STATUS_OK                 - All is Well
 *          API_MDM_STATUS_NOT_OK             - Failed to get the response Handle
 *          API_MDM_STATUS_INVALID_PARAMETER  - Invalid Input Parameters
 *          API_MDM_STATUS_NOT_INITIALISED    - MDM not Initialized.
 *
 *  \pre              MDM shall be Initalized
 *
 *  \post             Response handle shall be returned
 *
 *****************************************************************************/
API_MDM_STATUS APIMdmRequestCacheInfo(
            API_MDM_CACHE_REQUEST_INFO *    cache_request_info,
            API_MDM_Response_Handle *       response_handle)
{
    API_MDM_STATUS   api_mdm_status  = API_MDM_STATUS_NOT_OK;
    MDM_INT_STATUS   mdm_status      = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("APIMdmRequestCacheInfo");
    MDM_LOG_FN_ENTRY();

    if(!g_mdm_initialised)
    {
        api_mdm_status = API_MDM_STATUS_NOT_INITIALISED;
    }
    else if((NULL == cache_request_info) ||
            (0 == cache_request_info->num_filters) ||
            (NULL == cache_request_info->p_filter_params))
    {
       api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
    }
    else
    {
        MDM_LOG_PARAMS(("num_filters: 0x%X",
                cache_request_info->num_filters));

        mdm_status = MDM_MDA_RequestCacheInfo(
                                cache_request_info,
                                response_handle);
        if(MDM_INT_STATUS_OK == mdm_status)
        {
            MDM_LOG_PARAMS(("response_handle: 0x%X", *response_handle));

           api_mdm_status = API_MDM_STATUS_OK;
        }
    }

    MDM_LOG_FN_EXIT(api_mdm_status);
    return (api_mdm_status);
}

/******************************************************************************
 *  Function Name : APIMdmRetrieveCacheInfo
 *****************************************************************************/
 /*!
 * @Brief   This function is useful to retrieve the Cache MetaData for
 *          given response handle.
 *
 *          This is syncronous API to retrieve the Cache MetaData.
 *
 *          This function retrieves the Cache Metadata per Property. The caller
 *          pass the required property along with the response_handle which is
 *          acquired from APIMdmRequestCacheInfo(). Parameter p_num_elements
 *          which indicate that MDM caller has allocated that much memory for
 *          p_data to retrieve the MetaData Property. MDM will update
 *          p_num_elements as per MetaData avialability in the Source of
 *          Cache MetaData.
 *
 *          The caller is expected to give the corresponding p_num_elements
 *          memory as per the type of property that is requested.
 *
 * @Params:
 *             [IN]     :  response_handle     Response Handle.
 *             [IN]     :  start_index         starting index from which handle
 *                                                  is required
 *             [IN/OUT] :  p_num_elements      Total number of elements.
 *             [IN/OUT] :  p_data              Data pointer in which Data has
 *                                             to be filled.
 *
 *@return:
 *          API_MDM_STATUS_OK                 - All is Well
 *          API_MDM_STATUS_NOT_OK             - Failed to retrieve the Cache MetaData
 *          API_MDM_STATUS_INVALID_PARAMETER  - Invalid Input Parameters
 *          API_MDM_STATUS_NOT_INITIALISED    - MDM not Initialized.
 *
 *  \pre              Caller shall have proper Response handle to retrive
 *                      cache Metadata.
 *
 *  \post             MDM shall fill the required Cache Metadata for the Caller.
 *
 *****************************************************************************/
API_MDM_STATUS APIMdmRetrieveCacheInfo(
                API_MDM_Response_Handle         response_handle,
                uint32_t                        start_index,
                uint32_t *                      p_num_elements,
                API_MDM_DATA *                  p_data)
{
   API_MDM_STATUS   api_mdm_status = API_MDM_STATUS_NOT_OK;
   MDM_INT_STATUS   mdm_status = MDM_INT_STATUS_NOT_OK;

   MDM_DECLARE_FUNCTION("APIMdmRetrieveCacheInfo");
   MDM_LOG_FN_ENTRY();

   if(!g_mdm_initialised)
   {
      api_mdm_status = API_MDM_STATUS_NOT_INITIALISED;
   }
   else if((NULL == p_num_elements) || (0 == *p_num_elements) ||
           (NULL == p_data))
   {
      api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
   }
   else
   {
      MDM_LOG_PARAMS(("response_handle 0x%X, p_num_elements: 0x%X"
                        "start_index: 0x%X",
                      response_handle, *p_num_elements, start_index));

      mdm_status = MDM_MDA_RetrieveCacheInfo(
                                      response_handle,
                                      start_index,
                                      p_num_elements,
                                      p_data);
      if(MDM_INT_STATUS_OK == mdm_status)
      {
         api_mdm_status = API_MDM_STATUS_OK;
      }
   }

   MDM_LOG_FN_EXIT(api_mdm_status);

   return (api_mdm_status);
}


/******************************************************************************
 *  Function Name : APIMdmDestroyCacheResponse
 *****************************************************************************/
 /*!
 * @Brief   The functionality of this API is clear the response data
 *          associated with the request done to retrieve the Cache Info.
 *          This must be called after every data retrieval and the
 *          data is no more needed by MDM Caller.
 *
 * @Params:
 *             [IN]:  response_handle     Handle to the response which has
 *                                        to be cleared
 *
 *@return:
 *          API_MDM_STATUS_OK                 - All is Well
 *          API_MDM_STATUS_NOT_OK             - Failed to Clear the Response.
 *          API_MDM_STATUS_INVALID_PARAMETER  - Invalid Input Parameters
 *          API_MDM_STATUS_NOT_INITIALISED    - MDM not Initialized.
 *
 *
 *  \pre              Caller shall have proper Response handle to retrive
 *                      cache Metadata.
 *
 *  \post             Response will be cleared.
 *
 *****************************************************************************/
API_MDM_STATUS APIMdmDestroyCacheResponse(
            API_MDM_Response_Handle        response_handle)
{
   API_MDM_STATUS api_mdm_status = API_MDM_STATUS_NOT_OK;
   MDM_INT_STATUS   mdm_status = MDM_INT_STATUS_NOT_OK;

   MDM_DECLARE_FUNCTION("APIMdmDestroyCacheResponse");
   MDM_LOG_FN_ENTRY();

   MDM_LOG_PARAMS(("response_handle 0x%X ", response_handle));

   if(!g_mdm_initialised)
   {
      api_mdm_status = API_MDM_STATUS_NOT_INITIALISED;
   }

   mdm_status = MDM_MDA_DestroyCacheResponse(
                                   response_handle);
   if(MDM_INT_STATUS_OK == mdm_status)
   {
      api_mdm_status = API_MDM_STATUS_OK;
   }

   MDM_LOG_FN_EXIT(api_mdm_status);

   return (api_mdm_status);
}



/******************************************************************************
 *  Function Name : MDM_ValidateConfigParams
 *****************************************************************************/
 /*!
 *  \brief            This is to validate the configuration parameters
 *
 *  \param[in]        *p_config_params - configuration parameters
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_STATUS_OK - Request executed successfully.
 *                    MDM_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_ValidateConfigParams(
                API_MDM_REQUEST_CONFIG_PARAMS_INFO  *p_config_params)
{
   MDM_INT_STATUS status = MDM_INT_STATUS_OK;

   MDM_DECLARE_FUNCTION("MDM_ValidateConfigParams");
   MDM_LOG_FN_ENTRY();

   if(((p_config_params->config_type <= API_MDM_REQUEST_CONFIG_TYPE_UNDEF) ||
      (p_config_params->config_type >= API_MDM_REQUEST_CONFIG_TYPE_LAST)) ||
      ((API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS == p_config_params->config_type) &&
       (((API_MDM_INVALID_HANDLE == p_config_params->config_details.config_params.metadata_handle) &&
       (NULL == p_config_params->config_details.config_params.p_dataset_id)) ||
       (API_MDM_INVALID_TAG == p_config_params->config_details.config_params.user_tag) ||
       (NULL == p_config_params->config_details.config_params.res_callback))) ||
      ((p_config_params->config_details.config_params.retrieval_type <= API_MDM_RETRIEVAL_TYPE_UNDEF) ||
       (p_config_params->config_details.config_params.retrieval_type >= API_MDM_RETRIEVAL_TYPE_LAST)))
   {
      status = MDM_INT_STATUS_NOT_OK;
   }

   MDM_LOG_FN_EXIT(status);

   return (status);
}

/******************************************************************************
 *  Function Name : MDM_ValidateFilterParams
 *****************************************************************************/
 /*!
 *  \brief            This is to validate the configuration parameters
 *
 *  \param[in]        filter_params - configuration parameters
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_STATUS_OK - Request executed successfully.
 *                    MDM_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_ValidateFilterParams(
                API_MDM_FILTER_CONFIG_PARAMS *filter_params)
{
   MDM_INT_STATUS status = MDM_INT_STATUS_OK;

   MDM_DECLARE_FUNCTION("MDM_ValidateFilterParams");
   MDM_LOG_FN_ENTRY();

   if(((filter_params->filter_type <= API_MDM_FILTER_TYPE_UNDEF) ||
       (filter_params->filter_type >= API_MDM_FILTER_TYPE_LAST_VALUE)) ||
       ((API_MDM_SET_TYPE_SET == filter_params->config_info.type ) &&
        (filter_params->config_info.num_of_values == 0U)))
   {
      status = MDM_INT_STATUS_NOT_OK;
   }

   MDM_LOG_FN_EXIT(status);

   return (status);
}

/******************************************************************************
 *  Function Name : MDM_ValidateSortParams
 *****************************************************************************/
 /*!
 *  \brief            This is to validate the sort configuration parameters
 *
 *  \param[in]        sort_params - sort configuration parameters
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_STATUS_OK - Request executed successfully.
 *                    MDM_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_ValidateSortParams(
                        API_MDM_SORT_CONFIG_PARAMS *sort_params)
{
   MDM_INT_STATUS status = MDM_INT_STATUS_OK;

   MDM_DECLARE_FUNCTION("MDM_ValidateSortParams");
   MDM_LOG_FN_ENTRY();

   if(((sort_params->sort_type <= API_MDM_SORT_TYPE_UNDEF) ||
       (sort_params->sort_type >= API_MDM_SORT_TYPE_LAST_VALUE)) ||
       ( (sort_params->sort_config_info.num_of_values != 0U) &&
         (NULL == sort_params->sort_config_info.p_config_value)))
   {
      status = MDM_INT_STATUS_NOT_OK;
   }

   MDM_LOG_FN_EXIT(status);

   return (status);
}


