#ifndef _NCM_SERVER_XNET_ROUTE_H_
#define _NCM_SERVER_XNET_ROUTE_H_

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

#include <ncm_server_route.h>



/***************************************************************************
 *          Macros
 ***************************************************************************/

#ifndef DIAG_RELEASE
#define NCM_SERVER_ROUTE_DISPLAY_XNET_ROUTE( route , params_or_info )          \
    do                                                              \
    {                                                               \
        char ll_addr[INET6_ADDRSTRLEN];                             \
                                                                    \
        (void)ncm_common_display_sockaddr_storage(&(route->destination), ll_addr, sizeof(ll_addr)); \
                                                                    \
        NCM_LOG_##params_or_info(("flags       : %#x.", route->flags)); \
        NCM_LOG_##params_or_info(("destination : %s.", ll_addr));   \
        if ((route->flags & XNET_ROUTE_FLAG_NET) ==                 \
                XNET_ROUTE_FLAG_NET)                                \
        {                                                           \
            (void)ncm_common_display_sockaddr_storage(&(route->netmask), ll_addr, sizeof(ll_addr)); \
            NCM_LOG_##params_or_info(("netmask     : %s.", ll_addr)); \
        }                                                           \
        else if ((route->flags & XNET_ROUTE_FLAG_HOST) ==           \
                XNET_ROUTE_FLAG_HOST)                               \
        {                                                           \
            NCM_LOG_##params_or_info(("netmask     : HOST."));      \
        }                                                           \
        else                                                        \
        {                                                           \
            NCM_LOG_ERROR(("UNKNOWN NETMASK."));                    \
        }                                                           \
        if ((route->flags & XNET_ROUTE_FLAG_GATEWAY) ==             \
                XNET_ROUTE_FLAG_GATEWAY)                            \
        {                                                           \
            (void)ncm_common_display_sockaddr_storage(&(route->gateway), ll_addr, sizeof(ll_addr)); \
            NCM_LOG_##params_or_info(("gateway     : %s.", ll_addr)); \
        }                                                           \
        if ((route->flags & XNET_ROUTE_FLAG_SOURCE) ==              \
                XNET_ROUTE_FLAG_SOURCE)                             \
        {                                                           \
            (void)ncm_common_display_sockaddr_storage(&(route->source), ll_addr, sizeof(ll_addr)); \
            NCM_LOG_##params_or_info(("source      : %s.", ll_addr)); \
        }                                                           \
        else                                                        \
        {                                                           \
            NCM_LOG_##params_or_info(("source      : none."));      \
        }                                                           \
        if ((route->flags & XNET_ROUTE_FLAG_INTERFACE) ==           \
                XNET_ROUTE_FLAG_INTERFACE)                          \
        {                                                           \
            NCM_LOG_##params_or_info(("interface   : %s.", route->interface)); \
        }                                                           \
        else                                                        \
        {                                                           \
            NCM_LOG_##params_or_info(("interface   : none."));      \
        }                                                           \
        NCM_LOG_##params_or_info(("MTU         : %d.", route->MTU)); \
        NCM_LOG_##params_or_info(("initialRTT  : %d.", route->initialRTT)); \
        NCM_LOG_##params_or_info(("type        : %#x.", route->type)); \
    } while (0)
#else
#define NCM_SERVER_ROUTE_DISPLAY_XNET_ROUTE( route , params_or_info )
#endif


/***************************************************************************
 *          Global variables
 ***************************************************************************/

/*! @brief  Route list status. */
extern ncm_server_conf_route_list_t * g_route_list_status;


/***************************************************************************
 *          Functions
 ***************************************************************************/

SYSTEM_STATUS ncm_server_xnet_route_add(
        const ncm_server_conf_route_t * routeConf,
        bool                            ignore_error,
        SYSTEMUTIL_CTX_Context          ctx);

SYSTEM_STATUS ncm_server_xnet_route_del(
        const ncm_server_conf_route_t * routeConf,
        bool                            ignore_error,
        bool                          * is_route_to_add);

SYSTEM_STATUS ncm_server_xnet_route_list_refresh_from_kernel(
        ncm_server_conf_route_list_t  * route_list,
        uint32_t                      * state_flags,
        SYSTEMUTIL_CTX_Context          ctx);


/*! @brief  Del all routes in kernel with this addressing type. */
/*SYSTEM_STATUS ncm_server_xnet_route_del_by_addressing_type(
        NCM_IF_AddressingType_t     addressingType,
        uint32_t                    filter);*/


/*! @brief  Del all routes in kernel corresponding to this filter. */
SYSTEM_STATUS ncm_server_xnet_route_del_all(
        uint32_t filter);


/*! @brief  Return the default IPv4 route in kernel. */
SYSTEM_STATUS ncm_server_xnet_route_get_default_route(
        NCM_Route_t * route);

SYSTEM_STATUS ncm_server_xnet_route_get_default_route_ex(
        NCM_Route_t * route);


/***************************************************************************
 *          Functions - Events
 ***************************************************************************/

SYSTEM_STATUS ncm_server_xnet_route_added_cb(
        XNetRouteEntryEvent   * routeEvent,
        SYSTEMUTIL_CTX_Context  ctx);


SYSTEM_STATUS ncm_server_xnet_route_deleted_cb(
        XNetRouteEntryEvent   * routeEvent);


#ifdef __cplusplus
}
#endif

#endif /* _NCM_SERVER_XNET_ROUTE_H_ */
