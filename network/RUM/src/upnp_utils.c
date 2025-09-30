/*****************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************/
/******************************************************************************
*
*  Project Name 	   :  Evolution CD
*  Task/Module Name    :  helper utilities for upnp
*  File Name		   :  upnp_utils.c
*  Author			   :  Sujit P
*
*  Description		   :  Currently only Network related calls for IP / MAC address
*					   :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
#include <stdio.h>
#include "upnp_utils.h"


/* Define for the maximum address array size */  /*SKP - as taken from NetDiags.c*/
#define MAX_IP_ADDR_CNT     (2)

#ifndef AF_INET
#define AF_INET     2       /*!<  internetwork: UDP, TCP, etc. */
#endif

#ifndef MAC_ADDR_SIZE
#define MAC_ADDR_SIZE 6
#endif

#define BYTE_0_MASK 0x000000FF
#define BYTE_1_MASK 0x0000FF00
#define BYTE_2_MASK 0x00FF0000
#define BYTE_3_MASK 0xFF000000



/******************************************************************************
 *  Function Name : UPNP_UTIL_GetIPv4Address
 *****************************************************************************/
 /*!
 *  \brief        : UPNP_UTIL_GetIPv4Address - gets ip address into structre
 *  \param[in]    : interface name
 *  \param[in.out]    : ip address structure
 *
 *  \return       : OK/ NOT_OK.
 *
 *****************************************************************************/

STATUS UPNP_UTIL_GetIPv4Address(char * iface_name, IPADDRESS *iface_IpAddress)
{
    NW_IP_ADDR if_ip_addresses[MAX_IP_ADDR_CNT];
    NW_UINT32_T num_addresses = MAX_IP_ADDR_CNT, num_addresses_returned = 0;
    STATUS if_status = NOT_OK;
	NW_UINT32_T if_filter = NW_FILTER_IPV4;
	NW_UINT16_T i =0;
	if ((iface_name != NULL) && (iface_IpAddress != NULL))
	{
	
		if_status = NWGetIfaceIPAddrs(iface_name,
								   if_ip_addresses,
								   num_addresses,
								   &num_addresses_returned,
								   if_filter);
		if((if_status == OK) && (0 != num_addresses_returned))
		{
			
			for(i = 0; i < num_addresses_returned; i++)
			{
				/* Check if IP-v4 address */
				if(AF_INET == if_ip_addresses[i].type)
				{
					iface_IpAddress->type = IPV4_ADDRESS_TYPE;
					iface_IpAddress->address.IPv4_Address = if_ip_addresses[i].address.ipv4_addr;
					if_status = OK;
				}
			}
		}
	}
	
	return if_status;
}


/******************************************************************************
 *  Function Name : UPNP_UTIL_GetIPv4AddressAsString
 *****************************************************************************/
 /*!
 *  \brief        : UPNP_UTIL_GetIPv4AddressAsString - gets ip address into string
 *			Caller must have allocated enough memory for IPv4 address!!
 *  \param[in]    : interface name
 *  \param[in/out]    : char buffer
 *
 *  \return       : OK/ NOT_OK.
 *
 *****************************************************************************/

STATUS UPNP_UTIL_GetIPv4AddressAsString(char * iface_name, char *iface_str_IpAddress)
{
    STATUS if_status = NOT_OK;
	IPADDRESS nw_iface_ip = {0};
	unsigned char ipbyte0 = 0, ipbyte1 = 0, ipbyte2 = 0, ipbyte3 = 0;
	if ((iface_name != NULL) && (iface_str_IpAddress != NULL))
	{
		if_status = UPNP_UTIL_GetIPv4Address(iface_name, &nw_iface_ip);
		if((if_status == OK))
		{
			ipbyte0 = nw_iface_ip.address.IPv4_Address & BYTE_0_MASK;
			ipbyte1 = (nw_iface_ip.address.IPv4_Address & BYTE_1_MASK) >> 8;
			ipbyte2 = (nw_iface_ip.address.IPv4_Address & BYTE_2_MASK) >> 16;
			ipbyte3 = (nw_iface_ip.address.IPv4_Address & BYTE_3_MASK) >> 24;		
		}
	}
	sprintf(iface_str_IpAddress,"%d.%d.%d.%d",ipbyte0,ipbyte1,ipbyte2,ipbyte3);
	return if_status;
}

/******************************************************************************
 *  Function Name : UPNP_UTIL_GetMACAddress
 *****************************************************************************/
 /*!
 *  \brief        : UPNP_UTIL_GetMACAddress - gets mac address into byte array
 *			Caller must have allocated enough memory for mac address!!
 *  \param[in]    : interface name
 *  \param[in/out]    : byte buffer
 *
 *  \return       : OK/ NOT_OK.
 *
 *****************************************************************************/

STATUS UPNP_UTIL_GetMACAddress(char * iface_name, UBYTE * iface_mac_address)
{
    STATUS if_status = NOT_OK;
    NW_HW_ADDR hw_address;
	if ((iface_name != NULL) && (iface_mac_address != NULL))
	{
		if(OK == NWGetIfaceHWAddr(iface_name, &hw_address))
		{
			memcpy(iface_mac_address,hw_address.address.ethernet,MAC_ADDR_SIZE);
			if_status = OK;
		}
	}
	
	return if_status;
}

