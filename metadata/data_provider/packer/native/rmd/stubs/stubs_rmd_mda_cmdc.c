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
/* Std includes */
#include "type.h"

/* ANSI Includes */
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdbool.h>
#include <stdlib.h>
#include <nds/xstd.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* API includes */
#include "apitype.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "api_ffs.h"
#include "api_cmm.h"
#include "apiofs.h"
#include "sqlite3.h"
#include "apiofs.h"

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

/* External includes */
#include "content_util.h"
#include "cmdc_api_pb.h"
#include "cmdc_property.h"
#include "cmdc_filter_sort.h"
#include "cmdc_api.h"

/* RMD Internal Includes */
#include "rmd_log.h"
#include "dp_mdm.h"
#include "dp_mdm_internal.h"
#include "rmd_mda_interface.h"
#include "rmd_mda_cmdc.h"
#include "rmd_mda_pvr.h"


/******************************************************************************
 *  Function Name : RMD_MDA_CMDC_DestroyMetadataSet
 *****************************************************************************/
 /*!
 *  \brief            This function destroys the set of metadata created by CMDC
 *                    Destroying the dataset handle will release all the memory
 *                    used and associated with the dataset.
 *                    The dataset handle is invalid after this call.
 *
 *  \param[in]        metadata_handle  -  Handle To the Metadata Set that has to be destroyed
 *
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
DP_RMD_STATUS RMD_MDA_CMDC_DestroyMetadataSet(DP_RMD_MetadataSet_Handle metadata_handle)
{
    return DP_RMD_STATUS_NOT_OK;
}


/******************************************************************************
 *  Function Name : RMD_MDA_CMDC_CancelRequest
 *****************************************************************************/
 /*!
 *  \brief            This function cancels the data acquisition initiated already.
 *                    Also, this has to be called before response callback is initiated from MDM.
 *                    After cancelling the request, the request handle will be retained with the MDM,
 *                    so that the caller can initiate the request later.
 *                    If the cancel request is made after the response, the function will fail.
 *
 *  \param[in]       cm_session_handle  -  Cache Manager Session Handle.
 *
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
DP_RMD_STATUS RMD_MDA_CMDC_CancelRequest(DP_RMD_Request_Handle cm_session_handle)
{
    return DP_RMD_STATUS_NOT_OK;
}


/******************************************************************************
 *  Function Name : RMD_MDA_CMDC_RetrieveAssetObjectCount
 *****************************************************************************/
 /*!
 *  \brief            Retrieves the Asset Object Count for the appropriate request type
 *
 *  \param[in]        cm_session_handle - CM Session handle
 *
 *  \param[in]        client_src_handle - Unique handle returned bt MDA once the index
 *                                          data was requested and available
 *
 *  \param[out]       num_of_objects    - Number of Object Handles.
 *
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
DP_RMD_STATUS RMD_MDA_CMDC_RetrieveAssetObjectCount(
                                                DP_RMD_Object_Handle         object_handle,
                                                DP_RMD_RETRIEVAL_TYPE        metadata_retrieval_type,
                                                DP_RMD_METADATA_PROPERTIES   metadata_prop_type,
                                                uint32_t                     *p_num_objects)
{
    return DP_RMD_STATUS_NOT_OK;
}


/******************************************************************************
 *  Function Name : RMD_MDA_CMDC_RetrieveAssetObjectHandles
 *****************************************************************************/
 /*!
 *  \brief            Retrieves the Asset Object Handles for the appropriate
 *                     Object Handle.
 *
 *  \param[in]        cm_session_handle    - CM Session handle
 *  \param[out]        p_num_handle_requested - Number ot Handles filled by
 *                                              the CMDC Source.
 *  \param[out]        p_metadata_sub_handle - Pointer to the List of Metadata
 *                                              Sub-Handles.
 *
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
DP_RMD_STATUS RMD_MDA_CMDC_RetrieveAssetObjectHandles(
                                                        DP_RMD_Object_Handle         object_handle,
                                                        DP_RMD_RETRIEVAL_TYPE        metadata_retrieval_type,
                                                        DP_RMD_METADATA_PROPERTIES   metadata_sub_property,
                                                        uint32_t                      start_index,
                                                        uint32_t                    *p_num_handle_requested,
                                                        DP_RMD_Object_Handle       *p_metadata_sub_handle)
{
    return DP_RMD_STATUS_NOT_OK;
}

/******************************************************************************
 *  Function Name : RMD_MDA_CMDC_RetrieveMetadata
 *****************************************************************************/
 /*!
 *  \brief            Retrieves the Metadata  Info based on the given property
 *
 *  \param[in]       p_object_handle    -  Object handle
 *  \param[in]       start_index        -  Start index to retrieve the handle from
 *  \param[in/out]   *p_num_elements    -  total elements required
 *  \param[out]      p_data             -  base content data corresponding to the
 *                                          object handle
 *
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
DP_RMD_STATUS RMD_MDA_CMDC_RetrieveMetadata(
                            RMD_MDA_IN_METADATA_RETRIEVAL_INFO * retrieval_info
                           )
{
    return DP_RMD_STATUS_NOT_OK;
}

/******************************************************************************
 *  Function Name : RMD_MDA_CMDC_DestroyResponse
 *****************************************************************************/
 /*!
 *  \brief            This function used to destroy the CMDC response handle.
 *                    On application calling free response this function is invoked.
 *                    This is a async call .
 *
 *  \param[in]        response_handle  - response handle of cmdc

 *
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - failed to destroy with cmdc/invalid param.
 *
 *****************************************************************************/
DP_RMD_STATUS RMD_MDA_CMDC_DestroyResponse(DP_RMD_Response_Handle response_handle)
{
    return DP_RMD_STATUS_NOT_OK;
}

/*******************************************************************************
 *
 *  Function Name : RMD_MDA_CMDC_RequestMetaData
 *  Description   : This function initiates the request to CMDC-C for fetching
 *                  rich metadata from CMDC. A callback function will be registered
 *                  with CMDC-C, which gets invoked once CMDC-C fetches the data
 *                  from CMDC server asynchronously.
 *  Parameters    : [in]request_node - request node containing various request
 *                  filter info.
 *  Changes       :
 *  Returns       : DP_RMD_STATUS_OK - when able to initiate request with CMDC.
 *                  DP_RMD_STATUS_NOT_OK - incase of failure.
 *
 ******************************************************************************/
DP_RMD_STATUS RMD_MDA_CMDC_RequestMetaData(
                                    DP_RMD_REQUEST_INFO_NODE    *request_node
                                   )
{
    return DP_RMD_STATUS_NOT_OK;
}


/*******************************************************************************
 *
 *  Function Name : RMD_MDA_CMDCAgentInit
 *  Description   : This function initializes RMD CMDC Agent, which is required
 *                  for fetching rich metadata on-demand from CMDC.
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_RMD_STATUS_OK - if CMDC Agent init succesful.
 *                  DP_RMD_STATUS_NOT_OK - incase of failure.
 *
 ******************************************************************************/
DP_RMD_STATUS RMD_MDA_CMDCAgentInit(void)
{
    return DP_RMD_STATUS_NOT_OK;
}

DP_RMD_STATUS RMD_MDA_CMDC_DestroyRequest(
                                    DP_RMD_REQUEST_INFO_NODE *  request_node)
{
    return DP_RMD_STATUS_NOT_OK;
}

