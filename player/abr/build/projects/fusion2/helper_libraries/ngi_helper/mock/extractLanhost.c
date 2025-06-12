/**
 ******************************************************************
 * @file extractWanIpConnection.c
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
#include <stdlib.h>
#include <string.h>

#include "extractOverview.h"
#include "extractDeviceInfo.h"
#include "mock_ngi_overview.h"
#include "mock_ngi_print.h"
#include "libjson/cJSON.h"
#include "mocks_priv.h"
#include "extractWanipconnection.h"
#include "extractLanhost.h"

#include <errno.h>

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <ctype.h>
#include <unistd.h>

       
#define LANHOST_NAME_LEN 8
static cJSON *global_lanhost_JSON;
int gbMultiHomedInterfaceSupport = 0;

/* To share the global json variable with  files
   only necessary. */
cJSON *get_lanhost_global_json()
{
    return global_lanhost_JSON;
}

void set_lanhost_global_json_null()
{
  global_lanhost_JSON = NULL;
}

NGILANHostDHCPServer gDefaultLANHostDHCPServer;
NGIDHCPAlgInfo gDefaultDHCPAlgInfo;
    
NGI_STATUS get_lanhost_config(char *api, ngi_get_lanhost_request_t * lanhost_request, 
        ngi_get_lanhost_response_t * lanhost_response)
{
    int counter = 0;
    cJSON *json1 = NULL, *json2 = NULL, *json3 = NULL,*json4 = NULL,*json5 = NULL;
    NGI_STATUS status = NGI_STATUS_FAILURE;


    
    /*
Note: Purpose of ss_family_type variable. It ensures that
all addresses read from config file for one API use same ss_family, otherwiae reports NGI_STATUS_IMPROPER_JSON_FILE.

When a struct sockaddr_storage variable is used as an output parameter, 
the API library implementation is responsible for ensuring the ss_family field is set.

Where multiple struct sockaddr_storage variables are used as output parameters in the same call, 
they must all have the same ss_family field set. The API library implementation is responsible for ensuring this.
     */

    NGI_MOCKS_ENTER();

    status = parseJSONFile(NGI_LANHOST_FILE, &global_lanhost_JSON);
    if(status != NGI_STATUS_OK)
    {
        if(status == NGI_STATUS_IMPROPER_JSON_FILE)
            status = NGI_STATUS_FAILURE;
        NGI_MOCKS_ERROR(("Improper Lanhost File"));
        return status;
    }

    if(!strcmp(api, "ngi_lanhost_get_default_params"))
    {
         memset(&gDefaultLANHostDHCPServer, 0, sizeof(NGILANHostDHCPServer));
         memset(&gDefaultDHCPAlgInfo, 0, sizeof(NGIDHCPAlgInfo));
         
        json1 = cJSON_GetObjectItem(global_lanhost_JSON, "ngi_lanhost_get_default_params");
        if(json1 != NULL)
        {
            json2 = cJSON_GetObjectItem(json1, "default_DHCPServer_configuration");
            if(json2 != NULL)
            {
                json3 = cJSON_GetObjectItem(json2, "enable");
                if(json3 != NULL)
                {
                   gDefaultLANHostDHCPServer.enable = json3->valueint;
                }

                json3 = cJSON_GetObjectItem(json2, "prefixLength");
                if(json3 != NULL)
                {
                   gDefaultLANHostDHCPServer.prefixLength = json3->valueint;
                }                
                json3 = cJSON_GetObjectItem(json2, "DNSServers");
                if(json3 != NULL)
                {
                    for(counter = 0; counter < cJSON_GetArraySize(json3); counter++)
                    {
                        json4 = cJSON_GetArrayItem(json3, counter);
                        if(json4 != NULL)
                        {
                            json5 = cJSON_GetObjectItem(json4, "ss_family");
                            if(json5 != NULL)
                            {
                                gDefaultLANHostDHCPServer.DNSServers[counter].ss_family =  \
                                  get_NGIWANINGIWANIPVersionFromString(json5->valuestring);                                           
                            }
                            if(gDefaultLANHostDHCPServer.DNSServers[counter].ss_family == AF_INET)
                            {
                                json5 = cJSON_GetObjectItem(json4, "port_number");
                                if(json5 != NULL)
                                {
                                    ((struct sockaddr_in *)&(gDefaultLANHostDHCPServer.DNSServers[counter]))->sin_port = \
                                        htons(json5->valueint);;
                                }

                                json5 = cJSON_GetObjectItem(json4, "IP_address");
                                if(json5 != NULL)
                                {
                                    ((struct sockaddr_in *)&(gDefaultLANHostDHCPServer.DNSServers[counter]))->sin_addr.s_addr = \
                                      inet_addr(json5->valuestring);
                                }
                            }
                            else if(gDefaultLANHostDHCPServer.DNSServers[counter].ss_family == AF_INET6)
                            {
                                json5 = cJSON_GetObjectItem(json4, "port_number");
                                if(json5 != NULL)
                                {
                                    ((struct sockaddr_in6 *)&(gDefaultLANHostDHCPServer.DNSServers[counter]))->sin6_port =  \
                                       htons(json5->valueint);;
                                }

                                json5 = cJSON_GetObjectItem(json4, "IP_address");
                                if(json5 != NULL)
                                {
                                    inet_pton(AF_INET6, json5->valuestring, \
                                            &(((struct sockaddr_in6 *)&(gDefaultLANHostDHCPServer.DNSServers[counter]))->sin6_addr));
                                }
                            }
                        }                
                    }                
                }
                json3 = cJSON_GetObjectItem(json2, "domainName");
                if(json3 != NULL)
                {
                    strncpy((char *)gDefaultLANHostDHCPServer.domainName, json3->valuestring, NGINAME_SIZE);
                }                                
                json3 = cJSON_GetObjectItem(json2, "minAddress");
                if(json3 != NULL)
                {   
                    json4 = cJSON_GetObjectItem(json3, "ss_family");
                    if(json4 != NULL)
                    {
                        gDefaultLANHostDHCPServer.minAddress.ss_family =  \
                         get_NGIWANINGIWANIPVersionFromString(json4->valuestring);
                    }
                    if(gDefaultLANHostDHCPServer.minAddress.ss_family == AF_INET)
                    {
                        json4 = cJSON_GetObjectItem(json3, "port_number");
                        if(json4 != NULL)
                        {
                            ((struct sockaddr_in *)&(gDefaultLANHostDHCPServer.minAddress))->sin_port = \
                                   htons(json4->valueint);
                        }

                        json4 = cJSON_GetObjectItem(json3, "IP_address");
                        if(json4 != NULL)
                        {
                            ((struct sockaddr_in *)&(gDefaultLANHostDHCPServer.minAddress))->sin_addr.s_addr = \
                                   inet_addr(json4->valuestring);
                        }
                    }
                    else if(gDefaultLANHostDHCPServer.minAddress.ss_family == AF_INET6)
                    {
                        json4 = cJSON_GetObjectItem(json3, "port_number");
                        if(json4 != NULL)
                        {
                            ((struct sockaddr_in6 *)&(gDefaultLANHostDHCPServer.minAddress))->sin6_port = \
                                 htons(json4->valueint);;
                        }

                        json4 = cJSON_GetObjectItem(json3, "IP_address");
                        if(json4 != NULL)
                        {
                            inet_pton(AF_INET6, json4->valuestring,  \
                                    &(((struct sockaddr_in6 *)&(gDefaultLANHostDHCPServer.minAddress))->sin6_addr));
                        }
                    }
                }                                
                json3 = cJSON_GetObjectItem(json2, "maxAddress");
                if(json3 != NULL)
                {   
                    json4 = cJSON_GetObjectItem(json3, "ss_family");
                    if(json4 != NULL)
                    {
                        gDefaultLANHostDHCPServer.maxAddress.ss_family =  \
                         get_NGIWANINGIWANIPVersionFromString(json4->valuestring);
                    }
                    if(gDefaultLANHostDHCPServer.maxAddress.ss_family == AF_INET)
                    {
                        json4 = cJSON_GetObjectItem(json3, "port_number");
                        if(json4 != NULL)
                        {
                            ((struct sockaddr_in *)&(gDefaultLANHostDHCPServer.maxAddress))->sin_port = \
                                   htons(json4->valueint);
                        }

                        json4 = cJSON_GetObjectItem(json3, "IP_address");
                        if(json4 != NULL)
                        {
                            ((struct sockaddr_in *)&(gDefaultLANHostDHCPServer.maxAddress))->sin_addr.s_addr = \
                                   inet_addr(json4->valuestring);
                        }
                    }
                    else if(gDefaultLANHostDHCPServer.maxAddress.ss_family == AF_INET6)
                    {
                        json4 = cJSON_GetObjectItem(json3, "port_number");
                        if(json4 != NULL)
                        {
                            ((struct sockaddr_in6 *)&(gDefaultLANHostDHCPServer.maxAddress))->sin6_port = \
                                 htons(json4->valueint);;
                        }

                        json4 = cJSON_GetObjectItem(json3, "IP_address");
                        if(json4 != NULL)
                        {
                            inet_pton(AF_INET6, json4->valuestring,  \
                                    &(((struct sockaddr_in6 *)&(gDefaultLANHostDHCPServer.maxAddress))->sin6_addr));
                        }
                    }
                }                                                                    
                json3 = cJSON_GetObjectItem(json2, "IPRouters");
                if(json3 != NULL)
                {
                    for(counter = 0; counter < cJSON_GetArraySize(json3); counter++)
                    {
                        json4 = cJSON_GetArrayItem(json3, counter);
                        if(json4 != NULL)
                        {
                            json5 = cJSON_GetObjectItem(json4, "ss_family");
                            if(json5 != NULL)
                            {
                                gDefaultLANHostDHCPServer.IPRouters[counter].ss_family =  \
                                  get_NGIWANINGIWANIPVersionFromString(json5->valuestring);                                           
                            }
                            if(gDefaultLANHostDHCPServer.IPRouters[counter].ss_family == AF_INET)
                            {
                                json5 = cJSON_GetObjectItem(json4, "port_number");
                                if(json5 != NULL)
                                {
                                    ((struct sockaddr_in *)&(gDefaultLANHostDHCPServer.IPRouters[counter]))->sin_port = \
                                        htons(json5->valueint);;
                                }

                                json5 = cJSON_GetObjectItem(json4, "IP_address");
                                if(json5 != NULL)
                                {
                                    ((struct sockaddr_in *)&(gDefaultLANHostDHCPServer.IPRouters[counter]))->sin_addr.s_addr = \
                                      inet_addr(json5->valuestring);
                                }
                            }
                            else if(gDefaultLANHostDHCPServer.IPRouters[counter].ss_family == AF_INET6)
                            {
                                json5 = cJSON_GetObjectItem(json4, "port_number");
                                if(json5 != NULL)
                                {
                                    ((struct sockaddr_in6 *)&(gDefaultLANHostDHCPServer.IPRouters[counter]))->sin6_port =  \
                                       htons(json5->valueint);;
                                }

                                json5 = cJSON_GetObjectItem(json4, "IP_address");
                                if(json5 != NULL)
                                {
                                    inet_pton(AF_INET6, json5->valuestring, \
                                            &(((struct sockaddr_in6 *)&(gDefaultLANHostDHCPServer.IPRouters[counter]))->sin6_addr));
                                }
                            }
                        }                
                    }                
                }                  
                json3 = cJSON_GetObjectItem(json2, "DHCPLeaseTime");
                if(json3 != NULL)
                {
                   gDefaultLANHostDHCPServer.DHCPLeaseTime = json3->valueint;
                }                
            }     

            json2 = cJSON_GetObjectItem(json1, "NGIDHCPAlgInfo");
            if(json2 != NULL)
            {
                json3 = cJSON_GetObjectItem(json2, "status");
                if(json3 != NULL)
                { 
                    gDefaultDHCPAlgInfo.status = get_NGILanhostDHCPALGStatusFromString(json3->valuestring);                    
                }            
                json3 = cJSON_GetObjectItem(json2, "dhcpServerAddr");
                if(json3 != NULL)
                {   
                    json4 = cJSON_GetObjectItem(json3, "ss_family");
                    if(json4 != NULL)
                    {
                        gDefaultDHCPAlgInfo.dhcpServerAddr.ss_family =  \
                         get_NGIWANINGIWANIPVersionFromString(json4->valuestring);
                    }
                    if(gDefaultDHCPAlgInfo.dhcpServerAddr.ss_family == AF_INET)
                    {
                        json4 = cJSON_GetObjectItem(json3, "port_number");
                        if(json4 != NULL)
                        {
                            ((struct sockaddr_in *)&(gDefaultDHCPAlgInfo.dhcpServerAddr))->sin_port = \
                                   htons(json4->valueint);
                        }

                        json4 = cJSON_GetObjectItem(json3, "IP_address");
                        if(json4 != NULL)
                        {
                            ((struct sockaddr_in *)&(gDefaultDHCPAlgInfo.dhcpServerAddr))->sin_addr.s_addr = \
                                   inet_addr(json4->valuestring);
                        }
                    }
                    else if(gDefaultDHCPAlgInfo.dhcpServerAddr.ss_family == AF_INET6)
                    {
                        json4 = cJSON_GetObjectItem(json3, "port_number");
                        if(json4 != NULL)
                        {
                            ((struct sockaddr_in6 *)&(gDefaultDHCPAlgInfo.dhcpServerAddr))->sin6_port = \
                                 htons(json4->valueint);;
                        }

                        json4 = cJSON_GetObjectItem(json3, "IP_address");
                        if(json4 != NULL)
                        {
                            inet_pton(AF_INET6, json4->valuestring,  \
                                    &(((struct sockaddr_in6 *)&(gDefaultDHCPAlgInfo.dhcpServerAddr))->sin6_addr));
                        }
                    }
                }  
                json3 = cJSON_GetObjectItem(json2, "isEnabled");
                if(json3 != NULL)
                { 
                    gDefaultDHCPAlgInfo.isEnabled = json3->valueint;                    
                }                 
                json3 = cJSON_GetObjectItem(json2, "currentActiveDevice");
                if(json3 != NULL)
                { 
                    gDefaultDHCPAlgInfo.currentActiveDevice.handle = json3->valueint;                    
                }                
               
 
                json3 = cJSON_GetObjectItem(json2, "numConfiguredDevices");
                if(json3 != NULL)
                { 
                    gDefaultDHCPAlgInfo.numConfiguredDevices = json3->valueint;                    
                }                
                json3 = cJSON_GetObjectItem(json2, "configuredDevices");
                if(json3 != NULL)
                { 
                    NGI_MOCKS_INFO(("configuredDevices array size = %d",cJSON_GetArraySize(json3)));
                    if((cJSON_GetArraySize(json3) > NGI_DHCP_ALG_DEVICE_MAX_NB) || (cJSON_GetArraySize(json3) == 0) )
                    {
                        status = NGI_STATUS_FAILURE;
                        NGI_MOCKS_ERROR(("ImproperLanhostFile: Number of devices info filled in the configuredDevices table,"  \
                            "is invalid. Value must be between 1 and %d",NGI_DHCP_ALG_DEVICE_MAX_NB));
                        return status;                            
                    }
                    for(counter = 0; counter < cJSON_GetArraySize(json3); counter++)
                    {
                        json4 = cJSON_GetArrayItem(json3, counter);
                        if(json4 != NULL)
                        {
                            json5 = cJSON_GetObjectItem(json4, "dev"); 
                            if(json5 != NULL)
                            {
                                gDefaultDHCPAlgInfo.configuredDevices[counter].device.handle = json5->valueint;
                                NGI_MOCKS_INFO(("index = %d SupportedDevice.handle = %d \n",counter,gDefaultDHCPAlgInfo.configuredDevices[counter].device.handle));                                        
                            }

                            json5 = cJSON_GetObjectItem(json4, "configMethod"); 
                            if(json5 != NULL)
                            {
                                gDefaultDHCPAlgInfo.configuredDevices[counter].configMethod |=  get_NGILanhostconfigMethodFromString(json5->valuestring);
                                  
                                NGI_MOCKS_INFO(("index = %d SupportedDevice.configMethod = %d \n",counter,gDefaultDHCPAlgInfo.configuredDevices[counter].configMethod));                                                                                
                            }                                    
                        }                                    
                    }
                }                      
                
            }
            
        }
    }    
    else if(!strcmp(api, "ngi_lanhost_get_capabilities"))
    {
             
        json1 = cJSON_GetObjectItem(global_lanhost_JSON, "ngi_lanhost_get_capabilities");
        if(json1 != NULL)
        {
            NGI_MOCKS_INFO(("values read from json file for ngi_lanhost_get_capabilities API:"));

            status = get_NGIStatus(json1);
            if(status == NGI_STATUS_OK)
           {
                json2 = get_ElementFromValue(json1, "capabilities");
                if(json2)
                {
                    NGI_MOCKS_INFO(("device handle = %d",(*lanhost_request).get_capabilities.dev.handle));
                    json1 = get_ElementFromArray(json2, "dev",  \
                            (*lanhost_request).get_capabilities.dev.handle, "capabilities");
                    if(json1 != NULL)
                    {

                        json3 = cJSON_GetObjectItem(json1, "features");
                        if(json3 != NULL)
                        {                          
                            
                            NGI_MOCKS_INFO(("features array size = %d",cJSON_GetArraySize(json3)));
                            for(counter = 0; counter < cJSON_GetArraySize(json3); counter++)
                            {
                                json4 = cJSON_GetArrayItem(json3, counter);
                                if(json4 != NULL)
                                {
                                    lanhost_response->get_capabilities.capabilities.features |=  \
                                      get_NGILanhostCapabilityFromString(json4->valuestring);
                                }                                    
                            }
                            NGI_MOCKS_INFO(("features = 0x%x",lanhost_response->get_capabilities.capabilities.features));
                        }
                        json3 = cJSON_GetObjectItem(json1, "ipConfigurationMaxNb");
                        if(json3 != NULL)
                        { 
                            lanhost_response->get_capabilities.capabilities.ipConfigurationMaxNb = json3->valueint;                                                 
                            NGI_MOCKS_INFO(("ipConfigurationMaxNb = %d",lanhost_response->get_capabilities.capabilities.ipConfigurationMaxNb));
                        }                        
                        json3 = cJSON_GetObjectItem(json1, "maxDHCPAlgDevicesInConfig");
                        if(json3 != NULL)
                        { 
                            lanhost_response->get_capabilities.capabilities.maxDHCPAlgDevicesInConfig = json3->valueint;  //TODO
                            NGI_MOCKS_INFO(("maxDHCPAlgDevicesInConfig = %d\n",lanhost_response->get_capabilities.capabilities.maxDHCPAlgDevicesInConfig));  
                            /*Note: This should be lessthan numSupportedHNClientDevcies, otherwise numSupportedHNClientDevcies
                            is copied into maxDHCPAlgDevicesInConfig*/
                        }                          
                        json3 = cJSON_GetObjectItem(json1, "supportedDHCPAlgDevices");
                        if(json3 != NULL)
                        { 
                            NGI_MOCKS_INFO(("supportedDHCPAlgDevices array size = %d",cJSON_GetArraySize(json3)));
                            if((cJSON_GetArraySize(json3) > NGI_DHCP_ALG_DEVICE_MAX_NB) || (cJSON_GetArraySize(json3) == 0) )
                            {
                                status = NGI_STATUS_FAILURE;
                                NGI_MOCKS_ERROR(("ImproperLanhostFile: Number of devices info filled in the supportedDHCPAlgDevices table,"  \
                                    "is invalid. Value must be between 1 and %d",NGI_DHCP_ALG_DEVICE_MAX_NB));
                                return status;                            
                            }
                            lanhost_response->get_capabilities.capabilities.numSupportedDHCPAlgDevices = cJSON_GetArraySize(json3);
                            NGI_MOCKS_INFO(("numSupportedDHCPAlgDevices = %d\n",lanhost_response->get_capabilities.capabilities.numSupportedDHCPAlgDevices));
                            for(counter = 0; counter < cJSON_GetArraySize(json3); counter++)
                            {
                                json4 = cJSON_GetArrayItem(json3, counter);
                                if(json4 != NULL)
                                {
                                    json5 = cJSON_GetObjectItem(json4, "dev"); 
                                    if(json5 != NULL)
                                    {
                                        lanhost_response->get_capabilities.capabilities.supportedDHCPAlgDevices[counter].device.handle = json5->valueint;
                                        NGI_MOCKS_INFO(("index = %d SupportedDevice.handle = %d \n",counter,lanhost_response->get_capabilities.capabilities.supportedDHCPAlgDevices[counter].device.handle));                                        
                                    }

                                    json5 = cJSON_GetObjectItem(json4, "configMethod"); 
                                    if(json5 != NULL)
                                    {
                                        lanhost_response->get_capabilities.capabilities.supportedDHCPAlgDevices[counter].configMethod |=  \
                                          get_NGILanhostconfigMethodFromString(json5->valuestring);
                                        NGI_MOCKS_INFO(("index = %d SupportedDevice.configMethod = %d \n",counter,lanhost_response->get_capabilities.capabilities.supportedDHCPAlgDevices[counter].configMethod));                                                                                
                                    }                                    
                                }                                    
                            }

                            /*Note: This should be lessthan numSupportedHNClientDevcies, otherwise numSupportedHNClientDevcies
                            is copied into maxDHCPAlgDevicesInConfig*/                            

                            if(lanhost_response->get_capabilities.capabilities.maxDHCPAlgDevicesInConfig > \
                                lanhost_response->get_capabilities.capabilities.numSupportedDHCPAlgDevices)
                            {
                                lanhost_response->get_capabilities.capabilities.maxDHCPAlgDevicesInConfig = \
                                    lanhost_response->get_capabilities.capabilities.numSupportedDHCPAlgDevices;
                            }                            
                        }                        
                    }
                }            
            }
        }
    }        
    else if(!strcmp(api, "ngi_lanhost_get_dhcp_server_config"))
    {
        /* all addresses read from config file for one API use same ss_family,
           otherwiae reports NGI_STATUS_IMPROPER_JSON_FILE. */

        json1 = cJSON_GetObjectItem(global_lanhost_JSON, "ngi_lanhost_get_dhcp_server_config");
        if(json1 != NULL)
        {
            status = get_NGIStatus(json1);
        }
        
    }           
    else if(!strcmp(api, "ngi_lanhost_set_dhcp_server_config"))   
    {
        json1 = cJSON_GetObjectItem(global_lanhost_JSON, "ngi_lanhost_set_dhcp_server_config");
        if(json1 != NULL)
        {
            status = get_NGIStatus(json1);
        }        
    }   
    else if(!strcmp(api, "ngi_lanhost_get_preassigned_addr_num_entries"))   
    {
        json1 = cJSON_GetObjectItem(global_lanhost_JSON, "ngi_lanhost_get_preassigned_addr_num_entries");
        if(json1 != NULL)
        {
            status = get_NGIStatus(json1);
        }        
    }
    else if(!strcmp(api, "ngi_lanhost_get_preassigned_addr_entries"))   
    {
        json1 = cJSON_GetObjectItem(global_lanhost_JSON, "ngi_lanhost_get_preassigned_addr_entries");
        if(json1 != NULL)
        {
            status = get_NGIStatus(json1);
        }        
    }
    else if(!strcmp(api, "ngi_lanhost_add_preassigned_addr"))   
    {
        json1 = cJSON_GetObjectItem(global_lanhost_JSON, "ngi_lanhost_add_preassigned_addr");
        if(json1 != NULL)
        {
            status = get_NGIStatus(json1);
        }        
    }
    else if(!strcmp(api, "ngi_lanhost_del_preassigned_addr"))   
    {
        json1 = cJSON_GetObjectItem(global_lanhost_JSON, "ngi_lanhost_del_preassigned_addr");
        if(json1 != NULL)
        {
            status = get_NGIStatus(json1);
        }        
    }
    else if(!strcmp(api, "ngi_lanhost_get_ip_interfaces_num_entries"))   
    {
        json1 = cJSON_GetObjectItem(global_lanhost_JSON, "ngi_lanhost_get_ip_interfaces_num_entries");
        if(json1 != NULL)
        {
            status = get_NGIStatus(json1);
        }        
    }
    else if(!strcmp(api, "ngi_lanhost_get_ip_interfaces"))   
    {
        json1 = cJSON_GetObjectItem(global_lanhost_JSON, "ngi_lanhost_get_ip_interfaces");
        if(json1 != NULL)
        {
            status = get_NGIStatus(json1);
        }        
    }   
    else if(!strcmp(api, "ngi_lanhost_add_ip_interface"))   
    {
        json1 = cJSON_GetObjectItem(global_lanhost_JSON, "ngi_lanhost_add_ip_interface");
        if(json1 != NULL)
        {
            status = get_NGIStatus(json1);
        }        
    } 
    else if(!strcmp(api, "ngi_lanhost_del_ip_interface"))   
    {
        json1 = cJSON_GetObjectItem(global_lanhost_JSON, "ngi_lanhost_del_ip_interface");
        if(json1 != NULL)
        {
            status = get_NGIStatus(json1);
        }        
    }     
    else if(!strcmp(api, "ngi_lanhost_dhcp_alg_get_info"))
#if 1
{
        json1 = cJSON_GetObjectItem(global_lanhost_JSON, "ngi_lanhost_dhcp_alg_get_info");
        if(json1 != NULL)
        {
            status = get_NGIStatus(json1);
            if(status == NGI_STATUS_OK)
            {
                json2 = get_ElementFromValue(json1, "clientInfo");
                if(json2)
                {
                    json1 = get_ElementFromArray(json2, "dev", \
                        (*lanhost_request).dhcp_alg_get_info.dev.handle, "clientInfo");

                    if(json1 != NULL)
                    {
                        json3 = cJSON_GetObjectItem(json1, "status");
                        if(json3 != NULL)
                        {
                            lanhost_response->dhcp_alg_get_info.clientInfo.status = \
                             get_NGILanhostDHCPALGStatusFromString(json3->valuestring);
                        }                     
                        json3 = cJSON_GetObjectItem(json1, "dhcpServerAddr");
                        {
                            json4 = cJSON_GetObjectItem(json3, "ss_family");
                            if(json4 != NULL)
                            {

                                lanhost_response->dhcp_alg_get_info.clientInfo.dhcpServerAddr.ss_family =  \
                                 get_NGIWANINGIWANIPVersionFromString(json4->valuestring);
                            }
                            if(lanhost_response->dhcp_alg_get_info.clientInfo.dhcpServerAddr.ss_family == AF_INET)
                            {
                                json4 = cJSON_GetObjectItem(json3, "port_number");
                                if(json4 != NULL)
                                {
                                    ((struct sockaddr_in *)&(lanhost_response->dhcp_alg_get_info.clientInfo.dhcpServerAddr))->sin_port = \
                                           htons(json4->valueint);
                                }

                                json4 = cJSON_GetObjectItem(json3, "IP_address");
                                if(json4 != NULL)
                                {
                                    ((struct sockaddr_in *)&(lanhost_response->dhcp_alg_get_info.clientInfo.dhcpServerAddr))->sin_addr.s_addr = \
                                           inet_addr(json4->valuestring);
                                }
                            }
                            else if(lanhost_response->dhcp_alg_get_info.clientInfo.dhcpServerAddr.ss_family == AF_INET6)
                            {
                                json4 = cJSON_GetObjectItem(json3, "port_number");
                                if(json4 != NULL)
                                {
                                    ((struct sockaddr_in6 *)&(lanhost_response->dhcp_alg_get_info.clientInfo.dhcpServerAddr))->sin6_port = \
                                         htons(json4->valueint);
                                }

                                json4 = cJSON_GetObjectItem(json3, "IP_address");
                                if(json4 != NULL)
                                {
                                    inet_pton(AF_INET6, json4->valuestring,  \
                                            &(((struct sockaddr_in6 *)&(lanhost_response->dhcp_alg_get_info.clientInfo.dhcpServerAddr))->sin6_addr));
                                }
                            }
                        }     
                        json3 = cJSON_GetObjectItem(json1, "currentActiveDevice");
                        if(json3 != NULL)
                        {
                            lanhost_response->dhcp_alg_get_info.clientInfo.currentActiveDevice.handle = json3->valueint;
                        }
						/*Note: ngi_lanhost_hn_client_set_config_func() should be used to configure the devices,
						Devices shouldn't be configured through ngi_lanhost_hn_client_get_info() function.*/                                                
                    }
                }            
            }
        }
    }

#endif
    else if(!strcmp(api, "ngi_lanhost_dhcp_alg_set_config"))   
    {
        json1 = cJSON_GetObjectItem(global_lanhost_JSON, "ngi_lanhost_dhcp_alg_set_config");
        if(json1 != NULL)
        {
            status = get_NGIStatus(json1);
        }                             
    } 
    else if(!strcmp(api, "ngi_lanhost_dhcp_alg_initiate_search"))   
    {
        json1 = cJSON_GetObjectItem(global_lanhost_JSON, "ngi_lanhost_dhcp_alg_initiate_search");
        if(json1 != NULL)
        {
            status = get_NGIStatus(json1);
        }        
    } 
    else if(!strcmp(api, "ngi_lanhost_dhcp_alg_cancel_search"))   
    {
        json1 = cJSON_GetObjectItem(global_lanhost_JSON, "ngi_lanhost_dhcp_alg_cancel_search");
        if(json1 != NULL)
        {
            status = get_NGIStatus(json1);
        }        
    }     
    else if(!strcmp(api, "ngi_lanhost_dhcp_alg_get_search_status"))   
    {
        json1 = cJSON_GetObjectItem(global_lanhost_JSON, "ngi_lanhost_dhcp_alg_get_search_status");
        if(json1 != NULL)
        {
            json2 = get_ElementFromValue(json1, "searchStatus");
            if(json2)
            {
                json1 = get_ElementFromArray(json2, "dev", \
                    (*lanhost_request).dhcp_alg_get_search_status.dev.handle, "searchStatus");

                if(json1 != NULL)
                {               
                    json3 = cJSON_GetObjectItem(json1, "status");
                    if(json3 != NULL)
                    {
                        lanhost_response->dhcp_alg_get_search_status.searchStatus.status = \
                         get_NGILanhostDHCPALGStatusFromString(json3->valuestring);
                    }                     
                    json3 = cJSON_GetObjectItem(json1, "dhcpServerAddr");
                    {
                        json4 = cJSON_GetObjectItem(json3, "ss_family");
                        if(json4 != NULL)
                        {

                            lanhost_response->dhcp_alg_get_search_status.searchStatus.dhcpServerAddr.ss_family =  \
                             get_NGIWANINGIWANIPVersionFromString(json4->valuestring);
                        }
                        if(lanhost_response->dhcp_alg_get_search_status.searchStatus.dhcpServerAddr.ss_family == AF_INET)
                        {
                            json4 = cJSON_GetObjectItem(json3, "port_number");
                            if(json4 != NULL)
                            {
                                ((struct sockaddr_in *)&(lanhost_response->dhcp_alg_get_search_status.searchStatus.dhcpServerAddr))->sin_port = \
                                       htons(json4->valueint);
                            }

                            json4 = cJSON_GetObjectItem(json3, "IP_address");
                            if(json4 != NULL)
                            {
                                ((struct sockaddr_in *)&(lanhost_response->dhcp_alg_get_search_status.searchStatus.dhcpServerAddr))->sin_addr.s_addr = \
                                       inet_addr(json4->valuestring);
                            }
                        }
                        else if(lanhost_response->dhcp_alg_get_search_status.searchStatus.dhcpServerAddr.ss_family == AF_INET6)
                        {
                            json4 = cJSON_GetObjectItem(json3, "port_number");
                            if(json4 != NULL)
                            {
                                ((struct sockaddr_in6 *)&(lanhost_response->dhcp_alg_get_search_status.searchStatus.dhcpServerAddr))->sin6_port = \
                                     htons(json4->valueint);
                            }

                            json4 = cJSON_GetObjectItem(json3, "IP_address");
                            if(json4 != NULL)
                            {
                                inet_pton(AF_INET6, json4->valuestring,  \
                                        &(((struct sockaddr_in6 *)&(lanhost_response->dhcp_alg_get_search_status.searchStatus.dhcpServerAddr))->sin6_addr));
                            }
                        }
                    }                          
                }
            }            
        }                    
    }    
    return status;

}


