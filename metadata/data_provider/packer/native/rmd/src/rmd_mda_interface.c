/*!******************************************************************************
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
*  Project Name         : RMD
*  Task/Module Name     : CM interface to MDA
*  File Name            : rmd_mda_interface.c
*  Author               : Pooja S
*  Originated           : 28/01/13
*
*  Description          : This file will have all the internal RMD implementation
*                         for MDA(MetaDataAgent)
*
*******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830*/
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
#include "vws_mem.h"

/* RMD Internal Includes */
#include "rmd_log.h"
#include "dp_mdm.h"
#include "dp_mdm_internal.h"
#include "rmd_mda_interface.h"
#include "rmd_mda_cmdc.h"
#include "rmd_mda_pvr.h"
#include "rmd_mda_ppsc.h"
#include "dp_mem.h"
/**
 * local defines
 */
#define RMD_COMP_NAME       ("DP_RMD")
#define RMD_COMP_NAME_LEN   (strlen(RMD_COMP_NAME))


/**
 * Static function prototypes
 */
static DP_RMD_STATUS RMD_MDA_RegisterWithDiag(void);

/**
 * global variables externd outside
 */
DIAG_LOG_uiSegmentId_t g_rmd_logging_id = DIAG_LOG_INVALID_SEGMENTID;


DP_RMD_STATUS RMD_MDA_GetDataSetSubHandles(
                                        DP_RMD_Object_Handle         object_handle,
                                        DP_RMD_RETRIEVAL_TYPE        metadata_retrieval_type,
                                        DP_RMD_METADATA_PROPERTIES   metadata_sub_property,
                                        uint32_t                     start_index,
                                        uint32_t                     *p_num_handle_requested,
                                        DP_RMD_Object_Handle         *p_metadata_sub_handle)
{
    DP_RMD_STATUS   dp_rmd_status = DP_RMD_STATUS_NOT_OK;

    RMD_DECLARE_FUNCTION("MDM_RMD_GetDataSetSubHandles");
    RMD_LOG_FN_ENTRY();

    dp_rmd_status = RMD_MDA_CMDC_RetrieveAssetObjectHandles(object_handle, metadata_retrieval_type,metadata_sub_property,
                                                start_index,p_num_handle_requested,p_metadata_sub_handle);

    RMD_LOG_FN_EXIT(dp_rmd_status);
    return (dp_rmd_status);
}


/******************************************************************************
 *  Function Name : RMD_MDA_RetrieveMetaData
 *****************************************************************************/
 /*!
 *  \brief            Based on the source the asset info is retrieved
 *
 *  \param[in]        retrieval_source      - Source details for the data retrieval
 *  \param[in]        client_src_handle    - Unique handle returned bt MDA once the index
 *                                           data was requested and available
 *  \param[in]        num_of_assets         - Number of assets requested
 *  \param[in]        client_retrieval_data   - Parameter specific to source required
 *                                              for data retrieval
 *
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
DP_RMD_STATUS RMD_MDA_RetrieveMetaData(_in_ DP_RMD_RETRIEVAL_SOURCE    retrieval_source,
                                            _in_ DP_RMD_Object_Handle*      object_handle,
                                            _in_out_ DP_RMD_DATA *          p_req_metadata,
                                            _in_ ULONG                      start_index,
                                            _in_ ULONG                      num_elements)
{
    DP_RMD_STATUS dp_rmd_status       = DP_RMD_STATUS_NOT_OK;
    RMD_MDA_IN_METADATA_RETRIEVAL_INFO retrieval_info;

    RMD_DECLARE_FUNCTION("RMD_MDA_RetrieveMetaData");
    RMD_LOG_FN_ENTRY();

    switch(retrieval_source)
    {
        case DP_RMD_RETRIEVAL_SOURCE_CMDC:
        {
            retrieval_info.start_index = start_index;
            retrieval_info.num_of_elements = (uint32_t*)&num_elements;
            retrieval_info.p_req_metadata = p_req_metadata;
            retrieval_info.p_object_handle = object_handle;
            dp_rmd_status = RMD_MDA_CMDC_RetrieveMetadata(&retrieval_info);
        }
        break;

        default:
            RMD_LOG_WARN(("Retrieval Source not handled"));
        break;
    }

    RMD_LOG_FN_EXIT(dp_rmd_status);
    return(dp_rmd_status);
}


/******************************************************************************
 *  Function Name : RMD_MDA_DestroyMetadataSet
 *****************************************************************************/
 /*!
 *  \brief            Based on the source Destroy the Metadata Handle.
 *
 *  \param[in]        metadata_handle        - Metadata Handle to be Destroyed
 *  \param[in]        mdm_ret_src      - Source details for the data retrieval
 *
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
DP_RMD_STATUS RMD_MDA_DestroyMetadataSet(
                    DP_RMD_MetadataSet_Handle               metadata_handle,
                    DP_RMD_RETRIEVAL_SOURCE                 mdm_ret_src)
{
    DP_RMD_STATUS   dp_rmd_status = DP_RMD_STATUS_NOT_OK;

    RMD_DECLARE_FUNCTION("RMD_MDA_DestroyMetadataSet");
    RMD_LOG_FN_ENTRY();

    switch(mdm_ret_src)
    {
        case DP_RMD_RETRIEVAL_SOURCE_CMDC:
        {
            dp_rmd_status = RMD_MDA_CMDC_DestroyMetadataSet(metadata_handle);
        }
        break;

        default:
            RMD_LOG_WARN(("Retrieval Source not handled"));
        break;
    }

    RMD_LOG_FN_EXIT(dp_rmd_status);
    return(dp_rmd_status);
}



/******************************************************************************
 *  Function Name : RMD_MDA_CancelMetadataRequest
 *****************************************************************************/
 /*!
 *  \brief            Based on the source Cancel the Request Metadata
 *
 *  \param[in]        cm_session_handle        - CM Session handle
 *  \param[in]        retrieval_source      - Source details for the data retrieval
 *
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
DP_RMD_STATUS RMD_MDA_CancelMetadataRequest(
                                uint32_t                  cm_session_handle,
                                DP_RMD_RETRIEVAL_SOURCE   retrieval_source)
{
    DP_RMD_STATUS dp_rmd_status = DP_RMD_STATUS_NOT_OK;

    RMD_DECLARE_FUNCTION("RMD_MDA_CancelMetadataRequest");
    RMD_LOG_FN_ENTRY();

    switch(retrieval_source)
    {
        case DP_RMD_RETRIEVAL_SOURCE_CMDC:
        {
            dp_rmd_status = RMD_MDA_CMDC_CancelRequest(cm_session_handle);
        }
        break;

        case DP_RMD_RETRIEVAL_SOURCE_PPS:
        {
            dp_rmd_status = RMD_MDA_PPS_CancelRequest(cm_session_handle);
        }
        break;

        default:
            RMD_LOG_WARN(("Retrieval Source not handled"));
        break;
    }

    RMD_LOG_FN_EXIT(dp_rmd_status);
    return(dp_rmd_status);
}

DP_RMD_STATUS RMD_MDA_DestroyMetadataRequest(
                                DP_RMD_RETRIEVAL_SOURCE     retrieval_source,
                                DP_RMD_REQUEST_INFO_NODE   *request_node)
{
    DP_RMD_STATUS dp_rmd_status = DP_RMD_STATUS_NOT_OK;

    RMD_DECLARE_FUNCTION("RMD_MDA_DestroyMetadataRequest");
    RMD_LOG_FN_ENTRY();

    switch(retrieval_source)
    {
        case DP_RMD_RETRIEVAL_SOURCE_CMDC:
        {
            dp_rmd_status = RMD_MDA_CMDC_DestroyRequest(request_node);
        }
        break;

        case DP_RMD_RETRIEVAL_SOURCE_PPS:
        {
            dp_rmd_status = RMD_MDA_PPS_DestroyRequest(request_node);
        }
        break;

        case DP_RMD_RETRIEVAL_SOURCE_LOCAL_PVR:
        {
            dp_rmd_status = RMD_MDA_PVR_DestroyRequest(request_node);
        }
        break;

        default:
            RMD_LOG_WARN(("Retrieval Source :%u not handled", retrieval_source));
        break;
    }

    RMD_LOG_FN_EXIT(dp_rmd_status);
    return(dp_rmd_status);
}


/******************************************************************************
 *  Function Name : RMD_MDA_CreateContentIdentifierForChannel
 *****************************************************************************/
 /*!
 *  \brief            This function create the content Identifier for Channel
 *                    Based on the channel locator/handle & content_source.
 *                    Note that it is responsibilty of the caller to destroy the
 *                      *content_idenifier by using DP_Free().
 *
 *  \param[in]       content_source      -  Content Source
 *
 *  \param[in]       channel_handle      -  channel handle
 *
 *  \param[out]      content_idenifier   -  content identifier
 *
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
DP_RMD_STATUS RMD_MDA_CreateContentIdentifierForChannel(
                                CU_CONTENT_SOURCE     content_source,
                                SYSTEMLOCATOR_Handle  channel_handle,
                                uint8_t               **content_idenifier)
{
    STATUS              status = ERROR;
    SYSTEM_STATUS       system_status = SYSTEMLOCATOR_STATUS_FAILED;
    DP_RMD_STATUS       dp_rmd_status = DP_RMD_STATUS_NOT_OK;
    CU_CMDC_SERVICE_REF cmdc_serv_ref = {NULL, NULL};
    CU_SERVICE_REF      serv_ref = {0};
    void *              content_data = NULL;
    uint32_t            cmdc_property =0U;

    RMD_DECLARE_FUNCTION("RMD_MDA_CreateContentIdentifierForChannel");
    RMD_LOG_FN_ENTRY();

    RMD_LOG_INFO1(("channel_handle 0x%X",channel_handle));

    do
    {
        /*
         * Extract the service triplet from the locator and create the
         * contnet identifier
         */

        /* Extract Service ID */
        system_status = SYSTEMLOCATOR_GetIntegerProperty(
                                                    channel_handle,
                                                    SYSTEMLOCATOR_PROPID_I_SERVICE_ID,
                                                    &cmdc_property);
        if(SYSTEMLOCATOR_STATUS_OK != system_status)
        {
            RMD_LOG_ERROR(("Retrieving Service Id failed with status %u",system_status));
            break;
        }

        serv_ref.service_id = (USHORT)cmdc_property;

        /* Extract Tansport Stream ID */
        system_status = SYSTEMLOCATOR_GetIntegerProperty(
                                                        channel_handle,
                                                        SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,
                                                        &cmdc_property);
        if(SYSTEMLOCATOR_STATUS_OK != system_status)
        {
            RMD_LOG_ERROR(("Retrieving Transport Id failed with status %u",system_status));
            break;
        }

        serv_ref.transport_stream_id = (USHORT)cmdc_property;

        /* Extract Original Network ID */
        system_status = SYSTEMLOCATOR_GetIntegerProperty(
                                                        channel_handle,
                                                        SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,
                                                        &cmdc_property);
        if(SYSTEMLOCATOR_STATUS_OK != system_status)
        {
            RMD_LOG_ERROR(("Retrieving Network Id failed with status %u",system_status));
            break;
        }

        serv_ref.original_network_id = (USHORT)cmdc_property;

        if(CU_CONTENT_SOURCE_CMDC == content_source)
        {
            cmdc_serv_ref.service_ref= &serv_ref;
            cmdc_serv_ref.service_identifier_string = NULL;

            content_data = (void *)&cmdc_serv_ref;
        }
        else if(CU_CONTENT_SOURCE_LOCAL == content_source)
        {
            content_data = (void *)&serv_ref;
        }
        else
        {
            RMD_LOG_ERROR(("content_source Not supported. content_source 0x%X",
                        content_source));
            break;
        }

        *content_idenifier = (UBYTE *)
            DP_Malloc(sizeof(UBYTE) * DP_RMD_MAX_IDENTIFIER_LENGTH);
        if (NULL != *content_idenifier)
        {
            memset(*content_idenifier,
                    0x00,
                    sizeof(UBYTE) * DP_RMD_MAX_IDENTIFIER_LENGTH);

            /* Create the Content Identifier for given Source & Data */
            status = CU_CreateContentIdentifier(
                                        content_source,
                                        CU_CONTENT_TYPE_SERVICE,
                                        content_data,
                                        *content_idenifier,
                                        DP_RMD_MAX_IDENTIFIER_LENGTH);
            if(OK != status)
            {
                DP_Free(*content_idenifier);
                *content_idenifier = NULL;

                RMD_LOG_ERROR(("Creating Content Identifier failed"));
                break;
            }

            RMD_LOG_INFO1(("Content Identifier for channel locator %s",
                            *content_idenifier));

            dp_rmd_status = DP_RMD_STATUS_OK;
        }
    }while(false);

    RMD_LOG_FN_EXIT(dp_rmd_status);
    return (dp_rmd_status);
}

/******************************************************************************
 *  Function Name : RMD_MDA_DestroyResponse
 *****************************************************************************/
 /*!
 *  \brief            This function destroys the response handle.
 *
 *  \param[in]        source-> cmdc or mrdvr or other
 *  \param[in]        response_handle
 *
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
DP_RMD_STATUS RMD_MDA_DestroyResponse(
                                            DP_RMD_RETRIEVAL_SOURCE     retrieval_source,
                                            DP_RMD_Response_Handle      response_handle)
{
    DP_RMD_STATUS   dp_rmd_status = DP_RMD_STATUS_NOT_OK;

    RMD_DECLARE_FUNCTION("RMD_MDA_DestroyResponse");
    RMD_LOG_FN_ENTRY();

    if (DP_RMD_RETRIEVAL_SOURCE_CMDC == retrieval_source)
    {
        dp_rmd_status = RMD_MDA_CMDC_DestroyResponse(response_handle);
    }
    else if (DP_RMD_RETRIEVAL_SOURCE_PPS == retrieval_source)
    {
        dp_rmd_status = RMD_MDA_PPS_DestroyResponse(response_handle);
    }
    else
    {
        RMD_LOG_WARN(("Retrieval Source not handled:%u",retrieval_source));
    }

    RMD_LOG_FN_EXIT(dp_rmd_status);
    return (dp_rmd_status);
}


/******************************************************************************
 *  Function Name : RMD_MDA_APIMdmGetNumDataSet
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
DP_RMD_STATUS  RMD_MDA_APIMdmGetNumDataSet( DP_RMD_Object_Handle         generic_handle,
                                    DP_RMD_RETRIEVAL_TYPE        metadata_retrieval_type,
                                    DP_RMD_METADATA_PROPERTIES   metadata_prop_type,
                                    uint32_t                     *p_num_objects)
{
   DP_RMD_STATUS    rmd_mdm_status = DP_RMD_STATUS_NOT_OK;

   RMD_DECLARE_FUNCTION("APIMdmGetNumDataSet");
   RMD_LOG_FN_ENTRY();

   RMD_LOG_PARAMS(("generic_handle 0x%X metadata_prop_type 0x%X",
                                    generic_handle,metadata_prop_type));

    if((DP_RMD_INVALID_HANDLE == generic_handle) ||
       ((metadata_prop_type <= DP_RMD_METADATA_PROPERTIES_START) ||
       (metadata_prop_type >= DP_RMD_METADATA_PROPERTIES_LAST_VALUE)) ||
       (NULL == p_num_objects))
    {
        rmd_mdm_status = DP_RMD_STATUS_INVALID_PARAMETER;
    }
    else
    {
        rmd_mdm_status = RMD_MDA_CMDC_RetrieveAssetObjectCount(generic_handle,metadata_retrieval_type,
                                                                        metadata_prop_type,p_num_objects);
        if(DP_RMD_STATUS_OK  == rmd_mdm_status)
        {
            rmd_mdm_status = DP_RMD_STATUS_OK;
            RMD_LOG_INFO1(("Number of objects for handle 0x%X is 0x%X",
                                                    generic_handle,*p_num_objects));
        }
    }

    RMD_LOG_FN_EXIT(rmd_mdm_status);
    return (rmd_mdm_status);
}


/*******************************************************************************
 *
 *  Function Name : RMD_MDA_RequestMetadata
 *  Description   : This function invokes various agent interface for requesting
 *                  metadata based on agent selectd. Currently supported agent
 *                  is CMDC, in future this shall support local-PVR as well.
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_RMD_STATUS_OK - if request to agent is succesful.
 *                  DP_RMD_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
DP_RMD_STATUS RMD_MDA_RequestMetadata(
                                DP_RMD_REQUEST_INFO_NODE       *request_node)
{
    DP_RMD_STATUS   ret_status = DP_RMD_STATUS_NOT_OK;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    switch(request_node->retrieval_source)
    {
        case DP_RMD_RETRIEVAL_SOURCE_CMDC:
        {
            ret_status = RMD_MDA_CMDC_RequestMetaData(request_node);
            break;
        }

        case DP_RMD_RETRIEVAL_SOURCE_PPS:
        {
            ret_status = RMD_MDA_PPSCRequestMetaData(request_node);
            break;
        }

        default:
        {
            RMD_LOG_ERROR(("Unsupported/Invalid retrieval_source = %d",
                           request_node->retrieval_source));
            break;
        }
    }

    RMD_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : RMD_MDA_RegisterWithDiag
 *  Description   : This function initializes DIAG module, and registers RMD
 *                  module as one component to DIAG.
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_RMD_STATUS_OK - if registeration with DIAG succesful.
 *                  DP_RMD_STATUS_NOT_OK - incase of failure.
 *
 ******************************************************************************/
static DP_RMD_STATUS RMD_MDA_RegisterWithDiag(void)
{
    SYSTEM_STATUS   diag_status = DIAG_LOG_STATUS_FAILURE;
    DP_RMD_STATUS   ret_status = DP_RMD_STATUS_NOT_OK;

    diag_status = DIAG_LOG_Init();
    if(DIAG_LOG_STATUS_SUCCESS == diag_status)
    {
        diag_status = DIAG_LOG_RegisterTraceSegment(RMD_COMP_NAME,
                                                    RMD_COMP_NAME_LEN,
                                                    NULL,
                                                    &g_rmd_logging_id);
        if(DIAG_LOG_STATUS_SUCCESS == diag_status)
        {
            ret_status = DP_RMD_STATUS_OK;
        }
        else
        {
            DIAG_LOG_Term();
        }
    }

    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : RMD_MDA_InitAgent
 *  Description   : This function initializes various agents required for RMD.
 *                  Currently supported agents are CMDC, Local PVR.
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_RMD_STATUS_OK - if atleast one agent init succesful.
 *                  DP_RMD_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
DP_RMD_STATUS RMD_MDA_InitAgent(void)
{
    DP_RMD_STATUS   ret_status = DP_RMD_STATUS_OK;
    DP_RMD_STATUS   int_status = DP_RMD_STATUS_NOT_OK;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    RMD_MDA_RegisterWithDiag();

    int_status = RMD_MDA_CMDCAgentInit();
    if(DP_RMD_STATUS_OK != int_status)
    {
        RMD_LOG_ERROR(("RMD_MDA_CMDCAgentInit failed, status = 0x%X", int_status));
    }

    int_status = RMD_MDA_PPSCAgentInit();
    if(DP_RMD_STATUS_OK != int_status)
    {
        RMD_LOG_ERROR(("RMD_MDA_PPSCAgentInit failed, status = 0x%X", int_status));
    }

    RMD_LOG_FN_EXIT(ret_status);
    return ret_status;
}


