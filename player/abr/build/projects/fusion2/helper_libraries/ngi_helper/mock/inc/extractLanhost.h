/**
******************************************************************
* @file extractDeviceInfo.h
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
#ifndef __MOCK_NGI_EXTRACTLANHOST_H__
#define __MOCK_NGI_EXTRACTLANHOST_H__

#ifdef __cplusplus
extern "C"
{
#endif


#include <nds/ngi_common.h>
#include <nds/ngi_lanhost.h>
#include "libjson/cJSON.h"


cJSON *get_lanhost_global_json(void);
void set_lanhost_global_json_null(void);

typedef struct
{
    NGIDevice dev;
}ngi_lanhost_get_capabilities_request_t;

typedef struct
{
    NGIDevice dev;
}ngi_lanhost_get_dhcp_server_config_request_t;

typedef struct
{
    NGIDevice dev;
}ngi_lanhost_set_dhcp_server_config_request_t;

typedef struct
{
    NGIDevice dev;
}ngi_lanhost_get_preassigned_addr_num_entries_request_t;

typedef struct
{
    NGIDevice dev;
}ngi_lanhost_get_all_preassigned_addr_entries_request_t;

typedef struct
{
    NGIDevice dev;
}ngi_lanhost_add_preassigned_addr_request_t;

typedef struct
{
    NGIDevice dev;
}ngi_lanhost_del_preassigned_addr_request_t;

typedef struct
{
    NGIDevice dev;
}ngi_lanhost_get_ip_interfaces_num_entries_request_t;

typedef struct
{
    NGIDevice dev;
}ngi_lanhost_get_all_ip_interfaces_request_t;


typedef struct
{
    NGIDevice dev;
}ngi_lanhost_add_ip_interface_request_t;

typedef struct
{
    NGIDevice dev;
}ngi_lanhost_del_ip_interface_request_t;

typedef struct
{
    NGIDevice dev;
}ngi_lanhost_dhcp_alg_set_config_request_t;

typedef struct
{
    NGIDevice dev;
}ngi_lanhost_dhcp_alg_get_info_request_t;

typedef struct
{
    NGIDevice dev;
}ngi_lanhost_dhcp_alg_initiate_search_request_t;

typedef struct
{
    NGIDevice dev;
}ngi_lanhost_dhcp_alg_cancel_search_request_t;

typedef struct
{
    NGIDevice dev;
}ngi_lanhost_dhcp_alg_get_search_status_request_t;


typedef union 
{
        ngi_lanhost_get_capabilities_request_t get_capabilities;
	ngi_lanhost_get_dhcp_server_config_request_t get_dhcp_server_config;
	ngi_lanhost_set_dhcp_server_config_request_t set_dhcp_server_config;
	ngi_lanhost_get_preassigned_addr_num_entries_request_t get_preassigned_addr_num_entries;
	ngi_lanhost_get_all_preassigned_addr_entries_request_t get_all_preassigned_addr_entries;
	ngi_lanhost_add_preassigned_addr_request_t add_preassigned_addr;
	ngi_lanhost_del_preassigned_addr_request_t del_preassigned_addr;
	ngi_lanhost_get_ip_interfaces_num_entries_request_t get_ip_interfaces_num_entries;
	ngi_lanhost_get_all_ip_interfaces_request_t get_all_ip_interfaces;
	ngi_lanhost_add_ip_interface_request_t add_ip_interface;
	ngi_lanhost_del_ip_interface_request_t del_ip_interface;
	ngi_lanhost_dhcp_alg_set_config_request_t dhcp_alg_set_config;
	ngi_lanhost_dhcp_alg_get_info_request_t dhcp_alg_get_info;
	ngi_lanhost_dhcp_alg_initiate_search_request_t dhcp_alg_initiate_search;
	ngi_lanhost_dhcp_alg_cancel_search_request_t dhcp_alg_cancel_search;
	ngi_lanhost_dhcp_alg_get_search_status_request_t dhcp_alg_get_search_status;
}ngi_get_lanhost_request_t;



typedef struct 
{
    NGILANHostCapabilities capabilities;
}ngi_lanhost_get_capabilities_response_t;

typedef struct 
{    
    NGILANHostDHCPServer  conf;    
}ngi_lanhost_get_dhcp_server_config_response_t;

typedef struct
{
  int dummy; /*To resolve STBS compilation error*/

}ngi_lanhost_set_dhcp_server_config_response_t;

typedef struct
{
  int dummy; /*To resolve STBS compilation error*/
}ngi_lanhost_get_preassigned_addr_num_entries_response_t;

typedef struct
{    
  int dummy; /*To resolve STBS compilation error*/
}ngi_lanhost_get_all_preassigned_addr_entries_response_t;

typedef struct
{
  int dummy; /*To resolve STBS compilation error*/
}ngi_lanhost_add_preassigned_addr_response_t;

typedef struct
{
  int dummy; /*To resolve STBS compilation error*/
}ngi_lanhost_del_preassigned_addr_response_t;

typedef struct
{
  int bMultiHomedInterfaceSupport;
  NGILANHostIPInterface mainIPInterface;
}ngi_lanhost_get_ip_interfaces_num_entries_response_t;

typedef struct
{
  int dummy; /*To resolve STBS compilation error*/
}ngi_lanhost_get_all_ip_interfaces_response_t;

typedef struct
{
  int dummy; /*To resolve STBS compilation error*/
}ngi_lanhost_add_ip_interface_response_t;

typedef struct
{
  int dummy; /*To resolve STBS compilation error*/
}ngi_lanhost_del_ip_interface_response_t;

typedef struct
{
  NGIDHCPAlgConfig config;    
}ngi_lanhost_dhcp_alg_set_config_response_t;

typedef struct
{
    NGIDHCPAlgInfo clientInfo;
}ngi_lanhost_dhcp_alg_get_info_response_t;

typedef struct
{
  int dummy; /*To resolve STBS compilation error*/
}ngi_lanhost_dhcp_alg_initiate_search_response_t;

typedef struct
{
  int dummy; /*To resolve STBS compilation error*/
}ngi_lanhost_dhcp_alg_cancel_search_response_t;

typedef struct
{
    NGIDHCPAlgSearchStatus searchStatus;    
}ngi_lanhost_dhcp_alg_get_search_status_response_t;


/******************************************/

typedef union 
{
        ngi_lanhost_get_capabilities_response_t get_capabilities;
	ngi_lanhost_get_dhcp_server_config_response_t get_dhcp_server_config;
	ngi_lanhost_set_dhcp_server_config_response_t set_dhcp_server_config;
	ngi_lanhost_get_preassigned_addr_num_entries_response_t get_preassigned_addr_num_entries;
	ngi_lanhost_get_all_preassigned_addr_entries_response_t get_all_preassigned_addr_entries;
	ngi_lanhost_add_preassigned_addr_response_t add_preassigned_addr;
	ngi_lanhost_del_preassigned_addr_response_t del_preassigned_addr;
	ngi_lanhost_get_ip_interfaces_num_entries_response_t get_ip_interfaces_num_entries;
	ngi_lanhost_get_all_ip_interfaces_response_t get_all_ip_interfaces;
	ngi_lanhost_add_ip_interface_response_t add_ip_interface;
	ngi_lanhost_del_ip_interface_response_t del_ip_interface;
	ngi_lanhost_dhcp_alg_set_config_response_t dhcp_alg_set_config;
	ngi_lanhost_dhcp_alg_get_info_response_t dhcp_alg_get_info;
	ngi_lanhost_dhcp_alg_initiate_search_response_t dhcp_alg_initiate_search;
	ngi_lanhost_dhcp_alg_cancel_search_response_t dhcp_alg_cancel_search;
	ngi_lanhost_dhcp_alg_get_search_status_response_t dhcp_alg_get_search_status;
}ngi_get_lanhost_response_t;


/*Function to extract information from device info config file*/
NGI_STATUS get_lanhost_config(char *api, ngi_get_lanhost_request_t * lanhost_request, 
        ngi_get_lanhost_response_t * lanhost_response);

#endif                          /*  */
