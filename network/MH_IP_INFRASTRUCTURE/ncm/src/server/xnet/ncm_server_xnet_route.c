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
#include <string.h>
#include <errno.h>

#include <nds/xnet.h>

#include <ncm_server_xnet_route.h>
#include <ncm_server_main.h>
#include <ncm_network_config.h>
#include <ncm_server_route.h>


/***************************************************************************
 *          Macros
 ***************************************************************************/

#define MULTI_ROUTE 0

#define NCM_SERVER_XNET_XROUTE_TO_ROUTE( route, xnetRoute )                                     \
    do {                                                                                        \
        memset((route), 0, sizeof(*(route)));                                                   \
        memcpy(&(route)->destination, &(xnetRoute)->destination, sizeof((route)->destination)); \
        memcpy(&(route)->netmask, &(xnetRoute)->netmask, sizeof((route)->netmask));             \
        if (NCM_COMMON_BITFIELD_HAS_BIT_SET((xnetRoute)->flags, XNET_ROUTE_FLAG_NET)) {         \
            (route)->flags |= NCM_ROUTE_FLAG_NET;                                               \
        }                                                                                       \
        else if (NCM_COMMON_BITFIELD_HAS_BIT_SET((xnetRoute)->flags, XNET_ROUTE_FLAG_HOST)) {   \
            (route)->flags |= NCM_ROUTE_FLAG_HOST;                                              \
        }                                                                                       \
        else {                                                                                  \
            NCM_COMMON_ASSERT ( false );    /* Impossible case */                               \
        }                                                                                       \
        if (NCM_COMMON_BITFIELD_HAS_BIT_SET((xnetRoute)->flags, XNET_ROUTE_FLAG_GATEWAY)) {     \
            memcpy(&(route)->gateway, &(xnetRoute)->gateway, sizeof((route)->gateway));         \
            (route)->flags |= NCM_ROUTE_FLAG_GATEWAY;                                           \
        }                                                                                       \
        if (NCM_COMMON_BITFIELD_HAS_BIT_SET((xnetRoute)->flags, XNET_ROUTE_FLAG_INTERFACE)) {   \
            strncpy((route)->interface, (xnetRoute)->interface, sizeof((route)->interface));    \
            (route)->flags |= NCM_ROUTE_FLAG_INTERFACE;                                         \
        }                                                                                       \
    } while(0)

#define NCM_SERVER_XNET_XROUTE_TO_ROUTE_SOURCE( route, routeSource, xnetRoute )                 \
    do {                                                                                        \
        memset((route), 0, sizeof(*(route)));                                                   \
        memset((routeSource), 0, sizeof(*(routeSource)));                                       \
        memcpy(&(route)->destination, &(xnetRoute)->destination, sizeof((route)->destination)); \
        memcpy(&(route)->netmask, &(xnetRoute)->netmask, sizeof((route)->netmask));             \
        if (NCM_COMMON_BITFIELD_HAS_BIT_SET((xnetRoute)->flags, XNET_ROUTE_FLAG_NET)) {         \
            (route)->flags |= NCM_ROUTE_FLAG_NET;                                               \
        }                                                                                       \
        else if (NCM_COMMON_BITFIELD_HAS_BIT_SET((xnetRoute)->flags, XNET_ROUTE_FLAG_HOST)) {   \
            (route)->flags |= NCM_ROUTE_FLAG_HOST;                                              \
        }                                                                                       \
        else {                                                                                  \
            NCM_COMMON_ASSERT ( false );    /* Impossible case */                               \
        }                                                                                       \
        if (NCM_COMMON_BITFIELD_HAS_BIT_SET((xnetRoute)->flags, XNET_ROUTE_FLAG_GATEWAY)) {     \
            memcpy(&(route)->gateway, &(xnetRoute)->gateway, sizeof((route)->gateway));         \
            (route)->flags |= NCM_ROUTE_FLAG_GATEWAY;                                           \
        }                                                                                       \
        if (NCM_COMMON_BITFIELD_HAS_BIT_SET((xnetRoute)->flags, XNET_ROUTE_FLAG_INTERFACE)) {   \
            strncpy((route)->interface, (xnetRoute)->interface, sizeof((route)->interface));    \
            (route)->flags |= NCM_ROUTE_FLAG_INTERFACE;                                         \
        }                                                                                       \
        if (NCM_COMMON_BITFIELD_HAS_BIT_SET((xnetRoute)->flags, XNET_ROUTE_FLAG_SOURCE)) {      \
            memcpy((routeSource), &(xnetRoute)->source, sizeof(*(routeSource)));                \
        }                                                                                       \
    } while(0)

#if 1
#define NCM_SERVER_XNET_ROUTE_TO_XROUTE( xnetRoute, route, routeSource )    \
    do {                                                                    \
        memset((xnetRoute), 0, sizeof(*(xnetRoute)));                       \
        /* destination */                                                   \
        memcpy( &((xnetRoute)->destination), &((route)->destination), sizeof((xnetRoute)->destination));    \
        /* netmask */                                                       \
        memcpy( &((xnetRoute)->netmask), &((route)->netmask), sizeof((xnetRoute)->netmask));                \
        if (NCM_COMMON_BITFIELD_HAS_BIT_SET((route)->flags, NCM_ROUTE_FLAG_NET))                            \
        {                                                                   \
            (xnetRoute)->flags |= (uint32_t)XNET_ROUTE_FLAG_NET;            \
        }                                                                   \
        else if (NCM_COMMON_BITFIELD_HAS_BIT_SET((route)->flags, NCM_ROUTE_FLAG_HOST))                      \
        {                                                                   \
            (xnetRoute)->flags |= (uint32_t)XNET_ROUTE_FLAG_HOST;           \
        }                                                                   \
        else                                                                \
        {                                                                   \
            /* Impossible case */                                           \
            NCM_COMMON_ASSERT( false );                                     \
        }                                                                   \
        /* gateway */                                                       \
        if (NCM_COMMON_BITFIELD_HAS_BIT_SET((route)->flags, NCM_ROUTE_FLAG_GATEWAY))                        \
        {                                                                   \
            memcpy( &((xnetRoute)->gateway), &((route)->gateway), sizeof((xnetRoute)->gateway));            \
            (xnetRoute)->flags |= (uint32_t)XNET_ROUTE_FLAG_GATEWAY;        \
        }                                                                   \
        /* interface */                                                     \
        if (NCM_COMMON_BITFIELD_HAS_BIT_SET((route)->flags, NCM_ROUTE_FLAG_INTERFACE))                      \
        {                                                                   \
            memcpy( (xnetRoute)->interface, (route)->interface, sizeof((xnetRoute)->interface));            \
            (xnetRoute)->flags |= (uint32_t)XNET_ROUTE_FLAG_INTERFACE;      \
        }                                                                   \
        /* source */                                                        \
        if (!ncm_server_util_is_inaddr_any(routeSource))                    \
        {                                                                   \
            memcpy( &((xnetRoute)->source), (routeSource), sizeof((xnetRoute)->source));                    \
            (xnetRoute)->flags |= (uint32_t)XNET_ROUTE_FLAG_SOURCE;         \
        }                                                                   \
    } while (0)
#else
#define NCM_SERVER_XNET_ROUTE_TO_XROUTE( xnetRoute, route, routeSource )    \
    do {                                                                    \
        memset((xnetRoute), 0, sizeof(*(xnetRoute)));                       \
        /* destination */                                                   \
        memcpy( &((xnetRoute)->destination), &((route)->destination), sizeof((xnetRoute)->destination));    \
        /* netmask */                                                       \
        if (NCM_COMMON_BITFIELD_HAS_BIT_SET((route)->flags, NCM_ROUTE_FLAG_NET))                            \
        {                                                                   \
            memcpy( &((xnetRoute)->netmask), &((route)->netmask), sizeof((xnetRoute)->netmask));            \
            (xnetRoute)->flags |= (uint32_t)XNET_ROUTE_FLAG_NET;            \
        }                                                                   \
        else if (NCM_COMMON_BITFIELD_HAS_BIT_SET((route)->flags, NCM_ROUTE_FLAG_HOST))                      \
        {                                                                   \
            (xnetRoute)->flags |= (uint32_t)XNET_ROUTE_FLAG_HOST;           \
        }                                                                   \
        else                                                                \
        {                                                                   \
            /* Impossible case */                                           \
            NCM_COMMON_ASSERT( false );                                     \
        }                                                                   \
        /* gateway */                                                       \
        if (NCM_COMMON_BITFIELD_HAS_BIT_SET((route)->flags, NCM_ROUTE_FLAG_GATEWAY))                        \
        {                                                                   \
            memcpy( &((xnetRoute)->gateway), &((route)->gateway), sizeof((xnetRoute)->gateway));            \
            (xnetRoute)->flags |= (uint32_t)XNET_ROUTE_FLAG_GATEWAY;        \
        }                                                                   \
        /* interface */                                                     \
        if (NCM_COMMON_BITFIELD_HAS_BIT_SET((route)->flags, NCM_ROUTE_FLAG_INTERFACE))                      \
        {                                                                   \
            memcpy( (xnetRoute)->interface, (route)->interface, sizeof((xnetRoute)->interface));            \
            (xnetRoute)->flags |= (uint32_t)XNET_ROUTE_FLAG_INTERFACE;      \
        }                                                                   \
        /* source */                                                        \
        if (!ncm_server_util_is_inaddr_any(routeSource))                    \
        {                                                                   \
            memcpy( &((xnetRoute)->source), (routeSource), sizeof((xnetRoute)->source));                    \
            (xnetRoute)->flags |= (uint32_t)XNET_ROUTE_FLAG_SOURCE;         \
        }                                                                   \
    } while (0)
#endif



/***************************************************************************
 *          Global variables
 ***************************************************************************/

/*! @brief  Route list status. */
ncm_server_conf_route_list_t * g_route_list_status = NULL;
/*ncm_server_conf_route_list_t g_route_list_status = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;*/

/*! @brief  Mutex to protect the xnet helper. */
extern SYSTEMUTIL_THR_Mutex_t   g_xnet_mutex;
#define NCM_XNET_MUTEX_STR   "g_xnet_mutex"


/***************************************************************************
 *          Private functions
 ***************************************************************************/

/*! @brief Return true if the route should be ignored by NCM. */
static bool ncm_server_xnet_route_filter_route(
        XNetRouteEntryEx *xnet_route)
{
    bool l_should_filter_route = false;
    uint32_t l_rt_flags = xnet_route->flags;
    bool l_is_loopback_if = false;
    struct sockaddr_in *l_dest_sin = (struct sockaddr_in *)&(xnet_route->destination);
    struct sockaddr_in *l_mask_sin = (struct sockaddr_in *)&(xnet_route->netmask);

    if (NCM_COMMON_BITFIELD_HAS_BIT_SET(l_rt_flags, XNET_ROUTE_FLAG_INTERFACE))
    {
        l_is_loopback_if = (strncmp("lo", xnet_route->interface, strlen("lo")) == 0);
    }


    if ( xnet_route->type != 0U )
    {
        /*
         * NCM doesn't support yet the route type :
         * - PROHIBIT,
         * - BLACKHOLE,
         * - BROADCAST,
         * - MULTICAST,
         * - UNREACH.
         */
        l_should_filter_route = true;
    }
    else if ((!NCM_COMMON_BITFIELD_HAS_BIT_SET(l_rt_flags, XNET_ROUTE_FLAG_GATEWAY)) &&
        (NCM_COMMON_BITFIELD_HAS_BIT_SET(l_rt_flags, (XNET_ROUTE_FLAG_NET|XNET_ROUTE_FLAG_INTERFACE))))
    {
        if ((AF_INET == xnet_route->destination.ss_family) &&
            (0xe0 == l_dest_sin->sin_addr.s_addr) &&
            (0xf0 == l_mask_sin->sin_addr.s_addr))
        {
            /* Route for IPv4 multicast is accepted. Don't filter. */
            l_should_filter_route = false;
        }
        else
        {
            /* The route is automatically managed by the kernel. Ignore it. */
            l_should_filter_route = true;
        }
    }
    else if ((!NCM_COMMON_BITFIELD_HAS_BIT_SET(l_rt_flags, XNET_ROUTE_FLAG_GATEWAY)) &&
             (NCM_COMMON_BITFIELD_HAS_BIT_SET(l_rt_flags, (XNET_ROUTE_FLAG_HOST|XNET_ROUTE_FLAG_INTERFACE))))
    {
        /* The specific route only on BSD OS. Ignore it. */
        l_should_filter_route = true;
    }
    else
    {
        l_should_filter_route = false;
    }

    return l_should_filter_route;
}


/***************************************************************************
 *          Public functions
 ***************************************************************************/

SYSTEM_STATUS ncm_server_xnet_route_add(
        const ncm_server_conf_route_t * routeConf,
        bool                            ignore_error,
        SYSTEMUTIL_CTX_Context          ctx)
{
    SYSTEM_STATUS                   l_status = NCM_STATUS_OK;
    XNetRouteEntryEx                l_xnet_route;
    const NCM_Route_t             * l_route = NULL;
    const struct sockaddr_storage * l_route_source = NULL;
    NCM_RouteHandle_t               l_routeHandle = NCM_ROUTE_ILLEGAL_HANDLE;
    ncm_server_conf_route_t       * l_route_conf_p;
    bool                            l_dummy;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_route_add");
    NCM_COMMON_ASSERT( NULL != routeConf );


    l_route = &routeConf->route;
    l_route_source = &routeConf->routeSource;

    /* CQ1551144 wifi support: remove old default route */
    if (ncm_server_route_is_default_route(l_route))
    {
        l_status = ncm_server_conf_route_list_get_default_route(
                *g_route_list_status,
                ncm_server_route_is_v6(l_route),
                &l_route_conf_p);

        if (SYSTEM_STATUS_IS_OK(l_status))
        {
            l_status = ncm_server_xnet_route_del(l_route_conf_p,
                                          false,
                                          &l_dummy);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to delete the previous default route: %#x.", l_status));
            }
        }
    }

    NCM_COMMON_LOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);

#if 1 /* Consider now we can have multiple similar route in conf. */

    l_status = ncm_server_conf_route_add_route_to_list(
            g_route_list_status,
            routeConf,
            &l_routeHandle,
            ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to add the route to route status list: %#x.",
                l_status));
        goto Error;
    }
#else
    /*ncm_server_conf_route_t       * l_routeConf = NULL;*/

    /* Add the route to status if still not there. */
    l_routeConf = ncm_server_conf_route_search_by_value(
            *g_route_list_status,
            l_route);
    if (NULL == l_routeConf)
    {
        l_status = ncm_server_conf_route_add_route_to_list(
                g_route_list_status,
                routeConf,
                &l_routeHandle,
                ctx);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to add the route to route status list: %#x.",
                    l_status));
            goto Error;
        }
    }
    else
    {
        l_routeHandle = l_routeConf->routeHandle;
    }
#endif

    NCM_SERVER_XNET_ROUTE_TO_XROUTE(&l_xnet_route, l_route, l_route_source);

    /* Then, add the new route */
    if (xnet_route_add_entry_ex(&l_xnet_route) != 0)
    {
        if (errno != EEXIST)
        {
            if (ignore_error == false)
            {
                NCM_LOG_ERROR(("Failed to add the new route:"));
                NCM_COMMON_PRINT_ERRNO();
                NCM_SERVER_ROUTE_DISPLAY_XNET_ROUTE((&l_xnet_route), ERROR);

                l_status = NCM_STATUS_FAILURE;
            }
            else
            {
                NCM_LOG_WARN(("Failed to add the new route:"));
                NCM_COMMON_PRINT_ERRNO();
                NCM_SERVER_ROUTE_DISPLAY_XNET_ROUTE((&l_xnet_route), WARN);

                l_status = NCM_STATUS_OK;
            }
        }
        else
        {
            NCM_LOG_WARN(("The following route already exists in the stack:"));
            NCM_SERVER_ROUTE_DISPLAY_XNET_ROUTE((&l_xnet_route), WARN);

            l_status = NCM_STATUS_OK;
        }

        goto Error;
    }

    NCM_LOG_INFO(("Added successfully route:"));
    NCM_SERVER_ROUTE_DISPLAY_XNET_ROUTE((&l_xnet_route), INFO);

Error:
    NCM_COMMON_UNLOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);

    if ((!SYSTEM_STATUS_IS_OK(l_status)) &&
        (NCM_ROUTE_ILLEGAL_HANDLE != l_routeHandle))
    {
        SYSTEM_STATUS l_ret = NCM_STATUS_FAILURE;

        l_ret = ncm_server_conf_route_del_by_handle(
                        g_route_list_status,
                        l_routeHandle);
        if (!SYSTEM_STATUS_IS_OK(l_ret))
        {
            NCM_LOG_ERROR(("Failed to remove the route with the handle: %#x",
                        l_routeHandle));
        }
    }


    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_xnet_route_del(
        const ncm_server_conf_route_t * routeConf,
        bool                            ignore_error,
        bool                          * is_route_to_add)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;
    XNetRouteEntryEx l_xnet_route;
    NCM_Route_t l_route;
    ncm_server_conf_route_t * l_route_status = NULL;
#if MULTI_ROUTE
    uint32_t l_count = 0U;
#endif
    bool l_is_route_deleted_pending = false;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_route_del");
    NCM_COMMON_ASSERT( NULL != routeConf );
    NCM_COMMON_ASSERT( NULL != is_route_to_add );


    NCM_COMMON_LOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);

    /* Copy internally the route before deletion. */
    memcpy(&l_route, &routeConf->route, sizeof(l_route));

    NCM_LOG_INFO(("Deleting route:"));
    NCM_COMMON_DISPLAY_ROUTE(&l_route, INFO);

    NCM_SERVER_XNET_ROUTE_TO_XROUTE(&l_xnet_route, &routeConf->route, &routeConf->routeSource);

#ifdef NCM_DEBUG
    NCM_LOG_INFO(("Deleting the network_helper route:"));
    NCM_SERVER_ROUTE_DISPLAY_XNET_ROUTE((&l_xnet_route), INFO);
#endif


#if MULTI_ROUTE
    /* Delete it from kernel only if count == 1 */
    l_status = ncm_server_conf_route_list_count_by_value(
            *g_route_list_status,
            &routeConf->route,
            &l_count);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to count the routes in route status list: %#x.",
                l_status));
        goto Error;
    }

    if (l_count > 1U)
    {
        /* Not the last route with this value: do not remove from kernel,
         * and go out from here! */

        *is_route_to_add = false;

        NCM_LOG_INFO(("Still %u route(s) with same value in route status list. Not deleting it from Kernel."));

        l_status = ncm_server_conf_route_del_by_handle(
                g_route_list_status,
                routeConf->routeHandle);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to del the route from route status list: %#x.",
                    l_status));
            goto Error;
        }

        goto Error;
    }
    else if (l_count == 0U)
    {
        NCM_LOG_WARN(("The following route is not found in the route status list:"));
        NCM_COMMON_DISPLAY_ROUTE(l_route, WARN);
        *is_route_to_add = true;
        l_status = NCM_STATUS_OK;
        goto Error;
    }
    else
    {
        l_route_status = ncm_server_conf_route_search_by_handle(
                *g_route_list_status,
                routeConf->routeHandle);
        if (NULL == l_route_status)
        {
            NCM_LOG_ERROR(("Failed to find the route with handle %#x in route status list.",
                    routeConf->routeHandle));
            *is_route_to_add = true;
            goto Error;
        }
        l_route_status->isDeleting = true;

        *is_route_to_add = true;
    }

#else

    /* Remove the route_conf from the status list. */
    l_status = ncm_server_conf_route_del_by_handle(
            g_route_list_status,
            routeConf->routeHandle);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to del the route from route status list: %#x.",
                l_status));
        goto Error;
    }

    /* Now check if the route has not been added by another addressing type. */
    l_route_status = ncm_server_conf_route_search_by_value(
            *g_route_list_status,
            &l_route);
    if (NULL != l_route_status)
    {
        if (l_route_status->addressingType == routeConf->addressingType)
        {
            NCM_LOG_ERROR(("Following route still present with the same addressingType %s:",
                    ncm_common_addressing_type_itos(l_route_status->addressingType)));
            NCM_COMMON_DISPLAY_ROUTE(&l_route, ERROR);
        }
        else
        {
            NCM_LOG_ERROR(("Following route still present with the different addressingType (to delete: %s, in status: %s):",
                    ncm_common_addressing_type_itos(routeConf->addressingType),
                    ncm_common_addressing_type_itos(l_route_status->addressingType)));
            NCM_COMMON_DISPLAY_ROUTE(&l_route, ERROR);
        }
    }
#endif

    if (xnet_route_del_entry_ex(&l_xnet_route) != 0)
    {
        if (errno != ENOENT)
        {
            if (ignore_error == false)
            {
                NCM_COMMON_PRINT_ERRNO();
                NCM_LOG_ERROR(("Failed to delete the old route:"));
                NCM_SERVER_ROUTE_DISPLAY_XNET_ROUTE((&l_xnet_route), ERROR);

                *is_route_to_add = false;
                l_status = NCM_STATUS_FAILURE;
            }
            else
            {
                NCM_COMMON_PRINT_ERRNO();
                NCM_LOG_WARN(("Failed to delete the old route:"));
                NCM_SERVER_ROUTE_DISPLAY_XNET_ROUTE((&l_xnet_route), WARN);

                l_is_route_deleted_pending = true;

                *is_route_to_add = false;
                l_status = NCM_STATUS_OK;
            }
        }
        else
        {
            NCM_LOG_WARN(("The following route is not in the stack:"));
            NCM_SERVER_ROUTE_DISPLAY_XNET_ROUTE( (&l_xnet_route) , WARN);

            l_is_route_deleted_pending = true;

            *is_route_to_add = true;
            l_status = NCM_STATUS_OK;
        }

        goto Error;
    }

    *is_route_to_add = true;

Error:
    NCM_COMMON_UNLOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);

    /* Notify a route deletion is in progress. */
    if (SYSTEM_STATUS_IS_OK(l_status) &&
        l_is_route_deleted_pending)
    {
        /* Notify even in case of ignored error, because we want
         * our global status to be updated.
         */
        ncm_server_main_route_deleted_pending_cb(&l_route);
    }


    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static NCM_IF_AddressingType_t ncm_server_xnet_route_get_default_addressing_type(
        const NCM_Route_t * route)
{
    SYSTEM_STATUS l_status = NCM_STATUS_FAILURE;
    NCM_IF_AddressingType_t addressingType = NCM_ADDRESSING_TYPE_UNCONFIGURED;
    bool l_is_multicast = false, l_is_route_v6 = ncm_server_route_is_v6(route);

    if (!l_is_route_v6)
    {
        /* CQ1617293: The route for IPv4 multicast should be UNCONFIGURED. */
        l_status = ncm_server_route_is_for_multicast_family(
                    route,
                    &l_is_multicast,
                    &l_is_route_v6);
        if (!SYSTEM_STATUS_IS_OK(l_status) ||
            !l_is_multicast)
        {
            addressingType = NCM_ADDRESSING_TYPE_STATIC;
        }
        else
        {
            addressingType = NCM_ADDRESSING_TYPE_UNCONFIGURED;
        }
    }
    else
    {
        addressingType = NCM_ADDRESSING_TYPE_AUTO_IP;
    }

    return addressingType;
}

#define NCM_XNET_ROUTE_MAX_NB 30U

SYSTEM_STATUS ncm_server_xnet_route_list_refresh_from_kernel(
        ncm_server_conf_route_list_t  * route_list,
        uint32_t                      * state_flags,
        SYSTEMUTIL_CTX_Context          ctx)
{
    SYSTEM_STATUS           l_status = NCM_STATUS_OK;
    static XNetRouteEntryEx s_xnet_routes[NCM_XNET_ROUTE_MAX_NB];
    XNetRouteEntryEx      * l_xnet_routes = &s_xnet_routes[0U];
    uint32_t                l_nb_routes = 0U;
    int32_t                 l_xnet_ret = 0U;
    NCM_RouteHandle_t       l_routeHandle = NCM_ROUTE_ILLEGAL_HANDLE;

    NCM_LOG_FN_ENTRY("ncm_server_xroute_list_refresh_from_kernel");
    NCM_COMMON_ASSERT(route_list);


    NCM_COMMON_LOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);

    memset(l_xnet_routes, 0, (size_t)NCM_XNET_ROUTE_MAX_NB * (size_t)sizeof(*l_xnet_routes));
    /* Get the entire running route list */
    l_xnet_ret = xnet_route_get_table_entries_ex(l_xnet_routes,
                            NCM_XNET_ROUTE_MAX_NB, &l_nb_routes, 0U);
    if (0 > l_xnet_ret)
    {
        if (EOVERFLOW == errno)
        {
            l_status = NCM_STATUS_NO_MEMORY;
        }
        else
        {
            l_status = NCM_STATUS_FAILURE;
        }
        NCM_LOG_ERROR(("xnet_route_get_table_entries_ex(NULL, 0, &\"%lu\") fails with errno:",
                l_nb_routes));
        NCM_COMMON_PRINT_ERRNO();
        l_nb_routes = 0U;

        NCM_COMMON_UNLOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);

        goto Error;
    }

    NCM_COMMON_UNLOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);

    NCM_LOG_INFO(("The TCP/IP stack has %lu route%s.",
                l_nb_routes, ((l_nb_routes>1U)?"s":"")));
    if ((l_xnet_routes != NULL) &&
        (l_nb_routes != 0U))
    {
        XNetRouteEntryEx *l_xrt = l_xnet_routes;
        uint32_t l_i = 0U;
        for (l_i = 0U; l_i < l_nb_routes; l_i++, l_xrt++)
        {
            NCM_LOG_INFO(("Route #%u (of %u):", (l_i+1), l_nb_routes));
            NCM_SERVER_ROUTE_DISPLAY_XNET_ROUTE(l_xrt, INFO);

            if (ncm_server_xnet_route_filter_route(l_xrt))
            {
                NCM_LOG_INFO(("The route is an automatic one managed by the kernel it-self. So, NCM shall ignore it."));
            }
            else
            {
                ncm_server_conf_route_t * l_route_conf_p = NULL;
                ncm_server_conf_route_t   l_route_conf;

                bool l_is_default_route = false;
                bool l_is_route_v6 = false;

                /* Is the route already present in status?
                 * If not, add it in status.
                 */
                memset(&l_route_conf, 0, sizeof(l_route_conf));
                l_route_conf.routeHandle = NCM_ROUTE_ILLEGAL_HANDLE;
                NCM_SERVER_XNET_XROUTE_TO_ROUTE_SOURCE(&l_route_conf.route, &l_route_conf.routeSource, l_xrt);
                l_route_conf.addressingType = ncm_server_xnet_route_get_default_addressing_type(
                        &l_route_conf.route);

                l_route_conf_p = ncm_server_conf_route_search_by_value(
                        *route_list,
                        &l_route_conf.route);
                if (NULL == l_route_conf_p)
                {
                    NCM_LOG_WARN(("Following route is not in status, but present in kernel:"));
                    NCM_COMMON_DISPLAY_ROUTE(&(l_route_conf.route), WARN);

                    l_status = ncm_server_conf_route_add_route_to_list(
                            route_list,
                            &l_route_conf,
                            &l_routeHandle,
                            ctx);
                    if (!SYSTEM_STATUS_IS_OK(l_status))
                    {
                        NCM_LOG_ERROR(("Failed to allocate the route: %#x.", l_status));
                        goto Error;
                    }

                    NCM_LOG_WARN(("Added the route handle %#x to the status list.", l_routeHandle));

                    /* CQ844360: Default route is already set: notify it now. */
                    ncm_server_main_route_added_cb(&l_route_conf.route);
                }
#if MULTI_ROUTE
                else if (l_route_conf_p->isDeleting == true)
                {
                    NCM_LOG_WARN(("The route handle %#x is in deleting state.",
                            l_route_conf_p->routeHandle));
                    goto Error;
                }
#endif

                /* If default route is present, notify it and update state flag. */

                l_is_default_route = ncm_server_route_is_default_route(&l_route_conf.route);
                l_is_route_v6 = ncm_server_route_is_v6(&l_route_conf.route);
                if (l_is_default_route)
                {
                    NCM_LOG_INFO(("This route %s is the default one.", (l_is_route_v6) ? "v6" : "v4"));

                    /* We update the Global State flags or conf state flags only when it is necessary. */
                    if (state_flags != NULL)
                    {
                        NCM_COMMON_BITFIELD_SET_BIT((*state_flags), (l_is_route_v6) ?
                                NCM_SERVER_DEFAULT_ROUTE_AUTO_V6 : NCM_SERVER_DEFAULT_ROUTE_STATIC);
                    }
                }

                /* TODO: delete the route which are no more present in the kernel. */

            }
        }
    }

Error:
    if ((!SYSTEM_STATUS_IS_OK(l_status)) &&
        (NCM_ROUTE_ILLEGAL_HANDLE != l_routeHandle))
    {
        SYSTEM_STATUS l_ret = NCM_STATUS_FAILURE;

        l_ret = ncm_server_conf_route_del_by_handle(
                        g_route_list_status,
                        l_routeHandle);
        if (!SYSTEM_STATUS_IS_OK(l_ret))
        {
            NCM_LOG_ERROR(("Failed to remove the route with the handle: %#x",
                        l_routeHandle));
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Processing list function for the route deletion. */
static SYSTEM_STATUS ncm_server_xnet_route_del_all_foreach_func(
        SYSTEMUTIL_DLIST_List_t   * list,
        void                      * data,
        void                      * user_ctx,
        bool                      * break_now)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_route_t   * l_routeConf = (ncm_server_conf_route_t *)data;
    bool l_dummy = false;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_route_del_all_foreach_func");

    l_status = ncm_server_xnet_route_del(
            l_routeConf,
            false,
            &l_dummy);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to del route: %#x.", l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_xnet_route_del_all(
        uint32_t filter)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_route_del_all");

    l_status = ncm_server_conf_route_list_filter_foreach(
            g_route_list_status,
            ncm_server_xnet_route_del_all_foreach_func,
            NULL,
            filter);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_xnet_route_get_default_route(
        NCM_Route_t * route)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NO_EXIST;
    XNetRouteEntryEx *l_xnet_routes = NULL;
    XNetRouteEntryEx *l_xrt = l_xnet_routes;
    uint32_t l_nb_routes = 0U, l_i = 0U;
    bool l_default_route = false;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_route_get_default_route");
    NCM_COMMON_ASSERT(route != NULL);


    NCM_COMMON_LOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);

    /* Get the entire running route list */
    while (xnet_route_get_table_entries_ex(l_xnet_routes,
                            l_nb_routes, &l_nb_routes, 0U) < 0)
    {
        if (errno != EOVERFLOW)
        {
#ifndef DIAG_RELEASE
            char *l_err_msg = NULL;
            l_err_msg = NCM_SERVER_ALLOC(NCM_STRERROR_R_BUFFER_SIZE);
            if (l_err_msg == NULL)
            {
                NCM_LOG_ERROR(("xnet_route_get_table_entries_ex(NULL, 0, &\"%lu\") "
                            "fails with error: %#x.",
                            l_nb_routes , l_err_msg, errno));
                NCM_LOG_ERROR(("Failed to allocate the error message string."));
            }
            else
            {
                memset(l_err_msg, 0, NCM_STRERROR_R_BUFFER_SIZE);
                (void)strerror_r(errno, l_err_msg, NCM_STRERROR_R_BUFFER_SIZE);
                NCM_LOG_ERROR(("xnet_route_get_table_entries_ex(NULL, 0, &\"%lu\") "
                            "fails with error: %s(%#x).",
                            l_nb_routes , l_err_msg, errno));
                NCM_SERVER_FREE(l_err_msg);
            }
#endif /* DIAG_RELEASE */
            l_nb_routes = 0U;
            l_status = NCM_STATUS_FAILURE;
            break;
        }
        if (l_xnet_routes != NULL)
        {
            NCM_SERVER_FREE(l_xnet_routes);
            l_xnet_routes = NULL;
        }
        l_xnet_routes = NCM_SERVER_ALLOC(l_nb_routes * sizeof(*l_xnet_routes));
        if (l_xnet_routes == NULL)
        {
            NCM_LOG_ERROR(("Failed to reallocate memory to get routes from the TCP/IP stack."));
            l_status = NCM_STATUS_FAILURE;
            l_nb_routes = 0U;
            break;
        }
        NCM_LOG_MEMORY_INFO(("Allocated %d xnet_routes (sizeof(XNetRouteEntry)=%u) at address %#x.",
                l_nb_routes,
                sizeof(XNetRouteEntry),
                l_xnet_routes));
        memset(l_xnet_routes, 0, (size_t)l_nb_routes * (size_t)sizeof(*l_xnet_routes));
    }

    NCM_COMMON_UNLOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);

    NCM_LOG_INFO(("The TCP/IP stack has %lu route%s.",
                l_nb_routes, ((l_nb_routes>1U)?"s":"")));
    if ((l_xnet_routes != NULL) &&
        (l_nb_routes != 0U))
    {
        l_xrt = l_xnet_routes;
        for (l_i = 0U; l_i < l_nb_routes; l_i++, l_xrt++)
        {
            NCM_LOG_INFO(("Is the following route default:"));
            NCM_SERVER_ROUTE_DISPLAY_XNET_ROUTE(l_xrt, INFO);
            if ((l_xrt->flags & XNET_ROUTE_FLAG_NET) == XNET_ROUTE_FLAG_NET)
            {
                switch (l_xrt->destination.ss_family)
                {
                    case AF_INET:
                    {
                        struct sockaddr_in *l_sin_msk =
                            (struct sockaddr_in *)(void *)&(l_xrt->netmask);
                        if (l_sin_msk->sin_addr.s_addr == 0U)
                        {
                            l_default_route = true;
                        }
                        break;
                    }
#ifdef NCM_IPv6
                    case AF_INET6:
                    {
                        struct sockaddr_in6 *l_sin6_msk =
                            (struct sockaddr_in6 *)(void *)&(l_xrt->netmask);
                        uint8_t l_j = 0U;
                        for (l_j = 0U;
                             l_j < 16U;
                             l_j ++)
                        {
                            if (l_sin6_msk->sin6_addr.s6_addr[l_j] != 0U)
                            {
                                break;
                            }
                        }
                        if (l_j == 16U)
                        {
                            l_default_route = true;
                        }
                        break;
                    }
#endif /* NCM_IPv6 */
                    default:
                    {
                        NCM_LOG_ERROR(("UNKNOWN family route."));
                        break;
                    }
                }
                if (true == l_default_route)
                {
                    NCM_LOG_INFO(("The route is the default one."));

                    NCM_SERVER_XNET_XROUTE_TO_ROUTE(route, l_xrt);
                    l_status = NCM_STATUS_OK;
                    break;
                }
            }
        }
    }
    if (l_xnet_routes != NULL)
    {
        /* Free the list of routes */
        NCM_SERVER_FREE(l_xnet_routes);
        l_xnet_routes = NULL;
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_xnet_route_get_default_route_ex(
        NCM_Route_t * route)

{
    SYSTEM_STATUS l_status = NCM_STATUS_NO_EXIST;
    XNetRouteEntryEx *l_xnet_routes = NULL;
    XNetRouteEntryEx *l_xrt = l_xnet_routes;
    uint32_t l_nb_routes = 0U, l_i = 0U;
    bool l_default_route = false;
int val =0;
    NCM_LOG_FN_ENTRY("ncm_server_xnet_route_get_default_route");
    NCM_COMMON_ASSERT(route != NULL);


    NCM_COMMON_LOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);

    /* Get the entire running route list */
    while (xnet_route_get_table_entries_ex(l_xnet_routes,
                            l_nb_routes, &l_nb_routes, 0U) < 0)
    {
        if (errno != EOVERFLOW)
        {
#ifndef DIAG_RELEASE
            char *l_err_msg = NULL;
            l_err_msg = NCM_SERVER_ALLOC(NCM_STRERROR_R_BUFFER_SIZE);
            if (l_err_msg == NULL)
            {
                NCM_LOG_ERROR(("xnet_route_get_table_entries_ex(NULL, 0, &\"%lu\") "
                            "fails with error: %#x.",
                            l_nb_routes , l_err_msg, errno));
                NCM_LOG_ERROR(("Failed to allocate the error message string."));
            }
            else
            {
                memset(l_err_msg, 0, NCM_STRERROR_R_BUFFER_SIZE);
                (void)strerror_r(errno, l_err_msg, NCM_STRERROR_R_BUFFER_SIZE);
                NCM_LOG_ERROR(("xnet_route_get_table_entries_ex(NULL, 0, &\"%lu\") "
                            "fails with error: %s(%#x).",
                            l_nb_routes , l_err_msg, errno));
                NCM_SERVER_FREE(l_err_msg);
            }
#endif /* DIAG_RELEASE */
            l_nb_routes = 0U;
            l_status = NCM_STATUS_FAILURE;
            break;
        }
        if (l_xnet_routes != NULL)
        {
            NCM_SERVER_FREE(l_xnet_routes);
            l_xnet_routes = NULL;
        }
        l_xnet_routes = NCM_SERVER_ALLOC(l_nb_routes * sizeof(*l_xnet_routes));
        if (l_xnet_routes == NULL)
        {
            NCM_LOG_ERROR(("Failed to reallocate memory to get routes from the TCP/IP stack."));
            l_status = NCM_STATUS_FAILURE;
            l_nb_routes = 0U;
            break;
        }
        NCM_LOG_MEMORY_INFO(("Allocated %d xnet_routes (sizeof(XNetRouteEntry)=%u) at address %#x.",
                l_nb_routes,
                sizeof(XNetRouteEntry),
                l_xnet_routes));
        memset(l_xnet_routes, 0, (size_t)l_nb_routes * (size_t)sizeof(*l_xnet_routes));
    }

    NCM_COMMON_UNLOCK_MUTEX(&g_xnet_mutex, NCM_XNET_MUTEX_STR);

    NCM_LOG_INFO(("The TCP/IP stack has %lu route%s.",
                l_nb_routes, ((l_nb_routes>1U)?"s":"")));
    if ((l_xnet_routes != NULL) &&
        (l_nb_routes != 0U))
    {
        l_xrt = l_xnet_routes;
        for (l_i = 0U; l_i < l_nb_routes; l_i++, l_xrt++)
        {
            NCM_LOG_INFO(("Is the following route default:"));
            NCM_SERVER_ROUTE_DISPLAY_XNET_ROUTE(l_xrt, INFO);
            if ((l_xrt->flags & XNET_ROUTE_FLAG_NET) == XNET_ROUTE_FLAG_NET)
            {
                switch (l_xrt->destination.ss_family)
                {
                    case AF_INET:
                    {
                        struct sockaddr_in *l_sin_msk =
                            (struct sockaddr_in *)(void *)&(l_xrt->netmask);
                        if (l_sin_msk->sin_addr.s_addr == 0U)
                        {
                            l_default_route = true;
                        }
                        break;
                    }
#ifdef NCM_IPv6
                    case AF_INET6:
                    {
                        struct sockaddr_in6 *l_sin6_msk =
                            (struct sockaddr_in6 *)(void *)&(l_xrt->netmask);
                        uint8_t l_j = 0U;
                        for (l_j = 0U;
                             l_j < 16U;
                             l_j ++)
                        {
                            if (l_sin6_msk->sin6_addr.s6_addr[l_j] != 0U)
                            {
                                break;
                            }
                        }
                        if (l_j == 16U)
                        {
                            l_default_route = true;
                        }
                        break;
                    }
#endif /* NCM_IPv6 */
                    default:
                    {
                        NCM_LOG_ERROR(("UNKNOWN family route."));
                        break;
                    }
                }
                if (true == l_default_route)
                {
                    NCM_LOG_INFO(("The route is the default one."));

                    NCM_SERVER_XNET_XROUTE_TO_ROUTE(route, l_xrt);
                    route++;
                    l_status = NCM_STATUS_OK;
                    break;
                }
            }
        }
    }
    if (l_xnet_routes != NULL)
    {
        /* Free the list of routes */
        NCM_SERVER_FREE(l_xnet_routes);
        l_xnet_routes = NULL;
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

/***************************************************************************
 *          Public functions - Events
 ***************************************************************************/

SYSTEM_STATUS ncm_server_xnet_route_added_cb(
        XNetRouteEntryEvent   * routeEvent,
        SYSTEMUTIL_CTX_Context  ctx)
{
    SYSTEM_STATUS             l_status = NCM_STATUS_OK;
    XNetRouteEntryEx        * l_xnetRoute = NULL;
    ncm_server_conf_route_t * l_routeConf_p = NULL;
    ncm_server_conf_route_t   l_routeConf;
    NCM_RouteHandle_t         l_routeHandle = (NCM_RouteHandle_t)NCM_ROUTE_ILLEGAL_HANDLE;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_route_added_cb");
    NCM_COMMON_ASSERT( routeEvent != NULL );

    /* Retrieve the NETWORK_HELPER route entry. */
    l_xnetRoute = &routeEvent->routeEntry;

    NCM_LOG_INFO(("New route added:"));
    NCM_SERVER_ROUTE_DISPLAY_XNET_ROUTE(l_xnetRoute, INFO);

    if (ncm_server_xnet_route_filter_route(l_xnetRoute))
    {
        NCM_LOG_INFO(("The route is an automatic one managed by the kernel it-self. So, NCM shall ignore it."));
        goto Error;
    }

    /* Fill the NCM conf route entry from the xnet one. */
    memset(&l_routeConf, 0, sizeof(l_routeConf));
    l_routeConf.routeHandle = NCM_ROUTE_ILLEGAL_HANDLE;
    l_routeConf.addressingType = NCM_ADDRESSING_TYPE_AUTO_IP;

    NCM_SERVER_XNET_XROUTE_TO_ROUTE_SOURCE(&l_routeConf.route, &l_routeConf.routeSource, l_xnetRoute);

    /* Add the route to status if still not there. */
    l_routeConf_p = ncm_server_conf_route_search_by_value(
            *g_route_list_status,
            &l_routeConf.route);
    if (NULL == l_routeConf_p)
    {
        /* It is a route added by AutoIP. Update route status. */
        l_status = ncm_server_conf_route_add_route_to_list(
                g_route_list_status,
                &l_routeConf,
                &l_routeHandle,
                ctx);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to add the route to route status list: %#x.",
                    l_status));
            goto Error;
        }
    }
    else
    {
        /*
         * Update the route in cache to retrieve the interface and other information
         * automatically filled by kernel.
         */
        if (!NCM_COMMON_BITFIELD_HAS_BIT_SET(l_routeConf_p->route.flags, NCM_ROUTE_FLAG_INTERFACE) &&
             NCM_COMMON_BITFIELD_HAS_BIT_SET(l_routeConf.route.flags, NCM_ROUTE_FLAG_INTERFACE))
        {
            strncpy(l_routeConf_p->route.interface, l_routeConf.route.interface, sizeof(l_routeConf_p->route.interface));
            NCM_COMMON_BITFIELD_SET_BIT(l_routeConf_p->route.flags, NCM_ROUTE_FLAG_INTERFACE);
        }
        /* Update the source of the route only if the cache doesn't containt it. */
        if (0U == l_routeConf_p->routeSource.ss_family)
        {
            memcpy(&l_routeConf_p->routeSource, &l_routeConf.routeSource, sizeof(l_routeConf_p->routeSource));
        }
        NCM_LOG_INFO(("The following route conf may have been updated:"));
        NCM_SERVER_ROUTE_DISPLAY_CONF_ROUTE( l_routeConf_p , INFO );
    }

    ncm_server_main_route_added_cb(&l_routeConf.route);

Error:

    if ((!SYSTEM_STATUS_IS_OK(l_status)) &&
        (NCM_ROUTE_ILLEGAL_HANDLE != l_routeHandle))
    {
        SYSTEM_STATUS l_ret = NCM_STATUS_FAILURE;

        l_ret = ncm_server_conf_route_del_by_handle(
                        g_route_list_status,
                        l_routeHandle);
        if (!SYSTEM_STATUS_IS_OK(l_ret))
        {
            NCM_LOG_ERROR(("Failed to remove the route with the handle: %#x",
                        l_routeHandle));
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


#if MULTI_ROUTE
static SYSTEM_STATUS ncm_server_xnet_route_suppress_deleted_route(
        SYSTEMUTIL_DLIST_List_t * list,
        void                  * data,
        void                  * user_ctx,
        bool                  * break_now)
{
    SYSTEM_STATUS             l_status = NCM_STATUS_OK;
    ncm_server_conf_route_t * l_curr_route_status = data;
    NCM_Route_t             * l_deleted_route = user_ctx;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_route_suppress_deleted_route");

    /* Continue if it's not the route we are looking for. */
    if (0 != memcmp(&l_curr_route_status->route, l_deleted_route, sizeof(l_curr_route_status->route)))
    {
        goto Error;
    }


    /* If it is an autoconf or a "deleting" route, delete it. */
    if ((l_curr_route_status->isDeleting == true)
        && (0 == memcmp(l_deleted_route, &l_curr_route_status->route, sizeof(*l_deleted_route))))
    {
        /* If a route was deleting, we don't need to check another route presence. */
        /*if (l_curr_route_status->isDeleting == true)
        {
            *break_now = true;
        }*/

        l_status = ncm_server_conf_route_del_by_handle(
                g_route_list_status,
                l_curr_route_status->routeHandle);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to del the route from route status list: %#x.",
                    l_status));
            goto Error;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif


SYSTEM_STATUS ncm_server_xnet_route_deleted_cb(
        XNetRouteEntryEvent   * routeEvent)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_Route_t     l_route;
    XNetRouteEntryEx * l_xnetRoute = NULL;
    ncm_server_conf_route_t * l_route_status = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_xnet_route_deleted_cb");

    NCM_COMMON_ASSERT( routeEvent != NULL );

    /* Retrieve the NETWORK_HELPER route entry. */
    l_xnetRoute = &routeEvent->routeEntry;

    NCM_LOG_INFO(("Route deleted:"));
    NCM_SERVER_ROUTE_DISPLAY_XNET_ROUTE(l_xnetRoute, INFO);

    if (ncm_server_xnet_route_filter_route(l_xnetRoute))
    {
        NCM_LOG_INFO(("The route is an automatic one managed by the kernel it-self. So, NCM shall ignore it."));
        goto Error;
    }

    /* Fill the NCM route entry from the xnet one. */
    NCM_SERVER_XNET_XROUTE_TO_ROUTE( &l_route, l_xnetRoute );

    l_route_status = ncm_server_conf_route_search_by_value(
            *g_route_list_status,
            &l_route);
#if MULTI_ROUTE
    if (NULL == l_route_status)
    {
        NCM_LOG_WARN(("Deleted route was not in route status list:"));
        NCM_COMMON_DISPLAY_ROUTE((&l_route), WARN);
        goto Error;
    }
#else
    if (NULL != l_route_status)
    {
        NCM_LOG_WARN(("Deleted route was still in route status list (unexpected case):"));
        NCM_SERVER_ROUTE_DISPLAY_CONF_ROUTE( l_route_status, WARN);
    }
#endif

#if MULTI_ROUTE
    /* Process the route status list: suppress the "deleting" route, and the autoconf route if present. */
    l_status = ncm_server_util_list_foreach(
            g_route_list_status,
            ncm_server_xnet_route_suppress_deleted_route,
            &l_route);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to del the route from route status list: %#x.",
                l_status));
        goto Error;
    }
#endif

    ncm_server_main_route_deleted_cb(&l_route);

Error:

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

