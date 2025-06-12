/**
 * @file       IPHelperRouteLnx.c
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2005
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
 * @endverbatim
 *
 * @project             $project $
 * @component           $component $
 * @interface           $filename$
 * @identifier          $id   $
 * @creation            $date $
 * @author              $author $
 * @version             $revision $
 * @modification        $author:$$date:$$modtime:$
 *
 * @brief       IPHELPER LIB ROUTE functions
 */

#include <net/if.h>
#include <errno.h>
#include <nds/xnet.h>
#include <string.h>
#include <linux/types.h>
#include <linux/rtnetlink.h>
/* Main include for this library */
#include <IPHelperInt.h>
#include <IPHelperMsgSocketLnx.h>

struct xnet_route_args
{
    uint32_t            route_nb;
    uint32_t            numEntries;
    uint32_t            tabFilter;
    XNetRouteEntry      *tabEntries;
    sa_family_t         family;
};

/*********************/
/****** DEFINE *******/
/*********************/
#define RTM_CHGROUTE            (RTM_BASE+11)

/*********************/
/****** STATIC *******/
/*********************/
static int8_t xnet_parse_rtmsg(
        const struct nlmsghdr * const p_h,
        XNetRouteEntry * const routeEntry,
        uint32_t filter);

static void xnet_copy_LnxRoute_to_XNetRouteEntry (
        const struct nlmsghdr *msghdr,
        void *args);

static uint32_t xnet_translate_type_from_nds_to_netlink(uint32_t nds_type);

uint32_t xnet_translate_type_from_netlink_to_nds(uint32_t nl_type);

int32_t xnet_route_change_entry(const XNetRouteEntry * const routeEntry);

#ifdef _NETWORK_HELPER_DEBUG
void print_XNetRouteEntryEx(XNetRouteEntryEx *routeEntry);
#endif

/*********************************/
/*** STATIC OR DEBUG VARIABLES ***/
/*********************************/
/* Is the library initialized ? */
static int32_t s_IPHelperRouteInitialized = 0;


/*****************************************************************/
/*   P R I V A T E   I P   H E L P E R   I N T E R F A C E       */
/*****************************************************************/
/* Initialize the Route Managment part */
int32_t IPHelperRouteInit(void)
{
    IPLIB_ENTER(MESSAGE, ("IPHelperRouteInit"));

    if (s_IPHelperRouteInitialized <= 0)
    {
        xnet_socket_message_initialize();

        IPLIB_MESSAGE(("IP Helper Route Library initialized(%li).\n",
                    s_IPHelperRouteInitialized));
    }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    else
        IPLIB_MESSAGE(("IP Helper Route Library already initialized(%li).\n",
                    s_IPHelperRouteInitialized));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
    s_IPHelperRouteInitialized++;

    IPLIB_RETURN(MESSAGE, 0);
}

/* Termniate the Route Managment part */
int32_t IPHelperRouteTerm(void)
{
    IPLIB_ENTER(MESSAGE, ("IPHelperRouteTerm"));

    if (s_IPHelperRouteInitialized > 0)
    {
        xnet_socket_message_terminate();

        s_IPHelperRouteInitialized--;

        IPLIB_MESSAGE(("IP Helper Route Library terminated(%li).\n",
                      s_IPHelperRouteInitialized));
    }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    else
        IPLIB_MESSAGE(("IP Helper Route Library not yet initialized(%li).\n",
                    s_IPHelperRouteInitialized));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
    IPLIB_RETURN(MESSAGE, 0);
}

static uint32_t xnet_translate_type_from_nds_to_netlink(uint32_t nds_type)
{
    int32_t nl_type = 0;
    IPLIB_ENTER(TRACE, ("xnet_translate_type_from_nds_to_netlink"));
    switch (nds_type)
    {
        case XNET_ROUTE_TYPE_PROHIBIT:
        {
            nl_type = RTN_PROHIBIT;
            break;
        }
        case XNET_ROUTE_TYPE_BLACKHOLE:
        {
            nl_type = RTN_BLACKHOLE;
            break;
        }
        case XNET_ROUTE_TYPE_BROADCAST:
        {
            nl_type = RTN_BROADCAST;
            break;
        }
        case XNET_ROUTE_TYPE_MULTICAST:
        {
            nl_type = RTN_MULTICAST;
            break;
        }
        case XNET_ROUTE_TYPE_UNREACH:
        {
            nl_type = RTN_UNREACHABLE;
            break;
        }
        case 0:
        {
            nl_type = RTN_UNICAST;
            break;
        }
        default:
        {
            nl_type = RTN_UNSPEC;
            IPLIB_ERROR(("Unknown nds type (%#x).\n", nds_type));
            break;
        }
    }
    IPLIB_TRACE(("NDS type : %#x.\n", nds_type));
    IPLIB_TRACE(("Translated Netlink type : %#x.\n", nl_type));
    IPLIB_RETURN(TRACE, (uint32_t)nl_type);
}

uint32_t xnet_translate_type_from_netlink_to_nds(uint32_t nl_type)
{
    uint32_t nds_type = 0U;
    IPLIB_ENTER(TRACE, ("xnet_translate_type_from_netlink_to_nds"));
    switch (nl_type)
    {
        case RTN_PROHIBIT:
        {
            nds_type = XNET_ROUTE_TYPE_PROHIBIT;
            break;
        }
        case RTN_BLACKHOLE:
        {
            nds_type = XNET_ROUTE_TYPE_BLACKHOLE;
            break;
        }
        case RTN_BROADCAST:
        {
            nds_type = XNET_ROUTE_TYPE_BROADCAST;
            break;
        }
        case RTN_MULTICAST:
        {
            nds_type = XNET_ROUTE_TYPE_MULTICAST;
            break;
        }
        case RTN_UNREACHABLE:
        {
            nds_type = XNET_ROUTE_TYPE_UNREACH;
            break;
        }
        case RTN_UNICAST:
        {
            nds_type = 0U;
            break;
        }
        case RTN_LOCAL:
        case RTN_ANYCAST:
        case RTN_THROW:
        case RTN_NAT:
        case RTN_XRESOLVE:
        {
            nds_type = 0U;
            IPLIB_TRACE(("Unwanted netlink type (%#x). Ignore it.\n", nl_type));
            break;
        }
        default:
        {
            nds_type = 0U;
            IPLIB_TRACE(("Unknown netlink type (%#x).\n", nl_type));
            break;
        }
    }
    IPLIB_TRACE(("Netlink type : %#x.\n", nl_type));
    IPLIB_TRACE(("Translated NDS type : %#x.\n", nds_type));
    IPLIB_RETURN(TRACE, nds_type);
}


static int8_t xnet_parse_rtmsg(
        const struct nlmsghdr * const p_h,
        XNetRouteEntry * const routeEntry,
        uint32_t filter)
{
    int8_t l_ret = 0;
    int32_t l_len = 0;
    struct rtmsg *l_rtm = NULL;
    struct rtattr *l_rta = NULL;
    IPLIB_ENTER(TRACE, ("xnet_parse_rtmsg"));

    if ((p_h->nlmsg_type != (uint32_t)RTM_NEWROUTE) && 
        (p_h->nlmsg_type != (uint32_t)RTM_DELROUTE))
    {
        IPLIB_MESSAGE(("Bad message type.\n"));
        l_ret = -1;
        goto end;
    }
    if (p_h->nlmsg_len < (sizeof(struct nlmsghdr) + sizeof(struct rtmsg)))
    {
        IPLIB_ERROR(("Message too short.\n"));
        l_ret = -1;
        goto end;
    }
    l_rtm = NLMSG_DATA(p_h);
    if (l_rtm->rtm_table != (unsigned char)RT_TABLE_MAIN)
    {
        IPLIB_MESSAGE(("Unexpected table entry: %u. Ignore.\n",
                    l_rtm->rtm_table));
        l_ret = -1;
        goto end;
    }
    /* Ignore unsupported route type */
    if ((l_rtm->rtm_type != (uint32_t)RTN_UNICAST) &&
        (l_rtm->rtm_type != (uint32_t)RTN_LOCAL) &&
        (l_rtm->rtm_type != (uint32_t)RTN_BROADCAST) &&
        (l_rtm->rtm_type != (uint32_t)RTN_ANYCAST) &&
        (l_rtm->rtm_type != (uint32_t)RTN_MULTICAST) &&
        (l_rtm->rtm_type != (uint32_t)RTN_BLACKHOLE) &&
        (l_rtm->rtm_type != (uint32_t)RTN_UNREACHABLE) &&
        (l_rtm->rtm_type != (uint32_t)RTN_PROHIBIT))
    {
        IPLIB_MESSAGE(("Unsupported route type. Ignore.\n"));
        l_ret = -1;
        goto end;
    }
    /*
     * Even if we query IPv6 entries only, the IPv4 routes are dumped too.
     * So, we ignore the route with a different family than the wanted one.
     * Indeed, before calling this function, the caller must set the wanted
     * family in the ss_family of the routeEntry.
     */
    if (l_rtm->rtm_family != routeEntry->destination.ss_family)
    {
        IPLIB_MESSAGE(("Bad route family (%u != %u). Ignore.\n",
                    l_rtm->rtm_family,
                    routeEntry->destination.ss_family));
        l_ret = -1;
        goto end;
    }
    /* Ignore unreachable route if filter wants */
    if ((filter & (XNET_FILTER_REACHABLE_ENTRIES)) == XNET_FILTER_REACHABLE_ENTRIES)
    {
        if ((l_rtm->rtm_type == (uint32_t)RTN_BLACKHOLE) ||
            (l_rtm->rtm_type == (uint32_t)RTN_UNREACHABLE) ||
            (l_rtm->rtm_type == (uint32_t)RTN_PROHIBIT))
        {
            IPLIB_MESSAGE(("Unwanted unreachable route. Ignore.\n"));
            l_ret = -1;
            goto end;
        }
    }
    /*
     * Now, the route is accepted.
     * So, the following instruction is to translate
     * the route came from the netlink socket to
     * the route for the client.
     */
    memset(routeEntry, 0, sizeof(*routeEntry));
    /* Get the type of the route */
    routeEntry->type = xnet_translate_type_from_netlink_to_nds((uint32_t)l_rtm->rtm_type);
    switch(l_rtm->rtm_family)
    {
        case AF_INET:
        {
            /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
            struct sockaddr_in *sin =
                (struct sockaddr_in *)&routeEntry->destination;
            /*lint -restore */
            /* First of all, initialize Destination family */
            sin->sin_family = l_rtm->rtm_family;
            if (l_rtm->rtm_dst_len != 32U)
            {
                /* Secondly, fill the netmask */
                /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
                sin = (struct sockaddr_in *)&routeEntry->netmask;
                /*lint -restore */
                sin->sin_family = l_rtm->rtm_family;
                if (xnet_translate_prefix_to_netmask(l_rtm->rtm_dst_len, &routeEntry->netmask) < 0)
                {
                    IPLIB_ERROR(("Can't parse the prefix length.\n"));
                    l_ret = -1;
                }
                routeEntry->flags |= XNET_ROUTE_FLAG_NET;
            }
            else
            {
                routeEntry->flags |= XNET_ROUTE_FLAG_HOST;
            }
            break;
        }
        case AF_INET6:
        {
            /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
            struct sockaddr_in6 *sin6 =
                (struct sockaddr_in6 *)&routeEntry->destination;
            /*lint -restore */
            /* First of all, initialize destination family */
            sin6->sin6_family = l_rtm->rtm_family;
            if (l_rtm->rtm_dst_len != 128U)
            {
                /* Secondly, fill the netmask */
                /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
                sin6 = (struct sockaddr_in6 *)&routeEntry->netmask;
                /*lint -restore */
                sin6->sin6_family = l_rtm->rtm_family;
                if (xnet_translate_prefix_to_netmask(l_rtm->rtm_dst_len, &routeEntry->netmask) < 0)
                {
                    IPLIB_ERROR(("Can't parse the prefix length.\n"));
                    l_ret = -1;
                }
                routeEntry->flags |= XNET_ROUTE_FLAG_NET;
            }
            else
            {
                routeEntry->flags |= XNET_ROUTE_FLAG_HOST;
            }
            break;
        }
        default:
        {
            IPLIB_MESSAGE(("Unsupported route family. Ignore.\n"));
            l_ret = -1;
            goto end;
        }
    }
    l_len = NLMSG_PAYLOAD(p_h, sizeof(struct rtmsg));
    for(l_rta = RTM_RTA(l_rtm);
        RTA_OK(l_rta,l_len);
        l_rta = RTA_NEXT(l_rta, l_len))
    {
        switch(l_rta->rta_type)
        {
            case RTA_DST:
            {
                switch (l_rtm->rtm_family)
                {
                    case AF_INET:
                    {
                        /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
                        struct sockaddr_in *sin =
                            (struct sockaddr_in *)&routeEntry->destination;
                        /*lint -restore */
                        sin->sin_family = l_rtm->rtm_family;
                        memcpy(&(sin->sin_addr), RTA_DATA(l_rta), sizeof(sin->sin_addr));
                        break;
                    }
                    case AF_INET6:
                    {
                        /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
                        struct sockaddr_in6 *sin6 =
                            (struct sockaddr_in6 *)&routeEntry->destination;
                        /*lint -restore */
                        sin6->sin6_family = l_rtm->rtm_family;
                        memcpy(&(sin6->sin6_addr), RTA_DATA(l_rta), sizeof(sin6->sin6_addr));
                        break;
                    }
                    default:
                    {
                        /* MISRA happy */
                    }
                }
                break;
            }
            case RTA_OIF:
            {
                if (if_indextoname(*(uint32_t *)RTA_DATA(l_rta),
                                   (char *)routeEntry->interface) == NULL)
                {
                    KEEP_FIRST_ERRNO();
                    IPLIB_ERROR(("Can't find the interface name of this index (%u).\n",
                                *(uint32_t *)RTA_DATA(l_rta)));
                    l_ret = -1;
                    memset(routeEntry->interface, 0, sizeof(routeEntry->interface));
                    break;
                }
                /* For unknown reason, the errno = 124 after calling if_indextoname on SAM_BCM_..._DARWIN_OX */
                errno = 0;
                KEEP_FIRST_ERRNO();
                routeEntry->flags |= XNET_ROUTE_FLAG_INTERFACE;
                break;
            }
            case RTA_GATEWAY:
            {
                switch (l_rtm->rtm_family)
                {
                    case AF_INET:
                    {
                        /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
                        struct sockaddr_in *sin =
                            (struct sockaddr_in *)&routeEntry->gateway;
                        /*lint -restore */
                        sin->sin_family = l_rtm->rtm_family;
                        memcpy(&(sin->sin_addr),
                                RTA_DATA(l_rta),
                                sizeof(sin->sin_addr));
                        break;
                    }
                    case AF_INET6:
                    {
                        /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
                        struct sockaddr_in6 *sin6 =
                            (struct sockaddr_in6 *)&routeEntry->gateway;
                        /*lint -restore */
                        sin6->sin6_family = l_rtm->rtm_family;
                        memcpy(&(sin6->sin6_addr),
                                RTA_DATA(l_rta),
                                sizeof(sin6->sin6_addr));
                        break;
                    }
                    default:
                    {
                        /* MISRA happy */
                    }
                }
                routeEntry->flags |= XNET_ROUTE_FLAG_GATEWAY;
                break;
            }
#if 0 /* SMA REMOVE FROM ICD Issue2 */
            case RTA_PRIORITY:
            {
                routeEntry->Metric = *(uint32_t *)RTA_DATA(l_rta);
                routeEntry->flags |= XNET_ROUTE_FLAG_METRIC;
                break;
            }
#endif /* SMA REMOVE FROM ICD Issue2 */
            case RTA_METRICS:
            {
                struct rtattr *l_subrta = RTA_DATA(l_rta);
                int32_t l_rta_len = RTA_PAYLOAD(l_rta);
                for(l_subrta = RTA_DATA(l_rta);
                    l_rta_len > (int32_t)sizeof(struct rtattr);
                    l_subrta = RTA_NEXT(l_subrta, l_rta_len))
                {
                    switch (l_subrta->rta_type)
                    {
                        case RTAX_MTU:
                        {
                            /* Get the MTU of the route */
                            routeEntry->MTU = *(uint32_t *)RTA_DATA(l_subrta);
                            routeEntry->flags |= XNET_ROUTE_FLAG_MTU;
                            break;
                        }
                        case RTAX_RTT:
                        {
                            /* Get the Initial Round-Trip Time of the route */
                            routeEntry->initialRTT = *(uint32_t *)RTA_DATA(l_subrta);
                            routeEntry->flags |= XNET_ROUTE_FLAG_IRTT;
                            break;
                        }
                        default:
                        {
                            /* MISRA happy */
                        }
                    }
                }
                break;
            }
            default:
            {
                /* MISRA happy */
            }
        }
    }
end:
    IPLIB_RETURN(TRACE, l_ret);
}

static int32_t xnet_route_adddel_entry(
        int                     action,
        const XNetRouteEntry    *routeEntry)
{
    int32_t l_ret = 0;
    int8_t ignore_next_hop = 0;
    struct sockaddr_nl l_dst;
    nl_handle nl_h;
    struct xnet_nlmsg *l_req = NULL;

    IPLIB_ENTER(MESSAGE, ("xnet_route_adddel_entry"));

    memset(&nl_h, 0, sizeof(nl_h));
    nl_h.fd = -1; /* This structure is completely initialized by IPHelperMsgSocketOpen */
    /*
     *  Open a netlink socket
     *  XXX: Maybe the groups should be null
     */
    switch (routeEntry->destination.ss_family)
    {
        case AF_INET:
        {
            if (IPHelperMsgSocketOpen(&nl_h, (uint32_t)RTMGRP_IPV4_ROUTE) < 0)
            {
                IPLIB_ERROR(("Unexpected error from IPHelperMsgSocketOpen.\n"));
                /* errno = -1; / * Don't change errno  * / */
                l_ret = -1;
                goto end;
            }
            break;
        }
        case AF_INET6:
        {
            if (IPHelperMsgSocketOpen(&nl_h, (uint32_t)RTMGRP_IPV6_ROUTE) < 0)
            {
                IPLIB_ERROR(("Unexpected error from IPHelperMsgSocketOpen.\n"));
                /* errno = -1; / * Don't change errno  * / */
                l_ret = -1;
                goto end;
            }
            break;
        }
        default:
        {
            IPLIB_ERROR(("Unsupported family for destination.\n"));
#ifdef _NETWORK_HELPER_DEBUG
            errno = EINVAL;
#endif
            l_ret = -1;
            goto end;
        }
    }

    l_req = (struct xnet_nlmsg *)IPLIB_MALLOC(sizeof(*l_req));
    if (l_req == NULL)
    {
        IPLIB_ERROR(("Can't allocate the netlink message.\n"));
        errno = ENOMEM;
        l_ret = -1;
        goto end;
    }
    /* Fill the header struct of the message */
    memset(l_req, 0, sizeof(*l_req));
    l_req->hdr.nlmsg_len = NLMSG_LENGTH(sizeof(struct rtmsg));
    l_req->hdr.nlmsg_type = (uint16_t)action; /* RTM_NEWROUTE | RTM_DELROUTE */
    l_req->hdr.nlmsg_pid = nl_h.src.nl_pid;
    l_req->hdr.nlmsg_seq = (nl_h.seq = ++s_IPHelperSeqNumber);
    /* Fill the route struct of the message */
    l_req->msg_u.rt.rtm_family = (unsigned char)routeEntry->destination.ss_family;
    l_req->msg_u.rt.rtm_table = (unsigned char)RT_TABLE_MAIN;
    l_req->hdr.nlmsg_flags = (uint16_t)NLM_F_REQUEST |(uint16_t)NLM_F_ACK;
    switch (action)
    {
        case RTM_NEWROUTE:
        {
            l_req->hdr.nlmsg_flags |= (uint16_t)NLM_F_CREATE |(uint16_t)NLM_F_EXCL;
#if 1 /* SMA TRY */
            l_req->msg_u.rt.rtm_protocol = (unsigned char)RTPROT_STATIC;
#else
            /* In "ip" commands, the protocol is set to RTPROT_BOOT */
            l_req->msg_u.rt.rtm_protocol = (unsigned char)RTPROT_BOOT;
#endif
            break;
        }
        case RTM_CHGROUTE:
        {
            l_req->hdr.nlmsg_flags |= (uint16_t)NLM_F_REPLACE;
            /* As RTM_CHGROUTE is not a real type change it to the right */
            l_req->hdr.nlmsg_type = (uint16_t)RTM_NEWROUTE;
#if 1 /* SMA TRY */
            l_req->msg_u.rt.rtm_protocol = 0U;
#else
            /* In "ip" commands, the protocol is set to RTPROT_BOOT */
            l_req->msg_u.rt.rtm_protocol = RTPROT_BOOT;
#endif
            break;
        }
        case RTM_DELROUTE:
        {
            l_req->msg_u.rt.rtm_protocol = 0U;
            break;
        }
        default:
        {
            IPLIB_ERROR(("Operation not yet supported.\n"));
            errno = EOPNOTSUPP;
            l_ret = -1;
            goto end;
        }
    }
#if 0 /* SMA TRY */
    l_req->msg_u.rt.rtm_type = (unsigned char)RTN_UNICAST; /* RTN_BROADCAST */
#else
    l_req->msg_u.rt.rtm_type = (unsigned char)xnet_translate_type_from_nds_to_netlink(routeEntry->type);
#endif
    /*
     * The kernel refuses the gateway and the interface
     * if the route type is prohibit, blackhole or unreachable.
     */
    if ((routeEntry->type == XNET_ROUTE_TYPE_PROHIBIT) ||
        (routeEntry->type == XNET_ROUTE_TYPE_BLACKHOLE) ||
        (routeEntry->type == XNET_ROUTE_TYPE_UNREACH))
    {
        ignore_next_hop = 1;
    }
    
    /* Set to default the scope UNIVERSE */
    l_req->msg_u.rt.rtm_scope = (unsigned char)RT_SCOPE_UNIVERSE;
    /* For specific case, set the scope to a different one than UNIVERSE */
    if ((l_req->msg_u.rt.rtm_type == (unsigned char)RTN_BROADCAST )||
        (l_req->msg_u.rt.rtm_type == (unsigned char)RTN_MULTICAST))
    {
        l_req->msg_u.rt.rtm_scope = (unsigned char)RT_SCOPE_LINK;
    }
    else if (l_req->msg_u.rt.rtm_type == (unsigned char)RTN_UNICAST) {
        if (action == RTM_DELROUTE)
        {
            l_req->msg_u.rt.rtm_scope = (unsigned char)RT_SCOPE_NOWHERE;
        }
        else if (((routeEntry->flags & XNET_ROUTE_FLAG_GATEWAY) == 0U) ||
                 (ignore_next_hop == 1))
        {
            l_req->msg_u.rt.rtm_scope = (unsigned char)RT_SCOPE_LINK;
        }
        else
        {
            /* MISRA happy */
        }
    }
    else
    {
        /* MISRA happy */
    }  


    switch(routeEntry->destination.ss_family)
    {
        case AF_INET:
        {
            /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
            struct sockaddr_in *sin = (struct sockaddr_in *)&routeEntry->destination;
            /*lint -restore */
            struct sockaddr_in masked_dst;
            if (routeEntry->flags & XNET_ROUTE_FLAG_NET)
            {
                /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
                struct sockaddr_in *mask =
                    (struct sockaddr_in *)&routeEntry->netmask;
                /*lint -restore */
                memcpy(&masked_dst, sin, sizeof(masked_dst));
                masked_dst.sin_addr.s_addr = sin->sin_addr.s_addr &
                                                mask->sin_addr.s_addr;
                sin = &masked_dst;
            }
            IPHelperAddRtattr(&l_req->hdr, sizeof(*l_req),
                              (uint8_t)RTA_DST, &sin->sin_addr,
                              sizeof(struct in_addr));
            /*
             * If the route is HOST, we set here the prefix length (depends on the protocol).
             * Else (NET flags), the netmask will be set just after the switch case.
             */
            if (routeEntry->flags & XNET_ROUTE_FLAG_HOST)
            {
                l_req->msg_u.rt.rtm_dst_len = (unsigned char)32U;
            }
            if ((routeEntry->flags & XNET_ROUTE_FLAG_GATEWAY) &&
                (action != RTM_DELROUTE) &&
                (ignore_next_hop == 0))
            {
                /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
                sin = (struct sockaddr_in *)&routeEntry->gateway;
                /*lint -restore */
                IPHelperAddRtattr(&l_req->hdr, sizeof(*l_req),
                                  (uint8_t)RTA_GATEWAY, &sin->sin_addr,
                                  sizeof(struct in_addr));
            }
            break;
        }
        case AF_INET6:
        {
            /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
            struct sockaddr_in6 *sin6 = (struct sockaddr_in6 *)&routeEntry->destination;
            /*lint -restore */
            struct sockaddr_in6 masked_dst;
            if (routeEntry->flags & XNET_ROUTE_FLAG_NET)
            {
                uint8_t ll_i = 0U;
                /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
                struct sockaddr_in6 *mask =
                    (struct sockaddr_in6 *)&routeEntry->netmask;
                /*lint -restore */
                memcpy(&masked_dst, sin6, sizeof(masked_dst));
                for (ll_i = 0U; ll_i < sizeof(struct in6_addr); ll_i++)
                {
                    masked_dst.sin6_addr.s6_addr[ll_i] =
                                    sin6->sin6_addr.s6_addr[ll_i] &
                                    mask->sin6_addr.s6_addr[ll_i];
                }
                sin6 = &masked_dst;
            }
            IPHelperAddRtattr(&l_req->hdr, sizeof(*l_req),
                              (uint8_t)RTA_DST, &sin6->sin6_addr,
                              sizeof(struct in6_addr));
            /*
             * If the route is HOST, we set here the prefix length (depends on the protocol).
             * Else (NET flags), the netmask will be set just after the switch case.
             */
            if (routeEntry->flags & XNET_ROUTE_FLAG_HOST)
            {
                l_req->msg_u.rt.rtm_dst_len = (unsigned char)128U;
            }
            if ((routeEntry->flags & XNET_ROUTE_FLAG_GATEWAY) &&
                (action != RTM_DELROUTE) &&
                (ignore_next_hop == 0))
            {
                /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
                sin6 = (struct sockaddr_in6 *)&routeEntry->gateway;
                /*lint -restore */
                IPHelperAddRtattr(&l_req->hdr, sizeof(*l_req),
                                  (uint8_t)RTA_GATEWAY, &sin6->sin6_addr,
                                  sizeof(struct in6_addr));
            }
            break;
        }
        default :
        {
            /* MISRA happy */
        }
    }
    if (routeEntry->flags & XNET_ROUTE_FLAG_NET)
    {
        uint8_t l_mask = xnet_translate_netmask_to_prefix(&(routeEntry->netmask));
#ifdef _NETWORK_HELPER_DEBUG
        if (l_mask == XNET_INVALID_PARAMETERS)
        {
            IPLIB_ERROR(("Can't parse the netmask.\n"));
            l_ret = -1;
            errno = EINVAL;
            goto end;
        }
#endif
        l_req->msg_u.rt.rtm_dst_len = l_mask;
    }
    if ((routeEntry->flags & XNET_ROUTE_FLAG_INTERFACE) &&
        (ignore_next_hop == 0))
    {
        uint32_t l_index = if_nametoindex(routeEntry->interface);
        /* For unknown reason, the errno = 124 after calling if_nametoindex on SAM_BCM_..._DARWIN_OX */
        errno = 0;
        KEEP_FIRST_ERRNO();
        IPHelperAddRtattr(&l_req->hdr, sizeof(*l_req),
                  (uint8_t)RTA_OIF, &l_index,
                  sizeof(l_index));
    }
#if 0 /* SMA REMOVE FROM ICD Issue2 */
    if (routeEntry->flags & XNET_ROUTE_FLAG_METRIC)
    {
        IPHelperAddRtattr(&l_req->hdr, sizeof(*l_req),
                  (uint8_t)RTA_PRIORITY, &(routeEntry->Metric),
                  sizeof(routeEntry->Metric));
    }
#endif /* SMA REMOVE FROM ICD Issue2 */
    if (routeEntry->flags & (XNET_ROUTE_FLAG_MTU|XNET_ROUTE_FLAG_IRTT))
    {
        struct rtattr *l_subrta = (struct rtattr *)((char *)l_req +
                                            NLMSG_ALIGN(l_req->hdr.nlmsg_len));

        l_subrta->rta_len = (uint8_t)RTA_LENGTH(0);
        l_subrta->rta_type = (uint8_t)RTA_METRICS;
        if (routeEntry->flags & XNET_ROUTE_FLAG_MTU)
        {
            IPHelperConcatenateRtattr(l_subrta,
                    (size_t)(sizeof(*l_req) - NLMSG_ALIGN(l_req->hdr.nlmsg_len)),
                    (uint8_t)RTAX_MTU, &(routeEntry->MTU),
                    sizeof(routeEntry->MTU));
        }
        if (routeEntry->flags & XNET_ROUTE_FLAG_IRTT)
        {
            IPHelperConcatenateRtattr(l_subrta,
                    (size_t)(sizeof(*l_req) - NLMSG_ALIGN(l_req->hdr.nlmsg_len)),
                    (uint8_t)RTAX_RTT, &(routeEntry->initialRTT),
                    sizeof(routeEntry->initialRTT));
        }
        l_req->hdr.nlmsg_len = NLMSG_ALIGN(l_req->hdr.nlmsg_len) +
                             RTA_ALIGN(l_subrta->rta_len);
    }

    /* No, send the whole message */
    memset(&l_dst, 0, sizeof(l_dst));
    l_dst.nl_family = (sa_family_t)AF_NETLINK;
#ifdef _NETWORK_HELPER_DEBUG
    l_dst.nl_pid = 0;
    l_dst.nl_groups = 0;
#endif

    if (IPHelperMsgSocketSendMessage(&nl_h, &l_dst, &l_req->hdr) < (ssize_t)l_req->hdr.nlmsg_len)
    {
        IPLIB_ERROR(("Can't add the address.\n"));
        l_ret = -1;
        goto end;
    }
    
    if (xnet_receive_kernel_msg (&nl_h, NULL, NULL, (uint16_t)action) == -1)
    {
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
       IPLIB_ERROR(("Error when %s route on interface %s.\n",
                  action==RTM_NEWROUTE?"adding":
                  action==RTM_DELROUTE?"deleting":
                  action==RTM_CHGROUTE?"changing":
                  "doing something with a",
                  routeEntry->interface));
#endif
        l_ret = -1;
    }

end:
    KEEP_FIRST_ERRNO();
    /* Free the allocated netlink message */
    if (l_req != NULL)
    {
        IPLIB_FREE(l_req);
    }
    /* Close the netlink socket */
    IPHelperMsgSocketClose(&nl_h);
    IPLIB_RETURN(TRACE, l_ret);
}


#ifdef _NETWORK_HELPER_DEBUG
static int32_t xnet_route_check(const XNetRouteEntry * const routeEntry)
{
    int32_t l_ret = 0;
    unsigned ifindex = 0, minmtu = 0;

    IPLIB_ENTER(TRACE, ("xnet_route_check"));

    /* Check the input parameter */
    if (!routeEntry)
    {
        IPLIB_ERROR(("The input parameter is NULL !\n"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }

    if (routeEntry->flags & XNET_ROUTE_FLAG_NET)
    {
        if (routeEntry->flags & XNET_ROUTE_FLAG_HOST)
        {
            IPLIB_ERROR(("Route is for host and network in the same time!\n"));
            errno = EINVAL;
            l_ret = -1;
            goto end;
        }
    }
    else
    {
        if (!(routeEntry->flags & XNET_ROUTE_FLAG_HOST))
        {
            IPLIB_ERROR(("Route is for neither host nor network!\n"));
            errno = EINVAL;
            l_ret = -1;
            goto end;
        }
    }
   if (routeEntry->flags & XNET_ROUTE_FLAG_INTERFACE)
   {
        if ((ifindex = if_nametoindex((char *)routeEntry->interface)) == 0)
        {
            IPLIB_ERROR(("Unknown interface name: %s.\n",
                    (char *)routeEntry->interface));
            errno = EINVAL;
            l_ret = -1;
            goto end;
        }
        /* For unknown reason, the errno = 124 after calling if_nametoindex */
        errno = 0;
        KEEP_FIRST_ERRNO();
    }
    else
    {
        if ((routeEntry->type & (XNET_ROUTE_TYPE_PROHIBIT | XNET_ROUTE_TYPE_UNREACH | XNET_ROUTE_TYPE_BLACKHOLE)) == 0)
        {
            if (!(routeEntry->flags & XNET_ROUTE_FLAG_GATEWAY))
            {
                IPLIB_ERROR(("Missing gateway!\n"));
                errno = EINVAL;
                l_ret = -1;
                goto end;
            }
        }
    }

    switch(((struct sockaddr *)&(routeEntry->destination))->sa_family)
    {
        case AF_INET:
        {
            minmtu = IPV4_MIN_MTU;
            if ((routeEntry->flags & XNET_ROUTE_FLAG_NET) &&
                (((struct sockaddr *)&(routeEntry->netmask))->sa_family != AF_INET))
            {
                IPLIB_ERROR(("Incompatible family of the netmask: %d.\n",
                    ((struct sockaddr *)&(routeEntry->netmask))->sa_family));
                errno = EAFNOSUPPORT;
                l_ret = -1;
                goto end;
            }
            if ((routeEntry->flags & XNET_ROUTE_FLAG_GATEWAY) &&
                (((struct sockaddr *)&(routeEntry->gateway))->sa_family != AF_INET))
            {
                IPLIB_ERROR(("Incompatible family of the gateway: %d.\n",
                    ((struct sockaddr *)&(routeEntry->gateway))->sa_family));
                errno = EAFNOSUPPORT;
                l_ret = -1;
                goto end;
            }
            break;
        }
        case AF_INET6:
        {
            minmtu = IPV6_MIN_MTU;
            if ((routeEntry->flags & XNET_ROUTE_FLAG_NET) &&
                (((struct sockaddr *)&(routeEntry->netmask))->sa_family != AF_INET6))
            {
                IPLIB_ERROR(("Incompatible family of the netmask: %d.\n",
                    ((struct sockaddr *)&(routeEntry->netmask))->sa_family));
                errno = EAFNOSUPPORT;
                l_ret = -1;
                goto end;
            }
            if ((routeEntry->flags & XNET_ROUTE_FLAG_GATEWAY) &&
                (((struct sockaddr *)&(routeEntry->gateway))->sa_family != AF_INET6))
            {
                IPLIB_ERROR(("Incompatible family of the gateway: %d.\n",
                    ((struct sockaddr *)&(routeEntry->gateway))->sa_family));
                errno = EAFNOSUPPORT;
                l_ret = -1;
                goto end;
            }
            break;
        }
        default:
        {
            IPLIB_ERROR(("family %d not supported.\n",
                ((struct sockaddr *)&(routeEntry->destination))->sa_family));
            errno = EAFNOSUPPORT;
            l_ret = -1;
            goto end;
        }
    }
    /* Check the MTU */
    if ((routeEntry->flags & XNET_ROUTE_FLAG_MTU) &&
        (routeEntry->MTU < minmtu)) 
    {
        IPLIB_ERROR(("Too low MTU: %u<%u.\n", routeEntry->MTU, minmtu));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
#if 0 /* SMA DEBUG */
    /* Check the IRTT */
    if ((routeEntry->flags & XNET_ROUTE_FLAG_IRTT) ||
        (routeEntry->initialRTT < 0) ||
        (routeEntry->initialRTT > 12000))
    {
        IPLIB_ERROR(("Initial Round-Time-Trip is incorrect " \
                    "(should be in the range 0-12000)!"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
#endif

end:
    KEEP_FIRST_ERRNO();
    IPLIB_RETURN(TRACE, l_ret);
}
#endif /* _NETWORK_HELPER_DEBUG */


/*********************/
/*** API FUNCTIONS ***/
/*********************/


int32_t xnet_route_add_entry(
    const XNetRouteEntry   * const routeEntry )
{
    int32_t l_ret = 0;
    IPLIB_ENTER(INFO, ("xnet_route_add_entry"));
    RESET_ERRNO();

#ifdef _NETWORK_HELPER_DEBUG
#if 0 /* SMA REMOVE FROM ICD Issue2 */
    /* Check if we can do privileged operations */
    if (!IsSuperUser())
    {
        IPLIB_ERROR(("Insufficient privileges.\n"));
        errno = EACCES;
        KEEP_FIRST_ERRNO();
        l_ret = -1;
        goto end;
    }
#endif /* SMA REMOVE FROM ICD Issue2 */

    if (xnet_route_check(routeEntry))
    {
        IPLIB_ERROR(("xnet_route_add_entry bad params.\n"));
        l_ret = -1;
        goto end;
    }
#endif /* _NETWORK_HELPER_DEBUG */
    l_ret = xnet_route_adddel_entry(RTM_NEWROUTE, routeEntry);
#ifdef _NETWORK_HELPER_DEBUG
end:
#endif
    IPLIB_RETURN(INFO, l_ret);
}

int32_t xnet_route_change_entry(
    const XNetRouteEntry   * const routeEntry )
{
    int32_t l_ret = 0;
    IPLIB_ENTER(INFO, ("xnet_route_change_entry"));
    RESET_ERRNO();
#ifdef _NETWORK_HELPER_DEBUG
#if 0 /* SMA REMOVE FROM ICD Issue2 */
    /* Check if we can do privileged operations */
    if (!IsSuperUser())
    {
        IPLIB_ERROR(("Insufficient privileges.\n"));
        errno = EACCES;
        KEEP_FIRST_ERRNO();
        l_ret = -1;
        goto end;
    }
#endif /* SMA REMOVE FROM ICD Issue2 */
    if (xnet_route_check(routeEntry))
    {
        IPLIB_ERROR(("xnet_route_change_entry bad params.\n"));
        l_ret = -1;
        goto end;
    }
#endif /* _NETWORK_HELPER_DEBUG */
    l_ret = xnet_route_adddel_entry(RTM_CHGROUTE, routeEntry);
#ifdef _NETWORK_HELPER_DEBUG
end:
#endif
    IPLIB_RETURN(INFO, l_ret);
}

int32_t xnet_route_del_entry(
    const XNetRouteEntry   * const routeEntry )
{
    int32_t l_ret = 0;
    IPLIB_ENTER(INFO, ("xnet_route_del_entry"));
    RESET_ERRNO();
#ifdef _NETWORK_HELPER_DEBUG
    if (xnet_route_check(routeEntry))
    {
        IPLIB_ERROR(("xnet_route_add_entry bad params.\n"));
        l_ret  = -1;
        goto end;
    }
#endif /* _NETWORK_HELPER_DEBUG */
    l_ret = xnet_route_adddel_entry(RTM_DELROUTE, routeEntry);
#ifdef _NETWORK_HELPER_DEBUG
end:
#endif
    IPLIB_RETURN(INFO, l_ret);
}

#define L_AF_INET_INDEX   0
#define L_AF_INET6_INDEX  1
#define L_MAX_FAMILIES    2U
int32_t xnet_route_get_table_entries(
    XNetRouteEntry   * const tabEntries,
    const uint32_t           numEntries,
    uint32_t         * const numEntriesReturned,
    const uint32_t           tabFilter)
{
    int32_t l_ret = 0;      /* Return code */
    uint8_t l_i = 0U;
    sa_family_t l_families[L_MAX_FAMILIES] = {(sa_family_t)AF_INET, (sa_family_t)AF_INET6};
    nl_handle nl_h;
    struct xnet_nlmsg *l_request = NULL;
    struct sockaddr_nl l_dst;
    struct xnet_route_args l_args;
    uint32_t route_nb = 0U, l_groups = (uint32_t)RTMGRP_IPV4_ROUTE | (uint32_t)RTMGRP_IPV6_ROUTE;       /* Route number and families to dump */

    IPLIB_ENTER(INFO, ("xnet_route_get_table_entries"));
    RESET_ERRNO();
    memset(&nl_h, 0, sizeof(nl_h));
    nl_h.fd = -1; /* This structure is completely initialized by IPHelperMsgSocketOpen */

    memset(&l_args, 0, sizeof(l_args));
#ifdef _NETWORK_HELPER_DEBUG
    if (((tabEntries == NULL) &&
         (numEntries != 0)) ||
        (numEntriesReturned == NULL))
    {
        IPLIB_ERROR(("Invalid parameter !\n"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
    if ((tabFilter != 0) &&
        ((tabFilter & (!(XNET_FILTER_IPV4|XNET_FILTER_IPV6|XNET_FILTER_REACHABLE_ENTRIES))) != 0))
    {
        IPLIB_ERROR(("Invalid filter (%#lx)!\n", tabFilter));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
#endif /* _NETWORK_HELPER_DEBUG */

    /* Check which families to dump following the tabFilter.  */
    if (tabFilter != 0U)
    {
        if ((tabFilter & (XNET_FILTER_IPV4|XNET_FILTER_IPV6)) == XNET_FILTER_IPV4)
        {
            l_families[L_AF_INET6_INDEX] = 0U;
            l_groups = (uint32_t)RTMGRP_IPV4_ROUTE;
        }
        if ((tabFilter & (XNET_FILTER_IPV4|XNET_FILTER_IPV6)) == XNET_FILTER_IPV6)
        {
            l_families[L_AF_INET_INDEX] = 0U;
            l_groups = (uint32_t)RTMGRP_IPV6_ROUTE;
        }
    }

    if (IPHelperMsgSocketOpen(&nl_h, l_groups) < 0)
    {
        IPLIB_ERROR(("Unexpected error from IPHelperMsgSocketOpen"));
        /* errno = -1; / * Don't change errno  * / */
        l_ret = -1;
        goto end;
    }

    /* Clear the buffer */
    if (tabEntries != NULL)
    {
        memset((void *)tabEntries, 0, numEntries*sizeof(XNetRouteEntry));
    }
    *numEntriesReturned = 0U;

    /* Initialize the destination of the netlink socket */
    memset(&l_dst, 0, sizeof(l_dst));
    l_dst.nl_family = (sa_family_t)AF_NETLINK;

    /* Initialize the netlink message for the request */
    l_request = (struct xnet_nlmsg *)IPLIB_MALLOC(sizeof(*l_request));
    if (l_request == NULL)
    {
        IPLIB_ERROR(("Can't allocate the request netlink message.\n"));
        errno = ENOMEM;
        l_ret = -1;
        goto end;
    }

    l_args.tabEntries = tabEntries;
    l_args.route_nb   = route_nb;
    l_args.numEntries = numEntries;
    l_args.tabFilter  = tabFilter;

    for (l_i = 0U; l_i < L_MAX_FAMILIES; l_i++)
    {
        if (l_families[l_i] != 0U)
        {
            IPLIB_MESSAGE(("Request to dump all %s routes.\n",
                        l_families[l_i]==AF_INET?"IPv4":l_families[l_i]==AF_INET6?"IPv6":"UNSPEC"));
            memset(l_request, 0, sizeof(*l_request));
            /* No need to align because nothing will be added after */
            l_request->hdr.nlmsg_len = sizeof(*l_request);
            l_request->hdr.nlmsg_type = (uint16_t)RTM_GETROUTE;
            l_request->hdr.nlmsg_flags = (uint16_t)NLM_F_ROOT | (uint16_t)NLM_F_MATCH | (uint16_t)NLM_F_REQUEST;
            l_request->hdr.nlmsg_pid = 0U;
            l_request->hdr.nlmsg_seq = (nl_h.seq = ++s_IPHelperSeqNumber);
            l_request->msg_u.gen.rtgen_family = (unsigned char)l_families[l_i];

            if (IPHelperMsgSocketSendMessage(&nl_h, &l_dst, &l_request->hdr) < (ssize_t)l_request->hdr.nlmsg_len)
            {
                IPLIB_ERROR(("Can't request to dump route.\n"));
                l_ret = -1;
                break;
            }

            l_args.family = l_families[l_i];
            if (xnet_receive_kernel_msg (&nl_h, xnet_copy_LnxRoute_to_XNetRouteEntry, &l_args, (uint16_t)NLMSG_DONE) == -1)
            {
                IPLIB_ERROR(("Error when dumping all routes. \n"));
                l_ret = -1;
                break;
            }
        }
    }
    route_nb = l_args.route_nb;
end:
    KEEP_FIRST_ERRNO();
    
    /* There are not enough space to store all routes */
    if (route_nb > numEntries)
    {
        errno = EOVERFLOW;
        KEEP_FIRST_ERRNO();
        l_ret = -1;
    }

    /* In all cases, return the number of routes */
    *numEntriesReturned = route_nb;

    /* Free netlink messages */
    if (l_request != NULL)
    {
        IPLIB_FREE(l_request);
    }

    /* Close the netlink socket */
    IPHelperMsgSocketClose(&nl_h);

    IPLIB_RETURN(INFO, l_ret);
}


static void xnet_copy_LnxRoute_to_XNetRouteEntry (const struct nlmsghdr *msghdr, void *args)
{
    struct xnet_route_args *l_args  = (struct xnet_route_args *)args;
    XNetRouteEntry *l_tabEntries = l_args->tabEntries;
    
    IPLIB_ENTER(INFO, ("xnet_copy_LnxRoute_to_XNetRouteEntry"));
    
    if (l_args->route_nb < l_args->numEntries)
    {
        /*
        * Set the family we expect. xnet_parse_rtmsg() will
        * ignore the route from the kernel is the family
        * doesn't match.
        */
        l_tabEntries[l_args->route_nb].destination.ss_family = l_args->family;
        if (xnet_parse_rtmsg(msghdr, &l_tabEntries[l_args->route_nb], l_args->tabFilter) < 0)
        {
            IPLIB_MESSAGE(("Netlink message ignored.\n"));
            /* If problem, don't count this route */
            memset(&l_tabEntries[l_args->route_nb], 0, sizeof(l_tabEntries[l_args->route_nb]));
        }
        else
        {
            IPLIB_MESSAGE(("%uth route added.\n", l_args->route_nb +1));
            IPLIB_MESSAGE(("family: %u.\n",
                         l_tabEntries[l_args->route_nb].destination.ss_family));
            l_args->route_nb++;
        }
    }
    else
    {
        /*
        * Don't use the table of routes given by the caller
        * as we haven't enough space. But we need to know
        * whether the route from the kernel has to be counted
        * or not.
        */
        /*
        * Set the family we expect. xnet_parse_rtmsg() will
        * ignore the route from the kernel is the family
        * doesn't match.
        */
        XNetRouteEntry l_temp_entry;
        l_temp_entry.destination.ss_family = l_args->family;
        if (xnet_parse_rtmsg(msghdr, &l_temp_entry, l_args->tabFilter) < 0)
        {
            IPLIB_MESSAGE(("Netlink message ignored.\n"));
            /* If problem, don't count this route */
        }
        else
        {
            l_args->route_nb++;
            IPLIB_MESSAGE(("%uth route is counted.\n", l_args->route_nb));
            IPLIB_MESSAGE(("family: %u.\n",
                         l_temp_entry.destination.ss_family));
        }
    }
    
    IPLIB_VOID_RETURN(INFO);
}

#if 1
struct xnet_route_args_ex
{
    uint32_t            route_nb;
    uint32_t            numEntries;
    uint32_t            tabFilter;
    XNetRouteEntryEx      *tabEntries;
    sa_family_t         family;
};

static int32_t xnet_route_adddel_entry_ex(
        int                     action,
        const XNetRouteEntryEx    *routeEntry)
{
    int32_t l_ret = 0;
    int8_t ignore_next_hop = 0;
    struct sockaddr_nl l_dst;
    nl_handle nl_h;
    struct xnet_nlmsg *l_req = NULL;

    IPLIB_ENTER(MESSAGE, ("xnet_route_adddel_entry_ex"));

    memset(&nl_h, 0, sizeof(nl_h));
    nl_h.fd = -1; /* This structure is completely initialized by IPHelperMsgSocketOpen */
    /*
     *  Open a netlink socket
     *  XXX: Maybe the groups should be null
     */
    switch (routeEntry->destination.ss_family)
    {
        case AF_INET:
        {
            if (IPHelperMsgSocketOpen(&nl_h, (uint32_t)RTMGRP_IPV4_ROUTE) < 0)
            {
                IPLIB_ERROR(("Unexpected error from IPHelperMsgSocketOpen.\n"));
                /* errno = -1; / * Don't change errno  * / */
                l_ret = -1;
                goto end;
            }
            break;
        }
        case AF_INET6:
        {
            if (IPHelperMsgSocketOpen(&nl_h, (uint32_t)RTMGRP_IPV6_ROUTE) < 0)
            {
                IPLIB_ERROR(("Unexpected error from IPHelperMsgSocketOpen.\n"));
                /* errno = -1; / * Don't change errno  * / */
                l_ret = -1;
                goto end;
            }
            break;
        }
        default:
        {
            IPLIB_ERROR(("Unsupported family for destination.\n"));
#ifdef _NETWORK_HELPER_DEBUG
            errno = EINVAL;
#endif
            l_ret = -1;
            goto end;
        }
    }

    l_req = (struct xnet_nlmsg *)IPLIB_MALLOC(sizeof(*l_req));
    if (l_req == NULL)
    {
        IPLIB_ERROR(("Can't allocate the netlink message.\n"));
        errno = ENOMEM;
        l_ret = -1;
        goto end;
    }
    /* Fill the header struct of the message */
    memset(l_req, 0, sizeof(*l_req));
    l_req->hdr.nlmsg_len = NLMSG_LENGTH(sizeof(struct rtmsg));
    l_req->hdr.nlmsg_type = (uint16_t)action; /* RTM_NEWROUTE | RTM_DELROUTE */
    l_req->hdr.nlmsg_pid = nl_h.src.nl_pid;
    l_req->hdr.nlmsg_seq = (nl_h.seq = ++s_IPHelperSeqNumber);
    /* Fill the route struct of the message */
    l_req->msg_u.rt.rtm_family = (unsigned char)routeEntry->destination.ss_family;
    l_req->msg_u.rt.rtm_table = (unsigned char)RT_TABLE_MAIN;
    l_req->hdr.nlmsg_flags = (uint16_t)NLM_F_REQUEST |(uint16_t)NLM_F_ACK;
    switch (action)
    {
        case RTM_NEWROUTE:
        {
            l_req->hdr.nlmsg_flags |= (uint16_t)NLM_F_CREATE |(uint16_t)NLM_F_EXCL;
#if 1 /* SMA TRY */
            l_req->msg_u.rt.rtm_protocol = (unsigned char)RTPROT_STATIC;
#else
            /* In "ip" commands, the protocol is set to RTPROT_BOOT */
            l_req->msg_u.rt.rtm_protocol = (unsigned char)RTPROT_BOOT;
#endif
            break;
        }
        case RTM_CHGROUTE:
        {
            l_req->hdr.nlmsg_flags |= (uint16_t)NLM_F_REPLACE;
            /* As RTM_CHGROUTE is not a real type change it to the right */
            l_req->hdr.nlmsg_type = (uint16_t)RTM_NEWROUTE;
#if 1 /* SMA TRY */
            l_req->msg_u.rt.rtm_protocol = 0U;
#else
            /* In "ip" commands, the protocol is set to RTPROT_BOOT */
            l_req->msg_u.rt.rtm_protocol = RTPROT_BOOT;
#endif
            break;
        }
        case RTM_DELROUTE:
        {
            l_req->msg_u.rt.rtm_protocol = 0U;
            break;
        }
        default:
        {
            IPLIB_ERROR(("Operation not yet supported.\n"));
            errno = EOPNOTSUPP;
            l_ret = -1;
            goto end;
        }
    }
#if 0 /* SMA TRY */
    l_req->msg_u.rt.rtm_type = (unsigned char)RTN_UNICAST; /* RTN_BROADCAST */
#else
    l_req->msg_u.rt.rtm_type = (unsigned char)xnet_translate_type_from_nds_to_netlink(routeEntry->type);
#endif
    /*
     * The kernel refuses the gateway and the interface
     * if the route type is prohibit, blackhole or unreachable.
     */
    if ((routeEntry->type == XNET_ROUTE_TYPE_PROHIBIT) ||
        (routeEntry->type == XNET_ROUTE_TYPE_BLACKHOLE) ||
        (routeEntry->type == XNET_ROUTE_TYPE_UNREACH))
    {
        ignore_next_hop = 1;
    }
    
    /* Set to default the scope UNIVERSE */
    l_req->msg_u.rt.rtm_scope = (unsigned char)RT_SCOPE_UNIVERSE;
    /* For specific case, set the scope to a different one than UNIVERSE */
    if ((l_req->msg_u.rt.rtm_type == (unsigned char)RTN_BROADCAST )||
        (l_req->msg_u.rt.rtm_type == (unsigned char)RTN_MULTICAST))
    {
        l_req->msg_u.rt.rtm_scope = (unsigned char)RT_SCOPE_LINK;
    }
    else if (l_req->msg_u.rt.rtm_type == (unsigned char)RTN_UNICAST) {
        if (action == RTM_DELROUTE)
        {
            l_req->msg_u.rt.rtm_scope = (unsigned char)RT_SCOPE_NOWHERE;
        }
        else if (((routeEntry->flags & XNET_ROUTE_FLAG_GATEWAY) == 0U) ||
                 (ignore_next_hop == 1))
        {
            l_req->msg_u.rt.rtm_scope = (unsigned char)RT_SCOPE_LINK;
        }
        else
        {
            /* MISRA happy */
        }
    }
    else
    {
        /* MISRA happy */
    }  


    switch(routeEntry->destination.ss_family)
    {
        case AF_INET:
        {
            /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
            struct sockaddr_in *sin = (struct sockaddr_in *)&routeEntry->destination;
            /*lint -restore */
            struct sockaddr_in masked_dst;
            if (routeEntry->flags & XNET_ROUTE_FLAG_NET)
            {
                /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
                struct sockaddr_in *mask =
                    (struct sockaddr_in *)&routeEntry->netmask;
                /*lint -restore */
                memcpy(&masked_dst, sin, sizeof(masked_dst));
                masked_dst.sin_addr.s_addr = sin->sin_addr.s_addr &
                                                mask->sin_addr.s_addr;
                sin = &masked_dst;
            }
            IPHelperAddRtattr(&l_req->hdr, sizeof(*l_req),
                              (uint8_t)RTA_DST, &sin->sin_addr,
                              sizeof(struct in_addr));
            /*
             * If the route is HOST, we set here the prefix length (depends on the protocol).
             * Else (NET flags), the netmask will be set just after the switch case.
             */
            if (routeEntry->flags & XNET_ROUTE_FLAG_HOST)
            {
                l_req->msg_u.rt.rtm_dst_len = (unsigned char)32U;
            }
            if (routeEntry->flags & XNET_ROUTE_FLAG_SOURCE)
            {
               sin = (struct sockaddr_in *)&routeEntry->source;

                IPHelperAddRtattr(&l_req->hdr, sizeof(*l_req),
                                  (uint8_t)RTA_PREFSRC, &sin->sin_addr,
                                  sizeof(struct in_addr));
            }
            
            if ((routeEntry->flags & XNET_ROUTE_FLAG_GATEWAY) &&
                (action != RTM_DELROUTE) &&
                (ignore_next_hop == 0))
            {
                /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
                sin = (struct sockaddr_in *)&routeEntry->gateway;
                /*lint -restore */
                IPHelperAddRtattr(&l_req->hdr, sizeof(*l_req),
                                  (uint8_t)RTA_GATEWAY, &sin->sin_addr,
                                  sizeof(struct in_addr));
            }
            break;
        }
        case AF_INET6:
        {
            /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
            struct sockaddr_in6 *sin6 = (struct sockaddr_in6 *)&routeEntry->destination;
            /*lint -restore */
            struct sockaddr_in6 masked_dst;
            if (routeEntry->flags & XNET_ROUTE_FLAG_NET)
            {
                uint8_t ll_i = 0U;
                /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
                struct sockaddr_in6 *mask =
                    (struct sockaddr_in6 *)&routeEntry->netmask;
                /*lint -restore */
                memcpy(&masked_dst, sin6, sizeof(masked_dst));
                for (ll_i = 0U; ll_i < sizeof(struct in6_addr); ll_i++)
                {
                    masked_dst.sin6_addr.s6_addr[ll_i] =
                                    sin6->sin6_addr.s6_addr[ll_i] &
                                    mask->sin6_addr.s6_addr[ll_i];
                }
                sin6 = &masked_dst;
            }
            IPHelperAddRtattr(&l_req->hdr, sizeof(*l_req),
                              (uint8_t)RTA_DST, &sin6->sin6_addr,
                              sizeof(struct in6_addr));
            /*
             * If the route is HOST, we set here the prefix length (depends on the protocol).
             * Else (NET flags), the netmask will be set just after the switch case.
             */
            if (routeEntry->flags & XNET_ROUTE_FLAG_HOST)
            {
                l_req->msg_u.rt.rtm_dst_len = (unsigned char)128U;
            }
            if (routeEntry->flags & XNET_ROUTE_FLAG_SOURCE)
            {
               sin6 = (struct sockaddr_in6 *)&routeEntry->source;

                IPHelperAddRtattr(&l_req->hdr, sizeof(*l_req),
                                  (uint8_t)RTA_PREFSRC, &sin6->sin6_addr,
                                  sizeof(struct in6_addr));
            }
            
            if ((routeEntry->flags & XNET_ROUTE_FLAG_GATEWAY) &&
                (action != RTM_DELROUTE) &&
                (ignore_next_hop == 0))
            {
                /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
                sin6 = (struct sockaddr_in6 *)&routeEntry->gateway;
                /*lint -restore */
                IPHelperAddRtattr(&l_req->hdr, sizeof(*l_req),
                                  (uint8_t)RTA_GATEWAY, &sin6->sin6_addr,
                                  sizeof(struct in6_addr));
            }
            break;
        }
        default :
        {
            /* MISRA happy */
        }
    }
    if (routeEntry->flags & XNET_ROUTE_FLAG_NET)
    {
        uint8_t l_mask = xnet_translate_netmask_to_prefix(&(routeEntry->netmask));
#ifdef _NETWORK_HELPER_DEBUG
        if (l_mask == XNET_INVALID_PARAMETERS)
        {
            IPLIB_ERROR(("Can't parse the netmask.\n"));
            l_ret = -1;
            errno = EINVAL;
            goto end;
        }
#endif
        l_req->msg_u.rt.rtm_dst_len = l_mask;
    }
    if ((routeEntry->flags & XNET_ROUTE_FLAG_INTERFACE) &&
        (ignore_next_hop == 0))
    {
        uint32_t l_index = if_nametoindex(routeEntry->interface);
        /* For unknown reason, the errno = 124 after calling if_nametoindex on SAM_BCM_..._DARWIN_OX */
        errno = 0;
        KEEP_FIRST_ERRNO();
        IPHelperAddRtattr(&l_req->hdr, sizeof(*l_req),
                  (uint8_t)RTA_OIF, &l_index,
                  sizeof(l_index));
    }
#if 0 /* SMA REMOVE FROM ICD Issue2 */
    if (routeEntry->flags & XNET_ROUTE_FLAG_METRIC)
    {
        IPHelperAddRtattr(&l_req->hdr, sizeof(*l_req),
                  (uint8_t)RTA_PRIORITY, &(routeEntry->Metric),
                  sizeof(routeEntry->Metric));
    }
#endif /* SMA REMOVE FROM ICD Issue2 */
    if (routeEntry->flags & (XNET_ROUTE_FLAG_MTU|XNET_ROUTE_FLAG_IRTT))
    {
        struct rtattr *l_subrta = (struct rtattr *)((char *)l_req +
                                            NLMSG_ALIGN(l_req->hdr.nlmsg_len));

        l_subrta->rta_len = (uint8_t)RTA_LENGTH(0);
        l_subrta->rta_type = (uint8_t)RTA_METRICS;
        if (routeEntry->flags & XNET_ROUTE_FLAG_MTU)
        {
            IPHelperConcatenateRtattr(l_subrta,
                    (size_t)(sizeof(*l_req) - NLMSG_ALIGN(l_req->hdr.nlmsg_len)),
                    (uint8_t)RTAX_MTU, &(routeEntry->MTU),
                    sizeof(routeEntry->MTU));
        }
        if (routeEntry->flags & XNET_ROUTE_FLAG_IRTT)
        {
            IPHelperConcatenateRtattr(l_subrta,
                    (size_t)(sizeof(*l_req) - NLMSG_ALIGN(l_req->hdr.nlmsg_len)),
                    (uint8_t)RTAX_RTT, &(routeEntry->initialRTT),
                    sizeof(routeEntry->initialRTT));
        }
        l_req->hdr.nlmsg_len = NLMSG_ALIGN(l_req->hdr.nlmsg_len) +
                             RTA_ALIGN(l_subrta->rta_len);
    }

    /* No, send the whole message */
    memset(&l_dst, 0, sizeof(l_dst));
    l_dst.nl_family = (sa_family_t)AF_NETLINK;
#ifdef _NETWORK_HELPER_DEBUG
    l_dst.nl_pid = 0;
    l_dst.nl_groups = 0;
#endif

    if (IPHelperMsgSocketSendMessage(&nl_h, &l_dst, &l_req->hdr) < (ssize_t)l_req->hdr.nlmsg_len)
    {
        IPLIB_ERROR(("Can't add the address.\n"));
        l_ret = -1;
        goto end;
    }
    
    if (xnet_receive_kernel_msg (&nl_h, NULL, NULL, (uint16_t)action) == -1)
    {
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
       IPLIB_ERROR(("Error when %s route on interface %s.\n",
                  action==RTM_NEWROUTE?"adding":
                  action==RTM_DELROUTE?"deleting":
                  action==RTM_CHGROUTE?"changing":
                  "doing something with a",
                  routeEntry->interface));
#endif
        l_ret = -1;
    }

end:
    KEEP_FIRST_ERRNO();
    /* Free the allocated netlink message */
    if (l_req != NULL)
    {
        IPLIB_FREE(l_req);
    }
    /* Close the netlink socket */
    IPHelperMsgSocketClose(&nl_h);
    IPLIB_RETURN(TRACE, l_ret);
}


#ifdef _NETWORK_HELPER_DEBUG
static int32_t xnet_route_check_ex(const XNetRouteEntryEx * const routeEntry)
{
    int32_t l_ret = 0;
    unsigned ifindex = 0, minmtu = 0;

    IPLIB_ENTER(TRACE, ("xnet_route_check_ex"));

    /* Check the input parameter */
    if (!routeEntry)
    {
        IPLIB_ERROR(("The input parameter is NULL !\n"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }

    if (routeEntry->flags & XNET_ROUTE_FLAG_NET)
    {
        if (routeEntry->flags & XNET_ROUTE_FLAG_HOST)
        {
            IPLIB_ERROR(("Route is for host and network in the same time!\n"));
            errno = EINVAL;
            l_ret = -1;
            goto end;
        }
    }
    else
    {
        if (!(routeEntry->flags & XNET_ROUTE_FLAG_HOST))
        {
            IPLIB_ERROR(("Route is for neither host nor network!\n"));
            errno = EINVAL;
            l_ret = -1;
            goto end;
        }
    }
   if (routeEntry->flags & XNET_ROUTE_FLAG_INTERFACE)
   {
        if ((ifindex = if_nametoindex((char *)routeEntry->interface)) == 0)
        {
            IPLIB_ERROR(("Unknown interface name: %s.\n",
                    (char *)routeEntry->interface));
            errno = EINVAL;
            l_ret = -1;
            goto end;
        }
        /* For unknown reason, the errno = 124 after calling if_nametoindex */
        errno = 0;
        KEEP_FIRST_ERRNO();
    }
    else
    {
        if ((routeEntry->type & (XNET_ROUTE_TYPE_PROHIBIT | XNET_ROUTE_TYPE_UNREACH | XNET_ROUTE_TYPE_BLACKHOLE)) == 0)
        {
            if (!(routeEntry->flags & XNET_ROUTE_FLAG_GATEWAY))
            {
                IPLIB_ERROR(("Missing gateway!\n"));
                errno = EINVAL;
                l_ret = -1;
                goto end;
            }
        }
    }

    switch(((struct sockaddr *)&(routeEntry->destination))->sa_family)
    {
        case AF_INET:
        {
            minmtu = IPV4_MIN_MTU;
            if ((routeEntry->flags & XNET_ROUTE_FLAG_NET) &&
                (((struct sockaddr *)&(routeEntry->netmask))->sa_family != AF_INET))
            {
                IPLIB_ERROR(("Incompatible family of the netmask: %d.\n",
                    ((struct sockaddr *)&(routeEntry->netmask))->sa_family));
                errno = EAFNOSUPPORT;
                l_ret = -1;
                goto end;
            }
            if ((routeEntry->flags & XNET_ROUTE_FLAG_GATEWAY) &&
                (((struct sockaddr *)&(routeEntry->gateway))->sa_family != AF_INET))
            {
                IPLIB_ERROR(("Incompatible family of the gateway: %d.\n",
                    ((struct sockaddr *)&(routeEntry->gateway))->sa_family));
                errno = EAFNOSUPPORT;
                l_ret = -1;
                goto end;
            }
            if ((routeEntry->flags & XNET_ROUTE_FLAG_SOURCE) &&
                (((struct sockaddr *)&(routeEntry->source))->sa_family != AF_INET))
            {
                IPLIB_ERROR(("Incompatible family of the source: %d.\n",
                    ((struct sockaddr *)&(routeEntry->source))->sa_family));
                errno = EAFNOSUPPORT;
                l_ret = -1;
                goto end;
            }            
            break;
        }
        case AF_INET6:
        {
            minmtu = IPV6_MIN_MTU;
            if ((routeEntry->flags & XNET_ROUTE_FLAG_NET) &&
                (((struct sockaddr *)&(routeEntry->netmask))->sa_family != AF_INET6))
            {
                IPLIB_ERROR(("Incompatible family of the netmask: %d.\n",
                    ((struct sockaddr *)&(routeEntry->netmask))->sa_family));
                errno = EAFNOSUPPORT;
                l_ret = -1;
                goto end;
            }
            if ((routeEntry->flags & XNET_ROUTE_FLAG_GATEWAY) &&
                (((struct sockaddr *)&(routeEntry->gateway))->sa_family != AF_INET6))
            {
                IPLIB_ERROR(("Incompatible family of the gateway: %d.\n",
                    ((struct sockaddr *)&(routeEntry->gateway))->sa_family));
                errno = EAFNOSUPPORT;
                l_ret = -1;
                goto end;
            }
            if ((routeEntry->flags & XNET_ROUTE_FLAG_SOURCE) &&
                (((struct sockaddr *)&(routeEntry->source))->sa_family != AF_INET6))
            {
                IPLIB_ERROR(("Incompatible family of the gateway: %d.\n",
                    ((struct sockaddr *)&(routeEntry->source))->sa_family));
                errno = EAFNOSUPPORT;
                l_ret = -1;
                goto end;
            }            
            break;
        }
        default:
        {
            IPLIB_ERROR(("family %d not supported.\n",
                ((struct sockaddr *)&(routeEntry->destination))->sa_family));
            errno = EAFNOSUPPORT;
            l_ret = -1;
            goto end;
        }
    }
    /* Check the MTU */
    if ((routeEntry->flags & XNET_ROUTE_FLAG_MTU) &&
        (routeEntry->MTU < minmtu)) 
    {
        IPLIB_ERROR(("Too low MTU: %u<%u.\n", routeEntry->MTU, minmtu));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
#if 0 /* SMA _NETWORK_HELPER_DEBUG */
    /* Check the IRTT */
    if ((routeEntry->flags & XNET_ROUTE_FLAG_IRTT) ||
        (routeEntry->initialRTT < 0) ||
        (routeEntry->initialRTT > 12000))
    {
        IPLIB_ERROR(("Initial Round-Time-Trip is incorrect " \
                    "(should be in the range 0-12000)!"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
#endif

end:
    KEEP_FIRST_ERRNO();
    IPLIB_RETURN(TRACE, l_ret);
}
#endif /* _NETWORK_HELPER_DEBUG */

int32_t xnet_route_add_entry_ex(const XNetRouteEntryEx * const routeEntry )    
{
    int32_t l_ret = 0;
    IPLIB_ENTER(INFO, ("xnet_route_add_entry_ex"));
    RESET_ERRNO();

#ifdef _NETWORK_HELPER_DEBUG
#if 0 /* SMA REMOVE FROM ICD Issue2 */
    /* Check if we can do privileged operations */
    if (!IsSuperUser())
    {
        IPLIB_ERROR(("Insufficient privileges.\n"));
        errno = EACCES;
        KEEP_FIRST_ERRNO();
        l_ret = -1;
        goto end;
    }
#endif /* SMA REMOVE FROM ICD Issue2 */

    if (xnet_route_check_ex(routeEntry))
    {
        IPLIB_ERROR(("xnet_route_add_entry bad params.\n"));
        l_ret = -1;
        goto end;
    }
#endif /* _NETWORK_HELPER_DEBUG */
    l_ret = xnet_route_adddel_entry_ex(RTM_NEWROUTE, routeEntry);
#ifdef _NETWORK_HELPER_DEBUG
end:
#endif
    IPLIB_RETURN(INFO, l_ret);
}   

int32_t xnet_route_del_entry_ex(const XNetRouteEntryEx * const routeEntry )    
{
    int32_t l_ret = 0;
    IPLIB_ENTER(INFO, ("xnet_route_del_entry"));
    RESET_ERRNO();
#ifdef _NETWORK_HELPER_DEBUG
    if (xnet_route_check_ex(routeEntry))
    {
        IPLIB_ERROR(("xnet_route_add_entry bad params.\n"));
        l_ret  = -1;
        goto end;
    }
#endif /* _NETWORK_HELPER_DEBUG */
    l_ret = xnet_route_adddel_entry_ex(RTM_DELROUTE, routeEntry);
#ifdef _NETWORK_HELPER_DEBUG
end:
#endif
    IPLIB_RETURN(INFO, l_ret);
}

static int8_t xnet_parse_rtmsg_ex(
        const struct nlmsghdr * const p_h,
        XNetRouteEntryEx * const routeEntry,
        uint32_t filter)
{
    int8_t l_ret = 0;
    int32_t l_len = 0;
    struct rtmsg *l_rtm = NULL;
    struct rtattr *l_rta = NULL;
    IPLIB_ENTER(TRACE, ("xnet_parse_rtmsg_ex"));

    if ((p_h->nlmsg_type != (uint32_t)RTM_NEWROUTE) && 
        (p_h->nlmsg_type != (uint32_t)RTM_DELROUTE))
    {
        IPLIB_MESSAGE(("Bad message type.\n"));
        l_ret = -1;
        goto end;
    }
    if (p_h->nlmsg_len < (sizeof(struct nlmsghdr) + sizeof(struct rtmsg)))
    {
        IPLIB_ERROR(("Message too short.\n"));
        l_ret = -1;
        goto end;
    }
    l_rtm = NLMSG_DATA(p_h);
    if (l_rtm->rtm_table != (unsigned char)RT_TABLE_MAIN)
    {
        IPLIB_MESSAGE(("Unexpected table entry: %u. Ignore.\n",
                    l_rtm->rtm_table));
        l_ret = -1;
        goto end;
    }
    /* Ignore unsupported route type */
    if ((l_rtm->rtm_type != (uint32_t)RTN_UNICAST) &&
        (l_rtm->rtm_type != (uint32_t)RTN_LOCAL) &&
        (l_rtm->rtm_type != (uint32_t)RTN_BROADCAST) &&
        (l_rtm->rtm_type != (uint32_t)RTN_ANYCAST) &&
        (l_rtm->rtm_type != (uint32_t)RTN_MULTICAST) &&
        (l_rtm->rtm_type != (uint32_t)RTN_BLACKHOLE) &&
        (l_rtm->rtm_type != (uint32_t)RTN_UNREACHABLE) &&
        (l_rtm->rtm_type != (uint32_t)RTN_PROHIBIT))
    {
        IPLIB_MESSAGE(("Unsupported route type. Ignore.\n"));
        l_ret = -1;
        goto end;
    }
    /*
     * Even if we query IPv6 entries only, the IPv4 routes are dumped too.
     * So, we ignore the route with a different family than the wanted one.
     * Indeed, before calling this function, the caller must set the wanted
     * family in the ss_family of the routeEntry.
     */
    if (l_rtm->rtm_family != routeEntry->destination.ss_family)
    {
        IPLIB_MESSAGE(("Bad route family (%u != %u). Ignore.\n",
                    l_rtm->rtm_family,
                    routeEntry->destination.ss_family));
        l_ret = -1;
        goto end;
    }
    /* Ignore unreachable route if filter wants */
    if ((filter & (XNET_FILTER_REACHABLE_ENTRIES)) == XNET_FILTER_REACHABLE_ENTRIES)
    {
        if ((l_rtm->rtm_type == (uint32_t)RTN_BLACKHOLE) ||
            (l_rtm->rtm_type == (uint32_t)RTN_UNREACHABLE) ||
            (l_rtm->rtm_type == (uint32_t)RTN_PROHIBIT))
        {
            IPLIB_MESSAGE(("Unwanted unreachable route. Ignore.\n"));
            l_ret = -1;
            goto end;
        }
    }
    /*
     * Now, the route is accepted.
     * So, the following instruction is to translate
     * the route came from the netlink socket to
     * the route for the client.
     */
    memset(routeEntry, 0, sizeof(*routeEntry));
    /* Get the type of the route */
    routeEntry->type = xnet_translate_type_from_netlink_to_nds((uint32_t)l_rtm->rtm_type);
    switch(l_rtm->rtm_family)
    {
        case AF_INET:
        {
            /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
            struct sockaddr_in *sin =
                (struct sockaddr_in *)&routeEntry->destination;
            /*lint -restore */
            /* First of all, initialize Destination family */
            sin->sin_family = l_rtm->rtm_family;
            if (l_rtm->rtm_dst_len != 32U)
            {
                /* Secondly, fill the netmask */
                /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
                sin = (struct sockaddr_in *)&routeEntry->netmask;
                /*lint -restore */
                sin->sin_family = l_rtm->rtm_family;
                if (xnet_translate_prefix_to_netmask(l_rtm->rtm_dst_len, &routeEntry->netmask) < 0)
                {
                    IPLIB_ERROR(("Can't parse the prefix length.\n"));
                    l_ret = -1;
                }
                routeEntry->flags |= XNET_ROUTE_FLAG_NET;
            }
            else
            {
                routeEntry->flags |= XNET_ROUTE_FLAG_HOST;
            }
            break;
        }
        case AF_INET6:
        {
            /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
            struct sockaddr_in6 *sin6 =
                (struct sockaddr_in6 *)&routeEntry->destination;
            /*lint -restore */
            /* First of all, initialize destination family */
            sin6->sin6_family = l_rtm->rtm_family;
            if (l_rtm->rtm_dst_len != 128U)
            {
                /* Secondly, fill the netmask */
                /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
                sin6 = (struct sockaddr_in6 *)&routeEntry->netmask;
                /*lint -restore */
                sin6->sin6_family = l_rtm->rtm_family;
                if (xnet_translate_prefix_to_netmask(l_rtm->rtm_dst_len, &routeEntry->netmask) < 0)
                {
                    IPLIB_ERROR(("Can't parse the prefix length.\n"));
                    l_ret = -1;
                }
                routeEntry->flags |= XNET_ROUTE_FLAG_NET;
            }
            else
            {
                routeEntry->flags |= XNET_ROUTE_FLAG_HOST;
            }
            break;
        }
        default:
        {
            IPLIB_MESSAGE(("Unsupported route family. Ignore.\n"));
            l_ret = -1;
            goto end;
        }
    }
    l_len = NLMSG_PAYLOAD(p_h, sizeof(struct rtmsg));
    for(l_rta = RTM_RTA(l_rtm);
        RTA_OK(l_rta,l_len);
        l_rta = RTA_NEXT(l_rta, l_len))
    {
        switch(l_rta->rta_type)
        {
            case RTA_DST:
            {
                switch (l_rtm->rtm_family)
                {
                    case AF_INET:
                    {
                        /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
                        struct sockaddr_in *sin =
                            (struct sockaddr_in *)&routeEntry->destination;
                        /*lint -restore */
                        sin->sin_family = l_rtm->rtm_family;
                        memcpy(&(sin->sin_addr), RTA_DATA(l_rta), sizeof(sin->sin_addr));
                        break;
                    }
                    case AF_INET6:
                    {
                        /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
                        struct sockaddr_in6 *sin6 =
                            (struct sockaddr_in6 *)&routeEntry->destination;
                        /*lint -restore */
                        sin6->sin6_family = l_rtm->rtm_family;
                        memcpy(&(sin6->sin6_addr), RTA_DATA(l_rta), sizeof(sin6->sin6_addr));
                        break;
                    }
                    default:
                    {
                        /* MISRA happy */
                    }
                }
                break;
            }
            case RTA_OIF:
            {
                if (if_indextoname(*(uint32_t *)RTA_DATA(l_rta),
                                   (char *)routeEntry->interface) == NULL)
                {
                    KEEP_FIRST_ERRNO();
                    IPLIB_ERROR(("Can't find the interface name of this index (%u).\n",
                                *(uint32_t *)RTA_DATA(l_rta)));
                    l_ret = -1;
                    memset(routeEntry->interface, 0, sizeof(routeEntry->interface));
                    break;
                }
                /* For unknown reason, the errno = 124 after calling if_indextoname on SAM_BCM_..._DARWIN_OX */
                errno = 0;
                KEEP_FIRST_ERRNO();
                routeEntry->flags |= XNET_ROUTE_FLAG_INTERFACE;
                break;
            }
            case RTA_PREFSRC:
            {
                switch (l_rtm->rtm_family)
                {
                    case AF_INET:
                    {
                        /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
                        struct sockaddr_in *sin =
                            (struct sockaddr_in *)&routeEntry->source;
                        /*lint -restore */
                        sin->sin_family = l_rtm->rtm_family;
                        memcpy(&(sin->sin_addr),
                                RTA_DATA(l_rta),
                                sizeof(sin->sin_addr));
                        IPLIB_MESSAGE(("AF_INET is the family for  RTA_PREFSRC\n"));
                        printf("RTA_PREFSRC AF_INET\n");
                        break;
                    }
                    case AF_INET6:
                    {
                        /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
                        struct sockaddr_in6 *sin6 =
                            (struct sockaddr_in6 *)&routeEntry->source;
                        /*lint -restore */
                        sin6->sin6_family = l_rtm->rtm_family;
                        memcpy(&(sin6->sin6_addr),
                                RTA_DATA(l_rta),
                                sizeof(sin6->sin6_addr));
                        IPLIB_MESSAGE(("AF_INET6 is the family for  RTA_PREFSRC\n"));
                        printf("RTA_PREFSRC AF_INET6\n");
                        break;
                    }
                    default:
                    {
                        /* MISRA happy */
                    }
                }
                IPLIB_MESSAGE(("XNET_ROUTE_FLAG_SOURCE is set\n"));
                routeEntry->flags |= XNET_ROUTE_FLAG_SOURCE;
                break;
            }            
            case RTA_GATEWAY:
            {
                switch (l_rtm->rtm_family)
                {
                    case AF_INET:
                    {
                        /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
                        struct sockaddr_in *sin =
                            (struct sockaddr_in *)&routeEntry->gateway;
                        /*lint -restore */
                        sin->sin_family = l_rtm->rtm_family;
                        memcpy(&(sin->sin_addr),
                                RTA_DATA(l_rta),
                                sizeof(sin->sin_addr));
                        break;
                    }
                    case AF_INET6:
                    {
                        /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
                        struct sockaddr_in6 *sin6 =
                            (struct sockaddr_in6 *)&routeEntry->gateway;
                        /*lint -restore */
                        sin6->sin6_family = l_rtm->rtm_family;
                        memcpy(&(sin6->sin6_addr),
                                RTA_DATA(l_rta),
                                sizeof(sin6->sin6_addr));
                        break;
                    }
                    default:
                    {
                        /* MISRA happy */
                    }
                }
                routeEntry->flags |= XNET_ROUTE_FLAG_GATEWAY;
                break;
            }
#if 0 /* SMA REMOVE FROM ICD Issue2 */
            case RTA_PRIORITY:
            {
                routeEntry->Metric = *(uint32_t *)RTA_DATA(l_rta);
                routeEntry->flags |= XNET_ROUTE_FLAG_METRIC;
                break;
            }
#endif /* SMA REMOVE FROM ICD Issue2 */
            case RTA_METRICS:
            {
                struct rtattr *l_subrta = RTA_DATA(l_rta);
                int32_t l_rta_len = RTA_PAYLOAD(l_rta);
                for(l_subrta = RTA_DATA(l_rta);
                    l_rta_len > (int32_t)sizeof(struct rtattr);
                    l_subrta = RTA_NEXT(l_subrta, l_rta_len))
                {
                    switch (l_subrta->rta_type)
                    {
                        case RTAX_MTU:
                        {
                            /* Get the MTU of the route */
                            routeEntry->MTU = *(uint32_t *)RTA_DATA(l_subrta);
                            routeEntry->flags |= XNET_ROUTE_FLAG_MTU;
                            break;
                        }
                        case RTAX_RTT:
                        {
                            /* Get the Initial Round-Trip Time of the route */
                            routeEntry->initialRTT = *(uint32_t *)RTA_DATA(l_subrta);
                            routeEntry->flags |= XNET_ROUTE_FLAG_IRTT;
                            break;
                        }
                        default:
                        {
                            /* MISRA happy */
                        }
                    }
                }
                break;
            }
            default:
            {
                /* MISRA happy */
            }
        }
    }
end:
    IPLIB_RETURN(TRACE, l_ret);
}

static void xnet_copy_LnxRoute_to_XNetRouteEntry_ex (const struct nlmsghdr *msghdr, void *args)
{
    struct xnet_route_args_ex *l_args  = (struct xnet_route_args_ex *)args;
    XNetRouteEntryEx *l_tabEntries = l_args->tabEntries;
    
    IPLIB_ENTER(INFO, ("xnet_copy_LnxRoute_to_XNetRouteEntry_ex"));

    if (l_args->route_nb < l_args->numEntries)
    {
        /*
        * Set the family we expect. xnet_parse_rtmsg() will
        * ignore the route from the kernel is the family
        * doesn't match.
        */
        l_tabEntries[l_args->route_nb].destination.ss_family = l_args->family;
        if (xnet_parse_rtmsg_ex(msghdr, &l_tabEntries[l_args->route_nb], l_args->tabFilter) < 0)
        {
            IPLIB_MESSAGE(("Netlink message ignored.\n"));
            /* If problem, don't count this route */
            memset(&l_tabEntries[l_args->route_nb], 0, sizeof(l_tabEntries[l_args->route_nb]));
        }
        else
        {
            IPLIB_MESSAGE(("%uth route added.\n", l_args->route_nb +1));
            IPLIB_MESSAGE(("family: %u.\n",
                         l_tabEntries[l_args->route_nb].destination.ss_family));
            l_args->route_nb++;
        }
    }
    else
    {
        /*
        * Don't use the table of routes given by the caller
        * as we haven't enough space. But we need to know
        * whether the route from the kernel has to be counted
        * or not.
        */
        /*
        * Set the family we expect. xnet_parse_rtmsg() will
        * ignore the route from the kernel is the family
        * doesn't match.
        */
        XNetRouteEntryEx l_temp_entry;
        l_temp_entry.destination.ss_family = l_args->family;
        if (xnet_parse_rtmsg_ex(msghdr, &l_temp_entry, l_args->tabFilter) < 0)
        {
            IPLIB_MESSAGE(("Netlink message ignored.\n"));
            /* If problem, don't count this route */
        }
        else
        {
            l_args->route_nb++;
            IPLIB_MESSAGE(("%uth route is counted.\n", l_args->route_nb));
            IPLIB_MESSAGE(("family: %u.\n",
                         l_temp_entry.destination.ss_family));
        }
    }
    
    IPLIB_VOID_RETURN(INFO);
}   

#ifdef _NETWORK_HELPER_DEBUG

void print_XNetRouteEntryEx(XNetRouteEntryEx *routeEntry)
{
    printf("\n---------------------------------------------");
    printf("\nflags:%x",routeEntry->flags);
   
    printf ("\nDestination:");
    printSockAddr_st (&routeEntry->destination);

    printf ("\nNetmask:");
    printSockAddr_st (&routeEntry->netmask);

    printf ("\nGateway");
    printSockAddr_st (&routeEntry->gateway);
    
    printf ("\nSource");
    printSockAddr_st (&routeEntry->source);

    if(routeEntry->flags & XNET_ROUTE_FLAG_INTERFACE)
	    printf("\nInterface:%s",routeEntry->interface);
    if(routeEntry->flags & XNET_ROUTE_FLAG_MTU)
	    printf("\nMTU:%x",routeEntry->MTU);
    if(routeEntry->flags & XNET_ROUTE_FLAG_IRTT)
    printf("\ninitialRTT:%x",routeEntry->initialRTT);
    printf("\ntype:%x",routeEntry->type);
    printf("\n---------------------------------------------\n");
}

#endif


 
int32_t xnet_route_get_table_entries_ex(XNetRouteEntryEx * const tabEntries, const uint32_t numEntries,
                                                                uint32_t * const numEntriesReturned,
                                                                const uint32_t tabFilter)
{
    int32_t l_ret = 0;      /* Return code */
    uint8_t l_i = 0U;
    sa_family_t l_families[L_MAX_FAMILIES] = {(sa_family_t)AF_INET, (sa_family_t)AF_INET6};
    nl_handle nl_h;
    struct xnet_nlmsg *l_request = NULL;
    struct sockaddr_nl l_dst;
    struct xnet_route_args_ex l_args;
    uint32_t route_nb = 0U, l_groups = (uint32_t)RTMGRP_IPV4_ROUTE | (uint32_t)RTMGRP_IPV6_ROUTE;       /* Route number and families to dump */

    IPLIB_ENTER(INFO, ("xnet_route_get_table_entries_ex"));
    RESET_ERRNO();
    memset(&nl_h, 0, sizeof(nl_h));
    nl_h.fd = -1; /* This structure is completely initialized by IPHelperMsgSocketOpen */

    memset(&l_args, 0, sizeof(l_args));
#ifdef _NETWORK_HELPER_DEBUG
    if (((tabEntries == NULL) &&
         (numEntries != 0)) ||
        (numEntriesReturned == NULL))
    {
        IPLIB_ERROR(("Invalid parameter !\n"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
    if ((tabFilter != 0) &&
        ((tabFilter & (!(XNET_FILTER_IPV4|XNET_FILTER_IPV6|XNET_FILTER_REACHABLE_ENTRIES))) != 0))
    {
        IPLIB_ERROR(("Invalid filter (%#lx)!\n", tabFilter));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
#endif /* _NETWORK_HELPER_DEBUG */

    /* Check which families to dump following the tabFilter.  */
    if (tabFilter != 0U)
    {
        if ((tabFilter & (XNET_FILTER_IPV4|XNET_FILTER_IPV6)) == XNET_FILTER_IPV4)
        {
            l_families[L_AF_INET6_INDEX] = 0U;
            l_groups = (uint32_t)RTMGRP_IPV4_ROUTE;
        }
        if ((tabFilter & (XNET_FILTER_IPV4|XNET_FILTER_IPV6)) == XNET_FILTER_IPV6)
        {
            l_families[L_AF_INET_INDEX] = 0U;
            l_groups = (uint32_t)RTMGRP_IPV6_ROUTE;
        }
    }

    if (IPHelperMsgSocketOpen(&nl_h, l_groups) < 0)
    {
        IPLIB_ERROR(("Unexpected error from IPHelperMsgSocketOpen"));
        /* errno = -1; / * Don't change errno  * / */
        l_ret = -1;
        goto end;
    }

    /* Clear the buffer */
    if (tabEntries != NULL)
    {
        memset((void *)tabEntries, 0, numEntries*sizeof(XNetRouteEntryEx));
    }
    *numEntriesReturned = 0U;

    /* Initialize the destination of the netlink socket */
    memset(&l_dst, 0, sizeof(l_dst));
    l_dst.nl_family = (sa_family_t)AF_NETLINK;

    /* Initialize the netlink message for the request */
    l_request = (struct xnet_nlmsg *)IPLIB_MALLOC(sizeof(*l_request));
    if (l_request == NULL)
    {
        IPLIB_ERROR(("Can't allocate the request netlink message.\n"));
        errno = ENOMEM;
        l_ret = -1;
        goto end;
    }

    l_args.tabEntries = tabEntries;
    l_args.route_nb   = route_nb;
    l_args.numEntries = numEntries;
    l_args.tabFilter  = tabFilter;

    for (l_i = 0U; l_i < L_MAX_FAMILIES; l_i++)
    {
        if (l_families[l_i] != 0U)
        {
            IPLIB_MESSAGE(("Request to dump all %s routes.\n",
                        l_families[l_i]==AF_INET?"IPv4":l_families[l_i]==AF_INET6?"IPv6":"UNSPEC"));
            memset(l_request, 0, sizeof(*l_request));
            /* No need to align because nothing will be added after */
            l_request->hdr.nlmsg_len = sizeof(*l_request);
            l_request->hdr.nlmsg_type = (uint16_t)RTM_GETROUTE;
            l_request->hdr.nlmsg_flags = (uint16_t)NLM_F_ROOT | (uint16_t)NLM_F_MATCH | (uint16_t)NLM_F_REQUEST;
            l_request->hdr.nlmsg_pid = 0U;
            l_request->hdr.nlmsg_seq = (nl_h.seq = ++s_IPHelperSeqNumber);
            l_request->msg_u.gen.rtgen_family = (unsigned char)l_families[l_i];

            if (IPHelperMsgSocketSendMessage(&nl_h, &l_dst, &l_request->hdr) < (ssize_t)l_request->hdr.nlmsg_len)
            {
                IPLIB_ERROR(("Can't request to dump route.\n"));
                l_ret = -1;
                break;
            }

            l_args.family = l_families[l_i];
            if (xnet_receive_kernel_msg (&nl_h, xnet_copy_LnxRoute_to_XNetRouteEntry_ex, &l_args, (uint16_t)NLMSG_DONE) == -1)
            {
                IPLIB_ERROR(("Error when dumping all routes. \n"));
                l_ret = -1;
                break;
            }
        }
    }
    route_nb = l_args.route_nb;
end:
    KEEP_FIRST_ERRNO();
    
    /* There are not enough space to store all routes */
    if (route_nb > numEntries)
    {
        errno = EOVERFLOW;
        KEEP_FIRST_ERRNO();
        l_ret = -1;
    }

    /* In all cases, return the number of routes */
    *numEntriesReturned = route_nb;

    /* Free netlink messages */
    if (l_request != NULL)
    {
        IPLIB_FREE(l_request);
    }

    /* Close the netlink socket */
    IPHelperMsgSocketClose(&nl_h);

#ifdef _NETWORK_HELPER_DEBUG
    /*Print all the routes returned*/
    if(numEntries != 0)
    {
	    int route_counter;
	    printf("\nPrinting All the routes:");
	    printf("\n==================================================");
	    for(route_counter=0;route_counter<route_nb;route_counter++)
	    {
		printf("\nRoute No:%d",route_counter+1);
		print_XNetRouteEntryEx(&tabEntries[route_counter]);
    	    }
	    printf("\n==================================================");
    }
#endif

    IPLIB_RETURN(INFO, l_ret);
} 

#undef L_AF_INET_INDEX
#undef L_AF_INET6_INDEX
#undef L_MAX_FAMILIES
#endif

