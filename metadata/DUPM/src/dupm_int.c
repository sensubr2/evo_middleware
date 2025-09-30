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
*  Task/Module Name  : DUPM(User Profile Manager)
*  File Name         : dupm_int.c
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
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "type.h"
#include "apitype.h"
#include "apiprov.h"
#include "netutils.h"
#include "memman.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemutil_dlist.h"
#include "http_api_async.h"
#include "systemitc_api.h"
#include "systemalarm.h"
#include "systemconfig.h"
#include "dupm_api.h"
#include "dupm_task.h"
#include "dupm_int.h"
#include "dupmc_int.h"
#include "dupmc_cache.h"
/*For debug*/
#include "coredbg.h"
#include "apixdbg.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

/*Externs*/
extern SYSTEMITC_API_QUEUE f_dupm_ev_queue;
extern SYSTEMUTIL_CTX_Context f_dupm_sysutil_context;
extern SYSTEMUTIL_DLIST_List_t f_dupm_request_list;

#define PROPERTY_STATUS_UNDEF             (0x0)
#define PROPERTY_STATUS_OK                (0x1)
#define PROPERTY_STATUS_NOT_OK            (0x2)

#ifdef ENABLE_DUPMC
static uint32_t f_dupm_http_security_mode = HTTP_API_SECURITY_MODE_CLEAR_SCHEME;
static BOOLEAN  f_dupm_polling_enabled = 0;
static uint32_t f_polling_timer_interval = DUPM_DEFAULT_POLLING_TIMER_VALUE;
static uint32_t f_retry_timer_interval = DUPM_DEFAULT_RETRY_TIMER_VALUE;
static uint32_t f_trigger_cache_timer_interval = DUPM_DEFAULT_TRIGGER_CACHE_TIMER_VALUE;
static DUPM_PROV_INFO_VERSION f_prov_info_version = DUPM_PROV_INFO_VER_UNDEF;
static DUPM_API_PROVISION_INFO_TYPE f_prov_info_type = DUPM_API_PROVISION_INFO_TYPE_UNDEF;
static UBYTE f_host_header[DUPM_MAX_HOST_HEADER_LENGTH] = {0};

static uint32_t f_ssl_version = DUPM_SSL_VERSION_INVALID;
static uint8_t f_ssl_certificate_path[DUPM_SSL_CERTIFICATE_PATH_LENGTH] = {0};
static uint8_t f_ssl_cipher_list[DUPM_SSL_CIPHER_LIST_LENGTH] = {0};
#endif /* ENABLE_DUPMC */

/*******************************************************************************
 *  Function Name : IsNetworkConnected
 *  Description   : Checks if network connection is there or not
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : OK =>Success else Not connected
 ******************************************************************************/
STATUS IsNetworkConnected()
{
    STATUS status = NOT_OK;
    STATUS nu_status;
    NU_IP_STATUS ip_status;

    nu_status = NUGetCurrentIPInterfaceStatus(NU_IF_TYPE_ETHERNET_0,&ip_status);
    if(nu_status == OK)
    {
        if((ip_status == NU_IP_EV_IPADDR_OK)||
           (ip_status == NU_IP_EV_IPADDR_ACQUIRED)||
           (ip_status == NU_IP_EV_IPADDR_NEW_IP)||
           (ip_status == NU_IP_EV_IPADDR_NEW_STATIC_IP)||
           (ip_status == NU_IP_EV_IPADDR_RENEWED))
        {
           status = OK;
        }
    }

    return status;
}

/******************************************************************************
 *  Function Name : DUPMNetworkCB
 *  Description   : Callback invoked from network utils to inform of network status change. This
 *                  posts message to DUPM task to process this.
 *  Parameters    : [in] interface_type => "eth0": for now
 *                  [in] new_status => network status as defi ned in netutils.h
 *  Changes       :
 *  Returns       : OK =>Success else Failure
 *****************************************************************************/
STATUS DUPMNetworkCB(NU_INTERFACE_TYPE interface_type, NU_IP_STATUS new_status)
{
    STATUS status = NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    DUPM_TASK_EVENT dupm_event = DUPM_EV_INVALID;
    PL_DUPM_TASK_MSG msg;

    switch(new_status)
    {
        case NU_IP_EV_IPADDR_NEW_IP:
        case NU_IP_EV_IPADDR_NEW_STATIC_IP:
            dupm_event = DUPM_EV_NU_NEW_IP;
            break;

        case NU_IP_EV_CARRIER_LOST:
            dupm_event = DUPM_EV_NU_CARRIER_LOST;
            break;

        default:
            /*do nothing*/
            break;
    }

    if(dupm_event != DUPM_EV_INVALID)
    {
        msg.event = dupm_event;
        msg.payload = NULL;

        sys_status = DUPM_PostEvent(&msg);

        if(SYSTEM_STATUS_IS_OK(sys_status))
        {
            status = OK;
        }
    }

    return status;
}

/******************************************************************************
 *  Function Name : DUPM_MatchResponseWithRequestNode
 *  Description   : Matched the response with the request node from the request list
 *                  This is called by the DLIST Find function
 *  Parameters    : [in] node => Request node
 *                  [in] value => Key to match with
 *  Changes       :
 *  Returns       : Value != 0 is matched else 0
 *****************************************************************************/
int32_t DUPM_MatchResponseWithRequestNode(const void *node,const void * value)
{
    int32_t returnVal = 1;
    DUPM_API_HANDLE request_handle = 0;
    DUPM_CLIENT_REQUEST_NODE *dupm_request_node = NULL;

    dupm_request_node = (DUPM_CLIENT_REQUEST_NODE *)node;
    request_handle = (DUPM_API_HANDLE)value;
    if(dupm_request_node->request_handle == request_handle)
    {
        returnVal = 0;
    }

    return returnVal;
}

/******************************************************************************
 *  Function Name : AddRequestToListAndPerform
 *  Description   : Adds a request to the request list for performing
 *  Parameters    : [in] client_request_node => Request node
 *  Changes       :
 *  Returns       : OK => Sucess else NOT_OK
 *****************************************************************************/
static STATUS AddRequestToListAndPerform(DUPM_CLIENT_REQUEST_NODE *client_request_node)
{
    STATUS status = NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    SYSTEMUTIL_DLIST_ListNode_t lNode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    PL_DUPM_TASK_MSG msg;

    sys_status = SYSTEMUTIL_DLIST_NodeCreate(&lNode,f_dupm_sysutil_context,client_request_node);
    if(SYSTEM_STATUS_IS_OK(sys_status))
    {
        sys_status = SYSTEMUTIL_DLIST_Append(f_dupm_request_list,lNode);
        if(SYSTEM_STATUS_IS_OK(sys_status))
        {
            msg.event = DUPM_EV_PROPERTY_INFO_REQUEST;
            msg.payload = client_request_node;

            sys_status = DUPM_PostEvent(&msg);
            if(SYSTEM_STATUS_IS_OK(sys_status))
            {
                status = OK;
            }
            else
            {
                SYSTEMUTIL_DLIST_Remove(f_dupm_request_list,lNode);
            }
        }

        if(!SYSTEM_STATUS_IS_OK(sys_status))
        {
            SYSTEMUTIL_DLIST_NodeDestroy(lNode);
        }
    }
    return status;
}

/******************************************************************************
 *  Function Name : NotifyResponseToClient
 *  Description   : Notifies reponse to client by calling the response callback registered
 *
 *  Parameters    : [in] request_node => Request node
 *  Changes       :
 *  Returns       : None
 *****************************************************************************/
static void NotifyResponseToClient(DUPM_CLIENT_REQUEST_NODE *request_node)
{
    DUPM_API_RESPONSE_EVENT response;
    ULONG response_size = 0;
    ULONG prop_req_idx = 0;
    UBYTE response_status = PROPERTY_STATUS_UNDEF;

    if(request_node->client_res_cb != NULL)
    {
#ifdef ENABLE_DUPMC
        if(request_node->prop_req_mode & DUPM_ASYNC_MODE_REQUEST)
        {
            /*Go through the request node and fill all the SYNC properties from CACHE*/
            FetchPropertyInfoFromDUPMCache(request_node->num_of_prop_requested,request_node->property_request);
        }
#endif
        /*Decide the overall status of the response based on the individual property responses*/
        for(;prop_req_idx < request_node->num_of_prop_requested;prop_req_idx++)
        {
            response_status |= (request_node->property_request[prop_req_idx].prop_status == DUPM_API_PROPERTY_STATUS_OK)?
                                PROPERTY_STATUS_OK:PROPERTY_STATUS_NOT_OK;
        }

        if(response_status == PROPERTY_STATUS_OK)
        {
            response.status = DUPM_API_STATUS_OK;
        }
        else
        {
            response.status = (response_status == PROPERTY_STATUS_NOT_OK)?DUPM_API_STATUS_NOT_OK:DUPM_API_STATUS_PARTIAL;
        }

        /*Fill the response to be notified to client*/
        response.num_property = request_node->num_of_prop_requested;
        response.operation_type = request_node->operation_type;
        response.request_handle = request_node->request_handle;
        response_size = response.num_property * sizeof(DUPM_API_PROPERTY_INFO);
        response.property_response = DUPMC_MALLOC(response_size);
        if(response.property_response != NULL)
        {
            memcpy(response.property_response,request_node->property_request,response_size);

            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"NotifyResponseToClient","Calling client notification callback"));
#ifdef ENABLE_DUPMC
            /* In Async mode, the cache was not updated with the latest value fetched ,
               Adding the below code to handle the same */
            if((request_node->prop_req_mode & DUPM_ASYNC_MODE_REQUEST) || (request_node->prop_req_mode & DUPM_ASYNC_MODE_FORCED_SERVER_REQUEST))
            {
                UpdateCachePropertyInfo(&response);
            }
#endif
            request_node->client_res_cb(&response);

            /*Free the property info list*/
            DUPMC_FREE(response.property_response);
        }
    }
}

/******************************************************************************
 *  Function Name : DestroyRequestNode
 *  Description   : Destroys the request node
 *
 *  Parameters    : [in] request_node => Request node data
 *                  [in] node => Request node from the request list
 *  Changes       :
 *  Returns       : None
 *****************************************************************************/
static void DestroyRequestNode(DUPM_CLIENT_REQUEST_NODE *request_node,SYSTEMUTIL_DLIST_ListNode_t node)
{
    /*Free up all the memory allocated in the request node*/
    FreeRequestNodeMemory(request_node);

    /*Now remove the request node from the request list*/
    SYSTEMUTIL_DLIST_Remove(f_dupm_request_list,node);

    /*Destroy the request node*/
    SYSTEMUTIL_DLIST_NodeDestroy(node);
}

/******************************************************************************
 *  Function Name : HandlePropertyResponse
 *  Description   : Handles property response
 *
 *  Parameters    : [in] request_node => Request node data
 *                  [in] node => Request node from the request list
 *  Changes       :
 *  Returns       : None
 *****************************************************************************/
void HandlePropertyResponse(DUPM_CLIENT_REQUEST_NODE *request_node,SYSTEMUTIL_DLIST_ListNode_t node)
{
    request_node->num_of_prop_received++;
    if(request_node->num_of_prop_received == request_node->num_of_prop_requested)
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HandlePropertyResponse","Response received for all properties. Notifying to client"));
        NotifyResponseToClient(request_node);

        /*Destroy the request node after notifying client*/
        DestroyRequestNode(request_node,node);
    }
}

#ifdef ENABLE_DUPMC
/******************************************************************************
 *  Function Name : DUPM_GetProvisioningIDs
 *  Description   : Gets the provisioning info of the type
 *  Parameters    : [in] prov_id_type => provisioning id type
 *                  [in-out]value => provisioning id value
 *                  [in] max_buffer_len => Maximum length of the buffer passed.
 *                                         Used only in case of character buffer
 *  Changes       :
 *  Returns       : OK => SUCCESS else NOT_OK
 *****************************************************************************/
STATUS DUPM_GetProvisioningIDs(DUPM_PROV_ID_TYPE prov_id_type,void *value,ULONG max_buffer_len)
{
    STATUS status = NOT_OK;
    DUPM_API_PROVISION_INFO_LIST prov_info_list;
    DUPM_API_PROVISION_INFO prov_info;
    DUPM_API_PROPERTY_INFO prop_info;

    if(value != NULL)
    {
        prop_info.type = DUPM_API_PROPERTY_PROVISIONING_INFO;

        prov_info_list.num_of_prov_info = 1u;
        prov_info_list.prov_info = &prov_info;

        prov_info.provision_info_type = DUPM_API_PROVISION_INFO_TYPE_HOUSEHOLD_ID;

        prop_info.property_data.provisioning_info_list = &prov_info_list;
        switch(prov_id_type)
        {
            case DUPM_HOUSEHOLD_ID:
            {
                UBYTE hhid_len = 0;

                status = FetchPropertyInfoFromDUPMCache(1u,&prop_info);
                if(status == OK)
                {
                    hhid_len = snprintf(value,max_buffer_len,(char *)prov_info.info.household_id);
                    if(hhid_len >= max_buffer_len)
                    {
                        status = NOT_OK;
                    }
                }
                break;
            }
            default:
                break;
        }
    }

    return status;
}

/********************************************************************************
 *  Function Name : MemoryRequiredForProvInfoRequest
 *  Description   : Calculate the memory required for processing the provisioning
 *                  info request
 *
 *  Parameters    : [in] prov_info_request => Provision info request
 *
 *  Changes       :
 *  Returns       : total_memory_required => Memory required for processing
 *                                           provision info
 ********************************************************************************/
static ULONG MemoryRequiredForProvInfoRequest(DUPM_API_PROPERTY_INFO *prov_info_request)
{
    ULONG total_memory_required = 0;
    DUPM_API_PROVISION_INFO_LIST * prov_info_list = NULL;
    UBYTE prov_info_idx = 0;
    UBYTE num_of_servers = 0;
    UBYTE num_of_enabled_services = 0;

    total_memory_required = sizeof(DUPM_API_PROVISION_INFO_LIST);
    prov_info_list = prov_info_request->property_data.provisioning_info_list;

    /*For all the prov info structures*/
    total_memory_required += (prov_info_list->num_of_prov_info * sizeof(DUPM_API_PROVISION_INFO));

    for(prov_info_idx = 0;prov_info_idx < prov_info_list->num_of_prov_info;prov_info_idx++)
    {
        if(prov_info_list->prov_info[prov_info_idx].provision_info_type == DUPM_API_PROVISION_INFO_TYPE_SERVER)
        {
            /*Memory for all the requested server provision info*/
            num_of_servers = prov_info_list->prov_info[prov_info_idx].info.server_info.no_of_prov_servers;
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"MemoryRequiredForProvInfoRequest",
                                                       "Number of requested server info :%d",num_of_servers));
            if(num_of_servers)
            {
                total_memory_required += num_of_servers * sizeof(DUPM_API_SERVER_INFO);
            }
        }
        else if(prov_info_list->prov_info[prov_info_idx].provision_info_type == DUPM_API_PROVISION_INFO_TYPE_ENABLED_SERVICES)
        {
            /*Memory for all the requested enabled services status info*/
            num_of_enabled_services = prov_info_list->prov_info[prov_info_idx].info.enabled_services_info.num_of_enabled_services;
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"MemoryRequiredForProvInfoRequest",
                                                       "Number of requested enabled service status :%d",num_of_enabled_services));
            if(num_of_enabled_services)
            {
                total_memory_required += (num_of_enabled_services * sizeof(DUPM_API_ENABLED_SERVICE));
            }
        }
    }

    return total_memory_required;
}

/******************************************************************************
 *  Function Name : CopyReqProvisionInfoToRequestNode
 *  Description   : Copies the provision information request to the request node
 *
 *  Parameters    : [in] source_prop_info => Source property info structure
 *                  [out] dest_prop_info => Destination property info structure
 *
 *  Changes       :
 *  Returns       : OK => Success else NOT_OK
 *****************************************************************************/
static STATUS CopyReqProvisionInfoToRequestNode(DUPM_API_PROPERTY_INFO *dest_prop_info,DUPM_API_PROPERTY_INFO *source_prop_info)
{
    DUPM_API_PROVISION_INFO *source_prov_info;
    DUPM_API_PROVISION_INFO *dest_prov_info;
    DUPM_API_PROVISION_INFO_LIST *src_prov_info_list;
    DUPM_API_PROVISION_INFO_LIST *dst_prov_info_list;
    UBYTE prov_info_idx = 0;
    ULONG total_memory_required = 0;
    UBYTE idx = 0;
    UBYTE num_of_servers = 0;
    UBYTE num_of_enabled_services = 0;
    UBYTE *memory_pointer = NULL;
    STATUS status = NOT_OK;

    /*Allocate all the required memory first for DUPM_API_PROVISION_INFO_LIST*/
    total_memory_required = MemoryRequiredForProvInfoRequest(source_prop_info);

    src_prov_info_list = source_prop_info->property_data.provisioning_info_list;
    source_prov_info = src_prov_info_list->prov_info;

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CopyReqProvisionInfoToRequestNode","Total memory required to be allocated :%u",
                                                                                    total_memory_required));

    /*Allocate the memory and assign it to to the root pointer*/
    dest_prop_info->property_data.provisioning_info_list = (DUPM_API_PROVISION_INFO_LIST *)DUPMC_MALLOC(total_memory_required);
    if(dest_prop_info->property_data.provisioning_info_list != NULL)
    {
        memory_pointer = (UBYTE *)dest_prop_info->property_data.provisioning_info_list;
        dst_prov_info_list = (DUPM_API_PROVISION_INFO_LIST *)memory_pointer;
        dst_prov_info_list->num_of_prov_info = src_prov_info_list->num_of_prov_info;

        /*Assign the memory pointers to proper members*/
        memory_pointer += sizeof(DUPM_API_PROVISION_INFO_LIST);
        dst_prov_info_list->prov_info = (DUPM_API_PROVISION_INFO *)memory_pointer;
        dest_prov_info = dst_prov_info_list->prov_info;

        memory_pointer += (src_prov_info_list->num_of_prov_info * sizeof(DUPM_API_PROVISION_INFO));

        for(prov_info_idx = 0;prov_info_idx < src_prov_info_list->num_of_prov_info;prov_info_idx++)
        {
            dest_prov_info[prov_info_idx] = source_prov_info[prov_info_idx];
            if(dest_prov_info[prov_info_idx].provision_info_type == DUPM_API_PROVISION_INFO_TYPE_SERVER)
            {
               dest_prov_info[prov_info_idx].info.server_info.server_info = (DUPM_API_SERVER_INFO *)memory_pointer;
               /*Assign the provisioning servers*/
               num_of_servers = dest_prov_info[prov_info_idx].info.server_info.no_of_prov_servers;

               for(idx = 0;idx < num_of_servers;idx++)
               {
                   dest_prov_info[prov_info_idx].info.server_info.server_info[idx] =
                                 source_prov_info[prov_info_idx].info.server_info.server_info[idx];
               }
               memory_pointer += (num_of_servers * sizeof(DUPM_API_SERVER_INFO));
            }
            else if(dest_prov_info[prov_info_idx].provision_info_type == DUPM_API_PROVISION_INFO_TYPE_ENABLED_SERVICES)
            {
               dest_prov_info[prov_info_idx].info.enabled_services_info.enabled_services = (DUPM_API_ENABLED_SERVICE *)memory_pointer;
               /*Assign the required enabled services info*/
               num_of_enabled_services = dest_prov_info[prov_info_idx].info.enabled_services_info.num_of_enabled_services;

               for(idx = 0;idx < num_of_enabled_services;idx++)
               {
                   dest_prov_info[prov_info_idx].info.enabled_services_info.enabled_services[idx].subscription_type =
                                 source_prov_info[prov_info_idx].info.enabled_services_info.enabled_services[idx].subscription_type;

                   /*Initializing with 'false' here to denote that the suscription status is not valid.
                     It will be chaneged to 'true' if it is found in enabled service list from the UPM server response*/
                   dest_prov_info[prov_info_idx].info.enabled_services_info.enabled_services[idx].subscription_status = false;
               }
               memory_pointer += (num_of_enabled_services * sizeof(DUPM_API_ENABLED_SERVICE));
            }
        }
        status = OK;
    }
    return status;
}

void DUPM_SetSecurityMode(ULONG security_mode)
{
    f_dupm_http_security_mode = security_mode;
}

ULONG DUPM_GetSecurityMode(void)
{
    return f_dupm_http_security_mode;
}

void DUPM_SetPollingEnabled(BOOLEAN polling_enabled)
{
    f_dupm_polling_enabled = polling_enabled;
}

BOOLEAN DUPM_GetPollingEnabled(void)
{
    return f_dupm_polling_enabled;
}

void DUPM_SetPollingTimerInterval(ULONG polling_timer_interval)
{
    f_polling_timer_interval = polling_timer_interval;
}

ULONG DUPM_GetPollingTimerInterval(void)
{
    return f_polling_timer_interval;
}

void DUPM_SetRetryTimerInterval(ULONG retry_timer_interval)
{
    f_retry_timer_interval = retry_timer_interval;
}

ULONG DUPM_GetRetryTimerInterval(void)
{
    return f_retry_timer_interval;
}

void DUPM_SetProvInfoType(DUPM_API_PROVISION_INFO_TYPE prov_info_type)
{
    f_prov_info_type = prov_info_type;
}

DUPM_API_PROVISION_INFO_TYPE DUPM_GetProvInfoType(void)
{
    return f_prov_info_type;
}

void DUPM_SetProvInfoVersion(USHORT prov_info_version)
{
    f_prov_info_version = prov_info_version;
}

USHORT DUPM_GetProvInfoVersion(void)
{
    return f_prov_info_version;
}

void DUPM_SetHostHeader(UBYTE *host_header)
{
    strncpy_s(f_host_header, DUPM_MAX_HOST_HEADER_LENGTH, host_header, strnlen(host_header,DUPM_MAX_HOST_HEADER_LENGTH));
}

UBYTE * DUPM_GetHostHeader(void)
{
    return f_host_header;
}

void DUPM_SetSSLCertPath(UBYTE *ssl_certificate_path)
{
    strncpy_s(f_ssl_certificate_path, DUPM_SSL_CERTIFICATE_PATH_LENGTH, ssl_certificate_path, strlen(ssl_certificate_path));
}

UBYTE * DUPM_GetSSLCertPath(void)
{
    return f_ssl_certificate_path;
}

void DUPM_SetSSLCipherList(UBYTE *ssl_cipher_list)
{
    strncpy_s(f_ssl_cipher_list, DUPM_SSL_CIPHER_LIST_LENGTH, ssl_cipher_list, strlen(ssl_cipher_list));
}

UBYTE * DUPM_GetSSLCipherList(void)
{
    return f_ssl_cipher_list;
}

void DUPM_SetSSLVersion(uint32_t ssl_version)
{
    f_ssl_version = ssl_version;
}

uint32_t DUPM_GetSSLVersion(void)
{
    return f_ssl_version;
}

void DUPM_SetTriggerCacheTimerInterval(ULONG trigger_cache_timer_interval)
{
    f_trigger_cache_timer_interval = trigger_cache_timer_interval;
}

ULONG DUPM_GetTriggerCacheTimerInterval(void)
{
    return f_trigger_cache_timer_interval;
}
#endif /* ENABLE_DUPMC */

#ifdef ENABLE_DUPM_CMDC_AGENT
/******************************************************************************
 *  Function Name : CopyUserRatingConfigToRequestNode
 *  Description   : Copies the user rating request to the request node
 *
 *  Parameters    : [in] source_prop_info => Source property info structure
 *                  [out] dest_prop_info => Destination property info structure
 *
 *  Changes       :
 *  Returns       : OK => Success else NOT_OK
 *****************************************************************************/
static STATUS CopyUserRatingConfigToRequestNode(DUPM_API_PROPERTY_INFO *source_prop_info,
                                                DUPM_API_PROPERTY_INFO *dest_prop_info)
{
    DUPM_API_USER_RATING_INFO *source_rating_info;
    DUPM_API_USER_RATING_INFO *dest_rating_info;
    ULONG total_memory_required = 0;
    UBYTE filter_cfg_idx = 0;
    UBYTE num_filter_configs = 0;
    UBYTE *memory_pointer = NULL;
    STATUS status = NOT_OK;

    /*Allocate all the required memory first*/
    /*For DUPM_API_USER_RATING_INFO*/
    total_memory_required += sizeof(DUPM_API_USER_RATING_INFO);
    /*For all the config filter_params list except the config filter data*/
    num_filter_configs = source_prop_info->property_data.user_rating_info->number_of_config;
    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CopyUserRatingConfigToRequestNode","Number of filter configs :%d",
                                                                                   num_filter_configs));
    total_memory_required += num_filter_configs * sizeof(DUPM_API_FILTER_CONFIG_PARAMS);
    source_rating_info = source_prop_info->property_data.user_rating_info;
    /*For all the indvidual config filter_params*/
    for(;filter_cfg_idx < num_filter_configs;filter_cfg_idx++)
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CopyUserRatingConfigToRequestNode","Filter type :%d",
                                                             source_rating_info->filter_params[filter_cfg_idx].filter_type));

        switch(source_rating_info->filter_params[filter_cfg_idx].filter_type)
        {
            case DUPM_API_FILTER_TYPE_CONTENT_IDENTIFIER:
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CopyUserRatingConfigToRequestNode","Filter value :%s",
                                               source_rating_info->filter_params[filter_cfg_idx].config_info.value.p_char_value));
                total_memory_required += (strlen((char *)source_rating_info->filter_params[filter_cfg_idx].config_info.value.p_char_value) + 1);
                break;
            case DUPM_API_FILTER_TYPE_PANEL_ID:
            case DUPM_API_FILTER_TYPE_PROFILE_ID:
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CopyUserRatingConfigToRequestNode","Filter value :%u",
                                               *(source_rating_info->filter_params[filter_cfg_idx].config_info.value.p_uint_value)));
                total_memory_required += sizeof(*(source_rating_info->filter_params[filter_cfg_idx].config_info.value.p_uint_value));
                break;
            default:
                break;
        }
    }

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CopyUserRatingConfigToRequestNode","Total memory required to be allocated :%u",
                                                                                  total_memory_required));

    /*Allocate the memory and assign it to to the root pointer*/
    dest_prop_info->property_data.user_rating_info = (DUPM_API_USER_RATING_INFO *)DUPMC_MALLOC(total_memory_required);
    if(dest_prop_info->property_data.user_rating_info != NULL)
    {
        memory_pointer = (UBYTE *)dest_prop_info->property_data.user_rating_info;
        dest_rating_info = dest_prop_info->property_data.user_rating_info;

        /*Assign the memory pointers to proper members*/
        memory_pointer += sizeof(DUPM_API_USER_RATING_INFO);

        /*Assign the rating value*/
        dest_rating_info->rating_value = source_rating_info->rating_value;

        dest_rating_info->number_of_config = num_filter_configs;
        dest_rating_info->filter_params = (DUPM_API_FILTER_CONFIG_PARAMS *)memory_pointer;
        memory_pointer += (num_filter_configs * sizeof(DUPM_API_FILTER_CONFIG_PARAMS));

        for(filter_cfg_idx = 0;filter_cfg_idx < num_filter_configs;filter_cfg_idx++)
        {
            dest_rating_info->filter_params[filter_cfg_idx].filter_type =
                                      source_rating_info->filter_params[filter_cfg_idx].filter_type;
            dest_rating_info->filter_params[filter_cfg_idx].config_info.num_of_values =
                                      source_rating_info->filter_params[filter_cfg_idx].config_info.num_of_values;

            switch(dest_rating_info->filter_params[filter_cfg_idx].filter_type)
            {
                case DUPM_API_FILTER_TYPE_CONTENT_IDENTIFIER:
                    dest_rating_info->filter_params[filter_cfg_idx].config_info.value.p_char_value = memory_pointer;
                    strcpy((char *)dest_rating_info->filter_params[filter_cfg_idx].config_info.value.p_char_value,
                           (char *)source_rating_info->filter_params[filter_cfg_idx].config_info.value.p_char_value);
                    memory_pointer += (strlen((char *)source_rating_info->filter_params[filter_cfg_idx].config_info.value.p_char_value) + 1);
                    break;
                case DUPM_API_FILTER_TYPE_PANEL_ID:
                case DUPM_API_FILTER_TYPE_PROFILE_ID:
                    dest_rating_info->filter_params[filter_cfg_idx].config_info.value.p_uint_value = (uint32_t *)memory_pointer;
                    *(dest_rating_info->filter_params[filter_cfg_idx].config_info.value.p_uint_value) =
                            *(source_rating_info->filter_params[filter_cfg_idx].config_info.value.p_uint_value);
                    memory_pointer += sizeof(*(source_rating_info->filter_params[filter_cfg_idx].config_info.value.p_uint_value));
                    break;
                default:
                    break;
            }
        }
        status = OK;
    }
    return status;
}

/******************************************************************************
 *  Function Name : CopyUserRatingPostConfigToRequestNode
 *  Description   : Copies the user rating post request to the request node
 *
 *  Parameters    : [in] source_prop_info => Source property info structure
 *                  [out] dest_prop_info => Destination property info structure
 *
 *  Changes       :
 *  Returns       : OK => Success else NOT_OK
 *****************************************************************************/
static STATUS CopyUserRatingPostConfigToRequestNode(DUPM_API_PROPERTY_INFO *source_prop_info,
                                                DUPM_API_PROPERTY_INFO *dest_prop_info)
{
    DUPM_API_USER_RATING_POST_INFO *source_rating_info;
    DUPM_API_USER_RATING_POST_INFO *dest_rating_info;
    ULONG total_memory_required = 0;
    UBYTE filter_cfg_idx = 0;
    UBYTE num_filter_configs = 0;
    UBYTE *memory_pointer = NULL;
    STATUS status = NOT_OK;

    /*Allocate all the required memory first*/
    /*For DUPM_API_USER_RATING_POST_INFO*/

    total_memory_required += sizeof(DUPM_API_USER_RATING_POST_INFO);
    /*For all the config filter_params list except the config filter data*/

    num_filter_configs = source_prop_info->property_data.user_rating_post_info->number_of_config;
    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CopyUserRatingPostConfigToRequestNode","Number of filter configs :%d",
                                                                                   num_filter_configs));
    total_memory_required += num_filter_configs * sizeof(DUPM_API_FILTER_CONFIG_PARAMS);
    source_rating_info = source_prop_info->property_data.user_rating_post_info;
    /*For all the indvidual config filter_params*/

    for(;filter_cfg_idx < num_filter_configs;filter_cfg_idx++)
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CopyUserRatingPostConfigToRequestNode","Filter type :%d",
                                                             source_rating_info->filter_params[filter_cfg_idx].filter_type));

        switch(source_rating_info->filter_params[filter_cfg_idx].filter_type)
        {
            case DUPM_API_FILTER_TYPE_CONTENT_IDENTIFIER:
            case DUPM_API_FILTER_TYPE_CLIENT_ID:
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CopyUserRatingPostConfigToRequestNode","Filter value :%s",
                                               source_rating_info->filter_params[filter_cfg_idx].config_info.value.p_char_value));
                total_memory_required += (strlen((char *)source_rating_info->filter_params[filter_cfg_idx].config_info.value.p_char_value) + 1);
                break;
            case DUPM_API_FILTER_TYPE_PANEL_ID:
            case DUPM_API_FILTER_TYPE_PROFILE_ID:
            case DUPM_API_FILTER_TYPE_STAR_RATING_VALUE:
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CopyUserRatingPostConfigToRequestNode","Filter value :%u",
                                               *(source_rating_info->filter_params[filter_cfg_idx].config_info.value.p_uint_value)));
                total_memory_required += sizeof(*(source_rating_info->filter_params[filter_cfg_idx].config_info.value.p_uint_value));
                break;
            case DUPM_API_FILTER_TYPE_LIKE_OR_DISLIKE_BOOLEAN:
                DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CopyUserRatingPostConfigToRequestNode","Filter value :%u",
                                                *(source_rating_info->filter_params[filter_cfg_idx].config_info.value.p_uint_value)));
                total_memory_required += sizeof(*(source_rating_info->filter_params[filter_cfg_idx].config_info.value.p_uint_value));
                break;
            default:
                break;
        }
    }

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CopyUserRatingPostConfigToRequestNode","Total memory required to be allocated :%u",
                                                                                  total_memory_required));

    /*Allocate the memory and assign it to to the root pointer*/
    dest_prop_info->property_data.user_rating_post_info = (DUPM_API_USER_RATING_POST_INFO *)DUPMC_MALLOC(total_memory_required);
    if(dest_prop_info->property_data.user_rating_post_info != NULL)
    {
        memory_pointer = (UBYTE *)dest_prop_info->property_data.user_rating_post_info;
        dest_rating_info = dest_prop_info->property_data.user_rating_post_info;

        /*Assign the memory pointers to proper members*/
        memory_pointer += sizeof(DUPM_API_USER_RATING_POST_INFO);
        /*Assign the rating value*/

        dest_rating_info->number_of_config = num_filter_configs;
        dest_rating_info->filter_params = (DUPM_API_FILTER_CONFIG_PARAMS *)memory_pointer;
        memory_pointer += (num_filter_configs * sizeof(DUPM_API_FILTER_CONFIG_PARAMS));

        for(filter_cfg_idx = 0;filter_cfg_idx < num_filter_configs;filter_cfg_idx++)
        {
            dest_rating_info->filter_params[filter_cfg_idx].filter_type =
                                      source_rating_info->filter_params[filter_cfg_idx].filter_type;
            dest_rating_info->filter_params[filter_cfg_idx].config_info.num_of_values =
                                      source_rating_info->filter_params[filter_cfg_idx].config_info.num_of_values;

            switch(dest_rating_info->filter_params[filter_cfg_idx].filter_type)
            {
                case DUPM_API_FILTER_TYPE_CONTENT_IDENTIFIER:
                case DUPM_API_FILTER_TYPE_CLIENT_ID:
                    dest_rating_info->filter_params[filter_cfg_idx].config_info.value.p_char_value = memory_pointer;
                    strcpy((char *)dest_rating_info->filter_params[filter_cfg_idx].config_info.value.p_char_value,
                           (char *)source_rating_info->filter_params[filter_cfg_idx].config_info.value.p_char_value);
                    memory_pointer += (strlen((char *)source_rating_info->filter_params[filter_cfg_idx].config_info.value.p_char_value) + 1);
                    break;
                case DUPM_API_FILTER_TYPE_PANEL_ID:
                case DUPM_API_FILTER_TYPE_PROFILE_ID:
                case DUPM_API_FILTER_TYPE_STAR_RATING_VALUE:
                case DUPM_API_FILTER_TYPE_LIKE_OR_DISLIKE_BOOLEAN:
                    dest_rating_info->filter_params[filter_cfg_idx].config_info.value.p_uint_value = (uint32_t *)memory_pointer;
                    *(dest_rating_info->filter_params[filter_cfg_idx].config_info.value.p_uint_value) =
                            *(source_rating_info->filter_params[filter_cfg_idx].config_info.value.p_uint_value);
                    memory_pointer += sizeof(*(source_rating_info->filter_params[filter_cfg_idx].config_info.value.p_uint_value));
                    break;
                 default:
                    break;
            }
        }
        status = OK;
    }
    return status;
}
#endif

/******************************************************************************
 *  Function Name : GetPropertyRequestMode
 *  Description   : Gets the response mode for the property requested
 *
 *  Parameters    : [in] prop => Requested property
 *
 *  Changes       :
 *  Returns       : Async or Sync mode
 *****************************************************************************/
UBYTE GetPropertyRequestMode(DUPM_API_PROPERTY prop, DUPM_API_OPERATION_FLAG operation_flag)
{
    UBYTE prop_req_mode = DUPM_ASYNC_MODE_REQUEST;

    switch(prop)
    {
        case DUPM_API_PROPERTY_USER_RATING:
        case DUPM_API_PROPERTY_USER_RATING_POST:
        case DUPM_API_PROPERTY_SYNCHRONIZE_FAVOURITE:
            prop_req_mode = DUPM_ASYNC_MODE_REQUEST;
            break;
        case DUPM_API_PROPERTY_PROVISIONING_INFO:
        {
            if (operation_flag == DUPM_API_OPERATION_FLAG_MOST_RECENT)
            {
                prop_req_mode = DUPM_ASYNC_MODE_FORCED_SERVER_REQUEST;
            }
            else
            {
                prop_req_mode = DUPM_SYNC_MODE_REQUEST;
            }
        }
            break;
        default:
            break;
    }
    return prop_req_mode;
}


/******************************************************************************
 *  Function Name : FreeRequestNodeMemory
 *  Description   : Frees all the dynamically allocated memory from the request node data
 *
 *  Parameters    : [in] request_node => Request node data
 *
 *  Changes       :
 *  Returns       : None
 *****************************************************************************/
void FreeRequestNodeMemory(DUPM_CLIENT_REQUEST_NODE *request_node)
{
    uint32_t prop_idx= 0;
    DUPM_API_PROPERTY_INFO *prop_info_list = request_node->property_request;

    for(;prop_idx < request_node->num_of_prop_requested;prop_idx++,prop_info_list++)
    {
        /*Free the memory allocated for individual property info. As the property info data is stored
          as union pointers, doesn't matter which element is freed, All members point to same memory location*/
        if(prop_info_list->property_data.provisioning_info_list!= NULL)
        {
            DUPMC_FREE(prop_info_list->property_data.provisioning_info_list);
        }
    }

    /*Free the property info list*/
    DUPMC_FREE(request_node->property_request);

    /*Free the request node*/
    DUPMC_FREE(request_node);
}

/******************************************************************************
 *  Function Name : GetNumberofAsyncProps
 *  Description   : Retuns the number or properties whose response would be retuned
 *                  in async mode
 *
 *  Parameters    : [in] request => Propety request structure
 *
 *  Changes       :
 *  Returns       : Number of async properties
 *****************************************************************************/
static uint32_t GetNumberofAsyncProps(DUPM_API_PROPERTY_REQUEST *request)
{
    ULONG prop_idx = 0;
    uint32_t num_async_props = 0;
    UBYTE prop_req_mode;

    for(;prop_idx < request->num_of_property;prop_idx++)
    {
        prop_req_mode = GetPropertyRequestMode(request->property_info[prop_idx].type, request->operation_flag);
        if((prop_req_mode == DUPM_ASYNC_MODE_REQUEST) || (prop_req_mode == DUPM_ASYNC_MODE_FORCED_SERVER_REQUEST))
        {
            num_async_props++;
        }
    }
    return num_async_props;
}

/******************************************************************************
 *  Function Name : GetNumberOfPropRequests
 *  Description   : Gets the number of properties requested for a specific reponse mode
 *
 *  Parameters    : [in] prop_req_mode => Request mode
 *                  [in] request => Request structure
 *
 *  Changes       :
 *  Returns       : Number of properties
 *****************************************************************************/
static uint32_t GetNumberOfPropRequests(UBYTE prop_req_mode,DUPM_API_PROPERTY_REQUEST *request)
{
    uint32_t num_prop_reqs = 0;
    if((prop_req_mode == DUPM_SYNC_MODE_REQUEST)||(prop_req_mode == DUPM_ASYNC_MODE_REQUEST))
    {
        num_prop_reqs = request->num_of_property;
    }
    else if(prop_req_mode & DUPM_SYNC_MODE_REQUEST)
    {
        num_prop_reqs = GetNumberofAsyncProps(request);
    }
    return num_prop_reqs;
}

/******************************************************************************
 *  Function Name : CopyPropertyRequiredInfo
 *  Description   : Copies the property request information for further processing
 *
 *  Parameters    : [in] request => Request structure
 *                  [out] property_info_list => Request node property info list
 *
 *  Changes       :
 *  Returns       : OK => Success else NOT_OK
 *****************************************************************************/
static STATUS CopyPropertyRequiredInfo(DUPM_API_PROPERTY_INFO *property_info_list,DUPM_API_PROPERTY_REQUEST *request)
{
    uint32_t property_idx = 0;
    STATUS status = NOT_OK;
    /*Copy the property list from the client to the property list buffer,
      as the property information request would be returned asynchrounously here*/
    /*Allocate memory for the individual property info data into the request node*/
    for(;property_idx < request->num_of_property;property_idx++,property_info_list++)
    {
        property_info_list->type = request->property_info[property_idx].type;
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_AddPropertyRequest","Property type: %d",property_info_list->type));
        switch(property_info_list->type)
        {
#ifdef ENABLE_DUPMC
            case DUPM_API_PROPERTY_PROVISIONING_INFO:
                status = CopyReqProvisionInfoToRequestNode(property_info_list,&(request->property_info[property_idx]));
                break;
#endif
#ifdef ENABLE_DUPM_CMDC_AGENT
            case DUPM_API_PROPERTY_USER_RATING:
                status = CopyUserRatingConfigToRequestNode(&(request->property_info[property_idx]),property_info_list);
                break;
            case DUPM_API_PROPERTY_USER_RATING_POST:
                status = CopyUserRatingPostConfigToRequestNode(&(request->property_info[property_idx]),property_info_list);
                break;
#endif
            default:
                break;
        }

        if(status != OK)
        {
            /*Break here as the request will not be processed*/
            break;
        }
    }
    return status;
}

/******************************************************************************
 *  Function Name : DUPM_AddPropertyRequest
 *  Description   : Adds a property request to request list for processing
 *
 *  Parameters    : [in] request => Request structure
 *                  [in] Clbk => Response callback
 *                  [in] prop_req_mode => property request mode
 *                  [out] request_handle => Request handle
 *
 *  Changes       :
 *  Returns       : OK => Success else NOT_OK
 *****************************************************************************/
SYSTEM_STATUS DUPM_AddPropertyRequest(DUPM_API_PROPERTY_REQUEST *request,DUPM_API_ResponseListenerCb Clbk,
                                      DUPM_API_HANDLE *request_handle,UBYTE prop_req_mode)
{
    SYSTEM_STATUS ret_status = SYSTEM_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    STATUS status = NOT_OK;
    DUPM_CLIENT_REQUEST_NODE *client_request_node = NULL;
    DUPM_API_PROPERTY_INFO *property_info_list = NULL;
    uint32_t property_info_buffer_size = 0;
    bool is_list_full = false;

    /* Create a node and add it to the list */
    sys_status = SYSTEMUTIL_DLIST_IsFull(f_dupm_request_list,&is_list_full);
    if(SYSTEM_STATUS_IS_OK(sys_status) && (is_list_full == false))
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_AddPropertyRequest","Adding request to request list"));

        client_request_node = (DUPM_CLIENT_REQUEST_NODE *)DUPMC_MALLOC(sizeof(DUPM_CLIENT_REQUEST_NODE));

        /*Allocate the memory for storing the property info*/
        property_info_buffer_size = request->num_of_property * sizeof(DUPM_API_PROPERTY_INFO);
        property_info_list = (DUPM_API_PROPERTY_INFO *)DUPMC_MALLOC(property_info_buffer_size);

        if((client_request_node != NULL)&&(property_info_list != NULL))
        {
            DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_AddPropertyRequest","Property info buffer size: %d",
                                                                                 property_info_buffer_size));
            /*Memset the property buffer*/
            memset(property_info_list,0x0,property_info_buffer_size);

            client_request_node->property_request = property_info_list;
            client_request_node->request_handle = (DUPM_API_HANDLE)client_request_node;
            client_request_node->operation_type = request->operation_type;
            client_request_node->client_res_cb = Clbk;
            client_request_node->num_of_prop_received = 0;
            /*If the requested property contins both SYNC and ASYNC properties, only the ASYNC properties should
              be requested to the server and the SYNC property information should be filled from cache*/
            client_request_node->num_of_prop_requested = GetNumberOfPropRequests(prop_req_mode,request);
            client_request_node->prop_req_mode = prop_req_mode;

            status = CopyPropertyRequiredInfo(property_info_list,request);
            if(status == OK)
            {
                status = AddRequestToListAndPerform(client_request_node);
                if(status == OK)
                {
                    *request_handle = (DUPM_API_HANDLE)client_request_node;
                    ret_status = SYSTEM_STATUS_OK;
                }
            }
            if(status != OK)
            {
                FreeRequestNodeMemory(client_request_node);
            }
        }
        else
        {
            if(client_request_node != NULL)
            {
                DUPMC_FREE(client_request_node);
            }
            if(property_info_list != NULL)
            {
                DUPMC_FREE(property_info_list);
            }
        }
    }
    else
    {
        DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_AddPropertyRequest","Request list full"));
    }

    DUPM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"DUPM_AddPropertyRequest","Return Status: %d",ret_status));

    return ret_status;
}

