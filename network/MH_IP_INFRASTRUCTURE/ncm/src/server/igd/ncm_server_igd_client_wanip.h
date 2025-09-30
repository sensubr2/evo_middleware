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

#ifndef _NCM_SERVER_IGD_CLIENT_WANIP_H_
#define _NCM_SERVER_IGD_CLIENT_WANIP_H_

#ifdef __cplusplus
extern "C" {
#endif

/*!
 * @addtogroup  NCM_SERVER_IGD_CLIENT
 * @{
 */


/**************************/
/*        Include         */
/**************************/

#include <ssm_upnp_client.h>

#include <ncm_server_interface.h>   /* for ncm_server_interface_status */


/***************************************************************************
 *          Functions
 ***************************************************************************/

SYSTEM_STATUS ncm_server_igd_client_wanip_interface_init(
        ncm_server_interface_status           * interface,
        const SSM_UPNP_ClientServiceStruct    * service_struct);


/*! @} */ /* NCM_SERVER_IGD_CLIENT */

#ifdef __cplusplus
}
#endif

#endif /* _NCM_SERVER_IGD_CLIENT_WANIP_H_ */
