/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : UPM(User Profile Manager)
*  File Name         : upm_task.c
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       :
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "system_common.h"
#include "systemalarm.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemutil_json.h"
#include "systemutil_dlist.h"
#include "systemconfig.h"
#include "systemitc_api.h"
#include "http_api_async.h"
#include "memman.h"
#include "type.h"
#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
#include "tms_msg_target_ids.h"
#include "ns.h"
#endif
#include "apitype.h"
#include "apiprov.h"
#include "netutils.h"
#include "dupm_api.h"
#include "dupm_task.h"
#include "dupm_int.h"
#include "dupmc_int.h"
#include "dupmc_cache.h"
#include "dupmc_http.h"
#include "dupmc_ns.h"
/*For debugs*/
#include "coredbg.h"
#include "apixdbg.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

/*Externs*/
extern SYSTEMUTIL_DLIST_List_t f_http_response_list;
extern SYSTEMUTIL_CTX_Context f_dupm_sysutil_context;
extern SYSTEMUTIL_DLIST_List_t f_dupm_request_list;
#ifdef ENABLE_DUPMC
static SYSTEMUTIL_THR_Mutex_t sac_status_mutex;
#endif

#ifdef ENABLE_DUPMC
#define DUPMCSACStatusMutexUnLock()    SYSTEMUTIL_THR_MutexUnlock(&sac_status_mutex);
#endif
#define DUPMC_HTTP_RESPONSE_MAX_NODES     (10)
#define DUPM_CONFIG_FILE                  "dupm.cfg"

/*Static defines*/
/*DUPM server address*/
static UBYTE f_upm_server_address[DUPM_SERVER_NAME_MAX_LEN];
static SYSTEMALARM_ALARM_HANDLE prop_listener_alarm = SYSTEMALARM_HANDLE_ILLEGAL;

#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
static NS_MSG_EVENT_LISTENER_H f_dupmc_ns_evtlistenercb_hdl;
#endif

#ifdef  ENABLE_DUPMC
static BOOLEAN f_sac_established = FALSE;
#endif /* ENABLE_DUPMC */

#ifdef ENABLE_JSON_SUPPORT
static void DecodePropertiesFromLocaleObject(SYSTEMUTIL_JSON_Item object, const char* locale_field,
                                                     UBYTE* prov_info );
static SYSTEM_STATUS DUPM_JSONInit(void);
static SYSTEM_STATUS DUPM_JSONTerm(void);
#endif

static SYSTEM_STATUS DUPM_AlarmInit(void);
static SYSTEM_STATUS DUPM_AlarmTerm(void);
static STATUS RequestDefaultProperty(void);
static void MapHttpResponseCodeToPropertyStatus(uint32_t http_response_code, uint32_t *property_status);

DUPM_API_UPM_SERVER_INFO f_upm_server_address_info = {f_upm_server_address,0,0};

/*******************************************************************************
 *  Function Name : DUPM_AlarmInit
 *  Description   : Initializes SYSTEMALARM support for UPM client
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static SYSTEM_STATUS DUPM_AlarmInit(void)
{
    SYSTEM_STATUS status;

    status = SYSTEMALARM_Init();

    return status;
}

#ifdef ENABLE_JSON_SUPPORT
/*******************************************************************************
 *  Function Name : DUPM_JSONInit
 *  Description   : Initializes JSON Utility support for UPM client
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static SYSTEM_STATUS DUPM_JSONInit(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    /*Commenting JSON Init here. Will be uncommented once JSON is moved to CMCF and hardcoding the
      return status*/
    status = SYSTEMUTIL_JSON_Init();

    return status;
}


/*******************************************************************************
 *  Function Name : DUPM_JSONTerm
 *  Description   : Uninitialise JSON utility support in case of failure
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static SYSTEM_STATUS DUPM_JSONTerm(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    /*Commenting JSON Term here. Will be uncommented once JSON is moved to CMCF and hardcoding the
      return status*/
    status = SYSTEMUTIL_JSON_Term();

    return status;
}
#endif

/*******************************************************************************
 *  Function Name : DUPM_AlarmTerm
 *  Description   : Unitialize SYSTEMALARM support for UPM client in case of failure
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static SYSTEM_STATUS DUPM_AlarmTerm(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    status = SYSTEMALARM_Term();

    return status;
}

#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
static SYSTEM_STATUS DUPM_NSInit(void)
{
    NS_STATUS status = NS_STATUS_FAILURE;

   /* Register the notification callback function which would be called whenever UPM server
      sends any update */
    status = APINSRegsiterEventListener(TMS_MSG_TARGET_ID_UPM_EVENTS,DUPMC_UpdateNotificationCb,
                                        0,&f_dupmc_ns_evtlistenercb_hdl);

    DUPM_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"DUPM_NSInit","Registration for TMS update notification for UPM status: %X",status));
    return (SYSTEM_STATUS)status;
}


static SYSTEM_STATUS DUPM_NSTerm(void)
{
    NS_STATUS status = NS_STATUS_FAILURE;

    /*Unregister the Event listener which was registered for DUPM NS*/
    status = APINSUnRegsiterEventListener(f_dupmc_ns_evtlistenercb_hdl);
    if(status == NS_STATUS_OK)
    {
        /*This is the placeholder for unitializing NS which was initialized for DUPM.
          As there is no term API currently present, keeping this blank*/
    }

    return (SYSTEM_STATUS)status;
}
#endif

/*******************************************************************************
 *  Function Name : DUPMC_Init
 *  Description   : Initializes the supporting modules required for proper
 *                  functioning of the UPM client
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
SYSTEM_STATUS DUPMC_Init()
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    DUPMC_INIT_LEVEL init_level = DUPMC_INIT_LEVEL_NONE;

    do
    {
        /*Configuring system alarm for giving notification*/
        status = DUPM_AlarmInit();
        CHECK_SYSTEM_STATUS_AND_UPDATE_LEVEL(status,init_level,DUPMC_INIT_LEVEL_ALARM);

#ifndef ENABLE_HOUSEHOLD_ID_FROM_UPM
        /*Initialise JSON Support*/
        status = DUPM_JSONInit();
        CHECK_SYSTEM_STATUS_AND_UPDATE_LEVEL(status,init_level,DUPMC_INIT_LEVEL_JSON);
#endif

#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
        status = DUPM_NSInit();
        CHECK_SYSTEM_STATUS_AND_UPDATE_LEVEL(status,init_level,DUPMC_INIT_LEVEL_NS);
#endif
        status = SYSTEMUTIL_DLIST_Create(&f_http_response_list,f_dupm_sysutil_context,DUPMC_HTTP_RESPONSE_MAX_NODES);
        CHECK_SYSTEM_STATUS_AND_UPDATE_LEVEL(status,init_level,DUPMC_INIT_LEVEL_HTTP_LIST);

        status = DUPMCacheMutexInit();
        CHECK_SYSTEM_STATUS_AND_UPDATE_LEVEL(status,init_level,DUMPC_INIT_LEVEL_CACHE_MUTEX_INIT);

        status = DUPM_InitialiseHTTP();
        if(status == SYSTEM_STATUS_OK)
        {
            init_level = DUPMC_INIT_LEVEL_DONE;
        }
    }while(0);

    if(init_level != DUPMC_INIT_LEVEL_DONE)
    {
        switch(init_level)
        {
            case DUMPC_INIT_LEVEL_CACHE_MUTEX_INIT:
                DUPMCacheMutexDestroy();
                /*lint -fallthrough*/
            case DUPMC_INIT_LEVEL_HTTP_LIST:
                SYSTEMUTIL_DLIST_Destroy(f_http_response_list);
                /*lint -fallthrough*/
#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
            case DUPMC_INIT_LEVEL_NS:
                DUPM_NSTerm();
                /*lint -fallthrough*/
#endif
#ifdef ENABLE_JSON_SUPPORT
            case DUPMC_INIT_LEVEL_JSON:
                DUPM_JSONTerm();
#endif
                /*lint -fallthrough*/
            case DUPMC_INIT_LEVEL_ALARM:
                DUPM_AlarmTerm();
                /*lint -fallthrough*/
            default:
                break;
        }
        status = SYSTEM_STATUS_NOT_OK;
    }
    DUPM_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,"DUPMC_Init","Init status: %X, init level: %d",status,init_level));
    return status;
}

void DUPMC_Term()
{
    SYSTEMUTIL_DLIST_Destroy(f_http_response_list);
    HTTP_API_ASYNC_Term();
    HTTP_API_Term();
    DUPM_AlarmTerm();
#ifdef ENABLE_JSON_SUPPORT
    DUPM_JSONTerm();
#endif
}

#ifdef ENABLE_DUPMC
SYSTEM_STATUS DUPMCSACStatusMutexInit(void)
{
    SYSTEM_STATUS status;

    status = SYSTEMUTIL_THR_MutexInit(&sac_status_mutex,NULL,NULL);

    return status;
}

SYSTEM_STATUS DUPMCSACStatusMutexDestroy(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    if (HTTP_API_SECURITY_MODE_CLEAR_SCHEME != DUPM_GetSecurityMode())
    {
        status = SYSTEMUTIL_THR_MutexDestroy(&sac_status_mutex);
    }

    return status;
}


void DUPMCRetryTimerInfoDestroy(void)
{
  DUPM_SetPollingEnabled(false);
  DUPM_SetPollingTimerInterval(0);
  DUPM_SetRetryTimerInterval(0);
}

static SYSTEM_STATUS DUPMCSACStatusLock(void)
{
    SYSTEM_STATUS status;

    status = SYSTEMUTIL_THR_MutexLock(&sac_status_mutex);

    return status;
}
#endif

static STATUS DecodeSubscriptionType(char *enabled_srv_name,DUPM_API_SUBSCRIPTION_TYPE *subscription_type)
{
    STATUS status = OK;

    if(!strcmp(enabled_srv_name,"CDVR_ENABLER"))
    {
        *subscription_type = DUPM_API_SUBSCRIPTION_TYPE_CDVR;
    }
    else if(!strcmp(enabled_srv_name,"RESTART"))
    {
        *subscription_type = DUPM_API_SUBSCRIPTION_TYPE_RESTART;
    }
    else if(!strcmp(enabled_srv_name,"ALLOW-CDVR-TIME-BASED-RECORDING"))
    {
        *subscription_type = DUPM_API_SUBSCRIPTION_TYPE_TBR;
    }
    else
    {
        status = NOT_OK;
    }
    return status;
}

static STATUS IsCurrentSubscriptionTypeStatusRequired(DUPM_API_ENABLED_SERVICES_INFO *subsc_info,
                                                      DUPM_API_SUBSCRIPTION_TYPE subsc_type,
                                                      UBYTE *subsc_service_idx)
{
    STATUS status = NOT_OK;
    UBYTE subsc_serv_idx = 0;

    for(;subsc_serv_idx < subsc_info->num_of_enabled_services;subsc_serv_idx++)
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"IsCurrentSubscriptionTypeStatusRequired","Subscription type %d",
                                                   subsc_info->enabled_services[subsc_serv_idx].subscription_type));
        if(subsc_type == subsc_info->enabled_services[subsc_serv_idx].subscription_type)
        {
            *subsc_service_idx = subsc_serv_idx;
            status = OK;
            break;
        }
    }
    return status;
}

static STATUS DecodeServerType(const char *server_name,DUPM_API_SERVER_TYPE *provision_info_type)
{
    STATUS status = OK;

    if(!strcmp(server_name,"UPM"))
    {
        *provision_info_type = DUPM_API_SERVER_TYPE_UPM;
    }
    else if(!strcmp(server_name,"CMDC"))
    {
        *provision_info_type = DUPM_API_SERVER_TYPE_CMDC;
    }
    else if(!strcmp(server_name,"TMS"))
    {
        *provision_info_type = DUPM_API_SERVER_TYPE_TMS;
    }
    else if(!strcmp(server_name,"PPS"))
    {
        *provision_info_type = DUPM_API_SERVER_TYPE_PPS;
    }
    else if (!strcmp(server_name,"PRM"))
    {
        *provision_info_type = DUPM_API_SERVER_TYPE_PRM;
    }
    else if (!strcmp(server_name,"CONNECTION_MANAGER"))
    {
        *provision_info_type = DUPM_API_SERVER_TYPE_CONNECTION_MANAGER;
    }
    else
    {
        status = NOT_OK;
    }
    return status;
}

static STATUS IsCurrentSeverInfoRequired(DUPM_API_PROVISION_INFO *prov_info,
                                         DUPM_API_SERVER_TYPE prov_info_type,
                                         UBYTE *server_idx)
{
    STATUS status = NOT_OK;
    UBYTE prov_serv_idx = 0;

    for(;prov_serv_idx < prov_info->info.server_info.no_of_prov_servers;prov_serv_idx++)
    {
        if(prov_info_type == prov_info->info.server_info.server_info[prov_serv_idx].server_type)
        {
            *server_idx = prov_serv_idx;
            status = OK;
            break;
        }
    }

    return status;
}

#ifdef ENABLE_JSON_SUPPORT
static void DecodeAndStoreProvServerListInfo(DUPM_API_PROVISION_INFO *prov_info,SYSTEMUTIL_JSON_Item object,
                                             UBYTE num_of_prov_servers)
{
    STATUS status = NOT_OK;
    SYSTEMUTIL_JSON_Item server_object = NULL;
    SYSTEMUTIL_JSON_Item server_item = NULL;
    DUPM_API_SERVER_TYPE prov_info_type = DUPM_API_SERVER_TYPE_UNDEF;
    const char *server_name = NULL;
    const char *server_uri = NULL;
    UBYTE server_idx = 0;
    UBYTE req_prov_server_idx = 0;

    for(;server_idx < num_of_prov_servers;server_idx++)
    {
        server_object = SYSTEMUTIL_JSON_Array_GetItem(object,server_idx);
        if(server_object != NULL)
        {
            server_item = SYSTEMUTIL_JSON_Object_GetItem(server_object,"server");
            if(server_item != NULL)
            {
                prov_info_type = DUPM_API_SERVER_TYPE_UNDEF;
                server_name = SYSTEMUTIL_JSON_Item_GetString(server_item);
                status = DecodeServerType(server_name,&prov_info_type);
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodeAndStoreProvServerListInfo","Server type:%d status %d",prov_info_type, status));
                if(status == OK)
                {
                    status = IsCurrentSeverInfoRequired(prov_info,prov_info_type,&req_prov_server_idx);
                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodeAndStoreProvServerListInfo","Server info index:%d",req_prov_server_idx));
                }
                if(status != OK)
                {
                    continue;
                }

                server_item = SYSTEMUTIL_JSON_Object_GetItem(server_object,"numRetries");
                if(server_item != NULL)
                {
                    prov_info->info.server_info.server_info[req_prov_server_idx].info.server_config.retries =
                                    SYSTEMUTIL_JSON_Item_GetUInt32(server_item);
                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodeAndStoreProvServerListInfo","Got numRetries node. Value: %d",
                                        prov_info->info.server_info.server_info[req_prov_server_idx].info.server_config.retries));
                }
                server_item = SYSTEMUTIL_JSON_Object_GetItem(server_object,"timeout");
                if(server_item != NULL)
                {
                    prov_info->info.server_info.server_info[req_prov_server_idx].info.server_config.timeout =
                                    SYSTEMUTIL_JSON_Item_GetUInt32(server_item);
                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodeAndStoreProvServerListInfo","Got timeout node. Value: %d",
                                        prov_info->info.server_info.server_info[req_prov_server_idx].info.server_config.timeout));
                }
                server_item = SYSTEMUTIL_JSON_Object_GetItem(server_object,"URI");
                if(server_item != NULL)
                {
                    server_uri = SYSTEMUTIL_JSON_Item_GetString(server_item);
                    snprintf((char *)prov_info->info.server_info.server_info[req_prov_server_idx].info.server_config.server_uri,
                                                DUPM_MAX_SERVER_URI_LENGTH,server_uri);
                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodeAndStoreProvServerListInfo","Got URI node. Value: %s",
                                        prov_info->info.server_info.server_info[req_prov_server_idx].info.server_config.server_uri));
                }
            }
            else
            {
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodeAndStoreProvServerListInfo","Server node not found"));
            }
        }
        else
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodeAndStoreProvServerListInfo","Server object at index %d not found",server_idx));
        }
    }
}

static STATUS DecodeSubscriptionStatus(DUPM_API_ENABLED_SERVICES_INFO *enabled_service_info,SYSTEMUTIL_JSON_Item object)
{
    STATUS status = OK;
    uint32_t num_of_subscriptions = 0;
    UBYTE enabled_srv_idx = 0;
    char *enabled_srv_name = NULL;
    SYSTEMUTIL_JSON_Item enabled_service = NULL;
    DUPM_API_SUBSCRIPTION_TYPE subscription_type = DUPM_API_SUBSCRIPTION_UNDEF;
    UBYTE req_enabled_serv_idx = 0;

    /*By default make all the services as disabled. The services would be enabled if it is received in the JSON response*/
    for(enabled_srv_idx = 0;enabled_srv_idx < enabled_service_info->num_of_enabled_services;enabled_srv_idx++)
    {
        enabled_service_info->enabled_services[enabled_srv_idx].subscription_status = false;
    }

    num_of_subscriptions = SYSTEMUTIL_JSON_Array_GetSize(object);
    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodeSubscriptionStatus","Number of subscription status: %d",num_of_subscriptions));
    for(enabled_srv_idx = 0;enabled_srv_idx < num_of_subscriptions;enabled_srv_idx++)
    {
        enabled_service = SYSTEMUTIL_JSON_Array_GetItem(object,enabled_srv_idx);
        if(enabled_service != NULL)
        {
            enabled_srv_name = (char *)SYSTEMUTIL_JSON_Item_GetString(enabled_service);
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodeSubscriptionStatus","Enabled service[%d]:%s",enabled_srv_idx,enabled_srv_name));
            status = DecodeSubscriptionType(enabled_srv_name,&subscription_type);
            if(status == OK)
            {
                status = IsCurrentSubscriptionTypeStatusRequired(enabled_service_info,subscription_type,&req_enabled_serv_idx);
                if(status == OK)
                {
                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodeSubscriptionStatus","Making subscription status for %s as true",enabled_srv_name));
                    enabled_service_info->enabled_services[req_enabled_serv_idx].subscription_status = true;
                }
            }
        }
    }
    return OK;
}

/*******************************************************************************
 *  Function Name : DecodePropertiesFromLocaleObject
 *  Description   : This function parses the JSON response and extracts the necessary fields from
 *                        the 'locale' object.
 *  Parameters    : object  is the root of the provisioning info JSON response. (I/P),
 *                         locale_field to be extracted (I/P)  prop_value(O/P)
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void DecodePropertiesFromLocaleObject(SYSTEMUTIL_JSON_Item object, const char* locale_field,
                                                     UBYTE* prop_value )
{
    char *temp_string  = NULL;
    UBYTE temp_str_len = 0;

    /*Get the household object*/
    object = SYSTEMUTIL_JSON_Object_GetItem(object,"household");

    if(object != NULL)
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodePropertiesFromLocaleObject","Got household node"));
        object = SYSTEMUTIL_JSON_Object_GetItem(object,"locale");
    }
    else
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodePropertiesFromLocaleObject","household not found"));
    }

    if(object != NULL)
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodePropertiesFromLocaleObject","locale found"));
        object = SYSTEMUTIL_JSON_Object_GetItem(object,locale_field);
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodePropertiesFromLocaleObject","Fetching locale_field [%s]", locale_field));
    }
    else
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodePropertiesFromLocaleObject","locale not found"));
    }

    if(object != NULL)
    {
        temp_string = (char *)SYSTEMUTIL_JSON_Item_GetString(object);

        if(temp_string != NULL)
        {
            temp_str_len = snprintf((char *)prop_value,
                                    DUPM_MAX_STRING_PROP_VALUE_LEN, temp_string);

            if(temp_str_len >= DUPM_MAX_STRING_PROP_VALUE_LEN)
            {
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodePropertiesFromLocaleObject",
                          "WARNING!!! Object length is more than the max allowed: %s",
                          temp_string));
            }
            else
            {
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodePropertiesFromLocaleObject","Value is :%s", prop_value));
            }
        }
    }
    else
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodePropertiesFromLocaleObject","%s field not found!",locale_field));
    }
}

static void DecodeProvisioningInfo(DUPM_API_PROPERTY_INFO *prop_info,SYSTEMUTIL_JSON_Item object)
{
    SYSTEMUTIL_JSON_Item root_object = object;
    UBYTE prov_info_idx = 0;
    UBYTE num_of_prov_servers = 0;
    SYSTEMUTIL_JSON_Item hh_object = NULL;
    UBYTE hhid_len = 0;
    char *householdId = NULL;

    DUPM_API_PROVISION_INFO_LIST *prov_info_list = prop_info->property_data.provisioning_info_list;

    /*Fetch the household node as it will be used for fetching many nested objects*/
    hh_object = SYSTEMUTIL_JSON_Object_GetItem(object,"household");
    if(hh_object == NULL)
    {
        /*If the hh node is not found, we can still go ahead to read objects not nested uunder hh node*/
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodeProvisioningInfo","Household node not found"));
    }

    for(prov_info_idx = 0; prov_info_idx < prov_info_list->num_of_prov_info; prov_info_idx++,object = root_object)
    {
        switch(prov_info_list->prov_info[prov_info_idx].provision_info_type)
        {
            case DUPM_API_PROVISION_INFO_TYPE_VOD_CATALOGUE_ID:
            {
                /* Decode Vod Catalogue ID */
                DecodePropertiesFromLocaleObject(object, "CatalogueId", &(prov_info_list->prov_info[prov_info_idx].info.vod_catalogue_id[0]));
            }
            break;
            case DUPM_API_PROVISION_INFO_TYPE_HOUSEHOLD_ID:
            {
                object = SYSTEMUTIL_JSON_Object_GetItem(hh_object,"householdId");
                if(object != NULL)
                {
                    householdId = (char *)SYSTEMUTIL_JSON_Item_GetString(object);
                    if(householdId != NULL)
                    {
                        hhid_len = snprintf((char *)prov_info_list->prov_info[prov_info_idx].info.household_id,
                                            DUPM_MAX_HOUSEHOLD_ID_LEN,householdId);
                        if(hhid_len >= DUPM_MAX_HOUSEHOLD_ID_LEN)
                        {
                            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodeProvisioningInfo",
                                                                       "WARNING!!!Household ID is more than the max allowed: %s",
                                                                       householdId));
                        }
                        else
                        {
                            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodeProvisioningInfo","HouseholdId:%s",
                                                                       prov_info_list->prov_info[prov_info_idx].info.household_id));
                        }
                    }
                }
                else
                {
                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodeProvisioningInfo","householdId node not found"));
                }
            }
            break;
            case DUPM_API_PROVISION_INFO_TYPE_SERVER:
            {
                /*Get the configuration object*/
                object = SYSTEMUTIL_JSON_Object_GetItem(object,"configuration");
                if(object != NULL)
                {
                    /*Get the server list*/
                    object = SYSTEMUTIL_JSON_Object_GetItem(object,"servers");
                }
                else
                {
                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodeProvisioningInfo","Configuration node not found"));
                }

                if(object != NULL)
                {
                    num_of_prov_servers = SYSTEMUTIL_JSON_Array_GetSize(object);
                    if(num_of_prov_servers > 0)
                    {
                        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodeProvisioningInfo","Number of servers: %d",num_of_prov_servers));
                        DecodeAndStoreProvServerListInfo(&(prov_info_list->prov_info[prov_info_idx]),
                                                                    object,num_of_prov_servers);
                    }
                }
                else
                {
                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodeProvisioningInfo","Server node not found"));
                }
            }
            break;
            case DUPM_API_PROVISION_INFO_TYPE_CMDC_REGION_ID:
            {
                /* Decode CMDC Region ID */
                DecodePropertiesFromLocaleObject(object,"cmdcRegion", &(prov_info_list->prov_info[prov_info_idx].info.cmdc_region_id[0]));
            }
            break;
            case DUPM_API_PROVISION_INFO_TYPE_ENABLED_SERVICES:
            {
                object = SYSTEMUTIL_JSON_Object_GetItem(hh_object,"enabledServices");
                if(object != NULL)
                {
                    DecodeSubscriptionStatus(&(prov_info_list->prov_info[prov_info_idx].info.enabled_services_info),object);
                }
                else
                {
                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodeProvisioningInfo","enabledServices node not found"));
                }
            }
            break;
            case DUPM_API_PROVISION_INFO_TYPE_DISK_QUOTA:
            {
                object = SYSTEMUTIL_JSON_Object_GetItem(hh_object,"diskQuota");
                if(object != NULL)
                {
                    prov_info_list->prov_info[prov_info_idx].info.disk_quota = SYSTEMUTIL_JSON_Item_GetUInt32(object);
                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodeProvisioningInfo","Disk Quota configured: %u seconds",
                                                                prov_info_list->prov_info[prov_info_idx].info.disk_quota));
                }
                else
                {
                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodeProvisioningInfo","diskQuota node not found"));
                }
            }
            break;
            case DUPM_API_PROVISION_INFO_TYPE_TUNER_QUOTA:
            {
                object = SYSTEMUTIL_JSON_Object_GetItem(hh_object,"numOfTuners");
                if(object != NULL)
                {
                    prov_info_list->prov_info[prov_info_idx].info.tuner_quota = SYSTEMUTIL_JSON_Item_GetUInt32(object);
                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodeProvisioningInfo","Tuner Quota configured: %u",
                                                               prov_info_list->prov_info[prov_info_idx].info.tuner_quota));
                }
                else
                {
                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodeProvisioningInfo","numOfTuners node not found"));
                }
            }
            break;
            default:
                break;
        }
    }
}
#endif

/* This API will copy the data from in text form  http buffer to Provision info data pointer according to provision_info_type*/
static void DecodePartialProvisioningInfo(DUPM_API_PROPERTY_INFO *prop_info, uint8_t * buffer)
{
    DUPM_API_PROVISION_INFO_LIST *prov_info_list = prop_info->property_data.provisioning_info_list;
    UBYTE prov_info_idx = 0;
    UBYTE hhid_len = 0;

    for(prov_info_idx = 0; prov_info_idx < prov_info_list->num_of_prov_info; prov_info_idx++)
    {
        switch(prov_info_list->prov_info[prov_info_idx].provision_info_type)
        {
            case DUPM_API_PROVISION_INFO_TYPE_HOUSEHOLD_ID:
            {
                hhid_len = snprintf((char *)prov_info_list->prov_info[prov_info_idx].info.household_id,
                                            DUPM_MAX_HOUSEHOLD_ID_LEN,buffer);
                if(hhid_len >= DUPM_MAX_HOUSEHOLD_ID_LEN)
                {
                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodePartialProvisioningInfo",
                                                               "WARNING!!!Household ID is more than the max allowed: %s",
                                                               buffer));
                }
                else
                {
                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodePartialProvisioningInfo","HouseholdId:%s",
                                                               prov_info_list->prov_info[prov_info_idx].info.household_id));
                }
            }
            break;
            default:
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodePartialProvisioningInfo","Decoding not supported for this prov info type"));
            break;
        }
    }
}

static STATUS DecodePropertyInfoFromResponse(DUPM_API_PROPERTY_INFO *prop_info,uint8_t *buffer,uint32_t responseCode)
{
    STATUS status = OK;
    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodePropertyInfoFromResponse","Entry"));

#ifdef ENABLE_JSON_SUPPORT
    SYSTEMUTIL_JSON_Item object = NULL;

    /*Decode the data from JSON*/
    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodePropertyInfoFromResponse","Parsing JSON response, buffer: %#X",buffer));
    object = SYSTEMUTIL_JSON_Parse((char *)buffer,f_dupm_sysutil_context);

    if(object == NULL)
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodePropertyInfoFromResponse","ParseString failed"));
        return NOT_OK;
    }
    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodePropertyInfoFromResponse","Parsed JSON root node"));
#endif

    if((responseCode == 200U) || (responseCode == 206U))
    {
        switch (prop_info->type)
        {
            case DUPM_API_PROPERTY_PROVISIONING_INFO:
            {
                if(DUPM_GetProvInfoVersion() == DUPM_PROV_INFO_VER_V2)
                {
                    /* copy the http buffer data in text form to prop-prov info out pointer */
                    DecodePartialProvisioningInfo(prop_info,buffer);
                }
#ifdef ENABLE_JSON_SUPPORT
                else
                {
                    DecodeProvisioningInfo(prop_info,object);
                }
#endif
            }
                break;
            default:
                status = NOT_OK;
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodePropertyInfoFromResponse","%d request not handled",prop_info->type));
        }
    }
#ifdef ENABLE_JSON_SUPPORT
        SYSTEMUTIL_JSON_Item_Delete(object);
#endif
    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DecodePropertyInfoFromResponse","status %d",status));
    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"MapHttpResponseCodeToPropertyStatus","Exit"));
    return status;
}

static void MapHttpResponseCodeToPropertyStatus(uint32_t http_response_code, uint32_t *property_status)
{
    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"MapHttpResponseCodeToPropertyStatus","Entry"));
    switch(http_response_code)
    {
        case 200:
            *property_status = DUPM_API_PROPERTY_STATUS_OK;
            break;
        case 206:
            *property_status = DUPM_API_PROPERTY_STATUS_PARTIAL;
            break;
        case 400:
            *property_status = DUPM_API_PROPERTY_STATUS_ERROR_BAD_REQUEST;
            break;
        case 403:
            *property_status = DUPM_API_PROPERTY_STATUS_ERROR_FORBIDDEN;
            break;
        case 404:
            *property_status = DUPM_API_PROPERTY_STATUS_ERROR_NOT_FOUND;
            break;
        case 500:
            *property_status = DUPM_API_PROPERTY_STATUS_ERROR_INTERNAL_SERVER_ERROR;
            break;
        case 503:
            *property_status = DUPM_API_PROPERTY_STATUS_ERROR_SERVICE_UNAVAILABLE;
            break;
        default:
            *property_status = DUPM_API_PROPERTY_STATUS_ERROR_INTERNAL_SERVER_ERROR;
            break;
    }
    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"MapHttpResponseCodeToPropertyStatus","http_response_code[%d] property_status[%d]", http_response_code, *property_status));
    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"MapHttpResponseCodeToPropertyStatus","Exit"));
}

static void MapHttpErrorToPropertyStatus(SYSTEM_STATUS http_status, uint32_t *property_status)
{
    switch(http_status)
    {
        case HTTP_API_E_OPERATION_TIMEOUTED:
            *property_status = DUPM_API_PROPERTY_STATUS_ERROR_REQUEST_TIMED_OUT;
            break;
        case HTTP_API_E_COULDNT_RESOLVE_HOST:
            *property_status = DUPM_API_PROPERTY_STATUS_ERROR_COULDNT_RESOLVE_HOST;
            break;
        case HTTP_API_E_COULDNT_CONNECT:
            *property_status = DUPM_API_PROPERTY_STATUS_ERROR_COULDNT_CONNECT;
            break;
        case HTTP_API_E_SSL_CONNECT_ERROR:
        case HTTP_API_E_SSL_ENGINE_NOTFOUND:
        case HTTP_API_E_SSL_ENGINE_SETFAILED:
        case HTTP_API_E_SSL_ENGINE_INITFAILED:
        case HTTP_API_E_SSL_SHUTDOWN_FAILED:
        case HTTP_API_E_USE_SSL_FAILED:
            *property_status = DUPM_API_PROPERTY_STATUS_ERROR_SSL_COULDNT_CONNECT;
            break;
        case HTTP_API_E_SSL_CIPHER:
        case HTTP_API_E_SSL_CACERT:
        case HTTP_API_E_SSL_CERTPROBLEM:
        case HTTP_API_E_SSL_CACERT_BADFILE:
        case HTTP_API_E_SSL_ISSUER_ERROR:
        case HTTP_API_E_SSL_CRL_BADFILE:
            *property_status = DUPM_API_PROPERTY_STATUS_ERROR_SSL_CERTIFICATE_ISSUE;
            break;
        default:
            *property_status = DUPM_API_PROPERTY_STATUS_ERROR_INTERNAL_SERVER_ERROR;
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"MapHttpErrorToPropertyStatus","http_status not mapped"));
            break;
    }
    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"MapHttpErrorToPropertyStatus","http_status[%X] property_status[%d]", http_status, *property_status));
}

STATUS HandleDUPMResponse(DUPM_API_PROPERTY property,DUPM_API_HANDLE request_handle,uint8_t *buffer,
                          uint32_t response_code, SYSTEM_STATUS http_status)
{
    STATUS status = NOT_OK;
    ULONG prop_req_idx = 0;
    DUPM_CLIENT_REQUEST_NODE *request_node;
    DUPM_API_PROPERTY_INFO *prop_req_list = NULL;
    SYSTEMUTIL_DLIST_ListNode_t node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    /*Find the request node in the request pool to see if the request is still valid*/
    node = SYSTEMUTIL_DLIST_Find(f_dupm_request_list,(const void *)request_handle,DUPM_MatchResponseWithRequestNode);
    if(node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        request_node = (DUPM_CLIENT_REQUEST_NODE *)SYSTEMUTIL_DLIST_NodeGet(node);
        if(request_node != NULL)
        {
            prop_req_list = request_node->property_request;
            for(;prop_req_idx < request_node->num_of_prop_requested;prop_req_idx++,prop_req_list++)
            {
                if(property == prop_req_list->type)
                {
                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HandleDUPMResponse","Property found in the request node"));
                    break;
                }
            }

            if(prop_req_idx == request_node->num_of_prop_requested)
            {
                /*Property request not found in the request node. Don't handle the response*/
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HandleDUPMResponse","Property not found in the request node. Returning...."));
                return status;
            }
            if (response_code != 0)
            {
                MapHttpResponseCodeToPropertyStatus(response_code, &prop_req_list->prop_status);
            }
            else
            {
                MapHttpErrorToPropertyStatus(http_status, &prop_req_list->prop_status);
            }
            if(buffer != NULL)
            {
                DecodePropertyInfoFromResponse(prop_req_list,buffer,response_code);
            }
            HandlePropertyResponse(request_node,node);
        }
    }
    return status;
}


STATUS DUPMC_PollPropertyInfo(PL_DUPM_TASK_MSG *msg)
{
    STATUS status = NOT_OK;

    InitiateDefaultPropertyRequest();

    return status;
}

STATUS DUPMC_RetryPropertyInfo(PL_DUPM_TASK_MSG *msg)
{
    STATUS status = NOT_OK;
    DUPMC_TIMER_TYPE timer_type = GetRetryTimerType();
    if(timer_type != DUPMC_TIMER_TYPE_NONE)
    {
      InitiateDefaultPropertyRequest();
    }
    return status;
}

STATUS DUPMC_TriggerPropertyInfoRequest(PL_DUPM_TASK_MSG *msg)
{
    STATUS status = OK;

    InitiateDefaultPropertyRequest();

    return status;
}

static uint32_t GetRandom(uint32_t min, uint32_t max)
{
    uint32_t k = ((max - min)/(uint32_t)RAND_MAX) + 1u;
    return (min + ((((uint32_t)rand()) * k)%(max - min)));
}

static void PropInfoTriggerClbk(SYSTEMALARM_ALARM_HANDLE handle,uint32_t user_data_handle)
{
    PL_DUPM_TASK_MSG msg;

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"PropInfoTriggerClbk","Poll timer triggered"));

    if (user_data_handle == DUPMC_TIMER_TYPE_POLLING)
    {
      msg.event = DUPM_EV_POLL_PROPERTY_INFO;
    }
    else if (user_data_handle == DUPMC_TIMER_TYPE_TRIGGER_CACHE)
    {
      msg.event = DUPM_EV_TRIGGER_PROPERTY_INFO_CACHE_REQUEST;
    }
    else
    {
      msg.event = DUPM_EV_RETRY_PROPERTY_INFO;
    }

    msg.payload = NULL;

    DUPM_PostEvent(&msg);

    /*Set the timer again for further updates*/
    prop_listener_alarm = SYSTEMALARM_HANDLE_ILLEGAL;
}

void TriggerPropertyInfoRequestTimer()
{
    SYSTEMALARM_ALARM_INFO alarm_info = {0};
    SYSTEM_STATUS sys_status;

    if (prop_listener_alarm == SYSTEMALARM_HANDLE_ILLEGAL)
    {
        alarm_info.is_absolute = false;
        alarm_info.alarm_data.rel_info.is_repeating = false;
        alarm_info.alarm_data.rel_info.user_data = DUPMC_TIMER_TYPE_TRIGGER_CACHE;
        alarm_info.alarm_data.rel_info.callback = PropInfoTriggerClbk;
        alarm_info.alarm_data.rel_info.timeout = GetRandom(1u, DUPM_GetTriggerCacheTimerInterval());

        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"TriggerPropertyInfoRequestTimer","Init timer: %u msec",
                                         alarm_info.alarm_data.rel_info.timeout));
        sys_status = SYSTEMALARM_Set(&alarm_info,&prop_listener_alarm);

        if (SYSTEM_STATUS_IS_OK(sys_status))
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"TriggerPropertyInfoRequestTimer","Init callback timer set"));
        }
        else
        {
          DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"TriggerPropertyInfoRequestTimer","Init callback timer not set"));
        }
    }
}

void TriggerPropertyPollInfoTimer(DUPMC_TIMER_TYPE timer_type)
{
    SYSTEMALARM_ALARM_INFO alarm_info = {0};
    SYSTEM_STATUS sys_status;

    if(prop_listener_alarm == SYSTEMALARM_HANDLE_ILLEGAL)
    {
        alarm_info.is_absolute = false;
        alarm_info.alarm_data.rel_info.is_repeating = false;
        alarm_info.alarm_data.rel_info.user_data = timer_type;
        alarm_info.alarm_data.rel_info.callback = PropInfoTriggerClbk;

        if (timer_type == DUPMC_TIMER_TYPE_RETRY)
        {
          alarm_info.alarm_data.rel_info.timeout = GetRandom(1u, DUPM_GetRetryTimerInterval());
          DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"TriggerPropertyPollInfoTimer","Retry timer: %u msec",
                                             alarm_info.alarm_data.rel_info.timeout));
        }
        else
        {
          alarm_info.alarm_data.rel_info.timeout = DUPM_GetPollingTimerInterval();
          DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"TriggerPropertyPollInfoTimer","Poll timer: %u msec",
                                         alarm_info.alarm_data.rel_info.timeout));
        }

        sys_status = SYSTEMALARM_Set(&alarm_info,&prop_listener_alarm);
        if(SYSTEM_STATUS_IS_OK(sys_status))
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"TriggerPropertyPollInfoTimer","Callback timer set"));
        }
        else
        {
          DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"TriggerPropertyPollInfoTimer","Callback timer not set"));
        }
    }
}

static void SuspendPropertyPollInfoTimer(void)
{
    if(prop_listener_alarm != SYSTEMALARM_HANDLE_ILLEGAL)
    {
        SYSTEMALARM_Cancel(prop_listener_alarm);
        prop_listener_alarm = SYSTEMALARM_HANDLE_ILLEGAL;
    }
}

static STATUS RequestDefaultProperty(void)
{
    STATUS status = OK;

    /*Trigger the time to request the default property */
    TriggerPropertyInfoRequestTimer();

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"RequestDefaultProperty","TriggerPropertyInfoRequestTimer Done"));

    return status;
}

static STATUS InvalidateCachedProperty(void)
{
    STATUS status = OK;

    UpdateCachePropertyInfo(NULL);

    /*Disable the property info poll timer as the network is lost*/
    SuspendPropertyPollInfoTimer();

    return status;
}

STATUS DUPMC_NewIPAcquired(PL_DUPM_TASK_MSG *msg)
{
    STATUS status = OK;

    status = RequestDefaultProperty();

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_NewIPAcquired","Handled DUPM_EV_NU_NEW_IP"));

    return status;
}

#ifdef ENABLE_DUPMC
STATUS DUPMC_SACEstablished(PL_DUPM_TASK_MSG *msg)
{
    STATUS status = OK;

    DUPMCSACStatusLock();
    f_sac_established = TRUE;
    DUPMCSACStatusMutexUnLock();

    status = RequestDefaultProperty();
    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_SACEstablished","Handled DUPM_EV_SAC_UP"));

    return status;
}

STATUS DUPMC_SACDown(PL_DUPM_TASK_MSG *msg)
{
    STATUS status = OK;

    DUPMCSACStatusLock();
    f_sac_established = FALSE;
    DUPMCSACStatusMutexUnLock();

    status = InvalidateCachedProperty();

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_SACDown","Handled DUPM_EV_SAC_DOWN"));

    return status;
}

BOOLEAN IsSACEstablished(void)
{
    BOOLEAN status = FALSE;

    DUPMCSACStatusLock();
    status = f_sac_established;
    DUPMCSACStatusMutexUnLock();

    return status;
}
#endif /* ENABLE_DUPMC */

STATUS DUPMC_NetworkLost(PL_DUPM_TASK_MSG *msg)
{
    STATUS status = OK;

    /*Make the DUPMC Cache stale as when the network is connected back the cache info might be stale*/
    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_NetworkLost","Network Lost. Making the cache stale"));
    status = InvalidateCachedProperty();

    return status;
}

STATUS DUPMC_SetUPMServerAddress(PL_DUPM_TASK_MSG *msg)
{
    STATUS status = OK;
    DUPM_API_UPM_SERVER_INFO *upm_server_info = &f_upm_server_address_info;
    PL_DUPM_UPM_SERVER_INFO *pl_server_info;

    pl_server_info = (PL_DUPM_UPM_SERVER_INFO *)msg->payload;

    if((upm_server_info->retries != pl_server_info->server_info.retries)||
       (upm_server_info->timeout != pl_server_info->server_info.timeout))
    {
        upm_server_info->timeout = pl_server_info->server_info.timeout;
        upm_server_info->retries = pl_server_info->server_info.retries;
    }

    if(strcmp((char *)(upm_server_info->server_address),(char *)(pl_server_info->server_info.server_address)))
    {
        /*UPM server address/properties is changed */
        snprintf((char *)upm_server_info->server_address,DUPM_SERVER_NAME_MAX_LEN,
                                          (char *)pl_server_info->server_info.server_address);

        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_SetUPMServerAddress","New UPM server address: %s",upm_server_info->server_address));
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPMC_SetUPMServerAddress","UPM server address is changed. Initiating default request."));

        /*UPM server address is changed. Initiate timer to do the default property request*/
        TriggerPropertyInfoRequestTimer();
    }

    /*Free the memory allocated in payload after use*/
    DUPMC_FREE(pl_server_info->server_info.server_address);
    DUPMC_FREE(pl_server_info);

    return status;
}

BOOLEAN DUPMC_IsUPMServerAddressSet()
{
    BOOLEAN server_addr_set;

    server_addr_set = strlen((char *)f_upm_server_address_info.server_address)?TRUE:FALSE;

    return server_addr_set;
}

