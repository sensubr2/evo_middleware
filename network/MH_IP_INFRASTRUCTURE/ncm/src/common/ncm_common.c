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

#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <string.h>
#include <errno.h>

//#include <nds/xmcast.h>

#include <systemutil_tbx.h>

#include <ncm_common.h>
#include <ncm_itc.h>


/***************************************************************************
 *          Global variables
 ***************************************************************************/

/*! @brief  Global variable containing events information. */
ncm_event_info_t g_ncm_event_info[] = {
    {NCM_SESSION_EVENT_TYPE_UNDEF,                          NCM_SESSION_EVENT_CONTENT_TYPE_UNDEF,    NCM_SESSION_EVENT_CONTENT_TYPE_UNDEF},
    {NCM_SESSION_EVENT_TYPE_NONE,                           NCM_SESSION_EVENT_CONTENT_TYPE_NONE,     NCM_SESSION_EVENT_CONTENT_TYPE_NONE},
    {NCM_SESSION_EVENT_TYPE_ETHERNET_CABLE_PLUGGED,         NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME,   NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME},
    {NCM_SESSION_EVENT_TYPE_ETHERNET_CABLE_UNPLUGGED,       NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME,   NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME},
    {NCM_SESSION_EVENT_TYPE_PPP_ERROR,                      NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME,   NCM_SESSION_EVENT_CONTENT_TYPE_RESULT},
    {NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_SET,             NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME,   NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME},
    {NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_UNSET,           NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME,   NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME},
    {NCM_SESSION_EVENT_TYPE_GLOBAL_NET_SET,                 NCM_SESSION_EVENT_CONTENT_TYPE_NONE,     NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME},
    {NCM_SESSION_EVENT_TYPE_GLOBAL_NET_UNSET,               NCM_SESSION_EVENT_CONTENT_TYPE_NONE,     NCM_SESSION_EVENT_CONTENT_TYPE_NONE},
    {NCM_SESSION_EVENT_TYPE_NCM_CONFIG_AVAILABLE,           NCM_SESSION_EVENT_CONTENT_TYPE_CONFIG,   NCM_SESSION_EVENT_CONTENT_TYPE_CONFIG},
    {NCM_SESSION_EVENT_TYPE_NCM_CONFIG_APPLIED,             NCM_SESSION_EVENT_CONTENT_TYPE_NONE,     NCM_SESSION_EVENT_CONTENT_TYPE_RESULT},
    {NCM_SESSION_EVENT_TYPE_PORT_MAPPING_ADDED,             CONTENT_OPTIONAL(NCM_SESSION_EVENT_CONTENT_TYPE_PMHANDLE), NCM_SESSION_EVENT_CONTENT_TYPE_PMHANDLE},
    {NCM_SESSION_EVENT_TYPE_PORT_MAPPING_DELETED,           CONTENT_OPTIONAL(NCM_SESSION_EVENT_CONTENT_TYPE_PMHANDLE), NCM_SESSION_EVENT_CONTENT_TYPE_PMHANDLE},
    {NCM_SESSION_EVENT_TYPE_IP_CONFIG_UP,                   NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME,   NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME},
    {NCM_SESSION_EVENT_TYPE_IP_CONFIG_DOWN,                 NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME,   NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME},
    {NCM_SESSION_EVENT_TYPE_INTERFACE_REMOVED,              CONTENT_OPTIONAL(NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME), NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME},
    {NCM_SESSION_EVENT_TYPE_INTERFACE_ADDED,                CONTENT_OPTIONAL(NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME), NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME},
    {NCM_SESSION_EVENT_TYPE_WIFI_SCAN_COMPLETED,            NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME,   NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME},
    {NCM_SESSION_EVENT_TYPE_WIFI_CONNECTION_ESTABLISHED,    NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME,   NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME},
    {NCM_SESSION_EVENT_TYPE_WIFI_CONNECTION_DROPPED,        NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME,   NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME},
    {NCM_SESSION_EVENT_TYPE_WIFI_FAILED_NODEVICE,           NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME,   NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME},
    {NCM_SESSION_EVENT_TYPE_WIFI_WPS_REGISTRATION_SUCCESSFUL,           NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME,     NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME},
    {NCM_SESSION_EVENT_TYPE_WIFI_WPS_MULTIPLE_PBC_SESSIONS_DETECTED,    NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME,     NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME},
    {NCM_SESSION_EVENT_TYPE_WIFI_WPS_REGISTRATION_FAILED,   NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME,   NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME},
    {NCM_SESSION_EVENT_TYPE_WIFI_WPS_INVALID_PIN,           NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME,   NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME},
    {NCM_SESSION_EVENT_TYPE_WIFI_AP_STA_ASSOCIATED,         NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME,   NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME},
    {NCM_SESSION_EVENT_TYPE_WIFI_AP_STA_DISASSOCIATED,      NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME,   NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME},
    {NCM_SESSION_EVENT_TYPE_WIFI_DEVICE_CONNECTED,          NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME,   NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME},
    {NCM_SESSION_EVENT_TYPE_DHCP_ALG_SEARCH,                NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME,   NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME},
    {NCM_SESSION_EVENT_TYPE_DHCP_ALG_STATUS,                NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME,   NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME},
    {NCM_SESSION_EVENT_TYPE_TIME_SYNC_SUCCESS,              NCM_SESSION_EVENT_CONTENT_TYPE_NONE,     NCM_SESSION_EVENT_CONTENT_TYPE_NONE},
    {NCM_SESSION_EVENT_TYPE_TIME_SYNC_FAILURE,              NCM_SESSION_EVENT_CONTENT_TYPE_NONE,     NCM_SESSION_EVENT_CONTENT_TYPE_NONE},
    {NCM_SESSION_EVENT_TYPE_MOCA_NODE_JOINED,               NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME,   NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME},
    {NCM_SESSION_EVENT_TYPE_MOCA_NODE_DROPPED,              NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME,   NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME},
    {NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_V6_SET,          NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME,   NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME},
    {NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_V6_UNSET,        NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME,   NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME},
    {NCM_SESSION_EVENT_TYPE_GLOBAL_NET_V6_SET,              NCM_SESSION_EVENT_CONTENT_TYPE_NONE,     NCM_SESSION_EVENT_CONTENT_TYPE_NONE},
    {NCM_SESSION_EVENT_TYPE_GLOBAL_NET_V6_UNSET,            NCM_SESSION_EVENT_CONTENT_TYPE_NONE,     NCM_SESSION_EVENT_CONTENT_TYPE_NONE},
    {NCM_SESSION_EVENT_TYPE_IP_DUPLICATE_ADDRESS_DETECTED,  NCM_SESSION_EVENT_CONTENT_TYPE_IPHANDLE, NCM_SESSION_EVENT_CONTENT_TYPE_IPHANDLE}
#ifdef WP1564_1
    ,
    {NCM_SESSION_EVENT_TYPE_WANIP_INBOUND_SESSION_ADDED,    CONTENT_OPTIONAL(NCM_SESSION_EVENT_CONTENT_TYPE_WANIP_ISHANDLE),    NCM_SESSION_EVENT_CONTENT_TYPE_WANIP_ISHANDLE},
    {NCM_SESSION_EVENT_TYPE_WANIP_INBOUND_SESSION_DELETED,  CONTENT_OPTIONAL(NCM_SESSION_EVENT_CONTENT_TYPE_WANIP_ISHANDLE),    NCM_SESSION_EVENT_CONTENT_TYPE_WANIP_ISHANDLE}
#endif
};


/***************************************************************************
 *          Static variables definitions
 ***************************************************************************/


#ifndef DIAG_RELEASE
static char s_ncm_default_case_str[64];

static char *s_ncm_event_str_list[] =
{
    "NCM_SESSION_EVENT_TYPE_UNDEF",
    "NCM_SESSION_EVENT_TYPE_NONE",
    "NCM_SESSION_EVENT_TYPE_ETHERNET_CABLE_PLUGGED",
    "NCM_SESSION_EVENT_TYPE_ETHERNET_CABLE_UNPLUGGED",
    "NCM_SESSION_EVENT_TYPE_PPP_ERROR",
    "NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_SET",
    "NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_UNSET",
    "NCM_SESSION_EVENT_TYPE_GLOBAL_NET_SET",
    "NCM_SESSION_EVENT_TYPE_GLOBAL_NET_UNSET",
    "NCM_SESSION_EVENT_TYPE_NCM_CONFIG_AVAILABLE",
    "NCM_SESSION_EVENT_TYPE_NCM_CONFIG_APPLIED",
    "NCM_SESSION_EVENT_TYPE_PORT_MAPPING_ADDED",
    "NCM_SESSION_EVENT_TYPE_PORT_MAPPING_DELETED",
    "NCM_SESSION_EVENT_TYPE_IP_CONFIG_UP",
    "NCM_SESSION_EVENT_TYPE_IP_CONFIG_DOWN",
    "NCM_SESSION_EVENT_TYPE_INTERFACE_REMOVED",
    "NCM_SESSION_EVENT_TYPE_INTERFACE_ADDED",
    "NCM_SESSION_EVENT_TYPE_WIFI_SCAN_COMPLETED",
    "NCM_SESSION_EVENT_TYPE_WIFI_CONNECTION_ESTABLISHED",
    "NCM_SESSION_EVENT_TYPE_WIFI_CONNECTION_DROPPED",
    "NCM_SESSION_EVENT_TYPE_WIFI_FAILED_NODEVICE",
    "NCM_SESSION_EVENT_TYPE_WIFI_WPS_REGISTRATION_SUCCESSFUL",
    "NCM_SESSION_EVENT_TYPE_WIFI_WPS_MULTIPLE_PBC_SESSIONS_DETECTED",
    "NCM_SESSION_EVENT_TYPE_WIFI_WPS_REGISTRATION_FAILED",
    "NCM_SESSION_EVENT_TYPE_WIFI_WPS_INVALID_PIN",
    "NCM_SESSION_EVENT_TYPE_WIFI_AP_STA_ASSOCIATED",
    "NCM_SESSION_EVENT_TYPE_WIFI_AP_STA_DISASSOCIATED",
    "NCM_SESSION_EVENT_TYPE_WIFI_DEVICE_CONNECTED",
    "NCM_SESSION_EVENT_TYPE_DHCP_ALG_SEARCH",
    "NCM_SESSION_EVENT_TYPE_DHCP_ALG_STATUS",
    "NCM_SESSION_EVENT_TYPE_TIME_SYNC_SUCCESS",
    "NCM_SESSION_EVENT_TYPE_TIME_SYNC_FAILURE",
    "NCM_SESSION_EVENT_TYPE_MOCA_NODE_JOINED",
    "NCM_SESSION_EVENT_TYPE_MOCA_NODE_DROPPED",
    "NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_V6_SET",
    "NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_V6_UNSET",
    "NCM_SESSION_EVENT_TYPE_GLOBAL_NET_V6_SET",
    "NCM_SESSION_EVENT_TYPE_GLOBAL_NET_V6_UNSET",
    "NCM_SESSION_EVENT_TYPE_IP_DUPLICATE_ADDRESS_DETECTED"
#ifdef WP1564_1
    ,
    "NCM_SESSION_EVENT_TYPE_WANIP_INBOUND_SESSION_ADDED",
    "NCM_SESSION_EVENT_TYPE_WANIP_INBOUND_SESSION_DELETED"
#endif
};


static char *s_ncm_dhcp_alg_status_str_list[] =
{
    "NCM_DHCP_ALG_STATUS_UNDEF",
    "NCM_DHCP_ALG_STATUS_DISABLED",
    "NCM_DHCP_ALG_STATUS_SUCCESS",
    "NCM_DHCP_ALG_STATUS_FAILURE",
    "NCM_DHCP_ALG_STATUS_CONFLICT",
    "NCM_DHCP_ALG_STATUS_DISCONNECTED",
    "NCM_DHCP_ALG_STATUS_SEARCHING",
    "NCM_DHCP_ALG_STATUS_WIFI_PIN_PAIRING",
    "NCM_DHCP_ALG_STATUS_WIFI_PBC_PAIRING",
    "NCM_DHCP_ALG_STATUS_WIFI_ASSOCIATING",
    "NCM_DHCP_ALG_STATUS_LINK_ERROR"
};
#endif /* DIAG_RELEASE */

/***************************************************************************
 *          Public functions
 ***************************************************************************/

#ifndef DIAG_RELEASE
const char *ncm_common_event_itos(NCM_SESSION_EventType_t event)
{
    char * l_event_str = NULL;

    if ((event >= NCM_SESSION_EVENT_TYPE_UNDEF) && (event < NCM_SESSION_EVENT_TYPE_LASTVALUE)) {
        l_event_str = s_ncm_event_str_list[event];
    }
    else {
        snprintf(s_ncm_default_case_str, sizeof(s_ncm_default_case_str), "<unkown event %#x>", event);
        l_event_str = s_ncm_default_case_str;
    }
    return l_event_str;
}


const char *ncm_common_event_to_string(const NCM_SESSION_Event_t * event)
{
    static char s_event_str[128];

    switch (NCM_SESSION_EVENT_GET_CONTENT_TYPE(event->events))
    {
        case NCM_SESSION_EVENT_CONTENT_TYPE_IFNAME:
        {
            snprintf(s_event_str, sizeof(s_event_str), "\"%s\" on interface \"%s\"",
                    ncm_common_event_itos(event->events),
                    event->ncm_event_u.interface);
            break;
        }
        case NCM_SESSION_EVENT_CONTENT_TYPE_CONFIG:
        {
            snprintf(s_event_str, sizeof(s_event_str), "\"%s\" for config %#x",
                    ncm_common_event_itos(event->events),
                    event->ncm_event_u.config);
            break;
        }
        case NCM_SESSION_EVENT_CONTENT_TYPE_RESULT:
        {
            snprintf(s_event_str, sizeof(s_event_str), "\"%s\" with status %#x",
                    ncm_common_event_itos(event->events),
                    event->ncm_event_u.result);
            break;
        }
        case NCM_SESSION_EVENT_CONTENT_TYPE_PMHANDLE:
        {
            snprintf(s_event_str, sizeof(s_event_str), "\"%s\" on Port Mapping handle %#x",
                    ncm_common_event_itos(event->events),
                    event->ncm_event_u.portMappingHandle);
            break;
        }
        case NCM_SESSION_EVENT_CONTENT_TYPE_IPHANDLE:
        {
            snprintf(s_event_str, sizeof(s_event_str), "\"%s\" on IP address handle %#x",
                    ncm_common_event_itos(event->events),
                    event->ncm_event_u.addressHandle);
            break;
        }
#ifdef WP1564_1
        case NCM_SESSION_EVENT_CONTENT_TYPE_WANIP_ISHANDLE:
        {
            snprintf(s_event_str, sizeof(s_event_str), "\"%s\" on Inbound Session handle %#x",
                    ncm_common_event_itos(event->events),
                    event->ncm_event_u.inboundSessionHandle);
            break;
        }
#endif
        case NCM_SESSION_EVENT_CONTENT_TYPE_NONE:
        default:
        {
            snprintf(s_event_str, sizeof(s_event_str), "\"%s\"",
                    ncm_common_event_itos(event->events));
        }
    }
    return s_event_str;
}


const char *ncm_common_dhcp_alg_status_itos(NCM_DHCP_ALG_Status_t status)
{
    char *l_status_str = NULL;

    if ((status >= NCM_DHCP_ALG_STATUS_UNDEF) && (status < NCM_DHCP_ALG_STATUS_LASTVALUE)) {
        l_status_str = s_ncm_dhcp_alg_status_str_list[status];
    }
    else {
        snprintf(s_ncm_default_case_str, sizeof(s_ncm_default_case_str), "<unkown DHCP ALG status %#x>", status);
        l_status_str = s_ncm_default_case_str;
    }
    return l_status_str;
}


const char *ncm_common_wifi_encryption_type_itos(NCM_Wifi_EncryptionType_t encryptionType)
{
    char *l_encr_str = NULL;

    switch (encryptionType)
    {
        case NCM_WIFI_ENCRYPTION_UNDEF:
        {
            l_encr_str = "NCM_WIFI_ENCRYPTION_UNDEF";
            break;
        }
        case NCM_WIFI_ENCRYPTION_NONE:
        {
            l_encr_str = "NCM_WIFI_ENCRYPTION_NONE";
            break;
        }
        case NCM_WIFI_ENCRYPTION_UNSUPPORTED:
        {
            l_encr_str = "NCM_WIFI_ENCRYPTION_UNSUPPORTED";
            break;
        }
        case NCM_WIFI_ENCRYPTION_WEP64:
        {
            l_encr_str = "NCM_WIFI_ENCRYPTION_WEP64";
            break;
        }
        case NCM_WIFI_ENCRYPTION_WEP128:
        {
            l_encr_str = "NCM_WIFI_ENCRYPTION_WEP128";
            break;
        }
        case NCM_WIFI_ENCRYPTION_WPA:
        {
            l_encr_str = "NCM_WIFI_ENCRYPTION_WPA";
            break;
        }
        case NCM_WIFI_ENCRYPTION_WPA2:
        {
            l_encr_str = "NCM_WIFI_ENCRYPTION_WPA2";
            break;
        }
        default:
        {
            snprintf(s_ncm_default_case_str, sizeof(s_ncm_default_case_str), "<unknown encryption type %#x>", encryptionType);
            l_encr_str = s_ncm_default_case_str;
            break;
        }
    }
    return l_encr_str;
}


const char *ncm_common_addressing_type_itos(NCM_IF_AddressingType_t addressingType)
{
    char *l_addr_type_str = NULL;

    switch (addressingType)
    {
        case NCM_ADDRESSING_TYPE_UNCONFIGURED:
        {
            l_addr_type_str = "NCM_ADDRESSING_TYPE_UNCONFIGURED";
            break;
        }
        case NCM_ADDRESSING_TYPE_DHCP:
        {
            l_addr_type_str = "NCM_ADDRESSING_TYPE_DHCP";
            break;
        }
        case NCM_ADDRESSING_TYPE_STATIC:
        {
            l_addr_type_str = "NCM_ADDRESSING_TYPE_STATIC";
            break;
        }
        case NCM_ADDRESSING_TYPE_AUTO_IP:
        {
            l_addr_type_str = "NCM_ADDRESSING_TYPE_AUTO_IP";
            break;
        }
        case NCM_ADDRESSING_TYPE_PPP:
        {
            l_addr_type_str = "NCM_ADDRESSING_TYPE_PPP";
            break;
        }
        default:
        {
            snprintf(s_ncm_default_case_str, sizeof(s_ncm_default_case_str), "<unknown addressing type %#x>", addressingType);
            l_addr_type_str = s_ncm_default_case_str;
            break;
        }
    }
    return l_addr_type_str;
}


const char * ncm_common_ip_address_state_itos(
        uint32_t state)
{
    const char * l_str = NULL;
    static char s_unknown_state_str[64];

    switch (state)
    {
        case NCM_ADDRESS_STATE_UNDEF:
        {
            l_str = "NCM_ADDRESS_STATE_UNDEF";
            break;
        }
        case NCM_ADDRESS_STATE_NORMAL:
        {
            l_str = "NCM_ADDRESS_STATE_NORMAL";
            break;
        }
        case NCM_ADDRESS_STATE_DUPLICATED:
        {
            l_str = "NCM_ADDRESS_STATE_DUPLICATED";
            break;
        }
        case NCM_ADDRESS_STATE_TENTATIVE:
        {
            l_str = "NCM_ADDRESS_STATE_TENTATIVE";
            break;
        }
        case NCM_ADDRESS_STATE_DEPRECATED:
        {
            l_str = "NCM_ADDRESS_STATE_DEPRECATED";
            break;
        }
        case NCM_ADDRESS_STATE_LASTVALUE:
        {
            l_str = "NCM_ADDRESS_STATE_LASTVALUE";
            break;
        }
        default:
        {
            snprintf(s_unknown_state_str, sizeof(s_unknown_state_str), "<unknown address conf state %#x>", state);
            l_str = s_unknown_state_str;
        }
    }
    return l_str;
}
#endif


size_t ncm_common_get_msg_real_size(const ncm_ipc_msg_t *msg)
{
    size_t size;

    DIAG_DECLARE_FUNCTION("ncm_common_get_msg_real_size");

    switch(msg->type)
    {
        case CREATE_SESSION:
        case CREATE_SESSION_EX:
        case DESTROY_SESSION:
        case APPLY_CONF:
        case ABORT_APPLY:
        case COMMIT_CONF:
        case CLOSE_CONF:
        case DNS_GET_NB_SERVERS:
        case PPP_GET_OPT:
        case PPP_DIAL_TYPE_GET:
        case PPP_DIAL_PREFIX_GET:
        case IF_GET_DEFAULT_LAN_INTERFACE:
        case CREATE_ROUTE_HANDLE:
        {
            size = sizeof(ncm_ipc_msg_type_t);
            break;
        }
        case CREATE_SESSION_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_create_sess_resp_t);
            break;
        }
        case DESTROY_SESSION_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_destroy_sess_resp_t);
            break;
        }
        case MONITOR_EVENTS:
        {
            size = sizeof(ncm_ipc_msg_size_monitor_evts_t);
            break;
        }
        case MONITOR_EVENTS_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_monitor_evts_resp_t);
            break;
        }
        case NO_MONITOR_EVENTS:
        {
            size = sizeof(ncm_ipc_msg_size_no_monitor_evts_t);
            break;
        }
        case NO_MONITOR_EVENTS_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_no_monitor_evts_resp_t);
            break;
        }
        case SEND_EVENT:
        {
            size = sizeof(ncm_ipc_msg_size_send_event_t);
            break;
        }
        case OPEN_CONF:
        {
            size = sizeof(ncm_ipc_msg_size_open_conf_t);
            break;
        }
        case OPEN_CONF_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_open_conf_resp_t);
            break;
        }
        case APPLY_CONF_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_apply_conf_resp_t);
            break;
        }
        case ABORT_APPLY_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_abort_apply_resp_t);
            break;
        }
        case COMMIT_CONF_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_commit_conf_resp_t);
            break;
        }
        case CLOSE_CONF_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_close_conf_resp_t);
            break;
        }
        case ADD_ROUTE:
        case DEL_ROUTE:
        {
            size = sizeof(ncm_ipc_msg_size_route_t);
            break;
        }
        case ADD_ROUTE_RESP:
        case DEL_ROUTE_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_route_resp_t);
            break;
        }
        case ROUTES_GET_NB_ENTRIES:
        {
            size = sizeof(ncm_ipc_msg_size_route_get_nb_entries_t);
            break;
        }
        case ROUTES_GET_NB_ENTRIES_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_route_get_nb_entries_resp_t);
            break;
        }
        case ROUTES_GET_ENTRY:
        {
            size = sizeof(ncm_ipc_msg_size_route_get_entry_t);
            break;
        }
        case ROUTES_GET_ENTRY_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_route_get_entry_resp_t);
            break;
        }
        case DNS_GET_NB_SERVERS_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_dns_get_nb_servers_resp_t);
            break;
        }
        case DNS_GET_SERVER:
        {
            size = sizeof(ncm_ipc_msg_size_dns_get_srv_t);
            break;
        }
        case DNS_GET_SERVER_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_dns_get_srv_resp_t);
            break;
        }
        case DNS_GET_CURRENT_SERVERS:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(dns_get_current_servers);
            break;
        }
        case DNS_GET_CURRENT_SERVERS_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(dns_get_current_servers_resp);
            break;
        }
        case DNS_SET_NB_SERVERS:
        {
            size = sizeof(ncm_ipc_msg_size_dns_set_nb_servers_t);
            break;
        }
        case DNS_SET_NB_SERVERS_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_dns_set_nb_servers_resp_t);
            break;
        }
        case DNS_SET_SERVER:
        {
            size= sizeof(ncm_ipc_msg_size_dns_set_srv_t);
            break;
        }
        case DNS_SET_SERVER_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_dns_set_srv_resp_t);
            break;
        }
        case IP_GET_DNS_ADDRESSES:
        {
            size= sizeof(ncm_ipc_msg_size_ip_get_dns_addresses_t);
            break;
        }
        case IP_GET_DNS_ADDRESSES_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_ip_get_dns_addresses_resp_t);
            break;
        }

        case IP_GET_ADDRESSING_TYPE:
        {
            size= sizeof(ncm_ipc_msg_size_ip_get_addressing_type_t);
            break;
        }
        case IP_GET_ADDRESSING_TYPE_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_ip_get_addressing_type_resp_t);
            break;
        }
        case IF_GET_NB_ADDRESSES:
        {
            size = sizeof(ncm_ipc_msg_size_if_get_nb_addr_t);
            break;
        }
        case IF_GET_NB_ADDRESSES_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_if_get_nb_addr_resp_t);
            break;
        }
        case IF_GET_ADDRESS:
        {
            size = sizeof(ncm_ipc_msg_size_if_get_addr_t);
            break;
        }
        case IF_GET_ADDRESS_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_if_get_addr_resp_t);
            break;
        }
        case IF_ADD_ADDRESS:
        {
            size = sizeof(ncm_ipc_msg_size_if_add_addr_t);
            break;
        }
        case IF_ADD_ADDRESS_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_if_add_addr_resp_t);
            break;
        }
        case IF_DEL_ADDRESS:
        {
            size = sizeof(ncm_ipc_msg_size_if_del_addr_t);
            break;
        }
        case IF_DEL_ADDRESS_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_if_del_addr_resp_t);
            break;
        }
        case IF_SET_FLAGS:
        {
            size = sizeof(ncm_ipc_msg_size_if_set_flags_t);
            break;
        }
        case IF_SET_FLAGS_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_if_set_flags_resp_t);
            break;
        }
        case IF_GET_FLAGS:
        {
            size = sizeof(ncm_ipc_msg_size_if_get_flags_t);
            break;
        }
        case IF_GET_FLAGS_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_if_get_flags_resp_t);
            break;
        }
        case IF_GET_HWADDR:
        {
            size = sizeof(ncm_ipc_msg_size_if_get_hwaddr_t);
            break;
        }
        case IF_GET_HWADDR_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_if_get_hwaddr_resp_t);
            break;
        }
        case IF_RESET_STATS:
        {
            size = sizeof(ncm_ipc_msg_size_if_reset_stats_t);
            break;
        }
        case IF_RESET_STATS_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_if_reset_stats_resp_t);
            break;
        }
        case IF_GET_STATS:
        {
            size = sizeof(ncm_ipc_msg_size_if_get_stats_t);
            break;
        }
        case IF_GET_STATS_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_if_get_stats_resp_t);
            break;
        }
        case IF_SET_MTU:
        {
            size = sizeof(ncm_ipc_msg_size_if_set_mtu_t);
            break;
        }
        case IF_SET_MTU_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_if_set_mtu_resp_t);
            break;
        }
        case IF_GET_MTU:
        {
            size = sizeof(ncm_ipc_msg_size_if_get_mtu_t);
            break;
        }
        case IF_GET_MTU_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_if_get_mtu_resp_t);
            break;
        }
        case IF_GET_TRSP_PHYS_STAT:
        {
            size = sizeof(ncm_ipc_msg_size_if_get_trsp_phys_stat_t);
            break;
        }
        case IF_GET_TRSP_PHYS_STAT_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_if_get_trsp_phys_stat_resp_t);
            break;
        }
        case IF_DHCP_NEGO_LEASE:
        {
            size = sizeof(ncm_ipc_msg_size_if_dhcp_negolease_t);
            break;
        }
        case IF_DHCP_NEGO_LEASE_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_if_dhcp_negolease_resp_t);
            break;
        }
        case IF_DHCP6_NEGO_LEASE:
        {
            size = sizeof(ncm_ipc_msg_size_if_dhcp6_negolease_t);
            break;
        }
        case IF_DHCP6_NEGO_LEASE_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_if_dhcp6_negolease_resp_t);
            break;
        }
        case IF_DHCP_GET_LEASE:
        {
            size = sizeof(ncm_ipc_msg_size_if_dhcp_getlease_t);
            break;
        }
        case IF_DHCP_GET_LEASE_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_if_dhcp_getlease_resp_t);
            break;
        }
        case IF_DHCP6_GET_LEASE:
        {
            size = sizeof(ncm_ipc_msg_size_if_dhcp6_getlease_t);
            break;
        }
        case IF_DHCP6_GET_LEASE_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_if_dhcp6_getlease_resp_t);
            break;
        }
        case IF_DHCP_RELEASE:
        {
            size = sizeof(ncm_ipc_msg_size_if_dhcp_release_t);
            break;
        }
        case IF_DHCP_RELEASE_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_if_dhcp_release_resp_t);
            break;
        }
        case IF_DHCP6_RELEASE:
        {
            size = sizeof(ncm_ipc_msg_size_if_dhcp6_release_t);
            break;
        }
        case IF_DHCP6_RELEASE_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_if_dhcp6_release_resp_t);
            break;
        }
        case PPP_OPEN:
        {
            size = sizeof(ncm_ipc_msg_size_ppp_open_t);
            break;
        }
        case PPP_OPEN_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_ppp_open_resp_t);
            break;
        }
        case PPP_CLOSE:
        {
            size = sizeof(ncm_ipc_msg_size_ppp_close_t);
            break;
        }
        case PPP_CLOSE_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_ppp_close_resp_t);
            break;
        }
        case PPP_GET_OPT_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_ppp_get_opt_resp_t);
            break;
        }
        case PPP_DIAL_TYPE_SET:
        {
            size = sizeof(ncm_ipc_msg_size_ppp_dial_type_set_t);
            break;
        }
        case PPP_DIAL_TYPE_SET_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_ppp_dial_type_set_resp_t);
            break;
        }
        case PPP_DIAL_TYPE_GET_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_ppp_dial_type_get_resp_t);
            break;
        }
        case PPP_DIAL_PREFIX_SET:
        {
            size = sizeof(ncm_ipc_msg_size_ppp_dial_prefix_set_t);
            break;
        }
        case PPP_DIAL_PREFIX_SET_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_ppp_dial_prefix_set_resp_t);
            break;
        }
        case PPP_DIAL_PREFIX_GET_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_ppp_dial_prefix_get_resp_t);
            break;
        }
        case UPTIME_GET:
        {
            size = sizeof(ncm_ipc_msg_size_get_uptime_t);
            break;
        }
        case UPTIME_GET_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_get_uptime_resp_t);
            break;
        }
        case IF_GET_NB_INTERFACES:
        {
            size = sizeof(ncm_ipc_msg_size_if_get_nb_interf_t);
            break;
        }
        case IF_GET_NB_INTERFACES_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_if_get_nb_interf_resp_t);
            break;
        }
        case IF_GET_INTERFACE:
        {
            size = sizeof(ncm_ipc_msg_size_if_get_interf_resp_t);
            break;
        }
        case IF_GET_INTERFACE_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_if_get_interf_resp_t);
            break;
        }
        case IF_GET_INTERFACE_BY_NAME:
        {
            size = sizeof(ncm_ipc_msg_size_if_get_interf_by_name_t);
            break;
        }
        case IF_GET_INTERFACE_BY_NAME_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_if_get_interf_by_name_resp_t);
            break;
        }
        case IF_GET_DEFAULT_LAN_INTERFACE_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_if_get_dfl_lan_interf_resp_t);
            break;
        }
        case IF_GET_DEFAULT_WAN_INTERFACE_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(if_get_dfl_wan_interf_resp);
            break;
        }
        case IP_GET_GATEWAY:
        {
	    size = sizeof(ncm_ipc_msg_size_ip_get_gateway_t);
	    break;
        }
        case IP_GET_GATEWAY_RESP:
        {
	    size = sizeof(ncm_ipc_msg_size_ip_get_gateway_resp_t);
	    break;
        }
        case CL_GET_STATE:
        {
            size = sizeof(ncm_ipc_msg_size_cl_get_state_t);
            break;
        }
        case CL_GET_STATE_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_cl_get_state_resp_t);
            break;
        }
        case CL_GET_INFO:
        {
            size = sizeof(ncm_ipc_msg_size_cl_get_info_t);
            break;
        }
        case CL_GET_INFO_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_cl_get_info_resp_t);
            break;
        }
        case CL_GET_SCAN_STATUS:
        {
            size = sizeof(ncm_ipc_msg_size_cl_get_scan_status_t);
            break;
        }
        case CL_GET_SCAN_STATUS_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_cl_get_scan_status_resp_t);
            break;
        }
        case CL_SET_SCAN_FREQ:
        {
            size = sizeof(ncm_ipc_msg_size_cl_set_scan_freq_t);
            break;
        }
        case CL_SET_SCAN_FREQ_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_cl_set_scan_freq_resp_t);
            break;
        }
        case WANIP_GET_CONNECTION_STATUS:
        {
            size = sizeof(ncm_ipc_msg_size_wanip_get_conn_status_t);
            break;
        }
        case WANIP_GET_CONNECTION_STATUS_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_wanip_get_conn_status_resp_t);
            break;
        }
        case WANIP_GET_LAST_CONNECTION_ERROR:
        {
            size = sizeof(ncm_ipc_msg_size_wanip_get_last_conn_error_t);
            break;
        }
        case WANIP_GET_LAST_CONNECTION_ERROR_RESP:
        {
            size = sizeof(ncm_ipc_msg_size_wanip_get_last_conn_error_resp_t);
            break;
        }
        case WIFI_GET_CAPABILITIES:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_get_capabilities);
            break;
        }
        case WIFI_GET_CAPABILITIES_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_get_capabilities_resp);
            break;
        }
        case WIFI_INTERFACE_GET_CONFIG:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_interface_get_config);
            break;
        }
        case WIFI_INTERFACE_GET_CONFIG_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_interface_get_config_resp);
            break;
        }
        case WIFI_RESET_DEFAULT_CONFIG:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_reset_default_config);
            break;
        }
        case WIFI_RESET_DEFAULT_CONFIG_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_reset_default_config_resp);
            break;
        }
        case WIFI_SET_CONNECTION_CONFIG:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_set_connection_config);
            break;
        }
        case WIFI_SET_CONNECTION_CONFIG_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_set_connection_config_resp);
            break;
        }
        case WIFI_GET_CONNECTION_CONFIG:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_get_connection_config);
            break;
        }
        case WIFI_GET_CONNECTION_CONFIG_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_get_connection_config_resp);
            break;
        }
        case WIFI_GET_CONNECTION_STATUS:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_get_connection_status);
            break;
        }
        case WIFI_GET_CONNECTION_STATUS_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_get_connection_status_resp);
            break;
        }
        case WIFI_SET_CONNECTION_PASSPHRASE:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_set_connection_passphrase);
            break;
        }
        case WIFI_SET_CONNECTION_PASSPHRASE_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_set_connection_passphrase_resp);
            break;
        }
        case WIFI_GET_CONNECTION_PASSPHRASE_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_get_connection_passphrase_resp);
            break;
        }
        case WIFI_POWER_CONTROL:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_power_control);
            break;
        }
        case WIFI_POWER_CONTROL_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_power_control_resp);
            break;
        }
        case WIFI_POWER_GET_STATE:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_power_get_state);
            break;
        }
        case WIFI_POWER_GET_STATE_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_power_get_state_resp);
            break;
        }
        case WIFI_WPS_INITIATE_REGISTRATION:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_wps_initiate_registration);
            break;
        }
        case WIFI_WPS_INITIATE_REGISTRATION_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_wps_initiate_registration_resp);
            break;
        }
        case WIFI_WPS_CANCEL_REGISTRATION:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_wps_cancel_registration);
            break;
        }
        case WIFI_WPS_CANCEL_REGISTRATION_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_wps_cancel_registration_resp);
            break;
        }
        case WIFI_WPS_GET_CREDENTIALS:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_wps_get_credentials);
            break;
        }
        case WIFI_WPS_GET_CREDENTIALS_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_wps_get_credentials_resp);
            break;
        }
        case WIFI_WPS_GENERATE_DEV_PWD:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_wps_generate_dev_pwd);
            break;
        }
        case WIFI_WPS_GENERATE_DEV_PWD_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_wps_generate_dev_pwd_resp);
            break;
        }
        case WIFI_AP_SET_CONFIG:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_ap_set_config);
            break;
        }
        case WIFI_AP_SET_CONFIG_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_ap_set_config_resp);
            break;
        }
        case WIFI_AP_GET_CONFIG:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_ap_get_config);
            break;
        }
        case WIFI_AP_GET_CONFIG_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_ap_get_config_resp);
            break;
        }
        case WIFI_AP_GET_ASSOCIATED_DEVICES:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_ap_get_associated_devices);
            break;
        }
        case WIFI_AP_GET_ASSOCIATED_DEVICES_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_ap_get_associated_devices_resp);
            break;
        }
        case DHCP_ALG_GET_CAPABILITIES:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(dhcp_alg_get_capabilities);
            break;
        }
        case DHCP_ALG_GET_CAPABILITIES_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(dhcp_alg_get_capabilities_resp);
            break;
        }
        case DHCP_ALG_GET_INFO:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(dhcp_alg_get_info);
            break;
        }
        case DHCP_ALG_GET_INFO_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(dhcp_alg_get_info_resp);
            break;
        }
        case DHCP_ALG_GET_CONFIG:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(dhcp_alg_get_config);
            break;
        }
        case DHCP_ALG_GET_CONFIG_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(dhcp_alg_get_config_resp);
            break;
        }
        case DHCP_ALG_SET_CONFIG:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(dhcp_alg_set_config);
            break;
        }
        case DHCP_ALG_SET_CONFIG_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(dhcp_alg_set_config_resp);
            break;
        }
        case DHCP_ALG_INITIATE_SEARCH:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(dhcp_alg_initiate_search);
            break;
        }
        case DHCP_ALG_INITIATE_SEARCH_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(dhcp_alg_initiate_search_resp);
            break;
        }
        case DHCP_ALG_CANCEL_SEARCH:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(dhcp_alg_cancel_search);
            break;
        }
        case DHCP_ALG_CANCEL_SEARCH_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(dhcp_alg_cancel_search_resp);
            break;
        }
        case DHCP_ALG_GET_SEARCH_STATUS:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(dhcp_alg_get_search_status);
            break;
        }
        case DHCP_ALG_GET_SEARCH_STATUS_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(dhcp_alg_get_search_status_resp);
            break;
        }
        case DHCP_SERVER_GET_ADDRESSES_POOL:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(dhcp_server_get_addresses_pool);
            break;
        }
        case DHCP_SERVER_GET_ADDRESSES_POOL_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(dhcp_server_get_addresses_pool_resp);
            break;
        }
        case PM_GET_ENTRY_BY_DESCR:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(pm_get_entry_by_descr);
            break;
        }
        case PM_GET_ENTRY_BY_DESCR_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(pm_get_entry_by_descr_resp);
            break;
        }
        case PM_GET_ENTRY_BY_HANDLE:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(pm_get_entry_by_handle);
            break;
        }
        case PM_GET_ENTRY_BY_HANDLE_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(pm_get_entry_by_handle_resp);
            break;
        }
        case PM_ADD_ENTRY:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(pm_add_entry);
            break;
        }
        case PM_ADD_ENTRY_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(pm_add_entry_resp);
            break;
        }
        case PM_DEL_ENTRY_BY_HANDLE:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(pm_del_entry_by_handle);
            break;
        }
        case PM_DEL_ENTRY_BY_HANDLE_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(pm_del_entry_by_handle_resp);
            break;
        }
        case TIME_SET_ENABLE:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(time_set_enable_state);
            break;
        }
        case TIME_SET_ENABLE_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(time_set_enable_state_resp);
            break;
        }
        case TIME_GET_ENABLE:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(time_get_enable_state);
            break;
        }
        case TIME_GET_ENABLE_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(time_get_enable_state_resp);
            break;
        }
        case TIME_SET_SERVERS:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(time_set_servers);
            break;
        }
        case TIME_SET_SERVERS_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(time_set_servers_resp);
            break;
        }
        case TIME_GET_SERVERS:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(time_get_servers);
            break;
        }
        case TIME_GET_SERVERS_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(time_get_servers_resp);
            break;
        }
        case CREATE_ROUTE_HANDLE_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(create_route_handle_resp);
            break;
        }
        case GET_ROUTE_HANDLES:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(get_route_handles);
            break;
        }
        case GET_ROUTE_HANDLES_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(get_route_handles_resp);
            break;
        }
        case GET_ROUTE:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(get_route);
            break;
        }
        case GET_ROUTE_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(get_route_resp);
            break;
        }
        case GET_DEFAULT_ROUTE_HANDLE:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(get_default_route_handle);
            break;
        }
        case GET_DEFAULT_ROUTE_HANDLE_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(get_default_route_handle_resp);
            break;
        }
        case SET_RT_SRC_ADRESS:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(set_route_src_addr);
            break;
        }
        case SET_RT_SRC_ADRESS_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(set_route_src_addr_resp);
            break;
        }
        case SET_ROUTE:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(set_route);
            break;
        }
        case SET_ROUTE_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(set_route_resp);
            break;
        }
        case DEL_ROUTE_BY_HANDLE:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(del_route_by_handle);
            break;
        }
        case DEL_ROUTE_BY_HANDLE_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(del_route_by_handle_resp);
            break;
        }
        case GET_ADDR_HANDLES:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(get_addr_handles);
            break;
        }
        case GET_ADDR_HANDLES_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(get_addr_handles_resp);
            break;
        }
        case GET_ADDR_BY_HANDLE:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(get_addr_by_handle);
            break;
        }
        case GET_ADDR_BY_HANDLE_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(get_addr_by_handle_resp);
            break;
        }
        case GET_ADDR_TYPE:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(get_addr_type);
            break;
        }
        case GET_ADDR_TYPE_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(get_addr_type_resp);
            break;
        }
        case CREATE_ADDR_HANDLE:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(create_addr_handle);
            break;
        }
        case CREATE_ADDR_HANDLE_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(create_addr_handle_resp);
            break;
        }
        case GET_ADDR_STATE:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(get_addr_state);
            break;
        }
        case GET_ADDR_STATE_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(get_addr_state_resp);
            break;
        }
        case GET_ADDR_LIFETIME:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(get_addr_lifetime);
            break;
        }
        case GET_ADDR_LIFETIME_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(get_addr_lifetime_resp);
            break;
        }
        case SET_ADDR:
        case SET_ADDR_BY_PREFIX:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(set_addr);
            break;
        }
        case SET_ADDR_RESP:
        case SET_ADDR_BY_PREFIX_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(set_addr_resp);
            break;
        }
        case DEL_ADDR_BY_HANDLE:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(del_addr_by_handle);
            break;
        }
        case DEL_ADDR_BY_HANDLE_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(del_addr_by_handle_resp);
            break;
        }
        case ENABLE_AUTOCONF:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(enable_autoconf);
            break;
        }
        case ENABLE_AUTOCONF_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(enable_autoconf_resp);
            break;
        }
        case DISABLE_AUTOCONF:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(disable_autoconf);
            break;
        }
        case DISABLE_AUTOCONF_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(disable_autoconf_resp);
            break;
        }
        case GET_AUTOCONF_OPT:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(get_autoconf_opt);
            break;
        }
        case GET_AUTOCONF_OPT_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(get_autoconf_opt_resp);
            break;
        }
        case WIFI_SCAN_REQUEST:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_scan_request);
            break;
        }
        case WIFI_SCAN_REQUEST_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_scan_request_resp);
            break;
        }
        case WIFI_ABORT_SCAN_REQUEST:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_abort_scan_request);
            break;
        }
        case WIFI_ABORT_SCAN_REQUEST_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_abort_scan_request_resp);
            break;
        }
        case WIFI_SCAN_RETRIEVE_RESULTS:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_scan_retrieve_results);
            break;
        }
        case WIFI_SCAN_RETRIEVE_RESULTS_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_scan_retrieve_results_resp);
            break;
        }
        case WIFI_GET_AP_INFO:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_get_ap_info);
            break;
        }
        case WIFI_GET_AP_INFO_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wifi_get_ap_info_resp);
            break;
        }       
        case IF_SET_ENABLED:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(if_set_enabled);
            break;
        }
        case IF_SET_ENABLED_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(if_set_enabled_resp);
            break;
        }
        case IF_GET_ENABLED:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(if_get_enabled);
            break;
        }
        case IF_GET_ENABLED_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(if_get_enabled_resp);
            break;
        }
#ifdef MOCA_SUPPORTED
        case MOCA_GET_OPERATING_BAND:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(moca_get_operating_band);
            break;
        }
        case MOCA_GET_OPERATING_BAND_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(moca_get_operating_band_resp);
            break;
        }
        case MOCA_SET_OPERATING_BAND:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(moca_set_operating_band);
            break;
        }
        case MOCA_SET_OPERATING_BAND_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(moca_set_operating_band_resp);
            break;
        }
        case MOCA_SET_FREQUENCY:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(moca_set_freq);
            break;
        }
        case MOCA_SET_FREQUENCY_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(moca_set_freq_resp);
            break;
        }
        case MOCA_GET_CURRENT_FREQUENCY:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(moca_get_current_freq);
            break;
        }
        case MOCA_GET_CURRENT_FREQUENCY_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(moca_get_current_freq_resp);
            break;
        }
        case MOCA_SET_PASSWORD:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(moca_set_password);
            break;
        }
        case MOCA_SET_PASSWORD_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(moca_set_password_resp);
            break;
        }
        case MOCA_GET_PASSWORD:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(moca_get_password);
            break;
        }
        case MOCA_GET_PASSWORD_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(moca_get_password_resp);
            break;
        }
        case MOCA_SET_WOB_ENABLED:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(moca_set_wob_enabled);
            break;
        }
        case MOCA_SET_WOB_ENABLED_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(moca_set_wob_enabled_resp);
            break;
        }
        case MOCA_GET_STATE:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(moca_get_state);
            break;
        }
        case MOCA_GET_STATE_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(moca_get_state_resp);
            break;
        }
#endif /* MOCA_SUPPORTED */
#ifdef WP1564_1
        case WANIP_CREATE_INBOUND_SESSION:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wanip_create_inbound_session);
            break;
 
        }
        case WANIP_CREATE_INBOUND_SESSION_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wanip_create_inbound_session_resp);
            break;
 
        }
        case WANIP_DELETE_INBOUND_SESSION:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wanip_delete_inbound_session);
            break;
 
        }
        case WANIP_DELETE_INBOUND_SESSION_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wanip_delete_inbound_session_resp);
            break;
 
        }

        case WANIP_GET_INBOUND_SESSION_PARAMETERS:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wanip_get_inbound_session_parameters);
            break;
 
        }
        case WANIP_GET_INBOUND_SESSION_PARAMETERS_RESP:
        {
            size = NCM_IPC_MSG_SIZE_SIZEOF(wanip_get_inbound_session_parameters_resp);
            break;
 
        }
#endif
        case UNKNOWN_CMD_RESP:
        case UNDEFINED:
        default:
        {
            size = sizeof(ncm_ipc_msg_t);
            break;
        }
    }

    return size;
}

#define XNET_IPV4_MCAST_IS_MCAST_ADDRESS(a) \
    ((((in_addr_t)(a)) & 0xF0000000) == 0xE0000000)

bool ncm_common_check_sockaddr_storage(
        const struct sockaddr_storage *address,
        uint32_t flags)
{
    bool    l_is_valid = true;
    DIAG_DECLARE_FUNCTION("ncm_common_check_sockaddr_storage");

    NCM_COMMON_ASSERT(NULL != address);

    switch (address->ss_family)
    {
        case AF_INET:
        {
            /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
            const struct sockaddr_in *l_sin = (const struct sockaddr_in *)address;
            /*lint -restore */

            if (NCM_COMMON_BITFIELD_HAS_BIT_SET(flags, NCM_COMMON_ADDRESS_REJECT_ANY) &&
                (l_sin->sin_addr.s_addr == INADDR_ANY))
            {
                NCM_LOG_INFO(("The address is reserved: \"%#x\".",
                        l_sin->sin_addr.s_addr));
                l_is_valid = false;
                goto end;
            }
            if (NCM_COMMON_BITFIELD_HAS_BIT_SET(flags, NCM_COMMON_ADDRESS_REJECT_BROADCAST) &&
                (l_sin->sin_addr.s_addr == INADDR_BROADCAST))
            {
                NCM_LOG_INFO(("The address is reserved: \"%#x\".",
                        l_sin->sin_addr.s_addr));
                l_is_valid = false;
                goto end;
            }
            if (NCM_COMMON_BITFIELD_HAS_BIT_SET(flags, NCM_COMMON_ADDRESS_REJECT_AUTO_IP))
            {
                struct in_addr l_netmask_16;
                struct in_addr l_ref_auto_ip;

                l_netmask_16.s_addr = inet_addr("255.255.0.0");
                l_ref_auto_ip.s_addr = inet_addr("169.254.0.0");

                if (l_ref_auto_ip.s_addr == (l_sin->sin_addr.s_addr & l_netmask_16.s_addr))
                {
                    NCM_LOG_INFO(("The address is in the range 169.254.0.0/16."));
                    l_is_valid = false;
                    goto end;
                }
                else
                {
                    NCM_LOG_INFO(("The address is not in the range 169.254.0.0/16."));
                }
            }
            if (NCM_COMMON_BITFIELD_HAS_BIT_SET(flags, NCM_COMMON_ADDRESS_REJECT_MULTICAST) &&
                XNET_IPV4_MCAST_IS_MCAST_ADDRESS(ntohl(l_sin->sin_addr.s_addr)))
            {
                NCM_LOG_INFO(("The address is multicast."));
                l_is_valid = false;
                goto end;
            }
            break;
        }
        case AF_INET6:
        {
            /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
            const struct sockaddr_in6 *l_sin6 = (const struct sockaddr_in6 *)address;
            /*lint -restore */
            uint8_t l_i = 0U;

            if (NCM_COMMON_BITFIELD_HAS_BIT_SET(flags, NCM_COMMON_ADDRESS_REJECT_ANY) &&
                IN6_IS_ADDR_UNSPECIFIED(&(l_sin6->sin6_addr)))
            {
                NCM_LOG_INFO(("The address is unspecified."));
                l_is_valid = false;
                goto end;
            }
            if (NCM_COMMON_BITFIELD_HAS_BIT_SET(flags, NCM_COMMON_ADDRESS_REJECT_BROADCAST))
            {
                for (l_i = 0U; l_i < 16U; l_i++)
                {
                    if (l_sin6->sin6_addr.s6_addr[l_i] != 0xffU)
                    {
                        break;
                    }
                }
                if (16U<=l_i)
                {
                    NCM_LOG_INFO(("The address is \"in6addr_broadcast\"."));
                    l_is_valid = false;
                    goto end;
                }
            }
            if (NCM_COMMON_BITFIELD_HAS_BIT_SET(flags, NCM_COMMON_ADDRESS_REJECT_MULTICAST) &&
                IN6_IS_ADDR_MULTICAST(&(l_sin6->sin6_addr)))
            {
                NCM_LOG_INFO(("The address is multicast."));
                l_is_valid = false;
                goto end;
            }
            break;
        }
        default:
        {
            NCM_LOG_ERROR(("Invalid family: %#x.", address->ss_family));
            l_is_valid = false;
            break;
        }
    }

end:
    return l_is_valid;
}


SYSTEM_STATUS ncm_common_display_sockaddr_storage(
        const struct sockaddr_storage * address,
        char * string,
        size_t size)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ncm_common_display_sockaddr_storage");

    NCM_COMMON_ASSERT(NULL != string);

    memset(string, 0, size);
    switch (address->ss_family)
    {
        case AF_INET:
        {
            if (size >= (size_t)INET_ADDRSTRLEN)
            {
                const char *l_str = NULL;
                struct sockaddr_in *sin =
                    (struct sockaddr_in *)address;

                l_str = inet_ntop((int)address->ss_family,
                        (const void *)&(sin->sin_addr),
                        string,
                        (socklen_t)size);
                if (l_str == NULL)
                {
                    char l_err_msg[NCM_STRERROR_R_BUFFER_SIZE];

                    memset(l_err_msg, 0, NCM_STRERROR_R_BUFFER_SIZE);
                    (void)strerror_r(errno, l_err_msg, NCM_STRERROR_R_BUFFER_SIZE);
                    NCM_LOG_ERROR(("Failed to translate the address into a string char : %s (%#lx).",
                                l_err_msg, errno));
                    l_status = NCM_STATUS_FAILURE;
                }
            }
            else
            {
                NCM_LOG_ERROR(("Insufficient Input String Size"));
                l_status = NCM_STATUS_FAILURE;
            }
            break;
        }
        case AF_INET6:
        {
            if (size >= (size_t)INET6_ADDRSTRLEN)
            {
                const char *l_str = NULL;
                struct sockaddr_in6 *sin6 =
                    (struct sockaddr_in6 *)address;

                l_str = inet_ntop((int)address->ss_family,
                        (const void *)&(sin6->sin6_addr),
                        string,
                        (socklen_t)size);
                if (l_str == NULL)
                {
                    char l_err_msg[NCM_STRERROR_R_BUFFER_SIZE];

                    memset(l_err_msg, 0, NCM_STRERROR_R_BUFFER_SIZE);
                    (void)strerror_r(errno, l_err_msg, NCM_STRERROR_R_BUFFER_SIZE);
                    NCM_LOG_ERROR(("Failed to translate the address into a string char : %s (%#lx).",
                                l_err_msg, errno));
                    l_status = NCM_STATUS_FAILURE;
                }
            }
            else
            {
                NCM_LOG_ERROR(("Insufficient Input String Size"));
                l_status = NCM_STATUS_FAILURE;
            }
            break;
        }
        
        default:
        {
            if (size >= (size_t)INET_ADDRSTRLEN)
            {
                (void)snprintf(string, size, "EAFNOSUP(%#x)",  address->ss_family);
            }
            else
            {
                NCM_LOG_ERROR(("Unsupported family(%#x).", address->ss_family));
            }
            l_status = NCM_STATUS_FAILURE;

            break;
        }
    }
    return l_status;
}




void ncm_common_sockaddr_storage_set_any(
        struct sockaddr_storage * address)
{
    address->ss_family = AF_INET;
    ((struct sockaddr_in*)address)->sin_addr.s_addr = INADDR_ANY;
}


SYSTEM_STATUS ncm_common_inet_pton(
        int af,
        const char * addr_str,
        struct sockaddr_storage * addr)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int l_ret = 0;

    NCM_COMMON_ASSERT(NULL != addr);
    NCM_COMMON_ASSERT(NULL != addr_str);

    switch (af)
    {
        case AF_INET:
        {
            struct sockaddr_in *addr_ptr;

            memset(addr, 0, sizeof(struct sockaddr_storage));
            addr->ss_family = AF_INET;

            addr_ptr = (struct sockaddr_in *)(void *)addr;

            l_ret = inet_pton( (int)AF_INET, addr_str,
                (void*) &(addr_ptr->sin_addr));

            break;
        }
        case AF_INET6:
        {
            struct sockaddr_in6 *addr_ptr;

            memset(addr, 0, sizeof(struct sockaddr_storage));

            addr_ptr = (struct sockaddr_in6 *) addr;
            addr_ptr->sin6_family = AF_INET6;

            l_ret = inet_pton( AF_INET6, addr_str,
                (void*) &(addr_ptr->sin6_addr));

            break;
        }
        default:
        {
            l_ret = -1;
        }
    }

    if (l_ret != 1)
    {
        l_status = NCM_STATUS_FAILURE;
    }

    return l_status;
}


uint32_t ncm_common_bitfield_get_nb_bits(uint32_t bitfield)
{
    uint32_t l_i, l_count = 0U;

    for (l_i = 0U; l_i < 32U; l_i++ )
    {
        if ((bitfield & 1U) != 0U)
        {
            l_count++;
        }
        bitfield >>= 1;
    }

    return l_count;
}


void ncm_common_fill_ipc_pm(
        ncm_ipc_msg_pm_t          * ipcPortMapping,
        const NCM_PortMapping_t   * portMapping)
{
    memset(ipcPortMapping, 0, sizeof(*ipcPortMapping));
    memcpy(&ipcPortMapping->externalAddress, &portMapping->externalAddress, sizeof(ipcPortMapping->externalAddress));
    ipcPortMapping->externalPort = portMapping->externalPort;
    ipcPortMapping->internalPort = portMapping->internalPort;
    ipcPortMapping->protocol = portMapping->protocol;
    memcpy(&ipcPortMapping->internalClient, &portMapping->internalClient, sizeof(ipcPortMapping->internalClient));
    ipcPortMapping->leaseDuration = portMapping->leaseDuration;
    strncpy(ipcPortMapping->description, portMapping->description, sizeof(ipcPortMapping->description));
}


void ncm_common_extract_ipc_pm(
        NCM_PortMapping_t         * portMapping,
        const ncm_ipc_msg_pm_t    * ipcPortMapping)
{
    memset(portMapping, 0, sizeof(*portMapping));
    ncm_common_sockaddr_storage_set_any(&portMapping->remoteHost);
    memcpy(&portMapping->externalAddress, &ipcPortMapping->externalAddress, sizeof(portMapping->externalAddress));
    portMapping->externalPort = ipcPortMapping->externalPort;
    portMapping->internalPort = ipcPortMapping->internalPort;
    portMapping->protocol = ipcPortMapping->protocol;
    memcpy(&portMapping->internalClient, &ipcPortMapping->internalClient, sizeof(portMapping->internalClient));
    portMapping->leaseDuration = ipcPortMapping->leaseDuration;
    strncpy(portMapping->description, ipcPortMapping->description, sizeof(portMapping->description));
}


