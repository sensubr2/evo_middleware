/*****************************************************************************
*  Copyright (c) 1997  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    IP Stack
*  Task/Module Name    :    Additional Interfaces
*  File Name           :    ip_util.H
*  Author              :    K.Cheung
*  Originated          :
*
*  Description         :    The IP util header file
*                           contains function proto types
*                      :
******************************************************************************
*
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.8  $$Author:   WALKERI  $$Date:   Nov 12 2001 10:28:32  $
*
******************************************************************************/

#ifndef IP_UTIL_HEADER_INC
#define IP_UTIL_HEADER_INC

typedef enum
{
  IP_IF_UNKNOWN = 0,
  IP_IF_UP,
  IP_IF_DOWN,
  IP_SUB_IF_UP,
  IP_SUB_IF_DOWN
}OPER_STATUS;

typedef enum
{
	IF_CARRIER_DETECTED = 0,
	IF_IP_ADDRESS_UPDATED
}IP_IF_EVENT;

typedef struct
{
  int          ifNum;       /* valid value if >= 0 */
  IP_IF_TYPE   ifType;
  OPER_STATUS  operStatus;
}IP_IF_INFO;


/* Payload for IP_EV_INTERFACE_STATUS sent to HTTPC when status changes
   to UP or DOWN
*/
typedef struct ip_pl_interface_status
{
  IP_IF_TYPE   ifType;
  OPER_STATUS  operStatus;  /* IP_IF_UP or IP_IF_DOWN only */
  IP_IF_EVENT  event;
}IP_PL_INTERFACE_STATUS;
typedef struct ip_pl_sub_interface_status
{
    OPER_STATUS operStatus;
}IP_PL_SUB_INTERFACE_STATUS;

typedef enum dhcp_status {
    DHCP_FAILED,
    DHCP_SUCCESS
}DHCP_STATUS;

typedef struct ip_pl_ethernet_dhcp_status_update
{
   DHCP_STATUS dhcp_status;
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
   NW_DEV_TYPE  if_type;
#endif
}IP_PL_ETHERNET_DHCP_STATUS_UPDATE;

typedef enum ip_address_type
{
    IP_ADDRESS_STATIC = 0,
    IP_ADDRESS_DYNAMIC = 1
}IP_ADDRESS_TYPE;

typedef struct ip_client_specified_dns_details
{
    IP_ADDRESS_TYPE ip_addr_type; /* static or dynamic */
    ULONG ip_address; /* ip addrees of the dns */
}IP_CLIENT_SPECIFIED_DNS_DEATILS;

STATUS IpIfaceInit(void);
STATUS IpIfaceConfig(IP_NETWK_IFACE *pConfig);
STATUS IpIfaceDial(void);
STATUS GetExtendedError(UBYTE *area, UBYTE *fault);
void   SetExtendedError(UBYTE area, UBYTE fault);
void SetCurrentInterfaceType(IP_IF_TYPE if_type);

void hdicm_config(CABLE_IF_CFG *pConfig);   /* in cablemdm.c */

typedef enum _cmstatus
{
    CM_ACQUIRED_PRIVATEIP=0,
	CM_ACQUIRED_PUBLICIP,
	CM_NOT_CM_DEVICE
}CMSTATUS;

CMSTATUS GetExternalCMStatus(void);

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
void SetInterfaceFailed(IP_IF_TYPE if_type);
BOOLEAN InterfaceFailed(IP_IF_TYPE if_type);
STATUS IpIfaceHangUp(IP_IF_TYPE if_type);
USHORT GetEthernetInterfaceStatus(IP_IF_TYPE if_type);
STATUS IpIfaceInfo(IP_IF_INFO *pIpIfInfo, IP_IF_TYPE if_type);
void UpdateEthernetDhcpStatus(DHCP_STATUS dhcp_status , NW_DEV_TYPE if_type);
#else
void SetInterfaceFailed(void);
BOOLEAN InterfaceFailed(void);
STATUS IpIfaceHangUp(void);
USHORT GetEthernetInterfaceStatus(void);
#ifdef ENABLE_LP64_SUPPORT
BOOLEAN IsIpAddressAcquired(void);
void CloseNetwork(void);
#endif /* ENABLE_LP64_SUPPORT */

STATUS IpIfaceInfo(IP_IF_INFO *pIpIfInfo);
void UpdateEthernetDhcpStatus(DHCP_STATUS dhcp_status);
#endif
BOOLEAN uartIsOpen(int minor_number);
STATUS IpIfaceGetConfig(IP_IF_TYPE if_type, IP_NETWK_IFACE *cfg);
STATUS IpIfaceDialEx(IP_IF_TYPE if_type);
void InitPPPDriver(void);
STATUS DHCPControlEnable(BOOLEAN state);

#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) 
STATUS IpPnPNetworkDeviceConfig(UBYTE *devInterfaceName);
STATUS IpPnPNetworkDeviceHangUp(BOOLEAN stopMonitoringCarrier,UBYTE *devInterfaceName);
#endif /* ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI */

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
STATUS SetIfaceNameByDevType(UBYTE *iface_name,NW_DEV_TYPE dev_type);
STATUS GetIfaceNameByDevType(UBYTE *iface_name,NW_DEV_TYPE dev_type);
STATUS DHCPControlEnableEx(BOOLEAN state, NW_DEV_TYPE nw_dev_type);
#else
STATUS SetDefaultIfaceName(UBYTE *iface_name);
#endif
STATUS GetDefaultIfaceName(UBYTE *iface_name);

STATUS NwInterfaceUp(UBYTE *iface_name);
STATUS NwInterfaceDown(UBYTE *iface_name);
#ifdef ENABLE_IPV6_SUPPORT 
STATUS GetIfaceNameByIndex(UBYTE *iface_name,USHORT iface_index);
#endif

#ifdef POWER_MGR_SUPPORT
void OpenNetwork(void);
#endif /*POWER_MGR_SUPPORT*/

#if defined (SELECT_NETWORK_DEVICE) || defined (ENABLE_DYNAMIC_RETURNPATH)
void SetDiagInterfaceConfig(UBYTE *iface_name);
#endif /* defined (SELECT_NETWORK_DEVICE) || defined (ENABLE_DYNAMIC_RETURNPATH) */

BOOLEAN IsCableModemConfigured(void);

/* ULive01481039 */
void ActionCommLinkConnected(void);

USHORT GetInstallationMode(void);


#endif /* IP_UTIL_HEADER_INC*/

