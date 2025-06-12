#include <crtip.h>
#include <nds/xnet.h>
#include <IPHelperInt.h>
#include <errno.h>
#include <unistd.h>
#include <poll.h>
#include <pthread.h>
#include <IPHelperMsgSocketBsd.h>
#include <net/if_dl.h>
#include <BSD/sys/sockio.h>
#include <BSD/sys/socket.h>
#include <BSD/net/if_types.h>
#include <BSD/net/ethernet.h>
#include <BSD/net/if_arp.h>
#include <BSD/sys/time.h>
#include <BSD/net/if.h>

/* Is the Link-layer level initialized */
static int32_t s_IPHelperLLInitialized = 0;

/*
 * This function is request when we read a halt message from a socket.
 * This function copies what has been read from the socket at the end
 * of a buffer in order to build the entire message.
 */
static int8_t s_queuing(char **pbuf, size_t *len, char *src, size_t src_len)
{
    int8_t l_ret = 0;
    size_t l_max_len = (*len / XNET_BUFSIZ + 1) + XNET_BUFSIZ;
    IPLIB_ENTER(TRACE, ("s_queuing"));

    if (*pbuf == NULL)
    {
        *pbuf = IPLIB_MALLOC(XNET_BUFSIZ);
        memset(*pbuf, 0, XNET_BUFSIZ);
        memcpy(*pbuf, src, src_len);
        *len = src_len;
    }
    else
    {
        if (src_len + *len < l_max_len)
        {
            memcpy(*pbuf + *len, src, src_len);
            *len += src_len;
        }
        else
        {
            char *l_buf = IPLIB_MALLOC(((l_max_len/XNET_BUFSIZ + 1)) * XNET_BUFSIZ);
            if (l_buf == NULL)
            {
                errno = ENOMEM;
                l_ret = -1;
                goto end;
            }
            memmove(l_buf, *pbuf, *len);
            IPLIB_FREE(*pbuf);
            *pbuf = l_buf;
            memcpy(*pbuf + *len, src, src_len);
            *len += src_len;
        }
    }
end:
    IPLIB_RETURN(TRACE, l_ret);
}

/*
 * get_ether_addr - get the hardware address of an interface on the
 * the same subnet as ipaddr.
 */
#define MAX_IFS        32

static int
get_ether_addr( ipaddr, hwaddr )
        const struct sockaddr_storage * const ipaddr;
        struct sockaddr_dl *hwaddr;
{
    struct ifreq *ifr, *ifend, *ifp;
    struct sockaddr_dl *dla;
    struct ifreq ifreq;
    struct ifconf ifc;
    struct ifreq ifs[MAX_IFS];
    int l_ret = 0;
    IPLIB_ENTER(TRACE, ("get_ether_addr"));

    ifc.ifc_len = sizeof(ifs);
    ifc.ifc_req = ifs;
    if (xnet_ioctl(ipaddr->ss_family, (int)SIOCGIFCONF, &ifc) < 0) {
#if  IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
        char errBuf[XNET_STRERROR_R_BUFFER_SIZE];
        
        memset(errBuf, 0, sizeof(errBuf));
        (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
        IPLIB_ERROR(("ioctl(SIOCGIFCONF): %s(%u).\n",
                    errBuf, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
        l_ret = -1;
        goto end;
    }

    /*
     * Scan through looking for an interface with an Internet
     * address on the same subnet as `ipaddr'.
     */
    ifend = (struct ifreq *) (ifc.ifc_buf + ifc.ifc_len);
    if (ipaddr->ss_family == AF_INET)
    {
        in_addr_t ina = INADDR_ANY, mask = INADDR_ANY;
        in_addr_t sia = ((struct sockaddr_in *)ipaddr)->sin_addr.s_addr;
        for (ifr = ifc.ifc_req;
             ifr < ifend;
             ifr = (struct ifreq *) ((char *)&ifr->ifr_addr
                + MAX(ifr->ifr_addr.sa_len, sizeof(ifr->ifr_addr))))
        {
            if (ifr->ifr_addr.sa_family == AF_INET) {
                ina = ((struct sockaddr_in *) 
                    &ifr->ifr_addr)->sin_addr.s_addr;
                strncpy(ifreq.ifr_name, ifr->ifr_name, 
                    sizeof(ifreq.ifr_name));
                /*
                 * Check that the interface is up,
                 * and not point-to-point or loopback.
                 */
                if (xnet_ioctl(ipaddr->ss_family, (int)SIOCGIFFLAGS, &ifreq) < 0)
                    continue;
                if ((ifreq.ifr_flags &
                     (IFF_UP|IFF_BROADCAST|IFF_POINTOPOINT|
                        IFF_LOOPBACK|IFF_NOARP))
                     != (IFF_UP|IFF_BROADCAST))
                    continue;
                /*
                 * Get its netmask and check that it's on 
                 * the right subnet.
                 */
                if (xnet_ioctl(ipaddr->ss_family, (int)SIOCGIFNETMASK, &ifreq) < 0)
                    continue;
                mask = ((struct sockaddr_in *)
                    &ifreq.ifr_addr)->sin_addr.s_addr;
                if ((sia & mask) != (ina & mask))
                    continue;
                break;
            }
        }
    }
    else if (ipaddr->ss_family == AF_INET6)
    {
        struct in6_addr ina, mask, sia;
        memcpy(&sia,
               &(((struct sockaddr_in6 *)ipaddr)->sin6_addr),
               sizeof(struct in6_addr));
        for (ifr = ifc.ifc_req;
             ifr < ifend;
             ifr = (struct ifreq *) ((char *)&ifr->ifr_addr
                + MAX(ifr->ifr_addr.sa_len, sizeof(ifr->ifr_addr)))
             )
        {
            if (ifr->ifr_addr.sa_family == AF_INET6) {
                uint8_t i = 0;
                ina = ((struct sockaddr_in6 *) 
                    &ifr->ifr_addr)->sin6_addr;
                strncpy(ifreq.ifr_name, ifr->ifr_name, 
                    sizeof(ifreq.ifr_name));
                /*
                 * Check that the interface is up,
                 * and not point-to-point or loopback.
                 */
                if (xnet_ioctl(ipaddr->ss_family, (int)SIOCGIFFLAGS, &ifreq) < 0)
                    continue;
                if ((ifreq.ifr_flags &
                     (IFF_UP|IFF_BROADCAST|IFF_POINTOPOINT|
                        IFF_LOOPBACK|IFF_NOARP))
                     != (IFF_UP|IFF_BROADCAST))
                    continue;
                /*
                 * Get its netmask and check that it's on 
                 * the right subnet.
                 */
                if (xnet_ioctl(ipaddr->ss_family, (int)SIOCGIFNETMASK, &ifreq) < 0)
                    continue;
                mask = ((struct sockaddr_in6 *)
                    &ifreq.ifr_addr)->sin6_addr;
                for (i = 0; i<16; i++)
                    if ((sia.s6_addr[i] & mask.s6_addr[i]) !=
                        (ina.s6_addr[i] & mask.s6_addr[i]))
                        continue;
                break;
            }
        }
    }
    else
    {
        IPLIB_ERROR(("Unsupported family protocol.\n"));
        l_ret = -1;
        goto end;
    }

    if (ifr >= ifend) {
        l_ret = -1;
        goto end;
    }

    /*
     * Now scan through again looking for a link-level address
     * for this interface.
     */
    ifp = ifr;
    for (ifr = ifc.ifc_req; ifr < ifend; ) {
        if (strcmp(ifp->ifr_name, ifr->ifr_name) == 0
            && ifr->ifr_addr.sa_family == AF_LINK) {
            /*
             * Found the link-level address - copy it out
             */
            dla = (struct sockaddr_dl *) &ifr->ifr_addr;
            memcpy(hwaddr,  dla, sizeof(*hwaddr));
#if 0 /* SMA TRY */
            IPLIB_TRACE(("using interface %s for proxy with address ",
                ifp->ifr_name));
            printf("%s\n", ether_ntoa(hwaddr));
#endif
            l_ret = 0;
            goto end;
        }
        ifr = (struct ifreq *) ((char *)&ifr->ifr_addr
            + MAX(ifr->ifr_addr.sa_len, sizeof(ifr->ifr_addr)));
    }
end:
    IPLIB_RETURN(TRACE, l_ret);
}

/*****************************************************************/
/*           I P    H E L P E R    I N T E R F A C E             */
/*****************************************************************/
/* Initialize the Link-Layer Managment part */
int32_t IPHelperLLInit()
{
    int32_t l_ret = 0;
    IPLIB_ENTER(MESSAGE, ("IPHelperLLInit"));

    if (s_IPHelperLLInitialized <= 0)
    {
        l_ret = xnet_socket_message_initialize();
        if (l_ret != 0)
        {
            IPLIB_ERROR(("Failed to initialize the route socket: %lu.\n",
                        l_ret));
            goto end;
        }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
        else
        {
            IPLIB_MESSAGE(("IP Helper Link-Layer Library initialized(%li).\n",
                        s_IPHelperLLInitialized));
        }
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
    }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    else
        IPLIB_MESSAGE(("IP Helper Link-Layer Library already initialized(%li).\n",
                    s_IPHelperLLInitialized));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
    s_IPHelperLLInitialized++;

end:
    IPLIB_RETURN(MESSAGE, l_ret);
}

/* Terminate the Link-Layer Managment part */
int32_t IPHelperLLTerm()
{
    int32_t l_ret = 0;
    IPLIB_ENTER(MESSAGE, ("IPHelperLLTerm"));

    if (s_IPHelperLLInitialized > 0)
    {
        l_ret = xnet_socket_message_terminate();
        if (l_ret == 0)
        {
            s_IPHelperLLInitialized--;

            IPLIB_MESSAGE(("IP Helper Link-Layer Library Terminated(%li).\n",
                           s_IPHelperLLInitialized));
        }
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
        else
            IPLIB_ERROR(("Failed to terminate the route socket: %lu.\n",
                        l_ret));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
    }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    else
        IPLIB_MESSAGE(("IP Helper Link-Layer Library not yet initialized(%li).\n",
                    s_IPHelperLLInitialized));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */

    IPLIB_RETURN(MESSAGE, 0);
}


int32_t xnet_hw_addr_lookup(
        const struct sockaddr_storage * const ipAddress,
        XNetHWAddress                 * const hwAddress)
{
    int32_t l_ret = 0;
    struct rt_msghdr *l_rt_msghdr = NULL;
    int l_sock_rt = -1; /* socket for managing the routing table */
    pid_t l_pid = 0;
    ssize_t l=0;
    struct pollfd l_pfd = { 0,
                          POLLIN|POLLPRI|POLLERR|POLLHUP|POLLNVAL,
                          0};
    int l_timeout = 400;
    int l_p_ret = 0;
    struct sockaddr *l_dst = NULL;
    struct sockaddr_dl *l_sdl = NULL;

    IPLIB_ENTER(INFO, ("xnet_hw_addr_lookup"));
#ifdef _NETWORK_HELPER_DEBUG
    if ((ipAddress == NULL) ||
        (hwAddress == NULL))
    {
        IPLIB_ERROR(("Invalid parameter: %s.\n", ipAddress?"hwAddress":"ipAddress"));
        l_ret = -1;
        errno = EINVAL;
        goto end;
    }
#endif /* _NETWORK_HELPER_DEBUG */
    switch (ipAddress->ss_family) {
        case AF_INET:
        {
            struct sockaddr_in *sin = (struct sockaddr_in *)ipAddress;
            sin->sin_len = sizeof(struct sockaddr_in);
            break;
        }
        case AF_INET6:
        {
            struct sockaddr_in6 *sin6 = (struct sockaddr_in6 *)ipAddress;
            sin6->sin6_len = sizeof(struct sockaddr_in6);
            break;
        }
#ifdef _NETWORK_HELPER_DEBUG
        default:
        {
            IPLIB_ERROR(("Unsupported family (0x%x).\n", ipAddress->ss_family));
            l_ret = -1;
            errno = EAFNOSUPPORT;
            goto end;
        }
#endif /* _NETWORK_HELPER_DEBUG */
    }

    if ((l_rt_msghdr = (struct rt_msghdr *)IPLIB_MALLOC(XNET_BUFSIZ))
            == NULL)
    {
        IPLIB_ERROR(("Can't allocate l_rt_msghdr.\n"));
        errno = ENOMEM;
        l_ret = -1;
        goto end;
    }
    /* Clean the structures */
    memset(l_rt_msghdr, 0, XNET_BUFSIZ);

    /* Set the action */
//    l_rt_msghdr.hdr.rtm_type = RTM_RESOLVE;
    l_rt_msghdr->rtm_type = RTM_GET;

    /* Set the version */
    l_rt_msghdr->rtm_version = RTM_VERSION;

    /* Set the pid */
    l_rt_msghdr->rtm_pid = l_pid = getpid() << (sizeof(l_rt_msghdr->rtm_pid)*8/2)
                            |pthread_self();

    /* Increase the sequence number */
    l_rt_msghdr->rtm_seq = ++s_IPHelperSeqNumber;

    /* Indicate sockaddr_in in the message */
//    l_rt_msghdr->rtm_flags = (RTF_UP|RTF_HOST|RTF_STATIC);
    l_rt_msghdr->rtm_flags = 0;

    /* Indicate sockaddr_in in the message */
    l_rt_msghdr->rtm_addrs = 0;

#define ADD_NEXT_SOCKADDR(flg, src, dest) \
    do { \
        size_t l = ROUNDUP((src)->ss_len); \
        if (src) { \
            dest = (struct sockaddr *)((char *)l_rt_msghdr \
                                       + l_rt_msghdr->rtm_msglen); \
            memmove(dest, (src), l); \
        } \
        l_rt_msghdr->rtm_msglen += l;\
        l_rt_msghdr->rtm_addrs |= (flg); \
    } while(0)

    /* Initialize the len of the message */
    l_rt_msghdr->rtm_msglen = sizeof(*l_rt_msghdr);

    /* Set the destination address */
    IPLIB_TRACE(("Adding destination sockaddr: "));
    ADD_NEXT_SOCKADDR(RTA_DST, ipAddress, l_dst);
#ifdef _NETWORK_HELPER_DEBUG
    (void) printf("Ok!\n");
#endif
#undef ADD_NEXT_SOCKADDR

    goto send_it;

add_it:
    /*
     * Don't understand the need of the line code.
     * memmove(l_rt_msghdr, l_rt_msghdr, XNET_BUFSIZ);
     */
    /* Change the type of the message */
    l_rt_msghdr->rtm_type = RTM_ADD;

    /* Increase the sequence number */
    l_rt_msghdr->rtm_seq = ++s_IPHelperSeqNumber;

    /* Indicate sockaddr_in in the message */
    l_rt_msghdr->rtm_flags = (RTF_HOST|RTF_STATIC);

    IPLIB_TRACE(("Adding gateway sockaddr: "));
    l_dst = (struct sockaddr *)(l_rt_msghdr+1);
    l_sdl = (struct sockaddr_dl *)((char *)l_rt_msghdr +
                                    ROUNDUP(l_rt_msghdr->rtm_msglen));
    if(!get_ether_addr(ipAddress, l_sdl))
    {
        IPLIB_ERROR(("Can't find the interface associated to the Link-Layer address.\n"));
        l_ret = -1;
        errno = EINVAL;
        goto end;
    }
    l_rt_msghdr->rtm_addrs |= RTA_GATEWAY;
    l_rt_msghdr->rtm_msglen += ROUNDUP(l_sdl->sdl_len);
#ifdef _NETWORK_HELPER_DEBUG
    (void) printf("Ok!\n");
#endif
    IPLIB_TRACE(("Adding netmask sockaddr: "));
    switch (ipAddress->ss_family)
    {
        case AF_INET:
        {
            struct sockaddr_in *l_mask =
                    (struct sockaddr_in *)((char *)l_rt_msghdr +
                                    ROUNDUP(l_rt_msghdr->rtm_msglen));
            l_mask->sin_family = ipAddress->ss_family;
            l_mask->sin_len = sizeof(*l_mask);
            memset(&l_mask->sin_addr, 0xff, sizeof(l_mask->sin_addr));
            l_rt_msghdr->rtm_msglen += ROUNDUP(l_mask->sin_len);
            break;
        }
        case AF_INET6:
        {
            struct sockaddr_in6 *l_mask =
                    (struct sockaddr_in6 *)((char *)l_rt_msghdr +
                                    ROUNDUP(l_rt_msghdr->rtm_msglen));
            l_mask->sin6_family = ipAddress->ss_family;
            l_mask->sin6_len = sizeof(*l_mask);
            memset(&l_mask->sin6_addr, 0xff, sizeof(l_mask->sin6_addr));
            l_rt_msghdr->rtm_msglen += ROUNDUP(l_mask->sin6_len);
            break;
        }
    }
    l_rt_msghdr->rtm_addrs |= RTA_NETMASK;
#ifdef _NETWORK_HELPER_DEBUG
    (void) printf("Ok!\n");
#endif

send_it:
    IPLIB_MESSAGE(("Query rtmsg\n"));
    IPLIB_MESSAGE(("-----------\n"));
#ifdef _NETWORK_HELPER_DEBUG
    print_msg(l_rt_msghdr, l_rt_msghdr->rtm_msglen);
#endif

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
    if ((l = write(l_sock_rt, (char *)l_rt_msghdr, l_rt_msghdr->rtm_msglen)) < l_rt_msghdr->rtm_msglen)
    {
        if (l > 0)
        {
            IPLIB_ERROR(("write(): don't write the whole message (%lu < %lu).\n",
                        l, l_rt_msghdr->rtm_msglen));
            l_ret = -1;
            goto end;
        }
        else if (errno != ESRCH) /* l <= 0 */
        {
#if  IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
            char errBuf[XNET_STRERROR_R_BUFFER_SIZE];
        
            memset(errBuf, 0, sizeof(errBuf));
            (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
            IPLIB_ERROR(("write(): could not %s address: %s(%u).\n",
                          l_rt_msghdr->rtm_type == RTM_GET?"get":
                          l_rt_msghdr->rtm_type == RTM_ADD?"add":
                          "UNKNOWN",
                          errBuf, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
            l_ret = -1;
            goto end;
        }
        else if (l_rt_msghdr->rtm_type == RTM_GET) /* errno == ESRCH  && l <= 0 */
        {
            l_timeout = 1500; /* timeout increase to 1.5 s */
            goto add_it;
        }
        else
        {
#if  IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
            char errBuf[XNET_STRERROR_R_BUFFER_SIZE];
        
            memset(errBuf, 0, sizeof(errBuf));
            (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
            IPLIB_ERROR(("Unexpected error when writing if routing socket: %s(%u).\n",
                          errBuf, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
            l_ret = -1;
            goto end;
        }
    }
    IPLIB_MESSAGE(("%lu byte%s ha%s been written in the routing socket.\n",
                l, l>1?"s":"", l>1?"ve":"s"));
    IPLIB_MESSAGE(("Is there some acknowledge message?\n"));
    l_pfd.fd = l_sock_rt;
    if ((l_p_ret = poll(&l_pfd, 1, l_timeout)) < 1)
        IPLIB_ERROR(("No message from the kernel(l_p_ret = %i).\n", l_p_ret));
    else if (l_pfd.revents & (POLLIN|POLLPRI))
    {
        char *l_continue_buf = NULL;
        size_t l_bufsiz = 0;
        do {
            IPLIB_MESSAGE(("Try to read a message.\n"));
            memset(l_rt_msghdr, 0, XNET_BUFSIZ);
            l = 0;
            l = read(l_sock_rt, (char *)l_rt_msghdr, XNET_BUFSIZ);
            IPLIB_MESSAGE(("l = %lu.\n",l));
            if (l < sizeof(struct rt_msghdr))
            {
                s_queuing(&l_continue_buf, &l_bufsiz, (char *)l_rt_msghdr, l);
                if (l_bufsiz < sizeof(struct rt_msghdr))
                    continue;
            }
            if (l < l_rt_msghdr->rtm_msglen) {
                s_queuing(&l_continue_buf, &l_bufsiz, (char *)l_rt_msghdr, l);
                if (l_bufsiz < ((struct rt_msghdr *)l_continue_buf)->rtm_msglen)
                    continue;
                if (l_bufsiz < XNET_BUFSIZ)
                {
                    memmove(l_rt_msghdr, l_continue_buf, l_bufsiz);
                    IPLIB_FREE(l_continue_buf);
                    l_bufsiz = 0;
                }
                else
                {
                    IPLIB_ERROR(("Message too long %u > %u.\n",
                                l_bufsiz, XNET_BUFSIZ));
                    IPLIB_FREE(l_continue_buf);
                    l_bufsiz = 0;
                    l_ret = -1;
                    goto end;
                }
            }
            IPLIB_MESSAGE(("Messages received.\n"));
#ifdef _NETWORK_HELPER_DEBUG
            print_msg(l_rt_msghdr, (uint16_t)l);
#endif
            if ((l_rt_msghdr->rtm_pid == 0) &&
                (l_rt_msghdr->rtm_seq == s_IPHelperSeqNumber)) {
                if ((errno = l_rt_msghdr->rtm_errno) != 0) {
#if  IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
                    char errBuf[XNET_STRERROR_R_BUFFER_SIZE];
        
                    memset(errBuf, 0, sizeof(errBuf));
                    (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
                    IPLIB_ERROR(("Can't %s the route: %s(%u).\n",
                                l_rt_msghdr->rtm_type == RTM_GET?"get":
                                 l_rt_msghdr->rtm_type == RTM_ADD?"add":
                                 "UNKNOWN",
                                errBuf, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
                    l_ret = -1;
                }
                IPLIB_MESSAGE(("Acknowledgement message received!\n"));
                break;
            }
        } while ((l > 0) &&
                 (l_rt_msghdr->rtm_seq != s_IPHelperSeqNumber ||
                  l_rt_msghdr->rtm_pid != 0));
#ifdef _NETWORK_HELPER_DEBUG
        if (l < 0)
            IPLIB_ERROR(("Can't read from routing socket.\n"));
        else {
            if (!(l_rt_msghdr->rtm_flags & RTF_DONE)) {
                /* The typical case is that the message has no RTF_DONE flags */
                IPLIB_MESSAGE(("Messages received without RTF_DONE.\n"));
                print_msg(l_rt_msghdr, (uint16_t)l);
            }
        }
#endif
    }
#ifdef _NETWORK_HELPER_DEBUG
#if  IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
    else
        IPLIB_ERROR(("Unknown error during waiting acknownledge message.\n"));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */

    l_dst = (struct sockaddr *)(l_rt_msghdr+1);
    l_sdl = (struct sockaddr_dl *)((char *)(l_rt_msghdr+1)
                                   + ROUNDUP(l_dst->sa_len));
    if ((l_sdl->sdl_family == AF_LINK) &&
        (l_rt_msghdr->rtm_flags & RTF_LLINFO) &&
        !(l_rt_msghdr->rtm_flags & RTF_GATEWAY) &&
         (l_sdl->sdl_type == IFT_ETHER))
    {
        memset(hwAddress, 0, sizeof(*hwAddress));

        hwAddress->addressType = XNET_HW_ADDR_TYPE_ETHERNET; /* ARPHRD_ETHER */
        memcpy(&(hwAddress->address.ethernet[0]), LLADDR(l_sdl), l_sdl->sdl_alen);
    }
    else
    {
        if (l_rt_msghdr->rtm_type == RTM_GET)
        {
            l_timeout = 1500; /* timeout increase to 1.5 s */
            goto add_it;
        }
        else
        {
            IPLIB_ERROR(("Unexpected message when adding host.\n"));
            l_ret = -1;
            /* goto end; */
        }
    }
#endif
end:
    /* Free the allocated buffer */
    if (l_rt_msghdr != NULL)
        IPLIB_FREE(l_rt_msghdr);

    IPLIB_RETURN(INFO, l_ret);
}

void xnet_hw_addr_flush(const uint32_t hwAddrCache)
{
    IPLIB_ENTER(INFO, ("xnet_hw_addr_lookup"));
#ifdef _NETWORK_HELPER_DEBUG
    if ((hwAddrCache & (XNET_HW_ADDR_CACHE_ARP|XNET_HW_ADDR_CACHE_NDP)) == 0)
    {
        IPLIB_ERROR(("Unknown address protocol.\n"));
    }
#endif /* _NETWORK_HELPER_DEBUG */

    IPLIB_ERROR(("Function not yet supported.\n"));
    IPLIB_VOID_RETURN(INFO);
}

#if 0 /* SMA REMOVE FROM ICD Issue2 */
int32_t xnet_hw_addr_get_cache_entries(
        const uint32_t addressProtocol,
        XNetAddressEntry * const cacheEntries,
        const uint32_t numEntries,
        uint32_t * const numEntriesReturned)
{
    int32_t l_ret = 0;
    IPLIB_ENTER(INFO, ("xnet_hw_addr_get_cache_entries"));
#ifdef _NETWORK_HELPER_DEBUG
    if ((addressProtocol != XNET_ADDRESS_PROTOCOL_ARP) &&
        (addressProtocol != XNET_ADDRESS_PROTOCOL_NDP))
    {
        IPLIB_ERROR(("Unknown address protocol.\n"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
#endif /* _NETWORK_HELPER_DEBUG */
    IPLIB_ERROR(("Function not yet supported.\n"));
#ifdef _NETWORK_HELPER_DEBUG
end:
#endif /* _NETWORK_HELPER_DEBUG */
    IPLIB_RETURN(INFO, l_ret);
}
#endif /* SMA REMOVE FROM ICD Issue2 */
