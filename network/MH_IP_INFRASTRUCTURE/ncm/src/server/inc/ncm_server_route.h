#ifndef _NCM_SERVER_ROUTE_H
#define _NCM_SERVER_ROUTE_H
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


/**************************/
/*        Include         */
/**************************/

#include <systemutil_dlist.h>
#include <ipc_common.h>

#include <ncm.h>
#include <ncm_types.h>
#include <ncm_server_session.h>
#include <ncm_server_main.h>


/***************************************************************************
 *          Macros and Defines
 ***************************************************************************/

#ifndef DIAG_RELEASE
#define NCM_SERVER_ROUTE_DISPLAY_CONF_ROUTE( route_conf , params_or_info )  \
    do                                                                      \
    {                                                                       \
        NCM_LOG_##params_or_info(("handle      : %#x.", (route_conf)->routeHandle));      \
        NCM_COMMON_DISPLAY_ROUTE( (&((route_conf)->route)), params_or_info ); \
                                                                            \
        if (0U != (route_conf)->routeSource.ss_family)                      \
        {                                                                   \
            char lll_addr[INET6_ADDRSTRLEN];                                \
                                                                            \
            ncm_common_display_sockaddr_storage(&((route_conf)->routeSource), lll_addr, sizeof(lll_addr)); \
            NCM_LOG_##params_or_info(("source      : %s.", lll_addr));      \
        }                                                                   \
        else                                                                \
        {                                                                   \
            NCM_LOG_##params_or_info(("source      : none."));              \
        }                                                                   \
        NCM_LOG_##params_or_info(("addressing type: %s(%#x).",              \
                    ncm_common_addressing_type_itos((route_conf)->addressingType), \
                    (route_conf)->addressingType));                         \
    } while (0)
#else
#define NCM_SERVER_ROUTE_DISPLAY_CONF_ROUTE( route_conf , params_or_info )
#endif

typedef SYSTEMUTIL_DLIST_List_t ncm_route_list_t;   /* TODO: use ncm_server_conf_route_list_t instead. */

typedef SYSTEMUTIL_DLIST_List_t ncm_server_conf_route_list_t;


/*! @brief  Structure containing a route configuration and its handle. */
typedef struct {
    NCM_RouteHandle_t       routeHandle;    /*<! @brief  Handle of the route. */
    NCM_Route_t             route;          /*<! @brief  Configuration of the route. */
    struct sockaddr_storage routeSource;    /*<! @brief  Route source. */
    NCM_IF_AddressingType_t addressingType; /*<! @brief  Addressing type of the route. */
    bool                    isDeleting;     /*<! @brief  True if route is currently being deleted. */
} ncm_server_conf_route_t;


/***************************************************************************
 *          Functions
 ***************************************************************************/

SYSTEM_STATUS ncm_server_route_allocator_create(
        MEMMAN_API_MemoryPoolHandle   * memory_pool,
        uint32_t                        max_instance);

SYSTEM_STATUS ncm_server_route_allocator_destroy(void);

SYSTEM_STATUS ncm_server_route_add_in_conf(
        NCM_Route_t                 * route,
        SYSTEMUTIL_CTX_Context        ctx,
        SYSTEMUTIL_DLIST_List_t     * route_list,
        uint32_t                    * conf_state_flags);

SYSTEM_STATUS ncm_server_route_del_in_conf(
        const NCM_Route_t           * route,
        SYSTEMUTIL_DLIST_List_t     * route_list,
        uint32_t                    * conf_state_flags);

SYSTEM_STATUS ncm_server_route_get_entry(
        ncm_server_net_conf_session_t **set_get_session,
        uint32_t route_index,
        NCM_Route_t * route);

SYSTEM_STATUS ncm_server_route_get_nb_entries(
        SYSTEMUTIL_DLIST_List_t route_list,
        uint32_t filter,
        uint32_t * nb_routes,
        ncm_server_net_conf_session_t **set_get_session);

void ncm_server_route_systemutil_apply_deletion(
        const SYSTEMUTIL_DLIST_List_t route_list,
        SYSTEMUTIL_DLIST_ListNode_t route_node,
        void *context);

SYSTEM_STATUS ncm_server_route_get_running_route_list(
        SYSTEMUTIL_DLIST_List_t *route_list,
        uint32_t                *state_flags,
        SYSTEMUTIL_CTX_Context  ctx);

SYSTEM_STATUS ncm_server_route_add_missing_routes(
        const SYSTEMUTIL_DLIST_List_t * route_list,
        SYSTEMUTIL_CTX_Context          ctx,
        bool                            ignore_error,
        const ncm_server_main_t       * main_thr);

SYSTEM_STATUS ncm_server_route_copy_lists(
        SYSTEMUTIL_CTX_Context            ctx,
        const SYSTEMUTIL_DLIST_List_t     src_list,
        SYSTEMUTIL_DLIST_List_t         * dst_list);

SYSTEM_STATUS ncm_server_conf_route_copy_list_filter(
        ncm_server_conf_route_list_t    src_route_list,
        ncm_server_conf_route_list_t  * dest_route_list,
        uint32_t                        filter,
        SYSTEMUTIL_CTX_Context          ctx);


SYSTEM_STATUS ncm_server_conf_route_list_filter_process(
        ncm_server_conf_route_list_t        route_list,
        ncm_server_util_list_process_func_t func,
        void                              * user_ctx,
        uint32_t                            filter);


SYSTEM_STATUS ncm_server_conf_route_list_filter_count(
        ncm_server_conf_route_list_t        route_list,
        uint32_t                          * count,
        uint32_t                            filter);


SYSTEM_STATUS ncm_server_conf_route_list_count_by_value(
        ncm_server_conf_route_list_t        route_list,
        const NCM_Route_t                 * route,
        uint32_t                          * count);


SYSTEM_STATUS ncm_server_conf_route_list_count_by_value_addressing_type(
        ncm_server_conf_route_list_t        route_list,
        const NCM_Route_t                 * route,
        NCM_IF_AddressingType_t             addressingType,
        uint32_t                          * count);


SYSTEM_STATUS ncm_server_conf_route_list_filter_foreach(
        ncm_server_conf_route_list_t      * route_list,
        ncm_server_util_list_foreach_func_t func,
        void                              * user_ctx,
        uint32_t                            filter);


SYSTEM_STATUS ncm_server_route_free_list(
        SYSTEMUTIL_DLIST_List_t     * list);

SYSTEM_STATUS ncm_server_route_read_from_file(
        int fd, void **buffer, SYSTEMUTIL_CTX_Context ctx);

SYSTEM_STATUS ncm_server_route_get_default_gateway_from_kernel(
        struct sockaddr_storage  * gateway,
        NCM_IF_Name_t interface);

SYSTEM_STATUS ncm_server_route_add_default_gateway_in_kernel(
        const NCM_IF_Name_t             interface_name,
        const struct sockaddr_storage * sourceAddress,
        const struct sockaddr_storage * gateway,
        NCM_IF_AddressingType_t         addressingType);

SYSTEM_STATUS ncm_server_route_add_for_IPv4_multicast_in_kernel(
        const NCM_IF_Name_t             interfaceName,
        const struct sockaddr_storage * sourceAddress,
        const struct sockaddr_storage * gateway,
        NCM_IF_AddressingType_t         addressingType);

/*! @brief  Deprecated, use @ref ncm_server_route_is_default_route_family. */
bool ncm_server_route_is_default_route(
        const NCM_Route_t * route);

SYSTEM_STATUS ncm_server_route_is_default_route_family(
        const NCM_Route_t * route,
        bool              * is_default_route,
        bool              * is_v6);

SYSTEM_STATUS ncm_server_route_is_for_multicast_family(
        const NCM_Route_t * route,
        bool              * is_for_multicast,
        bool              * is_v6);

#if 0
/*! @brief  Create a route handler to add it to the route table later. */
SYSTEM_STATUS ncm_server_conf_route_create_handle(
        ncm_server_conf_route_list_t  * route_list,
        const NCM_Route_t             * route,
        NCM_RouteHandle_t             * routeHandle,
        ncm_server_conf_route_t       * routeConf
        uint32_t                      * conf_state_flags,
        SYSTEMUTIL_CTX_Context          ctx);
#else
/*! @brief  Create a route handler to add it to the route table later. */
SYSTEM_STATUS ncm_server_conf_route_create_handle(
        ncm_server_conf_route_list_t  * route_list,
        NCM_RouteHandle_t             * routeHandle,
        ncm_server_conf_route_t      ** routeConf,
        NCM_IF_AddressingType_t         addressingType,
        SYSTEMUTIL_CTX_Context          ctx);
#endif


/*! @brief  Delete a route to the routing table by its handle. */
SYSTEM_STATUS ncm_server_conf_route_del_by_handle(
        ncm_server_conf_route_list_t  * route_list,
        NCM_RouteHandle_t               routeHandle);


/*! @brief  Set the route of the specified handle. */
SYSTEM_STATUS ncm_server_conf_route_set_route(
        ncm_server_conf_route_list_t    route_list,
        NCM_RouteHandle_t               routeHandle,
        const NCM_Route_t             * route,
        uint32_t                      * conf_state_flags);


/*! @brief  Get the route of the specified handle. */
SYSTEM_STATUS ncm_server_conf_route_get_route(
        ncm_server_conf_route_list_t    route_list,
        NCM_RouteHandle_t               routeHandle,
        NCM_Route_t             	  * route);

/*! @brief  Get the default route handle v4 or v6. */
SYSTEM_STATUS ncm_server_conf_route_list_get_default_route_handle(
        ncm_server_conf_route_list_t    route_list,
        bool                            is_v6,
        NCM_RouteHandle_t             * routeHandle);

/*! @brief  Get the default route  v4 or v6. */
SYSTEM_STATUS ncm_server_conf_route_list_get_default_route(
        ncm_server_conf_route_list_t    route_list,
        bool                            is_v6,
        ncm_server_conf_route_t         **route_conf_p);

/*! @brief  Get the route for IPv4 multicast traffic. */
SYSTEM_STATUS ncm_server_conf_route_list_get_route_for_IPv4_multicast(
        ncm_server_conf_route_list_t    route_list,
        ncm_server_conf_route_t         **route_conf_p);

/*! @brief  Set the source address for the route corresponding to the handle. */
SYSTEM_STATUS ncm_server_conf_route_set_source_address(
        ncm_server_conf_route_list_t    route_list,
        NCM_RouteHandle_t               routeHandle,
        const struct sockaddr_storage * routeSource);


/*! @brief  Search a route from its handle. */
ncm_server_conf_route_t *ncm_server_conf_route_search_by_handle(
        ncm_server_conf_route_list_t    route_list,
        NCM_RouteHandle_t               route_handle);


ncm_server_conf_route_t * ncm_server_conf_route_search_by_value(
        ncm_server_conf_route_list_t    route_list,
        const NCM_Route_t             * route);


ncm_server_conf_route_t * ncm_server_conf_route_search_by_value_addressing_type(
        ncm_server_conf_route_list_t    route_list,
        const NCM_Route_t             * route,
        NCM_IF_AddressingType_t         addressingType);


#ifdef NCM_UNUSED_CODE
ncm_server_conf_route_t * ncm_server_conf_route_search_by_addressing_type(
        ncm_route_list_t            route_list,
        NCM_IF_AddressingType_t     addressingType,
        uint32_t                    filter);
#endif

typedef int32_t (*ncm_server_conf_route_list_compare_func)(
        const ncm_server_conf_route_t * route_conf,
        const void                    * key);

ncm_server_conf_route_t * ncm_server_conf_route_list_find(
        ncm_server_conf_route_list_t            route_list,
        ncm_server_conf_route_list_compare_func compare_func,
        const void                            * key);


ncm_server_conf_route_t * ncm_server_conf_route_list_filter_find(
        ncm_server_conf_route_list_t            route_list,
        ncm_server_conf_route_list_compare_func compare_func,
        const void                            * key,
        uint32_t                                filter);


SYSTEM_STATUS ncm_server_conf_route_add_route_to_list(
        ncm_server_conf_route_list_t  * routeList,
        const ncm_server_conf_route_t * confRoute,
        NCM_RouteHandle_t             * routeHandle,
        SYSTEMUTIL_CTX_Context          ctx);


SYSTEM_STATUS ncm_server_conf_route_copy_to_list(
        ncm_server_conf_route_list_t  * route_list,
        const ncm_server_conf_route_t * route_conf,
        ncm_server_conf_route_t      ** copied_route_conf,
        SYSTEMUTIL_CTX_Context          ctx);


/*! @brief  Add a route to the routing table by its handle. */
/*SYSTEM_STATUS ncm_server_conf_route_add_route_by_handle(
        ncm_server_conf_route_list_t  * route_list,
        NCM_RouteHandle_t               routeHandle,
        const NCM_Route_t             * route);*/


#ifdef NCM_UNUSED_CODE /* Unused for now. */
SYSTEM_STATUS ncm_server_route_get_default_interface_name(
        ncm_route_list_t    route_list,
        NCM_IF_Name_t       ifname);

SYSTEM_STATUS ncm_server_route_get_default_route(
        SYSTEMUTIL_DLIST_List_t route_list,
        NCM_Route_t *route);

SYSTEM_STATUS ncm_server_route_get_default_lan_address(
        struct sockaddr_storage   * addr,
        SYSTEMUTIL_CTX_Context      ctx);
#endif

bool ncm_server_route_match_filter(
        const ncm_server_conf_route_t * route_conf,
        uint32_t                        filter);

/*! @brief  Return true if this is an IPv6 route. */
bool ncm_server_route_is_v6(
        const NCM_Route_t * route);


/*! @brief  Del all routes in kernel with this addressing type. */
/*SYSTEM_STATUS ncm_server_route_del_by_addressing_type(
        NCM_IF_AddressingType_t     addressingType,
        uint32_t                    filter);*/

/*! @brief  Del all routes in kernel corresponding to this filter. */
SYSTEM_STATUS ncm_server_route_del_all(
        uint32_t filter);


#endif /* _NCM_SERVER_ROUTE_H */
