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
*  Task/Module Name     : MDM - RMD Client Internal
*  File Name            : mdm_rmd_client_internal.c
*  Author               : Mahind PG
*  Originated           : 29/01/13
*
*  Description          : This file will have all the internal MDM implementation
*                         for Rich MetaData.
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
#include "dbengine_api.h"

/* MDM API Includes */
#include "apitype.h"
#include "apiofs.h"
#include "apimdm.h"

/* MDM External Includes */
#include "parambagtypes.h"
#include "parambagapi.h"
#include "content_util.h"

/* MDM Internal Includes */
#include "mdm_internal.h"
#include "mdm_log.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_client_interface.h"
#include "mdm_mda_interface.h"
#include "mdm_mda_cmdc.h"
#include "mdm_rmd_client.h"
#include "mdm_rmd_client_internal.h"
#include "mdm_utils.h"
#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif /* ENABLE_LP64_SUPPORT */

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830*/

/*===========================================================================*/
/*========================== Global Variable =================================*/
/*===========================================================================*/

/* store request info given by APP during configure  */
MDM_RMD_REQUEST_INFO*            g_mdm_request_info = NULL;

/* MetaData Handle request structure */
MDM_CLIENT_METADATA_SET_INFO*    g_mdm_metadata_set_info = NULL;

/* Response Info Structure */
MDM_RMD_RESPONSE_INFO *          g_mdm_response_info = NULL;

/*===========================================================================*/
/*========================== Local Variable =================================*/
/*===========================================================================*/

/*
 * Maximum request at a time.
 * Count contains the request for CMDC+MRDVR+PCDB
 */
static uint32_t                  f_max_requests_at_time = 0;


/*===========================================================================*/
/*========================== Static Function =================================*/
/*===========================================================================*/

static MDM_INT_STATUS MDM_RMD_OnDemandInitialize(void);

static MDM_INT_STATUS MDM_RMD_AllocateRequestInfoPool(void);

static void MDM_RMD_SetMaxRequest(uint32_t   max_requests_at_time);

static MDM_INT_STATUS MDM_RMD_InitializeRequestInfoPool(void);

static MDM_INT_STATUS MDM_RMD_ReadMaxRquestValue(void);

/*===========================================================================*/
/*========================== Functions Definitions ==========================*/
/*===========================================================================*/

/******************************************************************************
 *  Function Name : MDM_RMD_SetMaxRequest
 *****************************************************************************/
 /*!
 *  \brief         This function set the max request at a time value read from
 *                 the config file to the global variable f_max_requests_at_time.
 *
 *  \param[in]     max_requests_at_time - max_requests_at_time
 *
 *****************************************************************************/
static void MDM_RMD_SetMaxRequest(uint32_t   max_requests_at_time)
{
    MDM_DECLARE_FUNCTION("MDM_RMD_SetMaxRequest");
    MDM_LOG_FN_ENTRY();

    f_max_requests_at_time = max_requests_at_time;

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}

/******************************************************************************
 *  Function Name : MDM_RMD_GetMaxRequest
 *****************************************************************************/
 /*!
 *  \brief         This function returns max_requests_at_time.
 *
 *  \param[out]     max_requests_at_time - Pointer to the max request at a time
 *
 *****************************************************************************/
void MDM_RMD_GetMaxRequest(uint32_t *    max_requests_at_time)
{
    MDM_DECLARE_FUNCTION("MDM_RMD_GetMaxRequest");
    MDM_LOG_FN_ENTRY();

   *max_requests_at_time = f_max_requests_at_time;

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}


/*****************************************************************************
 *  Function Name : MDM_RMD_AllocateRequestInfoPool
 *****************************************************************************/
 /*!
 *  \brief          This function create memory pool for request Info structure.
 *                  This will alloate a memory for max_requests, which is
 *                  configurable value.
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_RMD_AllocateRequestInfoPool(void)
{
    MDM_INT_STATUS      return_status = MDM_INT_STATUS_OK;
    uint32_t            max_requests = 0;

    MDM_DECLARE_FUNCTION("MDM_RMD_AllocateRequestInfoPool");
    MDM_LOG_FN_ENTRY();

    MDM_RMD_GetMaxRequest(&max_requests);

    return_status = MDM_CTRL_AllocateMemory(
                    (max_requests *
                    sizeof(MDM_RMD_REQUEST_INFO)),
                    (void **)&g_mdm_request_info);

    if(MDM_INT_STATUS_OK == return_status)
    {
        MDM_LOG_INFO1(("Size is %u req %u Total size req %u",
                    sizeof(MDM_RMD_REQUEST_INFO),
                    max_requests,
                    (max_requests * sizeof(MDM_RMD_REQUEST_INFO))));
    }
    else
    {
        MDM_LOG_FATAL(("Failed To allocate mem for Request Info pool for size 0x%X",
                        (max_requests * sizeof(MDM_RMD_REQUEST_INFO))));
        return_status = MDM_INT_STATUS_NOT_OK;
    }

    MDM_LOG_FN_EXIT(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MDM_RMD_InitializeRequestInfoPool
 *****************************************************************************/
 /*!
 *  \brief            This is to initialize request info pool
 *
 *  \param[in]        None
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_RMD_InitializeRequestInfoPool(void)
{
    MDM_RMD_REQUEST_INFO*   request_info = NULL;
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_OK;
    uint32_t                max_requests = 0;
    uint32_t                pool_index;

    MDM_DECLARE_FUNCTION("MDM_RMD_InitializeRequestInfoPool");
    MDM_LOG_FN_ENTRY();

    MDM_RMD_GetMaxRequest(&max_requests);

    request_info = g_mdm_request_info;

    if(request_info)
    {
        for(pool_index = 0; pool_index < max_requests; pool_index++)
        {
            /* Intialize the req_info union as NULL */
            request_info->req_info.mrdvr_req_info               = NULL;

            /* Intialize the p_filter_params as NULL */
            request_info->filter_sort_params.p_filter_params    = NULL;

            /* Intialize the p_sort_params as NULL */
            request_info->filter_sort_params.p_sort_params      = NULL;

            MDM_RMD_ResetRequestInfoSlot(request_info);

            request_info++;
        }

#ifdef MDM_TEST_CODE
        request_info = g_mdm_request_info;
        for(pool_index = 0; pool_index < max_requests; pool_index++)
        {
            MDM_LOG_ERROR(("Mdm 0x%X user 0x%X Addr 0x%X",
                                    request_info->mdm_calback,
                                    request_info->user_tag,
                                    request_info));
            request_info++;
        }
#endif
    }
    else
    {
        MDM_LOG_FATAL(("memory pool is not created"));
    }

   MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_ReadConfigValues
 *****************************************************************************/
 /*!
 *  \brief         This function read the Maximum request at a time value
 *                 from configuration parameters regarding On Demand Features.
 *
 *  \param[in]        None
 *
 *  \return           None
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_RMD_ReadMaxRquestValue(void)
{
    MDM_INT_STATUS      status          = MDM_INT_STATUS_OK;
    SYSTEM_STATUS       sys_status      = SYSTEMCONFIG_STATUS_OK;
    SYSTEMCONFIG_HANDLE config_handle;
    uint32_t            max_requests    = 0;

    MDM_DECLARE_FUNCTION("MDM_RMD_ReadMaxRquestValue");
    MDM_LOG_FN_ENTRY();

    /* Open the MDM Config file */
    sys_status = SYSTEMCONFIG_OpenFile(
                                       (char*)MDM_CONFIG_FILE,
                                       &config_handle);

    if (SYSTEMCONFIG_STATUS_OK != sys_status )
    {
        MDM_LOG_FATAL(("Failed to open config file"));
        status = MDM_INT_STATUS_NOT_OK;
    }
    else
    {
        /* Read Maximum Request At A time value from MDM cfg file */
        if (SYSTEMCONFIG_STATUS_OK !=
                    SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                 REQUEST_CONFIG,
                                                 MDM_MAX_REQUESTS_AT_TIME,
                                                 &max_requests))
        {
            MDM_LOG_FATAL(("Failed to get config integer MDM_MAX_REQUESTS_AT_TIME"));
            status = MDM_INT_STATUS_NOT_OK;
        }
        else
        {
            /* Set Max request count */
            MDM_RMD_SetMaxRequest(max_requests);
        }

        /* Close the MDM Config file */
        sys_status = SYSTEMCONFIG_CloseFile(config_handle);
    }

    MDM_LOG_FN_EXIT(status);
    return (status);
}

/******************************************************************************
 *  Function Name : MDM_RMD_OndemandAgentInit
 *****************************************************************************/
 /*!
 *  \brief            Initialising the ON Deamnd Agents
 *
 *  \param[in]        feature_enabled_mask - feature_enabled_mask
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
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_OK;
    uint32_t                max_requests;

    MDM_DECLARE_FUNCTION("MDM_RMD_OndemandAgentInit");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* Do Ondemand Feature Initialization */
        mdm_status = MDM_RMD_OnDemandInitialize();
        if (MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_FATAL(("MDM_OnDemandInitiaize Failed"));
            break;
        }

        /* Initialize RICH UI Feature */
        if (MDM_IS_FLAG_SET(feature_enabled_mask, (uint32_t)MDM_FEATURE_RICHUI))
        {
            MDM_RMD_GetMaxRequest(&max_requests);

            mdm_status = MDM_MDA_Initialise(
                            API_MDM_RETRIEVAL_SOURCE_CMDC,
                            max_requests);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to Initialize RICHUI"));
                break;
            }
        }

        /* Initialize MRDVR Feature */
        if (MDM_IS_FLAG_SET(feature_enabled_mask, (uint32_t)MDM_FEATURE_MRDVR))
        {
            mdm_status = MDM_MDA_Initialise(
                            API_MDM_RETRIEVAL_SOURCE_MRDVR,
                            0 /* Nothing to be passed */);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to Initialize MRDVR"));
                break;
            }
        }

        /* Initialize PCDB Feature */
        if (MDM_IS_FLAG_SET(feature_enabled_mask, (uint32_t)MDM_FEATURE_PCDB))
        {
            mdm_status = MDM_MDA_Initialise(
                            API_MDM_RETRIEVAL_SOURCE_PCDB,
                            0 /* Nothing to be passed */);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to Initialize PCDB"));
                break;
            }
        }


        if(MDM_IS_FLAG_SET(feature_enabled_mask, (uint32_t)MDM_FEATURE_CACHE))
        {
            /* Initialize MDM CACHE Feature */
            mdm_status = MDM_MDA_Initialise(
                            API_MDM_RETRIEVAL_SOURCE_CACHE,
                            0 /* Nothing to be passed */);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to Initialize CACHE"));
                break;
            }
        }
    } while(false);

   MDM_LOG_FN_EXIT(mdm_status);
   return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_RMD_OnDemandInitialize
 *****************************************************************************/
 /*!
 *  \brief            Initialising the On Demand internal Parameters
 *
 *  \param[in]        None
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre              MDM is initialised
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_RMD_OnDemandInitialize(void)
{
    MDM_INT_STATUS  mdm_status = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_RMD_OnDemandInitialize");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* Read configuration params for On Demand Features */
        mdm_status = MDM_RMD_ReadMaxRquestValue();
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_FATAL(("Read Configuartion Failed for OnDemand Feature"));
            break;
        }

        /* Allocate memory for Request Info Pool */
        mdm_status = MDM_RMD_AllocateRequestInfoPool();
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_FATAL(("Create MEMPOOL Failed"));
            break;
        }

        /* Intialize Mutex for MDA module */
        mdm_status = MDM_CTRL_CreateRMDMutex();
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_FATAL(("Create Mutex Failed"));
            break;
        }

        /* Initialize RequestInfo pool */
        mdm_status = MDM_RMD_InitializeRequestInfoPool();
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_FATAL(("Failed to Initialize Request Info Pool"));
            break;
        }
    } while(false);

   MDM_LOG_FN_EXIT(mdm_status);
   return(mdm_status);
}


/*****************************************************************************
 *  Function Name : MDM_RMD_ResetRequestInfoSlot
 *****************************************************************************/
 /*!
 *  \brief          Reset the Request Info Slot (MDM_RMD_REQUEST_INFO)
 *
 *  \param[in]       request_info   -  request_info
 *
 *  \return           void
 *
 *****************************************************************************/
void MDM_RMD_ResetRequestInfoSlot(
                                MDM_RMD_REQUEST_INFO *  request_info)
{
    MDM_DECLARE_FUNCTION("MDM_RMD_ResetRequestInfoSlot");
    MDM_LOG_FN_ENTRY();
    
    MDM_LOG_PARAMS(("MDM_RMD_ResetRequestInfoSlot req_handle:0x%x",
                    request_info->mdm_rmd_request_handle ));

    request_info->mdm_rmd_request_handle    = API_MDM_INVALID_HANDLE;
    request_info->mdm_calback               = NULL;
    request_info->cmdc_req_params           = NULL;
    request_info->config_flag               = 0;
    request_info->user_tag                  = API_MDM_INVALID_TAG;

    /*
     * Don't Free the Metadata Memory, Just make the Pointer as a NULL.
     * Because same metadata_set_info can be used for another Request handle
     */

    request_info->metadata_set_info     = NULL;

    /*
     * Free Filter Param Structure
     */
    if(NULL != request_info->filter_sort_params.p_filter_params)
    {
        (void)MDM_CTRL_FreeMemory(request_info->filter_sort_params.p_filter_params);
        request_info->filter_sort_params.p_filter_params = NULL;
    }

    /*
     * Free Sort Param Structure
     */
    if(NULL != request_info->filter_sort_params.p_sort_params)
    {
        (void)MDM_CTRL_FreeMemory(request_info->filter_sort_params.p_sort_params);
        request_info->filter_sort_params.p_sort_params = NULL;
    }

    if(request_info->mdm_ret_src == API_MDM_RETRIEVAL_SOURCE_MRDVR)
    {
        /*
         * Free MRDVR Request Info Structure
         */
        if(NULL != request_info->req_info.mrdvr_req_info)
        {
            (void)MDM_RMD_FreeMRDVRInfoSlot(request_info->req_info.mrdvr_req_info);
            request_info->req_info.mrdvr_req_info = NULL;
        }
    }
    else if(request_info->mdm_ret_src == API_MDM_RETRIEVAL_SOURCE_PCDB)
    {
        /*
         * Free PCDB Request Info Structure
         */
        if(NULL != request_info->req_info.pcdb_req_info)
        {
            (void)MDM_CTRL_FreeMemory(request_info->req_info.pcdb_req_info);
            request_info->req_info.pcdb_req_info = NULL;
        }
    }

    request_info->mdm_ret_src    = API_MDM_RETRIEVAL_SOURCE_UNDEF;

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MDM_RMD_CreateMetadataParamsForRMD
 *****************************************************************************/
 /*!
 *  \brief          This function Create a Cache Manager Metadata params as per
 *                  retrieval source type.
 *
 *  \param[in]      request_info  - Request Info Structure.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_RMD_CreateMetadataParamsForRMD(
                            MDM_RMD_REQUEST_INFO * request_info)
{
    MDM_INT_STATUS        mdm_status      = MDM_INT_STATUS_NOT_OK;
    MDM_METADATA_INFO *   metadata_params = NULL;

    MDM_DECLARE_FUNCTION("MDM_RMD_CreateMetadataParamsForRMD");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* Allocate memory for Cache Manager Metadata Info */
        mdm_status = MDM_CTRL_AllocateMemory(
                            sizeof(MDM_METADATA_INFO),
                            (void**)&metadata_params);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_FATAL(("memory alloc failed for metadata_params"));
            break;
        }

        /* Memset the Allocated memory */
        memset(metadata_params, 0, sizeof(MDM_METADATA_INFO));

        switch(request_info->mdm_ret_src)
        {
            case API_MDM_RETRIEVAL_SOURCE_CMDC:
            {
                mdm_status = MDM_RMD_CreateMetaDataParamsForCMDC(
                                                metadata_params,
                                                request_info);
                if(MDM_INT_STATUS_OK != mdm_status)
                {
                    MDM_LOG_FATAL(("CreateMetaDataParamsForCMDC Failed"));
                    break;
                }
            }
            break;

            case API_MDM_RETRIEVAL_SOURCE_MRDVR:
            {
                mdm_status = MDM_RMD_CreateMetaDataParamsForMRDVR(
                                                metadata_params,
                                                request_info);
                if(MDM_INT_STATUS_OK != mdm_status)
                {
                    MDM_LOG_FATAL(("CreateMetaDataParamsForMRDVR Failed"));
                    break;
                }
            }
            break;

            case API_MDM_RETRIEVAL_SOURCE_PCDB:
            {
                mdm_status = MDM_RMD_CreateMetaDataParamsForPCDB(
                                                    metadata_params,
                                                    request_info);
                if(MDM_INT_STATUS_OK != mdm_status)
                {
                    MDM_LOG_FATAL(("CreateMetaDataParamsForPCDB Failed"));
                    break;
                }
            }
            break;

            default:
            {
                MDM_LOG_ERROR(("Invalid  mdm_ret_src : 0x%X",
                                    request_info->mdm_ret_src));
                mdm_status      = MDM_INT_STATUS_NOT_OK;
            }
            break;
        }

        if(MDM_INT_STATUS_OK == mdm_status)
        {
            /* Configure the Request with Cache Manager */
            mdm_status = MDM_CM_SetCacheConfigurationForMetadata(
                                        request_info->cm_session_handle,
                                        metadata_params);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("CM Set Configuration Failed"));
            }

            /* Request MetaData to CM */
            mdm_status = MDM_CM_RequestMetadata(request_info->cm_session_handle);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("MDM_CM_RequestMetadata Failed"));
            }
        }

    } while(false);

    /* free the already allocated memory incase */
    if(NULL != metadata_params)
    {
        MDM_CTRL_FreeMemory(metadata_params);
        metadata_params= NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_RMD_CreateMetaDataParamsForCMDC
 *****************************************************************************/
 /*!
 *  \brief      This function fills the Metadata parameters required for
 *              CMDC source type.
 *
 *  \param[in]  metadata_params - Pointer to Metadata param
 *  \param[in]  request_info    - Pointer to request_info
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_RMD_CreateMetaDataParamsForCMDC(
                            MDM_METADATA_INFO *     metadata_params,
                            MDM_RMD_REQUEST_INFO *  request_info)
{
    MDM_INT_STATUS                          mdm_status      = MDM_INT_STATUS_NOT_OK;
    MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ*  metadata_req_params = NULL;
    MDM_CMDC_DATA_FOR_METADATA_REQUEST*     temp_metadata_info = NULL;

    MDM_DECLARE_FUNCTION("MDM_RMD_CreateMetaDataParamsForCMDC");
    MDM_LOG_FN_ENTRY();

    /* Lock the Request Info Mutex */
    (void)MDM_CTRL_LockRMDRequestInfoMutex();

    do
    {
        /* Free the Internal memory if its Re-Performing the Request */
        MDM_RMD_FreeRePerformCMDCMemory(request_info);

        mdm_status = MDM_CTRL_AllocateMemory(
                                sizeof(MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ),
                                (void**)&metadata_req_params);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_FATAL(("memory alloc failed for metadata_req_params"));
            break;
        }

        /* Memset the metadata_req_params structure */
        memset(metadata_req_params,0,sizeof(MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ));

         mdm_status = MDM_CTRL_AllocateMemory(
                                sizeof(MDM_CMDC_DATA_FOR_METADATA_REQUEST),
                                (void**)&(metadata_req_params->info.metadata_info));
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_FATAL(("memory alloc failed for metadata_info"));
            break;
        }

        /* Memset the metadata_info structure */
        memset(metadata_req_params->info.metadata_info,
                0, sizeof(MDM_CMDC_DATA_FOR_METADATA_REQUEST));

        /* Fill CMDC MetaData Request Param Structure */
        metadata_req_params->asset_info_request_type =
                                    MDM_MDA_REQUEST_TYPE_METADATA_INFO;

        /* Copy the metadata_info localy to better Code Optimization */
        temp_metadata_info = metadata_req_params->info.metadata_info;

        temp_metadata_info->metadata_req_type                = MDM_CMDC_METADATA_REQUEST_TYPE_RMD;
        temp_metadata_info->metadata_set_info                = request_info->metadata_set_info;

        /* Fill Config Param Structure */
        temp_metadata_info->p_config_params.config_type      = request_info->config_type;
        temp_metadata_info->p_config_params.config_details.config_params.retrieval_type   = request_info->mdm_ret_type;
        temp_metadata_info->p_config_params.config_details.config_params.retrieval_source = request_info->mdm_ret_src;
        temp_metadata_info->p_config_params.config_details.config_params.metadata_handle  = request_info->metadata_set_info->metadata_handle[0];
        temp_metadata_info->p_config_params.config_details.config_params.p_dataset_id     = request_info->p_dataset_id;
        temp_metadata_info->p_config_params.config_details.config_params.user_tag         = request_info->user_tag;
        temp_metadata_info->p_config_params.config_details.config_params.res_callback     = request_info->mdm_calback;

        /* Fill Filter & Sort Param Structure */
        temp_metadata_info->p_filter_sort_params.num_filters     = request_info->filter_sort_params.num_filters;
        temp_metadata_info->p_filter_sort_params.p_filter_params = request_info->filter_sort_params.p_filter_params;

        temp_metadata_info->p_filter_sort_params.num_sort_params = request_info->filter_sort_params.num_sort_params;
        temp_metadata_info->p_filter_sort_params.p_sort_params   = request_info->filter_sort_params.p_sort_params;

        temp_metadata_info->config_flag         = request_info->config_flag;

        /* Reset CONFIG_PARAM, FILTER_PARAM & SORT_PARAM flags after Use */
        MDM_RESET_FLAG(request_info->config_flag, MDM_MDA_FLAG_CHANGE_CONFIG_PARAM);
        MDM_RESET_FLAG(request_info->config_flag, MDM_MDA_FLAG_CHANGE_FILTER_PARAM);
        MDM_RESET_FLAG(request_info->config_flag, MDM_MDA_FLAG_CHANGE_SORT_PARAM);

        /* Fill MDM_METADATA_INFO Structure */
        metadata_params->retrieval_mode              = MDM_TOC_RETRIEVAL_MODE_RMD;
        metadata_params->event_handler_type          = MDM_EVENT_HANDLER_TYPE_CALLBACK;
        metadata_params->metadata_retrieval_source   = API_MDM_RETRIEVAL_SOURCE_CMDC;
        metadata_params->metadata_info               = (void*)metadata_req_params;
        metadata_params->cm_client_callback          = MDM_RMD_Callback;

        /* Copy the CMDC Request Params into Request Info Structure */
        request_info->cmdc_req_params = metadata_req_params;

    } while(false);

    if(MDM_INT_STATUS_OK != mdm_status)
    {
        if(NULL != metadata_req_params->info.metadata_info)
        {
            MDM_CTRL_FreeMemory(metadata_req_params->info.metadata_info);
            metadata_req_params->info.metadata_info= NULL;
        }

        if(NULL != metadata_req_params)
        {
            MDM_CTRL_FreeMemory(metadata_req_params);
            metadata_req_params= NULL;
        }
    }

    (void)MDM_CTRL_UnlockRMDRequestInfoMutex();

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_RMD_CreateMetaDataParamsForMRDVR
 *****************************************************************************/
 /*!
 *  \brief      This function fills the Metadata parameters required for
 *              CMDC source type.
 *
 *  \param[in]  metadata_params - Pointer to Metadata param
 *  \param[in]  request_info    - Pointer to request_info
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_RMD_CreateMetaDataParamsForMRDVR(
                            MDM_METADATA_INFO *     metadata_params,
                            MDM_RMD_REQUEST_INFO *  request_info)
{
    MDM_INT_STATUS      mdm_status  = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_RMD_CreateMetaDataParamsForMRDVR");
    MDM_LOG_FN_ENTRY();

    /* Fill MDM_METADATA_INFO Structure */
    metadata_params->retrieval_mode              = MDM_TOC_RETRIEVAL_MODE_RMD;
    metadata_params->event_handler_type          = MDM_EVENT_HANDLER_TYPE_CALLBACK;
    metadata_params->metadata_retrieval_source   = API_MDM_RETRIEVAL_SOURCE_MRDVR;
    metadata_params->metadata_info               = (void*)request_info;
    metadata_params->cm_client_callback          = MDM_RMD_Callback;

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_RMD_CreateMetaDataParamsForPCDB
 *****************************************************************************/
 /*!
 *  \brief      This function fills the Metadata parameters required for
 *              CMDC source type.
 *
 *  \param[in]  metadata_params - Pointer to Metadata param
 *  \param[in]  request_info    - Pointer to request_info
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_RMD_CreateMetaDataParamsForPCDB(
                            MDM_METADATA_INFO *     metadata_params,
                            MDM_RMD_REQUEST_INFO *  request_info)
{
    MDM_INT_STATUS      mdm_status  = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_RMD_CreateMetaDataParamsForPCDB");
    MDM_LOG_FN_ENTRY();

    /* Fill MDM_METADATA_INFO Structure */
    metadata_params->retrieval_mode              = MDM_TOC_RETRIEVAL_MODE_RMD;
    metadata_params->event_handler_type          = MDM_EVENT_HANDLER_TYPE_CALLBACK;
    metadata_params->metadata_retrieval_source   = API_MDM_RETRIEVAL_SOURCE_PCDB;
    metadata_params->metadata_info               = (void*)request_info;
    metadata_params->cm_client_callback          = MDM_RMD_Callback;

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_RMD_RequestNumberOfPropertyObject
 *****************************************************************************/
 /*!
 *  \brief          This funtion can be used to get the Number of properties
 *                  for the given object_handle.
 *
 *  \param[in]       generic_handle      -  handle to get the info
 *  \param[in]       mdm_request_info    - Pointer to Request Handle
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
MDM_INT_STATUS MDM_RMD_RequestNumberOfPropertyObject(
                    API_MDM_Object_Handle         object_handle,
                    MDM_RMD_REQUEST_INFO *        mdm_request_info,
                    API_MDM_RETRIEVAL_TYPE        metadata_retrieval_type,
                    API_MDM_METADATA_PROPERTIES   metadata_prop_type,
                    uint32_t                      *p_num_objects)
{
    MDM_INT_STATUS                          mdm_status      = MDM_INT_STATUS_NOT_OK;
    MDM_MDA_METADATA_OBJECT_INFO            metadata_cmdc_obj_info;
    uint32_t                                num_of_objects = 0;

    MDM_DECLARE_FUNCTION("MDM_RMD_RequestNumberOfPropertyObject");
    MDM_LOG_FN_ENTRY();

    metadata_cmdc_obj_info.object_handle             = object_handle;
    metadata_cmdc_obj_info.metadata_retrieval_type   = metadata_retrieval_type;
    metadata_cmdc_obj_info.metadata_prop_type        = metadata_prop_type;

    /* Need to pass Content Identifier & Program ID to MDA  PCDB Agent */
    if(API_MDM_RETRIEVAL_SOURCE_PCDB == mdm_request_info->mdm_ret_src)
    {
        metadata_cmdc_obj_info.client_info  =
                    (PCDB_REQUEST_INFO *)mdm_request_info->req_info.pcdb_req_info;
    }
    else
    {
        metadata_cmdc_obj_info.client_info  = NULL;
    }

    /* Request for Property Count value */
    mdm_status = MDM_CM_RetrieveAssetObjectCount(
                                 mdm_request_info->cm_session_handle,
                                 mdm_request_info->client_src_handle,
                                 &metadata_cmdc_obj_info,
                                 &num_of_objects);
    if (MDM_INT_STATUS_OK == mdm_status)
    {
        MDM_LOG_INFO1((" Num of objects for RMD :0x%X",num_of_objects));

        /* Fill the No. of Object count into Appliction Buffer */
        *p_num_objects = num_of_objects;
    }
    else
    {
        MDM_LOG_ERROR((" Request Count value Failed for MDM Prop.: :0x%X",
                    metadata_prop_type));
    }


    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_RMD_RequestDataSubHandles
 *****************************************************************************/
 /*!
 *  \brief          This function get the number of dataset handles related to
 *                  given Parent handle for metadata_sub_property property.
 *
 *  \param[in]       parent_handle           -  Parent handle
 *  \param[in]       mdm_request_info        - Pointer to Request Handle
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
MDM_INT_STATUS MDM_RMD_RequestDataSubHandles(
                            API_MDM_Object_Handle         object_handle,
                            MDM_RMD_REQUEST_INFO *        mdm_request_info,
                            API_MDM_RETRIEVAL_TYPE        metadata_retrieval_type,
                            API_MDM_METADATA_PROPERTIES   metadata_property,
                            uint32_t                      start_index,
                            uint32_t                      *p_num_handle_requested,
                            API_MDM_Object_Handle         *p_metadata_sub_handle)
{
    MDM_INT_STATUS                        mdm_status      = MDM_INT_STATUS_NOT_OK;
    MDM_MDA_METADATA_OBJECT_HANDLE_INFO   object_handle_info;

    MDM_DECLARE_FUNCTION("MDM_RMD_RequestDataSubHandles");
    MDM_LOG_FN_ENTRY();

    /* Fil Object Handle Info for Requesting Data Sub Handles */
    object_handle_info.object_handle            = object_handle;
    object_handle_info.metadata_retrieval_type  = metadata_retrieval_type;
    object_handle_info.metadata_property        = metadata_property;
    object_handle_info.start_index              = start_index;
    object_handle_info.num_handle_requested     = *p_num_handle_requested;

    /* Request for Property Count value */
    mdm_status = MDM_CM_RetrieveAssetObjectHandles(
                         mdm_request_info->cm_session_handle,
                         mdm_request_info->client_src_handle,
                         &object_handle_info,
                         p_num_handle_requested,
                         p_metadata_sub_handle);
    if(MDM_INT_STATUS_OK == mdm_status)
    {
        MDM_LOG_INFO1((" p_num_handle_requested for RMD :0x%X",
                                p_num_handle_requested));
    }
    else
    {
        MDM_LOG_ERROR((" Request Object Handlee Failed for MDM Prop.: :0x%X",
                    metadata_property));
    }


    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_RMD_RequestRetrieveMetadata
 *****************************************************************************/
 /*!
 *  \brief          This function will request request the MDM agent to
 *                  to retieve the Metadata for given Property in p_data.
 *
 *  \param[in]       p_object_handle   -  object handle
 *  \param[in]       mdm_request_info  - Pointer to Request Handle
 *  \param[in]       start_index       -  start index
 *  \param[in/out    p_num_elements    -  num of elemebts to be retrieved
 *  \param[out]      *start_index      -  total handles required
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_RMD_RequestRetrieveMetadata(
                            API_MDM_Object_Handle   *object_handle,
                            MDM_RMD_REQUEST_INFO    *mdm_request_info,
                            uint32_t                 start_index,
                            uint32_t                *p_num_elements,
                            API_MDM_DATA            *p_data)
{
    MDM_INT_STATUS                      mdm_status      = MDM_INT_STATUS_NOT_OK;
    MDM_MDA_IN_METADATA_RETRIEVAL       metadata_in_params;
    MDM_MDA_OUT_METADATA_RETRIEVAL      metadata_out_params;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t    client_src_handle = 0;
#else
    uint32_t    client_src_handle = 0;
#endif /* ENABLE_LP64_SUPPORT */

    MDM_DECLARE_FUNCTION("MDM_RMD_RequestRetrieveMetadata");
    MDM_LOG_FN_ENTRY();

    if(API_MDM_RETRIEVAL_SOURCE_CMDC == mdm_request_info->mdm_ret_src)
    {
        client_src_handle   = mdm_request_info->client_src_handle;
    }
    else if(API_MDM_RETRIEVAL_SOURCE_MRDVR == mdm_request_info->mdm_ret_src)
    {
#ifdef ENABLE_LP64_SUPPORT
        client_src_handle   = (uintptr_t)(MDM_RMD_REQUEST_INFO *)mdm_request_info;
#else
        client_src_handle   = (uint32_t)(MDM_RMD_REQUEST_INFO *)mdm_request_info;
#endif /* ENABLE_LP64_SUPPORT */
    }
    else if(API_MDM_RETRIEVAL_SOURCE_PCDB == mdm_request_info->mdm_ret_src)
    {
        /* Fill Client info for sharing the data with PCDB Agent */
#ifdef ENABLE_LP64_SUPPORT
        client_src_handle   = (uintptr_t)(PCDB_REQUEST_INFO *)mdm_request_info->req_info.pcdb_req_info;
#else
        client_src_handle   = (uint32_t)(PCDB_REQUEST_INFO *)mdm_request_info->req_info.pcdb_req_info;
#endif /* ENABLE_LP64_SUPPORT */
    }

    /* Fill Source Input Param */
    metadata_in_params.p_object_handle  = object_handle;
    metadata_in_params.start_index      = start_index;
    metadata_in_params.num_of_elements  = p_num_elements;

    /* Fill  Source Output Param */
    metadata_out_params.num_of_assets   = p_num_elements;
    metadata_out_params.p_data          = p_data;


    /* Request for Property Count value */
    mdm_status = MDM_CM_RetrieveMetadata(
                             mdm_request_info->cm_session_handle,
                             client_src_handle,
                             p_num_elements,
                             &metadata_in_params,
                             &metadata_out_params);
    if(MDM_INT_STATUS_OK != mdm_status)
    {
        MDM_LOG_ERROR((" CM RetrieveMetadata Failed. MDM Prop.: :0x%X",
                    p_data->metadata_property_type));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_RMD_FreeCM_CMDCMemory
 *****************************************************************************/
 /*!
 *  \brief          This Function free the memory which is allocated
 *                  for the Metadata info of CMDC.
 *
 *  \param[in] mdm_ret_src      - Retrieval Source Type
 *
 *  \param[in] cmdc_req_params  - Pointer to  CMDC Asset Info struct to be Free
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
void MDM_RMD_FreeCM_CMDCMemory(
                    API_MDM_RETRIEVAL_SOURCE                mdm_ret_src,
                    MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ * cmdc_req_params)
{
    MDM_DECLARE_FUNCTION("MDM_RMD_FreeCM_CMDCMemory");
    MDM_LOG_FN_ENTRY();

    /* Free CM Memory allocated for CMDC query */
    if(API_MDM_RETRIEVAL_SOURCE_CMDC == mdm_ret_src)
    {
        if(NULL != cmdc_req_params)
        {
            if(NULL != cmdc_req_params->info.metadata_info)
            {
                MDM_CTRL_FreeMemory(cmdc_req_params->info.metadata_info);
                cmdc_req_params->info.metadata_info = NULL;
            }

            MDM_CTRL_FreeMemory(cmdc_req_params);
            cmdc_req_params = NULL;
        }
    }

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MDM_RMD_GetMetaDataSetInfoStruct
 *****************************************************************************/
 /*!
 *  \brief          This function get the MetaData info Structure pointer
 *                  for given metadata_handle.
 *
 *  \param[in]      metadata_handle     - metadata_handle to be searched.
 *  \param[out]     ret_meta_req_info   - Pointer to MetaData Info structure.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_RMD_GetMetaDataSetInfoStruct(
                      API_MDM_MetadataSet_Handle        metadata_handle,
                      MDM_CLIENT_METADATA_SET_INFO **   ret_meta_req_info)
{
    MDM_INT_STATUS                  mdm_status      = MDM_INT_STATUS_NOT_OK;
    MDM_CLIENT_METADATA_SET_INFO*   metadata_set_info = NULL;

    MDM_DECLARE_FUNCTION("MDM_RMD_GetMetaDataSetInfoStruct");
    MDM_LOG_FN_ENTRY();

    metadata_set_info = g_mdm_metadata_set_info;

    while(NULL != metadata_set_info)
    {
        if((API_MDM_MetadataSet_Handle)&metadata_set_info->metadata_handle[0] == metadata_handle)
        {
            /* Copy the address of Found MetaData Info Struct */
            *ret_meta_req_info = metadata_set_info;

            /* Everything is OK */
            mdm_status = MDM_INT_STATUS_OK;
            break;
        }
        metadata_set_info = metadata_set_info->next;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}



/*****************************************************************************
 *  Function Name : MDM_RMD_ParseContentIdentifier
 *****************************************************************************/
 /*!
 *  \brief              Based on the content type, the content identifier is parsed
 *                      to retrieve the source.
 *                      If the content source is MRDVR/PCDB, the contnet id is further
 *                      parsed to restore in the buffer
 *
 *  \param[in]          content_identifier   -  Content Identifier
 *  \param[in/out]      request_info         -  request_info
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_STATUS_OK - Request executed successfully.
 *                    MDM_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_RMD_ParseContentIdentifier(
                                uint8_t*                content_identifier,
                                MDM_RMD_REQUEST_INFO *  request_info)
{
    STATUS                  status = ERROR;
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_NOT_OK;
    CU_CONTENT_TYPE         type = CU_CONTENT_TYPE_INVALID;
    CU_CONTENT_SOURCE       source = CU_CONTENT_SOURCE_INVALID;

    MDM_DECLARE_FUNCTION("MDM_RMD_ParseContentIdentifier");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* Retrieve the content type */
        status = CU_GetContentType(content_identifier,&type);
        if(OK != status)
        {
            MDM_LOG_ERROR(("Failed to retrieve the content type"));
            break;
        }

        MDM_LOG_INFO1(("Type of the content %u",type));

        /* Retrieve the content source */
        status = CU_GetContentSource(content_identifier,&source);
        if(OK != status)
        {
            MDM_LOG_ERROR(("Failed to retrieve the content source"));
            break;
        }

        MDM_LOG_INFO1(("Source of the content %u",source));

        switch(source)
        {
            case CU_CONTENT_SOURCE_LOCAL:
            {
                /* For LOCAL-PVR, LOCAL-GROUP, need to set Retrieval type as PCDB */
                if( (CU_CONTENT_TYPE_PVR == type) ||
                    (CU_CONTENT_TYPE_GROUP == type))
                {
                    request_info->mdm_ret_src = API_MDM_RETRIEVAL_SOURCE_PCDB;
                }
                else
                {
                    request_info->mdm_ret_src = API_MDM_RETRIEVAL_SOURCE_CMDC;
                }
                mdm_status = MDM_INT_STATUS_OK;
            }
            break;

            case CU_CONTENT_SOURCE_CMDC:
            {
                request_info->mdm_ret_src = API_MDM_RETRIEVAL_SOURCE_CMDC;
                mdm_status = MDM_INT_STATUS_OK;
            }
            break;

            case CU_CONTENT_SOURCE_MRDVR:
            {
                if((CU_CONTENT_TYPE_PVR == type) || (CU_CONTENT_TYPE_GROUP == type))
                {
                    request_info->mdm_ret_src = API_MDM_RETRIEVAL_SOURCE_MRDVR;
                    mdm_status = MDM_INT_STATUS_OK;
                }
            }
            break;

            default:
            break;
        }

        if(API_MDM_RETRIEVAL_SOURCE_MRDVR == request_info->mdm_ret_src)
        {
            mdm_status = MDM_CTRL_AllocateMemory(
                                sizeof(MRDVR_REQUEST_INFO),
                                (void **)&request_info->req_info.mrdvr_req_info);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_ERROR(("Failed to allocate Memory"));
                break;
            }

            /* Reset MRDVR Structure Slot */
            MDM_RMD_ResetMRDVRInfoSlot(request_info->req_info.mrdvr_req_info);

            /* Copy the Contnet Identifier which will be used while retrieval */
            strncpy(
                    (char *)request_info->req_info.mrdvr_req_info->content_identifier,
                    (const char *)content_identifier,
                    MDM_MAX_IDENTIFIER_LENGTH);
        }

        else if(API_MDM_RETRIEVAL_SOURCE_PCDB == request_info->mdm_ret_src)
        {
            mdm_status = MDM_CTRL_AllocateMemory(
                                sizeof(PCDB_REQUEST_INFO),
                                (void **)&request_info->req_info.pcdb_req_info);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_ERROR(("Failed to allocate Memory"));
                break;
            }

            /* Reset PCDB Structure Slot */
            memset(request_info->req_info.pcdb_req_info, 0, sizeof(PCDB_REQUEST_INFO));

            /* Copy the Contnet Identifier which will be used while retrieval */
            strncpy(
                    (char *)request_info->req_info.pcdb_req_info->content_identifier,
                    (const char *)content_identifier,
                    MDM_MAX_IDENTIFIER_LENGTH);

            /* Get the Program ID from the Content Utility */
            status = CU_GetContentReference(
                        content_identifier,
                        CU_GET_REF_TYPE_PROGRAM_ID,
                        &(request_info->req_info.pcdb_req_info->program_id),
                        sizeof(uint32_t));
            if ((OK != status ) || (request_info->req_info.pcdb_req_info->program_id == 0))
            {
                 MDM_LOG_ERROR(("Failed to Get Program ID from CU"));
                 mdm_status = MDM_INT_STATUS_NOT_OK;
                 break;
            }

            MDM_LOG_INFO1(("Content Identifier: %s Program ID: 0x%X",
                    request_info->req_info.pcdb_req_info->content_identifier,
                    request_info->req_info.pcdb_req_info->program_id));
        }

    }while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}



/*****************************************************************************
 *  Function Name : MDM_RMD_ParseSystemLangString
 *****************************************************************************/
 /*!
 *  \brief          This function Parse the Language System string & it will
 *                  return the pointer to the Language string.
 *
 *  \param[in]       syslang_handle - System Language Handle
 *
 *  \param[out]     lang_string - Pointer to Parsed Language String.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_STATUS_OK - Request executed successfully.
 *                    MDM_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_RMD_ParseSystemLangString(
                        SYSTEMLANG_ISO639       syslang_handle,
                        uint8_t *               lang_string)
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS           sys_status = SYSTEMLOCATOR_STATUS_OK;
    SYSTEMLANG_ISO639_CODE  sys_lang;
    uint32_t                lang_index = 0;

    MDM_DECLARE_FUNCTION("MDM_RMD_ParseSystemLangString");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* Decode Language Handle to get the Language String */ /*lint -e778 */
        sys_status = SYSTEMLANG_GetIso639Code(
                        syslang_handle,
                        (SYSTEMLANG_ISO639_CODE *)&sys_lang);
        if(SYSTEMLANG_STATUS_OK != sys_status)
        {
            MDM_LOG_ERROR(("Decode System String return status %d",
            sys_status));
            break;
        } /*lint +e778 */

        for(lang_index = 0;
            lang_index < SYSTEMLANG_BYTES_IN_ISO639_CODE;
            lang_index++)
        {
            lang_string[lang_index] = sys_lang.code[lang_index];
        }

        lang_string[SYSTEMLANG_BYTES_IN_ISO639_CODE] = '\0';

        MDM_LOG_INFO1(("MRDVR language: '%s'",lang_string));

        /* Everything is OK */
        mdm_status = MDM_INT_STATUS_OK;

    } while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/*****************************************************************************
 *  Function Name : MDM_RMD_AddDataInResponseInfo
 *****************************************************************************/
 /*!
 *  \brief          This function Reset & fill the required params into
 *                  Response strcture from the Request strcture & add the
 *                  response_info pointer into Global response_info node.
 *
 *  \param[in]      request_info     - Pointer to Request Info.
 *  \param[in/out]  response_info    - Pointer to Response Info.
 *
 *  \return           void
 *
 *****************************************************************************/
void MDM_RMD_AddDataInResponseInfo(
                        MDM_RMD_REQUEST_INFO*   request_info,
                        MDM_RMD_RESPONSE_INFO*  response_info)
{
    MDM_DECLARE_FUNCTION("MDM_RMD_AddDataInResponseInfo");
    MDM_LOG_FN_ENTRY();

    response_info->mdm_ret_src              = request_info->mdm_ret_src;
    response_info->mdm_retrieval_type       = request_info->mdm_ret_type;
    response_info->mdm_rmd_request_handle   = request_info->mdm_rmd_request_handle;
    response_info->object_handle_ptr        = NULL;
    response_info->cmdc_req_params          = NULL;
    response_info->mdm_calback              = request_info->mdm_calback;
    response_info->user_tag                 = request_info->user_tag;
    response_info->cm_session_handle        = request_info->cm_session_handle;
    response_info->next                     = NULL;

    /*
     * Add the New Response Info Structure in the
     * Head of the Main Node
     *//*lint -save -e740 */

    (void)MDM_Utils_AddNode(
        (MDM_NODE **)&g_mdm_response_info,
        (MDM_NODE *)response_info);

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}


/*****************************************************************************
 *  Function Name : MDM_RMD_RemoveResponseHandle
 *****************************************************************************/
 /*!
 *  \brief          This function remove the Response info node stored into
 *                  global node g_mdm_response_info.
 *
 *                  While doing perform request RMD Client will create node into
 *                  g_mdm_response_info. If cancel request happens then need
 *                  to free the Response info.
 *
 *  \param[in]      mdm_response_info    -   Response Info Structure.
 *
 *  \return           void
 *
 *****************************************************************************/
void MDM_RMD_RemoveResponseHandle(
                    MDM_RMD_RESPONSE_INFO * mdm_response_info)
{
    MDM_INT_STATUS                  mdm_status = MDM_INT_STATUS_OK;
    MDM_RMD_OBJECT_HANDLE_INFO *    temp_object_handle_ptr = NULL;

    MDM_DECLARE_FUNCTION("MDM_RMD_RemoveResponseHandle");
    MDM_LOG_FN_ENTRY();


    /* Free the Memory allocated for Object Handle Pointers */
    while(NULL != mdm_response_info->object_handle_ptr)
    {
        temp_object_handle_ptr = mdm_response_info->object_handle_ptr;

        if(NULL != temp_object_handle_ptr->response_handle_ptr)
        {
            MDM_CTRL_FreeMemory(temp_object_handle_ptr->response_handle_ptr);
            temp_object_handle_ptr->response_handle_ptr = NULL;
        }

        /*
         * Free object_handle_ptr from the Main Node of Object Handle
         *//*lint -save -e740 */
        mdm_status = MDM_Utils_RemoveNode(
                                (MDM_NODE **)&mdm_response_info->object_handle_ptr,
                                (MDM_NODE *)temp_object_handle_ptr);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_FATAL(("Failed to Remove response_info"));
            break;
        }
        /*lint -restore */
    }

    /*
     * Remove Response Structure from the Main Node
     *//*lint -save -e740 */
    mdm_status = MDM_Utils_RemoveNode(
                            (MDM_NODE **)&g_mdm_response_info,
                            (MDM_NODE *)mdm_response_info);
    if(MDM_INT_STATUS_OK != mdm_status)
    {
        MDM_LOG_FATAL(("Failed to Remove response_info"));
    }
    /*lint -restore */


    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MDM_RMD_GetResponseInfoFromSessionHandle
 *****************************************************************************/
 /*!
 *  \brief          This function get the Pointer to Response Info structure
 *                  by using given Cache Manager Session Handle.
 *
 *  \param[in]      cm_session_handle   - Cache Manager Session Handle.
 *
 *  \return         MDM_RMD_RESPONSE_INFO
 *
 *****************************************************************************/
MDM_RMD_RESPONSE_INFO * MDM_RMD_GetResponseInfoFromSessionHandle(
                                      uint32_t      cm_session_handle)
{
    MDM_INT_STATUS              mdm_status    = MDM_INT_STATUS_NOT_OK;
    MDM_RMD_RESPONSE_INFO*      response_info  = NULL;

    MDM_DECLARE_FUNCTION("MDM_RMD_GetResponseInfoFromSessionHandle");
    MDM_LOG_FN_ENTRY();

    response_info = g_mdm_response_info;

    while(NULL != response_info)
    {
        if(response_info->cm_session_handle == cm_session_handle)
        {
            /* Everything is OK */
            mdm_status = MDM_INT_STATUS_OK;
            break;
        }
        response_info = response_info->next;
    }

    if(MDM_INT_STATUS_OK != mdm_status)
    {
        response_info = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (response_info);
}


/******************************************************************************
 *  Function Name : MDM_RMD_GetRequestInfoFromSessionHandle
 *****************************************************************************/
 /*!
 *  \brief          This function get the Pointer to Request Info structure
 *                  by using given Cache Manager Session Handle.
 *
 *  \param[in]      session_handle   - Cache Manager Session Handle.
 *
 *  \return         MDM_RMD_REQUEST_INFO
 *
 *****************************************************************************/
MDM_RMD_REQUEST_INFO * MDM_RMD_GetRequestInfoFromSessionHandle(
                                   uint32_t        session_handle)
{
    MDM_INT_STATUS              mdm_status      = MDM_INT_STATUS_NOT_OK;
    MDM_RMD_REQUEST_INFO*       request_info = NULL;
    uint32_t                    max_requests    = 0;
    uint32_t                    pool_index;

    MDM_DECLARE_FUNCTION("MDM_RMD_GetRequestInfoFromSessionHandle");
    MDM_LOG_FN_ENTRY();

    /* Get the Max Request count */
    MDM_RMD_GetMaxRequest(&max_requests);

    request_info = g_mdm_request_info;

    for(pool_index = 0; pool_index < max_requests; pool_index++)
    {

        if(session_handle == request_info->cm_session_handle)
        {
            /* Break from the Loop to return the Request Info Sturcture */
            mdm_status = MDM_INT_STATUS_OK;
            break;
        }
        request_info++;
    }

    /*
     *If session_handle not matched with any request Info Structure,
     * returns NULL
     */
    if(MDM_INT_STATUS_OK != mdm_status)
    {
        request_info = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (request_info);
}

/*****************************************************************************
 *  Function Name : MDM_RMD_GetResponseInfoFromRequestHandle
 *****************************************************************************/
 /*!
 *  \brief          This function returns Pointer to the Response Info Structure
 *                  for given Request Handle.
 *
 *  \param[in]         request_handle -  Response handle
 *  \param[out]       is_response_available -  If Response is available flag will be set.
 *
 *  \return         MDM_RMD_RESPONSE_INFO
 *
 *****************************************************************************/
MDM_RMD_RESPONSE_INFO * MDM_RMD_GetResponseInfoFromRequestHandle(
                                    API_MDM_Request_Handle request_handle,
                                    bool *                 is_response_available)
{
    MDM_INT_STATUS              mdm_status      = MDM_INT_STATUS_NOT_OK;
    MDM_RMD_RESPONSE_INFO*      response_info   = NULL;

    MDM_DECLARE_FUNCTION("MDM_RMD_GetResponseInfoFromRequestHandle");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("Input request_handle 0x%X", request_handle));

    response_info = g_mdm_response_info;
    *is_response_available = false;

    if(NULL != response_info)
    {
        while(NULL != response_info)
        {
            if(response_info->mdm_rmd_request_handle == request_handle)
            {
                if(response_info->object_handle_ptr)
                {
                    *is_response_available = true;
                }
                /* Break from the Loop to return the Request Info Sturcture */
                mdm_status = MDM_INT_STATUS_OK;
                break;
            }
            response_info = response_info->next;
        }
    }

    /*
     *If mdm_rmd_request_handle not matched with any Response Info Structure,
     * returns NULL
     */
    if(MDM_INT_STATUS_OK != mdm_status)
    {
        response_info = NULL;
    }

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
    return (response_info);
}


/******************************************************************************
  *  Function Name : MDM_RMD_GetRequestResponseInfoFromResponseHandle
 *****************************************************************************/
 /*!
 *  \brief          This function will returns Pointer to Request & Response
 *                  Info Strcture for given Response Handles.
 *
 *                  This function search the given Response handles in to
 *                  Head node of the Response Info Structure & return the
 *                  Pointer of Response Info of matched Response Handle.
 *
 *  \param[in]      response_handle     - Pointer to Response Handles
 *
 *  \param[out]     ret_request_info    - Pointer to Request Info Structure.
 *
 *  \param[out]     ret_response_info   - Pointer to Response Info Structure.
 *
 *  \param[in]      retrival_mode       - MDM_RMD_RETRIEVAL_MODE
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_RMD_GetRequestResponseInfoFromResponseHandle(
                            API_MDM_Response_Handle *   response_handle,
                            MDM_RMD_REQUEST_INFO **     ret_request_info,
                            MDM_RMD_RESPONSE_INFO **    ret_response_info,
                            MDM_RMD_RETRIEVAL_MODE      retrival_mode)
{
    MDM_INT_STATUS                  mdm_status      = MDM_INT_STATUS_NOT_OK;
    MDM_RMD_RESPONSE_INFO*          response_info = NULL;
    MDM_RMD_OBJECT_HANDLE_INFO *    temp_obj_info = NULL;
    API_MDM_Response_Handle *       temp_object_handle_ptr = NULL;
    uint32_t                        mdm_index = 0;

    MDM_DECLARE_FUNCTION("MDM_RMD_GetRequestResponseInfoFromResponseHandle");
    MDM_LOG_FN_ENTRY();

    response_info = g_mdm_response_info;

    /* Loop through Response Info Structure (MDM_RMD_RESPONSE_INFO) */
    while(NULL != response_info)
    {
        temp_obj_info = response_info->object_handle_ptr;

        /* Loop through Object Handle Info Structure (MDM_RMD_OBJECT_HANDLE_INFO) */
        while(NULL != temp_obj_info)
        {
            temp_object_handle_ptr = temp_obj_info->response_handle_ptr;

            /* Search the Given Response Handle */
            for(mdm_index = 0;
                mdm_index < temp_obj_info->num_elements;
                mdm_index++)
            {
                /*
                 * Check only 1st Response Handle.
                 * No need to check other handles
                 */
                if(response_handle[0] ==  temp_object_handle_ptr[mdm_index])
                {
                    /* All is Well */
                    mdm_status = MDM_INT_STATUS_OK;
                    break;
                }
            }

            /* If Handle matches Break the Loop */
            if(MDM_INT_STATUS_OK == mdm_status)
                break;

            temp_obj_info = temp_obj_info->next;
        }

        /* If Handle matches Break the Loop */
        if(MDM_INT_STATUS_OK == mdm_status)
            break;

        response_info = response_info->next;
    }

    /* Return the Request & Rreponse Info Structure */
    if((MDM_INT_STATUS_OK == mdm_status) && (NULL != response_info))
    {

        /* Get the Request Handle */
        if((MDM_RMD_RETRIEVAL_MODE_REQ_INFO == retrival_mode) ||
          (MDM_RMD_RETRIEVAL_MODE_BOTH == retrival_mode))
        {
            /* Verify the Request Handle */
            mdm_status = MDM_RMD_VerifyRequestHandle(
                        response_info->mdm_rmd_request_handle);
            if(MDM_INT_STATUS_OK == mdm_status)
            {
                *ret_request_info = g_mdm_request_info +
                        MDM_RMD_GET_ARRAY_INDEX(response_info->mdm_rmd_request_handle);
            }
            else
            {
                MDM_LOG_ERROR(("Verify Request Handle Failed"));
            }
        }

        /* Get the Response Handle */
        if((MDM_RMD_RETRIEVAL_MODE_RES_INFO == retrival_mode) ||
          (MDM_RMD_RETRIEVAL_MODE_BOTH == retrival_mode))
        {
            *ret_response_info = response_info;
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_RMD_CacheResponseObjectHandles
 *****************************************************************************/
 /*!
 *  \brief         This function Caches the Response/Object Handles in to
 *                 Response Info Structure.
 *
 *  \param[in/out]  mdm_response_info   - Point to Response Info Structure
 *                                         in which Response/Object Handles
 *                                         need to be cached.
 *
 *  \param[in]      num_elements        - Number of Object Handle in
 *                                          res_obj_handle pointer.
 *
 *  \param[in]      res_obj_handle      - Pointer to Response/Object Handles.
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_RMD_CacheResponseObjectHandles(
                            MDM_RMD_RESPONSE_INFO *     mdm_response_info,
                            uint32_t                    num_elements,
                            uint32_t *                  res_obj_handle)
{
    MDM_INT_STATUS                  mdm_status = MDM_INT_STATUS_OK;
    MDM_RMD_OBJECT_HANDLE_INFO *    obj_info_ptr = NULL;

    MDM_DECLARE_FUNCTION("MDM_RMD_CacheResponseObjectHandles");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* Allocate memory for Caching the OBJECT_HANDLE_INFO Handles */
        mdm_status = MDM_CTRL_AllocateMemory(
                            sizeof(MDM_RMD_OBJECT_HANDLE_INFO),
                            (void**)&obj_info_ptr);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_FATAL(("memory alloc failed for obj_info_ptr"));
            break;
        }

        /* Memset the Allocated Memory */
        memset(obj_info_ptr, 0, sizeof(MDM_RMD_OBJECT_HANDLE_INFO));

        /* Allocate memory for Caching the Response/Object Handles */
        mdm_status = MDM_CTRL_AllocateMemory(
                            sizeof(uint32_t) * num_elements,
                            (void**)&obj_info_ptr->response_handle_ptr);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_FATAL(("memory alloc failed for obj_handle_ptr"));
            break;
        }
        /* Memset the Allocated Memory */
        memset(obj_info_ptr->response_handle_ptr, 0, sizeof(uint32_t) * num_elements);

        /* Fill OBJECT_HANDLE_INFO Structure */
        obj_info_ptr->num_elements  = num_elements;
        obj_info_ptr->next          = NULL;

        /* Copy Response/Object Handles */
        memcpy(
               obj_info_ptr->response_handle_ptr,
               res_obj_handle,
               (sizeof(uint32_t) * num_elements));

        /*
         * Add the New Response Pointer Structure in the
         * Head of the Main Node
         */
        /*lint -save -e740 */
        mdm_status = MDM_Utils_AddNode(
                            (MDM_NODE **)&mdm_response_info->object_handle_ptr,
                            (MDM_NODE *)obj_info_ptr);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_FATAL(("Failed to Add res_obj_handle_ptr"));
            break;
        }
        /*lint -restore*/
    } while(false);

    if(MDM_INT_STATUS_OK != mdm_status)
    {
        if(NULL != obj_info_ptr)
        {
            if(NULL != obj_info_ptr->response_handle_ptr)
            {
                (void)MDM_CTRL_FreeMemory(obj_info_ptr->response_handle_ptr);
                obj_info_ptr->response_handle_ptr = NULL;
            }

            (void)MDM_CTRL_FreeMemory(obj_info_ptr);
            obj_info_ptr = NULL;
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}



/*****************************************************************************
 *  Function Name : MDM_RMD_VerifyRequestHandle
 *****************************************************************************/
 /*!
 *  \brief            This fuction Verifies the Request Handle.
 *
 *  \param[in]       request_handle  -  Request Handle that is already created
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_RMD_VerifyRequestHandle(API_MDM_Request_Handle request_handle)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_OK;
    uint32_t                    max_requests = 0;
    uint32_t                    mdm_arr_index = 0;

    MDM_DECLARE_FUNCTION("MDM_RMD_VerifyRequestHandle");
    MDM_LOG_FN_ENTRY();

    /* Get  Max Request Count */
    MDM_RMD_GetMaxRequest(&max_requests);

    /* Get the Request Info Array Index */
    mdm_arr_index = MDM_RMD_GET_ARRAY_INDEX(request_handle);

    /* Verify the Request Handle Index */
    if(mdm_arr_index > max_requests)
    {
        MDM_LOG_ERROR(("Invalid request handle 0x%X", request_handle));
        mdm_status = MDM_INT_STATUS_NOT_OK;
    }
    else
    {
        MDM_LOG_INFO1(("request handle Array Index 0x%X", mdm_arr_index));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}




/*****************************************************************************
 *  Function Name : MDM_RMD_FreeReconfigureMemory
 *****************************************************************************/
 /*!
 *  \brief            This fuction Free already allocated memory for previous
 *                    configuration.
 *
 *  \param[in]       request_info  -  request_info structure slot.
 *
 *  \return         void
 *
 *****************************************************************************/
void MDM_RMD_FreeReconfigureMemory(
                            MDM_RMD_REQUEST_INFO*   request_info)
{
    MDM_DECLARE_FUNCTION("MDM_RMD_FreeReconfigureMemory");
    MDM_LOG_FN_ENTRY();

    /*
     * Application can use same previous Request handle & MetaData Handle
     * to configure the Request. So, need to free the Previous
     * MRDVR Request Info Structure.
     */
    if((NULL != request_info->req_info.mrdvr_req_info) &&
       (API_MDM_RETRIEVAL_SOURCE_MRDVR == request_info->mdm_ret_src))
    {
        (void)MDM_RMD_FreeMRDVRInfoSlot(request_info->req_info.mrdvr_req_info);
        request_info->req_info.mrdvr_req_info = NULL;
    }

    /*
     * Application can use same previous Request handle & MetaData Handle
     * to configure the Request. So, need to free the Previous
     * PCDB Request Info Structure.
     */
    if((NULL != request_info->req_info.pcdb_req_info) &&
       (API_MDM_RETRIEVAL_SOURCE_PCDB == request_info->mdm_ret_src))
    {
        (void)MDM_CTRL_FreeMemory(request_info->req_info.pcdb_req_info);
        request_info->req_info.pcdb_req_info = NULL;
    }

    /*
     * Application can use same previous Request handle & MetaData Handle
     * to configure the Request. So, need to free the Previous
     * Filter Param Info Structure.
     */
    if(NULL != request_info->filter_sort_params.p_filter_params)
    {
        (void)MDM_CTRL_FreeMemory(request_info->filter_sort_params.p_filter_params);
        request_info->filter_sort_params.p_filter_params = NULL;
    }

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}

/*****************************************************************************
 *  Function Name : MDM_RMD_FreeRePerformCMDCMemory
 *****************************************************************************/
 /*!
 *  \brief            This fuction Free already allocated memory for previous
 *                    CMDC Perform Request.
 *
 *  \param[in]       request_info  -  request_info structure slot.
 *
 *  \return         void
 *
 *****************************************************************************/
void MDM_RMD_FreeRePerformCMDCMemory(
                            MDM_RMD_REQUEST_INFO*   request_info)
{

    MDM_DECLARE_FUNCTION("MDM_RMD_FreeRePerformCMDCMemory");
    MDM_LOG_FN_ENTRY();

    if(NULL != request_info->cmdc_req_params)
    {
        /* Free metadata_info Info Memory */
        if(NULL != request_info->cmdc_req_params->info.metadata_info)
        {
            (void)MDM_CTRL_FreeMemory(request_info->cmdc_req_params->info.metadata_info);
            request_info->cmdc_req_params->info.metadata_info = NULL;
        }

        /* Free CMDC Request Param Info Memory */
        (void)MDM_CTRL_FreeMemory(request_info->cmdc_req_params);
        request_info->cmdc_req_params = NULL;
    }

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}


/*****************************************************************************
 *  Function Name : MDM_RMD_ResetMRDVRInfoSlot
 *****************************************************************************/
 /*!
 *  \brief          Reset the MRDVR Request Info Slot
 *
 *  \param[in]       mrdvr_info   -  mrdvr_info
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_STATUS_OK - Request executed successfully.
 *                    MDM_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
void MDM_RMD_ResetMRDVRInfoSlot(MRDVR_REQUEST_INFO *  mrdvr_info)
{
    MDM_DECLARE_FUNCTION("MDM_RMD_ResetMRDVRInfoSlot");
    MDM_LOG_FN_ENTRY();

    memset(mrdvr_info, 0, sizeof(MRDVR_REQUEST_INFO));

    mrdvr_info->param_bag_handle    = PARAMBAG_INVALID_HANDLE;
    mrdvr_info->nav_usr_tag         = API_MDM_INVALID_HANDLE;

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}


