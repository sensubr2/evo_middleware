/**
 * @file       xnet.h 
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2005, 2006, 2007, 2008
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
 * @brief       IP_HELPER LIB interface 
 */
#ifndef _NDS_XNET_H_
#define _NDS_XNET_H_

/**
 * @mainpage IP_HELPER - NETWORK HELPER 
 * 
 * IP_HELPER Header File
 *
 * The library is a set of functions allowing managing TCP/IP stack.
 * Fire main groups of functions are :
 * @li @b General group, in which the functions allow to initialise or
 * terminate the library.
 * @li @b DNS group, in which the functions allow to set the host and domain
 * name, set and get the DNS server list and flush the DNS cache.
 * @li @b Route group, in which the functions allow to add, delete and retrieve
 * route from the routing table in the underlying operating system.
 * @li @b Interface group, in which the functions allow to add, delete and
 * retrieve interface address (IP address), get hardware address and its
 * length, set and get the MTU and the flags of interfaces and retrieve and
 * reset the statistics.
 * @li @b Hardware @b address @b cache group, in which the functions allow to
 * search, flush and retrieve cache entries. An entry is an association of one
 * IP address and one hardware address.
 * @li @b Physical @b Media @b Settings group, in which the functions allow to
 * set and get the physical media settings.
 * @li @b IP @b Datagram @b Tunnel group, in which the functions allow to open,
 * close and get the interface name of IP datagram tunnel.
 *
 **/

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <net/if.h>
#include <limits.h>

#ifndef HOST_NAME_MAX
#define HOST_NAME_MAX (64U)
#endif

/*!
 * @brief
 *  Interface name. Its maximum size @e IF_NAMESIZE is defined in the file
 *  @e net/if.h as described in the Posix Subset.
 */
typedef char XNetIfName[IF_NAMESIZE];

/* To maintain backward compatibility */
#include <nds/xmcast.h>
#include <nds/xrawsock.h>
#include <nds/xiptun.h>

/*!
 * @addtogroup  NETWORK_GENERAL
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
 *  Initialize the librairy Network Helper (IP_HELPER).\n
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
 *  Terminate the librairy Network Helper (IP_HELPER).\n
 *  The routing socket for BSD or the netlink socket for Linux is closed.
 * @sa
 *  xnet_initialise
 */
void xnet_terminate(void);

/*!
 * @addtogroup  NETWORK_GENERAL_FILTER
 * @brief
 *  These definitions are used for filtering entries returned by the functions
 *  @e xnet_route_get_table_entries() and @e xnet_if_get_addresses().
 * @sa
 *  xnet_route_get_table_entries, xnet_if_get_addresses
 * @{
 */
#define XNET_FILTER_IPV4                    (0x0001U)  /*!< @brief Return IPv4 entries */
#define XNET_FILTER_IPV6                    (0x0002U) /*!< @brief Return IPv6 entries */
#define XNET_FILTER_REACHABLE_ENTRIES       (0x0004U) /*!< @brief Return only reachable entries */

/*! @} */

/*!
 * @addtogroup  NETWORK_GENERAL_HW_ADDRESS
 * @brief
 *  The following definitions are used to specify the type of a hardware
 *  address.
 * @sa
 *  xnet_if_get_hw_address, XNetHWAddress
 * @{
 */
#define XNET_HW_ADDR_TYPE_ETHERNET        (0x0001U)  /*!< @brief Type of MAC address (Ethernet Hardware address) */

/*!
 * @brief
 *  Entry which, describes a hardware address such as MAC address:
 *  @li @e addressType Identifies the type of hardware address represented by
 *  address union. Type are one of the @ref XNET_HW_ADDR_TYPE_ETHERNET "XNET_HW_ADDR_TYPE_*" constants.
 *  @li @e address Union of all possible hardware addresses:
 *  @li @e address.ethernet The union member to use when @e addressType is
 *  @ref XNET_HW_ADDR_TYPE_ETHERNET.
 *
 * @sa
 *  xnet_if_get_hw_address, XNET_HW_ADDR_TYPE_ETHERNET
 */
typedef struct
{
    uint32_t        addressType;
    union
    {
        uint8_t    ethernet[6];
    } address;
} XNetHWAddress;


/*! @} */

/*! @} */

/*!
 * @addtogroup  NETWORK_DNS
 * @brief
 *      Structures and functions to manage DNS addresses, cache entries, host
 *      and domain name.
 * @{
 */

/* Management of host and domain names */

/*!
 * @brief
 *  Fully qualified domain name. Its maximum size @e HOST_NAME_MAX is defined
 *  in the file @e limits.h as described in the Posix Subset.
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
 *  The previous host and domain names are overrided. The domain name are
 *  written in the file @e resolv.conf in the search list.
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
 *  numAddresses Number of server addresses. This is the length of the
 *  @p addresses array. This shall be no more than 3.
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set to:
 *  - @e EOVERFLOW: array to fit too small to contain all the information.
 * @par Description
 *  The new list replaces the existing list.
 * @sa
 *  xnet_dns_get_servers
 */
int32_t xnet_dns_set_servers(
    const struct sockaddr_storage * const addresses,
    const uint8_t                         numAddresses);

/*!
 * @brief
 *  Get the DNS server list.
 * @param[out]
 *  addresses Pointer to the array containing the server addresses retrieved.
 * @param[in]
 *  numAddresses Number of entries in the @p addresses array provided by the
 *  client. This shall be at most 3.
 * @param[out]
 *  numAddressesReturned Number of entries in the @p addresses array that the
 *  API library has filled, or the actual number of entries that exist if this
 *  is greater than @p numAddresses.
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set to:
 *  - @e EOVERFLOW: array to fit too small to contain all the information.
 * @sa
 *  xnet_dns_set_servers
 */
int32_t xnet_dns_get_servers(
    struct sockaddr_storage       * const addresses,
    const uint8_t                         numAddresses,
    uint8_t                       * const numAddressesReturned);

/*! @} */

/*!
 * @addtogroup  NETWORK_ROUTE
 * @brief
 *      Structure, enumaration and function to manage route in the underlying
 *      operating system.
 * @{
 */

/* Management of routes */

/*!
 * @addtogroup  NETWORK_ROUTE_FLAG
 * @brief
 *  Enumeration defining the different flags of the @e struct @e XNetRouteEntry.
 * @sa
 *  XNetRouteEntry
 * @{
 */
#define XNET_ROUTE_FLAG_NET          (0x00000001U) /*!< @brief Destination contains a network address */
#define XNET_ROUTE_FLAG_HOST         (0x00000002U) /*!< @brief Destination contains a host address */
#define XNET_ROUTE_FLAG_GATEWAY      (0x00000004U) /*!< @brief Gateway field is to be used */
#define XNET_ROUTE_FLAG_INTERFACE    (0x00000010U) /*!< @brief Interface field is to be used */
#define XNET_ROUTE_FLAG_MTU          (0x00000020U) /*!< @brief MTU field is to be used */
#define XNET_ROUTE_FLAG_IRTT         (0x00000040U) /*!< @brief InitialRTT field is to be used */

/*! @} */

/*!
 * @addtogroup  NETWORK_ROUTE_TYPE
 * @brief
 *  Enumeration defining the different type of the route describe in the
 *  structure @e XNetRouteEntry.
 * @sa
 *  XNetRouteEntry
 * @{
 */
#define XNET_ROUTE_TYPE_PROHIBIT     (0x00000001U) /*!< @brief Drop packets and send ICMP prohibit */
#define XNET_ROUTE_TYPE_BLACKHOLE    (0x00000002U) /*!< @brief Silently drop packets */
#define XNET_ROUTE_TYPE_BROADCAST    (0x00000004U) /*!< @brief Route for broadcast address */
#define XNET_ROUTE_TYPE_MULTICAST    (0x00000008U) /*!< @brief Route for multicast address */
#define XNET_ROUTE_TYPE_UNREACH      (0x00000010U) /*!< @brief Drop packets and send ICMP unreachable */

/*! @} */

/*!
 * @brief
 *  Entry which, describes a route:
 *  @li @e flags allows to know which fields are filled in. The flags are
 *  defined in @ref NETWORK_ROUTE_FLAG.
 *  @li @e destination is an IP address which, is the destination of the route.
 *  @li @e netmask is the bit mask which, is used to get the network address.
 *  @li @e gateway is the address of the router which, is the next hop.
 *  @li @e interface is the output interface.
 *  @li @e MTU is the Maximum Transmit Unit of the route, that's to say the
 *  maximum size of the whole IP packet to be received by the destination
 *  without fragmentation.
 *  @li @e initialRTT is the Initial Round Time Trip (time to go and back).
 *  @li @e type is the type of the route: prohibit, blackhole, broadcast,
 *  multicast or unreachable. One of the @ref XNET_ROUTE_TYPE_PROHIBIT "XNET_ROUTE_TYPE_*" constants defined
 *  in @ref NETWORK_ROUTE_TYPE.
 *
 * @sa
 *  xnet_route_add_entry, xnet_route_del_entry, xnet_route_get_table_entries
 */
typedef struct
{
    uint32_t                   flags;
    struct sockaddr_storage    destination;
    struct sockaddr_storage    netmask;
    struct sockaddr_storage    gateway;
    XNetIfName                 interface;
    uint32_t                   MTU;
    uint32_t                   initialRTT;
    uint32_t                   type;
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
 *  To define a route towards a host, the client needs to give at least the
 *  host address and the gateway address.\n
 *  To define a route towards a network, the client needs togive at least the
 *  network address, the netmask and the gateway address.\n
 *  If the interface for the route is not supplied, the implementation shall
 *  determine the interface based on the target address and existing routes,
 *  as best it can. If the implementaiton is unable to determine the interface,
 *  it should return -1, setting @e errno to @e ENOENT.\n
 *  If the route already exists (same destination, same netmask, same gateway),
 *  the call shall return -1, setting @e errno to @e EEXIST.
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
 *  To delete a route towards a host, the client needs to give at least the
 *  host and the gateway address.\n
 *  To delete a route towards a network, the client needs to give at least the
 *  network address, the netmask and the gateway address.\n
 *  If the route is not found in the underlying operating system, it should
 *  return -1 and set @e errno to @e ENOENT.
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
 *  tabEntries Pointer to array of @e XNetRouteEntry structures which the
 *  function will fill with the routing table entries.
 * @param[in]
 *  numEntries Number of array entries allocated in @p tabEntries
 * @param[out]
 *  numEntriesReturned Number of members in the @p tabEntries array that have
 *  been filled in, or the number of table entries that exist if this greater
 *  than @p numEntries.
 * @param[in]
 *  tabFilter Optional route filtering flags. This bitfiled is composed by zero
 *  or more @ref XNET_FILTER_IPV4 "XNET_FILTER_*" contants defined in @ref NETWORK_GENERAL_FILTER.
 *  Following the use of contants, some entries are not listed in @p tabEntries.
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM    Insufficient memory to complete the operation.
 *  - @e EOVERFLOW Array too small to contain all the table information.
 * @par Description
 *  The entries are stored in the array according to the routing resolution
 *  order (that is, according to the addition of the routes).\n
 *  The implementation shall complete the @p tabEntries array as far as space
 *  allows, and the @p numEntriesReturned field to the number of entries
 *  completed.\n
 *  If the routes list is too large to fil the allocated array, the function
 *  shall return -1 and set @e errno to @e EOVERFLOW. In this case, the
 *  implementation completes all the entries in the @p tabEntries array and
 *  shall set the @p numEntriesReturned to number of available entries from the
 *  implemetation (this number being greater than @p numEntries ). The client
 *  may call this function again having allocated a larger array for
 *  @p tabEntries.
 *
 * @sa
 *  XNetRouteEntry, xnet_route_add_entry, xnet_route_del_entry
 */
int32_t xnet_route_get_table_entries(
    XNetRouteEntry                * const tabEntries,
    const uint32_t                        numEntries,
    uint32_t                      * const numEntriesReturned,
    const uint32_t                        tabFilter);

/*! @} */

/* Management of the interface parameter */
/*!
 * @addtogroup  NETWORK_INTERFACE
 * @brief
 *      Structure, enumaration and function to manage IP addresses, hardware
 *      address and statistics about interfaces.
 * @{
 */


/*!
 * @addtogroup  NETWORK_INTERFACE_STRUCTURE
 * @brief
 *      Structure required to manage IP addresses of interfaces.
 * @{
 */

/*!
 * @addtogroup  NETWORK_INTERFACE_ADDRESS_FLAG
 * @brief
 *  Enumeration defining the different flags of the @e struct @e XNetIpAddress.
 * @sa
 *  XNetIpAddress
 * @{
 */
#define XNET_IP_ADDRESS_FLAG_STATE          (0x0001U) /*!< @brief The field @e state has been filled. */
#define XNET_IP_ADDRESS_FLAG_DESTINATION    (0x0002U) /*!< @brief The field @e destination has been filled. */
#define XNET_IP_ADDRESS_FLAG_BROADCAST      (0x0004U) /*!< @brief The field @e broadcast has been filled. */
#define XNET_IP_ADDRESS_FLAG_LIFETIMES      (0x0008U) /*!< @brief The structure @e lifetimes has been filled. */

/*! @} */

/*!
 * @addtogroup  NETWORK_INTERFACE_ADDRESS_STATE
 * @brief
 *  Enumeration defining the different state of the IP address describe in
 *  @e struct @e XNetIpAddress.
 * @sa
 *  XNetIpAddress
 * @{
 */
#define XNET_IP_ADDRESS_STATE_NORMAL        (0U) /*!< @brief The address is normal. */
#define XNET_IP_ADDRESS_STATE_TENTATIVE     (1U) /*!< @brief The address has not yet completed the Duplicated Address Detection protocol. */
#define XNET_IP_ADDRESS_STATE_DUPLICATED    (2U) /*!< @brief The address is already in use on the network. */
#define XNET_IP_ADDRESS_STATE_DEPRECATED    (3U) /*!< @brief The address lifetime has expired. */

/*! @} */

/*!
 * @brief
 *  Entry which, describes an interface address:
 *  @li @e address is the IP (v4 or v6) address.
 *  @li @e associatedAddress.broadcast is the broadcast address in a broadcast
 *  interface.
 *  @li @e associatedAddress.destiantion is the address of the peer in a PPP
 *  interface.
 *  @li @e prefixLength is the length of the address prefix.
 *  @li @e flags is a list of the filled field of the structure. Zero or more
 *  @ref XNET_IP_ADDRESS_FLAG_STATE "XNET_IP_ADDRESS_FLAG_*" constants defined in
 *  @ref NETWORK_INTERFACE_ADDRESS_FLAG.
 *  @li @e state is the state of the address. One or more
 *  @ref XNET_IP_ADDRESS_STATE_NORMAL "XNET_IP_ADDRESS_STATE_*" constants defined in
 *  @ref NETWORK_INTERFACE_ADDRESS_STATE.
 *  @li @e lifetimes.preferred is the preferred lifetime in second. Only for
 *  IPv6 address.
 *  @li @e lifetimes.valid is the valid lifetime in second. Only for IPv6
 *  address.
 *
 * @sa
 *  xnet_if_get_addresses, xnet_if_add_address, xnet_if_del_address
 */
typedef struct
{
    struct sockaddr_storage    address; /*!< @brief IP address of an interface. */
    union
    {
        struct sockaddr_storage broadcast;    /*!< @brief Broadcast address of the @e XNetIpAddress::address. */
        struct sockaddr_storage destination;  /*!< @brief Destination address of the PPP interface. */
    } associatedAddress; /*!< @brief Optional: As an interface can not be Point-to-Point and broadcast in the same time, only one of these field may be used in the same time. */
    uint32_t    prefixLength; /*!< @brief The length of the prefix associated with the @e XNetIpAddress::address. */
    uint32_t    flags; /*!< @brief Listed of the filled field of the structure @e XNetIpAddress. */
    uint32_t    state; /*!< @brief State of the @e XNetIpAddress::address. */
    struct
    {
        uint32_t preferred; /*!< @brief Preferred lifetime in seconds of the XNetIpAddress::address. */
        uint32_t valid; /*!< @brief Valid lifetime in seconds of the XNetIpAddress::address. */
    } lifetimes; /*!< @brief All lifetimes of the XNetIpAddress::address. */
} XNetIpAddress;

/*! @} */

/* Management of interface hardware address */
/*!
 * @addtogroup  NETWORK_IF_HW_ADDR
 * @brief
 *      Function to manage hardware addresses of an interfaces.
 * @{
 */


/*!
 * @brief
 *  Get the hardware address (layer 2 address) for a given interface
 * @param[in]
 *  ifName Name of the interface
 * @param[in]
 *  hwAddress Hardware address of the interface
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM Insufficient memory to complete the operation.
 *  - @e ENOENT Interface no longer available.
 * @sa
 *  XNetIfName, XNetHWAddress
 */
int32_t xnet_if_get_hw_address(
    const XNetIfName                  ifName,
    XNetHWAddress             * const hwAddress);

/*! @} */

/* Management of interface IP addresses */
/*!
 * @addtogroup  NETWORK_IF_IP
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
 *  ifIpAddresses Pointer to an array of @e XNetIpAddress structures which
 *  give the address information of the interface.
 * @param[in]
 *  numAddresses Number of elements allocated in the array @p ifIpAddresses.
 * @param[out]
 *  numAddressesReturned Number of members in the @p ifIpAddresses array that
 *  have been filled in, or the number of interface addresses that exists if
 *  this greater than @p numAddresses.
 * @param[in]
 *  ifFilter Optional address filtering. This bitfield is composed by zero or
 *  more @ref XNET_FILTER_IPV4 "XNET_FILTER_*" contants.
 * @return
 *  @li  0 if no error.
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM Insufficient memory to complete the operation.
 *  - @e ENOENT Interface no longer available.
 *  - @e EOVERFLOW array to fit too small to contain all the information.
 * @par Description
 *  The implementation shall complete the @p ifIpAddresses array as far as space
 *  allows, and set the @p numAddressesReturned field to the number of entries
 *  completed.\n
 *  If the interface addresses list is too large to fit the allocated array,
 *  the function shall return -1 and set @e errno to @e EOVERFLOW. In this case,
 *  the implementation completes all the entries in the @p ifIpAddresses array
 *  and shall set the @p numAddressesReturned to the number of entries
 *  available from the implementation (this number being greater than
 *  @p numAddresses). The clientmay call this function again having allocated
 *  a larger array for @p ifIpAddresses.
 * @sa
 *  XNetIfName, XNetIpAddress, xnet_if_add_address, xnet_if_del_address
 */
int32_t xnet_if_get_addresses(
    const XNetIfName                      ifName,
    XNetIpAddress                 * const ifIpAddresses,
    const uint32_t                        numAddresses,
    uint32_t                      * const numAddressesReturned,
    const uint32_t                        ifFilter);

/*!
 * @brief
 *  Add an IP address for a given interface.
 *  This is a privileged operation.
 * @param[in]
 *  ifName Name of the interface.
 * @param[in]
 *  ifIpAddress IP Address to add on the interface.
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM Insufficient memory to complete the operation.
 *  - @e ENOENT Interface no longer available.
 * @par Description
 *  Add the address with its associated netmask.\n
 *  The prefix length for IPv6 address should be calculated from the netmask
 *  field.\n
 *  To change the netmask, the broadcast or the destination address, the whole
 *  address must first be deleted. In this case, all routes using this address
 *  are automatically deleted at the same time.
 * @sa
 *  XNetIfName, XNetIpAddress, xnet_if_get_addresses, xnet_if_del_address
 */
int32_t xnet_if_add_address(
    const XNetIfName                      ifName,
    const XNetIpAddress           * const ifIpAddress);

/*!
 * @brief
 *  Delete the IP address of a given interface.
 *  This is a privileged operation.
 * @param[in]
 *  ifName Name of the interface.
 * @param[in]
 *  ifIpAddress IP Address to delete on the interface.
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM Insufficient memory to complete the operation.
 *  - @e ENOENT Interface no longer available.
 * @par Description
 *  Delete the address with its associated netmask.
 * @sa
 *  XNetIfName, XNetIpAddress, xnet_if_get_addresses, xnet_if_add_address
 */
int32_t xnet_if_del_address(
    const XNetIfName                      ifName,
    const XNetIpAddress           * const ifIpAddress);

/*! @} */

/* Management of interface MTU */

/*!
 * @addtogroup  NETWORK_IF_MTU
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
 * @addtogroup  NETWORK_IF_FLAGS
 * @brief
 *      Function to manage IP addresses of an interfaces.
 * @{
 */


/*!
 * @brief
 *  The flags of interfaces.
 * @sa
 *  xnet_if_set_flags, xnet_if_get_flags
 */
#define XNET_INTERFACE_FLAG_UP                       (0x0001U) /*!< @brief Administrative status: UP is present means that system administrator want the interface to be active. */
#define XNET_INTERFACE_FLAG_BROADCAST                (0x0002U) /*!< @brief Interface supports broadcast traffic. */
#define XNET_INTERFACE_FLAG_DEBUG                    (0x0004U) /*!< @brief Internal debugging flag. */
#define XNET_INTERFACE_FLAG_LOOPBACK                 (0x0008U) /*!< @brief Loopback interface. */
#define XNET_INTERFACE_FLAG_POINTOPOINT              (0x0010U) /*!< @brief Point-to-point link. */
#define XNET_INTERFACE_FLAG_RUNNING                  (0x0040U) /*!< @brief Operating status: resources have been allocated. */
#define XNET_INTERFACE_FLAG_NOARP                    (0x0080U) /*!< @brief ARP/NDP protocols are disable. */
#define XNET_INTERFACE_FLAG_PROMISC                  (0x0100U) /*!< @brief Promiscuous mode is enable. */
#define XNET_INTERFACE_FLAG_ALLMULTI                 (0x0200U) /*!< @brief All multicast packets are received (no filter). */
#define XNET_INTERFACE_FLAG_MULTICAST                (0x8000U) /*!< @brief Interface supports multicast traffic. */

/*!
 * @brief
 *  Get the flags for a given interface.
 * @param[in]
 *  ifName Name of the interface.
 * @param[out]
 *  flags The flags value retrieved. This is a bitmask of the
 *  @ref XNET_INTERFACE_FLAG_UP "XNET_INTERFACE_FLAG_*" constants shown below:
 *  @li XNET_INTERFACE_FLAG_UP
 *  @li XNET_INTERFACE_FLAG_BROADCAST
 *  @li XNET_INTERFACE_FLAG_DEBUG
 *  @li XNET_INTERFACE_FLAG_LOOPBACK
 *  @li XNET_INTERFACE_FLAG_POINTOPOINT
 *  @li XNET_INTERFACE_FLAG_RUNNING
 *  @li XNET_INTERFACE_FLAG_NOARP
 *  @li XNET_INTERFACE_FLAG_PROMISC
 *  @li XNET_INTERFACE_FLAG_ALLMULTI
 *  @li XNET_INTERFACE_FLAG_MULTICAST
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
 * @param[in]
 *  flags The flags value retrieved. This is a bitmask of the
 *  @ref XNET_INTERFACE_FLAG_UP "XNET_INTERFACE_FLAG_*" constants shown below:
 *  @li XNET_INTERFACE_FLAG_UP
 *  @li XNET_INTERFACE_FLAG_DEBUG
 *  @li XNET_INTERFACE_FLAG_PROMISC
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM Insufficient memory to complete the operation.
 *  - @e ENOENT Interface no longer available.
 * @par Description
 *  Change the interface flags.\n
 *  Un-setting the @e XNET_INTERFACE_FLAG_UP flag means that all routes using
 *  this interface are automatically deleted, as the interface is pulled down.
 * @sa
 *  XNetIfName, xnet_if_set_flags
 */
int32_t xnet_if_set_flags(
    const XNetIfName                      ifName,
    const uint32_t                        flags);

/*! @} */

/* Management of interface statistics */

/*!
 * @addtogroup  NETWORK_IF_STAT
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
 * @addtogroup  NETWORK_HW_ADDR_CACHE
 * @brief
 *      Function to manage IP addresses of an interfaces.
 * @{
 */


#define XNET_HW_ADDR_CACHE_ARP               (0x00000001U) /*!< @brief For ARP cache. (IPv4 address) */
#define XNET_HW_ADDR_CACHE_NDP               (0x00000002U) /*!< @brief For NDP cache. (IPv6 address) */

/*!
 * @brief
 *  Retrieve the hardware address (such as the MAC address) that matches an IP
 *  address.
 * @param[in]
 *  ipAddress IP address of the host to look up.
 * @param[out]
 *  hwAddress Hardware address associated to the given IP address. See also:
 *  @ref NETWORK_GENERAL_HW_ADDRESS.
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM Insufficient memory to complete the operation.
 *  - @e ETIMEOUT Entry not found in the cache and no reply to the "who has"
 *  request received.
 * @par Description
 *  Look up the hardware address in the address cache. If no entry is found,
 *  initiate a request to find the address on the network.\n
 *  If the request fails, return @e -1 and the @e errno to @e ETIMEOUT.
 * @sa
 *  xnet_hw_addr_flush
 */
int32_t xnet_hw_addr_lookup(
    const struct sockaddr_storage * const ipAddress,
    XNetHWAddress                 * const hwAddress);

#if 0 /* SMA KEEP FOR LATER */
int32_t xnet_hw_addr_add_entry(
    const struct sockaddr_storage * const ipAddress,
    const struct sockaddr_storage * const hwAddress);

int32_t xnet_hw_addr_delete_entry(
    const struct sockaddr_storage  * const ipAddress);
#endif  /* SMA KEEP FOR LATER */

/*!
 * @brief
 *  Clear the appriopriate cache, according to the parameter.
 *  This is a privileged operation.
 * @param[in]
 *  hwAddressCache Bitfield where one or more of the
 *  @e XNET_HW_ADDR_CACHE_ARP or @e XNET_HW_ADDR_CACHE_NDP constants is
 *  set.
 * @return
 *  void
 * @sa
 *  xnet_hw_addr_lookup, XNET_HW_ADDR_CACHE_ARP, XNET_HW_ADDR_CACHE_NDP
 */
void xnet_hw_addr_flush(const uint32_t hwAddressCache);

#if 0 /* SMA KEEP FOR LATER */
typedef struct
{
    struct sockaddr_storage *ipAddress; /*!< @brief IP (v4 or v6) address. */
    struct sockaddr_storage *hwAddress; /*!< @brief Hardware address (MAC). */
} XNetAddressEntry;

/*!
 * @brief
 *  Return the contents of the address cache.
 * @param[in]
 *  addressProtocol One of the @e XNET_ADDRESS_PROTOCOL_ARP or
 *  @e XNET_ADDRESS_PROTOCOL_NDP
 * @param[out]
 *  cacheEntries Pointer to array of @e XNetAddressEntry structures which, the
 *  function will fill with the address entries.
 * @param[in]
 *  numEntries Number of elements allocated in the array @p cacheEntries.
 * @param[out]
 *  numEntriesReturned Number of members in the @p cacheEntries array that have
 *  been filled in, or the number of cache entries that exists if the greater
 *  than @p numEntries.
 *  The client may call the function again with a greater allocated array
 *  for @p cacheEntries.
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM Insufficient memory to complete the operation.
 *  - @e ETIMEOUT Entry not found in the cache and no reply to the "who has"
 *  request received.
 * @par Description
 *  The implementation shall complete the @p cacheEntries array as far as space
 *  allows, and set the @p numEntriesReturned field to the number of entries
 *  completed.\n
 *  If the cache entries list is too large to fit the allocated array, the
 *  function shall return -1 and set @e errno to @e EOVERFLOW. In this case,
 *  the implementation completes all the entries in the @p cacheEntries array
 *  and shall set the @p numEntriesReturned to the number of entries available
 *  from the implementation (this number being greater then @p numEntries). The
 *  client may call this function again having allocated a larger array for
 *  @p cacheEntries.
 * @sa
 *  xnet_hw_addr_flush, xnet_hw_addr_lookup
 */
int32_t xnet_hw_addr_get_cache_entries(
    const uint32_t                      addressProtocol, 
    XNetAddressEntry            * const cacheEntries,
    const uint32_t                      numEntries,
    uint32_t                    * const numEntriesReturned);
#endif  /* SMA KEEP FOR LATER */

/*! @} */

/* Physical Media settings */

/*!
 * @addtogroup  NETWORK_PHYSICAL_MEDIA_SETTINGS
 * @brief
 *      Function to manage physical media settings.
 * @{
 */

/*!
 * @addtogroup  NETWORK_PHYSICAL_MEDIA_SPEED
 * @brief
 *  Contants to describe the speed of the media.
 * @sa
 *  xnet_media_get_physical_status, xnet_media_get_supported_physical_settings,
 *  xnet_media_set_physical_settings, XNetPhysicalMediaSettings
 * @{
 */
#define XNET_MEDIA_SPEED_UNDEFINED                   (0x00000000U)
#define XNET_MEDIA_SPEED_ETHERNET_10BASE_T           (0x00000001U) /*!< @brief The physical Ethernet media is 10baseT. */
#define XNET_MEDIA_SPEED_ETHERNET_100BASE_TX         (0x00000002U) /*!< @brief The physical Ethernet media is 100baseTX. */
#define XNET_MEDIA_SPEED_ETHERNET_1000BASE_TX        (0x00000004U) /*!< @brief The physical Ethernet media is 1000baseTX. */
#define XNET_MEDIA_SPEED_ETHERNET_AUTO               (0x00000008U) /*!< @brief The physical Ethernet media is AUTO . */

#define XNET_MEDIA_SPEED_ETHERNET_1000BASE_T    XNET_MEDIA_SPEED_ETHERNET_1000BASE_TX
 
/*! @} */

/*!
 * @addtogroup  NETWORK_PHYSICAL_MEDIA_DUPLEX
 * @brief
 *  Contants to describe the duplex of the media.
 * @sa
 *  xnet_media_get_physical_status, xnet_media_get_supported_physical_settings,
 *  xnet_media_set_physical_settings, XNetPhysicalMediaSettings
 * @{
 */
#define XNET_MEDIA_DUPLEX_UNDEFINED      (0x00000000U) 
#define XNET_MEDIA_DUPLEX_HALF           (0x00000001U) /*!< @brief The physical media is in halt duplex. */
#define XNET_MEDIA_DUPLEX_FULL           (0x00000002U) /*!< @brief The physical media is in full duplex. */
#define XNET_MEDIA_DUPLEX_AUTO           (0x00000004U)
 
/*! @} */

/*!
 * @addtogroup  NETWORK_PHYSICAL_MEDIA_CARRIER
 * @brief
 *  Contants to describe the carrier of the media.
 * @sa
 *  xnet_media_get_physical_status
 * @{
 */

#define XNET_MEDIA_CARRIER_DETECTED           (0x00000001U) /*!< @brief The carrier is detected. */
#define XNET_MEDIA_CARRIER_OFF                (0x00000002U) /*!< @brief There is no carrier. */

/*! @} */

/*!
 * @brief
 *  The structure defines the settings of the physical media of an interface.
 *  @li @e speed The speed of the physical media. One of the @ref XNET_MEDIA_SPEED_ETHERNET_10BASE_T
 * "XNET_MEDIA_SPEED_*" constants defined in @ref NETWORK_PHYSICAL_MEDIA_SPEED.
 *  @li @e duplex The physical media may be half or full duplex. One of the
 *  @ref XNET_MEDIA_DUPLEX_HALF "XNET_MEDIA_DUPLEX_*" constants defined in
 *  @ref NETWORK_PHYSICAL_MEDIA_DUPLEX.
 *
 * @sa 
 *  xnet_media_get_physical_status, xnet_media_get_supported_physical_settings,
 *  xnet_media_set_physical_settings
 */
typedef struct
{
    uint32_t speed;
    uint32_t duplex;
} XNetPhysicalMediaSettings;

/*!
 * @brief
 *  Get the physical media status of an interface.
 * @param[in]
 *  ifName The name of the interface.
 * @param[out]
 *  settings The physical media settings.
 * @param[out]
 *  carrier The carrier status of the physical media.
 *  One of the @ref XNET_MEDIA_CARRIER_DETECTED "XNET_MEDIA_CARRIER_*" constants defined in
 *  @ref NETWORK_PHYSICAL_MEDIA_CARRIER.
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM Insufficient memory to complete the operation.
 *  - @e ENOENT The interface is no longer available. This may occur if an
 *  interface relates to hardware which is removalble or of the interface name
 *  is no logner valid.
 * @sa
 *  xnet_media_get_supported_physical_settings,
 *  xnet_media_set_physical_settings, XNetPhysicalMediaSettings
 */
int32_t xnet_media_get_physical_status(
    const XNetIfName                      ifName, 
    XNetPhysicalMediaSettings     * const settings,
    uint32_t                      * const carrier);

/*!
 * @brief
 *  Get the supported physical media settings of an interface.
 * @param[in]
 *  ifName The name of the interface.
 * @param[out]
 *  settings The pointer to an array of supported physical media settings.
 * @param[in]
 *  numSettings The number of entries in the settings aray provided by the
 *  client.
 * @param[out]
 *  numSettingsReturned The pointer to the number of entries in the @p settings
 *  array that the API library has filled, or the actual number of entries that
 *  exist if this is greater than @p numSettings.
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM Insufficient memory to complete the operation.
 *  - @e EOVERFLOW The result has overflowed. This will typically be due to the
 *  array being too small to fit all the information into.
 *  - @e ENOENT The interface is no longer available. This may occur if an
 *  interface relates to hardware which is removalble or of the interface name
 *  is no logner valid.
 * @par Description
 *  The implementation shall complete the array as far as space allows, and set
 *  the @p numSettingsReturned field to the number of entries completed.\n
 * If the list of supported settings is too large to fit the allocated array,
 * the function shall return -1 and set @e errno to @e EOVERFLOW. In this case,
 * the implemetation shall complete all the entries in the @p settings array
 * and set the @p numSettingsReturned field to the number of available entries
 * from the implementation (this number being greater than @p numsettings).
 * The client may call this function again having allocated a larger array for
 * @p settings.
 * @sa
 *  xnet_media_get_physical_status, xnet_media_set_physical_settings, XNetPhysicalMediaSettings
 */
int32_t xnet_media_get_supported_physical_settings(
    const XNetIfName                            ifName, 
    XNetPhysicalMediaSettings           * const settings,
    const uint32_t                              numSettings,
    uint32_t                            * const numSettingsReturned);

/*!
 * @brief
 *  Set the physical media status of an interface.
 * @param[in]
 *  ifName The name of the interface.
 * @param[in]
 *  settings The physical media settings to apply.
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM Insufficient memory to complete the operation.
 *  - @e ENOENT The interface is no longer available. This may occur if an
 *  interface relates to hardware which is removalble or of the interface name
 *  is no logner valid.
 * @sa
 *  xnet_media_get_supported_physical_settings, xnet_media_get_physical_status,
 *  XNetPhysicalMediaSettings
 */
int32_t xnet_media_set_physical_settings(
    const XNetIfName                            ifName, 
    const XNetPhysicalMediaSettings     * const settings);


/** @} 
 * End of group belonging
 */

/*!
 * @brief
 *  Entry which, describes a route:
 *  @li @e flags allows to know which fields are filled in. The flags are
 *  defined in @ref XNET_ROUTE_FLAG_*.
 *  @li @e source is an IP address which, is the source of the route.
 *  @li @e destination is an IP address which, is the destination of the route.
 *  @li @e netmask is the bit mask which, is used to get the network address.
 *  @li @e gateway is the address of the router which, is the next hop.
 *  @li @e interface is the output interface.
 *  @li @e MTU is the Maximum Transmit Unit of the route, that's to say the
 *  maximum size of the whole IP packet to be received by the destination
 *  without fragmentation.
 *  @li @e initialRTT is the Initial Round Time Trip (time to go and back).
 *  @li @e type is the type of the route: prohibit, blackhole, broadcast,
 *  multicast or unreachable. One of the @ref XNET_ROUTE_TYPE_PROHIBIT "XNET_ROUTE_TYPE_*" constants defined
 *  in @ref NETWORK_ROUTE_TYPE.
 *
 * @sa
 *  xnet_route_add_entry_ex, xnet_route_del_entry_ex, xnet_route_get_table_entries_ex
 */
typedef struct
{
    uint32_t                   flags;
    struct sockaddr_storage    source;
    struct sockaddr_storage    destination;
    struct sockaddr_storage    netmask;
    struct sockaddr_storage    gateway;
    XNetIfName                 interface;
    uint32_t                   MTU;
    uint32_t                   initialRTT;
    uint32_t                   type;
} XNetRouteEntryEx;

/* Just to provide some identity for this header file, added the version below.
 * The version below does not correspond to the version of Network Helper ICD. */
/* @Version: 1.3 Date: 01/June/2011                    */
/*************************************************************************************************************************/
/*                                      New API's proposed for IPV6 Support                                                         */
/*************************************************************************************************************************/

/*************************************************************************************************************************/
/*                                      General API's                                                                                           */
/*************************************************************************************************************************/
/**
*  @brief Initialiases the Network Helper library
*  The priority would be used for the network helper event thread.
*  @param[in] priority the priority to be used by the network helper to create network helper thread
*  @return On success returns 0, else returns -1 with errno set to ENOMEM.
*/
int32_t xnet_initialise_ex(const int priority);

/**
    @brief flag to indicate if ipv6 support is avaiable on the platform or not.
*/
#define XNET_FEATURE_IPV6_SUPPORT                      (0x00000001U)

/**
    @brief flag to indicate if autoconfiguration is supported on the platform.
*/
#define XNET_FEATURE_AUTOCONF_SUPPORT            (0x00000002U)

/**
    @brief flag to indicate if DNS entries are configured (if available in RA) during stateless address autoconfiguration.
    Have to check if this is really needed.
*/
#define XNET_FEATURE_AUTOCONF_RA_DNS_PROCESSED           (0x00000004U)

/**
    @brief flag to indicate that the library supports the extended route table functions:
        int32_t xnet_route_add_entry_ex();
        int32_t xnet_route_del_entry_ex();
        int32_t xnet_route_get_table_entries_ex();
*/
#define XNET_FEATURE_EXTENDED_ROUTING_FUNCTIONS               (0x00000008U)

#define XNET_FEATURE_AUTOCONF_RA_DNS_PROCESSED_EX             (0x00000010U)

/**
*  @brief Returns the supported features of the api library.
*  @param[out] features - One or more of the XNET_FEATURE_* constants.
*  @return none
*/
void xnet_get_features(uint32_t * const features);

/*************************************************************************************************************************/
/*                                      Auto configuration API's                                                                            */
/*************************************************************************************************************************/
/**
    @brief flag to indicate privacy extensions to be used while autoconfiguration.
*/
#define XNET_AUTOCONF_FLAG_PRIVACY_EXTENSION            (0x00000001U)

/**
    @brief When this flag is set, the implementation will not parse the prefix info, it will only configure the default gateway.
*/
#define XNET_AUTOCONF_FLAG_IGNORE_PREFIX				(0x00000002U)

/**
*  @brief Enable autoconfiguration on a particular interface.
*  @param[in] ifName - Interface Name.
*  @param[in] flags - One or more of XNET_AUTOCONF_FLAG_* flags.
*  @return On success returns 0, else returns -1 with errno set to one of ENOMEM/ENODEV.
*/
int32_t xnet_autoconf_enable(const XNetIfName ifName,const uint32_t flags);

/**
*  @brief Disable autoconfiguration on a particular interface.
*  @param[in] ifName - Interface Name.
*  @return On success returns 0, else returns -1 with errno set to one of ENOMEM/ENODEV.
*/
int32_t xnet_autoconf_disable(const XNetIfName ifName);

/**
    @brief flags to indicate autoconfiguration status.
*/
#define XNET_AUTOCONF_STATUS_ENABLED             (0x00000001U)
#define XNET_AUTOCONF_STATUS_DISABLED            (0x00000002U)

/* To maintain backward compatibility */
#define XNET_AUTOCONF_STATUS_ENABLE             (XNET_AUTOCONF_STATUS_ENABLED)
#define XNET_AUTOCONF_STATUS_DISABLE            (XNET_AUTOCONF_STATUS_DISABLED)

/**
*  @brief Retrieve the autoconfiguration status on a particular interface.
*  @param[in] ifName - Interface Name.
*  @param[out] status - One or more of XNET_AUTOCONF_STATUS_* flags.
*  @return On success returns 0, else returns -1 with errno set to one of ENOMEM/ENODEV.
*/
int32_t xnet_autoconf_get_status(const XNetIfName ifName, int32_t * const status);

/*************************************************************************************************************************/
/*                                    Router Solicitation api's                                                                               */
/*************************************************************************************************************************/
/**
*  @brief Initiate Router Solicitation on an interface.
*  @pre-requisites - This api should be called only when autoconf is enabled on a interface.
*  @param[in] ifName - Interface Name.
*  @return On success returns 0, else returns -1 with errno set to one of ENOMEM/ENODEV.
*/
int32_t xnet_autoconf_send_router_solicitation(const XNetIfName ifName);

/*************************************************************************************************************************/
/*                                    Event Management api's                                                                             */
/*************************************************************************************************************************/
/**
    @brief event to notify that a new route has been added in the system.
*/
#define XNET_EVENT_ROUTE_ADDED      (0x00000001U)

/**
    @brief event to notify that a new route has been deleted from the system.
*/
#define XNET_EVENT_ROUTE_DELETED    (0x00000002U)

/**
    @brief event to notify that a new address has been added to an interface.
*/
#define XNET_EVENT_IPADDRESS_ADDED    (0x00000004U)

/**
    @brief event to notify that an interface address is deleted.
*/
#define XNET_EVENT_IPADDRESS_DELETED  (0x00000008U)

/**
    @brief event to notify that an interface parameters are modified.
*/
#define XNET_EVENT_IPADDRESS_PARAMS_MODIFIED    (0x00000010U)

/**
    @brief event to notify that mtu of an interface is modified.
*/
#define XNET_EVENT_MTU_MODIFIED         (0x00000020U)

/**
    @brief event to notify that DNS entries are updated.
*/
#define XNET_EVENT_DNS_UPDATED               (0x00000040U)

/**
    @brief An autoconf DNS server change notification has been received, 
	after the autoconf feature of the API library is enabled. 
	The list of DNS servers held by the implementation is not altered by this notification.
*/
#define XNET_EVENT_AUTOCONF_DNS_RECEIVED	(0x00000080U) 

#define XNET_EVENT_AUTOCONF_DNS_RECEIVED_EX	(0x00000100U) 

/* DNS Entry Lifetime */
#define XNET_DNS_RA_LIFETIME_INFINITE                    (0xFFFFFFFFU)
#define XNET_DNS_RA_LIFETIME_DEAD                        (0x0)

/**
    @brief Route Event data
*/
typedef struct
{
   XNetRouteEntryEx routeEntry;
}XNetRouteEntryEvent;

/**
    @brief IP Address Event data
*/
typedef struct
{
    XNetIfName      ifName;
    XNetIpAddress   ipAddress;
}XNetIPAddressEvent;

/**
    @brief MTU Event data
*/
typedef struct
{
    XNetIfName ifName;
    uint32_t   mtu;
}XNetIfMTUEvent;

/**
    @brief DNS Event data
*/
typedef struct
{
   struct sockaddr_storage address;
}XNetDNSEvent;

/**
    @brief Extended DNS Event data
*/
typedef struct
{
  uint8_t  dnsEntryCount;
    struct
    {
      struct sockaddr_storage address;
      uint32_t                lifetime;
    } DNSEntry[3];
} XNetDNSEventEx;


/**
    @brief Network event data
*/
typedef struct{
    uint32_t event; /* One of XNET_EVENT_* constants */
    union
    {
        XNetIPAddressEvent    ipEvent;       /* Event data to be used when event is XNET_EVENT_IPADDRESS_ADDED/DELETED/PARAMS_MODIFIED */
        XNetRouteEntryEvent   routeEvent;  /* Event data to be used when event is XNET_EVENT_ROUTE_ADDED/DELETED */
        XNetIfMTUEvent        mtuEvent;       /* Event data to be used when event is XNET_EVENT_MTU_MODIFIED */
        XNetDNSEvent          dnsEvent;       /* Event data to be used when event is XNET_EVENT_DNS_UPDATED */
        XNetDNSEventEx          dnsEventEx;       /* Event data to be used when event is XNET_EVENT_DNS_UPDATED_EX */
        uint8_t               reserved[600];        /* Reserved field */
    }eventInfo;
} XNetEvent;

/**
*   @brief Open the event queue and return a file descriptor to the client
*   The file descriptor can be used by the client to poll for events from this API library.
*   @param[in] queueLength - Length of the internal event queue (i.e., number of events which will be held in the queue). 
*   @return file descriptor of the event queue on success and -1 on failure with errno set to ENOMEM.
*/
int xnet_open_event_queue(const uint8_t queueLength);

/**
*   @brief Close the event queue previously opened using xnet_open_event_queue
*   The file descriptor previously opened by the client is closed. All event subscriptions are cancelled and
*   any pending events are cleared.
*   @param[in] fd - file descriptor of the event queue.
*   @return void
*
*/
void xnet_close_event_queue(const int fd);

/**
*   @brief Retrieve the supported events from the library.
*   @param[out] eventMask - A bitmask of events which are supported. Zero or more of the XNET_EVENT_* constants.
*   @return void
*/
void xnet_get_supported_events(uint32_t * const eventMask);

/**
*   @brief Subscribe to the events that the network helper library can report to the client.
*   This client is reported of the events which it subscribes to using this function.
*   @param[in] fd - file descriptor of the event queue.
*   @param[in] eventMask - A bitmask of events to be subscribed for. Zero or more of the XNET_EVENT_* constants.
*   @return On success returns 0, else returns -1 with errno set to ENOMEM.
*/
int32_t xnet_subscribe_events(const int fd, const uint32_t eventMask);

/**
*   @brief Retrieves an event from the event queue
*   Prerequisites:
*       -   The event queue is open
*       -   The client has polled the event queue file descriptor and detected an event
*   @param[in] fd - file descriptor of the event queue
*   @param[out] event - Pointer to a structure XNetEvent containing the event generated by the network helper library
*   @return On success returns 0, else returns -1 with errno set to EOVERFLOW.
*/
int32_t xnet_get_event(const int fd, XNetEvent * const event);


/*************** Event Management api's *************************/
#define XNET_ROUTE_FLAG_SOURCE         (0x00000080U) /*!< @brief Source address to be used */



/*!
 * @brief  *  Add a new route to the routing table. This is a privileged operation.
 * @param[in] routeEntryEx the route to added.
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM Insufficient memory to complete the operation
 *  - @e ENOENT The supplied address could not be resolved
 *  - @e EEXIST The route already defined in the underlying operating system
 * @par Description.
 *  To define a route towards a host, the client needs to give at least the
 *  host address and the gateway address.\n
 *  To define a route towards a network, the client needs togive at least the
 *  network address, the netmask and the gateway address.\n
 *  If the interface for the route is not supplied, the implementation shall
 *  determine the interface based on the target address and existing routes,
 *  as best it can. If the implementation is unable to determine the interface,
 *  it should return -1, setting @e errno to @e ENODEV.\n
 *  If the route already exists (same destination, same netmask, same gateway),
 *  the call shall return -1, setting @e errno to @e EEXIST.
 *
 * @sa
 *  XNetRouteEntryEx, xnet_route_del_entry_ex, xnet_route_get_table_entries_ex
 */
int32_t xnet_route_add_entry_ex(const XNetRouteEntryEx * const routeEntry );

/*! @brief  Delete an existing route. This is a privileged operation.
 * @param[in]
 *  routeEntryEx -the route to deleted.
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOENT The supplied address could not be resolved
 * @par Description
 *  To delete a route towards a host, the client needs to give at least the
 *  host and the gateway address.\n
 *  To delete a route towards a network, the client needs to give at least the
 *  network address, the netmask and the gateway address.\n
 *  If the route is not found in the underlying operating system, it should
 *  return -1 and set @e errno to @e ENODEV.
 * @sa
 *  XNetRouteEntryEx, xnet_route_add_entry_ex, xnet_route_get_table_entries_ex
 */
int32_t xnet_route_del_entry_ex(const XNetRouteEntryEx * const routeEntry );

/*!
 * @brief Return the contents of the routing table. This is a privileged operation.
 * @param[out]
 *  tabEntries Pointer to array of @e XNetRouteEntryEx structures which the
 *  function will fill with the routing table entries.
 * @param[in]
 *  numEntries Number of array entries allocated in @p tabEntries
 * @param[out]
 *  numEntriesReturned Number of members in the @p tabEntries array that have
 *  been filled in, or the number of table entries that exist if this greater
 *  than @p numEntries.
 * @param[in]
 *  tabFilter Optional route filtering flags. This bitfiled is composed by zero
 *  or more @ref XNET_FILTER_IPV4 "XNET_FILTER_*" contants defined in @ref NETWORK_GENERAL_FILTER.
 *  Following the use of contants, some entries are not listed in @p tabEntries.
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM    Insufficient memory to complete the operation.
 *  - @e EOVERFLOW Array too small to contain all the table information.
 * @par Description
 *  The entries are stored in the array according to the routing resolution
 *  order (that is, according to the addition of the routes).\n
 *  The implementation shall complete the @p tabEntries array as far as space
 *  allows, and the @p numEntriesReturned field to the number of entries
 *  completed.\n
 *  If the routes list is too large to fil the allocated array, the function
 *  shall return -1 and set @e errno to @e EOVERFLOW. In this case, the
 *  implementation completes all the entries in the @p tabEntries array and
 *  shall set the @p numEntriesReturned to number of available entries from the
 *  implemetation (this number being greater than @p numEntries ). The client
 *  may call this function again having allocated a larger array for
 *  @p tabEntries.
 *
 * @sa
 *  XNetRouteEntryEx, xnet_route_add_entry_ex, xnet_route_del_entry_ex
 */
int32_t xnet_route_get_table_entries_ex(XNetRouteEntryEx * const tabEntries, const uint32_t numEntries,
                                                                uint32_t * const numEntriesReturned,
                                                                const uint32_t tabFilter);



/** @} 
 * End of group belonging
 */
#endif /* _NDS_XNET_H_ */
