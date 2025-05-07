/*****************************************************************************
*  Copyright (c) 1996-2008  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : Netutils
*  File Name           :
*  Author              : Srinivasa Raghavan
*  Originated          :
*
*  Description         : Netutils api
*
******************************************************************************/


#ifndef __NETUTILS_H__
#define __NETUTILS_H__

/*
DHCP status related makros
*/


#define NU_INVALID_CB_HANDLE  ((ULONG)0xFFFFFFFF)

/*The value NU_MAX_NO_ENTRIES will decide how many clients can register with Netutils
 so if no. clients increase this value also has to be increased */

#define NU_MAX_NO_ENTRIES     (16)


#ifndef _DHCP_STATUS_
#define _DHCP_STATUS_

typedef enum _nu_dhcp_status
{
    NU_DHCP_STATUS_OK = 0,
    NU_DHCP_STATUS_MEMORY_FAILURE,
    NU_DHCP_STATUS_SERVER_TIMEOUT,
    NU_DHCP_STATUS_SEMAPHORE_ERROR,
    NU_DHCP_STATUS_RENEWAL_REFUSED,
    NU_DHCP_STATUS_UNKOWN_OPTION = 0xFFFF

}NU_DHCP_STATUS;

#endif /* _DHCP_STATUS_ */

/*
    Interface type
*/
#ifndef NU_INTERFACE_TYPE_DEFINED
#define NU_INTERFACE_TYPE_DEFINED
typedef enum _nu_interface_type
{
    NU_IF_TYPE_UART = 0,
    NU_IF_TYPE_ETHERNET_0,
    NU_IF_TYPE_ETHERNET_1,
    NU_IF_TYPE_ETHERNET_2,
    NU_IF_TYPE_ETHERNET_3,
    NU_IF_TYPE_WLAN_0,
    NU_IF_TYPE_USB,
    NU_IF_TYPE_IPSTN,
    NU_IF_TYPE_EPSTN,
    NU_IF_TYPE_USB_CDC_ACM, /* CQ 1115232 - Added USB ACM device support */
    NU_IF_TYPE_LAST_ENTRY /* any new interface type should be added above NU_IF_TYPE_LAST_ENTRY */
                             /* not assigned 0xFFFF since its being used as an array index */
}NU_INTERFACE_TYPE;
#endif /*NU_INTERFACE_TYPE_DEFINED*/

/*
    IP status call back
*/

#ifndef NU_IP_STATUS_DEFINED
#define NU_IP_STATUS_DEFINED

typedef enum _nu_ip_status
{
    NU_IP_EV_IPADDR_OK = 0,
    NU_IP_EV_CARRIER_DETECTED,
    NU_IP_EV_IPADDR_ACQUISITION_IN_PROGRESS,
    NU_IP_EV_IPADDR_ACQUIRED,
    NU_IP_EV_IPADDR_RENEWED,
    NU_IP_EV_IPADDR_NEW_IP,
    NU_IP_EV_IPADDR_NEW_STATIC_IP,
    NU_IP_EV_CARRIER_LOST,
    NU_IP_EV_IPADDR_ACQ_TIMEOUT,
    NU_IP_EV_IPADDR_NO_DNS,
    NU_IP_EV_IPADDR_NO_GATEWAY,
    NU_IP_EV_NO_LOCAL_ID,
    NU_IP_EV_NO_OIG,
    NU_IP_STATUS_ERROR,
    NU_IP_EV_SUB_CARRIER_DETECTED,
    NU_IP_EV_SUB_CARRIER_LOST,
    NU_IP_STATUS_UNKNOWN
}NU_IP_STATUS;

#endif /*NU_IP_STATUS_DEFINED*/

/*
    Makro to define dhcp options
*/
#ifndef NU_PRIVATE_OPTIONS_DEFINED
#define NU_PRIVATE_OPTIONS_DEFINED

typedef enum nu_dhcp_options{
    NU_DHCP_PO_SUBNETMASK = 1,
    NU_DHCP_PO_TIME_OFFSET,/*depreceated*/
    NU_DHCP_PO_ROUTER,
    NU_DHCP_PO_TIME_SERVER,
    NU_DHCP_PO_NAME_SERVER,
    NU_DHCP_PO_DOMAIN_NAME_SERVER,
    NU_DHCP_PO_LOG_SERVER,
    NU_DHCP_PO_QUOTE_SERVER,
    NU_DHCP_PO_LPR_SERVER,
    NU_DHCP_PO_IMPRESS_SERVER,
    NU_DHCP_PO_RESOURCE_LOCATOR_SERVER,
    NU_DHCP_PO_HOST_NAME,
    NU_DHCP_PO_BOOT_FILE_SIZE,
    NU_DHCP_PO_MERIT_DUMP_FILE,
    NU_DHCP_PO_DOMAIN_NAME,
    NU_DHCP_PO_SWAP_SERVER,
    NU_DHCP_PO_ROOT_PATH,
    NU_DHCP_PO_EXTENSION_PATH,
    NU_DHCP_PO_IS_ENABLE,
    NU_DHCP_PO_IS_NON_LOCAL_ROUTING,/*Non-local Source Routing enable/disable.*/
    NU_DHCP_PO_POLICY_FILTER,
    NU_DHCP_PO_MAX_DATAGRAM_REASSEMBLY_SIZE,
    NU_DHCP_PO_DEFAULT_IP_TIME_TO_LIVE,
    NU_DHCP_PO_PATH_AGING_TIMEOUT,
    NU_DHCP_PO_PATH_MTU,/*Path MTU Plateau Table.*/
    NU_DHCP_PO_INTERFACE_MTU,
    NU_DHCP_PO_ALL_SUBNET_LOCAL,
    NU_DHCP_PO_BROADCAST_ADDR,
    NU_DHCP_PO_PERFORM_MASS_DISCOVERY,
    NU_DHCP_PO_MASS_SUPPLIER,
    NU_DHCP_PO_PERFORM_ROUTER_DISCOVERY,
    NU_DHCP_PO_ROUTER_SOLICITATION_ADDRESS,
    NU_DHCP_PO_STATIC_ROUTING_TABLE,
    NU_DHCP_PO_TRAILER_ENCAPSULATION,
    NU_DHCP_PO_ARP_CACHE_TIMEOUT,
    NU_DHCP_PO_ETHERNET_ENCAPSULATION,
    NU_DHCP_PO_DEFAULT_TCP_TTL,
    NU_DHCP_PO_TCP_KEEPALLIVE_INTERVAL,
    NU_DHCP_PO_TCP_KEEPALIVE_GARBAGE,
    NU_DHCP_PO_NETWORK_INFO_SERVICE_DOMAIN,
    NU_DHCP_PO_NETWORK_INFO_SERVER,
    NU_DHCP_PO_NTP_SERVERS,
    NU_DHCP_PO_VENDOR_SPECIFIC,
    NU_DHCP_PO_NETBIOS_TCPIP_NAME_SERVER,
    NU_DHCP_PO_NETBIOS_TCPIP_DATAGRAM_DISTRI_SERVER,
    NU_DHCP_PO_NETBIOS_TCPIP_NODE_TYPE,
    NU_DHCP_PO_NETBIOS_TCPIP_SCOPE,
    NU_DHCP_PO_X_WINDOWS_SYSTEM_FONT_SERVER,
    NU_DHCP_PO_X_WINDOWS_SYSTEM_DISPLAY_MANAGER,
    NU_DHCP_PO_REQUESTED_IP_ADDR,
    NU_DHCP_PO_IP_ADDR_LEASE_TIME,
    NU_DHCP_PO_OPTION_OVERLOAD,
    NU_DHCP_PO_DHCP_MESSAGE_TYPE,
    NU_DHCP_PO_SERVER_IDENTIFIER,
    NU_DHCP_PO_PARAMETER_REQUEST_LIST,
    NU_DHCP_PO_MESSAGE,
    NU_DHCP_PO_MAXIMUM_DHCP_MESSAGE_TYPE,
    NU_DHCP_PO_RENEW_TIME_VALUE,
    NU_DHCP_PO_REBINDING_TIME_VALUE,
    NU_DHCP_PO_CLASS_IDENTIFIER,
    NU_DHCP_PO_CLIENT_IDENTIFIER,
    NU_DHCP_PO_NETWARE_IP_DOMAIN_NAME,
    NU_DHCP_PO_NETWARE_IP_INFORMATION,
    NU_DHCP_PO_TFTP_SERVER_NAME,
    NU_DHCP_PO_NETWORK_INFORMATION_SERVICE_DOMAIN,
    NU_DHCP_PO_NETWORK_INFORMATION_SERVICE_SERVER,
    NU_DHCP_PO_BOOT_FILE_NAME,
    NU_DHCP_PO_MOBILE_IP_HOME_AGENT,
    NU_DHCP_PO_SMTP_SERVER,
    NU_DHCP_PO_POP_SERVER,
    NU_DHCP_PO_NNTP_SERVER,
    NU_DHCP_PO_DEFAULT_WWW_SERVER,
    NU_DHCP_PO_DEFAULT_FINGER_SERVER,
    NU_DHCP_PO_INTERNET_RELAY_CHAT_SERVER,
    NU_DHCP_PO_USER_CLASS_INFO,
    NU_DHCP_PO_SLP_DIRECTORY_AGENT,
    NU_DHCP_PO_SERVICE_SCOPE,
    NU_DHCP_PO_RAPID_COMMIT,
    NU_DHCP_PO_FQDN,
    NU_DHCP_PO_RELAY_AGENT_INFO,
    NU_DHCP_PO_ISNS,/*Internet Storage Name Service.*/
    NU_DHCP_PO_NDS_SERVER,
    NU_DHCP_PO_NDS_TREE_NAME,
    NU_DHCP_PO_NDS_CONTEXT,
    NU_DHCP_PO_BCMCS_CONTROLLER_DOMAIN_NAME_LIST,
    NU_DHCP_PO_BCMCS_CONTROLLER_IPV4_ADDR_LIST,
    NU_DHCP_PO_AUTHERICATION,
    NU_DHCP_PO_CLIENT_LAST_TRANSACTION_TIME,
    NU_DHCP_PO_ASSOCIATED_IP,
    NU_DHCP_PO_CLIENT_SYSTEM_ARCHTECTURE_TYPE,
    NU_DHCP_PO_CLIENT_NETWORK_INTERFACE_INDENTFIER,
    NU_DHCP_PO_LDAP,
    NU_DHCP_PO_CLIENT_MACHINE_IDENTIFIER,
    NU_DHCP_PO_OPEN_GRP_USR_AUTHENTICATION,
    NU_DHCP_PO_GEOCONF_CIVIC,
    NU_DHCP_PO_IEEE_TZ_STRING,
    NU_DHCP_PO_TZ_DATABASE,
    NU_DHCP_PO_NET_INFO_PARENT_SERVER_ADDR,
    NU_DHCP_PO_NET_INFO_PARENT_SERVER_TAG,
    NU_DHCP_PO_URL,
    NU_DHCP_PO_AUTO_CONFIGURE,
    NU_DHCP_PO_NAME_SERVICE_SEARCH,
    NU_DHCP_PO_SUBNET_SELECTION_204,
    NU_DHCP_PO_DNS_DOMAIN_SEARCH_LIST,
    NU_DHCP_PO_SIP_SERVER_DHCP_OPTION,
    NU_DHCP_PO_CLASSES_STATIC_ROUTE_OPTION,
    NU_DHCP_PO_CCC,
    NU_DHCP_PO_GEOCONF,
    NU_DHCP_PO_VENDOR_IDENT_VENDOR_CLASS,
    NU_DHCP_PO_VENDOR_IDNET_VENDOR_SPECIFIC,
    NU_DHCP_PO_TFPT_SERVER_SERVER_IP_ADDR,
    NU_DHCP_PO_CALL_SERVER_ADDR,
    NU_DHCP_PO_DISCRIMANTING_STRING,
    NU_DHCP_PO_STATISTICS_SERVER_IP_ADDR,
    NU_DHCP_PO_802_1P_VLAN_ID,
    NU_DHCP_PO_802_1Q_L2_PRIORITY,
    NU_DHCP_PO_DIFFSERV_CODE_POINT,
    NU_HTTP_PROXY_FOR_PHONE,
    NU_DHCP_PO_OPTION_PANA_AGENT,
    NU_DHCP_PO_GRUB_CONFIG_PATH,
    NU_DHCP_PO_ETHER_BOOT,
    NU_DHCP_PO_IP_TELEPHONE,
    NU_DHCP_PO_PACKET_CABLE_BOOT,
    NU_DHCP_PO_PRE_LINUX_MAGIC,
    NU_DHCP_PO_PRE_LINUX_CONFIG_FILE,
    NU_DHCP_PO_PRE_LINUX_PATH_PREFIX,
    NU_DHCP_PO_PRE_LINUX_REBOOT_TIME,
    NU_DHCP_PO_SUBNET_ALLOCATION,
    NU_DHCP_PO_SUBNET_SELECTION,
    /*PRIVATE OPTIONS*/
    NU_DHCP_PO_PRIVATE_USE_224 = 224,
    NU_DHCP_PO_PRIVATE_USE_225,
    NU_DHCP_PO_PRIVATE_USE_226,
    NU_DHCP_PO_PRIVATE_USE_227,
    NU_DHCP_PO_PRIVATE_USE_228,
    NU_DHCP_PO_PRIVATE_USE_229,
    NU_DHCP_PO_PRIVATE_USE_230,
    NU_DHCP_PO_PRIVATE_USE_231,
    NU_DHCP_PO_PRIVATE_USE_232,
    NU_DHCP_PO_PRIVATE_USE_233,
    NU_DHCP_PO_PRIVATE_USE_234,
    NU_DHCP_PO_PRIVATE_USE_235,
    NU_DHCP_PO_PRIVATE_USE_236,
    NU_DHCP_PO_PRIVATE_USE_237,
    NU_DHCP_PO_PRIVATE_USE_238,
    NU_DHCP_PO_PRIVATE_USE_239,
    NU_DHCP_PO_PRIVATE_USE_240,
    NU_DHCP_PO_PRIVATE_USE_241,
    NU_DHCP_PO_PRIVATE_USE_242,
    NU_DHCP_PO_PRIVATE_USE_243,
    NU_DHCP_PO_PRIVATE_USE_244,
    NU_DHCP_PO_PRIVATE_USE_245,
    NU_DHCP_PO_PRIVATE_USE_246,
    NU_DHCP_PO_PRIVATE_USE_247,
    NU_DHCP_PO_PRIVATE_USE_248,
    NU_DHCP_PO_PRIVATE_USE_249,
    NU_DHCP_PO_PRIVATE_USE_250,
    NU_DHCP_PO_PRIVATE_USE_251,
    NU_DHCP_PO_PRIVATE_USE_252,
    NU_DHCP_PO_PRIVATE_USE_253,
    NU_DHCP_PO_PRIVATE_USE_254,
    NU_DHCP_PO_INVALID
}NU_DHCP_OPTIONS;

/*DHCP Vendor specific optins*/
typedef enum nu_dhcp_vendor_specific_options
{
    NU_DHCP_VENDOR_OPTION_LOCALE_ID = 144,
    NU_DHCP_VENDOR_OPTION_OIG_IP,
    NU_DHCP_VENDOR_OPTION_OIG_PORT
}NU_DHCP_VENDOR_SPECIFIC_OPTIONS;

#endif /*NU_PRIVATE_OPTIONS_DEFINED*/

typedef STATUS (*NU_IP_STATUS_CB)(NU_INTERFACE_TYPE interface_type, NU_IP_STATUS new_status);

/*
    IP status related functions, these are used to get ip status
    changes asyncronously
*/

STATUS NUGetIPInterfaceStatus(NU_INTERFACE_TYPE interface_type,
                              NU_IP_STATUS_CB status_cb_func, ULONG *cb_handle);

#ifdef  ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
STATUS NUSetPreferenceForIPStatusNotification(ULONG cb_handle);
#endif

STATUS NUUnregisterIPStatusNotification(ULONG cb_handle);

/*
    IP status related functions, these are used to get ip status
    changes syncronously or get the current status of any interface
*/

STATUS NUGetCurrentIPInterfaceStatus(NU_INTERFACE_TYPE interface_type,
                                     NU_IP_STATUS* ip_status);


/*
    Private option related functions
*/

STATUS NUGetDHCPPrivateParameter(NU_INTERFACE_TYPE  iface_type,
                                 NU_DHCP_OPTIONS option_name,
                                 NU_DHCP_VENDOR_SPECIFIC_OPTIONS vendor_specific_option,
                                 void *option_buffer,
                                 ULONG *option_buffer_length);

/*
    Kamoki function to update function status
*/
STATUS NUUpdateIFIpStatus(NU_INTERFACE_TYPE interface_type,
                          NU_IP_STATUS ip_status);

void NUIPStatusInit(void);

STATUS ConfigureAutoCommandIndicator(BOOLEAN enable_state);

/* If included netutil.h in  CASM,getting compilation error, this function need to moved to proper header file */
/* STATUS SetNetworkParameters(NETWORK_PARAMETERS net_params, INTERFACE_TYPE interface_type); */

BOOLEAN IsMultiCastIPAddress(BYTE *stb_ip_address);

void NUCheckNwDevAddrChange(void);
STATUS NUCheckNwDevAddrChangeStatus(void);

void NUNwDevAddrUpdate(void *payload);


#endif/* __NETUTILS_H__ */





