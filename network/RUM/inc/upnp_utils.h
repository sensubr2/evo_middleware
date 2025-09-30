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
*  File Name		   :  upnp_utils.h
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
#ifndef __UPNP_UTILS_H
#define __UPNP_UTILS_H
/* ANSI includes */
#include <string.h>

/* General ncludes */
#include "type.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Netwrk Wrap includes */
#include "nwtype.h"
#include "nwapi.h"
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

STATUS UPNP_UTIL_GetIPv4Address(char * iface_name, IPADDRESS *iface_IpAddress);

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

STATUS UPNP_UTIL_GetIPv4AddressAsString(char * iface_name, char *iface_str_IpAddress);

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

STATUS UPNP_UTIL_GetMACAddress(char * iface_name, UBYTE * iface_mac_address);
#endif

