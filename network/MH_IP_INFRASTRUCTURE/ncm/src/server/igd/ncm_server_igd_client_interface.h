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

#ifndef _NCM_SERVER_IGD_CLIENT_INTERFACE_H_
#define _NCM_SERVER_IGD_CLIENT_INTERFACE_H_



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

#include <ncm_server_interface.h>


/***************************************************************************
 *          Defines
 ***************************************************************************/

#define NCM_IGD_CLIENT_INTERFACE_GET_CTX(interface)     ((ncm_igd_client_interface_ctx_t *)(interface->ctx))
#define NCM_IGD_CLIENT_INTERFACE_GET_WANIP_CTX(interface)  (&(NCM_IGD_CLIENT_INTERFACE_GET_CTX(interface)->wanip))


/***************************************************************************
 *          Enums
 ***************************************************************************/



/***************************************************************************
 *          Structures
 ***************************************************************************/

typedef struct
{
    SSM_UPNP_ServiceHdl service_handle;     /*<! @brief  SSM handle for this service. */
} ncm_igd_client_interface_wanip_ctx_t;


typedef struct
{
    ncm_igd_client_interface_wanip_ctx_t    wanip;  /*!< @brief  IGD WANIP context for this interface. */
} ncm_igd_client_interface_ctx_t;


/***************************************************************************
 *          Functions
 ***************************************************************************/

SYSTEM_STATUS ncm_server_igd_client_interface_get_from_udn(
        const char * device_udn,
        ncm_server_interface_status ** interface);


SYSTEM_STATUS ncm_server_igd_client_interface_services_list_init(
        ncm_server_interface_status           * interface,
        size_t                                  num_services,
        const SSM_UPNP_ClientServiceStruct   ** service_struct);


SYSTEM_STATUS ncm_server_igd_client_interface_services_list_uninit(
        ncm_server_interface_status           * interface,
        size_t                                  num_services,
        const SSM_UPNP_ClientServiceStruct   ** service_struct,
        bool                                  * no_service_left);


SYSTEM_STATUS ncm_server_igd_client_interface_create(
        ncm_server_interface_status          ** interface,
        const char                            * device_udn,
        size_t                                  num_services,
        const SSM_UPNP_ClientServiceStruct   ** service_struct);


SYSTEM_STATUS ncm_server_igd_client_interface_delete(
        ncm_server_interface_status          ** interface);


/*! @} */ /* NCM_SERVER_IGD_CLIENT */

#ifdef __cplusplus
}
#endif

#endif /* _NCM_SERVER_IGD_CLIENT_INTERFACE_H_ */
