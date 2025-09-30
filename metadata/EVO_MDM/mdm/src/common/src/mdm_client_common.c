/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :MDM
*  Task/Module Name    :
*  File Name           :mdm_client_common.c
*  Author              :Mahind PG
*  Originated          :6/12/2011
*
*  Description         :This function initialize & Configure Cache Manager &
*                       Agent.
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830*/
/* ANSI Includes */
#include <string.h>
#include <stdbool.h>
#include <nds/xstd.h>

/* CMCF Inc */
#include "diag_log.h"
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemutil_xml.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "memman_api.h"
#include "systemalarm.h"
#include "dbengine_api.h"

/* MDM API Includes  */
#include "apiofs.h"
#include "apimdm.h"

/* External includes */
/*lint -e760 */
#include "deviceman.h"
#include "content_util.h"
#include "sam.h"
/*lint +e760 */

/* Intermodule includes */
#include "mdm_internal.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "mdm_utils.h"
#include "dbengine_api.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_client_interface.h"
#include "mdm_mda_interface.h"
#include "mdm_log.h"
#include "mdm_mda_http.h"
#include "mdm_mda_cmdc.h"
#include "mdm_rmd_client.h"
#include "mdm_storage.h"
#include "mdm_chl_cm_client.h"
#include "mdm_tnl_cm_client.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830*/

/*===========================================================================*/
/*========================== Local Variable =================================*/
/*===========================================================================*/

#ifdef ENABLE_FEATURE_VOD_PHASE3
#define MDM_NUM_FILES           (3) /*TNL-INDEX (HDD + BFS), TNL_CFG(HDD+BFS), VOD */ 
#else
#define MDM_NUM_FILES           (2) /*TNL-INDEX (HDD + BFS), TNL_CFG(HDD+BFS) */ 
#endif

static uint32_t    g_all_feature_mask = 0U;

static bool f_is_deletion_in_progress = false;

static MDM_CLIENT_PENDING_LIST *f_collection_pending_list = NULL;

static API_MDM_SUBSCRIBER_INFO f_subscription_info = {0, 0};

static ULONG f_subscriber_type = 0;


/*===========================================================================*/
/*========================== Static Function =================================*/
/*===========================================================================*/

static MDM_INT_STATUS MDM_CLIENT_Common_SetAndAllocateAssetConfig(void);
static void MDM_CLIENT_Common_StorageCallback(MDM_STORAGE_TYPE storage_type,
                     MDM_STORAGE_STATE storage_state,
                     MDM_STORAGE_EVENT storage_event);


/*===========================================================================*/
/*========================== Functions Definitions ==========================*/
/*===========================================================================*/

/******************************************************************************
 *  Function Name : MDM_CLIENT_Common_Initialize
 *****************************************************************************/
 /*!
 *  \brief            This function initialised all MDM property types.
 *
 *  \param[in]        None
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CLIENT_Common_Initialize(void)
{
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_CLIENT_Common_Initialize");
    MDM_LOG_FN_ENTRY();

    mdm_status = MDM_CLIENT_Common_SetAndAllocateAssetConfig();
    if (MDM_INT_STATUS_OK != mdm_status)
    {
        MDM_LOG_FATAL(("Failed to init Configuration for the asset status 0x%X",
                                mdm_status));
    }

   MDM_LOG_FN_EXIT(mdm_status);
   return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_CLIENT_Common_ReadFeatureSupportValues
 *****************************************************************************/
 /*!
 *  \brief            This functions check whether feature set or not, as per
 *                    it will set the mask of g_all_feature_mask flag.
 *
 *  \param[in]        None
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CLIENT_Common_ReadFeatureSupportValues(void)
{
    MDM_INT_STATUS  mdm_status = MDM_INT_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE  config_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t        config_value = 0;

    MDM_DECLARE_FUNCTION("MDM_CLIENT_Common_ReadFeatureSupportValues");
    MDM_LOG_FN_ENTRY();

    do
    {
        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_OpenFile(
                                       (char*)MDM_CONFIG_FILE,
                                       &config_handle))
        {
            MDM_LOG_FATAL(("Failed to open config file"));
            break;
        }

        /* Read for THUMBNAIL Feature value */
        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                            MDM_FEATURE_CONFIG,
                                            MDM_THUMBNAIL_ENABLED,
                                            &config_value))
        {
            MDM_LOG_FATAL(("Failed to Read for THUMBNAIL Feature value"));
            break;
        }
        /* Set global feature mask value */
        if (0 != config_value)
        {
            MDM_SET_FLAG(g_all_feature_mask, (uint32_t)MDM_FEATURE_THUMBNAIL);
        }

        /* Read for CHANNEL_LOGO Feature value */
        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                            MDM_FEATURE_CONFIG,
                                            MDM_CHL_CSN_ENABLED,
                                            &config_value))
        {
            MDM_LOG_FATAL(("Failed to Read for CHANNEL_LOGO Feature value"));
            break;
        }
        /* Set global feature mask value */
        if (0 != config_value)
        {
            MDM_SET_FLAG(g_all_feature_mask, (uint32_t)MDM_FEATURE_CHANNEL_LOGO);
        }

        /* Read for RICHUI Feature value */
        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                            MDM_FEATURE_CONFIG,
                                            MDM_RICHUI_ENABLED,
                                            &config_value))
        {
            MDM_LOG_FATAL(("Failed to Read for RICHUI Feature value"));
            break;
        }
        /* Set global feature mask value */
        if (0 != config_value)
        {
            MDM_SET_FLAG(g_all_feature_mask, (uint32_t)MDM_FEATURE_RICHUI);
        }

        /* Read for MRDVR Feature value */
        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                            MDM_FEATURE_CONFIG,
                                            MDM_MRDVR_ENABLED,
                                            &config_value))
        {
            MDM_LOG_FATAL(("Failed to Read for MRDVR Feature value"));
            break;
        }
        /* Set global feature mask value */
        if (0 != config_value)
        {
            MDM_SET_FLAG(g_all_feature_mask, (uint32_t)MDM_FEATURE_MRDVR);
        }

        /* Read for PCDB Feature value */
        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                            MDM_FEATURE_CONFIG,
                                            MDM_PCDB_ENABLED,
                                            &config_value))
        {
            MDM_LOG_FATAL(("Failed to Read for PCDB Feature value"));
            break;
        }
        /* Set global feature mask value */
        if (0 != config_value)
        {
            MDM_SET_FLAG(g_all_feature_mask, (uint32_t)MDM_FEATURE_PCDB);
        }

        /* Read for CACHE Feature value */
        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                            MDM_FEATURE_CONFIG,
                                            MDM_CACHE_ENABLED,
                                            &config_value))
        {
            MDM_LOG_FATAL(("Failed to Read for CACHE Feature value"));
            break;
        }
        /* Set global feature mask value */
        if (0 != config_value)
        {
            MDM_SET_FLAG(g_all_feature_mask, (uint32_t)MDM_FEATURE_CACHE);
        }

        /* All is Well */
        mdm_status = MDM_INT_STATUS_OK;

        MDM_LOG_INFO1(("Features Enabled: 0x%X",g_all_feature_mask));

    }while(false);

   if(SYSTEMCONFIG_HANDLE_INVALID != config_handle)
   {
       if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_CloseFile(config_handle))
       {
          MDM_LOG_FATAL(("Failed to close config file"));
          mdm_status = MDM_INT_STATUS_NOT_OK;
       }
   }

   MDM_LOG_FN_EXIT(mdm_status);
   return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_CLIENT_Common_SetAndAllocateAssetConfig
 *****************************************************************************/
 /*!
 *  \brief            This function request all property types to set & allocate
 *                    Configure parameters set in the configuration file.
 *
 *  \param[in]        None
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_STATUS_OK - Request executed successfully.
 *                    MDM_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_CLIENT_Common_SetAndAllocateAssetConfig(void)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_OK;
    API_MDM_RETRIEVAL_SOURCE    index_source_type = API_MDM_RETRIEVAL_SOURCE_UNDEF;
    API_MDM_RETRIEVAL_SOURCE    image_source_type = API_MDM_RETRIEVAL_SOURCE_UNDEF;
    MDM_DBE_CONFIG              dbe_config = {0};
    uint32_t                    feature_enabled_mask;
    SYSTEMCONFIG_HANDLE         config_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t                    num_of_cmdc_clients = 0;
    uint32_t                    max_rmd_requests;
    uint16_t                    number_of_files = 0U;

    MDM_DECLARE_FUNCTION("MDM_CLIENT_Common_SetAndAllocateAssetConfig");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* Read Feature enabled Mask Value */
        feature_enabled_mask = MDM_CLIENT_Common_GetFeatureEnabledMask();

        /* If only CACHEing Feature enable then no need to verify other Features */
        if((uint32_t)MDM_FEATURE_CACHE == feature_enabled_mask)
        {
            /* All is Well */
            mdm_status = MDM_INT_STATUS_OK;
            break;
        }

        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_OpenFile(
                                       (char*)MDM_CONFIG_FILE,
                                       &config_handle))
        {
            MDM_LOG_FATAL(("Failed to open config file"));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        /* do process for Thumbnail */
        if (MDM_IS_FLAG_SET(feature_enabled_mask, (uint32_t)MDM_FEATURE_THUMBNAIL))
        {
             if ( MDM_INT_STATUS_OK != MDM_TNL_ReadConfiguration(
                                                    config_handle,
                                                    &index_source_type,
                                                    &image_source_type))
             {
                MDM_LOG_FATAL(("Set configuration for THUMBNAIL failed"));
                mdm_status = MDM_INT_STATUS_NOT_OK;
                break;
             }

             if(API_MDM_RETRIEVAL_SOURCE_CMDC == index_source_type)
             {
                num_of_cmdc_clients++;
             }

            number_of_files += MDM_NUM_FILES;

            MDM_MDA_Init(image_source_type,MDM_CM_GetSourceStatus);
        }

        /* do process for Channel Logo */
        if(MDM_IS_FLAG_SET(feature_enabled_mask, (uint32_t)MDM_FEATURE_CHANNEL_LOGO))
        {
            if( MDM_INT_STATUS_OK != MDM_CHL_ReadConfiguration(
                                                 config_handle,
                                                 &index_source_type,
                                                 &image_source_type))
            {
                MDM_LOG_FATAL(("Set configuration for CHL failed"));
                mdm_status = MDM_INT_STATUS_NOT_OK;
                break;
            }

            if(API_MDM_RETRIEVAL_SOURCE_CMDC == index_source_type)
            {
                num_of_cmdc_clients++;
            }

            number_of_files += MDM_NUM_FILES;

            MDM_MDA_Init(image_source_type, MDM_CM_GetSourceStatus);

        }

        /* do process for RICHUI */
        if(MDM_IS_FLAG_SET(feature_enabled_mask, (uint32_t)MDM_FEATURE_RICHUI))
        {
            /* Read Maximum Request At A time value from MDM cfg file */
            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                     REQUEST_CONFIG,
                                                     MDM_MAX_REQUESTS_AT_TIME,
                                                     &max_rmd_requests))
            {
                MDM_LOG_FATAL(("Failed to get config integer MDM_MAX_REQUESTS_AT_TIME"));
                mdm_status = MDM_INT_STATUS_NOT_OK;
                break;
            }

            num_of_cmdc_clients += max_rmd_requests;
        }


       if((MDM_IS_FLAG_SET(feature_enabled_mask, (uint32_t)MDM_FEATURE_RICHUI)) ||
          (MDM_IS_FLAG_SET(feature_enabled_mask, (uint32_t)MDM_FEATURE_THUMBNAIL)) ||
          (MDM_IS_FLAG_SET(feature_enabled_mask, (uint32_t)MDM_FEATURE_CHANNEL_LOGO)))
       {
           if(0 != num_of_cmdc_clients)
           {
               mdm_status = MDM_MDA_Initialise(
                                      API_MDM_RETRIEVAL_SOURCE_CMDC,
                                      num_of_cmdc_clients);
           }

           if((MDM_IS_FLAG_SET(feature_enabled_mask, (uint32_t)MDM_FEATURE_THUMBNAIL)) ||
              (MDM_IS_FLAG_SET(feature_enabled_mask, (uint32_t)MDM_FEATURE_CHANNEL_LOGO)))
           {

               dbe_config.max_number_of_db_files = number_of_files;

               MDM_LOG_INFO1(("Number of db files 0x%X",
                               dbe_config.max_number_of_db_files));

               mdm_status = MDM_DBE_Init(&dbe_config);
               if (MDM_INT_STATUS_OK != mdm_status )
               {
                   MDM_LOG_FATAL(("DB sqlite init failed: 0x%X files cnt: 0x%X",
                               mdm_status, number_of_files));
                   mdm_status = MDM_INT_STATUS_NOT_OK;
                   break;
               }
           }
       }
    } while(false);

    if(SYSTEMCONFIG_HANDLE_INVALID != config_handle)
    {
        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_CloseFile(config_handle))
        {
           MDM_LOG_FATAL(("Failed to close config file"));
           mdm_status = MDM_INT_STATUS_NOT_OK;
        }
    }

   MDM_LOG_FN_EXIT(mdm_status);
   return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_CLIENT_Common_InitAssetParam
 *****************************************************************************/
/*!
 *
 * @Brief    This function checks for the number of feature and inits
 *            the data structure by reading the config file.
 * @Params:
 *
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *****************************************************************************/
MDM_INT_STATUS MDM_CLIENT_Common_InitAssetParam(void)
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_OK;
    SYSTEMCONFIG_HANDLE     config_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t                feature_enabled_mask;
    uint32_t                chl_ondemand_value = 0;
    uint32_t                thumbnail_ondemand_value = 0;
    uint32_t                max_rmd_requests = 0;
    uint16_t                max_toc_clients = 0;
    uint16_t                max_on_demand_session = 0;
    uint16_t                max_metadata_on_demand_sessions = 0;
    uint32_t                max_file_request_value = 0;
    uint16_t                max_file_sessions = 0;

    MDM_DECLARE_FUNCTION("MDM_CLIENT_Common_InitAssetParam");
    MDM_LOG_FN_ENTRY();

    /* Read Feature enabled Mask Value */
    feature_enabled_mask = MDM_CLIENT_Common_GetFeatureEnabledMask();

    do
    {
        /* If only CACHEing Feature enable then no need to
         * initialise the CM module */
        if((uint32_t)MDM_FEATURE_CACHE == feature_enabled_mask)
        {
            /* All is Well */
            mdm_status = MDM_INT_STATUS_OK;
            break;
        }

        if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_OpenFile(
                                                 (char*)MDM_CONFIG_FILE,
                                                 &config_handle))
        {
            MDM_LOG_FATAL(("Failed to open config file"));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        if(MDM_IS_FLAG_SET(feature_enabled_mask, (uint32_t)MDM_FEATURE_THUMBNAIL))
        {
            if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(
                                                 config_handle,
                                                 MDM_TNL_CSN_FEATURE_CONFIG,
                                                 MDM_TNL_CSN_MAX_CLIENT_REQUEST,
                                                 &thumbnail_ondemand_value))
            {
                MDM_LOG_FATAL(("Failed to get Max TNL Client Request"));
                mdm_status = MDM_INT_STATUS_NOT_OK;
                break;
            }

            max_toc_clients++;
#ifdef   ENABLE_FEATURE_VOD_PHASE3          
            max_toc_clients++;  /* VOD client can have two sessions at the same time */
#endif
            max_on_demand_session += (uint16_t)thumbnail_ondemand_value;
            if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(
                                                 config_handle,
                                                 MDM_TNL_CSN_FEATURE_CONFIG,
                                                 MDM_TNL_CSN_MAX_CLIENT_FILE_REQUEST,
                                                 &max_file_request_value))
            {
                MDM_LOG_INFO1(("Failed to get Max TNL Client Request"));
                /* Reseting to default value of 0 */
                max_file_request_value = 0;
                mdm_status = MDM_INT_STATUS_OK;
            }
            max_file_sessions += (uint16_t)max_file_request_value;
        }

        if(MDM_IS_FLAG_SET(feature_enabled_mask, (uint32_t)MDM_FEATURE_CHANNEL_LOGO))
        {

            if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(
                                                 config_handle,
                                                 MDM_CHL_CSN_FEATURE_CONFIG,
                                                 MDM_CHL_CSN_MAX_CLIENT_REQUEST,
                                                 &chl_ondemand_value))
            {
                MDM_LOG_FATAL(("Failed to get Max CHL Client Request"));
                mdm_status = MDM_INT_STATUS_NOT_OK;
                break;
            }

            max_toc_clients++;
            max_on_demand_session += (uint16_t)chl_ondemand_value;
        }

        if(feature_enabled_mask)
        {
            if(MDM_IS_FLAG_SET(feature_enabled_mask, (uint32_t)MDM_FEATURE_THUMBNAIL))
            {
                max_metadata_on_demand_sessions+= 1;
                if(MDM_INT_STATUS_OK != (mdm_status = MDM_TNL_Init()))
                {
                    MDM_LOG_FATAL(("TNL init failed"));
                    break;
                }
            }

            if((MDM_IS_FLAG_SET(feature_enabled_mask, (uint32_t)MDM_FEATURE_RICHUI)) ||
               (MDM_IS_FLAG_SET(feature_enabled_mask, (uint32_t)MDM_FEATURE_MRDVR)) ||
               (MDM_IS_FLAG_SET(feature_enabled_mask, (uint32_t)MDM_FEATURE_PCDB)))
            {
                /* Read Maximum Request At A time value from MDM cfg file */
                if (SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         REQUEST_CONFIG,
                                                         MDM_MAX_REQUESTS_AT_TIME,
                                                         &max_rmd_requests))
                {
                    MDM_LOG_FATAL(("Failed to get config integer MDM_MAX_REQUESTS_AT_TIME"));
                    mdm_status = MDM_INT_STATUS_NOT_OK;
                    break;
                }

                max_metadata_on_demand_sessions+= (uint16_t)max_rmd_requests;
            }

            mdm_status = MDM_CM_Init(
                                max_toc_clients,
                                max_on_demand_session,
                                max_metadata_on_demand_sessions,
                                max_file_sessions);

            if(MDM_INT_STATUS_OK != mdm_status )
            {
                MDM_LOG_FATAL(("CM init failed"));
            }
        }
    } while(false);

    if(SYSTEMCONFIG_HANDLE_INVALID != config_handle)
    {
        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_CloseFile(config_handle))
        {
           MDM_LOG_FATAL(("Failed to close config file"));
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_CLIENT_OnDemand_Init
 *****************************************************************************/
 /*!
 *  \brief            Initialising the ON Demand MDM Sources(CMDC/Navigator/PCDB)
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
MDM_INT_STATUS MDM_CLIENT_OnDemand_Init(void)
{
    MDM_INT_STATUS  mdm_status = MDM_INT_STATUS_NOT_OK;
    uint32_t        feature_enabled_mask;

     MDM_DECLARE_FUNCTION("MDM_MRDVR_Init");
     MDM_LOG_FN_ENTRY();

     /* Read Feature enabled Mask Value */
     feature_enabled_mask = MDM_CLIENT_Common_GetFeatureEnabledMask();

     /* Initialize common Parameters between On Demand Features */
     if((MDM_IS_FLAG_SET(feature_enabled_mask, (uint32_t)MDM_FEATURE_RICHUI)) ||
        (MDM_IS_FLAG_SET(feature_enabled_mask, (uint32_t)MDM_FEATURE_MRDVR)) ||
        (MDM_IS_FLAG_SET(feature_enabled_mask, (uint32_t)MDM_FEATURE_PCDB)))
     {
         /* Intialise Ondeamand Agent */
         mdm_status = MDM_RMD_OndemandAgentInit(feature_enabled_mask);
         if(MDM_INT_STATUS_OK != mdm_status)
         {
             MDM_LOG_FATAL(("Ondemand Agent Initialization Failed"));
         }
     }
     else
     {
         mdm_status  = MDM_INT_STATUS_OK;
         MDM_LOG_INFO1(("On Demand Features are disabled"));
     }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_CLIENT_Common_GetFeatureEnabledMask
 *****************************************************************************/
 /*!
 *  \brief          This function will give the value which will tell,
 *                  what are all the features are enabled
 *
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    uint32_t value - which is mask of each feature
 *
 *****************************************************************************/
uint32_t MDM_CLIENT_Common_GetFeatureEnabledMask(void)
{
    MDM_DECLARE_FUNCTION("MDM_CLIENT_Common_GetFeatureEnabledMask");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
    return(g_all_feature_mask);
}

/******************************************************************************
 *  Function Name : MDM_CLIENT_Common_AddToPendingList
 *****************************************************************************/
 /*!
 *  \brief      This function will add the given node to pending list.
 *              The same pending node will be taken once runing feature
 *              collection gets over
 *
 *  \param[in]  pending_list -> The Node which client wants to add into pending list
 *
 *  \return     Returns the status of the request as MDM_INT_STATUS.
 *              MDM_INT_STATUS_OK     -> successfully inserted into pending list
 *              MDM_INT_STATUS_NOT_OK -> failed to add into pending list
 *****************************************************************************/
MDM_INT_STATUS MDM_CLIENT_Common_AddToPendingList(
                                    MDM_CLIENT_PENDING_LIST *pending_list)
{
    MDM_INT_STATUS  mdm_status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_CLIENT_Common_AddToPendingList");
    MDM_LOG_FN_ENTRY();

    if(NULL != pending_list)
    {
        pending_list->next = NULL;
        mdm_status = MDM_Utils_AddNodetoLast((MDM_NODE **)&f_collection_pending_list, (MDM_NODE *)pending_list);
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_CLIENT_Common_IsPresentInPendingList
 *****************************************************************************/
 /*!
 *  \brief      This function will check, whether the given client type is already
 *              present in linked list or not. Because client can check, whether
 *              the same client is already in pending list or not before they insert
 *
 *  \param[in]  client_type -> which client type they wants to check
 *
 *  \return     Returns the status of the request as MDM_INT_STATUS.
 *              true    -> if the given client type is ALREADY present in pending list
 *              false   -> if the given client type is NOT present in pending list
 *****************************************************************************/
bool MDM_CLIENT_Common_IsPresentInPendingList(
                                    MDM_CM_CLIENT_TYPE  client_type)
{
    MDM_CLIENT_PENDING_LIST *pending_list       = f_collection_pending_list;
    bool                     is_feature_present = false;

    MDM_DECLARE_FUNCTION("MDM_CLIENT_Common_IsPresentPendingList");
    MDM_LOG_FN_ENTRY();

    while(pending_list)
    {
        if(pending_list->client_type == client_type)
        {
            is_feature_present = true;
            break;
        }
        pending_list = pending_list->next;
    }

    MDM_LOG_FN_EXIT(is_feature_present);
    return(is_feature_present);
}

/******************************************************************************
 *  Function Name : MDM_CLIENT_Common_StartPendingCollection
 *****************************************************************************/
 /*!
 *  \brief      This function will be called by each client once they have done with
 *              their collection. This function will check, whether any pending feature
 *              is present in list or not. if it is present, then It will post a msg
 *              to corresponding client to start its collection and this api will
 *              remove the node from the pending list.
 *
 *              NOTE: There should not be more than one node in pending list for each client
 *..............NOTE: CHECK  MDM_CHL_BGCacheCompleteHandler() during EVENT_LOGO CACHING
 *  \param[in]  void
 *
 *  \return     void
 *****************************************************************************/
void MDM_CLIENT_Common_StartPendingCollection(void)
{
    MDM_CLIENT_PENDING_LIST *pending_list   = f_collection_pending_list;
    uint32_t                 msg_event      = 0U;

    MDM_DECLARE_FUNCTION("MDM_CLIENT_Common_StartPendingCollection");
    MDM_LOG_FN_ENTRY();

    if(pending_list)
    {
        if( (MDM_CM_CLIENT_TYPE_TNL == pending_list->client_type) ||
            (MDM_CM_CLIENT_TYPE_CHL == pending_list->client_type))
        {
            msg_event = MDM_INT_EV_START_IMAGE_COLLECTION;

            MDM_SET_CLIENT_TYPE(msg_event, (uint8_t)pending_list->client_type);

            /* Post a event which would acquire new images */
            MDM_PostEventToMDM( msg_event, NULL, 0U);

            MDM_LOG_INFO1(("Client %u activity started from pending list", pending_list->client_type));
        }
        else
        {
            MDM_LOG_ERROR(("client type:%d is not supported", pending_list->client_type));
        }

        MDM_Utils_RemoveNode((MDM_NODE **)&f_collection_pending_list, (MDM_NODE *)pending_list);
    }
    else
    {
        MDM_LOG_INFO1(("There is no pending activities in the list"));
    }

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}

/*****************************************************************************
 *  Function Name : MDM_CLIENT_Common_SetSubscriberInfo
 *****************************************************************************/
 /*!
 *  \brief        This function is to set the subscriber info in MDM.
 *         
 *  \param[in]    subscriber_info  to be set.
 *
 *  \return       MDM_INT_STATUS_OK
 *  *         
 *****************************************************************************/
MDM_INT_STATUS MDM_CLIENT_Common_SetSubscriberInfo(API_MDM_SUBSCRIBER_INFO *subscriber_info)
{
    f_subscription_info.card_id = subscriber_info->card_id;
    f_subscription_info.subscriber_id = subscriber_info->subscriber_id;

    return(MDM_INT_STATUS_OK);
}

/*****************************************************************************
 *  Function Name : MDM_CLIENT_Common_GetSubscriberIdentity
 *****************************************************************************/
 /*!
 *  \brief             This function is to get the subscriber id/card id
 *                     based on the MDM_SUBSCRIBER_TYPE.
 *         
 *  \param[in]         none
 *
 *  \return            subscriber_id or card_id
 *  *         
 *****************************************************************************/
uint32_t MDM_CLIENT_Common_GetSubscriberIdentity(void)
{
    uint32_t subscriber_identity = 0;

    switch(f_subscriber_type)
    {
        case MDM_SUBSCRIBER_TYPE_SUBSCRIBER_ID:
        {
            subscriber_identity = f_subscription_info.subscriber_id;
            break;
        }
        case MDM_SUBSCRIBER_TYPE_CARD_ID:
        {
            subscriber_identity = f_subscription_info.card_id;
            break;
        }
        default:
            break;
            /* return default subscriber id which is 0 */
    }

    return subscriber_identity;
}

/*****************************************************************************
 *  Function Name : MDM_CLIENT_Common_SetSubscriberType
 *****************************************************************************/
 /*!
 *  \brief             This function is to get the subscriber type
 *                     which is defined in mdm.cfg.
 *         
 *  \param[in]         none
 *
 *  \return            none
 *  *         
 *****************************************************************************/
void MDM_CLIENT_Common_SetSubscriberType(ULONG subscriber_type)
{
    f_subscriber_type = subscriber_type;
}

/*****************************************************************************
 *  Function Name : MDM_CLIENT_Common_Set_DeletionInProgressState
 *****************************************************************************/
 /*!
 *  \brief             Set bootup deletion progress state
 *
 *  \param[in]         progress_state True/false
 *
 *  \return            none
 *
 *****************************************************************************/
void MDM_CLIENT_Common_Set_DeletionInProgressState(bool progress_state)
{
    f_is_deletion_in_progress = progress_state;
}

/*****************************************************************************
 *  Function Name : MDM_CLIENT_Common_Get_DeletionInProgressState
 *****************************************************************************/
 /*!
 *  \brief             Get bootup deletion progress state
 *
 *  \param[in]         none
 *
 *  \return            bool true/false
 *
 *****************************************************************************/
bool MDM_CLIENT_Common_Get_DeletionInProgressState(void)
{
    return f_is_deletion_in_progress;
}

/*****************************************************************************
 *  Function Name : MDM_CLIENT_Common_DirectoryDeletionCallback
 *****************************************************************************/
 /*!
 *  \brief             The storgae callback registered with async dir deletion
 *
 *  \param[in]         storage_type  
 *                     storage_state
 *                     storage_event
 *
 *  \return            none
 *
 *****************************************************************************/
void MDM_CLIENT_Common_DirectoryDeletionCallback(MDM_STORAGE_TYPE storage_type,
                     MDM_STORAGE_STATE storage_state,
                     MDM_STORAGE_EVENT storage_event)
{
    uint32_t        msg_event = 0U;
    MDM_STATUS      mdm_status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_CLIENT_Common_DirectoryDeletionCallback");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("Directory deletion status[%lu]",storage_event));

    if(MDM_STORAGE_TYPE_HDD == storage_type)
    {
        msg_event = MDM_INT_EV_RMDIR_BOOTUP_DELETION_STATUS;
        MDM_SET_PRIORITY(msg_event, (uint32_t)MDM_EVENT_PRIORITY_TYPE_HIGH);

        mdm_status = MDM_PostEventToMDM(msg_event, NULL, 0U);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Post MDM event failed with status [%lu]",mdm_status));
            mdm_status = MDM_SE_DeRegisterStorageCallback(storage_type, MDM_CLIENT_Common_StorageCallback);
            f_is_deletion_in_progress = false;
            MDM_CLIENT_Common_StartPendingCollection();
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CLIENT_Common_DeleteDirectory
 *****************************************************************************/
 /*!
 *  \brief             Validate the availability of a directory under sam client
 *                     recursively and if the validarion directory is not there,
 *                     delete all contents of a SAM client id
 *
 *  \param[in]         payload  Contains validation and deletion dir info
 *
 *  \return            none
 *
 *****************************************************************************/
void MDM_CLIENT_Common_DeleteDirectory(void *payload)
{
    XBOOL                               is_directory_present = XFALSE;
    MDM_STATUS                          mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_DIRECTORY_DELETION_PAYLOAD      *directory_info = (MDM_DIRECTORY_DELETION_PAYLOAD *)payload;

    MDM_DECLARE_FUNCTION("MDM_CLIENT_Common_DeleteDirectory");
    MDM_LOG_FN_ENTRY();

#ifdef SAM_USED
    /*
     * The requirement here is to delete the contents under any sam clientId if the
     * folder MDMTNL is not available. If folder MDMTNL available, please ignore and continue
     */
    if(SAM_NOENT == SAM_IsDir(directory_info->sam_client_id, directory_info->validate_directory_path, &is_directory_present))
    {
        MDM_LOG_INFO1(("Calling MDM_SE_DeleteDirectoryAsync with path [%s]",directory_info->delete_directory_path));

        mdm_status = MDM_SE_DeleteDirectoryAsync(directory_info->delete_directory_path, directory_info->storage_callback);
        if(MDM_INT_STATUS_OK == mdm_status)
        {
            f_is_deletion_in_progress = true;
            MDM_LOG_INFO1(("MDM_SE_DeleteDirectoryAsync Success"));
        }
        else
        {
            f_is_deletion_in_progress = false;
            MDM_LOG_WARN(("MDM_SE_DeleteDirectoryAsync Failed"));
        }
    }
    else
    {
            MDM_LOG_INFO1(("Validate directory exists -- Directory deletion not processed"));
            mdm_status = MDM_SE_DeRegisterStorageCallback(MDM_STORAGE_TYPE_HDD, MDM_CLIENT_Common_StorageCallback);
    }
#endif

    MDM_LOG_FN_EXIT(mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CLIENT_Common_StorageCallback
 *****************************************************************************/
 /*!
 *  \brief             The storgae callback registered with MDM_SE_Register
 *
 *  \param[in]         storage_type  
 *                     storage_state
 *                     storage_event
 *
 *  \return            none
 *
 *****************************************************************************/
static void MDM_CLIENT_Common_StorageCallback(MDM_STORAGE_TYPE storage_type,
                     MDM_STORAGE_STATE storage_state,
                     MDM_STORAGE_EVENT storage_event)
{
    uint32_t                        msg_event = 0U;
    MDM_STATUS                      mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_DIRECTORY_DELETION_PAYLOAD  directory_info = {0};

    MDM_DECLARE_FUNCTION("MDM_CLIENT_Common_StorageCallback");
    MDM_LOG_FN_ENTRY();

    if((MDM_STORAGE_TYPE_HDD == storage_type) && (MDM_STORAGE_STATE_PVR == storage_state))
    {
        sprintf((char *)directory_info.delete_directory_path, 
                        "%s://%d/%s",
                        MDM_COMMON_STORAGE_PATH_HDD,
                        MDM_TNL_SAM_CLIENT_ID,
                        MDM_ROOT_DIRECTORY_PATH);
        sprintf((char *)directory_info.validate_directory_path, "%s",MDM_TNL_COMMON_DIRECTORY_NAME);
        directory_info.sam_client_id = MDM_TNL_SAM_CLIENT_ID;
        directory_info.storage_callback = MDM_CLIENT_Common_DirectoryDeletionCallback;

        msg_event = MDM_INT_EV_RMDIR_ON_BOOTUP;
        MDM_SET_PRIORITY(msg_event, (uint32_t)MDM_EVENT_PRIORITY_TYPE_HIGH);

        mdm_status = MDM_PostEventToMDM(msg_event, &directory_info, sizeof(MDM_DIRECTORY_DELETION_PAYLOAD));
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Post MDM event failed with status [%lu]",mdm_status));
        }
    }
    MDM_LOG_FN_EXIT(mdm_status);
}


/*****************************************************************************
 *  Function Name : MDM_CLIENT_Common_AddStorageClient
 *****************************************************************************/
 /*!
 *  \brief             Register a new client with storage component
 *
 *  \param[in]         storage_type  
 *
 *  \return            mdm_status Success/Failure status
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CLIENT_Common_AddStorageClient(uint8_t storage_type)
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_CLIENT_Common_AddStorageClient");
    MDM_LOG_FN_ENTRY();

    mdm_status = MDM_SE_Register((MDM_STORAGE_TYPE)storage_type, MDM_CLIENT_Common_StorageCallback);
    MDM_LOG_INFO1(("Storage callback register status[%lu]",mdm_status))

    MDM_LOG_FN_EXIT(mdm_status);
    return mdm_status;
}

/*****************************************************************************
 *  Function Name : MDM_CLIENT_Common_RemoveStorageClient
 *****************************************************************************/
 /*!
 *  \brief             De-registers the specified client
 *
 *  \param[in]         none
 *
 *  \return            none
 *
 *****************************************************************************/
void MDM_CLIENT_Common_RemoveStorageClient(void)
{
    MDM_STATUS          mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_STORAGE_TYPE    storage_type = MDM_STORAGE_TYPE_UNDEF;

    MDM_DECLARE_FUNCTION("MDM_CLIENT_Common_RemoveStorageClient");
    MDM_LOG_FN_ENTRY();

    storage_type = MDM_STORAGE_TYPE_HDD;
    mdm_status = MDM_SE_DeRegisterStorageCallback(storage_type, MDM_CLIENT_Common_StorageCallback);
    MDM_LOG_INFO1(("Storage callback de-register status [%lu]",mdm_status));

    f_is_deletion_in_progress = false;
    MDM_CLIENT_Common_StartPendingCollection();

    MDM_LOG_FN_EXIT(mdm_status);
}

