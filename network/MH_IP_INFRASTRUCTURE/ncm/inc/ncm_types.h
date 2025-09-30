#ifndef NCM_TYPES_H
#define NCM_TYPES_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 ******************************************************************
 *
 * Copyright (c) NDS Limited 2010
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
 ******************************************************************
 */


#include <net/if.h>                /* IF_NAMESIZE */
#include <limits.h>                /* HOST_NAME_MAX */
#include <sys/socket.h>            /* struct sockaddr_storage */
#include <netinet/in.h>            /* struct sockaddr_in */
#include <arpa/inet.h>             /* inet_ntop */
#include <systemutil_handle.h>     /* SYSTEMUTIL_HDL_Handle_t */

/*!
 * @defgroup NCM_SERVER NCM server
 * @brief API of the NCM server.
 * @addtogroup NCM_SERVER
 * @{
 */
/*!
 * @enum NCM_DynamicProtocolType_t
 * @brief Configuration ID.
 * @li @ref NCM_DYNAMIC_PROTOCOL_DHCP : DHCP (Dynamic Host Configuration Protocol) type.
 * @li @ref NCM_DYNAMIC_PROTOCOL_PPP : PPP (Point-to-Point Protocol) type.
 */
typedef enum
{
    NCM_DYNAMIC_PROTOCOL_UNDEF = 0, /*!< @brief Undefined */
    NCM_DYNAMIC_PROTOCOL_DHCP,      /*!< @brief DHCP (Dynamic Host Configuration Protocol) type */
    NCM_DYNAMIC_PROTOCOL_PPP,       /*!< @brief PPP (Point-to-Point Protocol) type */
    NCM_DYNAMIC_PROTOCOL_LASTVALUE  /*!< @brief Last value */
} NCM_DynamicProtocolType_t;


/*!
 * @brief Mother structure to get the type of the registration structure such as NCM_DHCP_Registration_t and NCM_PPP_Registration_t.
 *
 * @note
 *  This structure is used to determinate in which type of structure the parameter @p registration of the function NCM_DynamicProtocolRegister() should be casted such as NCM_DHCP_Registration_t and NCM_PPP_Registration_t.
 *
 * @sa
 *  NCM_DynamicProtocolRegister(), NCM_DHCP_Registration_t, NCM_PPP_Registration_t
 */
typedef struct {
    NCM_DynamicProtocolType_t type; /*!< @brief Type of protocol. One of the @ref NCM_DynamicProtocolType_t values. */
} NCM_DynamicProtocolRegistration_t;

/*! @} */ /* NCM_SERVER */

/*!
 * @defgroup NCM_CLIENT NCM client
 * @brief API of the NCM client.
 * @addtogroup NCM_CLIENT
 * @{
 */
/*!
 * @defgroup NCM_SESSION NCM session
 * @brief Functions, structures and types to manage the NCM session.
 * @addtogroup NCM_SESSION
 * @{
 */

/*!
 * @typedef NCM_SESSION_Handle_t
 * @brief Handle value.
 */
typedef SYSTEMUTIL_HDL_Handle_t NCM_SESSION_Handle_t;

#define NCM_SESSION_ILLEGAL_HANDLE      SYSTEMUTIL_INVALID_HANDLE  /*!< @brief Illegal handle value for @ref NCM_SESSION_Handle_t */


typedef SYSTEMUTIL_HDL_Handle_t NCM_IP_AddressHandle_t;

#define NCM_IP_ADDRESS_ILLEGAL_HANDLE      SYSTEMUTIL_INVALID_HANDLE  /*!< @brief Illegal handle value for @ref NCM_IP_AddressHandle_t */


typedef SYSTEMUTIL_HDL_Handle_t NCM_RouteHandle_t;

#define NCM_ROUTE_ILLEGAL_HANDLE      SYSTEMUTIL_INVALID_HANDLE  /*!< @brief Illegal handle value for @ref NCM_RouteHandle_t */


/*!
 * @defgroup NCM_UPTIME Network Uptime
 * @brief Functions, structures and types to manage the network uptime.
 * @addtogroup NCM_UPTIME
 * @{
 */

typedef enum
{
    NCM_SESSION_UPTIME_UNDEF = 0, /*!< @brief Undefined */
    NCM_SESSION_UPTIME_ETHERNET_CABLE, /*!< @brief Filter value for layer 2 uptime, so the time since the network cable has been plugged */
    NCM_SESSION_UPTIME_GLOBAL_NETWORK, /*!< @brief Filter value for layer 3 uptime, so the time since the last correct network configuration has been applied */
    /*NCM_SESSION_UPTIME_PPP*/
    /*NCM_SESSION_UPTIME_DHCP*/
    NCM_SESSION_UPTIME_GLOBAL_NETWORK_IPv6, /*!< @brief  Filter value for IPv6 uptime, so the time since IPv6 is activated */
    NCM_SESSION_UPTIME_LASTVALUE /*!< @brief Last value */

} NCM_UptimeFilter_t;

/*! @} */ /* NCM_UPTIME */

/*!
 *  @defgroup NCM_CONFIG Network configuration
 *  @brief Functions, structures and types to manage the configuration of the TCP/IP stacks.
 *  @addtogroup NCM_CONFIG
 *  @{
 */

/*!
 * @defgroup NCM_INTERFACE Network interfaces
 * @brief Functions, structures and types to manage the interface parameters.
 * @addtogroup  NCM_INTERFACE
 * @{
 */

/*!
 * @brief
 *  Interface name.
 *
 * @par Description:
 *  Its maximum size @e IF_NAMESIZE is defined in the file @e net/if.h as described in the Posix Subset.
 */
typedef char NCM_IF_Name_t[IF_NAMESIZE] ;

/*!
 * @defgroup NCM_PORTMAPPING Port mapping interfaces
 * @brief Functions, structures and types to manage the port mapping interfaces.
 * @addtogroup  NCM_PORTMAPPING
 * @{
 */

/*!
 * @brief Handle of a port mapping entry.
 */
typedef uint32_t NCM_PortMapping_Handle_t;

/*! @} */ /* NCM_PORTMAPPING */

/*! @} */ /* NCM_INTERFACE */


/*!
 * @enum NCM_Configuration_t
 * @brief Configuration ID.
 * @li @ref NCM_CONFIG_NEW : New configuration.
 * @li @ref NCM_CONFIG_CURRENT : Current running configuration.
 * @li @ref NCM_CONFIG_BOOT : Configuration applied during boot time.
 * @li @ref NCM_CONFIG_DEFAULT_FACTORY : Read-only configuration applied during boot time if no boot one exists.
 *
 * @see NCM_CONFIG_OpenConfiguration(), NCM_CONFIG_GetConfiguration(), NCM_SESSION_Event_t
 *
 */
typedef enum
{
    NCM_CONFIG_UNDEF = 0,       /*!< @brief Undefined */
    NCM_CONFIG_NEW,             /*!< @brief New configuration */
    NCM_CONFIG_CURRENT,         /*!< @brief Current running configuration */
    NCM_CONFIG_BOOT,            /*!< @deprecated  @brief Configuration applied during boot time */
    NCM_CONFIG_DEFAULT_FACTORY, /*!< @brief Read-only configuration applied during boot time if no boot one exists */
    NCM_CONFIG_LASTVALUE        /*!< @brief Last value */
} NCM_Configuration_t;

/*! @} */ /* NCM_CONFIG */

/*!
 *  @defgroup NCM_EVENT NCM Events
 *  @brief Functions, structures and types to manage the events from the network to the NCM client.
 *  @addtogroup NCM_EVENT
 *  @{
 */

/*!
 * @typedef NCM_SESSION_EventType_t
 * @brief The event type.
 *
 * @see NCM_SESSION_MonitorEvents(), NCM_SESSION_GetMonitoredEvents(), NCM_SESSION_Event_t, NCM_SESSION_Listener_t
 *
 */
typedef enum
{
    NCM_SESSION_EVENT_TYPE_UNDEF = 0,                   /*!< @brief  Undefined */
    NCM_SESSION_EVENT_TYPE_NONE,                        /*!< @brief  Do not monitor any event. */
    NCM_SESSION_EVENT_TYPE_ETHERNET_CABLE_PLUGGED,      /*!< @brief  The ethernet cable is plugged on a specified interface. */
    NCM_SESSION_EVENT_TYPE_ETHERNET_CABLE_UNPLUGGED,    /*!< @brief  The ethernet cable is unplugged on a specified interface. */
    NCM_SESSION_EVENT_TYPE_PPP_ERROR,                   /*!< @brief  The PPP tunnel failed on a specified interface. */
    NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_SET,          /*!< @brief  The Link-local network is reachable via a specified interface. */
    NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_UNSET,        /*!< @brief  The Link-local network is unreachable via a specified interface. */
    NCM_SESSION_EVENT_TYPE_GLOBAL_NET_SET,              /*!< @brief  The global network (i.e. the Internet) is reachable. */
    NCM_SESSION_EVENT_TYPE_GLOBAL_NET_UNSET,            /*!< @brief  The global network (i.e. the Internet) is unreachable. */
    NCM_SESSION_EVENT_TYPE_NCM_CONFIG_AVAILABLE,        /*!< @brief  The NCM configuration is available. */
    NCM_SESSION_EVENT_TYPE_NCM_CONFIG_APPLIED,          /*!< @brief  The NCM configuration has been applied. */
    NCM_SESSION_EVENT_TYPE_PORT_MAPPING_ADDED,          /*!< @brief A port mapping entry has been added. This can happen when a change occurs
                                                                    on one of following port mapping parameter, if selected automatically by NCM:
                                                                     - ifName
                                                                     - externalAddress
                                                                     - internalClient
                                                         */
    NCM_SESSION_EVENT_TYPE_PORT_MAPPING_DELETED,        /*!< @brief  A port mapping entry has been deleted. */
    NCM_SESSION_EVENT_TYPE_IP_CONFIG_UP,                /*!< @brief  The interface has got a new IP configuration. */
    NCM_SESSION_EVENT_TYPE_IP_CONFIG_DOWN,              /*!< @brief  The interface has lost its IP configuration. */
    NCM_SESSION_EVENT_TYPE_INTERFACE_REMOVED,           /*!< @brief  An interface has been removed. */
    NCM_SESSION_EVENT_TYPE_INTERFACE_ADDED,             /*!< @brief  An interface has been added. */
    NCM_SESSION_EVENT_TYPE_WIFI_SCAN_COMPLETED,         /*!< @brief  A scan for access points has completed. */
    NCM_SESSION_EVENT_TYPE_WIFI_CONNECTION_ESTABLISHED,	/*!< @brief  A connection to an access point has been established. */
    NCM_SESSION_EVENT_TYPE_WIFI_CONNECTION_DROPPED,     /*!< @brief  A connection to an access point has been dropped. */
    NCM_SESSION_EVENT_TYPE_WIFI_FAILED_NODEVICE,        /*!< @brief  Event error due to wireless network device removed. */
    NCM_SESSION_EVENT_TYPE_WIFI_WPS_REGISTRATION_SUCCESSFUL,           /*!< @brief  A WPS registration is successful. */
    NCM_SESSION_EVENT_TYPE_WIFI_WPS_MULTIPLE_PBC_SESSIONS_DETECTED,    /*!< @brief  A Push Button WPS registration failed because multiple Push Button sessions detected. */
    NCM_SESSION_EVENT_TYPE_WIFI_WPS_REGISTRATION_FAILED,               /*!< @brief  A WPS registration failed */
    NCM_SESSION_EVENT_TYPE_WIFI_WPS_INVALID_PIN,        /*!< @brief  A WPS registration failed */
    NCM_SESSION_EVENT_TYPE_WIFI_AP_STA_ASSOCIATED,      /*!< @brief  A STA has associated with the AP */
    NCM_SESSION_EVENT_TYPE_WIFI_AP_STA_DISASSOCIATED,   /*!< @brief  A STA has disassociated with the AP */
    NCM_SESSION_EVENT_TYPE_WIFI_DEVICE_CONNECTED,       /*!< @brief  The removable wireless network device has been plugged. */
    NCM_SESSION_EVENT_TYPE_DHCP_ALG_SEARCH,             /*!< @brief  Home Network DHCP ALG search result : see status in parameter HNStatus */
    NCM_SESSION_EVENT_TYPE_DHCP_ALG_STATUS,             /*!< @brief  Home Network DHCP ALG events : see status in the parameter HNStatus */
    NCM_SESSION_EVENT_TYPE_TIME_SYNC_SUCCESS,           /*!< @brief  Time synchronization has succeeded. This event is sent after initial synchronization, or when leaving failure state. */
    NCM_SESSION_EVENT_TYPE_TIME_SYNC_FAILURE,           /*!< @brief  The time synchronization has failed. This event is sent after initial synchronization tentative, or when leaving success state. */
    NCM_SESSION_EVENT_TYPE_MOCA_NODE_JOINED,            /*!< @brief  This MoCA node has joined a MoCA network, or has successfully created a network with another MoCA node. */
    NCM_SESSION_EVENT_TYPE_MOCA_NODE_DROPPED,           /*!< @brief  This MoCA node has lost connection with the MoCA network. */
    NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_V6_SET,       /*!< @brief  The Link-local IPv6 network is reachable via a specified interface. */
    NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_V6_UNSET,     /*!< @brief  The Link-local IPv6 network is unreachable via a specified interface. */
    NCM_SESSION_EVENT_TYPE_GLOBAL_NET_V6_SET,           /*!< @brief  The global network IPv6 (i.e. the Internet) is reachable. */
    NCM_SESSION_EVENT_TYPE_GLOBAL_NET_V6_UNSET,         /*!< @brief  The global network IPv6 (i.e. the Internet) is unreachable. */
    NCM_SESSION_EVENT_TYPE_IP_DUPLICATE_ADDRESS_DETECTED,            /* !< @brief  Event for Duplicate Address Detection */
    NCM_SESSION_EVENT_TYPE_LASTVALUE                    /*!< @brief  Last value */
} NCM_SESSION_EventType_t;


/*!
 * @brief Event structure.
 *
 * @par Description:
 * The structure contains:
 * @li @e events One of the following type of events:
 *      - @ref NCM_SESSION_EVENT_TYPE_NONE,
 *      - @ref NCM_SESSION_EVENT_TYPE_ETHERNET_CABLE_PLUGGED,
 *      - @ref NCM_SESSION_EVENT_TYPE_ETHERNET_CABLE_UNPLUGGED,
 *      - @ref NCM_SESSION_EVENT_TYPE_PPP_ERROR,
 *      - @ref NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_SET,
 *      - @ref NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_UNSET,
 *      - @ref NCM_SESSION_EVENT_TYPE_GLOBAL_NET_SET,
 *      - @ref NCM_SESSION_EVENT_TYPE_GLOBAL_NET_UNSET,
 *      - @ref NCM_SESSION_EVENT_TYPE_NCM_CONFIG_AVAILABLE,
 *      - @ref NCM_SESSION_EVENT_TYPE_NCM_CONFIG_APPLIED,
 *      - @ref NCM_SESSION_EVENT_TYPE_PORT_MAPPING_ADDED,
 *      - @ref NCM_SESSION_EVENT_TYPE_PORT_MAPPING_DELETED,
 *      - @ref NCM_SESSION_EVENT_TYPE_INTERFACE_ADDED,
 *      - @ref NCM_SESSION_EVENT_TYPE_INTERFACE_REMOVED,
 *      - @ref NCM_SESSION_EVENT_TYPE_IP_CONFIG_UP,
 *      - @ref NCM_SESSION_EVENT_TYPE_IP_CONFIG_DOWN,
 *      - @ref NCM_SESSION_EVENT_TYPE_WIFI_SCAN_COMPLETED,
 *      - @ref NCM_SESSION_EVENT_TYPE_WIFI_CONNECTION_ESTABLISHED,
 *      - @ref NCM_SESSION_EVENT_TYPE_WIFI_CONNECTION_DROPPED,
 *      - @ref NCM_SESSION_EVENT_TYPE_WIFI_FAILED_NODEVICE,
 *      - @ref NCM_SESSION_EVENT_TYPE_WIFI_WPS_REGISTRATION_SUCCESSFUL,
 *      - @ref NCM_SESSION_EVENT_TYPE_WIFI_WPS_MULTIPLE_PBC_SESSIONS_DETECTED,
 *      - @ref NCM_SESSION_EVENT_TYPE_WIFI_WPS_REGISTRATION_FAILED,
 *      - @ref NCM_SESSION_EVENT_TYPE_WIFI_WPS_INVALID_PIN,
 *      - @ref NCM_SESSION_EVENT_TYPE_WIFI_AP_STA_ASSOCIATED,
 *      - @ref NCM_SESSION_EVENT_TYPE_WIFI_AP_STA_DISASSOCIATED,
 *      - @ref NCM_SESSION_EVENT_TYPE_WIFI_DEVICE_CONNECTED,
 *      - @ref NCM_SESSION_EVENT_TYPE_DHCP_ALG_SEARCH,
 *      - @ref NCM_SESSION_EVENT_TYPE_DHCP_ALG_STATUS,
 *      - @ref NCM_SESSION_EVENT_TYPE_TIME_SYNC_SUCCESS,
 *      - @ref NCM_SESSION_EVENT_TYPE_TIME_SYNC_FAILURE,
 *      - @ref NCM_SESSION_EVENT_TYPE_MOCA_NODE_JOINED,
 *      - @ref NCM_SESSION_EVENT_TYPE_MOCA_NODE_DROPPED,
 *      - @ref NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_V6_SET,
 *      - @ref NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_V6_UNSET,
 *      - @ref NCM_SESSION_EVENT_TYPE_GLOBAL_NET_V6_SET,
 *      - @ref NCM_SESSION_EVENT_TYPE_GLOBAL_NET_V6_UNSET,
 *      - @ref NCM_SESSION_EVENT_TYPE_IP_DUPLICATE_ADDRESS_DETECTED \n
 * @li @e ncm_event_u:interface Interface name on which NCM shall monitor.
 *                              This field shall be filled only for the events @ref NCM_SESSION_EVENT_TYPE_ETHERNET_CABLE_PLUGGED,
 *                                                                        @ref NCM_SESSION_EVENT_TYPE_ETHERNET_CABLE_UNPLUGGED,
 *                                                                        @ref NCM_SESSION_EVENT_TYPE_PPP_ERROR,
 *                                                                        @ref NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_SET,
 *                                                                        @ref NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_UNSET,
 *                                                                        @ref NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_V6_SET,
 *                                                                        @ref NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_V6_UNSET,
 *                                                                        @ref NCM_SESSION_EVENT_TYPE_IP_CONFIG_UP,
 *                                                                        @ref NCM_SESSION_EVENT_TYPE_IP_CONFIG_DOWN,
 *                                                                        @ref NCM_SESSION_EVENT_TYPE_WIFI_SCAN_COMPLETED,
 *                                                                        @ref NCM_SESSION_EVENT_TYPE_WIFI_CONNECTION_ESTABLISHED,
 *                                                                        @ref NCM_SESSION_EVENT_TYPE_WIFI_CONNECTION_DROPPED,
 *                                                                        @ref NCM_SESSION_EVENT_TYPE_WIFI_FAILED_NODEVICE,
 *                                                                        @ref NCM_SESSION_EVENT_TYPE_WIFI_WPS_REGISTRATION_SUCCESSFUL,
 *                                                                        @ref NCM_SESSION_EVENT_TYPE_WIFI_WPS_MULTIPLE_PBC_SESSIONS_DETECTED,
 *                                                                        @ref NCM_SESSION_EVENT_TYPE_WIFI_WPS_REGISTRATION_FAILED,
 *                                                                        @ref NCM_SESSION_EVENT_TYPE_WIFI_WPS_INVALID_PIN,
 *                                                                        @ref NCM_SESSION_EVENT_TYPE_WIFI_AP_STA_ASSOCIATED,
 *                                                                        @ref NCM_SESSION_EVENT_TYPE_WIFI_AP_STA_DISASSOCIATED,
 *                                                                        @ref NCM_SESSION_EVENT_TYPE_WIFI_DEVICE_CONNECTED,
 *                                                                        @ref NCM_SESSION_EVENT_TYPE_DHCP_ALG_SEARCH,
 *                                                                        @ref NCM_SESSION_EVENT_TYPE_DHCP_ALG_STATUS,
 *                                                                        @ref NCM_SESSION_EVENT_TYPE_MOCA_NODE_JOINED,
 *                                                                        @ref NCM_SESSION_EVENT_TYPE_MOCA_NODE_DROPPED
 *                              The implementation shall filled this field for the events @ref NCM_SESSION_EVENT_TYPE_INTERFACE_ADDED,
 *                                                                                        @ref NCM_SESSION_EVENT_TYPE_INTERFACE_REMOVED.
 * @li @e ncm_event_u:config Configuration which NCM shall monitor. This field shall be filled only for the event @ref NCM_SESSION_EVENT_TYPE_NCM_CONFIG_AVAILABLE.
 * @li @e ncm_event_u:result The result status of the configuration application. This field shall be filled by the implementation only for the event @ref NCM_SESSION_EVENT_TYPE_NCM_CONFIG_APPLIED and @ref NCM_SESSION_EVENT_TYPE_PPP_ERROR.
 * @li @e ncm_event_u:portMappingHandle Port Mapping handle on which the event occurred. This field shall be filled by the implementation only for the event @ref NCM_SESSION_EVENT_TYPE_PORT_MAPPING_ADDED and @ref NCM_SESSION_EVENT_TYPE_PORT_MAPPING_DELETED.
 * @li @e ncm_event_u:addressHandle IP address handle on which the event occurred. This field shall be filled by the implementation only for the event @ref NCM_SESSION_EVENT_TYPE_IP_DUPLICATE_ADDRESS_DETECTED.
 *
 * @see NCM_SESSION_MonitorEvents(), NCM_SESSION_GetMonitoredEvents(), NCM_SESSION_Listener_t
 *
 */
typedef struct
{
    NCM_SESSION_EventType_t events;        /*!< @brief Type of Event. */
    union {
        NCM_IF_Name_t            interface;     /*!< @brief Interface name on which the Ethernet cable has to be monitored. */
        NCM_Configuration_t      config;        /*!< @brief Configuration to monitor. */
        SYSTEM_STATUS            result;        /*!< @brief Result status of the apply of the configuration. */
        NCM_PortMapping_Handle_t portMappingHandle; /*!< @brief Port Mapping handle on which the event occurred. */
        NCM_IP_AddressHandle_t   addressHandle; /*!< @brief IP address handle on which the event occurred. */
    } ncm_event_u;
} NCM_SESSION_Event_t;


/*!
 * @enum NCM_SESSION_EventContentType_t
 * @brief Content type of a received event.
 * @li @ref NCM_SESSION_EVENT_CONTENT_TYPE_NONE : The event content is not filled.
 * @li @ref NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME : The event contains an interface name.
 * @li @ref NCM_SESSION_EVENT_CONTENT_TYPE_CONFIG : The event contains a NCM configuration ID.
 * @li @ref NCM_SESSION_EVENT_CONTENT_TYPE_RESULT : The event contains a SYSTEM_STATUS result.
 * @li @ref NCM_SESSION_EVENT_CONTENT_TYPE_PMHANDLE : The event contains a Port Mapping Handle.
 *
 * @see NCM_SESSION_Listener_t(), NCM_SESSION_GetEventContentType(), NCM_SESSION_Event_t
 *
 */
typedef enum
{
    NCM_SESSION_EVENT_CONTENT_TYPE_UNDEF = 0U,              /*!< @brief  Undefined event content type. */
    NCM_SESSION_EVENT_CONTENT_TYPE_NONE,                    /*!< @brief  The event content is not filled. */
    NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME,                  /*!< @brief  The event contains an interface name. */
    NCM_SESSION_EVENT_CONTENT_TYPE_CONFIG,                  /*!< @brief  The event contains a NCM configuration ID. */
    NCM_SESSION_EVENT_CONTENT_TYPE_RESULT,                  /*!< @brief  The event contains a SYSTEM_STATUS result. */
    NCM_SESSION_EVENT_CONTENT_TYPE_PMHANDLE,                /*!< @brief  The event contains a Port Mapping Handle. */
    NCM_SESSION_EVENT_CONTENT_TYPE_IPHANDLE,                /*!< @brief  The event contains a IP Address Handle. */
    NCM_SESSION_EVENT_CONTENT_TYPE_LASTVALUE                /*!< @brief  Last value. */
} NCM_SESSION_EventContentType_t;


/*!
 * @brief Listener for a session events.
 *
 * @par Description:
 *  This listener is called when an event occurs on the network configuration.
 *  To not block NCM, this function shall :
 *  @li not use any NCM function.
 *  @li manage the event in another thread.
 *
 * @param[in] sHandle       Handle for the client to qualify listener from the component.
 * @param[in] sEvent        Pointer to the @ref NCM_SESSION_Event_t notified.
 * @param[in] sUserContext  Pointer to an user context given during the session creation with NCM_SESSION_CreateSession().
 *
 * @see NCM_SESSION_MonitorEvents(), NCM_SESSION_CreateSession()
 *
 * @code
 *  void my_Listener(NCM_SESSION_Handle_t sHandle, NCM_SESSION_Event_t *sEvents, void *userContext)
 *  {
 *      NCM_SESSION_Event_t   *l_p_events = sEvents;
 *
 *     switch(l_p_events->events)
 *     {
 *         case (NCM_SESSION_EVENT_TYPE_GLOBAL_NET_UNSET):
 *         {
 *             / *
 *               * This function will create another thread and disconnect to its server
 *               * in the thread in order to not block NCM.
 *               * /
 *             disconnect_to_my_server();
 *             break;
 *         }
 *         case (NCM_SESSION_EVENT_TYPE_GLOBAL_NET_SET):
 *         {
 *             / *
 *               * This function will create another thread and reconnect to its server
 *               * in the thread in order to not block NCM.
 *               * /
 *             reconnect_to_my_server();
 *             break;
 *         }
 *         case (NCM_SESSION_EVENT_TYPE_NCM_CONFIG_AVAILABLE):
 *         {
 *             / *
 *               * This function will create another thread and open the conf
 *               * in the thread in order to not block NCM.
 *               * /
 *             open_Config(sHandle, l_p_events->ncm_event_u.config);
 *             break;
 *         }
 *         default:
 *         {
 *             printf("Ignore this events.\n");
 *             printf("Should not happen as we subscrire only to event we want.\n");
 *             break;
 *         }
 *     }
 *  }
 * @endcode
 */
typedef void (*NCM_SESSION_Listener_t) (
        NCM_SESSION_Handle_t          sHandle,
        NCM_SESSION_Event_t         * sEvents,
        void                        * sUserContext);


/*! @} */ /* NCM_EVENT */

/*!
 *  @addtogroup NCM_CONFIG
 *  @{
 */

#define NCM_FILTER_ALL_ENTRIES      (0x00000000U)      /*!< @brief Return all entries. */
#define NCM_FILTER_IPV4_ENTRIES     (0x00000001U)      /*!< @brief Return IPv4 entries. */
#define NCM_FILTER_IPV6_ENTRIES     (0x00000002U)      /*!< @brief Return IPv6 entries. */
#define NCM_FILTER_REACHABLES_ENTRIES     (0x00000004U)      /*!< @brief Return reachable entries. */
#define NCM_FILTER_DHCP_ENTRIES           (0x00000008U)      /*!< @brief Return DHCP entries. */
#define NCM_FILTER_AUTO_IP_ENTRIES        (0x00000010U)      /*!< @brief Return auto-IP or stateless autoconfig entries. */
#define NCM_FILTER_STATIC_ENTRIES         (0x00000020U)      /*!< @brief Return static entries. */
#define NCM_FILTER_PPP_ENTRIES            (0x00000040U)      /*!< @brief Return PPP entries. */

#define NCM_FILTER_GLOBAL_ENTRIES           (0x00000100U)
#define NCM_FILTER_LINKLOCAL_ENTRIES        (0x00000200U)
#define NCM_FILTER_LOOPBACK_ENTRIES         (0x00000400U)

#define NCM_FILTER_IPV6_GLOBAL_ENTRIES      (NCM_FILTER_GLOBAL_ENTRIES|NCM_FILTER_IPV6_ENTRIES)
#define NCM_FILTER_IPV6_LINKLOCAL_ENTRIES   (NCM_FILTER_LINKLOCAL_ENTRIES|NCM_FILTER_IPV6_ENTRIES)
#define NCM_FILTER_IPV6_LOOPBACK_ENTRIES    (NCM_FILTER_LOOPBACK_ENTRIES|NCM_FILTER_IPV6_ENTRIES)


/*!
 * @addtogroup  NCM_INTERFACE
 * @{
 */

/*!
 * @brief
 *  IP address in string format.
 *
 * @par Description:
 *  Its maximum size @e INET6_ADDRSTRLEN (48) is defined in the file @e netinet/in.h as described in the Posix Subset.
 *  For IPv4 address (family INET), the string shall be in the standard IPv4 dotted-decimal form (ddd.ddd.ddd.ddd). \n
 *  For IPv6 address (family INET6), the string shall be in one of the following standard IPv6 text forms: \n
 * \n
 *      1. The  preferred form is "x:x:x:x:x:x:x:x" , where the �x� s are the hexadecimal values of the eight 16-bit pieces of the address.
 *         Leading zeros in individual fields can be omitted, but there shall be at least one numeral in every field. \n
 * \n
 *      2. A string of contiguous zero fields in the preferred  form  can  be shown as "::" . The "::" can only appear once in an address.
 *         Unspecified addresses ( "0:0:0:0:0:0:0:0" ) may be represented simply as "::". \n
 * \n
 *      3. A third form that is sometimes more convenient when dealing with a mixed environment of IPv4 and IPv6 nodes is "x:x:x:x:x:x:d.d.d.d",
 *         where the �x� s are the hexadecimal values of the six high-order 16-bit pieces of the address, and the �d� s are the decimal values
 *         of the four low-order 8-bit pieces of the address (standard IPv4 representation)
 *
 * @note  A more extensive description of the standard representations of IPv6 addresses can be found in RFC 2373. \n
 * \n
 *            (This is an extract from the "man inet_pton")
 *
 */
typedef char NCM_AddressString_t[INET6_ADDRSTRLEN];

/*!
 * @defgroup NCM_IF_ADDRESSES IP addresses of network interfaces
 * @brief Functions, structures and types to manage the interface addresses.
 * @addtogroup  NCM_IF_ADDRESSES
 * @{
 */

/*!
 * @brief Interface IP Address.
 *
 * @par Description:
 * This structure contains:
 * @li address      Local IP address which is embedded in @e struct @e sockaddr_in or @e struct @e sockaddr_in6 depending on the family address.
 *                  The byte order must be in network order. So functions like htonl/ntohl should be used.
 * @li destination  Peer IP address of a Point-to-Point interface which embeds a sockaddr_in or a sockaddr_in6 depending on the family address. Reserved for PPP interfaces.
 * @li prefixLength Length of the local address prefix.
 *
 * @see NCM_IF_GetAddresses(), NCM_IF_AddAddress(), NCM_IF_DelAddress(), NCM_IF_DHCP_GetLease()
 *
 */
typedef struct
{
    struct sockaddr_storage address;      /*!< @brief Local IP address. */
    struct sockaddr_storage destination;  /*!< @brief Peer IP address. Reserved for PPP interfaces. */
    uint32_t                prefixLength; /*!< @brief Length of the local address prefix. */
} NCM_IF_Address_t ;

/*! @} */ /* NCM_IF_ADDRESSES */

/*!
 * @defgroup NCM_IF_STATISTICS Interface statistics
 * @brief Functions, structures and types to manage interface statistics.
 * @addtogroup  NCM_IF_STATISTICS
 * @{
 */

/*!
 * @brief
 *  Interface Statistics structure.
 *
 * @see NCM_IF_GetStats(), NCM_IF_ResetStats()
 *
 */
typedef struct {
  struct
    {
        uint32_t    bytes;          /*!< @brief Number of bytes transmitted. */
        uint32_t    packetsSent;    /*!< @brief Number of packets sent. */
        uint32_t    packetErrors;   /*!< @brief Number of erroneous transmissions. */
        uint32_t    packetsDropped; /*!< @brief Number of packets dropped due to the transmission queue being full. */
        uint32_t    collisions;     /*!< @brief Number of collisions on transmission. */
    } tx;
    struct
    {
        uint32_t    bytes;           /*!< @brief Number of bytes received. */
        uint32_t    packetsReceived; /*!< @brief Number of packets received. */
        uint32_t    packetErrors;    /*!< @brief Number of erroneous receptions. */
        uint32_t    packetsDropped;  /*!< @brief Number of packets dropped due to the receive queue being full. */
        uint32_t    multicast;       /*!< @brief Number of multicast packets received. */
    } rx;
} NCM_IF_Stats_t ;

/*! @} */ /* NCM_IF_STATISTICS */

/*!
 * @defgroup NCM_IF_FLAGS Flags of network interfaces
 * @brief Functions, structures and types to manage interface flags.
 * @addtogroup  NCM_IF_FLAGS
 * @{
 */


/*!
 * @brief
 *  Get the flags for a given interface.
 *
 * @see NCM_IF_GetFlags(), NCM_IF_SetFlags()
 *
 */
typedef uint32_t NCM_IF_Flags_t;

#define NCM_IF_FLAG_UP              (0x0001U) /*!< @brief Administrative status: UP is present means that system administrator wants the interface to be active. */
#define NCM_IF_FLAG_BROADCAST       (0x0002U) /*!< @brief Interface supports broadcast traffic. */
#define NCM_IF_FLAG_DEBUG           (0x0004U) /*!< @brief Internal debugging flag. */
#define NCM_IF_FLAG_LOOPBACK        (0x0008U) /*!< @brief Loopback interface. */
#define NCM_IF_FLAG_POINTOPOINT     (0x0010U) /*!< @brief Point-to-point link. */
#define NCM_IF_FLAG_RUNNING         (0x0040U) /*!< @brief Operating status: resources have been allocated. */
#define NCM_IF_FLAG_NOARP           (0x0080U) /*!< @brief ARP/NDP protocols are disable. */
#define NCM_IF_FLAG_PROMISC         (0x0100U) /*!< @brief Promiscuous mode is enable. */
#define NCM_IF_FLAG_ALLMULTI        (0x0200U) /*!< @brief All multicast packets are received (no filter). */
#define NCM_IF_FLAG_MULTICAST       (0x8000U) /*!< @brief Interface supports multicast traffic. */

/*! @} */ /* NCM_IF_FLAGS */

/*!
 * @defgroup NCM_IF_HWADDRESS Hardware address of network interfaces
 * @brief Functions, structures and types to get the interface hardware address.
 * @addtogroup  NCM_IF_HWADDRESS
 * @{
 */

/*!
 * @brief
 *
 * @sa
 *   NCM_IF_GetHWAddress()
 */
/*!
 * @enum NCM_HWAddress_type_t
 * @brief Hardware Address type.
 * @par Description
 *  Enumeration defining the different type of hardware address. These values would be used in
 *  the field NCM_IF_HWAddress_t::addressType of the structure NCM_IF_HWAddress_t.
 * @li @ref NCM_IF_HW_ADDR_TYPE_ETHERNET : Ethernet address (MAC one).
 *
 * @see NCM_IF_GetHWAddress(), NCM_IF_HWAddress_t
 *
 */
typedef enum
{
    NCM_IF_HW_ADDR_TYPE_UNDEF = 0,/*!< @brief Undefined */
    NCM_IF_HW_ADDR_TYPE_ETHERNET, /*!< @brief The hardware address is an Ethernet one (MAC address). */
    NCM_IF_HW_ADDR_TYPE_LASTVALUE /*!< @brief Last value */
} NCM_HWAddress_type_t;

/*!
 * @brief Hardware Address.
 *
 * @par Description:
 * This structure contains:
 * @li @e addressType  Type of hardware address.
 * @li @e u.ethernet   Ethernet (MAC) address (if addressType is @ref NCM_IF_HW_ADDR_TYPE_ETHERNET).
 *
 * @see NCM_IF_GetHWAddress(), NCM_HWAddress_type_t
 *
 */
typedef struct
{
    NCM_HWAddress_type_t addressType; /*!< @brief Type of hardware address. */
    union{
        uint8_t ethernet[6]; /*!< @brief Ethernet (MAC) address (if addressType is @ref NCM_IF_HW_ADDR_TYPE_ETHERNET). */
    } address;
} NCM_IF_HWAddress_t;

/*! @} */ /* NCM_IF_HWADDRESS */

/*!
 * @defgroup NCM_IF_MTU MTU of network interfaces
 * @brief Functions, structures and types to manage the interface MTU.
 * @addtogroup  NCM_IF_MTU
 * @{
 */

/*!
 * @brief MTU Maximum transfer unit type.
 *
 * @see NCM_IF_GetMTU(), NCM_IF_SetMTU()
 *
 */
typedef uint32_t NCM_IF_MTU_t;

/*! @} */ /* MCN_IF_MTU */

/*!
 * @defgroup NCM_IF_LINK Transport physical settings of network interfaces
 * @brief Functions, structures and types to manage the transport physical settings of network interfaces.
 * @addtogroup  NCM_IF_LINK
 * @{
 */

#define NCM_IF_TRANSPORT_PHYSICAL_SPEED_UNDEFINED               (0x00000000U) /*!< @brief Transport physical speed of Ethernet link: Undefined. */
#define NCM_IF_TRANSPORT_PHYSICAL_SPEED_ETHERNET_10BASE_T       (0x00000001U) /*!< @brief Transport physical speed of Ethernet link: 10baseT. */
#define NCM_IF_TRANSPORT_PHYSICAL_SPEED_ETHERNET_100BASE_TX     (0x00000002U) /*!< @brief Transport physical speed of Ethernet link: 100baseTX. */
#define NCM_IF_TRANSPORT_PHYSICAL_SPEED_ETHERNET_1000BASE_T     (0x00000004U) /*!< @brief Transport physical speed of Ethernet link: 1000baseT. */
#define NCM_IF_TRANSPORT_PHYSICAL_SPEED_ETHERNET_1000BASE_TX    NCM_IF_TRANSPORT_PHYSICAL_SPEED_ETHERNET_1000BASE_T /*!< @deprecated Typo mistake on the name of the speed: 1000baseT @brief DEPRECATED Transport physical speed of Ethernet link: 1000baseT. */
#define NCM_IF_TRANSPORT_PHYSICAL_SPEED_AUTO                    (0x00000008U) /*!< @brief Transport physical speed of Ethernet link: Auto. */

#define NCM_IF_TRANSPORT_PHYSICAL_DUPLEX_UNDEFINED              (0x00000000U) /*!< @brief Transport physical duplex: Undefined. */
#define NCM_IF_TRANSPORT_PHYSICAL_DUPLEX_HALF                   (0x00000001U) /*!< @brief Transport physical duplex: Half-duplex. */
#define NCM_IF_TRANSPORT_PHYSICAL_DUPLEX_FULL                   (0x00000002U) /*!< @brief Transport physical duplex: Full-duplex. */
#define NCM_IF_TRANSPORT_PHYSICAL_DUPLEX_AUTO                   (0x00000004U) /*!< @brief Transport physical duplex: Auto-negotiate. */

/*!
 * @brief Entry which, describes settings of the physical transport:
 *  @li @e speed is to describe the speed of the physical transport.
 *               The possible values are @ref NCM_IF_TRANSPORT_PHYSICAL_SPEED_ETHERNET_10BASE_T "NCM_IF_TRANSPORT_PHYSICAL_SPEED_*".
 *  @li @e duplex is to describe the duplex of the physical transport.
 *                The possible values are @ref NCM_IF_TRANSPORT_PHYSICAL_DUPLEX_HALF "NCM_IF_TRANSPORT_PHYSICAL_DUPLEX_*".
 *
 * @see NCM_IF_GetTransportPhysicalStatus()
 *
 */
typedef struct
{
    uint32_t speed; /*!< @brief Transport physical speed.
                     * The possible values are @ref NCM_IF_TRANSPORT_PHYSICAL_SPEED_ETHERNET_10BASE_T "NCM_IF_TRANSPORT_PHYSICAL_SPEED_*".
                     */
    uint32_t duplex; /*!< @brief Transport physical duplex.
                      * The possible values are @ref NCM_IF_TRANSPORT_PHYSICAL_DUPLEX_HALF "NCM_IF_TRANSPORT_PHYSICAL_DUPLEX_*".
                      */
} NCM_IF_TransportPhysicalSettings_t;

/*! @} */ /* MCN_IF_LINK */

/*!
 * @defgroup NCM_IF_DHCP DHCP client
 * @brief Functions, structures and types to manage the DHCP client.
 * @addtogroup  NCM_IF_DHCP
 * @{
 */

/*!
 * @brief DHCP Options.
 *
 * @par Description:
 *  Bitmask of DHCP Options flags:
 *  @li @ref NCM_DHCP_GATEWAY : Configure the gateway (default route).
 *  @li @ref NCM_DHCP_DNS : Configure the DNS primary and secondary server addresses.
 *
 * @see NCM_IF_DHCP_NegotiateLease(), NCM_IF_DHCP_GetLease()
 *
 */
#if 0
 *  @li @ref NCM_DHCP_HOSTNAME : Configure the host name.
 *  @li @ref NCM_DHCP_DOMAINNAME : Configure the domain name.
#endif
typedef uint32_t NCM_DHCPFlags_t;
#define NCM_DHCP_DEFAULT                 (0x00000000U)        /*!< @brief Use the default DHCP options */
#define NCM_DHCP_GATEWAY                 (0x00000001U)        /*!< @brief Configure the default gateway */
#define NCM_DHCP_DNS                     (0x00000002U)        /*!< @brief Configure the DNS */
#if 0
#define NCM_DHCP_HOSTNAME                (0x00000004U)        /*!< @brief Configure the host name */
#define NCM_DHCP_DOMAINNAME              (0x00000008U)        /*!< @brief Configure the domain name */
#endif

/*! @} */ /* NCM_IF_DHCP */

/*!
 * @defgroup NCM_IF_PPP Point-to-Point Protocol
 * @brief Functions, structures and types to manage the Point-to-Point Protocol.
 * @addtogroup  NCM_IF_PPP
 * @{
 */

/*! @brief Number of stop bits */
typedef enum
{
    NCM_PPP_STOP_BITS_UNDEF = 0,  /*!< @brief Undefined */
    NCM_PPP_STOP_BITS_DON_T_CARE, /*!< @brief In case of a soft modem, stop bits do not matter */
    NCM_PPP_STOP_BITS_0_5,        /*!< @brief Number of stop bits = 0.5 */
    NCM_PPP_STOP_BITS_1,          /*!< @brief Number of stop bits = 1   */
    NCM_PPP_STOP_BITS_1_5,        /*!< @brief Number of stop bits = 1.5 */
    NCM_PPP_STOP_BITS_2,          /*!< @brief Number of stop bits = 2   */
    NCM_PPP_STOP_BITS_LASTVALUE   /*!< @brief Last Value */
} NCM_PPP_StopBits_t;


/*! @brief Type of parity */
typedef enum
{
    NCM_PPP_PARITY_UNDEF = 0,     /*!< @brief Undefined */
    NCM_PPP_PARITY_DON_T_CARE,    /*!< @brief In case of a soft modem, parity does not matter */
    NCM_PPP_PARITY_NONE,          /*!< @brief No parity  */
    NCM_PPP_PARITY_ODD,           /*!< @brief Odd        */
    NCM_PPP_PARITY_EVEN,          /*!< @brief Even       */
    NCM_PPP_PARITY_LASTVALUE      /*!< @brief Last Value */
} NCM_PPP_Parity_t;


/*! @brief Number of data bits */
typedef enum
{
    NCM_PPP_DATA_BITS_UNDEF = 0,  /*!< @brief Undefined */
    NCM_PPP_DATA_BITS_DON_T_CARE, /*!< @brief In case of a soft modem, data bits do not matter */
    NCM_PPP_DATA_BITS_7,          /*!< @brief Number of data bits = 7 */
    NCM_PPP_DATA_BITS_8,          /*!< @brief Number of data bits = 8 */
    NCM_PPP_DATA_BITS_LASTVALUE   /*!< @brief Last Value */
} NCM_PPP_DataBits_t;


/*! @brief Type of flow control */
typedef enum
{
    NCM_PPP_FLOW_CONTROL_UNDEF = 0,  /*!< @brief Undefined */
    NCM_PPP_FLOW_CONTROL_NONE,       /*!< @brief No Flow control */
    NCM_PPP_FLOW_CONTROL_XON_XOFF,   /*!< @brief Flow control with Xon/Xoff */
    NCM_PPP_FLOW_CONTROL_RTS_CTS,    /*!< @brief Flow control with RTS/CTS  */
    NCM_PPP_FLOW_CONTROL_DSR_DTR,    /*!< @brief Flow control with DSR/DTR  */
    NCM_PPP_FLOW_CONTROL_LASTVALUE   /*!< @brief Last Value */
} NCM_PPP_FlowControl_t;


/*! @brief Define baudrates */
typedef enum
{
    NCM_PPP_BAUDRATE_UNDEF = 0,   /*!< @brief Undefined */
    NCM_PPP_BAUDRATE_DON_T_CARE,  /*!< @brief In case of a soft modem, baud rate does not matter */
    NCM_PPP_BAUDRATE_100,         /*!< @brief    100 bauds */
    NCM_PPP_BAUDRATE_300,         /*!< @brief    300 bauds */
    NCM_PPP_BAUDRATE_600,         /*!< @brief    600 bauds */
    NCM_PPP_BAUDRATE_1200,        /*!< @brief   1200 bauds */
    NCM_PPP_BAUDRATE_2400,        /*!< @brief   2400 bauds */
    NCM_PPP_BAUDRATE_4800,        /*!< @brief   4800 bauds */
    NCM_PPP_BAUDRATE_9600,        /*!< @brief   9600 bauds */
    NCM_PPP_BAUDRATE_19200,       /*!< @brief  19200 bauds */
    NCM_PPP_BAUDRATE_38400,       /*!< @brief  38400 bauds */
    NCM_PPP_BAUDRATE_57600,       /*!< @brief  57600 bauds */
    NCM_PPP_BAUDRATE_115200,      /*!< @brief 115200 bauds */
    NCM_PPP_BAUDRATE_230400,      /*!< @brief 230400 bauds */
    NCM_PPP_BAUDRATE_460800,      /*!< @brief 460800 bauds */
    NCM_PPP_BAUDRATE_LASTVALUE    /*!< @brief Last Value */
} NCM_PPP_Baudrate_t;


/*! @brief Types of TTY peripheral */
typedef enum
{
    NCM_PPP_TTY_PERIPHERAL_UNDEF = 0,   /*!< @brief Undefined */
    NCM_PPP_TTY_PERIPHERAL_DON_T_CARE,  /*!< @brief We do not matter which peripheral we are talking to */
    NCM_PPP_TTY_PERIPHERAL_SERIAL_LINE, /*!< @brief We are connected to the remote via a straight serial line */
    NCM_PPP_TTY_PERIPHERAL_MODEM,       /*!< @brief We are connected to a modem */
    NCM_PPP_TTY_PERIPHERAL_LASTVALUE    /*!< @brief Last Value */
} NCM_PPP_TTYPeriph_t;

/* Flags which indicate the compression we want to active. */
#define     NCM_PPP_COMPRESSION_BSD     (0x01U) /*!< @brief Indicate whether we want to activate the BSD-Compress compression. */
#define     NCM_PPP_COMPRESSION_DEFLATE (0x02U) /*!< @brief Indicate whether we want to activate the Deflate compression. */
#define     NCM_PPP_COMPRESSION_AC      (0x04U) /*!< @brief Indicate whether we want to activate the Address/Control compression in both directions (send and receive). */
#define     NCM_PPP_COMPRESSION_CP      (0x08U) /*!< @brief Indicate whether we want to activate the Compression Control Protocol negotiation. */
#define     NCM_PPP_COMPRESSION_PF      (0x10U) /*!< @brief Indicate whether we want to activate the Protocol Field Compression negotiation in both receive and transmit direction. */
#define     NCM_PPP_COMPRESSION_VJ      (0x20U) /*!< @brief Indicate whether we want to activate the Van Jacobson style TCP/IP header compression in both receive and transmit direction. */

/* Flags which indicate the option we want to negotiate. */
#define     NCM_PPP_IPCP_DEFAULT_ROUTE  (0x01U) /*!< @brief Indicate whether we want a default route to be created when the ppp connection is established. */
#define     NCM_PPP_IPCP_DNS_SERVERS    (0x02U) /*!< @brief Indicate whether we want the DNS server addresses to set when the ppp connection is established. */

/*!
 * @brief Flags to list the supported PPP Compressions.
 *
 * @par Description:
 *  Zero or more flags @ref NCM_PPP_COMPRESSION_BSD "NCM_PPP_COMPRESSION_*". This is used in the structure NCM_PPP_PPPConfiguration.
 *
 * @see NCM_PPP_Open(), NCM_PPP_PPPConfiguration_t
 *
 */
typedef uint8_t NCM_PPP_Compressions_t;

/*!
 * @brief Flags to list the Wanted IPCP Options.
 *
 * @par Description:
 *  Zero or more flags @ref NCM_PPP_IPCP_DEFAULT_ROUTE "NCM_PPP_IPCP_*". This is used in the structure NCM_PPP_IPConfiguration.
 *
 * @see NCM_PPP_Open(), NCM_PPP_IPConfiguration_t
 *
 */
typedef uint8_t NCM_PPP_IPCPOptions_t;



/*! @brief The NCM_PPP_TTYConfiguration structure is used to specify serial line configuration (either soft or hard).
 *
 * @see NCM_PPP_Open()
 *
 */
typedef struct
{
    char                * Name;         /*!< @brief Specify the name of the device we want to communicate with (for example "/dev/nds/modem0"). */
    NCM_PPP_StopBits_t    StopBits;     /*!< @brief Specify how many stop bits we need to talk on the serial line. */
    NCM_PPP_Parity_t      Parity;       /*!< @brief Specify the parity used to configure the line. */
    NCM_PPP_DataBits_t    DataBits;     /*!< @brief Specify the size of characters on this serial line. */
    NCM_PPP_FlowControl_t FlowControl;  /*!< @brief Select the flow control. */
    char                  XOn;          /*!< @brief Valid when the Software Flow Control is enabled.
                                                     Represent the byte used to activate the flow control. */
    char                  XOff;         /*!< @brief Valid when the Software Flow Control is enabled.
                                                     Represent the byte used to deactivate the flow control. */
    NCM_PPP_TTYPeriph_t   ModemLine;    /*!< @brief To handle DCD : local mode versus modem mode.
                                                     Specify whether we want to handle modem specific signals. */
} NCM_PPP_TTYConfiguration_t;


/*! @brief The NCM_PPP_ChatConfiguration structure is used to specify the chat sequence (either in a file or in a buffer).
 *
 * @see NCM_PPP_Open()
 *
 */
typedef struct
{
    char              * ChatSequence; /*!< @brief Define the Chat Sequence or the file path of the file where the Chat sequence can be found. */
    bool                IsFilePath;   /*!< @brief Indicate if the ChatSequence field points to a file path or point to a buffer. */
} NCM_PPP_ChatConfiguration_t;


/*! @brief The NCM_PPP_UserConfiguration structure is used to set user parameters like the user name and the password for the authentication.
 *
 * @see NCM_PPP_Open()
 *
 */
typedef struct
{
    char     * UserName;        /*!< @brief The user name used for the authentication. */
    char     * ChapSecrets;     /*!< @brief This field is used if the server requires CHAP authentication. */
    char     * AusDomain;       /*!< @brief This field contains the domain to append to the field #UserName. */
    char     * PapSecrets;      /*!< @brief This field is used if the server requires PAP authentication. */
    bool       IsFilePath;      /*!< @brief Indicate if the ChapSecrets and PapSecrets fields point to a file path or point to a buffer. */
} NCM_PPP_UserConfiguration_t;


/*! @brief The NCM_PPP_PPPConfiguration structure is used to set PPP parameters like asyncmap bitmask, several compressions...
 *
 * @see NCM_PPP_Open()
 *
 */
typedef struct
{
    uint32_t Asyncmap;                      /*!< @brief Describe which control characters cannot be successfully received over the serial line. */
    NCM_PPP_Compressions_t  Compressions;   /*!< @brief O or more (@ref NCM_PPP_COMPRESSION_BSD " compression flags" to indicate which compression we want. */
    uint8_t  Debug;                         /*!< @brief Indicate which debug level we want. Traces are generated on the STB debug port. 0 or negative means no debug information.
                                                           The greater the value, the more traces are generated. Their meaning is stack-dependant. */
    uint8_t  Bytes_nr;                      /*!< @brief Byte value used for BSD or Deflate Compression. If this field is to set to (0xFF), the default value is used */
    uint8_t  Bytes_nt;                      /*!< @brief Byte value used for BSD or Deflate Compression. If this field is to set to (0xFF), the default value is used */
} NCM_PPP_PPPConfiguration_t;


/*! @brief Dial type .
 *
 * @see NCM_PPP_DialTypeSet(), NCM_PPP_DialTypeGet()
 *
 */
typedef enum
{
  NCM_PPP_DIAL_TYPE_UNDEF = 0, /*!< @brief Undefined */
  NCM_PPP_DIAL_TYPE_PULSE,     /*!< @brief Pulse dial */
  NCM_PPP_DIAL_TYPE_TONE,      /*!< @brief Tone dial */
  NCM_PPP_DIAL_TYPE_LASTVALUE  /*!< @brief Last value */
} NCM_PPP_DialType_t;


#define NCM_PPP_DIAL_PREFIX_MAX_LEN  18U  /*!< Length of the dial prefix : 17 characters (+ NULL character) as specified in WPDS of WP 687 */

/*! @brief Dial prefix .
 *
 * @see NCM_PPP_DialPrefixSet(), NCM_PPP_DialPrefixGet()
 *
 */
typedef char NCM_PPP_DialPrefix_t [NCM_PPP_DIAL_PREFIX_MAX_LEN];

/*! @brief The NCM_PPP_PhoneNumbers structure is used to set the phone numbers to dial for connecting to the server */
typedef struct
{
    uint32_t    NbPhoneNumbers; /*!< @brief Number of Phone Numbers in the list (All phone numbers are null terminated strings). */
    char     ** PhoneNumber;    /*!< @brief The list of phone numbers that PPP shall try to dial */
    NCM_PPP_DialType_t   DialType;   /*!< @brief Dialing type : pulse or tone. */
} NCM_PPP_PhoneNumbers_t;

/*! @brief Define the IP configuration.
 *
 * @see NCM_PPP_Open()
 *
 */
typedef struct
{
    uint32_t                MRU;            /*!< @brief Set the MRU [Maximum Receive Unit] value. */
    uint32_t                MTU;            /*!< @brief Set the MTU [Maximum Transmit Unit] value. */
    NCM_PPP_IPCPOptions_t   IPCPOptions;    /*!< @brief 0 or more (@ref NCM_PPP_IPCP_DEFAULT_ROUTE "IPCP Option flags") which we want to negotiate. */
} NCM_PPP_IPConfiguration_t;

/*!
 * @brief The NCM_PPP_AppConfiguration structure is used to provide
 *  the application id, provider id, InstanceId and the Terminal Id.
 *
 *  @see NCM_PPP_APPLICATION_ID_UNKNOWN, NCM_PPP_PROVIDER_ID_UNKNOWN,
 *  NCM_PPP_INSTANCE_ID_UNKNOWN, NCM_PPP_TERMINAL_ID_UNKNOWN, NCM_PPP_Open(), NCM_PPP_ExtentedOpen()
 */
typedef struct
{
    uint32_t ApplicationId;		/*!< @brief Provides the application id to be passed to CA */
    uint32_t ProviderId;        /*!< @brief Provides the provider id to be passed to CA */
	uint32_t InstanceId;		/*!< @brief Instance ID (when same application runs more than once at a time on the same terminal).
								            If not applicable, this parameter may be set to @ref NCM_PPP_INSTANCE_ID_UNKNOWN */
	uint32_t TerminalId;		/*!< @brief Terminal ID. If unknown, this parameter may be set to @ref NCM_PPP_TERMINAL_ID_UNKNOWN */
} NCM_PPP_AppConfiguration_t;

/*!
 * @brief Default values for InstanceId and TerminalId members in  NCM_PPP_AppConfiguration
 *
 * @see NCM_PPP_AppConfiguration_t, NCM_PPP_Open()
 *
 */
#define 	NCM_PPP_APPLICATION_ID_UNKNOWN	  (0xFFFFFFFFU) /*!< @brief Default value for ApplicationId */
#define 	NCM_PPP_PROVIDER_ID_UNKNOWN		  (0xFFFFFFFFU) /*!< @brief Default value for ProviderId */
#define 	NCM_PPP_INSTANCE_ID_UNKNOWN 	  (0xFFFFFFFFU) /*!< @brief Default value for InstanceId */
#define 	NCM_PPP_TERMINAL_ID_UNKNOWN		  (0xFFFFFFFFU) /*!< @brief Default value for TeminalId */

/*! @} */ /* NCM_IF_PPP */

/*! @} */ /* NCM_INTERFACE */

/*!
 * @defgroup NCM_ROUTES IP routes
 * @brief Functions, structures and types to manage IP routes.
 * @addtogroup  NCM_ROUTES
 * @{
 */

#define NCM_ROUTE_FLAG_NET              (0x00000001U) /*!< @brief Destination contains a network address.
                                                        *   The flag is exclusive with the flag @ref NCM_ROUTE_FLAG_HOST.
                                                        */
#define NCM_ROUTE_FLAG_HOST             (0x00000002U) /*!< @brief Destination contains a host address.
                                                        *   The flag is exclusive with the flag @ref NCM_ROUTE_FLAG_NET.
                                                        */
#define NCM_ROUTE_FLAG_GATEWAY          (0x00000004U) /*!< @brief Gateway field is to be used. */
#define NCM_ROUTE_FLAG_INTERFACE        (0x00000010U) /*!< @brief Interface field is to be used. */

/*!
 * @brief Entry which, describes a route:
 *  @li @e flags allows to know which, fields are filled in. This is a bitmask of the following flags:
 *      - @ref NCM_ROUTE_FLAG_NET : This flag and @ref NCM_ROUTE_FLAG_HOST are exclusive.
 *      - @ref NCM_ROUTE_FLAG_HOST : This flag and @ref NCM_ROUTE_FLAG_NET are exclusive.
 *      - @ref NCM_ROUTE_FLAG_GATEWAY
 *      - @ref NCM_ROUTE_FLAG_INTERFACE
 *  @li @e destination is an IP address which, is the destination of the route.
 *  @li @e netmask is the bit mask which, is used to get the network address.
 *  @li @e gateway is the address of the router which, is the next hop.
 *  @li @e interface is the output interface.
 *
 * @see NCM_ROUTES_AddRoute, NCM_ROUTES_DelRoute(), NCM_ROUTES_GetEntries()
 *
 */
typedef struct
{
    uint32_t                   flags;       /*!< @brief Flags (@ref NCM_ROUTE_FLAG_NET "NCM_ROUTE_FLAG_*") which allow to know which fields are filled in. */
    struct sockaddr_storage    destination; /*!< @brief Destination address of the route if @ref NCM_ROUTE_FLAG_HOST is set or
                                                        destination network of the route if @ref NCM_ROUTE_FLAG_NET is set. */
    struct sockaddr_storage    netmask;     /*!< @brief Network mask of @p destination. Valid only if @ref NCM_ROUTE_FLAG_NET is set. */
    struct sockaddr_storage    gateway;     /*!< @brief Gateway address. Valid only if @ref NCM_ROUTE_FLAG_GATEWAY is set. */
    NCM_IF_Name_t              interface;   /*!< @brief Outgoing interface. Valid only if @ref NCM_ROUTE_FLAG_INTERFACE is set. */
} NCM_Route_t;

/*! @} */ /* NCM_ROUTES */

/*!
 * @defgroup NCM_DNS DNS
 * @brief Functions, structures and types to manage DNS server addresses, host and domain name.
 * @addtogroup  NCM_DNS
 * @{
 */

#if 0
/*!
 * @brief
 *  Fully qualified domain name. Its maximum size @e HOST_NAME_MAX is defined in the file @e limits.h as described in the Posix Subset.
 */
typedef char NCM_DNS_HostName_t[HOST_NAME_MAX];
#endif

/*! @} */ /* NCM_DNS */


/*!
 * @addtogroup  NCM_INTERFACE
 * @{
 */


/*!
 * @defgroup NCM_IP IP Layer
 * @brief Functions, structures and types to manage IP layer protocol.
 * @addtogroup  NCM_IP
 * @{
 */

/*!
 * @brief Type used to store the addressing type of an interface. It could be one of the following value @ref NCM_ADDRESSING_TYPE_UNCONFIGURED "NCM_ADDRESSING_TYPE_*"
 *
 * @see NCM_IP_GetAddressingType()
 *
 */
typedef uint32_t NCM_IF_AddressingType_t;

#define NCM_ADDRESSING_TYPE_UNCONFIGURED    (0x00000000U)   /*!< @brief No IP address on this interface. */
#define NCM_ADDRESSING_TYPE_DHCP            (0x00000001U)   /*!< @brief The IP address is obtained using the DHCP mechanism. */
#define NCM_ADDRESSING_TYPE_STATIC          (0x00000002U)   /*!< @brief The IP address is manually set. */
#define NCM_ADDRESSING_TYPE_AUTO_IP         (0x00000004U)   /*!< @brief The IP address is set by Auto-IP mechanism. NOT YET IMPLEMENTED. */
#define NCM_ADDRESSING_TYPE_PPP             (0x00000008U)   /*!< @brief The IP address is set by PPP mechanism. */

/*!
* @brief Type used to store the addressing type of an interface. It could be one of the following value @ref NCM_ADDRESS_STATE_UNDEF "NCM_ADDRESS_STATE_*"
*
* @see NCM_IF_GetAddressState ()
*
*/
typedef enum {
    NCM_ADDRESS_STATE_UNDEF           = (0U), /*!< @brief Not used. */
    NCM_ADDRESS_STATE_NORMAL,                 /*!< @brief The address is normal. */
    NCM_ADDRESS_STATE_TENTATIVE,              /*!< @brief The address has not yet completed the Duplicated Address Detection protocol. */

    NCM_ADDRESS_STATE_DUPLICATED,             /*!< @brief The address is already in use on the network. */
    NCM_ADDRESS_STATE_DEPRECATED,             /*!< @brief The address lifetime has expired. */
    NCM_ADDRESS_STATE_LASTVALUE,              /*!< @brief Not used */
} NCM_IP_AddressState_t;


typedef uint16_t    NCM_Port_t;     /*!< @brief Type used for port number. */

typedef uint32_t    NCM_Time_t;     /*!< @brief Type used for time value in seconds. */

typedef uint32_t    NCM_Protocol_t; /*!< @brief Type used to store the protocol such as @ref NCM_PROTOCOL_UDP "NCM_PROTOCOL_*". */

#define NCM_PROTOCOL_UDP                (0x00000001U)   /*!< @brief UDP protocol. */
#define NCM_PROTOCOL_TCP                (0x00000002U)   /*!< @brief TCP protocol. */
#define NCM_PROTOCOL_SCTP               (0x00000004U)   /*!< @brief SCTP protocol. */


#define NCM_IP_ADDRESS_CHECK_RESERVED   0x00000001U /*!< @brief Return false if the address is 0.0.0.0 or ::0 or 255.255.255.255 or ffff:ffff:ffff:ffff:ffff:ffff:ffff:ffff */
#define NCM_IP_ADDRESS_CHECK_AUTO_IP    0x00000002U /*!< @brief Return false if the address is in the 169.254.0.0/16 range (always true if the address is IPv6) */
#define NCM_IP_ADDRESS_CHECK_MULTICAST  0x00000004U /*!< @brief Return false if the address is multicast range */



typedef uint32_t NCM_IP_AUTOCONF_Options_t;

#define NCM_IP_AUTOCONF_OPTION_NONE    (0x00000000U)	/*< @brief no option for autoconf. */

/*! @} */ /* NCM_IP */


/*!
 * @defgroup NCM_WIFI WIFI Support
 * @brief Functions, structures and types to manage WIFI layer protocol.
 */

/*!
 * @defgroup NCM_DHCP_SERVER DHCP Server Support
 * @brief Functions, structures and types to manage DHCP server.
 */

/*!
 * @defgroup NCM_CABLELINK Cable link layer
 * @brief Functions, structures and types to manage the Cable link interfaces.
 */

/*!
 * @defgroup NCM_WANIP Wide Area Network Internet Protocol layer
 * @brief Functions, structures and types to manage the WAN IP interfaces.
 */

/*!
 * @defgroup NCM_DHCP_ALG DHCP Application Layer Gateway Support
 * @brief Functions, structures and types to manage DHCP ALG protocol.
 */

/*!
 * @brief Type used to indicate the interface type.
 */
typedef enum {
    NCM_IF_TYPE_UNDEF       = (0U),     /*!< @brief  Not used */
    NCM_IF_TYPE_ETH,                    /*!< @brief  This is an Ethernet interface. */
    NCM_IF_TYPE_DOCSIS,                 /*!< @brief  This is a DOCSIS interface. */
    NCM_IF_TYPE_WIFI,                   /*!< @brief  This is a Wifi interface. */
    NCM_IF_TYPE_MOCA,                   /*!< @brief  This is a MoCA interface. */
    NCM_IF_TYPE_BRIDGE,                 /*!< @brief  This is a Bridge interface. */
    NCM_IF_TYPE_PPP,                    /*!< @brief  This is a PPP interface. */
    
#if 0
    NCM_IF_TYPE_ADSL,                   /*!< @brief  Not yet supported. */
    NCM_IF_TYPE_ETHOA,                  /*!< @brief  Not yet supported. */
    NCM_IF_TYPE_PPPOA,                  /*!< @brief  Not yet supported. */
    NCM_IF_TYPE_PPPOE,                  /*!< @brief  Not yet supported. */
    NCM_IF_TYPE_PPPOS,                  /*!< @brief  Not yet supported. */
    NCM_IF_TYPE_IPOA,                   /*!< @brief  Not yet supported. */
    NCM_IF_TYPE_VLAN,                   /*!< @brief  Not yet supported. */
    NCM_IF_TYPE_TUNNELING_OVER_IPV4,    /*!< @brief  Not yet supported. */
    NCM_IF_TYPE_TUNNELING_OVER_IPV6,    /*!< @brief  Not yet supported. */
    NCM_IF_TYPE_IEEE1394,               /*!< @brief  Not yet supported. */
    NCM_IF_TYPE_HDMI,                   /*!< @brief  Not yet supported. */
    NCM_IF_TYPE_USB,                    /*!< @brief  Not yet supported. */
#endif
    NCM_IF_TYPE_LASTVALUE,              /*!< @brief  Not used */
} NCM_IF_Type_t;


/*!
 * @brief Type used to indicate the access method of the interface.
 */
typedef uint32_t NCM_IF_AccessMethod_t;

#define NCM_IF_ACCESS_METHOD_LOCAL          (0x00000001U)    /*!< @brief  The interface is locally managed. */
#define NCM_IF_ACCESS_METHOD_NGI            (0x00000002U)    /*!< @brief  The interface is managed through the Network Gateway Interface. */
#define NCM_IF_ACCESS_METHOD_UPNP           (0x00000004U)    /*!< @brief  The interface is managed through UPnP. */
#if 0
#define NCM_IF_ACCESS_METHOD_NCM_PROXY      (0x00000008U)    /*!< @brief  The interface is managed through the NCM Proxy interface. */
#endif
#define NCM_IF_ACCESS_ALL_METHODS           (0x00000000U)    /*!< @brief  No access methods filter. */


/*!
 * @brief  Length in bytes of an URL string, including the zero termination.
 */
#define NCM_URL_SIZE     (256U)

/*!
 * @brief
 *  Array containing an URL.
 *
 * @par Description:
 *  The maximum size of the URL array is defined by @e NCM_URL_SIZE.
 */
typedef char NCM_URL_t[NCM_URL_SIZE];


/*! @} */ /* NCM_INTERFACE */

/*! @} */ /* NCM_CONFIG */

/*! @} */ /* NCM_SESSION */

/*! @} */ /* NCM_SERVER */

#ifdef __cplusplus
}
#endif

#endif /* NCM_TYPES_H */
