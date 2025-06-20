/*******************************************************************************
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
 *******************************************************************************
 *
 *  Project Name         : User Profile Manager
 *  Task/Module Name     : User Profile Manager
 *  File Name            : upm.c
 *  Author               : Devendhiran Subbaiah
 *  Originated           :
 *
 *  Description          : AppEngine source file for user profile management.
 *
 ******************************************************************************/
/* Std includes */
#include "type.h"

#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <nds/xstd.h>

#include "device.h"
#include "xtv1_037.h"

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "diag_log.h"

/* CiscoSafeC includes*/
#ifdef SAFEC_LIB_SUPPORT
#include "safe_lib.h"
#endif

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "api_cmm.h"
#include "appevent.h"
#include "apiprov.h"
#include "apigui.h"
#include "apicagen.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"
#include "api_upnp.h"

/* UPM Specific includes. */
#include "dupm_api.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "appbase.h"
#include "appenglog.h"
#include "istorage.h"
#include "upm.h"
#include "parental.h"
#include "videoguard.h"
#include "upnpclient.h"

/*************************** Local Macros *************************************/
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_UPM_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/************************** Local Structures **********************************/
typedef struct _PL_EVENT_UPM_RESPONSE_DATA
{
    DUPM_API_RESPONSE_EVENT *response_info;
} PL_EVENT_UPM_RESPONSE_DATA;

typedef struct _PL_EVENT_UPM_PROPERTY_CHANGE_DATA
{
    DUPM_API_PROPERTY_INFO *property_info;
} PL_EVENT_UPM_PROPERTY_CHANGE_DATA;

/*************************** Static Data **************************************/
/* Function pointer registered for UPM response call back */
static DUPM_API_ResponseListenerCb f_notify_upm_response = NULL;

/* Function pointer registered for UPM property change call back */
static DUPM_API_PropertyListenerCb f_notify_property_change = NULL;

/****************************Static Functions Declaration *********************/
static void UPMResponseCallback(_in_ DUPM_API_RESPONSE_EVENT *response_event);

static void UPMPropertyChangeCallback(_in_ DUPM_API_PROPERTY_INFO *property);

static STATUS CopyPropertyInfo(_out_ DUPM_API_PROPERTY_INFO *property_info_dest,
    _in_ DUPM_API_PROPERTY_INFO *property_info_src, _in_ USHORT num_property);

static STATUS CopyUserRatingInfo(
        _out_ DUPM_API_PROPERTY_INFO *property_info_dest,
        _in_ DUPM_API_PROPERTY_INFO *property_info_src);

static STATUS CopyUserRatingPostInfo(
        _out_ DUPM_API_PROPERTY_INFO *property_info_dest,
        _in_ DUPM_API_PROPERTY_INFO *property_info_src);

static STATUS CopyProvisioningInfo(
        _out_ DUPM_API_PROPERTY_INFO *property_info_dest,
        _in_ DUPM_API_PROPERTY_INFO *property_info_src);

static void CopyFilterParams(
        _out_ DUPM_API_FILTER_CONFIG_PARAMS *filter_params_dest,
        _in_ DUPM_API_FILTER_CONFIG_PARAMS *filter_params_src,
        _in_ UBYTE number_of_config);

static void FreeFilterParams(
    _in_out_ DUPM_API_FILTER_CONFIG_PARAMS *filter_params,
    _in_ UBYTE number_of_config);

static void FreeUserRatingInfo(_in_ DUPM_API_USER_RATING_INFO *user_rating_info);

static void FreeUserRatingPostInfo(_in_ DUPM_API_USER_RATING_POST_INFO *user_rating_info);

static void FreeProvisionInfo(_in_ DUPM_API_PROVISION_INFO_LIST *prov_info_list);

static void HandleUPMResponseEvent(_in_ void* payload);

static void HandleUPMPropertyChangeEvent(_in_ void* payload);

static void HandleProvisionInfoUpdate(
        _in_ DUPM_API_PROVISION_INFO_LIST *dupm_prov_info);

static void HandleCMDCRegionIDUpdate(_in_ UBYTE *cmdc_region_id);

static void HandleServerInfoUpdate(_in_ DUPM_API_SERVER_PROV_INFO *server_info);

static void PersistServerInfo(_in_ PROV_INFO_TYPE prov_info_type,
                _in_ PROVISION_INFORMATION *prov_info);

static void RegisterPropertyChangeListener(void);

static void MapDUPMProvisionTypeToCoreProvisionType(
        _in_ DUPM_API_SERVER_TYPE dupm_prov_info_type,
        _out_ PROV_INFO_TYPE *prov_info_type);

static void MapCoreProvisionTypeToOctType(_in_ PROV_INFO_TYPE prov_info_type,
                _out_ OCT_SERVER_TYPE *oct_server_type);

static DUPM_API_STATUS AddClientIDFilterParamsAndSendRequest(DUPM_API_PROPERTY_REQUEST *request_info,
                                             DUPM_API_HANDLE *request_handle);

static STATUS ExtractProvisionInfoFromUPMResponseData(_in_ PL_EVENT_UPM_RESPONSE_DATA *pl_response, 
                    _in_ DUPM_API_PROVISION_INFO_TYPE provision_info_type, 
                    _out_ void *provision_info);

static void UpdateHouseholdIDWithUPNPClient(UBYTE *hh_id);
#ifdef FEATURE_HOUSEHOLD_ID_FROM_UPM_SUPPORT
static void HandleHouseholdIdProvisionInfo(UBYTE *household_id);
#endif /* FEATURE_HOUSEHOLD_ID_FROM_UPM_SUPPORT */

/*************************** EXTERNAL FUNCTIONS *******************************/
DUPM_API_STATUS ENGAPIUPMSendPropertyRequest(
        _in_out_ DUPM_API_PROPERTY_REQUEST *request_info,
        _out_ DUPM_API_HANDLE *request_handle)
{
    DUPM_API_STATUS dupm_status = DUPM_API_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIUPMSendPropertyRequest"));

    if ((NULL != request_info) && (NULL != request_info->property_info) &&
        (NULL != request_handle))
    {
        if (request_info->property_info->type == DUPM_API_PROPERTY_USER_RATING_POST)
        {
            dupm_status = AddClientIDFilterParamsAndSendRequest(request_info,request_handle);

            if (dupm_status == DUPM_API_STATUS_NOT_OK )
            {
                EPGE_ERROR_DBG(("ENGAPIUPMSendPropertyRequest: Error in calling AddClientIDFilterParamsAndSendRequest"));
            }
        }
        else
        {
            dupm_status = DUPM_API_SendPropertyRequest(request_info,
                                          UPMResponseCallback, request_handle);

            if (dupm_status == DUPM_API_STATUS_NOT_OK )
            {
                EPGE_ERROR_DBG(("ENGAPIUPMSendPropertyRequest: Error in calling DUPM_API_SendPropertyRequest"));
            }
        }
        if (dupm_status == DUPM_API_STATUS_NOT_OK )
        {
            EPGE_ERROR_DBG(("ENGAPIUPMSendPropertyRequest: Error "));
        }
    }
    else
    {
       EPGE_ERROR_DBG(("ENGAPIUPMSendPropertyRequest: NULL input"));
    }
    EPGE_EXIT_DBG(("ENGAPIUPMSendPropertyRequest"));
    return dupm_status;
}

static DUPM_API_STATUS AddClientIDFilterParamsAndSendRequest(DUPM_API_PROPERTY_REQUEST *request_info,
                                             DUPM_API_HANDLE *request_handle)
{
   DUPM_API_STATUS dupm_status = DUPM_API_STATUS_NOT_OK;

   EPGE_ENTRY_DBG(("ENGAPIUPMSendPropertyRequest"));
   if ((NULL != request_info) && (NULL != request_info->property_info) &&
                                    (NULL != request_handle))
   {
       DUPM_API_FILTER_CONFIG_PARAMS *loc_filter_params;
       /*storing for later retrieval and free*/
       DUPM_API_FILTER_CONFIG_PARAMS *loc_src_filter_params = request_info->property_info->property_data.user_rating_post_info->filter_params;
       uint8_t num_of_src_filter = request_info->property_info->property_data.user_rating_post_info->number_of_config;
       uint8_t num_of_filter = num_of_src_filter;
       uint8_t client_id[CLIENT_ID_LENGTH];

       /*Adding one more filter for STB Id as passing as the client ID*/
       loc_filter_params = (DUPM_API_FILTER_CONFIG_PARAMS *)APIMalloc((num_of_filter + 1) * 
                             sizeof(DUPM_API_FILTER_CONFIG_PARAMS));

       request_info->property_info->property_data.user_rating_post_info->filter_params = loc_filter_params;

       /*copying the filter params filled by the application*/
       memcpy(request_info->property_info->property_data.user_rating_post_info->filter_params,loc_src_filter_params,
                                        num_of_filter * sizeof(DUPM_API_FILTER_CONFIG_PARAMS));

       request_info->property_info->property_data.user_rating_post_info->filter_params[num_of_filter].filter_type = DUPM_API_FILTER_TYPE_CLIENT_ID;

       if (APPBASE_GetClientId(client_id) == OK)
       {
           request_info->property_info->property_data.user_rating_post_info->filter_params[num_of_filter].config_info.value.p_char_value = client_id;
           request_info->property_info->property_data.user_rating_post_info->filter_params[num_of_filter].config_info.num_of_values = strlen ((char* )client_id);
       }
       request_info->property_info->property_data.user_rating_post_info->number_of_config++;

       dupm_status = DUPM_API_SendPropertyRequest(request_info,
                                          UPMResponseCallback, request_handle);

       EPGE_DBG(("ENGAPIUPMSendPropertyRequest: DUPM_API_SendPropertyRequest:"
                                 " status[%d] handle[%d]", dupm_status, *request_handle));

       request_info->property_info->property_data.user_rating_post_info->filter_params = loc_src_filter_params;
       request_info->property_info->property_data.user_rating_post_info->number_of_config = num_of_src_filter;

       APIFree(loc_filter_params);

   }

   return dupm_status;
}

void ENGAPIUPMRegisterResponseListener(_in_ DUPM_API_ResponseListenerCb handler)
{
    EPGE_ENTRY_DBG(("ENGAPIUPMRegisterResponseListener"));
    EPGE_DBG(("ENGAPIUPMRegisterResponseListener: handler[%x]", handler));
    f_notify_upm_response = handler;
    EPGE_EXIT_DBG(("ENGAPIUPMRegisterResponseListener"));
}

void ENGAPIUPMRegisterPropertyChangeHandler(
        _in_ DUPM_API_PropertyListenerCb handler)
{
    EPGE_ENTRY_DBG(("ENGAPIUPMRegisterPropertyChangeHandler"));
    EPGE_DBG(("ENGAPIUPMRegisterPropertyChangeHandler: handler[%x]", handler));

    f_notify_property_change = handler;

    EPGE_EXIT_DBG(("ENGAPIUPMRegisterPropertyChangeHandler"));
}

void ENGAPIUPMFreePropertyInfo(_in_out_ DUPM_API_PROPERTY_INFO *property_info,
        _in_ USHORT num_property)
{
    USHORT count = 0;

    EPGE_ENTRY_DBG(("ENGAPIUPMFreePropertyInfo"));
    EPGE_DBG(("ENGAPIUPMFreePropertyInfo: num_property[%d]", num_property));
    if (NULL == property_info)
    {
        EPGE_ERROR_DBG(("ENGAPIUPMFreePropertyInfo: NULL input"));
        return;
    }

    for (count = 0; count < num_property; count ++)
    {
        EPGE_DBG(("ENGAPIUPMFreePropertyInfo: type[%d]",
                property_info[count].type));
        switch (property_info[count].type)
        {
            case DUPM_API_PROPERTY_USER_RATING:
            {
                FreeUserRatingInfo(property_info[count].property_data.user_rating_info);
                property_info[count].property_data.user_rating_info = NULL;
            }
                break;
            case DUPM_API_PROPERTY_USER_RATING_POST:
            {
                FreeUserRatingPostInfo(property_info[count].property_data.user_rating_post_info);
                property_info[count].property_data.user_rating_post_info = NULL;
            }
                break;

            case DUPM_API_PROPERTY_PROVISIONING_INFO:
            {
                FreeProvisionInfo(property_info[count].property_data.provisioning_info_list);
                property_info[count].property_data.provisioning_info_list = NULL;
            }
                break;

            default:
                break;
        }
    }
    APIFree(property_info);
    EPGE_EXIT_DBG(("ENGAPIUPMFreePropertyInfo"));
}

/****************Functions Internal To AppEngine ******************************/
void UPM_Init(void)
{
    EPGE_DBG(("UPM_Init"));

    /* Registering for the property changes */
    RegisterPropertyChangeListener();
}

void UPM_SetServerInformation(void)
{
#if defined(FEATURE_NPVR_SUPPORT) || defined(FEATURE_VOD_CATALOGUE_ID_FROM_UPM_SUPPORT) || defined (FEATURE_HOUSEHOLD_ID_FROM_UPM_SUPPORT)
    STATUS status = ERROR;
    OCT_SERVER_INFO server_info = {{0}};
    PROVISION_INFORMATION prov_info = {{0}};
    OCT_SERVER_INFORMATION_EX server_info_ex = {{0,}};

    EPGE_DBG(("UPM_SetServerInformation"));

    prov_info.server_name_list_ex.oct_server_info_ex = &server_info_ex;
    prov_info.server_name_list_ex.size = 1;
    prov_info.server_name_list_ex.index = 0;

    /* Read UPM server info from NVRAM/from CLIENT and set to core */
    if ((OK == ENGAPIStorageGetOCTServerInfo(SERVER_TYPE_UPM, &server_info)) ||
        (OK == CLIENT_GetDefaultOCTServerInfo(SERVER_TYPE_UPM, &server_info)))
    {
        EPGE_DBG(("UPM_SetServerInformation: ServerName[%s] port[%s]",
                    server_info.serverName, server_info.portNumber));
        memcpy(prov_info.server_name_list_ex.oct_server_info_ex->server,
                (const UBYTE *)server_info.serverName,
                sizeof(server_info.serverName));
        memcpy(prov_info.server_name_list_ex.oct_server_info_ex->port,
                (const UBYTE *)server_info.portNumber,
                sizeof(server_info.portNumber));
        status = APISetProvisionInformation(UPM_SERVER_INFO, &prov_info);
        EPGE_DBG(("UPM_SetServerInformation: APISetProvisionInformation: "
                    "status[%d]", status));
    }
#endif /* FEATURE_NPVR_SUPPORT || FEATURE_VOD_CATALOGUE_ID_FROM_UPM_SUPPORT || FEATURE_HOUSEHOLD_ID_FROM_UPM_SUPPORT*/
}

void UPM_Handler(_in_ ULONG event, _in_ void* payload)
{
    EPGE_ENTRY_DBG(("UPM_Handler"));
    EPGE_DBG(("UPM_Handler: event[%lu] payload[%X]", event, payload));
    switch (event)
    {
        case AP_EV_MISC_UPM_RESPONSE_EVENT:
        {
            HandleUPMResponseEvent(payload);
        }
            break;

        case AP_EV_MISC_UPM_PROPERTY_CHANGE_EVENT:
        {
            HandleUPMPropertyChangeEvent(payload);
        }
            break;

        default:
            break;
    }
    EPGE_EXIT_DBG(("UPM_Handler"));
}

#ifdef FEATURE_CONTENT_USER_RATING
STATUS UPM_HandleCAStatusCardStatus(_in_ void* payload)
{
    STATUS ret_stat = ERROR;
    PL_CA_CARD_STATUS *card_stat = NULL;
    DUPM_API_PARAM_SMART_CARD_INFO sc_info ={0};
    DUPM_API_CLIENT_PARAM   client_param   ={0};
    DUPM_API_PARAM_DETAILS  param_details  ={0};

    if(NULL == payload)
    {
        EPGE_ERROR_DBG(("UPM_HandleCAStatusCardStatus: Null input"));
        return ret_stat;
    }

    card_stat = (PL_CA_CARD_STATUS *)payload;

    switch(card_stat->card_status)
    {
        case CA_CARD_REMOVED:
        {
            sc_info.smart_card_status    = DUPM_API_CA_CARD_STAT_REMOVED;
            param_details.pstCardInfo    = &sc_info;
            client_param.punParamDetails = &param_details;
            client_param.enParamType     = DUPM_API_PARAM_TYPE_SMARD_CARD_INFO;

            if(DUPM_API_STATUS_OK ==
                    DUPM_API_SetCLientParameters(&client_param))
            {
                ret_stat = OK;
            }
        }
            break; /* CA_CARD_REMOVED */
        default:
        {
        }
            break;
    }

    return ret_stat;
}

STATUS UPM_HandleCAStatusCardConfigEx(_in_ void* payload)
{
    STATUS ret_stat = ERROR;
    PL_CA_CARD_CONFIG_EX *card_config_ex = NULL;
    DUPM_API_PARAM_SMART_CARD_INFO sc_info ={0};
    DUPM_API_CLIENT_PARAM   client_param   ={0};
    DUPM_API_PARAM_DETAILS  param_details  ={0};

    if(NULL == payload)
    {
        EPGE_ERROR_DBG(("UPM_HandleCAStatusCardConfigEx: Null input"));
        return ret_stat;
    }

    card_config_ex = (PL_CA_CARD_CONFIG_EX*)payload;

    sc_info.smart_card_id       = \
                      card_config_ex->card_config.card_config_type1.card_id;

    sc_info.card_id_check_digit = \
          card_config_ex->card_config.card_config_type1.card_id_check_digit;

    sc_info.smart_card_status = DUPM_API_CA_CARD_STAT_CONFIGURED;

    param_details.pstCardInfo    = &sc_info;

    client_param.enParamType     = DUPM_API_PARAM_TYPE_SMARD_CARD_INFO;
    client_param.punParamDetails = &param_details;

    if(DUPM_API_STATUS_OK == DUPM_API_SetCLientParameters(&client_param))
    {
        ret_stat = OK;
    }

    return ret_stat;
}
#endif

/*************************** INTERNAL FUNCTIONS *******************************/
static void UPMResponseCallback(_in_ DUPM_API_RESPONSE_EVENT *response_event)
{
    STATUS status = ERROR;
    DUPM_API_RESPONSE_EVENT *response_info = NULL;
    PL_EVENT_UPM_RESPONSE_DATA payload = {0};
    USHORT property_size = 0;

    EPGE_ENTRY_DBG(("UPMResponseCallback"));
    EPGE_DBG(("UPMResponseCallback: received"));
    if ((NULL == response_event) || (NULL == response_event->property_response))
    {
        EPGE_ERROR_DBG(("UPMResponseCallback: NULL response"));
        return;
    }

    EPGE_DBG(("UPMResponseCallback: request_handle[%d] status[%d] num prop[%d] "
            "request_type[%d] property_type[%d] prop_status[%d]",
            response_event->request_handle, response_event->status,
            response_event->num_property, response_event->operation_type,
            response_event->property_response->type,
            response_event->property_response->prop_status));

    response_info = (DUPM_API_RESPONSE_EVENT *)APIMalloc(
                            sizeof(DUPM_API_RESPONSE_EVENT));
    if (NULL != response_info)
    {
        property_size = response_event->num_property *
                            sizeof(DUPM_API_PROPERTY_INFO);
        response_info->status = response_event->status;
        response_info->request_handle = response_event->request_handle;
        response_info->num_property = response_event->num_property;
        response_info->operation_type = response_event->operation_type;
        response_info->property_response =
                        (DUPM_API_PROPERTY_INFO *)APIMalloc(property_size);
        if (NULL != response_info->property_response)
        {
            /* Initialize with default */
            memset(response_info->property_response, 0x00, property_size);
            status = CopyPropertyInfo(response_info->property_response,
                        response_event->property_response,
                        response_event->num_property);
        }
        else
        {
            EPGE_ERROR_DBG(("UPMResponseCallback: Failed to allocate"));
        }
    }

    payload.response_info = response_info;
    APISendSelfEvent(AP_EV_MISC_UPM_RESPONSE_EVENT,
            (void *)&payload, sizeof(PL_EVENT_UPM_RESPONSE_DATA));
    EPGE_EXIT_DBG(("UPMResponseCallback"));
}

static void UPMPropertyChangeCallback(_in_ DUPM_API_PROPERTY_INFO *property)
{
    STATUS status = ERROR;
    PL_EVENT_UPM_PROPERTY_CHANGE_DATA payload = {0};

    EPGE_ENTRY_DBG(("UPMPropertyChangeCallback"));
    EPGE_DBG(("UPMPropertyChangeCallback"));
    if (NULL == property)
    {
        EPGE_ERROR_DBG(("UPMPropertyChangeCallback: NULL data"));
        return;
    }

    payload.property_info = (DUPM_API_PROPERTY_INFO *)
                                APIMalloc(sizeof(DUPM_API_PROPERTY_INFO));

    memset((void*)payload.property_info, 0, sizeof(DUPM_API_PROPERTY_INFO));

    if (NULL != payload.property_info)
    {
        status = CopyPropertyInfo(payload.property_info,
                    property, UPM_SINGLE_PROPERTY);
        if (OK == status)
        {
            status = APISendSelfEvent(AP_EV_MISC_UPM_PROPERTY_CHANGE_EVENT,
                (void *)&payload, sizeof(PL_EVENT_UPM_PROPERTY_CHANGE_DATA));
            EPGE_DBG(("UPMPropertyChangeCallback: Self notify status[%d]", status));
        }

        if (OK != status)
        {
            ENGAPIUPMFreePropertyInfo(payload.property_info, UPM_SINGLE_PROPERTY);
        }
    }
    EPGE_EXIT_DBG(("UPMPropertyChangeCallback"));
}

/* Functions to allocate and copy the response data */
static STATUS CopyPropertyInfo(_out_ DUPM_API_PROPERTY_INFO *property_info_dest,
    _in_ DUPM_API_PROPERTY_INFO *property_info_src, _in_ USHORT num_property)
{
    STATUS status = OK;
    USHORT count = 0;

    EPGE_DBG(("CopyPropertyInfo"));
    for (count = 0; count < num_property; count ++)
    {
        property_info_dest[count].type = property_info_src[count].type;
        property_info_dest[count].prop_status = property_info_src[count].prop_status;

        if (property_info_dest[count].prop_status == DUPM_API_PROPERTY_STATUS_OK)
        {
            switch (property_info_src[count].type)
            {
                case DUPM_API_PROPERTY_USER_RATING:
                {
                    status = CopyUserRatingInfo(&property_info_dest[count],
                                    &property_info_src[count]);
                }
                    break;

                case DUPM_API_PROPERTY_USER_RATING_POST:
                {
                    status = CopyUserRatingPostInfo(&property_info_dest[count],
                                    &property_info_src[count]);
                }
                    break;

                case DUPM_API_PROPERTY_PROVISIONING_INFO:
                {
                    status = CopyProvisioningInfo(&property_info_dest[count],
                                    &property_info_src[count]);
                }
                    break;

                default:
                    break;
            }
        }
    }
    return status;
}

static STATUS CopyUserRatingInfo(
        _out_ DUPM_API_PROPERTY_INFO *property_info_dest,
        _in_ DUPM_API_PROPERTY_INFO *property_info_src)
{
    DUPM_API_USER_RATING_INFO *rating_info_dest = NULL;
    DUPM_API_USER_RATING_INFO *rating_info_src = NULL;
    USHORT filter_length = 0;

    EPGE_DBG(("CopyUserRatingInfo: Copying USER RATING info"));
    if (NULL == property_info_src->property_data.user_rating_info)
    {
        EPGE_ERROR_DBG(("CopyUserRatingInfo: Null input"));
        return ERROR;
    }
    property_info_dest->property_data.user_rating_info =
        (DUPM_API_USER_RATING_INFO *)APIMalloc(
            sizeof(DUPM_API_USER_RATING_INFO));
    if (NULL == property_info_dest->property_data.user_rating_info)
    {
        EPGE_ERROR_DBG(("CopyUserRatingInfo: Failed to allocate"));
        return ERROR;
    }

    memset(property_info_dest->property_data.user_rating_info,
            0x00, sizeof(DUPM_API_USER_RATING_INFO));
    rating_info_src = property_info_src->property_data.user_rating_info;
    rating_info_dest = property_info_dest->property_data.user_rating_info;
    if (NULL != rating_info_src->filter_params)
    {
        EPGE_DBG(("CopyUserRatingInfo: Copying USER RATING: filter info"));
        filter_length = rating_info_src->number_of_config *
                            sizeof(DUPM_API_FILTER_CONFIG_PARAMS);
        rating_info_dest->filter_params =
            (DUPM_API_FILTER_CONFIG_PARAMS *)APIMalloc(filter_length);
        if (NULL == rating_info_dest->filter_params)
        {
            EPGE_ERROR_DBG(("CopyUserRatingInfo: Failed to allocate"));
            return ERROR;
        }
        memset(rating_info_dest->filter_params, 0x00, filter_length);
        CopyFilterParams(rating_info_dest->filter_params,
            rating_info_src->filter_params, rating_info_src->number_of_config);
    }
    rating_info_dest->number_of_config = rating_info_src->number_of_config;
    rating_info_dest->rating_value = rating_info_src->rating_value;
    return OK;
}

static STATUS CopyUserRatingPostInfo(
        _out_ DUPM_API_PROPERTY_INFO *property_info_dest,
        _in_ DUPM_API_PROPERTY_INFO *property_info_src)
{
    DUPM_API_USER_RATING_POST_INFO *rating_info_dest = NULL;
    DUPM_API_USER_RATING_POST_INFO *rating_info_src = NULL;
    USHORT filter_length = 0;

    EPGE_DBG(("CopyUserRatingPostInfo: Copying USER RATING info"));
    if (NULL == property_info_src->property_data.user_rating_post_info)
    {
        EPGE_ERROR_DBG(("CopyUserRatingPostInfo: Null input"));
        return ERROR;
    }
    property_info_dest->property_data.user_rating_post_info =
        (DUPM_API_USER_RATING_POST_INFO *)APIMalloc(
            sizeof(DUPM_API_USER_RATING_POST_INFO));

    if (NULL == property_info_dest->property_data.user_rating_post_info)
    {
        EPGE_ERROR_DBG(("CopyUserRatingPostInfo: Failed to allocate"));
        return ERROR;
    }

    memset(property_info_dest->property_data.user_rating_post_info,
            0x00, sizeof(DUPM_API_USER_RATING_POST_INFO));
    rating_info_src = property_info_src->property_data.user_rating_post_info;
    rating_info_dest = property_info_dest->property_data.user_rating_post_info;
    if (NULL != rating_info_src->filter_params)
    {
        EPGE_DBG(("CopyUserRatingPostInfo: Copying USER RATING: filter info"));
        filter_length = rating_info_src->number_of_config *
                            sizeof(DUPM_API_FILTER_CONFIG_PARAMS);
        rating_info_dest->filter_params =
            (DUPM_API_FILTER_CONFIG_PARAMS *)APIMalloc(filter_length);
        if (NULL == rating_info_dest->filter_params)
        {
            EPGE_ERROR_DBG(("CopyUserRatingPostInfo: Failed to allocate"));
            return ERROR;
        }

        memset(rating_info_dest->filter_params, 0x00, filter_length);
        CopyFilterParams(rating_info_dest->filter_params,
            rating_info_src->filter_params, rating_info_src->number_of_config);
    }
    rating_info_dest->number_of_config = rating_info_src->number_of_config;
    return OK;
}

static STATUS CopyProvisioningInfo(
        _out_ DUPM_API_PROPERTY_INFO *property_info_dest,
        _in_ DUPM_API_PROPERTY_INFO *property_info_src)
{
    DUPM_API_PROVISION_INFO_LIST *prov_info_src = NULL;
    DUPM_API_PROVISION_INFO_LIST *prov_info_dest = NULL;
    USHORT count = 0;
    UBYTE no_of_servers = 0;
    UBYTE no_of_enabled_services = 0;

    EPGE_DBG(("CopyProvisioningInfo"));
    if (NULL == property_info_src->property_data.provisioning_info_list)
    {
        EPGE_ERROR_DBG(("CopyProvisioningInfo: Null data"));
        return ERROR;
    }

    property_info_dest->property_data.provisioning_info_list =
        (DUPM_API_PROVISION_INFO_LIST *)APIMalloc(sizeof(DUPM_API_PROVISION_INFO_LIST));
    if (NULL == property_info_dest->property_data.provisioning_info_list)
    {
        EPGE_ERROR_DBG(("CopyProvisioningInfo: Failed to allocate"));
        return ERROR;
    }
    prov_info_src = property_info_src->property_data.provisioning_info_list;
    prov_info_dest = property_info_dest->property_data.provisioning_info_list;

    EPGE_DBG(("CopyProvisioningInfo: num_prov_info[%d]",
        prov_info_src->num_of_prov_info));

    prov_info_dest->prov_info = (DUPM_API_PROVISION_INFO *)APIMalloc(
        sizeof(DUPM_API_PROVISION_INFO) * prov_info_src->num_of_prov_info);
    if (NULL == prov_info_dest->prov_info)
    {
        EPGE_ERROR_DBG(("CopyProvisioningInfo: Failed to allocate"));
        return ERROR;
    }

    prov_info_dest->num_of_prov_info = prov_info_src->num_of_prov_info;
    for (count = 0; count < prov_info_src->num_of_prov_info; count ++)
    {
        prov_info_dest->prov_info[count].provision_info_type =
            prov_info_src->prov_info[count].provision_info_type;
        EPGE_DBG(("CopyProvisioningInfo: index[%d] prov_info_type[%d]",
                count, prov_info_src->prov_info[count].provision_info_type));

        switch (prov_info_src->prov_info[count].provision_info_type)
        {
            case DUPM_API_PROVISION_INFO_TYPE_SERVER:
            {
                no_of_servers = prov_info_src->prov_info[count].info.server_info.no_of_prov_servers;
                EPGE_DBG(("CopyProvisioningInfo: no_of_servers[%d]", no_of_servers));

                prov_info_dest->prov_info[count].info.server_info.no_of_prov_servers = no_of_servers;

                prov_info_dest->prov_info[count].info.server_info.server_info =
                    (DUPM_API_SERVER_INFO *)APIMalloc(sizeof(DUPM_API_SERVER_INFO) * no_of_servers);
                if (prov_info_dest->prov_info[count].info.server_info.server_info != NULL)
                {
                    memcpy(prov_info_dest->prov_info[count].info.server_info.server_info,
                        prov_info_src->prov_info[count].info.server_info.server_info,
                        sizeof(DUPM_API_SERVER_INFO) * no_of_servers);
                }
            }
                break;
            case DUPM_API_PROVISION_INFO_TYPE_ENABLED_SERVICES:
            {
                no_of_enabled_services = prov_info_src->prov_info[count].info.enabled_services_info.num_of_enabled_services;
                EPGE_DBG(("CopyProvisioningInfo: no_of_enabled_services[%d]", no_of_enabled_services));

                prov_info_dest->prov_info[count].info.enabled_services_info.num_of_enabled_services = no_of_enabled_services;

                prov_info_dest->prov_info[count].info.enabled_services_info.enabled_services =
                    (DUPM_API_ENABLED_SERVICE *)APIMalloc(sizeof(DUPM_API_ENABLED_SERVICE) * no_of_enabled_services);
                if (prov_info_dest->prov_info[count].info.enabled_services_info.enabled_services != NULL)
                {
                    memcpy(prov_info_dest->prov_info[count].info.enabled_services_info.enabled_services,
                        prov_info_src->prov_info[count].info.enabled_services_info.enabled_services,
                        sizeof(DUPM_API_ENABLED_SERVICE) * no_of_enabled_services);
                }
            }
                break;
            case DUPM_API_PROVISION_INFO_TYPE_HOUSEHOLD_ID:
            {
                EPGE_DBG(("CopyProvisioningInfo: house_hold_id[%s]",
                    prov_info_src->prov_info[count].info.household_id));

                APIStrCpy(prov_info_dest->prov_info[count].info.household_id,
                        prov_info_src->prov_info[count].info.household_id);
            }
                break;

            case DUPM_API_PROVISION_INFO_TYPE_VOD_CATALOGUE_ID:
            {
                EPGE_DBG(("CopyProvisioningInfo: vod_catalogue_id[%s]",
                        prov_info_src->prov_info[count].info.vod_catalogue_id));

                APIStrCpy(prov_info_dest->prov_info[count].info.vod_catalogue_id,
                        prov_info_src->prov_info[count].info.vod_catalogue_id);
            }
            break;

            case DUPM_API_PROVISION_INFO_TYPE_CMDC_REGION_ID:
            {
                EPGE_DBG(("CopyProvisioningInfo: cmdc_region_id[%s]",
                        prov_info_src->prov_info[count].info.cmdc_region_id));

                APIStrCpy(prov_info_dest->prov_info[count].info.cmdc_region_id,
                        prov_info_src->prov_info[count].info.cmdc_region_id);
            }
            break;

            default:
                break;
        }
    }
    return OK;
}

static void CopyFilterParams(
        _out_ DUPM_API_FILTER_CONFIG_PARAMS *filter_params_dest,
        _in_ DUPM_API_FILTER_CONFIG_PARAMS *filter_params_src,
        _in_ UBYTE number_of_config)
{
    USHORT str_len = 0;
    UBYTE count = 0;

    for (count = 0; count < number_of_config; count ++)
    {
        filter_params_dest[count].filter_type =
                filter_params_src[count].filter_type;
        filter_params_dest[count].config_info.num_of_values =
                filter_params_src[count].config_info.num_of_values;

        switch (filter_params_src[count].filter_type)
        {
            case DUPM_API_FILTER_TYPE_CONTENT_IDENTIFIER:
            case DUPM_API_FILTER_TYPE_CLIENT_ID:
            {
                if (NULL != filter_params_src[count].config_info.value.p_char_value)
                {
                    APIStrLen(filter_params_src[count].config_info.value.p_char_value,
                        &str_len);
                    filter_params_dest[count].config_info.value.p_char_value = APIMalloc(str_len);
                    if (NULL != filter_params_dest[count].config_info.value.p_char_value)
                    {
                        memcpy(filter_params_dest[count].config_info.value.p_char_value,
                            filter_params_src[count].config_info.value.p_char_value,
                            str_len);
                    }
                }
            }
                break;

            case DUPM_API_FILTER_TYPE_PROFILE_ID:
            case DUPM_API_FILTER_TYPE_PANEL_ID:
            case DUPM_API_FILTER_TYPE_STAR_RATING_VALUE:
            case DUPM_API_FILTER_TYPE_LIKE_OR_DISLIKE_BOOLEAN:
            {
                if (NULL != filter_params_src[count].config_info.value.p_uint_value)
                {
                    filter_params_dest[count].config_info.value.p_uint_value = APIMalloc(sizeof(uint32_t));
                    if (NULL != filter_params_dest[count].config_info.value.p_uint_value)
                    {
                        memcpy(filter_params_dest[count].config_info.value.p_uint_value,
                            filter_params_src[count].config_info.value.p_uint_value,
                            sizeof(uint32_t));
                    }
                }
            }
                break;

            default:
            {
                EPGE_ERROR_DBG(("Invalid filter type set"));
            }
                break;
        }
    }
}

static void FreeFilterParams(
        _in_out_ DUPM_API_FILTER_CONFIG_PARAMS *filter_params,
        _in_ UBYTE number_of_config)
{
    UBYTE count = 0;

    for (count = 0; count < number_of_config; count ++)
    {
        switch (filter_params[count].filter_type)
        {
            case DUPM_API_FILTER_TYPE_CONTENT_IDENTIFIER:
            case DUPM_API_FILTER_TYPE_CLIENT_ID:
            {
                if (NULL != filter_params[count].config_info.value.p_char_value)
                {
                    APIFree(filter_params[count].config_info.value.p_char_value);
                    filter_params[count].config_info.value.p_char_value = NULL;
                }
            }
                break;

            case DUPM_API_FILTER_TYPE_PROFILE_ID:
            case DUPM_API_FILTER_TYPE_PANEL_ID:
            case DUPM_API_FILTER_TYPE_STAR_RATING_VALUE:
            case DUPM_API_FILTER_TYPE_LIKE_OR_DISLIKE_BOOLEAN:
            {
                if (NULL != filter_params[count].config_info.value.p_uint_value)
                {
                    APIFree(filter_params[count].config_info.value.p_uint_value);
                    filter_params[count].config_info.value.p_uint_value = NULL;
                }
            }
                break;

            default:
            {
                EPGE_ERROR_DBG(("Invalid filter type set"));
            }
                break;
        }
    }
    APIFree(filter_params);
}

static void FreeUserRatingInfo(_in_ DUPM_API_USER_RATING_INFO *user_rating_info)
{
    if (NULL != user_rating_info)
    {
        EPGE_DBG(("FreeUserRatingInfo: Free memory for USER RATING"));
        if (NULL != user_rating_info->filter_params)
        {
            FreeFilterParams(
                user_rating_info->filter_params,
                    user_rating_info->number_of_config);
            user_rating_info->filter_params = NULL;
        }
        APIFree(user_rating_info);
    }
}

static void FreeUserRatingPostInfo(_in_ DUPM_API_USER_RATING_POST_INFO *user_rating_post_info)
{
    if (NULL != user_rating_post_info)
    {
        EPGE_DBG(("FreeUserRatingPostInfo: Free memory for USER RATING"));
        if (NULL != user_rating_post_info->filter_params)
        {
            FreeFilterParams(
                user_rating_post_info->filter_params,
                    user_rating_post_info->number_of_config);
            user_rating_post_info->filter_params = NULL;
        }
        APIFree(user_rating_post_info);
    }
}

static void FreeProvisionInfo(_in_ DUPM_API_PROVISION_INFO_LIST *prov_info_list)
{
    if (NULL != prov_info_list)
    {
        if (NULL != prov_info_list->prov_info)
        {
            switch (prov_info_list->prov_info->provision_info_type)
            {
                case DUPM_API_PROVISION_INFO_TYPE_SERVER:
                {
                    if (NULL != prov_info_list->prov_info->info.server_info.server_info)
                    {
                        APIFree(prov_info_list->prov_info->info.server_info.server_info);
                        prov_info_list->prov_info->info.server_info.server_info = NULL;
                    }
                }
                    break;
                case DUPM_API_PROVISION_INFO_TYPE_ENABLED_SERVICES:
                {
                    if (NULL != prov_info_list->prov_info->info.enabled_services_info.enabled_services)
                    {
                        APIFree(prov_info_list->prov_info->info.enabled_services_info.enabled_services);
                        prov_info_list->prov_info->info.enabled_services_info.enabled_services = NULL;
                    }
                }
                    break;
                case DUPM_API_PROVISION_INFO_TYPE_HOUSEHOLD_ID:
                {
                    /* Nothing to be freed */
                }
                default:
                    break;
            }
            APIFree(prov_info_list->prov_info);
            prov_info_list->prov_info = NULL;
        }
        APIFree(prov_info_list);
    }
}

static void HandleUPMResponseEvent(_in_ void* payload)
{
    PL_EVENT_UPM_RESPONSE_DATA *pl_response = (PL_EVENT_UPM_RESPONSE_DATA *)payload;
#ifdef FEATURE_HOUSEHOLD_ID_FROM_UPM_SUPPORT
    UBYTE household_id[DUPM_MAX_HOUSEHOLD_ID_LEN];
#endif /*FEATURE_HOUSEHOLD_ID_FROM_UPM_SUPPORT*/

    if ((NULL == pl_response) || (NULL == pl_response->response_info))
    {
        EPGE_ERROR_DBG(("HandleUPMResponseEvent: Null payload data"));
        return;
    }

    EPGE_DBG(("HandleUPMResponseEvent"));

#ifdef FEATURE_HOUSEHOLD_ID_FROM_UPM_SUPPORT
    /*Persist house hold ID */
    if (OK == ExtractProvisionInfoFromUPMResponseData(pl_response, DUPM_API_PROVISION_INFO_TYPE_HOUSEHOLD_ID, household_id))
    {
        HandleHouseholdIdProvisionInfo(household_id);
    }
#endif /* FEATURE_HOUSEHOLD_ID_FROM_UPM_SUPPORT */

    /* Notify if listener is registered */
    if (NULL != f_notify_upm_response)
    {
        f_notify_upm_response(pl_response->response_info);
        EPGE_DBG(("HandleUPMResponseEvent: Notified response data"));
    }
    else
    {
        /* Free the allocated memory when listener is not registered */
        if (NULL != pl_response->response_info->property_response)
        {
            ENGAPIUPMFreePropertyInfo(
                pl_response->response_info->property_response,
                pl_response->response_info->num_property);
        }
        APIFree(pl_response->response_info);
    }
}

static void HandleUPMPropertyChangeEvent(_in_ void* payload)
{
    PL_EVENT_UPM_PROPERTY_CHANGE_DATA *pl_property_change =
                        (PL_EVENT_UPM_PROPERTY_CHANGE_DATA *)payload;
    if ((NULL == pl_property_change)
        || (NULL == pl_property_change->property_info))
    {
        EPGE_ERROR_DBG(("HandleUPMPropertyChangeEvent: Null payload data"));
        return;
    }

    EPGE_DBG(("HandleUPMPropertyChangeEvent: property_type[%d]",
                pl_property_change->property_info->type));

    /* Setting the server info change to CORE */
    if (DUPM_API_PROPERTY_PROVISIONING_INFO == pl_property_change->property_info->type)
    {
        HandleProvisionInfoUpdate(
            pl_property_change->property_info->property_data.provisioning_info_list);
    }

    if (NULL != f_notify_property_change)
    {
        f_notify_property_change(pl_property_change->property_info);
        EPGE_DBG(("HandleUPMPropertyChangeEvent: Notified property change data"));
    }
    else
    {
        /* Free the allocated memory when listener is not registered */
        ENGAPIUPMFreePropertyInfo(pl_property_change->property_info,
            UPM_SINGLE_PROPERTY);
    }
}

static void HandleProvisionInfoUpdate(
        _in_ DUPM_API_PROVISION_INFO_LIST *dupm_prov_info)
{
    USHORT count = 0;

    if ((NULL == dupm_prov_info) || (NULL == dupm_prov_info->prov_info))
    {
        EPGE_ERROR_DBG(("HandleProvisionInfoUpdate: Null input"));
        return;
    }
    EPGE_DBG(("HandleProvisionInfoUpdate: num_provision_info[%d]",
                dupm_prov_info->num_of_prov_info));
    for (count = 0; count < dupm_prov_info->num_of_prov_info; count ++)
    {
        if (DUPM_API_PROVISION_INFO_TYPE_SERVER == dupm_prov_info->prov_info[count].provision_info_type)
        {
            HandleServerInfoUpdate(
                &(dupm_prov_info->prov_info[count].info.server_info));
        }
        else if (DUPM_API_PROVISION_INFO_TYPE_CMDC_REGION_ID == dupm_prov_info->prov_info[count].provision_info_type)
        {
            HandleCMDCRegionIDUpdate(&(dupm_prov_info->prov_info[count].info.cmdc_region_id[0]));
        }
#ifdef FEATURE_HOUSEHOLD_ID_FROM_UPM_SUPPORT
        else if (DUPM_API_PROVISION_INFO_TYPE_HOUSEHOLD_ID == dupm_prov_info->prov_info[count].provision_info_type)
        {
            /*persist House Hold ID */
            HandleHouseholdIdProvisionInfo(dupm_prov_info->prov_info[count].info.household_id);
        }
#endif /* FEATURE_HOUSEHOLD_ID_FROM_UPM_SUPPORT */
    }
}

/* HandleCMDCRegionIDUpdate will be called whenever there is a change in the CMDC Region ID
    signaled by UPM.  For Network Live Pause requirement, this CMDC region Id will be used as a
    bouquet ID for querying the CMDC  server for a list of all services (QAM + OTT Linear).
*/
static void HandleCMDCRegionIDUpdate(_in_ UBYTE *cmdc_region_id)
{
    ULONG  new_bouquet_id = INVALID_BOUQUET_ID;
    STATUS status = ERROR;

    /* The CMDC region ID will be used as the bouquet ID when querying the CMDC
       server for a list of all the services. */
    status = APPBASE_Atoi(cmdc_region_id, &new_bouquet_id);
    if (OK == status)
    {
        status = VIDEOGUARD_EnableIPBouquetFromUPM(new_bouquet_id);
    }
    else
    {
        EPGE_ERROR_DBG(("HandleCMDCRegionIDUpdate: Failed to get the bouquet ID"));
    }
}

static void HandleServerInfoUpdate(_in_ DUPM_API_SERVER_PROV_INFO *server_info)
{
    STATUS status = ERROR;
    PROV_INFO_TYPE prov_info_type = UNKNOWN_PROV_INFO;
    PROVISION_INFORMATION prov_info = {{0}};
    OCT_SERVER_INFORMATION_EX server_info_ex = {{0,}};
    USHORT count = 0;

    if ((NULL == server_info) || (NULL == server_info->server_info))
    {
        EPGE_ERROR_DBG(("HandleServerInfoUpdate: Null input"));
        return;
    }
    EPGE_DBG(("HandleServerInfoUpdate: num_server_info[%d]",
                server_info->no_of_prov_servers));

    prov_info.server_name_list_ex.oct_server_info_ex = &server_info_ex;
    prov_info.server_name_list_ex.size = 1;
    prov_info.server_name_list_ex.index = 0;

    for (count = 0; count < server_info->no_of_prov_servers; count ++)
    {
        MapDUPMProvisionTypeToCoreProvisionType(
            server_info->server_info[count].server_type, &prov_info_type);
        if (UNKNOWN_PROV_INFO != prov_info_type)
        {
            status = APIGetProvisionInformation(prov_info_type, &prov_info);
            EPGE_DBG(("HandleServerInfoUpdate: APIGetProvisionInformation: "
                "status[%d] type[%d]", status, prov_info_type));
            if (OK == status)
            {
                status = APISetProvisionInformation(prov_info_type, &prov_info);
                EPGE_DBG(("HandleServerInfoUpdate: APISetProvisionInformation: "
                        "status[%d]", status));
                if (OK == status)
                {
                   PersistServerInfo(prov_info_type, &prov_info);
                }
            }
        }
    }
}

static void PersistServerInfo(_in_ PROV_INFO_TYPE prov_info_type,
                _in_ PROVISION_INFORMATION *prov_info)
{
    STATUS status = ERROR;
    NVRAM_OCT_SERVER_INFO server_info = {0};
    OCT_SERVER_TYPE *client_oct_servers = NULL;
    OCT_SERVER_TYPE oct_server_type = SERVER_TYPE_INVALID;
    USHORT loop_index = 0;
    USHORT max_oct_server_info = EPGE_NV_MAX_NUMBER_OF_OCT_SERVER_INFO;

    if (OK == CLIENT_GetOCTServerClientOrder((void **)&client_oct_servers))
    {
        MapCoreProvisionTypeToOctType(prov_info_type, &oct_server_type);
        EPGE_DBG(("PersistServerInfo: MapCoreProvisionTypeToOctType: "
                "oct_server_type[%d]", oct_server_type));

        if (SERVER_TYPE_INVALID != oct_server_type)
        {
            for (loop_index = 0; loop_index < max_oct_server_info; loop_index ++)
            {
                if (oct_server_type == client_oct_servers[loop_index])
                {
                    memcpy(server_info.server_address,
                		prov_info->server_name_list_ex.oct_server_info_ex->server,
                		sizeof(server_info.server_address));
                	memcpy(server_info.port_number,
                		prov_info->server_name_list_ex.oct_server_info_ex->port,
                		sizeof(server_info.port_number));

                	status = STORAGE_PutOCTServerInfo(&server_info, loop_index);
                	EPGE_DBG(("PersistServerInfo: STORAGE_PutOCTServerInfo: "
                	    "status[%d] loop_index[%d]", status, loop_index));
                	break;
                }
            }
        }
    }
}

static void RegisterPropertyChangeListener(void)
{
/* Registering for the property changes */
#if defined(FEATURE_NPVR_SUPPORT) || defined(FEATURE_VOD_CATALOGUE_ID_FROM_UPM_SUPPORT) || defined(FEATURE_HOUSEHOLD_ID_FROM_UPM_SUPPORT)
    DUPM_API_STATUS dupm_status = DUPM_API_STATUS_NOT_OK;
    DUPM_API_PROPERTY property_list[] = {DUPM_API_PROPERTY_PROVISIONING_INFO};

    /* Register property change listener with DUPM */
    dupm_status = DUPM_API_RegisterPropertyUpdateListener(
            (sizeof(property_list)/sizeof(property_list[0])),
            property_list, UPMPropertyChangeCallback);
    EPGE_DBG(("RegisterPropertyChangeListener: "
        "DUPM_API_RegisterPropertyUpdateListener: dupm_status[%d]", dupm_status));
#endif /* FEATURE_NPVR_SUPPORT || FEATURE_VOD_CATALOGUE_ID_FROM_UPM_SUPPORT || FEATURE_HOUSEHOLD_ID_FROM_UPM_SUPPORT*/
}

static void MapDUPMProvisionTypeToCoreProvisionType(
        _in_ DUPM_API_SERVER_TYPE dupm_prov_info_type,
        _out_ PROV_INFO_TYPE *prov_info_type)
{
    switch (dupm_prov_info_type)
    {
        case DUPM_API_SERVER_TYPE_CMDC:
        {
            *prov_info_type = CMDC_SERVER_INFO;
        }
            break;

        case DUPM_API_SERVER_TYPE_UPM:
        {
            *prov_info_type = UPM_SERVER_INFO;
        }
            break;

        case DUPM_API_SERVER_TYPE_PPS:
        {
            *prov_info_type = PPS_SERVER_INFO;
        }
            break;

        case DUPM_API_SERVER_TYPE_PRM:
        {
            *prov_info_type = PRM_SERVER_INFO;
        }
            break;

        default:
        {
            *prov_info_type = UNKNOWN_PROV_INFO;
        }
            break;
    }
    EPGE_DBG(("MapDUPMProvisionTypeToCoreProvisionType: DUPM type[%d] "
        "CORE type[%d]", dupm_prov_info_type, *prov_info_type));
}

static void MapCoreProvisionTypeToOctType(_in_ PROV_INFO_TYPE prov_info_type,
                _out_ OCT_SERVER_TYPE *oct_server_type)
{
    switch (prov_info_type)
    {
        case CMDC_SERVER_INFO:
        {
            *oct_server_type = SERVER_TYPE_CMDC;
        }
            break;
        case UPM_SERVER_INFO:
        {
            *oct_server_type = SERVER_TYPE_UPM;
        }
            break;
        default:
            break;
    }
    EPGE_DBG(("MapCoreProvisionTypeToOctType: CORE type[%d] OCT type[%d]",
        prov_info_type, *oct_server_type));
}

static STATUS ExtractProvisionInfoFromUPMResponseData(_in_ PL_EVENT_UPM_RESPONSE_DATA *pl_response, 
                    _in_ DUPM_API_PROVISION_INFO_TYPE provision_info_type, 
                    _out_ void *provision_info)
{
    STATUS status = ERROR;
    DUPM_API_PROPERTY_INFO *property_info = NULL;
    DUPM_API_PROVISION_INFO_LIST *dupm_prov_info_list = NULL;
    ULONG num_prop = 0;
    ULONG count = 0;
    ULONG num_of_prov_info = 0;

    EPGE_DBG(("ExtractProvisionInfoFromUPMResponseData: provision_info_type = %d",provision_info_type));
    if (DUPM_API_STATUS_OK ==  pl_response->response_info->status)
    {
        property_info = pl_response->response_info->property_response;
        num_prop = pl_response->response_info->num_property;

        for (count = 0; count < num_prop; count++, property_info++)
        {
            if (property_info->type != DUPM_API_PROPERTY_PROVISIONING_INFO)
            {
                continue;
            }

            if (!(property_info->prop_status == DUPM_API_PROPERTY_STATUS_OK || 
                property_info->prop_status == DUPM_API_PROPERTY_STATUS_PARTIAL))
            {
                break;
            }

            dupm_prov_info_list = property_info->property_data.provisioning_info_list;

            for(num_of_prov_info = 0; 
                num_of_prov_info < dupm_prov_info_list->num_of_prov_info;
                num_of_prov_info++)
            {
                if (provision_info_type == dupm_prov_info_list->prov_info[num_of_prov_info].provision_info_type)
                {
                    switch(provision_info_type)
                    {
                        case DUPM_API_PROVISION_INFO_TYPE_HOUSEHOLD_ID:
                        {
                            APIStrCpy((UBYTE *)provision_info, dupm_prov_info_list->prov_info[num_of_prov_info].info.household_id);
                            EPGE_DBG(("ExtractProvisionInfoFromUPMResponseData: House Hold ID = %s",(UBYTE *)provision_info));
                            status = OK;
                        }
                        break;

                        default: /*Other use should be handled whenever required*/
                        break;
                    }
                }
            }
        }
    }

    EPGE_DBG(("ExtractProvisionInfoFromUPMResponseData: status = %d",status));
    return status;
}

static void UpdateHouseholdIDWithUPNPClient(UBYTE *hh_id)
{
    STATUS status = ERROR;

    status = UPNPCLIENT_SetDeviceProperty(hh_id, UPNP_DEVICE_PROPERTY_HOUSEHOLD_ID);
    if (OK == status)
    {
        status = UPNPCLIENT_RestartServices(); /* Restart the UPNP service */
    }
    EPGE_DBG(("UpdateHouseholdIDWithUPNPClient: status = %d",status));
}

#ifdef FEATURE_HOUSEHOLD_ID_FROM_UPM_SUPPORT
static void HandleHouseholdIdProvisionInfo(UBYTE *household_id)
{
    STORAGE_HOUSEHOLD_INFO hh_info = {0};
#ifdef SAFEC_LIB_SUPPORT
    int indicator = 0;
#endif
    USHORT str_len = 0;

    if (OK == STORAGE_API_GetHouseholdInfo(&hh_info))
    {
#ifdef SAFEC_LIB_SUPPORT
        str_len = strnlen_s((char *)hh_info.household_id, (EPGE_NV_MAX_HOUSEHOLD_ID_LENGTH+1));
         /*Update NVRAM, if NVRAM has no value or on receiving new HH_ID */
        if((0 == str_len) ||
           ((EOK == strcmp_s((char *)hh_info.household_id, str_len, (char *)household_id, &indicator)) &&
           (0 != indicator)))
#else
        str_len = strnlen((char *)hh_info.household_id);
        if((0 == str_len) ||
           (0 != strcmp(hh_info.household_id, household_id)))
#endif
       {
#ifdef SAFEC_LIB_SUPPORT
           memcpy_s(hh_info.household_id, EPGE_NV_MAX_HOUSEHOLD_ID_LENGTH, household_id, DUPM_MAX_HOUSEHOLD_ID_LEN);
#else
           memcpy(hh_info.household_id, household_id, sizeof(hh_info.household_id));
#endif
           (void)STORAGE_API_PutHouseHoldInfo(&hh_info);
           UpdateHouseholdIDWithUPNPClient(hh_info.household_id);
       }
    }
}
#endif /* FEATURE_HOUSEHOLD_ID_FROM_UPM_SUPPORT */

