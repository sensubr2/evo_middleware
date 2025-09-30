#ifndef _NCM_NETWORK_CONFIG_H_
#define _NCM_NETWORK_CONFIG_H_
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

#include <sys/socket.h>

#include <ipc_common.h>
#include <systemutil_dlist.h>

#include <ncm_types.h>
#include <ncm_server_interface.h>
#include <ncm_server_ppp.h>
#include <ncm_server_util.h>
#include <ncm_itc.h>
#include <ncm_server_session.h>



/***************************************************************************
 *          Defines
 ***************************************************************************/

#define NCM_SERVER_DNS_STATIC                 (0x001U)
#define NCM_SERVER_DNS_DHCP                   (0x002U)
#define NCM_SERVER_DNS_PPP                    (0x004U)
#define NCM_SERVER_DNS_AUTO                   (0x008U)
#define NCM_SERVER_DNS_MASK                   (NCM_SERVER_DNS_STATIC | \
                                               NCM_SERVER_DNS_DHCP   | \
                                               NCM_SERVER_DNS_PPP    | \
                                               NCM_SERVER_DNS_AUTO)

#define NCM_SERVER_DEFAULT_ROUTE_STATIC       (0x00000010U)
#define NCM_SERVER_DEFAULT_ROUTE_DHCP         (0x00000020U)
#define NCM_SERVER_DEFAULT_ROUTE_PPP          (0x00000040U)
#define NCM_SERVER_DEFAULT_ROUTE_AUTO         (0x00000080U)
#define NCM_SERVER_DEFAULT_ROUTE_MASK         (NCM_SERVER_DEFAULT_ROUTE_STATIC| \
                                               NCM_SERVER_DEFAULT_ROUTE_DHCP  | \
                                               NCM_SERVER_DEFAULT_ROUTE_PPP   | \
                                               NCM_SERVER_DEFAULT_ROUTE_AUTO)

#define NCM_SERVER_DEFAULT_ROUTE_STATIC_V6    (0x00000100U)
#define NCM_SERVER_DEFAULT_ROUTE_DHCP_V6      (0x00000200U)
#define NCM_SERVER_DEFAULT_ROUTE_PPP_V6       (0x00000400U)
#define NCM_SERVER_DEFAULT_ROUTE_AUTO_V6      (0x00000800U)
#define NCM_SERVER_DEFAULT_ROUTE_MASK_V6      (NCM_SERVER_DEFAULT_ROUTE_STATIC_V6| \
                                               NCM_SERVER_DEFAULT_ROUTE_DHCP_V6  | \
											   NCM_SERVER_DEFAULT_ROUTE_PPP_V6  | \
                                               NCM_SERVER_DEFAULT_ROUTE_AUTO_V6)

#define NCM_SERVER_IP_ADDRESS_STATIC          (0x00001000U)
#define NCM_SERVER_IP_ADDRESS_DHCP            (0x00002000U)
#define NCM_SERVER_IP_ADDRESS_PPP             (0x00004000U)
#define NCM_SERVER_IP_ADDRESS_AUTO            (0x00008000U)
#define NCM_SERVER_IP_ADDRESS_MASK            (NCM_SERVER_IP_ADDRESS_STATIC| \
                                               NCM_SERVER_IP_ADDRESS_DHCP  | \
                                               NCM_SERVER_IP_ADDRESS_PPP   | \
                                               NCM_SERVER_IP_ADDRESS_AUTO)

#define NCM_SERVER_IP_ADDRESS_STATIC_V6       (0x00010000U)
#define NCM_SERVER_IP_ADDRESS_DHCP_V6         (0x00020000U)
#define NCM_SERVER_IP_ADDRESS_PPP_V6          (0x00040000U)
#define NCM_SERVER_IP_ADDRESS_AUTO_V6         (0x00080000U)
#define NCM_SERVER_IP_ADDRESS_MASK_V6         (NCM_SERVER_IP_ADDRESS_STATIC_V6| \
                                               NCM_SERVER_IP_ADDRESS_DHCP_V6  | \
											   NCM_SERVER_IP_ADDRESS_PPP_V6  | \
                                               NCM_SERVER_IP_ADDRESS_AUTO_V6)

#define NCM_SERVER_LINK_LAYER_UP              (0x00100000U)


#define NCM_SERVER_STATIC_MASK                (NCM_SERVER_DNS_STATIC             | \
                                               NCM_SERVER_DEFAULT_ROUTE_STATIC   | \
											   NCM_SERVER_DEFAULT_ROUTE_STATIC_V6| \
                                               NCM_SERVER_IP_ADDRESS_STATIC      | \
                                               NCM_SERVER_IP_ADDRESS_STATIC_V6)
#define NCM_SERVER_DHCP_MASK                  (NCM_SERVER_DNS_DHCP             | \
                                               NCM_SERVER_DEFAULT_ROUTE_DHCP   | \
                                               NCM_SERVER_DEFAULT_ROUTE_DHCP_V6| \
                                               NCM_SERVER_IP_ADDRESS_DHCP      | \
                                               NCM_SERVER_IP_ADDRESS_DHCP_V6)
#define NCM_SERVER_PPP_MASK                   (NCM_SERVER_DNS_PPP             | \
                                               NCM_SERVER_DEFAULT_ROUTE_PPP   | \
											   NCM_SERVER_DEFAULT_ROUTE_PPP_V6| \
											   NCM_SERVER_IP_ADDRESS_PPP      | \
                                               NCM_SERVER_IP_ADDRESS_PPP_V6)
#define NCM_SERVER_NET_CONF_APPLY_IN_PROGRESS (0x100U)
#define NCM_SERVER_NET_CONF_TO_CLOSE          (0x200U)

#define NCM_SERVER_IPC_HANDLE                 (0xFFFFFFFFU)
#define NCM_SERVER_SESSION_ID                 (0xFFFFFFFFU)



/***************************************************************************
 *          Typedefs
 ***************************************************************************/

typedef struct _ncm_server_conf_time ncm_server_conf_time_t;


/***************************************************************************
 *          Structures
 ***************************************************************************/

typedef struct {
    SYSTEMUTIL_DLIST_List_t         RouteList;
    SYSTEMUTIL_DLIST_List_t         InterfaceList;
    struct sockaddr_storage         DNSAddresses[NCM_SERVER_MAX_DNS_NB];
    IPC_ConnectionHandle            ClientIPCID;
    uint32_t                        ClientSessionID;
    NCM_Configuration_t             ConfName;
    ncm_server_net_conf_session_t   * SessionSetGet;
    uint32_t                        StateFlags;
    ncm_server_ppp_opt_t            * PPP_options;
    ncm_server_conf_time_t        * timeConf;           /*!< @brief  Time synchronization configuration. */
} ncm_server_network_conf;


/***************************************************************************
 *          Functions
 ***************************************************************************/

SYSTEM_STATUS ncm_server_network_conf_allocator_create(
        MEMMAN_API_MemoryPoolHandle   * memory_pool,
        uint32_t                        max_instance);

SYSTEM_STATUS ncm_server_network_conf_allocator_destroy(void);

SYSTEM_STATUS NCM_SERVER_CleanupConf(
        ncm_server_network_conf *config,
        NCM_Configuration_t confName);

SYSTEM_STATUS NCM_SERVER_FreeConf(
        ncm_server_network_conf *config);

SYSTEM_STATUS ncm_config_retrieve_running(
        SYSTEMUTIL_CTX_Context   ctx,
        SYSTEMUTIL_DLIST_List_t *current_interface_status_list,
        ncm_server_network_conf **currentConf);

SYSTEM_STATUS NCM_SERVER_GetCurrentConf(
        SYSTEMUTIL_CTX_Context   ctx,
        SYSTEMUTIL_DLIST_List_t *current_interface_status_list,
        ncm_server_network_conf **currentConf);

ncm_server_interface * NCM_Find_interface_by_name(
        SYSTEMUTIL_DLIST_List_t interfaceList,
        const NCM_IF_Name_t ifName);

ncm_server_network_conf *ncm_network_config_find_by_ID(
        SYSTEMUTIL_DLIST_List_t conf_list,
        IPC_ConnectionHandle ipc_conn_hdl,
        uint32_t session_id);

SYSTEM_STATUS ncm_network_config_alloc_and_copy(
        SYSTEMUTIL_CTX_Context ctx,
        const ncm_server_network_conf * source,
        ncm_server_network_conf **destination);

void NCM_SERVER_SYSTEMUTIL_FreeConfList(
        SYSTEMUTIL_DLIST_List_t list,
        SYSTEMUTIL_DLIST_ListNode_t node,
        void *context);

SYSTEM_STATUS  ncm_server_network_conf_open(
        SYSTEMUTIL_CTX_Context ctx,
        SYSTEMUTIL_DLIST_List_t opened_conf_list,
        ncm_server_network_conf * current_conf,
        const ncm_server_network_conf * template_new_conf,
        NCM_Configuration_t conf_name,
        IPC_ConnectionHandle ipc_conn_hdl,
        uint32_t session_id);

SYSTEM_STATUS ncm_server_network_conf_close(
        SYSTEMUTIL_DLIST_List_t opened_conf_list,
        ncm_server_network_conf * current_conf,
        IPC_ConnectionHandle ipc_conn_hdl,
        uint32_t session_id,
        NCM_Configuration_t *config);


SYSTEM_STATUS ncm_server_network_conf_dns_set_address(
        ncm_server_net_conf_session_t  ** set_get_session,
        struct sockaddr_storage         * dns_address_list,
        uint32_t                        * conf_state_flags,
        const struct sockaddr_storage   * dns_address,
        uint8_t                           dns_index);

SYSTEM_STATUS ncm_server_network_conf_dns_set_nb_addresses(
        ncm_server_net_conf_session_t  ** set_get_session,
        struct sockaddr_storage         * dns_address_list,
        uint32_t                        * conf_state_flags,
        uint8_t                           nb_dns);

SYSTEM_STATUS ncm_server_network_conf_dns_get_address(
        const struct sockaddr_storage *dns_address_list,
        struct sockaddr_storage * dns_address,
        uint8_t dns_index);

SYSTEM_STATUS ncm_server_network_conf_dns_get_nb_addresses(
        const struct sockaddr_storage *dns_address_list,
        uint8_t * nb_dns);

SYSTEM_STATUS ncm_server_network_conf_ppp_open(
        ncm_server_network_conf         * conf,
        const ncm_server_network_conf   * current_conf,
        const ncm_ipc_msg_ppp_open_t    * ppp_data);

SYSTEM_STATUS ncm_server_network_conf_ppp_close(
        ncm_server_network_conf     * conf,
        const NCM_IF_Name_t           interface);

SYSTEM_STATUS ncm_server_network_conf_ppp_get_options(
        uint32_t            conf_state_flags,
        NCM_IF_Name_t       interface,
        uint32_t            * mtu,
        uint32_t            * mru,
        NCM_AddressString_t local_address,
        NCM_AddressString_t peer_address,
        NCM_AddressString_t gateway,
        NCM_AddressString_t primary_dns,
        NCM_AddressString_t secondary_dns);

SYSTEM_STATUS ncm_server_config_read_from_file(
        int fd, void **buffer);

SYSTEM_STATUS ncm_server_config_copy_ppp_options (
        ncm_server_ppp_opt_t             ** ppp_options,
        const ncm_ipc_tty_conf_t          * tty_conf,
        const ncm_ipc_chat_conf_t         * chat_conf,
        const ncm_ipc_user_conf_t         * user_conf,
        uint32_t                            nb_phone_nb,
        const ncm_phone_nb_t              * phone_nb,
        bool                                is_prefix_used,
        const NCM_PPP_PPPConfiguration_t  * ppp_conf,
        const NCM_PPP_IPConfiguration_t   * ip_conf,
        const NCM_PPP_AppConfiguration_t  * app_conf,
        NCM_PPP_Baudrate_t                  min_baudrate,
        NCM_PPP_Baudrate_t                  max_baudrate,
        uint32_t                            timeout);


#endif /* _NCM_NETWORK_CONFIG_H_ */
