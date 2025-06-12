/**
 ******************************************************************
 *
 * @file ngi_common.h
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

#ifndef __NDS_NGI_COMMON_H__
#define __NDS_NGI_COMMON_H__

#ifdef __cplusplus
extern "C"
{
#endif

/**************************/
/*        Include         */
/**************************/

/* Posix headers */
#include <stdint.h>
#include <sys/socket.h>

/***************************************************************************
 *			Defines
 ***************************************************************************/
#define NGINAME_SIZE	(256U)


/* errors */
typedef uint32_t	NGI_STATUS;

/* Device handle value reserved to indicate an invalid value. Can be used by the client to indicate a device structure still not initialized. */
#define NGI_INVALID_HANDLE		(0xFFFFFFFFU)

/* Prefix for common errors. */
#define NGI_COMMON_STATUS		(0xFF000000U)

/* Action succeeded. */
#define NGI_STATUS_OK					(NGI_COMMON_STATUS | 0x00U)
/* Generic failure. */
#define NGI_STATUS_FAILURE				(NGI_COMMON_STATUS | 0x01U)
/* Insufficient memory to complete the operation. */
#define NGI_STATUS_NO_MEMORY			(NGI_COMMON_STATUS | 0x02U)
/* Connection error. This may occur when the connection with the remote Internet gateway is broken. */
#define NGI_STATUS_CONNECTION_ERROR		(NGI_COMMON_STATUS | 0x03U)
/* Invalid params. */
#define NGI_STATUS_INVALID_PARAMS		(NGI_COMMON_STATUS | 0x04U)
/* Functionality not supported. */
#define NGI_STATUS_NOT_SUPPORTED		(NGI_COMMON_STATUS | 0x05U)
/* Unknown device. */
#define NGI_STATUS_UNKNOWN_DEVICE		(NGI_COMMON_STATUS | 0x06U)
/* Array index out of bounds. */
#define NGI_STATUS_ARRAY_OUT_OF_BOUNDS	(NGI_COMMON_STATUS | 0x07U)
/* The event queue has overflowed. */
#define NGI_STATUS_EVENT_QUEUE_OVERFLOW	(NGI_COMMON_STATUS | 0x08U)
/* Element not found. */
#define NGI_STATUS_NOT_FOUND			(NGI_COMMON_STATUS | 0x09U)



#define NGI_PROTOCOL_UDP				(0x00000001U)
#define NGI_PROTOCOL_TCP				(0x00000002U)


#define NGI_ADDRESSING_TYPE_UNCONFIGURED	(0x00000000U)
#define NGI_ADDRESSING_TYPE_DHCP			(0x00000001U)
#define NGI_ADDRESSING_TYPE_STATIC			(0x00000002U)
#define NGI_ADDRESSING_TYPE_AUTOIP			(0x00000004U)
#define NGI_ADDRESSING_TYPE_AUTOCONF		(0x00000008U)
#define NGI_ADDRESSING_TYPE_DHCP6			(0x00000010U)


/***************************************************************************
 *			Types
 ***************************************************************************/
typedef uint32_t		NGITime;
typedef uint32_t		NGIPort;

typedef struct sockaddr_storage		NGIIpAddress;	/* IPv4 or IPv6 */
typedef uint32_t					NGISubnetMask;
typedef uint8_t						NGIMacAddress[6];

typedef uint32_t 		NGIProtocol;
typedef uint32_t 		NGIAddressingType;


typedef uint32_t 		NGIServiceVersion;




/***************************************************************************
 *			Enums
 ***************************************************************************/

/* Device services */
typedef enum
{
	NGI_SERVICE_UNDEF					= (0U),
	NGI_SERVICE_DEVICE_INFO				= (1U),
	NGI_SERVICE_WAN_IP_CONNECTION		= (2U),
	NGI_SERVICE_CABLE_LINK_CONFIG		= (3U),
	NGI_SERVICE_LAN_HOST_CONFIG			= (4U),
	NGI_SERVICE_WIFI_CONFIGURATION		= (5U),
	NGI_SERVICE_POWER_MANAGEMENT		= (6U),
	NGI_SERVICE_QOS_MANAGEMENT			= (7U),
	NGI_SERVICE_LAYER_3_FORWARDING		= (8U),
	NGI_SERVICE_LAN_ETH_CONFIG			= (9U),
	NGI_SERVICE_BRIDGE_CONFIG			= (10U),
	NGI_SERVICE_WAN_IPV6_FIREWALL		= (11U),
	NGI_SERVICE_LASTVALUE				= (12U)
} NGIService;



/***************************************************************************
 *			Structures
 ***************************************************************************/
typedef struct
{
	uint32_t	handle;		/* handle of the device. */
} NGIDevice;


/***************************************************************************
 *			Functions
 ***************************************************************************/

/* Initialise the API. */
NGI_STATUS ngi_initialise ( const int priority );

/* Open a connection with the remote Internet Gateway to monitor. */
NGI_STATUS ngi_connect( const struct sockaddr_storage * addr );

/* Close the connection with the remote Internet Gateway. */
NGI_STATUS ngi_disconnect( void );

/* Terminate the API. */
NGI_STATUS ngi_terminate( void );


/* Get the number of Devices instances in this Internet Gateway device. */
NGI_STATUS ngi_get_num_devices ( uint32_t *const nbDev );

/* Retrieve device structure from index. */
NGI_STATUS ngi_get_device ( 
				NGIDevice *const dev, 
				uint32_t idx );				
				
/* Get the number of services for this device. Can be used to allocate the services array for NGI_GetDeviceServices.
 */
NGI_STATUS ngi_get_device_num_services ( 
				const  NGIDevice * dev, 
				uint32_t  *const nbServ   );
				
/* Retrieve the services array for this device. */
NGI_STATUS ngi_get_device_services ( 
				const NGIDevice * dev, 
				NGIService *const services );
					
				

/* Read the version of a service implementation. */				
NGI_STATUS ngi_get_service_version( 
				NGIService service,
				NGIServiceVersion *const version);		
				
/* Retrieve the functions array for a service. */
NGI_STATUS ngi_get_service_vt( 
				NGIService service,
				void *const vt,
				uint32_t vt_size);

#ifdef __cplusplus
};
#endif

#endif /* __NDS_NGI_COMMON_H__ */

