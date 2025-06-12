/**
 ******************************************************************
 *
 * @file ngi_wanipv6firewall.h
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


#ifndef _NGI_WANIPV6FIREWALL_H_
#define _NGI_WANIPV6FIREWALL_H_

#include "ngi_common.h"



/***************************************************************************
 *			Defines
 ***************************************************************************/


/* WAN IPv6 Firewall Capability bits. */
#define NGI_WANIPV6FIREWALL_FEATURE_INTERNAL_PORT_WILDCARD		(0x00000001U)
#define NGI_WANIPV6FIREWALL_FEATURE_PROTOCOL_WILDCARD			(0x00000002U)



/***************************************************************************
 *			Structures
 ***************************************************************************/

typedef struct
{
	uint32_t	features;	/* Bit field of NGI_WANIPv6FIREWALL_FEATURE_* values. */
} NGIWANIPv6FirewallCapabilities;


typedef struct
{
	NGITime 		leaseDuration;	/* Expiration time of the pinhole. */
	NGIIpAddress 	remoteHost;		/* Source address for the pinhole. This can be wildcarded. */
	NGIPort			remotePort;		/* Source port for the pinhole. This can be wildcarded. */
	NGIPort			internalPort;	/* Destination port for the pinhole. This can be wildcarded if NGI_WANIPv6FIREWALL_FEATURE_INTERNAL_PORT_WILDCARD feature bit is set. */
	NGIProtocol		protocol;		/* The protocol that uses this pinhole. This can be wildcarded if NGI_WANIPv6FIREWALL_FEATURE_PROTOCOL_WILDCARD feature bit is set. */
	NGIIpAddress 	internalClient;	/* Destination address for the pinhole. This can not be wildcarded. */
} NGIWANIPv6FirewallPinhole;



/***************************************************************************
 *			Functions
 ***************************************************************************/

/* Get the WAN IPv6 Firewall capabilities. */ 
typedef NGI_STATUS (*ngi_wanipv6firewall_get_capabilities) (
					const NGIDevice * dev, 
					NGIWANIPv6FirewallCapabilities * const capabilities);
					

/* Get the WAN IPv6 Firewall enable status. */ 					
typedef NGI_STATUS (*ngi_wanipv6firewall_get_enabled) (
					const NGIDevice * dev, 
					uint8_t 		* isEnabled);
					
					
/*	Add an inbound pinhole in the firewall. */
typedef NGI_STATUS (*ngi_wanipv6firewall_add_pinhole) (
					const NGIDevice * dev, 					
					const NGIWANIPv6FirewallPinhole	* pinhole,
					uint32_t		* pinholeID);
					
			
/* Updates a pinhole’s lease time. */		
typedef NGI_STATUS (*ngi_wanipv6firewall_update_pinhole) (
			const NGIDevice * dev,
			uint32_t		pinholeID,
			NGITime			leaseDuration);
			
/* Delete the specified pinhole. */
typedef NGI_STATUS (*ngi_wanipv6firewall_del_pinhole) (
					const NGIDevice * dev,
					uint32_t		pinholeID);


					
									
/* WANIPv6Firewall functions array. */
typedef struct
{
	ngi_wanipv6firewall_get_capabilities		get_capabilities;
	ngi_wanipv6firewall_get_enabled				get_enabled;
	ngi_wanipv6firewall_add_pinhole				add_pinhole;
	ngi_wanipv6firewall_del_pinhole				del_pinhole;
	ngi_wanipv6firewall_update_pinhole			update_pinhole;
} NGIWANIPv6FirewallVTable_v1;



#endif /* _NGI_WANIPV6FIREWALL_H_ */




