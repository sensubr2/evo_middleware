/**
 ******************************************************************
 *
 * @file ngi_wanipconnection.h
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


#ifndef _NGI_WANIPCONNECTION_H_
#define _NGI_WANIPCONNECTION_H_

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

/* Prefix for WAN IP Configuration errors. */
/*#define NGI_WANIPCONNECTION_STATUS		(0xFE000000U)*/


/* WAN IP capabilities features. */
#define NGI_WANIPCONNECTION_FEATURE_EVENTS							(0x00000001U)
#define NGI_WANIPCONNECTION_FEATURE_CONTROL							(0x00000002U)
#define NGI_WANIPCONNECTION_FEATURE_PORT_MAPPING					(0x00000004U)
#define NGI_WANIPCONNECTION_FEATURE_PORT_MAPPING_SPEC_REMOTE_HOST	(0x00000008U)


#define NGIDNSSRV_MAX_NB	(3U)


/* WAN IP events. */
#define NGI_WANIPCONNECTION_EVENT_UNCONFIGURED				(0x00000001U)
#define NGI_WANIPCONNECTION_EVENT_CONNECTING				(0x00000002U)
#define NGI_WANIPCONNECTION_EVENT_CONNECTED					(0x00000004U)
#define NGI_WANIPCONNECTION_EVENT_DISCONNECTING				(0x00000008U)
#define NGI_WANIPCONNECTION_EVENT_DISCONNECTED				(0x00000010U)
#define NGI_WANIPCONNECTION_EVENT_NEW_EXTERNAL_IP_ADDR		(0x00000020U)


/* Specifies the connection type of the connection instance.
 */
typedef uint32_t NGIWANIPConnectionType;

#define NGI_WANIPCONNECTION_TYPE_UNCONFIGURED				(0x00000001U)
#define NGI_WANIPCONNECTION_TYPE_IP_ROUTED					(0x00000002U)
#define NGI_WANIPCONNECTION_TYPE_IP_BRIDGED					(0x00000004U)


/***************************************************************************
 *			Enums
 ***************************************************************************/
 

/* Current status of the connection.
 */
typedef enum
{
	NGI_WANIPCONNECTION_STATUS_UNDEF				= (0U),	/* Not used */
	NGI_WANIPCONNECTION_STATUS_UNCONFIGURED			= (1U),
	NGI_WANIPCONNECTION_STATUS_CONNECTING			= (2U),
	NGI_WANIPCONNECTION_STATUS_CONNECTED			= (3U),
	NGI_WANIPCONNECTION_STATUS_DISCONNECTING		= (4U),
	NGI_WANIPCONNECTION_STATUS_DISCONNECTED			= (5U),
	NGI_WANIPCONNECTION_STATUS_LASTVALUE			= (6U)	/* Not used */
} NGIWANIPConnectionStatus;

/* The cause of failure for the last connection setup attempt.
 */
typedef enum
{
	NGI_WANIPCONNECTION_ERROR_UNDEF						= (0U),	/* Not used */
	NGI_WANIPCONNECTION_ERROR_NONE						= (1U),
	NGI_WANIPCONNECTION_ERROR_COMMAND_ABORTED			= (2U),
	NGI_WANIPCONNECTION_ERROR_NOT_ENABLED_FOR_INTERNET	= (3U),
	NGI_WANIPCONNECTION_ERROR_USER_DISCONNECT			= (4U),
	NGI_WANIPCONNECTION_ERROR_ISP_DISCONNECT			= (5U),
	NGI_WANIPCONNECTION_ERROR_IDLE_DISCONNECT			= (6U),
	NGI_WANIPCONNECTION_ERROR_FORCED_DISCONNECT			= (7U),
	NGI_WANIPCONNECTION_ERROR_NO_CARRIER				= (8U),
	NGI_WANIPCONNECTION_ERROR_IP_CONFIGURATION			= (9U),
	NGI_WANIPCONNECTION_ERROR_UNKNOWN					= (10U),
	NGI_WANIPCONNECTION_ERROR_LASTVALUE					= (11U)	/* Not used */
} NGIWANIPConnectionError;



/***************************************************************************
 *			Structures
 ***************************************************************************/

typedef struct {
	uint32_t	features;
} NGIWANIPConnectionCapabilities;


typedef struct
{
	uint8_t 			enable;
	NGIWANIPConnectionType		connectionType;
	uint8_t				NATEnabled;
	NGIAddressingType	addressingType;
	NGIIpAddress		externalIPAddress;
	uint32_t			prefixLength;
	NGIIpAddress		defaultGateway;

	uint8_t				DNSEnabled;
	uint32_t			nbDNSServers;
	NGIIpAddress		DNSServers[NGIDNSSRV_MAX_NB];
	NGIMacAddress		MACAddress;
} NGIWANIPConnectionConfig;


/* WAN IP Connection device status. */
typedef struct
{
	NGIWANIPConnectionStatus	connectionStatus;
	NGITime						uptime;
	NGIWANIPConnectionError		lastConnectionError;
} NGIWANIPConnectionStatusInfo;


typedef struct
{
	NGITime 		leaseDuration;
	NGIIpAddress 	remoteHost;
	NGIPort			externalPort;
	NGIPort			internalPort;
	NGIProtocol		protocol;
	NGIIpAddress 	internalClient;
	uint8_t			description[NGINAME_SIZE];
} NGIPortMapping;


typedef struct
{
	uint32_t	event;
	NGIDevice	device;
} NGIWANIPConnectionEvent;


/***************************************************************************
 *			Functions
 ***************************************************************************/



/* Get the WAN IP capabilities. */ 
typedef NGI_STATUS (*ngi_wanipconnection_get_capabilities) (
					const NGIDevice * dev, 
					NGIWANIPConnectionCapabilities * const capabilities);

/* Retrieve the connection configuration. */
typedef NGI_STATUS (*ngi_wanipconnection_get_config) ( 
					const NGIDevice * dev, 
					NGIWANIPConnectionConfig * const config);
				
				
/* Set the connection enable state. */
typedef NGI_STATUS (*ngi_wanipconnection_control) ( 
				const NGIDevice * dev, 
				uint8_t enable);
				
/* Retrieve the connection status. */
typedef NGI_STATUS (*ngi_wanipconnection_get_status_info) ( 
				const NGIDevice * dev, 
				NGIWANIPConnectionStatusInfo * const statusInfo);
				
				

/* Total number of port mapping entries on this connection instance. */
typedef NGI_STATUS (*ngi_wanipconnection_get_port_mapping_num_entries) ( 
				const NGIDevice * dev, 
				uint32_t * const nbEntries);
			
/* Retrieve a Port Mapping entry based on the index value. */
typedef NGI_STATUS (*ngi_wanipconnection_get_port_mapping_table) ( 
				const NGIDevice * dev,
				NGIPortMapping * const portMappingTable,
				uint32_t nbEntries);

typedef NGI_STATUS (*ngi_wanipconnection_add_port_mapping) ( 
				const NGIDevice * dev, 
				const NGIPortMapping * portMapping);
	
typedef NGI_STATUS (*ngi_wanipconnection_del_port_mapping) ( 
				const NGIDevice * dev, 
				const NGIPortMapping * portMapping);	

				
typedef NGI_STATUS (*ngi_wanipconnection_open_event_queue) (
				int * const fd);
				
typedef NGI_STATUS (*ngi_wanipconnection_close_event_queue) (
				const int fd);

typedef NGI_STATUS (*ngi_wanipconnection_subscribe_events) (
				const int fd,
				const uint32_t events);

typedef NGI_STATUS (*ngi_wanipconnection_get_event) (
				const int fd,
				NGIWANIPConnectionEvent * const event);



				
/* WANIPConnection functions array. */
typedef struct
{
	ngi_wanipconnection_get_capabilities		get_capabilities;
	ngi_wanipconnection_get_config				get_config;
	ngi_wanipconnection_control				control;
	ngi_wanipconnection_get_status_info			get_status_info;
	
	ngi_wanipconnection_get_port_mapping_num_entries	get_port_mapping_num_entries;
	ngi_wanipconnection_get_port_mapping_table	get_port_mapping_table;
	ngi_wanipconnection_add_port_mapping		add_port_mapping;
	ngi_wanipconnection_del_port_mapping		del_port_mapping;
	
	ngi_wanipconnection_open_event_queue		open_event_queue;
	ngi_wanipconnection_close_event_queue		close_event_queue;
	ngi_wanipconnection_subscribe_events		subscribe_events;
	ngi_wanipconnection_get_event				get_event;
} NGIWANIPConnectionVTable_v1;

#ifdef __cplusplus
};
#endif
#endif /* _NGI_WANIPCONNECTION_H_ */



