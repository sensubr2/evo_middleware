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
*  File Name         : dupm_test.c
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
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "type.h"
#include "apitype.h"
#include "apiprov.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "dupm_api.h"
/*For Debug*/
#include "coredbg.h"
#include "apixdbg.h"

void SendPropertyRequests(void);
void SetServerAddresses(void);
void TestUserRating(void);


/*Call to test the USER Rating feature for Astro*/
static void HandleRatingResponse(DUPM_API_RESPONSE_EVENT *response)
{
    uint32_t prop_idx = 0;
    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"This is the UPM reponse callback"));
    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Overall reponse status: %d",
                                                                            response->status));
    for(;prop_idx < response->num_property;prop_idx++)
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Property type: %d",
                                                  response->property_response[prop_idx].type));

        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Property status: %d",
                                                  response->property_response[prop_idx].prop_status));

        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Rating Value: %d",
                                                  response->property_response[prop_idx].property_data.user_rating_info->rating_value));
    }
}

void TestUserRating(void)
{
    DUPM_API_PROPERTY_REQUEST request;
    DUPM_API_PROPERTY_INFO prop_info;
    DUPM_API_USER_RATING_INFO rating_info;
    DUPM_API_FILTER_CONFIG_PARAMS filter_params[3];
    DUPM_API_HANDLE request_handle;
    uint32_t panel_id = 100U;
    uint32_t profile_id = 43564865;

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"TestUserRating","Entry"));

    request.num_of_property = 1U;
    request.operation_type = DUPM_API_OPERATION_TYPE_SET;
    request.property_info = &prop_info;

    prop_info.type = DUPM_API_PROPERTY_USER_RATING;
    prop_info.property_data.user_rating_info = &rating_info;

    rating_info.rating_value = 5;
    rating_info.number_of_config = 3;
    rating_info.filter_params = filter_params;

    filter_params[0].filter_type = DUPM_API_FILTER_TYPE_PROFILE_ID;
    filter_params[0].config_info.num_of_values = 1U;
    filter_params[0].config_info.value.p_uint_value = &profile_id;

    filter_params[1].filter_type = DUPM_API_FILTER_TYPE_PANEL_ID;
    filter_params[1].config_info.num_of_values = 1U;
    filter_params[1].config_info.value.p_uint_value = &panel_id;

    filter_params[2].filter_type = DUPM_API_FILTER_TYPE_CONTENT_IDENTIFIER;
    filter_params[2].config_info.num_of_values = 1U;
    filter_params[2].config_info.value.p_char_value = (uint8_t *)"LEC:DummyCID~DummyCInstID~DVB://10.20.30.40";

    DUPM_API_SendPropertyRequest(&request,HandleRatingResponse,&request_handle);
}

static void Test_PropertyListenerCb(DUPM_API_PROPERTY_INFO *property_update)
{
    UBYTE num_of_enabled_services;
    UBYTE num_of_prov_info;
    UBYTE enabled_service_idx;
    UBYTE prov_info_idx;
    DUPM_API_SERVER_PROV_INFO *server_info;

    switch(property_update->type)
    {
        case DUPM_API_PROPERTY_PROVISIONING_INFO:
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Update received for property DUPM_API_PROPERTY_PROVISIONING_INFO"));
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Property status: %d",property_update->prop_status));
            if(property_update->prop_status == DUPM_API_PROPERTY_STATUS_OK)
            {
                num_of_prov_info = property_update->property_data.provisioning_info_list->num_of_prov_info;
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Number of prov info: %d",num_of_prov_info));
                for(prov_info_idx = 0;prov_info_idx < num_of_prov_info;prov_info_idx++)
                {
                    UBYTE server_idx;
                    switch(property_update->property_data.provisioning_info_list->prov_info[prov_info_idx].provision_info_type)
                    {
                        case DUPM_API_PROVISION_INFO_TYPE_SERVER:
                            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Update received for DUPM_API_PROVISION_INFO_TYPE_SERVER"));
                            server_info = &(property_update->property_data.provisioning_info_list->prov_info[prov_info_idx].info.server_info);
                            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Num of servers updated: %d",server_info->no_of_prov_servers));
                            for(server_idx = 0;server_idx < server_info->no_of_prov_servers;server_idx++)
                            {
                                switch(server_info->server_info[server_idx].server_type)
                                {
                                    case DUPM_API_SERVER_TYPE_UPM:
                                        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"UPM server details updated"));
                                        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"URI: %s, timeout: %d, retries: %d",
                                                                                                server_info->server_info[server_idx].info.server_config.server_uri,
                                                                                                server_info->server_info[server_idx].info.server_config.timeout,
                                                                                                server_info->server_info[server_idx].info.server_config.retries));
                                        break;
                                    case DUPM_API_SERVER_TYPE_PPS:
                                        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"PPS server details updated"));
                                        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"URI: %s, timeout: %d, retries: %d",
                                                                                                server_info->server_info[server_idx].info.server_config.server_uri,
                                                                                                server_info->server_info[server_idx].info.server_config.timeout,
                                                                                                server_info->server_info[server_idx].info.server_config.retries));
                                        break;
                                    case DUPM_API_SERVER_TYPE_CONNECTION_MANAGER:
                                        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Connection Manager details updated"));
                                        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"URI: %s, timeout: %d, retries: %d",
                                                                                                server_info->server_info[server_idx].info.server_config.server_uri,
                                                                                                server_info->server_info[server_idx].info.server_config.timeout,
                                                                                                server_info->server_info[server_idx].info.server_config.retries));
                                        break;
                                    case DUPM_API_SERVER_TYPE_CMDC:
                                        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"CMDC server details updated"));
                                        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"URI: %s, timeout: %d, retries: %d",
                                                                                                server_info->server_info[server_idx].info.server_config.server_uri,
                                                                                                server_info->server_info[server_idx].info.server_config.timeout,
                                                                                                server_info->server_info[server_idx].info.server_config.retries));
                                        break;
                                    case DUPM_API_SERVER_TYPE_PRM:
                                        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"PRM server details updated"));
                                        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"URI: %s, timeout: %d, retries: %d",
                                                                                                server_info->server_info[server_idx].info.server_config.server_uri,
                                                                                                server_info->server_info[server_idx].info.server_config.timeout,
                                                                                                server_info->server_info[server_idx].info.server_config.retries));
                                        break;										
                                    default:
                                        break;
                                }
                            }
                            break;
                        case DUPM_API_PROVISION_INFO_TYPE_HOUSEHOLD_ID:
                            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Update received for DUPM_API_PROVISION_INFO_TYPE_HOUSEHOLD_ID"));
                            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Household ID: %s",
                                            property_update->property_data.provisioning_info_list->prov_info[prov_info_idx].info.household_id));
                            break;
                        default:
                            break;
                    }
                }
            }
            break;
        case DUPM_API_PROPERTY_SUBSCRIPTION_STATUS:
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Update received for property DUPM_API_PROPERTY_SUBSCRIPTION_STATUS"));
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Property status: %d",property_update->prop_status));
            if(property_update->prop_status == DUPM_API_PROPERTY_STATUS_OK)
            {
                num_of_enabled_services = property_update->property_data.subscription_status->num_of_enabled_services;
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Number of enabled services: %d",num_of_enabled_services));
                for(enabled_service_idx = 0;enabled_service_idx < num_of_enabled_services;enabled_service_idx++)
                {
                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Subscription type: %d",
                                                               property_update->property_data.subscription_status->enabled_services[enabled_service_idx].subscription_type));

                    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Subscription status: %d",
                                                               property_update->property_data.subscription_status->enabled_services[enabled_service_idx].subscription_status));
                }
            }
            break;
        default:
            break;
    }
}

void SendPropertyRequests(void)
{
    DUPM_API_PROPERTY_REQUEST request;
    DUPM_API_PROPERTY_INFO	property_info[2];
    DUPM_API_PROVISION_INFO_LIST provisioning_info_list;
    DUPM_API_ENABLED_SERVICES_INFO subsc_status;
    DUPM_API_ENABLED_SERVICE enabled_services[2];
    DUPM_API_PROVISION_INFO prov_info[2];
    DUPM_API_SERVER_INFO server_info[6];
    DUPM_API_HANDLE request_handle;
    DUPM_API_STATUS status;

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Starting send property request tests"));

    request.operation_type = DUPM_API_OPERATION_TYPE_GET;
    request.num_of_property = 1u;
    request.property_info = property_info;

    property_info[0].type = DUPM_API_PROPERTY_PROVISIONING_INFO;
    property_info[0].property_data.provisioning_info_list = &provisioning_info_list;

    provisioning_info_list.num_of_prov_info = 1u;
    provisioning_info_list.prov_info = prov_info;

    /*Requesting for Household ID*/
    prov_info[0].provision_info_type = DUPM_API_PROVISION_INFO_TYPE_HOUSEHOLD_ID;

    status = DUPM_API_SendPropertyRequest(&request,NULL,&request_handle);
    if(status == DUPM_API_STATUS_OK)
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Household ID: %s",prov_info[0].info.household_id));
    }
    else
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Property request failed. Status: %d",status));
    }

    /*Requesting for all the server info */
    prov_info[0].provision_info_type = DUPM_API_PROVISION_INFO_TYPE_SERVER;
    prov_info[0].info.server_info.no_of_prov_servers = 6;
    prov_info[0].info.server_info.server_info = server_info;

    server_info[0].server_type = DUPM_API_SERVER_TYPE_UPM;
    server_info[1].server_type = DUPM_API_SERVER_TYPE_PPS;
    server_info[2].server_type = DUPM_API_SERVER_TYPE_CMDC;
    server_info[3].server_type = DUPM_API_SERVER_TYPE_PRM;	
    server_info[4].server_type = DUPM_API_SERVER_TYPE_TMS;
    server_info[5].server_type = DUPM_API_SERVER_TYPE_CONNECTION_MANAGER;

    status = DUPM_API_SendPropertyRequest(&request,NULL,&request_handle);
    if(status == DUPM_API_STATUS_OK)
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"UPM server details, URI:%s retries: %d, timeout:%d",
                                                                server_info[0].info.server_config.server_uri,
                                                                server_info[0].info.server_config.retries,
                                                                server_info[0].info.server_config.timeout));

        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"PPS server details, URI:%s retries: %d, timeout:%d",
                                                                server_info[1].info.server_config.server_uri,
                                                                server_info[1].info.server_config.retries,
                                                                server_info[1].info.server_config.timeout));

        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"CMDC server details, URI:%s retries: %d, timeout:%d",
                                                                server_info[2].info.server_config.server_uri,
                                                                server_info[2].info.server_config.retries,
                                                                server_info[2].info.server_config.timeout));

        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"PRM server details, URI:%s retries: %d, timeout:%d",
                                                                server_info[3].info.server_config.server_uri,
                                                                server_info[3].info.server_config.retries,
                                                                server_info[3].info.server_config.timeout));		

        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"TMS server details, URI:%s retries: %d, timeout:%d",
                                                                server_info[4].info.server_config.server_uri,
                                                                server_info[4].info.server_config.retries,
                                                                server_info[4].info.server_config.timeout));

        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Connection Manager details, URI:%s retries: %d, timeout:%d",
                                                                server_info[5].info.server_config.server_uri,
                                                                server_info[5].info.server_config.retries,
                                                                server_info[5].info.server_config.timeout));
    }
    else
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Property request failed. Status: %d",status));
    }

    /*Requesting for all the server info and household id*/
    provisioning_info_list.num_of_prov_info = 2u;
    provisioning_info_list.prov_info = prov_info;

    prov_info[0].provision_info_type = DUPM_API_PROVISION_INFO_TYPE_SERVER;
    prov_info[0].info.server_info.no_of_prov_servers = 6;
    prov_info[0].info.server_info.server_info = server_info;

    server_info[0].server_type = DUPM_API_SERVER_TYPE_UPM;
    server_info[1].server_type = DUPM_API_SERVER_TYPE_PPS;
    server_info[2].server_type = DUPM_API_SERVER_TYPE_CMDC;
    server_info[3].server_type = DUPM_API_SERVER_TYPE_PRM;		
    server_info[4].server_type = DUPM_API_SERVER_TYPE_TMS;
    server_info[5].server_type = DUPM_API_SERVER_TYPE_CONNECTION_MANAGER;

    prov_info[1].provision_info_type = DUPM_API_PROVISION_INFO_TYPE_HOUSEHOLD_ID;

    status = DUPM_API_SendPropertyRequest(&request,NULL,&request_handle);
    if(status == DUPM_API_STATUS_OK)
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"UPM server details, URI:%s retries: %d, timeout:%d",
                                                                server_info[0].info.server_config.server_uri,
                                                                server_info[0].info.server_config.retries,
                                                                server_info[0].info.server_config.timeout));

        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"PPS server details, URI:%s retries: %d, timeout:%d",
                                                                server_info[1].info.server_config.server_uri,
                                                                server_info[1].info.server_config.retries,
                                                                server_info[1].info.server_config.timeout));

        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"CMDC server details, URI:%s retries: %d, timeout:%d",
                                                                server_info[2].info.server_config.server_uri,
                                                                server_info[2].info.server_config.retries,
                                                                server_info[2].info.server_config.timeout));

        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"PRM server details, URI:%s retries: %d, timeout:%d",
                                                                server_info[3].info.server_config.server_uri,
                                                                server_info[3].info.server_config.retries,
                                                                server_info[3].info.server_config.timeout));			

        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"TMS server details, URI:%s retries: %d, timeout:%d",
                                                                server_info[4].info.server_config.server_uri,
                                                                server_info[4].info.server_config.retries,
                                                                server_info[4].info.server_config.timeout));

        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Connection Manager details, URI:%s retries: %d, timeout:%d",
                                                                server_info[5].info.server_config.server_uri,
                                                                server_info[5].info.server_config.retries,
                                                                server_info[5].info.server_config.timeout));

        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Household ID: %s",prov_info[1].info.household_id));
    }
    else
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Property request failed. Status: %d",status));
    }


    /*Requesting for subscription status info */
    property_info[0].type = DUPM_API_PROPERTY_SUBSCRIPTION_STATUS;
    property_info[0].property_data.subscription_status = &subsc_status;

    subsc_status.num_of_enabled_services = 2;
    subsc_status.enabled_services = enabled_services;

    enabled_services[0].subscription_type = DUPM_API_SUBSCRIPTION_TYPE_CDVR;
    enabled_services[1].subscription_type = DUPM_API_SUBSCRIPTION_TYPE_TBR;

    status = DUPM_API_SendPropertyRequest(&request,NULL,&request_handle);
    if(status == DUPM_API_STATUS_OK)
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Subscription status for NPVR: %s",
                                                                (enabled_services[0].subscription_status == true)?"true":"false"));

        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Subscription status for TBR: %s",
                                                                (enabled_services[1].subscription_status == true)?"true":"false"));
    }
    else
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Property request failed. Status: %d",status));
    }


    /*Requesting for both subscription status and provision info */
    request.num_of_property = 2u;

    property_info[0].type = DUPM_API_PROPERTY_SUBSCRIPTION_STATUS;
    property_info[0].property_data.subscription_status = &subsc_status;

    subsc_status.num_of_enabled_services = 2;
    subsc_status.enabled_services = enabled_services;

    enabled_services[0].subscription_type = DUPM_API_SUBSCRIPTION_TYPE_CDVR;
    enabled_services[1].subscription_type = DUPM_API_SUBSCRIPTION_TYPE_TBR;

    property_info[1].type = DUPM_API_PROPERTY_PROVISIONING_INFO;
    property_info[1].property_data.provisioning_info_list = &provisioning_info_list;

    provisioning_info_list.num_of_prov_info = 2u;

    prov_info[0].provision_info_type = DUPM_API_PROVISION_INFO_TYPE_SERVER;
    prov_info[0].info.server_info.no_of_prov_servers = 6;
    prov_info[0].info.server_info.server_info = server_info;

    server_info[0].server_type = DUPM_API_SERVER_TYPE_UPM;
    server_info[1].server_type = DUPM_API_SERVER_TYPE_PPS;
    server_info[2].server_type = DUPM_API_SERVER_TYPE_CMDC;
    server_info[3].server_type = DUPM_API_SERVER_TYPE_PRM;		
    server_info[4].server_type = DUPM_API_SERVER_TYPE_TMS;
    server_info[5].server_type = DUPM_API_SERVER_TYPE_CONNECTION_MANAGER;

    prov_info[1].provision_info_type = DUPM_API_PROVISION_INFO_TYPE_HOUSEHOLD_ID;

    status = DUPM_API_SendPropertyRequest(&request,NULL,&request_handle);
    if((status == DUPM_API_STATUS_OK)||(status == DUPM_API_STATUS_PARTIAL))
    {
        if(property_info[0].prop_status == DUPM_API_PROPERTY_STATUS_OK)
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Subscription status for NPVR: %s",
                                                                    (enabled_services[0].subscription_status == true)?"true":"false"));
        }
        else
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Property status: %d",property_info[0].prop_status));
        }

        if(property_info[1].prop_status == DUPM_API_PROPERTY_STATUS_OK)
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"UPM server details, URI:%s retries: %d, timeout:%d",
                                                                    server_info[0].info.server_config.server_uri,
                                                                    server_info[0].info.server_config.retries,
                                                                    server_info[0].info.server_config.timeout));

            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"PPS server details, URI:%s retries: %d, timeout:%d",
                                                                    server_info[1].info.server_config.server_uri,
                                                                    server_info[1].info.server_config.retries,
                                                                    server_info[1].info.server_config.timeout));

            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"CMDC server details, URI:%s retries: %d, timeout:%d",
                                                                    server_info[2].info.server_config.server_uri,
                                                                    server_info[2].info.server_config.retries,
                                                                    server_info[2].info.server_config.timeout));

            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"PRM server details, URI:%s retries: %d, timeout:%d",
                                                                    server_info[3].info.server_config.server_uri,
                                                                    server_info[3].info.server_config.retries,
                                                                    server_info[3].info.server_config.timeout));            

        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"TMS server details, URI:%s retries: %d, timeout:%d",
                                                                server_info[4].info.server_config.server_uri,
                                                                server_info[4].info.server_config.retries,
                                                                server_info[4].info.server_config.timeout));

        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Connection Manager details, URI:%s retries: %d, timeout:%d",
                                                                server_info[5].info.server_config.server_uri,
                                                                server_info[5].info.server_config.retries,
                                                                server_info[5].info.server_config.timeout));
        }
        else
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Property status: %d",property_info[1].prop_status));
        }
    }
    else
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Property request failed. Status: %d",status));
    }
}

void SetServerAddresses(void)
{
    OCT_SERVER_INFORMATION_EX server_info;
    PROVISION_INFORMATION prov_info;
    DUPM_API_PROPERTY property_list[] = {DUPM_API_PROPERTY_PROVISIONING_INFO,DUPM_API_PROPERTY_SUBSCRIPTION_STATUS};

    memset(&server_info,0x0,sizeof(OCT_SERVER_INFORMATION_EX));
    memset(&prov_info,0x0,sizeof(PROVISION_INFORMATION));

    prov_info.server_name_list_ex.oct_server_info_ex = &server_info;
    prov_info.server_name_list_ex.size = 1u;
    prov_info.server_name_list_ex.index = 0;

    strcpy((char *)server_info.server_ip_address,"10.100.88.171");
    strcpy((char *)server_info.port,"8080");

    /*Setting the provision information of UPM server*/
    APISetProvisionInformation(UPM_SERVER_INFO,&prov_info);

    DUPM_API_RegisterPropertyUpdateListener(2,property_list,Test_PropertyListenerCb);
    /*Setting the provision information of UPM server*/
    /*APISetProvisionInformation(UPM_SERVER_INFO,&prov_info);*/
}
