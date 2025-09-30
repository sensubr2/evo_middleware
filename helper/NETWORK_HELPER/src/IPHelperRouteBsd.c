
/**
 * @file       IPHelperRouteBsd.c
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

#include <crtip.h>
#include <unistd.h>
#include <nds/xnet.h>
#include <errno.h>
#include <pthread.h>
#include <net/if_dl.h>
#include <fcntl.h>
#include <poll.h>
#include <arpa/inet.h>
#include <BSD/sys/socket.h>
#include <BSD/net/if_types.h>
#include <BSD/net/ethernet.h>

/* To test on PC */
#if defined ( _TEST_ON_PC )
#include <sys/sockio.h>
#include <net/radix.h>
#include <net/route.h>
#endif      /* _TEST_ON_PC */

/* Main include for this library */
#include <IPHelperInt.h>
#include <IPHelperMsgSocketBsd.h>


/*******************/
/*** LOCAL TYPES ***/
/*******************/
struct xnet_rtmsg {
    struct rt_msghdr hdr;
    char buf[XNET_BUFSIZ];
};

/***********************/
/*** STATIC OR DEBUG ***/
/***********************/
#define _PATH_PROC_NET_ROUTE    "/proc/net/route"
#if 0 /* SMA NOT YET IMPLEMENTED */
#define _PATH_PROC_NET_IPV6_ROUTE    "/proc/net/ipv6_route"
#endif

/* Is the library initialized ? */
static int32_t s_IPHelperRouteInitialized = 0;
#if defined(_PATH_PROC_NET_ROUTE) || defined(_PATH_PROC_NET_IPV6_ROUTE)
/* Mutex the reading the _PATH_PROC_NET_ROUTE file */
static pthread_mutex_t  s_IPHelperRouteMutex;
#endif /* _PATH_PROC_NET_ROUTE || _PATH_PROC_NET_IPV6_ROUTE */


/*****************************************************************/
/*           I P    H E L P E R    I N T E R F A C E             */
/*****************************************************************/
/* Initialize the Route Managment part */
int32_t IPHelperRouteInit()
{
    int32_t l_ret = 0;

    IPLIB_ENTER(MESSAGE, ("IPHelperRouteInit"));

    if (s_IPHelperRouteInitialized <= 0)
    {
        l_ret = xnet_socket_message_initialize();
        if (l_ret != 0)
        {
            IPLIB_ERROR(("Failed to initialize the route socket: %lu.\n",
                        l_ret));
            goto end;
        }

#if defined(_PATH_PROC_NET_ROUTE) || defined(_PATH_PROC_NET_IPV6_ROUTE)
        if ((l_ret = pthread_mutex_init( &s_IPHelperRouteMutex, NULL )) != 0 )
        {
            IPLIB_ERROR(("Pb mutex destroy(%ld), errno=%d.\n",
                        l_ret, errno));
            xnet_socket_message_terminate();
            goto end;
        }
#endif /* _PATH_PROC_NET_ROUTE || _PATH_PROC_NET_IPV6_ROUTE */

        IPLIB_MESSAGE(("IP Helper Route Library initialized(%li).\n",
                    s_IPHelperRouteInitialized));
    }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    else
        IPLIB_MESSAGE(("IP Helper Route Library already initialized(%li).\n",
                    s_IPHelperRouteInitialized));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
    s_IPHelperRouteInitialized++;

end:
    IPLIB_RETURN(MESSAGE, l_ret);
}

/* Terminate the Route Managment part */
int32_t IPHelperRouteTerm()
{
    int32_t l_ret = 0;
    IPLIB_ENTER(MESSAGE, ("IPHelperRouteTerm"));

    if (s_IPHelperRouteInitialized > 0)
    {
        l_ret = xnet_socket_message_terminate();
        if (l_ret != 0)
        {
            IPLIB_ERROR(("Failed to terminate the route socket: %lu.\n",
                        l_ret));
            goto end;
        }

#if defined(_PATH_PROC_NET_ROUTE) || defined(_PATH_PROC_NET_IPV6_ROUTE)
        if (s_IPHelperRouteInitialized == 1)
        {
            if ((l_ret = pthread_mutex_destroy( &s_IPHelperRouteMutex )) != 0 )
            {
                IPLIB_ERROR(("Pb route mutex destroy(%ld), errno=%d.\n",
                            l_ret, errno));
                /* As the route socket has already been terminate, init it again. */
                xnet_socket_message_initialize();
                goto end;
            }
        }
#endif /* _PATH_PROC_NET_ROUTE || _PATH_PROC_NET_IPV6_ROUTE */

        s_IPHelperRouteInitialized--;

        IPLIB_MESSAGE(("IP Helper Route Library terminated(%li).\n",
                      s_IPHelperRouteInitialized));
    }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    else
        IPLIB_MESSAGE(("IP Helper Route Library not yet initialized(%li).\n",
                    s_IPHelperRouteInitialized));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
end:
    IPLIB_RETURN(MESSAGE, l_ret);
}

#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
/* Return an address in dot notation */
static char *DisplaySockaddr(unsigned long addr)
{
    static char straddr[INET_ADDRSTRLEN];
    IPLIB_ENTER(QUIET, ("DisplaySockaddr"));

    if (inet_ntop(AF_INET, &addr, straddr, sizeof(straddr)) == NULL)
    {
        IPLIB_ERROR(("Conversion error.\n"));
        IPLIB_RETURN(QUIET, NULL);
    }

    IPLIB_RETURN(QUIET, straddr);
}

/* Return an address in dot notation */
static char *DisplaySockaddrStorage(const struct sockaddr_storage * const ss)
{
    static char straddr[INET6_ADDRSTRLEN];
    IPLIB_ENTER(QUIET, ("DisplaySockaddrStorage"));

    switch(ss->ss_family)
    {
        case AF_INET:
        {
            struct sockaddr_in *sin = (struct sockaddr_in *)ss;
            if (inet_ntop(AF_INET, &sin->sin_addr, straddr, sizeof(straddr)) == NULL)
            {
                IPLIB_ERROR(("Conversion error.\n"));
                IPLIB_RETURN(QUIET, NULL);
            }
            break;
        }
        case AF_INET6:
        {
            struct sockaddr_in6 *sin6 = (struct sockaddr_in6 *)ss;
            if (inet_ntop(AF_INET6, &sin6->sin6_addr, straddr, sizeof(straddr)) == NULL)
            {
                IPLIB_ERROR(("Conversion error.\n"));
                IPLIB_RETURN(QUIET, NULL);
            }
            break;
        }
        default:
        {
            IPLIB_ERROR(("Unsupported family (0x%x).\n", ss->ss_family));
            IPLIB_RETURN(QUIET, NULL);
        }
    }
    IPLIB_RETURN(QUIET, straddr);
}

void FlagsRouteEntry(uint32_t flags, char *strFlags, size_t size)
{
    IPLIB_ENTER(TRACE, ("FlagsRouteEntry"));

    strFlags = "U";

    if (flags & XNET_ROUTE_FLAG_GATEWAY)
        strncat(strFlags, "G", size);
    else
        strncat(strFlags, " ", size);

    if (flags & XNET_ROUTE_FLAG_HOST)
        strncat(strFlags, "H", size);
    else
        strncat(strFlags, " ", size);

    if (flags & XNET_ROUTE_FLAG_NET)
        strncat(strFlags, "N", size);
    else
        strncat(strFlags, " ", size);

    if (flags & XNET_ROUTE_FLAG_MTU)
        strncat(strFlags, "M", size);
    else
        strncat(strFlags, " ", size);

    if (flags & XNET_ROUTE_FLAG_IRTT)
        strncat(strFlags, "I", size);
    else
        strncat(strFlags, " ", size);

    if (flags & XNET_ROUTE_FLAG_INTERFACE)
        strncat(strFlags, "i", size);
    else
        strncat(strFlags, " ", size);

    IPLIB_VOID_RETURN(TRACE);
}

void TypeRouteEntry(uint32_t type, char *strType, size_t size)
{
    IPLIB_ENTER(TRACE, ("TypeRouteEntry"));

    strType = "";

    /*
     * Note that only one type can be set at the same time.
     * This function is not tructed client at all.
     * Indeed, this function is not trusted developer ;).
     * It's for debug support only.
     */
    if (type & XNET_ROUTE_TYPE_PROHIBIT)
        strncat(strType, "P", size);
    else if (type & XNET_ROUTE_TYPE_BLACKHOLE)
        strncat(strType, "b", size);
    else if (type & XNET_ROUTE_TYPE_BROADCAST)
        strncat(strType, "B", size);
    else if (type & XNET_ROUTE_TYPE_MULTICAST)
        strncat(strType, "M", size);
    else if (type & XNET_ROUTE_TYPE_UNREACH)
        strncat(strType, "U", size);

    IPLIB_VOID_RETURN(TRACE);
}

void DisplayRouteEntry(const XNetRouteEntry * const routeEntry)
{
    char strflags[8] = "";
    char strtype[8] = "";

    IPLIB_ENTER(TRACE, ("DisplayRouteEntry"));
    IPLIB_MESSAGE(("==============\n"));
    IPLIB_MESSAGE(("destination = %s.\n",
                DisplaySockaddrStorage(&(routeEntry->destination))));
    IPLIB_MESSAGE(("mask        = %s.\n",
                DisplaySockaddrStorage(&routeEntry->netmask)));
    IPLIB_MESSAGE(("gateway     = %s.\n",
                DisplaySockaddrStorage(&routeEntry->gateway)));
    IPLIB_MESSAGE(("interface   = %s.\n", routeEntry->interface));
    FlagsRouteEntry(routeEntry->flags, strflags, sizeof(strflags));
    TypeRouteEntry(routeEntry->type, strtype, sizeof(strtype));

    IPLIB_MESSAGE(("flags       = %s (0x%.8x).\n", strflags, routeEntry->flags));
    IPLIB_MESSAGE(("mtu         = %d.\n", routeEntry->MTU));
    IPLIB_MESSAGE(("irtt        = %d.\n", routeEntry->initialRTT));
    IPLIB_MESSAGE(("type        = %s (0x%.8x).\n", strtype, routeEntry->type));
    IPLIB_VOID_RETURN(TRACE);
}

/* Display the Routing Table in Linux style */
void DisplayRoutingTable(XNetRouteEntry * tabEntries, uint32_t nEntries)
{
    int l_i;

    IPLIB_ENTER(TRACE, ("DisplayRoutingTable"));

    IPLIB_TRACE(("\n===================\n"));
    IPLIB_TRACE(("== ROUTING TABLE ==\n"));
    IPLIB_TRACE(("===================\n"));

    IPLIB_TRACE(("Destination     Gateway         Genmask         " "Flags Metric Ref    Use Iface    " "MSS   Window irtt\n"));

    for (l_i = 0; l_i < nEntries; l_i++)
    {
        {
            char strflags[8] = "";
            char strtype[8] = "";
            static char strdest[30];
            static char strmask[30];
            static char strgway[30];
            XNetIfName devname;

            strncpy(devname, tabEntries[l_i].interface, sizeof(devname));
            strcpy(strdest, DisplaySockaddr(((struct sockaddr_in *)(&tabEntries[l_i].destination))->sin_addr.s_addr));
            strcpy(strmask, DisplaySockaddr(((struct sockaddr_in *)(&tabEntries[l_i].netmask))->sin_addr.s_addr));
            strcpy(strgway, DisplaySockaddr(((struct sockaddr_in *)(&tabEntries[l_i].gateway))->sin_addr.s_addr));

            FlagsRouteEntry(tabEntries[l_i].flags, strflags, sizeof(strflags));
            TypeRouteEntry(tabEntries[l_i].type, strtype, sizeof(strtype));

            IPLIB_TRACE(("%-15s %-15s %-15s %-8s %-8s %-3d %6d %-6.6s   %-5d %-6d %d",
                        strdest, strgway, strmask, strflags, strtype,
                         0,     /* RefCnt */
                         0,     /* Use */
                         devname, tabEntries[l_i].MTU, /* MSS */
                         0,     /* Window */
                         tabEntries[l_i].initialRTT));

            /* Display the route */
            IPLIB_TRACE(("\nRoute Number : %d.\n", l_i + 1));
            IPLIB_TRACE(("==============.\n"));
            IPLIB_TRACE(("destination = %s.\n", DisplaySockaddr(((struct sockaddr_in *)(&tabEntries[l_i].destination))->sin_addr.s_addr)));
            IPLIB_TRACE(("mask        = %s.\n", DisplaySockaddr(((struct sockaddr_in *)(&tabEntries[l_i].netmask))->sin_addr.s_addr)));
            IPLIB_TRACE(("gateway     = %s.\n", DisplaySockaddr(((struct sockaddr_in *)(&tabEntries[l_i].gateway))->sin_addr.s_addr)));
            IPLIB_TRACE(("interface   = %s.\n", tabEntries[l_i].interface));
            IPLIB_TRACE(("flags       = %s (0x%.8x).\n", strflags, tabEntries[l_i].flags));
            IPLIB_TRACE(("mtu         = %d.\n", tabEntries[l_i].MTU));
            IPLIB_TRACE(("irtt        = %d.\n", tabEntries[l_i].initialRTT));
            IPLIB_TRACE(("type        = %s (0x%.8x).\n", strtype, tabEntries[l_i].type));
        }
    }

    IPLIB_VOID_RETURN(TRACE);
}
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */

static int32_t xnet_translate_type_to_rtf(uint32_t type)
{
    int32_t l_ret = 0;
    IPLIB_ENTER(QUIET, ("xnet_translate_type_to_rtf"));
    switch (type) {
        case XNET_ROUTE_TYPE_PROHIBIT:
        {
            l_ret = RTF_REJECT;
            break;
        }
        case XNET_ROUTE_TYPE_BLACKHOLE:
        {
            l_ret = RTF_BLACKHOLE;
            break;
        }
        case XNET_ROUTE_TYPE_BROADCAST:
        {
            l_ret = RTF_BROADCAST;
            break;
        }
        case XNET_ROUTE_TYPE_MULTICAST:
        {
            l_ret = RTF_MULTICAST;
            break;
        }
        case XNET_ROUTE_TYPE_UNREACH:
        {
            l_ret = RTF_REJECT;
            break;
        }
        case 0: /* XNET_ROUTE_TYPE_NORMAL */
        {
            l_ret = 0;
            break;
        }
        default:
        {
            l_ret = 0;
            IPLIB_TRACE(("Unknown route type:\n"));
            break;
        }
    }
#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
    {
        char strtype[8] = "";

        TypeRouteEntry(type, strtype, sizeof(strtype));
        IPLIB_TRACE(("type %s(0x%#x) = %#x.\n", type, strtype, l_ret));
    }
#endif
    IPLIB_RETURN(QUIET, l_ret);
}

static uint32_t xnet_translate_rtf_to_type(uint32_t rtf)
{
    uint32_t l_ret = 0;
    IPLIB_ENTER(QUIET, ("xnet_translate_rtf_to_type"));
    switch (rtf & (RTF_REJECT|RTF_BLACKHOLE|RTF_BROADCAST|RTF_MULTICAST)) {
        case RTF_REJECT:
        {
            l_ret = XNET_ROUTE_TYPE_PROHIBIT;
            break;
        }
        case RTF_BLACKHOLE:
        {
            l_ret = XNET_ROUTE_TYPE_BLACKHOLE;
            break;
        }
        case RTF_BROADCAST:
        {
            l_ret = XNET_ROUTE_TYPE_BROADCAST;
            break;
        }
        case RTF_MULTICAST:
        {
            l_ret = XNET_ROUTE_TYPE_MULTICAST;
            break;
        }
#if 0
        /*
         * UNREACH is not available on BSD.
         * The route are deleted by the kernel is the gateway is not reachable.
         */
        case RTF_???:
        {
            l_ret = XNET_ROUTE_TYPE_UNREACH;
            break;
        }
#endif
        case 0: /* XNET_ROUTE_TYPE_NORMAL */
        {
            l_ret = 0;
            break;
        }
        default:
        {
            l_ret = 0;
            IPLIB_TRACE(("Unknown route flag:\n"));
            break;
        }
    }
#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
    {
        char strtype[8] = "";

        TypeRouteEntry(l_ret, strtype, sizeof(strtype));
        IPLIB_TRACE(("rtf (0x%#x) = %s(%#x).\n", rtf, strtype, l_ret));
    }
#endif
    IPLIB_RETURN(QUIET, l_ret);
}


static int32_t net_route_adddel_entry(int action, const XNetRouteEntry * const routeEntry)
{
    int32_t l_ret = 0, flags = 0;
    sa_family_t sa_family = 0;
    int l_sock_rt = -1;            /* socket for managing the routing table */
    pid_t l_pid = 0;
    ssize_t l_l = 0, lp=0;
    struct xnet_rtmsg *q_rtmsg = NULL;
    struct xnet_rtmsg *a_rtmsg = NULL;
    struct sockaddr *dst = NULL, *gway = NULL, *mask = NULL, *ifp = NULL;
    struct pollfd pfd = { 0,
                          POLLIN|POLLPRI|POLLERR|POLLHUP|POLLNVAL,
                          0};
    int p_ret = 0;

    IPLIB_ENTER(MESSAGE, ("net_route_adddel_entry"));

#ifdef _NETWORK_HELPER_DEBUG
#if 0 /* SMA REMOVE FROM ICD Issue2 */
    /* Check if we can do privileged operations */
    if (!IsSuperUser())
    {
        IPLIB_ERROR(("Insuffucient privileges.\n"));
        errno = EPERM;
        l_ret = -1;
        goto end;
    }
#endif /* SMA REMOVE FROM ICD Issue2 */

    /* Check the input parameter */
    if (!routeEntry)
    {
        IPLIB_ERROR(("The input parameter is NULL!\n"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
#endif /* _NETWORK_HELPER_DEBUG */

    /* Get the flags */
    flags = routeEntry->flags;
#ifdef _NETWORK_HELPER_DEBUG
    if ((flags & (XNET_ROUTE_FLAG_NET|XNET_ROUTE_FLAG_HOST)) ==
        (XNET_ROUTE_FLAG_NET|XNET_ROUTE_FLAG_HOST))
    {
        IPLIB_ERROR(("The route can't be to a host and a network in the same time!\n"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
#endif

    sa_family = routeEntry->destination.ss_family;
    switch (sa_family) {
        case AF_INET:
        {
            struct sockaddr_in *sin = NULL;
            sin = (struct sockaddr_in *)&routeEntry->destination;

            sin->sin_len = sizeof(struct sockaddr_in);
            /*
             * The optional fields are tested in the
             * radix (route table) function named rn_match().
             * This function is used to find a rtentry in
             * the route table. That's why we shall set them
             * to zero.
             */
            sin->sin_port = 0;
            memset(sin->sin_zero, 0, sizeof(sin->sin_zero));
            if (flags & XNET_ROUTE_FLAG_GATEWAY)
            {
                sin = (struct sockaddr_in *)&routeEntry->gateway;

                sin->sin_len = sizeof(struct sockaddr_in);
                /*
                 * The optional fields are tested in the
                 * radix (route table) function named rn_match().
                 * This function is used to find a rtentry in
                 * the route table. That's why we shall set them
                 * to zero.
                 */
                sin->sin_port = 0;
                memset(sin->sin_zero, 0, sizeof(sin->sin_zero));
#ifdef _NETWORK_HELPER_DEBUG
                if (sin->sin_family != sa_family)
                {
                    IPLIB_ERROR(("Gateway address family not the same as destination one (0x%x instead of AF_INET)!\n", sa_family));
                    errno = EAFNOSUPPORT;
                    l_ret = -1;
                    goto end;
                }
#endif /* _NETWORK_HELPER_DEBUG */
            }
            if (flags & XNET_ROUTE_FLAG_NET)
            {
                sin = (struct sockaddr_in *)&routeEntry->netmask;

                sin->sin_len = sizeof(struct sockaddr_in);
                /*
                 * The optional fields are tested in the
                 * radix (route table) function named rn_match().
                 * This function is used to find a rtentry in
                 * the route table. That's why we shall set them
                 * to zero.
                 */
                sin->sin_port = 0;
                memset(sin->sin_zero, 0, sizeof(sin->sin_zero));
#ifdef _NETWORK_HELPER_DEBUG
                if (sin->sin_family != sa_family)
                {
                    IPLIB_ERROR(("Address family not supported (netmask address)!\n"));
                    errno = EAFNOSUPPORT;
                    l_ret = -1;
                    goto end;
                }
                /* Allow default route: in this case, netmask is 0.0.0.0 */
#endif /* _NETWORK_HELPER_DEBUG */
            }
            break;
        }
        case AF_INET6:
        {
            struct sockaddr_in6 *sin6 = NULL;
            sin6 = (struct sockaddr_in6 *)&routeEntry->destination;

            sin6->sin6_len = sizeof(struct sockaddr_in6);
            /*
             * The optional fields are tested in the
             * radix (route table) function named rn_match().
             * This function is used to find a rtentry in
             * the route table. That's why we shall set them
             * to zero.
             */
            sin6->sin6_port = 0;
            sin6->sin6_flowinfo = 0;
            if (flags & XNET_ROUTE_FLAG_GATEWAY)
            {
                sin6 = (struct sockaddr_in6 *)&routeEntry->gateway;

                sin6->sin6_len = sizeof(struct sockaddr_in6);
                /*
                 * The optional fields are tested in the
                 * radix (route table) function named rn_match().
                 * This function is used to find a rtentry in
                 * the route table. That's why we shall set them
                 * to zero.
                 */
                sin6->sin6_port = 0;
                sin6->sin6_flowinfo = 0;
#ifdef _NETWORK_HELPER_DEBUG
                if (sin6->sin6_family != sa_family)
                {
                    IPLIB_ERROR(("Gateway address family not the same as destination one (0x%x instead of AF_INET)!\n", sa_family));
                    errno = EAFNOSUPPORT;
                    l_ret = -1;
                    goto end;
                }
#endif /* _NETWORK_HELPER_DEBUG */
            }
            if (flags & XNET_ROUTE_FLAG_NET)
            {
                sin6 = (struct sockaddr_in6 *)&routeEntry->netmask;

                sin6->sin6_len = sizeof(struct sockaddr_in6);
                /*
                 * The optional fields are tested in the
                 * radix (route table) function named rn_match().
                 * This function is used to find a rtentry in
                 * the route table. That's why we shall set them
                 * to zero.
                 */
                sin6->sin6_port = 0;
                sin6->sin6_flowinfo = 0;
#ifdef _NETWORK_HELPER_DEBUG
                if (sin6->sin6_family != sa_family)
                {
                    IPLIB_ERROR(("Address family not supported (netmask address)!\n"));
                    errno = EAFNOSUPPORT;
                    l_ret = -1;
                    goto end;
                }
                /* Allow default route: in this case, netmask is 0.0.0.0 */
#endif /* _NETWORK_HELPER_DEBUG */
            }
            break;
        }
#ifdef _NETWORK_HELPER_DEBUG
        default:
        {
            IPLIB_ERROR(("Address family not supported (destination address)(%x)!\n", sa_family));
            errno = EAFNOSUPPORT;
            l_ret = -1;
            goto end;
        }
#endif /* _NETWORK_HELPER_DEBUG */
    }

#ifdef _NETWORK_HELPER_DEBUG
    if ((flags & XNET_ROUTE_FLAG_INTERFACE) &&
        (strlen(routeEntry->interface) > IF_NAMESIZE))
    {
        IPLIB_ERROR(("Too long Interface name!\n"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }

    if (flags & XNET_ROUTE_FLAG_MTU)
    {
        if ((routeEntry->destination.ss_family == AF_INET) &&
            (routeEntry->MTU < IPV4_MIN_MTU))
        {
            IPLIB_ERROR(("MTU too small name: %u < %u.\n",
                        routeEntry->MTU, IPV4_MIN_MTU));
            errno = EINVAL;
            l_ret = -1;
            goto end;
        }
        if ((routeEntry->destination.ss_family == AF_INET6) &&
            (routeEntry->MTU < IPV6_MIN_MTU))
        {
            IPLIB_ERROR(("MTU too small name: %u < %u.\n",
                        routeEntry->MTU, IPV6_MIN_MTU));
            errno = EINVAL;
            l_ret = -1;
            goto end;
        }
    }
#endif /* _NETWORK_HELPER_DEBUG */

    IPLIB_MESSAGE(("==> In net_route_adddel_entry().\n"));
    IPLIB_MESSAGE(("action      = %d.\n", action));
    IPLIB_MESSAGE(("flags       = 0x%.8x.\n", flags));
    IPLIB_MESSAGE(("destination = %s.\n",
                DisplaySockaddrStorage(&routeEntry->destination)));
    IPLIB_MESSAGE(("netmask     = %s.\n",
                DisplaySockaddrStorage(&routeEntry->netmask)));
    IPLIB_MESSAGE(("gateway     = %s.\n",
                DisplaySockaddrStorage(&routeEntry->gateway)));
    IPLIB_MESSAGE(("interface   = %s.\n", routeEntry->interface));
    IPLIB_MESSAGE(("mtu         = %ld.\n", routeEntry->MTU));
    IPLIB_MESSAGE(("irtt        = %d.\n", routeEntry->initialRTT));
    IPLIB_MESSAGE(("type        = 0x%x.\n", routeEntry->type));

    if ((q_rtmsg = (struct xnet_rtmsg *)IPLIB_MALLOC(sizeof(*q_rtmsg))) == NULL)
    {
        IPLIB_ERROR(("Can't allocate q_rtmsg.\n"));
        errno = ENOMEM;
        l_ret = -1;
        goto end;
    }
    memset(q_rtmsg, 0, sizeof(*q_rtmsg));
    if ((a_rtmsg = (struct xnet_rtmsg *)IPLIB_MALLOC(sizeof(*a_rtmsg))) == NULL)
    {
        IPLIB_ERROR(("Can't allocate a_rtmsg.\n"));
        errno = ENOMEM;
        l_ret = -1;
        goto end;
    }
    memset(a_rtmsg, 0, sizeof(*a_rtmsg));

    dst = (struct sockaddr *)&(q_rtmsg->buf);

    /* Set the route flags following the type of the route */
    q_rtmsg->hdr.rtm_flags = xnet_translate_type_to_rtf(routeEntry->type);
    q_rtmsg->hdr.rtm_flags |= RTF_STATIC;

    if (flags & XNET_ROUTE_FLAG_GATEWAY)
        q_rtmsg->hdr.rtm_flags |= RTF_GATEWAY;

    if (flags & XNET_ROUTE_FLAG_HOST)
        q_rtmsg->hdr.rtm_flags |= RTF_HOST;

    /* Set the operation */
    switch (action)
    {
        case RTM_ADD:
        {
            q_rtmsg->hdr.rtm_flags |= RTF_UP;
            break;
        }
        case RTM_DELETE:
        case RTM_CHANGE:
        {
            break;
        }
#ifdef _NETWORK_HELPER_DEBUG
        default:
        {
            IPLIB_ERROR(("Unknown action (0x%x).\n", action));
            errno = EINVAL;
            l_ret = -1;
            goto end;
        }
#endif
    }
    q_rtmsg->hdr.rtm_type = action;

    /* Set the version */
    q_rtmsg->hdr.rtm_version = RTM_VERSION;

    /* Set the pid */
    q_rtmsg->hdr.rtm_pid = l_pid = getpid() << (sizeof(q_rtmsg->hdr.rtm_pid)*8/2)
                            |pthread_self();

    /* Increase the sequence number */
    q_rtmsg->hdr.rtm_seq = ++s_IPHelperSeqNumber;

    /* Indicate sockaddr_in in the message */
    q_rtmsg->hdr.rtm_addrs = 0;

#define ADD_NEXT_SOCKADDR(flg, src, dest) \
    do { \
        size_t l = ROUNDUP((src)->ss_len); \
        if (src) { \
            dest = (struct sockaddr *)((char *)&q_rtmsg->hdr \
                                       + q_rtmsg->hdr.rtm_msglen); \
            memmove(dest, (src), l); \
        } \
        q_rtmsg->hdr.rtm_msglen += l;\
        q_rtmsg->hdr.rtm_addrs |= (flg); \
    } while(0)

    /* Initialize the len of the message */
    q_rtmsg->hdr.rtm_msglen = sizeof(q_rtmsg->hdr);

    /* Set the destination address */
    IPLIB_TRACE(("Adding destination sockaddr: "));
    if (flags & XNET_ROUTE_FLAG_NET)
    {
        struct sockaddr_storage masked_dst;
        /*
         * As there is a mask, the destination should content information only
         * in the masked part of the address.
         * Else, the kernel may not find the route when adding or deleting it.
         */
        memset(&masked_dst, 0, sizeof(masked_dst));
        switch(routeEntry->destination.ss_family)
        {
            case AF_INET:
            {
                struct sockaddr_in *dst = (struct sockaddr_in *)&routeEntry->destination;
                struct sockaddr_in *mask = (struct sockaddr_in *)&routeEntry->netmask;
                struct sockaddr_in *sin = (struct sockaddr_in *)&masked_dst;

                sin->sin_family = dst->sin_family;
                sin->sin_len = dst->sin_len;
                sin->sin_addr.s_addr = dst->sin_addr.s_addr &
                                        mask->sin_addr.s_addr;

                break;
            }
            case AF_INET6:
            {
                struct sockaddr_in6 *dst = (struct sockaddr_in6 *)&routeEntry->destination;
                struct sockaddr_in6 *mask = (struct sockaddr_in6 *)&routeEntry->netmask;
                struct sockaddr_in6 *sin6 = (struct sockaddr_in6 *)&masked_dst;
                uint8_t ll_i = 0;

                sin6->sin6_family = dst->sin6_family;
                sin6->sin6_len = dst->sin6_len;
                for (ll_i = 0; ll_i < sizeof(struct in6_addr); ll_i++)
                    sin6->sin6_addr.s6_addr[ll_i] = dst->sin6_addr.s6_addr[ll_i] &
                                                     mask->sin6_addr.s6_addr[ll_i];
                break;
            }
        }
        ADD_NEXT_SOCKADDR(RTA_DST, &masked_dst, dst);
    }
    else
        ADD_NEXT_SOCKADDR(RTA_DST, &routeEntry->destination, dst);
#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
    (void) printf("Ok!\n");
#endif

    /* Set the gateway address */
    if (flags & XNET_ROUTE_FLAG_GATEWAY)
    {
        IPLIB_TRACE(("Adding gateway sockaddr: "));
        ADD_NEXT_SOCKADDR(RTA_GATEWAY, &routeEntry->gateway, gway);
#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
        (void) printf("Ok!\n");
#endif
    }

    /* Set the netmask address */
    if (flags & XNET_ROUTE_FLAG_NET)
    {
        IPLIB_TRACE(("Adding network mask sockaddr: "));
        ADD_NEXT_SOCKADDR(RTA_NETMASK, &routeEntry->netmask, mask);
#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
        (void) printf("Ok!\n");
#endif
    } else
    /* Fill out netmask for host */
#ifdef _NETWORK_HELPER_DEBUG
    if (flags & XNET_ROUTE_FLAG_HOST)
#endif
    {
        IPLIB_TRACE(("Filling network mask sockaddr for host: "));
        mask = (struct sockaddr *)((char *)&q_rtmsg->hdr
                                   + q_rtmsg->hdr.rtm_msglen);
        mask->sa_family = sa_family;
        q_rtmsg->hdr.rtm_addrs |= RTA_NETMASK;
        switch(sa_family)
        {
            case AF_INET:
            {
                struct sockaddr_in *sin = (struct sockaddr_in *)mask;
                sin->sin_addr.s_addr = INADDR_BROADCAST;
                sin->sin_len = sizeof(*sin);
                q_rtmsg->hdr.rtm_msglen += sizeof(*sin);
                break;
            }
            case AF_INET6:
            {
                struct sockaddr_in6 *sin6 = (struct sockaddr_in6 *)mask;
                uint8_t l_i = 0;
                sin6->sin6_len = sizeof(*sin6);
                for (l_i = 0; l_i < 16; l_i++)
                    sin6->sin6_addr.s6_addr[l_i] = (uint8_t)0xff;
                q_rtmsg->hdr.rtm_msglen += sizeof(*sin6);
                break;
            }
#ifdef _NETWORK_HELPER_DEBUG
            default:
            {
                IPLIB_ERROR(("Strange error, check have been done "\
                             "to avoid that fail!"));
                errno = EINVAL;
                l_ret = -1;
                goto end;
            }
#endif
        }
#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
        (void) printf("Ok!\n");
#endif
    }
#ifdef _NETWORK_HELPER_DEBUG
    else
    {
        IPLIB_ERROR(("The route must be to a host or a network!\n"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
#endif
 
    /* Set the netmask address */
    if (flags & XNET_ROUTE_FLAG_INTERFACE)
    {
        char ifname[IF_NAMESIZE+1];
        struct sockaddr_dl if_dl;

        IPLIB_TRACE(("Adding interface sockaddr: "));
        memset(&if_dl, 0, sizeof(if_dl));
        memset(ifname,  0, sizeof(ifname));
        if_dl.sdl_len = sizeof(struct sockaddr_dl);
        if_dl.sdl_family = AF_LINK;
        strncpy(ifname, routeEntry->interface, sizeof(ifname));
        strcat(ifname, ":");
        link_addr(ifname, &if_dl);
        ADD_NEXT_SOCKADDR(RTA_IFP, (struct sockaddr_storage *)&if_dl, ifp);
#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
        (void) printf("Ok!\n");
#endif
        IPLIB_MESSAGE(("if_dl: %s.\n", link_ntoa(&if_dl)));
    }

    /* Set the MTU */
    if (flags & XNET_ROUTE_FLAG_MTU)
    {
        IPLIB_TRACE(("Adding the Maximum Transmit Unit option: "));
        q_rtmsg->hdr.rtm_rmx.rmx_mtu = routeEntry->MTU;
        /* Indicate which metrics will be set */
        q_rtmsg->hdr.rtm_inits |= RTV_MTU;
#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
        (void) printf("Ok!\n");
#endif
    }

    /* Set the IRTT */
    if (flags & XNET_ROUTE_FLAG_IRTT)
    {
        IPLIB_TRACE(("Adding the Initial Round-Time-Trip option: "));
        q_rtmsg->hdr.rtm_rmx.rmx_rtt = routeEntry->initialRTT;
        /* Indicate which metrics will be set */
        q_rtmsg->hdr.rtm_inits |= RTV_RTT;
#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
        (void) printf("Ok!\n");
#endif
    }
    /* Set the Type of the route */
    
#if 0
    /* Some checks */
    if (q_rtmsg->mask.sin_addr.s_addr)
    {
        uint32_t netmask = ~(ntohl(q_rtmsg->mask.sin_addr.s_addr));
        if ((q_rtmsg->hdr.rtm_flags & RTF_HOST) && netmask != 0)
        {
            IPLIB_ERROR(("route: netmask 0x%.8lx doesn't make sense with host route.\n", mask));
            l_ret = -1;
            goto end;
        }
        if (netmask & (netmask + 1))
        {
            IPLIB_ERROR(("route: bogus netmask 0x%.8lx.\n", mask));
                l_ret = -1;
                goto end;
            }
            netmask = (uint32_t)q_rtmsg->dst.sin_addr.s_addr;
            if (netmask & ~(q_rtmsg->mask.sin_addr.s_addr))
            {
                IPLIB_ERROR(("route: netmask doesn't match route address.\n"));
            l_ret = -1;
            goto end;
        }
    }
#endif

#ifdef _NETWORK_HELPER_DEBUG
    IPLIB_MESSAGE(("Query rtmsg\n"));
    IPLIB_MESSAGE(("-----------\n"));
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    print_msg(&q_rtmsg->hdr, q_rtmsg->hdr.rtm_msglen);
#endif
#endif /* _NETWORK_HELPER_DEBUG */

    /* Create the socket PF_ROUTE */
    l_sock_rt = xnet_get_route_message_socket();
    if (l_sock_rt < 0)
    {
        IPLIB_ERROR(("Failed to get the route socket: %li.\n",
                     l_sock_rt));
        l_ret = -1;
        goto end;
    }

    /* Write to the socket */
    if ((l_l = write(l_sock_rt, (char *)q_rtmsg, q_rtmsg->hdr.rtm_msglen)) < q_rtmsg->hdr.rtm_msglen)
    {
        if (l_l > 0)
        {
            IPLIB_ERROR(("write(): don't write the whole message (%lu < %lu).\n",
                        l_l, q_rtmsg->hdr.rtm_msglen));
        }
        else
        {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
            char errBuf[XNET_STRERROR_R_BUFFER_SIZE];
        
            memset(errBuf, 0, sizeof(errBuf));
            (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
            IPLIB_ERROR(("write(): could not %s route: %s(%u).\n",
                         (action == RTM_ADD) ? "add" :
                         (action == RTM_CHANGE) ? "change" :
                         (action == RTM_DELETE) ? "delete" : "UNKNOWN",
                          errBuf, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
            if (((action == RTM_DELETE) || (action == RTM_CHANGE)) &&
                (errno == ESRCH))
                errno = ENOENT;
        }
        l_ret = -1;
        goto end;
    }
    IPLIB_MESSAGE(("%lu byte%s ha%s been written in the routing socket.\n",
                l_l, l_l>1?"s":"", l_l>1?"ve":"s"));
    IPLIB_MESSAGE(("Is there some acknowledge message?\n"));
    pfd.fd = l_sock_rt;
    if ((p_ret = poll(&pfd, 1, 400)) < 1)
        IPLIB_ERROR(("No message from the kernel(p_ret = %i).\n", p_ret));
    else if (pfd.revents & (POLLIN|POLLPRI))
    {
        do {
            IPLIB_MESSAGE(("Try to read a message.\n"));
            l_l = 0;
            l_l = read(l_sock_rt, (char *)a_rtmsg, sizeof(*a_rtmsg));
            IPLIB_MESSAGE(("l_l = %lu.\n",l_l));
            if (l_l < sizeof(struct rt_msghdr)) {
                IPLIB_ERROR(("Message to short.\n"));
                if (lp < l_l) {
                    lp = l_l;
                    continue;
                } else {
                    IPLIB_ERROR(("Can't read more.\n"));
                    break;
                }
            }
            IPLIB_MESSAGE(("Messages received.\n"));
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
#ifdef _NETWORK_HELPER_DEBUG
            print_msg(&a_rtmsg->hdr, (uint16_t)l_l);
#endif /* _NETWORK_HELPER_DEBUG */
#endif
            if ((a_rtmsg->hdr.rtm_pid == 0) &&
                (a_rtmsg->hdr.rtm_seq == s_IPHelperSeqNumber) &&
                (a_rtmsg->hdr.rtm_flags & RTF_DONE)) {
                if ((errno = a_rtmsg->hdr.rtm_errno) != 0) {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
                    char errBuf[XNET_STRERROR_R_BUFFER_SIZE];
        
                    memset(errBuf, 0, sizeof(errBuf));
                    (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
                    IPLIB_ERROR(("Can't %s the route(%i): %s.\n",
                        action == RTM_ADD?"add":
                        action == RTM_DELETE?"delete":
                        action == RTM_CHANGE?"change":
                        "unknown",
                        errno,
                        errBuf));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
                    l_ret = -1;
                }
                IPLIB_MESSAGE(("Acknowledgement message received!\n"));
                break;
            }
        } while ((l_l > 0) &&
                 (a_rtmsg->hdr.rtm_seq != s_IPHelperSeqNumber ||
                  a_rtmsg->hdr.rtm_pid != 0));
#ifdef _NETWORK_HELPER_DEBUG
        if (l_l < 0)
            IPLIB_ERROR(("Can't read from routing socket.\n"));
        else {
            if (!(a_rtmsg->hdr.rtm_flags & RTF_DONE)) {
                /* The typical case is that the message has no RTF_DONE flags */
                IPLIB_MESSAGE(("Messages received without RTF_DONE.\n"));
                print_msg(&a_rtmsg->hdr, (uint16_t)l_l);
            }
        }
#endif
    }
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
    else
        IPLIB_ERROR(("Unknown error during waiting acknownledge message.\n"));
#endif

end:
    if (a_rtmsg != NULL)
        IPLIB_FREE(a_rtmsg);
    if (q_rtmsg != NULL)
        IPLIB_FREE(q_rtmsg);
    IPLIB_RETURN(MESSAGE, l_ret);
}


/*********************/
/*** API FUNCTIONS ***/
/*********************/

int32_t xnet_route_add_entry(const XNetRouteEntry * const routeEntry)
{
    int32_t l_ret = 0;
    IPLIB_ENTER(INFO, ("xnet_route_add_entry"));
#ifdef _NETWORK_HELPER_DEBUG
    if (routeEntry == NULL)
    {
        IPLIB_ERROR(("Invalid parameter: routeEntry is NULL.\n"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    else
        DisplayRouteEntry(routeEntry);
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
#endif
    l_ret = net_route_adddel_entry(RTM_ADD, routeEntry);
#ifdef _NETWORK_HELPER_DEBUG
end:
#endif
    IPLIB_RETURN(INFO, l_ret);
}


int32_t xnet_route_del_entry(const XNetRouteEntry * const routeEntry)
{
    int32_t l_ret = 0;
    IPLIB_ENTER(INFO, ("xnet_route_del_entry"));
#ifdef _NETWORK_HELPER_DEBUG
    if (routeEntry == NULL)
    {
        IPLIB_ERROR(("Invalid parameter: routeEntry is NULL.\n"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    else
        DisplayRouteEntry(routeEntry);
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
#endif
    l_ret = net_route_adddel_entry(RTM_DELETE, routeEntry);
#ifdef _NETWORK_HELPER_DEBUG
end:
#endif
    IPLIB_RETURN(INFO, l_ret);
}


int32_t xnet_route_change_entry(const XNetRouteEntry * const routeEntry)
{
    int32_t l_ret = 0;
    IPLIB_ENTER(INFO, ("xnet_route_change_entry"));
#ifdef _NETWORK_HELPER_DEBUG
    if (routeEntry == NULL)
    {
        IPLIB_ERROR(("Invalid parameter: routeEntry is NULL.\n"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    else
        DisplayRouteEntry(routeEntry);
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
#endif
    l_ret = net_route_adddel_entry(RTM_CHANGE, routeEntry);
#ifdef _NETWORK_HELPER_DEBUG
end:
#endif
    IPLIB_RETURN(INFO, l_ret);
}


int32_t xnet_route_get_table_entries(
        XNetRouteEntry * const tabEntries,
        const uint32_t numEntries,
        uint32_t * const numEntriesReturned,
        uint32_t tabFilter)
{
    int l_fd = -1;            /* File descriptor */
    int l_ret = 0;            /* Return code */
    int route_nb = 0;         /* Route number */
#if defined(_PATH_PROC_NET_ROUTE) || defined(_PATH_PROC_NET_IPV6_ROUTE)
    int nb_read = 0;          /* Number of bytes read */
    int nb_sscan = 0;         /* Return of sscanf */
    char *ptr;                /* Pointer in the buffer buff */
    int off7 = 0;             /* Offset in the file */
    char buff[XNET_BUFSIZ];   /* Buffer used to store the file */
#else /* _PATH_PROC_NET_ROUTE || _PATH_PROC_NET_IPV6_ROUTE */
    struct if_nameindex *if_ni = NULL;
    pid_t l_pid = 0;
    struct {
        struct rt_msghdr hdr;
        struct sockaddr_storage so_dst;
        struct sockaddr_storage so_msk;
        struct sockaddr_dl so_ifp;
    } rtmsg;
    struct xnet_rtmsg *a_rtmsg = NULL;
#endif /* _PATH_PROC_NET_ROUTE || _PATH_PROC_NET_IPV6_ROUTE */

    IPLIB_ENTER(INFO, ("xnet_route_get_table_entries"));

#ifdef _NETWORK_HELPER_DEBUG
#if 0 /* SMA REMOVE FROM ICD Issue2 */
    /* Check if we can do privileged operations */
    if (!IsSuperUser())
    {
        IPLIB_ERROR(("Insuffucient privileges.\n"));
        IPLIB_RETURN(INFO, EPERM);
    }
#endif /* SMA REMOVE FROM ICD Issue2 */

    if (((tabEntries == NULL) && (numEntries != 0)) ||
        (numEntriesReturned == NULL))
    {
        IPLIB_ERROR(("Invalid parameter !\n"));
        IPLIB_MESSAGE(("tabEntries=%p.\n", tabEntries));
        IPLIB_MESSAGE(("numEntries=%lu.\n", numEntries));
        IPLIB_MESSAGE(("numEntriesReturned=%lu.\n", *numEntriesReturned));
        l_ret = EINVAL;
        goto end;
    }

    if ((tabFilter != 0) &&
        ((tabFilter & (!(XNET_FILTER_IPV4|XNET_FILTER_IPV6|XNET_FILTER_REACHABLE_ENTRIES))) != 0))
    {
        IPLIB_ERROR(("Invalid filter (%#x)!\n", tabFilter));
        l_ret = EINVAL;
        goto end;
    }

    if ((numEntries == 0) && (tabEntries != NULL))
    {
        IPLIB_ERROR(("Not enough memory !\n"));
        IPLIB_MESSAGE(("tabEntries=%p.\n", tabEntries));
        IPLIB_MESSAGE(("numEntries=%lu.\n", numEntries));
        IPLIB_MESSAGE(("numEntriesReturned=%lu.\n", *numEntriesReturned));
        l_ret = ENOMEM;
        goto end;
    }
#endif /* _NETWORK_HELPER_DEBUG */

    /* Empty the buffer */
    if (tabEntries)
        memset((void *)tabEntries, 0, numEntries*sizeof(XNetRouteEntry));
    *numEntriesReturned = 0;

#ifdef _PATH_PROC_NET_ROUTE
    /* access to the _PATH_PROC_NET_ROUTE shall be serial */
    pthread_mutex_lock( &s_IPHelperRouteMutex );
    /* Open the file /proc/net/route */
    if ((l_fd = open(_PATH_PROC_NET_ROUTE, O_RDONLY)) < 0)
    {
        IPLIB_ERROR(("open(%s) failed !\n",_PATH_PROC_NET_ROUTE));
        l_ret = -1;
        pthread_mutex_unlock( &s_IPHelperRouteMutex );
        goto end;
    }

    /* Start the reading */
    do
    {
        /* Set the read pointer at the right place (i.e. at the begining of a new line) */
        if (lseek(l_fd, off7, SEEK_SET) < 0)
        {
            IPLIB_ERROR(("lseek(): error.\n"));
            l_ret = -1;
            goto end;
        }

        /* Read the file */
        if ((nb_read = read(l_fd, buff, sizeof(buff))) < 0)
        {
            IPLIB_ERROR(("read(): error.\n"));
            l_ret = -1;
            goto end;
        }

        /* Looking for the first linefeed */
        ptr = strchr(buff, '\n');

        /* Found */
        if (ptr)
        {
            XNetIfName l_devname;     /* Interface Name */
            unsigned long l_destination = 0, l_gateway = 0, l_mask = 0;
            uint32_t l_newflags = 0, l_refcnt = 0, l_use = 0, l_metric = 0, l_mtu = 0, l_window = 0, l_irtt = 0, l_flags = 0;
            /* Set a end of line */
            *ptr = 0;

            /* Update the offset */
            off7 += ptr - buff + 1;

            IPLIB_TRACE(("Display the line: %*s.\n", buff, sizeof(buff)));

            /* Isolate each field */
            nb_sscan = sscanf(buff, "%s %lX %lX %lX %d %d %d %lX %d %d %d\n",
                              l_devname, &l_destination, &l_gateway, &l_flags, &l_refcnt,
                              &l_use, &l_metric, &l_mask, &l_mtu, &l_window, &l_irtt);

            /* We found everything */
            if (nb_sscan == 11)
            {
                /* Is the route up ? */
                if ((l_flags & RTF_UP) &&
                    ((tabFilter == 0) || /* No filter */
                     ((tabFilter & (XNET_FILTER_IPV4|XNET_FILTER_REACHABLE_ENTRIES)) == XNET_FILTER_IPV4) || /* IPv4 allowed */
                     (((tabFilter & (XNET_FILTER_IPV6|XNET_FILTER_REACHABLE_ENTRIES)) == XNET_FILTER_REACHABLE_ENTRIES) && ((l_flags & (RTF_REJECT|RTF_BLACKHOLE)) == 0)))) /* Only IPv4 Reachable entries */
                {
                    /* If we have enough place to store the route */
                    if (route_nb < numEntries)
                    {
                        struct sockaddr_in *sin = (struct sockaddr_in *)&tabEntries[route_nb].destination;
                        uint8_t l_devname_len = strlen(l_devname);

                        /* Destination address */
                        sin->sin_family = AF_INET;
                        sin->sin_len = sizeof(*sin);
                        sin->sin_port = 0;
                        sin->sin_addr.s_addr = (in_addr_t)l_destination;

                        /* Gateway address */
                        sin = (struct sockaddr_in *)&tabEntries[route_nb].gateway;
                        sin->sin_family = AF_INET;
                        sin->sin_len = sizeof(*sin);
                        sin->sin_port = 0;
                        sin->sin_addr.s_addr = (in_addr_t)l_gateway;

                        /* Netmask address */
                        sin = (struct sockaddr_in *)&tabEntries[route_nb].netmask;
                        sin->sin_family = AF_INET;
                        sin->sin_len = sizeof(*sin);
                        sin->sin_port = 0;
                        sin->sin_addr.s_addr = (in_addr_t)l_mask;

                        l_newflags = 0;
                        /* INTERFACE */
                        if ((l_devname_len > 0) &&
                            (l_devname_len < sizeof(tabEntries[route_nb].interface)))
                        {
                            strncpy(tabEntries[route_nb].interface, l_devname, sizeof(tabEntries[route_nb].interface));
                            l_newflags |= XNET_ROUTE_FLAG_INTERFACE;
                        }

                        /* Flags */
                        if (l_flags & RTF_GATEWAY)
                            l_newflags |= XNET_ROUTE_FLAG_GATEWAY;
                        if (l_flags & RTF_HOST)
                            l_newflags |= XNET_ROUTE_FLAG_HOST;
                        else
                            l_newflags |= XNET_ROUTE_FLAG_NET;

                        /* MTU */
                        if (l_mtu >= IPV4_MIN_MTU) /* 68 */
                            l_newflags |= XNET_ROUTE_FLAG_MTU;
                        else
                            l_mtu = 0;
                        tabEntries[route_nb].MTU = l_mtu;

                        /* IRTT */
                        if (l_irtt != 0)
                        {
                            l_newflags |= XNET_ROUTE_FLAG_IRTT;
                            tabEntries[route_nb].initialRTT = l_irtt;
                        }

                        /* FLAGS */
                        tabEntries[route_nb].flags = l_newflags;

                        /* TYPE */
                        tabEntries[route_nb].type = xnet_translate_rtf_to_type(l_flags);
                    }

                    /* Update the route number */
                    route_nb++;
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
                    {
                        char l_strflags[8] = "";
                        char l_strtype[8] = "";

                        /* Display the route */
                        IPLIB_MESSAGE(("Route Number : %d.\n", route_nb));
                        IPLIB_MESSAGE(("==============\n"));
                        IPLIB_MESSAGE(("destination = 0x%lX.\n", l_destination));
                        IPLIB_MESSAGE(("mask        = 0x%lX.\n", l_mask));
                        IPLIB_MESSAGE(("gateway     = 0x%lX.\n", l_gateway));
                        IPLIB_MESSAGE(("interface   = %s.\n", l_devname));
                        FlagsRouteEntry(l_newflags, l_strflags, sizeof(l_strflags));
                        TypeRouteEntry(l_flags, l_strtype, sizeof(l_strtype));

                        IPLIB_MESSAGE(("flags       = %s (0x%.8x).\n", l_strflags, l_newflags));
                        IPLIB_MESSAGE(("type        = %s (0x%.8x).\n", l_strtype, tabEntries[route_nb].type));
                        IPLIB_MESSAGE(("mtu         = %d.\n", l_mtu));
                        IPLIB_MESSAGE(("irtt        = %d.\n", l_irtt));
                        IPLIB_MESSAGE(("metric      = %d.\n", l_metric));
                        IPLIB_MESSAGE(("refcnt      = %d.\n", l_refcnt));
                        IPLIB_MESSAGE(("use         = %d.\n", l_use));
                        IPLIB_MESSAGE(("window      = %d.\n", l_window));
                    }
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
                }
            }
        }
        else                /* The newline is not found, we exit */
            break;
    }
    while (nb_read);
#endif /* _PATH_PROC_NET_ROUTE */
#ifdef _PATH_PROC_NET_IPV6_ROUTE
    IPLIB_ERROR(("The dump of the IPv6 route table has NOT been implemented yet.\n"));
#if 0 /* SMA NOT YET IMPLEMENTED */
    /*
     * All this part of the code has not been finished to be implemented
     * XXX: This can NOT work as is!
     */ 
    /* First of all, close the previous opened file if needed */
    if (l_fd >= 0) {
        (void)close(l_fd);
        l_fd = -1;
    }
    /* Open the file /proc/net/ipv6_route */
    if ((l_fd = open(_PATH_PROC_NET_IPV6_ROUTE, O_RDONLY)) < 0)
    {
        IPLIB_ERROR(("open(%s) failed !\n",_PATH_PROC_NET_IPV6_ROUTE));
        pthread_mutex_unlock( &s_IPHelperRouteMutex );
    }
    else
    /* Start the reading */
    do
    {
        /* Set the read pointer at the right place (i.e. at the begining of a new line) */
        if (lseek(l_fd, off7, SEEK_SET) < 0)
        {
            IPLIB_ERROR(("lseek(): error.\n"));
            l_ret = -1;
            goto end;
        }

        /* Read the file */
        if ((nb_read = read(l_fd, buff, sizeof(buff))) < 0)
        {
            IPLIB_ERROR(("read(): error.\n"));
            l_ret = -1;
            goto end;
        }

        /* Looking for the first linefeed */
        ptr = strchr(buff, '\n');

        /* Found */
        if (ptr)
        {
            XNetIfName l_devname;     /* Interface Name */
            char l_destination[INET6_ADDRSTRLEN], l_gateway[INET6_ADDRSTRLEN], l_source[INET6_ADDRSTRLEN];
            uint32_t l_newflags = 0, l_refcnt = 0, l_use = 0, l_metric = 0, l_mtu = 0, l_window = 0, l_irtt = 0, l_flags = 0;
            uint8_t l_prefixlen = 0, l_s_prefixlen = 0;
            /* Set a end of line */
            *ptr = 0;

            /* Update the offset */
            off7 += ptr - buff + 1;

                IPLIB_MESSAGE(("Display the line: %*s.\n", buff, sizeof(buff)));

            /* Isolate each field */
            /*
             * # cat /proc/net/ipv6_route
00000000000000000000000000000000 00 00000000000000000000000000000000 00
+------------------------------+ ++ +------------------------------+ ++
|                                |  |                                |
1                                2  3                                4
¬ 00000000000000000000000000000000 ffffffff 00000001 00000001 00200200 lo
¬ +------------------------------+ +------+ +------+ +------+ +------+ ++
¬ |                                |        |        |        |        |
¬ 5                                6        7        8        9        10
            *   
            *
            * 1.  Le réseau de destination IPv6 affiché grâce à 32 caractères hexadécimaux sans le séparateur ":"
            * 2.  La longueur du préfixe de destination IPv6 en hexadécimal
            * 3.  Le réseau source IPv6 affiché grâce à 32 caractères hexadécimaux sans le séparateur ":"
            * 4.  La longueur du préfixe de la source IPv6 en hexadécimal
            * 5.  Le prochain saut IPv6 affiché grâce à 32 caractères hexadécimaux sans le séparateur ":"
            * 6.  La distance en hexadécimal
            * 7.  Compteur de référence
            * 8.  Compteur d'utilisation
            * 9.  Les drapeaux
            * 10.  Nom du périphérique
            */
            nb_sscan = sscanf(buff, "%s %x %s %x %s %x %lu %lu %lX %s\n",
                              l_destination, &l_prefixlen, l_source, l_s_prefixlen, l_gateway,
                              distance, &l_refcnt, &l_use, &l_flags, l_devname);

            /* We found everything */
            if (nb_sscan == 10)
            {
                /* Is the route up ? */
                if (l_flags & RTF_UP)
                {
                    /* If we have enough place to store the route */
                    if (route_nb < numEntries)
                    {
                        /*
                         * XXX: Missing the copy of destination, netmask and gateway 
                         */
                        if (strlen(tabEntries[route_nb].interface) > 0)
                        {
                            strncpy(tabEntries[route_nb].interface, l_devname, sizeof(tabEntries[route_nb].interface));
                            l_newflags |= XNET_ROUTE_FLAG_INTERFACE;
                        }

                        /* Flags */
                        l_newflags = 0;
                        if (l_flags & RTF_GATEWAY)
                            l_newflags |= XNET_ROUTE_FLAG_GATEWAY;
                        if (l_flags & RTF_HOST)
                            l_newflags |= XNET_ROUTE_FLAG_HOST;

                        /* MTU */
                        if (l_mtu >= IPV6_MIN_MTU) /* 1280 */
                            l_newflags |= XNET_ROUTE_FLAG_MTU;
                        else
                            l_mtu = 0;
                        tabEntries[route_nb].MTU = l_mtu;

                        /* IRTT */
                        if (l_irtt != 0)
                        {
                            l_newflags |= XNET_ROUTE_FLAG_IRTT;
                            tabEntries[route_nb].initialRTT = l_irtt;
                        }

                        /* FLAGS */
                        tabEntries[route_nb].flags = l_newflags;

                        /* TYPE */
                        tabEntries[route_nb].type = xnet_translate_rtf_to_type(l_flags);
                    }

                    /* Update the route number */
                    route_nb++;

#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
                    {
                        char l_strflags[8] = "";
                        char l_strtype[8] = "";

                        /* Display the route */
                        IPLIB_MESSAGE(("Route Number : %d\n", route_nb));
                        IPLIB_MESSAGE(("==============\n"));
                        IPLIB_MESSAGE(("destination = %lX.\n", l_destination));
                        IPLIB_MESSAGE(("mask        = %lX.\n", l_mask));
                        IPLIB_MESSAGE(("gateway     = %lX.\n", l_gateway));
                        IPLIB_MESSAGE(("interface   = %s.\n", l_devname));
                        FlagsRouteEntry(l_newflags, l_strflags, sizeof(l_strflags));
                        TypeRouteEntry(l_flags, l_strtype, sizeof(l_strtype));


                        IPLIB_MESSAGE(("flags       = %s (0x%.8x).\n", l_strflags, l_newflags));
                        IPLIB_MESSAGE(("type        = %s (0x%.8x).\n", l_strtype, tabEntries[route_nb].type));
                        IPLIB_MESSAGE(("mtu         = %d.\n", l_mtu));
                        IPLIB_MESSAGE(("irtt        = %d.\n", l_irtt));
                        IPLIB_MESSAGE(("metric      = %d.\n", l_metric));
                        IPLIB_MESSAGE(("refcnt      = %d.\n", l_refcnt));
                        IPLIB_MESSAGE(("use         = %d.\n", l_use));
                        IPLIB_MESSAGE(("window      = %d.\n", l_window));
                    }
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
                }
            }
        }
        else                /* The newline is not found, we exit */
            break;
    }
    while (nb_read);
#endif /* SMA NOT YET IMPLEMENTED */
#endif /* _PATH_PROC_NET_IPV6_ROUTE */
#if !defined(_PATH_PROC_NET_ROUTE) && !defined(_PATH_PROC_NET_IPV6_ROUTE)
    /* Clean the query message */
    memset(&rtmsg, 0, sizeof(&rtmsg));

    /* Set the version */
    rtmsg.hdr.rtm_version = RTM_VERSION;

    /* Set the pid */
    rtmsg.hdr.rtm_pid = l_pid = getpid() << (sizeof(rtmsg.hdr.rtm_pid)*8/2)
                            |pthread_self();

    /* Increase the sequence number */
    rtmsg.hdr.rtm_seq = ++s_IPHelperSeqNumber;

    /* Indicate sockaddr_in in the message */
    rtmsg.hdr.rtm_addrs = 0;

    /* Indicate the type of request */
    rtmsg.hdr.rtm_type = RTM_GET;

    /* Indicate the size of the message */
    rtmsg.hdr.rtm_msglen = sizeof(struct rt_msghdr) + 1*sizeof(struct sockaddr);

    /* Initialize so_dst */
    rtmsg.so_dst.ss_family = AF_INET;
    rtmsg.so_dst.ss_len = sizeof(struct sockaddr_storage);

    /* Initialize so_msk */
    rtmsg.so_msk.ss_family = AF_INET;
    rtmsg.so_msk.ss_len = sizeof(struct sockaddr_storage);

    /* Initialize so_ifp */
    rtmsg.so_ifp.sdl_family = AF_LINK;
    rtmsg.so_ifp.sdl_len = sizeof(struct sockaddr_dl);
    rtmsg.so_ifp.sdl_type = IFT_ETHER;
    rtmsg.so_ifp.sdl_alen = ETHER_ADDR_LEN;

    /* Indicate that some sockaddr structures are added */
    rtmsg.hdr.rtm_addrs |= RTA_DST|RTA_NETMASK|RTA_IFP;

    /* Get the list of all interface */
    if_ni = if_nameindex();
    if (if_ni == NULL)
    {
        IPLIB_ERROR(("Can't get the interface list.\n"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
    while (if_ni &&
           if_ni->if_index != 0)
    {
        ssize_t l = 0;

        /* Clean the answer message */
        if (a_rtmsg == NULL)
        {
            if ((a_rtmsg = (struct xnet_rtmsg *)IPLIB_MALLOC(sizeof(*a_rtmsg)))
                    == NULL)
            {
                IPLIB_ERROR(("Can't allocate a_rtmsg.\n"));
                errno = ENOMEM;
                l_ret = -1;
                goto end;
            }
        }
        memset(a_rtmsg, 0, sizeof(*a_rtmsg));

        /* Indicate the index of the interface */
        rtmsg.hdr.rtm_index = if_ni->if_index;
        rtmsg.so_ifp.sdl_index = if_ni->if_index;
        rtmsg.so_ifp.sdl_nlen = strlen(if_ni->if_name);
        sprintf(rtmsg.so_ifp.sdl_data, if_ni->if_name, rtmsg.so_ifp.sdl_nlen);

#ifdef _NETWORK_HELPER_DEBUG
        IPLIB_MESSAGE(("Query route message\n"));
        IPLIB_MESSAGE(("-------------------\n"));
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
        print_msg(&rtmsg.hdr, rtmsg.hdr.rtm_msglen);
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
#endif
        /* Get the route socket */
        l_fd = xnet_get_route_message_socket();
        /* Write to the socket */
        if (write(l_fd, (char *)&rtmsg, rtmsg.hdr.rtm_msglen) < 0)
        {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
            char errBuf[XNET_STRERROR_R_BUFFER_SIZE];
        
            memset(errBuf, 0, sizeof(errBuf));
            (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
            IPLIB_ERROR(("write(): could not get route: %s.\n", errBuf));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
            l_ret = -1;
            goto end;
        }
        do {
            IPLIB_MESSAGE(("Try to read a message.\n"));
            l = read(l_fd, (char *)a_rtmsg, sizeof(*a_rtmsg));
            IPLIB_MESSAGE(("l = %lu.\n",l));
#ifdef _NETWORK_HELPER_DEBUG
            IPLIB_MESSAGE(("Messages received.\n"));
            print_msg((struct rt_msghdr *)a_rtmsg, (uint16_t)l);
#endif
            if ((a_rtmsg->hdr.rtm_pid == 0) &&
                (a_rtmsg->hdr.rtm_seq == s_IPHelperSeqNumber) &&
                (a_rtmsg->hdr.rtm_flags & RTF_DONE)) {
                if ((errno = a_rtmsg->hdr.rtm_errno) != 0) {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
                    char errBuf[XNET_STRERROR_R_BUFFER_SIZE];
        
                    memset(errBuf, 0, sizeof(errBuf));
                    (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
                    IPLIB_ERROR(("Can't dump the route(%i): %s.\n",
                        errno,
                        errBuf));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
                    l_ret = -1;
                } else
                    route_nb++;
#ifdef _NETWORK_HELPER_DEBUG
                IPLIB_MESSAGE(("Acknowledgement message received!\n"));
#endif
                break;
            }
        } while (l > 0 &&
                 (a_rtmsg->hdr.rtm_seq != s_IPHelperSeqNumber ||
                  a_rtmsg->hdr.rtm_pid != 0));
#ifdef _NETWORK_HELPER_DEBUG
        if (l < 0)
            IPLIB_ERROR(("read from routing socket.\n"));
        else {
            print_msg((struct rt_msghdr *)a_rtmsg, (uint16_t)l);
        }
#endif
        if_ni = if_ni + 1;
    }
#endif /* !_PATH_PROC_NET_ROUTE && !_PATH_PROC_NET_IPV6_ROUTE */

end:
    if (l_fd >= 0)
    {
        (void)close(l_fd);
        l_fd = -1;
#if defined(_PATH_PROC_NET_ROUTE) || defined(_PATH_PROC_NET_IPV6_ROUTE)
        pthread_mutex_unlock( &s_IPHelperRouteMutex );
#endif /* _PATH_PROC_NET_ROUTE || _PATH_PROC_NET_IPV6_ROUTE */
    }

    /* There are more routes but not enough space to store them */
    if (route_nb > numEntries) {
        errno = EOVERFLOW;
        l_ret = -1;
    }

    *numEntriesReturned = route_nb;

#if !defined(_PATH_PROC_NET_ROUTE) && !defined(_PATH_PROC_NET_IPV6_ROUTE)
    if (if_ni != NULL)
        if_freenameindex(if_ni);
    if (a_rtmsg != NULL)
        IPLIB_FREE(a_rtmsg);
#endif /* !_PATH_PROC_NET_ROUTE  && !_PATH_PROC_NET_IPV6_ROUTE */

    IPLIB_RETURN(INFO, l_ret);
}

