#ifndef _NCM_ITC_H_
#define _NCM_ITC_H_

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


#include <stdint.h>
#include <semaphore.h>

#include <memman_api.h>

#include <system_common.h>
#include <ipc_server.h>
#include <ncm_moca.h>

#include <ncm_log.h>
#include <ncm_interface.h>
#include <ncm_wanip.h>
#include <ncm_cablelink.h>
#include <ncm_dhcp_alg.h>
#include <ncm_types.h>
#include <ncm_wifi.h>
#include <ncm_portmapping.h>
#include <ncm_init.h>

#define K_ALL_SESSIONS_ID           0xFFFFFFFFU

#define K_MAX_DEVICE_NAME           32U
#define K_MAX_PHONE_NUMBERS         2U
#define K_STR_PHONE_NUMBER_SIZE     32U

#define K_NCM_MAX_SCAN_FREQ_NB      32U

typedef char ncm_phone_nb_t[K_STR_PHONE_NUMBER_SIZE];

typedef char ncm_device_name_t[K_MAX_DEVICE_NAME];


/*! @brief  Invalid Wifi index. Used for IPC messages. */
#define NCM_WIFI_INVALID_DEVICE_INDEX (0xFFFFFFFF)


/*! @brief  This macro return the size of the IPC message size name from the suffix name. */
#define NCM_IPC_MSG_SIZE_SIZEOF( suffix )  sizeof(ncm_ipc_msg_size_##suffix##_t)

/*! @brief  This macro generates the IPC message size from the suffix name. */
#define NCM_CREATE_IPC_MSG_SIZE( suffix )           \
typedef struct ncm_ipc_msg_size_##suffix##_st {     \
    ncm_ipc_msg_type_t              type;           \
    ncm_ipc_msg_##suffix##_t        data;           \
} ncm_ipc_msg_size_##suffix##_t

/* Maximum number of DNS servers addresses received from PPP that NCM can process. */
#define NCM_PPP_MAX_DNS_SERVERS 3U

typedef enum ncm_ipc_msg_type_e {
    UNDEFINED = 0,
    CREATE_SESSION,
    CREATE_SESSION_EX,
    CREATE_SESSION_RESP,
    DESTROY_SESSION,
    DESTROY_SESSION_RESP,
    MONITOR_EVENTS,
    MONITOR_EVENTS_RESP,
    NO_MONITOR_EVENTS,
    NO_MONITOR_EVENTS_RESP,
    SEND_EVENT,
    OPEN_CONF,
    OPEN_CONF_RESP,
    APPLY_CONF,
    APPLY_CONF_RESP,
    ABORT_APPLY,
    ABORT_APPLY_RESP,
    COMMIT_CONF,
    COMMIT_CONF_RESP,
    CLOSE_CONF,
    CLOSE_CONF_RESP,
    ADD_ROUTE,
    ADD_ROUTE_RESP,
    DEL_ROUTE,
    DEL_ROUTE_RESP,
    ROUTES_GET_NB_ENTRIES,
    ROUTES_GET_NB_ENTRIES_RESP,
    ROUTES_GET_ENTRY,
    ROUTES_GET_ENTRY_RESP,
    DNS_GET_NB_SERVERS,
    DNS_GET_NB_SERVERS_RESP,
    DNS_GET_CURRENT_SERVERS,
    DNS_GET_CURRENT_SERVERS_RESP,
    DNS_GET_SERVER,
    DNS_GET_SERVER_RESP,
    DNS_SET_NB_SERVERS,
    DNS_SET_NB_SERVERS_RESP,
    DNS_SET_SERVER,
    DNS_SET_SERVER_RESP,
    IF_GET_NB_ADDRESSES,
    IF_GET_NB_ADDRESSES_RESP,
    IF_GET_ADDRESS,
    IF_GET_ADDRESS_RESP,
    IF_ADD_ADDRESS,
    IF_ADD_ADDRESS_RESP,
    IF_DEL_ADDRESS,
    IF_DEL_ADDRESS_RESP,
    IF_SET_FLAGS,
    IF_SET_FLAGS_RESP,
    IF_GET_FLAGS,
    IF_GET_FLAGS_RESP,
    IF_GET_HWADDR,
    IF_GET_HWADDR_RESP,
    IF_RESET_STATS,
    IF_RESET_STATS_RESP,
    IF_GET_STATS,
    IF_GET_STATS_RESP,
    IF_SET_MTU,
    IF_SET_MTU_RESP,
    IF_GET_MTU,
    IF_GET_MTU_RESP,
    IF_GET_TRSP_PHYS_STAT,
    IF_GET_TRSP_PHYS_STAT_RESP,
    IF_DHCP_NEGO_LEASE,
    IF_DHCP_NEGO_LEASE_RESP,
    IF_DHCP_GET_LEASE,
    IF_DHCP_GET_LEASE_RESP,
    IF_DHCP_RELEASE,
    IF_DHCP_RELEASE_RESP,
    PPP_OPEN,
    PPP_OPEN_RESP,
    PPP_CLOSE,
    PPP_CLOSE_RESP,
    PPP_GET_OPT,
    PPP_GET_OPT_RESP,
    PPP_DIAL_TYPE_SET,
    PPP_DIAL_TYPE_SET_RESP,
    PPP_DIAL_TYPE_GET,
    PPP_DIAL_TYPE_GET_RESP,
    PPP_DIAL_PREFIX_SET,
    PPP_DIAL_PREFIX_SET_RESP,
    PPP_DIAL_PREFIX_GET,
    PPP_DIAL_PREFIX_GET_RESP,
    UPTIME_GET,
    UPTIME_GET_RESP,
    IF_GET_NB_INTERFACES,
    IF_GET_NB_INTERFACES_RESP,
    IF_GET_INTERFACE_BY_NAME,
    IF_GET_INTERFACE_BY_NAME_RESP,
    IF_GET_INTERFACE,
    IF_GET_INTERFACE_RESP,
    IF_GET_DEFAULT_LAN_INTERFACE,
    IF_GET_DEFAULT_LAN_INTERFACE_RESP,
    IF_GET_DEFAULT_WAN_INTERFACE,
    IF_GET_DEFAULT_WAN_INTERFACE_RESP,
    IF_SET_ENABLED,
    IF_SET_ENABLED_RESP,
    IF_GET_ENABLED,
    IF_GET_ENABLED_RESP,
    IP_GET_GATEWAY,
    IP_GET_GATEWAY_RESP,
    IP_GET_DNS_ADDRESSES,
    IP_GET_DNS_ADDRESSES_RESP,
    IP_GET_ADDRESSING_TYPE,
    IP_GET_ADDRESSING_TYPE_RESP,
    CL_GET_STATE,
    CL_GET_STATE_RESP,
    CL_GET_INFO,
    CL_GET_INFO_RESP,
    CL_GET_SCAN_STATUS,
    CL_GET_SCAN_STATUS_RESP,
    CL_SET_SCAN_FREQ,
    CL_SET_SCAN_FREQ_RESP,
    WANIP_GET_CONNECTION_STATUS,
    WANIP_GET_CONNECTION_STATUS_RESP,
    WANIP_GET_LAST_CONNECTION_ERROR,
    WANIP_GET_LAST_CONNECTION_ERROR_RESP,
    WIFI_GET_CAPABILITIES,
    WIFI_GET_CAPABILITIES_RESP,
    WIFI_INTERFACE_GET_CONFIG,
    WIFI_INTERFACE_GET_CONFIG_RESP,
    WIFI_RESET_DEFAULT_CONFIG,
    WIFI_RESET_DEFAULT_CONFIG_RESP,
    WIFI_SCAN_REQUEST,
    WIFI_SCAN_REQUEST_RESP,
    WIFI_ABORT_SCAN_REQUEST,
    WIFI_ABORT_SCAN_REQUEST_RESP,
    WIFI_SCAN_RETRIEVE_RESULTS,
    WIFI_SCAN_RETRIEVE_RESULTS_RESP,
    WIFI_GET_AP_INFO,
    WIFI_GET_AP_INFO_RESP,
    WIFI_SET_CONNECTION_CONFIG,
    WIFI_SET_CONNECTION_CONFIG_RESP,
    WIFI_GET_CONNECTION_CONFIG,
    WIFI_GET_CONNECTION_CONFIG_RESP,
    WIFI_GET_CONNECTION_STATUS,
    WIFI_GET_CONNECTION_STATUS_RESP,
    WIFI_SET_CONNECTION_PASSPHRASE,
    WIFI_SET_CONNECTION_PASSPHRASE_RESP,
    WIFI_GET_CONNECTION_PASSPHRASE,
    WIFI_GET_CONNECTION_PASSPHRASE_RESP,
    WIFI_POWER_CONTROL,
    WIFI_POWER_CONTROL_RESP,
    WIFI_POWER_GET_STATE,
    WIFI_POWER_GET_STATE_RESP,
    WIFI_WPS_INITIATE_REGISTRATION,
    WIFI_WPS_INITIATE_REGISTRATION_RESP,
    WIFI_WPS_CANCEL_REGISTRATION,
    WIFI_WPS_CANCEL_REGISTRATION_RESP,
    WIFI_WPS_GET_CREDENTIALS,
    WIFI_WPS_GET_CREDENTIALS_RESP,
    WIFI_WPS_GENERATE_DEV_PWD,
    WIFI_WPS_GENERATE_DEV_PWD_RESP,
    WIFI_AP_SET_CONFIG,
    WIFI_AP_SET_CONFIG_RESP,
    WIFI_AP_GET_CONFIG,
    WIFI_AP_GET_CONFIG_RESP,
    WIFI_AP_GET_ASSOCIATED_DEVICES,
    WIFI_AP_GET_ASSOCIATED_DEVICES_RESP,
    DHCP_ALG_GET_CAPABILITIES,
    DHCP_ALG_GET_CAPABILITIES_RESP,
    DHCP_ALG_GET_INFO,
    DHCP_ALG_GET_INFO_RESP,
    DHCP_ALG_GET_CONFIG,
    DHCP_ALG_GET_CONFIG_RESP,
    DHCP_ALG_SET_CONFIG,
    DHCP_ALG_SET_CONFIG_RESP,
    DHCP_ALG_INITIATE_SEARCH,
    DHCP_ALG_INITIATE_SEARCH_RESP,
    DHCP_ALG_CANCEL_SEARCH,
    DHCP_ALG_CANCEL_SEARCH_RESP,
    DHCP_ALG_GET_SEARCH_STATUS,
    DHCP_ALG_GET_SEARCH_STATUS_RESP,
    DHCP_SERVER_GET_ADDRESSES_POOL,
    DHCP_SERVER_GET_ADDRESSES_POOL_RESP,
    PM_GET_ENTRY_BY_DESCR,
    PM_GET_ENTRY_BY_DESCR_RESP,
    PM_GET_ENTRY_BY_HANDLE,
    PM_GET_ENTRY_BY_HANDLE_RESP,
    PM_ADD_ENTRY,
    PM_ADD_ENTRY_RESP,
    PM_DEL_ENTRY_BY_HANDLE,
    PM_DEL_ENTRY_BY_HANDLE_RESP,
    TIME_SET_ENABLE,
    TIME_SET_ENABLE_RESP,
    TIME_GET_ENABLE,
    TIME_GET_ENABLE_RESP,
    TIME_SET_SERVERS,
    TIME_SET_SERVERS_RESP,
    TIME_GET_SERVERS,
    TIME_GET_SERVERS_RESP,
    CREATE_ROUTE_HANDLE,
    CREATE_ROUTE_HANDLE_RESP,
    GET_ROUTE_HANDLES,
    GET_ROUTE_HANDLES_RESP,
    SET_RT_SRC_ADRESS,
    SET_RT_SRC_ADRESS_RESP,
    SET_ROUTE,
    SET_ROUTE_RESP,
    GET_ROUTE,
    GET_ROUTE_RESP,
    DEL_ROUTE_BY_HANDLE,
    DEL_ROUTE_BY_HANDLE_RESP,
    GET_DEFAULT_ROUTE_HANDLE,
    GET_DEFAULT_ROUTE_HANDLE_RESP,
    GET_ADDR_HANDLES,
    GET_ADDR_HANDLES_RESP,
    GET_ADDR_BY_HANDLE,
    GET_ADDR_BY_HANDLE_RESP,
    GET_ADDR_TYPE,
    GET_ADDR_TYPE_RESP,
    CREATE_ADDR_HANDLE,
    CREATE_ADDR_HANDLE_RESP,
    GET_ADDR_STATE,
    GET_ADDR_STATE_RESP,
    GET_ADDR_LIFETIME,
    GET_ADDR_LIFETIME_RESP,
    SET_ADDR,
    SET_ADDR_RESP,
    SET_ADDR_BY_PREFIX,
    SET_ADDR_BY_PREFIX_RESP,
    DEL_ADDR_BY_HANDLE,
    DEL_ADDR_BY_HANDLE_RESP,
    ENABLE_AUTOCONF,
    ENABLE_AUTOCONF_RESP,
    DISABLE_AUTOCONF,
    DISABLE_AUTOCONF_RESP,
    GET_AUTOCONF_OPT,
    GET_AUTOCONF_OPT_RESP,
    IF_DHCP6_NEGO_LEASE,
    IF_DHCP6_NEGO_LEASE_RESP,
    IF_DHCP6_RELEASE,
    IF_DHCP6_RELEASE_RESP,
    IF_DHCP6_GET_LEASE,
    IF_DHCP6_GET_LEASE_RESP,
#ifdef MOCA_SUPPORTED
    MOCA_SET_FREQUENCY,
    MOCA_SET_FREQUENCY_RESP,
    MOCA_SET_PASSWORD,
    MOCA_SET_PASSWORD_RESP,
    MOCA_SET_OPERATING_BAND,
    MOCA_SET_OPERATING_BAND_RESP,
    MOCA_SET_WOB_ENABLED,
    MOCA_SET_WOB_ENABLED_RESP,
    MOCA_GET_CURRENT_FREQUENCY,
    MOCA_GET_CURRENT_FREQUENCY_RESP,
    MOCA_GET_PASSWORD,
    MOCA_GET_PASSWORD_RESP,
    MOCA_GET_OPERATING_BAND,
    MOCA_GET_OPERATING_BAND_RESP,
    MOCA_GET_STATE,
    MOCA_GET_STATE_RESP,
#endif
    UNKNOWN_CMD_RESP
} ncm_ipc_msg_type_t;


/*Session*/
typedef struct ncm_ipc_msg_create_sess_resp_st {
    SYSTEM_STATUS           rtn_status;
} ncm_ipc_msg_create_sess_resp_t;

typedef struct ncm_ipc_msg_size_create_sess_resp_st {
    ncm_ipc_msg_type_t                     type;
    ncm_ipc_msg_create_sess_resp_t         data;
} ncm_ipc_msg_size_create_sess_resp_t;


typedef struct ncm_ipc_msg_destroy_sess_resp_st {
    SYSTEM_STATUS           rtn_status;
} ncm_ipc_msg_destroy_sess_resp_t;

typedef struct ncm_ipc_msg_size_destroy_sess_resp_st {
    ncm_ipc_msg_type_t                     type;
    ncm_ipc_msg_destroy_sess_resp_t       data;
} ncm_ipc_msg_size_destroy_sess_resp_t;


/*Conf*/
typedef struct ncm_ipc_msg_open_conf_st {
    NCM_Configuration_t     conf;
} ncm_ipc_msg_open_conf_t;

typedef struct ncm_ipc_msg_size_open_conf_st {
    ncm_ipc_msg_type_t          type;
    ncm_ipc_msg_open_conf_t     data;
} ncm_ipc_msg_size_open_conf_t;


typedef struct ncm_ipc_msg_open_conf_resp_st {
    SYSTEM_STATUS           rtn_status;
} ncm_ipc_msg_open_conf_resp_t;

typedef struct ncm_ipc_msg_size_open_conf_resp_st {
    ncm_ipc_msg_type_t                       type;
    ncm_ipc_msg_open_conf_resp_t           data;
} ncm_ipc_msg_size_open_conf_resp_t;


typedef struct ncm_ipc_msg_apply_conf_resp_st {
    SYSTEM_STATUS           rtn_status;
} ncm_ipc_msg_apply_conf_resp_t;

typedef struct ncm_ipc_msg_size_apply_conf_resp_st {
    ncm_ipc_msg_type_t                      type;
    ncm_ipc_msg_apply_conf_resp_t           data;
} ncm_ipc_msg_size_apply_conf_resp_t;


typedef struct ncm_ipc_msg_abort_apply_resp_st {
    SYSTEM_STATUS           rtn_status;
} ncm_ipc_msg_abort_apply_resp_t;

typedef struct ncm_ipc_msg_size_abort_apply_resp_st {
    ncm_ipc_msg_type_t                       type;
    ncm_ipc_msg_abort_apply_resp_t           data;
} ncm_ipc_msg_size_abort_apply_resp_t;


typedef struct ncm_ipc_msg_commit_conf_resp_st {
    SYSTEM_STATUS           rtn_status;
} ncm_ipc_msg_commit_conf_resp_t;

typedef struct ncm_ipc_msg_size_commit_conf_resp_st {
    ncm_ipc_msg_type_t                         type;
    ncm_ipc_msg_commit_conf_resp_t           data;
} ncm_ipc_msg_size_commit_conf_resp_t;


typedef struct ncm_ipc_msg_close_conf_resp_st {
    SYSTEM_STATUS           rtn_status;
} ncm_ipc_msg_close_conf_resp_t;

typedef struct ncm_ipc_msg_size_close_conf_resp_st {
    ncm_ipc_msg_type_t                      type;
    ncm_ipc_msg_close_conf_resp_t           data;
} ncm_ipc_msg_size_close_conf_resp_t;


/*Route*/
typedef struct ncm_ipc_msg_route_st {
    NCM_Route_t             rt;
} ncm_ipc_msg_route_t;

typedef struct ncm_ipc_msg_size_route_st {
    ncm_ipc_msg_type_t              type;
    ncm_ipc_msg_route_t             data;
} ncm_ipc_msg_size_route_t;


typedef struct ncm_ipc_msg_route_resp_st {
    SYSTEM_STATUS           rtn_status;
} ncm_ipc_msg_route_resp_t;

typedef struct ncm_ipc_msg_size_route_resp_st {
    ncm_ipc_msg_type_t                 type;
    ncm_ipc_msg_route_resp_t           data;
} ncm_ipc_msg_size_route_resp_t;


typedef struct ncm_ipc_msg_route_get_nb_entries_st {
    uint32_t                filter;
} ncm_ipc_msg_route_get_nb_entries_t;

typedef struct ncm_ipc_msg_size_route_get_nb_entries_st {
    ncm_ipc_msg_type_t                                type;
    ncm_ipc_msg_route_get_nb_entries_t                data;
} ncm_ipc_msg_size_route_get_nb_entries_t;


typedef struct ncm_ipc_msg_route_get_nb_entries_resp_st {
    SYSTEM_STATUS           rtn_status;
    uint32_t                nb_routes;
} ncm_ipc_msg_route_get_nb_entries_resp_t;

typedef struct ncm_ipc_msg_size_route_get_nb_entries_resp_st {
    ncm_ipc_msg_type_t                                type;
    ncm_ipc_msg_route_get_nb_entries_resp_t           data;
} ncm_ipc_msg_size_route_get_nb_entries_resp_t;


typedef struct ncm_ipc_msg_route_get_entry_st {
    uint32_t                route_index;
} ncm_ipc_msg_route_get_entry_t;

typedef struct ncm_ipc_msg_size_route_get_entry_st {
    ncm_ipc_msg_type_t                           type;
    ncm_ipc_msg_route_get_entry_t                data;
} ncm_ipc_msg_size_route_get_entry_t;


typedef struct ncm_ipc_msg_route_get_entry_resp_st {
    SYSTEM_STATUS           rtn_status;
    NCM_Route_t             rt;
} ncm_ipc_msg_route_get_entry_resp_t;

typedef struct ncm_ipc_msg_size_route_get_entry_resp_st {
    ncm_ipc_msg_type_t                           type;
    ncm_ipc_msg_route_get_entry_resp_t           data;
} ncm_ipc_msg_size_route_get_entry_resp_t;


/*DNS*/
typedef struct ncm_ipc_msg_dns_get_nb_servers_resp_st {
    SYSTEM_STATUS           rtn_status;
    uint8_t                 nb_dns;
} ncm_ipc_msg_dns_get_nb_servers_resp_t;

typedef struct ncm_ipc_msg_size_dns_get_nb_servers_resp_st {
    ncm_ipc_msg_type_t                              type;
    ncm_ipc_msg_dns_get_nb_servers_resp_t           data;
} ncm_ipc_msg_size_dns_get_nb_servers_resp_t;


typedef struct ncm_ipc_msg_dns_get_srv_st {
    uint8_t                 dns_index;
} ncm_ipc_msg_dns_get_srv_t;

typedef struct ncm_ipc_msg_size_dns_get_srv_st {
    ncm_ipc_msg_type_t                        type;
    ncm_ipc_msg_dns_get_srv_t                 data;
} ncm_ipc_msg_size_dns_get_srv_t;


typedef struct ncm_ipc_msg_dns_get_srv_resp_st {
    SYSTEM_STATUS                   rtn_status;
    struct sockaddr_storage         dns;
} ncm_ipc_msg_dns_get_srv_resp_t;

typedef struct ncm_ipc_msg_size_dns_get_srv_resp_st {
    ncm_ipc_msg_type_t                          type;
    ncm_ipc_msg_dns_get_srv_resp_t               data;
} ncm_ipc_msg_size_dns_get_srv_resp_t;


/* NCM_DNS_GetCurrentServers */

typedef struct ncm_ipc_msg_dns_get_current_servers_st {
    uint32_t                        dnsNumAddresses;
    uint32_t                        filter;
}ncm_ipc_msg_dns_get_current_servers_t;
NCM_CREATE_IPC_MSG_SIZE(dns_get_current_servers);

typedef struct ncm_ipc_msg_dns_get_current_servers_resp_st {
    SYSTEM_STATUS                   rtn_status;     /*<! @brief  This field is filled with a valid SYSTEM_STATUS only in the last message. Otherwise it must be 0U. */
    uint32_t                        dnsAddressIndex;    /*<! @brief  Index in the array of the address field. */
    struct sockaddr_storage         dnsAddress;     /*<! @brief  This field is filled only when rtn_status is 0U. */
    uint32_t                        dnsNumAddressesReturned;
}ncm_ipc_msg_dns_get_current_servers_resp_t;
NCM_CREATE_IPC_MSG_SIZE(dns_get_current_servers_resp);



typedef struct ncm_ipc_msg_dns_set_nb_servers_st {
    uint8_t                         nb_addr;
} ncm_ipc_msg_dns_set_nb_servers_t;

typedef struct ncm_ipc_msg_size_dns_set_nb_servers_st {
    ncm_ipc_msg_type_t                          type;
    ncm_ipc_msg_dns_set_nb_servers_t            data;
} ncm_ipc_msg_size_dns_set_nb_servers_t;


typedef struct ncm_ipc_msg_dns_set_nb_servers_resp_st {
    uint32_t                        rtn_status;
} ncm_ipc_msg_dns_set_nb_servers_resp_t;

typedef struct ncm_ipc_msg_size_dns_set_nb_servers_resp_st {
    ncm_ipc_msg_type_t                                   type;
    ncm_ipc_msg_dns_set_nb_servers_resp_t                data;
} ncm_ipc_msg_size_dns_set_nb_servers_resp_t;


typedef struct ncm_ipc_msg_dns_set_srv_st {
    uint8_t                         dns_index;
    struct sockaddr_storage         dns;
} ncm_ipc_msg_dns_set_srv_t;

typedef struct ncm_ipc_msg_size_dns_set_srv_st {
    ncm_ipc_msg_type_t                          type;
    ncm_ipc_msg_dns_set_srv_t                     data;
} ncm_ipc_msg_size_dns_set_srv_t;


typedef struct ncm_ipc_msg_dns_set_srv_resp_st {
    SYSTEM_STATUS                   rtn_status;
} ncm_ipc_msg_dns_set_srv_resp_t;

typedef struct ncm_ipc_msg_size_dns_set_srv_resp_st {
    ncm_ipc_msg_type_t                           type;
    ncm_ipc_msg_dns_set_srv_resp_t               data;
} ncm_ipc_msg_size_dns_set_srv_resp_t;


/*Address*/
typedef struct ncm_ipc_msg_if_get_nb_addr_st {
    uint32_t                filter;
    NCM_IF_Name_t           if_name;
} ncm_ipc_msg_if_get_nb_addr_t;

typedef struct ncm_ipc_msg_size_if_get_nb_addr_st {
    ncm_ipc_msg_type_t                          type;
    ncm_ipc_msg_if_get_nb_addr_t                data;
} ncm_ipc_msg_size_if_get_nb_addr_t;


typedef struct ncm_ipc_msg_if_get_nb_addr_resp_st {
    SYSTEM_STATUS           rtn_status;
    uint32_t                nb_addresses;
} ncm_ipc_msg_if_get_nb_addr_resp_t;

typedef struct ncm_ipc_msg_size_if_get_nb_addr_resp_st {
    ncm_ipc_msg_type_t                          type;
    ncm_ipc_msg_if_get_nb_addr_resp_t           data;
} ncm_ipc_msg_size_if_get_nb_addr_resp_t;


typedef struct ncm_ipc_msg_if_get_addr_st {
    uint32_t                add_index;
    NCM_IF_Name_t           if_name;
    uint32_t                filter;
} ncm_ipc_msg_if_get_addr_t;

typedef struct ncm_ipc_msg_size_if_get_addr_st {
    ncm_ipc_msg_type_t                        type;
    ncm_ipc_msg_if_get_addr_t                 data;
} ncm_ipc_msg_size_if_get_addr_t;


typedef struct ncm_ipc_msg_if_get_addr_resp_st {
    SYSTEM_STATUS           rtn_status;
    NCM_IF_Address_t        if_addr;
} ncm_ipc_msg_if_get_addr_resp_t;

typedef struct ncm_ipc_msg_size_if_get_addr_resp_st {
    ncm_ipc_msg_type_t                       type;
    ncm_ipc_msg_if_get_addr_resp_t           rtn_status;
} ncm_ipc_msg_size_if_get_addr_resp_t;


typedef struct ncm_ipc_msg_if_add_addr_st {
    NCM_IF_Name_t                   if_name;
    NCM_IF_Address_t                if_addr;
} ncm_ipc_msg_if_add_addr_t;

typedef struct ncm_ipc_msg_size_if_add_addr_st {
    ncm_ipc_msg_type_t                  type;
    ncm_ipc_msg_if_add_addr_t           data;
} ncm_ipc_msg_size_if_add_addr_t;


typedef struct ncm_ipc_msg_if_add_addr_resp_st {
    SYSTEM_STATUS                   rtn_status;
} ncm_ipc_msg_if_add_addr_resp_t;

typedef struct ncm_ipc_msg_size_if_add_addr_resp_st {
    ncm_ipc_msg_type_t                               type;
    ncm_ipc_msg_if_add_addr_resp_t                   data;
} ncm_ipc_msg_size_if_add_addr_resp_t;


typedef struct ncm_ipc_msg_if_del_addr_st {
    NCM_IF_Name_t                   if_name;
    NCM_IF_Address_t                if_addr;
} ncm_ipc_msg_if_del_addr_t;

typedef struct ncm_ipc_msg_size_if_del_addr_st {
    ncm_ipc_msg_type_t                          type;
    ncm_ipc_msg_if_del_addr_t                   data;
} ncm_ipc_msg_size_if_del_addr_t;


typedef struct ncm_ipc_msg_if_del_addr_resp_st {
    SYSTEM_STATUS                   rtn_status;
} ncm_ipc_msg_if_del_addr_resp_t;

typedef struct ncm_ipc_msg_size_if_del_addr_resp_st {
    ncm_ipc_msg_type_t                               type;
    ncm_ipc_msg_if_del_addr_resp_t                   data;
} ncm_ipc_msg_size_if_del_addr_resp_t;


/*Flags*/
typedef struct ncm_ipc_msg_if_set_flags_st {
    NCM_IF_Name_t                   if_name;
    NCM_IF_Flags_t                  if_flags;
} ncm_ipc_msg_if_set_flags_t;

typedef struct ncm_ipc_msg_size_if_set_flags_st {
    ncm_ipc_msg_type_t                           type;
    ncm_ipc_msg_if_set_flags_t                   data;
} ncm_ipc_msg_size_if_set_flags_t;


typedef struct ncm_ipc_msg_if_set_flags_resp_st {
    SYSTEM_STATUS                   rtn_status;
} ncm_ipc_msg_if_set_flags_resp_t;

typedef struct ncm_ipc_msg_size_if_set_flags_resp_st {
    ncm_ipc_msg_type_t                                type;
    ncm_ipc_msg_if_set_flags_resp_t                   data;
} ncm_ipc_msg_size_if_set_flags_resp_t;


typedef struct ncm_ipc_msg_if_get_flags_st {
    NCM_IF_Name_t                   if_name;
} ncm_ipc_msg_if_get_flags_t;

typedef struct ncm_ipc_msg_size_if_get_flags_st {
    ncm_ipc_msg_type_t                           type;
    ncm_ipc_msg_if_get_flags_t                   data;
} ncm_ipc_msg_size_if_get_flags_t;


typedef struct ncm_ipc_msg_if_get_flags_resp_st {
    SYSTEM_STATUS                   rtn_status;
    NCM_IF_Flags_t                  if_flags;
} ncm_ipc_msg_if_get_flags_resp_t;

typedef struct ncm_ipc_msg_size_if_get_flags_resp_st {
    ncm_ipc_msg_type_t                                type;
    ncm_ipc_msg_if_get_flags_resp_t                   data;
} ncm_ipc_msg_size_if_get_flags_resp_t;


/*Link*/
typedef struct ncm_ipc_msg_if_get_hwaddr_st {
    NCM_IF_Name_t                   if_name;
} ncm_ipc_msg_if_get_hwaddr_t;

typedef struct ncm_ipc_msg_size_if_get_hwaddr_st {
    ncm_ipc_msg_type_t                            type;
    ncm_ipc_msg_if_get_hwaddr_t                   data;
} ncm_ipc_msg_size_if_get_hwaddr_t;


typedef struct ncm_ipc_msg_if_get_hwaddr_resp_st {
    SYSTEM_STATUS                   rtn_status;
    NCM_IF_HWAddress_t              if_hwaddr;
} ncm_ipc_msg_if_get_hwaddr_resp_t;

typedef struct ncm_ipc_msg_size_if_get_hwaddr_resp_st {
    ncm_ipc_msg_type_t                                 type;
    ncm_ipc_msg_if_get_hwaddr_resp_t                   data;
} ncm_ipc_msg_size_if_get_hwaddr_resp_t;


typedef struct ncm_ipc_msg_if_reset_stats_st {
    NCM_IF_Name_t                   if_name;
} ncm_ipc_msg_if_reset_stats_t;

typedef struct ncm_ipc_msg_size_if_reset_stats_st {
    ncm_ipc_msg_type_t                             type;
    ncm_ipc_msg_if_reset_stats_t                   data;
} ncm_ipc_msg_size_if_reset_stats_t;


typedef struct ncm_ipc_msg_if_reset_stats_resp_st {
    SYSTEM_STATUS                   rtn_status;
} ncm_ipc_msg_if_reset_stats_resp_t;

typedef struct ncm_ipc_msg_size_if_reset_stats_resp_st {
    ncm_ipc_msg_type_t                                  type;
    ncm_ipc_msg_if_reset_stats_resp_t                   data;
} ncm_ipc_msg_size_if_reset_stats_resp_t;


typedef struct ncm_ipc_msg_if_get_stats_st {
    NCM_IF_Name_t                   if_name;
} ncm_ipc_msg_if_get_stats_t;

typedef struct ncm_ipc_msg_size_if_get_stats_st {
    ncm_ipc_msg_type_t                           type;
    ncm_ipc_msg_if_get_stats_t                   data;
} ncm_ipc_msg_size_if_get_stats_t;


typedef struct ncm_ipc_msg_if_get_stats_resp_st {
    SYSTEM_STATUS                   rtn_status;
    NCM_IF_Stats_t                  if_stats;
} ncm_ipc_msg_if_get_stats_resp_t;

typedef struct ncm_ipc_msg_size_if_get_stats_resp_st {
    ncm_ipc_msg_type_t                                type;
    ncm_ipc_msg_if_get_stats_resp_t                   data;
} ncm_ipc_msg_size_if_get_stats_resp_t;


typedef struct ncm_ipc_msg_if_set_mtu_st {
    NCM_IF_Name_t                   if_name;
    NCM_IF_MTU_t                    if_mtu;
} ncm_ipc_msg_if_set_mtu_t;

typedef struct ncm_ipc_msg_size_if_set_mtu_st {
    ncm_ipc_msg_type_t                         type;
    ncm_ipc_msg_if_set_mtu_t                   data;
} ncm_ipc_msg_size_if_set_mtu_t;


typedef struct ncm_ipc_msg_if_set_mtu_resp_st {
    SYSTEM_STATUS                   rtn_status;
} ncm_ipc_msg_if_set_mtu_resp_t;

typedef struct ncm_ipc_msg_size_if_set_mtu_resp_st {
    ncm_ipc_msg_type_t                              type;
    ncm_ipc_msg_if_set_mtu_resp_t                   data;
} ncm_ipc_msg_size_if_set_mtu_resp_t;


typedef struct ncm_ipc_msg_if_get_mtu_st {
    NCM_IF_Name_t                   if_name;
} ncm_ipc_msg_if_get_mtu_t;

typedef struct ncm_ipc_msg_size_if_get_mtu_st {
    ncm_ipc_msg_type_t                         type;
    ncm_ipc_msg_if_get_mtu_t                   data;
} ncm_ipc_msg_size_if_get_mtu_t;


typedef struct ncm_ipc_msg_if_get_mtu_resp_st {
    SYSTEM_STATUS                   rtn_status;
    NCM_IF_MTU_t                    if_mtu;
} ncm_ipc_msg_if_get_mtu_resp_t;

typedef struct ncm_ipc_msg_size_if_get_mtu_resp_st {
    ncm_ipc_msg_type_t                              type;
    ncm_ipc_msg_if_get_mtu_resp_t                   data;
} ncm_ipc_msg_size_if_get_mtu_resp_t;


/* DHCP */
typedef struct ncm_ipc_msg_if_get_trsp_phys_stat_st {
    NCM_IF_Name_t                   if_name;
} ncm_ipc_msg_if_get_trsp_phys_stat_t;

typedef struct ncm_ipc_msg_size_if_get_trsp_phys_stat_st {
    ncm_ipc_msg_type_t                                    type;
    ncm_ipc_msg_if_get_trsp_phys_stat_t                   data;
} ncm_ipc_msg_size_if_get_trsp_phys_stat_t;


typedef struct ncm_ipc_msg_if_get_trsp_phys_stat_resp_st {
    SYSTEM_STATUS                       rtn_status;
    NCM_IF_TransportPhysicalSettings_t  if_phys_set;
    bool                                if_phys_carr;
} ncm_ipc_msg_if_get_trsp_phys_stat_resp_t;

typedef struct ncm_ipc_msg_size_if_get_trsp_phys_stat_resp_st {
    ncm_ipc_msg_type_t                                             type;
    ncm_ipc_msg_if_get_trsp_phys_stat_resp_t                       data;
} ncm_ipc_msg_size_if_get_trsp_phys_stat_resp_t;


/* DHCP */
typedef struct ncm_ipc_msg_if_dhcp_negolease_st {
    NCM_IF_Name_t                   if_name;
    NCM_DHCPFlags_t                 if_dhcp_options;
} ncm_ipc_msg_if_dhcp_negolease_t;

typedef struct ncm_ipc_msg_size_if_dhcp_negolease_st {
    ncm_ipc_msg_type_t                                type;
    ncm_ipc_msg_if_dhcp_negolease_t                   data;
} ncm_ipc_msg_size_if_dhcp_negolease_t;


typedef struct ncm_ipc_msg_if_dhcp_negolease_resp_st {
    SYSTEM_STATUS                   rtn_status;
} ncm_ipc_msg_if_dhcp_negolease_resp_t;

typedef struct ncm_ipc_msg_size_if_dhcp_negolease_resp_st {
    ncm_ipc_msg_type_t                                     type;
    ncm_ipc_msg_if_dhcp_negolease_resp_t                   data;
} ncm_ipc_msg_size_if_dhcp_negolease_resp_t;

/* DHCP6 */
typedef struct ncm_ipc_msg_if_dhcp6_negolease_st {
    NCM_IF_Name_t                   if_name;
    NCM_DHCPFlags_t                 if_dhcp6_options;
} ncm_ipc_msg_if_dhcp6_negolease_t;

typedef struct ncm_ipc_msg_size_if_dhcp6_negolease_st {
    ncm_ipc_msg_type_t                                type;
    ncm_ipc_msg_if_dhcp6_negolease_t                   data;
} ncm_ipc_msg_size_if_dhcp6_negolease_t;


typedef struct ncm_ipc_msg_if_dhcp6_negolease_resp_st {
    SYSTEM_STATUS                   rtn_status;
} ncm_ipc_msg_if_dhcp6_negolease_resp_t;

typedef struct ncm_ipc_msg_size_if_dhcp6_negolease_resp_st {
    ncm_ipc_msg_type_t                                     type;
    ncm_ipc_msg_if_dhcp6_negolease_resp_t                   data;
} ncm_ipc_msg_size_if_dhcp6_negolease_resp_t;

typedef struct ncm_ipc_msg_if_dhcp_getlease_st {
    NCM_IF_Name_t                   if_name;
} ncm_ipc_msg_if_dhcp_getlease_t;

typedef struct ncm_ipc_msg_size_if_dhcp_getlease_st {
    ncm_ipc_msg_type_t                               type;
    ncm_ipc_msg_if_dhcp_getlease_t                   data;
} ncm_ipc_msg_size_if_dhcp_getlease_t;


typedef struct ncm_ipc_msg_if_dhcp_getlease_resp_st {
    SYSTEM_STATUS                   rtn_status;
    NCM_DHCPFlags_t                 if_dhcp_options;
    NCM_IF_Address_t                if_dhcp_addr;
    NCM_AddressString_t             if_dhcp_gw;
    NCM_AddressString_t             if_dhcp_dns[2];
} ncm_ipc_msg_if_dhcp_getlease_resp_t;

typedef struct ncm_ipc_msg_size_if_dhcp_getlease_resp_st {
    ncm_ipc_msg_type_t                                    type;
    ncm_ipc_msg_if_dhcp_getlease_resp_t                   data;
} ncm_ipc_msg_size_if_dhcp_getlease_resp_t;

/* DHCP6 get lease */

typedef struct ncm_ipc_msg_if_dhcp6_getlease_st {
    NCM_IF_Name_t                   if_name;
} ncm_ipc_msg_if_dhcp6_getlease_t;

typedef struct ncm_ipc_msg_size_if_dhcp6_getlease_st {
    ncm_ipc_msg_type_t                               type;
    ncm_ipc_msg_if_dhcp6_getlease_t                   data;
} ncm_ipc_msg_size_if_dhcp6_getlease_t;


typedef struct ncm_ipc_msg_if_dhcp6_getlease_resp_st {
    SYSTEM_STATUS                   rtn_status;
    NCM_DHCPFlags_t                 if_dhcp6_options;
    NCM_IF_Address_t                if_dhcp6_addr;
    NCM_AddressString_t             if_dhcp6_gw;
    NCM_AddressString_t             if_dhcp6_dns[2];
} ncm_ipc_msg_if_dhcp6_getlease_resp_t;

typedef struct ncm_ipc_msg_size_if_dhcp6_getlease_resp_st {
    ncm_ipc_msg_type_t                                    type;
    ncm_ipc_msg_if_dhcp6_getlease_resp_t                   data;
} ncm_ipc_msg_size_if_dhcp6_getlease_resp_t;



typedef struct ncm_ipc_msg_if_dhcp_release_st {
    NCM_IF_Name_t                   if_name;
} ncm_ipc_msg_if_dhcp_release_t;

typedef struct ncm_ipc_msg_size_if_dhcp_release_st {
    ncm_ipc_msg_type_t                              type;
    ncm_ipc_msg_if_dhcp_release_t                   data;
} ncm_ipc_msg_size_if_dhcp_release_t;


typedef struct ncm_ipc_msg_if_dhcp_release_resp_st {
    SYSTEM_STATUS                   rtn_status;
} ncm_ipc_msg_if_dhcp_release_resp_t;

typedef struct ncm_ipc_msg_size_if_dhcp_release_resp_st {
    ncm_ipc_msg_type_t                                   type;
    ncm_ipc_msg_if_dhcp_release_resp_t                   data;
} ncm_ipc_msg_size_if_dhcp_release_resp_t;

/* DHCP6 */

typedef struct ncm_ipc_msg_if_dhcp6_release_st {
    NCM_IF_Name_t                   if_name;
} ncm_ipc_msg_if_dhcp6_release_t;

typedef struct ncm_ipc_msg_size_if_dhcp6_release_st {
    ncm_ipc_msg_type_t                              type;
    ncm_ipc_msg_if_dhcp6_release_t                   data;
} ncm_ipc_msg_size_if_dhcp6_release_t;


typedef struct ncm_ipc_msg_if_dhcp6_release_resp_st {
    SYSTEM_STATUS                   rtn_status;
} ncm_ipc_msg_if_dhcp6_release_resp_t;

typedef struct ncm_ipc_msg_size_if_dhcp6_release_resp_st {
    ncm_ipc_msg_type_t                                   type;
    ncm_ipc_msg_if_dhcp6_release_resp_t                   data;
} ncm_ipc_msg_size_if_dhcp6_release_resp_t;

/* Point-to-Point */
typedef struct ncm_ipc_msg_ppp_close_st {
    NCM_IF_Name_t                   if_name;
} ncm_ipc_msg_ppp_close_t;

typedef struct ncm_ipc_msg_size_ppp_close_st {
    ncm_ipc_msg_type_t                        type;
    ncm_ipc_msg_ppp_close_t                   data;
} ncm_ipc_msg_size_ppp_close_t;


typedef struct ncm_ipc_msg_ppp_close_resp_st {
    SYSTEM_STATUS                   rtn_status;
} ncm_ipc_msg_ppp_close_resp_t;

typedef struct ncm_ipc_msg_size_ppp_close_resp_st {
    ncm_ipc_msg_type_t                             type;
    ncm_ipc_msg_ppp_close_resp_t                   data;
} ncm_ipc_msg_size_ppp_close_resp_t;


typedef struct ncm_ipc_msg_ppp_get_opt_resp_st {
    SYSTEM_STATUS                   rtn_status;
    NCM_IF_Name_t                   if_name;
    uint32_t                        MTU;
    uint32_t                        MRU;
    NCM_AddressString_t             local_address;
    NCM_AddressString_t             peer_address;
    NCM_AddressString_t             default_gateway;
    NCM_AddressString_t             primary_dns;
    NCM_AddressString_t             secondary_dns;
} ncm_ipc_msg_ppp_get_opt_resp_t;

typedef struct ncm_ipc_msg_size_ppp_get_opt_resp_st {
    ncm_ipc_msg_type_t                               type;
    ncm_ipc_msg_ppp_get_opt_resp_t                   data;
} ncm_ipc_msg_size_ppp_get_opt_resp_t;


#define K_MAX_DEVICE_NAME_SIZE      32U
#define K_MAX_CHAT_SEQ_SIZE         64U
#define K_MAX_USER_NAME_SIZE        64U
#define K_MAX_SECRETS_SIZE          64U

typedef struct ncm_ipc_tty_conf_st {
    char                            name[K_MAX_DEVICE_NAME_SIZE];
    NCM_PPP_StopBits_t              stop_bits;
    NCM_PPP_Parity_t                parity;
    NCM_PPP_DataBits_t              data_bits;
    NCM_PPP_FlowControl_t           flow_ctrl;
    char                            xon;
    char                            xoff;
    NCM_PPP_TTYPeriph_t             modem_line;
} ncm_ipc_tty_conf_t;

typedef struct ncm_ipc_chat_conf_st {
    char                            chat_seq[K_MAX_CHAT_SEQ_SIZE];
    bool                            is_file_path;
} ncm_ipc_chat_conf_t;

typedef struct ncm_ipc_user_conf_st {
    char                            user[K_MAX_USER_NAME_SIZE];
    char                            chap_sec[K_MAX_SECRETS_SIZE];
    char                            aus_domain[K_MAX_SECRETS_SIZE];
    char                            pap_sec[K_MAX_SECRETS_SIZE];
    bool                            is_file_path;
} ncm_ipc_user_conf_t;

typedef struct ncm_ipc_msg_ppp_open_st {
    ncm_ipc_tty_conf_t              tty_conf;
    ncm_ipc_chat_conf_t             chat_conf;
    ncm_ipc_user_conf_t             user_conf;
    NCM_PPP_PPPConfiguration_t      conf;
    NCM_PPP_IPConfiguration_t       ip_conf;
    NCM_PPP_AppConfiguration_t      app_conf;
    bool                            is_prefix_used;
    uint32_t                        nb_phone_nb;
    ncm_phone_nb_t                  phone_nb[K_MAX_PHONE_NUMBERS];
    NCM_PPP_Baudrate_t              min_br;
    NCM_PPP_Baudrate_t              max_br;
    uint32_t                        timeout;
} ncm_ipc_msg_ppp_open_t;

typedef struct ncm_ipc_msg_size_ppp_open_st {
    ncm_ipc_msg_type_t                  type;
    ncm_ipc_msg_ppp_open_t              data;
} ncm_ipc_msg_size_ppp_open_t;


typedef struct ncm_ipc_msg_ppp_open_resp_st {
    SYSTEM_STATUS                   rtn_status;
} ncm_ipc_msg_ppp_open_resp_t;

typedef struct ncm_ipc_msg_size_ppp_open_resp_st {
    ncm_ipc_msg_type_t                            type;
    ncm_ipc_msg_ppp_open_resp_t                   data;
} ncm_ipc_msg_size_ppp_open_resp_t;


typedef struct ncm_ipc_msg_ppp_dial_type_set_st {
    NCM_PPP_DialType_t              dial_type;
} ncm_ipc_msg_ppp_dial_type_set_t;

typedef struct ncm_ipc_msg_size_ppp_dial_type_set_st {
    ncm_ipc_msg_type_t                           type;
    ncm_ipc_msg_ppp_dial_type_set_t              data;
} ncm_ipc_msg_size_ppp_dial_type_set_t;


typedef struct ncm_ipc_msg_ppp_dial_type_set_resp_st {
    SYSTEM_STATUS                   rtn_status;
} ncm_ipc_msg_ppp_dial_type_set_resp_t;

typedef struct ncm_ipc_msg_size_ppp_dial_type_set_resp_st {
    ncm_ipc_msg_type_t                                     type;
    ncm_ipc_msg_ppp_dial_type_set_resp_t                   data;
} ncm_ipc_msg_size_ppp_dial_type_set_resp_t;


typedef struct ncm_ipc_msg_ppp_dial_type_get_resp_st {
    NCM_PPP_DialType_t              dial_type;
    SYSTEM_STATUS                   rtn_status;
} ncm_ipc_msg_ppp_dial_type_get_resp_t;

typedef struct ncm_ipc_msg_size_ppp_dial_type_get_resp_st {
    ncm_ipc_msg_type_t                                type;
    ncm_ipc_msg_ppp_dial_type_get_resp_t              data;
} ncm_ipc_msg_size_ppp_dial_type_get_resp_t;


typedef struct ncm_ipc_msg_ppp_dial_prefix_set_st {
    NCM_PPP_DialPrefix_t            dial_prefix;
} ncm_ipc_msg_ppp_dial_prefix_set_t;

typedef struct ncm_ipc_msg_size_ppp_dial_prefix_set_st {
    ncm_ipc_msg_type_t                           type;
    ncm_ipc_msg_ppp_dial_prefix_set_t            data;
} ncm_ipc_msg_size_ppp_dial_prefix_set_t;


typedef struct ncm_ipc_msg_ppp_dial_prefix_set_resp_st {
    SYSTEM_STATUS                   rtn_status;
} ncm_ipc_msg_ppp_dial_prefix_set_resp_t;

typedef struct ncm_ipc_msg_size_ppp_dial_prefix_set_resp_st {
    ncm_ipc_msg_type_t                                       type;
    ncm_ipc_msg_ppp_dial_prefix_set_resp_t                   data;
} ncm_ipc_msg_size_ppp_dial_prefix_set_resp_t;


typedef struct ncm_ipc_msg_ppp_dial_prefix_get_resp_st {
    NCM_PPP_DialPrefix_t            dial_prefix;
    SYSTEM_STATUS                   rtn_status;
} ncm_ipc_msg_ppp_dial_prefix_get_resp_t;

typedef struct ncm_ipc_msg_size_ppp_dial_prefix_get_resp_st {
    ncm_ipc_msg_type_t                                type;
    ncm_ipc_msg_ppp_dial_prefix_get_resp_t            data;
} ncm_ipc_msg_size_ppp_dial_prefix_get_resp_t;


/* EVENT*/
typedef struct ncm_ipc_msg_monitor_evts_st {
/*  NCM_SESSION_Event_t             evt;*/
    NCM_SESSION_Event_t          evt;
} ncm_ipc_msg_monitor_evts_t;

typedef struct ncm_ipc_msg_size_monitor_evts_st {
    ncm_ipc_msg_type_t                     type;
    ncm_ipc_msg_monitor_evts_t             data;
} ncm_ipc_msg_size_monitor_evts_t;


typedef struct ncm_ipc_msg_monitor_evts_resp_st {
    SYSTEM_STATUS                   rtn_status;
} ncm_ipc_msg_monitor_evts_resp_t;

typedef struct ncm_ipc_msg_size_monitor_evts_resp_st {
    ncm_ipc_msg_type_t                                type;
    ncm_ipc_msg_monitor_evts_resp_t                   data;
} ncm_ipc_msg_size_monitor_evts_resp_t;


typedef struct ncm_ipc_msg_no_monitor_evts_st {
/*	 NCM_SESSION_Event_t             evt;*/
	 NCM_SESSION_Event_t          evt;
} ncm_ipc_msg_no_monitor_evts_t;

typedef struct ncm_ipc_msg_size_no_monitor_evts_st {
    ncm_ipc_msg_type_t                        type;
    ncm_ipc_msg_no_monitor_evts_t             data;
} ncm_ipc_msg_size_no_monitor_evts_t;


typedef struct ncm_ipc_msg_no_monitor_evts_resp_st {
    SYSTEM_STATUS                   rtn_status;
} ncm_ipc_msg_no_monitor_evts_resp_t;

typedef struct ncm_ipc_msg_size_no_monitor_evts_resp_st {
    ncm_ipc_msg_type_t                                   type;
    ncm_ipc_msg_no_monitor_evts_resp_t                   data;
} ncm_ipc_msg_size_no_monitor_evts_resp_t;


typedef struct ncm_ipc_msg_send_event_st {
/*  NCM_SESSION_Event_t             evt;*/
    NCM_SESSION_Event_t  		evt;
} ncm_ipc_msg_send_event_t;

typedef struct ncm_ipc_msg_size_send_event_st {
    ncm_ipc_msg_type_t                   type;
    ncm_ipc_msg_send_event_t             data;
} ncm_ipc_msg_size_send_event_t;


/*Uptime*/
typedef struct ncm_ipc_msg_get_uptime_st{
    NCM_UptimeFilter_t  filter;
    NCM_IF_Name_t       if_name;
}ncm_ipc_msg_get_uptime_t;

typedef struct ncm_ipc_msg_size_get_uptime_st{
    ncm_ipc_msg_type_t                   type;
    ncm_ipc_msg_get_uptime_t             data;
}ncm_ipc_msg_size_get_uptime_t;

typedef struct ncm_ipc_msg_get_uptime_resp_st{
    SYSTEM_STATUS   rtn_status;
    uint32_t        uptime;
}ncm_ipc_msg_get_uptime_resp_t;

typedef struct ncm_ipc_msg_size_get_uptime_resp_st{
    ncm_ipc_msg_type_t                   type;
    ncm_ipc_msg_get_uptime_resp_t        data;
}ncm_ipc_msg_size_get_uptime_resp_t;


/* NCM_IF_GetInterfaces / NCM_IF_GetInterfacesByType */

typedef struct ncm_ipc_msg_if_get_nb_interf_st {
    NCM_IF_Type_t                               if_type;
    NCM_IF_AccessMethod_t                       filter;
} ncm_ipc_msg_if_get_nb_interf_t;
NCM_CREATE_IPC_MSG_SIZE(if_get_nb_interf);

typedef struct ncm_ipc_msg_if_get_nb_interf_resp_st {
    SYSTEM_STATUS                               rtn_status;
    uint32_t                                    nb_interfaces;
} ncm_ipc_msg_if_get_nb_interf_resp_t;
NCM_CREATE_IPC_MSG_SIZE(if_get_nb_interf_resp);


typedef struct ncm_ipc_msg_if_get_interf_st {
    uint32_t                                    if_index;
    NCM_IF_Type_t                               if_type;
    NCM_IF_AccessMethod_t                       filter;
} ncm_ipc_msg_if_get_interf_t;
NCM_CREATE_IPC_MSG_SIZE(if_get_interf);

typedef struct ncm_ipc_msg_if_get_interf_resp_st {
    SYSTEM_STATUS           rtn_status;
    NCM_Interface_t         interface;
} ncm_ipc_msg_if_get_interf_resp_t;
NCM_CREATE_IPC_MSG_SIZE(if_get_interf_resp);


/* NCM_IF_GetInterfaceByName */
typedef struct ncm_ipc_msg_if_get_interf_by_name_st{
    NCM_IF_Name_t       if_name;
} ncm_ipc_msg_if_get_interf_by_name_t;

typedef struct ncm_ipc_msg_size_if_get_interf_by_name_st{
    ncm_ipc_msg_type_t                   type;
    ncm_ipc_msg_get_uptime_t             data;
} ncm_ipc_msg_size_if_get_interf_by_name_t;


typedef struct ncm_ipc_msg_if_get_interf_by_name_resp_st {
    SYSTEM_STATUS           rtn_status;
    NCM_Interface_t         interface;
} ncm_ipc_msg_if_get_interf_by_name_resp_t;
NCM_CREATE_IPC_MSG_SIZE(if_get_interf_by_name_resp);


/* NCM_IF_GetDefaultLANInterface */
typedef struct ncm_ipc_msg_if_get_dfl_lan_interf_resp_st {
    SYSTEM_STATUS           rtn_status;
    NCM_Interface_t         interface;
} ncm_ipc_msg_if_get_dfl_lan_interf_resp_t;

/*typedef struct ncm_ipc_msg_size_if_get_dfl_lan_interf_resp_st {
    ncm_ipc_msg_type_t                          type;
    ncm_ipc_msg_if_get_dfl_lan_interf_resp_t    data;
    } ncm_ipc_msg_size_if_get_dfl_lan_interf_resp_t;*/
NCM_CREATE_IPC_MSG_SIZE(if_get_dfl_lan_interf_resp);



/* NCM_IF_GetDefaultWANInterface */
typedef struct ncm_ipc_msg_if_get_dfl_wan_interf_resp_st {
    SYSTEM_STATUS           rtn_status;
    NCM_Interface_t         interface;
} ncm_ipc_msg_if_get_dfl_wan_interf_resp_t;
NCM_CREATE_IPC_MSG_SIZE(if_get_dfl_wan_interf_resp);


/* NCM_IF_SetEnabled */
typedef struct ncm_ipc_msg_if_set_enabled_st{
    NCM_IF_Name_t               if_name;
    bool                        is_enabled;
} ncm_ipc_msg_if_set_enabled_t;
NCM_CREATE_IPC_MSG_SIZE(if_set_enabled);

typedef struct ncm_ipc_msg_if_set_enabled_resp_st{
    SYSTEM_STATUS               rtn_status;
} ncm_ipc_msg_if_set_enabled_resp_t;
NCM_CREATE_IPC_MSG_SIZE(if_set_enabled_resp);


/* NCM_IF_GetEnabled */
typedef struct ncm_ipc_msg_if_get_enabled_st{
    NCM_IF_Name_t               if_name;
} ncm_ipc_msg_if_get_enabled_t;
NCM_CREATE_IPC_MSG_SIZE(if_get_enabled);

typedef struct ncm_ipc_msg_if_get_enabled_resp_st{
    SYSTEM_STATUS               rtn_status;
    bool                        is_enabled;
} ncm_ipc_msg_if_get_enabled_resp_t;
NCM_CREATE_IPC_MSG_SIZE(if_get_enabled_resp);


/* NCM_IP_GetGateway */

typedef struct ncm_ipc_msg_ip_get_gateway_st{
    NCM_IF_Name_t       if_name;
    uint32_t            filter;
} ncm_ipc_msg_ip_get_gateway_t;

typedef struct ncm_ipc_msg_size_ip_get_gateway_st{
    ncm_ipc_msg_type_t                   type;
    ncm_ipc_msg_ip_get_gateway_t         data;
} ncm_ipc_msg_size_ip_get_gateway_t;


typedef struct ncm_ipc_msg_ip_get_gateway_resp_st {
    SYSTEM_STATUS               rtn_status;
    struct sockaddr_storage     gateway;
} ncm_ipc_msg_ip_get_gateway_resp_t;

typedef struct ncm_ipc_msg_size_ip_get_gateway_resp_st {
    ncm_ipc_msg_type_t                       type;
    ncm_ipc_msg_ip_get_gateway_resp_t        data;
} ncm_ipc_msg_size_ip_get_gateway_resp_t;


/* NCM_IP_GetDNSAddresses */

typedef struct ncm_ipc_msg_ip_get_dns_addresses_st{
    NCM_IF_Name_t       if_name;
    uint32_t            filter;
} ncm_ipc_msg_ip_get_dns_addresses_t;

typedef struct ncm_ipc_msg_size_ip_get_dns_addresses_st{
    ncm_ipc_msg_type_t                   type;
    ncm_ipc_msg_ip_get_dns_addresses_t         data;
} ncm_ipc_msg_size_ip_get_dns_addresses_t;


typedef struct ncm_ipc_msg_ip_get_dns_addresses_resp_st {
    SYSTEM_STATUS               rtn_status;
    struct sockaddr_storage     primary_dns;
    struct sockaddr_storage     secondary_dns;
} ncm_ipc_msg_ip_get_dns_addresses_resp_t;

typedef struct ncm_ipc_msg_size_ip_get_dns_addresses_resp_st {
    ncm_ipc_msg_type_t                       type;
    ncm_ipc_msg_ip_get_dns_addresses_resp_t        data;
} ncm_ipc_msg_size_ip_get_dns_addresses_resp_t;


/* NCM_IP_GetAddressingType */

typedef struct ncm_ipc_msg_ip_get_addressing_type_st{
    NCM_IF_Name_t       if_name;
} ncm_ipc_msg_ip_get_addressing_type_t;

typedef struct ncm_ipc_msg_size_ip_get_addressing_type_st{
    ncm_ipc_msg_type_t                   type;
    ncm_ipc_msg_ip_get_addressing_type_t data;
} ncm_ipc_msg_size_ip_get_addressing_type_t;


typedef struct ncm_ipc_msg_ip_get_addressing_type_resp_st {
    SYSTEM_STATUS               rtn_status;
    NCM_IF_AddressingType_t     addressingType;
} ncm_ipc_msg_ip_get_addressing_type_resp_t;

typedef struct ncm_ipc_msg_size_ip_get_addressing_type_resp_st {
    ncm_ipc_msg_type_t                          type;
    ncm_ipc_msg_ip_get_addressing_type_resp_t   data;
} ncm_ipc_msg_size_ip_get_addressing_type_resp_t;


/* NCM_CableLink_GetState */

typedef struct ncm_ipc_msg_cl_get_state_st{
    NCM_IF_Name_t       if_name;
} ncm_ipc_msg_cl_get_state_t;

typedef struct ncm_ipc_msg_size_cl_get_state_st{
    ncm_ipc_msg_type_t                   type;
    ncm_ipc_msg_cl_get_state_t           data;
}ncm_ipc_msg_size_cl_get_state_t;


typedef struct ncm_ipc_msg_cl_get_state_resp_st {
    SYSTEM_STATUS           rtn_status;
    NCM_CableLink_State_t   state;
} ncm_ipc_msg_cl_get_state_resp_t;

typedef struct ncm_ipc_msg_size_cl_get_state_resp_st {
    ncm_ipc_msg_type_t                       type;
    ncm_ipc_msg_cl_get_state_resp_t          data;
} ncm_ipc_msg_size_cl_get_state_resp_t;


/* NCM_CableLink_GetInfo */

typedef struct ncm_ipc_msg_cl_get_info_st{
    NCM_IF_Name_t       if_name;
} ncm_ipc_msg_cl_get_info_t;

typedef struct ncm_ipc_msg_size_cl_get_info_st{
    ncm_ipc_msg_type_t                   type;
    ncm_ipc_msg_cl_get_info_t            data;
}ncm_ipc_msg_size_cl_get_info_t;


typedef struct ncm_ipc_msg_cl_get_info_resp_st {
    SYSTEM_STATUS           rtn_status;
    NCM_CableLink_Info_t    info;
} ncm_ipc_msg_cl_get_info_resp_t;

typedef struct ncm_ipc_msg_size_cl_get_info_resp_st {
    ncm_ipc_msg_type_t                       type;
    ncm_ipc_msg_cl_get_info_resp_t           data;
} ncm_ipc_msg_size_cl_get_info_resp_t;


/* NCM_CableLink_GetScanStatus */

typedef struct ncm_ipc_msg_cl_get_scan_status_st{
    NCM_IF_Name_t       if_name;
} ncm_ipc_msg_cl_get_scan_status_t;

typedef struct ncm_ipc_msg_size_cl_get_scan_status_st{
    ncm_ipc_msg_type_t                   type;
    ncm_ipc_msg_cl_get_scan_status_t     data;
}ncm_ipc_msg_size_cl_get_scan_status_t;


typedef struct ncm_ipc_msg_cl_get_scan_status_resp_st {
    SYSTEM_STATUS               rtn_status;
    NCM_CableLink_ScanStatus_t  scan_status;
} ncm_ipc_msg_cl_get_scan_status_resp_t;

typedef struct ncm_ipc_msg_size_cl_get_scan_status_resp_st {
    ncm_ipc_msg_type_t                       type;
    ncm_ipc_msg_cl_get_scan_status_resp_t    data;
} ncm_ipc_msg_size_cl_get_scan_status_resp_t;

/* NCM_CableLink_SetScanList */

/* TODO: Remove the hardcoded max value */
typedef struct ncm_ipc_msg_cl_set_scan_freq_st {
    NCM_IF_Name_t                    if_name;
    uint32_t                         nb_freq;
    NCM_CableLink_Frequency_t        freq[K_NCM_MAX_SCAN_FREQ_NB];
} ncm_ipc_msg_cl_set_scan_freq_t;

typedef struct ncm_ipc_msg_size_cl_set_scan_freq_st {
    ncm_ipc_msg_type_t                          type;
    ncm_ipc_msg_cl_set_scan_freq_t              data;
} ncm_ipc_msg_size_cl_set_scan_freq_t;


typedef struct ncm_ipc_msg_cl_set_scan_freq_resp_st {
    uint32_t                        rtn_status;
} ncm_ipc_msg_cl_set_scan_freq_resp_t;

typedef struct ncm_ipc_msg_size_cl_set_scan_freq_resp_st {
    ncm_ipc_msg_type_t                                type;
    ncm_ipc_msg_cl_set_scan_freq_resp_t               data;
} ncm_ipc_msg_size_cl_set_scan_freq_resp_t;


/* NCM_WANIP_GetConnectionStatus */

typedef struct ncm_ipc_msg_wanip_get_conn_status_st{
    NCM_IF_Name_t       if_name;
} ncm_ipc_msg_wanip_get_conn_status_t;

typedef struct ncm_ipc_msg_size_wanip_get_conn_status_st{
    ncm_ipc_msg_type_t                   type;
    ncm_ipc_msg_wanip_get_conn_status_t  data;
} ncm_ipc_msg_size_wanip_get_conn_status_t;


typedef struct ncm_ipc_msg_wanip_get_conn_status_resp_st {
    SYSTEM_STATUS                   rtn_status;
    NCM_WANIP_ConnectionStatus_t    conn_status;
} ncm_ipc_msg_wanip_get_conn_status_resp_t;

typedef struct ncm_ipc_msg_size_wanip_get_conn_status_resp_st {
    ncm_ipc_msg_type_t                       type;
    ncm_ipc_msg_wanip_get_conn_status_resp_t data;
} ncm_ipc_msg_size_wanip_get_conn_status_resp_t;


/* NCM_WANIP_GetLastConnectionError */

typedef struct ncm_ipc_msg_wanip_get_last_conn_error_st{
    NCM_IF_Name_t       if_name;
} ncm_ipc_msg_wanip_get_last_conn_error_t;

typedef struct ncm_ipc_msg_size_wanip_get_last_conn_error_st{
    ncm_ipc_msg_type_t                       type;
    ncm_ipc_msg_wanip_get_last_conn_error_t  data;
} ncm_ipc_msg_size_wanip_get_last_conn_error_t;


typedef struct ncm_ipc_msg_wanip_get_last_conn_error_resp_st {
    SYSTEM_STATUS                  rtn_status;
    NCM_WANIP_ConnectionError_t    last_error;
} ncm_ipc_msg_wanip_get_last_conn_error_resp_t;

typedef struct ncm_ipc_msg_size_wanip_get_last_conn_error_resp_st {
    ncm_ipc_msg_type_t                           type;
    ncm_ipc_msg_wanip_get_last_conn_error_resp_t data;
} ncm_ipc_msg_size_wanip_get_last_conn_error_resp_t;


/* NCM_WIFI_GetCapabilities */

typedef struct ncm_ipc_msg_wifi_get_capabilities_st {
    NCM_IF_Name_t                    if_name;
}ncm_ipc_msg_wifi_get_capabilities_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_get_capabilities);

typedef struct ncm_ipc_msg_wifi_get_capabilities_resp_st {
    SYSTEM_STATUS                  rtn_status;
    NCM_Wifi_Capabilities_t        capabilites;
}ncm_ipc_msg_wifi_get_capabilities_resp_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_get_capabilities_resp);


/* NCM_Wifi_InterfaceGetConfig */

typedef struct ncm_ipc_msg_wifi_interface_get_config_st {
    NCM_IF_Name_t                   if_name;
}ncm_ipc_msg_wifi_interface_get_config_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_interface_get_config);

typedef struct ncm_ipc_msg_wifi_interface_get_config_resp_st {
    SYSTEM_STATUS                   rtn_status;
    NCM_Wifi_InterfaceConfig_t      interfaceConfig;
}ncm_ipc_msg_wifi_interface_get_config_resp_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_interface_get_config_resp);


/* NCM_Wifi_ResetDefaultSettings */

typedef struct ncm_ipc_msg_wifi_reset_default_config_st {
    NCM_IF_Name_t                   if_name;
}ncm_ipc_msg_wifi_reset_default_config_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_reset_default_config);

typedef struct ncm_ipc_msg_wifi_reset_default_config_resp_st {
    SYSTEM_STATUS                   rtn_status;
}ncm_ipc_msg_wifi_reset_default_config_resp_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_reset_default_config_resp);


/* NCM_Wifi_ScanRequest */

typedef struct ncm_ipc_msg_wifi_scan_request_st {
    NCM_IF_Name_t                   if_name;
    NCM_Wifi_FrequencyBand_t        band;
}ncm_ipc_msg_wifi_scan_request_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_scan_request);

typedef struct ncm_ipc_msg_wifi_scan_request_resp_st {
    SYSTEM_STATUS                  rtn_status;
}ncm_ipc_msg_wifi_scan_request_resp_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_scan_request_resp);


/* NCM_Wifi_AbortScanRequest */

typedef struct ncm_ipc_msg_wifi_abort_scan_request_st {
    NCM_IF_Name_t                   if_name;
}ncm_ipc_msg_wifi_abort_scan_request_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_abort_scan_request);

typedef struct ncm_ipc_msg_wifi_abort_scan_request_resp_st {
    SYSTEM_STATUS                  rtn_status;
}ncm_ipc_msg_wifi_abort_scan_request_resp_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_abort_scan_request_resp);


/* NCM_Wifi_ScanRetrieveResults */

typedef struct ncm_ipc_msg_wifi_scan_retrieve_results_st {
    NCM_IF_Name_t                   if_name;
    uint32_t                        numScanInfo;
}ncm_ipc_msg_wifi_scan_retrieve_results_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_scan_retrieve_results);

typedef struct ncm_ipc_msg_wifi_scan_retrieve_results_resp_st {
    SYSTEM_STATUS                   rtn_status;     /*<! @brief  This field is filled with a valid SYSTEM_STATUS only in the last message. Otherwise it must be 0U. */
    NCM_Wifi_ScanInfo_t             scanInfo;       /*<! @brief  This field is filled only when rtn_status is 0U. */
    uint32_t                        scanInfoIndex;  /*<! @brief  Index in the array of the scanInfo field. */
    uint32_t                        numScanInfoReturned;
}ncm_ipc_msg_wifi_scan_retrieve_results_resp_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_scan_retrieve_results_resp);


/* NCM_Wifi_GetAccessPointInfo */

typedef struct ncm_ipc_msg_wifi_get_ap_info_st {
    NCM_IF_Name_t                   if_name;
    NCM_Wifi_AP_t                   AP;
}ncm_ipc_msg_wifi_get_ap_info_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_get_ap_info);

typedef struct ncm_ipc_msg_wifi_sget_ap_info_resp_st {
    SYSTEM_STATUS                   rtn_status;
    NCM_Wifi_AP_Information_t       APInfo;
}ncm_ipc_msg_wifi_get_ap_info_resp_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_get_ap_info_resp);


/* NCM_Wifi_SetConnectionConfig */

typedef struct ncm_ipc_msg_wifi_set_connection_config_st {
    NCM_IF_Name_t              if_name;
    NCM_Wifi_AP_t              AP;
    NCM_Wifi_Connect_t         encryption;
}ncm_ipc_msg_wifi_set_connection_config_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_set_connection_config);

typedef struct ncm_ipc_msg_wifi_set_connection_config_resp_st {
    SYSTEM_STATUS              rtn_status;
}ncm_ipc_msg_wifi_set_connection_config_resp_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_set_connection_config_resp);


/* NCM_Wifi_GetConnectionConfig */

typedef struct ncm_ipc_msg_wifi_get_connection_config_st {
    NCM_IF_Name_t                    if_name;
}ncm_ipc_msg_wifi_get_connection_config_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_get_connection_config);

typedef struct ncm_ipc_msg_wifi_get_connection_config_resp_st {
    SYSTEM_STATUS              rtn_status;
    NCM_Wifi_AP_t              AP;
    NCM_Wifi_Connect_t         encryption;
    NCM_Wifi_ConnectionStatus_t connectionStatus;
}ncm_ipc_msg_wifi_get_connection_config_resp_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_get_connection_config_resp);


/* NCM_Wifi_GetConnectionStatus */

typedef struct ncm_ipc_msg_wifi_get_connection_status_st {
    NCM_IF_Name_t                    if_name;
}ncm_ipc_msg_wifi_get_connection_status_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_get_connection_status);

typedef struct ncm_ipc_msg_wifi_get_connection_status_resp_st {
    SYSTEM_STATUS               rtn_status;
    NCM_Wifi_AP_t               AP;
    NCM_Wifi_Connect_t          encryption;
    NCM_Wifi_ConnectionStatus_t connectionStatus;
}ncm_ipc_msg_wifi_get_connection_status_resp_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_get_connection_status_resp);


/* NCM_Wifi_SetConnectionPassphrase */

typedef struct ncm_ipc_msg_wifi_set_connection_passphrase_st {
    NCM_IF_Name_t               if_name;
    NCM_Wifi_Passphrase_t       passphrase;
}ncm_ipc_msg_wifi_set_connection_passphrase_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_set_connection_passphrase);

typedef struct ncm_ipc_msg_wifi_set_connection_passphrase_resp_st {
    SYSTEM_STATUS               rtn_status;
}ncm_ipc_msg_wifi_set_connection_passphrase_resp_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_set_connection_passphrase_resp);


/* NCM_Wifi_GetConnectionPassphrase */

typedef struct ncm_ipc_msg_wifi_get_connection_passphrase_st {
    NCM_IF_Name_t               if_name;
}ncm_ipc_msg_wifi_get_connection_passphrase_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_get_connection_passphrase);

typedef struct ncm_ipc_msg_wifi_get_connection_passphrase_resp_st {
    SYSTEM_STATUS               rtn_status;
    NCM_Wifi_Passphrase_t       passphrase;
}ncm_ipc_msg_wifi_get_connection_passphrase_resp_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_get_connection_passphrase_resp);


/* NCM_Wifi_PowerControl */

typedef struct ncm_ipc_msg_wifi_power_control_st {
    NCM_IF_Name_t               if_name;
    NCM_Wifi_PowerState_t       powerState;
}ncm_ipc_msg_wifi_power_control_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_power_control);

typedef struct ncm_ipc_msg_wifi_power_control_resp_st {
    SYSTEM_STATUS               rtn_status;
}ncm_ipc_msg_wifi_power_control_resp_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_power_control_resp);


/* NCM_Wifi_PowerGetState */

typedef struct ncm_ipc_msg_wifi_power_get_state_st {
    NCM_IF_Name_t               if_name;
}ncm_ipc_msg_wifi_power_get_state_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_power_get_state);

typedef struct ncm_ipc_msg_wifi_power_get_state_resp_st {
    SYSTEM_STATUS               rtn_status;
    NCM_Wifi_PowerState_t       powerState;
}ncm_ipc_msg_wifi_power_get_state_resp_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_power_get_state_resp);

/* NCM_Wifi_WPS_InitiateRegistration */

typedef struct ncm_ipc_msg_wifi_wps_initiate_registration_st {
    NCM_IF_Name_t               if_name;
    NCM_Wifi_Register_Ex_t      registerInfoEx;
}ncm_ipc_msg_wifi_wps_initiate_registration_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_wps_initiate_registration);

typedef struct ncm_ipc_msg_wifi_wps_initiate_registration_resp_st {
    SYSTEM_STATUS               rtn_status;
}ncm_ipc_msg_wifi_wps_initiate_registration_resp_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_wps_initiate_registration_resp);


/* NCM_Wifi_WPS_CancelRegistration */

typedef struct ncm_ipc_msg_wifi_wps_cancel_registration_st {
    NCM_IF_Name_t             if_name;
}ncm_ipc_msg_wifi_wps_cancel_registration_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_wps_cancel_registration);

typedef struct ncm_ipc_msg_wifi_wps_cancel_registration_resp_st {
    SYSTEM_STATUS               rtn_status;
}ncm_ipc_msg_wifi_wps_cancel_registration_resp_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_wps_cancel_registration_resp);


/* NCM_Wifi_WPS_GetCredentials */

typedef struct ncm_ipc_msg_wifi_wps_get_credentials_st {
    NCM_IF_Name_t               if_name;
}ncm_ipc_msg_wifi_wps_get_credentials_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_wps_get_credentials);

typedef struct ncm_ipc_msg_wifi_wps_get_credentials_resp_st {
    SYSTEM_STATUS               rtn_status;
    NCM_Wifi_Credentials_t      credentials;
}ncm_ipc_msg_wifi_wps_get_credentials_resp_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_wps_get_credentials_resp);


/* NCM_Wifi_WPS_GenerateDevPwd */

typedef struct ncm_ipc_msg_wifi_wps_generate_dev_pwd_st {
    NCM_IF_Name_t               if_name;
}ncm_ipc_msg_wifi_wps_generate_dev_pwd_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_wps_generate_dev_pwd);

typedef struct ncm_ipc_msg_wifi_wps_generate_dev_pwd_resp_st {
    SYSTEM_STATUS               rtn_status;
    NCM_Wifi_DevicePwd_t        devicePwd;
}ncm_ipc_msg_wifi_wps_generate_dev_pwd_resp_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_wps_generate_dev_pwd_resp);


/* NCM_Wifi_AP_SetConfig */

typedef struct ncm_ipc_msg_wifi_ap_set_config_st {
    NCM_IF_Name_t               if_name;
    NCM_Wifi_AP_Config_t        config;
}ncm_ipc_msg_wifi_ap_set_config_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_ap_set_config);

typedef struct ncm_ipc_msg_wifi_ap_set_config_resp_st {
    SYSTEM_STATUS               rtn_status;
}ncm_ipc_msg_wifi_ap_set_config_resp_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_ap_set_config_resp);


/* NCM_Wifi_AP_GetConfig */

typedef struct ncm_ipc_msg_wifi_ap_get_config_st {
    NCM_IF_Name_t               if_name;
}ncm_ipc_msg_wifi_ap_get_config_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_ap_get_config);

typedef struct ncm_ipc_msg_wifi_ap_get_config_resp_st {
    SYSTEM_STATUS               rtn_status;
    NCM_Wifi_AP_Config_t        config;
}ncm_ipc_msg_wifi_ap_get_config_resp_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_ap_get_config_resp);


/* NCM_Wifi_AP_GetAssociatedDevices */

typedef struct ncm_ipc_msg_wifi_ap_get_associated_devices_st {
    NCM_IF_Name_t               if_name;
    uint32_t                    numDevices;
}ncm_ipc_msg_wifi_ap_get_associated_devices_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_ap_get_associated_devices);

typedef struct ncm_ipc_msg_wifi_ap_get_associated_devices_resp_st {
    SYSTEM_STATUS               rtn_status;
    NCM_Wifi_MacAddress_t       addr;
    uint32_t                    numDevicesReturned;
    uint32_t                    deviceIndex;
}ncm_ipc_msg_wifi_ap_get_associated_devices_resp_t;
NCM_CREATE_IPC_MSG_SIZE(wifi_ap_get_associated_devices_resp);


/* NCM_DHCP_ALG_GetCapabilities */

typedef struct ncm_ipc_msg_dhcp_alg_get_capabilities_st {
    NCM_IF_Name_t               if_name;
} ncm_ipc_msg_dhcp_alg_get_capabilities_t;
NCM_CREATE_IPC_MSG_SIZE(dhcp_alg_get_capabilities);

typedef struct ncm_ipc_msg_dhcp_alg_get_capabilities_resp_st {
    SYSTEM_STATUS               rtn_status;
    NCM_DHCP_ALG_Capabilities_t capabilities;
} ncm_ipc_msg_dhcp_alg_get_capabilities_resp_t;
NCM_CREATE_IPC_MSG_SIZE(dhcp_alg_get_capabilities_resp);


/* NCM_DHCP_ALG_GetInfo */

typedef struct ncm_ipc_msg_dhcp_alg_get_info_st {
    NCM_IF_Name_t       if_name;
} ncm_ipc_msg_dhcp_alg_get_info_t;
NCM_CREATE_IPC_MSG_SIZE(dhcp_alg_get_info);

typedef struct ncm_ipc_msg_dhcp_alg_get_info_resp_st {
    SYSTEM_STATUS                   rtn_status;
    NCM_DHCP_ALG_Info_t             status;
} ncm_ipc_msg_dhcp_alg_get_info_resp_t;
NCM_CREATE_IPC_MSG_SIZE(dhcp_alg_get_info_resp);


/* NCM_DHCP_ALG_GetConfig */

typedef struct ncm_ipc_msg_dhcp_alg_get_config_st {
    NCM_IF_Name_t       if_name;
} ncm_ipc_msg_dhcp_alg_get_config_t;
NCM_CREATE_IPC_MSG_SIZE(dhcp_alg_get_config);

typedef struct ncm_ipc_msg_dhcp_alg_get_config_resp_st {
    SYSTEM_STATUS                   rtn_status;
    NCM_DHCP_ALG_Config_t           config;
} ncm_ipc_msg_dhcp_alg_get_config_resp_t;
NCM_CREATE_IPC_MSG_SIZE(dhcp_alg_get_config_resp);


/* NCM_DHCP_ALG_SetConfig */

typedef struct ncm_ipc_msg_dhcp_alg_set_config_st {
    NCM_IF_Name_t                   if_name;
    NCM_DHCP_ALG_Config_t           config;
} ncm_ipc_msg_dhcp_alg_set_config_t;
NCM_CREATE_IPC_MSG_SIZE(dhcp_alg_set_config);

typedef struct ncm_ipc_msg_dhcp_alg_set_config_resp_st {
    SYSTEM_STATUS                   rtn_status;
} ncm_ipc_msg_dhcp_alg_set_config_resp_t;
NCM_CREATE_IPC_MSG_SIZE(dhcp_alg_set_config_resp);


/* NCM_DHCP_ALG_InitiateSearch */

typedef struct ncm_ipc_msg_dhcp_alg_initiate_search_st {
    NCM_IF_Name_t                   if_name;
    uint32_t                        numInterfaces;
    NCM_DHCP_ALG_InterfaceInfo_t    interfaces;
} ncm_ipc_msg_dhcp_alg_initiate_search_t;
NCM_CREATE_IPC_MSG_SIZE(dhcp_alg_initiate_search);

typedef struct ncm_ipc_msg_dhcp_alg_initiate_search_resp_st {
    SYSTEM_STATUS                   rtn_status;
} ncm_ipc_msg_dhcp_alg_initiate_search_resp_t;
NCM_CREATE_IPC_MSG_SIZE(dhcp_alg_initiate_search_resp);


/* NCM_DHCP_ALG_CancelSearch */

typedef struct ncm_ipc_msg_dhcp_alg_cancel_search_st {
    NCM_IF_Name_t                   if_name;
} ncm_ipc_msg_dhcp_alg_cancel_search_t;
NCM_CREATE_IPC_MSG_SIZE(dhcp_alg_cancel_search);

typedef struct ncm_ipc_msg_dhcp_alg_cancel_search_resp_st {
    SYSTEM_STATUS                   rtn_status;
} ncm_ipc_msg_dhcp_alg_cancel_search_resp_t;
NCM_CREATE_IPC_MSG_SIZE(dhcp_alg_cancel_search_resp);


/* NCM_DHCP_ALG_GetSearchStatus */

typedef struct ncm_ipc_msg_dhcp_alg_get_search_status_st {
    NCM_IF_Name_t                   if_name;
} ncm_ipc_msg_dhcp_alg_get_search_status_t;
NCM_CREATE_IPC_MSG_SIZE(dhcp_alg_get_search_status);

typedef struct ncm_ipc_msg_dhcp_alg_get_search_status_resp_st {
    SYSTEM_STATUS                   rtn_status;
    NCM_DHCP_ALG_SearchStatus_t     searchStatus;
} ncm_ipc_msg_dhcp_alg_get_search_status_resp_t;
NCM_CREATE_IPC_MSG_SIZE(dhcp_alg_get_search_status_resp);

/*
 * New Handle API
 */

typedef struct ncm_ipc_msg_create_route_handle_resp_st {
    SYSTEM_STATUS                   rtn_status;
    NCM_RouteHandle_t				routeHandle;
} ncm_ipc_msg_create_route_handle_resp_t;
NCM_CREATE_IPC_MSG_SIZE(create_route_handle_resp);

/*To redefined*/
typedef struct ncm_ipc_msg_get_route_handles_st {
	uint32_t		nb;
	uint32_t		filter;
} ncm_ipc_msg_get_route_handles_t;
NCM_CREATE_IPC_MSG_SIZE(get_route_handles);

typedef struct ncm_ipc_msg_get_route_handles_resp_st {
    SYSTEM_STATUS                   rtn_status;
    uint32_t						nb_return;
    NCM_RouteHandle_t				routeHandle;
} ncm_ipc_msg_get_route_handles_resp_t;
NCM_CREATE_IPC_MSG_SIZE(get_route_handles_resp);


typedef struct ncm_ipc_msg_get_default_route_handle_st {
    bool                            is_v6;
} ncm_ipc_msg_get_default_route_handle_t;
NCM_CREATE_IPC_MSG_SIZE(get_default_route_handle);

typedef struct ncm_ipc_msg_get_default_route_handle_resp_st {
    SYSTEM_STATUS                   rtn_status;
    NCM_RouteHandle_t               defaultRouteHandle;
} ncm_ipc_msg_get_default_route_handle_resp_t;
NCM_CREATE_IPC_MSG_SIZE(get_default_route_handle_resp);


typedef struct ncm_ipc_msg_set_route_src_addr_st {
	NCM_RouteHandle_t			routeHandle;
	struct sockaddr_storage 	routeSource;
} ncm_ipc_msg_set_route_src_addr_t;
NCM_CREATE_IPC_MSG_SIZE(set_route_src_addr);

typedef struct ncm_ipc_msg_set_route_src_addr_resp_st {
    SYSTEM_STATUS                   rtn_status;
} ncm_ipc_msg_set_route_src_addr_resp_t;
NCM_CREATE_IPC_MSG_SIZE(set_route_src_addr_resp);


typedef struct ncm_ipc_msg_set_route_st {
	NCM_RouteHandle_t	routeHandle;
	NCM_Route_t			route;
} ncm_ipc_msg_set_route_t;
NCM_CREATE_IPC_MSG_SIZE(set_route);

typedef struct ncm_ipc_msg_set_route_resp_st {
    SYSTEM_STATUS                   rtn_status;
} ncm_ipc_msg_set_route_resp_t;
NCM_CREATE_IPC_MSG_SIZE(set_route_resp);


typedef struct ncm_ipc_msg_get_route_st {
    NCM_RouteHandle_t   routeHandle;
} ncm_ipc_msg_get_route_t;
NCM_CREATE_IPC_MSG_SIZE(get_route);

typedef struct ncm_ipc_msg_get_route_resp_st {
    SYSTEM_STATUS                   rtn_status;
    NCM_Route_t                     route;
} ncm_ipc_msg_get_route_resp_t;
NCM_CREATE_IPC_MSG_SIZE(get_route_resp);


typedef struct ncm_ipc_msg_del_route_by_handle_st {
	NCM_RouteHandle_t	             routeHandle;
} ncm_ipc_msg_del_route_by_handle_t;
NCM_CREATE_IPC_MSG_SIZE(del_route_by_handle);

typedef struct ncm_ipc_msg_del_route_by_handle_resp_st {
    SYSTEM_STATUS                   rtn_status;
} ncm_ipc_msg_del_route_by_handle_resp_t;
NCM_CREATE_IPC_MSG_SIZE(del_route_by_handle_resp);


/*To redefined*/
typedef struct ncm_ipc_msg_get_addr_handles_st {
	NCM_IF_Name_t	ifName;
	uint32_t		nb;
	uint32_t		filter;
} ncm_ipc_msg_get_addr_handles_t;
NCM_CREATE_IPC_MSG_SIZE(get_addr_handles);

typedef struct ncm_ipc_msg_get_addr_handles_resp_st {
    SYSTEM_STATUS           rtn_status;
    uint32_t				nb_return;
    NCM_IP_AddressHandle_t	addressHandle;
} ncm_ipc_msg_get_addr_handles_resp_t;
NCM_CREATE_IPC_MSG_SIZE(get_addr_handles_resp);


typedef struct ncm_ipc_msg_get_addr_by_handle_st {
	NCM_IP_AddressHandle_t	addressHandle;
} ncm_ipc_msg_get_addr_by_handle_t;
NCM_CREATE_IPC_MSG_SIZE(get_addr_by_handle);

typedef struct ncm_ipc_msg_get_addr_by_handle_resp_st {
    SYSTEM_STATUS           rtn_status;
    NCM_IF_Address_t		address;
} ncm_ipc_msg_get_addr_by_handle_resp_t;
NCM_CREATE_IPC_MSG_SIZE(get_addr_by_handle_resp);


typedef struct ncm_ipc_msg_get_addr_type_st {
	NCM_IP_AddressHandle_t	addressHandle;
} ncm_ipc_msg_get_addr_type_t;
NCM_CREATE_IPC_MSG_SIZE(get_addr_type);

typedef struct ncm_ipc_msg_get_addr_type_resp_st {
    SYSTEM_STATUS           rtn_status;
    NCM_IF_AddressingType_t	addressAddressingType;
} ncm_ipc_msg_get_addr_type_resp_t;
NCM_CREATE_IPC_MSG_SIZE(get_addr_type_resp);


typedef struct ncm_ipc_msg_create_addr_handle_st {
	 NCM_IF_Name_t				ifName;
} ncm_ipc_msg_create_addr_handle_t;
NCM_CREATE_IPC_MSG_SIZE(create_addr_handle);

typedef struct ncm_ipc_msg_create_addr_handle_resp_st {
    SYSTEM_STATUS                   rtn_status;
    NCM_IP_AddressHandle_t			addressHandle;
} ncm_ipc_msg_create_addr_handle_resp_t;
NCM_CREATE_IPC_MSG_SIZE(create_addr_handle_resp);


typedef struct ncm_ipc_msg_get_addr_state_st {
	NCM_IP_AddressHandle_t	addressHandle;
} ncm_ipc_msg_get_addr_state_t;
NCM_CREATE_IPC_MSG_SIZE(get_addr_state);

typedef struct ncm_ipc_msg_get_addr_state_resp_st {
    SYSTEM_STATUS           rtn_status;
    NCM_IP_AddressState_t	addressState;
} ncm_ipc_msg_get_addr_state_resp_t;
NCM_CREATE_IPC_MSG_SIZE(get_addr_state_resp);


typedef struct ncm_ipc_msg_get_addr_lifetime_st {
	NCM_IP_AddressHandle_t	addressHandle;
} ncm_ipc_msg_get_addr_lifetime_t;
NCM_CREATE_IPC_MSG_SIZE(get_addr_lifetime);

typedef struct ncm_ipc_msg_get_addr_lifetime_resp_st {
    SYSTEM_STATUS           rtn_status;
	NCM_Time_t        		preferredLifetime;
	NCM_Time_t        		validLifetime;
} ncm_ipc_msg_get_addr_lifetime_resp_t;
NCM_CREATE_IPC_MSG_SIZE(get_addr_lifetime_resp);

typedef struct ncm_ipc_msg_set_addr_st {
	NCM_IP_AddressHandle_t	addressHandle;
	struct sockaddr_storage	address;
	uint8_t					prefixLength;
} ncm_ipc_msg_set_addr_t;
NCM_CREATE_IPC_MSG_SIZE(set_addr);

typedef struct ncm_ipc_msg_set_addr_resp_st {
    SYSTEM_STATUS                   rtn_status;
} ncm_ipc_msg_set_addr_resp_t;
NCM_CREATE_IPC_MSG_SIZE(set_addr_resp);

typedef struct ncm_ipc_msg_del_addr_by_handle_st {
	NCM_IP_AddressHandle_t	addressHandle;
} ncm_ipc_msg_del_addr_by_handle_t;
NCM_CREATE_IPC_MSG_SIZE(del_addr_by_handle);

typedef struct ncm_ipc_msg_del_addr_by_handle_resp_st {
    SYSTEM_STATUS                   rtn_status;
} ncm_ipc_msg_del_addr_by_handle_resp_t;
NCM_CREATE_IPC_MSG_SIZE(del_addr_by_handle_resp);


typedef struct ncm_ipc_msg_enable_autoconf_st {
	NCM_IF_Name_t           interface;
	NCM_IP_AUTOCONF_Options_t  options;
} ncm_ipc_msg_enable_autoconf_t;
NCM_CREATE_IPC_MSG_SIZE(enable_autoconf);

typedef struct ncm_ipc_msg_enable_autoconf_resp_st {
    SYSTEM_STATUS                   rtn_status;
} ncm_ipc_msg_enable_autoconf_resp_t;
NCM_CREATE_IPC_MSG_SIZE(enable_autoconf_resp);


typedef struct ncm_ipc_msg_disable_autoconf_st {
	NCM_IF_Name_t           interface;
} ncm_ipc_msg_disable_autoconf_t;
NCM_CREATE_IPC_MSG_SIZE(disable_autoconf);

typedef struct ncm_ipc_msg_disable_autoconf_resp_st {
    SYSTEM_STATUS                   rtn_status;
} ncm_ipc_msg_disable_autoconf_resp_t;
NCM_CREATE_IPC_MSG_SIZE(disable_autoconf_resp);


typedef struct ncm_ipc_msg_get_autoconf_opt_st {
	NCM_IF_Name_t           interface;
} ncm_ipc_msg_get_autoconf_opt_t;
NCM_CREATE_IPC_MSG_SIZE(get_autoconf_opt);

typedef struct ncm_ipc_msg_get_autoconf_opt_resp_st {
    SYSTEM_STATUS                   rtn_status;
	NCM_IP_AUTOCONF_Options_t  		options;
} ncm_ipc_msg_get_autoconf_opt_resp_t;
NCM_CREATE_IPC_MSG_SIZE(get_autoconf_opt_resp);

/* NCM_DHCP_SERVER_GetAddressesPool */

typedef struct ncm_ipc_msg_dhcp_server_get_addresses_pool_st {
    NCM_IF_Name_t                   if_name;
    uint32_t                        filter;
} ncm_ipc_msg_dhcp_server_get_addresses_pool_t;
NCM_CREATE_IPC_MSG_SIZE(dhcp_server_get_addresses_pool);

typedef struct ncm_ipc_msg_dhcp_server_get_addresses_pool_resp_st {
    SYSTEM_STATUS                   rtn_status;
    struct sockaddr_storage         poolStartAddress;
    struct sockaddr_storage         poolEndAddress;
} ncm_ipc_msg_dhcp_server_get_addresses_pool_resp_t;
NCM_CREATE_IPC_MSG_SIZE(dhcp_server_get_addresses_pool_resp);


/* NCM_PortMapping_GetEntryByDescr */

/* Reduced PM structure to avoid increasing the IPC message size. */
typedef struct {
    struct sockaddr_storage         externalAddress;
    NCM_Port_t                      externalPort;
    NCM_Port_t                      internalPort;
    NCM_Protocol_t                  protocol;
    struct sockaddr_storage         internalClient;
    NCM_Time_t                      leaseDuration;
    char                            description[NCM_PORTMAPPING_DESCR_SIZE-48];
} ncm_ipc_msg_pm_t;

typedef struct ncm_ipc_msg_pm_get_entry_by_descr_st {
    char                            description[NCM_PORTMAPPING_DESCR_SIZE];
} ncm_ipc_msg_pm_get_entry_by_descr_t;
NCM_CREATE_IPC_MSG_SIZE(pm_get_entry_by_descr);

typedef struct ncm_ipc_msg_pm_get_entry_by_descr_resp_st {
    SYSTEM_STATUS                   rtn_status;
    ncm_ipc_msg_pm_t                portMapping;
    NCM_PortMapping_Handle_t        portMappingHandle;
} ncm_ipc_msg_pm_get_entry_by_descr_resp_t;
NCM_CREATE_IPC_MSG_SIZE(pm_get_entry_by_descr_resp);


/* NCM_PortMapping_GetEntryByHandle */

typedef struct ncm_ipc_msg_pm_get_entry_by_handle_st {
    NCM_PortMapping_Handle_t        portMappingHandle;
} ncm_ipc_msg_pm_get_entry_by_handle_t;
NCM_CREATE_IPC_MSG_SIZE(pm_get_entry_by_handle);

typedef struct ncm_ipc_msg_pm_get_entry_by_handle_resp_st {
    SYSTEM_STATUS                   rtn_status;
    ncm_ipc_msg_pm_t                portMapping;
} ncm_ipc_msg_pm_get_entry_by_handle_resp_t;
NCM_CREATE_IPC_MSG_SIZE(pm_get_entry_by_handle_resp);


/* NCM_PortMapping_AddEntry */

typedef struct ncm_ipc_msg_pm_add_entry_st {
    ncm_ipc_msg_pm_t                portMapping;
} ncm_ipc_msg_pm_add_entry_t;
NCM_CREATE_IPC_MSG_SIZE(pm_add_entry);

typedef struct ncm_ipc_msg_pm_add_entry_resp_st {
    SYSTEM_STATUS                   rtn_status;
    NCM_PortMapping_Handle_t        portMappingHandle;
} ncm_ipc_msg_pm_add_entry_resp_t;
NCM_CREATE_IPC_MSG_SIZE(pm_add_entry_resp);


/* NCM_PortMapping_DeleteEntryByHandle */

typedef struct ncm_ipc_msg_pm_del_entry_by_handle_st {
    NCM_PortMapping_Handle_t        portMappingHandle;
} ncm_ipc_msg_pm_del_entry_by_handle_t;
NCM_CREATE_IPC_MSG_SIZE(pm_del_entry_by_handle);

typedef struct ncm_ipc_msg_pm_del_entry_by_handle_resp_st {
    SYSTEM_STATUS                   rtn_status;
} ncm_ipc_msg_pm_del_entry_by_handle_resp_t;
NCM_CREATE_IPC_MSG_SIZE(pm_del_entry_by_handle_resp);



/* NCM_TIME_SetEnableState */

typedef struct ncm_ipc_msg_time_set_enable_state_st {
    bool                            enable;
} ncm_ipc_msg_time_set_enable_state_t;
NCM_CREATE_IPC_MSG_SIZE(time_set_enable_state);

typedef struct ncm_ipc_msg_time_set_enable_state_resp_st {
    SYSTEM_STATUS                   rtn_status;
} ncm_ipc_msg_time_set_enable_state_resp_t;
NCM_CREATE_IPC_MSG_SIZE(time_set_enable_state_resp);


/* NCM_TIME_GetEnableState */

typedef struct ncm_ipc_msg_time_get_enable_state_st {
    uint32_t                        dummy;      /* Dummy for STBS compilation. */
} ncm_ipc_msg_time_get_enable_state_t;
NCM_CREATE_IPC_MSG_SIZE(time_get_enable_state);

typedef struct ncm_ipc_msg_time_get_enable_state_resp_st {
    SYSTEM_STATUS                   rtn_status;
    bool                            enable;
} ncm_ipc_msg_time_get_enable_state_resp_t;
NCM_CREATE_IPC_MSG_SIZE(time_get_enable_state_resp);


/* NCM_TIME_SetServers */

typedef struct ncm_ipc_msg_time_set_servers_st {
    NCM_URL_t                       primaryServerURL;
    NCM_URL_t                       secondaryServerURL;
} ncm_ipc_msg_time_set_servers_t;
NCM_CREATE_IPC_MSG_SIZE(time_set_servers);

typedef struct ncm_ipc_msg_time_set_servers_resp_st {
    SYSTEM_STATUS                   rtn_status;
} ncm_ipc_msg_time_set_servers_resp_t;
NCM_CREATE_IPC_MSG_SIZE(time_set_servers_resp);


/* NCM_TIME_GetServers */

/* reduced size type to be compatible with itc */
typedef  char NCM_URL_compact_t[NCM_URL_SIZE-20];

typedef struct ncm_ipc_msg_time_get_servers_st {
    uint32_t                        dummy;      /* Dummy for STBS compilation. */
} ncm_ipc_msg_time_get_servers_t;
NCM_CREATE_IPC_MSG_SIZE(time_get_servers);

typedef struct ncm_ipc_msg_time_get_servers_resp_st {
    SYSTEM_STATUS                   rtn_status;
    NCM_URL_compact_t               primaryServerURL;
    NCM_URL_compact_t               secondaryServerURL;
} ncm_ipc_msg_time_get_servers_resp_t;
NCM_CREATE_IPC_MSG_SIZE(time_get_servers_resp);

#ifdef MOCA_SUPPORTED

typedef struct ncm_ipc_msg_moca_set_freq_st {
    NCM_IF_Name_t                   if_name;
    NCM_MOCA_ChannelFrequency_t     frequency;
}ncm_ipc_msg_moca_set_freq_t;
NCM_CREATE_IPC_MSG_SIZE(moca_set_freq);

typedef struct ncm_ipc_msg_moca_set_freq_resp_st {
    SYSTEM_STATUS                   rtn_status;
}ncm_ipc_msg_moca_set_freq_resp_t;
NCM_CREATE_IPC_MSG_SIZE(moca_set_freq_resp);

typedef struct ncm_ipc_msg_moca_get_current_freq_st {
    NCM_IF_Name_t                   if_name;
}ncm_ipc_msg_moca_get_current_freq_t;
NCM_CREATE_IPC_MSG_SIZE(moca_get_current_freq);

typedef struct ncm_ipc_msg_moca_get_current_freq_resp_st {
    SYSTEM_STATUS                   rtn_status;
    NCM_MOCA_ChannelFrequency_t     channelFrequency;
}ncm_ipc_msg_moca_get_current_freq_resp_t;
NCM_CREATE_IPC_MSG_SIZE(moca_get_current_freq_resp);

typedef struct ncm_ipc_msg_moca_set_password_st {
    NCM_IF_Name_t                   if_name;
    NCM_MOCA_Password_t             password;
}ncm_ipc_msg_moca_set_password_t;
NCM_CREATE_IPC_MSG_SIZE(moca_set_password);

typedef struct ncm_ipc_msg_moca_set_password_resp_st {
    SYSTEM_STATUS                   rtn_status;
}ncm_ipc_msg_moca_set_password_resp_t;
NCM_CREATE_IPC_MSG_SIZE(moca_set_password_resp);

typedef struct ncm_ipc_msg_moca_get_password_st {
    NCM_IF_Name_t                   if_name;
}ncm_ipc_msg_moca_get_password_t;
NCM_CREATE_IPC_MSG_SIZE(moca_get_password);

typedef struct ncm_ipc_msg_moca_get_password_resp_st {
    SYSTEM_STATUS                   rtn_status;
    NCM_MOCA_Password_t             password;
}ncm_ipc_msg_moca_get_password_resp_t;
NCM_CREATE_IPC_MSG_SIZE(moca_get_password_resp);

typedef struct ncm_ipc_msg_moca_set_operating_band_st {
    NCM_IF_Name_t                   if_name;
    NCM_MOCA_FrequencyBand_t        operatingBand;
}ncm_ipc_msg_moca_set_operating_band_t;
NCM_CREATE_IPC_MSG_SIZE(moca_set_operating_band);

typedef struct ncm_ipc_msg_moca_set_operating_band_resp_st {
    SYSTEM_STATUS                   rtn_status;
}ncm_ipc_msg_moca_set_operating_band_resp_t;
NCM_CREATE_IPC_MSG_SIZE(moca_set_operating_band_resp);

typedef struct ncm_ipc_msg_moca_set_wob_enabled_st {
    NCM_IF_Name_t                   if_name;
    bool                            isWoBEnabled;
}ncm_ipc_msg_moca_set_wob_enabled_t;
NCM_CREATE_IPC_MSG_SIZE(moca_set_wob_enabled);

typedef struct ncm_ipc_msg_moca_set_wob_enabled_resp_st {
    SYSTEM_STATUS                   rtn_status;
}ncm_ipc_msg_moca_set_wob_enabled_resp_t;
NCM_CREATE_IPC_MSG_SIZE(moca_set_wob_enabled_resp);

typedef struct ncm_ipc_msg_moca_get_operating_band_st {
    NCM_IF_Name_t                   if_name;
}ncm_ipc_msg_moca_get_operating_band_t;
NCM_CREATE_IPC_MSG_SIZE(moca_get_operating_band);

typedef struct ncm_ipc_msg_moca_get_operating_band_resp_st {
    SYSTEM_STATUS                   rtn_status;
    NCM_MOCA_FrequencyBand_t        operatingBand;
}ncm_ipc_msg_moca_get_operating_band_resp_t;
NCM_CREATE_IPC_MSG_SIZE(moca_get_operating_band_resp);

typedef struct ncm_ipc_msg_moca_get_state_st {
    NCM_IF_Name_t                   if_name;
}ncm_ipc_msg_moca_get_state_t;
NCM_CREATE_IPC_MSG_SIZE(moca_get_state);

typedef struct ncm_ipc_msg_moca_get_state_resp_st {
    SYSTEM_STATUS                   rtn_status;
    NCM_MOCA_InterfaceState_t       interfaceState;
}ncm_ipc_msg_moca_get_state_resp_t;
NCM_CREATE_IPC_MSG_SIZE(moca_get_state_resp);

#endif  /* MOCA_SUPPORTED */


typedef struct ncm_ipc_msg_st {
    ncm_ipc_msg_type_t          type;
    union {
        ncm_ipc_msg_create_sess_resp_t              create_sess_resp;
        ncm_ipc_msg_destroy_sess_resp_t             destroy_sess_resp;
        ncm_ipc_msg_monitor_evts_t                  monitor_evt;
        ncm_ipc_msg_monitor_evts_resp_t             monitor_evt_resp;
        ncm_ipc_msg_no_monitor_evts_t               no_monitor_evt;
        ncm_ipc_msg_no_monitor_evts_resp_t          no_monitor_evt_resp;
        ncm_ipc_msg_send_event_t                    send_evt;
        ncm_ipc_msg_open_conf_t                     open_conf;
        ncm_ipc_msg_open_conf_resp_t                open_conf_resp;
        ncm_ipc_msg_apply_conf_resp_t               apply_conf_resp;
        ncm_ipc_msg_abort_apply_resp_t              abort_apply_resp;
        ncm_ipc_msg_commit_conf_resp_t              commit_conf_resp;
        ncm_ipc_msg_close_conf_resp_t               close_conf_resp;
        ncm_ipc_msg_route_t                         add_route;
        ncm_ipc_msg_route_resp_t                    add_route_resp;
        ncm_ipc_msg_route_t                         del_route;
        ncm_ipc_msg_route_resp_t                    del_route_resp;
        ncm_ipc_msg_route_get_nb_entries_t          rt_get_nb_entries;
        ncm_ipc_msg_route_get_nb_entries_resp_t     rt_get_nb_entries_resp;
        ncm_ipc_msg_route_get_entry_t               rt_get_entry;
        ncm_ipc_msg_route_get_entry_resp_t          rt_get_entry_resp;
        ncm_ipc_msg_dns_get_nb_servers_resp_t       dns_get_nb_srv_resp;
        ncm_ipc_msg_dns_get_srv_t                   dns_get_srv;
        ncm_ipc_msg_dns_get_srv_resp_t              dns_get_srv_resp;
        ncm_ipc_msg_dns_set_nb_servers_t            dns_set_nb_srv;
        ncm_ipc_msg_dns_set_nb_servers_resp_t       dns_set_nb_srv_resp;
        ncm_ipc_msg_dns_set_srv_t                   dns_set_srv;
        ncm_ipc_msg_dns_set_srv_resp_t              dns_set_srv_resp;
        ncm_ipc_msg_dns_get_current_servers_t       dns_get_current_servers;
        ncm_ipc_msg_dns_get_current_servers_resp_t  dns_get_current_servers_resp;
        ncm_ipc_msg_if_get_nb_addr_t                if_get_nb_addr;
        ncm_ipc_msg_if_get_nb_addr_resp_t           if_get_nb_addr_resp;
        ncm_ipc_msg_if_get_addr_t                   if_get_addr;
        ncm_ipc_msg_if_get_addr_resp_t              if_get_addr_resp;
        ncm_ipc_msg_if_add_addr_t                   if_add_addr;
        ncm_ipc_msg_if_add_addr_resp_t              if_add_addr_resp;
        ncm_ipc_msg_if_del_addr_t                   if_del_addr;
        ncm_ipc_msg_if_del_addr_resp_t              if_del_addr_resp;
        ncm_ipc_msg_if_set_flags_t                  if_set_flags;
        ncm_ipc_msg_if_set_flags_resp_t             if_set_flags_resp;
        ncm_ipc_msg_if_get_flags_t                  if_get_flags;
        ncm_ipc_msg_if_get_flags_resp_t             if_get_flags_resp;
        ncm_ipc_msg_if_get_hwaddr_t                 if_get_hwaddr;
        ncm_ipc_msg_if_get_hwaddr_resp_t            if_get_hwaddr_resp;
        ncm_ipc_msg_if_reset_stats_t                if_reset_stats;
        ncm_ipc_msg_if_reset_stats_resp_t           if_reset_stats_resp;
        ncm_ipc_msg_if_get_stats_t                  if_get_stats;
        ncm_ipc_msg_if_get_stats_resp_t             if_get_stats_resp;
        ncm_ipc_msg_if_set_mtu_t                    if_set_mtu;
        ncm_ipc_msg_if_set_mtu_resp_t               if_set_mtu_resp;
        ncm_ipc_msg_if_get_mtu_t                    if_get_mtu;
        ncm_ipc_msg_if_get_mtu_resp_t               if_get_mtu_resp;
        ncm_ipc_msg_if_get_trsp_phys_stat_t         if_get_tr_ph_st;
        ncm_ipc_msg_if_get_trsp_phys_stat_resp_t    if_get_tr_ph_st_resp;
        ncm_ipc_msg_if_dhcp_negolease_t             if_dhcp_negolease;
        ncm_ipc_msg_if_dhcp_negolease_resp_t        if_dhcp_negolease_resp;
        ncm_ipc_msg_if_dhcp6_negolease_t            if_dhcp6_negolease;
        ncm_ipc_msg_if_dhcp6_negolease_resp_t       if_dhcp6_negolease_resp;
        ncm_ipc_msg_if_dhcp_getlease_t              if_dhcp_getlease;
        ncm_ipc_msg_if_dhcp_getlease_resp_t         if_dhcp_getlease_resp;
        ncm_ipc_msg_if_dhcp6_getlease_t             if_dhcp6_getlease;
        ncm_ipc_msg_if_dhcp6_getlease_resp_t        if_dhcp6_getlease_resp;
        ncm_ipc_msg_if_dhcp_release_t               if_dhcp_release;
        ncm_ipc_msg_if_dhcp_release_resp_t          if_dhcp_release_resp;
        ncm_ipc_msg_if_dhcp6_release_t              if_dhcp6_release;
        ncm_ipc_msg_if_dhcp6_release_resp_t         if_dhcp6_release_resp;
        ncm_ipc_msg_ppp_open_t                      ppp_open;
        ncm_ipc_msg_ppp_open_resp_t                 ppp_open_resp;
        ncm_ipc_msg_ppp_close_t                     ppp_close;
        ncm_ipc_msg_ppp_close_resp_t                ppp_close_resp;
        ncm_ipc_msg_ppp_get_opt_resp_t              ppp_get_opt_resp;
        ncm_ipc_msg_ppp_dial_type_set_t             ppp_dial_type_set;
        ncm_ipc_msg_ppp_dial_type_set_resp_t        ppp_dial_type_set_resp;
        ncm_ipc_msg_ppp_dial_type_get_resp_t        ppp_dial_type_get_resp;
        ncm_ipc_msg_ppp_dial_prefix_set_t           ppp_dial_prefix_set;
        ncm_ipc_msg_ppp_dial_prefix_set_resp_t      ppp_dial_prefix_set_resp;
        ncm_ipc_msg_ppp_dial_prefix_get_resp_t      ppp_dial_prefix_get_resp;
        ncm_ipc_msg_get_uptime_t                    uptime_get;
        ncm_ipc_msg_get_uptime_resp_t               uptime_get_resp;
        ncm_ipc_msg_if_get_nb_interf_t              if_get_nb_interf; /* IF_GET_NB_INTERFACES */
        ncm_ipc_msg_if_get_nb_interf_resp_t         if_get_nb_interf_resp; /* IF_GET_NB_INTERFACES_RESP */
        ncm_ipc_msg_if_get_interf_t                 if_get_interf; /* IF_GET_INTERFACE */
        ncm_ipc_msg_if_get_interf_resp_t            if_get_interf_resp; /* IF_GET_INTERFACE_RESP */
        ncm_ipc_msg_if_get_interf_by_name_t         if_get_interf_by_name; /* IF_GET_INTERFACE_BY_NAME */
        ncm_ipc_msg_if_get_interf_by_name_resp_t    if_get_interf_by_name_resp; /* IF_GET_INTERFACE_BY_NAME_RESP */
        ncm_ipc_msg_if_get_dfl_lan_interf_resp_t    if_get_dfl_lan_interf_resp; /* IF_GET_DEFAULT_LAN_INTERFACE_RESP */
        ncm_ipc_msg_if_get_dfl_wan_interf_resp_t    if_get_dfl_wan_interf_resp; /* IF_GET_DEFAULT_WAN_INTERFACE_RESP */
        ncm_ipc_msg_if_set_enabled_t                if_set_enabled;
        ncm_ipc_msg_if_set_enabled_resp_t           if_set_enabled_resp;
        ncm_ipc_msg_if_get_enabled_t                if_get_enabled;
        ncm_ipc_msg_if_get_enabled_resp_t           if_get_enabled_resp;
        ncm_ipc_msg_ip_get_gateway_t                ip_get_gateway; /* IP_GET_GATEWAY */
        ncm_ipc_msg_ip_get_gateway_resp_t           ip_get_gateway_resp; /* IP_GET_GATEWAY_RESP */
        ncm_ipc_msg_ip_get_dns_addresses_t          ip_get_dns_addresses; /* IP_GET_DNS_ADDRESSES */
        ncm_ipc_msg_ip_get_dns_addresses_resp_t     ip_get_dns_addresses_resp; /* IP_GET_DNS_ADDRESSES_RESP */
        ncm_ipc_msg_ip_get_addressing_type_t        ip_get_addressing_type; /* IP_GET_ADDRESSING_TYPE */
        ncm_ipc_msg_ip_get_addressing_type_resp_t   ip_get_addressing_type_resp; /* IP_GET_ADDRESSING_TYPE_RESP */
        ncm_ipc_msg_cl_get_state_t                  cl_get_state; /* CL_GET_STATE */
        ncm_ipc_msg_cl_get_state_resp_t             cl_get_state_resp; /* CL_GET_STATE_RESP */
        ncm_ipc_msg_cl_get_info_t                   cl_get_info; /* CL_GET_INFO */
        ncm_ipc_msg_cl_get_info_resp_t              cl_get_info_resp; /* CL_GET_INFO_RESP */
        ncm_ipc_msg_cl_get_scan_status_t            cl_get_scan_status; /* CL_GET_SCAN_STATUS */
        ncm_ipc_msg_cl_get_scan_status_resp_t       cl_get_scan_status_resp; /* CL_GET_SCAN_STATUS_RESP */
        ncm_ipc_msg_cl_set_scan_freq_t              cl_set_scan_freq; /* CL_SET_SCAN_FREQ */
        ncm_ipc_msg_cl_set_scan_freq_resp_t         cl_set_scan_freq_resp; /* CL_SET_SCAN_FREQ_RESP */
        ncm_ipc_msg_wanip_get_conn_status_t         wanip_get_conn_status; /* WANIP_GET_CONNECTION_STATUS */
        ncm_ipc_msg_wanip_get_conn_status_resp_t    wanip_get_conn_status_resp; /* WANIP_GET_CONNECTION_STATUS_RESP */
        ncm_ipc_msg_wanip_get_last_conn_error_t     wanip_get_last_conn_error; /* WANIP_GET_LAST_CONNECTION_ERROR */
        ncm_ipc_msg_wanip_get_last_conn_error_resp_t wanip_get_last_conn_error_resp; /* WANIP_GET_LAST_CONNECTION_ERROR_RESP */
        ncm_ipc_msg_wifi_get_capabilities_t         wifi_get_capabilities; /* WIFI_GET_CAPABILITIES*/
        ncm_ipc_msg_wifi_get_capabilities_resp_t    wifi_get_capabilities_resp; /* WIFI_GET_CAPABILITIES_RESP */
        ncm_ipc_msg_wifi_interface_get_config_t     wifi_interface_get_config; /* WIFI_INTERFACE_GET_CONFIG*/
        ncm_ipc_msg_wifi_interface_get_config_resp_t wifi_interface_get_config_resp; /* WIFI_INTERFACE_GET_CONFIG_RESP */
        ncm_ipc_msg_wifi_reset_default_config_t      wifi_reset_config; /* WIFI_RESET_DEFAULT_CONFIG*/
        ncm_ipc_msg_wifi_reset_default_config_resp_t wifi_reset_config_resp; /* WIFI_RESET_DEFAULT_CONFIG_RESP */
        ncm_ipc_msg_wifi_scan_request_t                 wifi_scan_request;              /* WIFI_SCAN_REQUEST */
        ncm_ipc_msg_wifi_scan_request_resp_t            wifi_scan_request_resp;         /* WIFI_SCAN_REQUEST_RESP */
        ncm_ipc_msg_wifi_abort_scan_request_t           wifi_abort_scan_request;        /* WIFI_ABORT_SCAN_REQUEST */
        ncm_ipc_msg_wifi_abort_scan_request_resp_t      wifi_abort_scan_request_resp;   /* WIFI_ABORT_SCAN_REQUEST_RESP */
        ncm_ipc_msg_wifi_scan_retrieve_results_t        wifi_scan_retrieve_results;     /* WIFI_SCAN_RETRIEVE_RESULTS */
        ncm_ipc_msg_wifi_scan_retrieve_results_resp_t   wifi_scan_retrieve_results_resp;    /* WIFI_SCAN_RETRIEVE_RESULTS_RESP */
        ncm_ipc_msg_wifi_get_ap_info_t                  wifi_get_ap_info;           /* WIFI_GET_AP_INFO */
        ncm_ipc_msg_wifi_get_ap_info_resp_t             wifi_get_ap_info_resp;      /* WIFI_GET_AP_INFO */
        ncm_ipc_msg_wifi_set_connection_config_t        wifi_set_connection_config;   /* WIFI_SET_CONNECTION_CONFIG*/
        ncm_ipc_msg_wifi_set_connection_config_resp_t   wifi_set_connection_config_resp;  /* WIFI_SET_CONNECTION_CONFIG_RESP */
        ncm_ipc_msg_wifi_get_connection_config_t        wifi_get_connection_config;   /* WIFI_GET_CONNECTION_CONFIG*/
        ncm_ipc_msg_wifi_get_connection_config_resp_t   wifi_get_connection_config_resp;  /* WIFI_GET_CONNECTION_CONFIG_RESP */
        ncm_ipc_msg_wifi_get_connection_status_t        wifi_get_connection_status;   /* WIFI_GET_CONNECTION_STATUS*/
        ncm_ipc_msg_wifi_get_connection_status_resp_t   wifi_get_connection_status_resp;  /* WIFI_GET_CONNECTION_STATUS_RESP */
        ncm_ipc_msg_wifi_set_connection_passphrase_t        wifi_set_connection_passphrase;         /* WIFI_SET_CONNECTION_PASSPHRASE */
        ncm_ipc_msg_wifi_set_connection_passphrase_resp_t   wifi_set_connection_passphrase_resp;    /* WIFI_SET_CONNECTION_PASSPHRASE_RESP */
        ncm_ipc_msg_wifi_get_connection_passphrase_t        wifi_get_connection_passphrase;         /* WIFI_GET_CONNECTION_PASSPHRASE */
        ncm_ipc_msg_wifi_get_connection_passphrase_resp_t   wifi_get_connection_passphrase_resp;    /* WIFI_GET_CONNECTION_PASSPHRASE_RESP */
        ncm_ipc_msg_wifi_power_control_t            wifi_power_control;                 /* WIFI_POWER_CONTROL*/
        ncm_ipc_msg_wifi_power_control_resp_t       wifi_power_control_resp;            /* WIFI_POWER_CONTROL_RESP */
        ncm_ipc_msg_wifi_power_get_state_t          wifi_power_get_state;               /* WIFI_POWER_GET_STATE*/
        ncm_ipc_msg_wifi_power_get_state_resp_t     wifi_power_get_state_resp;          /* WIFI_POWER_GET_STATE_RESP */
        ncm_ipc_msg_wifi_wps_initiate_registration_t      wifi_wps_initiate_registration; /* WIFI_WPS_INITIATE_REGISTRATION*/
        ncm_ipc_msg_wifi_wps_initiate_registration_resp_t wifi_wps_initiate_registration_resp; /* WIFI_WPS_INITIATE_REGISTRATION_RESP */
        ncm_ipc_msg_wifi_wps_cancel_registration_t      wifi_wps_cancel_registration;   /* WIFI_WPS_CANCEL_REGISTRATION*/
        ncm_ipc_msg_wifi_wps_cancel_registration_resp_t wifi_wps_cancel_registration_resp; /* WIFI_WPS_CANCEL_REGISTRATION_RESP */
        ncm_ipc_msg_wifi_wps_get_credentials_t      wifi_wps_get_credentials;           /* WIFI_WPS_GET_CREDENTIALS*/
        ncm_ipc_msg_wifi_wps_get_credentials_resp_t wifi_wps_get_credentials_resp;      /* WIFI_WPS_GET_CREDENTIALS_RESP */
        ncm_ipc_msg_wifi_wps_generate_dev_pwd_t      wifi_wps_generate_dev_pwd;         /* WIFI_WPS_GENERATE_DEV_PWD*/
        ncm_ipc_msg_wifi_wps_generate_dev_pwd_resp_t wifi_wps_generate_dev_pwd_resp;    /* WIFI_WPS_GENERATE_DEV_PWD_RESP */
        ncm_ipc_msg_wifi_ap_set_config_t             wifi_ap_set_config;                /* WIFI_AP_SET_CONFIG*/
        ncm_ipc_msg_wifi_ap_set_config_resp_t        wifi_ap_set_config_resp;           /* WIFI_AP_SET_CONFIG_RESP */
        ncm_ipc_msg_wifi_ap_get_config_t             wifi_ap_get_config;                /* WIFI_AP_GET_CONFIG*/
        ncm_ipc_msg_wifi_ap_get_config_resp_t        wifi_ap_get_config_resp;           /* WIFI_AP_GET_CONFIG_RESP */
        ncm_ipc_msg_wifi_ap_get_associated_devices_t wifi_ap_get_associated_devices;    /* WIFI_AP_GET_ASSOCIATED_DEVICES*/
        ncm_ipc_msg_wifi_ap_get_associated_devices_resp_t wifi_ap_get_associated_devices_resp; /* WIFI_AP_GET_ASSOCIATED_DEVICES_RESP */
        ncm_ipc_msg_dhcp_alg_get_capabilities_t     dhcp_alg_get_capabilities;          /* DHCP_ALG_GET_CAPABILITIES */
        ncm_ipc_msg_dhcp_alg_get_capabilities_resp_t dhcp_alg_get_capabilities_resp;    /* DHCP_ALG_GET_CAPABILITIES_RESP */
        ncm_ipc_msg_dhcp_alg_get_info_t             dhcp_alg_get_info;                  /* DHCP_ALG_GET_INFO */
        ncm_ipc_msg_dhcp_alg_get_info_resp_t        dhcp_alg_get_info_resp;             /* DHCP_ALG_GET_INFO_RESP */
        ncm_ipc_msg_dhcp_alg_get_config_t           dhcp_alg_get_config;                /* DHCP_ALG_GET_CONFIG */
        ncm_ipc_msg_dhcp_alg_get_config_resp_t      dhcp_alg_get_config_resp;           /* DHCP_ALG_GET_CONFIG_RESP */
        ncm_ipc_msg_dhcp_alg_set_config_t           dhcp_alg_set_config;                /* DHCP_ALG_SET_CONFIG */
        ncm_ipc_msg_dhcp_alg_set_config_resp_t      dhcp_alg_set_config_resp;           /* DHCP_ALG_GET_CONFIG_RESP */
        ncm_ipc_msg_dhcp_alg_initiate_search_t      dhcp_alg_initiate_search;           /* DHCP_ALG_INITIATE_SEARCH */
        ncm_ipc_msg_dhcp_alg_initiate_search_resp_t dhcp_alg_initiate_search_resp;      /* DHCP_ALG_INITIATE_SEARCH_RESP */
        ncm_ipc_msg_dhcp_alg_cancel_search_t        dhcp_alg_cancel_search;             /* DHCP_ALG_CANCEL_SEARCH */
        ncm_ipc_msg_dhcp_alg_cancel_search_resp_t   dhcp_alg_cancel_search_resp;        /* DHCP_ALG_CANCEL_SEARCH_RESP */
        ncm_ipc_msg_dhcp_alg_get_search_status_t    dhcp_alg_get_search_status;         /* DHCP_ALG_GET_SEARCH_STATUS */
        ncm_ipc_msg_dhcp_alg_get_search_status_resp_t dhcp_alg_get_search_status_resp;  /* DHCP_ALG_GET_SEARCH_STATUS_RESP */
        ncm_ipc_msg_dhcp_server_get_addresses_pool_t        dhcp_server_get_addresses_pool;         /* DHCP_SERVER_GET_ADDRESSES_POOL */
        ncm_ipc_msg_dhcp_server_get_addresses_pool_resp_t   dhcp_server_get_addresses_pool_resp;    /* DHCP_SERVER_GET_ADDRESSES_POOL_RESP */
        ncm_ipc_msg_pm_get_entry_by_descr_t         pm_get_entry_by_descr;              /* PM_GET_ENTRY_BY_DESCR */
        ncm_ipc_msg_pm_get_entry_by_descr_resp_t    pm_get_entry_by_descr_resp;         /* PM_GET_ENTRY_BY_DESCR_RESP */
        ncm_ipc_msg_pm_get_entry_by_handle_t        pm_get_entry_by_handle;             /* PM_GET_ENTRY_BY_HANDLE */
        ncm_ipc_msg_pm_get_entry_by_handle_resp_t   pm_get_entry_by_handle_resp;        /* PM_GET_ENTRY_BY_HANDLE_RESP */
        ncm_ipc_msg_pm_add_entry_t                  pm_add_entry;                       /* PM_ADD_ENTRY */
        ncm_ipc_msg_pm_add_entry_resp_t             pm_add_entry_resp;                  /* PM_ADD_ENTRY_RESP */
        ncm_ipc_msg_pm_del_entry_by_handle_t        pm_del_entry_by_handle;             /* PM_DEL_ENTRY_BY_HANDLE */
        ncm_ipc_msg_pm_del_entry_by_handle_resp_t   pm_del_entry_by_handle_resp;        /* PM_DEL_ENTRY_BY_HANDLE_RESP */
        ncm_ipc_msg_time_set_enable_state_t         time_set_enable_state;              /* TIME_SET_ENABLE */
        ncm_ipc_msg_time_set_enable_state_resp_t    time_set_enable_state_resp;         /* TIME_SET_ENABLE_RESP */
        ncm_ipc_msg_time_get_enable_state_t         time_get_enable_state;              /* TIME_GET_ENABLE */
        ncm_ipc_msg_time_get_enable_state_resp_t    time_get_enable_state_resp;         /* TIME_GET_ENABLE_RESP */
        ncm_ipc_msg_time_set_servers_t              time_set_servers;                   /* TIME_SET_SERVERS */
        ncm_ipc_msg_time_set_servers_resp_t         time_set_servers_resp;              /* TIME_SET_SERVERS_RESP */
        ncm_ipc_msg_time_get_servers_t              time_get_servers;                   /* TIME_GET_SERVERS */
        ncm_ipc_msg_time_get_servers_resp_t         time_get_servers_resp;              /* TIME_GET_SERVERS_RESP */
        ncm_ipc_msg_create_route_handle_resp_t		create_route_handle_resp;			/*CREATE_ROUTE_HANDLE_RESP*/
        ncm_ipc_msg_get_route_handles_t				get_route_handles;					/*GET_ROUTE_HANDLES*/
        ncm_ipc_msg_get_route_handles_resp_t		get_route_handles_resp;				/*GET_ROUTE_HANDLES_RESP*/
        ncm_ipc_msg_get_default_route_handle_t      get_default_route_handle;           /*GET_DEFAULT_ROUTE_HANDLE*/
        ncm_ipc_msg_get_default_route_handle_resp_t get_default_route_handle_resp;      /*GET_DEFAULT_ROUTE_HANDLE_RESP*/
        ncm_ipc_msg_set_route_src_addr_t			set_route_src_addr;					/*SET_RT_SRC_ADRESS*/
        ncm_ipc_msg_set_route_src_addr_resp_t		set_route_src_addr_resp;			/*SET_RT_SRC_ADRESS_RESP*/
        ncm_ipc_msg_set_route_t						set_route;							/*SET_ROUTE*/
        ncm_ipc_msg_set_route_resp_t				set_route_resp;						/*SET_ROUTE_RESP*/
        ncm_ipc_msg_get_route_t                     get_route;                          /*GET_ROUTE*/
        ncm_ipc_msg_get_route_resp_t                get_route_resp;                     /*GET_ROUTE_RESP*/
        ncm_ipc_msg_del_route_by_handle_t			del_route_by_handle;				/*DEL_ROUTE_BY_HANDLE*/
        ncm_ipc_msg_del_route_by_handle_resp_t		del_route_by_handle_resp;			/*DEL_ROUTE_BY_HANDLE_RESP*/
        ncm_ipc_msg_get_addr_handles_t				get_addr_handles;					/*GET_ADDR_HANDLES*/
        ncm_ipc_msg_get_addr_handles_resp_t			get_addr_handles_resp;				/*GET_ADDR_HANDLES_RESP*/
        ncm_ipc_msg_get_addr_by_handle_t			get_addr_by_handle;					/*GET_ADDR_BY_HANDLE*/
        ncm_ipc_msg_get_addr_by_handle_resp_t		get_addr_by_handle_resp;			/*GET_ADDR_BY_HANDLE_RESP*/
        ncm_ipc_msg_get_addr_type_t					get_addr_type;						/*GET_ADDR_TYPE*/
        ncm_ipc_msg_get_addr_type_resp_t			get_addr_type_resp;					/*GET_ADDR_TYPE_RESP*/
        ncm_ipc_msg_create_addr_handle_t			create_addr_handle;					/*CREATE_ADDR_HANDLE*/
        ncm_ipc_msg_create_addr_handle_resp_t		create_addr_handle_resp;			/*CREATE_ADDR_HANDLE_RESP*/
        ncm_ipc_msg_get_addr_state_t				get_addr_state;						/*GET_ADDR_STATE*/
        ncm_ipc_msg_get_addr_state_resp_t			get_addr_state_resp;				/*GET_ADDR_STATE_RESP*/
        ncm_ipc_msg_get_addr_lifetime_t				get_addr_lifetime;					/*GET_ADDR_LIFETIME*/
        ncm_ipc_msg_get_addr_lifetime_resp_t		get_addr_lifetime_resp;				/*GET_ADDR_LIFETIME_RESP*/
        ncm_ipc_msg_set_addr_t						set_addr;							/*SET_ADDR*/
        ncm_ipc_msg_set_addr_resp_t					set_addr_resp;						/*SET_ADDR_RESP*/
        ncm_ipc_msg_set_addr_t						set_addr_by_prefix;					/*SET_ADDR_BY_PREFIX*/
        ncm_ipc_msg_set_addr_resp_t					set_addr_by_prefix_resp;			/*SET_ADDR_BY_PREFIX_RESP*/
        ncm_ipc_msg_del_addr_by_handle_t			del_addr_by_handle;					/*DEL_ADDR_BY_HANDLE*/
        ncm_ipc_msg_del_addr_by_handle_resp_t		del_addr_by_handle_resp;			/*DEL_ADDR_BY_HANDLE_RESP*/
        ncm_ipc_msg_enable_autoconf_t				enable_autoconf;					/*ENABLE_AUTOCONF*/
        ncm_ipc_msg_enable_autoconf_resp_t			enable_autoconf_resp;				/*ENABLE_AUTOCONF_RESP*/
        ncm_ipc_msg_disable_autoconf_t				disable_autoconf;					/*DISABLE_AUTOCONF*/
        ncm_ipc_msg_disable_autoconf_resp_t			disable_autoconf_resp;				/*DISABLE_AUTOCONF_RESP*/
        ncm_ipc_msg_get_autoconf_opt_t				get_autoconf_opt;					/*GET_AUTOCONF_OPT*/
        ncm_ipc_msg_get_autoconf_opt_resp_t			get_autoconf_opt_resp;				/*GET_AUTOCONF_OPT_RESP*/
    #ifdef MOCA_SUPPORTED
        ncm_ipc_msg_moca_set_freq_t                 moca_set_freq;
        ncm_ipc_msg_moca_set_freq_resp_t            moca_set_freq_resp;
        ncm_ipc_msg_moca_get_current_freq_t         moca_get_current_freq;
        ncm_ipc_msg_moca_get_current_freq_resp_t    moca_get_current_freq_resp;
        ncm_ipc_msg_moca_set_password_t             moca_set_password;
        ncm_ipc_msg_moca_set_password_resp_t        moca_set_password_resp;
        ncm_ipc_msg_moca_set_wob_enabled_t          moca_set_wob_enabled;
        ncm_ipc_msg_moca_set_wob_enabled_resp_t     moca_set_wob_enabled_resp;
        ncm_ipc_msg_moca_get_password_t             moca_get_password;
        ncm_ipc_msg_moca_get_password_resp_t        moca_get_password_resp;
        ncm_ipc_msg_moca_set_operating_band_t       moca_set_operating_band;
        ncm_ipc_msg_moca_set_operating_band_resp_t  moca_set_operating_band_resp;
        ncm_ipc_msg_moca_get_operating_band_t       moca_get_operating_band;
        ncm_ipc_msg_moca_get_operating_band_resp_t  moca_get_operating_band_resp;
        ncm_ipc_msg_moca_get_state_t                moca_get_state;
        ncm_ipc_msg_moca_get_state_resp_t           moca_get_state_resp;
    #endif
    } data;
} ncm_ipc_msg_t;

typedef enum ncm_itc_msg_type_e {
   ITC_NO_MESSAGE = 0,
   ITC_RUN_LEVEL_REQUEST,
   ITC_DYN_PROT_REGISTER,
   ITC_IPC_MSG_RECEIVED,
   ITC_DHCP_CALLBACK,
   ITC_PPPD_CALLBACK,
   ITC_APPLY_DONE,
   ITC_APPLY_DONE_ACK,
   ITC_ABORT_APPLY,
   ITC_PRE_SHUTDOWN,
   ITC_PPP_NETCONF_CALLBACK,
   ITC_LAST
} ncm_itc_msg_type_t;

typedef struct ncm_itc_msg_rlr_st {
    NcmRunLevelRequest     req;
    uint32_t             hdl;
} ncm_itc_msg_rlr_t;

typedef struct ncm_itc_msg_dyn_prot_register_st {
    NCM_DynamicProtocolRegistration_t   *dyn_prot_reg;
} ncm_itc_msg_dyn_prot_register_t;

typedef struct ncm_itc_msg_ipc_mrcv_st {
    IPC_ConnectionHandle        conn;
    uint32_t                    session_id;
    ncm_ipc_msg_t               msg;
} ncm_itc_msg_ipc_mrcv_t;

/* DHCP Callback */
typedef struct ncm_itc_msg_dhcp_callback_st {
    NCM_IF_Name_t               interface;
    SYSTEM_STATUS               rtn_status;
    NCM_DHCPFlags_t             dhcp_flags;
    uint32_t                    dhcp_changes;
    bool                        is_v6;
} ncm_itc_msg_dhcp_callback_t;
#define NCM_DHCP_CHANGE_ADDRESS (0x00000001U)
#define NCM_DHCP_CHANGE_ROUTE   (0x00000002U)
#define NCM_DHCP_CHANGE_DNS     (0x00000004U)

/* PPPD Callback */
typedef struct ncm_itc_msg_pppd_callback_st {
    NCM_IF_Name_t               interface;
    SYSTEM_STATUS               rtn_status;
} ncm_itc_msg_pppd_callback_t;



/* PPP Network configuration callback */
#define NCM_PPP_CHANGE_MTU       (0x00000001U)
#define NCM_PPP_CHANGE_FLAGS     (0x00000002U)
#define NCM_PPP_CHANGE_ADDRESS   (0x00000004U)
#define NCM_PPP_CHANGE_DNS       (0x00000008U)


/* Structure sent to handle the PPP network configuration callback */
typedef struct ncm_itc_struct_ppp_netconf_callback_st {
    uint32_t                    ppp_changes;          /* flags to identify what the message carries, see NCM_PPP_CHANGE_* flags */
    NCM_IF_Name_t               interface_name; 
    uint32_t                    mtu;
    uint32_t                    interface_flags;
    bool                        is_address_added;           /* true to add an address, false to delete it */
    NCM_IF_Address_t            ppp_address;
    struct sockaddr_storage    *dns_address;
    uint32_t                    dns_address_number;
} ncm_itc_struct_ppp_netconf_callback_t;

typedef struct ncm_itc_msg_ppp_netconf_callback_st {
    ncm_itc_struct_ppp_netconf_callback_t *ppp_data;
} ncm_itc_msg_ppp_netconf_callback_t;

typedef struct ncm_itc_msg_apply_done_st {
    SYSTEM_STATUS           rtn_status;
    void                    *conf_applied;  /* "conf_applied" is a void pointer which shall point to a "ncm_server_network_conf" structure. */
                                            /* This structure is defined in ncm_network_config.h file which is not known here. */
} ncm_itc_msg_apply_done_t;

typedef struct ncm_itc_msg_pre_shutdown_st {
    sem_t   *sem;
} ncm_itc_msg_pre_shutdown_t;


typedef struct ncm_itc_msg_st {
    ncm_itc_msg_type_t      type;
    union {
        ncm_itc_msg_rlr_t                     msg_rlr;       /* ITC_RUN_LEVEL_REQUEST */
        ncm_itc_msg_dyn_prot_register_t       msg_dyn_prot;  /* ITC_DYN_PROT_REGISTER */
        ncm_itc_msg_ipc_mrcv_t              * msg_ipc;       /* ITC_IPC_MSG_RECEIVED */
        ncm_itc_msg_dhcp_callback_t           dhcp_callback; /* ITC_DHCP_CALLBACK */
        ncm_itc_msg_pppd_callback_t           pppd_callback; /* ITC_PPPD_CALLBACK */
        ncm_itc_msg_apply_done_t              apply_done;    /* ITC_APPLY_DONE */
        ncm_itc_msg_pre_shutdown_t            pre_shutdown;  /* ITC_PRE_SHUTDOWN */
        ncm_itc_msg_ppp_netconf_callback_t    ppp_netconf_callback; /* ITC_PPP_NETCONF_CALLBACK */
    } data;
} ncm_itc_msg_t;

typedef struct ncm_itc_st ncm_itc_t;


/**************************FUNCTIONS DECLARATION*******************************/

SYSTEM_STATUS ncm_itc_create(
    ncm_itc_t                     **itc,
    MEMMAN_API_MemoryPoolHandle *mem_pool_to_use );

SYSTEM_STATUS ncm_itc_send(
    const ncm_itc_t       *itc,
    const ncm_itc_msg_t   *msg );

  SYSTEM_STATUS ncm_itc_send_size(
    const ncm_itc_t       *itc,
    const ncm_itc_msg_t   *msg,
    uint32_t                msgSize );

SYSTEM_STATUS ncm_itc_receive(
    ncm_itc_t       *itc,
    ncm_itc_msg_t   *msg,
    int32_t         timeout);

SYSTEM_STATUS ncm_itc_receive_less_than_size(
    ncm_itc_t     * itc,
    ncm_itc_msg_t * msg,
    uint32_t        msgSize,
    int32_t         timeout);


SYSTEM_STATUS ncm_itc_receive_size(
    ncm_itc_t     * itc,
    ncm_itc_msg_t * msg,
    uint32_t        msgSize,
    int32_t         timeout);

SYSTEM_STATUS ncm_itc_destroy(
    ncm_itc_t                   *itc,
    MEMMAN_API_MemoryPoolHandle *mem_pool_to_use );

SYSTEM_STATUS ncm_itc_get_read_fd(
     const ncm_itc_t *itc,
     int *fd );



#endif /* _NCM_ITC_H_ */

