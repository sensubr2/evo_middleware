/**
 ******************************************************************
 *
 * Copyright (c) NDS Limited 2010-2013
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

#include <errno.h>
#include <string.h>

#include <nds/xnet.h>

#include <ncm.h>
#include <ncm_types.h>

#include <ncm_network_config.h>
#include <ncm_config_file.h>
#include <ncm_server_util.h>
#include <ncm_server_route.h>
#include <ncm_server_apply.h>
#include <ncm_server_event.h>
#include <ncm_server_address.h>
#include <ncm_server_xnet_route.h>
#include <ncm_common.h>



/***************************************************************************
 *          Defines
 ***************************************************************************/

#define NCM_IPV4_MULTICAST_ROUTE_DESTINATION "224.0.0.0"
#define NCM_IPV4_MULTICAST_ROUTE_NETMASK     "240.0.0.0"


/***************************************************************************
 *          Structures
 ***************************************************************************/

typedef struct ncm_server_conf_route_compare_addressing_type_ctx {
    NCM_IF_AddressingType_t         addressingType;
    uint32_t                        filter;
} ncm_server_conf_route_compare_addressing_type_ctx_t;


/***************************************************************************
 *          Static variables
 ***************************************************************************/

static ncm_server_allocator_t s_ncm_server_route_allocator;

/*! @brief  Available address config handle. */
static NCM_RouteHandle_t s_route_available_hdle = 1U;


/***************************************************************************
 *          Macros
 ***************************************************************************/

/*! @brief  Macro retrieving a route config in a list from its handle. */
#define NCM_SERVER_CONF_ROUTE_GET_BY_HANDLE_GOTO_ERROR( l_route_conf, route_list, route_handle )  \
    do {                                                                            \
        l_route_conf = ncm_server_conf_route_search_by_handle(                      \
                route_list,                                                         \
                route_handle);                                                      \
        if (NULL == l_route_conf)                                                   \
        {                                                                           \
            NCM_LOG_ERROR(("Unable to find the route with handle %#x.",             \
                    route_handle));                                                 \
            l_status = NCM_STATUS_NO_EXIST;                                         \
            goto Error;                                                             \
        }                                                                           \
    } while (0)


/***************************************************************************
 *          Static functions prototypes
 ***************************************************************************/

static void ncm_server_route_mask_destination(
        const struct sockaddr_storage * address,
        const struct sockaddr_storage * netmask,
        struct sockaddr_storage *masked_address);


static SYSTEM_STATUS ncm_server_route_make_get_route_session(
        ncm_server_net_conf_session_t ** set_get_session,
        SYSTEMUTIL_DLIST_List_t route_list,
        uint32_t filter);


/***************************************************************************
 *          Static functions
 ***************************************************************************/

static uint32_t ncm_server_conf_route_addressing_type_to_filter(
        NCM_IF_AddressingType_t         addressingType)
{
    uint32_t    l_filter = 0U;

    switch (addressingType)
    {
        case NCM_ADDRESSING_TYPE_DHCP:
        {
            l_filter = NCM_FILTER_DHCP_ENTRIES;
            break;
        }
        case NCM_ADDRESSING_TYPE_STATIC:
        {
            l_filter = NCM_FILTER_STATIC_ENTRIES;
            break;
        }
        case NCM_ADDRESSING_TYPE_AUTO_IP:
        {
            l_filter = NCM_FILTER_AUTO_IP_ENTRIES;
            break;
        }
        case NCM_ADDRESSING_TYPE_PPP:
        {
            l_filter = NCM_FILTER_PPP_ENTRIES;
            break;
        }
        default:
        {
            NCM_COMMON_ASSERT(0);
            break;
        }
    }

    /* Remove this when the filter is improved. */
    l_filter |= (NCM_FILTER_IPV4_ENTRIES | NCM_FILTER_IPV6_ENTRIES);

    return l_filter;
}


/*! @brief  Allocate a route config and initialise it. */
static SYSTEM_STATUS ncm_server_conf_route_alloc_and_init(
        ncm_server_conf_route_t  ** route_conf)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_route_t * l_route_conf = *route_conf;

    NCM_LOG_FN_ENTRY(("ncm_server_conf_route_alloc_and_init"));

    l_status = ncm_server_alloc_element(
            &s_ncm_server_route_allocator,
            &l_route_conf);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to allocate the route config: %#x.",
                l_status));
        goto Error;
    }

    /* Fill the route config and allocate an handle. */
    memset(l_route_conf, 0, sizeof(*l_route_conf));
    l_route_conf->routeSource.ss_family = 0U;
    l_route_conf->routeHandle = s_route_available_hdle++;
    l_route_conf->isDeleting = false;

    /* Return the pointer. */
    *route_conf = l_route_conf;

    NCM_LOG_INFO(("Allocated route with handle %#x.", l_route_conf->routeHandle));
    NCM_LOG_MEMORY_INFO(("Allocated route config at address %#x.",
            l_route_conf));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Free a route config and erase the pointer. */
static void ncm_server_conf_route_free(
        ncm_server_conf_route_t  ** route_conf)
{
    ncm_server_conf_route_t * l_route_conf = *route_conf;

    NCM_LOG_FN_ENTRY(("ncm_server_conf_route_free"));

    NCM_LOG_INFO(("Freeing route with handle %#x.", l_route_conf->routeHandle));

    ncm_server_free_element(
            &s_ncm_server_route_allocator,
            route_conf);

    NCM_LOG_FN_EXIT(0U);
}


/*! @brief  Freeing function for Route list processing. */
static void ncm_server_conf_route_free_entry_func(
        SYSTEMUTIL_DLIST_List_t     list,
        SYSTEMUTIL_DLIST_ListNode_t node,
        void                      * context)
{
    ncm_server_conf_route_t * l_route_conf = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_route_free_entry_func");

    /* Get the stored pointer of the node */
    l_route_conf = (ncm_server_conf_route_t *)SYSTEMUTIL_DLIST_NodeGet(node);
    if (l_route_conf != NULL)
    {
        ncm_server_conf_route_free(&l_route_conf);
    }

    /* Erase the stored pointer from the node */
    (void)SYSTEMUTIL_DLIST_NodePut(node, NULL);

    /* To apply MISRA's rules */
    list = list;

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
    return;
}


/*! @brief  Process list function comparing the route destination. */
static int32_t ncm_server_conf_route_systemutil_compare_dest(
        const void *candidate,
        const void *key)
{
    int32_t l_ret = 0;
    NCM_LOG_FN_ENTRY(("ncm_server_conf_route_systemutil_compare_dest"));

    if ((candidate != NULL) &&
        (key != NULL))
    {
        ncm_server_conf_route_t * l_candidate = (ncm_server_conf_route_t *)candidate;
        NCM_Route_t *l_cddt = &l_candidate->route;
        struct sockaddr_storage *l_masked_ref_route_destination = (struct sockaddr_storage *)key;
        uint16_t l_low_flags = 0U;

        switch(l_masked_ref_route_destination->ss_family)
        {
            case AF_INET:
            {
                struct sockaddr_in *sin = (struct sockaddr_in *)(void *)key;

                l_low_flags = (uint16_t)sin->sin_port;
                /*
                 * Erase the flags (stored in the port field)
                 * to allow to compare
                 */
                sin->sin_port = 0U;
                break;
            }
#ifdef NCM_IPv6
            case AF_INET6:
            {
                struct sockaddr_in6 *sin6 = (struct sockaddr_in6 *)(void *)key;

                l_low_flags = (uint16_t)sin6->sin6_port;
                /*
                 * Erase the flags (stored in the port field)
                 * to allow to compare
                 */
                sin6->sin6_port = 0U;
                break;
            }
#endif /* NCM_IPv6 */
            default:
            {
                NCM_LOG_ERROR(("UNKNOWN family of the masked reference sockaddr: %#x.",
                         l_masked_ref_route_destination->ss_family));
                break;
            }
        }

        if (((l_low_flags & NCM_ROUTE_FLAG_NET) == NCM_ROUTE_FLAG_NET) &&
            ((l_cddt->flags & NCM_ROUTE_FLAG_NET) == NCM_ROUTE_FLAG_NET))
        {
            struct sockaddr_storage l_masked_cddt_route_destination;

                /* Already done in the ncm_server_route_mask_destination */
                /* memset(&l_masked_cddt_route_destination, 0, sizeof(l_masked_cddt_route_destination)); */
            ncm_server_route_mask_destination(&(l_cddt->destination),
                                   &(l_cddt->netmask),
                                   &l_masked_cddt_route_destination);
            l_ret = memcmp(&(l_masked_cddt_route_destination),
                           l_masked_ref_route_destination,
                           sizeof(*l_masked_ref_route_destination));
        }
        else if (((l_low_flags & NCM_ROUTE_FLAG_HOST) == NCM_ROUTE_FLAG_HOST) &&
                 ((l_cddt->flags & NCM_ROUTE_FLAG_HOST) == NCM_ROUTE_FLAG_HOST))
        {
            l_ret = memcmp(&(l_cddt->destination),
                           l_masked_ref_route_destination,
                           sizeof(*l_masked_ref_route_destination));
        }
        else
        {
            /* The flags are different so that route are different. */
            l_ret = -1;
        }

        switch(l_masked_ref_route_destination->ss_family)
        {
            case AF_INET:
            {
                struct sockaddr_in *sin = (struct sockaddr_in *)key;

                sin->sin_port = l_low_flags;
                break;
            }
#ifdef NCM_IPv6
            case AF_INET6:
            {
                struct sockaddr_in6 *sin6 = (struct sockaddr_in6 *)key;

                sin6->sin6_port = l_low_flags;
                break;
            }
#endif /* NCM_IPv6 */
            default:
            {
                NCM_LOG_ERROR(("UNKNOWN family of the masked reference sockaddr: %#x.",
                         l_masked_ref_route_destination->ss_family));
                /* In order to avoid to get this candidate */
                l_ret = -1;
                break;
            }
        }
    }
#ifndef DIAG_RELEASE
    else
    {
        if (candidate == NULL)
        {
            NCM_LOG_INFO(("\"candidate\" is NULL so that the comparation fails."));
        }
        if (key == NULL)
        {
            NCM_LOG_INFO(("\"key\" is NULL so that the comparation fails."));
        }
        /* In order to avoid to get this candidate */
        l_ret = -1;
    }
#endif /* DIAG_RELEASE */

    NCM_LOG_FN_EXIT(l_ret);
    return l_ret;
}


/*! @brief  Process list function comparing the route conf handle. */
static int32_t ncm_server_conf_route_systemutil_compare_handle(
        const void *candidate,
        const void *key)
{
    int32_t l_ret = -1;

    NCM_LOG_FN_ENTRY(("ncm_server_conf_route_systemutil_compare_handle"));

    if ((candidate != NULL) &&
        (key != NULL))
    {
        ncm_server_conf_route_t * l_candidate = (ncm_server_conf_route_t *)candidate;
        NCM_RouteHandle_t l_key = (NCM_RouteHandle_t)key;

        l_ret = ((l_candidate->routeHandle == l_key) ? 0 : -1);
    }
#ifndef DIAG_RELEASE
    else
    {
        if (candidate == NULL)
        {
            NCM_LOG_INFO(("\"candidate\" is NULL so that the comparison fails."));
        }
        if (key == NULL)
        {
            NCM_LOG_INFO(("\"key\" is NULL so that the comparison fails."));
        }
    }
#endif /* DIAG_RELEASE */

    NCM_LOG_FN_EXIT(l_ret);
    return l_ret;
}


/*! @brief  Process list function comparing the route destination. */
static int32_t ncm_server_conf_route_list_compare_dest_func(
        const ncm_server_conf_route_t * route_conf,
        const void                    * key)
{
    int32_t l_ret = 1;
    const ncm_server_conf_route_t * l_candidate = route_conf;
    const NCM_Route_t *l_cddt = &l_candidate->route;
    const struct sockaddr_storage *l_masked_ref_route_destination = (struct sockaddr_storage *)key;
    uint16_t l_low_flags = 0U;

    NCM_LOG_FN_ENTRY(("ncm_server_conf_route_list_compare_dest_func"));


    switch(l_masked_ref_route_destination->ss_family)
    {
        case AF_INET:
        {
            struct sockaddr_in *sin = (struct sockaddr_in *)(void *)key;

            l_low_flags = (uint16_t)sin->sin_port;
            /*
             * Erase the flags (stored in the port field)
             * to allow to compare
             */
            sin->sin_port = 0U;
            break;
        }
#ifdef NCM_IPv6
        case AF_INET6:
        {
            struct sockaddr_in6 *sin6 = (struct sockaddr_in6 *)(void *)key;

            l_low_flags = (uint16_t)sin6->sin6_port;
            /*
             * Erase the flags (stored in the port field)
             * to allow to compare
             */
            sin6->sin6_port = 0U;
            break;
        }
#endif /* NCM_IPv6 */
        default:
        {
            NCM_LOG_ERROR(("UNKNOWN family of the masked reference sockaddr: %#x.",
                     l_masked_ref_route_destination->ss_family));
            break;
        }
    }

    if (((l_low_flags & NCM_ROUTE_FLAG_NET) == NCM_ROUTE_FLAG_NET) &&
        ((l_cddt->flags & NCM_ROUTE_FLAG_NET) == NCM_ROUTE_FLAG_NET))
    {
        struct sockaddr_storage l_masked_cddt_route_destination;

            /* Already done in the ncm_server_route_mask_destination */
            /* memset(&l_masked_cddt_route_destination, 0, sizeof(l_masked_cddt_route_destination)); */
        ncm_server_route_mask_destination(&(l_cddt->destination),
                               &(l_cddt->netmask),
                               &l_masked_cddt_route_destination);
        l_ret = memcmp(&(l_masked_cddt_route_destination),
                       l_masked_ref_route_destination,
                       sizeof(*l_masked_ref_route_destination));
    }
    else if (((l_low_flags & NCM_ROUTE_FLAG_HOST) == NCM_ROUTE_FLAG_HOST) &&
             ((l_cddt->flags & NCM_ROUTE_FLAG_HOST) == NCM_ROUTE_FLAG_HOST))
    {
        l_ret = memcmp(&(l_cddt->destination),
                       l_masked_ref_route_destination,
                       sizeof(*l_masked_ref_route_destination));
    }
    else
    {
        /* The flags are different so that route are different. */
        l_ret = -1;
    }

    switch(l_masked_ref_route_destination->ss_family)
    {
        case AF_INET:
        {
            struct sockaddr_in *sin = (struct sockaddr_in *)key;

            sin->sin_port = l_low_flags;
            break;
        }
#ifdef NCM_IPv6
        case AF_INET6:
        {
            struct sockaddr_in6 *sin6 = (struct sockaddr_in6 *)key;

            sin6->sin6_port = l_low_flags;
            break;
        }
#endif /* NCM_IPv6 */
        default:
        {
            NCM_LOG_ERROR(("UNKNOWN family of the masked reference sockaddr: %#x.",
                     l_masked_ref_route_destination->ss_family));
            /* In order to avoid to get this candidate */
            l_ret = -1;
            break;
        }
    }

    NCM_LOG_FN_EXIT(l_ret);
    return l_ret;
}

/*! @brief  Search a route from its destination. */
static ncm_server_conf_route_t *ncm_server_conf_route_search_by_dest_filter(
        ncm_server_conf_route_list_t    route_list,
        const struct sockaddr_storage * destination,
        uint32_t                        filter)
{
    ncm_server_conf_route_t * l_route_conf = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_route_search_by_dest_filter");

    l_route_conf = ncm_server_conf_route_list_filter_find(
            route_list,
            ncm_server_conf_route_list_compare_dest_func,
            (const void *)destination,
            filter);

    NCM_LOG_FN_EXIT(l_route_conf);
    return l_route_conf;
}


/*! @brief  Search a route from its destination. */
static ncm_server_conf_route_t *ncm_server_conf_route_search_by_dest(
        ncm_server_conf_route_list_t    route_list,
        const struct sockaddr_storage * destination)
{
    ncm_server_conf_route_t * l_route_conf = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_route_search_by_dest");

    l_route_conf = ncm_server_util_list_find(
                route_list,
                (const void *)destination,
                ncm_server_conf_route_systemutil_compare_dest);

    NCM_LOG_FN_EXIT(l_route_conf);
    return l_route_conf;
}


static SYSTEM_STATUS ncm_server_route_check(
        const NCM_Route_t * route)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    sa_family_t l_family = route->destination.ss_family;
    DIAG_DECLARE_FUNCTION("ncm_server_route_check");

    NCM_COMMON_ASSERT(route != NULL);

    l_status = ncm_server_util_check_sockaddr_storage(
                            &(route->destination), true);
    if (SYSTEM_STATUS_IS_OK(l_status))
    {
        if ((route->flags & NCM_ROUTE_FLAG_NET) == NCM_ROUTE_FLAG_NET)
        {
            if (l_family == route->netmask.ss_family)
            {
                l_status = ncm_server_util_check_sockaddr_storage(
                            &(route->netmask), true);
            }
            else
            {
                NCM_LOG_ERROR(("The netmask and destination addresses have not the same family."));
                l_status = NCM_STATUS_INVALID_PARAMETER;
            }
        }
        else
        {
            /* TODO: Create the /32 of /128 netmask */
        }
    }
    if (SYSTEM_STATUS_IS_OK(l_status) &&
        ((route->flags & NCM_ROUTE_FLAG_GATEWAY) == NCM_ROUTE_FLAG_GATEWAY))
    {
        if (l_family == route->gateway.ss_family)
        {
            l_status = ncm_server_util_check_sockaddr_storage(
                            &(route->gateway), false);
        }
        else
        {
            NCM_LOG_ERROR(("The netmask and destination addresses have not the same family."));
            l_status = NCM_STATUS_INVALID_PARAMETER;
        }
    }
    return l_status;
}

static void ncm_server_route_mask_destination(
        const struct sockaddr_storage * address,
        const struct sockaddr_storage * netmask,
        struct sockaddr_storage       * masked_address)
{
    NCM_LOG_FN_ENTRY(("ncm_server_route_mask_destination"));

    memset(masked_address, 0, sizeof(*masked_address));
    switch(address->ss_family)
    {
        case AF_INET:
        {
            struct sockaddr_in *dest = (struct sockaddr_in *)(void *)address;
            struct sockaddr_in *mask = (struct sockaddr_in *)(void *)netmask;
            struct sockaddr_in *sin  = (struct sockaddr_in *)(void *)masked_address;

            sin->sin_family      = dest->sin_family;
            sin->sin_addr.s_addr = dest->sin_addr.s_addr &
                                        mask->sin_addr.s_addr;
            break;
        }
#ifdef NCM_IPv6
        case AF_INET6:
        {
            struct sockaddr_in6 *dest = (struct sockaddr_in6 *)(void *)address;
            struct sockaddr_in6 *mask = (struct sockaddr_in6 *)(void *)netmask;
            struct sockaddr_in6 *sin6 = (struct sockaddr_in6 *)(void *)masked_address;
            uint8_t ll_i = 0U;

            sin6->sin6_family = dest->sin6_family;
            for (ll_i = 0U; ll_i < sizeof(struct in6_addr); ll_i++)
            {
                sin6->sin6_addr.s6_addr[ll_i] = dest->sin6_addr.s6_addr[ll_i] &
                    mask->sin6_addr.s6_addr[ll_i];
            }
            break;
        }
#endif /* NCM_IPv6 */
        default:
        {
            NCM_LOG_ERROR(("UNKNOWN address family: %#x.",
                     address->ss_family));
            break;
        }
    }
    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
    return;
}


static SYSTEM_STATUS ncm_server_route_make_key_compare(
        const NCM_Route_t         * route,
        struct sockaddr_storage   * key)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ncm_server_route_make_key_compare");

    if ((route->flags & NCM_ROUTE_FLAG_NET)
            == NCM_ROUTE_FLAG_NET)
    {
        /* Build the key */
        /*
         * Already done in the ncm_server_route_mask_destination
         * memset(key, 0, sizeof(*key));
         */
        ncm_server_route_mask_destination(&(route->destination),
                &(route->netmask),
                key);
    }
    else if ((route->flags & NCM_ROUTE_FLAG_HOST)
            == NCM_ROUTE_FLAG_HOST)
    {
        memcpy(key, &(route->destination), sizeof(*key));
    }
    else
    {
        /* Impossible case */
        NCM_COMMON_ASSERT( false );
    }
    switch(key->ss_family)
    {
        case AF_INET:
        {
            struct sockaddr_in *sin =
                (struct sockaddr_in *)(void *)key;

            sin->sin_port =
                (uint16_t)(route->flags & (NCM_ROUTE_FLAG_NET|NCM_ROUTE_FLAG_HOST));
            break;
        }
#ifdef NCM_IPv6
        case AF_INET6:
        {
            struct sockaddr_in6 *sin6 =
                (struct sockaddr_in6 *)(void *)key;

            sin6->sin6_port =
                (uint16_t)(route->flags & (NCM_ROUTE_FLAG_NET|NCM_ROUTE_FLAG_HOST));
            break;
        }
#endif /* NCM_IPv6 */
        default:
        {
            NCM_LOG_ERROR(("UNKNOWN family of the route : %#x.",
                        key->ss_family));
            l_status = NCM_STATUS_FAILURE;
            break;
        }
    }
    return l_status;
}


static void ncm_server_route_systemutil_apply_change(
        SYSTEMUTIL_DLIST_List_t route_list,
        SYSTEMUTIL_DLIST_ListNode_t route_node,
        void *context)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;
    struct ncm_server_apply_list_context *l_ctx = context;

    NCM_LOG_FN_ENTRY(("ncm_server_route_systemutil_apply_change"));

    NCM_COMMON_ASSERT( route_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( route_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE );

    if ((context != NULL) &&
        SYSTEM_STATUS_IS_OK(l_ctx->status))
    {
        ncm_server_conf_route_t * l_route_conf =
            SYSTEMUTIL_DLIST_NodeGet(route_node);
        if (l_route_conf == NULL)
        {
            l_ctx->status = NCM_STATUS_FAILURE;
            NCM_LOG_INFO(("Failed to get the route from the node."));
        }
        else
        {
            struct sockaddr_storage l_masked_ref_destination;
            NCM_Route_t *l_route = &l_route_conf->route;

            l_ctx->status = ncm_server_route_make_key_compare(
                            l_route,
                            &l_masked_ref_destination);

            if (!SYSTEM_STATUS_IS_OK(l_ctx->status))
            {
                NCM_LOG_ERROR(("Failed with %#x when masking the comparaison key of the following route:",
                            l_ctx->status));
                NCM_COMMON_DISPLAY_ROUTE( l_route, ERROR );
            }
            else
            {
                bool l_is_route_to_add = false;
                ncm_server_conf_route_t * l_current_route_conf = NULL;

                /* Find the route in the conf CURRENT */
                l_current_route_conf = ncm_server_conf_route_search_by_dest(
                        l_ctx->template_list,
                        &l_masked_ref_destination);

                if (NULL != l_current_route_conf)
                {
                    NCM_Route_t *l_current_route = &l_current_route_conf->route;

                    /* A route already exist in the conf CURRENT. Is exactly the same ? */
                    if (memcmp(l_current_route,
                                l_route,
                                sizeof(*l_route)) != 0)
                    {
                        l_status = ncm_server_xnet_route_del(
                                l_current_route_conf,
                                l_ctx->ignore_error,
                                &l_is_route_to_add);
                        if (!SYSTEM_STATUS_IS_OK(l_status))
                        {
                            NCM_LOG_ERROR(("Failed to del the route: %#lx.", l_status));
                        }
                        l_ctx->status = l_status;


                        NCM_LOG_INFO(("Then, add the new route:"));
                        NCM_COMMON_DISPLAY_ROUTE(l_route, INFO);
                    }
                    else
                    {
                        NCM_LOG_INFO(("This route has not changed."));
                    }
                }
                else
                {
                    /*
                     * No route in the conf CURRENT so that
                     * we just have to add it
                     */
                    NCM_LOG_INFO(("Adding the new route:"));
                    NCM_COMMON_DISPLAY_ROUTE(l_route, INFO);

                    l_is_route_to_add = true;
                }

                if (l_is_route_to_add)
                {
                    l_status = ncm_server_xnet_route_add(
                            l_route_conf,
                            l_ctx->ignore_error,
                            *(l_ctx->ctx));
                    if (!SYSTEM_STATUS_IS_OK(l_status))
                    {
                        NCM_LOG_ERROR(("Failed to add the route: %#x.", l_status));
                    }
                    l_ctx->status = l_status;
                }
            }
        }
    }

    /* Make MISRA Happy */
    route_list = route_list;

    NCM_LOG_FN_EXIT(l_ctx->status);
    return;
}


#ifdef NCM_UNUSED /* Unused for now. */
static int32_t ncm_server_route_is_default_route_process_func(
        const void *route,
        const void *data)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret = -1;
    NCM_Route_t *l_route = (NCM_Route_t *)route;
    bool l_is_v6_asked = (bool)data;
    bool l_is_v6 = false, l_is_default = false;

    NCM_LOG_FN_ENTRY("ncm_server_route_is_default_route_process_func");

    if (NULL != l_route)
    {
        l_status = ncm_server_route_is_default_route_family(
                l_route,
                &l_is_default, &l_is_v6);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to check the default route: %#x.", l_status));
            goto Error;
        }
        l_ret = (l_is_default && (l_is_v6 == l_is_v6_asked)) ? 1 : 0;
    }
    else
    {
        NCM_LOG_ERROR(("l_route is NULL so that the comparison fails."));
    }

Error:
    NCM_LOG_FN_EXIT(l_ret);
    return l_ret;
}


static NCM_Route_t * ncm_server_route_search_default_route(
        ncm_route_list_t    route_list,
        bool                is_v6)
{
    NCM_Route_t       * l_route = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_route_search_default_route");

    l_route = ncm_server_util_list_find(
            route_list,
            (const void *)is_v6,
            ncm_server_route_is_default_route_process_func);

    NCM_LOG_FN_EXIT(l_route);
    return l_route;
}
#endif


static int32_t ncm_server_route_is_route_for_multicast_compare_func(
        const ncm_server_conf_route_t * route_conf,
        const void                    * key)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret = 0;
    bool l_is_v6_asked = (bool)key, l_is_v6 = false, l_is_for_multicast = false;

    NCM_LOG_FN_ENTRY("ncm_server_route_is_for_multicast_route_compare_func");

    if (route_conf != NULL)
    {
        l_status = ncm_server_route_is_for_multicast_family(
                &route_conf->route,
                &l_is_for_multicast, &l_is_v6);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to check the route for IPv4 multicast: %#x.", l_status));
            goto Error;
        }
        l_ret = (l_is_for_multicast && (l_is_v6 == l_is_v6_asked)) ? 0 : 1;
    }
    else
    {
        NCM_LOG_ERROR(("l_route_conf is NULL so that the comparison fails."));
        l_ret = -1;
    }

Error:
    NCM_LOG_FN_EXIT(l_ret);
    return l_ret;
}


static int32_t ncm_server_route_is_default_route_compare_func(
        const ncm_server_conf_route_t * route_conf,
        const void                    * key)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret = 0;
    bool l_is_v6_asked = (bool)key;
    bool l_is_v6 = false, l_is_default = false;

    NCM_LOG_FN_ENTRY("ncm_server_route_is_default_route_compare_func");

    if (route_conf != NULL)
    {
        l_status = ncm_server_route_is_default_route_family(
                &route_conf->route,
                &l_is_default, &l_is_v6);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to check the default route: %#x.", l_status));
            goto Error;
        }
        l_ret = (l_is_default && (l_is_v6 == l_is_v6_asked)) ? 0 : 1;
    }
    else
    {
        NCM_LOG_ERROR(("l_route_conf is NULL so that the comparison fails."));
        l_ret = -1;
    }

Error:
    NCM_LOG_FN_EXIT(l_ret);
    return l_ret;
}


static ncm_server_conf_route_t * ncm_server_conf_route_list_search_default_route(
        ncm_route_list_t    route_list,
        bool                is_v6)
{
    ncm_server_conf_route_t   * l_route_conf = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_route_list_search_default_route");


    l_route_conf = ncm_server_conf_route_list_find(
            route_list,
            ncm_server_route_is_default_route_compare_func,
            (const void*)is_v6);

    NCM_LOG_FN_EXIT(l_route_conf);
    return l_route_conf;
}


/***************************************************************************
 *          Public functions
 ***************************************************************************/

SYSTEM_STATUS ncm_server_route_allocator_create(
        MEMMAN_API_MemoryPoolHandle   * memory_pool,
        uint32_t                        max_instance)
{
    SYSTEM_STATUS       l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_route_allocator_create"));

    NCM_LOG_MEMORY_INFO(("sizeof(ncm_server_conf_route_t)=%u.", sizeof(ncm_server_conf_route_t)));
    NCM_LOG_MEMORY_INFO(("sizeof(XNetRouteEntryEx)=%u.", sizeof(XNetRouteEntryEx)));

    l_status = ncm_server_allocator_create(
            &s_ncm_server_route_allocator,
            memory_pool,
            max_instance,
            sizeof(ncm_server_conf_route_t),
            "ncm_server_conf_route_t");

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_route_allocator_destroy()
{
    SYSTEM_STATUS       l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_route_allocator_destroy"));

    l_status = ncm_server_allocator_destroy(
            &s_ncm_server_route_allocator);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


void ncm_server_route_systemutil_apply_deletion(
        SYSTEMUTIL_DLIST_List_t route_list,
        SYSTEMUTIL_DLIST_ListNode_t route_node,
        void *context)
{
    struct ncm_server_apply_list_context *l_ctx = (struct ncm_server_apply_list_context *)context;

    NCM_LOG_FN_ENTRY(("ncm_server_route_systemutil_apply_deletion"));

    if ((route_list != NULL) &&
        (route_node != NULL) &&
        (context != NULL) &&
        (SYSTEM_STATUS_IS_OK(l_ctx->status)))
    {
        ncm_server_conf_route_t * l_route_conf =
            SYSTEMUTIL_DLIST_NodeGet(route_node);
        if (l_route_conf == NULL)
        {
            l_ctx->status = NCM_STATUS_FAILURE;
            NCM_LOG_INFO(("Failed to get the route from the node."));
        }
        else
        {
            struct sockaddr_storage l_masked_ref_destination;
            NCM_Route_t *l_route = &l_route_conf->route;

            l_ctx->status = ncm_server_route_make_key_compare(
                            l_route,
                            &l_masked_ref_destination);

            if (SYSTEM_STATUS_IS_OK(l_ctx->status))
            {
                ncm_server_conf_route_t * l_current_route_conf = NULL;

                /* Find the route in the conf CURRENT */
                l_current_route_conf = ncm_server_conf_route_search_by_dest(
                        l_ctx->template_list,
                        &l_masked_ref_destination);

                if (NULL == l_current_route_conf)
                {
                    /*
                     * No route in the conf to apply so that
                     * we just have to delete it
                     */
                    SYSTEM_STATUS   l_status = NCM_STATUS_OK;
                    bool l_dummy;

                    l_status = ncm_server_xnet_route_del(
                            l_route_conf,
                            false,
                            &l_dummy);
                    if (!SYSTEM_STATUS_IS_OK(l_status))
                    {
                        NCM_LOG_ERROR(("Failed to del the route: %#lx.", l_status));
                    }
                    l_ctx->status = l_status;
                }
                else
                {
                    NCM_LOG_INFO(("The route still exists so don't remove it."));
                }
            }
            else
            {

                NCM_LOG_ERROR(("Failed with %#x when masking the comparaison key of the following route:",
                            l_ctx->status));
                NCM_COMMON_DISPLAY_ROUTE( l_route, ERROR );
            }
        }
    }

    /* Make MISRA Happy */
    route_list = route_list;

    NCM_LOG_FN_EXIT(l_ctx->status);
    return;
}


SYSTEM_STATUS ncm_server_route_add_in_conf(
        NCM_Route_t                 * route,
        SYSTEMUTIL_CTX_Context        ctx,
        SYSTEMUTIL_DLIST_List_t     * route_list,
        uint32_t                    * conf_state_flags)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_RouteHandle_t l_routeHandle = NCM_ROUTE_ILLEGAL_HANDLE;
    ncm_server_conf_route_t * l_route_conf = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_route_add_in_conf");

    NCM_COMMON_ASSERT(route != NULL);

#if 0
    l_status = ncm_server_conf_route_create_handle(
            route_list,
            route,
            &l_routeHandle,
            conf_state_flags,
            ctx);
#else
    l_status = ncm_server_conf_route_create_handle(
            route_list,
            &l_routeHandle,
            &l_route_conf,
            NCM_ADDRESSING_TYPE_STATIC,
            ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Error creating the route handle: %#x.", l_status));
        goto Error;
    }

    l_status = ncm_server_conf_route_set_route(
            *route_list,
            l_routeHandle,
            route,
            conf_state_flags);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Error setting the route: %#x.", l_status));
        goto Error;
    }
#endif

Error:
    if (!SYSTEM_STATUS_IS_OK(l_status)
        && (NCM_ROUTE_ILLEGAL_HANDLE != l_routeHandle))
    {
        (void)ncm_server_conf_route_del_by_handle(
               route_list,
               l_routeHandle);
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_route_del_in_conf(
        const NCM_Route_t           * route,
        SYSTEMUTIL_DLIST_List_t     * route_list,
        uint32_t                    * conf_state_flags)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    bool l_is_default_route;
    bool l_is_route_v6;
    struct sockaddr_storage l_masked_ref_destination;

    NCM_LOG_FN_ENTRY("ncm_server_route_del_in_conf");

    NCM_COMMON_ASSERT(route != NULL);
    NCM_COMMON_ASSERT(route_list != NULL);
    NCM_COMMON_ASSERT(conf_state_flags != NULL);


    l_status = ncm_server_route_check(route);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("The following route is invalid: %#x", l_status));
        NCM_COMMON_DISPLAY_ROUTE( route, ERROR );
        goto Error;
    }

    l_status = ncm_server_route_make_key_compare(
            route,
            &l_masked_ref_destination);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed with %#x when masking the comparaison key of the following route:",
                    l_status));
        NCM_COMMON_DISPLAY_ROUTE( route, ERROR );
        goto Error;
    }

    l_status = ncm_server_util_find_and_remove_from_list_ex(
            route_list,
            NULL,
            (const void*)&l_masked_ref_destination,
            ncm_server_conf_route_systemutil_compare_dest,
            ncm_server_conf_route_free_entry_func,
            true);

    if (NCM_STATUS_NO_EXIST == l_status)
    {
        NCM_LOG_WARN(("The following route has not been found in the configuration."));
        NCM_COMMON_DISPLAY_ROUTE( route, WARN );
        l_status = NCM_STATUS_OK;
        goto Error;
    }
    else if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Error when deleting the following route config: %#x.", l_status));
        NCM_COMMON_DISPLAY_ROUTE( route, ERROR );
        goto Error;
    }

    /* If the route was the default one, notify it. */
    l_is_default_route = ncm_server_route_is_default_route(route);
    l_is_route_v6 = ncm_server_route_is_v6(route);
    if (l_is_default_route)
    {
        if (!l_is_route_v6)
        {
            NCM_LOG_INFO(("Unsetting NCM_SERVER_DEFAULT_ROUTE_STATIC flags before: %x",*conf_state_flags));
            NCM_COMMON_BITFIELD_UNSET_BIT((*conf_state_flags), NCM_SERVER_DEFAULT_ROUTE_STATIC);
        }
        else
        {
            NCM_LOG_INFO(("Unsetting NCM_SERVER_DEFAULT_ROUTE_STATIC_V6 flags before: %x",*conf_state_flags));
            NCM_COMMON_BITFIELD_UNSET_BIT((*conf_state_flags), NCM_SERVER_DEFAULT_ROUTE_STATIC_V6);
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_route_get_entry(
        ncm_server_net_conf_session_t **set_get_session,
        uint32_t route_index,
        NCM_Route_t * route)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_network_conf_route_get_entry");

    NCM_COMMON_ASSERT(route != NULL);
    NCM_COMMON_ASSERT(set_get_session != NULL);

    if (((*set_get_session) == NULL) ||
        ((*set_get_session)->type != (uint32_t)ROUTES_GET_ENTRY))
    {
        NCM_LOG_ERROR(("Invalid session. Maybe an order message."));
        l_status = NCM_STATUS_FAILURE;
    }
    else
    {
        ncm_server_conf_route_t * l_route_conf = NULL;
        SYSTEMUTIL_DLIST_List_t l_list =
            (*set_get_session)->data.list;
        if (route_index > (*set_get_session)->max_number)
        {
            NCM_LOG_ERROR(("Invalid route index %lu.", route_index));
            l_status = NCM_STATUS_INVALID_PARAMETER;
        }
        else if (route_index == ((*set_get_session)->max_number - 1U))
        {
            SYSTEMUTIL_DLIST_ListNode_t l_node =
                SYSTEMUTIL_DLIST_Last(l_list);
            l_route_conf = SYSTEMUTIL_DLIST_NodeGet(l_node);
            if(l_route_conf == NULL)
            {
                NCM_LOG_ERROR(("The data of the route node is empty!"));
                l_status = NCM_STATUS_FAILURE;
            }
            else
            {
                memcpy(route,
                        &l_route_conf->route,
                        sizeof(*route));
            }
            ncm_server_net_conf_free_get_set_session(*set_get_session);
            (*set_get_session) = NULL;
        }
        else
        {
            SYSTEMUTIL_DLIST_ListNode_t l_node =
                SYSTEMUTIL_DLIST_First(l_list);
            uint32_t l_i = 0U;

            for(l_i = 0U; l_i < route_index; l_i++)
            {
                l_node = SYSTEMUTIL_DLIST_Next(l_list, l_node);
            }
            l_route_conf = SYSTEMUTIL_DLIST_NodeGet(l_node);
            if(l_route_conf == NULL)
            {
                NCM_LOG_ERROR(("The data of the route node is empty!"));
                l_status = NCM_STATUS_FAILURE;
            }
            else
            {
                memcpy(route,
                        &l_route_conf->route,
                        sizeof(*route));
            }
        }
    }
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        if ((*set_get_session) != NULL)
        {
            ncm_server_net_conf_free_get_set_session(*set_get_session);
            (*set_get_session) = NULL;
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_route_make_get_route_session(
        ncm_server_net_conf_session_t ** set_get_session,
        SYSTEMUTIL_DLIST_List_t route_list,
        uint32_t filter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_route_make_get_route_session");

    NCM_COMMON_ASSERT(set_get_session != NULL);

    /* SMA: TODO: Filter are not yet requested (No IPv6 on project) */
    if ((*set_get_session) != NULL)
    {
        /* Whatever the previous Set/Get session are,
         * the order of message is wrong so that we need
         * to free the previous one to get a new one.
         */
        ncm_server_net_conf_free_get_set_session(*set_get_session);
        (*set_get_session) = NULL;
    }
    (*set_get_session) = NCM_SERVER_ALLOC(sizeof(*(*set_get_session)));
    if ((*set_get_session) == NULL)
    {
        NCM_LOG_ERROR(("Failed to alloc memory for keeping route list to get."));
        l_status = NCM_STATUS_FAILURE;
    }
    else
    {
        NCM_LOG_MEMORY_INFO(("Allocated Set/Get session (sizeof(ncm_server_net_conf_session_t)=%u) at address %#x.",
                sizeof(ncm_server_net_conf_session_t),
                (*set_get_session)));
        memset((*set_get_session),
                0,
                sizeof(*(*set_get_session)));
        (*set_get_session)->type = (uint32_t)ROUTES_GET_ENTRY;
        (*set_get_session)->data.list = route_list;
        if (route_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
        {
            l_status = SYSTEMUTIL_DLIST_Count(route_list,
                    (SYSTEMUTIL_DLIST_Count_t *)
                    &((*set_get_session)->max_number));
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to get number of routes in list."));
                ncm_server_net_conf_free_get_set_session(*set_get_session);
                *set_get_session = NULL;
                l_status = NCM_STATUS_FAILURE;
            }
            else
            {
                l_status = NCM_STATUS_OK;
            }
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_route_get_nb_entries(
        SYSTEMUTIL_DLIST_List_t route_list,
        uint32_t filter,
        uint32_t * nb_routes,
        ncm_server_net_conf_session_t **set_get_session)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_network_conf_route_get_nb_entries");

    NCM_COMMON_ASSERT(nb_routes != NULL);
    NCM_COMMON_ASSERT(set_get_session != NULL);

    if ((filter & (uint32_t)(~((uint32_t)NCM_FILTER_IPV4_ENTRIES|(uint32_t)NCM_FILTER_IPV6_ENTRIES))) != 0U)
    {
        NCM_LOG_ERROR(("Invalid filter: %#lx", filter));
        l_status = NCM_STATUS_INVALID_PARAMETER;
    }
    else
    {
        *nb_routes = 0U;

        l_status = ncm_server_route_make_get_route_session(
                        set_get_session,
                        route_list,
                        filter);
        if (SYSTEM_STATUS_IS_OK(l_status))
        {
            *nb_routes = (*set_get_session)->max_number;
        }
        else
        {
            NCM_LOG_ERROR(("Failed to make the route list."));
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*!
 * @brief
 *  Get the list of the set route in the stack.
 *  Then create and fill in all field of the given list pointed by @p route_list.
 *
 * @param[in] route_list Pointer to the SYSTEMUTIL list.
 * @param[in] state_flags Pointer to the conf state flags to update.
 *                          If don't want to, pass NULL.
 * @param[in] ctx SYTEMUTIL context.
 *
 * @return
 *  NCM_STATUS_OK, NCM_STATUS_FAILURE
 */
SYSTEM_STATUS ncm_server_route_get_running_route_list(
        SYSTEMUTIL_DLIST_List_t *route_list,
        uint32_t                *state_flags,
        SYSTEMUTIL_CTX_Context  ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_route_get_running_route_list");

    NCM_COMMON_ASSERT(route_list);


    l_status = ncm_server_xnet_route_list_refresh_from_kernel(
            g_route_list_status,
            state_flags,
            ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to refresh the route list status: %#x.",
                l_status));
        goto Error;
    }

    l_status = ncm_server_conf_route_copy_list_filter(
            *g_route_list_status,
            route_list,
            (NCM_FILTER_IPV4_ENTRIES | NCM_FILTER_IPV6_ENTRIES | NCM_FILTER_STATIC_ENTRIES),
            ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to copy static routes list: %#x.",
                l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_route_add_missing_routes(
        const SYSTEMUTIL_DLIST_List_t *route_list,
        SYSTEMUTIL_CTX_Context          ctx,
        bool                            ignore_error,
        const ncm_server_main_t       * main_thr)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK, l_ret = NCM_STATUS_FAILURE;
    bool          l_bool = false;
    struct ncm_server_apply_list_context l_ctx;
    SYSTEMUTIL_DLIST_List_t l_running_route_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

    NCM_LOG_FN_ENTRY("ncm_server_route_add_missing_routes");

    /* Get the currently added static routes. */
    l_status = ncm_server_conf_route_copy_list_filter(
            *g_route_list_status,
            &l_running_route_list,
            (NCM_FILTER_IPV4_ENTRIES | NCM_FILTER_IPV6_ENTRIES | NCM_FILTER_STATIC_ENTRIES),
            ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to copy static routes list: %#x.",
                l_status));
        goto Error;
    }

    l_status = SYSTEMUTIL_DLIST_IsEmpty(
                        *route_list,
                        &l_bool);
    if ((l_bool != true) &&
        (l_status == SYSTEMUTIL_STATUS_OK))
    {
        memset(&l_ctx, 0, sizeof(l_ctx));
        l_ctx.template_list = l_running_route_list;
        l_ctx.status_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
        l_ctx.reference_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
        l_ctx.ignore_error = ignore_error;
        l_ctx.status = NCM_STATUS_OK;
        l_ctx.main_thr = main_thr;
        l_ctx.ctx = &ctx;
        l_status = SYSTEMUTIL_DLIST_Process(
                            *route_list,
                            &l_ctx,
                            ncm_server_route_systemutil_apply_change);
        if (!SYSTEM_STATUS_IS_OK(l_status) ||
            !SYSTEM_STATUS_IS_OK(l_ctx.status))
        {
            NCM_LOG_ERROR(("Failed to try to add the missing routes."));
            l_status = NCM_STATUS_FAILURE;
        }
        else
        {
            NCM_LOG_INFO(("Adding the missing routes has been successfully."));
            l_status = NCM_STATUS_OK;
        }
    }
    else if (l_status == SYSTEMUTIL_STATUS_NULL_POINTER)
    {
        /* No list so that no route to check */
        l_status = NCM_STATUS_OK;
    }
    else
    {
        /* Fail to know whether the list is empty or not. */
    }
    /* Now, free the route list. */
    l_ret = ncm_server_route_free_list(&l_running_route_list);
    if (!SYSTEM_STATUS_IS_OK(l_ret))
    {
        NCM_LOG_ERROR(("Failed to free the temporary list of the running routes: %#lx.",
                    l_ret));
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_route_free_list(
        SYSTEMUTIL_DLIST_List_t     * list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_route_free_list");

    l_status = ncm_server_util_free_and_destroy_list(
            list,
            NULL,
            ncm_server_conf_route_free_entry_func);

    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to free the list of the routes: %#lx.",
                    l_status));
        goto Error;
    }

    NCM_LOG_INFO(("The list of the routes has been successfully freed."));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_route_copy_lists(
        SYSTEMUTIL_CTX_Context            ctx,
        const SYSTEMUTIL_DLIST_List_t     src_list,
        SYSTEMUTIL_DLIST_List_t         * dst_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_route_copy_lists");

    l_status = ncm_server_util_copy_lists(
                ctx,
                src_list,
                dst_list,
                sizeof(ncm_server_conf_route_t),
                s_ncm_server_route_allocator.allocator);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Context for the route copying. */
typedef struct {
    ncm_server_conf_address_list_t    * dest_list;
    uint32_t                            filter;
    SYSTEMUTIL_CTX_Context              ctx;
} ncm_server_conf_route_copy_list_filter_ctx_t;


/*! @brief  Processing list function for the route copying. */
static SYSTEM_STATUS ncm_server_conf_route_copy_list_filter_process(
        SYSTEMUTIL_DLIST_List_t list,
        void                  * data,
        void                  * user_ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    ncm_server_conf_route_copy_list_filter_ctx_t * l_copy_ctx =
            (ncm_server_conf_route_copy_list_filter_ctx_t *)user_ctx;
    ncm_server_conf_route_list_t * l_dest_list = l_copy_ctx->dest_list;
    SYSTEMUTIL_CTX_Context      l_ctx = l_copy_ctx->ctx;
    uint32_t                    l_filter = l_copy_ctx->filter;
    ncm_server_conf_route_t   * l_route = (ncm_server_conf_route_t *)data;
    ncm_server_conf_route_t   * l_dummy = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_route_copy_list_filter_process");

    if (ncm_server_route_match_filter(l_route, l_filter))
    {
        l_status = ncm_server_conf_route_copy_to_list(
                l_dest_list,
                l_route,
                &l_dummy,
                l_ctx);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to copy route to the route list: %#x.", l_status));
            goto Error;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_route_copy_list_filter(
        ncm_server_conf_route_list_t    src_route_list,
        ncm_server_conf_route_list_t  * dest_route_list,
        uint32_t                        filter,
        SYSTEMUTIL_CTX_Context          ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_route_copy_list_filter_ctx_t  l_copy_ctx;

    NCM_LOG_FN_ENTRY("ncm_server_conf_route_copy_list_filter");

    l_copy_ctx.dest_list = dest_route_list;
    l_copy_ctx.filter = filter;
    l_copy_ctx.ctx = ctx;


    l_status = ncm_server_util_list_process(
            src_route_list,
            ncm_server_conf_route_copy_list_filter_process,
            &l_copy_ctx);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


typedef struct
{
    uint32_t                            filter;
    void                              * user_ctx;
    ncm_server_util_list_process_func_t user_func;
} ncm_server_conf_route_list_filter_process_ctx_t;

/*! @brief  Processing list function for the routes. */
static SYSTEM_STATUS ncm_server_conf_route_list_filter_process_func(
        SYSTEMUTIL_DLIST_List_t list,
        void                  * data,
        void                  * user_ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    ncm_server_conf_route_list_t l_route_list = (ncm_server_conf_route_list_t)list;
    ncm_server_conf_route_t   * l_route = (ncm_server_conf_route_t *)data;
    ncm_server_conf_route_list_filter_process_ctx_t * l_process_ctx =
            (ncm_server_conf_route_list_filter_process_ctx_t *)user_ctx;
    uint32_t                    l_filter = l_process_ctx->filter;

    NCM_LOG_FN_ENTRY("ncm_server_conf_route_list_filter_process_func");

    if (ncm_server_route_match_filter(l_route, l_filter))
    {
        l_status = l_process_ctx->user_func(
                l_route_list,
                l_route,
                l_process_ctx->user_ctx);
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_route_list_filter_process(
        ncm_server_conf_route_list_t        route_list,
        ncm_server_util_list_process_func_t func,
        void                              * user_ctx,
        uint32_t                            filter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_route_list_filter_process_ctx_t  l_process_ctx;

    NCM_LOG_FN_ENTRY("ncm_server_conf_route_list_filter_process");

    l_process_ctx.filter = filter;
    l_process_ctx.user_ctx = user_ctx;
    l_process_ctx.user_func = func;

    l_status = ncm_server_util_list_process(
            route_list,
            ncm_server_conf_route_list_filter_process_func,
            &l_process_ctx);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_conf_route_list_filter_count_process_func_t (
        SYSTEMUTIL_DLIST_List_t list,
        void                  * data,
        void                  * user_ctx)
{
    uint32_t * l_count = (uint32_t *)data;
    (*l_count)++;

    return NCM_STATUS_OK;
}

SYSTEM_STATUS ncm_server_conf_route_list_filter_count(
        ncm_server_conf_route_list_t        route_list,
        uint32_t                          * count,
        uint32_t                            filter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_route_list_filter_count");
    NCM_COMMON_ASSERT(NULL != count);

    (*count) = 0U;
    l_status = ncm_server_conf_route_list_filter_process(
            route_list,
            ncm_server_conf_route_list_filter_count_process_func_t,
            count,
            filter);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


typedef struct
{
    const NCM_Route_t                 * route;
    uint32_t                            count;
} ncm_server_conf_route_list_count_by_value_ctx_t;

static SYSTEM_STATUS ncm_server_conf_route_list_count_by_value_process_func_t (
        SYSTEMUTIL_DLIST_List_t list,
        void                  * data,
        void                  * user_ctx)
{
    ncm_server_conf_route_t   * l_route_conf = (ncm_server_conf_route_t *)data;
    ncm_server_conf_route_list_count_by_value_ctx_t * l_count_ctx = user_ctx;

    if (0 == memcmp(&l_route_conf->route, l_count_ctx->route, sizeof(l_route_conf->route)))
    {
        l_count_ctx->count++;
    }

    return NCM_STATUS_OK;
}

SYSTEM_STATUS ncm_server_conf_route_list_count_by_value(
        ncm_server_conf_route_list_t        route_list,
        const NCM_Route_t                 * route,
        uint32_t                          * count)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_route_list_count_by_value_ctx_t l_count_ctx;

    NCM_LOG_FN_ENTRY("ncm_server_conf_route_list_count_by_value");
    NCM_COMMON_ASSERT(NULL != route);
    NCM_COMMON_ASSERT(NULL != count);

    l_count_ctx.count = *count; /* Keep previous value. */
    l_count_ctx.route = route;

    l_status = ncm_server_conf_route_list_filter_process(
            route_list,
            ncm_server_conf_route_list_count_by_value_process_func_t,
            &l_count_ctx,
            NCM_FILTER_ALL_ENTRIES);

    *count = l_count_ctx.count;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_route_list_count_by_value_addressing_type(
        ncm_server_conf_route_list_t        route_list,
        const NCM_Route_t                 * route,
        NCM_IF_AddressingType_t             addressingType,
        uint32_t                          * count)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_route_list_count_by_value_ctx_t l_count_ctx;
    uint32_t l_filter = 0U;

    NCM_LOG_FN_ENTRY("ncm_server_conf_route_list_count_by_value_addressing_type");
    NCM_COMMON_ASSERT(NULL != route);
    NCM_COMMON_ASSERT(NULL != count);

    l_count_ctx.count = *count; /* Keep previous value. */
    l_count_ctx.route = route;

    l_filter = ncm_server_conf_route_addressing_type_to_filter(addressingType);

    l_status = ncm_server_conf_route_list_filter_process(
            route_list,
            ncm_server_conf_route_list_count_by_value_process_func_t,
            &l_count_ctx,
            l_filter);

    *count = l_count_ctx.count;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


typedef struct
{
    uint32_t                            filter;
    void                              * user_ctx;
    ncm_server_util_list_foreach_func_t user_func;
} ncm_server_conf_route_list_filter_foreach_ctx_t;

/*! @brief  Processing list function for the routes. */
static SYSTEM_STATUS ncm_server_conf_route_list_filter_foreach_func(
        SYSTEMUTIL_DLIST_List_t   * list,
        void                      * data,
        void                      * user_ctx,
        bool                      * break_now)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    ncm_server_conf_route_list_t * l_route_list = (ncm_server_conf_route_list_t *)list;
    ncm_server_conf_route_t   * l_route = (ncm_server_conf_route_t *)data;
    ncm_server_conf_route_list_filter_foreach_ctx_t * l_foreach_ctx =
            (ncm_server_conf_route_list_filter_foreach_ctx_t *)user_ctx;
    uint32_t                    l_filter = l_foreach_ctx->filter;

    NCM_LOG_FN_ENTRY("ncm_server_conf_route_list_filter_foreach_func");

    if (ncm_server_route_match_filter(l_route, l_filter))
    {
        l_status = l_foreach_ctx->user_func(
                l_route_list,
                l_route,
                l_foreach_ctx->user_ctx,
                break_now);
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_conf_route_list_filter_foreach(
        ncm_server_conf_route_list_t      * route_list,
        ncm_server_util_list_foreach_func_t func,
        void                              * user_ctx,
        uint32_t                            filter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_route_list_filter_foreach_ctx_t  l_foreach_ctx;

    NCM_LOG_FN_ENTRY("ncm_server_conf_route_list_filter_foreach");

    l_foreach_ctx.filter = filter;
    l_foreach_ctx.user_ctx = user_ctx;
    l_foreach_ctx.user_func = func;

    l_status = ncm_server_util_list_foreach(
            route_list,
            ncm_server_conf_route_list_filter_foreach_func,
            &l_foreach_ctx);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


#ifdef NCM_UNUSED /* Unused for now. */
/*!
 * @brief
 *  Get the default LAN interface based on the default route.
 *
 * @param[in]  route_list   Route list where the default interface will be searched.
 * @param[out] ifname       Pointer to return the address.
 *
 * @return
 *  NCM_STATUS_OK, NCM_STATUS_NO_EXIST
 */
SYSTEM_STATUS ncm_server_route_get_default_interface_name(
        ncm_route_list_t    route_list,
        NCM_IF_Name_t       ifname)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_route_t * l_default_route = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_route_get_default_interface_name");


    /* Retrieve the default route in the list. */
    l_default_route = ncm_server_route_search_default_route(
            route_list, false);
    if (NULL == l_default_route)
    {
        NCM_LOG_INFO(("No default route found."));
        l_status = NCM_STATUS_NO_EXIST;
        goto Error;
    }

    memcpy(ifname, l_default_route->route.interface, sizeof(NCM_IF_Name_t));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif


/*!
 * @brief
 *  Get the gateway of the default route
 *
 * @param[out] gateway Pointer to the struct sockaddr_storage which contains the gateway address.
 *
 * @return
 *  NCM_STATUS_OK, NCM_STATUS_FAILURE, NCM_STATUS_NO_EXIST, NCM_STATUS_NO_INTERFACE
 */
SYSTEM_STATUS ncm_server_route_get_default_gateway_from_kernel(
        struct sockaddr_storage  * gateway,
        NCM_IF_Name_t interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_Route_t l_route;

    NCM_LOG_FN_ENTRY("ncm_server_route_get_default_gateway_from_kernel");


    l_status = ncm_server_xnet_route_get_default_route(&l_route);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get the default route from kernel: %#lx",
                l_status));
        goto Error;
    }

    if (NULL != gateway)
    {
        if (NCM_COMMON_BITFIELD_HAS_BIT_SET(l_route.flags, NCM_ROUTE_FLAG_GATEWAY))
        {
            memcpy(gateway, &(l_route.gateway), sizeof(*gateway));
        }
        else
        {
            memset(gateway, 0U, sizeof(*gateway));
            NCM_LOG_ERROR(("Missing gateway in the default route:"));
            NCM_COMMON_DISPLAY_ROUTE( &l_route, ERROR);
            l_status = NCM_STATUS_NO_EXIST;
            goto Error;
        }
    }
    if (NULL != interface)
    {
        if (NCM_COMMON_BITFIELD_HAS_BIT_SET(l_route.flags, NCM_ROUTE_FLAG_INTERFACE))
        {
            NCM_LOG_INFO(("Default LAN interface: \"%s\"", l_route.interface));

            strncpy(interface, l_route.interface, sizeof(NCM_IF_Name_t));
        }
        else
        {
            memset(interface, 0, sizeof(NCM_IF_Name_t));
            NCM_LOG_ERROR(("Missing interface in the default route:"));
            NCM_COMMON_DISPLAY_ROUTE( &l_route, ERROR);
            l_status = NCM_STATUS_NO_INTERFACE;
            goto Error;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_route_add_for_IPv4_multicast_in_kernel(
        const NCM_IF_Name_t             interfaceName,
        const struct sockaddr_storage * sourceAddress,
        const struct sockaddr_storage * gateway,
        NCM_IF_AddressingType_t         addressingType)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_route_t * l_route_conf = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_route_add_for_IPv4_multicast_in_kernel");

    l_status = ncm_server_conf_route_alloc_and_init(&l_route_conf);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to allocate the route for IPv4 multicast: %#x.", l_status));
        goto Error;
    }
    if (NULL != sourceAddress)
    {
        /* Filling the l_route_conf structure */
        memcpy(&l_route_conf->routeSource, sourceAddress, sizeof(struct sockaddr_storage));
    }

    l_route_conf->addressingType = addressingType;

    /* Filling the l_route_conf->route structure */
    l_route_conf->route.flags = (NCM_IF_Flags_t)(NCM_ROUTE_FLAG_NET|NCM_ROUTE_FLAG_INTERFACE);
    l_status = ncm_common_inet_pton(
                AF_INET,
                NCM_IPV4_MULTICAST_ROUTE_DESTINATION,
                &(l_route_conf->route.destination));
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to fill the destination \"%s\" of the route for IPv4 multicast: %#x",
                    NCM_IPV4_MULTICAST_ROUTE_DESTINATION,
                    l_status));
        goto Error;
    }
    l_status = ncm_common_inet_pton(
                AF_INET,
                NCM_IPV4_MULTICAST_ROUTE_NETMASK,
                &(l_route_conf->route.netmask));
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to fill the destination \"%s\" of the route for IPv4 multicast: %#x",
                    NCM_IPV4_MULTICAST_ROUTE_NETMASK,
                    l_status));
        goto Error;
    }
#if 0
    /* SMA: Don't use, for compatibility with ncm_server_route_add_default_gateway_in_kernel(). */
    if (NULL != gateway)
    {
        memcpy(&(l_route_conf->route.gateway), gateway, sizeof(struct sockaddr_storage));
        NCM_COMMON_BITFIELD_SET_BIT(l_route_conf->route.flags, NCM_ROUTE_FLAG_GATEWAY);
    }
#endif
    (void)strncpy(l_route_conf->route.interface, interfaceName, sizeof(NCM_IF_Name_t));

    l_status = ncm_server_xnet_route_add(
            l_route_conf,
            false,
            ncm_server_main_get_context());
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to add the route for IPv4 multicast: %#x.", l_status));
        goto Error;
    }


Error:
    /* Route conf will be copied in status list: we can delete this one. */
    if (NULL != l_route_conf)
    {
        ncm_server_conf_route_free(&l_route_conf);
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_route_add_default_gateway_in_kernel(
        const NCM_IF_Name_t             interfaceName,
        const struct sockaddr_storage * sourceAddress,
        const struct sockaddr_storage * gateway,
        NCM_IF_AddressingType_t         addressingType)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_route_t * l_route_conf = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_route_add_default_gateway_in_kernel");

    l_status = ncm_server_conf_route_alloc_and_init(&l_route_conf);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to allocate the route: %#x.", l_status));
        goto Error;
    }
    /* Filling the l_route_conf structure */
    memcpy(&l_route_conf->routeSource, sourceAddress, sizeof(struct sockaddr_storage));

    l_route_conf->addressingType = addressingType;

    /* Filling the l_route_conf->route structure */
    l_route_conf->route.flags = (NCM_IF_Flags_t)(NCM_ROUTE_FLAG_NET|NCM_ROUTE_FLAG_GATEWAY|NCM_ROUTE_FLAG_INTERFACE);
    l_route_conf->route.destination.ss_family = gateway->ss_family;
    l_route_conf->route.netmask.ss_family = gateway->ss_family;
    memcpy(&(l_route_conf->route.gateway), gateway, sizeof(struct sockaddr_storage));
    (void)strncpy(l_route_conf->route.interface, interfaceName, sizeof(NCM_IF_Name_t));

    l_status = ncm_server_xnet_route_add(
            l_route_conf,
            false,
            ncm_server_main_get_context());
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to add the default route: %#x.", l_status));
        goto Error;
    }


Error:
    /* Route conf will be copied in status list: we can delete this one. */
    if (NULL != l_route_conf)
    {
        ncm_server_conf_route_free(&l_route_conf);
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

/*! @brief  Deprecated, use @ref ncm_server_route_is_default_route_family. */
bool ncm_server_route_is_default_route(
        const NCM_Route_t * route)
{
    bool l_is_default_route = false;
    DIAG_DECLARE_FUNCTION("ncm_server_route_is_default_route");

    if ((route->flags & NCM_ROUTE_FLAG_NET) !=
            NCM_ROUTE_FLAG_NET)
    {
        NCM_LOG_INFO(("The route is not for a network."));
    }
    else
    {
        switch (route->destination.ss_family)
        {
            case AF_INET:
            {
                struct sockaddr_in *sin_msk =
                    (struct sockaddr_in *)(void *)&(route->netmask);
                if (sin_msk->sin_addr.s_addr == 0U)
                {
                    l_is_default_route = true;
                }
                break;
            }
#ifdef NCM_IPv6
            case AF_INET6:
            {
                struct sockaddr_in6 *sin6_msk =
                    (struct sockaddr_in6 *)(void *)&(route->netmask);
                uint8_t l_i = 0U;
                for (l_i = 0U;
                     l_i < 16U;
                     l_i ++)
                {
                    if (sin6_msk->sin6_addr.s6_addr[l_i] != 0U)
                    {
                        break;
                    }
                }
                if (l_i == 16U)
                {
                    l_is_default_route = true;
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
    }
    return l_is_default_route;
}

SYSTEM_STATUS ncm_server_route_is_for_multicast_family(
        const NCM_Route_t * route,
        bool              * is_for_multicast,
        bool              * is_v6)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    struct sockaddr_in  *l_dest_sin = NULL, *l_netmask_sin = NULL;
    struct in_addr     l_dest_ref_in, l_net_ref_in;
    int l_ret = 0;

    NCM_LOG_FN_ENTRY("ncm_server_route_is_for_multicast_family");

    NCM_COMMON_ASSERT(NULL != is_for_multicast);
    NCM_COMMON_ASSERT(NULL != is_v6);

    if (ncm_server_route_is_v6(route))
    {
        NCM_LOG_INFO(("The route is IPv6. Not the route for IPv4 multicast."));
        *is_for_multicast = false;
        *is_v6 = true;
        goto End;
    }
    *is_v6 = false;

    if (!NCM_COMMON_BITFIELD_HAS_BIT_SET(route->flags,(NCM_ROUTE_FLAG_NET|NCM_ROUTE_FLAG_INTERFACE)))
    {
        NCM_LOG_INFO(("This route flags are not NET|INTF: %#x (!= %#x). Not the route for IPv4 multicast.",
                    route->flags,
                    (NCM_ROUTE_FLAG_NET|NCM_ROUTE_FLAG_INTERFACE)));
        *is_for_multicast = false;
        goto End;
    }

    /*
     * Build the reference destination ("224.0.0.0") and netmask ("240.0.0.0")
     * in taking care the endianess. Then, compare the route value with them.
     */
    memset(&l_dest_ref_in, 0, sizeof(l_dest_ref_in));
    memset(&l_net_ref_in, 0, sizeof(l_net_ref_in));
    l_ret = inet_pton(AF_INET, NCM_IPV4_MULTICAST_ROUTE_DESTINATION, &l_dest_ref_in);
    if (l_ret < 1)
    {
        NCM_COMMON_PRINT_ERRNO();
        NCM_LOG_ERROR(("Failed to build the reference destination for IPv4 multicast route (\"%s\"). inet_pton returns %#x (!= 1)", NCM_IPV4_MULTICAST_ROUTE_DESTINATION, l_ret));
        l_status = NCM_STATUS_FAILURE;
        goto End;
    }
    l_ret = inet_pton(AF_INET, NCM_IPV4_MULTICAST_ROUTE_NETMASK, &l_net_ref_in);
    if (l_ret < 1)
    {
        NCM_COMMON_PRINT_ERRNO();
        NCM_LOG_ERROR(("Failed to build the reference netmask for IPv4 multicast route (\"%s\"). inet_pton returns %#x (!= 1)", NCM_IPV4_MULTICAST_ROUTE_NETMASK, l_ret));
        l_status = NCM_STATUS_FAILURE;
        goto End;
    }

    l_dest_sin = (struct sockaddr_in*)(void *)&route->destination;
    l_netmask_sin = (struct sockaddr_in*)(void *)&route->netmask;
    if ((l_dest_sin->sin_addr.s_addr != l_dest_ref_in.s_addr) ||
        (l_netmask_sin->sin_addr.s_addr != l_net_ref_in.s_addr))
    {
        NCM_LOG_INFO(("Destination and/or netmask don't match (dest=%#x, netmask=%#x). Not the route for IPv4 multicast.",
                    l_dest_sin->sin_addr.s_addr,
                    l_netmask_sin->sin_addr.s_addr));
        *is_for_multicast = false;
        goto End;
    }
#ifndef NCM_DEBUG
    NCM_LOG_INFO(("The route is for the IPv4 multicast."));
#endif
    *is_for_multicast = true;

End:
#ifdef NCM_DEBUG
    if (*is_for_multicast)
    {
        NCM_LOG_INFO(("The route is for the IPv4 multicast."));
    }
    else
    {
        NCM_LOG_INFO(("The route is NOT for the IPv4 multicast."));
    }
#endif /* NCM_DEBUG */
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_route_is_default_route_family(
        const NCM_Route_t * route,
        bool              * is_default_route,
        bool              * is_v6)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    bool l_is_default_route = false;
    bool l_is_default_route_v6 = false;

    NCM_LOG_FN_ENTRY("ncm_server_route_is_default_route_family");


    if (!NCM_COMMON_BITFIELD_HAS_BIT_SET(route->flags, NCM_ROUTE_FLAG_NET))
    {
        NCM_LOG_INFO(("The route is not for a network. Flags %#x.", route->flags));
    }
    else
    {
        switch (route->destination.ss_family)
        {
            case AF_INET:
            {
                struct sockaddr_in *l_sin_msk =
                    (struct sockaddr_in *)(void *)&(route->netmask);
                if (l_sin_msk->sin_addr.s_addr == 0U)
                {
                    l_is_default_route = true;
                }
                break;
            }
#ifdef NCM_IPv6
            case AF_INET6:
            {
                struct sockaddr_in6 *l_sin6_msk =
                    (struct sockaddr_in6 *)(void *)&(route->netmask);
                uint8_t l_i = 0U;
                for (l_i = 0U;
                     l_i < 16U;
                     l_i ++)
                {
                    if (l_sin6_msk->sin6_addr.s6_addr[l_i] != 0U)
                    {
                        break;
                    }
                }
                if (l_i == 16U)
                {
                    l_is_default_route_v6 = true;
                }
                break;
            }
#endif /* NCM_IPv6 */
            default:
            {
                NCM_LOG_ERROR(("UNKNOWN family route."));
                l_status = NCM_STATUS_FAILURE;
                break;
            }
        }
    }

    *is_default_route = (l_is_default_route || l_is_default_route_v6);
    *is_v6 = (AF_INET6 == route->destination.ss_family);

    if (*is_default_route)
    {
        NCM_LOG_INFO(("The route is the IPv%s default network.", ((*is_v6)?"6":"4")));
    }
    else
    {
        NCM_LOG_INFO(("The route is NOT the default one."));
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


#if 0
SYSTEM_STATUS ncm_server_conf_route_create_handle(
        ncm_server_conf_route_list_t  * route_list,
        const NCM_Route_t             * route,
        NCM_RouteHandle_t             * routeHandle,
        uint32_t                      * conf_state_flags,
        SYSTEMUTIL_CTX_Context          ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_route_t * l_route_conf = NULL;
    bool l_is_default_route = false;
    bool l_is_route_v6 = false;
    struct sockaddr_storage l_masked_ref_destination;

    NCM_LOG_FN_ENTRY("ncm_server_conf_route_create_handle");

    NCM_COMMON_ASSERT(route_list != NULL);
    NCM_COMMON_ASSERT(route != NULL);
    NCM_COMMON_ASSERT(routeHandle != NULL);
    NCM_COMMON_ASSERT(conf_state_flags != NULL);


    /* Check the validity of the route we are trying to add. */
    l_status = ncm_server_route_check(route);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
         NCM_LOG_ERROR(("Invalid route: %#x.", l_status));
         goto Error;
    }

    /* If this is a default route, check there is not already a default one.*/
    l_is_route_v6 = ncm_server_route_is_v6(l_route);
    l_is_default_route = ncm_server_route_is_default_route(route);
    if (l_is_default_route)
    {
        if (!l_is_route_v6 &&
            NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET((*conf_state_flags), (NCM_SERVER_DEFAULT_ROUTE_PPP|NCM_SERVER_DEFAULT_ROUTE_DHCP)))
        {
            NCM_LOG_ERROR(("The default route v4 is already defined by DHCP or PPP."));
            l_status = NCM_STATUS_ALREADY_DEFINED;
            goto Error;
        }
        if (l_is_route_v6 &&
            NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET((*conf_state_flags), (NCM_SERVER_DEFAULT_ROUTE_PPP_V6|NCM_SERVER_DEFAULT_ROUTE_DHCP_V6)))
        {
            NCM_LOG_ERROR(("The default route v6 is already defined by DHCP or PPP."));
            l_status = NCM_STATUS_ALREADY_DEFINED;
            goto Error;
        }
    }

    l_status = ncm_server_route_make_key_compare(
            route,
            &l_masked_ref_destination);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed with %#x when masking the comparaison key of the following route:",
                    l_status));
        NCM_COMMON_DISPLAY_ROUTE( route, ERROR );
        goto Error;
    }

    /* Check the route does not already exist in conf. */
    l_route_conf = ncm_server_conf_route_search_by_dest(
            (*route_list),
            &l_masked_ref_destination);
    if (NULL != l_route_conf)
    {
        NCM_LOG_ERROR(("Route already exists."));
        l_status = NCM_STATUS_EXIST;
        goto Error;
    }


    /* Allocate a route conf entry. */
    l_status = ncm_server_conf_route_alloc_and_init(&l_route_conf);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to allocate the route: %#x.", l_status));
        goto Error;
    }

    /* Copy the route. */
    (void)memcpy(&l_route_conf->route, route, sizeof(l_route_conf->route));

    /* Add the new route in conf. */
    l_status = ncm_server_util_create_and_append_to_list(
            ctx,
            route_list,
            (void *)l_route_conf);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to add the route config to the list: %#lx.",
                    l_status));
        ncm_server_conf_route_free(&l_route_conf);
        goto Error;
    }

    /* If this is a default route, return the corresponding flag. */
    if (l_is_default_route)
    {
        if (!l_is_route_v6) {
            NCM_COMMON_BITFIELD_SET_BIT((*state_flags), NCM_SERVER_DEFAULT_ROUTE_STATIC);
            NCM_LOG_INFO(("This route v4 is the default one."));
        }
        else {
            NCM_COMMON_BITFIELD_SET_BIT((*state_flags), NCM_SERVER_DEFAULT_ROUTE_STATIC_V6);
            NCM_LOG_INFO(("This route v6 is the default one."));
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#else
SYSTEM_STATUS ncm_server_conf_route_create_handle(
        ncm_server_conf_route_list_t  * route_list,
        NCM_RouteHandle_t             * routeHandle,
        ncm_server_conf_route_t      ** routeConf,
        NCM_IF_AddressingType_t         addressingType,
        SYSTEMUTIL_CTX_Context          ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_route_t * l_route_conf = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_route_create_handle");

    NCM_COMMON_ASSERT(route_list != NULL);
    NCM_COMMON_ASSERT(routeHandle != NULL);


    /* Allocate a route conf entry. */
    l_status = ncm_server_conf_route_alloc_and_init(&l_route_conf);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to allocate the route: %#x.", l_status));
        goto Error;
    }

    /* Erase the route. */
    (void)memset(&l_route_conf->route, 0, sizeof(l_route_conf->route));
    l_route_conf->addressingType = addressingType;

    /* Add the new route in conf. */
    l_status = ncm_server_util_create_and_append_to_list(
            ctx,
            route_list,
            (void *)l_route_conf);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to add the route config to the list: %#lx.",
                    l_status));

        /* Free the route. */
        ncm_server_conf_route_free(&l_route_conf);
        goto Error;
    }

    /* Return the handle. */
    *routeHandle = l_route_conf->routeHandle;
    *routeConf = l_route_conf;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif


/*! @brief  Delete a route to the routing table by its handle. */
SYSTEM_STATUS ncm_server_conf_route_del_by_handle(
        ncm_server_conf_route_list_t  * route_list,
        NCM_RouteHandle_t               routeHandle)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_route_del_by_handle");
    NCM_COMMON_ASSERT(route_list != NULL);


    l_status = ncm_server_util_find_and_remove_from_list_ex(
            route_list,
            NULL,
            (const void*)routeHandle,
            ncm_server_conf_route_systemutil_compare_handle,
            ncm_server_conf_route_free_entry_func,
            true);

    if (NCM_STATUS_NO_EXIST == l_status)
    {
        NCM_LOG_WARN(("No such route config with handle %#x found.",
                       routeHandle));
        l_status = NCM_STATUS_OK;
        goto Error;
    }
    else if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Error when deleting the route config with handle %#x: %#x.",
                routeHandle,
                l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Set the route of the specified handle. */
SYSTEM_STATUS ncm_server_conf_route_set_route(
        ncm_server_conf_route_list_t    route_list,
        NCM_RouteHandle_t               routeHandle,
        const NCM_Route_t             * route,
        uint32_t                      * conf_state_flags)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_route_t * l_route_conf = NULL;
    bool l_is_default_route = false;
    bool l_is_route_v6 = false;
#if 0
    struct sockaddr_storage l_masked_ref_destination;
#endif

    NCM_LOG_FN_ENTRY("ncm_server_conf_route_set_route");

    NCM_COMMON_ASSERT(route != NULL);
    NCM_COMMON_ASSERT(conf_state_flags != NULL);


    /* Check the validity of the route we are trying to add. */
    l_status = ncm_server_route_check(route);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Invalid route: %#x.", l_status));
        NCM_COMMON_DISPLAY_ROUTE( route, ERROR );
        goto Error;
    }

    /* If this is a default route, check there is not already a default one.*/
    l_is_default_route = ncm_server_route_is_default_route(route);
    l_is_route_v6 = ncm_server_route_is_v6(route);
    if (l_is_default_route)
    {
        if ((!l_is_route_v6) &&
                NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET((*conf_state_flags),
                        NCM_SERVER_DEFAULT_ROUTE_MASK/*(NCM_SERVER_DEFAULT_ROUTE_PPP | NCM_SERVER_DEFAULT_ROUTE_DHCP)*/))
        {
            NCM_LOG_ERROR(("The default route v4 is already defined by DHCP or PPP."));
            l_status = NCM_STATUS_ALREADY_DEFINED;
            goto Error;
        }
        if ((l_is_route_v6) &&
                NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET((*conf_state_flags),
                        NCM_SERVER_DEFAULT_ROUTE_MASK_V6/*(NCM_SERVER_DEFAULT_ROUTE_PPP_V6 | NCM_SERVER_DEFAULT_ROUTE_DHCP_V6 | NCM_SERVER_DEFAULT_ROUTE_AUTO_V6)*/))
        {
            NCM_LOG_ERROR(("The default route v6 is already defined by DHCPv6 or Autoconf."));
            l_status = NCM_STATUS_ALREADY_DEFINED;
            goto Error;
        }
    }

#if 0
    l_status = ncm_server_route_make_key_compare(
            route,
            &l_masked_ref_destination);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed with %#x when masking the comparaison key of the following route:",
                    l_status));
        NCM_COMMON_DISPLAY_ROUTE( route, ERROR );
        goto Error;
    }
    /* Removing this check as we are going to set the value of the address
       as what is provided as the input parameter. This value will be set
       for the handle. Multiple entries of same IP address is possible as
       long as the handles are different. So no need to exit if address
       already present.
    */


    /* Check the route does not already exist in conf. */
    l_route_conf = ncm_server_conf_route_search_by_dest(
            route_list,
            &l_masked_ref_destination);
    if (NULL != l_route_conf)
    {
        NCM_LOG_ERROR(("The following route already exists:"));
        NCM_COMMON_DISPLAY_ROUTE( route, ERROR );
        l_status = NCM_STATUS_EXIST;
        goto Error;
    }
#endif
    /* Retrieve the route config from the list. */
    NCM_SERVER_CONF_ROUTE_GET_BY_HANDLE_GOTO_ERROR(
            l_route_conf,
            route_list,
            routeHandle);

    if ((0U != l_route_conf->routeSource.ss_family) &&
        (l_route_conf->routeSource.ss_family != route->destination.ss_family))
    {
        NCM_LOG_ERROR(("The following route has invalid family accordingly to the route source address family: %u (!=%u)",
                    route->destination.ss_family, l_route_conf->routeSource.ss_family));
        NCM_COMMON_DISPLAY_ROUTE( route, ERROR );
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto Error;
    }

    /* Copy the route. */
    (void)memcpy(&l_route_conf->route, route, sizeof(l_route_conf->route));

    l_route_conf->addressingType = NCM_ADDRESSING_TYPE_STATIC;
    /* If this is a default route, return the corresponding flag. */
#if 0
    /* Already done */
    l_is_default_route = ncm_server_route_is_default_route(route);
    l_is_route_v6 = ncm_server_route_is_v6(route);
#endif
    if (l_is_default_route)
    {
        if (!l_is_route_v6)
        {
            NCM_COMMON_BITFIELD_SET_BIT((*conf_state_flags), NCM_SERVER_DEFAULT_ROUTE_STATIC);
            NCM_LOG_INFO(("This route v4 is the default one."));
        }
        else
        {
            NCM_COMMON_BITFIELD_SET_BIT((*conf_state_flags), NCM_SERVER_DEFAULT_ROUTE_STATIC_V6);
            NCM_LOG_INFO(("This route v6 is the default one."));
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_route_get_route(
        ncm_server_conf_route_list_t    route_list,
        NCM_RouteHandle_t               routeHandle,
        NCM_Route_t                   * route)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_route_t * l_route_conf = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_route_get_route");

    NCM_COMMON_ASSERT(route != NULL);


    /* Retrieve the route config from the list. */
    NCM_SERVER_CONF_ROUTE_GET_BY_HANDLE_GOTO_ERROR(
            l_route_conf,
            route_list,
            routeHandle);

    /* Return the route. */
    (void)memcpy(route, &l_route_conf->route, sizeof(*route));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_route_list_get_default_route_handle(
        ncm_server_conf_route_list_t    route_list,
        bool                            is_v6,
        NCM_RouteHandle_t             * routeHandle)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_route_t * l_route_conf = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_route_list_get_default_route_handle");
    NCM_COMMON_ASSERT(routeHandle != NULL);

    /* Retrieve the route config from the list. */
    l_route_conf = ncm_server_conf_route_list_search_default_route(
            route_list,
            is_v6);
    if (NULL == l_route_conf)
    {
        l_status = NCM_STATUS_NO_EXIST;
        goto Error;
    }

    /* Return the route handle. */
    *routeHandle = l_route_conf->routeHandle;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

/*! @brief  get the default route by type (V6 or V4). 
 *          this function is the global version of the
 *          static ncm_server_conf_route_list_search_default_route
 * 
 * @param[in]   route_list   : the list where to search
 * @param[in]   is_v6        : type of searched default route
 * @param[out]  route_conf_p : founded elem
 *
 * @retval #NCM_STATUS_OK
 * @retval #NCM_STATUS_NO_EXIST
 * 
 */

SYSTEM_STATUS ncm_server_conf_route_list_get_default_route(
        ncm_server_conf_route_list_t    route_list,
        bool                            is_v6,
        ncm_server_conf_route_t      ** route_conf_p)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_route_list_get_default_route");
    NCM_COMMON_ASSERT(route_conf_p != NULL);

    /* Retrieve the route config from the list. */
    
     *route_conf_p = ncm_server_conf_route_list_search_default_route(
            route_list,
            is_v6);
    
    if (NULL == *route_conf_p)
    {
        l_status = NCM_STATUS_NO_EXIST;
    }
    
 
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

/*! @brief  Get the route for IPv4 multicast traffic. */
SYSTEM_STATUS ncm_server_conf_route_list_get_route_for_IPv4_multicast(
        ncm_server_conf_route_list_t    route_list,
        ncm_server_conf_route_t         **route_conf_p)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_route_list_get_route_for_IPv4_multicast");
    NCM_COMMON_ASSERT(route_conf_p != NULL);

    *route_conf_p = ncm_server_conf_route_list_find(
            route_list,
            ncm_server_route_is_route_for_multicast_compare_func,
            (const void *)false);

    if (NULL == *route_conf_p)
    {
        l_status = NCM_STATUS_NO_EXIST;
    }
    
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Set the source address for the route corresponding to the handle. */
SYSTEM_STATUS ncm_server_conf_route_set_source_address(
        ncm_server_conf_route_list_t    route_list,
        NCM_RouteHandle_t               routeHandle,
        const struct sockaddr_storage * routeSource)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_route_t * l_route_conf = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_route_set_source_address");

    NCM_COMMON_ASSERT(route_list != NULL);
    NCM_COMMON_ASSERT(routeSource != NULL);


    /*
     * Check if the source address is not:
     *  * ANY (0.0.0.0 or ::)
     *  * BROADCAST (255.255.255.255)
     *  * MULTICASt (224.0.0.0 and upper of FFXY::)
     */
    if (!ncm_common_check_sockaddr_storage(routeSource, (NCM_COMMON_ADDRESS_REJECT_ANY|NCM_COMMON_ADDRESS_REJECT_BROADCAST|NCM_COMMON_ADDRESS_REJECT_MULTICAST)))
    {
#ifndef DIAG_RELEASE
        char l_addr[INET6_ADDRSTRLEN];

        ncm_common_display_sockaddr_storage(routeSource, l_addr, sizeof(l_addr));
#endif /* !DIAG_RELEASE */
        NCM_LOG_ERROR(("The following route source address is invalid: \"%s\"", l_addr));
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto Error;
    }

    /* Retrieve the route config from the list. */
    NCM_SERVER_CONF_ROUTE_GET_BY_HANDLE_GOTO_ERROR(
            l_route_conf,
            route_list,
            routeHandle);

    if ((0U != l_route_conf->route.destination.ss_family) &&
        (routeSource->ss_family != l_route_conf->route.destination.ss_family))
    {
#ifndef DIAG_RELEASE
        char l_addr[INET6_ADDRSTRLEN];

        ncm_common_display_sockaddr_storage(routeSource, l_addr, sizeof(l_addr));
#endif /* !DIAG_RELEASE */
        NCM_LOG_ERROR(("The route source address \"%s\" has invalid family accordingly to the route destination family: %u (!=%u)",
                    l_addr, routeSource->ss_family, l_route_conf->route.destination.ss_family));
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto Error;
    }

    /* Copy the route source address. */
    memcpy(&l_route_conf->routeSource,
            routeSource,
            sizeof(l_route_conf->routeSource));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


ncm_server_conf_route_t *ncm_server_conf_route_search_by_handle(
        ncm_server_conf_route_list_t    route_list,
        NCM_RouteHandle_t               route_handle)
{
    ncm_server_conf_route_t * l_route_conf = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_route_search_by_handle");

    l_route_conf = ncm_server_util_list_find(
            route_list,
            (const void *)route_handle,
            ncm_server_conf_route_systemutil_compare_handle);

    NCM_LOG_FN_EXIT(l_route_conf);
    return l_route_conf;
}


ncm_server_conf_route_t * ncm_server_conf_route_search_by_value(
        ncm_server_conf_route_list_t    route_list,
        const NCM_Route_t             * route)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_route_t * l_route_conf = NULL;
    struct sockaddr_storage l_masked_ref_destination;

    NCM_LOG_FN_ENTRY("ncm_server_conf_route_search_by_value");
    NCM_COMMON_ASSERT(route != NULL);

    memset(&l_masked_ref_destination,  0, sizeof(l_masked_ref_destination));
    l_status = ncm_server_route_make_key_compare(
            route,
            &l_masked_ref_destination);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed with %#x when masking the comparaison key of the following route:",
                    l_status));
        NCM_COMMON_DISPLAY_ROUTE( route, ERROR );
        goto Error;
    }

    /* Find the route in the list */
    l_route_conf = ncm_server_conf_route_search_by_dest(
            route_list,
            &l_masked_ref_destination);

Error:
    NCM_LOG_FN_EXIT(l_route_conf);
    return l_route_conf;
}


ncm_server_conf_route_t * ncm_server_conf_route_search_by_value_addressing_type(
        ncm_server_conf_route_list_t    route_list,
        const NCM_Route_t             * route,
        NCM_IF_AddressingType_t         addressingType)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_route_t * l_route_conf = NULL;
    struct sockaddr_storage l_masked_ref_destination;
    uint32_t    l_filter = 0U;

    NCM_LOG_FN_ENTRY("ncm_server_conf_route_search_by_value");
    NCM_COMMON_ASSERT(route != NULL);

    memset(&l_masked_ref_destination,  0, sizeof(l_masked_ref_destination));
    l_status = ncm_server_route_make_key_compare(
            route,
            &l_masked_ref_destination);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed with %#x when masking the comparaison key of the following route:",
                    l_status));
        NCM_COMMON_DISPLAY_ROUTE( route, ERROR );
        goto Error;
    }

    l_filter = ncm_server_conf_route_addressing_type_to_filter(
            addressingType);

    /* Find the route in the list */
    l_route_conf = ncm_server_conf_route_search_by_dest_filter(
            route_list,
            &l_masked_ref_destination,
            l_filter);

Error:
    NCM_LOG_FN_EXIT(l_route_conf);
    return l_route_conf;
}


#ifdef NCM_UNUSED_CODE
/*! @brief  Processing list function to compare the address config addressing type. */
static int32_t ncm_server_conf_route_systemutil_compare_addressing_type(
        const void *candidate,
        const void *key)
{
    int32_t l_ret = -1;
    ncm_server_conf_route_t * l_candidate = (ncm_server_conf_route_t *)candidate;
    ncm_server_conf_route_compare_addressing_type_ctx_t * l_key =
            (ncm_server_conf_route_compare_addressing_type_ctx_t *)key;

    NCM_LOG_FN_ENTRY("ncm_server_conf_address_systemutil_compare_addressing_type");
    NCM_COMMON_ASSERT( NULL != candidate );
    NCM_COMMON_ASSERT( NULL != key );


    if (ncm_server_route_match_filter(l_candidate, l_key->filter))
    {
        l_ret = (l_candidate->addressingType == l_key->addressingType) ? 0 : -1;
    }

    NCM_LOG_FN_EXIT(l_ret);
    return l_ret;
}

ncm_server_conf_route_t * ncm_server_conf_route_search_by_addressing_type(
        ncm_route_list_t            route_list,
        NCM_IF_AddressingType_t     addressingType,
        uint32_t                    filter)
{
    ncm_server_conf_route_t * l_route = NULL;
    SYSTEMUTIL_DLIST_ListNode_t l_node;
    ncm_server_conf_route_compare_addressing_type_ctx_t l_compare_ctx;

    NCM_LOG_FN_ENTRY("ncm_server_conf_route_search_by_addressing_type");


    if (SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE == route_list) {
        goto Error;
    }

    l_compare_ctx.addressingType = addressingType;
    l_compare_ctx.filter = filter;

    l_node = SYSTEMUTIL_DLIST_Find(
            route_list,
            (const void *)&l_compare_ctx,
            ncm_server_conf_route_systemutil_compare_addressing_type);

    if (l_node == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        goto Error;
    }

    l_route = SYSTEMUTIL_DLIST_NodeGet(l_node);
    if (NULL == l_route)
    {
        NCM_LOG_ERROR(("No route in the node."));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_route);
    return l_route;
}
#endif


ncm_server_conf_route_t * ncm_server_conf_route_list_find(
        ncm_server_conf_route_list_t            route_list,
        ncm_server_conf_route_list_compare_func compare_func,
        const void                            * key)
{
    ncm_server_conf_route_t   * l_route_conf = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_route_list_find");

    l_route_conf = ncm_server_util_list_find(
            route_list,
            key,
            (SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t)compare_func);

    NCM_LOG_FN_EXIT(l_route_conf);
    return l_route_conf;
}


typedef struct
{
    uint32_t filter;
    ncm_server_conf_route_list_compare_func user_compare_func;
    const void                            * user_key;
} ncm_server_conf_route_list_filter_find_ctx_t;


static int32_t ncm_server_conf_route_list_filter_compare_func(
        const ncm_server_conf_route_t * route_conf,
        const void                    * key)
{
    int32_t l_ret = 1;
    const ncm_server_conf_route_list_filter_find_ctx_t * l_find_ctx = key;

    if (ncm_server_route_match_filter(route_conf, l_find_ctx->filter))
    {
        l_ret = l_find_ctx->user_compare_func(route_conf, l_find_ctx->user_key);
    }

    return l_ret;
}


ncm_server_conf_route_t * ncm_server_conf_route_list_filter_find(
        ncm_server_conf_route_list_t            route_list,
        ncm_server_conf_route_list_compare_func compare_func,
        const void                            * key,
        uint32_t                                filter)
{
    ncm_server_conf_route_t * l_route_conf = NULL;
    ncm_server_conf_route_list_filter_find_ctx_t l_find_ctx;

    NCM_LOG_FN_ENTRY("ncm_server_conf_route_list_filter_find");

    l_find_ctx.filter = filter;
    l_find_ctx.user_compare_func = compare_func;
    l_find_ctx.user_key = key;

    l_route_conf = ncm_server_conf_route_list_find(
            route_list,
            ncm_server_conf_route_list_filter_compare_func,
            &l_find_ctx);

    NCM_LOG_FN_EXIT(l_route_conf);
    return l_route_conf;
}


SYSTEM_STATUS ncm_server_conf_route_add_route_to_list(
        ncm_server_conf_route_list_t  * routeList,
        const ncm_server_conf_route_t * confRoute,
        NCM_RouteHandle_t             * routeHandle,
        SYSTEMUTIL_CTX_Context          ctx)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;
    ncm_server_conf_route_t * l_routeConf = NULL;
    NCM_RouteHandle_t   l_routeHandle = NCM_ROUTE_ILLEGAL_HANDLE;

    NCM_LOG_FN_ENTRY("ncm_server_conf_route_add_route_to_list");
    NCM_COMMON_ASSERT( confRoute != NULL );


    /* Add the route to the list. */
    l_status = ncm_server_conf_route_create_handle(
            g_route_list_status,
            &l_routeHandle,
            &l_routeConf,
            confRoute->addressingType,
            ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to create the route: %#lx.",
                l_status));
        goto Error;
    }
    /*
     * Override the whole configuration route with given one confRoute.
     * It also overrides the handle. So, it will be restored just after.
     */
    memcpy(l_routeConf, confRoute, sizeof(*l_routeConf));

    if (NCM_ROUTE_ILLEGAL_HANDLE == confRoute->routeHandle)
    {
        /* Restore the handle. */
        l_routeConf->routeHandle = l_routeHandle;
    }

    *routeHandle = l_routeConf->routeHandle;

    NCM_LOG_INFO(("Route with handle %#x has been added to list.",
            *routeHandle));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_route_copy_to_list(
        ncm_server_conf_route_list_t  * route_list,
        const ncm_server_conf_route_t * route_conf,
        ncm_server_conf_route_t      ** copied_route_conf,
        SYSTEMUTIL_CTX_Context          ctx)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;
    ncm_server_conf_route_t * l_copied_route_conf = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_route_copy_to_list");
    NCM_COMMON_ASSERT( route_list != NULL );
    NCM_COMMON_ASSERT( route_conf != NULL );
    NCM_COMMON_ASSERT( copied_route_conf != NULL );


    /* Allocate a route conf entry. */
    l_status = ncm_server_conf_route_alloc_and_init(&l_copied_route_conf);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to allocate the route: %#x.", l_status));
        goto Error;
    }

    /* Fill the route config with the content of the source one. */
    memcpy(l_copied_route_conf, route_conf, sizeof(*l_copied_route_conf));

    /* Add the new route in conf. */
    l_status = ncm_server_util_create_and_append_to_list(
            ctx,
            route_list,
            (void *)l_copied_route_conf);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to add the route config to the list: %#lx.",
                    l_status));

        /* Free the route. */
        ncm_server_conf_route_free(&l_copied_route_conf);
        goto Error;
    }

    /* Return the pointer. */
    *copied_route_conf =  l_copied_route_conf;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

/*! @brief  Add a route to the routing table by its handle. */
/*SYSTEM_STATUS ncm_server_conf_route_add_route_by_handle(
        NCM_SESSION_Handle_t    sessionHandle,
        NCM_RouteHandle_t       routeHandle,
        const NCM_Route_t     * route);*/


bool ncm_server_route_match_filter(
        const ncm_server_conf_route_t * route_conf,
        uint32_t                        filter)
{
    bool l_result = true;
    DIAG_DECLARE_FUNCTION("ncm_server_route_match_filter");

    if ((!NCM_COMMON_BITFIELD_HAS_BIT_SET(filter, NCM_FILTER_IPV4_ENTRIES)) &&
        (AF_INET == route_conf->route.destination.ss_family))
    {
        NCM_LOG_INFO(("IPv4 route not requested."));
        l_result = false;
    }
    if ((!NCM_COMMON_BITFIELD_HAS_BIT_SET(filter, NCM_FILTER_IPV6_ENTRIES)) &&
        (AF_INET6 == route_conf->route.destination.ss_family))
    {
        NCM_LOG_INFO(("IPv6 route not requested."));
        l_result = false;
    }
    /* Addressing type filtering is requested. */
    if (NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(
            filter, (NCM_FILTER_DHCP_ENTRIES | NCM_FILTER_STATIC_ENTRIES | NCM_FILTER_AUTO_IP_ENTRIES | NCM_FILTER_PPP_ENTRIES)))
    {
        if ((!NCM_COMMON_BITFIELD_HAS_BIT_SET(filter, NCM_FILTER_DHCP_ENTRIES)) &&
            (NCM_ADDRESSING_TYPE_DHCP == route_conf->addressingType))
        {
            NCM_LOG_INFO(("DHCP route not requested."));
            l_result = false;
        }
        if ((!NCM_COMMON_BITFIELD_HAS_BIT_SET(filter, NCM_FILTER_AUTO_IP_ENTRIES)) &&
            (NCM_ADDRESSING_TYPE_AUTO_IP == route_conf->addressingType))
        {
            NCM_LOG_INFO(("Autoconfiguration route not requested."));
            l_result = false;
        }
        if ((!NCM_COMMON_BITFIELD_HAS_BIT_SET(filter, NCM_FILTER_STATIC_ENTRIES)) &&
            (NCM_ADDRESSING_TYPE_STATIC == route_conf->addressingType))
        {
            NCM_LOG_INFO(("Static route not requested."));
            l_result = false;
        }
        if ((!NCM_COMMON_BITFIELD_HAS_BIT_SET(filter, NCM_FILTER_PPP_ENTRIES)) &&
            (NCM_ADDRESSING_TYPE_PPP == route_conf->addressingType))
        {
            NCM_LOG_INFO(("PPP route not requested."));
            l_result = false;
        }
        if (NCM_ADDRESSING_TYPE_UNCONFIGURED == route_conf->addressingType)
        {
            l_result = false;
            NCM_LOG_INFO(("Unconfigured route type not requested."));
        }
    }
    if (NCM_FILTER_ALL_ENTRIES == filter)
    {
        NCM_LOG_INFO(("No filter: Match."));
        l_result = true;
    }
    return l_result;
}


/*! @brief  Return true if this is an IPv6 route. */
bool ncm_server_route_is_v6(
        const NCM_Route_t * route)
{
    bool l_is_route_v6 = false;
    DIAG_DECLARE_FUNCTION("ncm_server_route_is_v6");

    switch (route->destination.ss_family)
    {
        case AF_INET:
        {
            l_is_route_v6 = false;
            break;
        }
#ifdef NCM_IPv6
        case AF_INET6:
        {
            l_is_route_v6 = true;
            break;
        }
#endif /* NCM_IPv6 */
        default:
        {
            NCM_LOG_ERROR(("UNKNOWN family route (%#x).", route->destination.ss_family));
            break;
        }
    }

    NCM_LOG_RETURN(("The route is %sIPv6.", (l_is_route_v6?"":"NOT ")));
    return l_is_route_v6;
}


/*SYSTEM_STATUS ncm_server_route_del_by_addressing_type(
        NCM_IF_AddressingType_t     addressingType,
        uint32_t                    filter)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_route_del_by_addressing_type");

    l_status = ncm_server_xnet_route_del_by_addressing_type(
            addressingType,
            filter);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}*/


SYSTEM_STATUS ncm_server_route_del_all(
        uint32_t filter)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_route_del_all");

    l_status = ncm_server_xnet_route_del_all(filter);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
