/**
 ******************************************************************
 *
 * @file ngi_lanhost.h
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


#ifndef __NGI_LANHOST_H__
#define __NGI_LANHOST_H__


#ifdef __cplusplus
extern "C"
{
#endif

/**************************/
/*        Include         */
/**************************/

/* NGI headers */
#include <nds/ngi_common.h>


/***************************************************************************
 *			Defines
 ***************************************************************************/

/* Prefix for LAN Host errors */
#define NGI_STATUS_LANHOST									(0xFC000000U)
/* The DHCP ALG does not support this configuration */
#define NGI_STATUS_LANHOST_DHCP_ALG_UNSUPPORTED_CONFIG		(NGI_STATUS_LANHOST | 0x01U)
/* The DHCP ALG is busy */
#define NGI_STATUS_LANHOST_DHCP_ALG_BUSY					(NGI_STATUS_LANHOST | 0x02U)


#define NGI_LANHOST_DNSSRV_MAX_NB		(3U)	/* Max Number of DNS Servers */

#define	NGI_LANHOST_ROUTERS_MAX_NB		(3U)	/* Max Number of Routers */

/* DHCP ALG Max Number of Devices */
#define NGI_DHCP_ALG_DEVICE_MAX_NB		(10U)

/* LAN Host Capability Bits */
#define NGI_LANHOST_FEATURE_IP_ADDRESS_CONFIGURATION		(0x00000001U)
#define NGI_LANHOST_FEATURE_DHCPS_CONFIGURATION				(0x00000002U)
#define NGI_LANHOST_FEATURE_DHCPS_PREASSIGNED_ADDRESSES		(0x00000004U)
#define NGI_LANHOST_FEATURE_DHCP_ALG_METHODS				(0x00000008U)
#define NGI_LANHOST_FEATURE_DHCP_ALG_SEARCH_METHODS			(0x00000010U)

/* DHCP ALG devices configuration methods */
#define NGI_LANHOST_DHCP_ALG_DEVICE_CONFIG_METHOD_NONE  		(0x00000000U)
#define NGI_LANHOST_DHCP_ALG_DEVICE_CONFIG_METHOD_WIFI_PBC		(0x00000001U)
#define NGI_LANHOST_DHCP_ALG_DEVICE_CONFIG_METHOD_WIFI_PIN		(0x00000002U)



/***************************************************************************
 *			Enums
 ***************************************************************************/

typedef enum
{
    NGI_DHCP_ALG_STATUS_UNDEF				= (0U),	/* Not used */
    NGI_DHCP_ALG_STATUS_DISABLED			= (1U),
    NGI_DHCP_ALG_STATUS_SUCCESS				= (2U),
    NGI_DHCP_ALG_STATUS_FAILURE				= (3U),
    NGI_DHCP_ALG_STATUS_CONFLICT			= (4U),
    NGI_DHCP_ALG_STATUS_DISCONNECTED		= (5U),
    NGI_DHCP_ALG_STATUS_SEARCHING			= (6U),
    NGI_DHCP_ALG_STATUS_WIFI_PIN_PAIRING	= (7U),
    NGI_DHCP_ALG_STATUS_WIFI_PBC_PAIRING	= (8U),
    NGI_DHCP_ALG_STATUS_WIFI_ASSOCIATING	= (9U),
    NGI_DHCP_ALG_STATUS_LINK_ERROR			= (10U),
    NGI_DHCP_ALG_STATUS_LASTVALUE			= (11U)	/* Not used */
} NGIDHCPAlgStatus;


/***************************************************************************
 *			Structures
 ***************************************************************************/


typedef struct
{
    NGIDevice	device;
    uint32_t	configMethod;
} NGIDHCPAlgDeviceInfo;


typedef struct 
{
	uint32_t				features;
	uint32_t				ipConfigurationMaxNb;
	uint32_t				maxDHCPAlgDevicesInConfig;
	uint32_t				numSupportedDHCPAlgDevices;
	NGIDHCPAlgDeviceInfo	supportedDHCPAlgDevices[NGI_DHCP_ALG_DEVICE_MAX_NB];
} NGILANHostCapabilities;


typedef struct 
{
	uint8_t				enable;				/* Enables or disables the DHCP server on the LAN interface. */
	uint32_t			prefixLength;		/* The number of contiguous, higher-order bits of the address that make up the network portion of the address provided to a client. */
	NGIIpAddress		DNSServers[NGI_LANHOST_DNSSRV_MAX_NB];	/* List of DNS servers offered to DHCP clients. */ /* Rem: changing this variable allow to bypass the DNS proxy of the router. */
	uint8_t				domainName[NGINAME_SIZE];		/* Sets the domain name to provide to clients on the LAN interface. */
	NGIIpAddress		minAddress;		/* Specifies first address in the pool to be assigned by the DHCP server on the LAN interface. */
	NGIIpAddress		maxAddress;		/* Specifies last address in the pool to be assigned by the DHCP server on the LAN interface. */
	NGIIpAddress		IPRouters[NGI_LANHOST_ROUTERS_MAX_NB];	/* List of IP addresses of routers on this subnet. Also known as default gateway. Support for more than one Router address is Optional. */
	NGITime				DHCPLeaseTime;		/* Specifies the lease time in seconds of client assigned addresses. A value of -1 indicates an infinite lease. */
} NGILANHostDHCPServer;


typedef struct
{
	NGIIpAddress	ipAddress;		/* IP address to be preassigned on the DHCP server. */
	NGIMacAddress	macAddress;		/* MAC address to associate with the preassigned IP address. */
} NGIDHCPServerPreassignedAddr;


typedef struct
{
	NGIIpAddress		ipAddress;			/* IP address of the LAN-side interface of the NGI. */
	uint32_t			prefixLength;		/* The number of contiguous, higher-order bits of the address that make up the network portion of the address. */
	NGIAddressingType	addressingType;		/* The addressing method used to assign the LAN-side IP address of the CPE on this interface. */
} NGILANHostIPInterface;



typedef struct
{
	NGIDHCPAlgStatus	status;
	NGIIpAddress		dhcpServerAddr;
	uint32_t			isEnabled;
	NGIDevice			currentActiveDevice;
	uint32_t			numConfiguredDevices;
	NGIDHCPAlgDeviceInfo 	configuredDevices[NGI_DHCP_ALG_DEVICE_MAX_NB];
} NGIDHCPAlgInfo;


typedef struct
{
	uint8_t		useLastSearch;
	uint8_t		isEnabled;
	uint32_t	numDevices;
	NGIDHCPAlgDeviceInfo	devices[NGI_DHCP_ALG_DEVICE_MAX_NB];
} NGIDHCPAlgConfig;

typedef struct
{
	NGIDHCPAlgDeviceInfo	device;
	NGIDHCPAlgStatus		status;  
	NGIIpAddress			dhcpServerAddr;
} NGIDHCPAlgSearchStatus;


/***************************************************************************
 *			Functions
 ***************************************************************************/
 
/* Retrieve the capabilities of the LAN Host. */
typedef NGI_STATUS (*ngi_lanhost_get_capabilities) (
					const NGIDevice * dev, 
					NGILANHostCapabilities * const capabilities);
			
			
/* Retrieve the DHCP Server configuration. */
typedef NGI_STATUS (*ngi_lanhost_get_dhcp_server_config) (
					const NGIDevice *dev, 
					NGILANHostDHCPServer *const conf);

/* Set the DHCP Server configuration. */
typedef NGI_STATUS (*ngi_lanhost_set_dhcp_server_config) (
					const NGIDevice *dev, 
					const NGILANHostDHCPServer *conf);
				

				
/* Retrieve the number of DHCP pre-assigned addresses on this connection instance. */				
typedef NGI_STATUS (*ngi_lanhost_get_preassigned_addr_num_entries) (
					const NGIDevice * dev,
					uint32_t *const nbEntries);
 
/* Retrieve all DHCP pre-assigned address entries. */
typedef NGI_STATUS (*ngi_lanhost_get_preassigned_addr_entries) (
					const NGIDevice * dev,
					NGIDHCPServerPreassignedAddr *const preassignation,
					uint32_t nbEntries);

/* Add a DHCP pre-assigned address entry. */
typedef NGI_STATUS (*ngi_lanhost_add_preassigned_addr) (
					const NGIDevice * dev,
					const NGIDHCPServerPreassignedAddr *preassignation);

/* Del a DHCP pre-assigned address entry. */
typedef NGI_STATUS (*ngi_lanhost_del_preassigned_addr) (
					const NGIDevice * dev,
					const NGIDHCPServerPreassignedAddr *preassignation);
				
				
/* Retrieve the number of IP interfaces on this connection instance. 1 is a typical value for NGIs not supporting Multihomed interfaces. Support for more than one interface instance is Optional. */				
typedef NGI_STATUS (*ngi_lanhost_get_ip_interfaces_num_entries) (
					const NGIDevice * dev,
					uint32_t *const nbEntries);
 
/* Retrieve all the IP interfaces config on this connection instance. */
typedef NGI_STATUS (*ngi_lanhost_get_ip_interfaces) (
					const NGIDevice * dev,
					NGILANHostIPInterface *const ipInterfaces,
					uint32_t nbEntries);
		
/* Add an IP interface on this connection instance. */
typedef NGI_STATUS (*ngi_lanhost_add_ip_interface) (
					const NGIDevice * dev,
					const NGILANHostIPInterface *ipInterface);

/* Del an IP interface on this connection instance. */
typedef NGI_STATUS (*ngi_lanhost_del_ip_interface) (
					const NGIDevice * dev,
					const NGILANHostIPInterface *ipInterface);
				

/* Set the DHCP ALG mode configuration. */
typedef NGI_STATUS (*ngi_lanhost_dhcp_alg_set_config) (
					const NGIDevice * dev,
					const NGIDHCPAlgConfig *config);

/* Retrieve current config and status about the DHCP ALG mode. */
typedef NGI_STATUS (*ngi_lanhost_dhcp_alg_get_info) (
					const NGIDevice * dev, 
					NGIDHCPAlgInfo * const info);

/* Launch the DHCP ALG detection using provided configuration */
typedef NGI_STATUS (*ngi_lanhost_dhcp_alg_initiate_search) (
					const NGIDevice * dev,
					const uint32_t	numDevices,
					NGIDHCPAlgDeviceInfo	* const devices);


/* Cancel the DHCP ALG detection. The configuration will stay in previous valid state. */
typedef NGI_STATUS (*ngi_lanhost_dhcp_alg_cancel_search) (
					const NGIDevice *dev);


/* Read the current search status. This is independent from the current configuration. */
typedef NGI_STATUS (*ngi_lanhost_dhcp_alg_get_search_status) (
					const NGIDevice * dev,
					NGIDHCPAlgSearchStatus * const searchStatus);
			



typedef struct
{
	ngi_lanhost_get_capabilities			get_capabilities;
	
	ngi_lanhost_get_dhcp_server_config		get_dhcp_server_config;
	ngi_lanhost_set_dhcp_server_config		set_dhcp_server_config;
	
	ngi_lanhost_get_preassigned_addr_num_entries	get_preassigned_addr_num_entries;
	ngi_lanhost_get_preassigned_addr_entries	get_preassigned_addr_entries;
	ngi_lanhost_add_preassigned_addr		add_preassigned_addr;
	ngi_lanhost_del_preassigned_addr		del_preassigned_addr;
	
	ngi_lanhost_get_ip_interfaces_num_entries	get_ip_interfaces_num_entries;
	ngi_lanhost_get_ip_interfaces			get_ip_interfaces;
	ngi_lanhost_add_ip_interface			add_ip_interface;
	ngi_lanhost_del_ip_interface			del_ip_interface;
	
	ngi_lanhost_dhcp_alg_set_config			dhcp_alg_set_config;
	ngi_lanhost_dhcp_alg_get_info			dhcp_alg_get_info;
	ngi_lanhost_dhcp_alg_initiate_search	dhcp_alg_initiate_search;
	ngi_lanhost_dhcp_alg_cancel_search		dhcp_alg_cancel_search;
	ngi_lanhost_dhcp_alg_get_search_status	dhcp_alg_get_search_status;
} NGILANHostVTable_v1;

#ifdef __cplusplus
}
#endif

#endif /* __NGI_LANHOST_H__ */
