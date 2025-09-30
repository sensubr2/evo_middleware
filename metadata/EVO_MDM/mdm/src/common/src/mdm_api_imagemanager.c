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
*  File Name            : mdm_api_imagemanager.c
*  Author               : Shruthi G M
*  Originated           : 22/09/11
*
*  Description          : This file will have all the APi's exposed
*                          to Client
*
*******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830*/
/* ANSI includes */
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
#include "apitype.h"
#include "apiofs.h"
#include "apimdm.h"
/*lint -save -e760 -e309*/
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
#include "mdm_client_interface.h"
#include "mdm_mda_interface.h"
#include "mdm_log.h"
#include "mdm_utils.h"
#include "content_util.h"
#include "mdm_mda_http.h"
#include "mdm_storage.h"
#include "mdm_chl_cm_client.h"
#include "mdm_tnl_cm_client.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830*/

/* Flag to determine whether the MDM component is initialised or not */
extern bool g_mdm_initialised;

static MDM_INT_STATUS MDM_IF_DecodeLocalConfigInfo(
                                            API_MDM_LOCALIZATION_INFO*  localization_config,
                                            MDM_INT_REGION_INFO*        mdm_tnl_asset_config_info);

static MDM_INT_STATUS MDM_ConvertToClientType(
                                            API_MDM_ASSET_PROP_TYPE     asset_property,
                                            MDM_CM_CLIENT_TYPE*         client_type);

/******************************************************************************
 *  Function Name : APIMdmConfigureDataAcquisitionParam
 *****************************************************************************/
/*!
 *
 * @Brief    This API is used to configure the data acquisition type for
 *           the appropriate source type with MDM. MDM will acquire and
 *           monitor data only for the sub type of data specified by the
 *           application through this API.
 *
 *
 *   Params[IN]  num_localization     num of localization to be configured
 *
 *   Params[IN]  localization_config  configure region id /catalogue id with
 *                                      corresponding instance.Instance is mandatory.
 *                                      each region id will be associated with one
 *                                      instance id. if user dont want the existing
 *                                      region id, then client set INVALID REGION ID
 *                                      with same instance id.
 *
 *   Param[IN]    data_config         Configure metadata to be acquired for
 *                                      source, data type and the data sub type specified.
 *
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
 *****************************************************************************/
API_MDM_STATUS APIMdmConfigureDataAcquisitionParam(
                            uint32_t                     num_localization,
                            API_MDM_LOCALIZATION_INFO*   localization_config,
                            API_MDM_MEDIA_CONFIG_PARAMS* data_config)
{
    API_MDM_STATUS              api_mdm_status = API_MDM_STATUS_OK;
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_CHL_ASSET_CONFIG_INFO   chl_asset_config = {0};
    MDM_TNL_ASSET_CONFIG_INFO   mdm_tnl_asset_config_info = {0};
    uint32_t                    region_id;
    uint32_t                    msg_event = 0U;
    uint32_t                    loop_index = 0U;

    MDM_DECLARE_FUNCTION("APIMdmConfigureDataAcquisitionParam");
    MDM_LOG_FN_ENTRY();

    MDM_IF_LOCK();

    do
    {
        if(!g_mdm_initialised)
        {
            MDM_LOG_ERROR(("MDM Not Initialized"));
            api_mdm_status = API_MDM_STATUS_NOT_INITIALISED;
            break;
        }

        /*Check for invalid parameter*/
        if ((NULL == localization_config) ||
            (NULL == data_config) ||
            (!num_localization))
        {
            MDM_LOG_ERROR(("One or more input Parameters are NULL,"));
            api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
            break;
        }

        if ((API_MDM_RETRIEVAL_SOURCE_UNDEF == data_config->src_type ||
              API_MDM_RETRIEVAL_SOURCE_LAST <= data_config->src_type))
        {
            MDM_LOG_ERROR(("Invalid Source Type Src_type: ox%X",
                        data_config->src_type));
            api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
            break;
        }

        if ((API_MDM_ASSET_TYPE_START == data_config->asset_config.asset_type) ||
            (API_MDM_ASSET_TYPE_END <= data_config->asset_config.asset_type) ||
            (API_MDM_ASSET_PROP_TYPE_UNDEF == data_config->asset_config.asset_property) ||
            (API_MDM_ASSET_PROP_TYPE_LAST <= data_config->asset_config.asset_property ))
        {
            MDM_LOG_ERROR(("Invalid Asset Type or Invalid Asset Property asset_type: ox%X "
                           "asset_property: ox%X",
                           data_config->asset_config.asset_type,
                           data_config->asset_config.asset_property));
            api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
            break;
        }

        if ((API_MDM_LOCALIZATION_INFO_UNDEF == localization_config->type ||
            API_MDM_LOCALIZATION_INFO_LAST_VALUE <= localization_config->type))
        {
            MDM_LOG_ERROR(("Invalid localization Type Src_type: ox%X",
                      localization_config->type));
            api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
            break;
        }

        msg_event = MDM_INT_EV_ASSET_CONFIG;
        MDM_SET_PRIORITY(msg_event, MDM_EVENT_PRIORITY_TYPE_HIGH);

        if(API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL == data_config->asset_config.asset_property)
        {
            if (API_MDM_LOCALIZATION_INFO_EXTENDED_LOCAL_CONFIG != localization_config->type)
            {
                MDM_LOG_ERROR(("Invalid localization Type for TNL: ox%X",
                                        localization_config->type));
                api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
                break;
            }

            mdm_status = MDM_CTRL_AllocateMemory(
                                                sizeof(API_MDM_MEDIA_CONFIG_PARAMS),
                                                (void **) &mdm_tnl_asset_config_info.data_config);
            if (MDM_INT_STATUS_OK == mdm_status)
            {
                memset(mdm_tnl_asset_config_info.data_config, 0x00, sizeof(API_MDM_MEDIA_CONFIG_PARAMS));
                mdm_status = MDM_CTRL_AllocateMemory(
                                                sizeof(MDM_INT_REGION_INFO),
                                                (void **)&mdm_tnl_asset_config_info.region_config_info);
                if (MDM_INT_STATUS_OK == mdm_status)
                {
                    memset(mdm_tnl_asset_config_info.region_config_info, 0x00, sizeof(MDM_INT_REGION_INFO));

                    mdm_status = MDM_IF_DecodeLocalConfigInfo(localization_config,mdm_tnl_asset_config_info.region_config_info);
                    if (MDM_INT_STATUS_OK == mdm_status)
                    {
                        mdm_tnl_asset_config_info.num_localization = num_localization;
                        memcpy(mdm_tnl_asset_config_info.data_config, data_config, sizeof(API_MDM_MEDIA_CONFIG_PARAMS));

                        MDM_SET_CLIENT_TYPE(msg_event, (uint8_t)MDM_CM_CLIENT_TYPE_TNL);

                        mdm_tnl_asset_config_info.is_rescue_timer = false;

                        MDM_LOG_INFO1(("TNL configuration from app"));
                        /* Post a event which would acquire new images */
                        mdm_status = MDM_PostEventToMDM(
                                            msg_event,
                                            &mdm_tnl_asset_config_info,
                                            sizeof(MDM_TNL_ASSET_CONFIG_INFO));
                    }
                }
            }
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_CTRL_FreeMemory(mdm_tnl_asset_config_info.data_config);
                MDM_CTRL_FreeMemory(mdm_tnl_asset_config_info.region_config_info);
                api_mdm_status = API_MDM_STATUS_NOT_OK;
            }

        }
        else if(API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO == data_config->asset_config.asset_property)
        {
            if(data_config->minor_type.asset_details.image_sub_type.image_type == API_MDM_ASSET_IMAGE_MASK_RESET)
            {
                /* image type should be one always for II-way channel logo configuration */
                MDM_LOG_ERROR(("Invalid Image Type: ox%X",data_config->minor_type.asset_details.image_sub_type.image_type));
                api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
                break;
            }

            if(MDM_INT_STATUS_OK == MDM_CTRL_AllocateMemory(
                            sizeof(API_MDM_MEDIA_CONFIG_PARAMS),
                                                    (void **) &chl_asset_config.data_config))
            {
                if(MDM_INT_STATUS_OK ==  MDM_CTRL_AllocateMemory(
                                                        sizeof(MDM_CHL_CONFIG_INFO) * num_localization,
                                                        (void **) &chl_asset_config.config_info))
                {
                    memset(chl_asset_config.data_config, 0x00, sizeof(API_MDM_MEDIA_CONFIG_PARAMS));

                    memset(chl_asset_config.config_info, 0x00, sizeof(MDM_CHL_CONFIG_INFO) * num_localization);

                    /* fill all the user details */
                    chl_asset_config.num_localization = num_localization;

                    memcpy(chl_asset_config.data_config, data_config, sizeof(API_MDM_MEDIA_CONFIG_PARAMS));

                    for(loop_index = 0U; loop_index < num_localization; loop_index++)
                    {
                        chl_asset_config.config_info[loop_index].type       = localization_config[loop_index].type;
                        chl_asset_config.config_info[loop_index].instance   = localization_config[loop_index].instance;

                        if(API_MDM_LOCALIZATION_INFO_REGION_ID == localization_config[loop_index].type)
                        {
                            mdm_status = MDM_IF_DecodeSystemString(
                                                       localization_config[loop_index].info.region_info.region_id,
                                                       &region_id);

                            if(MDM_INT_STATUS_OK != mdm_status)
                            {
                                MDM_LOG_ERROR(("failed to decode region id"));
                                break;
                            }

                            chl_asset_config.config_info[loop_index].info.region_id = region_id;

                            MDM_LOG_INFO1(("config region id:%u ins:%u", region_id, chl_asset_config.config_info[loop_index].instance));
                        }
                        else if(API_MDM_LOCALIZATION_INFO_SVC_DELIVERY_DESCRIPTOR == localization_config[loop_index].type)
                        {
                            chl_asset_config.config_info[loop_index].info.svc_desc_info =
                                                                    localization_config[loop_index].info.svc_desc_info;
                        }
                        else
                        {
                            api_mdm_status = API_MDM_STATUS_NOT_SUPPORTED;
                            MDM_LOG_ERROR(("This feature is not supported type:%u", localization_config[loop_index].type));
                            break;
                        }
                    }

                    /* post message only all config copy's are success */
                    if(num_localization == loop_index)
                    {
                        MDM_SET_CLIENT_TYPE(msg_event, (uint8_t)MDM_CM_CLIENT_TYPE_CHL);

                        MDM_LOG_INFO1(("CHL configuration from app"));

                        /* Post a event which would acquire new images */
                         mdm_status = MDM_PostEventToMDM(
                                                msg_event,
                                                    &chl_asset_config,
                                                    sizeof(MDM_CHL_ASSET_CONFIG_INFO));
                    }
                }

                if(MDM_INT_STATUS_OK != mdm_status)
                {
                    MDM_CTRL_FreeMemory(chl_asset_config.data_config);
                    MDM_CTRL_FreeMemory(chl_asset_config.config_info);
                    api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
                }
            }
            else
            {
                api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
            }

        }

    }while(false);

    MDM_IF_UNLOCK();

    MDM_LOG_FN_EXIT(api_mdm_status);
    return (api_mdm_status);
}

/******************************************************************************
 *  Function Name : APIMdmClearDataAcquisitionParam
 *****************************************************************************/
/*!
 *
 * @Brief   This function is used for clearing the config values that is
 *          already set using APIMdmSetMetaDataAcquisitionParam
 *
 *             IN: *data_config          The number of tags that is specified
 *                                       in data_tag
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
 ******************************************************************************/
API_MDM_STATUS APIMdmClearDataAcquisitionParam(
                                 API_MDM_MEDIA_CONFIG_PARAMS * data_config)
{
    API_MDM_STATUS           api_mdm_status = API_MDM_STATUS_OK;

    MDM_DECLARE_FUNCTION("APIMdmClearDataAcquisitionParam");
    MDM_LOG_FN_ENTRY();

    MDM_IF_LOCK();

    do
    {
        if(!g_mdm_initialised)
        {
            MDM_LOG_ERROR(("MDM Not Initialized"));
            api_mdm_status = API_MDM_STATUS_NOT_INITIALISED;
            break;
        }

        if (NULL == data_config)
        {
            MDM_LOG_ERROR(("data_config is NULL"));
            api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
            break;
        }

        if ((API_MDM_RETRIEVAL_SOURCE_UNDEF == data_config->src_type ||
              API_MDM_RETRIEVAL_SOURCE_LAST <= data_config->src_type))
        {
            MDM_LOG_ERROR(("Invalid Source Type Src_type: 0x%X",
                        data_config->src_type));
            api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
            break;
        }

        if ((API_MDM_ASSET_TYPE_START == data_config->asset_config.asset_type) ||
            (API_MDM_ASSET_TYPE_END <= data_config->asset_config.asset_type) ||
            (API_MDM_ASSET_PROP_TYPE_UNDEF == data_config->asset_config.asset_property) ||
            (API_MDM_ASSET_PROP_TYPE_LAST <= data_config->asset_config.asset_property ))
        {
            MDM_LOG_ERROR(("Invalid Asset Type or Invalid Asset Property asset_type: 0x%X "
                           "asset_property: 0x%X",
                           data_config->asset_config.asset_type,
                           data_config->asset_config.asset_property));
            api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
            break;
        }

        if (( API_MDM_ASSET_TYPE_IMAGE ==
                        data_config->asset_config.asset_type) &&
            (API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL ==
                        data_config->asset_config.asset_property))
        {
            api_mdm_status = API_MDM_STATUS_NOT_SUPPORTED;
            break;
        }

    }while(false);

    MDM_IF_UNLOCK();

    MDM_LOG_FN_EXIT(api_mdm_status);

    return (api_mdm_status);
}


/******************************************************************************
 *  Function Name : APIMdmRequestMetaData
 *****************************************************************************/
/*!
 *
 * @Brief    Go through prototype header.
 *
*
 * @Params:
 *             IN: data_config     requesting for particular asset type .
 *             IN: *data_info      The image data will be retrieved based on
 *                                       the mdm locator,the source type and the image
 *                                       type information specified by the Application
 *             IN: listener              Callback to post the event when acquisition is
 *                                       successful/ failed for the particular request.
 *             OUT:req_handle      A unique handle will be given. The same will be
 *                                       given on data acquire event for the respective
 *                                        request.
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
 *****************************************************************************/
API_MDM_STATUS APIMdmRequestMetaData(
                                API_MDM_ASSET_CONFIG_PARAMS *   data_config,
                                API_MDM_IMAGE_DATA_INFO*        data_info,
                                API_MDM_APP_LISTENER            listener,
                                API_MDM_HANDLE *                req_handle)
{
    API_MDM_STATUS           api_mdm_status = API_MDM_STATUS_OK;
    MDM_INT_STATUS           mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_REQUEST_ASSET_INFO   mdm_req_asset_info = {0};
    MDM_PL_EV_ONDEMAND_REQUEST  req_payload = {{0}};
    MDM_CM_CLIENT_TYPE          client_type = MDM_CM_CLIENT_TYPE_UNDEF;
    uint32_t                    session_handle;
    uint32_t                    msg_event = 0U;

    MDM_DECLARE_FUNCTION("APIMdmRequestMetaData");
    MDM_LOG_FN_ENTRY();

    MDM_IF_LOCK();

    do
    {
        if(!g_mdm_initialised)
        {
            MDM_LOG_ERROR(("MDM Not Initialized"));
            api_mdm_status = API_MDM_STATUS_NOT_INITIALISED;
            break;
        }

        if ((NULL == data_config) || (NULL == data_info) ||
            (NULL == data_info->locator_details) ||
            (NULL == listener) || (NULL == req_handle))
        {
            MDM_LOG_ERROR(("One or more input Parameters are NULL"));
            api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
            break;
        }

        MDM_LOG_PARAMS(("asset prop type_type:0x%X asset_type:0x%X",
                data_config->asset_property, data_config->asset_type));

        if ((API_MDM_ASSET_TYPE_START == data_config->asset_type) ||
            (API_MDM_ASSET_TYPE_END <= data_config->asset_type) ||
            (API_MDM_ASSET_PROP_TYPE_UNDEF == data_config->asset_property) ||
            (API_MDM_ASSET_PROP_TYPE_LAST <= data_config->asset_property ))
        {
            MDM_LOG_ERROR(("Invalid Asset Type or Invalid Asset Property asset_type: 0x%X "
                           "asset_property: 0x%X",
                           data_config->asset_type,
                           data_config->asset_property));
            api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
            break;
        }

        if(API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO == data_config->asset_property)
        {
            mdm_status = MDM_RetrieveServiceRefFromLocator(
                                        data_info->num_locator,
                                        data_info->locator_details,
                                        &mdm_req_asset_info);
        }
        else if(API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL == data_config->asset_property)
        {
            mdm_status = MDM_RetrieveLocatorAndImageUriFromLocator(
                                                    data_info->num_locator,
                                                    data_info->locator_details,
                                                    &mdm_req_asset_info);
        }

        if (MDM_INT_STATUS_OK != mdm_status )
        {
            api_mdm_status = API_MDM_STATUS_NOT_OK;
            MDM_LOG_INFO1(("MDM system locator handle parsing failed.0x%X",
                        mdm_status));
            break;
        }

        MDM_ConvertToClientType(
                    data_config->asset_property,
                    &client_type);

        mdm_status = MDM_CM_CreateSession(
                                    client_type,
                                    MDM_CM_SESSION_TYPE_FG,
                                    &session_handle);

        if (MDM_INT_STATUS_OK != mdm_status )
        {
            api_mdm_status = API_MDM_STATUS_NOT_OK;
            MDM_LOG_INFO1(("FG session create failed..max reached  0x%X",
                        mdm_status));
            break;
        }

        /* fill all user given information at first */
        mdm_req_asset_info.acquistion_mask     = data_info->acqusition_mask;
        mdm_req_asset_info.image_acquired_mask = 0U;
        mdm_req_asset_info.listener            = listener;
        mdm_req_asset_info.locator_type        = data_info->locator_details->locator.locator_type;
        mdm_req_asset_info.num_locator         = data_info->num_locator;
        mdm_req_asset_info.user_context        = data_info->user_context;

        req_payload.req_info                    = mdm_req_asset_info;
        req_payload.session_handle              = session_handle;

        msg_event = MDM_INT_EV_ONDEMAND_REQUEST;

        /* set the client type in mda_event */
        MDM_SET_CLIENT_TYPE(
                    msg_event,
                    MDM_GET_CLIENT_TYPE(session_handle));

        /* set the priority into msg event as high as this is OnDemand */
        MDM_SET_PRIORITY(msg_event, MDM_EVENT_PRIORITY_TYPE_HIGH);

        MDM_PostEventToMDM(
                        msg_event,
                        &req_payload,
                        sizeof(MDM_PL_EV_ONDEMAND_REQUEST));

        *req_handle = session_handle;
        MDM_LOG_INFO1(("FG session  req_handle :0x%X",*req_handle));

    } while(false);

    MDM_IF_UNLOCK();

    MDM_LOG_FN_EXIT(api_mdm_status);
    return (api_mdm_status);
}

/******************************************************************************
 *  Function Name : APIMdmDestroyData
 *****************************************************************************/
 /*!
 *
 * @Brief  This function clears/ frees the memory allocated while retrieving
 *         the image data by MDM and returns with status of API_MDM_STATUS_OK.
 *         The req_handle that is passed to the application when data was
 *         requested(APIMdmGetMetaData).
 *
 * @Params:
 *             IN: req_handle      The image tags associated with the
 *                                 request handle will be cleared
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
 *****************************************************************************/
API_MDM_STATUS APIMdmDestroyData(
                    API_MDM_HANDLE  req_handle,
                    uint8_t*        data_ptr)
{
    API_MDM_STATUS          api_mdm_status = API_MDM_STATUS_OK;
    MDM_PL_DESTROY_ONDEMAND del_payload;
    uint32_t                msg_event;

    MDM_DECLARE_FUNCTION("APIMdmDestroyData");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("req_handle:0x%x", req_handle));
    MDM_IF_LOCK();

    do
    {
        if(!g_mdm_initialised)
        {
            api_mdm_status = API_MDM_STATUS_NOT_INITIALISED;
            break;
        }
        else if(MDM_CM_INVALID_SESSION_HANDLE == req_handle)
        {
            api_mdm_status = API_MDM_STATUS_NOT_OK;
            MDM_LOG_INFO1(("invalid session handle passed"));
            break;
        }
        else
        {
            del_payload.session_handle  = req_handle;
            del_payload.data_ptr        = data_ptr;

            msg_event = MDM_INT_EV_DESTROY_ONDEMAND_REQUEST;

            /* set the client type in mda_event */
            MDM_SET_CLIENT_TYPE(
                        msg_event,
                        MDM_GET_CLIENT_TYPE(req_handle));

            MDM_LOG_ERROR(("APIMdmDestroyData for client %u",MDM_GET_CLIENT_TYPE(req_handle)));

            /* set the priority */
            MDM_SET_PRIORITY(msg_event, MDM_EVENT_PRIORITY_TYPE_HIGH);

            MDM_PostEventToMDM( msg_event,
                                &del_payload,
                                sizeof(MDM_PL_DESTROY_ONDEMAND));
        }
    } while(false);

    MDM_IF_UNLOCK();

    MDM_LOG_FN_EXIT(api_mdm_status);
    return (api_mdm_status);
}


/******************************************************************************
 *  Function Name : APIMdmGetDownloadStatus
 *****************************************************************************/
/*!
 *
 * @Brief   This function will return the download status of the asset it
 *          has requested for.The download status will be true only if all
 *          the images present in the index are acquired. If there is at
 *          least one unacquired file it would return false..
 *
 * @Params:
 *             IN: asset config          the asset for which status is required.
 *             OUT: status               Status will be reported.
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
 ******************************************************************************/
API_MDM_STATUS APIMdmGetDownloadStatus(
                                API_MDM_ASSET_CONFIG_PARAMS    asset_config,
                                bool *                         status)
{
    API_MDM_STATUS   api_mdm_status = API_MDM_STATUS_OK;

    MDM_DECLARE_FUNCTION("APIMdmGetDownloadStatus");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("asset type:0x%X Asset_Property: 0x%X",
                        asset_config.asset_type,
                        asset_config.asset_property));

    MDM_IF_LOCK();
    do
    {
        if(!g_mdm_initialised)
        {
            api_mdm_status = API_MDM_STATUS_NOT_INITIALISED;
            break;
        }

       if ((API_MDM_ASSET_TYPE_START == asset_config.asset_type) ||
           (API_MDM_ASSET_TYPE_END <= asset_config.asset_type) ||
           (API_MDM_ASSET_PROP_TYPE_UNDEF == asset_config.asset_property) ||
           (API_MDM_ASSET_PROP_TYPE_LAST <= asset_config.asset_property ))
       {
           MDM_LOG_ERROR(("Invalid Asset Type or Invalid Asset Property asset_type: ox%X"
                          "asset_property: ox%X",
                          asset_config.asset_type,
                          asset_config.asset_property));
           api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
           break;
       }
       if(API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO == asset_config.asset_property)
       {
            *status = MDM_CHL_IsBGCacheComplete( );
           MDM_LOG_INFO1(("CHL collection status:%d",(*status )));
       }
       else if (API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL == asset_config.asset_property)
       {
            *status = MDM_TNL_IsDataCollected();
            MDM_LOG_INFO1(("TNL collection status:%d",(*status )));
       }
       else if (API_MDM_ASSET_PROP_TYPE_ASSET_METADATA == asset_config.asset_property) /* New VOD DB status exposing to EPG */
       {
            *status = MDM_TNL_IsDataBaseLoaded();
            MDM_LOG_INFO1(("DB Loaded status:%d",(*status )));
       }
       else
       {
           MDM_LOG_ERROR(("Invalid asset prop passed:%u", asset_config.asset_property));
       }

    }while(false);

    MDM_IF_UNLOCK();

    MDM_LOG_FN_EXIT(api_mdm_status);
    return (api_mdm_status);
}

/******************************************************************************
 *  Function Name : APIMdmRetrieveProperty
 *****************************************************************************/
/*!
 *
 * @Brief   This function will return the diagonstic properties for ther
 *
 * @Params:
 *             IN: asset config          the asset for which status is required.
 *             OUT: status               Status will be reported.
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
 ******************************************************************************/
API_MDM_STATUS APIMdmRetrieveProperty(
                                 API_MDM_ASSET_CONFIG_PARAMS     asset_config,
                                 API_MDM_PROPERTY_TYPE           info_type,
                                 API_MDM_PROPERTY_INFO*          retrieve_info)
{

    API_MDM_STATUS           api_mdm_status = API_MDM_STATUS_OK;
    MDM_INT_STATUS   mdm_status = MDM_INT_STATUS_NOT_OK;
    API_MDM_QUOTA_RESPONSE   quota_avail_status;

    MDM_DECLARE_FUNCTION("APIMdmRetrievecProperty");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("asset type:0x%X Asset_Property: 0x%X",
                        asset_config.asset_type,
                        asset_config.asset_property));

    MDM_IF_LOCK();
    do
    {
        if ((API_MDM_ASSET_TYPE_START == asset_config.asset_type) ||
            (API_MDM_ASSET_TYPE_END <= asset_config.asset_type) ||
            (API_MDM_ASSET_PROP_TYPE_UNDEF == asset_config.asset_property) ||
            (API_MDM_ASSET_PROP_TYPE_LAST <= asset_config.asset_property ))
        {
            MDM_LOG_ERROR(("Invalid Asset Type or Invalid Asset Property asset_type: ox%X"
                           "asset_property: ox%X",
                           asset_config.asset_type,
                           asset_config.asset_property));
            api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
            break;
        }

        if ((asset_config.asset_type == API_MDM_ASSET_TYPE_IMAGE) &&
            (asset_config.asset_property == API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL))
        {
            if (info_type == API_MDM_PROPERTY_TYPE_QUOTA_STATUS)
            {
                mdm_status = MDM_TNL_GetQuotaStatus(&quota_avail_status);
                if (MDM_INT_STATUS_OK == mdm_status)
                {
                    retrieve_info->type = info_type;
                    retrieve_info->value.quota_status = quota_avail_status;
                }
            }
        }

    }while (false);
    MDM_IF_UNLOCK();

    MDM_LOG_FN_EXIT(api_mdm_status);
    return (api_mdm_status);

}

/******************************************************************************
 *  Function Name : MDM_IF_DecodeLocalConfigInfo
 *****************************************************************************/
/*!
 *
 * @Brief    Converts the locator passed by the client and
 *           creates respective ip,service,event etc references.
 * @Params:
 *             IN: num_locator         num of locators given
 *             IN: locatore details      locator details
 *             IN::req_info                  req info array index
 *             IN:asset prop type          asset prop type
 *
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *****************************************************************************/
static MDM_INT_STATUS MDM_IF_DecodeLocalConfigInfo(
                                            API_MDM_LOCALIZATION_INFO*  localization_config,
                                            MDM_INT_REGION_INFO*        mdm_tnl_asset_config_info)
{
    MDM_INT_STATUS  status = MDM_INT_STATUS_OK;
    uint8_t*        temp_string;
    uint32_t        temp_string_len=0;

    MDM_DECLARE_FUNCTION("MDM_IF_DecodeLocalConfigInfo");
    MDM_LOG_FN_ENTRY();

    do
    {
        if (SYSTEMSTRING_NULL_HANDLE != localization_config->info.extended_info.region_id)
        {
            /* extract the region id from system string */
            status = MDM_Utils_DecodeSystemString(
                                       localization_config->info.extended_info.region_id,
                                       &temp_string);

            if (MDM_INT_STATUS_OK != status )
            {
                 MDM_LOG_ERROR(("Decode System String failed for region_id 0x%X",
                                        localization_config->info.extended_info.region_id));
                 status = MDM_INT_STATUS_NOT_OK;
                 break;
            }

            temp_string_len = strlen((char*)temp_string);
            if( MDM_INT_MAX_LOCALIZATION_LEN <= temp_string_len )
            {
                MDM_LOG_FATAL(("Version string exceeds allocated mem:%d",MDM_INT_MAX_LOCALIZATION_LEN));
                MDM_CTRL_FreeMemory(temp_string);
                status = MDM_INT_STATUS_NOT_OK;
                break;
            }

            strncpy((char *)mdm_tnl_asset_config_info->region_id,(char *)temp_string,temp_string_len);

            MDM_CTRL_FreeMemory(temp_string);

            MDM_LOG_INFO1(("I/P region ID: %s",mdm_tnl_asset_config_info->region_id));
        }

        if (SYSTEMSTRING_NULL_HANDLE != localization_config->info.extended_info.bouquet_id)
        {
            /* extract the region id from system string */
            status = MDM_Utils_DecodeSystemString(
                                       localization_config->info.extended_info.bouquet_id,
                                       &temp_string);

            if (MDM_INT_STATUS_OK != status )
            {
                 MDM_LOG_ERROR(("Decode System String failed for bouquet_id 0x%X",
                                        localization_config->info.extended_info.bouquet_id));
                 status = MDM_INT_STATUS_NOT_OK;
                 break;
            }

            temp_string_len = strlen((char*)temp_string);
            if( MDM_INT_MAX_LOCALIZATION_LEN <= temp_string_len )
            {
                MDM_LOG_FATAL(("Bouquet string exceeds allocated mem:%d",MDM_INT_MAX_LOCALIZATION_LEN));
                MDM_CTRL_FreeMemory(temp_string);
                status = MDM_INT_STATUS_NOT_OK;
                break;
            }

            strncpy((char *)mdm_tnl_asset_config_info->bouquet_id,(char *)temp_string,temp_string_len);

            MDM_CTRL_FreeMemory(temp_string);

            MDM_LOG_INFO1(("I/P bouquet ID: %s",mdm_tnl_asset_config_info->bouquet_id));
        }

        if (SYSTEMSTRING_NULL_HANDLE != localization_config->info.config_info.catalogue_id)
        {
             status = MDM_Utils_DecodeSystemString(
                           localization_config->info.config_info.catalogue_id,
                           &temp_string);
             if (MDM_INT_STATUS_OK != status )
             {
                 MDM_LOG_ERROR(("decode system string failed "
                     "for catalogue_id 0x%X",localization_config->info.config_info.catalogue_id));
                 status = MDM_INT_STATUS_NOT_OK;
                 break;
             }

            temp_string_len = strlen((char*)temp_string);
            if( MDM_INT_MAX_LOCALIZATION_LEN <= temp_string_len )
            {
                MDM_LOG_FATAL(("Version string exceeds allocated mem:%d",MDM_INT_MAX_LOCALIZATION_LEN));
                MDM_CTRL_FreeMemory(temp_string);
                status = MDM_INT_STATUS_NOT_OK;
                break;
            }

            strncpy((char *)mdm_tnl_asset_config_info->catalogue_id,(char *)temp_string,temp_string_len);
            MDM_CTRL_FreeMemory(temp_string);
            MDM_LOG_INFO1(("I/P catalogue ID: %s",mdm_tnl_asset_config_info->catalogue_id));
        }
        else
        {
            if (SYSTEMSTRING_NULL_HANDLE != localization_config->info.config_info.version)
            {
                status = MDM_Utils_DecodeSystemString(
                             localization_config->info.config_info.version,
                             &temp_string);
                if (MDM_INT_STATUS_OK != status )
                {
                    MDM_LOG_ERROR(("MDM_IF_DecodeSystemString failed "
                        "for version 0x%X",localization_config->info.config_info.version));
                    status = MDM_INT_STATUS_NOT_OK;
                    break;
                }

                temp_string_len = strlen((char*)temp_string);

                if( MDM_INT_MAX_LOCALIZATION_LEN <= temp_string_len )
                {
                    MDM_LOG_FATAL(("Version string exceeds allocated mem:%d",MDM_INT_MAX_LOCALIZATION_LEN));
                    MDM_CTRL_FreeMemory(temp_string);
                    status = MDM_INT_STATUS_NOT_OK;
                    break;
                }

                strncpy((char *)mdm_tnl_asset_config_info->version,(char *)temp_string,temp_string_len);
                MDM_CTRL_FreeMemory(temp_string);
                MDM_LOG_INFO1(("I/P version ID: %s",mdm_tnl_asset_config_info->version));
             }
        }
    }while(false);

    MDM_LOG_FN_EXIT(status);
    return(status);
}

/******************************************************************************
 *  Function Name : MDM_IF_DecodeSystemString
 *****************************************************************************/
/*!
 *
 * @Brief    This functions is to extarct the system string and assign it ot given param.
 * @Params:
 *             IN: param          handle to be decoded
 *             IN: value          decoded value to be assigned to
 *
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *****************************************************************************/
MDM_INT_STATUS MDM_IF_DecodeSystemString(
                        SYSTEMSTRING_Handle  param,
                        uint32_t*            value)
{
    MDM_INT_STATUS     mdm_status = MDM_INT_STATUS_OK;
    uint32_t           byte_length = 0;
    uint32_t           actualLength;
    uint8_t*           temp_string = NULL;
    SYSTEM_STATUS      status = SYSTEMLOCATOR_STATUS_FAILED;
    uint32_t           mdm_index = 0;
    uint32_t           temp_value = 0;

    MDM_DECLARE_FUNCTION("MDM_IF_DecodeSystemString");
    MDM_LOG_FN_ENTRY();

    do
    {
        status = SYSTEMSTRING_GetByteLength(
                            param,
                            SYSTEMSTRING_ENCODING_UTF8,
                            &byte_length);
        if(SYSTEMSTRING_STATUS_OK != status)
        {
            MDM_LOG_ERROR(("Failed to get byte length"
                            "for image uri status:0x%X",status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        if (MDM_INT_STATUS_OK != MDM_CTRL_AllocateMemory(
                                   byte_length + 1,
                                   (void **)&temp_string))
        {
            MDM_LOG_FATAL(("Failed to allocate request datapayload structure"));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        status = SYSTEMSTRING_GetBytes(param,
                                SYSTEMSTRING_ENCODING_UTF8,
                                byte_length,
                                &actualLength,
                                temp_string);
        if(SYSTEMSTRING_STATUS_OK != status ||
          (actualLength != byte_length))
        {
            MDM_LOG_ERROR(("Failed to get byte length"
                        " for image uri status:0x%X",status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            if (MDM_INT_STATUS_OK !=  MDM_CTRL_FreeMemory(value))
            {
                MDM_LOG_ERROR(("Memory free failed 0x%X",mdm_status));
            }
            break;
        }

        temp_string[byte_length] = '\0';

        while(temp_string[mdm_index] != '\0')
        {
            temp_value = ((temp_value<<3) + (temp_value<<1) + (temp_string[mdm_index] - '0'));
            mdm_index++;
        }
        *value = temp_value;

        MDM_CTRL_FreeMemory(temp_string);

    }while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}




/*****************************************************************************
 *  Function Name : MDM_ConvertToClientType
 *****************************************************************************/
/*!
 *  \brief          Converts the asset property type gievne by application
 *                  to internal client type.
 *
 *  \param[in]      asset_property     -> asset property type.
 *  \param[out]     client_type        -> the client type is returned
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_ConvertToClientType(
                            API_MDM_ASSET_PROP_TYPE     asset_property,
                            MDM_CM_CLIENT_TYPE*         client_type)

{
    MDM_INT_STATUS  mdm_status = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_ConvertToClientType");
    MDM_LOG_FN_ENTRY();


    if(API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO == asset_property)
    {
        *client_type = MDM_CM_CLIENT_TYPE_CHL;
    }
    else if(API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL == asset_property)
    {
        *client_type = MDM_CM_CLIENT_TYPE_TNL;
    }
    else
    {
        *client_type = MDM_CM_CLIENT_TYPE_UNDEF;
        MDM_LOG_INFO1(("Asset type is invalid:%u", asset_property));
        mdm_status = MDM_INT_STATUS_NOT_OK;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);

}

/*****************************************************************************
 *  Function Name : MDM_RetrieveServiceRefFromLocator
 *****************************************************************************/
 /*!
 *  \brief          Converts the locator passed by the client and creates
 *                  respective ip,service,event etc references.
 *
 *  \param[in]      num_locator     -> num of locators given
 *  \param[in]      locator_details -> reference which will hold all locater details
 *  \param[in/out]  req_info        -> memory will be allocated and filled the user
 *                                     given information into allocated buffer which
 *                                     will be used by CM
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_RetrieveServiceRefFromLocator(
                                          uint32_t                  num_locator,
                                          API_MDM_ASSET_LOCATOR*    locator_details,
                                          MDM_REQUEST_ASSET_INFO*   req_info)
{
    MDM_INT_STATUS        mdm_status = MDM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS         status = SYSTEMLOCATOR_STATUS_FAILED;
    uint32_t              index_i;
    MDM_IP_SERVICE_REF*   ip_service_ref = NULL;
    SERVICE_REF           serv_ref;
    CU_CONTENT_TYPE       type;
    CU_CONTENT_SOURCE     source;
    MDM_IP_SERVICE_REF*   mem_service_ref = NULL;

    MDM_DECLARE_FUNCTION("MDM_RetrieveServiceRefFromLocator");
    MDM_LOG_FN_ENTRY();

    do
    {
        if (API_MDM_LOC_TYPE_CONTENT_IDENTIFIER == locator_details->locator.locator_type)
        {

            mdm_status =  MDM_CTRL_AllocateMemory(
                                         num_locator * sizeof(uint32_t*),
                                         (void **)&(req_info->locator_details));

            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_ERROR(("malloc failed size:%u", num_locator * sizeof(uint32_t*)));
                break;
            }

            mdm_status =  MDM_CTRL_AllocateMemory(
                                             num_locator * sizeof(MDM_IP_SERVICE_REF),
                                             (void **)&mem_service_ref);

            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_ERROR(("malloc failed size:%u", num_locator * sizeof(MDM_IP_SERVICE_REF)));
                break;
            }

            memset(mem_service_ref,0x00, num_locator * sizeof(MDM_IP_SERVICE_REF));

            if (MDM_INT_STATUS_OK != MDM_CTRL_AllocateMemory(
                                       num_locator * sizeof(API_MDM_DATA_INFO),
                                       (void **)&req_info->data_payload))
            {
                MDM_LOG_FATAL(("Failed to allocate request datapayload structure"));
                MDM_CTRL_FreeMemory(req_info->locator_details);
                break;
            }

            memset(req_info->data_payload,0x00, num_locator * sizeof(API_MDM_DATA_INFO));


            for(index_i = 0; index_i < num_locator; index_i++)
            {
                ip_service_ref = mem_service_ref + index_i;

                req_info->locator_details[index_i] = (uint32_t)ip_service_ref;

                MDM_LOG_INFO1(("User given Content identifer:%s", locator_details[index_i].locator.type.content.content_id));

                status = CU_GetContentType(locator_details[index_i].locator.type.content.content_id,&type);

                if (OK != status )
                {
                     MDM_LOG_ERROR(("failed to Get content type %x",status));
                     mdm_status = MDM_INT_STATUS_INVALID_PARAM;
                     break;
                }

                status = CU_GetContentSource(locator_details[index_i].locator.type.content.content_id,&source);
                if (OK != status )
                {
                     MDM_LOG_ERROR(("failed to Get content source %x",status));
                     mdm_status = MDM_INT_STATUS_INVALID_PARAM;
                     break;
                }

                if( (CU_CONTENT_TYPE_SERVICE != type) ||
                    (CU_CONTENT_SOURCE_LOCAL != source))
                {
                    MDM_LOG_ERROR(("Invalid type has given type:%u source:%u",type,source));
                    continue;
                }
                status = CU_GetContentReference(locator_details[index_i].locator.type.content.content_id,
                                                CU_GET_REF_TYPE_SERVICE_REF,
                                                &serv_ref,
                                                sizeof(serv_ref));
                if (OK != status )
                {
                     MDM_LOG_ERROR(("MDM failed to decode service ref from CU %x",status));
                     break;
                }

                strncpy((char*)ip_service_ref->content_identifier,
                        (char*)locator_details[index_i].locator.type.content.content_id,
                        MDM_MAX_IDENTIFIER_LENGTH);

                ip_service_ref->onid = serv_ref.original_network_id;
                ip_service_ref->tsid = serv_ref.transport_stream_id;
                ip_service_ref->sid  = serv_ref.service_id;

                MDM_LOG_INFO1(("Request Image ONID:%u TSID:%u SID:%u",
                        ip_service_ref->onid,
                        ip_service_ref->tsid,
                        ip_service_ref->sid));
            }

            /* free all allocated memory incase of any error */
            if(index_i != num_locator)
            {
                MDM_CTRL_FreeMemory(req_info->locator_details);
                MDM_CTRL_FreeMemory(req_info->data_payload);
                MDM_CTRL_FreeMemory(mem_service_ref);
                mem_service_ref = NULL;
                req_info->locator_details = NULL;
                req_info->data_payload = NULL;
            }
            else
            {
                mdm_status = MDM_INT_STATUS_OK;
            }
        }
    }while(false);


    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_RetrieveLocatorAndImageUriFromLocator
 *****************************************************************************/
/*!
 *
 * @Brief    Converts the locator passed by the client and
 *           creates respective ip,service,event etc references.
 * @Params:
 *             IN: num_locator         num of locators given
 *             IN: locatore details      locator details
 *             IN::req_info                  req info array index
 *             IN:asset prop type          asset prop type
 *
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *****************************************************************************/
MDM_INT_STATUS MDM_RetrieveLocatorAndImageUriFromLocator(
                                          uint32_t                num_locator,
                                          API_MDM_ASSET_LOCATOR  *locator_details,
                                          MDM_REQUEST_ASSET_INFO* req_info)
{
    MDM_INT_STATUS        mdm_status = MDM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS         sys_status = SYSTEMLOCATOR_STATUS_FAILED;
    uint32_t              index_i = 0U;
    uint8_t               data_str[MDM_MAX_PROGRAM_ID_SIZE+1] = {0};
    uint32_t              content_id = 0U;
    MDM_CONTENT_REF*      ip_ref = NULL;
    MDM_CONTENT_REF*      ip_ref_iterator = NULL;
    uint8_t               string_program[] = "programid://";
    uint8_t               string_group[] = "groupid://";
    uint8_t *             valid_string = NULL;
    uint32_t              byte_length;
    uint32_t              actualLength;
    CU_CONTENT_TYPE       type;
    CU_CONTENT_SOURCE     source;
    STATUS                status = OK;
    uint32_t              loop_index;

    MDM_DECLARE_FUNCTION("MDM_RetrieveLocatorAndImageUriFromLocator");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("Num_locator:%d",num_locator));

    do
    {
        mdm_status =  MDM_CTRL_AllocateMemory(
                         num_locator * sizeof(uint32_t*),
                         (void **)&(req_info->locator_details));
        if (MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("MDM content id parsing failed "
                            "return status %d",mdm_status));
            break;
        }

        memset(req_info->locator_details, 0, num_locator * sizeof(uint32_t*));

        if (MDM_INT_STATUS_OK != MDM_CTRL_AllocateMemory(
                                   num_locator*sizeof(API_MDM_DATA_INFO),
                                   (void **)&req_info->data_payload))
        {
            MDM_LOG_FATAL(("Failed to allocate request datapayload structure"));
            break;
        }

        memset(req_info->data_payload, 0, num_locator * sizeof(API_MDM_DATA_INFO));

        if (MDM_INT_STATUS_OK != MDM_CTRL_AllocateMemory(
                                   num_locator*sizeof(MDM_CONTENT_REF),
                                   (void **)&ip_ref))
        {
            MDM_LOG_FATAL(("Failed to allocate for ip_ref"));
            break;
        }

        memset(ip_ref, 0, num_locator * sizeof(MDM_CONTENT_REF));

        for(index_i = 0; index_i < num_locator; index_i++)
        {
            ip_ref_iterator = ip_ref + index_i;

            req_info->locator_details[index_i] = (uint32_t)ip_ref_iterator;

            if (API_MDM_LOC_TYPE_CONTENT_IDENTIFIER == locator_details->locator.locator_type)
            {
                strncpy(
                        (char*)ip_ref_iterator->content_identifier,
                        (char*)locator_details[index_i].locator.type.content.content_id,
                        MDM_MAX_IDENTIFIER_LENGTH);

                status = CU_GetContentType(
                                        locator_details[index_i].locator.type.content.content_id,
                                        &type);
                if (OK != status )
                {
                     MDM_LOG_ERROR(("MDM to get content type %x",status));
                     mdm_status = MDM_INT_STATUS_INVALID_PARAM;
                     break;
                }

                status = CU_GetContentSource(
                                            locator_details[index_i].locator.type.content.content_id,
                                            &source);
                if (OK != status )
                {
                     MDM_LOG_ERROR(("MDM to get content source %x",status));
                     mdm_status = MDM_INT_STATUS_INVALID_PARAM;
                     break;
                }

                if ( CU_CONTENT_TYPE_VOD != type && CU_CONTENT_SOURCE_CMDC != source)
                {
                    continue;
                }

                status = CU_GetContentReference(
                                                locator_details[index_i].locator.type.content.content_id,
                                                CU_GET_REF_TYPE_CONTENT_ID,
                                                data_str,
                                                MDM_MAX_PROGRAM_ID_SIZE);
                if (OK != status )
                {
                     MDM_LOG_ERROR(("MDM to get content id status %x",
                                                status));
                     mdm_status = MDM_INT_STATUS_INVALID_PARAM;
                     break;
                }

                if(data_str[0] == 'g')
                {
                    valid_string = string_group;
                }
                else if(data_str[0] == 'p')
                {
                    valid_string = string_program;
                }

                mdm_status = MDM_Utils_RemovePrefixString(
                                                        (uint8_t *)data_str,
                                                        valid_string,
                                                        &content_id);

                if ( MDM_INT_STATUS_OK != mdm_status)
                {
                     MDM_LOG_ERROR(("MDM content id parsing failed "
                                "return status %d",mdm_status));
                     mdm_status = MDM_INT_STATUS_INVALID_PARAM;
                     break;
                }

                ip_ref_iterator->content_id = content_id;

            }

            MDM_LOG_INFO1(("Content ID-->URI: 0x%x",locator_details[index_i].image_uri));

            if (NULL == locator_details[index_i].image_uri)
            {
                MDM_LOG_ERROR(("No image uri"));
                mdm_status = MDM_INT_STATUS_NOT_OK;
                break;
            }

            sys_status = SYSTEMSTRING_GetByteLength(
                                                    locator_details[index_i].image_uri,
                                                    SYSTEMSTRING_ENCODING_UTF8,
                                                    &byte_length);
            if(SYSTEMSTRING_STATUS_OK != sys_status)
            {
                MDM_LOG_ERROR(("Failed to get byte length"
                                "for image uri status:0x%X",sys_status));
                mdm_status = MDM_INT_STATUS_NOT_OK;
                break;
            }

            mdm_status = MDM_CTRL_AllocateMemory(
                                (byte_length+MDM_TNL_MAX_SUFFIX_URL_LENGTH+1),
                                (void **)&ip_ref_iterator->image_uri);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_ERROR(("Failed to Allocate a Memory"));
                break;
            }
            memset(ip_ref_iterator->image_uri, 0x0, (byte_length+MDM_TNL_MAX_SUFFIX_URL_LENGTH+1));
            sys_status  = SYSTEMSTRING_GetBytes(
                                        locator_details[index_i].image_uri,
                                        SYSTEMSTRING_ENCODING_UTF8,
                                        byte_length,
                                        &actualLength,
                                        ip_ref_iterator->image_uri);
            if(SYSTEMSTRING_STATUS_OK != sys_status ||
              (actualLength != byte_length))
            {
                MDM_LOG_ERROR(("Failed to get byte "
                            " for image uri status:0x%X",sys_status));
                break;
            }
            ip_ref_iterator->image_uri[byte_length] = '\0';

            if (TRUE == MDM_CLIENT_Common_IsSuffixReq())
            {
                MDM_TNL_AddParamToURI(ip_ref_iterator->image_uri);
            }
            MDM_LOG_INFO1(("Content ID: 0x%X, URL: %s",
                        ip_ref_iterator->content_id,
                        ip_ref_iterator->image_uri));

            if(NULL == strstr((char *)ip_ref_iterator->image_uri, "http://"))
            {
                MDM_LOG_ERROR(("Image URI format is not supported"));
                mdm_status = MDM_INT_STATUS_NOT_OK;
                break;
            }
        }

        /* free all allocated memory incase of any error */
        if(index_i != num_locator)
        {
            for(loop_index = 0U; loop_index < num_locator; ++loop_index)
            {
                MDM_CTRL_FreeMemory(ip_ref[loop_index].image_uri);
                ip_ref[loop_index].image_uri = NULL;
            }

            MDM_CTRL_FreeMemory(req_info->locator_details);
            MDM_CTRL_FreeMemory(req_info->data_payload);
            MDM_CTRL_FreeMemory(ip_ref);
            ip_ref = NULL;
            req_info->locator_details = NULL;
            req_info->data_payload = NULL;
        }
        else
        {
            mdm_status = MDM_INT_STATUS_OK;
        }
    }while(false);


    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/*!
 *
 * @Brief    This SYNC api is used to fetch metadata from mdm.
 *           Based on the mdm locator, the source type and the image
 *           type specified by the application, the appropriate data
 *           will be retrieved and passed to the client. The number of
 *           locators specifies how many locator_details are provided.
 *           Each locator gives the detail of the metadata to be fetched.
 *           In the data configuration, the application might fill in the required
 *           image type(Eg: HD,SD both may be set). metadata type will say, what is
 *           the metadata is asked by application.(like getting url.. )
 *           Application requested information will be available in API_MDM_DATA_INFO.
 *           The metadata result will be filled in *data and memory of this reference
 *           will be allocated/free by application. The resultant data void* will be
 *           recognized by metadata_type. based on metadata_type, the void* will
 *           typecaseted to corresponding datatype
 *
 * @Params:
 *             IN: data_config           requesting for particular asset type .
 *             IN/OU: *data_info         The meta data will be retrieved based on
 *                                       the mdm locator,the source type and the image
 *                                       type information specified by the Application
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
 */
API_MDM_STATUS APIMdmRequestMetaDataSync(
                                API_MDM_METADATA_CONFIG *   data_config,
                                API_MDM_METADATA_INFO *     data_acq_info)
{
    API_MDM_STATUS  api_mdm_status = API_MDM_STATUS_NOT_OK;
    uint32_t        feature_enabled_mask = 0U;

    MDM_DECLARE_FUNCTION("APIMdmRequestMetaDataSync");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("data_config:0x%x data_info:0x%X", data_config, data_acq_info));

    MDM_IF_LOCK();

    feature_enabled_mask = MDM_CLIENT_Common_GetFeatureEnabledMask();

    if(!g_mdm_initialised)
    {
        MDM_LOG_ERROR(("Mdm is not initialised"));
        api_mdm_status = API_MDM_STATUS_NOT_INITIALISED;
    }
    else if((0U   == data_config) ||
            (NULL == data_acq_info)||
            (NULL == data_acq_info->data_info)||
            (0U   == data_acq_info->num_locators))
    {
        MDM_LOG_ERROR(("Invalid param passed"));
        api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
    }
    else if( (API_MDM_ASSET_TYPE_IMAGE != data_config->asset_type) ||
             ( !((data_config->metadata_type > API_MDM_METADATA_TYPE_UNDEF) &&
                 (data_config->metadata_type < API_MDM_METADATA_TYPE_LAST))))
    {
        MDM_LOG_ERROR(("wrong asset type:%u metadata_type:%u",
                                    data_config->asset_type, data_config->metadata_type));
        api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
    }
    else if( (API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO == data_config->asset_property) &&
             (!(MDM_IS_FLAG_SET(feature_enabled_mask, (uint32_t)MDM_FEATURE_CHANNEL_LOGO))))
    {
        MDM_LOG_ERROR(("feature is not supported feature:%u", data_config->asset_property));
        api_mdm_status = API_MDM_STATUS_NOT_SUPPORTED;
    }
    else if( (API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL == data_config->asset_property) &&
             (!(MDM_IS_FLAG_SET(feature_enabled_mask, (uint32_t)MDM_FEATURE_THUMBNAIL))))
    {
        MDM_LOG_ERROR(("feature is not supported feature:%u", data_config->asset_property));
        api_mdm_status = API_MDM_STATUS_NOT_SUPPORTED;
    }
    else
    {
        if(API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO == data_config->asset_property)
        {
            if(MDM_INT_STATUS_OK == MDM_CHL_GetMetaData(data_config, data_acq_info))
            {
                api_mdm_status = API_MDM_STATUS_OK;
            }
            else
            {
                MDM_LOG_ERROR(("get url failed for channel logo"));
            }
        }
        else if(API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL == data_config->asset_property)
        {
            if(MDM_INT_STATUS_OK == MDM_TNL_GetMetaData(data_config, data_acq_info))
            {
                api_mdm_status = API_MDM_STATUS_OK;
            }
            else
            {
                MDM_LOG_ERROR(("get url failed for thumbnail"));
            }
        }
        else
        {
            /* lint */
        }
    }

    MDM_IF_UNLOCK();

    MDM_LOG_FN_EXIT(api_mdm_status);
    return (api_mdm_status);
}

/*!
 *
 * @Brief    This SYNC api is used to dump all required diagnostic information
 *           of particular feature from MDM . if the source buffer size
 *           is more than destination buffer, then this api will dump an information
 *           into source buffer based on destination buffer size. In this case return status
 *           will be OK only.
 * @Params:
 *             IN    : feature_type         Get diagnostics information for particular feature
 *                                          like Channel logo, thumbnail caching, event logo....
 *
 *             IN/OUT: diagnostics_buffer   MDM will fill all required diagnostics information
 *                                          into this buffer.
 *
 *             IN    : buffer_size          size of diagnostics buffer
 *@return:
 *          API_MDM_STATUS_OK                -> if all are success
 *          API_MDM_STATUS_NOT_OK            -> failed to fill the diagnostic information
 *          API_MDM_STATUS_INVALID_PARAMETER -> If any of arguement is invalid
 */
API_MDM_STATUS APIDBG_MDM_GetDiagnosticsInfo(
                            API_MDM_ASSET_PROP_TYPE feature_type,
                            uint8_t *               diagnostics_buffer,
                            uint32_t                buffer_size )
{
    API_MDM_STATUS  api_mdm_status = API_MDM_STATUS_NOT_OK;
    uint32_t        feature_enabled_mask = 0U;

    MDM_DECLARE_FUNCTION("APIDBG_MDM_GetDiagnosticsInfo");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("feature_type:0x%x buffer:0x%X size:%u",
                                    feature_type, diagnostics_buffer, buffer_size));

    MDM_IF_LOCK();

    feature_enabled_mask = MDM_CLIENT_Common_GetFeatureEnabledMask();

    if(!g_mdm_initialised)
    {
        MDM_LOG_ERROR(("Mdm is not initialised"));
        api_mdm_status = API_MDM_STATUS_NOT_INITIALISED;
    }
    else if((0U == buffer_size) || (NULL == diagnostics_buffer))
    {
        MDM_LOG_ERROR(("Invalid param passed"));
        api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
    }
    else if( (API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL == feature_type) &&
             (MDM_IS_FLAG_SET(feature_enabled_mask, (uint32_t)MDM_FEATURE_THUMBNAIL)))
    {
        if(MDM_INT_STATUS_OK == MDM_TNL_GetDownloadedDetails(diagnostics_buffer, buffer_size))
        {
            api_mdm_status = API_MDM_STATUS_OK;
        }
    }
    else
    {
        MDM_LOG_ERROR(("feature is not supported feature:%u", feature_type));
        api_mdm_status = API_MDM_STATUS_NOT_SUPPORTED;
    }

    MDM_IF_UNLOCK();

    MDM_LOG_FN_EXIT(api_mdm_status);
    return (api_mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_SetSiLang
 *****************************************************************************/
 /*!
 *  \brief            This function is to set the language set by EPG in MDM.
 *
 *
 *  \param[in]        ISO639 * lang * - language to be set with MDM.
 *
 *  \return           Returns the status of the request as API_MDM_STATUS.
 *                    Possible values are
 *                    API_MDM_STATUS_OK - Request executed successfully.
 *                    API_MDM_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre              None
 *
 *  \post             MDM is set with current Si Language.
 *
 *****************************************************************************/
API_MDM_STATUS API_MDM_SetSiLang(ISO639 * lang)
{
    API_MDM_STATUS          api_mdm_status = API_MDM_STATUS_OK;
    uint32_t                         msg_event          = 0U;

    MDM_DECLARE_FUNCTION("API_MDM_SetSiLang");
    MDM_LOG_FN_ENTRY();

    msg_event = MDM_INT_EV_SET_SI_LANG;
    MDM_SET_PRIORITY(msg_event, MDM_EVENT_PRIORITY_TYPE_HIGH);

    MDM_SET_CLIENT_TYPE(msg_event, (uint8_t)MDM_CM_CLIENT_TYPE_TNL);

    if(MDM_INT_STATUS_OK  != (MDM_PostEventToMDM(msg_event, (void *) lang, sizeof(ISO639))))
    {
        api_mdm_status = API_MDM_STATUS_NOT_OK;
    }

    MDM_LOG_FN_EXIT(api_mdm_status);
    return (api_mdm_status);
}

API_MDM_STATUS APIMdmRegisterDownloadStatusCallback(MDM_NOTIFY_DOWNLOAD_STATUS_CALLBACK_FN db_clbk)
{
    API_MDM_STATUS  api_mdm_status = API_MDM_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("APIMdmRegisterDownloadStatusCallback");
    MDM_LOG_FN_ENTRY();

    if (NULL != db_clbk)
    {
        MDM_LOG_PARAMS(("dp_callback:0x%x ", db_clbk));
        if(MDM_INT_STATUS_OK  ==  MDM_TNL_RegisterDownloadStatusCallback(db_clbk))
        {
            api_mdm_status = API_MDM_STATUS_OK;
        }
    }

    MDM_LOG_FN_EXIT(api_mdm_status);
    return api_mdm_status;
}

/******************************************************************************
 *  Function Name : APIMdmRequestDatabaseDownload
 *****************************************************************************/
 /*!
 *
 * @Brief  This function requests for start downloading DB file based on
 *         asset configuration parameters set.
 *
 * @Params:
 *             IN: data_config     requesting to download for particular asset
 *                                 type and asset property.
 *@return:
 *          API_MDM_STATUS_OK
 *          API_MDM_STATUS_NOT_OK
 *          API_MDM_STATUS_INVALID_PARAMETER
 *          API_MDM_STATUS_NOT_INITIALISED
 *****************************************************************************/
API_MDM_STATUS APIMdmRequestDatabaseDownload(API_MDM_ASSET_CONFIG_PARAMS *data_config)
{
    API_MDM_STATUS              api_mdm_status = API_MDM_STATUS_OK;
    uint32_t                    msg_event = 0U;

    MDM_DECLARE_FUNCTION("APIMdmRequestDatabaseDownload");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* Check whether MDM is initialized */
        if(!g_mdm_initialised)
        {
            MDM_LOG_ERROR(("MDM Not Initialized"));
            api_mdm_status = API_MDM_STATUS_NOT_INITIALISED;
            break;
        }

        /* validate for invalid parameter */
        if (NULL == data_config)
        {
            MDM_LOG_ERROR(("One or more input Parameters are NULL,"));
            api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
            break;
        }

        /* validate the asset config parameter */
        if ((API_MDM_ASSET_TYPE_METADATA != data_config->asset_type)||
            ((API_MDM_ASSET_PROP_TYPE_ASSET_METADATA != data_config->asset_property) &&
             ((API_MDM_ASSET_PROP_TYPE_CACHED_RECOMMENDATION != data_config->asset_property) &&
             (API_MDM_ASSET_PROP_TYPE_CACHED_PROMO_RECOMMENDATION != data_config->asset_property))))
        {
            MDM_LOG_ERROR(("Invalid asset Type[%d] or asset property[%d]",
                        data_config->asset_type, data_config->asset_property));
            api_mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
            break;
        }

        msg_event = MDM_INT_EV_REQUEST_DB_DOWNLOAD;
        MDM_SET_PRIORITY(msg_event, MDM_EVENT_PRIORITY_TYPE_HIGH);
        MDM_SET_CLIENT_TYPE(msg_event, (uint8_t)MDM_CM_CLIENT_TYPE_TNL);

        MDM_LOG_INFO1(("TNL configuration from app"));

        /* Post a event which would acquire VOD DB file */
        if(MDM_INT_STATUS_OK  !=
            MDM_PostEventToMDM(msg_event, (void*)data_config,
                        sizeof(API_MDM_ASSET_CONFIG_PARAMS)))
        {
            api_mdm_status = API_MDM_STATUS_NOT_OK;
        }

    }while(false);

    MDM_LOG_FN_EXIT(api_mdm_status);
    return api_mdm_status;
}

