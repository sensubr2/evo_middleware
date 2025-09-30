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

#include <string.h>
#include <errno.h>
#include <sys/time.h>

#include <systemitc_api.h>
//#include "diagctl_svr.h"

#include <ncm_config.h>
#include <ncm_network_config.h>
#include <ncm_server_apply.h>
#include <ncm_server_dhcp.h>
#include <ncm_server_ppp.h>
#include <ncm_server_thread.h>
#include <ncm_server_session.h>
#include <ncm_server_route.h>
#include <ncm_server_event.h>
#include <ncm_server_util.h>
#include <ncm_server_conf_ip.h>
#include <ncm_server_conf_dhcp_alg.h>
#include <ncm_server_conf_wifi.h>
#include <ncm_server_time_mng.h>
#include <ncm_server_dns.h>
#ifdef MOCA_SUPPORTED
#include <ncm_server_conf_moca.h>
#endif

/*
 * LOCAL DEFINITION STRUCTURE
 */
typedef SYSTEM_STATUS(* ncm_server_apply_step_f)(
        const SYSTEMUTIL_CTX_Context    *ctx,
        const SYSTEMUTIL_THR_Mutex_t    *current_conf_mutex,
        ncm_server_network_conf * const *current_conf,
        const ncm_server_network_conf   *conf,
        const ncm_server_network_conf   *template_new_conf,
        const SYSTEMUTIL_DLIST_List_t   *interface_status_list,
        const ncm_server_main_t         *main_thr,
        const SYSTEM_STATUS              apply_status,
        uint32_t                        *apply_step,
        int32_t                         *timeout);

/*
 * STATIC DECLARATION
 */

static bool s_ncm_dhcp_retry = false;
static int32_t s_ncm_dhcp_wait_time=0;
static int32_t s_dhcp46_to_wait_nb=0;
static int32_t s_ncm_pppd_wait_time=0;
static bool s_ncm_ignore_route_error = false;
#ifndef DIAG_RELEASE
static uint32_t s_ncm_apply_ID=0U;
#endif /* !DIAG_RELEASE */
static void *ncm_server_apply_main(void *arg);

static struct timeval s_first_time;

/*  s_ppp_progress_cb variable is declared static because of MSCQ398721.
 *  The value of this variable needs to be accessed later by WIPRO PPPD component, so it has to be persistent.
 *  In spite of allocating it dynamically and freeing it before exiting this function, it is declared static so that it keeps its value.
 *  This workaround will be corrected in I25 MSCQ9183.
 */
static PPPD_ProgressCB s_ppp_progress_cb;

static void ncm_server_apply_init_static_variables(
        bool dhcp_retry,
        int32_t dhcp_wait_time,
        int32_t pppd_wait_time,
        PPPD_ReportCB ppp_callback,
        void *ppp_user_data);

#define NCM_SERVER_APPLY_STEP_FUNCTION_GLOBAL_PROTO( func_name ) \
        SYSTEM_STATUS func_name (                                \
        const SYSTEMUTIL_CTX_Context *ctx,                       \
        const SYSTEMUTIL_THR_Mutex_t *current_conf_mutex,        \
        ncm_server_network_conf * const *current_conf,           \
        const ncm_server_network_conf *conf,                     \
        const ncm_server_network_conf *template_new_conf,        \
        const SYSTEMUTIL_DLIST_List_t *interface_status_list,    \
        const ncm_server_main_t       *main_thr,                 \
        const SYSTEM_STATUS            apply_status,             \
        uint32_t *apply_step,                                    \
        int32_t *timeout)

#define NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( func_name )       \
        static NCM_SERVER_APPLY_STEP_FUNCTION_GLOBAL_PROTO( func_name )

#ifdef NOTHING_TO_DO
NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_dns_static_del );
#endif /* NOTHING_TO_DO */

NCM_SERVER_APPLY_STEP_FUNCTION_GLOBAL_PROTO( ncm_server_apply_dns_static_add );

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_intf_step_del );

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_intf_step_add );

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_route_step_del );

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_route_step_add );

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_dhcp_step_release );

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_dhcp_step_start );

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_dhcp6_step_release );

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_dhcp6_step_start );

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_dhcp46_step_start_to_wait );

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_dhcp46_step_end_to_wait );

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_ppp_step_close );

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_ppp_step_open );

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_ppp_step_wait );

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_autoconf_step_disable );

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_autoconf_step_enable );


static SYSTEM_STATUS ncm_server_apply_step_update_current(
        const SYSTEMUTIL_CTX_Context *ctx,
        SYSTEMUTIL_THR_Mutex_t *current_conf_mutex,
        ncm_server_network_conf **current_conf,
        const ncm_server_network_conf *conf,
        const ncm_server_network_conf *template_new_conf,
        const SYSTEMUTIL_DLIST_List_t *interface_status_list,
        const ncm_server_main_t       *main_thr,
        const SYSTEM_STATUS            apply_status,
        uint32_t *apply_step,
        int32_t *timeout);

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_inform_main_thread_step );

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_abort_step );

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO(ncm_server_apply_dhcp_alg);

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO(ncm_server_apply_dhcp_alg_step_restart_dhcp);

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO(ncm_server_apply_wifi);

#ifdef MOCA_SUPPORTED
NCM_SERVER_APPLY_STEP_FUNCTION_PROTO(ncm_server_apply_moca);
#endif
NCM_SERVER_APPLY_STEP_FUNCTION_PROTO(ncm_server_apply_time);

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_intf_step_disable );

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_intf_step_enable );


#ifdef MOCA_SUPPORTED
#define NCM_SERVER_APPLY_EXTRA_OFFSET   1U
#else
#define NCM_SERVER_APPLY_EXTRA_OFFSET   0U
#endif

static ncm_server_apply_step_f s_ncm_server_apply_step_function_table[] =
{
    ncm_server_apply_abort_step,
#define NCM_SERVER_APPLY_ABORT_STEP_INDEX 0U
    ncm_server_apply_route_step_del,
#define NCM_SERVER_APPLY_START_STEP_INDEX 1U
    ncm_server_apply_autoconf_step_disable,
    ncm_server_apply_intf_step_del,
    ncm_server_apply_dhcp_step_release,
    ncm_server_apply_dhcp6_step_release,
    ncm_server_apply_ppp_step_close,
    ncm_server_apply_intf_step_disable,
    ncm_server_apply_wifi,
#ifdef MOCA_SUPPORTED
    ncm_server_apply_moca,
#endif
    ncm_server_apply_intf_step_enable,
    ncm_server_apply_ppp_step_open,
    ncm_server_apply_ppp_step_wait,
#define NCM_SERVER_APPLY_PPP_STEP_WAIT_INDEX (11U + NCM_SERVER_APPLY_EXTRA_OFFSET)
    ncm_server_apply_dhcp6_step_start,
    ncm_server_apply_dhcp_step_start,
    ncm_server_apply_dhcp46_step_start_to_wait,
#define NCM_SERVER_APPLY_DHCP_STEP_START_TO_WAIT_INDEX (14U + NCM_SERVER_APPLY_EXTRA_OFFSET)
    ncm_server_apply_dhcp46_step_end_to_wait,
    ncm_server_apply_intf_step_add,
    ncm_server_apply_route_step_add,
#define NCM_SERVER_APPLY_ROUTE_STEP_ADD_INDEX (17U + NCM_SERVER_APPLY_EXTRA_OFFSET)
    ncm_server_apply_dns_static_add,
    ncm_server_apply_time,
    ncm_server_apply_dhcp_alg,
    ncm_server_apply_dhcp_alg_step_restart_dhcp,
    ncm_server_apply_autoconf_step_enable,
    (ncm_server_apply_step_f)ncm_server_apply_step_update_current,
#define NCM_SERVER_APPLY_STEP_UPDATE_CURRENT_INDEX (23U + NCM_SERVER_APPLY_EXTRA_OFFSET)
    ncm_server_apply_inform_main_thread_step,
#define NCM_SERVER_APPLY_INFORM_MAIN_THREAD_INDEX (24U + NCM_SERVER_APPLY_EXTRA_OFFSET)
    NULL
};

#ifdef NOTHING_TO_DO
NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_dns_static_del )
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint8_t l_i = 0U, l_j = 0U;
    ncm_server_network_conf *l_current_conf = *current_conf;

    NCM_LOG_FN_ENTRY("ncm_server_apply_dns_static_del");
    for (l_i = 0U;
         l_i < NCM_SERVER_MAX_DNS_NB;
         l_i++)
    {
        if ((conf->DNSAddresses[l_i].ss_family != (unsigned int)AF_INET) &&
            (conf->DNSAddresses[l_i].ss_family != (unsigned int)AF_INET6))
        {
            break;
        }
    }
    for (l_j = 0U;
         l_j < NCM_SERVER_MAX_DNS_NB;
         l_j++)
    {
        if ((l_current_conf->DNSAddresses[l_j].ss_family != (unsigned int)AF_INET) &&
            (l_current_conf->DNSAddresses[l_j].ss_family != (unsigned int)AF_INET6))
        {
            break;
        }
    }
    if (l_i > 0U)
    {
        if (l_j > 0U)
        {
            /* Erase previous DNS */
            l_status = xnet_dns_set_servers(NULL, 0U);
            if (l_status == 0)
            {
                NCM_LOG_INFO(("Unsetting the DNS server addresses has succeeded."));
                l_ret = NCM_STATUS_OK;
            }
            else
            {
#ifndef DIAG_RELEASE
                char *l_err_msg = NULL;
                l_err_msg = NCM_SERVER_ALLOC(NCM_STRERROR_R_BUFFER_SIZE);
                if (l_err_msg == NULL)
                {
                    NCM_LOG_ERROR(("Failed to unset the DNS server addresses: %#x.",
                                errno));
                    NCM_LOG_ERROR(("Failed to allocate the error message string."));
                }
                else
                {
                    memset(l_err_msg, 0, NCM_STRERROR_R_BUFFER_SIZE);
                    (void)strerror_r(errno, l_err_msg, NCM_STRERROR_R_BUFFER_SIZE);
                    NCM_LOG_ERROR(("Failed to unset the DNS server addresses: %s (%#x).",
                                l_err_msg, errno));
                    NCM_SERVER_FREE(l_err_msg);
                }
#endif /* DIAG_RELEASE */
                l_ret = NCM_STATUS_FAILURE;
            }
        }
        else
        {
            /*
             * No DNS address in the current conf
             * as in the conf to apply:
             * Do nothing
             */
        }
    }
    else
    {
    }

    (*apply_step)++;
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif /* NOTHING_TO_DO */

NCM_SERVER_APPLY_STEP_FUNCTION_GLOBAL_PROTO( ncm_server_apply_dns_static_add )
{
    SYSTEM_STATUS l_status = NCM_STATUS_FAILURE;
    NCM_LOG_FN_ENTRY("ncm_server_apply_dns_static_add");

    if (conf != NULL)
    {
        uint8_t l_i = 0U;
        /*
         * Nothing or NCM shall manage the DNS server addresses.
         */
        for (l_i = 0U;
             l_i < NCM_SERVER_MAX_DNS_NB;
             l_i++)
        {
            if ((conf->DNSAddresses[l_i].ss_family != (unsigned int)AF_INET) &&
                (conf->DNSAddresses[l_i].ss_family != (unsigned int)AF_INET6))
            {
                break;
            }

            NCM_LOG_INFO(("The following DNS address will be set as %s dns:",
                    ((l_i==0U)?"primay":((l_i==1U)?"secondary":"third"))));
            NCM_COMMON_DISPLAY_SOCKADDR_STORAGE(&(conf->DNSAddresses[l_i]), 0U, INFO);
        }
        if (0U == l_i)
        {
           l_status= ncm_server_dns_del_server_by_addressing_type(NCM_ADDRESSING_TYPE_STATIC);
           if (!SYSTEM_STATUS_IS_OK(l_status))
           {
               NCM_LOG_ERROR(("Failed to unset the static DNS: %#x.",
                           l_status));
           }
        }
        else
        {
            l_status = ncm_server_dns_add_server(
                    conf->DNSAddresses,
                    NCM_ADDRESSING_TYPE_STATIC,
                    l_i);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to set the static DNS: %#x.",
                            l_status));
            }
        }
        /* Anyway, if succeed, go to the next step. */
        if (SYSTEM_STATUS_IS_OK(l_status))
        {
            (*apply_step)++;
        }
    }
    else
    {
        l_status = NCM_STATUS_INVALID_PARAMETER;
    }

    /* Don't need to wait for message */
    if (timeout != NULL)
    {
        (*timeout) = 0;
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_route_step_del )
{
    struct ncm_server_apply_list_context l_ctx;
    bool l_bool = true;
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_apply_route_step_del");


    l_status = SYSTEMUTIL_DLIST_IsEmpty((*current_conf)->RouteList, &l_bool);
    if ((l_bool != true) &&
        (l_status == SYSTEMUTIL_STATUS_OK))
    {
        memset(&l_ctx, 0, sizeof(l_ctx));
        l_ctx.template_list = conf->RouteList;
        l_ctx.status_list = (*interface_status_list);
        l_ctx.reference_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
        l_ctx.ignore_error = false;
        l_ctx.status = NCM_STATUS_OK;
        l_ctx.main_thr = main_thr;
        /* l_ctx.ctx = ctx; */
        l_status = SYSTEMUTIL_DLIST_Process(
                            (*current_conf)->RouteList,
                            &l_ctx,
                            ncm_server_route_systemutil_apply_deletion);
        if (!SYSTEM_STATUS_IS_OK(l_status) ||
            !SYSTEM_STATUS_IS_OK(l_ctx.status))
        {
            NCM_LOG_ERROR(("Failed to apply the route deletions."));
            l_status = NCM_STATUS_FAILURE;
            /* Don't go to next step */
        }
        else
        {
            NCM_LOG_INFO(("Applying the route deletions has been successfully."));
            l_status = NCM_STATUS_OK;
            /* Go to the next step */
            (*apply_step)++;
        }
    }
    else
    {
        NCM_LOG_INFO(("The route list in the running conf is empty."));
        l_status = NCM_STATUS_OK;
        /* Go to the next step */
        (*apply_step)++;
    }
    /* Don't need to wait for message */
    (*timeout) = 0;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_route_step_add )
{
    bool l_bool = true;
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_apply_route_step_add");

    l_status = SYSTEMUTIL_DLIST_IsEmpty(conf->RouteList, &l_bool);
    if ((l_bool != true) &&
        (l_status == SYSTEMUTIL_STATUS_OK))
    {
        l_status = ncm_server_route_add_missing_routes(
                            &(conf->RouteList),
                            *ctx,
                            s_ncm_ignore_route_error,
                            main_thr);
        if (SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_INFO(("Applying the route additions has been successfully."));
            /* Go to the next step */
            (*apply_step)++;
        }
#ifndef DIAG_RELEASE
        else
        {
            NCM_LOG_ERROR(("Failed to apply the route additions: %#lx.",
                        l_status));
            /* Don't go to next step */
        }
#endif /* !DIAG_RELEASE */
    }
    else
    {
        NCM_LOG_INFO(("The route list in the conf to apply is empty."));
        l_status = NCM_STATUS_OK;
        /* Go to the next step */
        (*apply_step)++;
    }
    /* Don't need to wait for message */
    (*timeout) = 0;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_intf_step_del )
{
    struct ncm_server_apply_list_context l_ctx;
    bool l_bool = true;
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_apply_intf_step_del");


    l_ctx.status = NCM_STATUS_OK;
    l_status = SYSTEMUTIL_DLIST_IsEmpty((*current_conf)->InterfaceList, &l_bool);
    if ((l_bool != true) &&
        (l_status == SYSTEMUTIL_STATUS_OK))
    {
        l_ctx.reference_list = conf->InterfaceList;
        l_ctx.template_list = template_new_conf->InterfaceList;
        l_ctx.status_list = (*interface_status_list);
        l_ctx.ignore_error = false;
        l_ctx.main_thr = main_thr;
        l_ctx.ctx = ctx;
        l_status = SYSTEMUTIL_DLIST_Process(
                        (*current_conf)->InterfaceList,
                        &l_ctx,
                        ncm_server_interface_systemutil_del_apply_step);
    }
    else
    {
        NCM_LOG_ERROR(("The interface list in the running conf is empty."));
        l_status = NCM_STATUS_OK;
    }

    if (!SYSTEM_STATUS_IS_OK(l_status) ||
        !SYSTEM_STATUS_IS_OK(l_ctx.status))
    {
        NCM_LOG_ERROR(("Failed to flush unwanted interfaces."));
        l_status = NCM_STATUS_FAILURE;
    }
    else
    {
        NCM_LOG_INFO(("Updating changed interfaces has succeeded."));
        NCM_LOG_INFO(("Applying all changes on interfaces has succeeded."));
        l_status = NCM_STATUS_OK;
        /* Go to the next step */
        (*apply_step)++;
    }
    /* Don't need to wait for message */
    (*timeout) = 0;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_intf_step_add )
{
    struct ncm_server_apply_list_context l_ctx;
    bool l_bool = true;
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_apply_intf_step_add");

    l_ctx.status = NCM_STATUS_OK;
    l_status = SYSTEMUTIL_DLIST_IsEmpty(conf->InterfaceList, &l_bool);
    if ((l_bool != true) &&
        (l_status == SYSTEMUTIL_STATUS_OK))
    {
        l_ctx.reference_list = (*current_conf)->InterfaceList;
        l_ctx.template_list = template_new_conf->InterfaceList;
        l_ctx.status_list = (*interface_status_list);
        l_ctx.ignore_error = false;
        l_ctx.main_thr = main_thr;
        l_ctx.ctx = ctx;
        l_status = SYSTEMUTIL_DLIST_Process(
                            conf->InterfaceList,
                            &l_ctx,
                            ncm_server_interface_systemutil_add_apply_step);
    }
    else
    {
        NCM_LOG_ERROR(("The interface list in the conf to apply is empty."));
        l_status = NCM_STATUS_OK;
    }
    if (!SYSTEM_STATUS_IS_OK(l_status) ||
        !SYSTEM_STATUS_IS_OK(l_ctx.status))
    {
        NCM_LOG_ERROR(("Failed to flush unwanted interfaces."));
        l_status = NCM_STATUS_FAILURE;
    }
    else
    {
        NCM_LOG_INFO(("Updating changed interfaces has succeeded."));
        NCM_LOG_INFO(("Applying all changes on interfaces has succeeded."));
        l_status = NCM_STATUS_OK;
        /* Go to the next step */
        (*apply_step)++;
    }
    /* Don't need to wait for message */
    (*timeout) = 0;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_dhcp_step_release )
{
    struct ncm_server_apply_list_context l_ctx;
    bool l_bool = true;
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_apply_dhcp_step_release");

    l_ctx.status = NCM_STATUS_OK;
    l_status = SYSTEMUTIL_DLIST_IsEmpty(
                    (*current_conf)->InterfaceList,
                    &l_bool);
    if ((l_bool != true) &&
        (l_status == SYSTEMUTIL_STATUS_OK))
    {
        l_ctx.reference_list = conf->InterfaceList;
        l_ctx.template_list = template_new_conf->InterfaceList;
        l_ctx.status_list = (*interface_status_list);
        l_ctx.ignore_error = false;
        l_ctx.main_thr = main_thr;
        l_ctx.ctx = ctx;
        l_status = SYSTEMUTIL_DLIST_Process(
                            (*current_conf)->InterfaceList,
                            &l_ctx,
                            ncm_server_interface_systemutil_dhcp_release);
    }
    else
    {
        NCM_LOG_ERROR(("New interface list is empty."));
        l_status = NCM_STATUS_OK;
    }
    if (!SYSTEM_STATUS_IS_OK(l_status) ||
        !SYSTEM_STATUS_IS_OK(l_ctx.status))
    {
        NCM_LOG_ERROR(("Failed to release all DHCPv4 leases."));
        l_status = NCM_STATUS_FAILURE;
    }
    else
    {
        NCM_LOG_INFO(("Releasing all possible DHCPv4 leases."));
        l_status = NCM_STATUS_OK;
        /* Go to the next step */
        (*apply_step)++;
    }

    /* Don't need to wait for message */
    (*timeout) = 0;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_dhcp6_step_release )
{
    struct ncm_server_apply_list_context l_ctx;
    bool l_bool = true;
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_apply_dhcp6_step_release");

    l_ctx.status = NCM_STATUS_OK;
    l_status = SYSTEMUTIL_DLIST_IsEmpty(
                    (*current_conf)->InterfaceList,
                    &l_bool);
    if ((l_bool != true) &&
        (l_status == SYSTEMUTIL_STATUS_OK))
    {
        l_ctx.reference_list = conf->InterfaceList;
        l_ctx.template_list = template_new_conf->InterfaceList;
        l_ctx.status_list = (*interface_status_list);
        l_ctx.ignore_error = false;
        l_ctx.main_thr = main_thr;
        l_ctx.ctx = ctx;
        l_status = SYSTEMUTIL_DLIST_Process(
                            (*current_conf)->InterfaceList,
                            &l_ctx,
                            ncm_server_interface_systemutil_dhcp6_release);
    }
    else
    {
        NCM_LOG_ERROR(("New interface list is empty."));
        l_status = NCM_STATUS_OK;
    }
    if (!SYSTEM_STATUS_IS_OK(l_status) ||
        !SYSTEM_STATUS_IS_OK(l_ctx.status))
    {
        NCM_LOG_ERROR(("Failed to release all DHCPv6 leases."));
        l_status = NCM_STATUS_FAILURE;
    }
    else
    {
        NCM_LOG_INFO(("Releasing all possible DHCPv6 leases."));
        l_status = NCM_STATUS_OK;
        /* Go to the next step */
        (*apply_step)++;
    }

    /* Don't need to wait for message */
    (*timeout) = 0;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_dhcp_step_start )
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    struct ncm_server_apply_list_context l_ctx;
    bool l_bool = true;
    NCM_LOG_FN_ENTRY("ncm_server_apply_dhcp_step_start");

    l_ctx.status = NCM_STATUS_OK;
    l_status = SYSTEMUTIL_DLIST_IsEmpty(conf->InterfaceList, &l_bool);
    if ((l_bool != true) &&
        (l_status == SYSTEMUTIL_STATUS_OK))
    {
        l_ctx.reference_list = (*current_conf)->InterfaceList;
        l_ctx.template_list = template_new_conf->InterfaceList;
        l_ctx.status_list = (*interface_status_list);
        l_ctx.ignore_error = s_ncm_dhcp_retry;
        l_ctx.dhcp_to_wait = &s_dhcp46_to_wait_nb;
        /* l_ctx.main_thr = main_thr; */
        l_ctx.ctx = ctx;
        l_status = SYSTEMUTIL_DLIST_Process(
                            conf->InterfaceList,
                            &l_ctx,
                            ncm_server_interface_systemutil_dhcp_start);
    }
    else
    {
        NCM_LOG_ERROR(("New interface list is empty."));
        l_status = NCM_STATUS_OK;
    }
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to try to start the DHCPv4 negotiation: %#lx.",
                    l_status));
    }
    else
    {
        if (l_ctx.status == NCM_STATUS_EXIST)
        {
            NCM_LOG_INFO(("A DHCPv4 has not been started "
                        "because the Ethernet cable is unplugged."));
            s_ncm_ignore_route_error = true;
        }
        else if (!SYSTEM_STATUS_IS_OK(l_ctx.status))
        {
            NCM_LOG_ERROR(("Failed to start the DHCPv4 negotiation: %#lx.",
                    l_ctx.status));
            l_status = l_ctx.status;
        }
        else
        {
            /* All is ok */
        }
    }
    if (SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_INFO(("Starting all required DHCPv4 negotiation."));
        l_status = NCM_STATUS_OK;
        /* Go to the next step */
        (*apply_step)++;
    }

    /* Don't need to wait for message */
    (*timeout) = 0;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_dhcp6_step_start )
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    struct ncm_server_apply_list_context l_ctx;
    bool l_bool = true;
    NCM_LOG_FN_ENTRY("ncm_server_apply_dhcp6_step_start");

    l_ctx.status = NCM_STATUS_OK;
    l_status = SYSTEMUTIL_DLIST_IsEmpty(conf->InterfaceList, &l_bool);
    if ((l_bool != true) &&
        (l_status == SYSTEMUTIL_STATUS_OK))
    {
        l_ctx.reference_list = (*current_conf)->InterfaceList;
        l_ctx.template_list = template_new_conf->InterfaceList;
        l_ctx.status_list = (*interface_status_list);
        l_ctx.ignore_error = s_ncm_dhcp_retry;
        l_ctx.dhcp_to_wait = &s_dhcp46_to_wait_nb;
        /* l_ctx.main_thr = main_thr; */
        l_ctx.ctx = ctx;
        l_status = SYSTEMUTIL_DLIST_Process(
                            conf->InterfaceList,
                            &l_ctx,
                            ncm_server_interface_systemutil_dhcp6_start);
    }
    else
    {
        NCM_LOG_ERROR(("New interface list is empty."));
        l_status = NCM_STATUS_OK;
    }
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to try to start the DHCPv6 negotiation: %#lx.",
                    l_status));
    }
    else
    {
        if (l_ctx.status == NCM_STATUS_EXIST)
        {
            NCM_LOG_INFO(("A DHCPv6 has not been started "
                        "because the Ethernet cable is unplugged."));
            s_ncm_ignore_route_error = true;
        }
        else if (!SYSTEM_STATUS_IS_OK(l_ctx.status))
        {
            NCM_LOG_ERROR(("Failed to start the DHCPv6 negotiation: %#lx.",
                    l_ctx.status));
            l_status = l_ctx.status;
        }
        else
        {
            /* All is ok */
        }
    }
    if (SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_INFO(("Starting all required DHCPv6 negotiation."));
        l_status = NCM_STATUS_OK;
        /* Go to the next step */
        (*apply_step)++;
    }

    /* Don't need to wait for message */
    (*timeout) = 0;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_dhcp46_step_start_to_wait )
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_apply_dhcp46_step_start_to_wait");

    (*timeout) = 0;

    if (s_dhcp46_to_wait_nb != 0)
    {
        int32_t l_ret = gettimeofday(&s_first_time, NULL);
        if (l_ret != 0)
        {
            NCM_LOG_ERROR(("gettimeofday error when initializing timeval before: %#lx",l_ret));
        }
        (*timeout) = s_ncm_dhcp_wait_time;
    }

    (*apply_step)++;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_dhcp46_step_end_to_wait )
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_apply_dhcp46_step_end_to_wait");

    /* Reset s_first_time */
    memset(&s_first_time, 0, sizeof(s_first_time));

    (*timeout) = 0;

    if ((s_ncm_dhcp_retry == false) && (s_dhcp46_to_wait_nb > 0))
    {
        l_status = NCM_STATUS_FAILURE;
        NCM_LOG_WARN(("DHCP retry is false and DHCP CB has been received with error or has not been called."));
    }
    else
    {
        (*apply_step)++;
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_ppp_step_open )
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_apply_ppp_step_open");

    /* Don't need to wait for message */
    (*timeout) = 0;

    if(conf->PPP_options != NULL)
    {
        if (ncm_server_ppp_compare_options(conf->PPP_options, (*current_conf)->PPP_options) == false)
        {
            ncm_server_ppp_conf_t *l_ppp_conf;

            ncm_server_ppp_mutex_lock();

            l_ppp_conf = ncm_server_ppp_get_conf(true);

            if (strlen(l_ppp_conf->interface) != 0U)
            {
                NCM_LOG_ERROR(("A PPP tunnel is opened when it should be closed!"));
                l_status = NCM_STATUS_ALREADY_DEFINED;
            }
            else
            {
                ncm_server_ppp_opt_t *l_ppp_options = conf->PPP_options;

                l_status = ncm_server_ppp_open(
                                (PPPD_TTYConfiguration *)(void *)l_ppp_options->tty_conf,
                                (PPPD_ChatConfiguration *)l_ppp_options->chat_conf,
                                (PPPD_UserConfiguration *)(void *)l_ppp_options->user_conf,
                                (PPPD_PPPConfiguration *)l_ppp_options->ppp_conf,
                                (PPPD_IPConfiguration *)l_ppp_options->ip_conf,
                                (PPPD_AppConfiguration *)l_ppp_options->app_conf,
                                &s_ppp_progress_cb,
                                (PPPD_PhoneNumbers *)(void *)l_ppp_options->phone_numbers,
                                l_ppp_options->is_prefix_used,
                                (PPPD_Baudrate)l_ppp_options->min_baudrate,
                                (PPPD_Baudrate)l_ppp_options->max_baudrate,
                                l_ppp_options->timeout,
                                l_ppp_conf->interface);

                if (SYSTEM_STATUS_IS_OK(l_status))
                {
                    /* if ((l_ppp_options->ip_conf->IPCPOptions & NCM_PPP_IPCP_DEFAULT_ROUTE)
                        != 0U) */
                    if (NCM_COMMON_BITFIELD_HAS_BIT_SET(l_ppp_options->ip_conf->IPCPOptions, NCM_PPP_IPCP_DEFAULT_ROUTE))
                    {
                        /* (*current_conf)->StateFlags |= NCM_SERVER_DEFAULT_ROUTE_PPP; */
                        NCM_COMMON_BITFIELD_SET_BIT((*current_conf)->StateFlags,  NCM_SERVER_DEFAULT_ROUTE_PPP);
                    }
                    if (NCM_COMMON_BITFIELD_HAS_BIT_SET(l_ppp_options->ip_conf->IPCPOptions, NCM_PPP_IPCP_DNS_SERVERS))
                    {
                        NCM_COMMON_BITFIELD_SET_BIT((*current_conf)->StateFlags,  NCM_SERVER_DNS_PPP);
                    }

                    (*timeout) = s_ncm_pppd_wait_time;
                }
            }
            ncm_server_ppp_mutex_unlock();
        }
        else
        {
            NCM_LOG_INFO(("PPP tunnel is already opened or don't need to be opened."));
        }
    }
    else
    {
        NCM_LOG_INFO(("PPP tunnel does not need to be opened."));
    }

    if (SYSTEM_STATUS_IS_OK(l_status))
    {
        /* Go to the next step */
        (*apply_step)++;
    }
    else
    {
        NCM_LOG_ERROR(("Failed to open PPP: %#lx.",
                    l_status));
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_ppp_step_wait )
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_ppp_conf_t *l_ppp_conf;

    NCM_LOG_FN_ENTRY("ncm_server_apply_ppp_step_wait");

    ncm_server_ppp_mutex_lock();

    l_ppp_conf = ncm_server_ppp_get_conf(false);

    if (l_ppp_conf != NULL)
    {
        if (l_ppp_conf->is_applied == true)
        {
            l_status = l_ppp_conf->result;
        }
        else
        {
            l_status = NCM_STATUS_PPP_TIMEOUT;
        }
    }
    ncm_server_ppp_mutex_unlock();

    if (SYSTEM_STATUS_IS_OK(l_status))
    {
        /* Go to the next step */
        (*apply_step)++;
    }
    else
    {
        NCM_LOG_ERROR(("The PPP fails: %#lx.",
                    l_status));
    }
    /* Don't need to wait for message */
    (*timeout) = 0;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_ppp_step_close )
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_apply_ppp_step_close");

    if (ncm_server_ppp_compare_options(conf->PPP_options, (*current_conf)->PPP_options) == false)
    {
        ncm_server_ppp_conf_t *l_ppp_conf;

        ncm_server_ppp_mutex_lock();

        l_ppp_conf = ncm_server_ppp_get_conf(false);

        if (l_ppp_conf != NULL)
        {
            if (strlen(l_ppp_conf->interface) == 0U)
            {
                NCM_LOG_ERROR(("No PPP tunnel is opened but PPP options are set on current config."));
                l_status = NCM_STATUS_NO_INTERFACE;
            }
            else
            {
                l_status = ncm_server_ppp_close(l_ppp_conf->interface);

                if (SYSTEM_STATUS_IS_OK(l_status))
                {
                    l_status = ncm_server_ppp_free_conf();

                    NCM_COMMON_BITFIELD_UNSET_BIT((*current_conf)->StateFlags, NCM_SERVER_DEFAULT_ROUTE_PPP);
                    NCM_COMMON_BITFIELD_UNSET_BIT((*current_conf)->StateFlags, NCM_SERVER_DEFAULT_ROUTE_PPP_V6);
                    NCM_COMMON_BITFIELD_UNSET_BIT((*current_conf)->StateFlags, NCM_SERVER_DNS_PPP);
                }
            }
        }
        else
        {
            NCM_LOG_INFO(("PPP tunnel has not yet been opened."));
        }
        ncm_server_ppp_mutex_unlock();
    }
    else
    {
        NCM_LOG_INFO(("PPP tunnel does not need to be closed."));
    }

    if (SYSTEM_STATUS_IS_OK(l_status))
    {
        /* Go to the next step */
        (*apply_step)++;
    }
    else
    {
        NCM_LOG_ERROR(("Failed to close PPP: %#lx.",
                    l_status));
    }

    /* Don't need to wait for message */
    (*timeout) = 0;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_autoconf_step_disable )
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_apply_autoconf_step_disable");

    l_status = ncm_server_conf_ip_autoconf_apply_disable(
            *interface_status_list,
            (*current_conf)->InterfaceList,
            conf->InterfaceList);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to apply the autoconf disable changes: %#lx.",
                            l_status));
        /* Don't need to wait for message. Go directly to fallback. */
        (*timeout) = 0;
        goto Error;

    }

    /* Go to the next step and no timeout. */
    (*apply_step)++;
    (*timeout) = 0;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_autoconf_step_enable )
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_apply_autoconf_step_enable");

    l_status = ncm_server_conf_ip_autoconf_apply_enable(
            *interface_status_list,
            (*current_conf)->InterfaceList,
            conf->InterfaceList);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to apply the autoconf enable changes: %#lx.",
                            l_status));
        /* Don't need to wait for message. Go directly to fallback. */
        (*timeout) = 0;
        goto Error;

    }

    /* Go to the next step and no timeout. */
    (*apply_step)++;
    (*timeout) = 0;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  This function processes the DHCP ALG configuration of the interfaces,
 * and apply the configuration when it changed.
 */
NCM_SERVER_APPLY_STEP_FUNCTION_PROTO(ncm_server_apply_dhcp_alg)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    bool          l_has_changed = false;

    NCM_LOG_FN_ENTRY("ncm_server_apply_dhcp_alg");


    /* By default, don't need to wait for message */
    (*timeout) = 0;

    l_status = ncm_server_conf_dhcp_alg_apply(
            *interface_status_list,
            (*current_conf)->InterfaceList,
            conf->InterfaceList,
            &l_has_changed);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to apply the DHCP ALG configuration: %#lx.",
                            l_status));
        goto Error;
    }

    if (l_has_changed)
    {
        NCM_IF_Name_t defaultIfName;
        bool l_isDHCPused = false;

        /*l_status = ncm_server_route_get_default_interface_name(
                conf->RouteList,
                defaultIfName);*/
        /*l_status = ncm_server_route_get_default_gateway_from_kernel(
                NULL,
                defaultIfName);*/
        l_status = ncm_server_main_get_default_lan_interface(defaultIfName);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to get the default LAN interface: %#lx.",
                                l_status));
            goto Error;
        }

        l_status = ncm_server_interface_is_dhcp_used(
                conf->InterfaceList,
                defaultIfName,
                &l_isDHCPused);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to retrieve DHCP used flag for LAN interface \"%s\": %#lx.",
                    defaultIfName,
                    l_status));
            goto Error;
        }

        /* If default LAN interface use DHCP, pause then restart DHCP client. */
        if (l_isDHCPused)
        {
            l_status = ncm_server_dhcp_pause(defaultIfName, false);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to pause DHCP on default LAN interface \"%s\": %#lx.",
                        defaultIfName,
                        l_status));
                goto Error;
            }

            /* Wait 30s after restarting the DHCP client to be sure that the Puma V has restarted */
            (*timeout) = NCM_SERVER_CONF_RENEW_DHCP_LEASES_TIMEOUT_MS + s_ncm_dhcp_wait_time;

            /* Go to the DHCP restart step after wait for the reboot of the PumaV */
            (*apply_step)++;
        }
        else
        {
            /* No DHCP used: skip the DHCP restart step. */
            (*apply_step) += 2U ;
        }
    }
    else
    {
        /* No change has been detected: skip the DHCP restart step. */
        (*apply_step) += 2U ;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  This function restart the DHCP client after the DHCP ALG server has been reconfigured.
 */
NCM_SERVER_APPLY_STEP_FUNCTION_PROTO(ncm_server_apply_dhcp_alg_step_restart_dhcp)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_IF_Name_t defaultIfName;
    bool l_isDHCPused = false;

    NCM_LOG_FN_ENTRY("ncm_server_apply_dhcp_alg_step_restart_dhcp");

    /*l_status = ncm_server_route_get_default_interface_name(
            conf->RouteList,
            defaultIfName);*/
    l_status = ncm_server_main_get_default_lan_interface(defaultIfName);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get the default LAN interface: %#lx.",
                            l_status));

        goto Error;
    }

    l_status = ncm_server_interface_is_dhcp_used(
            conf->InterfaceList,
            defaultIfName,
            &l_isDHCPused);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to retrieve DHCP used flag for LAN interface \"%s\": %#lx.",
                defaultIfName,
                l_status));

        goto Error;
    }

    /* If default LAN interface use DHCP, pause then restart DHCP client. */
    if (l_isDHCPused)
    {
        l_status = ncm_server_dhcp_restart(defaultIfName, false);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to restart DHCP on default LAN interface \"%s\": %#lx.",
                    defaultIfName,
                    l_status));

            goto Error;
        }
    }

    /* Go to the next step */
    (*apply_step)++;

Error:
    /* Don't need to wait for message */
    (*timeout) = 0;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  This function processes the WIFI configuration of the interfaces,
 * and apply the configuration when it changed.
 */
NCM_SERVER_APPLY_STEP_FUNCTION_PROTO(ncm_server_apply_wifi)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_apply_wifi");

    l_status = ncm_server_conf_wifi_apply(
            *interface_status_list,
            (*current_conf)->InterfaceList,
            conf->InterfaceList);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to apply the WIFI configuration: %#lx.",
                            l_status));
        /* Don't need to wait for message. Go directly to fallback */
        (*timeout) = 0;
    }
    else
    {
        /* Go to the next step and no timeout as no change has been detected */
        (*apply_step)++;
        (*timeout) = 0;
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

#ifdef MOCA_SUPPORTED
/*! @brief  This function processes the MoCA configuration of the interfaces,
 * and apply the configuration when it changed.
 */
NCM_SERVER_APPLY_STEP_FUNCTION_PROTO(ncm_server_apply_moca)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_apply_moca");

    l_status = ncm_server_conf_moca_apply(
            *interface_status_list,
            (*current_conf)->InterfaceList,
            conf->InterfaceList);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to apply the MoCA configuration: %#lx.",
                            l_status));
        /* Don't need to wait for message. Go directly to fallback */
        (*timeout) = 0;
    }
    else
    {
        /* Go to the next step and no timeout as no change has been detected */
        (*apply_step)++;
        (*timeout) = 0;
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_time )
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_apply_time");

    if (NULL == conf->timeConf)
    {
        /* Nothing to apply. Exit with success. */
        NCM_LOG_INFO(("No new Time config to apply."));
    }
    else
    {
        l_status = ncm_server_time_mng_set_config(conf->timeConf);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to apply the time configuration: %#lx.",
                                l_status));
            goto Error;
        }
    }

    /* Go to the next step */
    (*apply_step)++;

Error:
    /* Don't need to wait for message */
    (*timeout) = 0;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_intf_step_disable )
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_apply_intf_step_disable");

    l_status = ncm_server_conf_interface_apply_disable(
            *interface_status_list,
            (*current_conf)->InterfaceList,
            conf->InterfaceList);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to apply the interface disable configuration: %#lx.",
                            l_status));
        /* Don't need to wait for message. Go directly to fallback */
        (*timeout) = 0;
    }
    else
    {
        /* Go to the next step and no timeout as no change has been detected */
        (*apply_step)++;
        (*timeout) = 0;
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_intf_step_enable )
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_apply_intf_step_enable");

    l_status = ncm_server_conf_interface_apply_enable(
            *interface_status_list,
            (*current_conf)->InterfaceList,
            conf->InterfaceList);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to apply the interface enable configuration: %#lx.",
                            l_status));
        /* Don't need to wait for message. Go directly to fallback */
        (*timeout) = 0;
    }
    else
    {
        /* Go to the next step and no timeout as no change has been detected */
        (*apply_step)++;
        (*timeout) = 0;
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_apply_step_update_current(
        const SYSTEMUTIL_CTX_Context *ctx,
        SYSTEMUTIL_THR_Mutex_t *current_conf_mutex,
        ncm_server_network_conf **current_conf,
        const ncm_server_network_conf *conf,
        const ncm_server_network_conf *template_new_conf,
        const SYSTEMUTIL_DLIST_List_t *interface_status_list,
        const ncm_server_main_t       *main_thr,
        const SYSTEM_STATUS            apply_status,
        uint32_t *apply_step,
        int32_t *timeout)
{
    SYSTEM_STATUS       l_status = NCM_STATUS_OK;
    SYSTEM_STATUS       l_ret = NCM_STATUS_FAILURE;
    ncm_server_network_conf *l_p_current_conf = *current_conf;
    NCM_Configuration_t l_ConfName = l_p_current_conf->ConfName;

    NCM_LOG_FN_ENTRY("ncm_server_apply_step_update_current");
    /* First of all, lock the Current conf before updating it. */
    NCM_COMMON_LOCK_MUTEX(current_conf_mutex,"CurrentConfMutex");

    /*
     * Second, Erase the name of the conf to protect against using it.
     * Thus, the conf is locked.
     */
    l_p_current_conf->ConfName = NCM_CONFIG_LASTVALUE;

    l_ret = NCM_SERVER_CleanupConf(l_p_current_conf, l_ConfName);
    if (l_ret != NCM_STATUS_OK)
    {
        NCM_LOG_ERROR(("Error during the cleanup of the opened conf %s: %#x.",
                    NCM_COMMON_TRANSLATE_CONF_TO_STRING(l_ConfName), l_ret));
    }


    /* Update the network conf NCM_CONFIG_CURRENT */
    l_ret = ncm_network_config_alloc_and_copy(
                    *ctx,
                    conf,
                    current_conf);
    if (l_ret != NCM_STATUS_OK)
    {
        NCM_LOG_ERROR(("Failed to move the conf to apply \"%s\" into the running conf: %#x",
                    NCM_COMMON_TRANSLATE_CONF_TO_STRING(l_ConfName), l_ret));
        l_status = l_ret;
    }
    else
    {
        NCM_LOG_INFO(("The Running conf has been updated."));
    }

    if (NULL != (*current_conf))
    {
        /* Update the session ID and client IPC handle not copied */
        (*current_conf)->ClientIPCID = conf->ClientIPCID;
        (*current_conf)->ClientSessionID = conf->ClientSessionID;

        /* l_p_current_conf = *current_conf; */
        (*current_conf)->ConfName = NCM_CONFIG_CURRENT;
    }
    /* Unlock the current conf */
    NCM_COMMON_UNLOCK_MUTEX(current_conf_mutex,"CurrentConfMutex");

    /* Go to the next step */
    (*apply_step)++;

    /* Don't need to wait for message */
    (*timeout) = 0;
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_inform_main_thread_step )
{
    SYSTEM_STATUS             l_ret = NCM_STATUS_FAILURE;
    ncm_itc_msg_t           * l_apply_msg = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_apply_inform_main_thread_step");

    /* Now, send the message APPLY_DONE to the NCM_SERVER_MAIN thread. */
    l_apply_msg = NCM_SERVER_ALLOC(sizeof(*l_apply_msg));
    if (l_apply_msg == NULL)
    {
        NCM_LOG_ERROR(("Failed to allocate message ITC_APPLY_DONE to NCM SERVER."));
        (*timeout) = 1000;
        /* l_ret = NCM_STATUS_FAILURE; */
    }
    else
    {
#ifdef NCM_DEBUG_MEMORY
        NCM_LOG_INFO(("Allocated ITC message (sizeof(ncm_itc_msg_t)=%u) at address %#x.",
                sizeof(ncm_itc_msg_t),
                l_apply_msg));
#endif
        l_apply_msg->type = ITC_APPLY_DONE;
        l_apply_msg->data.apply_done.rtn_status =
                apply_status;
        l_apply_msg->data.apply_done.conf_applied =
                (void*)conf;
        l_ret = ncm_server_main_send(
                            main_thr,
                            l_apply_msg );
#ifdef NCM_DEBUG
        if (!SYSTEM_STATUS_IS_OK(l_ret))
        {
            NCM_LOG_ERROR(("Failed to send ITC_APPLY_DONE to NCM SERVER: %#lx.",
                        l_ret));
            (*timeout) = 1000;
        }
#endif /* NCM_DEBUG */
#ifdef DEBUG
        memset(l_apply_msg, 0, sizeof(*l_apply_msg));
#endif
        NCM_SERVER_FREE(l_apply_msg);
#ifdef DEBUG
        l_apply_msg = NULL;
#endif
    }

    /* Go to the next step */
    (*apply_step)++;
    if (SYSTEM_STATUS_IS_OK(l_ret))
    {
        /* Wait for message APPLY_DONE_ACK */
        (*timeout) = SYSTEMITC_API_PEND_FOREVER;
    }

    NCM_LOG_FN_EXIT(l_ret);
    return l_ret;
}


NCM_SERVER_APPLY_STEP_FUNCTION_PROTO( ncm_server_apply_abort_step )
{
    SYSTEM_STATUS   l_ret = NCM_STATUS_CONFIG_ABORTED;

    NCM_LOG_FN_ENTRY("ncm_server_apply_abort_step");

    /* Go to the step to start the fallback */
    (*apply_step) = NCM_SERVER_APPLY_START_STEP_INDEX;

    /* Don't need to wait for message */
    (*timeout) = 0;

    NCM_LOG_FN_EXIT(l_ret);
    return l_ret;
}

static void ncm_server_apply_init_static_variables(
        bool dhcp_retry,
        int32_t dhcp_wait_time,
        int32_t pppd_wait_time,
        PPPD_ReportCB ppp_callback,
        void *ppp_user_data)
{
    /* In case of DHCP failure, shall NCM let DHCP retry? */
    s_ncm_dhcp_retry = dhcp_retry;
    /* Set the timeout for DHCP */
    s_ncm_dhcp_wait_time = dhcp_wait_time;

    /* Set the timeout for PPPD */
    s_ncm_pppd_wait_time = pppd_wait_time;

    /* Set PPPD callback in static variable as it might be called even when the NCM apply thread is dead */
    s_ppp_progress_cb.ReportCB = ppp_callback;
    s_ppp_progress_cb.ReportUserData = ppp_user_data;

    s_ppp_progress_cb.StateCB = NULL;
    s_ppp_progress_cb.StateUserData = NULL;

    /* Set to 0 the number of waiting callback from DHCP, all family included. */
    s_dhcp46_to_wait_nb = 0;

    /*
     * In case of DHCP failure and NCM shall let DHCP retry,
     * shall NCM ignore the possible error of route additions?
     */
    s_ncm_ignore_route_error = false;
}

/* MAIN of the MODULE */

SYSTEM_STATUS ncm_server_apply_start(
        const ncm_server_apply_arg_t     * args,
        const SYSTEMUTIL_CTX_Context     * thr_ctx,
        ncm_server_thread_t             ** apply_thr
        )
{
    SYSTEM_STATUS       l_ret = NCM_STATUS_FAILURE;
    ncm_server_thread_t *l_apply_thr = NULL;
    NCM_LOG_FN_ENTRY("ncm_server_apply_start");

    l_ret = ncm_server_thread_create(
                    thr_ctx,
                    NCM_SERVER_APPLY_THREAD_NAME,
                    ncm_server_apply_main,
                    (void *)args,
                    &l_apply_thr);
    if ( !SYSTEM_STATUS_IS_OK(l_ret))
    {
        NCM_LOG_ERROR(("Unable to start \"%s\" thread: %#lx",
                    NCM_SERVER_APPLY_THREAD_NAME, l_ret));
        l_ret = NCM_STATUS_FAILURE;
        *apply_thr = NULL;
    }
    else
    {
        l_ret = NCM_STATUS_OK;
        *apply_thr = l_apply_thr;
    }

    NCM_LOG_FN_EXIT(l_ret);
    return l_ret;
}

static void *ncm_server_apply_main(void *args)
{
    ncm_server_thread_arg_t       * l_thr_args = args;
    ncm_server_apply_arg_t        * l_apply_args = l_thr_args->args;
    SYSTEM_STATUS                   l_ret = NCM_STATUS_FAILURE;
    SYSTEM_STATUS                   l_status = NCM_STATUS_OK;
    uint32_t                        l_apply_step = NCM_SERVER_APPLY_START_STEP_INDEX;
    bool                            l_continue = true;
    bool                            l_fallback = false;
    int32_t                         l_timeout = 0;
    ncm_server_network_conf        *l_conf_to_apply = l_apply_args->conf;
    ncm_itc_msg_t                   l_msg;

    NCM_LOG_FN_ENTRY("ncm_server_apply_main");

    memset(&s_first_time, 0, sizeof(s_first_time));
#ifndef DIAG_RELEASE
    s_ncm_apply_ID++;
#endif /* !DIAG_RELEASE */

    /* Initiate all static varaibles. */
    ncm_server_apply_init_static_variables(
            l_apply_args->dhcp_retry,
            l_apply_args->dhcp_wait_time,
            l_apply_args->pppd_wait_time,
            (PPPD_ReportCB)NCM_PPP_CallBack,
            NULL);

    while (l_continue)
    {
        l_ret = ncm_itc_receive( l_thr_args->itc,
                        &l_msg,
                        l_timeout);
        if ( SYSTEM_STATUS_IS_OK(l_ret) )
        {
            NCM_LOG_INFO(("received ITC message type:%d",
                        l_msg.type ));
            switch(l_msg.type)
            {
                case ITC_ABORT_APPLY:
                {
                    NCM_LOG_INFO(("received msg ITC_ABORT_APPLY"));

                    if ((l_fallback == false) && (l_apply_step < NCM_SERVER_APPLY_STEP_UPDATE_CURRENT_INDEX))
                    {
                        l_apply_step = NCM_SERVER_APPLY_ABORT_STEP_INDEX;
                    }
                    else
                    {
                        if (l_fallback == true)
                        {
                            NCM_LOG_INFO(("Fallback action in progress."));
                        }
                        else
                        {
                            NCM_LOG_INFO(("Too late to ABORT: the config has been applied."));
                        }
                    }
                    l_timeout = 0;
                    break;
                }
                case ITC_APPLY_DONE_ACK:
                {
                    NCM_LOG_INFO(("received msg ITC_APPLY_DONE_ACK"));
                    l_continue = false;
                    break;
                }
                case ITC_PPPD_CALLBACK:
                {
                    NCM_LOG_INFO(("received msg ITC_PPPD_CALLBACK on \"%s\" with status (%#lx)",
                                l_msg.data.pppd_callback.interface,
                                l_msg.data.pppd_callback.rtn_status));
                    if (l_apply_step != NCM_SERVER_APPLY_PPP_STEP_WAIT_INDEX)
                    {
                        if ((false == l_fallback) ||
                            (!SYSTEM_STATUS_IS_OK(l_msg.data.pppd_callback.rtn_status)))
                        {
                            NCM_LOG_WARN(("Unexpected PPP callback with status \"%#x\". Ignore it.",
                                        l_msg.data.pppd_callback.rtn_status));
                        }
                    }
                    else
                    {
                        l_timeout = 0;
                    }
                    break;
                }
                case ITC_DHCP_CALLBACK:
                {
                    ncm_server_interface *l_interface = NULL;
                    struct timeval l_current_time;

                    NCM_LOG_INFO(("received msg ITC_DHCP_CALLBACK on \"%s\"",
                                l_msg.data.dhcp_callback.interface));

                    if (l_apply_step < NCM_SERVER_APPLY_DHCP_STEP_START_TO_WAIT_INDEX)
                    {
                        NCM_LOG_INFO(("The DHCP callback comes too early."));
                        NCM_LOG_INFO(("It is probably due to a DHCP NCM has started in a previous apply."));
                        NCM_LOG_INFO(("So, ignore it."));
                        break;
                    }
                    if (s_ncm_dhcp_retry == true)
                    {
                        /* NCM shall let DHCP to retry. */
                        if (!SYSTEM_STATUS_IS_OK(l_msg.data.dhcp_callback.rtn_status))
                        {
                            /*
                             * The DHCP has failed so that NCM shall ignore
                             * the error during adding of routes.
                             */
                            s_ncm_ignore_route_error = true;
                        }
                        else
                        {
                            /* The DHCP has succeeded. */
                            if (l_apply_step > NCM_SERVER_APPLY_ROUTE_STEP_ADD_INDEX)
                            {
                                /*
                                 * The apply has already add the route.
                                 * So, try to add the missing routes.
                                 */
                                l_ret = ncm_server_route_add_missing_routes(
                                                    &(l_conf_to_apply->RouteList),
                                                    *(l_apply_args->ctx),
                                                    true,
                                                    l_apply_args->main_thr);
                                if (!SYSTEM_STATUS_IS_OK(l_ret))
                                {
                                    NCM_LOG_ERROR(("Failed to add the missing routes: %#lx.",
                                                l_ret));
                                }
                            }
                        }
                    }
                    /* As the DHCP has been started, the interface is UP */
                    l_interface = NCM_Find_interface_by_name(
                                    l_conf_to_apply->InterfaceList,
                                    l_msg.data.dhcp_callback.interface);

                    NCM_COMMON_ASSERT( l_interface != NULL );
                    /* The DHCP set the interface UP */
                    l_interface->Flags |= NCM_IF_FLAG_UP;

                    l_timeout = 0;
                    if ((s_ncm_dhcp_retry == false) && (!SYSTEM_STATUS_IS_OK(l_msg.data.dhcp_callback.rtn_status)))
                    {
                        /* Reset s_first_time */
                        memset(&s_first_time, 0, sizeof(s_first_time));
                    }
                    else
                    {
                        /* One dhcp less to wait */
                        s_dhcp46_to_wait_nb--;

                        memset(&l_current_time, 0, sizeof(l_current_time));

                        if ((memcmp(&s_first_time, &l_current_time, sizeof(s_first_time)) != 0) && (s_dhcp46_to_wait_nb != 0))
                        {
                            int32_t l_retval = gettimeofday(&l_current_time, NULL);
                            if (l_retval != 0)
                            {
                                NCM_LOG_ERROR(("gettimeofday error when initializing timeval before: %#lx",l_retval));
                            }

                            /* Recalculate the timeout */
                            l_timeout = s_ncm_dhcp_wait_time
                                        - (((l_current_time.tv_sec*1000) + (l_current_time.tv_usec/1000))
                                        -((s_first_time.tv_sec*1000) + (s_first_time.tv_usec/1000)));
                        }
                    }
                    break;
                }
                case ITC_NO_MESSAGE:
                {
                    NCM_LOG_INFO(("timeout."));
                    if (s_ncm_server_apply_step_function_table[l_apply_step] != NULL)
                    {
                        NCM_LOG_INFO(("Let's do the step N#%u of apply_id: %u.", l_apply_step, s_ncm_apply_ID));
                        l_ret = s_ncm_server_apply_step_function_table[l_apply_step](
                                            l_apply_args->ctx,
                                            l_apply_args->current_conf_mutex,
                                            l_apply_args->current_conf,
                                            l_conf_to_apply,
                                            l_apply_args->template_conf,
                                            l_apply_args->current_interface_status,
                                            l_apply_args->main_thr,
                                            l_status,
                                            &l_apply_step,
                                            &l_timeout);
                        if ( !SYSTEM_STATUS_IS_OK(l_ret)
                             && (l_apply_step < NCM_SERVER_APPLY_STEP_UPDATE_CURRENT_INDEX))
                        {
                            if (l_fallback == false)
                            {
                                /* First of all, log the error. */
                                NCM_LOG_ERROR(("The configuration application N#%u has failed at step N#%u: %#lx.",
                                            s_ncm_apply_ID, l_apply_step, l_ret));
                                NCM_LOG_ERROR(("Fall back on the last status."));
                                NCM_LOG_ERROR(("Apply the last running configuration."));
                                /* Secondly, update the global status. */
                                l_status = l_ret;

                                /* Start the application at the first step. */
                                l_apply_step = NCM_SERVER_APPLY_START_STEP_INDEX;
                                /* To avoid to try more than twice a fallback. */
                                l_fallback = true;

                                /* Initiate all static varaibles. */
                                ncm_server_apply_init_static_variables(
                                        l_apply_args->dhcp_retry,
                                        l_apply_args->dhcp_wait_time,
                                        l_apply_args->pppd_wait_time,
                                        (PPPD_ReportCB)NCM_PPP_CallBack,
                                        NULL);

                                if (NULL != *(l_apply_args->current_conf))
                                {
                                    /* Save the old conf to apply. */
                                    l_conf_to_apply = *(l_apply_args->current_conf);
                                    /*
                                     * Restore the true name of the conf to apply in order
                                     * to allow to unlock not current conf at this end.
                                     */
                                    l_conf_to_apply->ConfName = l_apply_args->conf->ConfName;
                                }
                            }
                            else
                            {
                                NCM_LOG_FATAL(("FALL BACK ACTION OF CONFIGURATION APPLICATION N#%u FAILED.", s_ncm_apply_ID));
                                NCM_LOG_FATAL(("FAILED TO APPLY THE LAST RUNNING CONFIGURATION AT STEP N#%u: %#lx.",
                                            l_apply_step, l_ret));
                                NCM_LOG_FATAL(("STOP THE APPLY ACTION AT THIS STEP."));
                                /* Jump directly at the step to inform the NCM client of the apply status. */
                                l_apply_step = NCM_SERVER_APPLY_INFORM_MAIN_THREAD_INDEX;

                                /* We don't need the current configuration built during the last fall back. */
                                l_ret = NCM_SERVER_FreeConf(l_conf_to_apply);
                                if (!SYSTEM_STATUS_IS_OK(l_ret))
                                {
                                    NCM_LOG_FATAL(("FAILED TO FREE THE OLD CURRENT CONF: %#lx",
                                                l_ret));
                                }
                                /*
                                 * Restore the conf to apply in order to inform
                                 * the NCM client about the failure.
                                 */
                                l_conf_to_apply = l_apply_args->conf;
                                /* We don't need the first current configuration. */
                                l_ret = NCM_SERVER_FreeConf(*(l_apply_args->current_conf));
                                if (!SYSTEM_STATUS_IS_OK(l_ret))
                                {
                                    NCM_LOG_FATAL(("FAILED TO FREE THE CURRENT CONF: %#lx",
                                                l_ret));
                                }
                                /* *(l_apply_args->current_conf) = NULL; Done just after */
                            }
                            /*
                             * Lock of the current conf!
                             */
                            NCM_COMMON_LOCK_MUTEX(l_apply_args->current_conf_mutex,"CurrentConfMutex");

                            *(l_apply_args->current_conf) = NULL;

                            /*
                             * Update the Current Conf (and the interface status list)
                             * before applying.
                             */
                            l_ret = ncm_config_retrieve_running(
                                    *(l_apply_args->ctx),
                                    l_apply_args->current_interface_status,
                                    l_apply_args->current_conf);
                            if (!SYSTEM_STATUS_IS_OK(l_ret))
                            {
                                NCM_LOG_FATAL(("FALL BACK ACTION OF CONFIGURATION APPLICATION N#%u FAILED.", s_ncm_apply_ID));
                                NCM_LOG_FATAL(("FAILED TO GET THE RUNNING CONFIGURATION: %#lx.",
                                            l_ret));
                                NCM_LOG_FATAL(("STOP THE APPLY ACTION AT THIS STEP."));
                                /* Jump directly at the step to inform the NCM client of the apply status. */
                                l_apply_step = NCM_SERVER_APPLY_INFORM_MAIN_THREAD_INDEX;
                                /*
                                 * If the problem is about not enough memory,
                                 * we try to free memory and to get again the running conf.
                                 */
                                if (l_conf_to_apply != NULL)
                                {
                                    l_ret = NCM_SERVER_FreeConf(l_conf_to_apply);
                                    if (SYSTEM_STATUS_IS_OK(l_ret))
                                    {
                                        /*
                                         * Restore the conf to apply in order
                                         * to inform the NCM client about the failure.
                                         */
                                        l_conf_to_apply = l_apply_args->conf;
                                        /* Try again to restore the current conf. */
                                        l_ret = ncm_config_retrieve_running(
                                                            *(l_apply_args->ctx),
                                                            l_apply_args->current_interface_status,
                                                            l_apply_args->current_conf);
                                        if (!SYSTEM_STATUS_IS_OK(l_ret))
                                        {
                                            NCM_LOG_FATAL(("FAILED TO UPDATE THE CURRENT CONFIGURATION: %#lx.",
                                                        l_ret));
                                        }
                                    }
                                    else
                                    {
                                        NCM_LOG_FATAL(("FAILED TO FREE THE OLD CURRENT CONF: %#lx",
                                                    l_ret));
                                    }
                                }
                            }
                            NCM_COMMON_UNLOCK_MUTEX(l_apply_args->current_conf_mutex,"CurrentConfMutex");

                            /* Lock the current conf */
                            if ((l_apply_args->current_conf != NULL) &&
                                ((*l_apply_args->current_conf) != NULL))
                            {
                                (*(l_apply_args->current_conf))->ClientIPCID =
                                    l_apply_args->conf->ClientIPCID;
                                (*(l_apply_args->current_conf))->ClientSessionID =
                                    l_apply_args->conf->ClientSessionID;
                            }
                        }
                    }
                    else
                    {
                        /* Wait for the APPLY_DONE_ACK ITC message */
                        l_timeout = SYSTEMITC_API_PEND_FOREVER;
                    }
                    break;
                }
                default:
                {
                    NCM_LOG_WARN(("Ignore the following msg type: %#lx.",
                                l_msg.type));
                    break;
                }
            }
        }
        else
        {
            NCM_LOG_ERROR(("Failed to get the ITC message: %#lx",
                        l_ret));
            l_status = l_ret;
        }
    }
    /*
     * In all cases, if the l_conf_to_apply != l_apply_args->conf,
     * the l_conf_to_apply shall be freed. It occurs especially
     * during the fallback mechanism.
     */
    if (l_conf_to_apply != l_apply_args->conf)
    {
        NCM_LOG_INFO(("Freeing the internal configuration to apply."));
        l_ret = NCM_SERVER_FreeConf(l_conf_to_apply);
        if (!SYSTEM_STATUS_IS_OK(l_ret))
        {
            NCM_LOG_ERROR(("Failed to free the internal configuration to apply: %#lx.",
                        l_conf_to_apply));
        }
        l_conf_to_apply = NULL;
    }
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Apply N#%u failed : %#lx.", s_ncm_apply_ID, l_status));
    }
    else
    {
        NCM_LOG_INFO(("Apply N#%u succeeds.", s_ncm_apply_ID));
    }

    /* Free the arguments of the apply */
    memset(l_apply_args, 0, sizeof(*l_apply_args));
    NCM_SERVER_FREE(l_apply_args);
    l_apply_args = NULL;

    /* Free the arguments of this thread */
    memset(l_thr_args, 0, sizeof(*l_thr_args));
    NCM_SERVER_FREE(l_thr_args);
    l_thr_args = NULL;

    NCM_LOG_FN_EXIT( l_status );
    SYSTEMUTIL_THR_Exit( NULL );
    return NULL;
}

/*
 * When the thread will be joinable,
 * and the thread send a itc APPLY_DONE message.
 */
SYSTEM_STATUS ncm_server_apply_stop(
    ncm_server_thread_t             *apply_thr)
{
    SYSTEM_STATUS l_status = NCM_STATUS_FAILURE;
    NCM_LOG_FN_ENTRY("ncm_server_apply_stop");

    l_status = ncm_server_thread_destroy(
                    apply_thr);
    if ( ! SYSTEM_STATUS_IS_OK(l_status) )
    {
        NCM_LOG_FATAL(("Failed to destroy the \"%s\" "
                    "thread : %#x.",
                    NCM_SERVER_APPLY_THREAD_NAME,
                    l_status));
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
