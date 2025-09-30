#ifndef _NCM_SERVER_XNET_INTERFACE_H_
#define _NCM_SERVER_XNET_INTERFACE_H_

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
#include <string.h>
#include <errno.h>

#include <nds/xnet.h>
#include <ncm_network_config.h>



/***************************************************************************
 *          Functions
 ***************************************************************************/

SYSTEM_STATUS ncm_server_xnet_interface_get_hardware_address(
        const ncm_server_interface_status * interface_status,
        NCM_IF_HWAddress_t                * hwAddress);


SYSTEM_STATUS ncm_server_xnet_interface_set_mtu(
        const ncm_server_interface_status * interface_status,
        uint32_t                            mtu);


SYSTEM_STATUS ncm_server_xnet_interface_get_mtu(
        const ncm_server_interface_status * interface_status,
        uint32_t                          * mtu);


SYSTEM_STATUS ncm_server_xnet_interface_set_flags(
        const ncm_server_interface_status * interface_status,
        uint32_t                            flags);


SYSTEM_STATUS ncm_server_xnet_interface_get_flags(
        const ncm_server_interface_status * interface_status,
        uint32_t                          * flags);


SYSTEM_STATUS ncm_server_xnet_interface_is_link_local_net_set(
        const ncm_server_interface_status * interface_status,
        bool                              * isLinkLocalNetSet);


/*! @brief  Create the local interface, and initialize the helper capabilities. */
SYSTEM_STATUS ncm_server_xnet_interface_create(
        ncm_server_interface_status  ** interface_status,
        const NCM_IF_Name_t             interface_name,
        uint32_t                        interface_attributes);


#ifdef __cplusplus
}
#endif

#endif /* _NCM_SERVER_XNET_INTERFACE_H_ */
