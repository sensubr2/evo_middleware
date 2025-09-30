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
*  Task/Module Name     : MDM common API Implementation
*  File Name            : mdm_api_common.c
*  Author               : Shruthi G M
*  Originated           : 22/09/11
*
*  Description          : This file will have all the APi's common to both richui
*                         and non richui feature.
*
*******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830*/
/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <nds/xstd.h>

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemitc_common.h"
#include "systemitc_api.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemutil_handle.h"
#include "systemstring.h"
#include "systemalarm.h"
#include "memman_api.h"
#include "memman.h"
#include "systemlocator.h"
#include "diag_log.h"
#include "systemutil_xml.h"
#include "systemtime.h"

/* MDM API Includes */
#include "apimdm.h"
#include "apiofs.h"
#include "apitype.h"

/*lint -e760 */
#include "deviceman.h"
#include "content_util.h"
#include "sam.h"
/*lint +e760 */


/* Intermodule includes */
#include "mdm_internal.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "dbengine_api.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "content_util.h"
#include "mdm_mda_interface.h"
#include "mdm_client_interface.h"
#include "mdm_mda_cmdc.h"
#include "mdm_utils.h"
#include "mdm_storage.h"
#include "mdm_mda_http.h"
#include "mdm_chl_cm_client.h"
#include "mdm_tnl_cm_client.h"
#include "mdm_log.h"
#include "mdm_api_common.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830*/

/*=======================================================================*/
/*===============Static Global Defines & Structures =====================*/
/*=======================================================================*/

/*
 * To check for mdm initialisation
 */
/*lint -esym(552,g_mdm_initialised) */
/* This variable is used in other files */
bool g_mdm_initialised = false;
/* This variable store value 0/1 weather to add suffix in vod URL*/
static uint32_t f_add_suffix = 0;
/* This variable store the suffix url */
UBYTE f_UrlSuffix[MDM_TNL_MAX_SUFFIX_URL_LENGTH] = {0,};
/*!
 * \brief  Log ID for MDM Trace logs
 */
/* Component id for debug logs */
DIAG_LOG_uiSegmentId_t g_mdm_logging_id = DIAG_LOG_INVALID_SEGMENTID;

static MDM_COMMON_CONFIG_PARAM   f_common_config_param = {0};


/*=======================================================================*/
/*===================Static Function Prototypes =========================*/
/*=======================================================================*/

static MDM_INT_STATUS MDM_INT_EnableThreadSupport(void);

/******************************************************************************
 *  Function Name : API_MDM_Init
 *****************************************************************************/
 /*!
 *  \brief            This function initialized the MDM.
 *
 *  \param[in]        None
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    API_MDM_STATUS_OK - Request executed successfully.
 *                    API_MDM_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
API_MDM_STATUS API_MDM_Init(void)
{
    API_MDM_STATUS  api_mdm_status  = API_MDM_STATUS_OK;
    MDM_INT_STATUS  mdm_ret_status  = MDM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS   system_status   = SYSTEM_STATUS_NOT_OK;
    uint32_t        non_ondemand_feature = 0;
    SYSTEMCONFIG_HANDLE   config_handle;
    uint32_t        storage_type_len = MDM_MAX_STORAGE_TYPE_LEN;
    uint8_t         toc_storage_path[MDM_MAX_STORAGE_TYPE_LEN];
    uint8_t         tnl_toc_storage_path[MDM_MAX_STORAGE_TYPE_LEN];
    uint8_t         image_storage_path[MDM_MAX_STORAGE_TYPE_LEN];
    uint8_t         tnl_image_storage_path[MDM_MAX_STORAGE_TYPE_LEN];
    uint32_t        channel_logo_enabled = 0U;
    uint32_t        thumbnail_enabled = 0;
    MDM_STORAGE_TYPE storage_type = MDM_STORAGE_TYPE_UNDEF;
    bool             enable_hdd = false;
    uint32_t            subscriber_type = 0;
    uint32_t            rm_dir_on_bootup = 0;

    MDM_DECLARE_FUNCTION("API_MDM_Init");
    MDM_LOG_FN_ENTRY();

    do
    {
        if(DIAG_LOG_STATUS_SUCCESS != (system_status = DIAG_LOG_Init()))
        {
            MDM_LOG_ERROR(("Diag Init failed system_status 0x%X", system_status));
            api_mdm_status = API_MDM_STATUS_NOT_OK;
            break;
        }

        if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_RegisterTraceSegment(
                                        (const char*)MDM_COMPONENT_NAME,
                                        (uint32_t)strlen((const char*)MDM_COMPONENT_NAME),
                                        NULL,
                                        &g_mdm_logging_id))
        {
            MDM_LOG_ERROR(("Diag Registration failed system_status 0x%X", system_status));
            api_mdm_status = API_MDM_STATUS_NOT_OK;
            break;
        }

        if(SYSTEMITC_OK != (system_status = SYSTEMITC_API_Init()))
        {
            MDM_LOG_ERROR(("SYSTEMITC_API_Init failed system_status 0x%X", system_status));
            break;
        }
        system_status = MEMMAN_API_Init();
        if(MEMMAN_API_STATUS_OK != system_status)
        {
             MDM_LOG_FATAL(("MEMMAN_API_Init Failed\n"));
             break;
        }

        mdm_ret_status = MDM_CTRL_CreateMemPool();
        if (mdm_ret_status != MDM_INT_STATUS_OK)
        {
            MDM_LOG_FATAL(("Failed to create pool status 0x%X", mdm_ret_status));
            api_mdm_status = API_MDM_STATUS_NOT_OK;
            break;
        }

        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_OpenFile(
                                       (char*)MDM_CONFIG_FILE,
                                       &config_handle))
        {
            MDM_LOG_FATAL(("Failed to open config file"));
            mdm_ret_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(
                                            config_handle,
                                            MDM_FEATURE_CONFIG,
                                            MDM_SUBSCRIBER_TYPE,
                                            &subscriber_type))
        {
            MDM_LOG_FATAL(("Failed to read subscriber type config"));
            /*
            *On failure, cmcf system call is filling junk data to subscriber_type
            *So reinit the value to default
            */
            subscriber_type = 0;
            f_common_config_param.subscriber_type = MDM_INVALID_SUBSCRIBER_TYPE;
        }
        else
        {
            /*
            *storing subscriber_type into common config structure which can be served
            *to any clients whoever asks(CHL,TNL,VOD) for their internal decision based on on their logic
            */
            f_common_config_param.subscriber_type = subscriber_type;
        }

        MDM_CLIENT_Common_SetSubscriberType(subscriber_type);

        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(
                                            config_handle,
                                            MDM_FEATURE_CONFIG,
                                            MDM_ADD_SUFFIX_IN_QUERY,
                                            &f_add_suffix))
        {
            MDM_LOG_FATAL(("Failed to read enable suffix config"));
            f_add_suffix = MDM_DEFAULT_ADD_SUFFIX_IN_QUERY;
        }

        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(
                                            config_handle,
                                            MDM_FEATURE_CONFIG,
                                            MDM_NON_ONDEMAND_FEATURE,
                                            &non_ondemand_feature))
        {
            MDM_LOG_FATAL(("Failed to read thumbnail feature enable config"));
            mdm_ret_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        mdm_ret_status = MDM_INT_EnableThreadSupport();
        if (MDM_INT_STATUS_OK != mdm_ret_status)
        {
            MDM_LOG_FATAL(("Failed to Enable Thread Support 0x%X",mdm_ret_status));
            api_mdm_status = API_MDM_STATUS_NOT_OK;
        }

        if (0 != non_ondemand_feature )
        {
            if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                                         MDM_FEATURE_CONFIG,
                                                                         MDM_CHL_CSN_ENABLED,
                                                                         &channel_logo_enabled))
            {
                MDM_LOG_FATAL(("Failed to read MDM_CHL_CSN_ENABLED value from cfg file"));
                break;
            }

            if(channel_logo_enabled)
            {
                if(SYSTEMCONFIG_STATUS_OK !=
                                SYSTEMCONFIG_GetStringValue(config_handle,
                                                            MDM_CHL_CSN_FEATURE_CONFIG,
                                                        MDM_CHL_CSN_TOC_STORAGE_TYPE,
                                                            &storage_type_len,
                                                        (char *)toc_storage_path))
                {
                    MDM_LOG_FATAL(("Failed to get Storage type value"));
                    break;
                }
            if(SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetStringValue(config_handle,
                                                        MDM_CHL_CSN_FEATURE_CONFIG,
                                                        MDM_CHL_CSN_IMAGE_STORAGE_TYPE,
                                                        &storage_type_len,
                                                        (char *)image_storage_path))
                {
                MDM_LOG_FATAL(("Failed to get Storage type value"));
                break;
                }

            if( (toc_storage_path[0] == 'h') ||
                (image_storage_path[0] == 'h'))
                {
                   enable_hdd = true;
                }
            }

            if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                                         MDM_FEATURE_CONFIG,
                                                                         MDM_TNL_CSN_ENABLED,
                                                                         &thumbnail_enabled))
            {
                 MDM_LOG_FATAL(("Failed to read MDM_TNL_CSN_ENABLED value from cfg file"));
                 break;
            }

            if(thumbnail_enabled)
            {
                if(SYSTEMCONFIG_STATUS_OK !=
                                SYSTEMCONFIG_GetStringValue(config_handle,
                                                            MDM_TNL_CSN_FEATURE_CONFIG,
                                                            MDM_TNL_STORAGE_TYPE,
                                                            &storage_type_len,
                                                            (char *)tnl_toc_storage_path))
                {
                    MDM_LOG_FATAL(("Failed to get Storage type value"));
                    break;
                }
                if(SYSTEMCONFIG_STATUS_OK !=
                                SYSTEMCONFIG_GetStringValue(config_handle,
                                                            MDM_TNL_CSN_FEATURE_CONFIG,
                                                            MDM_TNL_STORAGE_TYPE,
                                                            &storage_type_len,
                                                            (char *)tnl_image_storage_path))
                {
                    MDM_LOG_FATAL(("Failed to get Storage type value"));
                    break;
                }

                if((tnl_toc_storage_path[0] == 'h') ||
                  (tnl_image_storage_path[0] == 'h'))
                {
                    enable_hdd = true;
                }
            }
            if(true == enable_hdd)
            {
                storage_type = MDM_STORAGE_TYPE_HDD;
                if(MDM_INT_STATUS_OK != MDM_SE_Initialize(storage_type))
                {
                    MDM_LOG_FATAL(("Failed to init Storage"));
                    break;
                }
                if(SYSTEMCONFIG_STATUS_OK !=
                                SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                             MDM_COMMON_CSN_FEATURE_CONFIG,
                                                             MDM_DEL_DIR_ON_BOOTUP,
                                                             &rm_dir_on_bootup))
                {
                    MDM_LOG_WARN(("Failed to get bootup deletion feature value"));
                    rm_dir_on_bootup = 0;
                }
                if(rm_dir_on_bootup && (false == MDM_CLIENT_Common_Get_DeletionInProgressState()))
                {
                    api_mdm_status = MDM_CLIENT_Common_AddStorageClient((uint8_t) storage_type);
                    MDM_LOG_INFO1(("Add storage client status [%lu]",api_mdm_status));
                }
            }
        }

    }while(false);

    MDM_LOG_FN_EXIT(api_mdm_status);
    return (api_mdm_status);
}


/******************************************************************************
 *  Function Name : APIMdmInitialize
 *****************************************************************************/
 /*!
 *  \brief            This is to initialise the MDM component.
 *                    Only once the MDM component is initialised, the application
 *                    can initiate the request with MDM
 *
 *  \param[in]        None
 *
 *  \return           Returns the status of the request as API_MDM_STATUS.
 *                    Possible values are
 *                    API_MDM_STATUS_OK - Request executed successfully.
 *                    API_MDM_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre              None
 *
 *  \post             MDM is initialised
 *
 *****************************************************************************/
API_MDM_STATUS APIMdmInitialize(void)
{
    API_MDM_STATUS          api_mdm_status = API_MDM_STATUS_OK;
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_OK;
    uint32_t                feature_enabled_mask;
    SYSTEMCONFIG_HANDLE     config_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t                max_feature_val;

    MDM_DECLARE_FUNCTION("APIMdmInitialize");
    MDM_LOG_FN_ENTRY();

    do
    {
        if (g_mdm_initialised)
        {
            MDM_LOG_WARN(("MDM already intialized"));
            break;
        }

        /* Read Feature enabled Mask Value */
        mdm_status = MDM_CLIENT_Common_ReadFeatureSupportValues();
        if (MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_FATAL(("Failed to Read Feature enabled Mask Value"));
            break;
        }

        mdm_status = MDM_CLIENT_Common_Initialize();
        if (MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_FATAL(("MDM_CLIENT_Common_Initialize() Failed"));
            break;
        }

        mdm_status = MDM_CLIENT_Common_InitAssetParam();
        if (MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_FATAL(("MDM_CLIENT_Common_InitAssetParam() Failed"));
            break;
        }

        /* Init On Demand Features */
        mdm_status = MDM_CLIENT_OnDemand_Init();
        if (MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_FATAL(("Failed to Initialize On Demand"));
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

        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(
                                            config_handle,
                                            MDM_FEATURE_CONFIG,
                                            MDM_NON_ONDEMAND_FEATURE,
                                            &max_feature_val))
        {
            MDM_LOG_FATAL(("Failed to read thumbnail feature enable config"));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        if (0 != max_feature_val)
        {
            mdm_status = MDM_CTRL_Init();
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                break;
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

    if(MDM_INT_STATUS_OK == mdm_status)
    {
        /* Read Feature enabled Mask Value */
        feature_enabled_mask = MDM_CLIENT_Common_GetFeatureEnabledMask();

        /* If at least one Feature enabled, then MDM is Initialized */
        if(feature_enabled_mask)
        {
            g_mdm_initialised = true;
        }

        api_mdm_status = API_MDM_STATUS_OK;
    }
    else
    {
        g_mdm_initialised = false;
        api_mdm_status = API_MDM_STATUS_NOT_INITIALISED;
    }

    MDM_LOG_FN_EXIT(api_mdm_status);
    return (api_mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_INT_EnableThreadSupport
 *****************************************************************************/
 /*!
 *  \brief            This function enables Thread support for the MDM.
 *                    It initialise following things;
 *                      1.Intialise System Locator
 *                      2.Intialise System String
 *                      3.Intialise System Alarm
 *                      4.Intialise System Utils
 *                      5.Create MDM Task
 *                      6.Create MDM Mutex
 *
 *  \param[in]        None
 *
 *  \return           Returns the status of the request as API_MDM_STATUS.
 *                    Possible values are
 *                    API_MDM_STATUS_OK - Request executed successfully.
 *                    API_MDM_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_INT_EnableThreadSupport(void)
{
    MDM_INT_STATUS  mdm_status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_INT_EnableThreadSupport");
    MDM_LOG_FN_ENTRY();

    /* Intialize System Locator */
    if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_Init())
    {
        MDM_LOG_FATAL(("SYSTEMLOCATOR_Init Failed"));
    }

    /* Intialize System String */
    else if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Init())
    {
        MDM_LOG_FATAL(("SYSTEMSTRING_Init Failed"));
    }

    /* Intialize System Alarm */
    else if(SYSTEMALARM_STATUS_OK != SYSTEMALARM_Init())
    {
        MDM_LOG_FATAL(("SYSTEMALARM_Init Failed"));
    }

    /* Intialize System Utils */
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_HDL_Init())
    {
        MDM_LOG_FATAL(("SYSTEMUTIL_HDL_Init Failed"));
    }

    /* Create MDM Task */
    else if(MDM_INT_STATUS_OK != MDM_CTRL_CreateTask())
    {
        MDM_LOG_FATAL(("Failed to create task status"));
    }
    /* Intialize System Locator */
    else if(SYSTEMTIME_STATUS_OK != SYSTEMTIME_Init())
    {
        MDM_LOG_FATAL(("SYSTEMTIME_Init Failed"));
    }

    /* Create MDM Mutex */
    else if(MDM_INT_STATUS_OK != MDM_CTRL_CreateMutex())
    {
        MDM_LOG_FATAL(("Failed to create mutex status"));
    }
    else
    {
        /* All is Well */
        MDM_CTRL_SetInitStatus();
        mdm_status = MDM_INT_STATUS_OK;
    }
    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/******************************************************************************
 *  Function Name : APIMDMSetSubscriberInfo
 *****************************************************************************/
 /*!
 *  \brief           This function is to set the subscriber info in MDM.
 *
 *  \param[in]       subscriber_info to be set
 *
 *  \return          Returns API_MDM_STATUS_OK/API_MDM_STATUS_NOT_OK.
 *
 *
 *  \pre              None
 *
 *  \post             MDM is set with the subscriber info.
 *
 *****************************************************************************/
API_MDM_STATUS APIMDMSetSubscriberInfo(API_MDM_SUBSCRIBER_INFO *subscriber_info)
{
    API_MDM_STATUS api_mdm_status = API_MDM_STATUS_NOT_OK;

    if(NULL != subscriber_info)
    {
        if(MDM_INT_STATUS_OK == MDM_CLIENT_Common_SetSubscriberInfo(subscriber_info))
        {
            api_mdm_status = API_MDM_STATUS_OK;
        }
    }

    return (api_mdm_status);
}


/******************************************************************************
 *  Function Name : APIMDMSetSetProperty
 *****************************************************************************/
 /*!
 *  \brief           This function is to set property with MDM client
 *
 *  \param[in]        prop_type and value
 *
 *  \return          Returns API_MDM_STATUS_OK in sucess case
 *                   error case return depend upon the type of error
 *
 *  \post            Depend upon the property MDM will take action
 *
 *****************************************************************************/
API_MDM_STATUS APIMDMSetProperty(
                                 API_MDM_PROPERTY_TYPE    prop_type,
                                 void *value)
{
     API_MDM_STATUS   api_mdm_status = API_MDM_STATUS_OK;

     MDM_DECLARE_FUNCTION("APIMDMSetProperty");
     MDM_LOG_FN_ENTRY();

     do
     {
           switch(prop_type)
           {
             case API_MDM_PROPERTY_TYPE_URLSUFFIX_FOR_CDN :
                   if((value != NULL) && (strlen((const char *)value) < MDM_TNL_MAX_SUFFIX_URL_LENGTH))
                   {
                       strcpy((char *)f_UrlSuffix,(const char *)value);
                   }
                   else
                   {
                     api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
                   }
                   break;
             default:
                api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
             break;
           }

     }while (false);

     MDM_LOG_FN_EXIT(api_mdm_status);
    return (api_mdm_status);
}
/*****************************************************************************
 *  Function Name : MDM_CLIENT_Common_IsSuffixReq
 *****************************************************************************/
 /*!
 *  \brief             This function is to get the flag wether suffix is required to add in Query
 *                     which is defined in mdm.cfg.
 *  \param[in]         none
 *  \return            TRUE/FALSE
 *****************************************************************************/
bool MDM_CLIENT_Common_IsSuffixReq(void)
{
  bool addSuffix = FALSE;

  if(f_add_suffix!=0)
  {
     addSuffix = TRUE;
  }
  return (addSuffix);
}

/*****************************************************************************
 *  Function Name : MDM_CLIENT_Common_GetSubscriberType
 *****************************************************************************/
 /*!
 *  \brief             This function is to get subscriber type
 *  \param[in]         none
 *  \return            int
 *****************************************************************************/
int32_t MDM_CLIENT_Common_GetSubscriberType(void)
{
    return (f_common_config_param.subscriber_type);
}

/*****************************************************************************
  *  Function Name : MDM_TNL_AddParamToURI
  *****************************************************************************/
 /*!
  * \brief           This function add the suffix in the URL
  *
  * \param[in]       none
  *
  * \return         none
  *****************************************************************************/

 void MDM_TNL_AddParamToURI(uint8_t* url)
 {
     MDM_DECLARE_FUNCTION("MDM_TNL_AddParamToURI");

    if(NULL != url)
    {
            MDM_LOG_INFO1(("URL suffix is : %s", f_UrlSuffix));
            if ((strlen((const char *)url) + strlen((const char *)f_UrlSuffix)) < MDM_MAX_SERVER_PATH_LENGTH)
            {
                strcat((char *)url,(const char *)f_UrlSuffix);
            }
            else
            {
                 MDM_LOG_WARN((" URL too long to add suffix"));
            }

            MDM_LOG_INFO1 (("URL after suffix is appended : %s", url));
    }
 }

#ifdef ENABLE_ENC_POSTER_FILTERING_SUPPORT
API_MDM_STATUS APIMDMSetPosterAcquisitionInfo(API_MDM_POSTER_INFO *poster_info, uint32_t num_posters)

{
    API_MDM_STATUS              api_mdm_status      = API_MDM_STATUS_OK;
    uint32_t                    msg_event           = 0U;
    ENC_PL_POSTER_INFO          poster_info_pl      = {0};

    MDM_DECLARE_FUNCTION("APIMDMSetPosterAcquisitionInfo");
    MDM_LOG_FN_ENTRY();

    do
    {
        if ((poster_info == NULL) || (num_posters == 0))
        {
            api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
            break;
        }

        if (MDM_INT_STATUS_OK != MDM_CTRL_AllocateMemory(
                                   num_posters * sizeof(API_MDM_POSTER_INFO),
                                   (void **)&poster_info_pl.poster_info_array))
        {
            MDM_LOG_FATAL(("Failed to allocate request poster_info_array"));
            api_mdm_status = API_MDM_STATUS_MEMORY_UNAVAILABLE;
            break;
        }

        memcpy(poster_info_pl.poster_info_array, poster_info, num_posters * sizeof(API_MDM_POSTER_INFO));
        poster_info_pl.num_posters = num_posters;
        msg_event = MDM_INT_EV_ENC_SET_POSTER_ACQ_INFO;
        MDM_SET_CLIENT_TYPE(msg_event, MDM_CM_CLIENT_TYPE_ENC);

        /* Post an event to ENC to start poster collection*/
        MDM_PostEventToMDM( msg_event, &poster_info_pl, sizeof(ENC_PL_POSTER_INFO));
    }while(false);

    MDM_LOG_FN_EXIT(api_mdm_status);
    return api_mdm_status;
}


API_MDM_STATUS APIMDMDeletePoster(API_MDM_POSTER_INFO *del_poster_info)
{
    API_MDM_STATUS              api_mdm_status      = API_MDM_STATUS_OK;
    uint32_t                    msg_event           = 0U;
    ENC_PL_POSTER_INFO          poster_del_pl      = {0};

    MDM_DECLARE_FUNCTION("APIMDMDeletePoster");
    MDM_LOG_FN_ENTRY();

    do
    {
        if (del_poster_info == NULL)
        {
            api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
            break;
        }

        if (MDM_INT_STATUS_OK != MDM_CTRL_AllocateMemory(
                                   sizeof(API_MDM_POSTER_INFO),
                                   (void **)&poster_del_pl.poster_info_array))
        {
            MDM_LOG_FATAL(("Failed to allocate request poster_info_array"));
            api_mdm_status = API_MDM_STATUS_MEMORY_UNAVAILABLE;
            break;
        }

        memcpy(poster_del_pl.poster_info_array, del_poster_info, sizeof(API_MDM_POSTER_INFO));
        poster_del_pl.num_posters = 1;
        msg_event = MDM_INT_EV_ENC_DELETE_POSTER;
        MDM_SET_CLIENT_TYPE(msg_event, MDM_CM_CLIENT_TYPE_ENC);
        /* Post an event to ENC to delete the given poster*/
        MDM_PostEventToMDM( msg_event, &poster_del_pl, sizeof(ENC_PL_POSTER_INFO));
    }while(false);

    MDM_LOG_FN_EXIT(api_mdm_status);
    return api_mdm_status;
}


API_MDM_STATUS APIMDMGetPosterStoragePath(API_MDM_POSTER_INFO *poster_info, API_MDM_POSTER_PATH_INFO *poster_path)
{
    API_MDM_STATUS status = API_MDM_STATUS_OK;

    MDM_DECLARE_FUNCTION("APIMDMGetPosterStoragePath");
    MDM_LOG_FN_ENTRY();

    do
    {
        if ((poster_info == NULL) || (poster_path == NULL))
        {
            status = API_MDM_STATUS_INVALID_PARAMETER;
            break;
        }
        status = MDM_ENC_GetPosterStoragePath(poster_info, poster_path->path);
        MDM_LOG_INFO1(("MDM_ENC_GetPosterStoragePath returns path = %s", poster_path->path));

    }while(false);


    MDM_LOG_FN_EXIT(status);
    return status;
}
#endif/*#ifdef ENABLE_ENC_POSTER_FILTERING_SUPPORT*/

API_MDM_STATUS APIMDMNotifyResetInfo(void)
{
    API_MDM_STATUS status = API_MDM_STATUS_OK;

#ifdef ENABLE_ENC_SUPPORT
    MDM_DECLARE_FUNCTION("APIMDMNotifyResetInfo");
    MDM_LOG_FN_ENTRY();

    MDM_ENC_API_NotifyResetInfo();

    MDM_LOG_FN_EXIT(status);
#endif /* ENABLE_ENC_SUPPORT */
    return status;
}

API_MDM_STATUS APIMDMGetDiagnosticsPosterAcquitionInfo(char *diaginfo_buffer, uint16_t buffer_size)
{
    API_MDM_STATUS status = API_MDM_STATUS_OK;

#ifdef ENABLE_ENC_SUPPORT
    MDM_DECLARE_FUNCTION("APIMDMGetDiagnosticsPosterAcquitionInfo");
    MDM_LOG_FN_ENTRY();

    MDM_ENC_API_GetDiagnosticsPosterAcquitionInfo(diaginfo_buffer, buffer_size);

    MDM_LOG_FN_EXIT(status);
#endif /* ENABLE_ENC_SUPPORT */

    return status;
}

