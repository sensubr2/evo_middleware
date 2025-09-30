/**
 ******************************************************************
 *
 * @file ncm_server_portmapping.h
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

#ifndef _NCM_SERVER_IP_H_
#define _NCM_SERVER_IP_H_


#ifdef __cplusplus
extern "C" {
#endif


/**************************/
/*        Include         */
/**************************/
#include <ncm.h>
#include <ncm_types.h>                    /* NCM_IF_Name_t, ...        */
#include <ncm_ip.h>

#include <ncm_network_config.h>         /* ncm_server_network_conf */
#include <ncm_server_interface.h>



/***************************************************************************
 *          Defines
 ***************************************************************************/


/***************************************************************************
 *          Enums
 ***************************************************************************/


/***************************************************************************
 *          Structures
 ***************************************************************************/



/***************************************************************************
 *          Functions
 ***************************************************************************/


#if 0
typedef SYSTEM_STATUS (*ncm_ip_get_capabilities)(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status  * interface,
                        NCM_IF_Capabilities_t  * capabilities);

typedef SYSTEM_STATUS (*ncm_ip_get_addresses) (
                NCM_SESSION_Handle_t   sessionHandle,
                ncm_server_interface_status * interface,
                NCM_IF_Address_t     * ifAddresses,
                uint32_t               ifNumAddresses,
                uint32_t             * ifNumAddressesReturned,
                uint32_t               ifFilter);
#endif

typedef SYSTEM_STATUS (*ncm_ip_get_nb_addresses)(
                NCM_SESSION_Handle_t    sessionHandle,
                ncm_server_interface_status * interface,
                uint32_t              * ifNumAddresses,
                uint32_t                ifFilter);

typedef SYSTEM_STATUS (*ncm_ip_get_address)(
                NCM_SESSION_Handle_t    sessionHandle,
                ncm_server_interface_status * interface,
                uint32_t                addrIndex,
                NCM_IF_Address_t      * ifAddress,
                uint32_t                ifFilter);

typedef SYSTEM_STATUS (*ncm_ip_add_adress)(
                NCM_SESSION_Handle_t    sessionHandle,
                ncm_server_interface_status  * interface,
                const NCM_IF_Address_t  * ifAddress);

typedef SYSTEM_STATUS (*ncm_ip_del_address)(
                NCM_SESSION_Handle_t     sessionHandle,
                ncm_server_interface_status * interface,
                const NCM_IF_Address_t * ifAddress);

    /* Flags */
    /* Stats */
    /* MTU */
    /* DHCP ? */

typedef SYSTEM_STATUS (*ncm_ip_get_gateway)(
        NCM_SESSION_Handle_t   sessionHandle,
        ncm_server_interface_status * interface,
        NCM_IF_Address_t     * ifGwAddresse,
        uint32_t               ifFilter);


typedef SYSTEM_STATUS (*ncm_ip_get_dns_addresses)(
        NCM_SESSION_Handle_t   sessionHandle,
        ncm_server_interface_status * interface,
        NCM_IF_Address_t      * ifPrimaryDNSAddress,
        NCM_IF_Address_t      * ifSecondaryDNSAddress,
        uint32_t                ifFilter);


typedef SYSTEM_STATUS (*ncm_ip_get_addressing_type)(
        NCM_SESSION_Handle_t   sessionHandle,
        ncm_server_interface_status * interface,
        NCM_IF_AddressingType_t * addressingType);


#if 0
typedef SYSTEM_STATUS (*ncm_eth_get_capabilities)(
                        NCM_SESSION_Handle_t sessionHandle,
                        const NCM_IF_Name_t ifName,
                        NCM_Eth_Capabilities_t  * capabilities);

typedef SYSTEM_STATUS (*ncm_eth_get_hw_address)(
                NCM_SESSION_Handle_t   sessionHandle,
                const NCM_IF_Name_t    ifName,
                NCM_IF_HWAddress_t   * ifHWAddress);

typedef SYSTEM_STATUS (*ncm_eth_get_transport_physical_status)(
                NCM_SESSION_Handle_t                       sessionHandle,
                const NCM_IF_Name_t                        ifName,
                NCM_IF_TransportPhysicalSettings_t       * ifTransportPhysicalSettings,
                bool                                     * ifTransportPhysicalCarrier);



typedef SYSTEM_STATUS (*ncm_ppp_get_capabilities)(
                        NCM_SESSION_Handle_t sessionHandle,
                        const NCM_IF_Name_t ifName,
                        NCM_PPP_Capabilities_t  * capabilities);

typedef SYSTEM_STATUS (*ncm_ppp_get_options)(
                NCM_SESSION_Handle_t      sessionHandle,
                NCM_IF_Name_t             pppInterfaceName,
                uint32_t                * pppMTU,
                uint32_t                * pppMRU,
                NCM_AddressString_t       pppLocalAddress,
                NCM_AddressString_t       pppPeerAddress,
                NCM_AddressString_t       pppDefaultGateway,
                NCM_AddressString_t       pppPrimaryDNS,
                NCM_AddressString_t       pppSecondaryDNS);



typedef SYSTEM_STATUS (*ncm_ppp_open)(
                NCM_SESSION_Handle_t                sessionHandle,
                /*const NCM_IF_Name_t     pppInterfaceName,*/
                const NCM_PPP_TTYConfiguration_t  * pppTTYConf,
                const NCM_PPP_ChatConfiguration_t * pppChatConf,
                const NCM_PPP_UserConfiguration_t * pppUserConf,
                const NCM_PPP_PPPConfiguration_t  * pppConf,
                const NCM_PPP_IPConfiguration_t   * pppIPConf,
                const NCM_PPP_AppConfiguration_t  * pppAppConf,
                const NCM_PPP_PhoneNumbers_t      * pppPhoneNums,
                NCM_PPP_Baudrate_t                  pppMinBaudRate,
                NCM_PPP_Baudrate_t                  pppMaxBaudRate,
                uint32_t                            pppTimeout);

typedef SYSTEM_STATUS (*ncm_ppp_close)(
        NCM_SESSION_Handle_t    sessionHandle,
        const NCM_IF_Name_t     pppInterfaceName);

typedef SYSTEM_STATUS (*ncm_pppos_dial_type_set)(
        NCM_SESSION_Handle_t    sessionHandle,
        /*const NCM_IF_Name_t     pppInterfaceName,*/
        NCM_PPP_DialType_t      dialType);

typedef SYSTEM_STATUS (*ncm_pppos_dial_type_get)(
        NCM_SESSION_Handle_t    sessionHandle,
        /*const NCM_IF_Name_t     pppInterfaceName,*/
        NCM_PPP_DialType_t    * dialType);

typedef SYSTEM_STATUS (*ncm_pppos_dial_prefix_set)(
        NCM_SESSION_Handle_t    sessionHandle,
        /*const NCM_IF_Name_t     pppInterfaceName,*/
        NCM_PPP_DialPrefix_t    dialPrefix);

typedef SYSTEM_STATUS (*ncm_pppos_dial_prefix_get)(
        NCM_SESSION_Handle_t    sessionHandle,
        /*const NCM_IF_Name_t     pppInterfaceName,*/
        NCM_PPP_DialPrefix_t    dialPrefix);
#endif


/***************************************************************************
 *          Structures
 ***************************************************************************/



struct ncm_ip_vt
{
#if 0
    ncm_ip_get_capabilities     get_capabilities;
#endif
    /*ncm_ip_get_addresses        get_addresses;*/
    ncm_ip_get_nb_addresses     get_nb_addresses;
    ncm_ip_get_address          get_address;
    ncm_ip_add_adress           add_address;
    ncm_ip_del_address          del_address;

    /* Flags */
    /* Stats */
    /* MTU */
    /* DHCP ? */

    ncm_ip_get_gateway          get_gateway;
    ncm_ip_get_dns_addresses    get_dns_addresses;
    ncm_ip_get_addressing_type  get_addressing_type;
};

#if 0
typedef struct
{
    ncm_eth_get_capabilities                get_capabilities;
    ncm_eth_get_hw_address                  get_hw_address;
    ncm_eth_get_transport_physical_status   get_transport_physical_status;
} ncm_eth_vt_t;

typedef struct
{
} ncm_bridge_vt_t;

typedef struct
{
    ncm_ppp_get_capabilities    get_capabilities;
    ncm_ppp_open                open;
    ncm_ppp_get_options         get_options;    /* redirect to ncm_if_* ? */
    ncm_ppp_close               close;
} ncm_ppp_vt_t;


typedef struct
{
    /*ncm_pppos_get_capabilities    get_capabilities;*/ /* use ncm_ppp_get_capabilities? PPPoS is a supperset of PPP... */
    ncm_pppos_dial_type_set     dial_type_set;
    ncm_pppos_dial_type_get     dial_type_get;
    ncm_pppos_dial_prefix_set   dial_prefix_set;
    ncm_pppos_dial_prefix_set   dial_prefix_get;
} ncm_pppos_vt_t;
#endif




/***************************************************************************
 *          Functions
 ***************************************************************************/

#if 0
SYSTEM_STATUS ncm_server_ip_get_capabilities(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status  * interface,
                        NCM_IF_Capabilities_t  * capabilities);
#endif

/*SYSTEM_STATUS ncm_server_ip_get_addresses(
                NCM_SESSION_Handle_t   sessionHandle,
                SYSTEMUTIL_DLIST_List_t interfaces_list,
                const NCM_IF_Name_t     ifName,
                NCM_IF_Address_t     * ifAddresses,
                uint32_t               ifNumAddresses,
                uint32_t             * ifNumAddressesReturned,
                uint32_t               ifFilter);*/

SYSTEM_STATUS ncm_server_ip_get_nb_addresses(
                ncm_server_network_conf * sessionConfig,
                SYSTEMUTIL_DLIST_List_t interfaces_list,
                const NCM_IF_Name_t     ifName,
                uint32_t              * ifNumAddresses,
                uint32_t                ifFilter);

SYSTEM_STATUS ncm_server_ip_get_address(
                ncm_server_network_conf * sessionConfig,
                SYSTEMUTIL_DLIST_List_t interfaces_list,
                const NCM_IF_Name_t     ifName,
                uint32_t                addrIndex,
                NCM_IF_Address_t      * ifAddress,
                uint32_t                ifFilter);

SYSTEM_STATUS ncm_server_ip_get_nb_addresses_2(
                ncm_server_interface_status_list_t interface_status_list,
                const NCM_IF_Name_t     ifName,
                uint32_t              * ifNumAddresses,
                uint32_t                ifFilter);

SYSTEM_STATUS ncm_server_ip_add_address(
                ncm_server_interface_status_list_t interface_status_list,
                const NCM_IF_Name_t               ifName,
                const ncm_server_conf_address_t * ifAddressConf,
                const SYSTEMUTIL_CTX_Context    * ctx);

SYSTEM_STATUS ncm_server_ip_add_address_2(
                ncm_server_interface_status_list_t interface_status_list,
                const NCM_IF_Name_t               ifName,
                const NCM_IF_Address_t          * ifAddress,
                NCM_IF_AddressingType_t           addressingType);

SYSTEM_STATUS ncm_server_ip_del_address(
        ncm_server_interface_status_list_t interface_status_list,
        const NCM_IF_Name_t               ifName,
        const ncm_server_conf_address_t * ifAddressConf);


SYSTEM_STATUS ncm_server_ip_get_gateway(
        NCM_SESSION_Handle_t   sessionHandle,
        SYSTEMUTIL_DLIST_List_t interfaces_list,
        const NCM_IF_Name_t     ifName,
        NCM_IF_Address_t     * ifGwAddress,
        uint32_t               ifFilter);


SYSTEM_STATUS ncm_server_ip_get_dns_addresses(
        NCM_SESSION_Handle_t    sessionHandle,
        SYSTEMUTIL_DLIST_List_t interfaces_list,
        const NCM_IF_Name_t     ifName,
        NCM_IF_Address_t      * ifPrimaryDNSAddress,
        NCM_IF_Address_t      * ifSecondaryDNSAddress,
        uint32_t                ifFilter);


SYSTEM_STATUS ncm_server_ip_get_addressing_type(
        NCM_SESSION_Handle_t   sessionHandle,
        SYSTEMUTIL_DLIST_List_t interfaces_list,
        const NCM_IF_Name_t     ifName,
        NCM_IF_AddressingType_t * addressingType);


#if 0
/*! @brief  Set the autoconf config on the given interface. */
SYSTEM_STATUS ncm_server_ip_autoconf_set_config(
        ncm_server_interface_status   * interface_status,
        bool                            is_enabled,
        NCM_IP_AUTOCONF_Options_t       autoconf_options);
#endif

SYSTEM_STATUS ncm_server_ip_autoconf_enable(
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 ifName,
        NCM_IP_AUTOCONF_Options_t           autoconf_options);


SYSTEM_STATUS ncm_server_ip_autoconf_disable(
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 ifName);


SYSTEM_STATUS ncm_server_ip_del_all_addresses_filter(
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 ifName,
        uint32_t                            filter);


/*! @brief  Return true if platform supports V6. */
bool ncm_server_ip_is_v6_supported(void);

/*! @brief  Return true if platform supports autoconf. */
bool ncm_server_ip_is_autoconf_supported(void);


#ifdef __cplusplus
}
#endif


#endif /* _NCM_SERVER_IP_H_ */
