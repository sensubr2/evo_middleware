#ifndef _NCM_SERVER_INTERFACE_H
#define _NCM_SERVER_INTERFACE_H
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

#include <nds/xnet.h>
#include <systemutil_dlist.h>

#include <ncm_types.h>
#include <ncm_wifi.h>
#include <ncm_server_address.h>
#include <ncm_server_session.h>
#include <ncm_server_memory.h>
#include <ncm_server_scheduler.h>



/***************************************************************************
 *          MACROS
 ***************************************************************************/

#define NCM_SERVER_INTERFACE_STATUS_IS_DEFAULT_LAN( interface ) \
        NCM_COMMON_BITFIELD_HAS_BIT_SET(interface->attributes, NCM_SERVER_INTERFACE_ATTRIBUTE_DEFAULT_LAN)

#define NCM_SERVER_INTERFACE_STATUS_IS_IGNORED( interface ) \
        NCM_COMMON_BITFIELD_HAS_BIT_SET(interface->attributes, NCM_SERVER_INTERFACE_ATTRIBUTE_IGNORED)

#define NCM_SERVER_INTERFACE_STATUS_IS_HIDDEN( interface ) \
        NCM_COMMON_BITFIELD_HAS_BIT_SET(interface->attributes, NCM_SERVER_INTERFACE_ATTRIBUTE_HIDDEN)

#define NCM_SERVER_INTERFACE_STATUS_IS_CARRIER_DETECTABLE( interface ) \
        NCM_COMMON_BITFIELD_HAS_BIT_SET(interface->attributes, NCM_SERVER_INTERFACE_ATTRIBUTE_CARRIER_DETECTABLE)


/***************************************************************************
 *          Defines
 ***************************************************************************/

#define NCM_SERVER_INTERFACE_ATTRIBUTE_IGNORED              (0x00000001U)
#define NCM_SERVER_INTERFACE_ATTRIBUTE_HIDDEN               (0x00000002U)
#define NCM_SERVER_INTERFACE_ATTRIBUTE_CARRIER_DETECTABLE   (0x00000004U)
#define NCM_SERVER_INTERFACE_ATTRIBUTE_DEFAULT_LAN          (0x00000008U)

/*! @brief  Default attributes when not found in config file.
 * By default NCM won't ignore nor hide the interface. However,
 * we suppose interface is not pollable nor a default one, to avoid
 * conflict with "eth0".
 */
#define NCM_SERVER_INTERFACE_ATTRIBUTE_DEFAULT              (0x00000000U)
#define NUM_ROUTE 20

typedef SYSTEMUTIL_DLIST_List_t ncm_server_interface_config_list_t;

typedef SYSTEMUTIL_DLIST_List_t ncm_server_interface_status_list_t;

typedef struct _ncm_server_interface_status ncm_server_interface_status;

typedef SYSTEM_STATUS (*ncm_interface_enable)(
                        ncm_server_interface_status * interface);

typedef SYSTEM_STATUS (*ncm_interface_disable)(
                        ncm_server_interface_status * interface);

typedef SYSTEM_STATUS (*ncm_interface_get_enabled)(
                        const ncm_server_interface_status * interface,
                        bool                              * isEnabled);


/* Opaque types for virtual tables. */
typedef struct ncm_interface_vt     ncm_interface_vt_t;
typedef struct ncm_ip_vt            ncm_ip_vt_t;
typedef struct ncm_wanip_vt         ncm_wanip_vt_t;
typedef struct ncm_cablelink_vt_t   ncm_cablelink_vt;
typedef struct ncm_wifi_vt          ncm_wifi_vt_t;
typedef struct ncm_dhcp_alg_vt      ncm_dhcp_alg_vt_t;
typedef struct ncm_dhcp_server_vt   ncm_dhcp_server_vt_t;
typedef struct ncm_portmapping_vt   ncm_portmapping_vt_t;
typedef struct ncm_moca_vt          ncm_moca_vt_t;


/* Opaque types for configurations. */
typedef struct ncm_dhcp_alg_config  ncm_dhcp_alg_config_t;
typedef struct ncm_wifi_sta_config  ncm_wifi_sta_config_t;
typedef struct ncm_wifi_ap_config   ncm_wifi_ap_config_t;
typedef struct ncm_wifi_interface_config   ncm_wifi_interface_config_t;
typedef struct ncm_moca_config      ncm_moca_config_t;


/***************************************************************************
 *          Structures
 ***************************************************************************/

struct ncm_interface_vt
{
    ncm_interface_enable        enable;
    ncm_interface_disable       disable;
    ncm_interface_get_enabled   get_enabled;
};


struct _ncm_server_interface_status {
    NCM_IF_Name_t                       Name;           /*<! @brief  Name of the interface. Must be located in the same position than @ref ncm_server_interface structure. */
    ncm_server_status_address_list_t    AddressList;    /*<! @brief  List of the current addresses. Must be located in the same position than @ref ncm_server_interface structure. */
    NCM_IF_HWAddress_t                  HWAddress;
    NCM_IF_TransportPhysicalSettings_t  MediaStatus;
    bool                                Carrier;
    uint32_t                            Uptime;

    NCM_IF_Type_t                       type;
    NCM_IF_AccessMethod_t               accessMethod;
    uint32_t                            attributes; /*<!brief bitfield of NCM_SERVER_INTERFACE_ATTRIBUTE_* */

    /* Virtual tables */
    const ncm_interface_vt_t          * common;
    const ncm_ip_vt_t                 * ip;
    const ncm_cablelink_vt            * cablelink;
    const ncm_wanip_vt_t              * wanip;
    const ncm_wifi_vt_t               * wifi;
    const ncm_dhcp_alg_vt_t           * dhcp_alg;
    const ncm_dhcp_server_vt_t        * dhcp_server;
    const ncm_portmapping_vt_t        * portmapping;
    const ncm_moca_vt_t               * moca;

    /* Pointer to a generic context for this interface. */
    void                              * ctx;

    ncm_server_scheduler_alarm_id       wifiAutoScanAlarm;
} /*ncm_server_interface_status*/;


typedef struct {
    NCM_IF_Name_t                       Name;
    ncm_server_conf_address_list_t      AddressList;
    uint32_t                            Flags;
    uint32_t                            MTU;
    NCM_DHCPFlags_t                     DHCPOptions;
    NCM_DHCPFlags_t                     DHCP6Options;
    bool                                DHCP_is_used;
    bool                                DHCP6_is_used;
    bool                                DHCP6_is_stateless;
    bool                                is_autoconf_enabled;    /*<! @brief  Flag to indicate the autoconf is enabled on this interface. */
    NCM_IP_AUTOCONF_Options_t           autoconf_options;       /*<! @brief  Options for autoconf when enabled. */
    bool                                isEnabled;

    /*! @brief  The DHCP ALG configuration will be allocated on this interface when needed. */
    ncm_dhcp_alg_config_t             * dhcp_alg_config;
    /*! @brief  The WIFI STA configuration will be allocated on this interface when needed. */
    ncm_wifi_sta_config_t             * wifi_sta_config;
    /*! @brief  The WIFI AP configuration will be allocated on this interface when needed. */
    ncm_wifi_ap_config_t              * wifi_ap_config;
    /*! @brief  The WIFI Interface configuration will be allocated on this interface when needed. */
    ncm_wifi_interface_config_t       * wifi_interface_config;
#ifdef MOCA_SUPPORTED
    /*! @brief  The MoCA configuration will be allocated on this interface when needed. */
    ncm_moca_config_t                 * moca_config;
#endif
} ncm_server_interface;



/***************************************************************************
 *          Functions
 ***************************************************************************/


SYSTEM_STATUS ncm_server_interface_allocator_create(
        MEMMAN_API_MemoryPoolHandle   * memory_pool,
        uint32_t                        max_instance);

SYSTEM_STATUS ncm_server_interface_allocator_destroy(void);


SYSTEM_STATUS ncm_server_interface_append_new_status(
        SYSTEMUTIL_CTX_Context          ctx,
        const NCM_IF_Name_t             interface_name,
        uint32_t                        interface_attributes,
        ncm_server_interface_status  ** interface_status,
        SYSTEMUTIL_DLIST_List_t       * current_interface_status_list);


/*! @brief  Create the list from the interfaces present in kernel.
 * The config file will provide the attributes of the interfaces.
 */
SYSTEM_STATUS ncm_server_interface_list_create_from_kernel(
        SYSTEMUTIL_DLIST_List_t       * interface_status_list,
        const char                    * configFileName,
        SYSTEMUTIL_CTX_Context          ctx);


/*! @brief  Return the interface config from the list.
 * If not present, it is created in the interface config list.
 */
SYSTEM_STATUS ncm_server_conf_interface_append(
        ncm_server_interface_config_list_t    * interface_config_list,
        const NCM_IF_Name_t                     interface_name,
        ncm_server_interface                 ** interface_config,
        SYSTEMUTIL_CTX_Context                  ctx);

/*! @brief  Return the interface config from the list.
 * If not present but present in status list, it is created in the interface config list.
 */
SYSTEM_STATUS ncm_server_conf_interface_append_if_in_status(
        ncm_server_interface_config_list_t    * interface_config_list,
        ncm_server_interface_status_list_t      interface_status_list,
        const NCM_IF_Name_t                     interface_name,
        ncm_server_interface                 ** interface_config,
        SYSTEMUTIL_CTX_Context                  ctx);

SYSTEM_STATUS ncm_server_interface_get_current_list(
        SYSTEMUTIL_CTX_Context   ctx,
        SYSTEMUTIL_DLIST_List_t *current_interface_status_list,
        SYSTEMUTIL_DLIST_List_t *interface_list,
        uint32_t                *state_flags);


SYSTEM_STATUS ncm_server_interface_address_add_in_conf(
        NCM_IF_Address_t            *address,
        SYSTEMUTIL_CTX_Context       ctx,
        SYSTEMUTIL_DLIST_List_t      interface_list,
        const NCM_IF_Name_t          interface_name);

SYSTEM_STATUS ncm_server_interface_address_del_in_conf(
        NCM_IF_Address_t *address,
        SYSTEMUTIL_DLIST_List_t interface_list,
        const NCM_IF_Name_t interface_name);

SYSTEM_STATUS ncm_server_interface_MTU_set_in_conf(
        NCM_IF_MTU_t MTU,
        SYSTEMUTIL_DLIST_List_t interface_list,
        const NCM_IF_Name_t interface_name);

SYSTEM_STATUS ncm_server_interface_MTU_get_in_conf(
        NCM_IF_MTU_t * MTU,
        SYSTEMUTIL_DLIST_List_t interface_list,
        const NCM_IF_Name_t interface_name);


/*! @brief  Set the flags of interface in conf. If interface does not exist in conf, it is created.
 * This function deprecate ncm_server_interface_flags_set_in_conf().
 */
SYSTEM_STATUS ncm_server_conf_interface_set_flags(
        ncm_server_interface_config_list_t *interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        NCM_IF_Flags_t                      flags,
        SYSTEMUTIL_CTX_Context              ctx);

SYSTEM_STATUS ncm_server_conf_interface_get_flags(
        ncm_server_interface_config_list_t  interface_config_list,
        const NCM_IF_Name_t                 interface_name,
        NCM_IF_Flags_t                    * flags);

SYSTEM_STATUS ncm_server_interface_get_hw_address(
        NCM_IF_HWAddress_t      * hw_address,
        SYSTEMUTIL_DLIST_List_t interface_status_list,
        const NCM_IF_Name_t           interface_name);

SYSTEM_STATUS ncm_server_interface_stats_get_in_conf(
        NCM_IF_Stats_t          * stats,
        const NCM_IF_Name_t     interface_name,
        SYSTEMUTIL_DLIST_List_t interface_list,
        NCM_Configuration_t     conf_name);

SYSTEM_STATUS ncm_server_interface_stats_reset_in_conf(
        SYSTEMUTIL_DLIST_List_t interface_list,
        const NCM_IF_Name_t     interface_name,
        NCM_Configuration_t     conf_name);

SYSTEM_STATUS ncm_server_interface_address_get_in_conf(
        SYSTEMUTIL_DLIST_List_t interfaces_list,
        const NCM_IF_Name_t     ifName,
        uint32_t                addrIndex,
        NCM_IF_Address_t      * ifAddress,
        uint32_t                addrFilter);

#if 0 /* NCM_DEAD_CODE */
SYSTEM_STATUS ncm_server_interface_get_address(
        ncm_server_net_conf_session_t ** session,
        uint32_t add_index,
        NCM_IF_Address_t * address);

SYSTEM_STATUS ncm_server_interface_get_nb_addresses(
        SYSTEMUTIL_DLIST_List_t interface_list,
        ncm_server_net_conf_session_t ** session,
        uint32_t filter,
        const NCM_IF_Name_t interface_name,
        uint32_t * nb_addressses);
#endif /* NCM_DEAD_CODE */

SYSTEM_STATUS ncm_server_interface_negotiate_lease(
        SYSTEMUTIL_DLIST_List_t interface_list,
        const NCM_IF_Name_t interface_name,
        uint32_t * conf_state_flags,
        NCM_DHCPFlags_t dhcp_options);

SYSTEM_STATUS ncm_server_interface_release(
        SYSTEMUTIL_DLIST_List_t interface_list,
        const NCM_IF_Name_t interface_name,
        uint32_t * conf_state_flags);

SYSTEM_STATUS ncm_server_interface_get_lease(
        ncm_server_interface_config_list_t interface_list,
        const NCM_IF_Name_t interface_name,
        NCM_DHCPFlags_t * if_dhcp_options,
        NCM_IF_Address_t * if_dhcp_addr,
        NCM_AddressString_t if_dhcp_gw,
        NCM_AddressString_t if_dhcp_dns_primary,
        NCM_AddressString_t if_dhcp_dns_secondary);

SYSTEM_STATUS ncm_server_interface_negotiate_lease_v6(
        ncm_server_interface_config_list_t  interface_list,
        const NCM_IF_Name_t                 interface_name,
        uint32_t                          * conf_state_flags,
        NCM_DHCPFlags_t                     dhcp_options,
        bool                                is_stateless);

SYSTEM_STATUS ncm_server_interface_release_v6(
        SYSTEMUTIL_DLIST_List_t interface_list,
        const NCM_IF_Name_t     interface_name,
        uint32_t              * conf_state_flags);

SYSTEM_STATUS ncm_server_interface_get_lease_v6(
        SYSTEMUTIL_DLIST_List_t interface_list,
        const NCM_IF_Name_t interface_name,
        NCM_DHCPFlags_t * if_dhcp_options,
        NCM_IF_Address_t * if_dhcp_addr,
        NCM_AddressString_t if_dhcp_gw,
        NCM_AddressString_t if_dhcp_dns_primary,
        NCM_AddressString_t if_dhcp_dns_secondary,
        NCM_AddressString_t if_dhcp_dns_ternary);

SYSTEM_STATUS ncm_server_interface_is_dhcp_used(
        ncm_server_interface_config_list_t  interfaceStatusList,
        const NCM_IF_Name_t                 ifName,
        bool                              * isDHCPUsed);

SYSTEM_STATUS ncm_server_interface_is_dhcp6_used(
        ncm_server_interface_config_list_t  interfaceStatusList,
        const NCM_IF_Name_t                 ifName,
        bool                              * isDHCP6Used);

SYSTEM_STATUS ncm_server_conf_interface_set_enabled(
        ncm_server_interface_config_list_t  interfaceConfigList,
        const NCM_IF_Name_t                 ifName,
        bool                                isEnabled);

SYSTEM_STATUS ncm_server_conf_interface_set_enabled_and_append(
        ncm_server_interface_config_list_t *interfaceConfigList,
        const NCM_IF_Name_t                 ifName,
        bool                                isEnabled,
        SYSTEMUTIL_CTX_Context              ctx);

SYSTEM_STATUS ncm_server_conf_interface_get_enabled(
        ncm_server_interface_config_list_t  interfaceConfigList,
        const NCM_IF_Name_t                 ifName,
        bool                              * isEnabled);

void ncm_server_interface_systemutil_add_apply_step(
        SYSTEMUTIL_DLIST_List_t interface_list,
        SYSTEMUTIL_DLIST_ListNode_t interface_node,
        void *context);

void ncm_server_interface_systemutil_del_apply_step(
        SYSTEMUTIL_DLIST_List_t interface_list,
        SYSTEMUTIL_DLIST_ListNode_t interface_node,
        void *context);

void ncm_server_interface_systemutil_dhcp_start(
        SYSTEMUTIL_DLIST_List_t new_interface_list,
        SYSTEMUTIL_DLIST_ListNode_t interface_node,
        void *context);

#if 0
void ncm_server_interface_systemutil_dhcp_wait(
        SYSTEMUTIL_DLIST_List_t new_interface_list,
        SYSTEMUTIL_DLIST_ListNode_t interface_node,
        void *context);
#endif

void ncm_server_interface_systemutil_dhcp_release(
        SYSTEMUTIL_DLIST_List_t current_interface_list,
        SYSTEMUTIL_DLIST_ListNode_t interface_node,
        void *context);

void ncm_server_interface_systemutil_dhcp6_start(
        SYSTEMUTIL_DLIST_List_t interface_list,
        SYSTEMUTIL_DLIST_ListNode_t interface_node,
        void *context);

void ncm_server_interface_systemutil_dhcp6_release(
        SYSTEMUTIL_DLIST_List_t current_interface_list,
        SYSTEMUTIL_DLIST_ListNode_t current_interface_node,
        void *context);


SYSTEM_STATUS ncm_server_conf_interface_apply_disable(
        ncm_server_interface_status_list_t interface_status_list,
        ncm_server_interface_config_list_t old_interface_config_list,
        ncm_server_interface_config_list_t new_interface_config_list);

SYSTEM_STATUS ncm_server_conf_interface_apply_enable(
        ncm_server_interface_status_list_t interface_status_list,
        ncm_server_interface_config_list_t old_interface_config_list,
        ncm_server_interface_config_list_t new_interface_config_list);


/*! @brief  Allocate an interface config structure. */
SYSTEM_STATUS ncm_server_interface_alloc(
        ncm_server_interface ** interface);

/*! @brief  Initialize the fields of an interface config. */
void ncm_server_interface_init(
        ncm_server_interface * interface,
        const NCM_IF_Name_t interface_name);

/*! @brief  Free an interface config structure and all its attached lists and contexts. */
void ncm_server_interface_free_structure(
        ncm_server_interface *interface);

SYSTEM_STATUS ncm_server_interface_copy_lists(
        SYSTEMUTIL_CTX_Context            ctx,
        const SYSTEMUTIL_DLIST_List_t     src_list,
        SYSTEMUTIL_DLIST_List_t         * dst_list);

void ncm_server_interface_systemutil_free_interface(
        SYSTEMUTIL_DLIST_List_t list,
        SYSTEMUTIL_DLIST_ListNode_t node,
        void *context);

SYSTEM_STATUS ncm_server_interface_read_from_file(
        int fd, void **interface, SYSTEMUTIL_CTX_Context ctx);

SYSTEM_STATUS ncm_server_interface_status_free_list(
        SYSTEMUTIL_DLIST_List_t     * list);

SYSTEM_STATUS ncm_server_interface_status_list_get_nb(
        ncm_server_interface_config_list_t  currentInterfaceList,
        ncm_server_interface_status_list_t  interfaceStatusList,
        NCM_IF_Type_t                       ifType,
        NCM_IF_AccessMethod_t               accessMethodFilter,
        uint32_t                          * nb_interfaces);

ncm_server_interface_status *ncm_server_interface_status_get_by_index(
        const ncm_server_interface_config_list_t    currentInterfaceList,
        ncm_server_interface_status_list_t          interfaceStatusList,
        NCM_IF_Type_t                               ifType,
        NCM_IF_AccessMethod_t                       accessMethodFilter,
        uint32_t                                    ifIndex);

ncm_server_interface_status * ncm_server_interface_status_list_search_by_name(
        ncm_server_interface_status_list_t  interfaceStatusList,
        const NCM_IF_Name_t                 ifName);



#ifdef NCM_UNUSED_CODE
SYSTEM_STATUS ncm_server_interface_status_list_filter_process(
        ncm_server_interface_status_list_t      interfaceStatusList,
        ncm_server_util_list_process_func_t     func,
        void                                  * user_ctx,
        NCM_IF_Type_t                           ifType,
        NCM_IF_AccessMethod_t                   accessMethodFilter);
#endif


SYSTEM_STATUS ncm_server_interface_status_list_filter_foreach(
        ncm_server_interface_status_list_t    * interfaceStatusList,
        ncm_server_util_list_foreach_func_t     func,
        void                                  * user_ctx,
        NCM_IF_Type_t                           ifType,
        NCM_IF_AccessMethod_t                   accessMethodFilter);

void ncm_server_interface_status_free(
        ncm_server_interface_status ** interface_status);

SYSTEM_STATUS ncm_server_interface_status_create(
        ncm_server_interface_status  ** interface,
        const NCM_IF_Name_t             ifName,
        NCM_IF_Type_t                   ifType,
        NCM_IF_AccessMethod_t           accessMethod);

#define NCM_INTERFACE_ACCESS_METHOD_IS_REMOTE( am ) ((NCM_IF_ACCESS_METHOD_NGI == am) ? true : false)

SYSTEM_STATUS ncm_server_interface_get_access_method(
        ncm_server_interface_status_list_t  interfaceStatusList,
        const NCM_IF_Name_t                 ifName,
        NCM_IF_AccessMethod_t             * accessMethod);


SYSTEM_STATUS ncm_server_interface_get_type(
        ncm_server_interface_status_list_t  interfaceStatusList,
        const NCM_IF_Name_t                 ifName,
        NCM_IF_Type_t                     * type);


SYSTEM_STATUS ncm_server_interface_enable(
        ncm_server_interface_status_list_t  interfaceStatusList,
        const NCM_IF_Name_t                 ifName);

SYSTEM_STATUS ncm_server_interface_disable(
        ncm_server_interface_status_list_t  interfaceStatusList,
        const NCM_IF_Name_t                 ifName);

SYSTEM_STATUS ncm_server_interface_get_enabled(
        ncm_server_interface_status_list_t  interfaceStatusList,
        const NCM_IF_Name_t                 ifName,
        bool                              * isEnabled);


/*! @brief  Get the hardware address from the interface. */
SYSTEM_STATUS ncm_server_interface_get_hardware_address(
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 ifName,
        NCM_IF_HWAddress_t                * hwAddress);


/*! @brief  Set the MTU on the interface. */
SYSTEM_STATUS ncm_server_interface_set_mtu(
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 ifName,
        uint32_t                            mtu);


/*! @brief  Set the flags on the interface. */
SYSTEM_STATUS ncm_server_interface_set_flags(
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 ifName,
        uint32_t                            flags);


/*! @brief  Get the flags from the interface. */
SYSTEM_STATUS ncm_server_interface_get_flags(
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 ifName,
        uint32_t                          * flags);


/*! @brief  Get the carrier flag from the interface. */
SYSTEM_STATUS ncm_server_interface_get_carrier(
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 ifName,
        bool                              * carrier);


/*! @brief  Get the carrier flag and media status from the interface. */
SYSTEM_STATUS ncm_server_interface_get_media_status(
        ncm_server_interface_status_list_t      interface_status_list,
        const NCM_IF_Name_t                     ifName,
        NCM_IF_TransportPhysicalSettings_t    * media_status,
        bool                                  * carrier);


/*! @brief  Return true if the interface link local net IPv4 is set. */
SYSTEM_STATUS ncm_server_interface_is_link_local_net_set(
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 ifName,
        bool                              * isLinkLocalNetSet);


/***************************************************************************
 *          Private functions exposed for testing
 ***************************************************************************/

bool ncm_server_conf_interface_has_changed_to_disabled(
        ncm_server_interface  * old_ifconfig,
        ncm_server_interface  * new_ifconfig);

bool ncm_server_conf_interface_has_changed_to_enabled(
        ncm_server_interface  * old_ifconfig,
        ncm_server_interface  * new_ifconfig);

#endif /* _NCM_SERVER_INTERFACE_H */
