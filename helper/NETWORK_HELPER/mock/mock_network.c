/**
 * @file       network.h 
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2005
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
 * @endverbatim
 *
 * @project             $project $
 * @component           $component $
 * @interface           $filename$
 * @identifier          $id   $
 * @creation            $date $
 * @author              $author $
 * @version             $revision $
 * @modification        $author:$$date:$$modtime:$
 *
 * @brief       IPHELPER LIB interface 
 */
#ifndef _NDS_XNET_H_
#define _NDS_XNET_H_

/**
 * @mainpage IPHelper - NETWORK HELPER 
 * 
 * IPHelper Header File
 *
 * The library is a set of functions allowing managing TCP/IP stack.
 * Fire main groups of functions are :
 * @li @b General group, in which the functions allow to initialise or terminate the library.
 * @li @b DNS group, in which the functions allow to set the host and domain name, set and get the DNS server list and flush the DNS cache.
 * @li @b Route group, in which the functions allow to add, delete and retrieve route from the routing table in the underlying operating system.
 * @li @b Interface group, in which the functions allow to add, delete and retrieve interface address (IP address), get hardware address and its length, set and get the MTU and the flags of interfaces and retrieve and reset the statistics.
 * @li @b Hardware @b address @b cache group, in which the functions allow to search, flush and retrieve cache entries. An entry is an association of one IP address and one hardware address.
 *
 *
 * @author Sylvain MARTIENNE
 * @version 1.0.1 Draft A
 * @date february 6th, 2007
 *
 **/

#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <fcntl.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <net/if.h>
#include <netdb.h>
#include <limits.h>

#if 0 /* SMA REMOVE */
#define ARPHRD_ETHER 1
#endif

/*!
 * @addtogroup  NETWORK_GENERAL_PUBLIC
 * @brief
 *      Functions to prepare or leave the library.
 * @{
 */



/* General function */

/*!
 * @brief
 *  Initialize the librairy network helper
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set to:
 *  - @e EOVERFLOW: array to fit too small to contain all the information.
 * @par Description
 *  Initialize the librairy Network Helper (IPHelper).\n
 *  The routing socket for BSD or the netlink socket for Linux is created.
 * @sa
 *  xnet_terminate
 */
int32_t xnet_initialise(void);

/*!
 * @brief
 *  Terminate the librairy network helper
 * @return
 *  void
 * @par Description
 *  Terminate the librairy Network Helper (IPHelper).\n
 *  The routing socket for BSD or the netlink socket for Linux is closed.
 * @sa
 *  xnet_terminate
 */
void xnet_terminate(void);

/*! @} */

/*!
 * @addtogroup  NETWORK_DNS_PUBLIC
 * @brief
 *      Structures and functions to manage DNS addresses, cache entries, host and domain name.
 * @{
 */

/* Management of host and domain names */

/*!
 * @brief
 *  Fully qualified domain name. Its maximum size @e HOST_NAME_MAX is defined in the file @e limits.h as described in the Posix Subset.
 */
typedef char XNetHostName[HOST_NAME_MAX];

/*!
 * @brief
 *  Change the host and domain names.
 * @param[in]
 *  hostname Host and domain name to set.
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set to:
 *  - @e EOVERFLOW: array to fit too small to contain all the information.
 * @par Description
 *  The previous host and domain names are overrided. The domain name are written in the file @e resolv.conf in the search list.
 * @sa
 *  XNetHostName
 */
int32_t xnet_dns_set_hostname(const XNetHostName hostname);

/* Management of DNS servers */

/*!
 * @brief
 *  Set the new DNS server list.
 * @param[in]
 *  addresses Pointer to an array of the server addresses.
 * @param[in]
 *  numAddresses Number of server addresses. This is the length of the @e addresses array. This shall be no more than 3.
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set to:
 *  - @e EOVERFLOW: array to fit too small to contain all the information.
 * @par Description
 *  The new list replaces the existing list.
 * @sa
 *  xnet_dns_get_servers, xnet_dns_flush
 */
int32_t xnet_dns_set_server(
    const struct sockaddr_storage * const addresses,
    const uint8_t                         numAddresses);

/*!
 * @brief
 *  Get the DNS server list.
 * @param[out]
 *  addresses Pointer to the array containing the server addresses retrieved.
 * @param[in]
 *  numAddresses Number of entries in the @e addresses array provided by the client. This shall be at most 3.
 * @param[out]
 *  numAddressesReturned Number of entries in the @e addresses array that the API library has filled, or the actual number of entries that exist if this is greater than @e numAddresses.
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set to:
 *  - @e EOVERFLOW: array to fit too small to contain all the information.
 * @sa
 *  xnet_dns_set_servers, xnet_dns_flush
 */
int32_t xnet_dns_get_servers(
    struct sockaddr_storage       * const addresses,
    const uint8_t                         numAddresses,
    uint8_t                       * const numAddressesReturned);

/*!
 * @brief
 *  Remove every entry from the DNS cache.
 * @sa
 *  xnet_dns_get_servers, xnet_dns_set_servers
 */
void xnet_dns_flush( void );

/*! @} */

/*!
 * @addtogroup  NETWORK_ROUTE_PUBLIC
 * @brief
 *      Structure, enumaration and function to manage route in the underlying operating system.
 * @{
 */

/* Management of routes */

/*!
 * @brief
 *  Interface name. Its maximum size @e IF_NAMESIZE is defined in the file @e limits.h as described in the Posix Subset.
 */
typedef char XNetIfName[IF_NAMESIZE];

/*!
 * @brief
 *  Enumeration defining the different flags of the @e struct XNetRouteEntry
 * @sa
 *  XNetRouteEntry
 */
#define XNET_ROUTE_RTF_NET          0x00000001 /*!< @brief rtDestination contains a network address */
#define XNET_ROUTE_RTF_HOST         0x00000002 /*!< @brief rtDestination contains a host address */
#define XNET_ROUTE_RTF_GATEWAY      0x00000004 /*!< @brief rtGateway field is to be used */
#define XNET_ROUTE_RTF_INTERFACE    0x00000010 /*!< @brief rtInterface field is to be used */
#define XNET_ROUTE_RTF_MTU          0x00000020 /*!< @brief rtMTU field is to be used */
#define XNET_ROUTE_RTF_IRTT         0x00000040 /*!< @brief rtInitialRTT field is to be used */
#define XNET_ROUTE_RTF_METRIC       0x00000080 /*!< @brief rtMetric field is to be used */

/*!
 * @brief
 *  Entry which, describes a route:
 *  @li @e rtFlags allows to know which, fields are filled in. 
 *  @li @e rtDestination is an IP address which, is the destination of the route.
 *  @li @e rtNetmask is the bit mask which, is used to get the network address.
 *  @li @e rtGateway is the address of the router which, is the next hop.
 *  @li @e rtInterface is the output interface.
 *  @li @e rtMetric is the metric of the route. Use to sort routes with the same destiantion.
 *  @li @e rtMTU is the Maximum Transmit Unit of the route, that's to say the maximum size of the whole IP packet to be received by the destination without fragmentation.
 *  @li @e rtInitialRTT is the Initial Round Time Trip (time to go and back).
 *
 * @sa
 *  xnet_route_add_entry, xnet_route_del_entry, xnet_route_get_table_entries
 */
typedef struct
{
    uint32_t                   rtFlags;
    struct sockaddr_storage    rtDestination;
    struct sockaddr_storage    rtNetmask;
    struct sockaddr_storage    rtGateway;
    XNetIfName                 rtInterface;
    uint32_t                   rtMetric;
    uint32_t                   rtMTU;
    uint32_t                   rtInitialRTT;
} XNetRouteEntry;

/*!
 * @brief
 *  Add a new route to the routing table.
 *  This is a privileged operation.
 * @param[in]
 *  routeEntry The route to add.
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM Insufficient memory to complete the operation
 *  - @e ENOENT The supplied address could not be resolved
 *  - @e EEXIST The route already defined in the underlying operating system
 * @par Description
 *  To define a route towards a host, the client needs to give at least the host address and the gateway address.\n
 *  To define a route towards a network, the client needs togive at least the network address, the netmask and the gateway address.\n
 *  If the interface for the route is not supplied, the implementation shall determine the interface based on the target address and existing routes, as best it can. If the implementaiton is unable to determine the interface, it should return -1, setting @e errno to @e ENOENT.\n
 *  If the route already exists (same destination, same netmask, same gateway), the call shall return -1, setting @e errno to @e EEXIST.
 *
 * @sa
 *  XNetRouteEntry, xnet_route_del_entry, xnet_route_get_table_entries
 */
int32_t xnet_route_add_entry(
    const XNetRouteEntry          * const routeEntry );

/*!
 * @brief
 *  Delete an existing route.
 *  This is a privileged operation.
 * @param[in]
 *  routeEntry The route to delete.
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOENT The supplied address could not be resolved
 * @par Description
 *  To delete a route towards a host, the client needs to give at least the host and the gateway address.\n
 *  To delete a route towards a network, the client needs to give at least the network address, the netmask and the gateway address.\n
 *  If the route is not found in the underlying operating system, it should return -1 and set @e errno to @e ENOENT.
 *
 * @sa
 *  XNetRouteEntry, xnet_route_add_entry, xnet_route_get_table_entries
 */
int32_t xnet_route_del_entry(
    const XNetRouteEntry          * const routeEntry );

/*!
 * @brief
 *  Return the contents of the routing table.
 *  This is a privileged operation.
 * @param[out]
 *  tabEntries Pointer to array of @e XNetRouteEntry structures which the function will fill with the routing table entries.
 * @param[in]
 *  numEntries Number of array entries allocated in @e tabEntries
 * @param[out]
 *  numEntriesReturned Number of members in the @e tabEntries array that have been filled in, or the number of table entries that exist if this greater than @e numEntries.
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM    Insufficient memory to complete the operation.
 *  - @e EOVERFLOW Array too small to contain all the table information.
 * @par Description
 *  The entries are stored in the array according to the routing resolution order (that is, according to the addition of the routes).\n
 *  The implementation shall complete the @ tabEntries array as far as space allows, and the @e numEntriesReturned field to the number of entries completed.\n
 *  If the routes list is too large to fil the allocated array, the function shall return -1 and set @e errno to @e EOVERFLOW. In this case, the implementation completes all the entries in the @e tabEntries array and shall set the @e numEntriesReturned to number of available entries from the implemetation (this number being greater than @ numEntries ). The client may call this function again having allocated a larger array for @e tabEntries.
 *
 * @sa
 *  XNetRouteEntry, xnet_route_add_entry, xnet_route_del_entry
 */
int32_t xnet_route_get_table_entries(
    XNetRouteEntry                * const tabEntries,
    const uint32_t                        numEntries,
    uint32_t                      * const numEntriesReturned);

/*! @} */

/* Management of the interface parameter */
/*!
 * @addtogroup  NETWORK_IF_PUBLIC
 * @brief
 *      Structure, enumaration and function to manage IP addresses, hardware address and statistics about interfaces.
 * @{
 */


/*!
 * @addtogroup  NETWORK_IF_PUBLIC_STRUCTURE
 * @brief
 *      Structure required to manage IP addresses of interfaces.
 * @{
 */

/*!
 * @brief
 *  Entry which, describes an interface address:
 *  @li @e xnetIfAddress is the IP (v4 or v6) address.
 *  @li @e xnetIfNetmask is the bit mask to get the network address associated to the @e xnetIfAddress address.
 *  @li @e xnifad.broadcast also known as @e xnetIfBroadcast is the broadcast address assocated to the @e xnetIfAddress address.
 *  @li @e xnifad.destiantion also known as @e xnetIfDestination is the address of the peer in a PPP interface.
 *
 * @sa
 *  xnet_if_get_addresses, xnet_if_add_address, xnet_if_del_address, xnetIfBroadcast, xnetIfDestination
 */
typedef struct
{
    struct sockaddr_storage    xnetIfAddress; /*!< @brief IP address of an interface */
    struct sockaddr_storage    xnetIfNetmask; /*!< @brief Network bitmask of the @e XNetIfAddress::xnetIfAddress */
    union
    {
        struct sockaddr_storage broadcast;    /*!< @brief Broadcast address of the @e XNetIfAddress::xnetIfAddress */
        struct sockaddr_storage destination;  /*!< @brief Destination address of the PPP interface */
    } xnifad; /*!< @brief As an interface is either a Point-to-Point or broadcast one only one of these field is required at the same time */
} XNetIfAddress;
#define xnetIfBroadcast    xnifad.broadcast; /*!< @brief broadcast address associated to @e XNetIfAddress::xnetIfAddress */
#define xnetIfDestination  xnifad.destination; /*!< @brief destination address of the peer in a PPP interface @sa XNetIfAddress::xnetIfAddress */

/*! @} */

/* Management of interface hardware address */
/*!
 * @addtogroup  NETWORK_IF_HW_ADDR_PUBLIC
 * @brief
 *      Function to manage hardware addresses of an interfaces.
 * @{
 */


/*!
 * @brief
 *  Get the valid length of the @e sa_data field in a @e struct @e sockaddr variable with the specified @e sa_family value.
 * @param[in]
 *  family Family to query for. Typically, this will be one of the @e ARPHRD_* constants.
 * @return
 *  Length of the @e sa_data filed for the specified family.
 * @sa
 *  xnet_if_get_hw_address
 */
size_t xnet_get_sa_data_length(
    const sa_family_t                        family);

/*!
 * @brief
 *  Get the hardware address (layer 2 address) for a given interface
 * @param[in]
 *  ifName Name of the interface
 * @param[in]
 *  ifAddress Hardware address of the interface
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM Insufficient memory to complete the operation.
 *  - @e ENOENT Interface no longer available.
 * @sa
 *  XNetIfName, xnet_get_sa_data_length
 */
int32_t xnet_if_get_hw_address(
    const XNetIfName                      ifName,
    struct sockaddr_storage       * const ifAddress);

/*! @} */

/* Management of interface IP addresses */
/*!
 * @addtogroup  NETWORK_IF_IP_PUBLIC
 * @brief
 *      Function to manage IP addresses of an interfaces.
 * @{
 */



/*!
 * @brief
 *  Get the IP address (layer 3 address) for a given interface.
 * @param[in]
 *  ifName Name of the interface.
 * @param[out]
 *  ifAddresses Pointer to an array of @e xnetIfAddress structures which give the address information of the interface.
 * @param[in]
 *  numAddresses Number of elements allocated in the array @e ifAddresses.
 * @param[out]
 *  numAddressesReturned Number of members in the @e ifAddresses array that have been filled in, or the number of interface addresses that exists if this greater than @e numAddresses.
 * @return
 *  @li  0 if no error.
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM Insufficient memory to complete the operation.
 *  - @e ENOENT Interface no longer available.
 *  - @e EOVERFLOW array to fit too small to contain all the information.
 * @par Description
 *  The implementation shall complete the @e ifAddress array as far as space allows, and set the @e numAddressesReturned field to the number of entries completed.\n
 *  If the interface addresses list is too large to fit the allocated array, the function shall return -1 and set @e errno to EOVERFLOW. In this case, the implementation completes all the entries in the @e ifAddresses array and shall set the @e numAddressesReturned to the number of entries available from the implementation (this number being greater than @e numAddresses). The clientmay call this function again having allocated a larger array for @e ifAddresses.
 * @sa
 *  XNetIfName, XNetIfAddress, xnet_if_add_address, xnet_if_del_address
 */
int32_t xnet_if_get_addresses(
    const XNetIfName                      ifName,
    XNetIfAddress                 * const ifAddresses,
    const uint32_t                        numAddresses,
    uint32_t                      * const numAddressesReturned);

/*!
 * @brief
 *  Add an IP address for a given interface.
 *  This is a privileged operation.
 * @param[in]
 *  ifName Name of the interface.
 * @param[in]
 *  ifAddress IP Address to add on the interface.
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM Insufficient memory to complete the operation.
 *  - @e ENOENT Interface no longer available.
 * @par Description
 *  Add the address with its associated netmask.\n
 *  The prefix length for IPv6 address should be calculated from the netmask field.\n
 *  To change the netmask, the broadcast or the destination address, the whole address must first be deleted. In this case, all routes using this address are automatically deleted at the same time.
 * @sa
 *  XNetIfName, XNetIfAddress, xnet_if_get_addresses, xnet_if_del_address
 */
int32_t xnet_if_add_address(
    const XNetIfName                      ifName,
    const XNetIfAddress           * const ifAddress);

/*!
 * @brief
 *  Delete the IP address of a given interface.
 *  This is a privileged operation.
 * @param[in]
 *  ifName Name of the interface.
 * @param[in]
 *  ifAddress IP Address to delete on the interface.
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM Insufficient memory to complete the operation.
 *  - @e ENOENT Interface no longer available.
 * @par Description
 *  Delete the address with its associated netmask.
 * @sa
 *  XNetIfName, XNetIfAddress, xnet_if_get_addresses, xnet_if_add_address
 */
int32_t xnet_if_del_address(
    const XNetIfName                      ifName,
    const XNetIfAddress           * const ifAddress);

/*! @} */

/* Management of interface MTU */

/*!
 * @addtogroup  NETWORK_IF_MTU_PUBLIC
 * @brief
 *      Function to manage IP addresses of an interfaces.
 * @{
 */


/*!
 * @brief
 *  Get the MTU (Maximum Transfer Unit) for a given interface
 * @param[in]
 *  ifName Name of the interface.
 * @param[out]
 *  mtu MTU value retrieved.
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM Insufficient memory to complete the operation.
 *  - @e ENOENT Interface no longer available.
 * @sa
 *  XNetIfName, xnet_if_set_MTU
 */
int32_t xnet_if_get_MTU(
    const XNetIfName                      ifName,
    uint32_t                      * const mtu);

/*!
 * @brief
 *  Set the MTU (Maximum Transfer Unit) for a given interface.
 *  This is a privileged operation.
 * @param[in]
 *  ifName Name of the interface.
 * @param[in]
 *  mtu MTU value to set.
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM Insufficient memory to complete the operation.
 *  - @e ENOENT Interface no longer available.
 * @sa
 *  XNetIfName, xnet_if_get_MTU
 */
int32_t xnet_if_set_MTU(
    const XNetIfName                      ifName,
    const uint32_t                        mtu);

/*! @} */

/* Management of interface flags */

/*!
 * @addtogroup  NETWORK_IF_FLAGS_PUBLIC
 * @brief
 *      Function to manage IP addresses of an interfaces.
 * @{
 */


/*!
 * @brief
 *  Get the flags for a given interface.
 * @sa
 *  xnet_if_set_flags, xnet_if_get_flags
 */
#define XNET_IFF_UP                       0x0001 /*!< @brief administrative status: UP is present means that system administrator want the interface to be active */
#define XNET_IFF_BROADCAST                0x0002 /*!< @brief Interface supports broadcast traffic */
#define XNET_IFF_DEBUG                    0x0004 /*!< @brief Internal debugging flag */
#define XNET_IFF_LOOPBACK                 0x0008 /*!< @brief Loopback interface */
#define XNET_IFF_POINTOPOINT              0x0010 /*!< @brief Point-to-point link */
#define XNET_IFF_RUNNING                  0x0040 /*!< @brief Operating status: resources have been allocated */
#define XNET_IFF_NOARP                    0x0080 /*!< @brief ARP/NDP protocols are disable */
#define XNET_IFF_PROMISC                  0x0100 /*!< @brief Promiscuous mode is enable */
#define XNET_IFF_ALLMULTI                 0x0200 /*!< @brief All multicast packets are received (no filter) */
#define XNET_IFF_MULTICAST                0x8000 /*!< @brief Interface supports multicast traffic */

/*!
 * @brief
 *  Get the flags for a given interface.
 * @param[in]
 *  ifName Name of the interface.
 * @param[out]
 *  flags The flags value retrieved. This is a bitmask of the @e XNET_IFF_* constants shown below:
 *  @li XNET_IFF_UP
 *  @li XNET_IFF_BROADCAST
 *  @li XNET_IFF_DEBUG
 *  @li XNET_IFF_LOOPBACK
 *  @li XNET_IFF_POINTOPOINT
 *  @li XNET_IFF_RUNNING
 *  @li XNET_IFF_NOARP
 *  @li XNET_IFF_PROMISC
 *  @li XNET_IFF_ALLMULTI
 *  @li XNET_IFF_MULTICAST
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM Insufficient memory to complete the operation.
 *  - @e ENOENT Interface no longer available.
 * @sa
 *  XNetIfName, xnet_if_set_flags
 */
int32_t xnet_if_get_flags(
    const XNetIfName                      ifName,
    uint32_t                      * const flags);

/*!
 * @brief
 *  Set the flags for a given interface.
 *  This is a privileged operation.
 * @param[in]
 *  ifName Name of the interface.
 * @param[out]
 *  flags The flags value retrieved. This is a bitmask of the @e XNET_IFF_* constants shown below:
 *  @li XNET_IFF_UP
 *  @li XNET_IFF_BROADCAST
 *  @li XNET_IFF_DEBUG
 *  @li XNET_IFF_LOOPBACK
 *  @li XNET_IFF_POINTOPOINT
 *  @li XNET_IFF_RUNNING
 *  @li XNET_IFF_NOARP
 *  @li XNET_IFF_PROMISC
 *  @li XNET_IFF_ALLMULTI
 *  @li XNET_IFF_MULTICAST
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM Insufficient memory to complete the operation.
 *  - @e ENOENT Interface no longer available.
 * @par Description
 *  Change the interface flags.\n
 *  Un-setting the @e XNET_IFF_UP flag means that all routes using this interface are automatically deleted, as the interface is pulled down.
 * @sa
 *  XNetIfName, xnet_if_set_flags
 */
int32_t xnet_if_set_flags(
    const XNetIfName                      ifName,
    const uint32_t                        flags);

/*! @} */

/* Management of interface statistics */

/*!
 * @addtogroup  NETWORK_IF_STAT_PUBLIC
 * @brief
 *      Function to manage IP addresses of an interfaces.
 * @{
 */


typedef struct
{
    struct
    {
        uint32_t    bytes; /*!< @brief Number of bytes transmitted. */
        uint32_t    packetsSent; /*!< @brief Number of packets sent. */
        uint32_t    packetErrors; /*!< @brief Number of erroneous transmissions. */
        uint32_t    packetsDropped; /*!< @brief Number of packets droped due to the transmission queue being full. */
        uint32_t    collisions; /*!< @brief Number of collisions on transmission. */
    } tx;
    struct
    {
        uint32_t    bytes; /*!< @brief Number of bytes received. */
        uint32_t    packetsReceived; /*!< @brief Number of packets received. */
        uint32_t    packetErrors; /*!< @brief Number of erroneous receptions. */
        uint32_t    packetsDropped; /*!< @brief Number of packets dropped due to the receive queue being full. */
        uint32_t    multicast; /*!< @brief Number of multicast packets received. */
    } rx;
} XNetIfStatistics;

/*!
 * @brief
 *  Get the statistics for a given interface.
 * @param[in]
 *  ifName Name of the interface.
 * @param[out]
 *  stats Gathered statistics of the interface.
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM Insufficient memory to complete the operation.
 *  - @e ENOENT Interface no longer available.
 * @sa
 *  XNetIfStatistics, xnet_if_reset_statistics
 */
int32_t xnet_if_get_statistics(
    const XNetIfName                 ifName,
    XNetIfStatistics         * const stats);

/*!
 * @brief
 *  Reset the statistics gathering process.
 * @param[in]
 *  ifName Name of the interface.
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOENT Interface no longer available.
 * @sa
 *  XNetIfStatistics, xnet_if_get_statistics
 */
int32_t xnet_if_reset_statistics(
    const XNetIfName                 ifName);

/*! @} */

/*! @} */

/* Management of hardware address cache */

/*!
 * @addtogroup  NETWORK_HW_ADDR_CACHE_PUBLIC
 * @brief
 *      Function to manage IP addresses of an interfaces.
 * @{
 */


#define XNET_ADDRESS_PROTOCOL_ARP               0x00000001 /*!< @brief For ARP cache. (IPv4 address) */
#define XNET_ADDRESS_PROTOCOL_NDP               0x00000001 /*!< @brief For NDP cache. (IPv6 address) */

/*!
 * @brief
 *  Retrieve the hardware address (such as the MAC address) that matches an IP address.
 * @param[in]
 *  ipAddress IP address of the host to look up.
 * @param[out]
 *  hwAddress Hardware address associated to the given IP address.
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM Insufficient memory to complete the operation.
 *  - @e ETIMEOUT Entry not found in the cache and no reply to the "who has" request received.
 * @par Description
 *  Look up the hardware address in the address cache. If no entry is found, initiate a request to find the address on the network.\n
 *  If the request fails, return @e -1 and the @e errno to @e ETIMEOUT.
 * @sa
 *  xnet_hw_addr_flush, xnet_hw_addr_get_cache_entries
 */
int32_t xnet_hw_addr_lookup(
    const struct sockaddr_storage * const ipAddress,
    struct sockaddr_storage       * const hwAddress);

#if 0 /* SMA KEEP FOR LATER */
int32_t xnet_hw_addr_add_entry(
    const struct sockaddr_storage * const ipAddress,
    const struct sockaddr_storage * const hwAddress);

int32_t xnet_hw_addr_delete_entry(
    const struct sockaddr_storage  * const ipAddress);
#endif 

/*!
 * @brief
 *  Clear the appriopriate cache, according to the parameter.
 *  This is a privileged operation.
 * @param[in]
 *  addressProtocol One of the @e XNET_ADDRESS_PROTOCOL_ARP or @e XNET_ADDRESS_PROTOCOL_NDP
 * @return
 *  void
 * @sa
 *  xnet_hw_addr_lookup, xnet_hw_addr_get_cache_entries
 */
void xnet_hw_addr_flush(const uint32_t addressProtocol);

typedef struct
{
    struct sockaddr_storage *ipAddress; /*!< @brief IP (v4 or v6) address. */
    struct sockaddr_storage *hwAddress; /*!< @brief Hardware address (MAC). */
} XNetAddressEntry;

/*!
 * @brief
 *  Return the contents of the address cache.
 * @param[in]
 *  addressProtocol One of the @e XNET_ADDRESS_PROTOCOL_ARP or XNET_ADDRESS_PROTOCOL_NDP
 * @param[out]
 *  cacheEntries Pointer to array of @e XNetAddressEntry structures which, the function will fill with the address entries.
 * @param[in]
 *  numEntries Number of elements allocated in the array @e cacheEntries.
 * @param[out]
 *  numEntriesReturned Number of members in the @e cacheEntries array that have been filled in, or the number of cache entries that exists if the greater than @e numEntries.
 *  The client may call the function again with a greater allocated array for @e cacheEntries.
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM Insufficient memory to complete the operation.
 *  - @e ETIMEOUT Entry not found in the cache and no reply to the "who has" request received.
 * @par Description
 *  The implementation shall complete the @e cacheEntries array as far as space allows, and set the @e numEntriesReturned field to the number of entries completed.\n
 *  If the cache entries list is too large to fit the allocated array, the function shall return -1 and set @e errno to @e EOVERFLOW. In this case, the implementation completes all the entries in the @e cacheEntries array and shall set the @e numEntriesReturned to the number of entries available from the implementation (this number being greater then @e numEntries). The client may call this function again having allocated a larger array for @e cacheEntries.
 * @sa
 *  xnet_hw_addr_flush, xnet_hw_addr_lookup
 */
int32_t xnet_hw_addr_get_cache_entries(
    const uint32_t                      addressProtocol, 
    XNetAddressEntry            * const cacheEntries,
    const uint32_t                      numEntries,
    uint32_t                    * const numEntriesReturned);

/*! @} */

/** @} 
    * End of group belonging
    */
#endif /* _NDS_XNET_H_ */
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <pthread.h>
#include <unistd.h>
#include "mock_IPHELPER.h"

/******************************************************************************
 * Details for xnet_initialise
 *****************************************************************************/
static FUNC_TYPE_xnet_initialise f_xnet_initialise = NULL;
void Register_Mock_xnet_initialise(FUNC_TYPE_xnet_initialise fn_ptr)
{
    f_xnet_initialise = fn_ptr;
}

int32_t xnet_initialise(void)
{
    if (NULL == f_xnet_initialise)
    {
        printf("Using an uninitialised mock function (xnet_initialise)!\n");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_xnet_initialise();
    }
}

/******************************************************************************
 * Details for xnet_terminate
 *****************************************************************************/
static FUNC_TYPE_xnet_terminate f_xnet_terminate = NULL;
void Register_Mock_xnet_terminate(FUNC_TYPE_xnet_terminate fn_ptr)
{
    f_xnet_terminate = fn_ptr;
}

void xnet_terminate(void)
{
    if (NULL == f_xnet_terminate)
    {
        printf("Using an uninitialised mock function (xnet_terminate)!\n");
    }
    else
    {
        f_xnet_terminate();
    }
}

/******************************************************************************
 * Details for xnet_dns_set_hostname
 *****************************************************************************/
static FUNC_TYPE_xnet_dns_set_hostname f_xnet_dns_set_hostname = NULL;
void Register_Mock_xnet_dns_set_hostname(FUNC_TYPE_xnet_dns_set_hostname fn_ptr)
{
    f_xnet_dns_set_hostname = fn_ptr;
}

int32_t xnet_dns_set_hostname(XNetHostNameconst hostname)
{
    if (NULL == f_xnet_dns_set_hostname)
    {
        printf("Using an uninitialised mock function (xnet_dns_set_hostname)!\n");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_xnet_dns_set_hostname(hostname);
    }
}

/******************************************************************************
 * Details for xnet_dns_set_server
 *****************************************************************************/
static FUNC_TYPE_xnet_dns_set_server f_xnet_dns_set_server = NULL;
void Register_Mock_xnet_dns_set_server(FUNC_TYPE_xnet_dns_set_server fn_ptr)
{
    f_xnet_dns_set_server = fn_ptr;
}

int32_t xnet_dns_set_server(const struct sockaddr_storage *const addresses,
                            const uint8_t numAddresses)
{
    if (NULL == f_xnet_dns_set_server)
    {
        printf("Using an uninitialised mock function (xnet_dns_set_server)!\n");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_xnet_dns_set_server(addresses,
                                     numAddresses);
    }
}

/******************************************************************************
 * Details for xnet_dns_get_servers
 *****************************************************************************/
static FUNC_TYPE_xnet_dns_get_servers f_xnet_dns_get_servers = NULL;
void Register_Mock_xnet_dns_get_servers(FUNC_TYPE_xnet_dns_get_servers fn_ptr)
{
    f_xnet_dns_get_servers = fn_ptr;
}

int32_t xnet_dns_get_servers(struct sockaddr_storage *const addresses,
                             const uint8_t numAddresses,
                             uint8_t *const numAddressesReturned)
{
    if (NULL == f_xnet_dns_get_servers)
    {
        printf("Using an uninitialised mock function (xnet_dns_get_servers)!\n");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_xnet_dns_get_servers(addresses,
                                      numAddresses,
                                      numAddressesReturned);
    }
}

/******************************************************************************
 * Details for xnet_dns_flush
 *****************************************************************************/
static FUNC_TYPE_xnet_dns_flush f_xnet_dns_flush = NULL;
void Register_Mock_xnet_dns_flush(FUNC_TYPE_xnet_dns_flush fn_ptr)
{
    f_xnet_dns_flush = fn_ptr;
}

void xnet_dns_flush(void)
{
    if (NULL == f_xnet_dns_flush)
    {
        printf("Using an uninitialised mock function (xnet_dns_flush)!\n");
    }
    else
    {
        f_xnet_dns_flush();
    }
}

/******************************************************************************
 * Details for xnet_route_add_entry
 *****************************************************************************/
static FUNC_TYPE_xnet_route_add_entry f_xnet_route_add_entry = NULL;
void Register_Mock_xnet_route_add_entry(FUNC_TYPE_xnet_route_add_entry fn_ptr)
{
    f_xnet_route_add_entry = fn_ptr;
}

int32_t xnet_route_add_entry(XNetRouteEntryconst  *const routeEntry)
{
    if (NULL == f_xnet_route_add_entry)
    {
        printf("Using an uninitialised mock function (xnet_route_add_entry)!\n");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_xnet_route_add_entry(routeEntry);
    }
}

/******************************************************************************
 * Details for xnet_route_del_entry
 *****************************************************************************/
static FUNC_TYPE_xnet_route_del_entry f_xnet_route_del_entry = NULL;
void Register_Mock_xnet_route_del_entry(FUNC_TYPE_xnet_route_del_entry fn_ptr)
{
    f_xnet_route_del_entry = fn_ptr;
}

int32_t xnet_route_del_entry(XNetRouteEntryconst  *const routeEntry)
{
    if (NULL == f_xnet_route_del_entry)
    {
        printf("Using an uninitialised mock function (xnet_route_del_entry)!\n");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_xnet_route_del_entry(routeEntry);
    }
}

/******************************************************************************
 * Details for xnet_route_get_table_entries
 *****************************************************************************/
static FUNC_TYPE_xnet_route_get_table_entries f_xnet_route_get_table_entries = NULL;
void Register_Mock_xnet_route_get_table_entries(FUNC_TYPE_xnet_route_get_table_entries fn_ptr)
{
    f_xnet_route_get_table_entries = fn_ptr;
}

int32_t xnet_route_get_table_entries(XNetRouteEntry*const tabEntries,
                                     const uint32_t numEntries,
                                     uint32_t *const numEntriesReturned)
{
    if (NULL == f_xnet_route_get_table_entries)
    {
        printf("Using an uninitialised mock function (xnet_route_get_table_entries)!\n");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_xnet_route_get_table_entries(tabEntries,
                                              numEntries,
                                              numEntriesReturned);
    }
}

/******************************************************************************
 * Details for xnet_get_sa_data_length
 *****************************************************************************/
static FUNC_TYPE_xnet_get_sa_data_length f_xnet_get_sa_data_length = NULL;
void Register_Mock_xnet_get_sa_data_length(FUNC_TYPE_xnet_get_sa_data_length fn_ptr)
{
    f_xnet_get_sa_data_length = fn_ptr;
}

size_t xnet_get_sa_data_length(const sa_family_t family)
{
    if (NULL == f_xnet_get_sa_data_length)
    {
        printf("Using an uninitialised mock function (xnet_get_sa_data_length)!\n");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_xnet_get_sa_data_length(family);
    }
}

/******************************************************************************
 * Details for xnet_if_get_hw_address
 *****************************************************************************/
static FUNC_TYPE_xnet_if_get_hw_address f_xnet_if_get_hw_address = NULL;
void Register_Mock_xnet_if_get_hw_address(FUNC_TYPE_xnet_if_get_hw_address fn_ptr)
{
    f_xnet_if_get_hw_address = fn_ptr;
}

int32_t xnet_if_get_hw_address(XNetIfNameconst ifName,
                               struct sockaddr_storage *const ifAddress)
{
    if (NULL == f_xnet_if_get_hw_address)
    {
        printf("Using an uninitialised mock function (xnet_if_get_hw_address)!\n");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_xnet_if_get_hw_address(ifName,
                                        ifAddress);
    }
}

/******************************************************************************
 * Details for xnet_if_get_addresses
 *****************************************************************************/
static FUNC_TYPE_xnet_if_get_addresses f_xnet_if_get_addresses = NULL;
void Register_Mock_xnet_if_get_addresses(FUNC_TYPE_xnet_if_get_addresses fn_ptr)
{
    f_xnet_if_get_addresses = fn_ptr;
}

int32_t xnet_if_get_addresses(XNetIfNameconst ifName,
                              XNetIfAddress*const ifAddresses,
                              const uint32_t numAddresses,
                              uint32_t *const numAddressesReturned)
{
    if (NULL == f_xnet_if_get_addresses)
    {
        printf("Using an uninitialised mock function (xnet_if_get_addresses)!\n");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_xnet_if_get_addresses(ifName,
                                       ifAddresses,
                                       numAddresses,
                                       numAddressesReturned);
    }
}

/******************************************************************************
 * Details for xnet_if_add_address
 *****************************************************************************/
static FUNC_TYPE_xnet_if_add_address f_xnet_if_add_address = NULL;
void Register_Mock_xnet_if_add_address(FUNC_TYPE_xnet_if_add_address fn_ptr)
{
    f_xnet_if_add_address = fn_ptr;
}

int32_t xnet_if_add_address(XNetIfNameconst ifName,
                            XNetIfAddressconst  *const ifAddress)
{
    if (NULL == f_xnet_if_add_address)
    {
        printf("Using an uninitialised mock function (xnet_if_add_address)!\n");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_xnet_if_add_address(ifName,
                                     ifAddress);
    }
}

/******************************************************************************
 * Details for xnet_if_del_address
 *****************************************************************************/
static FUNC_TYPE_xnet_if_del_address f_xnet_if_del_address = NULL;
void Register_Mock_xnet_if_del_address(FUNC_TYPE_xnet_if_del_address fn_ptr)
{
    f_xnet_if_del_address = fn_ptr;
}

int32_t xnet_if_del_address(XNetIfNameconst ifName,
                            XNetIfAddressconst  *const ifAddress)
{
    if (NULL == f_xnet_if_del_address)
    {
        printf("Using an uninitialised mock function (xnet_if_del_address)!\n");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_xnet_if_del_address(ifName,
                                     ifAddress);
    }
}

/******************************************************************************
 * Details for xnet_if_get_MTU
 *****************************************************************************/
static FUNC_TYPE_xnet_if_get_MTU f_xnet_if_get_MTU = NULL;
void Register_Mock_xnet_if_get_MTU(FUNC_TYPE_xnet_if_get_MTU fn_ptr)
{
    f_xnet_if_get_MTU = fn_ptr;
}

int32_t xnet_if_get_MTU(XNetIfNameconst ifName,
                        uint32_t *const mtu)
{
    if (NULL == f_xnet_if_get_MTU)
    {
        printf("Using an uninitialised mock function (xnet_if_get_MTU)!\n");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_xnet_if_get_MTU(ifName,
                                 mtu);
    }
}

/******************************************************************************
 * Details for xnet_if_set_MTU
 *****************************************************************************/
static FUNC_TYPE_xnet_if_set_MTU f_xnet_if_set_MTU = NULL;
void Register_Mock_xnet_if_set_MTU(FUNC_TYPE_xnet_if_set_MTU fn_ptr)
{
    f_xnet_if_set_MTU = fn_ptr;
}

int32_t xnet_if_set_MTU(XNetIfNameconst ifName,
                        const uint32_t mtu)
{
    if (NULL == f_xnet_if_set_MTU)
    {
        printf("Using an uninitialised mock function (xnet_if_set_MTU)!\n");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_xnet_if_set_MTU(ifName,
                                 mtu);
    }
}

/******************************************************************************
 * Details for xnet_if_get_flags
 *****************************************************************************/
static FUNC_TYPE_xnet_if_get_flags f_xnet_if_get_flags = NULL;
void Register_Mock_xnet_if_get_flags(FUNC_TYPE_xnet_if_get_flags fn_ptr)
{
    f_xnet_if_get_flags = fn_ptr;
}

int32_t xnet_if_get_flags(XNetIfNameconst ifName,
                          uint32_t *const flags)
{
    if (NULL == f_xnet_if_get_flags)
    {
        printf("Using an uninitialised mock function (xnet_if_get_flags)!\n");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_xnet_if_get_flags(ifName,
                                   flags);
    }
}

/******************************************************************************
 * Details for xnet_if_set_flags
 *****************************************************************************/
static FUNC_TYPE_xnet_if_set_flags f_xnet_if_set_flags = NULL;
void Register_Mock_xnet_if_set_flags(FUNC_TYPE_xnet_if_set_flags fn_ptr)
{
    f_xnet_if_set_flags = fn_ptr;
}

int32_t xnet_if_set_flags(XNetIfNameconst ifName,
                          const uint32_t flags)
{
    if (NULL == f_xnet_if_set_flags)
    {
        printf("Using an uninitialised mock function (xnet_if_set_flags)!\n");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_xnet_if_set_flags(ifName,
                                   flags);
    }
}

/******************************************************************************
 * Details for xnet_if_get_statistics
 *****************************************************************************/
static FUNC_TYPE_xnet_if_get_statistics f_xnet_if_get_statistics = NULL;
void Register_Mock_xnet_if_get_statistics(FUNC_TYPE_xnet_if_get_statistics fn_ptr)
{
    f_xnet_if_get_statistics = fn_ptr;
}

int32_t xnet_if_get_statistics(XNetIfNameconst ifName,
                               XNetIfStatistics*const stats)
{
    if (NULL == f_xnet_if_get_statistics)
    {
        printf("Using an uninitialised mock function (xnet_if_get_statistics)!\n");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_xnet_if_get_statistics(ifName,
                                        stats);
    }
}

/******************************************************************************
 * Details for xnet_if_reset_statistics
 *****************************************************************************/
static FUNC_TYPE_xnet_if_reset_statistics f_xnet_if_reset_statistics = NULL;
void Register_Mock_xnet_if_reset_statistics(FUNC_TYPE_xnet_if_reset_statistics fn_ptr)
{
    f_xnet_if_reset_statistics = fn_ptr;
}

int32_t xnet_if_reset_statistics(XNetIfNameconst ifName)
{
    if (NULL == f_xnet_if_reset_statistics)
    {
        printf("Using an uninitialised mock function (xnet_if_reset_statistics)!\n");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_xnet_if_reset_statistics(ifName);
    }
}

/******************************************************************************
 * Details for xnet_hw_addr_lookup
 *****************************************************************************/
static FUNC_TYPE_xnet_hw_addr_lookup f_xnet_hw_addr_lookup = NULL;
void Register_Mock_xnet_hw_addr_lookup(FUNC_TYPE_xnet_hw_addr_lookup fn_ptr)
{
    f_xnet_hw_addr_lookup = fn_ptr;
}

int32_t xnet_hw_addr_lookup(const struct sockaddr_storage *const ipAddress,
                            struct sockaddr_storage *const hwAddress)
{
    if (NULL == f_xnet_hw_addr_lookup)
    {
        printf("Using an uninitialised mock function (xnet_hw_addr_lookup)!\n");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_xnet_hw_addr_lookup(ipAddress,
                                     hwAddress);
    }
}

/******************************************************************************
 * Details for xnet_hw_addr_flush
 *****************************************************************************/
static FUNC_TYPE_xnet_hw_addr_flush f_xnet_hw_addr_flush = NULL;
void Register_Mock_xnet_hw_addr_flush(FUNC_TYPE_xnet_hw_addr_flush fn_ptr)
{
    f_xnet_hw_addr_flush = fn_ptr;
}

void xnet_hw_addr_flush(const uint32_t addressProtocol)
{
    if (NULL == f_xnet_hw_addr_flush)
    {
        printf("Using an uninitialised mock function (xnet_hw_addr_flush)!\n");
    }
    else
    {
        f_xnet_hw_addr_flush(addressProtocol);
    }
}

/******************************************************************************
 * Details for xnet_hw_addr_get_cache_entries
 *****************************************************************************/
static FUNC_TYPE_xnet_hw_addr_get_cache_entries f_xnet_hw_addr_get_cache_entries = NULL;
void Register_Mock_xnet_hw_addr_get_cache_entries(FUNC_TYPE_xnet_hw_addr_get_cache_entries fn_ptr)
{
    f_xnet_hw_addr_get_cache_entries = fn_ptr;
}

int32_t xnet_hw_addr_get_cache_entries(const uint32_t addressProtocol,
                                       XNetAddressEntry*const cacheEntries,
                                       const uint32_t numEntries,
                                       uint32_t *const numEntriesReturned)
{
    if (NULL == f_xnet_hw_addr_get_cache_entries)
    {
        printf("Using an uninitialised mock function (xnet_hw_addr_get_cache_entries)!\n");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_xnet_hw_addr_get_cache_entries(addressProtocol,
                                                cacheEntries,
                                                numEntries,
                                                numEntriesReturned);
    }
}

/******************************************************************************
 * Common
 *****************************************************************************/
void UnRegister_Mocks_network(void)
{
    f_xnet_initialise = NULL;
    f_xnet_terminate = NULL;
    f_xnet_dns_set_hostname = NULL;
    f_xnet_dns_set_server = NULL;
    f_xnet_dns_get_servers = NULL;
    f_xnet_dns_flush = NULL;
    f_xnet_route_add_entry = NULL;
    f_xnet_route_del_entry = NULL;
    f_xnet_route_get_table_entries = NULL;
    f_xnet_get_sa_data_length = NULL;
    f_xnet_if_get_hw_address = NULL;
    f_xnet_if_get_addresses = NULL;
    f_xnet_if_add_address = NULL;
    f_xnet_if_del_address = NULL;
    f_xnet_if_get_MTU = NULL;
    f_xnet_if_set_MTU = NULL;
    f_xnet_if_get_flags = NULL;
    f_xnet_if_set_flags = NULL;
    f_xnet_if_get_statistics = NULL;
    f_xnet_if_reset_statistics = NULL;
    f_xnet_hw_addr_lookup = NULL;
    f_xnet_hw_addr_flush = NULL;
    f_xnet_hw_addr_get_cache_entries = NULL;
}

