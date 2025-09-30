
/*
Copyright (c) NDS Limited 2005-2011

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/


#ifndef _NCM_SERVER_DHCP_ALG_H_
#define _NCM_SERVER_DHCP_ALG_H_

/**************************/
/*        Include         */
/**************************/
#include <ncm.h>
#include <ncm_types.h>                    /* NCM_IF_Name_t, ...        */
#include <ncm_dhcp_alg.h>

#include <ncm_server_interface.h>

/***************************************************************************
 *          Defines
 ***************************************************************************/

typedef SYSTEM_STATUS (*ncm_dhcp_alg_get_capabilities)(
						NCM_SESSION_Handle_t sessionHandle,
						ncm_server_interface_status * interface,
						NCM_DHCP_ALG_Capabilities_t * capabilities);

typedef SYSTEM_STATUS (*ncm_dhcp_alg_get_info)(
						NCM_SESSION_Handle_t sessionHandle,
						ncm_server_interface_status * interface,
						NCM_DHCP_ALG_Info_t * info);

typedef SYSTEM_STATUS (*ncm_dhcp_alg_get_config)(
						NCM_SESSION_Handle_t sessionHandle,
						ncm_server_interface_status * interface,
						NCM_DHCP_ALG_Config_t * config);

typedef SYSTEM_STATUS (*ncm_dhcp_alg_set_config)(
						NCM_SESSION_Handle_t sessionHandle,
						ncm_server_interface_status * interface,
						const NCM_DHCP_ALG_Config_t * config);

typedef SYSTEM_STATUS (*ncm_dhcp_alg_initiate_search)(
						NCM_SESSION_Handle_t sessionHandle,
						ncm_server_interface_status * interface,
						uint32_t numInterfaces,
						const NCM_DHCP_ALG_InterfaceInfo_t * interfaces);

typedef SYSTEM_STATUS (*ncm_dhcp_alg_cancel_search)(
						NCM_SESSION_Handle_t sessionHandle,
						ncm_server_interface_status * interface);

typedef SYSTEM_STATUS (*ncm_dhcp_alg_get_search_status)(
						NCM_SESSION_Handle_t sessionHandle,
						ncm_server_interface_status * interface,
						NCM_DHCP_ALG_SearchStatus_t * searchStatus);

/***************************************************************************
 *          Structures
 ***************************************************************************/
struct ncm_dhcp_alg_vt
{
	ncm_dhcp_alg_get_capabilities   get_capabilities;
	ncm_dhcp_alg_get_info         	get_info;
	ncm_dhcp_alg_get_config         get_config;
	ncm_dhcp_alg_set_config         set_config;
	ncm_dhcp_alg_initiate_search    initiate_search;
	ncm_dhcp_alg_cancel_search   	cancel_search;
	ncm_dhcp_alg_get_search_status  get_search_status;
};

/***************************************************************************
 *          Functions
 ***************************************************************************/

SYSTEM_STATUS ncm_server_dhcp_alg_get_capabilities(
					NCM_SESSION_Handle_t    sessionHandle,
					SYSTEMUTIL_DLIST_List_t interfaces_list,
					const NCM_IF_Name_t     ifName,
					NCM_DHCP_ALG_Capabilities_t * capabilities);

SYSTEM_STATUS ncm_server_dhcp_alg_get_info(
					NCM_SESSION_Handle_t    sessionHandle,
					SYSTEMUTIL_DLIST_List_t interfaces_list,
					const NCM_IF_Name_t     ifName,
					NCM_DHCP_ALG_Info_t * info);

SYSTEM_STATUS ncm_server_dhcp_alg_get_config(
					NCM_SESSION_Handle_t    sessionHandle,
					SYSTEMUTIL_DLIST_List_t interfaces_list,
					const NCM_IF_Name_t     ifName,
					NCM_DHCP_ALG_Config_t * config);

SYSTEM_STATUS ncm_server_dhcp_alg_set_config(
					NCM_SESSION_Handle_t    sessionHandle,
					SYSTEMUTIL_DLIST_List_t interfaces_list,
					const NCM_IF_Name_t     ifName,
					const NCM_DHCP_ALG_Config_t * config);

SYSTEM_STATUS ncm_server_dhcp_alg_initiate_search(
					NCM_SESSION_Handle_t    sessionHandle,
					SYSTEMUTIL_DLIST_List_t interfaces_list,
					const NCM_IF_Name_t     ifName,
					uint32_t numInterfaces,
					const NCM_DHCP_ALG_InterfaceInfo_t * interfaces);

SYSTEM_STATUS ncm_server_dhcp_alg_cancel_search(
					NCM_SESSION_Handle_t    sessionHandle,
					SYSTEMUTIL_DLIST_List_t interfaces_list,
					const NCM_IF_Name_t     ifName);

SYSTEM_STATUS ncm_server_dhcp_alg_get_search_status(
					NCM_SESSION_Handle_t    sessionHandle,
					SYSTEMUTIL_DLIST_List_t interfaces_list,
					const NCM_IF_Name_t     ifName,
					NCM_DHCP_ALG_SearchStatus_t * searchStatus);


#endif /* _NCM_SERVER_DHCP_ALG_H_ */
