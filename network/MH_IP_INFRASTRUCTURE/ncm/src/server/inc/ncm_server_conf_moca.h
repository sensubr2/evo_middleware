#ifndef _NCM_SERVER_CONF_MOCA_H_
#define _NCM_SERVER_CONF_MOCA_H_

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


#ifdef __cplusplus
extern "C" {
#endif

/**************************/
/*        Include         */
/**************************/
#include <ncm.h>
#include <ncm_types.h>                    /* NCM_IF_Name_t, ...        */
#include <ncm_moca.h>

/***************************************************************************
 *          Structures
 ***************************************************************************/
struct ncm_moca_config {
    bool isOSPDevice;
    bool isSingleChannelModeEnabled;
    bool isBridgingSupported;
    bool isPreferredNC;
    NCM_MOCA_FrequencyBand_t    operatingBand;
    NCM_MOCA_ChannelFrequency_t    beaconChannel;
    NCM_MOCA_ChannelFrequency_t    operatingFrequency;
    uint32_t    tabooStart;
    uint32_t    tabooMask;
    NCM_MOCA_Password_t password;

    bool isWakeOnBeaconEnabled;
};


/***************************************************************************
 *          Functions
 ***************************************************************************/

/*! @brief  Allocate the MoCA config. */
SYSTEM_STATUS ncm_server_conf_moca_alloc_config(
        ncm_moca_config_t ** moca_config);


/*! @brief  Set the Frequency. */
SYSTEM_STATUS ncm_server_conf_moca_set_frequency(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        NCM_MOCA_ChannelFrequency_t         frequency);


/*! @brief  Set MoCA password. */
SYSTEM_STATUS ncm_server_conf_moca_set_password(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        const NCM_MOCA_Password_t           password);


/*! @brief  Get MoCA password. */
SYSTEM_STATUS ncm_server_conf_moca_get_password(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        NCM_MOCA_Password_t           password);


/*! @brief  Set MoCA operating band. */
SYSTEM_STATUS ncm_server_conf_moca_set_operating_band(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        NCM_MOCA_FrequencyBand_t            operatingBand);


/*! @brief  Get MoCA operating band. */
SYSTEM_STATUS ncm_server_conf_moca_get_operating_band(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        NCM_MOCA_FrequencyBand_t*            operatingBand);


/*! @brief  Set enabled state of Wake on Beacon functionality. */
SYSTEM_STATUS ncm_server_conf_moca_set_wake_on_beacon_enabled(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        bool                                isWoBEnabled);


void ncm_server_conf_moca_delete_config(
        ncm_server_interface              * interface_config);

SYSTEM_STATUS ncm_server_conf_moca_copy_config(
        ncm_server_interface              * dst_interface_config,
        const ncm_server_interface        * src_interface_config);

/*! @brief  Apply the MoCA configuration changes. */
SYSTEM_STATUS ncm_server_conf_moca_apply(
        ncm_server_interface_status_list_t interface_status_list,
        ncm_server_interface_config_list_t old_interface_config_list,
        ncm_server_interface_config_list_t new_interface_config_list);


/*! @brief  Refresh the current MoCA parameters in the interface config. */
SYSTEM_STATUS ncm_server_conf_moca_refresh_config(
        ncm_server_interface              * interface_config,
        const ncm_server_interface_status * interface_status);


#ifdef __cplusplus
}
#endif

#endif /* NCM_SERVER_MOCA_H_ */

