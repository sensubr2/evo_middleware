
/**
 * @file       IPHelperIfBsd.c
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
 * @brief       IPHELPER LIB INTERFACE functions
 */


#include <crtip.h>
#include <unistd.h>
#include <errno.h>
#include <pthread.h>

#include <poll.h>
#include <arpa/inet.h>
#include <nds/xnet.h>
#include <IPHelperInt.h>
#include <IPHelperMsgSocketBsd.h>

#include <BSD/sys/time.h>
#include <BSD/net/if.h>
#include <net/if_dl.h>
#include <BSD/net/if_arp.h>
#include <BSD/net/if_types.h>
#include <BSD/net/ethernet.h>
#include <BSD/net/radix.h>
#include <BSD/net/route.h>
#include <BSD/net/in_var.h>
#include <BSD/netinet6/in6_var.h>

#include <BSD/sys/sockio.h>
#include <BSD/sys/socket.h>


/**************/
/*** DEFINE ***/
/**************/

#define	IOCPARM_MASK	0x1fffUL		/* parameter length, at most 13 bits */
#define	IOCPARM_LEN(x)	((((unsigned long)x) >> 16) & IOCPARM_MASK)
#define	IOCBASECMD(x)	(((unsigned long)x) & ~(IOCPARM_MASK << 16))
#define	IOCGROUP(x)	((((unsigned long)x) >> 8) & 0xffUL)

#define	IOC_VOID	0x20000000UL	/* no parameters */
#define	IOC_OUT		0x40000000UL	/* copy out parameters */
#define	IOC_IN		0x80000000UL	/* copy in parameters */
#define	IOC_INOUT	(IOC_IN|IOC_OUT)
#define	IOC_DIRMASK	0xE0000000UL	/* mask for IN/OUT/VOID */


#define	_IOC(inout,group,num,len) \
    ((unsigned long)((unsigned long)inout | (((unsigned long)len & (unsigned long)IOCPARM_MASK) << 16) | (((unsigned long)group) << 8) | ((unsigned long)num)))
#define	_IO(g,n)	_IOC(IOC_VOID,	(g), (n), 0)
#define	_IOR(g,n,t)	_IOC(IOC_OUT,	(g), (n), sizeof(t))
#define	_IOW(g,n,t)	_IOC(IOC_IN,	(g), (n), sizeof(t))
/* this should be _IORW, but stdio got there first */
#define	_IOWR(g,n,t)	_IOC(IOC_INOUT,	(g), (n), sizeof(t))



#define RTM_IFINFO 0xe
#define SIOCGIFSTATS	_IOWR('i', 130, struct ifstats)	/* get statistics */
#define	SIOCRIFSTATS	_IOR('i', 131, struct ifstats)	/* reset statistics */

/*
 * Structure used to retrieve and reset statistics from an 
 * interface
 */
struct	ifstats {
    char    ifs_name[IFNAMSIZ];		/* if name, e.g. "en0" */
    struct {
        unsigned long    ifs_spare;   
        unsigned long    ifs_bytes; /*!< @brief Number of bytes transmitted. */
        unsigned long    ifs_sent; /*!< @brief Number of packets sent. */
        unsigned long    ifs_errors; /*!< @brief Number of erroneous transmissions. */
        unsigned long    ifs_dropped; /*!< @brief Number of packets droped due to the transmission queue being full. */
        unsigned long    ifs_collisions; /*!< @brief Number of collisions on transmission. */
	} if_tx;
    struct  {
        unsigned long    ifs_spare;   
        unsigned long    ifs_bytes; /*!< @brief Number of bytes received. */
        unsigned long    ifs_received; /*!< @brief Number of packets received. */
        unsigned long    ifs_errors; /*!< @brief Number of erroneous receptions. */
        unsigned long    ifs_dropped; /*!< @brief Number of packets dropped due to the receive queue being full. */
        unsigned long    ifs_multicast; /*!< @brief Number of multicast packets received. */
    } if_rx;
};
/*
 * Define it when the kernel manage
 * correctly the flags IFLR_PREFIX
 * during the ioctl(SIOCGLIFADDR)
 */
#undef IFLR_PREFIX_WORK_FINE

/***********************/
/*** STATIC OR DEBUG ***/
/***********************/
/* Is the library initialized ? */
static int32_t s_IPHelperIfInitialized = 0;

/* Mutex the reading the _PATH_PROC_NET_ROUTE file */
static pthread_mutex_t  s_IPHelperIfFlagsMutex;

static uint32_t xnet_translate_BSD2NDS_addrState(uint32_t BSD_addrFlags)
{
    uint32_t l_NDSflags = XNET_IP_ADDRESS_STATE_NORMAL;
    IPLIB_ENTER(TRACE, "xnet_translate_BSD2NDS_addrState");
    switch (BSD_addrFlags)
    {
        case IN6_IFF_TENTATIVE:
            l_NDSflags = XNET_IP_ADDRESS_STATE_TENTATIVE;
            break;
        case IN6_IFF_DUPLICATED:
            l_NDSflags = XNET_IP_ADDRESS_STATE_DUPLICATED;
            break;
        case IN6_IFF_DEPRECATED:
            l_NDSflags = XNET_IP_ADDRESS_STATE_DEPRECATED;
            break;
        default:
            IPLIB_TRACE(("Ignore BSD address flags (%#x).\n", BSD_addrFlags));
            break;
    } 
    IPLIB_RETURN(TRACE, l_NDSflags);
}

#undef IPv6_STATE_TO_ADD
#ifdef IPv6_STATE_TO_ADD /* Not used yet */
static uint32_t xnet_translate_NDS2BSD_addrState(uint32_t NDS_addrFlags)
{
    uint32_t l_BSDflags = 0;
    IPLIB_ENTER(TRACE, "xnet_translate_NDS2BSD_addrState");
    switch (NDS_addrFlags)
    {
        case XNET_IP_ADDRESS_STATE_TENTATIVE:
            l_BSDflags = IN6_IFF_TENTATIVE;
            break;
        case XNET_IP_ADDRESS_STATE_DUPLICATED:
            l_BSDflags = IN6_IFF_DUPLICATED;
            break;
        case XNET_IP_ADDRESS_STATE_DEPRECATED:
            l_BSDflags = IN6_IFF_DEPRECATED;
            break;
        case XNET_IP_ADDRESS_STATE_NORMAL:
            l_BSDflags = 0;
            break;
        default:
            IPLIB_ERROR(("Unknown NDS address state (%#x).\n", NDS_addrFlags));
            break;
    } 
    IPLIB_RETURN(TRACE, l_BSDflags);
}
#endif /* IPv6_STATE_TO_ADD : Not used yet */

static uint32_t xnet_translate_NDS2BSD_ifFlags(uint32_t NDSFlags)
{
    uint32_t l_BSDflags = 0;
#ifdef filter_unknown_flags
    uint8_t l_i = 0;
    uint32_t l_mask = 0;
#endif /* filter_unknown_flags */
    IPLIB_ENTER(TRACE, "xnet_translate_NDS2BSD_ifFlags");
#ifdef filter_unknown_flags
    for (l_i = 0; l_i < 8*sizeof(NDSFlags); l_i++)
    {
        l_mask = 1<<l_i;
        switch (NDSFlags&l_mask)
        {
            case XNET_INTERFACE_FLAG_UP:
                l_BSDflags |= IFF_UP;
                break;
            case XNET_INTERFACE_FLAG_BROADCAST:
                l_BSDflags |= IFF_BROADCAST;
                break;
            case XNET_INTERFACE_FLAG_DEBUG:
                l_BSDflags |= IFF_DEBUG;
                break;
            case XNET_INTERFACE_FLAG_LOOPBACK:
                l_BSDflags |= IFF_LOOPBACK;
                break;
            case XNET_INTERFACE_FLAG_POINTOPOINT:
                l_BSDflags |= IFF_POINTOPOINT;
                break;
            case XNET_INTERFACE_FLAG_RUNNING:
                l_BSDflags |= IFF_RUNNING;
                break;
            case XNET_INTERFACE_FLAG_NOARP:
                l_BSDflags |= IFF_NOARP;
                break;
            case XNET_INTERFACE_FLAG_PROMISC:
                l_BSDflags |= IFF_PPROMISC; /* User request promisc mode */
                break;
            case XNET_INTERFACE_FLAG_ALLMULTI:
                l_BSDflags |= IFF_ALLMULTI;
                break;
            case XNET_INTERFACE_FLAG_MULTICAST:
                l_BSDflags |= IFF_MULTICAST;
                break;
        } 
    }
#else
    l_BSDflags = NDSFlags;
    if ((l_BSDflags & XNET_INTERFACE_FLAG_PROMISC) == XNET_INTERFACE_FLAG_PROMISC)
    {
        l_BSDflags |= IFF_PPROMISC;
        l_BSDflags &= ~XNET_INTERFACE_FLAG_PROMISC;
    }
    /* Others flags have the same value */
#endif
    IPLIB_RETURN(TRACE, l_BSDflags);
}

static uint32_t xnet_translate_BSD2NDS_ifFlags(uint32_t BSDFlags)
{
    uint32_t l_NDSflags = 0;
#ifdef filter_unknown_flags
    uint8_t l_i = 0;
    uint32_t l_mask = 0;
#endif /* filter_unknown_flags */
    IPLIB_ENTER(TRACE, "xnet_translate_BSD2NDS_ifFlags");
#ifdef filter_unknown_flags
    for (l_i = 0; l_i < 8*sizeof(BSDFlags); l_i++)
    {
        l_mask = 1<<l_i;
        switch (BSDFlags&l_mask)
        {
            case IFF_UP:
                l_NDSflags |= XNET_INTERFACE_FLAG_UP;
                break;
            case IFF_BROADCAST:
                l_NDSflags |= XNET_INTERFACE_FLAG_BROADCAST;
                break;
            case IFF_DEBUG:
                l_NDSflags |= XNET_INTERFACE_FLAG_DEBUG;
                break;
            case IFF_LOOPBACK:
                l_NDSflags |= XNET_INTERFACE_FLAG_LOOPBACK;
                break;
            case IFF_POINTOPOINT:
                l_NDSflags |= XNET_INTERFACE_FLAG_POINTOPOINT;
                break;
            case IFF_RUNNING:
                l_NDSflags |= XNET_INTERFACE_FLAG_RUNNING;
                break;
            case IFF_NOARP:
                l_NDSflags |= XNET_INTERFACE_FLAG_NOARP;
                break;
            case IFF_PROMISC:
                l_NDSflags |= XNET_INTERFACE_FLAG_PROMISC; /* Iface is in promisc mode */
                break;
            case IFF_ALLMULTI:
                l_NDSflags |= XNET_INTERFACE_FLAG_ALLMULTI;
                break;
            case IFF_MULTICAST:
                l_NDSflags |= XNET_INTERFACE_FLAG_MULTICAST;
                break;
#if 0 /* SMA ??? */
            case IFF_PPROMISC:
                l_NDSflags |= XNET_INTERFACE_FLAG_PROMISC; /* Iface is in promisc mode */
                break;
#endif /* SMA ??? */
        } 
    }
#else
    l_NDSflags = BSDFlags;
    if ((l_NDSflags & IFF_PPROMISC) == IFF_PPROMISC)
    {
        l_NDSflags |= XNET_INTERFACE_FLAG_PROMISC;
        l_NDSflags &= ~IFF_PPROMISC;
    }
    /* Others flags have the same value */
#endif
    IPLIB_RETURN(TRACE, l_NDSflags);
}


/*****************************************************************/
/*           I P    H E L P E R    I N T E R F A C E             */
/*****************************************************************/
int32_t IPHelperIfInit(void)
{
    int32_t l_ret = 0;
    IPLIB_ENTER(MESSAGE, ("IPHelperIfInit"));

    if (s_IPHelperIfInitialized <= 0)
    {
        if ((l_ret = pthread_mutex_init( &s_IPHelperIfFlagsMutex, NULL )) != 0 )
        {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
            char str_err[XNET_STRERROR_R_BUFFER_SIZE];

            memset(str_err, 0, sizeof(str_err));
            strerror_r(errno, str_err, sizeof(str_err));

            IPLIB_ERROR(("Pb mutex destroy(%ld), errno=%d: %s.\n",
                        l_ret, errno, str_err));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
            goto end;
        }
        IPLIB_MESSAGE(("IP Helper interface library initialized(%li).\n",
                    s_IPHelperIfInitialized));
    }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    else
    {
        IPLIB_MESSAGE(("IP Helper interface library already initialized(%li).\n",
                    s_IPHelperIfInitialized));
    }
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
    s_IPHelperIfInitialized++;

end:
    IPLIB_RETURN(MESSAGE, l_ret);
}

int32_t IPHelperIfTerm(void)
{
    int32_t l_ret = 0;
    IPLIB_ENTER(MESSAGE, ("IPHelperIfTerm"));

    if (s_IPHelperIfInitialized > 0)
    {
        if (s_IPHelperIfInitialized == 1)
        {
            if ((l_ret = pthread_mutex_destroy( &s_IPHelperIfFlagsMutex )) != 0 )
            {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
                char str_err[XNET_STRERROR_R_BUFFER_SIZE];

                memset(str_err, 0, sizeof(str_err));
                strerror_r(errno, str_err, sizeof(str_err));

                IPLIB_ERROR(("Pb route mutex destroy(%ld), errno=%d: %s.\n",
                            l_ret, errno, str_err));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
                goto end;
            }
        }
        s_IPHelperIfInitialized--;
        IPLIB_MESSAGE(("IP Helper interface library terminated(%li).\n",
                      s_IPHelperIfInitialized));
    }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    else
    {
        IPLIB_MESSAGE(("IP Helper interface library not yet initialized(%li).\n",
                    s_IPHelperIfInitialized));
    }
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
end:
    IPLIB_RETURN(MESSAGE, l_ret);
}


int32_t xnet_if_get_hw_address(
    const XNetIfName                ifName,
    XNetHWAddress           * const hwAddress)
{
#ifdef _NETWORK_HELPER_DEBUG
    uint32_t             l_i = 0;
#endif
    int32_t              l_ret = 0;
    struct ifconf        l_ifc;
    struct ifreq        *l_req = NULL;
    int                  len = 0;
    /* As the struct ifreq contain only a sockaddr and 
     * the struct sockaddr can not contain a struct sockaddr_in6
     * add to the given buffer the difference between the two structure size.
     */
    int                  l_max_size = (sizeof(struct ifreq) +
                                       (sizeof(struct sockaddr_storage) -
                                        sizeof(struct sockaddr)));

    IPLIB_ENTER(INFO, ("xnet_if_get_hw_address"));
    memset(&l_ifc, 0, sizeof(l_ifc));
#ifdef _NETWORK_HELPER_DEBUG
    l_i = if_nametoindex(ifName);
    if (l_i == 0)
    {
        if (errno == ENXIO)
            errno = ENOENT;
        l_ret = -1;
        goto end;
    }
#endif /* _NETWORK_HELPER_DEBUG */
    memset(hwAddress, 0, sizeof(*hwAddress));
    /* Start the get with 3 interfaces with 1 address only */
    /* Then, the number of addresses will be double. */
    len = l_ifc.ifc_len = 3 * l_max_size;
    do {
        len = l_ifc.ifc_len = 2*len;
        if (l_ifc.ifc_req)
            IPLIB_FREE(l_ifc.ifc_req);
        l_ifc.ifc_req = (struct ifreq *)IPLIB_MALLOC(l_ifc.ifc_len);
        if (xnet_ioctl(AF_INET, SIOCGIFCONF, &l_ifc) < 0) {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
            char errBuf[XNET_STRERROR_R_BUFFER_SIZE];
        
            memset(errBuf, 0, sizeof(errBuf));
            (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
            IPLIB_ERROR(("Can not get ifconf: %s(%lu).\n",
                          errBuf, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
            l_ret = -1;
            goto end;
        }
    } while((len - l_ifc.ifc_len) < l_max_size);
    /* Now, parse the gotten l_req */
    l_req = l_ifc.ifc_req;
    len = l_ifc.ifc_len;
    while(len >= sizeof(*l_req))
    {
        struct sockaddr *sa = &(l_req->ifr_addr);

        if (strncmp(l_req->ifr_name, ifName, strlen(l_req->ifr_name)) == 0)
        {
            switch (l_req->ifr_addr.sa_family)
            {
                case AF_LINK:
                {
                    struct sockaddr_dl *sdl =
                        (struct sockaddr_dl *)&(l_req->ifr_addr);
                    switch (sdl->sdl_type)
                    {
                        case IFT_ETHER:
                        case IFT_LOOP:
                        {
                            hwAddress->addressType =
                                XNET_HW_ADDR_TYPE_ETHERNET;
                            memcpy(&(hwAddress->address.ethernet[0]),
                                    LLADDR(sdl),
                                    sdl->sdl_alen);
                            break;
                        }
#if 0 /* SMA EXAMPLE */
#ifdef ARPHRD_ATM
                        case ARPHRD_ATM:
#endif
#ifdef ARPHDR_IEEE1394
                        case ARPHDR_IEEE1394:
#endif
#endif
                        default:
                        {
                            IPLIB_TRACE(("Unknown or unsupported Hardware Address family (%#x).\n",
                                        l_req->ifr_addr.sa_family));
                            break;
                        }
                    }
                    break;
                }
#if 0 /* SMA EXAMPLE */
#ifdef ARPHRD_ATM
                case AF_ATM:
                {
                    IPLIB_ERROR(("ATM interface: Not yet supported.\n"));
                    break;
                }
#endif
#ifdef ARPHDR_IEEE1394
                case AF_ATM:
                {
                    IPLIB_ERROR(("IEEE1394 interface: Not yet supported.\n"));
                    break;
                }
#endif
#endif /* SMA EXAMPLE */
                case AF_INET:
                case AF_INET6:
                {
                    IPLIB_TRACE(("Unexpected  family address: %#x. Ignore it.\n",
                                l_req->ifr_addr.sa_family));
                    break;
                }
                default:
                {
                    IPLIB_TRACE(("Unsupported family address: %#x. Ignore it.\n",
                                l_req->ifr_addr.sa_family));
                    break;
                }
            }
        }
        if (sa->sa_len > sizeof(*sa))
        {
            /* A sockaddr_in6 is greater than sockaddr */
            len -= sa->sa_len - sizeof(*sa);
            l_req = (struct ifreq *)((char *)&l_req->ifr_addr + sa->sa_len);
        }
        else 
            l_req++;
        len -= sizeof(*l_req);
    }
    if (hwAddress->addressType == 0)
    {
        errno = ENOENT;
        l_ret = -1;
    }

end:
    if (l_ifc.ifc_req != NULL)
        IPLIB_FREE(l_ifc.ifc_req);
    IPLIB_RETURN(INFO, l_ret);
}


int32_t xnet_if_get_statistics(
    const XNetIfName            ifName,
    XNetIfStatistics    * const stats)
{
    int32_t         l_ret = 0;
    struct ifstats  l_stats;
#ifdef _NETWORK_HELPER_DEBUG
    uint32_t l_i = 0;
#endif

    IPLIB_ENTER(INFO, ("xnet_if_get_statistics"));
#ifdef _NETWORK_HELPER_DEBUG
    l_i = if_nametoindex(ifName);
    if (l_i == 0)
    {
        if (errno == ENXIO)
            errno = ENOENT;
        l_ret = -1;
        goto end;
    }
    if (stats == NULL)
    {
        IPLIB_ERROR(("Can't write statistics: stats == NULL.\n"));
        errno = ENOMEM;
        l_ret = -1;
        goto end;
    }
#endif /* _NETWORK_HELPER_DEBUG */

    memset(&l_stats, 0, sizeof(l_stats));
    strcpy(&l_stats.ifs_name[0],ifName);
    if (xnet_ioctl(AF_INET, SIOCGIFSTATS, &l_stats) < 0)
    {
        if (errno == ENXIO)
            errno = ENOENT;
        l_ret = -1;
        memset(stats, 0, sizeof(*stats));
        goto end;
    }
    stats->tx.bytes = (uint32_t) l_stats.if_tx.ifs_bytes ;
    stats->tx.packetsSent = (uint32_t)l_stats.if_tx.ifs_sent ;
    stats->tx.packetErrors = (uint32_t)l_stats.if_tx.ifs_errors;
    stats->tx.packetsDropped = (uint32_t)l_stats.if_tx.ifs_dropped ;
    stats->tx.collisions = (uint32_t)l_stats.if_tx.ifs_collisions ;
    stats->rx.bytes = (uint32_t)l_stats.if_rx.ifs_bytes ;
    stats->rx.packetsReceived = (uint32_t)l_stats.if_rx.ifs_received ;
    stats->rx.packetErrors = (uint32_t)l_stats.if_rx.ifs_errors ;
    stats->rx.packetsDropped = (uint32_t)l_stats.if_rx.ifs_dropped ;
    stats->rx.multicast = (uint32_t)l_stats.if_rx.ifs_multicast ;
    
end:
    IPLIB_RETURN(INFO, l_ret);
}

int32_t xnet_if_reset_statistics(
    const XNetIfName          ifName)
{
    int32_t l_ret = 0;
#ifdef _NETWORK_HELPER_DEBUG
    uint32_t l_i = 0;
#endif
	struct ifstats l_stats;

    IPLIB_ENTER(INFO, ("xnet_if_reset_statistics"));
#ifdef _NETWORK_HELPER_DEBUG
    l_i = if_nametoindex(ifName);
    if (l_i == 0)
    {
        if (errno == ENXIO)
            errno = ENOENT;
        l_ret = -1;
        goto end;
    }
#endif
    memset(&l_stats, 0, sizeof(l_stats));
    strcpy(&l_stats.ifs_name[0],ifName);
    if (xnet_ioctl(AF_INET, SIOCRIFSTATS, &l_stats) < 0)
    {
        if (errno == ENXIO)
            errno = ENOENT;
        l_ret = -1;
    }
#ifdef _NETWORK_HELPER_DEBUG
end:
#endif /* _NETWORK_HELPER_DEBUG */
	IPLIB_RETURN(INFO, l_ret);
}


int32_t xnet_if_get_addresses(
    const XNetIfName              ifName,
    XNetIpAddress         * const ifIpAddresses,
    const uint32_t                numAddresses,
    uint32_t              * const numAddressesReturned,
    const uint32_t                ifFilter)
{
    int32_t l_ret = 0;
    uint32_t l_i = 0;
    struct ifconf        l_ifc;
    struct ifreq        *l_req = NULL;
    int                  len = 0;
    XNetIpAddress       *l_xnet_if = ifIpAddresses;
    /* As the struct ifreq contain only a sockaddr and 
     * the struct sockaddr can not contain a struct sockaddr_in6
     * add to the given buffer the difference between the two structure size.
     */
    int                  l_max_size = (sizeof(struct ifreq) +
                                       (sizeof(struct sockaddr_storage) -
                                        sizeof(struct sockaddr)));
    
    IPLIB_ENTER(INFO, ("xnet_if_get_addresses"));
    memset(&l_ifc, 0, sizeof(l_ifc));
#ifdef _NETWORK_HELPER_DEBUG
    if (strlen(ifName) == 0)
    {
        errno = ENOENT;
        l_ret = -1;
        goto end;
    }
#endif /* _NETWORK_HELPER_DEBUG */
    l_i = if_nametoindex(ifName);
    if (l_i == 0)
    {
        if (errno == ENXIO)
            errno = ENOENT;
        l_ret = -1;
        goto end;
    }
#ifdef _NETWORK_HELPER_DEBUG
    if ((ifFilter & ~(XNET_FILTER_IPV4|XNET_FILTER_IPV6|XNET_FILTER_REACHABLE_ENTRIES)) != 0)
    {
        IPLIB_ERROR(("Invalid filter flag (%#x).\n", ifFilter));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
    if (((ifIpAddresses == NULL) && (numAddresses != 0)) ||
        ((ifIpAddresses != NULL) && (numAddresses == 0)))
    {
        IPLIB_ERROR(("Number of available space is not consistent "\
                    "with the true space.\n"));
        IPLIB_ERROR(("ifIpAddresses=%p.\n", ifIpAddresses));
        IPLIB_ERROR(("numAddresses=%i.\n", numAddresses));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
    if (numAddressesReturned == NULL)
    {
        IPLIB_ERROR(("numAddressesReturned is NULL!\n"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
#endif /* _NETWORK_HELPER_DEBUG */
    errno = 0;
    if (ifIpAddresses != NULL)
        memset(ifIpAddresses, 0, numAddresses * sizeof(*ifIpAddresses));
    *numAddressesReturned = 0;
    /* Start the get with 3 interfaces with 1 address only */
    /* Then, the number of addresses will be double. */

    len = l_ifc.ifc_len = 3 *l_max_size;
    do {
        /* double the size to get enough memory */
        len = l_ifc.ifc_len = 2*len;
        /*
         * XXX: May be we should change it to a realloc
         */
        if (l_ifc.ifc_req)
            IPLIB_FREE(l_ifc.ifc_req);
        l_ifc.ifc_req = (struct ifreq *)IPLIB_MALLOC(l_ifc.ifc_len);
        if (xnet_ioctl(AF_INET, SIOCGIFCONF, &l_ifc) < 0) {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
            char errBuf[XNET_STRERROR_R_BUFFER_SIZE];
        
            memset(errBuf, 0, sizeof(errBuf));
            (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
            IPLIB_ERROR(("Can not get ifconf: %s(%lu).\n",
                          errBuf, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
            l_ret = -1;
            goto end;
        }
    } while((len - l_ifc.ifc_len) < l_max_size);
    /* Now, parse the gotten l_req */
    l_req = l_ifc.ifc_req;
    len = l_ifc.ifc_len;
    while(len >= sizeof(*l_req))
    {
        struct sockaddr *sa = &(l_req->ifr_addr);

        if ((strncmp(l_req->ifr_name, ifName, strlen(l_req->ifr_name)) == 0) &&
            ((((ifFilter  & (XNET_FILTER_IPV4|XNET_FILTER_IPV6))== 0) && ((sa->sa_family == AF_INET) || (sa->sa_family == AF_INET6))) ||
             (((ifFilter & XNET_FILTER_IPV4) == XNET_FILTER_IPV4) && (sa->sa_family == AF_INET)) ||
             (((ifFilter & XNET_FILTER_IPV6) == XNET_FILTER_IPV6) && (sa->sa_family == AF_INET6))))
        {
            (*numAddressesReturned)++;
            /*
             * Parse the ifconf queue even if the numAddresses is not enough 
             *  in order to give the number of addresses.
             */
            if ((numAddresses >= *numAddressesReturned) &&
                (ifIpAddresses != NULL))
            {
                struct if_laddrreq if_lar;

                memset(&if_lar, 0, sizeof(if_lar));
                strncpy(if_lar.iflr_name, ifName, sizeof(if_lar.iflr_name));
                memcpy(&(if_lar.addr), sa, sa->sa_len);
                if_lar.flags |= IFLR_PREFIX;
                if_lar.prefixlen = sa->sa_family==AF_INET?32:128;

                /*
                 * Now, we want all information associated with  this address
                 * such as netmask and broadcast/destination address
                 */
                if (xnet_ioctl(sa->sa_family, SIOCGLIFADDR, &if_lar)>=0)
                {
                    memcpy(&(l_xnet_if->address),
                            &(if_lar.addr), if_lar.addr.ss_len);
                    l_xnet_if->address.ss_len = 0;
                    if (if_lar.dstaddr.ss_family)
                    {
                        /* We got the destination address, this interface should be a PPP one */
                        memcpy(&(l_xnet_if->associatedAddress.destination),
                                &(if_lar.dstaddr), if_lar.dstaddr.ss_len);
                        l_xnet_if->associatedAddress.destination.ss_len = 0;
                        l_xnet_if->flags |= XNET_IP_ADDRESS_FLAG_DESTINATION;
                    }
                    else if (sa->sa_family == AF_INET)
                    {
                        /*
                         * Now, we hope that the interface is a broadcast one
                         * to get the broadcast address associated to the address gotten from ifconf
                         */
                        struct {
                            struct ifreq ifr;
                            char buf[sizeof(struct sockaddr_storage) - sizeof(struct sockaddr)];
                        } ifr_total;
                        memset(&ifr_total, 0, sizeof(ifr_total));
                        strncpy(ifr_total.ifr.ifr_name, ifName,
                                sizeof(ifr_total.ifr.ifr_name));
                        memcpy(&ifr_total.ifr.ifr_addr, sa, sa->sa_len);
                        if (xnet_ioctl(sa->sa_family, SIOCGIFBRDADDR, &ifr_total) >= 0) {
                            memcpy(&l_xnet_if->associatedAddress.broadcast,
                                    &ifr_total.ifr.ifr_broadaddr,
                                    ifr_total.ifr.ifr_broadaddr.sa_len);
                            l_xnet_if->associatedAddress.broadcast.ss_len = 0;
                            l_xnet_if->flags |= XNET_IP_ADDRESS_FLAG_BROADCAST;
                        }
                        else
                        {
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
                            char errBuf[XNET_STRERROR_R_BUFFER_SIZE];
        
                            memset(errBuf, 0, sizeof(errBuf));
                            (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
                            IPLIB_MESSAGE(("Can't get the broadcast address: %s(%u).\n",
                                errBuf, errno));
                            IPLIB_MESSAGE(("May be the interface is not broadcast or point-to-point one.\n"));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
                            /*
                             * Some interface are not broadcast or Point-to-Point so that
                             *  no broadcast address is available.
                             */
                            if (errno != EINVAL)
                            {
                                l_ret = -1;
                                goto end;
                            }
                            /*
                             * As we want to ignore the error,
                             * unset the errno
                             */
                            errno = 0;
                        }
                    }
#ifdef IFLR_PREFIX_WORK_FINE
                    l_xnet_if->prefixLength = (if_lar.flags&IFLR_PREFIX)?if_lar.prefixlen:0;
#else
                    l_xnet_if->prefixLength = if_lar.prefixlen;
#endif /* IFLR_PREFIX_WORK_FINE */
                    if (sa->sa_family == AF_INET6)
                    {
                        struct in6_ifreq l_in6_ifreq;

                        strncpy(l_in6_ifreq.ifr_name, ifName, sizeof(l_in6_ifreq.ifr_name));
                        memcpy(&l_in6_ifreq.ifr_ifru.ifru_addr,
                               &l_xnet_if->address,
                               sizeof(struct sockaddr_in6));
                        if (xnet_ioctl(sa->sa_family, SIOCGIFAFLAG_IN6, &l_in6_ifreq) >= 0)
                        {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
                            char errBuf[XNET_STRERROR_R_BUFFER_SIZE];
        
                            memset(errBuf, 0, sizeof(errBuf));
                            (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
                            IPLIB_ERROR(("Can't get the flag address: %s(%u).\n",
                                errBuf, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
                            errno = 0;
                            l_xnet_if->state = 0;
                        }
                        else
                        {
                            l_xnet_if->state =
                                xnet_translate_BSD2NDS_addrState(
                                        l_in6_ifreq.ifr_ifru.ifru_flags6);
                            l_xnet_if->flags |= XNET_IP_ADDRESS_FLAG_STATE;
                            if ((ifFilter & XNET_FILTER_REACHABLE_ENTRIES)
                                    == XNET_FILTER_REACHABLE_ENTRIES)
                            {
                                if (l_xnet_if->state != XNET_IP_ADDRESS_STATE_NORMAL)
                                {
                                    memset(l_xnet_if, 0, sizeof(*l_xnet_if));
                                    (*numAddressesReturned)--;
                                    l_xnet_if--;
                                }
                            }
                        }
                    }
                    else
                    {
                        /* No state in IPv4 */
                        l_xnet_if->state = XNET_IP_ADDRESS_STATE_NORMAL;
                    }
                    l_xnet_if++;
                }
                else
                {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
                    char errBuf[XNET_STRERROR_R_BUFFER_SIZE];
        
                    memset(errBuf, 0, sizeof(errBuf));
                    (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
                    IPLIB_ERROR(("Can not get l addr req: %s(%lu).\n",
                               errBuf, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
                    l_ret = -1;
                    goto end;
                }
            } /* numAddresses > *numAddressesReturned && ifIpAddresses != NULL */
        } /* Right interface and address AF_INET or AF_INET6 */
        if (sa->sa_len > sizeof(*sa))
        {
            /* A sockaddr_in6 is greater than sockaddr */
            len -= sa->sa_len - sizeof(*sa);
            l_req = (struct ifreq *)((char *)&l_req->ifr_addr + sa->sa_len);
        }
        else 
            l_req++;
        len -= sizeof(*l_req);
    }
    if (numAddresses < *numAddressesReturned) {
        errno = EOVERFLOW;
        l_ret = -1;
    }
end:
    if (l_ifc.ifc_req != NULL)
        IPLIB_FREE(l_ifc.ifc_req);
    IPLIB_RETURN(INFO, l_ret);
}



int32_t xnet_if_add_address(
    const XNetIfName            ifName,
    const XNetIpAddress * const ifIpAddress)
{
    int32_t l_ret = 0;
#ifdef _NETWORK_HELPER_DEBUG
    uint32_t l_i = 0;
#endif

    IPLIB_ENTER(INFO, ("xnet_if_add_address"));
#ifdef _NETWORK_HELPER_DEBUG
    if (strlen(ifName)==0)
    {
        IPLIB_ERROR(("Invalid interface name.\n"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
    l_i = if_nametoindex(ifName);
    if (l_i == 0)
    {
        IPLIB_ERROR(("Interface not found.\n"));
        if (errno == ENXIO)
            errno = ENOENT;
        l_ret = -1;
        goto end;
    }
    if (ifIpAddress == NULL)
    {
        IPLIB_ERROR(("No address to add.\n"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
    if ((ifIpAddress->address.ss_family != AF_INET) &&
        (ifIpAddress->address.ss_family != AF_INET6))
    {
        IPLIB_ERROR(("Unsupported address family (%d != (%d,%d)).\n",
                    ifIpAddress->address.ss_family, AF_INET, AF_INET6));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
    if (((ifIpAddress->prefixLength > 32) && (ifIpAddress->address.ss_family == AF_INET)) ||
        ((ifIpAddress->prefixLength > 128) && (ifIpAddress->address.ss_family == AF_INET6)))
    {
        IPLIB_ERROR(("Invalid prefix length (%d>%d).\n",
                    ifIpAddress->prefixLength,
                    ifIpAddress->address.ss_family == AF_INET?32:128));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
    if (((ifIpAddress->flags & (XNET_IP_ADDRESS_FLAG_DESTINATION|XNET_IP_ADDRESS_FLAG_BROADCAST)) != 0) &&
        (ifIpAddress->address.ss_family !=
         ifIpAddress->associatedAddress.broadcast.ss_family))
    {
        IPLIB_ERROR(("Family is not consistent between address and its associated one.\n"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
    if (((ifIpAddress->flags & XNET_IP_ADDRESS_FLAG_STATE) == XNET_IP_ADDRESS_FLAG_STATE) &&
        ((ifIpAddress->state == XNET_IP_ADDRESS_STATE_DUPLICATED) ||
         (ifIpAddress->state == XNET_IP_ADDRESS_STATE_DEPRECATED)))
    {
        IPLIB_ERROR(("Can NOT add address in deprecated or duplicated state.\n"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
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
#endif /* _NETWORK_HELPER_DEBUG */
    switch (ifIpAddress->address.ss_family)
    {
        case AF_INET:
        {
            struct if_laddrreq xnet_in_ar;

            /*
             * Fill the if_laddrreq to prepare the SIOCALIFADDR
             */
            memset(&xnet_in_ar, 0, sizeof(xnet_in_ar));
            /* Set the interface name */
            strncpy(xnet_in_ar.iflr_name, ifName,
                    sizeof(xnet_in_ar.iflr_name));
            /* Set the address */
            memcpy(&xnet_in_ar.addr, &ifIpAddress->address,
                    sizeof(xnet_in_ar.addr));
            /* Applis must not use s*_len fields as it is not POSIX */
            xnet_in_ar.addr.ss_len = sizeof(struct sockaddr_in);
            /* Set the associated address */
            if ((ifIpAddress->flags & (XNET_IP_ADDRESS_FLAG_DESTINATION|XNET_IP_ADDRESS_FLAG_BROADCAST))
                    != 0)
            {
                memcpy(&xnet_in_ar.dstaddr,
                       &(ifIpAddress->associatedAddress.destination),
                       sizeof(xnet_in_ar.dstaddr));
                /* Applis must not use s*_len fields as it is not POSIX */
                xnet_in_ar.dstaddr.ss_len = sizeof(struct sockaddr_in);
            }
            /* Set the prefix length */
            xnet_in_ar.prefixlen = (u_int)ifIpAddress->prefixLength;
            /* No lifetimes of state for IPv4 address */
            if (xnet_ioctl(AF_INET, SIOCALIFADDR, &xnet_in_ar) < 0)
            {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
                char addr[INET_ADDRSTRLEN];
                struct in_addr *in = &((struct sockaddr_in *)&ifIpAddress->address)->sin_addr;
                char errBuf[XNET_STRERROR_R_BUFFER_SIZE];

                memset(addr, 0, sizeof(addr));
                memset(errBuf, 0, sizeof(errBuf));
                (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
                IPLIB_ERROR(("Can not add address %s: %s(%lu).\n",
                              inet_ntop(AF_INET, (void *)in,
                                        addr, sizeof(addr)),
                              errBuf, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
                l_ret = -1;
                goto end;
            }
            break;
        }
        case AF_INET6:
        {
            struct in6_aliasreq xnet_in6_ar;

            /* Fill the in6_ifaliasreq to prepare the SIOCAIFADDR_IN6 */
            memset(&xnet_in6_ar, 0, sizeof(xnet_in6_ar));
            /* Set the interface name */
            strncpy(xnet_in6_ar.ifra_name, ifName,
                    sizeof(xnet_in6_ar.ifra_name));
            /* Set the address */
            memcpy(&xnet_in6_ar.ifra_addr, &ifIpAddress->address,
                    sizeof(xnet_in6_ar.ifra_addr));
            /* Applis must not use s*_len fields as it is not POSIX */
            xnet_in6_ar.ifra_addr.sin6_len = sizeof(struct sockaddr_in6);
            /* Set the associated address */
            if ((ifIpAddress->flags & (XNET_IP_ADDRESS_FLAG_DESTINATION|XNET_IP_ADDRESS_FLAG_BROADCAST))
                    != 0)
            {
                memcpy(&xnet_in6_ar.ifra_dstaddr, &ifIpAddress->associatedAddress.destination,
                        sizeof(xnet_in6_ar.ifra_dstaddr));
                /* Applis must not use s*_len fields as it is not POSIX */
                xnet_in6_ar.ifra_dstaddr.sin6_len = sizeof(struct sockaddr_in6);
            }
            /* Set the prefix length */
            xnet_in6_ar.ifra_prefixmask.sin6_family = ifIpAddress->address.ss_family;
            xnet_in6_ar.ifra_prefixmask.sin6_len = sizeof(struct sockaddr_in6);
            if (xnet_translate_prefix_to_netmask(ifIpAddress->prefixLength,
                        (struct sockaddr_storage *)&xnet_in6_ar.ifra_prefixmask) < 0)
            {
                IPLIB_ERROR(("Can't parse the prefix length (%d).\n", ifIpAddress->prefixLength));
                l_ret = -1;
                goto end;
            }
            /* Set the lifetimes */
            if ((ifIpAddress->flags & XNET_IP_ADDRESS_FLAG_LIFETIMES)
                    == XNET_IP_ADDRESS_FLAG_LIFETIMES)
            {
                xnet_in6_ar.ifra_lifetime.ia6t_pltime = ifIpAddress->lifetimes.preferred;
                xnet_in6_ar.ifra_lifetime.ia6t_vltime = ifIpAddress->lifetimes.valid;
            }
            /* Ignore the flags. Indeed, no address can be add with valid flag */
#ifdef IPv6_STATE_TO_ADD
            if ((ifIpAddress->flags & XNET_IP_ADDRESS_FLAG_STATE)
                    == XNET_IP_ADDRESS_FLAG_STATE)
                xnet_in6_ar.ifra_flags = xnet_translate_NDS2BSD_addrState(ifIpAddress->state);
#endif /* IPv6_STATE_TO_ADD */
            if (xnet_ioctl(AF_INET6, SIOCAIFADDR_IN6, &xnet_in6_ar) < 0)
            {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
                char addr[INET6_ADDRSTRLEN];
                struct in6_addr *in6 = &((struct sockaddr_in6 *)&ifIpAddress->address)->sin6_addr;
                char errBuf[XNET_STRERROR_R_BUFFER_SIZE];

                memset(addr, 0, sizeof(addr));
                memset(errBuf, 0, sizeof(errBuf));
                (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
                IPLIB_ERROR(("Can not add address %s: %s(%lu).\n",
                              inet_ntop(AF_INET6, (void *)in6,
                                        addr, sizeof(addr)),
                              errBuf, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
                l_ret = -1;
                goto end;
            }
            break;
        }
#ifdef _NETWORK_HELPER_DEBUG
        default:
        {
            IPLIB_ERROR(("Strange error: Unknow family whereas it just has been checked!\n"));
            l_ret = -1;
            errno = EINVAL;
            goto end;
        }
#endif /* _NETWORK_HELPER_DEBUG */
    }

end:
    IPLIB_RETURN(INFO, l_ret);
}


int32_t xnet_if_del_address(
    const XNetIfName            ifName,
    const XNetIpAddress * const ifIpAddress)
{
    int32_t l_ret = 0;
#ifdef _NETWORK_HELPER_DEBUG
    uint32_t l_i = 0;
#endif

    IPLIB_ENTER(INFO, ("xnet_if_del_address"));
#ifdef _NETWORK_HELPER_DEBUG
    if (strlen(ifName)==0)
    {
        IPLIB_ERROR(("Invalid interface name.\n"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
    l_i = if_nametoindex(ifName);
    if (l_i == 0)
    {
        IPLIB_ERROR(("Interface not found.\n"));
        if (errno == ENXIO)
            errno = ENOENT;
        l_ret = -1;
        goto end;
    }
    if (ifIpAddress == NULL)
    {
        IPLIB_ERROR(("No address to delete.\n"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
    if (((ifIpAddress->prefixLength > 32) && (ifIpAddress->address.ss_family == AF_INET)) ||
        ((ifIpAddress->prefixLength > 128) && (ifIpAddress->address.ss_family == AF_INET6)))
    {
        IPLIB_ERROR(("Invalid prefix length (%d>%d).\n",
                    ifIpAddress->prefixLength,
                    ifIpAddress->address.ss_family == AF_INET?32:128));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
    if (((ifIpAddress->flags & (XNET_IP_ADDRESS_FLAG_DESTINATION|XNET_IP_ADDRESS_FLAG_BROADCAST)) != 0) &&
        (ifIpAddress->address.ss_family !=
         ifIpAddress->associatedAddress.broadcast.ss_family))
    {
        IPLIB_ERROR(("Family is not consistent between address(0x%x) and broadcast/destination(0x%x).\n",
                    ifIpAddress->address.ss_family,
                    ifIpAddress->associatedAddress.broadcast.ss_family));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
    if ((ifIpAddress->address.ss_family != AF_INET) &&
        (ifIpAddress->address.ss_family != AF_INET6))
    {
        IPLIB_ERROR(("Unsupported address family (%d != (%d,%d)).\n",
                    ifIpAddress->address.ss_family, AF_INET, AF_INET6));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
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
#endif /* _NETWORK_HELPER_DEBUG */
    errno = 0;
    switch (ifIpAddress->address.ss_family)
    {
        case AF_INET:
        {
            struct if_laddrreq xnet_in_ar;

            /*
             * Fill the if_laddrreq to prepare the SIOCDLIFADDR
             */
            memset(&xnet_in_ar, 0, sizeof(xnet_in_ar));
            /* Set the interface name */
            strncpy(xnet_in_ar.iflr_name, ifName,
                    sizeof(xnet_in_ar.iflr_name));
            /* Set the address */
            memcpy(&xnet_in_ar.addr, &ifIpAddress->address,
                    sizeof(xnet_in_ar.addr));
            /* Applis must not use s*_len fields as it is not POSIX */
            xnet_in_ar.addr.ss_len = sizeof(struct sockaddr_in);
            /* Set the associated address */
            if ((ifIpAddress->flags & (XNET_IP_ADDRESS_FLAG_DESTINATION|XNET_IP_ADDRESS_FLAG_BROADCAST))
                    != 0)
            {
                memcpy(&xnet_in_ar.dstaddr,
                       &(ifIpAddress->associatedAddress.destination),
                       sizeof(xnet_in_ar.dstaddr));
                /* Applis must not use s*_len fields as it is not POSIX */
                xnet_in_ar.dstaddr.ss_len = sizeof(struct sockaddr_in);
            }
            /* Set the prefix length */
            xnet_in_ar.prefixlen = (u_int)ifIpAddress->prefixLength;
            /* No lifetimes of state for IPv4 address */
            if (xnet_ioctl(AF_INET, SIOCDLIFADDR, &xnet_in_ar) < 0)
            {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
                char addr[INET_ADDRSTRLEN];
                struct in_addr *in = &((struct sockaddr_in *)&ifIpAddress->address)->sin_addr;
                char errBuf[XNET_STRERROR_R_BUFFER_SIZE];

                memset(addr, 0, sizeof(addr));
                memset(errBuf, 0, sizeof(errBuf));
                (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
                IPLIB_ERROR(("Can not delete address %s: %s(%lu).\n",
                              inet_ntop(AF_INET, (void *)in,
                                        addr, sizeof(addr)),
                              errBuf, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
                l_ret = -1;
                goto end;
            }
            break;
        }
        case AF_INET6:
        {
            struct in6_aliasreq xnet_in6_ar;

            /* Fill the in6_ifaliasreq to prepare the SIOCDIFADDR_IN6 */
            memset(&xnet_in6_ar, 0, sizeof(xnet_in6_ar));
            /* Set the interface name */
            strncpy(xnet_in6_ar.ifra_name, ifName,
                    sizeof(xnet_in6_ar.ifra_name));
            /* Set the address */
            memcpy(&xnet_in6_ar.ifra_addr, &ifIpAddress->address,
                    sizeof(xnet_in6_ar.ifra_addr));
            /* Applis must not use s*_len fields as it is not POSIX */
            xnet_in6_ar.ifra_addr.sin6_len = sizeof(struct sockaddr_in6);
            /* Set the associated address */
            if ((ifIpAddress->flags & (XNET_IP_ADDRESS_FLAG_DESTINATION|XNET_IP_ADDRESS_FLAG_BROADCAST))
                    != 0)
            {
                memcpy(&xnet_in6_ar.ifra_dstaddr, &ifIpAddress->associatedAddress.destination,
                        sizeof(xnet_in6_ar.ifra_dstaddr));
                /* Applis must not use s*_len fields as it is not POSIX */
                xnet_in6_ar.ifra_dstaddr.sin6_len = sizeof(struct sockaddr_in6);
            }
            /* Set the prefix length */
            xnet_in6_ar.ifra_prefixmask.sin6_family = ifIpAddress->address.ss_family;
            xnet_in6_ar.ifra_prefixmask.sin6_len = sizeof(struct sockaddr_in6);
            if (xnet_translate_prefix_to_netmask(ifIpAddress->prefixLength,
                        (struct sockaddr_storage *)&xnet_in6_ar.ifra_prefixmask) < 0)
            {
                IPLIB_ERROR(("Can't parse the prefix length (%d).\n", ifIpAddress->prefixLength));
                l_ret = -1;
                goto end;
            }
            /* Set the lifetimes */
            if ((ifIpAddress->flags & XNET_IP_ADDRESS_FLAG_LIFETIMES)
                    == XNET_IP_ADDRESS_FLAG_LIFETIMES)
            {
                xnet_in6_ar.ifra_lifetime.ia6t_pltime = ifIpAddress->lifetimes.preferred;
                xnet_in6_ar.ifra_lifetime.ia6t_vltime = ifIpAddress->lifetimes.valid;
            }
            /* Ignore the flags. Indeed, no address can be add with valid flag */
#ifdef IPv6_STATE_TO_ADD
            if ((ifIpAddress->flags & XNET_IP_ADDRESS_FLAG_STATE)
                    == XNET_IP_ADDRESS_FLAG_STATE)
                xnet_in6_ar.ifra_flags = xnet_translate_NDS2BSD_addrState(ifIpAddress->state);
#endif /* IPv6_STATE_TO_ADD */
            if (xnet_ioctl(AF_INET6, SIOCDIFADDR_IN6, &xnet_in6_ar) < 0)
            {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
                char addr[INET6_ADDRSTRLEN];
                struct in6_addr *in6 = &((struct sockaddr_in6 *)&ifIpAddress->address)->sin6_addr;
                char errBuf[XNET_STRERROR_R_BUFFER_SIZE];

                memset(addr, 0, sizeof(addr));
                memset(errBuf, 0, sizeof(errBuf));
                (void)strerror_r(errno, errBuf, XNET_STRERROR_R_BUFFER_SIZE);
                IPLIB_ERROR(("Can not delete address %s: %s(%lu).\n",
                              inet_ntop(AF_INET6, (void *)in6,
                                        addr, sizeof(addr)),
                              errBuf, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
                l_ret = -1;
                goto end;
            }
            break;
        }
#ifdef _NETWORK_HELPER_DEBUG
        default:
        {
            IPLIB_ERROR(("Strange error: Unknow family whereas it just has been checked!\n"));
            l_ret = -1;
            errno = EINVAL;
            goto end;
        }
#endif /* _NETWORK_HELPER_DEBUG */
    }

end:
    IPLIB_RETURN(INFO, l_ret);
}


int32_t xnet_if_set_MTU(
    const XNetIfName         ifName,
    const uint32_t           mtu)
{
    int32_t l_ret = 0;
#ifdef _NETWORK_HELPER_DEBUG
    uint32_t l_i = 0;
#endif
    struct ifreq ifr;

    IPLIB_ENTER(INFO, ("xnet_if_set_MTU"));
#ifdef _NETWORK_HELPER_DEBUG
    l_i = if_nametoindex(ifName);
    if (l_i == 0)
    {
        if (errno == ENXIO)
            errno = ENOENT;
        l_ret = -1;
        goto end;
    }
#endif /* _NETWORK_HELPER_DEBUG */

    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, ifName, sizeof(ifr.ifr_name));
    ifr.ifr_mtu = mtu;
    if (xnet_ioctl(AF_INET, SIOCSIFMTU, &ifr) < 0)
    {
        if (errno == ENXIO)
            errno = ENOENT;
        l_ret = -1;
    }

#ifdef _NETWORK_HELPER_DEBUG
end:
#endif /* _NETWORK_HELPER_DEBUG */
    IPLIB_RETURN(INFO, l_ret);
}


int32_t xnet_if_get_MTU(
    const XNetIfName            ifName,
    uint32_t            * const mtu)
{
    int32_t l_ret = 0;
#ifdef _NETWORK_HELPER_DEBUG
    uint32_t l_i = 0;
#endif
    struct ifreq ifr;

    IPLIB_ENTER(INFO, ("xnet_if_get_MTU"));
#ifdef _NETWORK_HELPER_DEBUG
    l_i = if_nametoindex(ifName);
    if (l_i == 0)
    {
        if (errno == ENXIO)
            errno = ENOENT;
        l_ret = -1;
        goto end;
    }
#endif /* _NETWORK_HELPER_DEBUG */
    *mtu = 0;
    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, ifName, sizeof(ifr.ifr_name));
    if (xnet_ioctl(AF_INET, SIOCGIFMTU, &ifr) < 0)
    {
        if (errno == ENXIO)
            errno = ENOENT;
        l_ret = -1;
        goto end;
    }
    *mtu = (uint32_t)ifr.ifr_mtu;
end:
    IPLIB_RETURN(INFO, l_ret);
}


int32_t xnet_if_get_flags(
    const XNetIfName            ifName,
    uint32_t            * const flags)
{
    int32_t l_ret = 0;
#ifdef _NETWORK_HELPER_DEBUG
    uint32_t l_i = 0;
#endif
    struct ifreq ifr;

    IPLIB_ENTER(INFO, ("xnet_if_get_flags"));
#ifdef _NETWORK_HELPER_DEBUG
    l_i = if_nametoindex(ifName);
    if (l_i == 0)
    {
        if (errno == ENXIO)
            errno = ENOENT;
        l_ret = -1;
        goto end;
    }
#endif /* _NETWORK_HELPER_DEBUG */
    *flags = 0;
    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, ifName, sizeof(ifr.ifr_name));
    if (xnet_ioctl(AF_INET, SIOCGIFFLAGS, &ifr) < 0)
    {
        if (errno == ENXIO)
            errno = ENOENT;
        l_ret = -1;
        goto end;
    }
    *flags = xnet_translate_BSD2NDS_ifFlags((ifr.ifr_flags & 0xffff) | (ifr.ifr_flagshigh << 16));
end:
    IPLIB_RETURN(INFO, l_ret);
}


int32_t xnet_if_set_flags(
    const XNetIfName          ifName,
    const uint32_t            flags)
{
    int32_t l_ret = 0;
#ifdef _NETWORK_HELPER_DEBUG
    uint32_t l_i = 0;
#endif
    struct ifreq ifr;
    uint32_t l_f = 0;

    IPLIB_ENTER(INFO, ("xnet_if_set_flags"));
#ifdef _NETWORK_HELPER_DEBUG
    l_i = if_nametoindex(ifName);
    if (l_i == 0)
    {
        if(errno == ENXIO)
            errno = ENOENT;
        l_ret = -1;
        goto end;
    }
#endif /* _NETWORK_HELPER_DEBUG */
    /* Ignore other flags than UP, DEBUG and PROMICS as specified. */
    l_f = xnet_translate_NDS2BSD_ifFlags((XNET_INTERFACE_FLAG_UP|
                                          XNET_INTERFACE_FLAG_DEBUG|
                                          XNET_INTERFACE_FLAG_PROMISC));
    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, ifName, sizeof(ifr.ifr_name));
    /* protect against concurrence access */
    pthread_mutex_lock( &s_IPHelperIfFlagsMutex );
    if (xnet_ioctl(AF_INET, SIOCGIFFLAGS, &ifr) < 0)
    {
        pthread_mutex_unlock( &s_IPHelperIfFlagsMutex );
        if (errno == ENXIO)
            errno = ENOENT;
        l_ret = -1;
        goto end;
    }
    ifr.ifr_flags &= ((~l_f) & 0xffff);
    ifr.ifr_flagshigh &= ((~l_f) >> 16);
    /* Ignore other flags than UP, DEBUG and PROMICS as specified. */
    l_f = xnet_translate_NDS2BSD_ifFlags(flags & (XNET_INTERFACE_FLAG_UP|
                                                  XNET_INTERFACE_FLAG_DEBUG|
                                                  XNET_INTERFACE_FLAG_PROMISC));
    ifr.ifr_flags |= l_f & 0xffff;
    ifr.ifr_flagshigh |= l_f >> 16;
    if (xnet_ioctl(AF_INET, SIOCSIFFLAGS, &ifr) < 0)
    {
        if (errno == ENXIO)
            errno = ENOENT;
        l_ret = -1;
    }
    pthread_mutex_unlock( &s_IPHelperIfFlagsMutex );
end:
    IPLIB_RETURN(INFO, l_ret);
}



