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


#ifndef _NCM_SERVER_WIFI_H_
#define _NCM_SERVER_WIFI_H_


/**************************/
/*        Include         */
/**************************/
#include <ncm.h>
#include <ncm_types.h>                    /* NCM_IF_Name_t, ...        */
#include <ncm_wifi.h>

#include <ncm_server_interface.h>

/***************************************************************************
 *          Structures
 ***************************************************************************/

/*! @brief  Structure holding the Wifi connection key params. */
typedef struct ncm_server_wifi_connect
{

    NCM_Wifi_Connect_t      key;        /*<! @brief  Connection key. */
    bool                    isAscii;    /*<! @brief  Flag indicating the passphrase is in ASCII format.
                                            Needed because NCM_Wifi_Connect_t does not contains such flag for WEP key. */
} ncm_server_wifi_connect_t;


/*! @brief  Structure holding the Wifi AP config. */
typedef struct ncm_server_wifi_ap_config
{

    NCM_Wifi_AP_Config_t    apConfig;   /*<! @brief  AP configuration. */
    bool                    isAscii;    /*<! @brief  Flag indicating the passphrase is in ASCII format.
                                            Needed because NCM_Wifi_Connect_t does not contains such flag for WEP key. */
} ncm_server_wifi_ap_config_t;

/***************************************************************************
 *          Defines
 ***************************************************************************/

typedef SYSTEM_STATUS (*ncm_wifi_get_capabilities)(
                        ncm_server_interface_status * interface,
                        NCM_Wifi_Capabilities_t * capabilites);

#ifdef NCM_WIFI_ADVANCED
typedef SYSTEM_STATUS (*ncm_wifi_interface_configure)(
                        ncm_server_interface_status * interface,
                        const NCM_Wifi_InterfaceConfig_t * interfaceConfig);
#endif

typedef SYSTEM_STATUS (*ncm_wifi_interface_get_config)(
                        ncm_server_interface_status * interface,
                        NCM_Wifi_InterfaceConfig_t  * interfaceConfig);

typedef SYSTEM_STATUS (*ncm_wifi_reset_default_settings)(
                        ncm_server_interface_status * interface);

typedef SYSTEM_STATUS (*ncm_wifi_scan_request)(
                        ncm_server_interface_status * interface,
                        uint8_t band);

typedef SYSTEM_STATUS (*ncm_wifi_abort_scan_request)(
                        ncm_server_interface_status * interface);

typedef SYSTEM_STATUS (*ncm_wifi_get_num_scan_result_entries)(
                        ncm_server_interface_status * interface,
                        uint32_t              * numScanInfo);

typedef SYSTEM_STATUS (*ncm_wifi_scan_retrieve_results)(
                        ncm_server_interface_status * interface,
                        uint32_t                scanIndex,
                        NCM_Wifi_ScanInfo_t   * scanInfo);

typedef SYSTEM_STATUS (*ncm_wifi_get_access_point_info)(
                        ncm_server_interface_status * interface,
                        const NCM_Wifi_AP_t         * AP,
                        NCM_Wifi_AP_Information_t   * APInfo);

typedef SYSTEM_STATUS (*ncm_wifi_set_connection_config)(
                        ncm_server_interface_status * interface,
                        const NCM_Wifi_AP_t * AP,
                        const ncm_server_wifi_connect_t * connectionKey);

typedef SYSTEM_STATUS (*ncm_wifi_get_connection_config)(
                        ncm_server_interface_status * interface,
                        NCM_Wifi_AP_t * AP,
                        ncm_server_wifi_connect_t * connectionKey);

typedef SYSTEM_STATUS (*ncm_wifi_get_connection_status)(
                        ncm_server_interface_status * interface,
                        NCM_Wifi_ConnectionStatus_t * connectionStatus);

#ifdef NCM_WIFI_ADVANCED
typedef SYSTEM_STATUS (*ncm_wifi_connect)(
                        ncm_server_interface_status * interface);

typedef SYSTEM_STATUS (*ncm_wifi_disconnect)(
                        ncm_server_interface_status * interface);
#endif

typedef SYSTEM_STATUS (*ncm_wifi_power_control)(
                        ncm_server_interface_status * interface,
                        uint32_t powerState);

typedef SYSTEM_STATUS (*ncm_wifi_power_get_state)(
                        ncm_server_interface_status * interface,
                        uint32_t * powerState);

typedef SYSTEM_STATUS (*ncm_wifi_wps_initiate_registration)(
                        ncm_server_interface_status * interface,
                        const NCM_Wifi_Register_Ex_t * registerInfoEx);

typedef SYSTEM_STATUS (*ncm_wifi_wps_cancel_registration)(
                        ncm_server_interface_status * interface);

typedef SYSTEM_STATUS (*ncm_wifi_wps_get_credentials)(
                        ncm_server_interface_status * interface,
                        NCM_Wifi_Credentials_t * credentials);

typedef SYSTEM_STATUS (*ncm_wifi_wps_generate_dev_pwd)(
                        ncm_server_interface_status * interface,
                        NCM_Wifi_DevicePwd_t * devicePwd);

typedef SYSTEM_STATUS (*ncm_wifi_ap_set_config)(
                        ncm_server_interface_status * interface,
                        const ncm_server_wifi_ap_config_t * config);

typedef SYSTEM_STATUS (*ncm_wifi_ap_get_config)(
                        ncm_server_interface_status * interface,
                        ncm_server_wifi_ap_config_t * config);

typedef SYSTEM_STATUS (*ncm_wifi_ap_get_num_associated_devices)(
                        ncm_server_interface_status * interface,
                        uint32_t                    * numDevicesReturned);

typedef SYSTEM_STATUS (*ncm_wifi_ap_get_associated_device_addr)(
                        ncm_server_interface_status * interface,
                        uint32_t                      ind,
                        NCM_Wifi_MacAddress_t *       addr);


/***************************************************************************
 *          Structures
 ***************************************************************************/

struct ncm_wifi_vt
{
    ncm_wifi_get_capabilities               get_capabilities;

#ifdef NCM_WIFI_ADVANCED
    ncm_wifi_interface_configure            interface_configure;
#endif
    ncm_wifi_interface_get_config           interface_get_config;
    ncm_wifi_reset_default_settings         reset_default_settings;

    ncm_wifi_scan_request                   scan_request;
    ncm_wifi_abort_scan_request             abort_scan_request;
    ncm_wifi_get_num_scan_result_entries    get_num_scan_result_entries;
    ncm_wifi_scan_retrieve_results          scan_retrieve_results;
    ncm_wifi_get_access_point_info          get_access_point_info;

    ncm_wifi_set_connection_config          set_connection_config;
    ncm_wifi_get_connection_config          get_connection_config;
    ncm_wifi_get_connection_status          get_connection_status;

#ifdef NCM_WIFI_ADVANCED
    ncm_wifi_connect connect;
    ncm_wifi_disconnect disconnect;
#endif
    ncm_wifi_power_control                  power_control;
    ncm_wifi_power_get_state                power_get_state;
    ncm_wifi_wps_initiate_registration      wps_initiate_registration;
    ncm_wifi_wps_cancel_registration        wps_cancel_registration;
    ncm_wifi_wps_get_credentials            wps_get_credentials;
    ncm_wifi_wps_generate_dev_pwd           wps_generate_dev_pwd;
    ncm_wifi_ap_set_config                  ap_set_config;
    ncm_wifi_ap_get_config                  ap_get_config;
    ncm_wifi_ap_get_num_associated_devices  ap_get_num_associated_devices;
    ncm_wifi_ap_get_associated_device_addr  ap_get_associated_device_addr;
};


/***************************************************************************
 *          Global variables
 ***************************************************************************/

extern const struct ncm_wifi_vt g_ncm_wifi_default_vt;


/***************************************************************************
 *          Functions - Tools
 ***************************************************************************/

/*! @brief  Return true if the BSSID is null (not filled). */
bool ncm_server_wifi_bssid_is_any(
        const NCM_Wifi_MacAddress_t * BSSID);


/*! @brief  Return true if the BSSIDs are identical. */
bool ncm_server_wifi_bssid_is_identical(
        const NCM_Wifi_MacAddress_t * BSSID,
        const NCM_Wifi_MacAddress_t * otherBSSID);


/***************************************************************************
 *          Functions
 ***************************************************************************/

SYSTEM_STATUS ncm_server_wifi_get_capabilities(
                        SYSTEMUTIL_DLIST_List_t         interfaces_list,
                        const NCM_IF_Name_t             ifName,
                        NCM_Wifi_Capabilities_t * const capabilites);

SYSTEM_STATUS ncm_server_wifi_interface_configure(
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName,
                        const NCM_Wifi_InterfaceConfig_t * interfaceConfig);

SYSTEM_STATUS ncm_server_wifi_interface_get_config(
                        SYSTEMUTIL_DLIST_List_t            interfaces_list,
                        const NCM_IF_Name_t                ifName,
                        NCM_Wifi_InterfaceConfig_t * const interfaceConfig);

SYSTEM_STATUS ncm_server_wifi_reset_default_settings(
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName);

SYSTEM_STATUS ncm_server_wifi_scan_request(
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName,
                        NCM_Wifi_FrequencyBand_t  band);

SYSTEM_STATUS ncm_server_wifi_abort_scan_request(
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName);

SYSTEM_STATUS ncm_server_wifi_get_num_scan_result_entries(
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName,
                        uint32_t * const        numScanInfo);

SYSTEM_STATUS ncm_server_wifi_scan_retrieve_results(
                        SYSTEMUTIL_DLIST_List_t     interfaces_list,
                        const NCM_IF_Name_t         ifName,
                        uint32_t                    scanIndex,
                        NCM_Wifi_ScanInfo_t * const scanInfo);

SYSTEM_STATUS ncm_server_wifi_start_auto_scan(
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName);

SYSTEM_STATUS ncm_server_wifi_stop_auto_scan(
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName);


SYSTEM_STATUS ncm_server_wifi_get_access_point_info(
                        SYSTEMUTIL_DLIST_List_t           interfaces_list,
                        const NCM_IF_Name_t               ifName,
                        const NCM_Wifi_AP_t * const       AP,
                        NCM_Wifi_AP_Information_t * const APInfo);


SYSTEM_STATUS ncm_server_wifi_set_connection_config(
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName,
                        const NCM_Wifi_AP_t   * AP,
                        const ncm_server_wifi_connect_t * connectionKey);

SYSTEM_STATUS ncm_server_wifi_get_connection_config(
                        SYSTEMUTIL_DLIST_List_t           interfaces_list,
                        const NCM_IF_Name_t               ifName,
                        NCM_Wifi_AP_t * const             AP,
                        ncm_server_wifi_connect_t * const connectionKey);

SYSTEM_STATUS ncm_server_wifi_get_connection_status(
                        SYSTEMUTIL_DLIST_List_t             interfaces_list,
                        const NCM_IF_Name_t                 ifName,
                        NCM_Wifi_ConnectionStatus_t * const connectionStatus);

#ifdef NCM_WIFI_ADVANCED
SYSTEM_STATUS ncm_server_wifi_connect (
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName);

SYSTEM_STATUS ncm_server_wifi_disconnect (
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName);
#endif

SYSTEM_STATUS ncm_server_wifi_power_control (
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName,
                        const uint32_t powerState);

SYSTEM_STATUS ncm_server_wifi_power_get_state (
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName,
                        uint32_t * const        powerState);

SYSTEM_STATUS ncm_server_wifi_create_uuid(
                        NCM_Wifi_UUID_t p_uuid,
                        const uint8_t * const p_mac_address);

SYSTEM_STATUS ncm_server_wifi_wps_initiate_registration (
                        SYSTEMUTIL_DLIST_List_t      interfaces_list,
                        const NCM_IF_Name_t          ifName,
                        const NCM_Wifi_Register_Ex_t * registerInfoEx);

SYSTEM_STATUS ncm_server_wifi_wps_cancel_registration (
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName);

SYSTEM_STATUS ncm_server_wifi_wps_get_credentials(
                        SYSTEMUTIL_DLIST_List_t        interfaces_list,
                        const NCM_IF_Name_t            ifName,
                        NCM_Wifi_Credentials_t * const credentials);

SYSTEM_STATUS ncm_server_wifi_wps_generate_dev_pwd(
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName,
                        NCM_Wifi_DevicePwd_t * devicePwd);

SYSTEM_STATUS ncm_server_wifi_ap_set_config(
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName,
                        const ncm_server_wifi_ap_config_t * config);

SYSTEM_STATUS ncm_server_wifi_ap_get_config(
                        SYSTEMUTIL_DLIST_List_t             interfaces_list,
                        const NCM_IF_Name_t                 ifName,
                        ncm_server_wifi_ap_config_t * const config);

SYSTEM_STATUS ncm_server_wifi_ap_get_num_associated_devices(
                       SYSTEMUTIL_DLIST_List_t interfaces_list,
                       const NCM_IF_Name_t     ifName,
                       uint32_t * const        numDevicesReturned);

SYSTEM_STATUS ncm_server_wifi_ap_get_associated_device_addr(
                        SYSTEMUTIL_DLIST_List_t       interfaces_list,
                        const NCM_IF_Name_t           ifName,
                        uint32_t                      deviceIndex,
                        NCM_Wifi_MacAddress_t * const addr);

#endif /* _NCM_SERVER_WIFI_H_ */
