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
  IP_IF_DOWN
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

typedef enum dhcp_status {
    DHCP_FAILED,
    DHCP_SUCCESS
}DHCP_STATUS;

typedef struct ip_pl_ethernet_dhcp_status_update
{
   DHCP_STATUS dhcp_status;
}IP_PL_ETHERNET_DHCP_STATUS_UPDATE;

STATUS IpIfaceInit(void);
STATUS IpIfaceInfo(IP_IF_INFO *pIpIfInfo);
STATUS IpIfaceConfig(IP_NETWK_IFACE *pConfig);
STATUS IpIfaceDial(void);
STATUS IpIfaceHangUp(void);
STATUS GetExtendedError(UBYTE *area, UBYTE *fault);
void   SetExtendedError(UBYTE area, UBYTE fault);
void UpdateEthernetDhcpStatus(DHCP_STATUS dhcp_status);

void hdicm_config(CABLE_IF_CFG *pConfig);   /* in cablemdm.c */

typedef enum _cmstatus
{
    CM_ACQUIRED_PRIVATEIP=0,
	CM_ACQUIRED_PUBLICIP,
	CM_NOT_CM_DEVICE
}CMSTATUS;

CMSTATUS GetExternalCMStatus(void);
USHORT GetEthernetInterfaceStatus(void);
void SetInterfaceFailed(void);
BOOLEAN InterfaceFailed(void);
BOOLEAN uartIsOpen(int minor_number);
STATUS IpIfaceGetConfig(IP_IF_TYPE if_type, IP_NETWK_IFACE *cfg);
STATUS IpIfaceDialEx(IP_IF_TYPE if_type);
void InitPPPDriver(void);
STATUS DHCPControlEnable(BOOLEAN state);

#ifdef ENABLE_LP64_SUPPORT
STATUS SetNetworkParameters(NETWORK_PARAMETERS net_params, INTERFACE_TYPE interface_type);
#endif /* ENABLE_LP64_SUPPORT */

#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) 
STATUS IpPnPNetworkDeviceConfig(UBYTE *devInterfaceName);
STATUS IpPnPNetworkDeviceHangUp(BOOLEAN stopMonitoringCarrier,UBYTE *devInterfaceName);
#endif /* ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI */

STATUS SetDefaultIfaceName(UBYTE *iface_name);
STATUS GetDefaultIfaceName(UBYTE *iface_name);

STATUS NwInterfaceUp(UBYTE *iface_name);
STATUS NwInterfaceDown(UBYTE *iface_name);
#ifdef ENABLE_IPV6_SUPPORT 
STATUS GetIfaceNameByIndex(UBYTE *iface_name,USHORT iface_index);
#endif

#ifdef SELECT_NETWORK_DEVICE
void SetDiagInterfaceConfig(UBYTE *iface_name);
#endif /* SELECT_NETWORK_DEVICE */

BOOLEAN IsCableModemConfigured(void);

#endif /* IP_UTIL_HEADER_INC*/

