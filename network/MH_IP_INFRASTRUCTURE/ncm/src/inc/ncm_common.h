#ifndef _NCM_COMMON_H_
#define _NCM_COMMON_H_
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



/**************************/
/*        Include         */
/**************************/

#include <errno.h>
#include <sys/socket.h>
#ifdef NCM_DEBUG
#include <assert.h>
#endif

#include <ncm_log.h>
#include <ncm_itc.h>

/***************************************************************************
 *          Defines
 ***************************************************************************/

/*! @brief  NCM assertion */
#ifdef NCM_DEBUG
#if 0
/* It seems that the assert leads to a abord signal which corrupts the call stack. */
#define NCM_COMMON_ASSERT( exp )   assert( exp )
#else
#define NCM_COMMON_ASSERT( exp )   do { if(! (exp) ){uint32_t i=1U; i /= (1U - i);} } while (0)
#endif
#else
#define NCM_COMMON_ASSERT( exp )
#endif

#define NCM_COMMON_UNUSED_PARAM( param )    (void)param


/***************************************************************************
 *          Structures
 ***************************************************************************/

/*! @brief  Structure type containing event information. */
typedef struct
{
    NCM_SESSION_EventType_t         event_type;             /*<! @brief  Event type. */
    NCM_SESSION_EventContentType_t  event_subscr_content;   /*<! @brief  Content of the event that must be passed when calling @ref NCM_SESSION_MonitorEvents. */
    NCM_SESSION_EventContentType_t  event_content;          /*<! @brief  Content of the received event. */
} ncm_event_info_t;


/***************************************************************************
 *          Global variables
 ***************************************************************************/


/*! @brief  Global variable containing events information. */
extern ncm_event_info_t g_ncm_event_info[];

/***************************************************************************
 *          Memory related Functions / macros
 ***************************************************************************/

#define NCM_COMMON_ALLOC(SIZE,MEM_POOL)          MEMMAN_API_AllocStaticP(MEM_POOL, SIZE)
#ifdef NCM_DEBUG
#define NCM_COMMON_FREE(HDL,MEM_POOL)			\
    do { \
        SYSTEM_STATUS ll_memman_st = MEMMAN_API_FreeStaticP(MEM_POOL, HDL); \
        if (!SYSTEM_STATUS_IS_OK(ll_memman_st)) \
        { \
            NCM_LOG_ERROR(("Failed to free the pointer %#lx: %#lx.", \
                        HDL, ll_memman_st)); \
        } \
    } while(0)
#else
#define NCM_COMMON_FREE(HDL,MEM_POOL)            (void)MEMMAN_API_FreeStaticP(MEM_POOL, HDL)
#endif

#define NCM_COMMON_REALLOC(HDL, SIZE,MEM_POOL)   MEMMAN_API_ReallocStaticP(MEM_POOL, HDL, SIZE);




/***************************************************************************
 *          Functions / macros
 ***************************************************************************/

/*! @brief  Macro returning true is the event type is valid. */
#define NCM_SESSION_EVENT_IS_VALID( eventType )             \
        (((eventType > NCM_SESSION_EVENT_TYPE_UNDEF) && (eventType < NCM_SESSION_EVENT_TYPE_LASTVALUE)) ? true : false)

/*! @brief  Macro returning the type of content @ref NCM_SESSION_EVENT_CONTENT_UNDEF for a given event. */
#define NCM_SESSION_EVENT_GET_CONTENT_TYPE( eventType )     \
        ((NCM_SESSION_EVENT_IS_VALID(eventType))            \
            ? g_ncm_event_info[eventType].event_content : NCM_SESSION_EVENT_CONTENT_TYPE_UNDEF)

/*! @brief  Macro returning the type of subscription content @ref NCM_SESSION_EVENT_CONTENT_UNDEF for a given event. */
#define NCM_SESSION_EVENT_GET_SUBSCR_CONTENT_TYPE( eventType )  \
        ((NCM_SESSION_EVENT_IS_VALID(eventType))                \
            ? g_ncm_event_info[eventType].event_subscr_content : NCM_SESSION_EVENT_CONTENT_TYPE_UNDEF)

#define CONTENT_OPTIONAL( eventContent )   ((NCM_SESSION_EventContentType_t)(0x80000000U | (uint32_t)eventContent))   /*<! @brief  Return the content of the event during subscription when it is optional. INTERNAL USE ONLY. */


size_t ncm_common_get_msg_real_size(const ncm_ipc_msg_t *msg);


#define NCM_COMMON_ADDRESS_REJECT_ANY        0x00000001U /*!< @brief Return false if the address is 0.0.0.0 or ::0  */
#define NCM_COMMON_ADDRESS_REJECT_BROADCAST  0x00000002U /*!< @brief Return false if the address is 255.255.255.255 or ffff:ffff:ffff:ffff:ffff:ffff:ffff:ffff */
#define NCM_COMMON_ADDRESS_REJECT_AUTO_IP    0x00000004U /*!< @brief Return false if the address is in the 169.254.0.0/16 range (always true if the address is IPv6) */
#define NCM_COMMON_ADDRESS_REJECT_MULTICAST  0x00000008U /*!< @brief Return false if the address is multicast range */


bool ncm_common_check_sockaddr_storage(
        const struct sockaddr_storage * address,
        uint32_t flags);

#define NCM_COMMON_BOOL_TO_STR( bVal ) ((bVal)?"true":"false")

#define NCM_COMMON_BOOL_TO_ENABLE_STR( bVal ) ((bVal)?"enable":"disable")

#define NCM_COMMON_BOOL_TO_UP_STR( bVal ) ((bVal)?"up":"down")

#define NCM_COMMON_BOOL_TO_ADDED_STR( bVal ) ((bVal)?"added":"deleted")

#define NCM_COMMON_BOOL_TO_UINT8( bVal ) ((uint8_t)((bVal)? 1U : 0U))
#define NCM_COMMON_UINT8_TO_BOOL( uVal ) ((0U == uVal)? false : true)

void ncm_common_sockaddr_storage_set_any(
        struct sockaddr_storage * address);

SYSTEM_STATUS ncm_common_inet_pton(
        int af,
        const char * addr_str,
        struct sockaddr_storage * addr);

SYSTEM_STATUS ncm_common_display_sockaddr_storage(
        const struct sockaddr_storage * address,
        char * string,
        size_t size);


#ifndef DIAG_RELEASE

/*! @brief  This function convert an event type into a readable string.
 * The returned buffer is static and must be used immediately, and not freed.
 */
const char *ncm_common_event_itos(NCM_SESSION_EventType_t event);


/*! @brief  This function convert an event into a readable string with the type and content.
 * The returned buffer is static and must be used immediately, and not freed.
 */
const char *ncm_common_event_to_string(const NCM_SESSION_Event_t * event);


/*! @brief  This function convert a DHCP ALG status into a readable string.
 * The returned buffer is static and must be used immediately, and not freed.
 */
const char *ncm_common_dhcp_alg_status_itos(NCM_DHCP_ALG_Status_t status);


/*! @brief  This function convert a Wifi encryption type into a readable string.
 * The returned buffer is static and must be used immediately, and not freed.
 */
const char *ncm_common_wifi_encryption_type_itos(NCM_Wifi_EncryptionType_t encryptionType);


#define ncm_common_bool_to_str( bool ) ( (bool) ? "true" : "false" )

#define ncm_common_enabled_to_str( enabled ) ( (enabled) ? "enabled" : "disabled" )


/*! @brief  This function convert an addressing type into a readable string.
 * The returned buffer is static and must be used immediately, and not freed.
 */
const char *ncm_common_addressing_type_itos(NCM_IF_AddressingType_t addressingType);

const char * ncm_common_ip_address_state_itos(
        uint32_t state);

/* Macro printing the last errno message. */
#define NCM_COMMON_PRINT_ERRNO( )                                           \
    do {                                                                    \
        int ll_errno = errno;                                               \
        char ll_err_msg[NCM_STRERROR_R_BUFFER_SIZE];                        \
        memset(ll_err_msg, 0, NCM_STRERROR_R_BUFFER_SIZE);                  \
        (void)strerror_r(ll_errno, ll_err_msg, NCM_STRERROR_R_BUFFER_SIZE); \
        NCM_LOG_ERROR(("errno: %#x \"%s\".", ll_errno, ll_err_msg));        \
    } while (0)

#define NCM_COMMON_DISPLAY_SOCKADDR_STORAGE( address, prefixLength, params_or_info )    \
    do                                                              \
    {                                                               \
        char ll_addr[INET6_ADDRSTRLEN];                             \
        (void)ncm_common_display_sockaddr_storage((address), ll_addr, sizeof(ll_addr)); \
                                                                    \
        NCM_LOG_##params_or_info(("address     : %s/%lu.", ll_addr, prefixLength)); \
    } while (0)

#define NCM_COMMON_DISPLAY_ADDRESS( ifAddress , params_or_info )    \
    do                                                              \
    {                                                               \
        char ll_addr[INET6_ADDRSTRLEN];                             \
        ncm_common_display_sockaddr_storage(&((ifAddress)->address), ll_addr, sizeof(ll_addr)); \
                                                                    \
        NCM_LOG_##params_or_info(("address     : %s/%lu.", ll_addr, (ifAddress)->prefixLength)); \
        if ((ifAddress)->destination.ss_family != 0U)               \
        {                                                           \
            ncm_common_display_sockaddr_storage(&((ifAddress)->destination), \
                    ll_addr, sizeof(ll_addr));                      \
            NCM_LOG_##params_or_info(("destination : %s.", ll_addr)); \
        }                                                           \
        else                                                        \
        {                                                           \
            NCM_LOG_##params_or_info(("destination : No address.")); \
        }                                                           \
    } while (0)

#define NCM_COMMON_DISPLAY_ROUTE( route , params_or_info )          \
    do                                                              \
    {                                                               \
        char ll_addr[INET6_ADDRSTRLEN];                             \
                                                                    \
        ncm_common_display_sockaddr_storage(&((route)->destination), ll_addr, sizeof(ll_addr)); \
                                                                    \
        NCM_LOG_##params_or_info(("flags       : %#x.", (route)->flags)); \
        NCM_LOG_##params_or_info(("destination : %s.", ll_addr));   \
        if (((route)->flags & NCM_ROUTE_FLAG_NET) ==                \
                NCM_ROUTE_FLAG_NET)                                 \
        {                                                           \
            ncm_common_display_sockaddr_storage(&((route)->netmask), ll_addr, sizeof(ll_addr)); \
            NCM_LOG_##params_or_info(("netmask     : %s.", ll_addr)); \
        }                                                           \
        else if (((route)->flags & NCM_ROUTE_FLAG_HOST) ==          \
                NCM_ROUTE_FLAG_HOST)                                \
        {                                                           \
            NCM_LOG_##params_or_info(("netmask     : HOST."));      \
        }                                                           \
        else                                                        \
        {                                                           \
            NCM_LOG_ERROR(("UNKNOWN NETMASK."));                    \
        }                                                           \
        if (((route)->flags & NCM_ROUTE_FLAG_GATEWAY) ==            \
                NCM_ROUTE_FLAG_GATEWAY)                             \
        {                                                           \
            ncm_common_display_sockaddr_storage(&((route)->gateway), ll_addr, sizeof(ll_addr)); \
            NCM_LOG_##params_or_info(("gateway     : %s.", ll_addr)); \
        }                                                           \
        if (((route)->flags & NCM_ROUTE_FLAG_INTERFACE) ==          \
                NCM_ROUTE_FLAG_INTERFACE)                           \
        {                                                           \
            NCM_LOG_##params_or_info(("interface   : %s.", (route)->interface)); \
        }                                                           \
    } while (0)


#define NCM_COMMON_TRANSLATE_CONF_TO_STRING(ConfName)               \
    ((ConfName == NCM_CONFIG_CURRENT)?"CURRENT":                    \
     ((ConfName == NCM_CONFIG_NEW)?"NEW":                           \
     ((ConfName == NCM_CONFIG_DEFAULT_FACTORY)?"DEFAULT_FACTORY":   \
      ((ConfName == NCM_CONFIG_BOOT)?"BOOT":"UNKNOWN"))))


#if 0 /* Activate this once display function is available for monitored event. */
#define NCM_COMMON_DISPLAY_EVENT( event , params_or_info , is_from_server ) \
    do                                                              \
    {                                                               \
        NCM_LOG_##params_or_info(("Event type: %s",                 \
                ncm_common_event_to_string(event)));                \
    } while(0)
#else
#define NCM_COMMON_DISPLAY_EVENT( event , params_or_info , is_from_server ) \
    do                                                              \
    {                                                               \
        switch (event.events)                                       \
        {                                                           \
            case NCM_SESSION_EVENT_TYPE_ETHERNET_CABLE_PLUGGED:     \
            case NCM_SESSION_EVENT_TYPE_ETHERNET_CABLE_UNPLUGGED:   \
            case NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_SET:         \
            case NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_UNSET:       \
            case NCM_SESSION_EVENT_TYPE_IP_CONFIG_UP:               \
            case NCM_SESSION_EVENT_TYPE_IP_CONFIG_DOWN:             \
            case NCM_SESSION_EVENT_TYPE_INTERFACE_REMOVED:          \
            case NCM_SESSION_EVENT_TYPE_INTERFACE_ADDED:            \
            case NCM_SESSION_EVENT_TYPE_MOCA_NODE_JOINED:           \
            case NCM_SESSION_EVENT_TYPE_MOCA_NODE_DROPPED:          \
            {                                                       \
                NCM_LOG_##params_or_info(("Event type: %s, interface: \"%s\"", \
                            ncm_common_event_itos(event.events),    \
                            event.ncm_event_u.interface));          \
                break;                                              \
            }                                                       \
            case NCM_SESSION_EVENT_TYPE_NCM_CONFIG_AVAILABLE:       \
            {                                                       \
                NCM_LOG_##params_or_info(("Event type: %s, event config: \"%s\"",   \
                            ncm_common_event_itos(event.events),    \
                            NCM_COMMON_TRANSLATE_CONF_TO_STRING(event.ncm_event_u.config))); \
                break;                                              \
            }                                                       \
            case NCM_SESSION_EVENT_TYPE_NCM_CONFIG_APPLIED:         \
            {                                                       \
                if (is_from_server)                                 \
                {                                                   \
                    NCM_LOG_##params_or_info(("Event type: %s, event result: %#x", \
                            ncm_common_event_itos(event.events),    \
                            event.ncm_event_u.result));             \
                }                                                   \
                else                                                \
                {                                                   \
                    NCM_LOG_##params_or_info(("Event type: %s, event config: \"%s\"", \
                            ncm_common_event_itos(event.events),    \
                            NCM_COMMON_TRANSLATE_CONF_TO_STRING(event.ncm_event_u.config))); \
                }                                                   \
                break;                                              \
            }                                                       \
            case NCM_SESSION_EVENT_TYPE_PPP_ERROR:                  \
            {                                                       \
                if (is_from_server)                                 \
                {                                                   \
                    NCM_LOG_##params_or_info(("Event type: %s, event result: %#x", \
                            ncm_common_event_itos(event.events),    \
                            event.ncm_event_u.result));             \
                }                                                   \
                else                                                \
                {                                                   \
                    NCM_LOG_##params_or_info(("Event type: %s, event interface: \"%s\"", \
                            ncm_common_event_itos(event.events),    \
                            event.ncm_event_u.interface));          \
                }                                                   \
                break;                                              \
            }                                                       \
            case NCM_SESSION_EVENT_TYPE_GLOBAL_NET_SET:             \
            case NCM_SESSION_EVENT_TYPE_GLOBAL_NET_UNSET:           \
            {                                                       \
                NCM_LOG_##params_or_info(("Event type: %s, family: IPv4 ", \
                            ncm_common_event_itos(event.events)    \
                            )); \
                break;                                              \
            }                                                       \
            case NCM_SESSION_EVENT_TYPE_GLOBAL_NET_V6_SET:          \
            case NCM_SESSION_EVENT_TYPE_GLOBAL_NET_V6_UNSET:        \
            {                                                       \
                NCM_LOG_##params_or_info(("Event type: %s, family: IPv6 ", \
                            ncm_common_event_itos(event.events)     \
                            ));                                     \
                break;                                              \
            }                                                       \
            case NCM_SESSION_EVENT_TYPE_IP_DUPLICATE_ADDRESS_DETECTED: \
            {                                                       \
                NCM_LOG_##params_or_info(("Event type: %s, event handle: %#x", \
                        ncm_common_event_itos(event.events),        \
                        event.ncm_event_u.addressHandle));          \
                break;                                              \
            }                                                       \
            case NCM_SESSION_EVENT_TYPE_UNDEF:                      \
            case NCM_SESSION_EVENT_TYPE_NONE:                       \
            case NCM_SESSION_EVENT_TYPE_LASTVALUE:                  \
            default:                                                \
            {                                                       \
                NCM_LOG_##params_or_info(("Event type: %s",         \
                        ncm_common_event_itos(event.events)));      \
                break;                                              \
            }                                                       \
        }                                                           \
    } while (0)
#endif


/*! @brief  Print the PM fields. */
#define NCM_COMMON_DISPLAY_PORTMAPPING( portMapping, params_or_info )           \
    do {                                                                        \
        char addr_str[256];                                                     \
        NCM_LOG_##params_or_info(("\t.ifName = \"%s\"", (portMapping)->ifName));           \
        NCM_LOG_##params_or_info(("\t.description = \"%s\"", (portMapping)->description)); \
        NCM_LOG_##params_or_info(("\t.externalPort = %u", (portMapping)->externalPort));   \
        (void)ncm_common_display_sockaddr_storage(                              \
                    &(portMapping)->internalClient,                             \
                    addr_str,                                                   \
                    sizeof(addr_str));                                          \
        NCM_LOG_##params_or_info(("\t.internalClient = %s", addr_str));         \
        NCM_LOG_##params_or_info(("\t.internalPort = %u", (portMapping)->internalPort));   \
        NCM_LOG_##params_or_info(("\t.leaseDuration = %u", (portMapping)->leaseDuration)); \
        NCM_LOG_##params_or_info(("\t.protocol = %u", (portMapping)->protocol));           \
        (void)ncm_common_display_sockaddr_storage(                              \
                        &(portMapping)->remoteHost,                             \
                        addr_str,                                               \
                        sizeof(addr_str));                                      \
        NCM_LOG_##params_or_info(("\t.remoteHost = %s", addr_str));             \
    } while (0)


#define NCM_COMMON_DISPLAY_WIFI_BSSID( BSSID, params_or_info )                  \
    do {                                                                        \
        NCM_LOG_##params_or_info(("\t.BSSID = %x:%x:%x:%x:%x:%x",               \
                        (BSSID)->hwaddr[0], (BSSID)->hwaddr[1], (BSSID)->hwaddr[2], (BSSID)->hwaddr[3], (BSSID)->hwaddr[4], (BSSID)->hwaddr[5]));   \
    } while(0)

#else
#define NCM_COMMON_PRINT_ERRNO( )

#define NCM_COMMON_DISPLAY_SOCKADDR_STORAGE( address, prefixLength, params_or_info )

#define NCM_COMMON_DISPLAY_ADDRESS( ifAddress , params_or_info )

#define NCM_COMMON_DISPLAY_ROUTE( route , params_or_info )

#define NCM_COMMON_DISPLAY_EVENT( event , params_or_info , is_from_server )

#define NCM_COMMON_DISPLAY_PORTMAPPING( route , params_or_info )

#define NCM_COMMON_DISPLAY_WIFI_BSSID( BSSID, params_or_info )
#endif


/* Mutex managing macros */

#define NCM_COMMON_MUTEX_INIT( mutex , mutex_name, ctx )            \
    do                                                              \
    {                                                               \
        SYSTEM_STATUS ll_status = SYSTEMUTIL_THR_MutexInit((mutex), NULL, (ctx));  \
        if ( !SYSTEM_STATUS_IS_OK( ll_status ) )                    \
        {                                                           \
            NCM_LOG_ERROR(("Failed to init the %s: %#x.",           \
                            (mutex_name), ll_status));              \
        }                                                           \
    } while(0)


#define NCM_COMMON_MUTEX_DESTROY( mutex , mutex_name )              \
    do                                                              \
    {                                                               \
        SYSTEM_STATUS ll_status = SYSTEMUTIL_THR_MutexDestroy((mutex));  \
        if ( !SYSTEM_STATUS_IS_OK( ll_status ) )                    \
        {                                                           \
            NCM_LOG_ERROR(("Failed to destroy the %s: %#x.",        \
                            (mutex_name), ll_status));              \
        }                                                           \
    } while(0)


#define NCM_COMMON_LOCK_MUTEX( mutex , mutex_name )                 \
    do                                                              \
    {                                                               \
        SYSTEM_STATUS ll_status = SYSTEMUTIL_THR_MutexLock((mutex));  \
        if ( !SYSTEM_STATUS_IS_OK( ll_status ) )                    \
        {                                                           \
            NCM_LOG_ERROR(("Failed to lock the %s: %#lx.",          \
                            (mutex_name), ll_status));              \
        }                                                           \
    } while(0)


#define NCM_COMMON_UNLOCK_MUTEX( mutex , mutex_name )               \
    do                                                              \
    {                                                               \
        SYSTEM_STATUS ll_status = SYSTEMUTIL_THR_MutexUnlock((mutex)); \
        if ( !SYSTEM_STATUS_IS_OK( ll_status ) )                    \
        {                                                           \
            NCM_LOG_ERROR(("Failed to unlock the %s: %#lx.",        \
                            (mutex_name), ll_status));              \
        }                                                           \
    } while(0)


#define NCM_COMMON_MIN(item1, item2) ((item1 < item2)? item1 : item2)
#define NCM_COMMON_MAX(item1, item2) ((item1 > item2)? item1 : item2)

/*! @brief  This macro check whether one or more bits are set in a bitfield. */
#define NCM_COMMON_BITFIELD_HAS_BIT_SET(bitfield, mask)  ((bitfield & mask) == mask)

/*! @brief  This macro check whether at least one bit is set in a bitfield. */
#define NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(bitfield, mask)  ((bitfield & mask) != 0U)

/*! @brief  This macro set one or more bits in a bitfield. */
#define NCM_COMMON_BITFIELD_SET_BIT(bitfield, mask)  do { bitfield |= mask; } while(0)

/*! @brief  This macro unset one or more bits in a bitfield. */
#define NCM_COMMON_BITFIELD_UNSET_BIT(bitfield, mask)  do { bitfield &= ~(mask); } while(0)

/*! @brief  Count the number of bits in a bitfield. */
uint32_t ncm_common_bitfield_get_nb_bits(uint32_t bitfield);


void ncm_common_fill_ipc_pm(
        ncm_ipc_msg_pm_t          * ipcPortMapping,
        const NCM_PortMapping_t   * portMapping);


void ncm_common_extract_ipc_pm(
        NCM_PortMapping_t         * portMapping,
        const ncm_ipc_msg_pm_t    * ipcPortMapping);

#endif /* _NCM_COMMON_H_ */
