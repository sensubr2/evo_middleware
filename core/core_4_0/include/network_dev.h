/*****************************************************************************
*  Copyright (c) 2012  : CISCO Video Technology Pvt Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO Video Technology Pvt Ltd.
*  Without whose prior written permission its contents must not be published,
*  adapted or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 4.0
*  Task/Module Name    : Usb dongle configuration
*  File Name           : network_dev.h
*  Author              : Goutam Hegde
*  Originated          : 13 Dec 2013
*
*  Description         : Usb dongle configuration.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#ifndef _NETWORK_DEV
#define _NETWORK_DEV

#ifdef ENABLE_DYNAMIC_RETURNPATH
#ifdef DEFINED_MAX_NUM_OF_IFACES
#define MAX_NUM_OF_IFACES DEFINED_MAX_NUM_OF_IFACES
#else
#define MAX_NUM_OF_IFACES (2)
#endif
#define INVALID_PRIORITY 0xFF
#endif /* ENABLE_DYNAMIC_RETURNPATH */

typedef enum _eth_operational_status
{
    OFF,
    ON,
    UNKNOWN
}ETH_OPERATIONAL_STATUS;

#ifdef ENABLE_DYNAMIC_RETURNPATH
typedef enum _IP_IF_AVAILABILITY
{
    IP_IF_AVAILABILITY_UNKNOWN,
    IP_IF_UNAVAILABLE,
    IP_IF_AVAILABLE
}IP_IF_AVAILABILITY;

typedef struct _INTERFACE_DETAILS
{
    IP_IF_TYPE iface_type;
    IP_IF_AVAILABILITY iface_availability;
    UBYTE iface_priority;
    BOOLEAN iface_in_use;
    BOOLEAN part_of_bridge;
}INTERFACE_DETAILS;

#endif /* ENABLE_DYNAMIC_RETURNPATH */

typedef struct _ETH_DEVFICE_STATUS_INFO
{
    NW_DEV_TYPE             eth_device_type;
    ETH_OPERATIONAL_STATUS  eth_op_status;
}ETH_DEVFICE_STATUS_INFO;

ETH_OPERATIONAL_STATUS GetEthDeviceStatusInfo(void);
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
void SetEthDeviceStatus(ETH_OPERATIONAL_STATUS  eth_op_status, NW_DEV_TYPE nw_dev_type);
#else
void SetEthDeviceStatus(ETH_OPERATIONAL_STATUS  eth_op_status);
#endif
BOOLEAN GetEthInitialisedStatus(void);

#ifdef ENABLE_DYNAMIC_RETURNPATH
STATUS UpdateIPInterfaceDetailsAndSelectForConnect(NW_DEV_TYPE nw_device_type,
                           OPER_STATUS  operation_status, IP_IF_TYPE iface_type);
void ConnectToSelectedInterface(IP_IF_TYPE ip_if_type);
void InitialiseIPInterfaceDetails(void);
void HandleNwDevStatusForDynamicSwitching(IP_PL_NW_DEV_CARRIER_STATUS *payload);
void HandleWiFiDeviceUpdate(IP_PL_PNP_DEVICE_INFO *payload);
STATUS GetActiveNwDevType(NW_DEV_TYPE *nw_device_type);
#ifdef ENABLE_NW_USER_PREF_WITHOUT_REBOOT
void HandleIpIfacePriorityChange(NW_DEV_TYPE *dev_type);
#endif
#endif /* ENABLE_DYNAMIC_RETURNPATH */
void HandleIpBridgeInit(OS_EVENT *mailbox, USHORT mailbox_count , UBYTE source_id);
void SetInterfaceSwitchingEnabled(BOOLEAN enable);
BOOLEAN GetInterfaceSwitchingEnabled(void);

#endif /* _NETWORK_DEV */

