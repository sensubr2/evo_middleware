/*****************************************************************************
*  Copyright (c) 1997-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : 
*  File Name        : iface_config.h
*  Author           : Divya K.V.
*  Originated       : 31/12/2012
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:     $
*
******************************************************************************/


#ifndef _IFACE_CONFIG_H
#define _IFACE_CONFIG_H

/*
Please note about various makros used in this file.
CORE_CONFIG_EXTERNAL_CABLE_MODEM :-
This is used for projects which are having return path over external cablemodem
return path configuration follows the below path.
1) APP configures return path as ethernet
2) We get dhcp notification from treck
3) We tell HTTP that we got IP
4) HTTP task uses SNMP to check whether CM has went online or not

CORE_CONFIG_INTERNAL_CABLE_MODEM :-
1) These boxes have CM embedded within the box
2) APP configures return path as ethernet
3) We request SHIM to start polling for Ethernet status
4) ASA internal CM goes online driver gives Ethernet status as on
5) We assume we got IP and inform application of same

TRECK_DHCP_CLIENT_CDI :-

1) This contains the porting details of TRECK dhcp client to CDI boxes
2) Uses Network wrapper to set IP address (we got using DHCP) to linux stack

OCT_USED :-
1) Out of band configuration details for VOD

LEGACY_ENABLE_OCT_AFTER_IP :-
1) If this define is define BOX would be scheduling OCT only after
    acquiring IP address
2) Else during BOOT up

ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI :-
1) USB ethernet device Hot plug support for CDI boxes

CORE_CONFIG_CABLE_MODEM_LINK_DETECTION_VIA_SNMP
This macro is used to configure cable modem interface which doesn't have
ethtool support.

*/

#ifndef ETH_0_INTERFACE
#define ETH_0_INTERFACE "eth0"
#endif

#ifndef ETH_1_INTERFACE
#define ETH_1_INTERFACE "eth1"
#endif

#ifndef CABLE_MODEM_IFACE_NAME
#define CABLE_MODEM_IFACE_NAME      "eth1"
#endif

/*
    Interface name hardcoding for different features, if it is not supplied through defines.mk
    When  all projects updates DEFAULT_ETHERNET_INTERFACE in define.mk, all the below
    switches should be removed.
    warning: DEFAULT_ETHERNET_INTERFACE should be a string,
    null terminated and not exceeding 5 characters in length.
*/
#ifndef DEFAULT_ETHERNET_INTERFACE
#ifdef CORE_CONFIG_INTERNAL_CABLE_MODEM
#define DEFAULT_ETHERNET_INTERFACE ETH_1_INTERFACE
#else /* For all other cases */
#define DEFAULT_ETHERNET_INTERFACE ETH_0_INTERFACE
#endif
#endif /* DEFAULT_ETHERNET_INTERFACE */


void GetIfaceName(USHORT port_index, UBYTE *iface_name);
void SetCurrentIfaceIndex(USHORT port_index);


#endif

