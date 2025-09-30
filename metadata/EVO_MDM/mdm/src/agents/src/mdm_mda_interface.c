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
*  Project Name         : MDM
*  Task/Module Name     : CM interface to MDA
*  File Name            : mdm_mda_interface.c
*  Author               : Pooja S
*  Originated           : 28/01/13
*
*  Description          : This file will have all the internal MDM implementation
*                         for MDA(MetaDataAgent)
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

/* MDM API Includes  */
#include "apiofs.h"
#include "apitype.h"
#include "apimdm.h"

/* External includes */
#include "content_util.h"

/* MDM Internal Includes */
#include "mdm_internal.h"
#include "mdm_log.h"
#include "mdm_interface.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_client_interface.h"
#include "mdm_mda_interface.h"
#include "mdm_mda_http.h"
#include "mdm_mda_cmdc.h"
#include "mdm_mdxcim_interface.h"
#include "mdm_rmd_client.h"
#include "mdm_rmd_client_internal.h"
#include "mdm_mda_pcdb.h"
#include "mdm_mda_mrdvr.h"
#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif /* ENABLE_LP64_SUPPORT */

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830*/

/* name of the xml file for channel logo */
#define MDM_XML_FILE_NAME ("file://channel_logo_sample.xml")

static MDM_INT_STATUS MDM_MDA_RequestAssetInfoAsFile(
                                        uint32_t                    cm_session_handle,
                                        API_MDM_RETRIEVAL_SOURCE    retrieval_source,
                                        MDM_CM_METADATA_CALLBACK    file_status_callbk,
                                        void*                       client_src_data);

static MDM_INT_STATUS MDM_MDA_RequestAssetInfoAsChunk(
                                        uint32_t                  cm_session_handle,
                                        API_MDM_RETRIEVAL_SOURCE  retrieval_source,
                                        void *                    file_status_callbk,
                                        void*                     client_src_data);

static void MDM_MDA_Sourcestatus_Callbk(
                                API_MDM_RETRIEVAL_SOURCE source_type,
                                MDM_INT_SOURCE_STATUS    mdm_source_status);

static MDM_MDA_SOURCE_STATUS_CALLBACK f_source_status_callbk;

/******************************************************************************
 *  Function Name : MDM_MDA_Sourcestatus_Callbk
 *****************************************************************************/
 /*!
 *  \brief            This is to CM callback for any SOurce status change
 *
 *  \param[in]        source_type - Source that needs to be initialised
 *  \param[in]        mdm_source_details - source details
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_STATUS_OK - Request executed successfully.
 *                    MDM_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static void MDM_MDA_Sourcestatus_Callbk(
                            API_MDM_RETRIEVAL_SOURCE source_type,
                            MDM_INT_SOURCE_STATUS    mdm_source_status)
{
    MDM_DECLARE_FUNCTION("MDM_MDA_Sourcestatus_Callbk");
    MDM_LOG_FN_ENTRY();

    if(NULL != f_source_status_callbk)
    {
        f_source_status_callbk(
                                source_type,
                                mdm_source_status);
    }

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MDM_MDA_Init
 *****************************************************************************/
 /*!
 *  \brief            This is to initialse MDA according to source
 *
 *  \param[in]        source_type - Source that needs to be initialised
 *  \param[in]        source_status_callbk - callback to be initiated on source status change
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_STATUS_OK - Request executed successfully.
 *                    MDM_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_Init(
                            API_MDM_RETRIEVAL_SOURCE        source_type,
                            MDM_MDA_SOURCE_STATUS_CALLBACK  source_status_callbk)
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_MDA_Init");
    MDM_LOG_FN_ENTRY();

    f_source_status_callbk = source_status_callbk;

    switch(source_type)
    {
        case API_MDM_RETRIEVAL_SOURCE_HTTP:
        {
            mdm_status = MDM_MDA_HTTP_Init(
                (MDM_MDA_SOURCE_STATUS_CALLBACK)MDM_MDA_Sourcestatus_Callbk);
        }
        break;

        case API_MDM_RETRIEVAL_SOURCE_MHC:
        {
            mdm_status = MDM_INT_STATUS_OK;
        }
        break;

        default:
        {
            MDM_LOG_ERROR(("Invalid Retrival Source Type. Source Type: 0x%X",
                                source_type));
            mdm_status = MDM_INT_STATUS_NOT_OK;
        }
        break;
    }


    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_Initialise
 *****************************************************************************/
 /*!
 *  \brief            This is to initialse MDA according to source once the task is UP
 *
 *  \param[in]        source_type - Source that needs to be initialised
 *  \param[in]        num_of_clients - Number of clients for the source

 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_STATUS_OK - Request executed successfully.
 *                    MDM_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_Initialise(
                                API_MDM_RETRIEVAL_SOURCE    source_type,
                                uint32_t                    num_of_clients)
{
    MDM_INT_STATUS       mdm_status = MDM_INT_STATUS_OK;
    static bool          init_complete    = false;

    MDM_DECLARE_FUNCTION("MDM_MDA_Initialise");
    MDM_LOG_FN_ENTRY();

    switch(source_type)
    {
        case API_MDM_RETRIEVAL_SOURCE_CMDC:
        {
            if (!init_complete)
            {
                mdm_status = MDM_MDA_CMDC_Init(num_of_clients);
                if(MDM_INT_STATUS_OK != mdm_status)
                {
                    MDM_LOG_FATAL(("Failed to Init CMDC"));
                    mdm_status = MDM_INT_STATUS_NOT_OK;
                }
                /* Map CMDC Properties with MDM */
                MDM_MDA_MapMDMPropertiesToCMDCProperties();
                MDM_MDA_MapMDMFilterPropToCMDCFilterProp();
                MDM_MDA_MapMDMRetrievalTypeToCMDCRetrievalType();
                MDM_MDA_MapMDMSortParamToCMDCSortParam();
                MDM_MDA_MapMDMSortOrderToCMDCSortDirection();

                init_complete = true;
            }
        }
        break;

        case API_MDM_RETRIEVAL_SOURCE_MRDVR:
        {
#if 0 // TDB
            mdm_status = MDM_MDA_InitializeMRDVR();
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to Initialize MRDVR"));
                mdm_status = MDM_INT_STATUS_NOT_OK;
            }
#endif /* #if 0 */

        }
        break;

        case API_MDM_RETRIEVAL_SOURCE_PCDB:
        {
            mdm_status = MDM_MDA_PCDB_Initialize();
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to Init PCDB"));
                mdm_status = MDM_INT_STATUS_NOT_OK;
            }

        }
        break;

        case API_MDM_RETRIEVAL_SOURCE_CACHE:
        {
            mdm_status = MDM_MDA_CACHE_Initialize();
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to Init CACHE"));
                mdm_status = MDM_INT_STATUS_NOT_OK;
            }
        }
        break;

        default:
        break;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_RequestAssetInfo
 *****************************************************************************/
 /*!
 *  \brief            Based on the filter parameters, the request for Asset Information
 *                    will be initiated. Depending on the source and the acquisition mode,
 *                    the index file will be acquired
 *
 *  \param[in]        cm_session_handle     - CM Session handle
 *  \param[in]        retrieval_source      - Source details for the data retrieval
 *  \param[in]        retrieval_mode        - Data Retrieval mode: File/Chunk
 *  \param[in]        file_status_callbk    - Callback that needs to be invoked on
 *                                            index file retrieval - Success/Failure
 *  \param[in]        client_src_data       - Filter parameter specific to source required
 *                                              for data acquisition
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_RequestAssetInfo(
                        uint32_t                    cm_session_handle,
                        API_MDM_RETRIEVAL_SOURCE    retrieval_source,
                        MDM_TOC_RETRIEVAL_MODE      retrieval_mode,
                        void *                      file_status_callbk,
                        void*                       client_src_data)
{
    MDM_INT_STATUS  mdm_status       = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_MDA_RequestAssetInfo");
    MDM_LOG_FN_ENTRY();

    switch(retrieval_mode)
    {
        case MDM_TOC_RETRIEVAL_MODE_FILE:
        {
            mdm_status = MDM_MDA_RequestAssetInfoAsFile(
                                                        cm_session_handle,
                                                        retrieval_source,
                                                        (MDM_CM_METADATA_CALLBACK)file_status_callbk,
                                                        client_src_data);
        }
        break;

        case MDM_TOC_RETRIEVAL_MODE_CHUNK:
        case MDM_TOC_RETRIEVAL_MODE_RMD:
        {
            mdm_status = MDM_MDA_RequestAssetInfoAsChunk(
                                                    cm_session_handle,
                                                    retrieval_source,
                                                    file_status_callbk,
                                                    client_src_data);
        }
        break;

        default:
            MDM_LOG_WARN(("Retrieval mode not handled"));
        break;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_RequestAssetInfoAsFile
 *****************************************************************************/
 /*!
 *  \brief            Based on the filter parameters the asset information is
 *                    requested as a file
 *
 *  \param[in]        cm_session_handle     - CM Session handle
 *  \param[in]        retrieval_source      - Source details for the data retrieval
 *  \param[in]        file_status_callbk    - Callback that needs to be invoked on
 *                                            index file retrieval - Success/Failure
 *  \param[in]        client_src_data       - Filter parameter specific to source required
 *                                            for data acquisition
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_RequestAssetInfoAsFile(
                                        uint32_t                    cm_session_handle,
                                        API_MDM_RETRIEVAL_SOURCE    retrieval_source,
                                        MDM_CM_METADATA_CALLBACK    file_status_callbk,
                                        void*                       client_src_data)
{
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_PL_TOC_FILE_ACQUIRED toc_file_acq;

    MDM_DECLARE_FUNCTION("MDM_MDA_RequestAssetInfoAsFile");
    MDM_LOG_FN_ENTRY();

    cm_session_handle = cm_session_handle;
    file_status_callbk= file_status_callbk;
    client_src_data = client_src_data;

    switch(retrieval_source)
    {
        case API_MDM_RETRIEVAL_SOURCE_MHC:
        {
            toc_file_acq.session_handle = cm_session_handle;
            toc_file_acq.file_name = (uint8_t*)MDM_XML_FILE_NAME;
            file_status_callbk(cm_session_handle, 0U, MDM_INT_EV_TOC_FILE_ACQUIRED, &toc_file_acq, sizeof(toc_file_acq));
            mdm_status = MDM_INT_STATUS_OK;
        }
        break;

        default:
            MDM_LOG_WARN(("Retrieval Source not handled"));
        break;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_RequestAssetInfoAsChunk
 *****************************************************************************/
 /*!
 *  \brief            Based on the filter parameters the asset information is
 *                    requested chunk by chunk
 *
 *  \param[in]        cm_session_handle        - CM Session handle
 *  \param[in]        retrieval_source      - Source details for the data retrieval
 *  \param[in]        file_status_callbk    - Callback that needs to be invoked on
 *                                            index file retrieval - Success/Failure
 *  \param[in]        client_src_data       - Filter parameter specific to source required
 *                                            for data acquisition
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_RequestAssetInfoAsChunk(
                uint32_t                    cm_session_handle,
                API_MDM_RETRIEVAL_SOURCE    retrieval_source,
                void *                      file_status_callbk,
                void*                       client_src_data)
{
    MDM_INT_STATUS mdm_status       = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_MDA_RequestAssetInfoAsChunk");
    MDM_LOG_FN_ENTRY();

    switch(retrieval_source)
    {
        case API_MDM_RETRIEVAL_SOURCE_CMDC:
        {
            mdm_status = MDM_MDA_CMDC_RequestAssetInfo(
                                                    cm_session_handle,
                                                    (MDM_CM_METADATA_CALLBACK)file_status_callbk,
                                                    client_src_data);
        }
        break;

        case API_MDM_RETRIEVAL_SOURCE_MRDVR:
        {
            mdm_status = MDM_MDA_PerformRequestToMRDVR(
                                                    cm_session_handle,
                                                    (MDM_CM_METADATA_CALLBACK)file_status_callbk,
                                                    client_src_data);
        }
        break;

        case API_MDM_RETRIEVAL_SOURCE_PCDB:
        {
            mdm_status = MDM_MDA_PCDB_PerformRequest(
                                                    cm_session_handle,
                                                    (MDM_CM_METADATA_CALLBACK)file_status_callbk,
                                                    client_src_data);
        }
        break;


        case API_MDM_RETRIEVAL_SOURCE_HTTP:
        {
            mdm_status = MDM_MDA_HTTP_RequestAssetInfo(
                                                    cm_session_handle,
                                                    (MDM_MDA_ASSET_DOWNLOAD_STATUS_CALLBACK)file_status_callbk,
                                                    client_src_data);
        }
        break;

        default:
            MDM_LOG_WARN(("Retrieval Source not handled"));
        break;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}
/******************************************************************************
 *  Function Name : MDM_MDA_RequestAssetInfoMediaList
 *****************************************************************************/
 /*!
 *  \brief            Based on the filter parameters the asset information is
 *                    requested chunk by chunk
 *
 *  \param[in]        cm_session_handle        - CM Session handle
 *  \param[in]        retrieval_source      - Source details for the data retrieval
 *  \param[in]        file_status_callbk    - Callback that needs to be invoked on
 *                                            index file retrieval - Success/Failure
 *  \param[in]        client_src_data       - Filter parameter specific to source required
 *                                            for data acquisition
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_RequestAssetInfoMediaList( 
                                        uint32_t    client_src_handle,
                                        uint32_t    session_handle)
{
    MDM_INT_STATUS mdm_status  = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_MDA_RequestAssetInfoMediaList");
    MDM_LOG_FN_ENTRY();

    mdm_status = MDM_MDA_HTTP_RetrieveMediaListChunk( client_src_handle,session_handle);


    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_RetrieveAssetObjectCount
 *****************************************************************************/
 /*!
 *  \brief            Based on the source the asset object count is retrieved
 *                    Only applicable for CMDC source
 *
 *  \param[in]        cm_session_handle        - CM Session handle
 *  \param[in]        retrieval_source      - Source details for the data retrieval
 *  \param[in]        client_src_handle    - Unique handle returned bt MDA once the index
 *                                           data was requested and available
 *  \param[in]        client_retrieval_data   - Parameter specific to source required
 *                                              for data retrieval
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_RetrieveAssetObjectCount(
                                    uint32_t                    cm_session_handle,
                                    API_MDM_RETRIEVAL_SOURCE    retrieval_source,
#ifdef ENABLE_LP64_SUPPORT
                                                uintptr_t                  client_src_handle,
#else
                                                uint32_t                  client_src_handle,
#endif /* ENABLE_LP64_SUPPORT */
                                    void*                       object_in_params,
                                    uint32_t*                   num_of_objects)
{
    MDM_INT_STATUS mdm_status       = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_MDA_RetrieveAssetObjectCount");
    MDM_LOG_FN_ENTRY();

    switch(retrieval_source)
    {
        case API_MDM_RETRIEVAL_SOURCE_CMDC:
        {
            mdm_status = MDM_MDA_CMDC_RetrieveAssetObjectCount(
                                                cm_session_handle,
                                                client_src_handle,
                                                object_in_params,
                                                num_of_objects);
        }
        break;

        case API_MDM_RETRIEVAL_SOURCE_MRDVR:
        {
            mdm_status = MDM_MDA_GetNumberOfPropertyObjectsFromMRDVR(
                                                object_in_params,
                                                num_of_objects);
        }
        break;

        case API_MDM_RETRIEVAL_SOURCE_PCDB:
        {
            mdm_status = MDM_MDA_PCDB_GetNumberOfPropertyObjects(
                                                object_in_params,
                                                num_of_objects);
        }
        break;

        default:
            MDM_LOG_WARN(("Retrieval Source not handled"));
        break;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_RetrieveAssetObjectHandles
 *****************************************************************************/
 /*!
 *  \brief            Based on the source the asset object handle is retrieved
 *                    Only applicable for CMDC source
 *
 *  \param[in]        cm_session_handle        - CM Session handle
 *  \param[in]        retrieval_source      - Source details for the data retrieval
 *  \param[in]        client_src_handle    - Unique handle returned bt MDA once the index
 *                                           data was requested and available
 *  \param[in]        client_retrieval_data   - Parameter specific to source required
 *                                              for data retrieval
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_MDA_RetrieveAssetObjectHandles(
                                uint32_t    cm_session_handle,
                                API_MDM_RETRIEVAL_SOURCE    retrieval_source,
                                uintptr_t                  client_src_handle,
                                void*                       obj_handle_in_params,
                                uint32_t                    *p_num_handle_requested,
                                API_MDM_Object_Handle       *p_metadata_sub_handle)
#else
MDM_INT_STATUS MDM_MDA_RetrieveAssetObjectHandles(
                                uint32_t                    cm_session_handle,
                                API_MDM_RETRIEVAL_SOURCE    retrieval_source,
                                uint32_t                  client_src_handle,
                                void*                       obj_handle_in_params,
                                uint32_t                    *p_num_handle_requested,
                                API_MDM_Object_Handle       *p_metadata_sub_handle)
#endif /* ENABLE_LP64_SUPPORT */
{
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_MDA_RetrieveAssetObjectHandles");
    MDM_LOG_FN_ENTRY();

    switch(retrieval_source)
    {
        case API_MDM_RETRIEVAL_SOURCE_CMDC:
        {
            mdm_status = MDM_MDA_CMDC_RetrieveAssetObjectHandles(
                                                    cm_session_handle,
                                                    client_src_handle,
                                                    obj_handle_in_params,
                                                    p_num_handle_requested,
                                                    p_metadata_sub_handle);
        }
        break;

        case API_MDM_RETRIEVAL_SOURCE_MRDVR:
        {
            mdm_status = MDM_MDA_GetDataSetSubHandlesFromMRDVR(
                                                obj_handle_in_params,
                                                p_num_handle_requested,
                                                p_metadata_sub_handle);
        }
        break;

        case API_MDM_RETRIEVAL_SOURCE_PCDB:
        {
            mdm_status = MDM_MDA_PCDB_GetDataSetSubHandles(
                                                obj_handle_in_params,
                                                p_num_handle_requested,
                                                p_metadata_sub_handle);

        }
        break;


        default:
            MDM_LOG_WARN(("Retrieval Source not handled"));
        break;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_RetrieveAssetInfo
 *****************************************************************************/
 /*!
 *  \brief            Based on the source the asset info is retrieved
 *
 *  \param[in]        cm_session_handle        - CM Session handle
 *  \param[in]        retrieval_source      - Source details for the data retrieval
 *  \param[in]        client_src_handle    - Unique handle returned bt MDA once the index
 *                                           data was requested and available
 *  \param[in]        num_of_assets         - Number of assets requested
 *  \param[in]        client_retrieval_data   - Parameter specific to source required
 *                                              for data retrieval
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_MDA_RetrieveAssetInfo(
                                        uint32_t                    cm_session_handle,
                                        API_MDM_RETRIEVAL_SOURCE    retrieval_source,
                                                uintptr_t                  client_src_handle,
                                        uint32_t*                   num_of_assets,
                                        void*                       retrieval_in_params,
                                        void*                       retrieval_out_params)

#else
MDM_INT_STATUS MDM_MDA_RetrieveAssetInfo(
                                        uint32_t                    cm_session_handle,
                                        API_MDM_RETRIEVAL_SOURCE    retrieval_source,
                                                uint32_t                  client_src_handle,
                                        uint32_t*                   num_of_assets,
                                        void*                       retrieval_in_params,
                                        void*                       retrieval_out_params)
#endif /* ENABLE_LP64_SUPPORT */
{
    MDM_INT_STATUS mdm_status       = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_MDA_RetrieveAssetInfo");
    MDM_LOG_FN_ENTRY();

    switch(retrieval_source)
    {
        case API_MDM_RETRIEVAL_SOURCE_CMDC:
        {
            mdm_status = MDM_MDA_CMDC_RetrieveAssetInfo(
                                                    cm_session_handle,
                                                    client_src_handle,
                                                    num_of_assets,
                                                    retrieval_in_params,
                                                    retrieval_out_params);
        }
        break;

        case API_MDM_RETRIEVAL_SOURCE_MRDVR:
        {
            mdm_status = MDM_MDA_RetrieveMetadataFromMRDVR(
                                                    client_src_handle,
                                                    num_of_assets,
                                                    retrieval_in_params,
                                                    retrieval_out_params);
        }
        break;

        case API_MDM_RETRIEVAL_SOURCE_PCDB:
        {
            mdm_status = MDM_MDA_PCDB_RetrieveMetadata(
                                                client_src_handle,
                                                num_of_assets,
                                                retrieval_in_params,
                                                retrieval_out_params);
        }
        break;

        default:
            MDM_LOG_WARN(("Retrieval Source not handled"));
        break;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_RetrieveMetadataByName
 *****************************************************************************/
 /*!
 *  \brief            Based on the source the asset info is retrieved Property
 *                      by Name.
 *
 *  \param[in]        cm_session_handle        - CM Session handle
 *  \param[in]        retrieval_source      - Source details for the data retrieval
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
MDM_INT_STATUS MDM_MDA_RetrieveMetadataByName(
                            uint32_t                    cm_session_handle,
                            API_MDM_RETRIEVAL_SOURCE    retrieval_source,
#ifdef ENABLE_LP64_SUPPORT
                                                uintptr_t                  client_src_handle,
#else
                                                uint32_t                  client_src_handle,
#endif /* ENABLE_LP64_SUPPORT */
                            void*                       name_medata_param)
{
    MDM_INT_STATUS mdm_status       = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_MDA_RetrieveMetadataByName");
    MDM_LOG_FN_ENTRY();

    switch(retrieval_source)
    {
        case API_MDM_RETRIEVAL_SOURCE_CMDC:
        {
            mdm_status = MDM_MDA_RetrieveMetadataByNameFromCMDC(
                                                    cm_session_handle,
                                                    client_src_handle,
                                                    name_medata_param);
        }
        break;

        default:
            MDM_LOG_WARN(("Retrieval Source not handled"));
        break;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_DestroyAssetInfoResponse
 *****************************************************************************/
 /*!
 *  \brief            Based on the source the assetinfo response is cleared
 *
 *  \param[in]        cm_session_handle        - CM Session handle
 *  \param[in]        retrieval_source      - Source details for the data retrieval
 *  \param[in]        client_src_handle     - Unique handle returned bt MDA once the index
 *                                              data was requested and available
 *  \param[in]        destroy_type          - For Destroy request & Clear the Response
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_DestroyAssetInfoResponse(
                                                uint32_t                  cm_session_handle,
                                                API_MDM_RETRIEVAL_SOURCE  retrieval_source,
#ifdef ENABLE_LP64_SUPPORT
                                                uintptr_t                  client_src_handle,
#else
                                                uint32_t                  client_src_handle,
#endif /* ENABLE_LP64_SUPPORT */
                                                MDM_MDA_DESTROY_TYPE      destroy_type)
{
    MDM_INT_STATUS mdm_status       = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_MDA_DestroyAssetInfoResponse");
    MDM_LOG_FN_ENTRY();

    switch(retrieval_source)
    {
        case API_MDM_RETRIEVAL_SOURCE_CMDC:
        {
            mdm_status = MDM_MDA_CMDC_DestroyAssetInfoResponse(
                                                cm_session_handle,
                                                client_src_handle,
                                                destroy_type);
        }
        break;

        case API_MDM_RETRIEVAL_SOURCE_MRDVR:
        {
           mdm_status = MDM_MDA_ClearRequestResponseFromMRDVR(
                                                client_src_handle,
                                                destroy_type);
        }
        break;

        default:
            MDM_LOG_WARN(("Retrieval Source not handled"));
        break;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_DestroyMetadataSet
 *****************************************************************************/
 /*!
 *  \brief            Based on the source Destroy the Metadata Handle.
 *
 *  \param[in]        metadata_handle        - Metadata Handle to be Destroyed
 *  \param[in]        mdm_ret_src      - Source details for the data retrieval
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_DestroyMetadataSet(
                    API_MDM_MetadataSet_Handle              metadata_handle,
                    API_MDM_RETRIEVAL_SOURCE                mdm_ret_src)
{
    MDM_INT_STATUS mdm_status       = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_MDA_DestroyMetadataSet");
    MDM_LOG_FN_ENTRY();

    switch(mdm_ret_src)
    {
        case API_MDM_RETRIEVAL_SOURCE_CMDC:
        {
            mdm_status = MDM_MDA_DestroyMetadataSetForCMDC(metadata_handle);
        }
        break;

        default:
            MDM_LOG_WARN(("Retrieval Source not handled"));
        break;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}



/******************************************************************************
 *  Function Name : MDM_MDA_CancelMetadataRequest
 *****************************************************************************/
 /*!
 *  \brief            Based on the source Cancel the Request Metadata
 *
 *  \param[in]        cm_session_handle        - CM Session handle
 *  \param[in]        retrieval_source      - Source details for the data retrieval
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_CancelMetadataRequest(
                                uint32_t                  cm_session_handle,
                                API_MDM_RETRIEVAL_SOURCE  retrieval_source)
{
    MDM_INT_STATUS mdm_status       = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_MDA_CancelMetadataRequest");
    MDM_LOG_FN_ENTRY();

    switch(retrieval_source)
    {
        case API_MDM_RETRIEVAL_SOURCE_CMDC:
        {
            mdm_status = MDM_MDA_CancelRequesttoCMDC(cm_session_handle);
        }
        break;

        default:
            MDM_LOG_WARN(("Retrieval Source not handled"));
        break;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_DownloadAsset
 *****************************************************************************/
 /*!
 *  \brief            Based on the source the asset is downloaded
 *
 *  \param[in]        cm_session_handle        - CM Session handle
 *  \param[in]        retrieval_source      - Source details for the data retrieval
 *  \param[in]        asset_download_status_callbk    - Callback that needs to be invoked on
 *                                                      asset download - Success/Failure
 *  \param[in]        image_url      - asset info that needs to be downloaded
 *  \param[in]        client_src_data       - Parameter specific to source required
 *                                              for data acquisition
 *  \param[in]        image_priority_type - will tell on which prioriy we have to download
 *                                          the requesting content (LOW,MEDIUM,HIGH)
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_DownloadAsset(
                                        uint32_t                                cm_session_handle,
                                        API_MDM_RETRIEVAL_SOURCE                retrieval_source,
                                        MDM_MDA_ASSET_DOWNLOAD_STATUS_CALLBACK  asset_download_status_callbk,
                                        int8_t*                                 data_to_be_acquired,
                                        void*                                   client_src_data,
                                        MDM_IMAGE_PRIORITY_TYPE                 image_priority_type)
{
    MDM_INT_STATUS mdm_status       = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_MDA_DownloadAsset");
    MDM_LOG_FN_ENTRY();

    switch(retrieval_source)
    {
        case API_MDM_RETRIEVAL_SOURCE_MHC:
        {
        }
        break;

        case API_MDM_RETRIEVAL_SOURCE_HTTP:
        {
            mdm_status = MDM_MDA_HTTP_DownloadAsset(
                                                    cm_session_handle,
                                                    asset_download_status_callbk,
                                                    data_to_be_acquired,
                                                    client_src_data,
                                                    image_priority_type);
        }
        break;

        default:
            MDM_LOG_WARN(("Retrieval Source not handled"));
        break;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_CloseDownload
 *****************************************************************************/
 /*!
 *  \brief            Based on the source the asset is deleted
 *
 *  \param[in]        cm_session_handle     - CM session handle
 *  \param[in]        retrieval_source      - Source details for the data retrieval
 *  \param[in]        client_src_handle     - Unique handle returned bt MDA once the index
 *                                              data was requested and available
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_MDA_CloseDownload(
                                    uint32_t                  cm_session_handle,
                                    API_MDM_RETRIEVAL_SOURCE  retrieval_source,
                                    uintptr_t                  client_src_handle)
#else
MDM_INT_STATUS MDM_MDA_CloseDownload(
                                    uint32_t                  cm_session_handle,
                                    API_MDM_RETRIEVAL_SOURCE  retrieval_source,
                                    uint32_t                  client_src_handle)
#endif /* ENABLE_LP64_SUPPORT */
{
    MDM_INT_STATUS mdm_status       = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_MDA_CloseDownload");
    MDM_LOG_FN_ENTRY();

    switch(retrieval_source)
    {
        case API_MDM_RETRIEVAL_SOURCE_MHC:
        {
        }
        break;

        case API_MDM_RETRIEVAL_SOURCE_HTTP:
        {
            mdm_status = MDM_MDA_HTTP_CloseDownload(
                                                    cm_session_handle,
                                                    client_src_handle);
        }
        break;


        default:
            MDM_LOG_WARN(("Retrieval Source not handled"));
        break;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_ClearDataFromSource
 *****************************************************************************/
 /*!
 *  \brief            Based on the source the internal data is cleared
 *
 *  \param[in]        cm_session_handle     - CM session handle
 *  \param[in]        retrieval_source      - Source details for the data retrieval
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_ClearDataFromSource(
                                    uint32_t                  cm_session_handle,
                                    API_MDM_RETRIEVAL_SOURCE  retrieval_source)
{
    MDM_INT_STATUS mdm_status       = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_MDA_ClearDataFromSource");
    MDM_LOG_FN_ENTRY();

    switch(retrieval_source)
    {
        case API_MDM_RETRIEVAL_SOURCE_CMDC:
        {
            mdm_status = MDM_MDA_CMDC_ClearData(cm_session_handle);
        }
        break;

        case API_MDM_RETRIEVAL_SOURCE_MRDVR:
        case API_MDM_RETRIEVAL_SOURCE_PCDB:
        {
             /* Nothing to Do */
             mdm_status = MDM_INT_STATUS_OK;
        }
        break;

        default:
            MDM_LOG_WARN(("Retrieval Source not handled"));

            /*
             * For RMD, some time after Creating a Request/Configurating
             * the request MDM Client can call Destroy Request, at that time,
             * RMD Client dont have the retrieval_source, so need to return OK
             */
            mdm_status = MDM_INT_STATUS_OK;
        break;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_MDA_ProcessMsg
 *****************************************************************************/
 /*!
 *  \brief          Action handler for MDA events.
 *
 *  \param[in]      src             - src
 *  \param[in]      event           - message event value.
 *  \param[in]      event_payload   - event payload.
 *  \param[in]      payload_size    - size of event payload.
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_ProcessMsg(
                                    API_MDM_RETRIEVAL_SOURCE    src,
                                    uint32_t                    event,
                                    void *                      event_payload,
                                    uint32_t                    payload_size)
{
    MDM_INT_STATUS mdm_status       = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_MDA_ProcessMsg");
    MDM_LOG_FN_ENTRY();

    switch(src)
    {
        case API_MDM_RETRIEVAL_SOURCE_CMDC:
        {
            mdm_status = MDM_MDA_CMDC_EventHandler(
                                                    event,
                                                    event_payload,
                                                    payload_size);
        }
        break;

        case API_MDM_RETRIEVAL_SOURCE_HTTP:
        {
            mdm_status = MDM_MDA_HTTP_EventHandler(
                                                    event,
                                                    event_payload,
                                                    payload_size);
        }
        break;

        default:
            MDM_LOG_WARN(("Retrieval Source not handled"));
        break;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}



/******************************************************************************
 *  Function Name : MDM_MDA_CreateContentIdentifierForChannel
 *****************************************************************************/
 /*!
 *  \brief            This function create the content Identifier for Channel
 *                    Based on the channel locator/handle & content_source.
 *
 *  \param[in]       content_source      -  Content Source
 *
 *  \param[in]       channel_handle      -  channel handle
 *
 *  \param[out]      content_idenifier   -  content identifier
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_CreateContentIdentifierForChannel(
                                CU_CONTENT_SOURCE     content_source,
                                SYSTEMLOCATOR_Handle  channel_handle,
                                uint8_t*              content_idenifier)
{
    STATUS              status = ERROR;
    SYSTEM_STATUS       system_status = SYSTEMLOCATOR_STATUS_FAILED;
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_NOT_OK;
    CU_CMDC_SERVICE_REF cmdc_serv_ref = {NULL, NULL};
    CU_SERVICE_REF      serv_ref = {0};
    void *              content_data = NULL;
    uint32_t            cmdc_property =0U;

    MDM_DECLARE_FUNCTION("MDM_MDA_CreateContentIdentifierForChannel");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("channel_handle 0x%X",channel_handle));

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
            MDM_LOG_ERROR(("Retrieving Service Id failed with status %u",system_status));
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
            MDM_LOG_ERROR(("Retrieving Transport Id failed with status %u",system_status));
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
            MDM_LOG_ERROR(("Retrieving Network Id failed with status %u",system_status));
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
            MDM_LOG_ERROR(("content_source Not supported. content_source 0x%X",
                        content_source));
            break;
        }

        /* Create the Content Identifier for given Source & Data */
        status = CU_CreateContentIdentifier(
                                    content_source,
                                    CU_CONTENT_TYPE_SERVICE,
                                    content_data,
                                    content_idenifier,
                                    MDM_MAX_IDENTIFIER_LENGTH);
        if(OK != status)
        {
            MDM_LOG_ERROR(("Creating Content Identifier failed"));
            break;
        }

        MDM_LOG_INFO1(("Content Identifier for channel locator %s",
                        content_idenifier));

        mdm_status = MDM_INT_STATUS_OK;

    }while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_RequestCacheInfo
 *****************************************************************************/
 /*!
 * @Brief   This function is used for getting the response handle for
 *          retrieving the Cache MetaData.
 *
 *          MDM client shall use this function to retrieve the MetaData for
 *          given Filter Params. MDM will request to the Source of Cache MetaData
 *          to get the response_handle for requested Filter Params.
 *
 * @Params:
 *             [IN] :  cache_request_info   Pointer to the  Cache Request Info
 *                                          i.e., API_MDM_CACHE_REQUEST_INFO.
 *
 *             [OUT]:  response_handle      Response Handle which will be used for
 *                                          retrieving the Cache MetaData.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_RequestCacheInfo(
                    API_MDM_CACHE_REQUEST_INFO *    cache_request_info,
                    API_MDM_Response_Handle *       response_handle)
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_MDA_RequestCacheInfo");
    MDM_LOG_FN_ENTRY();

    mdm_status = MDM_MDA_CACHE_RequestResponseHandle(
                                cache_request_info,
                                response_handle);
    if(MDM_INT_STATUS_OK != mdm_status)
    {
       MDM_LOG_ERROR(("Failed to get Response Handle"));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_RetrieveCacheInfo
 *****************************************************************************/
 /*!
 * @Brief   This function is useful to retrieve the Cache MetaData for
 *          given response handle.
 *
 * @Params:
 *             [IN]     :  response_handle     Response Handle.
 *             [IN]     :  start_index         starting index from which handle
 *                                                  is required
 *             [IN/OUT] :  p_num_elements      Total number of elements.
 *             [IN/OUT] :  p_data              Data pointer in which Data has
 *                                             to be filled.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_RetrieveCacheInfo(
                API_MDM_Response_Handle         response_handle,
                uint32_t                        start_index,
                uint32_t *                      p_num_elements,
                API_MDM_DATA *                  p_data)
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_MDA_RetrieveCacheInfo");
    MDM_LOG_FN_ENTRY();

    mdm_status = MDM_MDA_CACHE_RetrieveCacheInfo(
                                    response_handle,
                                    start_index,
                                    p_num_elements,
                                    p_data);
    if(MDM_INT_STATUS_OK != mdm_status)
    {
       MDM_LOG_ERROR(("Failed to Retrieve Cache data for response_handle : 0x%X",
                        response_handle));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}



/******************************************************************************
 *  Function Name : MDM_MDA_DestroyCacheResponse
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
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_DestroyCacheResponse(
                    API_MDM_Response_Handle         response_handle)
{
    MDM_INT_STATUS          mdm_status  = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_MDA_DestroyCacheResponse");
    MDM_LOG_FN_ENTRY();

    mdm_status = MDM_MDA_CACHE_DestroyCacheResponse(response_handle);
    if(MDM_INT_STATUS_OK != mdm_status)
    {
       MDM_LOG_ERROR(("Failed to Destroy response_handle : 0x%X",
                        response_handle));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_DestroyResponse
 *****************************************************************************/
 /*!
 *  \brief            This function destroys the response handle.
 *
 *  \param[in]        source-> cmdc or mrdvr or other 
 *  \param[in]        response_handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_DestroyResponse(API_MDM_RETRIEVAL_SOURCE source ,API_MDM_Response_Handle response_handle)
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_MDA_DestroyResponse");
    MDM_LOG_FN_ENTRY();

    if (API_MDM_RETRIEVAL_SOURCE_CMDC == source)
    {
        mdm_status = MDM_MDA_CMDC_DestroyResponse(response_handle);
    }
    else if (API_MDM_RETRIEVAL_SOURCE_MRDVR == source) 
    {
        mdm_status = MDM_MDA_MRDVR_DestroyResponse(response_handle);
    }   
    else
    {
        MDM_LOG_WARN(("Retrieval Source not handled:%u",source));
    }
    
    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_MDA_GetClientHandle
 *****************************************************************************/
 /*!
 *  \brief          This api used to extract the client source handle
 *                  based on source type(CMDC,MRDVR)
 *
 *  \param[in]      session_handle  - This is handle for the particular session of BG/FG/RMD
 *
 *  \param[in]      retrieval_source - source(CMDC,MRDVR,HTTP)
 *
 *  \param[out]     client_src_handle - corresponding client src handle will be filled
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS  MDM_MDA_GetClientHandle(
                            uint32_t                    session_handle,
                            API_MDM_RETRIEVAL_SOURCE    retrieval_source,
                            uint32_t **                 client_src_handle)
{
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_MDA_GetClientHandle");
    MDM_LOG_FN_ENTRY();

    switch(retrieval_source)
    {
        case API_MDM_RETRIEVAL_SOURCE_CMDC:
        {
            mdm_status = MDM_MDA_CMDC_RetrieveDataInfoPtrForSessionHandle(
                                                            session_handle,
                                                            (MDM_CMDC_ASSET_INFO**)client_src_handle);
        }
        break;

        default:
            MDM_LOG_WARN(("Retrieval Source not handled:%u", retrieval_source));
        break;

    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


