#ifndef _NW_CONFIG_H_
#define _NW_CONFIG_H_

/**
 ******************************************************************
 *
 * @file nw_config.h
 *
 * Copyright (c) CISCO Video Technology 2016-2017
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * CISCO Video Technology and may not be used except in accordance
 * with the termsof the licence that you have entered into with CISCO
 * Video Technology. Use of this material without an express licence
 * from CISCO Video Technology shall be an infringement of copyright
 * and any other intellectual property rights that may be incorporated
 * with this material.
 *
 ******************************************************************
 */


#ifdef __cplusplus
extern "C" {
#endif


/**************************/
/*        Include         */
/**************************/

/* NCM headers */
#include <sys/socket.h>            /* struct sockaddr_storage */
#include <netinet/in.h>            /* struct sockaddr_in */
#include <arpa/inet.h>             /* inet_ntop */
#include <systemutil_handle.h>     /* SYSTEMUTIL_HDL_Handle_t */
#include <ncm.h>
#include <ncm_types.h>                     /* NCM_IF_Name_t, ...        */
#include <ncm_interface.h>
#include <nwc_log.h>
#include <ncm_ip.h>
#include <ncm_session.h>
#include <api_cmm.h>


#define NWC_STATUS_OK                        0
#define NWC_STATUS_ERROR                     1
#define NWC_STATUS_INVALID_PARAMETER         2
#define NWC_STATUS_NO_INTERFACE              3

/***************************************************************************
 *          Defines
 ***************************************************************************/
#define NETWORK_INVALID_IP_ADDRESS    0x0U /* Invalid IP-address when interface don't carry other address.*/
#define NETWORK_INVALID_NETWORK_MASK  0x0U /* Address MASK */
#define NETWORK_MAX_DNS_SERVERS     (3U) /* Max no of DNS servers supported by Core */
#define NETWORK_MAX_IP_ADDRESS    (10U) /* Max no of DNS servers supported by Core */

#define NETWORK_MAC_SIZE            (6U) /* Size of a MAC address */

#define NETWORK_FILTER_ALL_ENTRIES      (0x00000000U)      /*!< @brief Return all entries. */
#define NETWORK_FILTER_IPV4_ENTRIES     (0x00000001U)      /*!< @brief Return IPv4 entries. */
#define NETWORK_FILTER_IPV6_ENTRIES     (0x00000002U)      /*!< @brief Return IPv6 entries. */
#define NETWORK_FILTER_REACHABLES_ENTRIES     (0x00000004U)      /*!< @brief Return reachable entries. */
#define NETWORK_FILTER_DHCP_ENTRIES           (0x00000008U)      /*!< @brief Return DHCP entries. */
#define NETWORK_FILTER_AUTO_IP_ENTRIES        (0x00000010U)      /*!< @brief Return auto-IP or stateless autoconfig entries. */
#define NETWORK_FILTER_STATIC_ENTRIES         (0x00000020U)      /*!< @brief Return static entries. */
#define NETWORK_FILTER_PPP_ENTRIES            (0x00000040U)      /*!< @brief Return PPP entries. */

#define NETWORK_FILTER_GLOBAL_ENTRIES           (0x00000100U)
#define NETWORK_FILTER_LINKLOCAL_ENTRIES        (0x00000200U)
#define NETWORK_FILTER_LOOPBACK_ENTRIES         (0x00000400U)

#define NETWORK_FILTER_IPV6_GLOBAL_ENTRIES      (NETWORK_FILTER_GLOBAL_ENTRIES|NETWORK_FILTER_IPV6_ENTRIES)
#define NETWORK_FILTER_IPV6_LINKLOCAL_ENTRIES   (NETWORK_FILTER_LINKLOCAL_ENTRIES|NNETWORK_FILTER_IPV6_ENTRIES)
#define NETWORK_FILTER_IPV6_LOOPBACK_ENTRIES    (NETWORK_FILTER_LOOPBACK_ENTRIES|NETWORK_FILTER_IPV6_ENTRIES)
/**
 @brief Network interface MAC address.
*/
typedef uint8_t NETWORK_MACADDRESS [NETWORK_MAC_SIZE];

/**
 @brief the network connectivity type as of now
 @    Ethernet, MOCA, WIFI are considered */

typedef enum tag_network_connectivity_type
{
    NETWORK_CONNECTIVITY_TYPE_UNDEF,

    NETWORK_CONNECTIVITY_TYPE_ETHERNET,      /* wired Ethernet is the return path */
    NETWORK_CONNECTIVITY_TYPE_MOCA,          /* RF MOCA is the return path */
    NETWORK_CONNECTIVITY_TYPE_WIFI,          /* Wireless Wi-Fi is the return path */
    NETWORK_CONNECTIVITY_TYPE_DOCSIS,      /* Cable Modem return path */
    NETWORK_CONNECTIVITY_TYPE_DEFAULT,    /* Use the latest stored connection type (Ethernet, MoCA, WiFi) */

    NETWORK_CONNECTIVITY_TYPE_LAST_VALUE,

} NETWORK_CONNECTIVITY_TYPE;


/**
 @brief main network configuration V4/V6/both V4&V6 address type.

*/
typedef enum tag_network_main_status 
{
    NETWORK_MAIN_UNDEF,
    NETWORK_MAIN_CONFIGv4_SET,             /**< Only IPv4 configuration set, Ipv6 unset */
    NETWORK_MAIN_CONFIGv6_SET,             /**< Only IPv6 configuration set, Ipv4 unset */
    NETWORK_MAIN_CONFIGv4v6_SET,           /**< IPv4 and Ipv6 Dual Stack configuration set */
    NETWORK_MAIN_CONFIG_UNSET,             /**< IPv4 and Ipv6 configuration unset */
    NETWORK_MAIN_LAST_VALUE

} NETWORK_MAIN_STATUS;

/**
 @brief Ethernet cable connection possible status.
*/
typedef enum tag_network_ethernet_status
{
    NETWORK_ETHERNET_UNDEF,
    NETWORK_ETHERNET_PLUGGED,              /**<  Ethernet cable plugged */
    NETWORK_ETHERNET_UNPLUGGED,            /**<  Ethernet cable unplugged */
    NETWORK_ETHERNET_LAST_VALUE

} NETWORK_ETHERNET_STATUS;

typedef enum
{
    NETWORK_SESSION_UPTIME_UNDEF = 0, /*!< @brief Undefined */
    NETWORK_SESSION_UPTIME_ETHERNET_CABLE, /*!< @brief Filter value for layer 2 uptime, so the time since the network cable has been plugged */
    NETWORK_SESSION_UPTIME_GLOBAL_NETWORK, /*!< @brief Filter value for layer 3 uptime, so the time since the last correct network configuration has been applied */
    /*NCM_SESSION_UPTIME_PPP*/
    /*NCM_SESSION_UPTIME_DHCP*/
    NETWORK_SESSION_UPTIME_GLOBAL_NETWORK_IPv6, /*!< @brief  Filter value for IPv6 uptime, so the time since IPv6 is activated */
    NETWORK_SESSION_UPTIME_LASTVALUE /*!< @brief Last value */
} NETWORK_UPTIME;


/**
 @brief Possible network connection type.
*/
typedef enum tag_network_connection_status
{
    NETWORK_CONNECTION_UNDEF,
    NETWORK_CONNECTION_DOWN,                /* Interface is down it can be plugged out */
    NETWORK_CONNECTION_10_FULL_DUPLEX,        /* 10 Mega Bits per Second full duplex conneciton type */
    NETWORK_CONNECTION_10_HALF_DUPLEX,        /* 10 Mega Bits per Second half duplex conneciton type */
    NETWORK_CONNECTION_100_FULL_DUPLEX,        /* 100 Mega Bits per Second full duplex conneciton type */
    NETWORK_CONNECTION_100_HALF_DUPLEX,        /* 100 Mega Bits per Second half duplex conneciton type */
    NETWORK_CONNECTION_1000_FULL_DUPLEX,    /* 1000 Mega Bits per Second full duplex conneciton type */
    NETWORK_CONNECTION_1000_HALF_DUPLEX,    /* 1000 Mega Bits per Second half duplex conneciton type */
    NETWORK_CONNECTION_LAST_VALUE

} NETWORK_CONNECTION_STATUS;


/**
 @brief IPv6 possible network configuration type.
*/
typedef enum tag_network_configv6_option
{
    NETWORK_CONFIGV6_UNDEF,
    NETWORK_CONFIGV6_STATELESS,            /* V6 Stateless auto configuration */
    NETWORK_CONFIGV6_STATIC,            /* V6 static configuration */
    NETWORK_CONFIGV6_STATIC_PREFIX,        /* V6 Static Prefix configuration */
    NETWORK_CONFIGV6_STATEFUL,            /* V6 DHCP State full auto configuration */
    NETWORK_CONFIGV6_LAST_VALUE

} NETWORK_CONFIGV6_OPTION;


/**
 @brief IPv4 possible network configuration type.
*/
typedef enum tag_network_configv4_option
{
    NETWORK_CONFIGV4_UNDEF,
    NETWORK_CONFIGV4_STATIC,            /* V4 static configuration */
    NETWORK_CONFIGV4_DHCP,                /* V6 DHCP Dynamic configuration */
    NETWORK_CONFIGV4_LAST_VALUE

} NETWORK_CONFIGV4_OPTION;


typedef struct tag_network_address
{
    struct sockaddr_storage address;      /*!< @brief Local IP address. */
    struct sockaddr_storage destination;  /*!< @brief Peer IP address. Reserved for PPP interfaces. */
    uint32_t                prefixLength; /*!< @brief Length of the local address prefix. */
} NETWORK_ADDRESS;


/**
@brief Network connection configuration. Supports IPv6 IP addresses.
All data (IP addresses and subnet mask) should be in host-byte order.
*/
typedef struct tag_network_connection_config_v6
{
    bool    isEnabled; /* set to false to disable configuration of this interface */

    NETWORK_CONFIGV6_OPTION option; /* V6 IP-address configuration option */

    /* Network byte order as produced by inet_pton */
    struct sockaddr_in6 ip_address[NETWORK_MAX_IP_ADDRESS];    
        /* Considering the option value:
                                    * NETWORK_CONFIGV6_STATIC ip_address valid for Set function (APINetworkSetNetworkConnConfV46)
                                    * and same value returned via Get function
                                    * NETWORK_CONFIGV6_STATIC_PREFIX ip_address the host part will be ignored
                                    * in the Set function but returned in the
                                    * get function.
                                    * NETWORK_CONFIGV6_STATELESS ip_address ignored in Set function but value returned in
                                    * Get function
                                    */
    uint32_t  prefix_len;           /* for NETWORK_CONFIGV6_STATIC_PREFIX */

     struct in6_addr  gateway;        /* The gateway address information */

     struct in6_addr dns_servers[NETWORK_MAX_DNS_SERVERS]; /* DNS server details available on the network. */

    /*IB  REVIEW Scope to Add MAC address 
    NETWORK_MACADDRESS mac_address */

 } NETWORK_CONNECTION_CONFIG_V6;


/**
@brief Network connection configuration. Supports IPv4 IP addresses.
All data (IP addresses and subnet mask) should be in host-byte order.
*/
typedef struct tag_network_connection_config_v4
{
    bool    isEnabled; /* set to false to disable configuration of this interface */

    NETWORK_CONFIGV4_OPTION    option;/* V4 IP-address configuration option */

    /* Network byte order as produced by inet_pton */
    struct  in_addr ip_address;  /* DHCP=true then ip_address ignored in Set function and returned in Get function */

    struct  in_addr gateway;    /* Contains the Gateway address information */

    struct  in_addr dns_servers[NETWORK_MAX_DNS_SERVERS]; /* DNS server details available onm the network. */

    /*IB  REVIEW Scope to Add MAC address 
    NETWORK_MACADDRESS mac_address */

}  NETWORK_CONNECTION_CONFIG_V4;


/**
 @brief Duplicate address will be returned in the following structure if a DAD is
 * detected.
 */
typedef struct tag_network_duplicate_address
{
    struct sockaddr_storage address;
    uint32_t  prefix_len;

} NETWORK_DUPLICATE_ADDRESS;


/**
 @brief Network connection statistics.
 Connection uptime is a duration in seconds
*/
typedef struct tag_network_connection_statistics
{
    uint32_t connection_uptime;     /* Total time the interface is up in Seconds */

    struct
    {
        uint32_t    bytes;          /*!< @brief Number of bytes transmitted. */
        uint32_t    packetsSent;    /*!< @brief Number of packets sent. */
        uint32_t    packetErrors;   /*!< @brief Number of erroneous transmissions. */
        uint32_t    packetsDropped; /*!< @brief Number of packets dropped due to the transmission queue being full. */
        uint32_t    collisions;     /*!< @brief Number of collisions on transmission. */
    }tx;
    struct
    {
        uint32_t    bytes;           /*!< @brief Number of bytes received. */
        uint32_t    packetsReceived; /*!< @brief Number of packets received. */
        uint32_t    packetErrors;    /*!< @brief Number of erroneous receptions. */
        uint32_t    packetsDropped;  /*!< @brief Number of packets dropped due to the receive queue being full. */
        uint32_t    multicast;       /*!< @brief Number of multicast packets received. */
    }rx;
} NETWORK_CONNECTION_STATISTICS;


#define NETWORK_IF_NAMESIZE                     (16U)
/*!
 * @brief Type used to indicate the access method of the interface.
 */
typedef uint32_t NETWORK_IF_ACCESS_METHOD;

#define NETWORK_IF_ALL_METHODS               (0x00000000U)   /*!< @brief No access methods filter. */
#define NETWORK_IF_ACCESS_METHOD_LOCAL       (0x00000001U)   /*!< @brief The interface is locally managed. */
#define NETWORK_IF_ACCESS_METHOD_NGI         (0x00000002U)   /*!< @brief The interface is managed through the Network Gateway Interface. */

typedef uint32_t NETWORK_PORT_MAPPING_HANDLE; /*!< @brief Handle of a port mapping entry. */
typedef uint32_t NETWORK_IP_ADDRESS_HANDLE;/*!< @brief Handle for IP-address Handling. */

typedef char NETWORK_IF_NAME [NETWORK_IF_NAMESIZE];

/**
 @brief Network interface details for the
 give interface name vice versa.
*/
typedef struct tag_network_interface
{
    NETWORK_IF_NAME                 ifName;            /* Name of the interface which is a string */
    NETWORK_CONNECTIVITY_TYPE          ifType;            /* Interface type */
    NETWORK_IF_ACCESS_METHOD accessMethod;            /* Acces method */

} NETWORK_INTERFACE;

typedef uint32_t NETWORK_SESSION_HANDLE;

typedef enum tag_network_session_event
{
    NETWORK_SESSION_EVENT_UNDEF,                       /*!< @brief Undefined */
    NETWORK_SESSION_EVENT_NONE,                        /*!< @brief Do not monitor any event. */
    NETWORK_SESSION_EVENT_ETHERNET_CABLE_PLUGGED,      /*!< @brief The ethernet cable is plugged on a specified interface. */
    NETWORK_SESSION_EVENT_ETHERNET_CABLE_UNPLUGGED,    /*!< @brief The ethernet cable is unplugged on a specified interface. */
    NETWORK_SESSION_EVENT_NCM_CONFIG_AVAILABLE,        /*!< @brief The NCM configuration is available. */
    NETWORK_SESSION_EVENT_NCM_CONFIG_APPLIED,          /*!< @brief The NCM configuration has been applied. */
    NETWORK_SESSION_EVENT_IP_CONFIG_UP,                /*!< @brief The interface has got a new IP configuration. */
    NETWORK_SESSION_EVENT_IP_CONFIG_DOWN,              /*!< @brief The interface has lost its IP configuration. */
    NETWORK_SESSION_EVENT_INTERFACE_REMOVED,           /*!< @brief An interface has been removed. */
    NETWORK_SESSION_EVENT_INTERFACE_ADDED,             /*!< @brief An interface has been added. */
    NETWORK_SESSION_EVENT_DHCP_SEARCH,                 /*!< @brief Home Network client search result : see status in parameter HNStatus */
    NETWORK_SESSION_EVENT_DHCP_STATUS,                 /*!< @brief Home Network client events : see status in the parameter HNStatus */
    NETWORK_SESSION_EVENT_LASTVALUE                    /*!< @brief Last value */

} NETWORK_SESSION_EVENT;


typedef enum tag_network_config_type
{
    NETWORK_CONFIG_UNDEF,           /*!< @brief Undefined */
    NETWORK_CONFIG_NEW,             /*!< @brief New configuration */
    NETWORK_CONFIG_CURRENT,         /*!< @brief Current running configuration */
    NETWORK_CONFIG_BOOT,            /*!< @brief Configuration applied during boot time */
    NETWORK_CONFIG_DEFAULT_FACTORY, /*!< @brief Read-only configuration applied during boot time if no boot one exists */
    NETWORK_CONFIG_LASTVALUE        /*!< @brief Last value */

} NETWORK_CONFIG_TYPE;

typedef struct tag_network_session_event_data
{
    NETWORK_SESSION_EVENT event;        /*!< @brief Type of Event. */

    union
    {
        NETWORK_IF_NAME              interface;            /*!< @brief Interface name on which the Ethernet cable has to be monitored. */
        NETWORK_CONFIG_TYPE          config;               /*!< @brief Configuration to monitor. */
        SYSTEM_STATUS                    result;               /*!< @brief Result status of the apply of the configuration. */
        NETWORK_PORT_MAPPING_HANDLE  portMappingHandle;    /*!< @brief Port Mapping handle on which the event occurred. */
        NETWORK_IP_ADDRESS_HANDLE ipAddressHandle; /*!< @brief IP address handle on which the event occurred. */
    } data;

} NETWORK_SESSION_EVENT_DATA;


/*****************************************************************************/
/* Call-backs                                                                */
/*****************************************************************************/

/**
 @brief Listener Handle.
*/
typedef uint32_t NETWORK_LISTENER_HANDLE;


/** @brief Retrieves Network Main connection status.
  *
  * @param[in] l_status - Main connection status.
  * @param[in] user_tag - user tag.
  *
  * @retval void
  */
typedef void (*NETWORK_MAIN_LISTENER)(NETWORK_MAIN_STATUS l_status, uint32_t user_tag);  /* IB REVIEW To Be Removed */

/** @brief Retrieves Network Ethernet cable status.
  *
  * @param[in] l_status - Ethernet status.
  * @param[in] user_tag - user tag.
  *
  * @retval void
  */
typedef void (*NETWORK_ETHERNET_LISTENER)(NETWORK_ETHERNET_STATUS l_status, uint32_t user_tag);

/** @brief Callback function invoked to notify that a duplicate address has been detected.
 *
 * @param[in] address   the structure with the duplicate address.
*/
typedef void (*NETWORK_DAD_LISTENER)( NETWORK_DUPLICATE_ADDRESS address, uint32_t user_tag);

/** @brief Network session listener, see NCM_SESSION_Listener_t for more details
  *
  */
typedef void (*NETWORK_SESSION_LISTENER) (NETWORK_SESSION_HANDLE sHandle,
                              NETWORK_SESSION_EVENT_DATA *event,
                              void* userContext);


/*****************************************************************************/
/* Function declarations                                                     */
/*****************************************************************************/
/** @brief Register listener for changes in Ethernet cable connection status.
  *
  * @param[in] ifName  name of the interface for which the connection status to be registered
  * @param[in] listener - the client call-back to receive notifications of network connection type changes.
  * @param[in] user_tag - user tag which will be passed to the listener.
  * @param[out] handle - the handle returned from the registration of this listener.
  *
  * @retval #NWC_STATUS_OK Successfully deregistered listener.
  * @retval #NWC_STATUS_ERROR Deregistration of listener failed.
  */
SYSTEM_STATUS APINetworkRegisterEthernetListener(const NCM_IF_Name_t ifName, NETWORK_ETHERNET_LISTENER listener,
                                                           uint32_t user_tag,
                                                           NETWORK_LISTENER_HANDLE *handle);

/** @brief Deregister listener for changes in Ethernet cable connection status.
  *
  * @param[in] handle - the handle returned from the registration of this listener.
  *
  * @retval #NWC_STATUS_OK Successfully deregistered listener.
  * @retval #NWC_STATUS_ERROR Deregistration of listener failed.
  */
SYSTEM_STATUS APINetworkDeregisterEthernetListener(NETWORK_LISTENER_HANDLE handle);

/** @brief Set the V4 Network connection configuration for a particular connection type.
  *
  * @param[in] ifName name of the interface.
  * @param[in] network_conf A struct containing the IPv4 values to set.
  *
  * @retval #NWC_STATUS_OK Network configuration successfully set.
  * @retval #NWC_STATUS_ERROR Failed to set the Network configuration.
  *
  * Sets the static Network connection configuration with NCM, If the configuration is set then it will return OK,
  * If the configuration cannot be set to NCM it will return failure.
  * Static IP address 0.0.0.0 can be used to reset the network connection.
  */

SYSTEM_STATUS APINetworkSetNetworkConnectionConfigV4(const NCM_IF_Name_t ifName, NETWORK_CONNECTION_CONFIG_V4 network_config);


/** @brief Set the V6 Network connection configuration for a particular connection type.
  *
  * @param[in] ifName name of the interface.
  * @param[in] network_config A struct containing the IPv6 values to set.
  *
  * @retval #NWC_STATUS_OK Network configuration successfully set.
  * @retval #NWC_STATUS_ERROR Failed to set the Network configuration.
  *
  * Sets the static Network connection configuration with NCM, If the configuration is set then it will return OK,
  * If the configuration cannot be set to NCM it will return failure.
  * Static IP address 0.0.0.0 can be used to reset the network connection.
  */

SYSTEM_STATUS APINetworkSetNetworkConnectionConfigV6(const NCM_IF_Name_t ifName, NETWORK_CONNECTION_CONFIG_V6 network_config);

/** @brief Get the V4 Network connection configuration settings for a particular connection type.
  *
  * @param[in] ifName name of the interface.
  * @param[in/out] network_config Pointer to variable in which to store the v4 result.
  *
  * @retval #NWC_STATUS_OK Network configuration successfully returned.
  * @retval #NWC_STATUS_ERROR Failed to return Network configuration.
  */
SYSTEM_STATUS APINetworkGetNetworkConnectionConfigV4(const NCM_IF_Name_t ifName, NETWORK_CONNECTION_CONFIG_V4 *network_config);

/** @brief Get the V6 Network connection configuration settings for a particular connection type.
  *
  * @param[in] ifName name of the interface.
  * @param[in/out] network_config Pointer to variable in which to store the v6 result.
  *
  * @retval #NWC_STATUS_OK Network configuration successfully returned.
  * @retval #NWC_STATUS_ERROR Failed to return Network configuration.
  */
SYSTEM_STATUS APINetworkGetNetworkConnectionConfigV6(const NCM_IF_Name_t ifName, NETWORK_CONNECTION_CONFIG_V6 *network_config);

/** @brief Get Network Ethernet cable connection status.
  *
  * @param[in] ifName  name of the interface for which the connection status to be updated
  * @param[out] l_value Pointer to a NETWORK_ETHERNET_STATUS variable in which to store the result.
  *
  * @retval #NWC_STATUS_OK Status successfully returned.
  * @retval #NWC_STATUS_ERROR Failed to return Ethernet cable connection status.
  *
  * Gets Ethernet cable connection status.
  */
SYSTEM_STATUS APINetworkGetEthernetStatus(const NCM_IF_Name_t ifName, NETWORK_ETHERNET_STATUS *l_value);


/** @brief Get Network connection status.
  *
  * @param[in] ifName  name of the interface for which the connection status to be updated
  * @param[out] l_value Pointer to a NETWORK_CONNECTION_STATUS variable in which to store the result.
  *
  * @retval #NWC_STATUS_OK Status successfully returned.
  * @retval #NWC_STATUS_ERROR Failed to return connection status.
  *
  * Gets connection status.
  */
SYSTEM_STATUS APINetworkGetConnectionStatus(const NCM_IF_Name_t ifName, NETWORK_CONNECTION_STATUS *l_value);


/** @brief Get MAC address.
  *
  * @param[in] ifName name of the interface for which MAC  to be retrieved
  * @param[out] mac_address Pointer to a NETWORK_MACADDRESS variable in which to store the result.
  *
  * @retval #NWC_STATUS_OK MAC address successfully returned.
  * @retval #NWC_STATUS_ERROR Failed to return the MAC address.
  *
  * Gets the STB MAC address.
  */
SYSTEM_STATUS APINetworkGetMacAddress(const NETWORK_IF_NAME    ifName, NETWORK_MACADDRESS mac_address);


/** @brief Get the network connection statistics.
  * @param[in] ifName name of the interface for which Statistics to be retrieved
  * @param[out] connection_stats Pointer to a NETWORK_CONNECTION_STATISTICS variable in which to store the result.
  *
  * @retval #NWC_STATUS_OK Connection statistics successfully returned.
  * @retval #NWC_STATUS_ERROR Failed to return the connection statistics.
  *
  * Gets the network connection statistics.
  */
SYSTEM_STATUS APINetworkGetConnectionStatistics(const NETWORK_IF_NAME    ifName, NETWORK_CONNECTION_STATISTICS *connection_stats);


/** @brief Create a network session. See NCM_SESSION_CreateSession for more details.
  *
  * @param[out] sessionHandle - session handle
  * @param[in] sListener - session listener
  * @param[in] userContext - user context
  *
  * @retval #NWC_STATUS_OK Operation was successfull
  * @retval #NWC_STATUS_ERROR Operation failed
  */
SYSTEM_STATUS APINetworkCreateSession(NETWORK_SESSION_HANDLE *sessionHandle,
                                      NETWORK_SESSION_LISTENER sListener,
                                      void *userContext);


/** @brief Destroy a network session. See NCM_SESSION_DestroySession for more details.
  *
  * @param[in] sessionHandle - session handle
  *
  * @retval #NWC_STATUS_OK Operation was successfull
  * @retval #NWC_STATUS_ERROR Operation failed
  */
SYSTEM_STATUS APINetworkDestroySession(NETWORK_SESSION_HANDLE sessionHandle);


/** @brief Monitor network session events. See NCM_SESSION_MonitorEvents for more details.
  *
  * @param[in] sessionHandle - session handle
  * @param[in] events - array with events to monitor
  * @param[in] NumEvents - number of events
  *
  * @retval #NWC_STATUS_OK Operation was successfull
  * @retval #NWC_STATUS_ERROR Operation failed
  */
SYSTEM_STATUS APINetworkMonitorEvents(NETWORK_SESSION_HANDLE sessionHandle,
                                      const NETWORK_SESSION_EVENT_DATA *events,
                                      uint32_t NumEvents);


/** @brief Gets a list of interfaces. See NCM_IF_GetInterfaces for more details.
  *
  * @param[in] sessionHandle - session handle
  * @param[out] interfaces - interfaces array
  * @param[in] numInterfaces - size of interfaces array
  * @param[out] numInterfacesReturned - number of interfaces returned in the interfaces array
  * @param[in] accessMethodFilter - access method filter
  *
  * @retval #NWC_STATUS_OK Operation was successfull
  * @retval #NWC_STATUS_ERROR Operation failed
  */
SYSTEM_STATUS APINetworkGetInterfaces(
        NETWORK_SESSION_HANDLE sessionHandle,
        NETWORK_INTERFACE *interfaces,
        uint32_t numInterfaces,
        uint32_t *numInterfacesReturned,
        NETWORK_IF_ACCESS_METHOD accessMethodFilter);


/** @brief Gets a list of interfaces. See NCM_IF_GetInterfaces for more details.
  *
  * @param[in] sessionHandle - session handle
  * @param[out] interfaces - interfaces array
  * @param[in] numInterfaces - size of interfaces array
  * @param[out] numInterfacesReturned - number of interfaces returned in the interfaces array
  * @param[in] type - Requested type of the interfaces. If type is @ref NCM_IF_TYPE_UNDEF, all interfaces are returned.
  * @param[in] accessMethodFilter - access method filter
  *
  * @retval #NWC_STATUS_OK Operation was successfull
  * @retval #NWC_STATUS_ERROR Operation failed
  */
SYSTEM_STATUS APINetworkGetInterfacesByType(
                        NETWORK_SESSION_HANDLE sessionHandle,
                        NETWORK_INTERFACE *interfaces,
                        uint32_t numInterfaces,
                        uint32_t *numInterfacesReturned,
                        NETWORK_CONNECTIVITY_TYPE  type,
                        NETWORK_IF_ACCESS_METHOD  accessMethodFilter);


/*!
 * @brief Get a network interface according to the given interface name.
 *
 * @param[in]  sessionHandle          Session Handle.
 * @param[in]  ifName                 Interface name to retrieved.
 * @param[out] interface              Pointer to interface.
 *
  * @retval #NWC_STATUS_OK Operation was successfull
  * @retval #NWC_STATUS_ERROR Operation failed
 */


SYSTEM_STATUS APINetworkGetInterfaceByName(
                        NETWORK_SESSION_HANDLE   sessionHandle,
                        const NETWORK_IF_NAME    ifName,
                        NETWORK_INTERFACE      * interface);

/** @brief Gets interface addresses. See NCM_IF_GetAddresses for more details.
  *
  * @param[in] sessionHandle - session handle
  * @param[in] ifName - interface name
  * @param[out] ifAddresses - addresses array
  * @param[in] ifNumAddresses - size of addresses array
  * @param[out] ifNumAddressesReturned - number of addresses returned
  * @param[in] ifFilter - interface filter (see NETWORK_FILTER*)
  *
  * @retval #NWC_STATUS_OK Operation was successfull
  * @retval #NWC_STATUS_ERROR Operation failed
  */
SYSTEM_STATUS APINetworkGetInterfaceAdresses(NETWORK_SESSION_HANDLE sessionHandle,
                                      const NETWORK_IF_NAME ifName,
                                      NETWORK_ADDRESS *ifAddresses,
                                      uint32_t ifNumAddresses,
                                      uint32_t *ifNumAddressesReturned,
                                      uint32_t ifFilter);

/*!
 * @brief  Set the enabled state of a given interface
 * This function requires to open a configuration.
 *
 * @param[in]  sessionHandle        Session Handle.
 * @param[in]  ifName               Interface name.
 * @param[in]  isEnabled            Enabled state value.
 *
 * @retval #NWC_STATUS_OK                   The operation succeeded.
 * @retval #STATUS_FAILURE              The operation has failed.
 * @retval #NWC_STATUS_INVALID_PARAMETER    One or more parameters are invalid.
 * @retval #NWC_STATUS_NO_INTERFACE         The interface does not exist or is not supported.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle. and invokes NCM_IF_SetEnabled
 *
 * @see NCM_IF_GetInterfaces(), NCM_IF_GetEnabled(),
 *
 * @code
 */
SYSTEM_STATUS APINetworkControlInterface( NETWORK_SESSION_HANDLE sessionHandle, 
                        const NETWORK_IF_NAME     ifName,
                        bool                    isEnabled);

/*!
 * @brief  Get the enabled state of a given interface this will invoke  NCM_IF_GetEnabled function
 *
 * @param[in]  sessionHandle        Session Handle.
 * @param[in]  ifName               Interface name.
 * @param[out] isEnabled            Returned enabled state value.
 *
 * @retval #NWC_STATUS_OK                   The operation succeeded.
 * @retval #STATUS_FAILURE              The operation has failed.
 * @retval #NWC_STATUS_INVALID_PARAMETER    One or more parameters are invalid.
 * @retval #NWC_STATUS_NO_INTERFACE         The interface does not exist or is not supported.
 *
 *
 * @code
 *
 */
SYSTEM_STATUS APINetworkGetInterfaceEnableStatus(NETWORK_SESSION_HANDLE sessionHandle,
                        const NETWORK_IF_NAME     ifName,
                        bool                  * isEnabled);

/** @brief Opens a configuration. See NCM_CONFIG_OpenConfiguration for more details.
  *
  * @param[in] sessionHandle - session handle
  * @param[in] configuration - network configuration type to open
  *
  * @retval #NWC_STATUS_OK Operation was successfull
  * @retval #NWC_STATUS_ERROR Operation failed
  */
SYSTEM_STATUS APINetworkOpenConfiguration(NETWORK_SESSION_HANDLE sessionHandle,
                          NETWORK_CONFIG_TYPE configuration);

/** @brief Closes a configuration. See NCM_CONFIG_CloseConfiguration for more details.
  *
  * @param[in] sessionHandle - session handle
  *
  * @retval #NWC_STATUS_OK Operation was successfull
  * @retval #NWC_STATUS_ERROR Operation failed
  */
SYSTEM_STATUS APINetworkCloseConfiguration(NETWORK_SESSION_HANDLE sessionHandle);


/******************************************************************************************************************************************/

/* Future Phase APIs List */

/** @brief Register a listener to notify if a duplicate address is detected.
  * @param[in] listener Callback function to notify when a DAD is detected.
  * @param[in] user_tag private context of the client which has registered the callback
  * @param[out] *listenerHandle Handle to the registered listener
  * @return STATUS_OK if the call is successful.
  * @return STATUS_ERROR if a listener couldn't be registered
  *
  */
SYSTEM_STATUS APINetworkRegisterDADListener(NETWORK_DAD_LISTENER listener,
                                                  uint32_t user_tag ,
                                                  NETWORK_LISTENER_HANDLE *handle);

/** @brief Unregister the DAD listener.
  * @param[in] listenerHandle Listener to un register
  * @return STATUS_OK if the call is successful.
  * @return STATUS_ERROR there was an error while unregistering the listener
  */
SYSTEM_STATUS APINetworkDeregisterDADListener(NETWORK_LISTENER_HANDLE handle);

/** @brief Gets interface gateway address. See NCM_IP_GetGateway for more details.
  *
  * @param[in] sessionHandle - session handle
  * @param[in] ifName - interface name
  * @param[out] ifGwAddress - gateway address
  * @param[in] ifFilter - interface filter (see NETWORK_FILTER*)
  *
  * @retval #NWC_STATUS_OK Operation was successfull
  * @retval #NWC_STATUS_ERROR Operation failed
  */
SYSTEM_STATUS APINetworkIfGetGateway (NETWORK_SESSION_HANDLE sessionHandle,
                                      const NETWORK_IF_NAME ifName,
                                      struct sockaddr_storage *ifGwAddress,
                                      uint32_t ifFilter);

/** @brief Gets interface DNS addresses. See NCM_IP_GetDNSAddresses for more details.
  *
  * @param[in] sessionHandle - session handle
  * @param[in] ifName - interface name
  * @param[out] ifPrimaryDNSAddress - primary DNS address
  * @param[out] ifSecondaryDNSAddress - secondary DNS address
  * @param[in] ifFilter - interface filter (see NETWORK_FILTER*)
  *
  * @retval #NWC_STATUS_OK Operation was successfull
  * @retval #NWC_STATUS_ERROR Operation failed
  */
SYSTEM_STATUS APINetworkIfGetDNSAddresses(NETWORK_SESSION_HANDLE sessionHandle,
                                           const NETWORK_IF_NAME ifName,
                                           struct sockaddr_storage *ifPrimaryDNSAddress,
                                           struct sockaddr_storage *ifSecondaryDNSAddress,
                                          uint32_t ifFilter);


/********************** Application Level Gateway (WiFi) ****************************************************************/

/*<brief This enumeration indicates the status of the HN */
typedef enum tag_network_dhcp_alg_status
{
    NETWORK_DHCP_ALG_STATUS_UNDEF = (0U),                 /*<brief Not used */
    NETWORK_DHCP_ALG_STATUS_DISABLED = (1U),              /*<brief The Home Network Client mode is deactivated. */
    NETWORK_DHCP_ALG_STATUS_SUCCESS = (2U),               /*<brief The Home Network has been detected and is connected on current interface. */
    NETWORK_DHCP_ALG_STATUS_FAILURE = (3U),               /*<brief The detection or association to an existing Home Network failed on all allowed interfaces. */
    NETWORK_DHCP_ALG_STATUS_CONFLICT = (4U),              /*<brief The Home Network Client mode has failed because of a conflict. */
    NETWORK_DHCP_ALG_STATUS_DISCONNECTED = (5U),          /*<brief The Home Network Client mode is running as disconnected. */
    NETWORK_DHCP_ALG_STATUS_SEARCHING = (6U),             /*<brief The Home Network detection is running on current interface. */
    NETWORK_DHCP_ALG_STATUS_WIFI_PIN_PAIRING = (7U),      /*<brief The Wifi IF is waiting for pairing with a remote AP using the WPS PIN method. */
    NETWORK_DHCP_ALG_STATUS_WIFI_PBC_PAIRING = (8U),      /*<brief The Wifi IF is waiting for pairing with a remote AP using the WPS PBC method. */
    NETWORK_DHCP_ALG_STATUS_WIFI_ASSOCIATING = (9U),      /*<brief The Wifi interface is in connection process with a remote Access Point. */
    NETWORK_DHCP_ALG_STATUS_LINK_ERROR = (10U),           /*<brief The Home Network Client could not perform detection:  link error on the requested devices.*/
    NETWORK_DHCP_ALG_STATUS_LASTVALUE = (11U)             /*<brief Not used */

} NETWORK_DHCP_ALG_STATUS;

/*!< @brief  This defines the configuration methods supported by the DHCP ALG on this interface.
 * Contains one or several NETWORK_DHCP_CONFIG_METHOD* bit field values.
 */
typedef uint32_t NETWORK_DHCP_CONFIG_METHOD;

/*!< @brief This defines the maximum number of interfaces that a DHCP ALG could support in its configuration. */
#define NETWORK_DHCP_INTERFACES_MAX_NB  (10U)

/*!< @brief This interface supports the Wifi WPS Push Button method. */
#define NETWORK_DHCP_CONFIG_METHOD_WIFI_PBC     (0x00000001U)
/*!< @brief This interface supports the Wifi WPS PIN Code method. */
#define NETWORK_DHCP_CONFIG_METHOD_WIFI_PIN     (0x00000002U)

/*!< @brief This structure contains the information and capabilities of an interface used by the DHCP ALG. */
typedef struct tag_network_dhcp_alg_if_info
{
    NETWORK_IF_NAME         ifName;                          /*!< @brief Name of the interface */
    NETWORK_DHCP_CONFIG_METHOD     configMethod;      /*!< @brief Contain the current configuration for this interface.
 it contains the allowed DHCP ALG configuration methods for this interface.
Can be zero, or contain one or more NETWORK_DHCP_CONFIG_METHOD_* bit value.
 */
} NETWORK_DHCP_ALG_IF_INFO;

/*!< @brief This structure contains the capabilities supported by the DHCP ALG configuration. */

typedef struct tag_network_dhcp_alg_capabiltiies
{
    uint32_t            maxInterfacesInConfig;      /*!< @brief Max number of interfaces in a DHCP ALG configuration. Value must be between 1 and NCM_DHCP_ALG_INTERFACES_MAX_NB. */
    uint32_t            numSupportedInterfaces;     /*!< @brief Number of interfaces info filled in the supportedInterfaces table. Value must be between 1 and NCM_DHCP_ALG_INTERFACES_MAX_NB. */
    NETWORK_DHCP_ALG_IF_INFO interfaces[NETWORK_DHCP_INTERFACES_MAX_NB];    /*!< @brief Array of one or more interface on which the DHCP ALG will operate.*/

} NETWORK_DHCP_ALG_CAPABLITIES;

/*!< @brief This structure contains the configuration of the DHCP ALG. */
typedef struct tag_network_dhcp_alg_config
{
    bool applyLastSearchResult;         /*!< @brief If this flag is set, it indicates that the configuration to be applied is the one obtained from the last search. The interfaces parameter is ignored.*/
    bool isEnabled;         /*!< @brief If this flag is set, the DHCP ALG is activated on provided interfaces array.
    If this flag is not set, the DHCP ALG is deactivated. */
    uint32_t numInterfaces;         /*!< @brief Number of interfaces info filled in the devices table. */
    NETWORK_DHCP_ALG_IF_INFO interfaces[NETWORK_DHCP_INTERFACES_MAX_NB];    /*!< @brief Array of one or more interface on which the DHCP ALG will operate.*/

} NETWORK_DHCP_ALG_CONFIG;


/*!< @brief This structure contains the current status of a DHCP ALG search. */
typedef struct tag_network_dhcp_alg_info
{
    NETWORK_IF_NAME                currentActiveInterface;     /*!< @brief Name of the interface currently connected to the remote DHCP server. This interface must be present in the configured interfaces array. */
    NETWORK_DHCP_ALG_STATUS       status;          /*!< @brief Current status of the DHCP ALG. */
    struct sockaddr_storage           dhcpServerAddr;     /*!< @brief Address of the detected remote DHCP server. This field is valid only when DHCP ALG is enabled. */

} NETWORK_DHCP_ALG_INFO;


/*!< @brief This structure contains the current status of a DHCP ALG search. */
typedef struct tag_network_dhcp_alg_search_status
{
    NETWORK_DHCP_ALG_IF_INFO    Interface;          /*!< @brief Interface information on which the DHCP ALG is currently searching. */
    NETWORK_DHCP_ALG_STATUS     status;             /*!< @brief Status of the DHCP ALG search. */
    struct sockaddr_storage     dhcpServerAddr;             /*!< @brief Address of the remote DHCP server of the when the DHCP ALG search succeeded. */

} NETWORK_DHCP_ALG_SEARCH_STATUS;

/*!
 * @brief These API functions are used to query the capabilities of a LAN Host device.
 * This function does not requires to open a configuration.
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @param[out] capabilities  capabilities to retrieve.
 */
SYSTEM_STATUS APINetworkDhcpAlgGetCapabilities(NETWORK_SESSION_HANDLE    sessionHandle,
                                               const NETWORK_IF_NAME     ifName,
                                               NETWORK_DHCP_ALG_CAPABLITIES *capabilities);

/*<brief Retrieve current configuration and status about the Home Network Client mode.
    See NCM_DHCP_ALG_GetStatus for more details

 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @param[out] status          The cable link information.
  *
  * @retval #NWC_STATUS_OK Operation was successfull
  * @retval #NWC_STATUS_ERROR Operation failed
  */
SYSTEM_STATUS APINetworkDhcpAlgGetInfo(NETWORK_SESSION_HANDLE    sessionHandle,
                                       const NETWORK_IF_NAME     ifName,
                                       NETWORK_DHCP_ALG_INFO     *info);

/*<brief Retrieve current configuration and status about the Home Network Client mode.
    See NCM_DHCP_ALG_GetConfig for more details

 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @param[out] config        The config that needs to be retrieved
  *
  * @retval #NWC_STATUS_OK Operation was successfull
  * @retval #NWC_STATUS_ERROR Operation failed
  */
SYSTEM_STATUS APINetworkDhcpAlgGetConfig(NETWORK_SESSION_HANDLE    sessionHandle,
                                         const NETWORK_IF_NAME     ifName,
                                         NETWORK_DHCP_ALG_CONFIG   *config);

/*<brief Set the Home Network Client mode configuration.
    See NCM_HNClient_SetConfig for more details

 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @param[in] config        The config that needs to be set
  *
  * @retval #NWC_STATUS_OK Operation was successfull
  * @retval #NWC_STATUS_ERROR Operation failed
*/
SYSTEM_STATUS APINetworkDhcpAlgSetConfig(NETWORK_SESSION_HANDLE    sessionHandle,
                                         const NETWORK_IF_NAME     ifName,
                                         NETWORK_DHCP_ALG_CONFIG   *config);

/*<brief This function initiates a Home Network search without affecting the current configuration.
    See NCM_HNClient_InitiateSearch for more details

  * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @param[in]  numInterfaces Number of interfaces on which Search to be carried.
 * @param[in]  interfaces    Interfaces on which we want to initiate the search
  *
  * @retval #NWC_STATUS_OK Operation was successfull
  * @retval #NWC_STATUS_ERROR Operation failed
*/
SYSTEM_STATUS APINetworkDhcpAlgInitiateSearch(NETWORK_SESSION_HANDLE    sessionHandle,
                                              const NETWORK_IF_NAME     ifName,
                                              uint32_t     numInterfaces,
                                              const NETWORK_DHCP_ALG_IF_INFO * interfaceinfo);


/*<brief Cancel the Home Network detection. The configuration will stay in previous valid
state. See NCM_HNClient_CancelSearch for details.

 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @retval #NWC_STATUS_OK Operation was successfull
 * @retval #NWC_STATUS_ERROR Operation failed
 */
SYSTEM_STATUS APINetworkDhcpAlgCancelSearch(NETWORK_SESSION_HANDLE    sessionHandle,
                                            const NETWORK_IF_NAME     ifName);

/*!< @brief Read the current search status. This is independent from the current
configuration.
    See NCM_DHCP_ALG_GetSearchStatus for more details

 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @param[out] config        The config that needs to be set

   * @retval #NWC_STATUS_OK Operation was successfull
  * @retval #NWC_STATUS_ERROR Operation failed
*/
SYSTEM_STATUS APINetworkDhcpAlgGetSearchStatus (NETWORK_SESSION_HANDLE    sessionHandle,
                                                const NETWORK_IF_NAME     ifName,
                                                NETWORK_DHCP_ALG_SEARCH_STATUS *searchStatus);


/*!< @brief Get the Wireless interface Access Point parameters.
    See NCM_CONFIG_ApplyConfiguration for details

 * @param[in]  sessionHandle Session Handle.

  * @retval #NWC_STATUS_OK Operation was successfull
  * @retval #NWC_STATUS_ERROR Operation failed
    */
SYSTEM_STATUS APINetworkApplyConfiguration(NETWORK_SESSION_HANDLE  sessionHandle);

/*!< @brief Get the Wireless interface Access Point parameters.
    See NCM_CONFIG_AbortConfiguration for details

 * @param[in]  sessionHandle Session Handle.

  * @retval #NWC_STATUS_OK Operation was successfull
  * @retval #NWC_STATUS_ERROR Operation failed
    */
SYSTEM_STATUS APINetworkAbortConfiguration(NETWORK_SESSION_HANDLE  sessionHandle);

#endif /* _NW_CONFIG_H_ */
