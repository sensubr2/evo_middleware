/*
    Copyright (c) Synamedia Limited 2019
 
    P R O P R I E T A R Y & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/* ANSI includes */
#ifndef _HMCNWMGR_COMMON_H
#define _HMCNWMGR_COMMON_H


#include "apiofs.h"
#include "ipevent.h"
#include "apihmcnwmgr.h"
#include "coredbg.h"
#include "apixdbg.h"

typedef BOOLEAN bool;

#define HMC_NWMGR_MAX_NUMBER_OF_NW_INTERFACES_TO_MONITOR    (5)

#define PRIV_SVC_DBUS_PATH "/com/cisco/cmaf/sudo"
#define PRIV_SVC_DBUS_NAME "com.cisco.cmaf.privSvc"

#ifdef DEBUG_KERNEL_USED

#define DHCP_SERVER_START_COMMAND "systemctl start dhcpd.service"
#define DHCP_SERVER_STOP_COMMAND "systemctl stop dhcpd.service"

#define ETHERNET_DHCP_CLIENT_START_COMMAND "systemctl start dhcpcethernet.service"
#define ETHERNET_DHCP_CLIENT_STOP_COMMAND "systemctl stop dhcpcethernet.service"
#define ETHERNET_DHCP_CLIENT_RESTART_COMMAND "systemctl restart dhcpcethernet.service"

#define WIFI_DHCP_CLIENT_START_COMMAND "systemctl start dhcpcwifi.service"
#define WIFI_DHCP_CLIENT_STOP_COMMAND "systemctl stop dhcpcwifi.service"
#define WIFI_DHCP_CLIENT_RESTART_COMMAND "systemctl restart dhcpcwifi.service"

#define BRIDGE_DHCP_CLIENT_START_COMMAND "systemctl start dhcpcbridge.service"
#define BRIDGE_DHCP_CLIENT_STOP_COMMAND "systemctl stop dhcpcbridge.service"
#define BRIDGE_DHCP_CLIENT_RESTART_COMMAND "systemctl restart dhcpcbridge.service"
#define TFTP_SERVER_START_COMMAND "systemctl start tftp@"
#define TFTP_SERVER_STOP_COMMAND "systemctl stop tftp@"
#define TFTP_SERVER_RESTART_COMMAND "systemctl restart tftp@"

#else

#define DHCP_SERVER_START_COMMAND "sudo systemctl start dhcpd.service"
#define DHCP_SERVER_STOP_COMMAND "sudo systemctl stop dhcpd.service"

#define ETHERNET_DHCP_CLIENT_START_COMMAND "sudo systemctl start dhcpcethernet.service"
#define ETHERNET_DHCP_CLIENT_STOP_COMMAND "sudo systemctl stop dhcpcethernet.service"
#define ETHERNET_DHCP_CLIENT_RESTART_COMMAND "sudo systemctl restart dhcpcethernet.service"

#define WIFI_DHCP_CLIENT_START_COMMAND "sudo systemctl start dhcpcwifi.service"
#define WIFI_DHCP_CLIENT_STOP_COMMAND "sudo systemctl stop dhcpcwifi.service"
#define WIFI_DHCP_CLIENT_RESTART_COMMAND "sudo systemctl restart dhcpcwifi.service"

#define BRIDGE_DHCP_CLIENT_START_COMMAND "sudo systemctl start dhcpcbridge.service"
#define BRIDGE_DHCP_CLIENT_STOP_COMMAND "sudo systemctl stop dhcpcbridge.service"
#define BRIDGE_DHCP_CLIENT_RESTART_COMMAND "sudo systemctl restart dhcpcbridge.service"
#define TFTP_SERVER_START_COMMAND "sudo systemctl start tftp@"
#define TFTP_SERVER_STOP_COMMAND "sudo systemctl stop tftp@"
#define TFTP_SERVER_RESTART_COMMAND "sudo systemctl restart tftp@"
#endif

#define HMC_NWMGR_EV_BASE                       (0x25000000UL)
#define HMC_NWMGR_EV_SYNC_RETURN                (HMC_NWMGR_EV_BASE + 1)

#define MAX_IFACES_IN_BRIDGE              (5)
#define IPV4_ADDRESS_STRING_LENGTH         (16)

typedef enum _dhcp_req_type
{
    HMC_NWMGR_DHCP_REQ_STOP = 0,
    HMC_NWMGR_DHCP_REQ_START,
    HMC_NWMGR_DHCP_REQ_RESTART
}HMC_NWMGR_DHCP_REQ_TYPE;


typedef struct _HMC_NWMGR_IP_CB
{
  ULONG timer_id;
  IP_PL_NW_DEV_CARRIER_STATUS user_data;
} HMC_NWMGR_IP_CB;


STATUS HMC_NWMGR_StartNWMonitoring (void);

void HMC_NWMGR_HandleCarrierStatus(IP_PL_NW_DEV_CARRIER_STATUS *payload);

void HMC_NWMGR_SetPrefInterface(NW_DEV_TYPE* dev_type);

void HMC_NWMGR_GetPrefIface(UBYTE *pref_iface, NW_DEV_TYPE *dev_type_nw);

STATUS HMC_NWMGR_GetIfaceCarrierStatus(HMC_NWMGR_NETWORK_INTERFACE_STATUS *iface);

ULONG HMC_NWMGR_HandleStateChange(HMC_NWMGR_STATE *state);

STATUS HMC_NWMGR_handleInitialization(void);

STATUS HMC_NWMGR_Lock(void);

STATUS HMC_NWMGR_Unlock(void);

STATUS HMC_NWMGR_AddIface(UBYTE *bridge_name, UBYTE *iface);

STATUS HMC_NWMGR_RemoveIface(UBYTE *bridge_name, UBYTE *iface);

STATUS HMC_NWMGR_IsInterfacePartofBridge(UBYTE *bridge_name, UBYTE* iface,
                                                                UBYTE *br_status);

ULONG  HMC_NWMGR_BridgeSwapIface(HMC_NWMGR_BRIDGE_SWAP_INTERFACES * bridge_swap_interface);

STATUS HMC_NWMGR_SendMsgToApp(HMC_NWMGR_NOTIFY_APP_PARAMS *pl);

HMC_NWMGR_STATE HMC_NWMGR_GetCurrentState(void);

STATUS HMC_NWMGR_initializeNwInterfaces(void);

STATUS HMC_NWMGR_Lock(void);

STATUS HMC_NWMGR_Unlock(void);

void HMC_NWMGR_HandleBridgeModification(UBYTE *iface_name,BOOLEAN iface_added_to_bridge);

STATUS HMC_NWMGR_ConfigStaticIP(UBYTE *iface_name, NETWORK_PARAMETERS static_ip_params);

void API_HMC_NWMGR_WifiDown(void);

STATUS Enable_DHCP_PrefInterface(HMC_NWMGR_DHCP_REQ_TYPE req_type,UBYTE* interface);


#endif  /* _HMCNWMGR_COMMON_H */

