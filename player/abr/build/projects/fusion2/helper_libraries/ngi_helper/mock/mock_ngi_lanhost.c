/**
 ******************************************************************
 * @file mock_ngi_deviceinfo.c
 *
 * Copyright (c) NDS Limited 2010
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 ******************************************************************
 */
#include <stdio.h>
#include <pthread.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>
#include <poll.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <assert.h>
#include <arpa/inet.h>
#include <string.h>
#include <netinet/in.h>
 
#include <nds/ngi_lanhost.h>
#include "mock_ngi_overview.h"
#include "mock_ngi_lanhost.h"
#include "extractLanhost.h"
#include "mocks_priv.h"
#include "mocks_priv.h"
#include "ngi_mock_dynamic.h"
#include "singleLinkList.h"

extern NGI_STATE mock_ngi_state;
extern NGILANHostDHCPServer gDefaultLANHostDHCPServer;
extern NGIDHCPAlgInfo gDefaultDHCPAlgInfo;

#define TRUE 1
#define FALSE 0
#define NGI_LANHOST_ALL_FEATURE_BITS  \
        (NGI_LANHOST_FEATURE_IP_ADDRESS_CONFIGURATION) | \
        (NGI_LANHOST_FEATURE_DHCPS_CONFIGURATION | NGI_LANHOST_FEATURE_DHCPS_PREASSIGNED_ADDRESSES) | \
        (NGI_LANHOST_FEATURE_DHCP_ALG_METHODS | NGI_LANHOST_FEATURE_DHCP_ALG_SEARCH_METHODS)


int verify_requested_configuration(int numSupportedDHCPAlgDevices,int numReqDevices,  \
    NGIDHCPAlgDeviceInfo *reqDev,NGIDHCPAlgDeviceInfo *suppDev);

#ifdef NGI_MOCKS_DEBUG
void printLanhostCapabilities(NGILANHostCapabilities *capabilities)
{
    int i;
    
    printf("features = 0x%x\n",capabilities->features);
    printf("ipConfigurationMaxNb = %d\n",capabilities->ipConfigurationMaxNb);
    printf("maxDHCPAlgDevicesInConfig = %d\n",capabilities->maxDHCPAlgDevicesInConfig);
    printf("numSupportedDHCPAlgDevices = %d\n",capabilities->numSupportedDHCPAlgDevices);
    for(i=0;i<capabilities->numSupportedDHCPAlgDevices;i++)
        printf("handle = %d configMethod = %d\n",capabilities->supportedDHCPAlgDevices[i].device.handle, capabilities->supportedDHCPAlgDevices[i].configMethod);
    printf("\n\n");
}
void printDHCPServerConfig(NGILANHostDHCPServer *dhcpServerConfig)
{
    int i;

    printf("enable = %d\n",dhcpServerConfig->enable);
    printf("prefixLength = %d\n",dhcpServerConfig->prefixLength);
    for(i=0;i<NGI_LANHOST_DNSSRV_MAX_NB;i++)
    {
        printf("DNSServer index = %d\n",i);
        print_NGIIpAddress(&(dhcpServerConfig->DNSServers[i]));
    }
    printf("domainName = %s\n",dhcpServerConfig->domainName);
    printf("minAddress ...\n");
    print_NGIIpAddress(&(dhcpServerConfig->minAddress));
    printf("maxAddress ...\n");
    print_NGIIpAddress(&(dhcpServerConfig->maxAddress));
    for(i=0;i<NGI_LANHOST_ROUTERS_MAX_NB;i++)
    {
        printf("IPRouters index = %d\n",i);
        print_NGIIpAddress(&(dhcpServerConfig->IPRouters[i]));
    }
    printf("DHCPLeaseTime = %d seconds\n",dhcpServerConfig->DHCPLeaseTime);
}
void print_ip_interface(NGILANHostIPInterface *ipInterface)
{
        printf("\n Printing IP interface ...\n");
        print_NGIIpAddress(&(ipInterface->ipAddress));
        printf("prefixLength = %d\n",ipInterface->prefixLength);
        printf("addressingType = %d\n",ipInterface->addressingType);
}
void print_all_ip_interfaces(NGILANHostIPInterface *ipInterfaces,uint32_t arraySize,uint32_t list_size)
{
    int elem_count;

    printf("arraySize = %d list_size = %d\n",arraySize,list_size);
    for(elem_count = 0;elem_count < arraySize && elem_count <= list_size;elem_count++)
    {
        print_ip_interface(&ipInterfaces[elem_count]);
    }  
    printf("\n\n");    
}

void print_all_preassigned_addr_entries(NGIDHCPServerPreassignedAddr *preassignation,uint32_t arraySize,uint32_t list_size)
{
    int elem_count,i;

    printf("arraySize = %d list_size = %d\n",arraySize,list_size);
    for(elem_count = 1;elem_count <= arraySize && elem_count <= list_size;elem_count++)
    {
           print_NGIIpAddress(&(preassignation[elem_count-1].ipAddress));
            for(i=0;i<6;i++)
            {
                printf("0x%x  ",preassignation[elem_count-1].macAddress[i]);
            }
            printf("\n\n");
           
    } 
    
}
#if 0
void print_ALG_config(NGIDHCPAlgConfig *clientConfig)
{
    int i;

    printf("useLastSearch = %s\n",clientConfig->useLastSearch);
    printf("isEnabled = %d\n",clientConfig->isEnabled);
    printf("numDevices = %d\n",clientConfig->numDevices);
    for(i=0;i<clientConfig->numDevices;i++)
        printf("device = %d configMethod = %d\n",clientConfig->devices[i].device.handle,clientConfig->devices[i].configMethod);

}
#endif
void print_ALG_info(NGIDHCPAlgInfo *clientInfo)
{
    int i;

    printf("Printing Home Network Client INfo ...\n");

    printf("status = %d\n",clientInfo->status);
    print_NGIIpAddress(&(clientInfo->dhcpServerAddr));
    printf("isEnabled = %d\n",clientInfo->isEnabled);
    printf("currentActiveDevice = %d\n",clientInfo->currentActiveDevice.handle);
    printf("numConfiguredDevices = %d\n",clientInfo->numConfiguredDevices);
    for(i=0;i<clientInfo->numConfiguredDevices;i++)
    {
        printf("device = %d configMethod = %d\n",clientInfo->configuredDevices[i].device.handle,clientInfo->configuredDevices[i].configMethod);
    }

}
void print_searchStatus(NGIDHCPAlgSearchStatus *searchStatus)
{
    printf("Printing search status ...\n"); 
    
    printf("device = %d\n",searchStatus->device.device.handle);
    printf("configMethod = %d\n",searchStatus->device.configMethod);
    printf("search status = %d\n",searchStatus->status);
    printf("Printing DHCP server address...\n");
    print_NGIIpAddress(&(searchStatus->dhcpServerAddr));

}
#endif

NGI_STATUS ngi_lanhost_get_default_params()
{
    NGI_STATUS status = NGI_STATUS_FAILURE;
    ngi_get_lanhost_request_t ngi_request;
    ngi_get_lanhost_response_t ngi_response;
    
    NGI_MOCKS_ENTER();

    memset(&ngi_request,0,sizeof(ngi_get_lanhost_request_t));
    memset(&ngi_response,0,sizeof(ngi_get_lanhost_response_t));
    
    status = get_lanhost_config("ngi_lanhost_get_default_params", &ngi_request, &ngi_response);
    NGI_MOCKS_INFO(("The value of state as read from the ngi_lanhost.json file = 0x%x ", status));
    
    NGI_MOCKS_EXIT(status);
    return status;    
}

/* Retrieve the capabilities of the LAN Host. */
NGI_STATUS ngi_lanhost_get_capabilities_func(
        const NGIDevice * dev, 
        NGILANHostCapabilities * const capabilities)
{

    NGI_STATUS status = NGI_STATUS_FAILURE;
    NGI_SERVICE_STATE_T *service = NULL;
    ngi_get_lanhost_request_t ngi_request;
    ngi_get_lanhost_response_t ngi_response;
    NGI_DEVICE_STATE_T *device_state = NULL;
    
    NGI_MOCKS_ENTER();

    memset(&ngi_request,0,sizeof(ngi_get_lanhost_request_t));
    memset(&ngi_response,0,sizeof(ngi_get_lanhost_response_t));

    /* Check if device is connected and services related to device has been queried
     */
    if(mock_ngi_state & NGI_STATE_CONNECTED)
    {
        /*Check if vt table has been obtained for device_info service */
        service = get_service_state(NGI_SERVICE_LAN_HOST_CONFIG);
        if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
        {
            device_state = get_device_from_list_by_value(*dev);  

            if(device_state == NULL)
            {
                NGI_MOCKS_ERROR(("Call ngi_get_device, before calling ngi_lanhost_get_capabilities.\n"));
                return NGI_STATUS_FAILURE;
            }
            
	        status = mock_ngi_get_dynamic_value(MOCK_NGI_VALUES_LANHOST_CAPABILITIES,(void *)dev,&(ngi_response.get_capabilities.capabilities));

            if(status != NGI_STATUS_OK)
            {
                ngi_request.get_capabilities.dev = *dev;

                status = get_lanhost_config("ngi_lanhost_get_capabilities", &ngi_request, &ngi_response);
                NGI_MOCKS_INFO(("The value of state as read from the ngi_lanhost.json file = 0x%x ", status));
            }
            if(status == NGI_STATUS_OK)
            {
                if(ngi_response.get_capabilities.capabilities.numSupportedDHCPAlgDevices > NGI_DHCP_ALG_DEVICE_MAX_NB)
                {
                    status = NGI_STATUS_FAILURE;
                    return status;
                }                    

                memcpy(capabilities,&(ngi_response.get_capabilities.capabilities),sizeof(NGILANHostCapabilities));

                capabilities->features = (capabilities->features & (NGI_LANHOST_ALL_FEATURE_BITS));

                if(capabilities->maxDHCPAlgDevicesInConfig > capabilities->numSupportedDHCPAlgDevices)
                {
                    capabilities->maxDHCPAlgDevicesInConfig = capabilities->numSupportedDHCPAlgDevices;
                } 
                
                NGI_MOCKS_INFO(("Device's lanhost capabilities = 0x%x",capabilities->features));
                
                memcpy(&(device_state->lanhostDeviceParams.capabilities),capabilities,  \
                        sizeof(NGILANHostCapabilities));

                memcpy(&(device_state->lanhostDeviceParams.dhcpServerConfig),&gDefaultLANHostDHCPServer, \
                    sizeof(NGILANHostDHCPServer));

                memcpy(&(device_state->lanhostDeviceParams.clientInfo),&gDefaultDHCPAlgInfo, \
                    sizeof(NGIDHCPAlgInfo));
                
                device_state->state |= NGI_STATE_DEVICE_LANHOST_CAPABILITIES_OBTAINED;
                #ifdef NGI_MOCKS_DEBUG
                NGI_MOCKS_INFO(("Printing Lanhost capabilities for device = %d ...\n",dev->handle));
                printLanhostCapabilities(capabilities);  
                NGI_MOCKS_INFO(("Printing Default DHCP Server Address...\n"));
                printDHCPServerConfig(&gDefaultLANHostDHCPServer);
                NGI_MOCKS_INFO(("Printing Default DHCPAlgInfo...\n"));
                print_ALG_info(&gDefaultDHCPAlgInfo);                
                #endif
                
            }
        }     
        else
        {
             NGI_MOCKS_INFO(("NGI_SERVICE_LAN_HOST_CONFIG is not supported."));            
        } 
    }
    NGI_MOCKS_EXIT(status);
    return status;
}

/* Set the DHCP Server configuration. */
NGI_STATUS ngi_lanhost_set_dhcp_server_config_func (
					const NGIDevice *dev, 
					const NGILANHostDHCPServer *conf)
{

    NGI_STATUS status = NGI_STATUS_FAILURE;
    NGI_SERVICE_STATE_T *service = NULL;
    ngi_get_lanhost_request_t ngi_request;
    ngi_get_lanhost_response_t ngi_response;    
    NGI_DEVICE_STATE_T *device_state = NULL;

    NGI_MOCKS_ENTER();

    memset(&ngi_request,0,sizeof(ngi_get_lanhost_request_t));
    memset(&ngi_response,0,sizeof(ngi_get_lanhost_response_t));
    /* Check if device is connected and services related to device has been queried
     */
    if(mock_ngi_state & NGI_STATE_CONNECTED)
    {
        /*Check if vt table has been obtained for device_info service */
        service = get_service_state(NGI_SERVICE_LAN_HOST_CONFIG);
        if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
        {
            device_state = get_device_from_list_by_value(*dev);
            if(device_state == NULL)
            {
                NGI_MOCKS_ERROR(("Call ngi_get_device, before calling set_dhcp_server_config.\n"));
                return NGI_STATUS_FAILURE;
            }
            
            if((device_state->state & NGI_STATE_DEVICE_LANHOST_CAPABILITIES_OBTAINED) && \
                    (device_state->lanhostDeviceParams.capabilities.features & NGI_LANHOST_FEATURE_DHCPS_CONFIGURATION))
                /* The capabilities of the LAN HOST device have been queried and DHCP Server 
                Configuration is supported.*/
            {
                ngi_request.set_dhcp_server_config.dev = *dev;

                status = get_lanhost_config("ngi_lanhost_set_dhcp_server_config", &ngi_request, &ngi_response);
                NGI_MOCKS_INFO(("The value of state as read from the ngi_lanhost.json file = 0x%x ", status));

                if(status == NGI_STATUS_OK)
                {
                    memcpy(&(device_state->lanhostDeviceParams.dhcpServerConfig),conf,sizeof(NGILANHostDHCPServer));
                }
            }
            else
            {
                 NGI_MOCKS_INFO(("NOT_SUPPORTED: device_state->state = 0x%x capabilities.features = 0x%x", \
                    device_state->state,device_state->lanhostDeviceParams.capabilities.features));                            
            }            
        }
        else
        {
             NGI_MOCKS_INFO(("NGI_SERVICE_LAN_HOST_CONFIG is not supported."));            
        } 
    }
    NGI_MOCKS_EXIT(status);
    return status;
}



/* Retrieve the DHCP Server configuration. */
 NGI_STATUS ngi_lanhost_get_dhcp_server_config_func (
					const NGIDevice *dev, 
					NGILANHostDHCPServer *const conf)
{

    NGI_STATUS status = NGI_STATUS_FAILURE;
    NGI_SERVICE_STATE_T *service = NULL;
    ngi_get_lanhost_request_t ngi_request;
    ngi_get_lanhost_response_t ngi_response;    
    NGI_DEVICE_STATE_T *device_state = NULL;

    NGI_MOCKS_ENTER();

    memset(&ngi_request,0,sizeof(ngi_get_lanhost_request_t));
    memset(&ngi_response,0,sizeof(ngi_get_lanhost_response_t));
    /* Check if device is connected and services related to device has been queried
     */
    if(mock_ngi_state & NGI_STATE_CONNECTED)
    {
        /*Check if vt table has been obtained for device_info service */
        service = get_service_state(NGI_SERVICE_LAN_HOST_CONFIG);
        if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
        {
            NGI_MOCKS_INFO(("input device handle = %d",dev->handle));
            
            device_state = get_device_from_list_by_value(*dev);
            if(device_state == NULL)
            {
                NGI_MOCKS_ERROR(("Call ngi_get_device, before calling get_dhcp_server_config.\n"));
                return NGI_STATUS_FAILURE;
            }
            
            ngi_request.get_dhcp_server_config.dev = *dev;

            status = get_lanhost_config("ngi_lanhost_get_dhcp_server_config", &ngi_request, &ngi_response);
            NGI_MOCKS_INFO(("The value of state as read from the ngi_lanhost.json file = 0x%x ", status));

            if(status == NGI_STATUS_OK)
            {
                memcpy(conf,&(device_state->lanhostDeviceParams.dhcpServerConfig),sizeof(NGILANHostDHCPServer));
                #ifdef NGI_MOCKS_DEBUG
                printDHCPServerConfig(conf);
                #endif
            }            
        }
        else
        {
             NGI_MOCKS_INFO(("NGI_SERVICE_LAN_HOST_CONFIG is not supported."));            
        }        
    }
    NGI_MOCKS_EXIT(status);
    return status;
}

/* Retrieve the number of DHCP pre-assigned addresses on this connection instance. */				
 NGI_STATUS ngi_lanhost_get_preassigned_addr_num_entries_func (
					const NGIDevice * dev,
					uint32_t *const nbEntries)
{

    NGI_STATUS status = NGI_STATUS_FAILURE;
    NGI_SERVICE_STATE_T *service = NULL;
    ngi_get_lanhost_request_t ngi_request;
    ngi_get_lanhost_response_t ngi_response;    
    NGI_DEVICE_STATE_T *device_state = NULL;
    int list_size;

    NGI_MOCKS_ENTER();

    memset(&ngi_request,0,sizeof(ngi_get_lanhost_request_t));
    memset(&ngi_response,0,sizeof(ngi_get_lanhost_response_t));
    /* Check if device is connected and services related to device has been queried
     */
    if(mock_ngi_state & NGI_STATE_CONNECTED)
    {
        /*Check if vt table has been obtained for device_info service */
        service = get_service_state(NGI_SERVICE_LAN_HOST_CONFIG);
        if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
        {
            device_state = get_device_from_list_by_value(*dev);
            if(device_state == NULL)
            {
                NGI_MOCKS_ERROR(("Call ngi_get_device, before calling get_preassigned_addr_num_entries.\n"));
                return NGI_STATUS_FAILURE;
            }
            
            if((device_state->state & NGI_STATE_DEVICE_LANHOST_CAPABILITIES_OBTAINED) && \
                    (device_state->lanhostDeviceParams.capabilities.features & NGI_LANHOST_FEATURE_DHCPS_PREASSIGNED_ADDRESSES))
                /* The capabilities of the LAN HOST device have been queried and DHCP Server 
                Configuration and IP addresses pre-assignation are supported.*/
            {
                ngi_request.get_preassigned_addr_num_entries.dev = *dev;

                status = get_lanhost_config("ngi_lanhost_get_preassigned_addr_num_entries", &ngi_request, &ngi_response);
                NGI_MOCKS_INFO(("The value of state as read from the ngi_lanhost.json file = 0x%x ", status));

                if(status == NGI_STATUS_OK)
                {
                    get_list_size(device_state->lanhostDeviceParams.preassignedAddressListHead,list_size);                
                    *nbEntries = list_size;
                    NGI_MOCKS_INFO(("Number of pre-assinged addresses = %d",*nbEntries));
                    /*Set the device state as the number of port mapping entries has been queried*/
                    device_state->state |= NGI_STATE_DEVICE_LANHOST_NUMBER_OF_PREASSIGNED_ADDRESSES_OBTAINED;
                    
                }
            }   
            else
            {
                 NGI_MOCKS_INFO(("NOT_SUPPORTED: device_state->state = 0x%x capabilities.features = 0x%x", \
                    device_state->state,device_state->lanhostDeviceParams.capabilities.features));                            
            }            
        }
        else
        {
             NGI_MOCKS_INFO(("NGI_SERVICE_LAN_HOST_CONFIG is not supported."));            
        }        
    }
    

    NGI_MOCKS_EXIT(status);
    return status;
}

/* Retrieve all DHCP pre-assigned address entries. */
 NGI_STATUS ngi_lanhost_get_preassigned_addr_entries_func (
					const NGIDevice * dev,
					NGIDHCPServerPreassignedAddr *const preassignation,
					uint32_t nbEntries)
{

    NGI_STATUS status = NGI_STATUS_FAILURE;
    NGI_SERVICE_STATE_T *service = NULL;
    ngi_get_lanhost_request_t ngi_request;
    ngi_get_lanhost_response_t ngi_response;    
    NGI_DEVICE_STATE_T *device_state = NULL;
    int elem_count,list_size;
    NGIDHCPServerPreassignedAddr *pPreassignation = NULL;

    NGI_MOCKS_ENTER();

    memset(&ngi_request,0,sizeof(ngi_get_lanhost_request_t));
    memset(&ngi_response,0,sizeof(ngi_get_lanhost_response_t));
    /* Check if device is connected and services related to device has been queried
     */
    if(mock_ngi_state & NGI_STATE_CONNECTED)
    {
        /*Check if vt table has been obtained for device_info service */
        service = get_service_state(NGI_SERVICE_LAN_HOST_CONFIG);
        if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
        {
            device_state = get_device_from_list_by_value(*dev);            
            if(device_state == NULL)
            {
                NGI_MOCKS_ERROR(("Call ngi_get_device, before calling get_all_preassigned_addr_entries.\n"));
                return NGI_STATUS_FAILURE;
            }
            
                /* The capabilities of the LAN HOST device have been queried and DHCP Server 
                Configuration and IP addresses pre-assignation are supported.*/
            if((device_state->state & NGI_STATE_DEVICE_LANHOST_CAPABILITIES_OBTAINED) && \
                    (device_state->state & NGI_STATE_DEVICE_LANHOST_NUMBER_OF_PREASSIGNED_ADDRESSES_OBTAINED))
            {
                get_list_size(device_state->lanhostDeviceParams.preassignedAddressListHead,list_size);
                if(list_size >= 1)
                {
                    ngi_request.get_all_preassigned_addr_entries.dev = *dev;

                    status = get_lanhost_config("ngi_lanhost_get_preassigned_addr_entries", &ngi_request, &ngi_response);
                    NGI_MOCKS_INFO(("The value of state as read from the ngi_lanhost.json file = 0x%x ", status));

                    if(status == NGI_STATUS_OK)
                    {
                        for(elem_count = 1;elem_count <= nbEntries && elem_count <= list_size;elem_count++)
                        {
                            get_element_from_list_by_index(elem_count,device_state->lanhostDeviceParams.preassignedAddressListHead,pPreassignation,NGIDHCPServerPreassignedAddr);
                            memcpy(&(preassignation[elem_count-1]),pPreassignation,sizeof(NGIDHCPServerPreassignedAddr));
                            
                               
                        } 
                        #ifdef NGI_MOCKS_DEBUG
                        print_all_preassigned_addr_entries(&(preassignation[0]),nbEntries,list_size);
                        #endif
                    }                    
                }
            }
            else
            {
                 NGI_MOCKS_INFO(("NOT_SUPPORTED: device_state->state = 0x%x",device_state->state));
            }            
        }
        else
        {
             NGI_MOCKS_INFO(("NGI_SERVICE_LAN_HOST_CONFIG is not supported."));            
        }         
    }
    NGI_MOCKS_EXIT(status);
    return status;
}

/* Add a DHCP pre-assigned address entry. */
 NGI_STATUS ngi_lanhost_add_preassigned_addr_func (
					const NGIDevice * dev,
					const NGIDHCPServerPreassignedAddr *preassignation)
{

    NGI_STATUS status = NGI_STATUS_FAILURE;
    NGI_SERVICE_STATE_T *service = NULL;
    ngi_get_lanhost_request_t ngi_request;
    ngi_get_lanhost_response_t ngi_response;    
    NGI_DEVICE_STATE_T *device_state = NULL;
    int ret;
    NGIDHCPServerPreassignedAddr *dhcpServerPreassignedAddr = NULL;

    NGI_MOCKS_ENTER();

    memset(&ngi_request,0,sizeof(ngi_get_lanhost_request_t));
    memset(&ngi_response,0,sizeof(ngi_get_lanhost_response_t));
    /* Check if device is connected and services related to device has been queried
     */
    if(mock_ngi_state & NGI_STATE_CONNECTED)
    {
        /*Check if vt table has been obtained for device_info service */
        service = get_service_state(NGI_SERVICE_LAN_HOST_CONFIG);
        if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
        {
            device_state = get_device_from_list_by_value(*dev);
            if(device_state == NULL)
            {
                NGI_MOCKS_ERROR(("Call ngi_get_device, before calling add_preassigned_addr.\n"));
                return NGI_STATUS_FAILURE;
            }
            
            if((device_state->state & NGI_STATE_DEVICE_LANHOST_CAPABILITIES_OBTAINED) && \
                    (device_state->lanhostDeviceParams.capabilities.features & NGI_LANHOST_FEATURE_DHCPS_PREASSIGNED_ADDRESSES))

                /* The capabilities of the LAN HOST device have been queried and DHCP Server 
                Configuration and IP addresses pre-assignation are supported.*/
            {
                ngi_request.add_preassigned_addr.dev = *dev;

                status = get_lanhost_config("ngi_lanhost_add_preassigned_addr", &ngi_request, &ngi_response);
                NGI_MOCKS_INFO(("The value of state as read from the ngi_lanhost.json file = 0x%x ", status));

                if(status == NGI_STATUS_OK) /*Add entry into the list*/
                {
                    dhcpServerPreassignedAddr = malloc(sizeof(NGIDHCPServerPreassignedAddr));
                    if(dhcpServerPreassignedAddr == NULL)
                    {
                        NGI_MOCKS_ERROR(("malloc failed, errno = %d\n",errno));
                        return NGI_STATUS_FAILURE;
                    }
                    else 
                    {
                        memcpy(dhcpServerPreassignedAddr,preassignation,sizeof(NGIDHCPServerPreassignedAddr));
                        #ifdef NGI_MOCKS_DEBUG
                        print_all_preassigned_addr_entries(dhcpServerPreassignedAddr, 1, 1);
                        #endif
                        add_element_to_list(dhcpServerPreassignedAddr,  \
                            device_state->lanhostDeviceParams.preassignedAddressListHead, ret);
                		if(ret == -1) 
                    {      
                			status = NGI_STATUS_NO_MEMORY;
                            NGI_MOCKS_ERROR(("add_element_to_list failed."));
                          }
                		else
                    {      
                            status = NGI_STATUS_OK;
                          }
                    
                    }
                }
            }        
            else
            {
                 NGI_MOCKS_INFO(("NOT_SUPPORTED: device_state->state = 0x%x capabilities.features = 0x%x", \
                    device_state->state,device_state->lanhostDeviceParams.capabilities.features));                            
            }
        }
        else
        {
             NGI_MOCKS_INFO(("NGI_SERVICE_LAN_HOST_CONFIG is not supported."));            
        }    
    }
    NGI_MOCKS_EXIT(status);
    return status;
}

/* Del a DHCP pre-assigned address entry. */
 NGI_STATUS ngi_lanhost_del_preassigned_addr_func (
					const NGIDevice * dev,
					const NGIDHCPServerPreassignedAddr *preassignation)
{

    NGI_STATUS status = NGI_STATUS_FAILURE;
    NGI_SERVICE_STATE_T *service = NULL;
    ngi_get_lanhost_request_t ngi_request;
    ngi_get_lanhost_response_t ngi_response;    
    NGI_DEVICE_STATE_T *device_state = NULL;


    NGI_MOCKS_ENTER();

    memset(&ngi_request,0,sizeof(ngi_get_lanhost_request_t));
    memset(&ngi_response,0,sizeof(ngi_get_lanhost_response_t));
    /* Check if device is connected and services related to device has been queried
     */
    if(mock_ngi_state & NGI_STATE_CONNECTED)
    {
        /*Check if vt table has been obtained for device_info service */
        service = get_service_state(NGI_SERVICE_LAN_HOST_CONFIG);
        if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
        {
            device_state = get_device_from_list_by_value(*dev);
            if(device_state == NULL)
            {
                NGI_MOCKS_ERROR(("Call ngi_get_device, before calling del_preassigned_addr.\n"));
                return NGI_STATUS_FAILURE;
            }
            
            if((device_state->state & NGI_STATE_DEVICE_LANHOST_CAPABILITIES_OBTAINED) && \
                    (device_state->lanhostDeviceParams.capabilities.features & NGI_LANHOST_FEATURE_DHCPS_PREASSIGNED_ADDRESSES))

                /* The capabilities of the LAN HOST device have been queried and DHCP Server 
                Configuration and IP addresses pre-assignation are supported.*/
            {
                ngi_request.del_preassigned_addr.dev = *dev;

                status = get_lanhost_config("ngi_lanhost_del_preassigned_addr", &ngi_request, &ngi_response);
                NGI_MOCKS_INFO(("The value of state as read from the ngi_lanhost.json file = 0x%x ", status));

                if(status == NGI_STATUS_OK) /*Delete an entry from the list*/
                {
                    remove_element_from_list_by_Element( \
                        device_state->lanhostDeviceParams.preassignedAddressListHead, \
                        NGIDHCPServerPreassignedAddr,preassignation);                    
                }
            }
            else
            {
                 NGI_MOCKS_INFO(("NOT_SUPPORTED: device_state->state = 0x%x capabilities.features = 0x%x", \
                    device_state->state,device_state->lanhostDeviceParams.capabilities.features));                            
            }
        }
        else
        {
             NGI_MOCKS_INFO(("NGI_SERVICE_LAN_HOST_CONFIG is not supported."));            
        }    
    }
    NGI_MOCKS_EXIT(status);
    return status;
}					

/* Retrieve the number of IP interfaces on this connection instance.
1 is a typical value for NGIs not supporting Multihomed interfaces. 
Support for more than one interface instance is Optional. */				
 NGI_STATUS ngi_lanhost_get_ip_interfaces_num_entries_func (
					const NGIDevice * dev,
					uint32_t *const nbEntries)
{

    NGI_STATUS status = NGI_STATUS_FAILURE;
    NGI_SERVICE_STATE_T *service = NULL;
    ngi_get_lanhost_request_t ngi_request;
    ngi_get_lanhost_response_t ngi_response;    
    NGI_DEVICE_STATE_T *device_state = NULL;
    int list_size = 0;

    NGI_MOCKS_ENTER();

    *nbEntries = 0;
    memset(&ngi_request,0,sizeof(ngi_get_lanhost_request_t));
    memset(&ngi_response,0,sizeof(ngi_get_lanhost_response_t));
    /* Check if device is connected and services related to device has been queried
     */
    if(mock_ngi_state & NGI_STATE_CONNECTED)
    {
        /*Check if vt table has been obtained for device_info service */
        service = get_service_state(NGI_SERVICE_LAN_HOST_CONFIG);
        if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
        {
            device_state = get_device_from_list_by_value(*dev);
            if(device_state == NULL)
            {
                NGI_MOCKS_ERROR(("Call ngi_get_device, before calling get_ip_interfaces_num_entries.\n"));
                return NGI_STATUS_FAILURE;
            }
            
            ngi_request.get_ip_interfaces_num_entries.dev = *dev;

            status = get_lanhost_config("ngi_lanhost_get_ip_interfaces_num_entries", &ngi_request, &ngi_response);
            NGI_MOCKS_INFO(("The value of state as read from the ngi_lanhost.json file = 0x%x ", status));

            if(status == NGI_STATUS_OK)
            {
                get_list_size(device_state->lanhostDeviceParams.ipInterfacesListHead,list_size);
                *nbEntries = list_size;                    

                NGI_MOCKS_INFO(("Number of IP interfaces on device(%d) is %d. IP interface table size = %d",dev->handle,*nbEntries,list_size));
                /*Set the device state as the number of preassigned addresses have been queried*/
                device_state->state |= NGI_STATE_DEVICE_LANHOST_NUMBER_OF_IP_INTERFACES_OBTAINED;  
            }                  
        }
        else
        {
             NGI_MOCKS_INFO(("NGI_SERVICE_LAN_HOST_CONFIG is not supported."));            
        }    
    }
    NGI_MOCKS_EXIT(status);
    return status;
}

/* Retrieve all the IP interfaces config on this connection instance. */
 NGI_STATUS ngi_lanhost_get_ip_interfaces_func (
					const NGIDevice * dev,
					NGILANHostIPInterface *const ipInterfaces,
					uint32_t nbEntries)
{

    NGI_STATUS status = NGI_STATUS_FAILURE;
    NGI_SERVICE_STATE_T *service = NULL;
    ngi_get_lanhost_request_t ngi_request;
    ngi_get_lanhost_response_t ngi_response;    
    NGI_DEVICE_STATE_T *device_state = NULL;
    int elem_count,list_size;
    NGILANHostIPInterface *pIpInterfaces = NULL;

    NGI_MOCKS_ENTER();

    memset(&ngi_request,0,sizeof(ngi_get_lanhost_request_t));
    memset(&ngi_response,0,sizeof(ngi_get_lanhost_response_t));
    /* Check if device is connected and services related to device has been queried
     */
    if(mock_ngi_state & NGI_STATE_CONNECTED)
    {
        /*Check if vt table has been obtained for device_info service */
        service = get_service_state(NGI_SERVICE_LAN_HOST_CONFIG);
        if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
        {
            device_state = get_device_from_list_by_value(*dev);
            if(device_state == NULL)
            {
                NGI_MOCKS_ERROR(("Call ngi_get_device, before calling get_all_ip_interfaces.\n"));
                return NGI_STATUS_FAILURE;
            }
            
            if((device_state->state & NGI_STATE_DEVICE_LANHOST_CAPABILITIES_OBTAINED) && \
                    (device_state->state & NGI_STATE_DEVICE_LANHOST_NUMBER_OF_IP_INTERFACES_OBTAINED))
                /* The capabilities of the LAN HOST device have been queried and DHCP Server 
                Configuration and IP addresses pre-assignation are supported.*/
            {
                ngi_request.get_all_ip_interfaces.dev = *dev;

                status = get_lanhost_config("ngi_lanhost_get_ip_interfaces", &ngi_request, &ngi_response);
                NGI_MOCKS_INFO(("The value of state as read from the ngi_lanhost.json file = 0x%x ", status));

                if(status == NGI_STATUS_OK)
                {
                    get_list_size(device_state->lanhostDeviceParams.ipInterfacesListHead,list_size);

                    if(list_size > 0)
                    {
                        /*Copy All other IP Interfaces*/
                        for(elem_count = 1;(elem_count <= nbEntries) && (elem_count <= list_size);elem_count++)
                        {
                            get_element_from_list_by_index(elem_count, \
                                device_state->lanhostDeviceParams.ipInterfacesListHead, \
                                pIpInterfaces,NGILANHostIPInterface);
                            memcpy(&(ipInterfaces[elem_count-1]),pIpInterfaces,sizeof(NGILANHostIPInterface));
                        }                    
                    }  

                    #ifdef NGI_MOCKS_DEBUG
                    NGI_MOCKS_INFO(("ipInterfaces[0].prefixLength = %d\n",ipInterfaces[0].prefixLength));
                    NGI_MOCKS_INFO(("ipInterfaces[1].prefixLength = %d\n",ipInterfaces[1].prefixLength));
                    NGI_MOCKS_INFO(("Printing all IP interfaces...\n"));
                    print_all_ip_interfaces(&(ipInterfaces[0]),nbEntries,list_size);
                    #endif

                }
            }
            else
            {
                 NGI_MOCKS_INFO(("NOT_SUPPORTED: device_state->state = 0x%x",device_state->state));
                                                
            }
        }
        else
        {
             NGI_MOCKS_INFO(("NGI_SERVICE_LAN_HOST_CONFIG is not supported."));            
        }        
    }

    NGI_MOCKS_EXIT(status);
    return status;
}


/* Add an IP interface on this connection instance. */
 NGI_STATUS ngi_lanhost_add_ip_interface_func (
					const NGIDevice * dev,
					const NGILANHostIPInterface *ipInterface)
{

    NGI_STATUS status = NGI_STATUS_FAILURE;
    NGI_SERVICE_STATE_T *service = NULL;
    ngi_get_lanhost_request_t ngi_request;
    ngi_get_lanhost_response_t ngi_response;    
    NGI_DEVICE_STATE_T *device_state = NULL;
    int ret,list_size;
    NGILANHostIPInterface *lanHostIPInterface;

    NGI_MOCKS_ENTER();

    #ifdef NGI_MOCKS_DEBUG
    print_all_ip_interfaces((NGILANHostIPInterface *)&(ipInterface[0]),1,1);
    #endif
    memset(&ngi_request,0,sizeof(ngi_get_lanhost_request_t));
    memset(&ngi_response,0,sizeof(ngi_get_lanhost_response_t));
    /* Check if device is connected and services related to device has been queried
     */
    if(mock_ngi_state & NGI_STATE_CONNECTED)
    {
        /*Check if vt table has been obtained for device_info service */
        service = get_service_state(NGI_SERVICE_LAN_HOST_CONFIG);
        if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
        {
            device_state = get_device_from_list_by_value(*dev);
            if(device_state == NULL)
            {
                NGI_MOCKS_ERROR(("Call ngi_get_device, before calling add_ip_interface.\n"));
                return NGI_STATUS_FAILURE;
            }

             /* The capabilities of the LAN HOST device have been queried and DHCP Server 
            Configuration and IP addresses pre-assignation are supported.*/
            if((device_state->state & NGI_STATE_DEVICE_LANHOST_CAPABILITIES_OBTAINED) && \
                (device_state->lanhostDeviceParams.capabilities.features & NGI_LANHOST_FEATURE_IP_ADDRESS_CONFIGURATION))
            {
                get_list_size(device_state->lanhostDeviceParams.ipInterfacesListHead,list_size);
                NGI_MOCKS_INFO(("Table size = %d Max supported IP interfaces = %d", \
                    list_size,device_state->lanhostDeviceParams.capabilities.ipConfigurationMaxNb));                
                
                /*either multi-homed, or 1st entry
                  if multi-homed, then should not have already reached max count*/
                if((list_size == 0) || \
                    ((device_state->lanhostDeviceParams.capabilities.ipConfigurationMaxNb > 1) && \
                    (list_size < device_state->lanhostDeviceParams.capabilities.ipConfigurationMaxNb)))
                {
                    ngi_request.add_ip_interface.dev = *dev;

                    status = get_lanhost_config("ngi_lanhost_add_ip_interface", &ngi_request, &ngi_response);
                    NGI_MOCKS_INFO(("The value of state as read from the ngi_lanhost.json file = 0x%x ", status));

                    if(status == NGI_STATUS_OK)
                    {                        
                        lanHostIPInterface = malloc(sizeof(NGILANHostIPInterface));
                        if(lanHostIPInterface == NULL)
                        {
                            NGI_MOCKS_ERROR(("malloc failed, errno = %d\n",errno));
                            status = NGI_STATUS_FAILURE;
                        }
                        else 
                        {
                            memcpy(lanHostIPInterface,ipInterface,sizeof(NGILANHostIPInterface));
                            add_element_to_list(lanHostIPInterface,  \
                                device_state->lanhostDeviceParams.ipInterfacesListHead, ret);
                    		if(ret == -1)
                            {
                                status = NGI_STATUS_NO_MEMORY;
                            }                			
                    		else
                            {
                                status = NGI_STATUS_OK;
                            }
                        }
                    }
                }
            } 
            else
            {
                 NGI_MOCKS_INFO(("NOT_SUPPORTED: device_state->state = 0x%x capabilities.features = 0x%x", \
                    device_state->state,device_state->lanhostDeviceParams.capabilities.features));                            
            }
        }
        else
        {
             NGI_MOCKS_INFO(("NGI_SERVICE_LAN_HOST_CONFIG is not supported."));            
        }        
    }

    NGI_MOCKS_EXIT(status);
    return status;
}

/* Del an IP interface on this connection instance. */
 NGI_STATUS ngi_lanhost_del_ip_interface_func (
					const NGIDevice * dev,
					const NGILANHostIPInterface *ipInterface)
{

    NGI_STATUS status = NGI_STATUS_FAILURE;
    NGI_SERVICE_STATE_T *service = NULL;
    ngi_get_lanhost_request_t ngi_request;
    ngi_get_lanhost_response_t ngi_response;    
    NGI_DEVICE_STATE_T *device_state = NULL;
    int list_size = 0;

    NGI_MOCKS_ENTER();

    #ifdef NGI_MOCKS_DEBUG
    print_all_ip_interfaces((NGILANHostIPInterface *)&(ipInterface[0]),1,1);
    #endif
    
    memset(&ngi_request,0,sizeof(ngi_get_lanhost_request_t));
    memset(&ngi_response,0,sizeof(ngi_get_lanhost_response_t));
    /* Check if device is connected and services related to device has been queried
     */
    if(mock_ngi_state & NGI_STATE_CONNECTED)
    {
        /*Check if vt table has been obtained for device_info service */
        service = get_service_state(NGI_SERVICE_LAN_HOST_CONFIG);
        if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
        {
            device_state = get_device_from_list_by_value(*dev);
            if(device_state == NULL)
            {
                NGI_MOCKS_ERROR(("Call ngi_get_device, before calling del_ip_interface.\n"));
                return NGI_STATUS_FAILURE;
            }
             
            /* The capabilities of the LAN HOST device have been queried and DHCP Server 
            Configuration and IP addresses pre-assignation are supported.*/            
            if((device_state->state & NGI_STATE_DEVICE_LANHOST_CAPABILITIES_OBTAINED) && \
                (device_state->lanhostDeviceParams.capabilities.features & NGI_LANHOST_FEATURE_IP_ADDRESS_CONFIGURATION))
            {
                ngi_request.del_ip_interface.dev = *dev;

                status = get_lanhost_config("ngi_lanhost_del_ip_interface", &ngi_request, &ngi_response);
                NGI_MOCKS_INFO(("The value of state as read from the ngi_lanhost.json file = 0x%x ", status));

                if(status == NGI_STATUS_OK)
                {
                    get_list_size(device_state->lanhostDeviceParams.ipInterfacesListHead,list_size);
                    NGI_MOCKS_INFO(("Table size = %d Max supported IP interfaces = %d", \
                        list_size,device_state->lanhostDeviceParams.capabilities.ipConfigurationMaxNb));
                    if(list_size > 0)
                    {
                        remove_element_from_list_by_Element( \
                            device_state->lanhostDeviceParams.ipInterfacesListHead, \
                            NGILANHostIPInterface,ipInterface);                     
                    }
                }
            }
            else
            {
                 NGI_MOCKS_INFO(("NOT_SUPPORTED: device_state->state = 0x%x capabilities.features = 0x%x", \
                    device_state->state,device_state->lanhostDeviceParams.capabilities.features));                            
            }
        }
        else
        {
             NGI_MOCKS_INFO(("NGI_SERVICE_LAN_HOST_CONFIG is not supported."));            
        }           
    }

    NGI_MOCKS_EXIT(status);
    return status;
}					


int verify_requested_configuration(int numSupportedDHCPAlgDevices,int numReqDevices,NGIDHCPAlgDeviceInfo *reqDev,NGIDHCPAlgDeviceInfo *suppDev)
{
    int i,j;
    int deviceFound = 0;

    if(numReqDevices > numSupportedDHCPAlgDevices)
        return -1;
    
        for(j=0;j<numReqDevices;j++)
    {

    for(i=0;i<numSupportedDHCPAlgDevices;i++)            
        {
            if((suppDev[i].device.handle == reqDev[j].device.handle) && \
                (suppDev[i].configMethod == reqDev[j].configMethod))
            {
                NGI_MOCKS_INFO(("device Found\n"));
                deviceFound = 1;
                break;
            }

        }
        if(deviceFound == 0)
	{
            NGI_MOCKS_INFO(("device NOT Found\n"));
            return -1;
	}

        deviceFound = 0;
    }
    return 0;

}

/* Set the DHCP ALG mode configuration. */
NGI_STATUS ngi_lanhost_dhcp_alg_set_config_func (
					const NGIDevice * dev,
					const NGIDHCPAlgConfig *config)
{
    
    NGI_STATUS status = NGI_STATUS_FAILURE;
    NGI_SERVICE_STATE_T *service = NULL;
    ngi_get_lanhost_request_t *ngi_request;
    ngi_get_lanhost_response_t *ngi_response;    
    NGI_DEVICE_STATE_T *device_state = NULL;
    int ret;
    int config_not_supported = FALSE;
    
    NGI_MOCKS_ENTER();

    ngi_request = malloc(sizeof(ngi_get_lanhost_request_t));
    ngi_response = malloc(sizeof(ngi_get_lanhost_response_t));
        
    memset(ngi_request,0,sizeof(ngi_get_lanhost_request_t));
    memset(ngi_response,0,sizeof(ngi_get_lanhost_response_t));

    /* Connection to the Network Gateway is established */
    if(mock_ngi_state & NGI_STATE_CONNECTED)
    {
        /*Device instance's service is queried and LAN Host Configuration is supported*/
        service = get_service_state(NGI_SERVICE_LAN_HOST_CONFIG);
        if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
        {
            device_state = get_device_from_list_by_value(*dev);
            if(device_state == NULL)
            {
                NGI_MOCKS_ERROR(("Call ngi_get_device, before calling dhcp_alg_set_config.\n"));
                status = NGI_STATUS_FAILURE;
                goto END;
            }
            
            /*NGI_LANHOST_FEATURE_DHCP_ALG_METHODS is supported*/
            if((device_state->state & NGI_STATE_DEVICE_LANHOST_CAPABILITIES_OBTAINED) && \
                (device_state->lanhostDeviceParams.capabilities.features & NGI_LANHOST_FEATURE_DHCP_ALG_METHODS) )
            {
                ngi_request->dhcp_alg_set_config.dev = *dev;                

                status = get_lanhost_config("ngi_lanhost_dhcp_alg_set_config", ngi_request, ngi_response);
                NGI_MOCKS_INFO(("The value of state as read from the ngi_lanhost.json file = 0x%x ", status));             

                if(status == NGI_STATUS_OK)
                {
                    device_state->lanhostDeviceParams.clientInfo.isEnabled = config->isEnabled;
                    if(config->isEnabled == FALSE) /*Deactive ALG*/
                    {

                    }
                    else
                    {
                        device_state->lanhostDeviceParams.clientInfo.isEnabled = TRUE;
                        
                        #if 1
                        /* 
                        If the useLastSearch flag is set in config parameter, 
                        and NGI_LANHOST_FEATURE_HNCLIENT_SEARCH_METHODS feature bit is set, 
                        it indicates that the configuration to be applied is the one obtained from the last search.
                        */ 
                        if(config->useLastSearch == TRUE && \
                            device_state->lanhostDeviceParams.capabilities.features & NGI_LANHOST_FEATURE_DHCP_ALG_METHODS)
                        {
                            /*Retain the last configuration*/
                            NGI_MOCKS_INFO(("Retaining the last configuration"));
                        }
                        else
                        {
                            /*
                            If the useLastSearch flag is not set in config parameter,
                            the provided device array must contain one or several devices from the list
                            retrieved using ngi_lanhost_get_capabilities. 
                            The ALG will operate using these devices, in the order they are given.

                            config.numDevices	Number of devices info filled in the devices table.
                            Value must be between 1 and maxDHCPAlgDevicesInConfig value retrieved from capabilities.
                            */

                            if(config->numDevices >= 1 &&  \
                                config->numDevices <= device_state->lanhostDeviceParams.capabilities.maxDHCPAlgDevicesInConfig )
                            {
                                /*Reset the list*/
                                memset(&(device_state->lanhostDeviceParams.clientInfo.configuredDevices[0]),0, \
                                    (NGI_DHCP_ALG_DEVICE_MAX_NB * sizeof(NGIDHCPAlgDeviceInfo)));
                                
                                device_state->lanhostDeviceParams.clientInfo.numConfiguredDevices = config->numDevices;   

                                /*Create new configuration list*/

                                    ret = verify_requested_configuration(device_state->lanhostDeviceParams.capabilities.numSupportedDHCPAlgDevices, \
                                        config->numDevices,&(((NGIDHCPAlgConfig *)config)->devices[0]),(NGIDHCPAlgDeviceInfo *)&(device_state->lanhostDeviceParams.capabilities.supportedDHCPAlgDevices[0]));
                                    /*Check whether the provided device for configuration exists in the list of HNClisent device list*/

                                    if(ret == 0)
                                    {
                                            memcpy(&(device_state->lanhostDeviceParams.clientInfo.configuredDevices[0]),  \
                                                &(config->devices[0]),config->numDevices * sizeof(NGIDHCPAlgDeviceInfo));                                   
                                         
                                    }
                                    else
                                    {
                                        config_not_supported = TRUE;
                                        NGI_MOCKS_INFO(("Requested Device is not part of the supported configuration.\n"));
                                        /*If the particular provided configuration is not allowed by the ALG mode,
                                         this function returns NGI_STATUS_LANHOST_DHCP_ALG_UNSUPPORTED_CONFIG. */
                                    }
                                
                            }
                            else
                            {
                                config_not_supported = TRUE;
                            }
                            
                            if(config_not_supported == TRUE)
                            {
                                /*If the particular provided configuration is not allowed by the ALG,
                                 this function returns NGI_STATUS_LANHOST_DHCP_ALG_UNSUPPORTED_CONFIG. */
                                NGI_MOCKS_INFO(("Provided configuration is not allowed by the ALG.")); 
                                status = NGI_STATUS_LANHOST_DHCP_ALG_UNSUPPORTED_CONFIG;
                                
                            
                            }
                            else
                            {
                                NGI_MOCKS_INFO(("New Configuration is set."));
                            
                            }
                        }                    
                        #endif
                    }
                
        
                }
            }
            else
            {
                 NGI_MOCKS_INFO(("NOT_SUPPORTED: device_state->state = 0x%x capabilities.features = 0x%x", \
                    device_state->state,device_state->lanhostDeviceParams.capabilities.features));                            
            }
        }
        else
        {
             NGI_MOCKS_INFO(("NGI_SERVICE_LAN_HOST_CONFIG is not supported."));            
        }        
    }

    END:        
    free(ngi_request);
    free(ngi_response);        
    NGI_MOCKS_EXIT(status);
    return status;
}
/*
Table 15	NGIHNClientInfo members
Member	use
status	Current status of the Home Network Client mode.
dhcpServerAddr	Address of the detected DHCP server of the Home Network when in Client mode.
isEnabled	If this flag is set, the HN Client is activated on provided configuredDevices array.
If this flag is set, the HN Client is deactivated.
currentActiveDevice	Handle of the device currently connected to the HN. This device must be present in the configuredDevices array.
numConfiguredDevices	Number of devices info filled in the configuredDevices table.
Value must be between 1 and maxDHCPAlgDevicesInConfig value retrieved from capabilities.
configuredDevices	Contains the configuration method and information of each configured HN interface.

*/

/* Retrieve current config and status about the DHCP ALG mode. */
NGI_STATUS ngi_lanhost_dhcp_alg_get_info_func (
					const NGIDevice * dev, 
					NGIDHCPAlgInfo * const info)
{

    NGI_STATUS status = NGI_STATUS_FAILURE;
    NGI_SERVICE_STATE_T *service = NULL;
    ngi_get_lanhost_request_t *ngi_request;
    ngi_get_lanhost_response_t *ngi_response;    
    NGI_DEVICE_STATE_T *device_state = NULL;
    int device_count;

    NGI_MOCKS_ENTER();
    
    ngi_request = malloc(sizeof(ngi_get_lanhost_request_t));
    ngi_response = malloc(sizeof(ngi_get_lanhost_response_t));
    memset(ngi_request,0,sizeof(ngi_get_lanhost_request_t));
    memset(ngi_response,0,sizeof(ngi_get_lanhost_response_t));

     /*Connection to the Network Gateway is established.*/
    if(mock_ngi_state & NGI_STATE_CONNECTED)
    {
        /*Device instance's service is queried and LAN Host Configuration is supported.*/
        service = get_service_state(NGI_SERVICE_LAN_HOST_CONFIG);
        if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
        {
            device_state = get_device_from_list_by_value(*dev);
            if(device_state == NULL)
            {
                NGI_MOCKS_ERROR(("Call ngi_get_device, before calling ngi_lanhost_dhcp_alg_get_info_func.\n"));
                status = NGI_STATUS_FAILURE;
                goto END;
            }
            
            if((device_state->state & NGI_STATE_DEVICE_LANHOST_CAPABILITIES_OBTAINED) && \
                (device_state->lanhostDeviceParams.capabilities.features & NGI_LANHOST_FEATURE_DHCP_ALG_METHODS))                
            {
                memcpy(info, &(device_state->lanhostDeviceParams.clientInfo),sizeof(NGIDHCPAlgInfo));
                    
                ngi_request->dhcp_alg_get_info.dev = *dev;
                
    	        status = mock_ngi_get_dynamic_value(MOCK_NGI_VALUES_LANHOST_DHCP_ALG_INFO,(void *)dev,&(ngi_response->dhcp_alg_get_info.clientInfo));
                if(status != NGI_STATUS_OK)
                {
                    status = get_lanhost_config("ngi_lanhost_dhcp_alg_get_info", ngi_request, ngi_response);
                    NGI_MOCKS_INFO(("The value of state as read from the ngi_lanhost.json file = 0x%x ", status));             
                }
                if(status == NGI_STATUS_OK)
                {
                    memcpy(info,&(ngi_response->dhcp_alg_get_info.clientInfo),sizeof(NGIDHCPAlgInfo));

                    /*Fill the info from ngi_lanhost_dhcp_alg_set_config_func*/
                    info->isEnabled = device_state->lanhostDeviceParams.clientInfo.isEnabled;
                    info->numConfiguredDevices = device_state->lanhostDeviceParams.clientInfo.numConfiguredDevices;
                    for(device_count = 0; device_count < info->numConfiguredDevices; device_count++)
                    {
                        memcpy(&(info->configuredDevices[device_count]),&(device_state->lanhostDeviceParams.clientInfo.configuredDevices[device_count]),  \
                            sizeof(NGIDHCPAlgDeviceInfo));
                    }  
                    #if 0 /*Paul suggested to copy only config*/
                    /*Fill the info from ngi_lanhost_dhcp_alg_get_search_status_func*/
                    memcpy(&(info->dhcpServerAddr),&(device_state->lanhostDeviceParams.clientInfo.dhcpServerAddr), \
                                            sizeof(NGIIpAddress));
                    info->status = device_state->lanhostDeviceParams.clientInfo.status;
                    info->currentActiveDevice.handle = device_state->lanhostDeviceParams.clientInfo.currentActiveDevice.handle;
                    #endif
                    
                    #ifdef NGI_MOCKS_DEBUG
                    print_ALG_info(info);
                    #endif
                }
            }
            else 
            {
                /*As the Network Gateway may not support ALG, 
                this function can return NGI_STATUS_NOT_SUPPORTED.*/
                 NGI_MOCKS_INFO(("NOT_SUPPORTED: device_state->state = 0x%x capabilities.features = 0x%x", \
                    device_state->state,device_state->lanhostDeviceParams.capabilities.features));

            }             
        }
        else
        {
             NGI_MOCKS_INFO(("NGI_SERVICE_LAN_HOST_CONFIG is not supported."));
        }         
       
    }
    
    END:        
    free(ngi_request);
    free(ngi_response);    
    NGI_MOCKS_EXIT(status);
    return status;    
}

/* Launch the DHCP ALG detection using provided configuration */
NGI_STATUS ngi_lanhost_dhcp_alg_initiate_search_func (
					const NGIDevice * dev,
					const uint32_t	numDevices,
					NGIDHCPAlgDeviceInfo	* const devices)		
{

    NGI_STATUS status = NGI_STATUS_FAILURE;
    NGI_SERVICE_STATE_T *service = NULL;
    ngi_get_lanhost_request_t *ngi_request;
    ngi_get_lanhost_response_t *ngi_response;    
    NGI_DEVICE_STATE_T *device_state = NULL;
    int ret;

    int config_not_supported = FALSE;
    
    NGI_MOCKS_ENTER();
    
    ngi_request = malloc(sizeof(ngi_get_lanhost_request_t));
    ngi_response = malloc(sizeof(ngi_get_lanhost_response_t));    
    memset(ngi_request,0,sizeof(ngi_get_lanhost_request_t));
    memset(ngi_response,0,sizeof(ngi_get_lanhost_response_t));

     /*Connection to the Network Gateway is established*/
    if(mock_ngi_state & NGI_STATE_CONNECTED)
    {
        /*Device instance's service is queried and LAN Host Configuration is supported.*/
        service = get_service_state(NGI_SERVICE_LAN_HOST_CONFIG);
        if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
        {
            device_state = get_device_from_list_by_value(*dev);
            if(device_state == NULL)
            {
                NGI_MOCKS_ERROR(("Call ngi_get_device, before calling ngi_lanhost_dhcp_alg_initiate_search_func.\n"));
                status = NGI_STATUS_FAILURE;
                goto END;
            }
            
            if((device_state->state & NGI_STATE_DEVICE_LANHOST_CAPABILITIES_OBTAINED) && \
                (device_state->lanhostDeviceParams.capabilities.features & NGI_LANHOST_FEATURE_DHCP_ALG_METHODS ) && \
                (device_state->lanhostDeviceParams.capabilities.features & NGI_LANHOST_FEATURE_DHCP_ALG_SEARCH_METHODS))
            {
                ngi_request->dhcp_alg_initiate_search.dev = *dev;
                
                status = get_lanhost_config("ngi_lanhost_dhcp_alg_initiate_search", ngi_request, ngi_response);
                NGI_MOCKS_INFO(("The value of state as read from the ngi_lanhost.json file = 0x%x ", status));             


                if(status == NGI_STATUS_OK)
                {                     
                    /*Use provided configuration for searching.
                    search function doesn't change the current active configuration*/
                    
                    /*Support for more than one device is possible if the maxDHCPAlgDevicesInConfig
                    value retrieved from capabilities is greater than 1.*/
                    if(numDevices >= 1 &&  \
                        numDevices <= device_state->lanhostDeviceParams.capabilities.maxDHCPAlgDevicesInConfig )
                    {                            
                        /*Reset the list*/
                        memset(&(device_state->lanhostDeviceParams.clientInfo.configuredDevices[0]),0, \
                            (NGI_DHCP_ALG_DEVICE_MAX_NB * sizeof(NGIDHCPAlgDeviceInfo)));
                        
                        device_state->lanhostDeviceParams.clientInfo.numConfiguredDevices = numDevices; 

                    /*Create new configuration list*/

                        ret = verify_requested_configuration(device_state->lanhostDeviceParams.capabilities.numSupportedDHCPAlgDevices, \
                            numDevices,&(devices[0]),&(device_state->lanhostDeviceParams.capabilities.supportedDHCPAlgDevices[0]));
                        /*Check whether the provided device for configuration exists in the list of HNClisent device list*/

                        if(ret == 0)
                        {
                                memcpy(&(device_state->lanhostDeviceParams.clientInfo.configuredDevices[0]),  \
                                    &(devices[0]),numDevices * sizeof(NGIDHCPAlgDeviceInfo));                                   
                             
                        }
                        else
                        {
                            config_not_supported = TRUE;
                            NGI_MOCKS_INFO(("Requested Device is not part of the supported configuration.\n"));
                            /*If the particular provided configuration is not allowed by the ALG,
                             this function returns NGI_STATUS_LANHOST_DHCP_ALG_UNSUPPORTED_CONFIG. */
                        }
                        
                    }
                    else
                    {
                        config_not_supported = TRUE;
                    }
                    
                    if(config_not_supported == TRUE)
                    {
                        /*If the particular provided configuration is not allowed by the ALG,
                         this function returns NGI_STATUS_LANHOST_DHCP_ALG_UNSUPPORTED_CONFIG. */
                        NGI_MOCKS_INFO(("Provided configuration is not allowed by the ALG.")); 
                        status = NGI_STATUS_LANHOST_DHCP_ALG_UNSUPPORTED_CONFIG;
                        
                    
                    }
                    else
                    {
                        NGI_MOCKS_INFO(("New Configuration is set."));
                        NGI_MOCKS_INFO(("Launching the ALG search using provided configuration..."));
                        device_state->state |= NGI_STATE_DEVICE_LANHOST_INITAITED_DHCP_ALG_SEARCH_ATLEAST_ONCE;
			device_state->state |= NGI_STATE_DEVICE_LANHOST_INITAITED_CURRENT_DHCP_ALG_SEARCH;
                    
                    }
                                  
                }
            }
            else
            {
                /*As the Network Gateway may not support Home Network Client search functionality,
                this function can return NGI_STATUS_NOT_SUPPORTED.*/
                 NGI_MOCKS_INFO(("NOT_SUPPORTED: device_state->state = 0x%x capabilities.features = 0x%x", \
                    device_state->state,device_state->lanhostDeviceParams.capabilities.features));

            }            
        }
        else
        {
             NGI_MOCKS_INFO(("NGI_SERVICE_LAN_HOST_CONFIG is not supported."));            
        }        
    }
    
    END:        
    free(ngi_request);
    free(ngi_response); 
    
    NGI_MOCKS_EXIT(status);
    return status;    
}


/* Cancel the DHCP ALG detection. The configuration will stay in previous valid state. */
NGI_STATUS ngi_lanhost_dhcp_alg_cancel_search_func (
					const NGIDevice *dev)
{
    NGI_STATUS status = NGI_STATUS_FAILURE;
    NGI_SERVICE_STATE_T *service = NULL;
    ngi_get_lanhost_request_t *ngi_request;
    ngi_get_lanhost_response_t *ngi_response;    
    NGI_DEVICE_STATE_T *device_state = NULL;


    NGI_MOCKS_ENTER();

    ngi_request = malloc(sizeof(ngi_get_lanhost_request_t));
    ngi_response = malloc(sizeof(ngi_get_lanhost_response_t));
    memset(ngi_request,0,sizeof(ngi_get_lanhost_request_t));
    memset(ngi_response,0,sizeof(ngi_get_lanhost_response_t));

     /*Connection to the Network Gateway is established*/
    if(mock_ngi_state & NGI_STATE_CONNECTED)
    {
        /*Device instance's service is queried and LAN Host Configuration is supported.*/
        service = get_service_state(NGI_SERVICE_LAN_HOST_CONFIG);
        if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
        {
            device_state = get_device_from_list_by_value(*dev);
            if(device_state == NULL)
            {
                NGI_MOCKS_ERROR(("Call ngi_get_device, before calling ngi_lanhost_dhcp_alg_cancel_search_func.\n"));
                status = NGI_STATUS_FAILURE;
                goto END;
            }
            
            if((device_state->state & NGI_STATE_DEVICE_LANHOST_CAPABILITIES_OBTAINED) && \
                (device_state->state & NGI_STATE_DEVICE_LANHOST_INITAITED_CURRENT_DHCP_ALG_SEARCH) && \
                (device_state->lanhostDeviceParams.capabilities.features & NGI_LANHOST_FEATURE_DHCP_ALG_METHODS) && \
                (device_state->lanhostDeviceParams.capabilities.features & NGI_LANHOST_FEATURE_DHCP_ALG_SEARCH_METHODS))
            {      
                ngi_request->dhcp_alg_cancel_search.dev = *dev;

                if(status != NGI_STATUS_OK)
                {
                    status = get_lanhost_config("ngi_lanhost_dhcp_alg_cancel_search", ngi_request, ngi_response);
                    NGI_MOCKS_INFO(("The value of state as read from the ngi_lanhost.json file = 0x%x ", status));             
                }

                if(status == NGI_STATUS_OK)
                {
                    NGI_MOCKS_INFO(("ALG search is cancelled.\n" \
                        "The configuration will stay in previous valid state."));
                    device_state->state &= ~(NGI_STATE_DEVICE_LANHOST_INITAITED_CURRENT_DHCP_ALG_SEARCH);
                }
            }
            else
            {
                 NGI_MOCKS_INFO(("NOT_SUPPORTED: device_state->state = 0x%x capabilities.features = 0x%x", \
                    device_state->state,device_state->lanhostDeviceParams.capabilities.features));
            }             
        }
        else
        {
            NGI_MOCKS_INFO(("NGI_SERVICE_LAN_HOST_CONFIG is not supported."));
        }        
    }
    
    END:        
    free(ngi_request);
    free(ngi_response);     
    NGI_MOCKS_EXIT(status);
    return status;    
}

/* Read the current search status. This is independent from the current configuration. */
NGI_STATUS ngi_lanhost_dhcp_alg_get_search_status_func (
					const NGIDevice * dev,
					NGIDHCPAlgSearchStatus * const searchStatus)
{
    NGI_STATUS status = NGI_STATUS_FAILURE;
    NGI_SERVICE_STATE_T *service = NULL;
    ngi_get_lanhost_request_t *ngi_request;
    ngi_get_lanhost_response_t *ngi_response;    
    NGI_DEVICE_STATE_T *device_state = NULL;
    
    NGI_MOCKS_ENTER();

    ngi_request = malloc(sizeof(ngi_get_lanhost_request_t));
    ngi_response = malloc(sizeof(ngi_get_lanhost_response_t));
    memset(ngi_request,0,sizeof(ngi_get_lanhost_request_t));
    memset(ngi_response,0,sizeof(ngi_get_lanhost_response_t));

    /* Check if device is connected and services related to device has been queried
     */
    if(mock_ngi_state & NGI_STATE_CONNECTED)
    {

        /*Check if vt table has been obtained for device_info service */
        service = get_service_state(NGI_SERVICE_LAN_HOST_CONFIG);
        if(service->state & NGI_STATE_SERVICE_VT_OBTAINED)
        {

            device_state = get_device_from_list_by_value(*dev);
            if(device_state == NULL)
            {
                NGI_MOCKS_ERROR(("Call ngi_get_device, before calling ngi_lanhost_dhcp_alg_get_search_status_func.\n"));
                status = NGI_STATUS_FAILURE;
                goto END;           
            }

            if((device_state->state & NGI_STATE_DEVICE_LANHOST_CAPABILITIES_OBTAINED) && \
                (device_state->state & NGI_STATE_DEVICE_LANHOST_INITAITED_DHCP_ALG_SEARCH_ATLEAST_ONCE) && \
                (device_state->lanhostDeviceParams.capabilities.features & NGI_LANHOST_FEATURE_DHCP_ALG_METHODS) && \
                (device_state->lanhostDeviceParams.capabilities.features & NGI_LANHOST_FEATURE_DHCP_ALG_SEARCH_METHODS))
            {
                ngi_request->dhcp_alg_get_search_status.dev = *dev;

                /*searchStatus:- Pointer to the memory allocated by client 
                to retrieve the search status of the ALG Saech.
                Copy the client expected search status into this structure.*/
                status = mock_ngi_get_dynamic_value(MOCK_NGI_VALUES_LANHOST_DHCP_ALG_SEARCH_STATUS,(void *)dev,searchStatus);

                if(status != NGI_STATUS_OK)
                {
                    status = get_lanhost_config("ngi_lanhost_dhcp_alg_get_search_status", ngi_request, ngi_response);
                    NGI_MOCKS_INFO(("The value of state as read from the ngi_lanhost.json file = 0x%x ", status));             

                    memcpy(searchStatus,&(ngi_response->dhcp_alg_get_search_status.searchStatus),sizeof(NGIDHCPAlgSearchStatus));
                }

                if(status == NGI_STATUS_OK)
                {
                    
                    /*Update the client expected search status information into global Client information.*/
                    device_state->lanhostDeviceParams.clientInfo.currentActiveDevice.handle = searchStatus->device.device.handle;
                    
                    /*status:- Current status of the Home Network search in Client mode.*/
                    device_state->lanhostDeviceParams.clientInfo.status = searchStatus->status;
                    if(searchStatus->status != NGI_DHCP_ALG_STATUS_SEARCHING)
                    {
                        device_state->state &= ~(NGI_STATE_DEVICE_LANHOST_INITAITED_CURRENT_DHCP_ALG_SEARCH);
                    }

                    /*dhcpServerAddr:- Address of the external DHCP server of the Home Network when the search succeeded.*/
                    memcpy(&(device_state->lanhostDeviceParams.clientInfo.dhcpServerAddr),&(searchStatus->dhcpServerAddr), \
                        sizeof(NGIIpAddress));
                    #ifdef NGI_MOCKS_DEBUG
                    print_searchStatus(searchStatus);
                    #endif
                }
            }
            else
            {
                NGI_MOCKS_INFO(("NOT_SUPPORTED: device_state->state = 0x%x capabilities.features = 0x%x", \
                    device_state->state,device_state->lanhostDeviceParams.capabilities.features));
            }            
        }
        else
        {
            
            NGI_MOCKS_INFO(("NGI_SERVICE_LAN_HOST_CONFIG is not supported."));
        }        
    }
    
    END:        
    free(ngi_request);
    free(ngi_response);     
    NGI_MOCKS_EXIT(status);
    return status;    
}

