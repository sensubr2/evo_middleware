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
*  Task/Module Name     : CMDC interface to MDA
*  File Name            : mdm_mda_cmdc_stubs.c
*  Author               : Mahind PG
*  Originated           : 17/04/13
*
*  Description          : This file will have all the internal MDM implementation
*                         for MDA(MetaDataAgent) functionality for CMDC
*
*******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830*/
/* ANSI Includes */
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include <nds/xstd.h>

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "memman_api.h"
#include "systemalarm.h"
#include "diag_log.h"
#include "dbengine_api.h"

/* MDM External Includes */
#include "apiofs.h"
#include "apitype.h"

/* MDM API Includes  */
#include "apimdm.h"

/* External includes */
#include "content_util.h"
/* MDM Internal Includes */
#include "mdm_internal.h"
#include "mdm_interface.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_client_interface.h"
#include "mdm_mda_interface.h"
#include "mdm_mda_cmdc.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830*/


/******************************************************************************
 *  Function Name : MDM_MDA_CMDC_Init
 *****************************************************************************/
 /*!
 *  \brief            This function is used to initialise CMDC and internal MDM
 *                    structures for the Asset Info
 *
 *  \param[in]        num_of_cmdc_clients  -  Number of features requiring CMDC as source
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_CMDC_Init(uint32_t num_of_cmdc_clients)
{
    return(MDM_INT_STATUS_NOT_OK);
}


/******************************************************************************
 *  Function Name : MDM_MDA_RegisterClientInfoToCMDC
 *****************************************************************************/
 /*!
 *  \brief            Registering of the client info with CMDC
 *
 *  \param[in]        client_info - client information to be registered with
 *                                  CMDC
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_RegisterClientInfoToCMDC(API_MDM_CLIENT_INFO client_info)
{
    return(MDM_INT_STATUS_NOT_OK);
}



/******************************************************************************
 *  Function Name : MDM_MDA_MapMDMPropertiesToCMDCProperties
 *****************************************************************************/
 /*!
 *  \brief            Mapping the MDM properties with CMDC
 *
 *  \param[out]       None
 *
 *  \return           None
 *
 *****************************************************************************/
void MDM_MDA_MapMDMPropertiesToCMDCProperties()
{
}



/******************************************************************************
 *  Function Name : MDM_MDA_MapMDMFilterPropToCMDCFilterProp
 *****************************************************************************/
 /*!
 *  \brief            Mapping the MDM filter properties to CMDC Filter prop
 *
 *  \param[out]       None
 *
 *  \return           None
 *
 *****************************************************************************/
void MDM_MDA_MapMDMFilterPropToCMDCFilterProp()
{
}



/******************************************************************************
 *  Function Name : MDM_MDA_MapMDMRetrievalTypeToCMDCRetrievalType
 *****************************************************************************/
 /*!
 *  \brief            Mapping MDM Retrieval types with CMDC
 *
 *  \param            None
 *
 *  \return           None
 *
 *****************************************************************************/
void MDM_MDA_MapMDMRetrievalTypeToCMDCRetrievalType(void)
{
}


/******************************************************************************
 *  Function Name : MDM_MDA_CreateMetadataSetForCMDC
 *****************************************************************************/
 /*!
 *  \brief            This function creates a set of metadata properties to be
 *                    registered with  CMDC.
 *                    If any new property is added which is not a part of
 *                    API_MDM_METADATA_PROPERTIES, the dataset can be created by
 *                    querying CMDC the property id
 *                    The function returns the Metadata handle, which is the handle
 *                    to the data set created.
 *
 *  \param[in]        num_of_items                 -  Number Of Items in the Metadata List
 *  \param[in]        p_metadata_list              -  List Of Defined Properties
 *  \param[in]        num_strings                  -  Num Of strings
 *  \param[in]        p_metadata_property_name     -  String Property OR any new property
 *  \param[out]       p_metadata_handle            -  Handle To the Metadata Set Created
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_CreateMetadataSetForCMDC(
                                        uint32_t                     num_of_items,
                                        API_MDM_METADATA_PROPERTIES  *p_metadata_list,
                                        uint32_t                     num_strings,
                                        uint8_t                      **p_metadata_property_name,
                                        API_MDM_MetadataSet_Handle   *p_metadata_handle)
{
    return(MDM_INT_STATUS_NOT_OK);
}


/******************************************************************************
 *  Function Name : MDM_MDA_DestroyMetadataSetForCMDC
 *****************************************************************************/
 /*!
 *  \brief            This function destroys the set of metadata created by CMDC
 *                    Destroying the dataset handle will release all the memory
 *                    used and associated with the dataset.
 *                    The dataset handle is invalid after this call.
 *
 *  \param[in]        metadata_handle  -  Handle To the Metadata Set that has to be destroyed
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_DestroyMetadataSetForCMDC(API_MDM_MetadataSet_Handle metadata_handle)
{
    return(MDM_INT_STATUS_NOT_OK);
}


/******************************************************************************
 *  Function Name : MDM_MDA_CreateMetadataSetForCMDC
 *****************************************************************************/
 /*!
 *  \brief            This function destroys the set of metadata created by CMDC
 *                    Destroying the dataset handle will release all the memory
 *                    used and associated with the dataset.
 *                    The dataset handle is invalid after this call.
 *
 *  \param[in]        p_request_handle  -  Request Handle To the Metadata Set
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
 MDM_INT_STATUS MDM_MDA_CreateRequestToCMDC(API_MDM_Request_Handle *p_request_handle)
{
    return(MDM_INT_STATUS_NOT_OK);
}


/******************************************************************************
 *  Function Name : MDM_MDA_ConfigureFilterParamsToCMDC
 *****************************************************************************/
 /*!
 *  \brief            This function is used to configure the request that is to be
 *                    placed for each metadata handle/ dataset id for the specified
 *                    request handle .
 *                    An already created request handle can be re-configured with
 *                    new config params, if required..
 *
 *  \param[in]        request_handle   -  Request handle
 *  \param[in]        num_filters      -  number of filters to be configured
 *  \param[in]        p_filter_params  -  filter configuration parameters
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_ConfigureFilterParamsToCMDC(
                                    API_MDM_Request_Handle       request_handle,
                                    uint32_t                     num_filters,
                                    API_MDM_FILTER_CONFIG_PARAMS *p_filter_params)
{
    return(MDM_INT_STATUS_NOT_OK);
}


/******************************************************************************
 *  Function Name : MDM_MDA_PerformRequestToCMDC
 *****************************************************************************/
 /*!
 *  \brief            This function is used to data acquisition for the data set
 *                    created and configured to the server
 *
 *  \param[in]        request_handle  -  Request Handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_PerformRequestToCMDC(API_MDM_Request_Handle request_handle)
{
    return(MDM_INT_STATUS_NOT_OK);
}



/******************************************************************************
 *  Function Name : MDM_MDA_CancelRequesttoCMDC
 *****************************************************************************/
 /*!
 *  \brief            This function cancels the data acquisition initiated already.
 *                    Also, this has to be called before response callback is initiated from MDM.
 *                    After cancelling the request, the request handle will be retained with the MDM,
 *                    so that the caller can initiate the request later.
 *                    If the cancel request is made after the response, the function will fail.
 *
 *  \param[in]       request_handle  -  Request Handle To the Metadata Set that
 *                                      is already created
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_CancelRequesttoCMDC(API_MDM_Request_Handle request_handle)
{
    return(MDM_INT_STATUS_NOT_OK);
}



/******************************************************************************
 *  Function Name : MDM_MDA_DestroyRequesttoCMDC
 *****************************************************************************/
 /*!
 *  \brief            This function destroys the acquisition request that is already placed.
 *                    All create request should be associated with a corresponding
 *                    delete request. It will clear all the memory associated with
 *                    the request handle including the response memory if available.
 *
 *  \param[in]       request_handle  -  Request Handle to be destroyed
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_DestroyRequesttoCMDC(API_MDM_Request_Handle request_handle)
{
    return(MDM_INT_STATUS_NOT_OK);
}


/******************************************************************************
 *  Function Name : MDM_MDA_GetNumberOfPropertyObjectsFromCMDC
 *****************************************************************************/
 /*!
 *  \brief            Based on the response handle from the response callback,
 *                    the appropriate number of object count of the required property.
 *                    can be retrieved
 *
 *  \param[in]       generic_handle      -  handle to get the info
 *  \param[in]       metadat_retrieval_type - Metadata retrieval type
 *  \param[in]       metadata_prop_type  -  Metadata property
 *  \param[out]      p_num_objects       -  Num of objects for "metadata_prop_type"
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_GetNumberOfPropertyObjectsFromCMDC(
                                    API_MDM_Object_Handle         generic_handle,
                                    API_MDM_RETRIEVAL_TYPE        metadata_retrieval_type,
                                    API_MDM_METADATA_PROPERTIES   metadata_prop_type,
                                    uint32_t                      *p_num_objects)
{
    return(MDM_INT_STATUS_NOT_OK);
}



/******************************************************************************
 *  Function Name : MDM_MDA_GetDataSetSubHandlesFromCMDC
 *****************************************************************************/
 /*!
 *  \brief            Based on the response handle from the response callback,
 *                    the appropriate number of object count of the required property.
 *                    can be retrieved
 *
 *  \param[in]       parent_handle           -  Parent handle
 *  \param[in]       metadata_sub_property   -  Sub Metadata property
 *  \param[in]       start_index             -  Start index to retrieve the handle from
 *  \param[in]       metadata_retrieval_type -  Retrieval Type
 *  \param[in/out]   *p_num_handle_requested -  total handles required
 *  \param[out]      p_metadata_sub_handle   -  metadata_sub_handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_GetDataSetSubHandlesFromCMDC(
                                    API_MDM_Object_Handle         parent_handle,
                                    API_MDM_RETRIEVAL_TYPE        metadata_retrieval_type,
                                    API_MDM_METADATA_PROPERTIES   metadata_sub_property,
                                    uint32_t                      start_index,
                                    uint32_t                      *p_num_handle_requested,
                                    API_MDM_Object_Handle         *p_metadata_sub_handle)
{
    return(MDM_INT_STATUS_NOT_OK);
}

/******************************************************************************
 *  Function Name : MDM_MDA_RetrieveMetadataByNameFromCMDC
 *****************************************************************************/
 /*!
 *  \brief            This function is used to retrieve metadata property by name
 *
 *  \param[in]        cm_session_handle        - CM Session handle
 *  \param[in]        client_src_handle    - Unique handle returned bt MDA once the index
 *                                           data was requested and available
 *  \param[in]       p_property_name   -  Property Name
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_MDA_RetrieveMetadataByNameFromCMDC(
                                uint32_t                    cm_session_handle,
                                uintptr_t                    client_src_handle,
                                void*                       name_medata_param)
#else
MDM_INT_STATUS MDM_MDA_RetrieveMetadataByNameFromCMDC(
                                uint32_t                    cm_session_handle,
                                uint32_t                    client_src_handle,
                                void*                       name_medata_param)
#endif /* ENABLE_LP64_SUPPORT */
{
    return(MDM_INT_STATUS_NOT_OK);
}


/******************************************************************************
 *  Function Name : MDM_MDA_ClearResponseFromCMDC
 *****************************************************************************/
 /*!
 *  \brief            This function is used to clear the response data associated
 *                    with a request
 *
 *  \param[in]       response_handle     -  response handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_ClearResponseFromCMDC(API_MDM_Response_Handle response_handle)
{
    return(MDM_INT_STATUS_NOT_OK);
}


/******************************************************************************
 *  Function Name : MDM_MDA_MapMDMSortOrderToCMDCSortDirection
 *****************************************************************************/
 /*!
 *  \brief            Mapping the MDM Sort Order to CMDC Sotr direction
 *
 *  \param[out]       None
 *
 *  \return           None
 *
 *****************************************************************************/
void MDM_MDA_MapMDMSortOrderToCMDCSortDirection(void)
{

}

/******************************************************************************
 *  Function Name : MDM_MDA_MapMDMSortParamToCMDCSortParam
 *****************************************************************************/
 /*!
 *  \brief            Mapping the MDM Sort params to CMDC sort params
 *
 *  \param[out]       None
 *
 *  \return           None
 *
 *****************************************************************************/
void MDM_MDA_MapMDMSortParamToCMDCSortParam(void)
{

}


/******************************************************************************
 *  Function Name : MDM_MDA_ConfigureSortParamsToCMDC
 *****************************************************************************/
 /*!
 *  \brief            This function is used to configure the sort params to request
 *                    that is to be placed for each metadata handle/ dataset id
 *                    for the specified request handle .
 *                    An already created request handle can be re-configured with
 *                    new sotr params, if required..
 *
 *  \param[in]        request_handle   -  Request handle
 *  \param[in]        num_filters      -  number of filters to be configured
 *  \param[in]        p_filter_params  -  filter configuration parameters
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_ConfigureSortParamsToCMDC(
                                    API_MDM_Request_Handle       request_handle,
                                    uint32_t                     num_sort_params,
                                    API_MDM_SORT_CONFIG_PARAMS   *p_sort_params)
{
    return(MDM_INT_STATUS_NOT_OK);
}

/******************************************************************************
 *  Function Name : MDM_MDA_CMDC_RequestAssetInfo
 *****************************************************************************/
 /*!
 *  \brief            Requesting the Metadata info based on the appropriate request type
 *
 *  \param[in]        cm_session_handle  - CM session handle
 *  \param[in]        file_status_callbk - CM callback that needs to be invoked once
 *                    the index file is acquired/failed to be acquired
 *  \param[in]        client_src_data - data based on whivh the request will be made to CMDC
 *                          based on the request type
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_CMDC_RequestAssetInfo(
                    uint32_t                     cm_session_handle,
                    MDM_CM_METADATA_CALLBACK     file_status_callbk,
                    void*                        client_src_data)
{
    return(MDM_INT_STATUS_NOT_OK);
}

/******************************************************************************
 *  Function Name : MDM_MDA_CMDC_RetrieveAssetObjectCount
 *****************************************************************************/
 /*!
 *  \brief            Retrieves the Asset Object Count for the appropriate request type
 *
 *  \param[in]        cm_session_handle - CM Session handle
 *
 *  \param[in]        client_src_handle - Unique handle returned bt MDA once the index
 *                                          data was requested and available
 *
 *  \param[in]        object_in_params  - Pointer to the MDM_MDA_METADATA_OBJECT_INFO
 *
 *  \param[out]       num_of_objects    - Number of Object Handles.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_MDA_CMDC_RetrieveAssetObjectCount(
                                                    uint32_t    cm_session_handle,
                                                    uintptr_t    client_src_handle,
                                                    void*       object_in_params,
                                                    uint32_t*   num_of_objects)
#else
MDM_INT_STATUS MDM_MDA_CMDC_RetrieveAssetObjectCount(
                                                    uint32_t    cm_session_handle,
                                                    uint32_t    client_src_handle,
                                                    void*       object_in_params,
                                                    uint32_t*   num_of_objects)
#endif /* ENABLE_LP64_SUPPORT */
{
    return(MDM_INT_STATUS_NOT_OK);
}

/******************************************************************************
 *  Function Name : MDM_MDA_CMDC_RetrieveAssetObjectHandles
 *****************************************************************************/
 /*!
 *  \brief            Retrieves the Asset Object Handles for the appropriate
 *                     Object Handle.
 *
 *  \param[in]        cm_session_handle    - CM Session handle
 *  \param[in]        client_src_handle    - Pointer to MDM_CMDC_ASSET_INFO.
 *  \param[in]        obj_handle_in_params - Pointer to the
 *                                              MDM_MDA_METADATA_OBJECT_HANDLE_INFO
 *  \param[out]        p_num_handle_requested - Number ot Handles filled by
 *                                              the CMDC Source.
 *  \param[out]        p_metadata_sub_handle - Pointer to the List of Metadata
 *                                              Sub-Handles.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_MDA_CMDC_RetrieveAssetObjectHandles(
                                uint32_t    cm_session_handle,
                                uintptr_t                    client_src_handle,
                                void*                       obj_handle_in_params,
                                uint32_t                    *p_num_handle_requested,
                                API_MDM_Object_Handle       *p_metadata_sub_handle)
#else
MDM_INT_STATUS MDM_MDA_CMDC_RetrieveAssetObjectHandles(
                                uint32_t                    cm_session_handle,
                                uint32_t                    client_src_handle,
                                void*                       obj_handle_in_params,
                                uint32_t                    *p_num_handle_requested,
                                API_MDM_Object_Handle       *p_metadata_sub_handle)
#endif /* ENABLE_LP64_SUPPORT */
{
    return(MDM_INT_STATUS_NOT_OK);
}

/******************************************************************************
 *  Function Name : MDM_MDA_CMDC_RequestAssetInfo
 *****************************************************************************/
 /*!
 *  \brief            Retrieves the Metadata info for given Metadata Property.
 *
 *  \param[in]        cm_session_handle  - CM session handle
 *
 *  \param[in]        client_src_handle  - Client source handle which was
 *                                          returned to CM in the file_status_callbk
 *  \param[in/out]    num_of_assets - Number of assets for which the data
 *                                          should be retrieved
 *  \param[in]       retrieval_in_params - Pointer to the
 *                                              MDM_MDA_IN_METADATA_RETRIEVAL
 *
 *  \param[out]       retrieval_in_params - Pointer to the
 *                                             MDM_MDA_OUT_METADATA_RETRIEVAL
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_MDA_CMDC_RetrieveAssetInfo(
                                            uint32_t    cm_session_handle,
                                            uintptr_t    client_src_handle,
                                            uint32_t*   num_of_assets,
                                            void*       retrieval_in_params,
                                            void*       retrieval_out_params)

#else
MDM_INT_STATUS MDM_MDA_CMDC_RetrieveAssetInfo(
                                            uint32_t    cm_session_handle,
                                            uint32_t    client_src_handle,
                                            uint32_t*   num_of_assets,
                                            void*       retrieval_in_params,
                                            void*       retrieval_out_params)
#endif /* ENABLE_LP64_SUPPORT */
{
    return(MDM_INT_STATUS_NOT_OK);
}

/******************************************************************************
 *  Function Name : MDM_MDA_CMDC_RequestAssetInfo
 *****************************************************************************/
 /*!
 *  \brief            Destroys the response for the appropriate request type
 *
 *  \param[in]        cm_session_handle  - CM session handle
 *  \param[in]        client_src_handle  - Client source handle which was returned to CM in the file_status_callbk
 *  \param[in]        destroy_type       - For Destroy request & Clear the Response
 *
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_MDA_CMDC_DestroyAssetInfoResponse(
                                    uint32_t                cm_session_handle,
                                    uintptr_t                client_src_handle,
                                    MDM_MDA_DESTROY_TYPE    destroy_type)

#else
MDM_INT_STATUS MDM_MDA_CMDC_DestroyAssetInfoResponse(
                                    uint32_t                cm_session_handle,
                                    uint32_t                client_src_handle,
                                    MDM_MDA_DESTROY_TYPE    destroy_type)
#endif /* ENABLE_LP64_SUPPORT */
{
    return(MDM_INT_STATUS_NOT_OK);
}

/******************************************************************************
 *  Function Name : MDM_MDA_CMDC_EventHandler
 *****************************************************************************/
 /*!
 *  \brief            Event handler for CMDC events
 *
 *  \param[in]        event - CMDC event
 *  \param[in]        event_payload  - event payload
 *  \param[in]        payload_size  event payload size
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_CMDC_EventHandler(
                                        uint32_t                    event,
                                        void *                      event_payload,
                                        uint32_t                    payload_size)
{
    return(MDM_INT_STATUS_NOT_OK);
}

/******************************************************************************
 *  Function Name : MDM_MDA_CMDC_ClearData
 *****************************************************************************/
 /*!
 *  \brief            Clears the data structures associated with the handle
 *
 *  \param[in]        cm_session_handle  - CM session handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_CMDC_ClearData(uint32_t cm_session_handle)
{
    return(MDM_INT_STATUS_NOT_OK);
}

/******************************************************************************
 *  Function Name : MDM_MDA_CMDC_DestroyResponse
 *****************************************************************************/
 /*!
 *  \brief           destroys the response.
 *
 *  \param[in]        response_handle  -  response handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/

MDM_INT_STATUS MDM_MDA_CMDC_DestroyResponse(API_MDM_Response_Handle response_handle)
{
    return(MDM_INT_STATUS_NOT_OK);
}
/******************************************************************************
 *  Function Name : MDM_MDA_CMDC_RetrieveDataInfoPtrForSessionHandle
 *****************************************************************************/
 /*!
 *  \brief            Retrieving the appropriate data structure corresponding to the
 *                    CM session handle
 *
 *  \param[in]        cm_session_handle  - CM session handle
 *  \param[out]       asset_info_ptr - Request info pointer
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_CMDC_RetrieveDataInfoPtrForSessionHandle(
                                            uint32_t            cm_session_handle,
                                            MDM_CMDC_ASSET_INFO** asset_info_ptr)
{
    return(MDM_INT_STATUS_NOT_OK);
}

/******************************************************************************
 *  Function Name : MDM_MDA_CMDC_RetrieveDataPtrForSessionHandle
 *****************************************************************************/
 /*!
 *  \brief            Retrieving the appropriate data structure corresponding to the
 *                    CM session handle
 *
 *  \param[in]        cm_session_handle  - CM session handle
 *  \param[out]       asset_info_ptr - Request info pointer
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_CMDC_RetrieveDataPtrForSessionHandle(
                                          uint32_t                cm_session_handle,
                                          MDM_CMDC_ASSET_INFO**   cmdc_asset_info)
{
    return(MDM_INT_STATUS_NOT_OK);
}

