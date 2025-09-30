#include <errno.h>
#include <crtip.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <net/if_dl.h>

#include <nds/xnet.h>

#include <IPHelperInt.h>
#include <IPHelperMsgSocketBsd.h>

#include <BSD/sys/time.h>
#include <BSD/net/if.h>
#include <BSD/sys/socket.h>

uint32_t s_IPHelperSeqNumber = 0;
static int32_t  s_IPHelperSockMsgInitialized = 0;

static int s_IPHelperRouteSocket = -1;

int32_t xnet_socket_message_initialize(void)
{
    int32_t l_ret = 0;
    IPLIB_ENTER(MESSAGE, ("xnet_socket_message_initialize"));
    /* already lock with the init mutex */

    if (s_IPHelperSockMsgInitialized <= 0)
    {
        /* Create the socket PF_ROUTE */
        if (s_IPHelperRouteSocket == -1)
        {
            if ((s_IPHelperRouteSocket = socket(PF_ROUTE, SOCK_RAW, 0)) < 0)
            {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
                char errBuf[XNET_STRERROR_R_BUFFER_SIZE];

                memset(errBuf, 0, sizeof(errBuf));
                (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
                IPLIB_ERROR(("socket(): could not get routes: %s.\n", errBuf));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
                l_ret = -1;
                goto end;
            }
        }
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
        else
            IPLIB_ERROR(("The route socket is already initialized(%i).\n",
                        s_IPHelperRouteSocket));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */

        s_IPHelperSeqNumber = 0;
        IPLIB_MESSAGE(("IPHelper Socket Message Library initialized(%li).\n",
                    s_IPHelperSockMsgInitialized));
    }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    else
        IPLIB_MESSAGE(("Socket Message already initialized(%li).\n",
                    s_IPHelperSockMsgInitialized));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
    s_IPHelperSockMsgInitialized++;
end:
    IPLIB_RETURN(MESSAGE, 0);
}

int32_t xnet_socket_message_terminate(void)
{
    int32_t l_ret = 0;
    IPLIB_ENTER(MESSAGE, ("xnet_socket_message_terminate"));

    if (s_IPHelperSockMsgInitialized > 0)
    {
        if (s_IPHelperSockMsgInitialized == 1)
        {
            /* Close the socket PF_ROUTE */
            if (s_IPHelperRouteSocket != -1)
            {
                if (close(s_IPHelperRouteSocket) < 0)
                {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
                    char errBuf[XNET_STRERROR_R_BUFFER_SIZE];

                    memset(errBuf, 0, sizeof(errBuf));
                    (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
                    IPLIB_ERROR(("Faield to close the route socket(%i): %s.\n",
                                s_IPHelperRouteSocket, errBuf));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
                    l_ret = -1;
                    goto end;
                }
                s_IPHelperRouteSocket = -1;
            }
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
            else
                IPLIB_ERROR(("The route socket is already closed.\n"));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
        }
        s_IPHelperSockMsgInitialized--;
        IPLIB_MESSAGE(("IPHelper Socket Message Library terminated(%li).\n",
                      s_IPHelperSockMsgInitialized));
    }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    else
        IPLIB_MESSAGE(("Socket Message not yet initialized(%li).\n",
                    s_IPHelperSockMsgInitialized));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
end:
    IPLIB_RETURN(MESSAGE, l_ret);
}

int xnet_get_route_message_socket(void)
{
    return s_IPHelperRouteSocket;
}

#define ROUNDUP(a) \
    ((a) > 0 ? (1 + (((a) - 1) | (sizeof(long) - 1))) : sizeof(long))

#ifdef _NETWORK_HELPER_DEBUG
char *msgtypes[] = {
    "",
    "RTM_ADD: Add Route",
    "RTM_DELETE: Delete Route",
    "RTM_CHANGE: Change Metrics or flags",
    "RTM_GET: Report Metrics",
    "RTM_LOSING: Kernel Suspects Partitioning",
    "RTM_REDIRECT: Told to use different route",
    "RTM_MISS: Lookup failed on this address",
    "RTM_LOCK: fix specified metrics",
    "RTM_OLDADD: caused by SIOCADDRT",
    "RTM_OLDDEL: caused by SIOCDELRT",
    "RTM_RESOLVE: Route created by cloning",
    "RTM_NEWADDR: address being added to iface",
    "RTM_DELADDR: address being removed from iface",
    "RTM_IFINFO: iface status change",
    "RTM_NEWMADDR: new multicast group membership on iface",
    "RTM_DELMADDR: multicast group membership removed from iface",
    "RTM_IFANNOUNCE: interface arrival/departure",
    0,
};

char metricnames[] =
"\011pksent\010rttvar\7rtt\6ssthresh\5sendpipe\4recvpipe\3expire\2hopcount"
"\1mtu";
char routeflags[] =
"\1UP\2GATEWAY\3HOST\4REJECT\5DYNAMIC\6MODIFIED\7DONE\010MASK_PRESENT"
"\011CLONING\012XRESOLVE\013LLINFO\014STATIC\015BLACKHOLE\016b016"
"\017PROTO2\020PROTO1\021PRCLONING\022WASCLONED\023PROTO3\024CHAINDELETE"
"\025PINNED\026LOCAL\027BROADCAST\030MULTICAST";
char ifnetflags[] =
"\1UP\2BROADCAST\3DEBUG\4LOOPBACK\5PTP\6b6\7RUNNING\010NOARP"
"\011PPROMISC\012ALLMULTI\013OACTIVE\014SIMPLEX\015LINK0\016LINK1"
"\017LINK2\020MULTICAST";
char addrnames[] =
"\1DST\2GATEWAY\3NETMASK\4GENMASK\5IFP\6IFA\7AUTHOR\010BRD";

/* Don't use any IPLIB_ macro */
const char *
routename(sa)
    struct sockaddr *sa;
{
    register char *cp = NULL;
    static char line[HOST_NAME_MAX + 1];
    static char domain[HOST_NAME_MAX + 1];
    static int first = 1;

    if (first) {
        first = 0;
        if (gethostname(domain, HOST_NAME_MAX) == 0 &&
            (((cp = strchr((const char *)domain, '.'))  != NULL))) {
            domain[HOST_NAME_MAX] = '\0';
            (void) strcpy(domain, cp + 1);
        } else
            domain[0] = '\0';
    }

    if (sa->sa_len == 0)
        strcpy(line, "default");
    else switch (sa->sa_family) {

    case AF_INET:
        {    struct in_addr in;
        in = ((struct sockaddr_in *)sa)->sin_addr;

        cp = 0;
        if (in.s_addr == INADDR_ANY || sa->sa_len < 4)
            cp = "default";
        if (cp) {
            strncpy(line, cp, sizeof(line) - 1);
            line[sizeof(line) - 1] = '\0';
        } else
            (void) sprintf(line, "%s", inet_ntoa(in));
        break;
        }

    case AF_INET6:
    {
        struct sockaddr_in6 sin6; /* use static var for safety */
        int niflags = 0;
#ifdef NI_WITHSCOPEID
        niflags = NI_WITHSCOPEID;
#endif

        memset(&sin6, 0, sizeof(sin6));
        memcpy(&sin6, sa, sa->sa_len);
        sin6.sin6_len = sizeof(struct sockaddr_in6);
        sin6.sin6_family = AF_INET6;
#ifdef __KAME__
        if (sa->sa_len == sizeof(struct sockaddr_in6) &&
            (IN6_IS_ADDR_LINKLOCAL(&sin6.sin6_addr) ||
             IN6_IS_ADDR_MC_LINKLOCAL(&sin6.sin6_addr)) &&
            sin6.sin6_scope_id == 0) {
            sin6.sin6_scope_id =
                ntohs(*(u_int16_t *)&sin6.sin6_addr.s6_addr[2]);
            sin6.sin6_addr.s6_addr[2] = 0;
            sin6.sin6_addr.s6_addr[3] = 0;
        }
#endif
        niflags |= NI_NUMERICHOST;
        if (getnameinfo((struct sockaddr *)&sin6, sin6.sin6_len,
            line, sizeof(line), NULL, 0, niflags) != 0)
            strncpy(line, "invalid", sizeof(line));

        return (line);
    }

    case AF_LINK:
        return (link_ntoa((struct sockaddr_dl *)sa));

    default:
        {    u_short *s = (u_short *)sa;
        u_short *slim = s + ((sa->sa_len + 1) >> 1);
        char *cp = line + sprintf(line, "(%d)", sa->sa_family);
        char *cpe = line + sizeof(line);

        while (++s < slim && cp < cpe) /* start with sa->sa_data */
            cp += snprintf(cp, cpe - cp, " %x", *s);
        break;
        }
    }
    return (line);
}

/* Don't use any IPLIB_ macro */
void
bprintf(fp, b, s)
    register FILE *fp;
    register int b;
    register u_char *s;
{
    register int i;
    int gotsome = 0;

    if (b == 0)
        return;
    while ((i = *s++) != 0) {
        if (b & (1 << (i-1))) {
            if (gotsome == 0)
                i = '<';
            else
                i = ',';
            (void) putc(i, fp);
            gotsome = 1;
            for (; (i = *s) > 32; s++)
                (void) putc(i, fp);
        } else
            while (*s > 32)
                s++;
    }
    if (gotsome)
        (void) putc('>', fp);
}
#endif /* _NETWORK_HELPER_DEBUG */

#define ADVANCE(x, n) (x += ROUNDUP((n)->sa_len))

#ifdef _NETWORK_HELPER_DEBUG
void
pmsg_addrs(cp, addrs)
    char    *cp;
    int    addrs;
{
    register struct sockaddr *sa;
    int i;

    /* Use the name of the called function to get the right alignment */
    IPLIB_ENTER(QUIET, ("pmsg_common"));
    if (addrs == 0) {
        (void) printf("\n");
        IPLIB_VOID_RETURN(QUIET);
    }
    IPLIB_TRACE(("sockaddrs: "));
    bprintf(stdout, addrs, (u_char *)addrnames);
    (void) printf("\n");
    for (i = 1; i; i <<= 1)
        if (i & addrs) {
            sa = (struct sockaddr *)cp;
            (void) printf(" %s", routename(sa));
            ADVANCE(cp, sa);
        }
    (void) printf("\n");
    (void) fflush(stdout);
    IPLIB_VOID_RETURN(QUIET);
}

void
pmsg_common(rtm)
    register struct rt_msghdr *rtm;
{
    IPLIB_ENTER(QUIET, ("pmsg_common"));
    IPLIB_TRACE(("locks: "));
    bprintf(stdout, (int)rtm->rtm_rmx.rmx_locks, (u_char *)metricnames);
    (void) printf(" inits: ");
    bprintf(stdout, (int)rtm->rtm_inits, (u_char *)metricnames);
    (void) printf("\n");
    pmsg_addrs(((char *)(rtm + 1)), rtm->rtm_addrs);
    IPLIB_VOID_RETURN(QUIET);
}

void
print_msg(struct rt_msghdr *rtm, uint16_t msglen)
{
#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
    struct if_msghdr *ifm;
    struct ifa_msghdr *ifam;
#ifdef RTM_NEWMADDR
    struct ifma_msghdr *ifmam;
#endif
    struct if_announcemsghdr *ifan;
    struct sockaddr *dst = NULL, *gate = NULL, *mask = NULL, *brd = NULL;
    struct sockaddr_dl *ifp = NULL;
    int addrs = 0, flags = 0;
    register struct sockaddr *sa;
    register char *cp;
    register int i;

    IPLIB_ENTER(TRACE, ("print_msg"));
    if (rtm->rtm_version != RTM_VERSION) {
        IPLIB_MESSAGE(("routing message version %d not understood.\n",
            rtm->rtm_version));
        IPLIB_VOID_RETURN(TRACE);
    }
    if (msgtypes[rtm->rtm_type] != NULL)
        IPLIB_TRACE(("%s: ", msgtypes[rtm->rtm_type]));
    else
        IPLIB_TRACE(("#%d: ", rtm->rtm_type));
    (void) printf("len %d, ", rtm->rtm_msglen);
    switch (rtm->rtm_type) {
    case RTM_IFINFO:
        ifm = (struct if_msghdr *)rtm;
        cp = ((char *)(ifm + 1));
        addrs = ifm->ifm_addrs;
        flags = ifm->ifm_flags;
        (void) printf("if# %d, flags:", ifm->ifm_index);
        bprintf(stdout, flags, (u_char *)ifnetflags);
        (void) printf("\n");
        IPLIB_TRACE(("sock@ flags: "));
        bprintf(stdout, addrs, (u_char *)addrnames);
        (void) printf("\n");
        break;
    case RTM_NEWADDR:
    case RTM_DELADDR:
        ifam = (struct ifa_msghdr *)rtm;
        cp = ((char *)(ifam + 1));
        addrs = ifam->ifam_addrs;
        flags = ifam->ifam_flags;
        (void) printf("metric %d, flags:", ifam->ifam_metric);
        bprintf(stdout, flags, (u_char *)ifnetflags);
        (void) printf("\n");
        IPLIB_TRACE(("sock@ flags: "));
        bprintf(stdout, addrs, (u_char *)addrnames);
        (void) printf("\n");
        break;
#ifdef RTM_NEWMADDR
    case RTM_NEWMADDR:
    case RTM_DELMADDR:
        ifmam = (struct ifma_msghdr *)rtm;
        cp = ((char *)(ifmam + 1));
        addrs = ifmam->ifmam_addrs;
        flags = ifmam->ifmam_flags;
        IPLIB_TRACE(("sock@ flags: "));
        bprintf(stdout, addrs, (u_char *)addrnames);
        (void) printf("\n");
        break;
#endif
    case RTM_IFANNOUNCE:
        ifan = (struct if_announcemsghdr *)rtm;
        (void) printf("if# %d, what: ", ifan->ifan_index);
        switch (ifan->ifan_what) {
        case IFAN_ARRIVAL:
            (void) printf("arrival\n");
            break;
        case IFAN_DEPARTURE:
            (void) printf("departure\n");
            break;
        default:
            (void) printf("#%d\n", ifan->ifan_what);
            break;
        }
        break;

    default:
        cp = ((char *)(rtm + 1));
        addrs = rtm->rtm_addrs;
        flags = (int)rtm->rtm_flags;
        (void ) printf("pid: %ld, seq %d, errno %d,  index %lu\n",
            (long)rtm->rtm_pid, rtm->rtm_seq, rtm->rtm_errno, rtm->rtm_index);
        IPLIB_TRACE(("      flags: "));
        bprintf(stdout, flags, (u_char *)routeflags);
        (void) printf("\n");
        IPLIB_TRACE(("sock@ flags: "));
        bprintf(stdout, addrs, (u_char *)addrnames);
        (void) printf("\n");
    }
    if (rtm->rtm_msglen > msglen) {
        IPLIB_ERROR(("message length mismatch, in packet %d, returned %d.\n",
              rtm->rtm_msglen, msglen));
    }
    if ((rtm->rtm_type < 0xc) &&
        (rtm->rtm_errno)) {
        errno = rtm->rtm_errno;
        IPLIB_ERROR(("message indicates error %d.\n", errno));
        IPLIB_VOID_RETURN(TRACE);
    }
    if (addrs)
        for (i = 1; i; i <<= 1)
            if (i & addrs) {
                sa = (struct sockaddr *)cp;
                switch (i) {
                case RTA_DST:
                    dst = sa;
                    break;
                case RTA_GATEWAY:
                    gate = sa;
                    break;
                case RTA_NETMASK:
                    mask = sa;
                    break;
                case RTA_BRD:
                    brd = sa;
                    break;
                case RTA_IFP:
                    if (sa->sa_family == AF_LINK &&
                       ((struct sockaddr_dl *)sa)->sdl_nlen)
                        ifp = (struct sockaddr_dl *)sa;
                    break;
                }
                ADVANCE(cp, sa);
            }
    if (dst && mask)
        mask->sa_family = dst->sa_family;    /* XXX */
    if (dst)
        IPLIB_MESSAGE(("destination: %s.\n", routename(dst)));
    if (mask)
        IPLIB_MESSAGE(("       mask: %s.\n", routename(mask)));
    if (gate && flags & RTF_GATEWAY)
        IPLIB_MESSAGE(("    gateway: %s.\n", routename(gate)));
    if (brd)
        IPLIB_MESSAGE(("  broadcast: %s.\n", routename(brd)));
    if (ifp)
        IPLIB_MESSAGE(("  interface: %.*s.\n",
            ifp->sdl_nlen, ifp->sdl_data));

    if (rtm->rtm_type < 0xc)
    {
#define lock(f)    ((rtm->rtm_rmx.rmx_locks & __CONCAT(RTV_,f)) ? 'L' : ' ')
#define msec(u)    (((u) + 500) / 1000)        /* usec to msec */

        IPLIB_MESSAGE(("recvpipe  sendpipe  ssthresh  rtt,"\
                    "msec    rttvar  hopcount      mtu     expire\n"));
        IPLIB_TRACE(("%8ld%c ", rtm->rtm_rmx.rmx_recvpipe, lock(RPIPE)));
        (void)printf("%8ld%c ", rtm->rtm_rmx.rmx_sendpipe, lock(SPIPE));
        (void)printf("%8ld%c ", rtm->rtm_rmx.rmx_ssthresh, lock(SSTHRESH));
        (void)printf("%8ld%c ", msec(rtm->rtm_rmx.rmx_rtt), lock(RTT));
        (void)printf("%8ld%c ", msec(rtm->rtm_rmx.rmx_rttvar), lock(RTTVAR));
        (void)printf("%8ld%c ", rtm->rtm_rmx.rmx_hopcount, lock(HOPCOUNT));
        (void)printf("%8ld%c ", rtm->rtm_rmx.rmx_mtu, lock(MTU));
#if 0 /* SMA REMOVE */
        if (rtm->rtm_rmx.rmx_expire)
            rtm->rtm_rmx.rmx_expire -= time(0);
#endif
        (void)printf("%8ld%c\n", rtm->rtm_rmx.rmx_expire, lock(EXPIRE));
#undef lock
#undef msec
    }
    IPLIB_VOID_RETURN(TRACE);
#endif /* IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL */
}
#endif /* _NETWORK_HELPER_DEBUG */


