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

#include <errno.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <ctype.h>
#include <unistd.h>

#define MAX_MIN_COLON_COUNT 5
#define MAX_HEX_COUNT   12
#define MAX_HEX_BETWEEN_COLONS 2

unsigned char get_hex(char input_char);
int MACAddrFromString(char *input, unsigned char hw_addr[],int hw_addr_len);

static cJSON *global_wanipconnection_JSON;

/* To share the global json variable with  files
   only necessary. */
cJSON *get_wanipconnection_global_json(void)
{
    return global_wanipconnection_JSON;
}

void set_wanipconnection_global_json_null(void)
{
  global_wanipconnection_JSON = NULL;
}

/* Display an MAC address in readable format. */
char *print_mac_address(unsigned char *ptr)
{
    static char buff[64];

    snprintf(buff, sizeof(buff), "%02X:%02X:%02X:%02X:%02X:%02X",
            (ptr[0] & 0xFF), (ptr[1] & 0xFF), (ptr[2] & 0xFF),
            (ptr[3] & 0xFF), (ptr[4] & 0xFF), (ptr[5] & 0xFF)
            );
    return (buff);
}

/*Returns hexa decimal value of a hexa decimal*/
unsigned char get_hex(char input_char)
{
    if (isdigit(input_char))
        return(input_char - '0');
    else if (input_char >= 'a' && input_char <= 'f')
        return(input_char - 'a' + 10);
    else if (input_char >= 'A' && input_char <= 'F')
        return(input_char - 'A' + 10);    
    else 
        return 0;
}

/*Derives MAC Address from String*/
int MACAddrFromString(char *input, unsigned char hw_addr[],int hw_addr_len)
{
    int colon_count = 0,hex_count = 0;
    int hex_btw_cols_count =0;
    char *verify_input = input;
    int byte_count;
    char Buf[128];
    char *user_input = Buf;

    if(input == NULL)
    {
        NGI_MOCKS_ERROR(("Input string is NULL."));
        return -1;
    }
    NGI_MOCKS_INFO(("input address = %s\n",input));
    strncpy(user_input,input,strlen(input));

    /*This loop verifies the input string*/
    while(*verify_input != '\0')
    {
        if(*verify_input == ':')
        {
            colon_count++;
            if(hex_btw_cols_count > MAX_HEX_BETWEEN_COLONS)
            {
                NGI_MOCKS_ERROR(("Invalid input: More than 2 chars betwen two ':'. \n"));
                return -1;
            }
            hex_btw_cols_count = 0;
        }
        else
        {
            hex_btw_cols_count++;  
            hex_count++;

            if(!isxdigit(*verify_input))
            {
                NGI_MOCKS_ERROR(("Address is invalid. invalid char = %c\n",*verify_input));
                return -1;
            }
        }
        if(colon_count > MAX_MIN_COLON_COUNT || hex_count > MAX_HEX_COUNT)
        {
            NGI_MOCKS_ERROR(("Invalid input: colon_count or hex_count is exceeded.\n"));
            return -1;
        }
        verify_input++;
    }

    if(colon_count != MAX_MIN_COLON_COUNT)
    {
        NGI_MOCKS_ERROR(("Invalid input: colon count(%d) is less than required %d\n", \
                    colon_count,MAX_MIN_COLON_COUNT));
        return -1;
    }

    byte_count = 0;

    /*All validations are done. Input is valid.
      Parse the input and prepare 6-byte char.*/
    if(*user_input == ':')
    {
        hw_addr[byte_count] = 0x00;
        byte_count++;
    }
    else
    {
        hw_addr[byte_count] = get_hex(*(user_input));     
        if(*(user_input+1) != '\0' && *(user_input + 1) != ':' )
        {
            hw_addr[byte_count] = hw_addr[byte_count] << 4;
            hw_addr[byte_count] = hw_addr[byte_count] | (get_hex(*(user_input+1)) & 0x0f);
        }
        byte_count++;
    }

    if(*(user_input+(strlen(user_input)- 1)) == ':')
        hw_addr[hw_addr_len - 1] = 0x00; /*i.e 5*/

    while(*user_input != '\0')
    {
        if(*(user_input+1) != '\0' && *user_input == ':')
        {
            if(*(user_input+1) == ':')
            {
                hw_addr[byte_count] = 0x00;   
            }
            else
            {
                hw_addr[byte_count] = get_hex(*(user_input+1));
                if(*(user_input+2) != '\0' && *(user_input + 2) != ':' )
                {
                    hw_addr[byte_count] = hw_addr[byte_count] << 4;
                    hw_addr[byte_count] = hw_addr[byte_count] | (get_hex(*(user_input+2)) & 0x0f);
                }
            }
            byte_count++;
        }
        user_input++;
    }  
    return 0;
}


void print_NGIIpAddress(NGIIpAddress *addr)
{
    NGI_MOCKS_INFO(("addr type = %d\n",addr->ss_family));
    NGI_MOCKS_INFO(("addr ip = %s\n",inet_ntoa(((struct sockaddr_in *)addr)->sin_addr)));
    NGI_MOCKS_INFO(("addr port = %d\n",((struct sockaddr_in *)addr)->sin_port));
}

    NGI_STATUS
get_wanipconnection_config(char *api, ngi_get_wanipconnection_request_t * wanipconnection_request, 
        ngi_get_wanipconnection_response_t * wanipconnection_response)
{
    int counter = 0,max_length = 0;
    cJSON *json1 = NULL, *json2 = NULL, *json3 = NULL,*json4 = NULL;
    NGI_STATUS status = NGI_STATUS_FAILURE;
    int ss_family_type = 0;
    /*
Note: Purpose of ss_family_type variable. It ensures that
all addresses read from config file for one API use same ss_family, otherwiae reports NGI_STATUS_IMPROPER_JSON_FILE.

When a struct sockaddr_storage variable is used as an output parameter, 
the API library implementation is responsible for ensuring the ss_family field is set.

Where multiple struct sockaddr_storage variables are used as output parameters in the same call, 
they must all have the same ss_family field set. The API library implementation is responsible for ensuring this.
     */

    NGI_MOCKS_ENTER();

    status = parseJSONFile(NGI_WANIPCONNECTION_FILE, &global_wanipconnection_JSON);
    if(status != NGI_STATUS_OK)
    {
        if(status == NGI_STATUS_IMPROPER_JSON_FILE)
            status = NGI_STATUS_FAILURE;
        NGI_MOCKS_ERROR(("Improper WAN IP Connection File"));
        return status;
    }
    if(!strcmp(api, "ngi_wanipconnection_get_capabilities"))
    {
        json1 = cJSON_GetObjectItem(global_wanipconnection_JSON, "ngi_wanipconnection_get_capabilities");
        if(json1 != NULL)
        {
            status = get_NGIStatus(json1);
            if(status == NGI_STATUS_OK)
            {
                json2 = get_ElementFromValue(json1, "capabilities");
                if(json2)
                {
                    json1 = get_ElementFromArray(json2, "dev",  \
                            (*wanipconnection_request).ngi_get_config_request.dev.handle, "capabilities");
                    if(json1 != NULL)
                    {
                        json3 = cJSON_GetObjectItem(json1, "features");
                        if(json3 != NULL)
                        {                            
                            for(counter = 0; counter < cJSON_GetArraySize(json3); counter++)
                            {
                                json4 = cJSON_GetArrayItem(json3, counter);
                                if(json4 != NULL)
                                {
                                    wanipconnection_response->ngi_get_capabilities_response.capabilities.features |=  \
                                      get_NGIWANIPCapabilityFromString(json4->valuestring);
                                }                                    
                            }
                        }
                    }
                }            
            }
        }
    }        
    else if(!strcmp(api, "ngi_wanipconnection_get_config"))
    {
        /* all addresses read from config file for one API use same ss_family,
           otherwiae reports NGI_STATUS_IMPROPER_JSON_FILE. */

        json1 = cJSON_GetObjectItem(global_wanipconnection_JSON, "ngi_wanipconnection_get_config");
        if(json1 != NULL)
        {
            status = get_NGIStatus(json1);
            if(status == NGI_STATUS_OK)
            {
                json2 = get_ElementFromValue(json1, "configs");
                if(json2)
                {
                    json1 = get_ElementFromArray(json2, "dev",  \
                            (*wanipconnection_request).ngi_get_config_request.dev.handle, "config");
                    if(json1 != NULL)
                    {
                        json3 = cJSON_GetObjectItem(json1, "enable");
                        if(json3 != NULL)
                        {
                            wanipconnection_response->ngi_get_config_response.config.enable = json3->valueint;
                        }


                        json3 = cJSON_GetObjectItem(json1, "connectionType");
                        if(json3 != NULL)
                        {
                            wanipconnection_response->ngi_get_config_response.config.connectionType =  \
                             get_NGIWANIPConnectionTypeFromString(json3->valuestring);
                        }

                        json3 = cJSON_GetObjectItem(json1, "NATEnabled");
                        if(json3 != NULL)
                        {
                            wanipconnection_response->ngi_get_config_response.config.NATEnabled = json3->valueint;
                        }    

                        json3 = cJSON_GetObjectItem(json1, "addressingType");
                        if(json3 != NULL)
                        {
                            wanipconnection_response->ngi_get_config_response.config.addressingType =  \
                             get_NGIWANIPaddressingTypeFromString(json3->valuestring);
                        }

                        /*If NGIWANIPConnectionConfig.enabled is 0, the WAN IP connection shall be disabled. In this case:
                          if NGIWANIPConnectionConfig.addressingType is DHCP:
                          the externalIPAddress is not applicable and shall be null;*/
                        if(wanipconnection_response->ngi_get_config_response.config.enable == 0 && \
                                wanipconnection_response->ngi_get_config_response.config.addressingType == NGI_ADDRESSING_TYPE_DHCP)
                        {
                            memset(&(wanipconnection_response->ngi_get_config_response.config.externalIPAddress),0,sizeof(NGIIpAddress));
                        }
                        else
                        {
                            json3 = cJSON_GetObjectItem(json1, "externalIPAddress");
                            if(json3 != NULL)
                            {
                                json4 = cJSON_GetObjectItem(json3, "ss_family");
                                if(json4 != NULL)
                                {
                                    wanipconnection_response->ngi_get_config_response.config.externalIPAddress.ss_family =  \
                                     get_NGIWANINGIWANIPVersionFromString(json4->valuestring);

                                    /* all addresses read from config file for one API use same ss_family,
                                       otherwiae reports NGI_STATUS_IMPROPER_JSON_FILE. */
                                    ss_family_type = wanipconnection_response->ngi_get_config_response.config.externalIPAddress.ss_family;
                                }
                                if(wanipconnection_response->ngi_get_config_response.config.externalIPAddress.ss_family == AF_INET)
                                {
                                    json4 = cJSON_GetObjectItem(json3, "port_number");
                                    if(json4 != NULL)
                                    {
                                        ((struct sockaddr_in *)&(wanipconnection_response->ngi_get_config_response.config.externalIPAddress))->sin_port = \
                                               htons(json4->valueint);;
                                    }

                                    json4 = cJSON_GetObjectItem(json3, "IP_address");
                                    if(json4 != NULL)
                                    {
                                        ((struct sockaddr_in *)&(wanipconnection_response->ngi_get_config_response.config.externalIPAddress))->sin_addr.s_addr = \
                                               inet_addr(json4->valuestring);
                                    }
                                }
                                else if(wanipconnection_response->ngi_get_config_response.config.externalIPAddress.ss_family == AF_INET6)
                                {
                                    json4 = cJSON_GetObjectItem(json3, "port_number");
                                    if(json4 != NULL)
                                    {
                                        ((struct sockaddr_in6 *)&(wanipconnection_response->ngi_get_config_response.config.externalIPAddress))->sin6_port = \
                                             htons(json4->valueint);;
                                    }

                                    json4 = cJSON_GetObjectItem(json3, "IP_address");
                                    if(json4 != NULL)
                                    {
                                        inet_pton(AF_INET6, json4->valuestring,  \
                                                &(((struct sockaddr_in6 *)&(wanipconnection_response->ngi_get_config_response.config.externalIPAddress))->sin6_addr));
                                    }
                                }
                            }
                        }

                        /*If NGIWANIPConnectionConfig.enabled is 0, the WAN IP connection shall be disabled. In this case:
                          if NGIWANIPConnectionConfig.addressingType is DHCP:
                          the subnetMask is not applicable and shall be 0.*/
                        if(wanipconnection_response->ngi_get_config_response.config.enable == 0 && \
                                wanipconnection_response->ngi_get_config_response.config.addressingType == NGI_ADDRESSING_TYPE_DHCP)
                        {
                            memset(&(wanipconnection_response->ngi_get_config_response.config.externalIPAddress),0,sizeof(NGIIpAddress));
                        }
                        else
                        {
                            json3 = cJSON_GetObjectItem(json1, "prefixLength");
                            if(json3 != NULL)
                            {
                                wanipconnection_response->ngi_get_config_response.config.prefixLength = json3->valueint;
                            }  
                        } 

                        json3 = cJSON_GetObjectItem(json1, "defaultGateway");
                        if(json3 != NULL)
                        {
                            json4 = cJSON_GetObjectItem(json3, "ss_family");
                            if(json4 != NULL)
                            {
                                wanipconnection_response->ngi_get_config_response.config.defaultGateway.ss_family =  \
                                  get_NGIWANINGIWANIPVersionFromString(json4->valuestring);
                                /*Verify: all addresses read from config file for one API use same ss_family,
                                  otherwiae reports NGI_STATUS_IMPROPER_JSON_FILE. */
                                if(ss_family_type != 0)
                                {
                                    if(ss_family_type != wanipconnection_response->ngi_get_config_response.config.defaultGateway.ss_family)
                                    {
                                        status = NGI_STATUS_FAILURE;
                                        NGI_MOCKS_ERROR(("Improper WAN IP Connection File"));
                                        return status;
                                    }
                                }
                                else
                                {
                                    ss_family_type = wanipconnection_response->ngi_get_config_response.config.defaultGateway.ss_family;
                                }

                            }
                            if(wanipconnection_response->ngi_get_config_response.config.defaultGateway.ss_family == AF_INET)
                            {
                                json4 = cJSON_GetObjectItem(json3, "port_number");
                                if(json4 != NULL)
                                {
                                    ((struct sockaddr_in *)&(wanipconnection_response->ngi_get_config_response.config.defaultGateway))->sin_port = \
                                       htons(json4->valueint);;
                                }

                                json4 = cJSON_GetObjectItem(json3, "IP_address");
                                if(json4 != NULL)
                                {
                                    ((struct sockaddr_in *)&(wanipconnection_response->ngi_get_config_response.config.defaultGateway))->sin_addr.s_addr = \
                                       inet_addr(json4->valuestring);
                                }
                            }
                            else if(wanipconnection_response->ngi_get_config_response.config.externalIPAddress.ss_family == AF_INET6)
                            {
                                json4 = cJSON_GetObjectItem(json3, "port_number");
                                if(json4 != NULL)
                                {
                                    ((struct sockaddr_in6 *)&(wanipconnection_response->ngi_get_config_response.config.defaultGateway))->sin6_port = \
                                       htons(json4->valueint);;
                                }

                                json4 = cJSON_GetObjectItem(json3, "IP_address");
                                if(json4 != NULL)
                                {
                                    inet_pton(AF_INET6, json4->valuestring,  \
                                            &(((struct sockaddr_in6 *)&(wanipconnection_response->ngi_get_config_response.config.defaultGateway))->sin6_addr));
                                }
                            }
                        }                                        

                        json3 = cJSON_GetObjectItem(json1, "DNSEnabled");
                        if(json3 != NULL)
                        {
                            wanipconnection_response->ngi_get_config_response.config.DNSEnabled = json3->valueint;
                        }                

                        json3 = cJSON_GetObjectItem(json1, "nbDNSServers");
                        if(json3 != NULL)
                        {
                            wanipconnection_response->ngi_get_config_response.config.nbDNSServers = json3->valueint;
                        }                   

                        if(wanipconnection_response->ngi_get_config_response.config.enable == 0)
                        {
                            /*If NGIWANIPConnectionConfig.enabled is 0, the WAN IP connection shall be disabled. In this case,
                              all elements in the NGIWANIPConnectionConfig.DNSServers array shall be 0;
                             */
                            for(counter = 0; counter < NGIDNSSRV_MAX_NB; counter++)
                            {
                                memset(&(wanipconnection_response->ngi_get_config_response.config.DNSServers[counter]),0,   \
                                        sizeof(struct sockaddr_storage));
                            }                         


                        }
                        else
                        {
                            json2 = cJSON_GetObjectItem(json1, "DNSServers");
                            if(json2 != NULL)
                            {
                                for(counter = 0; counter < NGIDNSSRV_MAX_NB; counter++)
                                {
                                    memset(&(wanipconnection_response->ngi_get_config_response.config.DNSServers[counter]),0,   \
                                            sizeof(struct sockaddr_storage));
                                }

                                for(counter = 0; counter < cJSON_GetArraySize(json2); counter++)
                                {
                                    json3 = cJSON_GetArrayItem(json2, counter);
                                    if(json3 != NULL)
                                    {
                                        json4 = cJSON_GetObjectItem(json3, "ss_family");
                                        if(json4 != NULL)
                                        {
                                            wanipconnection_response->ngi_get_config_response.config.DNSServers[counter].ss_family =  \
                                              get_NGIWANINGIWANIPVersionFromString(json4->valuestring);

                                            /*Verify: all addresses read from config file for one API use same ss_family,
                                              otherwiae reports NGI_STATUS_IMPROPER_JSON_FILE. */                                            
                                            if(ss_family_type != 0)
                                            {
                                                if(ss_family_type != wanipconnection_response->ngi_get_config_response.config.DNSServers[counter].ss_family)
                                                {
                                                    status = NGI_STATUS_FAILURE;
                                                    NGI_MOCKS_ERROR(("Improper WAN IP Connection File"));
                                                    return status;
                                                }
                                            }
                                            else
                                            {
                                                ss_family_type = wanipconnection_response->ngi_get_config_response.config.DNSServers[counter].ss_family;
                                            }                                            
                                        }
                                        if(wanipconnection_response->ngi_get_config_response.config.DNSServers[counter].ss_family == AF_INET)
                                        {
                                            json4 = cJSON_GetObjectItem(json3, "port_number");
                                            if(json4 != NULL)
                                            {
                                                ((struct sockaddr_in *)&(wanipconnection_response->ngi_get_config_response.config.DNSServers[counter]))->sin_port = \
                                                    htons(json4->valueint);;
                                            }

                                            json4 = cJSON_GetObjectItem(json3, "IP_address");
                                            if(json4 != NULL)
                                            {
                                                ((struct sockaddr_in *)&(wanipconnection_response->ngi_get_config_response.config.DNSServers[counter]))->sin_addr.s_addr = \
                                                  inet_addr(json4->valuestring);
                                            }
                                        }
                                        else if(wanipconnection_response->ngi_get_config_response.config.externalIPAddress.ss_family == AF_INET6)
                                        {
                                            json4 = cJSON_GetObjectItem(json3, "port_number");
                                            if(json4 != NULL)
                                            {
                                                ((struct sockaddr_in6 *)&(wanipconnection_response->ngi_get_config_response.config.DNSServers[counter]))->sin6_port =  \
                                                   htons(json4->valueint);;
                                            }

                                            json4 = cJSON_GetObjectItem(json3, "IP_address");
                                            if(json4 != NULL)
                                            {
                                                inet_pton(AF_INET6, json4->valuestring, \
                                                        &(((struct sockaddr_in6 *)&(wanipconnection_response->ngi_get_config_response.config.DNSServers[counter]))->sin6_addr));
                                            }
                                        }
                                    }                
                                }
                            }
                        }
                        json3 = cJSON_GetObjectItem(json1, "MACAddress");
                        if(json3 != NULL)
                        {
                            max_length = strlen(json3->valuestring);

                            if(max_length > 6) /*NGIMacAddress size is hard-coded in ngi_common.h, as NGIMacAddress[6];*/
                                max_length = 6;

                            if(0 == MACAddrFromString(json3->valuestring, wanipconnection_response->ngi_get_config_response.config.MACAddress,6))
                            {
                                NGI_MOCKS_INFO(("MACAddrFromString is success. input = %s ADDR = %s\n", \
                                            json3->valuestring,print_mac_address(wanipconnection_response->ngi_get_config_response.config.MACAddress)));
                            }
                            else
                            {
                                NGI_MOCKS_INFO(("\n MACAddrFromString is failed.."));                                
                            }

                        }

                    }              
                }            
            }
        }
    }           
    else if(!strcmp(api, "ngi_wanipconnection_control"))   
    {
        json1 = cJSON_GetObjectItem(global_wanipconnection_JSON, "ngi_wanipconnection_control");
        if(json1 != NULL)
        {
            status = get_NGIStatus(json1);
        }        
    }    
    else if(!strcmp(api, "ngi_wanipconnection_get_status_info"))
    {
        json1 = cJSON_GetObjectItem(global_wanipconnection_JSON, "ngi_wanipconnection_get_status_info");
        if(json1 != NULL)
        {
            status = get_NGIStatus(json1);
            if(status == NGI_STATUS_OK)
            {
                json2 = get_ElementFromValue(json1, "statusInfo");
                if(json2)
                {
                    json1 = get_ElementFromArray(json2, "dev", \
                            (*wanipconnection_request).ngi_get_config_request.dev.handle, "statusInfo");
                    if(json1 != NULL)
                    {
                        json3 = cJSON_GetObjectItem(json1, "connectionStatus");
                        if(json3 != NULL)
                        {
                            wanipconnection_response->ngi_get_status_info_response.statusInfo.connectionStatus = \
                             get_NGIWANIPconnectionStatusFromString(json3->valuestring);
                        }
                        json3 = cJSON_GetObjectItem(json1, "uptime");
                        if(json3 != NULL)
                        {
                            wanipconnection_response->ngi_get_status_info_response.statusInfo.uptime = json3->valueint;
                        }
                        json3 = cJSON_GetObjectItem(json1, "lastConnectionError");
                        if(json3 != NULL)
                        {
                            wanipconnection_response->ngi_get_status_info_response.statusInfo.lastConnectionError = \
                             get_NGIWANIPlastConnectionErrorFromString(json3->valuestring);
                        }                        
                    }
                }            
            }
        }
    }
    else if(!strcmp(api, "ngi_wanipconnection_get_port_mapping_num_entries"))
    {
        json1 = cJSON_GetObjectItem(global_wanipconnection_JSON, \
                "ngi_wanipconnection_get_port_mapping_num_entries");
        if(json1 != NULL)
        {
            status = get_NGIStatus(json1);
            if(status == NGI_STATUS_OK)
            {
                json2 = get_ElementFromValue(json1, "nbEntries");
                if(json2)
                {
                    json1 = get_ElementFromArray(json2, "dev", \
                            (*wanipconnection_request).ngi_get_config_request.dev.handle, "nbEntries");
                    if(json1 != NULL)
                    {
                        wanipconnection_response->ngi_get_port_mapping_num_entries_response.nbEntries = \
                         json1->valueint;                        
                    }
                }            
            }
        }
    }    
    else if(!strcmp(api, "ngi_wanipconnection_add_port_mapping"))
    {
        json1 = cJSON_GetObjectItem(global_wanipconnection_JSON, \
                "ngi_wanipconnection_add_port_mapping");
        if(json1 != NULL)
        {
            status = get_NGIStatus(json1);
        }
    }
    else if(!strcmp(api, "ngi_wanipconnection_del_port_mapping"))
    {
        json1 = cJSON_GetObjectItem(global_wanipconnection_JSON, \
                "ngi_wanipconnection_del_port_mapping");
        if(json1 != NULL)
        {
            status = get_NGIStatus(json1);        
        }
    }
    else if(!strcmp(api, "ngi_wanipconnection_get_port_mapping_table"))
    {
        json1 = cJSON_GetObjectItem(global_wanipconnection_JSON, \
                "ngi_wanipconnection_get_port_mapping_table");
        if(json1 != NULL)
        {
            status = get_NGIStatus(json1); 
        }
    }
    else if(!strcmp(api, "ngi_wanipconnection_open_event_queue"))
    {
        json1 = cJSON_GetObjectItem(global_wanipconnection_JSON, \
                "ngi_wanipconnection_open_event_queue");
        if(json1 != NULL)
        {
            status = get_NGIStatus(json1);                
        }
    }   
    else if(!strcmp(api, "ngi_wanipconnection_close_event_queue"))
    {
        json1 = cJSON_GetObjectItem(global_wanipconnection_JSON,  \
                "ngi_wanipconnection_close_event_queue");
        if(json1 != NULL)
        {
            status = get_NGIStatus(json1);        
        }
    }     
    else if(!strcmp(api, "ngi_wanipconnection_subscribe_events"))
    {
        json1 = cJSON_GetObjectItem(global_wanipconnection_JSON, \
                "ngi_wanipconnection_subscribe_events");
        if(json1 != NULL)
        {
            status = get_NGIStatus(json1);        
        }
    }    
    else if(!strcmp(api, "ngi_wanipconnection_get_event"))
    {
        json1 = cJSON_GetObjectItem(global_wanipconnection_JSON, \
                "ngi_wanipconnection_get_event");
        if(json1 != NULL)
        {
            status = get_NGIStatus(json1);        
        }
    }     
    return status;

}


