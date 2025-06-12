/**
 ******************************************************************
 *
 * @file mock_ngi_lanhost.h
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


#ifndef __NGI_MOCK_LANHOST_H__
#define __NGI_MOCK_LANHOST_H__


#ifdef __cplusplus
extern "C"
{
#endif

/**************************/
/*        Include         */
/**************************/

/* NGI headers */
#include <nds/ngi_common.h>
#include <nds/ngi_lanhost.h>


#ifdef NGI_MOCKS_DEBUG
void printLanhostCapabilities(NGILANHostCapabilities *capabilities);
void printDHCPServerConfig(NGILANHostDHCPServer *dhcpServerConfig);
void print_ip_interface(NGILANHostIPInterface *ipInterface);
void print_all_ip_interfaces(NGILANHostIPInterface *ipInterfaces,uint32_t arraySize,uint32_t list_size);
void print_all_preassigned_addr_entries(NGIDHCPServerPreassignedAddr *preassignation,uint32_t arraySize,uint32_t list_size);
#if 0
void print_ALG_config(NGIDHCPAlgConfig *clientConfig);
#endif
void print_ALG_info(NGIDHCPAlgInfo *clientInfo);
void print_searchStatus(NGIDHCPAlgSearchStatus *searchStatus);
#endif
/***************************************************************************
 *			Functions
 ***************************************************************************/

NGI_STATUS ngi_lanhost_get_default_params(void);

/* Retrieve the capabilities of the LAN Host. */
 NGI_STATUS ngi_lanhost_get_capabilities_func (
					const NGIDevice * dev, 
					NGILANHostCapabilities * const capabilities);
			
			
/* Retrieve the DHCP Server configuration. */
 NGI_STATUS ngi_lanhost_get_dhcp_server_config_func (
					const NGIDevice *dev, 
					NGILANHostDHCPServer *const conf);

/* Set the DHCP Server configuration. */
 NGI_STATUS ngi_lanhost_set_dhcp_server_config_func (
					const NGIDevice *dev, 
					const NGILANHostDHCPServer *conf);
				

				
/* Retrieve the number of DHCP pre-assigned addresses on this connection instance. */				
 NGI_STATUS ngi_lanhost_get_preassigned_addr_num_entries_func (
					const NGIDevice * dev,
					uint32_t *const nbEntries);
 
/* Retrieve all DHCP pre-assigned address entries. */
 NGI_STATUS ngi_lanhost_get_preassigned_addr_entries_func (
					const NGIDevice * dev,
					NGIDHCPServerPreassignedAddr *const preassignation,
					uint32_t nbEntries);

/* Add a DHCP pre-assigned address entry. */
 NGI_STATUS ngi_lanhost_add_preassigned_addr_func (
					const NGIDevice * dev,
					const NGIDHCPServerPreassignedAddr *preassignation);

/* Del a DHCP pre-assigned address entry. */
 NGI_STATUS ngi_lanhost_del_preassigned_addr_func (
					const NGIDevice * dev,
					const NGIDHCPServerPreassignedAddr *preassignation);
				
				
/* Retrieve the number of IP interfaces on this connection instance. 1 is a typical value for NGIs not supporting Multihomed interfaces. Support for more than one interface instance is Optional. */				
 NGI_STATUS ngi_lanhost_get_ip_interfaces_num_entries_func (
					const NGIDevice * dev,
					uint32_t *const nbEntries);
 
/* Retrieve all the IP interfaces config on this connection instance. */
 NGI_STATUS ngi_lanhost_get_ip_interfaces_func (
					const NGIDevice * dev,
					NGILANHostIPInterface *const ipInterfaces,
					uint32_t arraySize);

		
/* Add an IP interface on this connection instance. */
 NGI_STATUS ngi_lanhost_add_ip_interface_func (
					const NGIDevice * dev,
					const NGILANHostIPInterface *ipInterface);

/* Del an IP interface on this connection instance. */
 NGI_STATUS ngi_lanhost_del_ip_interface_func (
					const NGIDevice * dev,
					const NGILANHostIPInterface *ipInterface);

				
/* Set the DHCP ALG mode configuration. */
NGI_STATUS ngi_lanhost_dhcp_alg_set_config_func (
					const NGIDevice * dev,
					const NGIDHCPAlgConfig *config);

/* Retrieve current config and status about the DHCP ALG mode. */
NGI_STATUS ngi_lanhost_dhcp_alg_get_info_func (
					const NGIDevice * dev, 
					NGIDHCPAlgInfo * const info);

/* Launch the DHCP ALG detection using provided configuration */
NGI_STATUS ngi_lanhost_dhcp_alg_initiate_search_func (
					const NGIDevice * dev,
					const uint32_t	numDevices,
					NGIDHCPAlgDeviceInfo	* const devices);


/* Cancel the DHCP ALG detection. The configuration will stay in previous valid state. */
NGI_STATUS ngi_lanhost_dhcp_alg_cancel_search_func (
					const NGIDevice *dev);


/* Read the current search status. This is independent from the current configuration. */
NGI_STATUS ngi_lanhost_dhcp_alg_get_search_status_func (
					const NGIDevice * dev,
					NGIDHCPAlgSearchStatus * const searchStatus);

#endif /* __NGI_MOCK_LANHOST_H__ */

