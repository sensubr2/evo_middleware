/*
Copyright ((c)) NDS Limited 2005-2021

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source
Specification file in XML format.
*/
/*
FOS Helper Issue 15
*/

/*
FOS header file for the network configuration helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_OSI_XNET_H__
#define __NDS_OSI_XNET_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <net/if.h>
#include <limits.h>

/* Definitions and types. */
/* Hardware Address Types definitions. */
#define XNET_HW_ADDR_TYPE_ETHERNET    (1U)

/* Hardware Address Types definitions. */
#define XNET_FILTER_IPV4                 (0x00000001U)
#define XNET_FILTER_IPV6                 (0x00000002U)
#define XNET_FILTER_REACHABLE_ENTRIES    (0x00000004U)

/* XNetRouteEntry Flags Definitions definitions. */
#define XNET_ROUTE_FLAG_NET          (0x00000001U)
#define XNET_ROUTE_FLAG_HOST         (0x00000002U)
#define XNET_ROUTE_FLAG_GATEWAY      (0x00000004U)
#define XNET_ROUTE_FLAG_INTERFACE    (0x00000010U)
#define XNET_ROUTE_FLAG_MTU          (0x00000020U)
#define XNET_ROUTE_FLAG_IRTT         (0x00000040U)
#define XNET_ROUTE_FLAG_SOURCE       (0x00000080U)

/* XNetRouteEntry Type Definitions definitions. */
#define XNET_ROUTE_TYPE_PROHIBIT     (0x00000001U)
#define XNET_ROUTE_TYPE_BLACKHOLE    (0x00000002U)
#define XNET_ROUTE_TYPE_BROADCAST    (0x00000004U)
#define XNET_ROUTE_TYPE_MULTICAST    (0x00000008U)
#define XNET_ROUTE_TYPE_UNREACH      (0x00000010U)

/* XNetIpAddress Flags Definitions definitions. */
#define XNET_IP_ADDRESS_FLAG_STATE          (0x00000001U)
#define XNET_IP_ADDRESS_FLAG_DESTINATION    (0x00000002U)
#define XNET_IP_ADDRESS_FLAG_BROADCAST      (0x00000004U)
#define XNET_IP_ADDRESS_FLAG_LIFETIMES      (0x00000008U)

/* XNetIpAddress State Definitions definitions. */
#define XNET_IP_ADDRESS_STATE_NORMAL        (0U)
#define XNET_IP_ADDRESS_STATE_TENTATIVE     (1U)
#define XNET_IP_ADDRESS_STATE_DUPLICATED    (2U)
#define XNET_IP_ADDRESS_STATE_DEPRECATED    (3U)

/* Interface Flags definitions. */
#define XNET_INTERFACE_FLAG_UP             (0x0001U)
#define XNET_INTERFACE_FLAG_BROADCAST      (0x0002U)
#define XNET_INTERFACE_FLAG_DEBUG          (0x0004U)
#define XNET_INTERFACE_FLAG_LOOPBACK       (0x0008U)
#define XNET_INTERFACE_FLAG_POINTOPOINT    (0x0010U)
#define XNET_INTERFACE_FLAG_RUNNING        (0x0040U)
#define XNET_INTERFACE_FLAG_NOARP          (0x0080U)
#define XNET_INTERFACE_FLAG_PROMISC        (0x0100U)
#define XNET_INTERFACE_FLAG_ALLMULTI       (0x0200U)
#define XNET_INTERFACE_FLAG_MULTICAST      (0x8000U)

/* Statistics Types definitions. */
#define XNET_IF_STATISTICS_TYPE_TX_RX_STATS    (0x00000001U)

/* XNetPhysicalMediaSettings Speed Definitions definitions. */
#define XNET_MEDIA_SPEED_UNDEFINED               (0x00000000U)
#define XNET_MEDIA_SPEED_ETHERNET_10BASE_T       (0x00000001U)
#define XNET_MEDIA_SPEED_ETHERNET_100BASE_TX     (0x00000002U)
#define XNET_MEDIA_SPEED_ETHERNET_1000BASE_TX    (0x00000004U)
#define XNET_MEDIA_SPEED_ETHERNET_AUTO           (0x00000008U)
/* Obsolete:
	The following definition for XNET_MEDIA_SPEED_ETHERNET_1000BASE_T is obsolete
	as of Issue 3.
	The definition may be removed in a future version 
	of the specification and from this header file.
*/
#define XNET_MEDIA_SPEED_ETHERNET_1000BASE_T     (0x00000004U)

/* XNetPhysicalMediaSettings Duplex Definitions definitions. */
#define XNET_MEDIA_DUPLEX_UNDEFINED    (0x00000000U)
#define XNET_MEDIA_DUPLEX_HALF         (0x00000001U)
#define XNET_MEDIA_DUPLEX_FULL         (0x00000002U)
#define XNET_MEDIA_DUPLEX_AUTO         (0x00000004U)

/* Carrier Definitions definitions. */
#define XNET_MEDIA_CARRIER_DETECTED    (1U)
#define XNET_MEDIA_CARRIER_OFF         (2U)

/* Events definitions. */
#define XNET_EVENT_ROUTE_ADDED                  (0x00000001U)
#define XNET_EVENT_ROUTE_DELETED                (0x00000002U)
#define XNET_EVENT_IPADDRESS_ADDED              (0x00000004U)
#define XNET_EVENT_IPADDRESS_DELETED            (0x00000008U)
#define XNET_EVENT_IPADDRESS_PARAMS_MODIFIED    (0x00000010U)
#define XNET_EVENT_MTU_MODIFIED                 (0x00000020U)
#define XNET_EVENT_DNS_UPDATED                  (0x00000040U)
#define XNET_EVENT_AUTOCONF_DNS_RECEIVED        (0x00000080U)
#define XNET_EVENT_AUTOCONF_DNS_RECEIVED_EX     (0x00000100U)

/* DNS Entry Lifetime definitions. */
#define XNET_DNS_RA_LIFETIME_INFINITE    (0xFFFFFFFFU)
#define XNET_DNS_RA_LIFETIME_DEAD        (0x0U)

typedef char XNetIfName[IF_NAMESIZE];

/* XNetHWAddress structure */
typedef struct XNetHWAddress_cdi
{
    uint32_t  addressType;
    union
    {
        uint8_t  ethernet[6];
    } address;
} XNetHWAddress;

/* XNetRouteEntry structure */
typedef struct XNetRouteEntry_cdi
{
    uint32_t    flags;
    struct sockaddr_storage  destination;
    struct sockaddr_storage  netmask;
    struct sockaddr_storage  gateway;
    XNetIfName  interface;
    uint32_t    MTU;
    uint32_t    initialRTT;
    uint32_t    type;
} XNetRouteEntry;

/* XNetIpAddress structure */
typedef struct XNetIpAddress_cdi
{
    struct sockaddr_storage  address;
    union
    {
        struct sockaddr_storage  broadcast;
        struct sockaddr_storage  destination;
    } associatedAddress;
    uint32_t  prefixLength;
    uint32_t  flags;
    uint32_t  state;
    struct
    {
        uint32_t  preferred;
        uint32_t  valid;
    } lifetimes;
} XNetIpAddress;

/* XNetPhysicalMediaSettings structure */
typedef struct XNetPhysicalMediaSettings_cdi
{
    uint32_t  speed;
    uint32_t  duplex;
} XNetPhysicalMediaSettings;

/* XNetRouteEntryEx structure */
typedef struct XNetRouteEntryEx_cdi
{
    uint32_t    flags;
    struct sockaddr_storage  source;
    struct sockaddr_storage  destination;
    struct sockaddr_storage  netmask;
    struct sockaddr_storage  gateway;
    XNetIfName  interface;
    uint32_t    MTU;
    uint32_t    initialRTT;
    uint32_t    type;
} XNetRouteEntryEx;

/* XNetRouteEntryEvent structure */
typedef struct XNetRouteEntryEvent_cdi
{
    XNetRouteEntryEx  routeEntry;
} XNetRouteEntryEvent;

/* XNetIPAddressEvent structure */
typedef struct XNetIPAddressEvent_cdi
{
    XNetIfName     ifName;
    XNetIpAddress  ipAddress;
} XNetIPAddressEvent;

/* XNetIfMTUEvent structure */
typedef struct XNetIfMTUEvent_cdi
{
    XNetIfName  ifName;
    uint32_t    mtu;
} XNetIfMTUEvent;

/* XNetDNSEvent structure */
typedef struct XNetDNSEvent_cdi
{
    struct sockaddr_storage  address;
} XNetDNSEvent;

/* XNetDNSEventEx structure */
typedef struct XNetDNSEventEx_cdi
{
    uint8_t  dnsEntryCount;
    struct
    {
        struct sockaddr_storage  address;
        uint32_t                 lifetime;
    } DNSEntry[3];
} XNetDNSEventEx;

/* XNetEvent structure */
typedef struct XNetEvent_cdi
{
    uint32_t  event;
    union
    {
        XNetIPAddressEvent   ipEvent;
        XNetRouteEntryEvent  routeEvent;
        XNetIfMTUEvent       mtuEvent;
        XNetDNSEvent         dnsEvent;
        XNetDNSEventEx       dnsEventEx;
        uint8_t              reserved[600];
    } eventInfo;
} XNetEvent;

int32_t xnet_initialise(void);

void xnet_terminate(void);

int32_t xnet_initialise_ex(const int priority);

/* Network Feature Definitions definitions. */
#define XNET_FEATURE_IPV6_SUPPORT                    (0x00000001U)
#define XNET_FEATURE_AUTOCONF_SUPPORT                (0x00000002U)
#define XNET_FEATURE_AUTOCONF_RA_DNS_PROCESSED       (0x00000004U)
#define XNET_FEATURE_EXTENDED_ROUTING_FUNCTIONS      (0x00000008U)
#define XNET_FEATURE_AUTOCONF_RA_DNS_PROCESSED_EX    (0x00000010U)
#define XNET_FEATURE_GET_STATISTICS_EX               (0x00000020U)

void xnet_get_features(uint32_t * const features);

typedef char XNetHostName[HOST_NAME_MAX];

int32_t xnet_dns_set_hostname(const XNetHostName hostName);

int32_t xnet_dns_set_servers(const struct sockaddr_storage * const addresses,
                             const uint8_t numAddresses);

int32_t xnet_dns_get_servers(struct sockaddr_storage * const addresses,
                             const uint8_t numAddresses,
                             uint8_t * const numAddressesReturned);

int32_t xnet_route_add_entry(const XNetRouteEntry * const routeEntry);

int32_t xnet_route_del_entry(const XNetRouteEntry * const routeEntry);

int32_t xnet_route_get_table_entries(XNetRouteEntry * const tabEntries,
                                     const uint32_t numEntries,
                                     uint32_t * const numEntriesReturned,
                                     const uint32_t tabFilter);

int32_t xnet_if_get_hw_address(const XNetIfName ifName,
                               XNetHWAddress * const hwAddress);

int32_t xnet_if_get_addresses(const XNetIfName ifName,
                              XNetIpAddress * const ifIpAddresses,
                              const uint32_t numAddresses,
                              uint32_t * const numAddressesReturned,
                              const uint32_t ifFilter);

int32_t xnet_if_add_address(const XNetIfName ifName,
                            const XNetIpAddress * const ifIpAddress);

int32_t xnet_if_del_address(const XNetIfName ifName,
                            const XNetIpAddress * const ifIpAddress);

int32_t xnet_if_get_MTU(const XNetIfName ifName,
                        uint32_t * const mtu);

int32_t xnet_if_set_MTU(const XNetIfName ifName,
                        const uint32_t mtu);

int32_t xnet_if_get_flags(const XNetIfName ifName,
                          uint32_t * const flags);

int32_t xnet_if_set_flags(const XNetIfName ifName,
                          const uint32_t flags);

/* XNetIfStatistics structure */
typedef struct XNetIfStatistics_cdi
{
    struct
    {
        uint32_t  bytes;
        uint32_t  packetsSent;
        uint32_t  packetErrors;
        uint32_t  packetsDropped;
        uint32_t  collisions;
    } tx;
    struct
    {
        uint32_t  bytes;
        uint32_t  packetsReceived;
        uint32_t  packetErrors;
        uint32_t  packetsDropped;
        uint32_t  multicast;
    } rx;
} XNetIfStatistics;

int32_t xnet_if_get_statistics(const XNetIfName ifName,
                               XNetIfStatistics * const stats);

int32_t xnet_if_reset_statistics(const XNetIfName ifName);

int32_t xnet_hw_addr_lookup(const struct sockaddr_storage * const ipAddress,
                            XNetHWAddress * const hwAddress);

/* Address Cache Definitions definitions. */
#define XNET_HW_ADDR_CACHE_ARP    (0x00000001U)
#define XNET_HW_ADDR_CACHE_NDP    (0x00000002U)

void xnet_hw_addr_flush(const uint32_t hwAddrCache);

int32_t xnet_media_get_physical_status(const XNetIfName ifName,
                                       XNetPhysicalMediaSettings * const settings,
                                       uint32_t * const carrier);

int32_t xnet_media_get_supported_physical_settings(const XNetIfName ifName,
                                                   XNetPhysicalMediaSettings * const settings,
                                                   const uint32_t numSettings,
                                                   uint32_t * const numSettingsReturned);

int32_t xnet_media_set_physical_settings(const XNetIfName ifName,
                                         const XNetPhysicalMediaSettings * const settings);

/* Note: function xnet_ipdatagram_tunnel_open() removed in issue 8 */

/* Note: function xnet_ipdatagram_tunnel_close() removed in issue 8 */

/* Note: function xnet_ipdatagram_tunnel_get_if() removed in issue 8 */

/* Note: function xnet_create_raw_socket() removed in issue 8 */

/* Note: function xnet_close_raw_socket() removed in issue 8 */

/* Auto-Configuration Flags definitions. */
#define XNET_AUTOCONF_FLAG_PRIVACY_EXTENSION    (0x00000001U)
#define XNET_AUTOCONF_FLAG_IGNORE_PREFIX        (0x00000002U)

int32_t xnet_autoconf_enable(const XNetIfName ifName,
                             const uint32_t flags);

int32_t xnet_autoconf_disable(const XNetIfName ifName);

/* Auto-Configuration Status Flags definitions. */
#define XNET_AUTOCONF_STATUS_ENABLED     (0x00000001)
#define XNET_AUTOCONF_STATUS_DISABLED    (0x00000002)
/* Obsolete:
	The following definitions for XNET_AUTOCONF_STATUS_* are obsolete
	as of Issue 8.
	The definitions may be removed in a future version 
	of the specification and from this header file.
*/
#define XNET_AUTOCONF_STATUS_ENABLE      (XNET_AUTOCONF_STATUS_ENABLED)
#define XNET_AUTOCONF_STATUS_DISABLE     (XNET_AUTOCONF_STATUS_DISABLED)

int32_t xnet_autoconf_get_status(const XNetIfName ifName,
                                 int32_t * const status);

int32_t xnet_autoconf_send_router_solicitation(const XNetIfName ifName);

int xnet_open_event_queue(const uint8_t queueLength);

void xnet_close_event_queue(const int fd);

void xnet_get_supported_events(uint32_t * const eventMask);

int32_t xnet_subscribe_events(const int fd,
                              const uint32_t eventMask);

int32_t xnet_get_event(const int fd,
                       XNetEvent * const event);

int32_t xnet_route_add_entry_ex(const XNetRouteEntryEx * const routeEntry);

int32_t xnet_route_del_entry_ex(const XNetRouteEntryEx * const routeEntry);

int32_t xnet_route_get_table_entries_ex(XNetRouteEntryEx * const tabEntries,
                                        const uint32_t numEntries,
                                        uint32_t * const numEntriesReturned,
                                        const uint32_t tabFilter);

void xnet_if_get_statistics_types(uint32_t * const statsTypes);

/* XNetIfPacketStatistics structure */
typedef struct XNetIfPacketStatistics_cdi
{
    struct
    {
        uint32_t  bytes;
        uint32_t  packetsSent;
        uint32_t  packetErrors;
        uint32_t  packetsDropped;
        uint32_t  collisions;
        uint32_t  overruns;
        uint32_t  carriers;
    } tx;
    struct
    {
        uint32_t  bytes;
        uint32_t  packetsReceived;
        uint32_t  packetErrors;
        uint32_t  packetsDropped;
        uint32_t  multicast;
        uint32_t  overruns;
        uint32_t  frames;
    } rx;
} XNetIfPacketStatistics;

/* XNetIfStatisticsEx structure */
typedef struct XNetIfStatisticsEx_cdi
{
    union
    {
        XNetIfPacketStatistics  ifStats;
        uint8_t                 reserved[256];
    } statsData;
} XNetIfStatisticsEx;

int32_t xnet_if_get_statistics_ex(const XNetIfName ifName,
                                  const uint32_t statsType,
                                  XNetIfStatisticsEx * const stats);

int32_t xnet_if_reset_statistics_ex(const XNetIfName ifName,
                                    const uint32_t statsType);

/* XNetDnsOptions structure */
typedef struct XNetDnsOptions_cdi
{
    uint32_t  timeout_is_set;
    uint32_t  timeout;
    uint32_t  attempts_is_set;
    uint32_t  attempts;
} XNetDnsOptions;

int32_t xnet_set_dns_options(const XNetDnsOptions dnsOptions);

#ifdef __cplusplus
};
#endif

#endif /* __NDS_OSI_XNET_H__ */
/* End of File. */
