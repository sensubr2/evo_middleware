/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  Network Wrapper
*  File Name           :  nwapi.h
*  Author              :  Susant R
*
*  Description         :  Network info functions for getting network info
*                      :    & setting network parameters
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
#ifndef _NWAPI_H_
#define _NWAPI_H_

#ifdef STBS
#include "ip_stbs_ext.h"
#endif

extern void NetWrapDebug(const char *msg_str, ...);

#ifdef SOCKCB_DEBUG_ENABLE
#define SOCK_CB_ERR(x)      NetWrapDebug x
#define SOCK_CB_MSG(x)      NetWrapDebug x
#else
#define SOCK_CB_ERR(x)      { }
#define SOCK_CB_MSG(x)      { }
#endif /* SOCKCB_DEBUG_ENABLE */

#ifdef NW_DEBUG_ENABLE
#define NW_DEBUG(x)         NetWrapDebug x
#else
#define NW_DEBUG(x)         { }
#endif /* NW_DEBUG_ENABLE */

#ifdef CM_DEBUG_ENABLE
#define CM_MSG(x)         NetWrapDebug x
#define CM_ERR(x)         NetWrapDebug x
#else
#define CM_MSG(x)         { }
#define CM_ERR(x)         { }
#endif /* CM_DEBUG_ENABLE */
#if ( (defined NW_DEBUG_ENABLE) && (defined CDI))
#define NW_ERROR(x)         perror ("nwerror"); NetWrapDebug x
#else
#define NW_ERROR(x)         { }
#endif /* NW_DEBUG_ENABLE */

#ifndef NW_MAX_SIZEOF_INTERFACE_NAME
#define NW_MAX_SIZEOF_INTERFACE_NAME sizeof(XNetIfName)
#endif /*NW_MAX_SIZEOF_INTERFACE_NAME*/

/* FILE Path for DHCP file */
#define NW_ETH1_DHCP_CONF_FILE  "/etc/dhcpc/dhcpcd-eth1.info"
#define NW_ETH0_DHCP_CONF_FILE  "/etc/dhcpc/dhcpcd-eth0.info"

/* File Path for Multicast GROUP Information */
#define NW_MCAST_INFO_FILE  "/proc/net/igmp"

#define NW_HOST_CONFIG_FILE     "/etc/hosts"

#ifdef ENABLE_IPV6_SUPPORT
/* The number of maximum dns servers */
#define NET_DNS_MAX_NAMESERVERS     (5)
#define NW_IFACE_MAX_ADDR (5)
#else
#define NET_DNS_MAX_NAMESERVERS     (3)
#define NW_IFACE_MAX_ADDR (3)
#endif

#define NW_NETMASK_MAX_SIZE  (2)
/* The carrier status flags */
#define NW_MEDIA_CARRIER_DETECTED   (1) /* Carrier is Detected */
#define NW_MEDIA_CARRIER_OFF        (2) /* Carrier is off */

#define NW_IFACE_NAMESIZE           (6) /* Maximum interface name size */
#define NW_MAX_IP_ADDR_LEN          (16) /* IP addr str length */

#define NW_WORDS_TO_BYTES (4)
#define NW_INVALID_SOCKET (-1)
/*
 *  The following definitions are used to specify the type of a hardware
 *  address.
 */
#define NW_HW_ADDR_TYPE_ETHERNET            (0x0001) /*(Ethernet Hardware address) */

/*ULive01128936 */
#define NW_MEDIA_SPEED_UNDEFINED                   (0x00000000U)
#define NW_MEDIA_SPEED_ETHERNET_10BASE_T           (0x00000001U) /*!< @brief The physical Ethernet media is 10baseT. */
#define NW_MEDIA_SPEED_ETHERNET_100BASE_TX         (0x00000002U) /*!< @brief The physical Ethernet media is 100baseTX. */
#define NW_MEDIA_SPEED_ETHERNET_1000BASE_TX        (0x00000004U) /*!< @brief The physical Ethernet media is 1000baseTX. */
#define NW_MEDIA_SPEED_ETHERNET_AUTO               (0x00000008U) /*!< @brief The physical Ethernet media is AUTO . */

#define NW_MEDIA_SPEED_ETHERNET_1000BASE_T    NW_MEDIA_SPEED_ETHERNET_1000BASE_TX


#define NW_MEDIA_DUPLEX_UNDEFINED      (0x00000000U) 
#define NW_MEDIA_DUPLEX_HALF           (0x00000001U) /*!< @brief The physical media is in half duplex. */
#define NW_MEDIA_DUPLEX_FULL           (0x00000002U) /*!< @brief The physical media is in full duplex. */
#define NW_MEDIA_DUPLEX_AUTO           (0x00000004U)

/*
 *  Definitions for network statistics
 */
#define MULTICAST_TX_COUNT                  (1)
#define MULTICAST_RX_COUNT                  (MULTICAST_TX_COUNT+1)
#define UNICAST_TX_COUNT                    (MULTICAST_TX_COUNT+2)
#define UNICAST_RX_COUNT                    (MULTICAST_TX_COUNT+3)
/*ULive01128936 */
#define NW_TX_BYTES_COUNT                   (MULTICAST_TX_COUNT+4)
#define NW_RX_BYTES_COUNT                   (MULTICAST_TX_COUNT+5)

/*
 *  These definitions are used for filtering entries returned by the functions
 *
 */
#define NW_FILTER_IPV4                      (0x0001) /* Return IPv4 entries */
#define NW_FILTER_IPV6                      (0x0002) /* Return IPv6 entries */
#define NW_FILTER_REACHABLE_ENTRIES         (0x0004) /* Return only reachable entries */

#define NW_SOCK_CB_RECV                      (0x0004)
#define NW_SOCK_CB_CONNECT_COMPLT            (0x0001)
#define NW_SOCK_CB_ACCEPT                    (0x0002)
#define NW_SOCK_CB_RECV_OOB                  (0x0008)
#define NW_SOCK_CB_SEND_COMPLT               (0x0010)
#define NW_SOCK_CB_REMOTE_CLOSE              (0x0020)
#define NW_SOCK_CB_SOCKET_ERROR              (0x0040)
#define NW_SOCK_CB_RESET                     (0x0080)
#define NW_SOCK_CB_CLOSE_COMPLT              (0x0100)
#define NW_SOCK_CB_WRITE_READY               (0x0200)

#define NW_SOCK_CB_MONITOR_CONNECT (0x01)
#define NW_SOCK_CB_MONITOR_SEND    (0x02)
#define NW_SOCK_CB_SEND_SUCCESS  (0x04)
#define NW_SOCK_CB_CLOSE_SUCCESS  (0x08)

#define NW_MAX_NUM_CONCURRENT_SOCKETS_MONITORED (12)

#define NW_HOSTS_MAX_DOMAIN_NAME_LENGTH     (256)
#define NW_HOSTS_MAX_IP_ADDRESS_LENGTH      (32)
#define NW_HOSTS_MAX_ALIAS_NAME_LENGTH      (256)
/* CQ899404, interface index for Ethernet and CM */
#define NW_IFACE_ETHERNET                    (0)
#define NW_IFACE_CM                          (1)


/* This structure will be used for performing operation wih LINUX hosts file. */
typedef struct hosts_file_entries
{
    char domain_name[NW_HOSTS_MAX_DOMAIN_NAME_LENGTH];/* This should be filled with domain name information. */
    char ip_address[NW_HOSTS_MAX_IP_ADDRESS_LENGTH];/* This should be filled with IP-address information. */
    char alias_name[NW_HOSTS_MAX_ALIAS_NAME_LENGTH];/* This should be filled with alias name information. */
}NW_HOSTS_FILE_ENTRIES;


typedef void (*NW_SOCKET_CALLBACK_FN_PTR)(int socket_fd, int flags);

/* ULive01115466: Call back function with parameters Socket descriptor, userParamPtr,  flags( type of
 * the operation for which call back has been called). */
typedef void (*NW_SOCKET_CALLBACK_PARAM_FN_PTR)(int socket_fd, void *user_param_ptr, int flags);

typedef enum nw_status{
    NWS_OK = 0x00,
    NWS_NOT_OK,
    NWS_PARAMETER_ERROR,
    NWS_OVERFLOW
}NW_STATUS;

typedef char NW_IFACE_NAME[NW_IFACE_NAMESIZE];

typedef char NW_INET6_ADDR[NW_MAX_IP_ADDR_LEN];

/*
 *  Entry which, describes a hardware address such as MAC address:
 *  addressType -> Identifies the type of hardware address represented by
 *  Address union. Type are one of the NWCFG_HW_ADDR_TYPE_* constants.
 *  Address Union of all possible hardware addresses:
 *  address.ethernet The union member to use when @e addressType is
 *  NW_HW_ADDR_TYPE_ETHERNET.
 *
 *  NWGetIfaceHWAddr
 */
typedef struct
{
    NW_UINT32_T addressType;
    union
    {
        NW_UINT8_T ethernet[6];
    } address;
} NW_HW_ADDR;

/*
 *  Entry which, describes an interface address:
 *  address is the IP (v4 or v6) address.
 */
typedef struct
{
    NW_UINT8_T type;
    union
    {
        NW_LONG_T ipv4_addr;
        NW_INET6_ADDR ipv6_addr;
    }address;
} NW_IP_ADDR;

typedef struct _nw_iface_info
{
    NW_ULONG_T ip_addr;
    NW_ULONG_T netmask;
    NW_ULONG_T broadcast_addr;
}NW_IFACE_INFO;

/*ULive01128936 */

typedef struct
{
    NW_UINT32_T speed;
    NW_UINT32_T duplex;
} NW_MEDIA_SETTINGS;


#ifdef ENABLE_IPV6_SUPPORT
typedef enum _nw_interface_type
{
   NW_DEFAULT_INTERFACE,   
   NW_ETHERNET_0,
   NW_WIFI,
   NW_STB_CM_0
}NW_INTERFACE_TYPE;

typedef struct _index_ip_address
{
	NW_INTERFACE_TYPE if_type;
	UBYTE address_count;
	NW_IP_ADDR ip_addresses[NW_IFACE_MAX_ADDR];
}NW_INDEX_IP_ADDRESS;
#endif

/*******************************************************************************
 *
 *  Function Name : NWInitialise
 *  Description   : Initialise the network wrapper
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : NWS_OK - Success
 *                  NWS_NOT_OK - ERROR
 *
 ******************************************************************************/
NW_STATUS NWInitialise(void);

/*******************************************************************************
 *
 *  Function Name : NWTerminate
 *  Description   : Terminates the network wrapper
 *
 *  Parameters    : none
 *
 *  Changes       :
 *  Returns       : NWS_OK - Success
 *                  NWS_NOT_OK - ERROR
 *
 ******************************************************************************/
void NWTerminate(void);

/*******************************************************************************
 *
 *  Function Name : NWGetIfaceHWAddr
 *  Description   : Get the hardware address (layer 2 address) for a given
 *                  interface
 *
 *  Parameters    : Input : iface_name - const NW_IFACE_NAME, Interface name
 *                  Input : hwAddress  - NW_HW_ADDR * const, Hardware address
 *
 *  Changes       :
 *  Returns       : NWS_OK - Success
 *                  NWS_NOT_OK - ERROR
 *
 ******************************************************************************/
NW_STATUS NWGetIfaceHWAddr(const NW_IFACE_NAME iface_name,
                           NW_HW_ADDR * const hw_address);

/*********************************************************************************
 *
 *  Function Name : NWGetIfaceIPAddrs
 *  Description   : Get the IP address (layer 3 address) for a given interface.
 *                  The implementation shall complete the ip_addresses array as
 *                  far as space allows, and set the num_addresses_returned
 *                  field to the number of entries completed.If the interface
 *                  addresses list is too large to fit the allocated array, the
 *                  function shall return -1 . In this case, the implementation
 *                  completes all the entries in the ip_addresses array and
 *                  shall set the num_addresses_returned to the number of entries
 *                  available from the implementation (this number being greater
 *                  than num_addresses). The client may call this function again
 *                  having allocated a larger array for ip_addresses.
 *
 *  Parameters    : Input : iface_name - const NW_IFACE_NAME, Interface name
 *                  Input : num_addresses - NW_HW_ADDR * const, Maximum Array size
 *                  Input : if_filter - const NW_UINT32_T, NWCFG_FILTER_* contants.
 *                  Output : ip_addresses - NW_IP_ADDR * const, IP addr array
 *                  Output : num_addresses_returned - NW_UINT32_T * const,
 *                                                      array populated
 *
 *  Changes       :
 *  Returns       : NWS_OK - Success
 *                  NWS_NOT_OK - ERROR
 *
 *********************************************************************************/

NW_STATUS NWGetIfaceIPAddrs(const NW_IFACE_NAME iface_name,
                            NW_IP_ADDR * const ip_addresses,
                            const NW_INT32_T num_addresses,
                            NW_UINT32_T * const num_addresses_returned,
                            const NW_UINT32_T if_filter);

/*********************************************************************************
 *
 *  Function Name : NWGetMcastGroupList
 *  Description   : Get the multicast IP addressese(layer 3 address) that an interface
 *                  has joined.
 *                  The implementation shall complete the ip_addresses array as
 *                  far as space allows, and set the num_addresses_returned
 *                  field to the number of entries completed.If the interface
 *                  addresses list is too large to fit the allocated array, the
 *                  function shall return OVERFLOW . In this case, the implementation
 *                  completes all the entries in the ip_addresses array and
 *                  shall set the num_addresses_returned to the number of entries
 *                  available from the implementation (this number being greater
 *                  than num_addresses). The client may call this function
 *                  again having allocated a larger array for ip_addresses.
 *
 *  Parameters    : Input : iface_name - const NW_IFACE_NAME, Interface name
 *                  Input : num_addresses - NW_HW_ADDR * const, Maximum Array size
 *                  Output : ip_addresses - NW_IP_ADDR * const, IP addr array
 *                  Output : num_addresses_returned - NW_UINT32_T * const,
 *                                                      array populated
 *
 *  Changes       :
 *  Returns       : NWS_OK - Success
 *                  NWS_NOT_OK - ERROR
 *                  NWS_OVERFLOW - ERROR - more entries available than requested
 *
 *********************************************************************************/

NW_STATUS NWGetMcastGroupList(const NW_IFACE_NAME iface_name,
                         NW_IP_ADDR * const mcast_group_list,
                         const NW_UINT8_T num_addresses,
                         NW_UINT8_T * const num_addresses_returned);

/*********************************************************************************
 *
 *  Function Name : NWSetIfaceIPAddrs
 *  Description   : Set the IP address (layer 3 address) for a given interface.
 *                  The implementation shall complete delete the existing addresses
 *                  and add the new address supplied by the caller.
 *
 *  Parameters    : Input : iface_name - const NW_IFACE_NAME, Interface name
 *                  Input : ip_addresses - NW_UINT32_T *, IP addr to set
 *                  Input : netmask - NW_ULONG_T, Netmask to set
 *
 *
 *  Changes       :
 *  Returns       : NWS_OK - Success
 *                  NWS_NOT_OK - ERROR
 *
 *********************************************************************************/

NW_STATUS NWSetIfaceIPAddrs(const NW_IFACE_NAME iface_name,
                            NW_IP_ADDR * const ip_addresses,
                            NW_ULONG_T netmask);

/*********************************************************************************
 *
 *  Function Name : NWDelIfaceIPAddrs
 *  Description   : Delete any existing IP address for a given interface.
 *                 
 *
 *  Parameters    : Input : iface_name - const NW_IFACE_NAME, Interface name
 *
 *
 *  Changes       :
 *  Returns       : NWS_OK - Success
 *                  NWS_NOT_OK - ERROR
 *
 *********************************************************************************/

NW_STATUS NWDelIfaceIPAddrs(const NW_IFACE_NAME iface_name);

/*********************************************************************************
 *
 *  Function Name : NWGetIfaceNetmask
 *  Description   : Get the Netmask for a given interface.
 *                  The implementation shall complete the ip_addresses array as
 *                  far as space allows, and set the num_addresses_returned field
 *                  to the number of entries completed. If the interface addresses
 *                  list is too large to fit the allocated array, the function
 *                  shall return -1 . In this case, the implementation completes
 *                  all the entries in the ip_addresses array and shall set the
 *                  num_addresses_returned to the number of entries available from
 *                  the implementation (this number being greater than num_addresses).
 *                  The client may call this function again having allocated a larger
 *                  array for ip_addresses.
 *
 *  Parameters    : Input : iface_name - const NW_IFACE_NAME, Interface name
 *                  Input : num_addresses - NW_HW_ADDR * const, Maximum Array size
 *                  Input : if_filter - const NW_UINT32_T, NWCFG_FILTER_* contants.
 *                  Output : ip_addresses - NW_IP_ADDR * const, IP addr array
 *                  Output : num_addresses_returned - NW_UINT32_T * const,
 *                                                      array populated
 *
 *  Changes       :
 *  Returns       : NWS_OK - Success
 *                  NWS_NOT_OK - ERROR
 *
 *********************************************************************************/

NW_STATUS NWGetIfaceNetmask(const NW_IFACE_NAME  iface_name,
                            NW_IP_ADDR * const ip_addresses,
                            const NW_UINT32_T num_addresses,
                            NW_UINT32_T * const num_addresses_returned,
                            const NW_UINT32_T if_filter);

/*******************************************************************************
 *
 *  Function Name : NWGetDefaultGW
 *  Description   : Get the default gatway for a given interface
 *
 *  Parameters    : Input : iface_name - const NW_IFACE_NAME, Interface name
 *                  Input : iface_defaultGw  - NW_IP_ADDR * const
 *
 *  Changes       :
 *  Returns       : NWS_OK - Success
 *                  NWS_NOT_OK - ERROR
 *
 ******************************************************************************/
NW_STATUS NWGetDefaultGW(const NW_IFACE_NAME iface_name,
                         NW_IP_ADDR * const iface_defaultGw);

/*********************************************************************************
 *
 *  Function Name : NWGetDNSServers
 *  Description   : Get the DNS server list.
 *
 *  Parameters    : Input : dns_server_list - NW_IP_ADDR * const, array for dns
 *                  Input : num_addresses - NW_HW_ADDR * const, Maximum Array size
 *                  Output : num_addresses_returned - NW_UINT32_T * const,
 *                                                      array populated
 *
 *  Changes       :
 *  Returns       : NWS_OK - Success
 *                  NWS_NOT_OK - ERROR
 *
 *********************************************************************************/
NW_STATUS NWGetDNSServers(NW_IP_ADDR * const dns_server_list,
                          const NW_UINT8_T num_addresses,
                          NW_UINT8_T * const num_addresses_returned);


/*********************************************************************************
 *
 *  Function Name : NWSetDNSServers
 *  Description   : Set the DNS server list.
 *
 *  Parameters    : Input : dns_server_list - NW_IP_ADDR * const, array for dns
 *                  Input : num_addresses - NW_HW_ADDR * const, Maximum Array size
 *                  Output : num_addresses_toset - NW_UINT32_T * const,
 *                                                      array populated
 *
 *  Changes       :
 *  Returns       : NWS_OK - Success
 *                  NWS_NOT_OK - ERROR
 *
 *********************************************************************************/
NW_STATUS NWSetDNSServers(NW_IP_ADDR * const dns_server_list,
                          const NW_UINT8_T num_addresses);


/*******************************************************************************
 *
 *  Function Name : NWGetPhysicalMediaStatus
 *  Description   : Get the phyical media carrier status for a given interface
 *
 *  Parameters    : Input : iface_name - const NW_IFACE_NAME, Interface name
 *                  Output : carrier  - NW_UINT32_T * const, NW_MEDIA_CARRIER_*
 *
 *  Changes       :
 *  Returns       : NWS_OK - Success
 *                  NWS_NOT_OK - ERROR
 *
 ******************************************************************************/
NW_STATUS NWGetPhysicalMediaStatus(const NW_IFACE_NAME iface_name,
                                   NW_UINT32_T * const carrier);

/*******************************************************************************
 *
 *  Function Name : NWGetPhysicalMediaStatusEx
 *  Description   :  Get phyical media carrier status including speed and duplex settings for the interface
 *
 *  Parameters    : Input : iface_name - const NW_IFACE_NAME, Interface name
 *              Output : carrier  - NW_UINT32_T * const, NW_MEDIA_CARRIER_*
 *		   Output : NW_MEDIA_SETTINGS *media_setting
 *
 *  Changes       :
 *  Returns       : NWS_OK - Success
 *                  NWS_NOT_OK - ERROR
 *
 ******************************************************************************/
/*ULive01128936 */
NW_STATUS NWGetPhysicalMediaStatusEx(const NW_IFACE_NAME iface_name,
                                   NW_UINT32_T * const carrier,
                                   NW_MEDIA_SETTINGS *media_setting) ;

/*******************************************************************************
 *
 *  Function Name : NWGetIfaceDHCPAddr
 *  Description   : Get the DHCP IP ADDR for a given interface
 *
 *  Parameters    : Input : iface_name - const NW_IFACE_NAME, Interface name
 *                  Output : ip_address  - ip_address * const, dhcp ip address
 *
 *  Changes       :
 *  Returns       : NWS_OK - Success
 *                  NWS_NOT_OK - ERROR
 *
 ******************************************************************************/
NW_STATUS NWGetIfaceDHCPAddr(const NW_IFACE_NAME iface_name,
                             NW_IP_ADDR * const ip_address);

/*******************************************************************************
 *
 *  Function Name : NWGetStatistics
 *  Description   : Get the unicast,multicast packets statistics
 *
 *  Parameters    : Input : iface_name - const NW_IFACE_NAME, Interface name
 *                  Input : param_type - NW_ULONG_T, param type
 *                  Output : param_value  - NW_ULONG_T *, param value
 *
 *  Changes       :
 *  Returns       : NWS_OK - Success
 *                  NWS_NOT_OK - ERROR
 *
 ******************************************************************************/
NW_STATUS NWGetStatistics(const NW_IFACE_NAME iface_name,
                          NW_ULONG_T *param_value,
                          NW_ULONG_T param_type);

/*******************************************************************************
 *
 *  Function Name : NWGetIfaceStatistics
 *  Description   : Get the unicast,multicast packets statistics formatted in string
 *                  as displayed in "ifconfig" if FEATURE_DEBUG_DIAGNOSTICS defined
 *
 *  Parameters    : Input : iface_name - const NW_IFACE_NAME, Interface name
 *                  Output : buffer - NW_UINT8_T, buffer
 *                  Input : buffer_size  - NW_UINT16_T, buffer length
 *
 *  Changes       :
 *  Returns       : NWS_OK - Success
 *                  NWS_NOT_OK - ERROR
 *
 ******************************************************************************/
NW_STATUS NWGetIfaceStatistics(const NW_IFACE_NAME iface_name,
                          NW_UINT8_T *buffer, NW_UINT16_T buffer_size);

/*
   Registers a callback function for listening to events
   on the specified socket
*/
NW_STATUS NWSocketCallbackRegister(NW_INT32_T socket_fd,
                                   NW_SOCKET_CALLBACK_FN_PTR callback,
                                   NW_INT32_T flags);

/* ULive01115466
*  Registers a callback function for listening to events on the specified socket
*   It also allows the user to specify a user parameter which contains event queue to send event to.
*/
NW_STATUS NWSocketCallbackRegisterEx(NW_INT32_T socket_fd,
                                   NW_SOCKET_CALLBACK_PARAM_FN_PTR callback_param,
                                   NW_VOID_T *user_param_ptr,
                                   NW_INT32_T flags);

/*
   Unregister socket callback function registered
*/
NW_STATUS NWSocketCallbackUnRegister(NW_INT32_T socket_fd);


/**************************************************************************
*  FUNCTION    :   GetHostsEntry()
*  DESCRIPTION :   This function will fill the hosts entries in
*      hosts_entries parameter, and hostsCount should be set with the total
*      size of the array. If the size is less than the total entries of
*      HOSTS file then the array will be filled with the total entries that
*      is provided.
*  Parameters  : *hosts_entries - OUTPUT -  a pointer to an array of
*              HOSTS_FILE_ENTRIES, which will be filled with hosts entries.
*
*      hostsCount - INOUT - should be set to total size of array, and it
*                      will be set to the total entries made to the array.
*
*  RETURNS     :   NW_STATUS
*                  NW_OK - If the array is filled with hosts entries  successfully.
*                  NW_NOT_OK - If Not able to fill the HOSTS entries in the array.
*                               because of error in opening file, or any other reason.
*  NOTES       :   None    .
****************************************************************************/
NW_STATUS NWGetHostsEntry(NW_HOSTS_FILE_ENTRIES *hosts_entries,
                          NW_INT32_T *hostsCount);


/**************************************************************************
*  FUNCTION    :   SetHostsEntry()
*  DESCRIPTION :   This function will update the HOSTS file with the
*  hosts_entries that has been sent. It is mandate that in the
*  HOSTS_FILE_ENTRIES it is required to fill address and domain name alias
*  is opitional.
*
*  Parameters  : hosts_entries - INPUT -  a pointer to an array of
*              HOSTS_FILE_ENTRIES, which will be filled into hosts file.
*
*      hostsCount - INPUT - should be set to the total entries in array.
*
*  RETURNS     :   NW_STATUS
*                  NW_OK - If HOSTS file is updated with hosts entries successfully.
*                  NW_NOT_OK - If Not able to update the HOSTS file. because of error
*                              in opening file, or any other reason.
*  NOTES       :   None    .
****************************************************************************/
NW_STATUS NWSetHostsEntry(NW_HOSTS_FILE_ENTRIES *hosts_entries,
                          NW_INT32_T hostsCount);

/**************************************************************************
*  FUNCTION    :   NWDelAllHostsEntry()
*  DESCRIPTION :   This  function discards the old file and creates
*                  a new one with no entries
*
*  Parameters  : None
*
*  RETURNS     :   NW_STATUS
*                  NWS_OK - If HOSTS file is recreated again successfully.
*                  NWS_NOT_OK -  because of error in opening file, or any other reason.
*  NOTES       :   None    .
****************************************************************************/

NW_STATUS NWDelAllHostsEntries(NW_VOID_T);

/**************************************************************************
*  FUNCTION    :   GetHostsEntriesCount()
*  DESCRIPTION :   This function will return the total number of hosts
*                  entries present in hosts file. if the hosts file does not
*                  exist or not able to read the hosts file then function will return -1.
*
*  Parameters  :
*              NONE
*
*  RETURNS     :   int
*                  Grater than or equal to zero - if Hosts file read is success and
*                  the number of entries in HOSTS file.
*                  -1 - If Not able to open HOSTS file, or not able to read HOSTS
*                       file.
*  NOTES       :   None    .
****************************************************************************/
NW_INT32_T NWGetHostsEntriesCount(NW_VOID_T);


/****************************************************************************
 *  FUNCTION    :   NWSetDefaultGW()
 *  DESCRIPTION :   This function Add default route entry to route table
 *              entries Uses iphelper api to accomplish the requried
 *              Functionality
 *
 *  Parameters  :
 *                   Ifacename: Example eth0, wlan0 so on
 *                   Default Gateway address
 *
 *  RETURNS     :   NWS_OK if successfully added the entry to route table
 *                  else returns NWS_NOT_OK
 *  NOTES       :   None    .
 ****************************************************************************/
NW_STATUS NWSetDefaultGW(const NW_IFACE_NAME iface_name,
                         NW_IP_ADDR * const iface_defaultGw);

/***************************************************************************
 *  FUNCTION    :   NWAddRouteEntry()
 *  DESCRIPTION :   This function  route entry to route table
 *                  entries Uses iphelper api to accomplish the requried
 *                  Functionality
 *
 *  Parameters  :
 *                   Ifacename: Example eth0, wlan0 so on
 *                   Gateway address
 *
 *  RETURNS     :   NWS_OK if successfully added the entry to route table
 *                  else returns NWS_NOT_OK
 *  NOTES       :   As of now we dont have caller to this function
 ****************************************************************************/
NW_STATUS NWAddRouteEntry(const NW_IFACE_NAME iface_name,
                         NW_IP_ADDR * const routeEntry, NW_ULONG_T netmask, NW_IP_ADDR * const destination);

/***************************************************************************
 *  FUNCTION    :   NWDelRoutingEntry()
 *  DESCRIPTION :   This function is used to delete route entry in route table.
 *                  Uses iphelper api to accomplish the requried
 *                  Functionality
 *
 *  Parameters  :
 *                  Ifacename: Example eth0, wlan0 so on
 *
 *  RETURNS     :   NWS_OK if success else returns NWS_NOT_OK.
 *
 ****************************************************************************/
NW_STATUS NWDelRoutingEntry(const NW_IFACE_NAME iface_name);

/****************************************************************************
 *  FUNCTION    :   NWSetBroadcastRoute()
 *  DESCRIPTION :   This function  Adds Broadcast route entry to route table
 *                  entries Uses iphelper api to accomplish the requried
 *                  Functionality
 *
 *  Parameters  :
 *                   Ifacename: Example eth0, wlan0 so on
 *
 *
 *  RETURNS     :   NWS_OK if successfully added the entry to route table
 *                  else returns NWS_NOT_OK
 *  NOTES       :   Called by OPenEtherenet with True as argument
 *                  Required for DHCP
 ****************************************************************************/
NW_STATUS NWSetBroadcastRoute(const NW_IFACE_NAME iface_name);

/****************************************************************************
 *  FUNCTION    :   NWSetBroadcastRouteDown()
 *  DESCRIPTION :   This function  brings down the inteface
 *
 *  Parameters  :
 *                   Ifacename: Example eth0, wlan0 so on
 *
 *
 *  RETURNS     :   NWS_OK if successfully 
 *                  else returns NWS_NOT_OK
 *  NOTES       :
 ****************************************************************************/
NW_STATUS NWSetBroadcastRouteDown(const NW_IFACE_NAME iface_name);
/*******************************************************************************
 *
 *  Function Name : NWUpdateSocketStatus
 *  Description   : Updates a socket in the monitor list.
 *
 *  Parameters    : socket_fd - Socket Descriptor
 *                : flag : Current State of socket
 *
 *  Changes       : None.
 *  Returns       : NWS_OK - Success
 *                  NWS_NOT_OK - Failure
 *
 ******************************************************************************/
NW_STATUS NWUpdateSocketStatus(NW_INT32_T socket_fd, NW_INT32_T flag);
/****************************************************************************
 *  FUNCTION    :   NWGetInterfaceInfo()
 *  DESCRIPTION :   This function gets the ipaddress, netmask and broadcast route for
 *                          the interface name.
 *
 *  Parameters  :   iface_name: [i/p] Example eth1:0 for GETHDPVR with CR52
 *                  iface_info: [o/p] Output parameter to hold ip addr, netmask and broadcast addr.
 *
 *  RETURNS     :   NWS_OK on success.
 *                       else returns NWS_NOT_OK
 *
 ****************************************************************************/
NW_STATUS NWGetInterfaceInfo(const NW_IFACE_NAME iface_name, NW_IFACE_INFO *iface_info);

/****************************************************************************
 *  FUNCTION    :   NWSetInterfaceInfo()
 *  DESCRIPTION :   This function  sets the ipaddress, netmask and broadcast route for
 *                          the interface name.
 *
 *  Parameters  :   iface_name: [i/p] Example eth1:0 for GETHDPVR with CR52
 *                       iface_info: [i/p] Input parameter holding ip addr, netmask and broadcast addr.
 *
 *  RETURNS     :   NWS_OK on success.
 *                       else returns NWS_NOT_OK
 *
 ****************************************************************************/
 NW_STATUS NWSetInterfaceInfo(const NW_IFACE_NAME iface_name, NW_IFACE_INFO *iface_info);

/****************************************************************************
*  FUNCTION    :   NWCreateSocket()
*  DESCRIPTION :   This function will create a socket of specified type
*                  and protocol.
*
*  Parameters  : type - the type of protocol to be created.
*                 protocol - the protocol for which the socket belongs to
*
*  RETURNS     : NW_LONG_T - the socket descriptor created
****************************************************************************/
NW_LONG_T NWCreateSocket(NW_INT32_T type,NW_INT32_T protocol);

/****************************************************************************
*  FUNCTION    :   NWGetIPHeaderLen()
*  DESCRIPTION :   This function retreives the IP header length from the response
*                  received from the server.
*
*  Parameters  : NW_INT8_T *buff - pointer to the buffer containing the response
*
*  RETURNS     : NW_UINT16_T - the length of the Ip header in bytes
****************************************************************************/
NW_UINT16_T NWGetIPHeaderLen(NW_INT8_T* buff);



/*******************************************************************************
 *
 *  Function Name   :   NWSendPacketSockBCast
 *
 *  Description     :   Open a packet socket, bind it to an interface and send a packet out thru it.
 *                      1) this will have the source ip as 0.0.0.0
 *                      2) this will be a broadcast packet
 *                      3) dest and src port are hardcoded for DHCP
 *                      4) dest MAC will be FF:FF:FF:FF:FF
 *                      5) src MAC will be as per the interface name
 *                  Unlinke nomarl TCP/IP sockets or Raw sockets, packet sockets are bind()'ed
 *                  using the interface name. There are again two variants to bind a socket of 
 *                  this type. One which uses sockaddr_pkt does so based on the interface name,
 *                  the other which uses sockaddr_ll does so based on the interface number. 
 *                  Older linux kernels support sockaddr_pkt and hence this is used here.
 *                  For more info refer 
 *                  1)  "../net/af_packet.c" of the kernel source 
 *                  2)  "man 7 packet"
 *
 *  Parameters      :   IN: data    (This is the payload(DHCP Request) to be sent)
 *                  IN: len (Payload length)
 *                  IN: iface_name  (name of the interface)
 *  Changes         :   NONE
 *  Returns         :   ret_status
 *
******************************************************************************/
NW_STATUS NWSendPacketSockDHCPBCast(    NW_CHAR_T *data,  NW_UINT16_T data_len, NW_CHAR_T *iface_name);

/* CQ899404 */
/****************************************************************************
*  FUNCTION    :     NWSetCurrentIface()
*  DESCRIPTION :  This function sets the current interface index being used in f_current_iface_index
*                           Currently this supports only 2 interfaces, Ethernet and Cable Modem
*                           Based on the interace index, corresponding function will be called to get the
*                           carrier state
*  Parameters  : NW_INT8_T Iface_index - contains the interface index
*
*  RETURNS     : Nothing
****************************************************************************/

void NWSetCurrentIface(NW_UINT8_T Iface_index);


#ifdef ENABLE_LP64_SUPPORT
NW_STATUS MWGetCMStatus(NW_UINT32_T * const carrier);

char * NW_GetVersion(void);
#endif

#endif /* _NWAPI_H_ */

