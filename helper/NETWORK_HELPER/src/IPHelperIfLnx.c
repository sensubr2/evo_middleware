/**
 * @file       IPHelperIfLnx.c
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
/* Keep it to get the IFF_* flags */
#if defined(_XOPEN_SOURCE)
#undef _XOPEN_SOURCE
#endif

#include <errno.h>
#include <pthread.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <net/if_arp.h>
#include <net/ethernet.h>
#include <IPHelperMsgSocketLnx.h>
#include <linux/rtnetlink.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <netinet/ip6.h>
#include <netinet/icmp6.h>
#include <arpa/inet.h>
#include <linux/limits.h>

#include <nds/xnet.h>
#include <IPHelperInt.h>

#define NH_PATH_IPV6AUTOCONF  "/proc/sys/net/ipv6/conf/"
#define NH_IPV6AUTOCONF_FILE_BUFFER_SIZE  (128U)
#define NH_FILE_NAME_SIZE  128
#define ENOTSUPPORTED 20 /*TODO: To avoid compilation*/
#define NH_AUTOCONF_ENABLE_STRING		"1\n"
#define NH_AUTOCONF_DISABLE_STRING		"0\n"
#define NH_AUTOCONF_ENABLE_VAL		1
#define NH_AUTOCONF_DISABLE_VAL		0
#define NH_MCAST_ROUTERS_GROUP "ff02::2" /*mcast address to send router solicitation messege*/
#define NH_MAC_ADDR_SIZE  6
#define NH_ICMP_BUF_SIZE                  (512U)

/* Neighbor discovery option header */
struct nd_opts_src_link_layer_addr {
        uint8_t         nd_opt_slla_type;
        uint8_t         nd_opt_slla_len;
    uint8_t             nd_opt_slla_hwaddr[NH_MAC_ADDR_SIZE];
} __attribute__((__packed__));

struct xnet_addr_args
{
    uint32_t            address_nb;
    uint32_t            numAddresses;
    uint32_t            ifFilter;
    int32_t             ifIndex;
    XNetIpAddress       *ifIpAddresses;
    sa_family_t         family;
    XNetIfName			ifName;
};

struct xnet_stats_args
{
    union
    {
        XNetIfStatistics *stats;
        XNetIfStatisticsEx *statsEx;
        uint32_t mtu;
    }data;
    uint32_t ifIndex;
};

static pthread_mutex_t  s_IPHelperIfFlagsMutex;
static int32_t s_IPHelperIfInitialized = 0;

/**********/
/* DEFINE */
/**********/
#define  RTM_CHGADDR    (RTM_BASE+7)

/**********/
/* STATIC */
/**********/

uint32_t xnet_translate_LNX2NDS_addrState(uint32_t LNXState);
    
static uint8_t xnet_translate_NDS2LNX_addrState(uint32_t NDSState);

static uint16_t xnet_translate_LNX2NDS_ifFlags(uint16_t LNXFlags);
    
static uint32_t xnet_translate_NDS2LNX_ifFlags(uint32_t NDSFlags);

static void xnet_copy_LnxAddress_to_XNetIpAddress (
        const struct nlmsghdr *msgheader,
        void *args);

static int8_t xnet_parse_ifaddrmsg(
        const struct nlmsghdr * const p_h,
        XNetIpAddress * const ifIpAddress,
        const uint32_t ifFilter,
        XNetIfName ifName);

static void xnet_parse_stats(
        const struct nlmsghdr *msgheader,
        void *args);

static void xnet_parse_mtu(
        const struct nlmsghdr *msgheader,
        void *args);

void xnet_copy_rta_to_sockaddr(
        sa_family_t family,
        struct rtattr *rta,
        struct sockaddr_storage *ss);

static int32_t xnet_adddel_ifaddr(
        int                     action,
        int                     ifIndex,
        uint32_t                ifFlags,
        const XNetIpAddress    *ifIpAddress,
        const XNetIfName        ifName);

int32_t xnet_if_change_address(
        const XNetIfName            ifName,
        const XNetIpAddress * const ifIpAddress);

int32_t nh_if_get_hw_address(
    const XNetIfName                    ifName,
    XNetHWAddress               * const hwAddress);

int copy_if_AddrFamilyNotZero (const XNetIpAddress *ifIpAddress, void *p_source,const  void *p_destination,  size_t size);

static int32_t nh_autoconf_open(char *configFile,const XNetIfName ifName,mode_t mode);

static int32_t nh_autoconf_write(char *configFile,const XNetIfName ifName,const char *newVal);

int32_t nh_autoconf_get_status(const XNetIfName ifName,  int32_t * const status);

#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL

void print_IpAddress(XNetIpAddress *IPAddress);

#endif

uint32_t xnet_translate_LNX2NDS_addrState(uint32_t LNXState)
{
    uint32_t l_NDSState = 0U;
    IPLIB_ENTER(TRACE, "xnet_translate_LNX2NDS_addrState");
    switch (LNXState)
    {
        case IFA_F_TENTATIVE:
            l_NDSState = XNET_IP_ADDRESS_STATE_TENTATIVE;
            break;
#ifdef IFA_F_DUPLICATED
        case IFA_F_DUPLICATED:
            l_NDSState = XNET_IP_ADDRESS_STATE_DUPLICATED;
            break;
#endif
        case IFA_F_DEPRECATED:
            l_NDSState = XNET_IP_ADDRESS_STATE_DEPRECATED;
            break;
        default:
            l_NDSState = XNET_IP_ADDRESS_STATE_NORMAL;
            break;
    } 
    IPLIB_TRACE(("Translate Lnx state (%#x) to NDS one (%#x).\n",
            LNXState, l_NDSState));
    IPLIB_RETURN(TRACE, l_NDSState);
}
    
static uint8_t xnet_translate_NDS2LNX_addrState(uint32_t NDSState)
{
    uint8_t l_LNXState = 0U;
    IPLIB_ENTER(TRACE, "xnet_translate_NDS2LNX_addrState");
    switch (NDSState)
    {
        case XNET_IP_ADDRESS_STATE_TENTATIVE:
            l_LNXState = (uint8_t)IFA_F_TENTATIVE;
            break;
#ifdef IFA_F_DUPLICATED
        case XNET_IP_ADDRESS_STATE_DUPLICATED:
            l_LNXState = (uint8_t)IFA_F_DUPLICATED;
            break;
#endif
        case XNET_IP_ADDRESS_STATE_DEPRECATED:
            l_LNXState = (uint8_t)IFA_F_DEPRECATED;
            break;
        default:
            l_LNXState = 0U;
    } 
    IPLIB_TRACE(("Translate NDS state (%#x) to Lnx one (%#x).\n",
            NDSState, l_LNXState));
    IPLIB_RETURN(TRACE, l_LNXState);
}


static uint32_t xnet_translate_NDS2LNX_ifFlags(uint32_t NDSFlags)
{
    uint32_t l_LNXflags = 0U;
#ifdef filter_unknown_flags
    uint8_t l_i = 0;
    uint32_t l_mask = 0;
#endif /* filter_unknown_flags */
    IPLIB_ENTER(TRACE, "xnet_translate_NDS2LNX_ifFlags");
#ifdef filter_unknown_flags
    for (l_i = 0; l_i < 8*sizeof(NDSFlags); l_i++)
    {
        l_mask = 1<<l_i;
        switch (NDSFlags&l_mask)
        {
            case XNET_INTERFACE_FLAG_UP:
                l_LNXflags |= IFF_UP;
                break;
            case XNET_INTERFACE_FLAG_BROADCAST:
                l_LNXflags |= IFF_BROADCAST;
                break;
            case XNET_INTERFACE_FLAG_DEBUG:
                l_LNXflags |= IFF_DEBUG;
                break;
            case XNET_INTERFACE_FLAG_LOOPBACK:
                l_LNXflags |= IFF_LOOPBACK;
                break;
            case XNET_INTERFACE_FLAG_POINTOPOINT:
                l_LNXflags |= IFF_POINTOPOINT;
                break;
            case XNET_INTERFACE_FLAG_RUNNING:
                l_LNXflags |= IFF_RUNNING;
                break;
            case XNET_INTERFACE_FLAG_NOARP:
                l_LNXflags |= IFF_NOARP;
                break;
            case XNET_INTERFACE_FLAG_PROMISC:
                l_LNXflags |= IFF_PROMISC; /* User requests promisc mode */
                break;
            case XNET_INTERFACE_FLAG_ALLMULTI:
                l_LNXflags |= IFF_ALLMULTI;
                break;
            case XNET_INTERFACE_FLAG_MULTICAST:
                l_LNXflags |= IFF_MULTICAST;
                break;
        } 
    }
#else /* filter_unknown_flags */
    l_LNXflags = NDSFlags;
    if ((l_LNXflags & XNET_INTERFACE_FLAG_MULTICAST) == XNET_INTERFACE_FLAG_MULTICAST)
    {
        l_LNXflags &= ~(uint32_t)XNET_INTERFACE_FLAG_MULTICAST;
        l_LNXflags |= (uint32_t)IFF_MULTICAST;
    }
    /* Others flags have the same value */
#endif /* filter_unknown_flags */
    IPLIB_RETURN(TRACE, l_LNXflags);
}

#define filter_unknown_flags
static uint16_t xnet_translate_LNX2NDS_ifFlags(uint16_t LNXFlags)
{
    uint16_t l_NDSflags = 0U;
#ifdef filter_unknown_flags
    uint8_t l_i = 0U;
    uint16_t l_mask = 0U;
#endif /* filter_unknown_flags */
    IPLIB_ENTER(TRACE, "xnet_translate_LNX2NDS_ifFlags");
#ifdef filter_unknown_flags
    for (l_i = 0U; l_i < 8*sizeof(LNXFlags); l_i++)
    {
        l_mask = 1U<<l_i;
        switch (LNXFlags&l_mask)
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
	    default:
		IPLIB_INFO(("Could not map a network helper defined type to:%x",LNXFlags&l_mask));
		break;	
        } 
    }
#else /* filter_unknown_flags */
    l_NDSflags = LNXFlags;
    if ((l_NDSflags & (uint16_t)IFF_MULTICAST) == (uint16_t)IFF_MULTICAST)
    {
        l_NDSflags |= XNET_INTERFACE_FLAG_MULTICAST;
        l_NDSflags &= (uint16_t)(~(uint16_t)IFF_MULTICAST);
    }
    /* Others flags have the same value */
#endif /* filter_unknown_flags */
    IPLIB_RETURN(TRACE, l_NDSflags);
}

void xnet_copy_rta_to_sockaddr(
        sa_family_t family,
        struct rtattr *rta,
        struct sockaddr_storage *ss)
{
    IPLIB_ENTER(TRACE, ("xnet_copy_rta_to_sockaddr"));
    switch (family)
    {
        case AF_INET:
        {
            /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
            struct sockaddr_in *sin =
                (struct sockaddr_in *)ss;
            /*lint -restore */
            sin->sin_family = family;
            memcpy(&(sin->sin_addr),
                   RTA_DATA(rta),
                   sizeof(sin->sin_addr));
            break;
        }
        case AF_INET6:
        {
            /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
            struct sockaddr_in6 *sin6 =
                (struct sockaddr_in6 *)ss;
            /*lint -restore */
            sin6->sin6_family = family;
            memcpy(&(sin6->sin6_addr),
                   RTA_DATA(rta),
                   sizeof(sin6->sin6_addr));
            break;
        }
        default:
        {
            IPLIB_ERROR(("xnet_copy_rta_to_sockaddr: Not Supported family.\n"));
			break;
        }
    }
    rta = rta;    /* MISRA happy */
    IPLIB_VOID_RETURN(TRACE);
}

static int8_t xnet_parse_ifaddrmsg(
        const struct nlmsghdr * const p_h,
        XNetIpAddress * const ifIpAddress,
        const uint32_t ifFilter,
        XNetIfName ifName)
{
    int8_t l_ret = 0;
    int32_t l_len = 0;
    struct ifaddrmsg *l_ifa = NULL;
    struct rtattr *l_rta = NULL;
    void *l_p_address = NULL;
    void *l_p_destination = NULL;
    size_t l_size = 0U;
    IPLIB_ENTER(TRACE, ("xnet_parse_ifaddrmsg"));

    if ((p_h->nlmsg_type != (uint16_t)RTM_NEWADDR) && 
        (p_h->nlmsg_type != (uint16_t)RTM_DELADDR))
    {
        IPLIB_MESSAGE(("Bad message type.\n"));
        l_ret = -1;
        /*goto end;*/
		IPLIB_RETURN(TRACE, l_ret);
    }
    if (p_h->nlmsg_len < (sizeof(struct nlmsghdr) + sizeof(struct ifaddrmsg)))
    {
        IPLIB_INFO(("Message too short.\n"));
        l_ret = -1;
        /*goto end;*/
		    IPLIB_RETURN(TRACE, l_ret);
    }
    l_ifa = NLMSG_DATA(p_h);
    /*
     * Filter non valid address
     * till we haven't flags
     * in XnetIfAddress structure
     */
    if (((ifFilter & XNET_FILTER_REACHABLE_ENTRIES) == XNET_FILTER_REACHABLE_ENTRIES) &&
        ((l_ifa->ifa_flags & (unsigned char)IFA_F_DEPRECATED) ||
         (l_ifa->ifa_flags & (unsigned char)IFA_F_TENTATIVE)))
    {
        IPLIB_MESSAGE(("Address tentative or deprecated. Ignore it.\n"));
        l_ret = -1;
        /*goto end;*/
		    IPLIB_RETURN(TRACE, l_ret);
    }
    if (l_ifa->ifa_family != ifIpAddress->address.ss_family)
    {
        IPLIB_INFO(("Address family is not good. Ignore it.\n"));
        l_ret = -1;
        /*goto end;*/
		    IPLIB_RETURN(TRACE, l_ret);
    }
    memset(ifIpAddress, 0, sizeof(*ifIpAddress));
    ifIpAddress->prefixLength = l_ifa->ifa_prefixlen;
    ifIpAddress->state = xnet_translate_LNX2NDS_addrState((uint32_t)l_ifa->ifa_flags);
    if (((l_ifa->ifa_family == (sa_family_t)AF_INET) &&                       /* No state in IPv4 address */
        (ifIpAddress->state != XNET_IP_ADDRESS_STATE_NORMAL)) || /* except for state != normal */
	(l_ifa->ifa_family == (sa_family_t)AF_INET6)) /* Set this flag for IPv6 address*/
    {
        ifIpAddress->flags |= XNET_IP_ADDRESS_FLAG_STATE;
    }
    switch(l_ifa->ifa_family)
    {
        case AF_INET:
        {
            IPLIB_MESSAGE(("IPv4 address.\n"));
            /* Prepare the next step */
            /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
            l_p_address = (void *)&((struct sockaddr_in *)&ifIpAddress->address)->sin_addr;
            l_p_destination = (void *)&((struct sockaddr_in *)&ifIpAddress->associatedAddress.destination)->sin_addr;
            /*lint -restore */
            l_size = sizeof(struct in_addr);
            break;
        }
        case AF_INET6:
        {
            IPLIB_MESSAGE(("IPv6 address.\n"));
            /* Prepare the next step */
            /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
            l_p_address = (void *)&((struct sockaddr_in6 *)&ifIpAddress->address)->sin6_addr;
            l_p_destination = (void *)&((struct sockaddr_in6 *)&ifIpAddress->associatedAddress.destination)->sin6_addr;
            /*lint -restore */
            l_size = sizeof(struct in6_addr);
            break;
        }
        default:
        {
            IPLIB_MESSAGE(("Unsupported address family. Ignore it.\n"));
            l_ret = -1;
            /*goto end;*/
			    IPLIB_RETURN(TRACE, l_ret);
        }
    }
    l_len = NLMSG_PAYLOAD(p_h, sizeof(struct ifaddrmsg));
    for(l_rta = IFA_RTA(l_ifa);
        RTA_OK(l_rta,l_len);
        l_rta = RTA_NEXT(l_rta, l_len))
    {
        switch(l_rta->rta_type)
        {
            case IFA_LOCAL:
            {
                IPLIB_MESSAGE(("IFA_LOCAL with ifIpAddress->address.ss_family = %i.\n",
                                ifIpAddress->address.ss_family));
                if (ifIpAddress->address.ss_family != 0U)
                {
                    /*
                     * If the IFA_ADDRESS data are the same as IFA_LOCAL one,
                     * Delete them, else move IFA_ADDRESS in destination. 
                     */
                    if (memcmp(RTA_DATA(l_rta), l_p_address, l_size) != 0)
                    {
                        IPLIB_MESSAGE(("IFA_LOCAL is different from address.\n"));
                        IPLIB_MESSAGE(("So, copy IFA_ADDRESS in destination and IFA_LOCAL to address.\n"));
                        memcpy(&ifIpAddress->associatedAddress.destination, &ifIpAddress->address, sizeof(ifIpAddress->address));
                        ifIpAddress->flags |= XNET_IP_ADDRESS_FLAG_DESTINATION;
                    }
                    else
                    {
                        IPLIB_MESSAGE(("IFA_LOCAL is equal to address.\n"));
                        IPLIB_MESSAGE(("So, remove the broadcast because it will come later.\n"));
                        memset(&ifIpAddress->associatedAddress.broadcast, 0, sizeof(ifIpAddress->associatedAddress.broadcast));
                        ifIpAddress->flags &= ~(uint32_t)XNET_IP_ADDRESS_FLAG_BROADCAST;
                    }
                }
                xnet_copy_rta_to_sockaddr(
                        (sa_family_t)l_ifa->ifa_family,
                        l_rta,
                        &ifIpAddress->address);
                break;
            }
            case IFA_BROADCAST:
            {
                /*
                 * No Broadcast address on IPv6.
                 */
                IPLIB_MESSAGE(("IFA_BROADCAST.\n"));
                if (l_ifa->ifa_family != (sa_family_t)AF_INET6)
                {
                    xnet_copy_rta_to_sockaddr(
                            (sa_family_t)l_ifa->ifa_family,
                            l_rta,
                            &ifIpAddress->associatedAddress.broadcast);
                    ifIpAddress->flags |= XNET_IP_ADDRESS_FLAG_BROADCAST;
                }
#if IPLIB_LOG_LEVEL >= IPLIB_INFO_LOG_LEVEL
                else
                    IPLIB_INFO(("Got an IPv6 broadcast address?!? Ignore it.\n"));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_INFO_LOG_LEVEL */
                break;
            }
            case IFA_ADDRESS:
            {
                IPLIB_MESSAGE(("IFA_ADDRESS.\n"));
                /*
                 * For IPv4 addresses only,
                 * IFA_ADRESS is the peer address on P2P interface
                 * or the local address on broadcast address
                 * So if there is no address in the Broadcast/Destination
                 * field, copy it. If the broadcast address come after,
                 * we overwrite it.
                 */
                if (ifIpAddress->address.ss_family == 0U)
                {
                    IPLIB_MESSAGE(("IFA_ADDRESS maybe contains the address.\n"));
                    xnet_copy_rta_to_sockaddr(
                            (sa_family_t)l_ifa->ifa_family,
                            l_rta,
                            &ifIpAddress->address);
                }
                else if (copy_if_AddrFamilyNotZero(ifIpAddress, RTA_DATA(l_rta), l_p_destination, l_size))
                {
                    IPLIB_MESSAGE(("IFA_ADDRESS contains the destination address.\n"));
                    xnet_copy_rta_to_sockaddr(
                            (sa_family_t)l_ifa->ifa_family,
                            l_rta,
                            &ifIpAddress->associatedAddress.destination);
                    ifIpAddress->flags |= XNET_IP_ADDRESS_FLAG_DESTINATION;
                }
                else
                {
                    /* MISRA happy */
                }
                break;
            }
            case IFA_CACHEINFO:
            {
            	struct ifa_cacheinfo *l_lifetimes = RTA_DATA(l_rta);
            	/* Get the preferred and valid lifetime */
            	IPLIB_MESSAGE(("IFA_CACHEINFO.\n"));
            	ifIpAddress->lifetimes.preferred = l_lifetimes->ifa_prefered;
            	ifIpAddress->lifetimes.valid = l_lifetimes->ifa_valid;
            	ifIpAddress->flags |= XNET_IP_ADDRESS_FLAG_LIFETIMES;
            	break;
            }
            case IFA_LABEL:
            {
            	if(strcmp(RTA_DATA(l_rta), ifName) != 0){
            		l_ret = -1;
            		/*goto end;*/
					    IPLIB_RETURN(TRACE, l_ret);
            	}
            }
            default :
            {
                break;/* MISRA happy */
            }
        }
    }
/*end:*/
    IPLIB_RETURN(TRACE, l_ret);
}

/* copy_if_AddrFamilyNotZero() has been created to avoid the MISRA warnings about the side effets
 * when using the || operator in a conditional statement.
 */
int copy_if_AddrFamilyNotZero (const XNetIpAddress *ifIpAddress, void *p_destination,const  void *p_source,  size_t size)
{
    int aux = 1;
    if (ifIpAddress->associatedAddress.destination.ss_family != 0U)
    {
        if (memcpy(p_destination, p_source , size) == 0)
        {
            aux = 0;
        }
    }
    return aux;
}
static int32_t xnet_adddel_ifaddr(
        int                     action,
        int                     ifIndex,
        uint32_t                ifFlags,
        const XNetIpAddress    *ifIpAddress,
        const XNetIfName        ifName)
{
    int32_t l_ret = 0;
    struct sockaddr_nl l_dst;
    nl_handle nl_h;
    struct xnet_nlmsg *l_req = NULL;

    IPLIB_ENTER(TRACE, ("xnet_adddel_ifaddr"));
    
    memset(&nl_h, 0, sizeof(nl_h));
    nl_h.fd = -1; /* This structure is completely initialized by IPHelperMsgSocketOpen */
    /*
     *  Open a netlink socket
     *  XXX: Maybe the groups should be null
     */
    switch (ifIpAddress->address.ss_family)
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
            IPLIB_ERROR(("Unsupported family for address.\n"));
#ifdef _NETWORK_HELPER_DEBUG
            errno = EINVAL;
#endif
            l_ret = -1;
            goto end;
			break;/*For Misra*/
        }
    }

    /* Allocate the netlink message */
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
    l_req->hdr.nlmsg_len = NLMSG_LENGTH(sizeof(struct ifaddrmsg));
    l_req->hdr.nlmsg_type = (uint16_t)action; /* RTM_NEWADDR | RTM_DELADDR */
    l_req->hdr.nlmsg_pid = nl_h.src.nl_pid;
    l_req->hdr.nlmsg_seq = (nl_h.seq = ++s_IPHelperSeqNumber);
    /* Fill the ifaddr struct of the message */
    l_req->msg_u.ifa.ifa_family = (uint8_t)ifIpAddress->address.ss_family;
    l_req->msg_u.ifa.ifa_index = ifIndex;
    l_req->hdr.nlmsg_flags = (uint16_t)NLM_F_REQUEST | (uint16_t)NLM_F_ACK;
    switch (action)
    {
        case RTM_NEWADDR:
        {
            l_req->hdr.nlmsg_flags |= (uint16_t)NLM_F_CREATE | (uint16_t)NLM_F_EXCL;
            break;
        }
        case RTM_CHGADDR:
        {
            l_req->hdr.nlmsg_flags |= (uint16_t)NLM_F_REPLACE;
            /* As RTM_CHGROUTE is not a real type change it to the right */
            l_req->hdr.nlmsg_type = (uint16_t)RTM_NEWADDR;
            break;
        }
        case RTM_DELADDR:
        {
            break;
        }
        default:
        {
            IPLIB_ERROR(("Operation not yet supported.\n"));
            errno = EOPNOTSUPP;
            l_ret = -1;
            goto end;
			break; /*For Misra*/
        }
    }
#if 0
    l_req->msg_u.ifa.ifa_scope = (unsigned char)RT_SCOPE_NOWHERE; /*RT_SCOPE_LINK */
#endif

    switch(ifIpAddress->address.ss_family)
    {
        case AF_INET:
        {
            /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
            struct sockaddr_in *sin =
                (struct sockaddr_in *)&ifIpAddress->address;
            /*lint -restore */
            IPHelperAddRtattr(&l_req->hdr, sizeof(*l_req),
                              (uint8_t)IFA_LOCAL, &sin->sin_addr,
                              sizeof(struct in_addr));
            /* Scope of the address */
            if ((ifFlags & XNET_INTERFACE_FLAG_LOOPBACK) == XNET_INTERFACE_FLAG_LOOPBACK)
            {
                l_req->msg_u.ifa.ifa_scope = (unsigned char)RT_SCOPE_HOST;
            }
            if (((unsigned int)ntohl(sin->sin_addr.s_addr) & 0xff000000) == 0x7f000000U)
            {
                l_req->msg_u.ifa.ifa_scope = (unsigned char)RT_SCOPE_HOST;
            }
            else if (((unsigned int)ntohl(sin->sin_addr.s_addr) & 0xffff0000) == 0xa9fe0000U)
            {
                l_req->msg_u.ifa.ifa_scope = (unsigned char)RT_SCOPE_LINK;
            }
            else
            {
                /* MISRA happy */
            }
            if (((ifIpAddress->flags &
                    (XNET_IP_ADDRESS_FLAG_BROADCAST|XNET_IP_ADDRESS_FLAG_DESTINATION)) != 0U) &&
                 (ifIpAddress->associatedAddress.broadcast.ss_family != 0U))
            {
                /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
                sin = (struct sockaddr_in *)&ifIpAddress->associatedAddress.broadcast;
                /*lint -restore */
                if ((ifFlags & XNET_INTERFACE_FLAG_BROADCAST)
                        == XNET_INTERFACE_FLAG_BROADCAST)
                {
                    IPHelperAddRtattr(&l_req->hdr, sizeof(*l_req),
                                      (uint8_t)IFA_BROADCAST, &sin->sin_addr,
                                      sizeof(struct in_addr));
                }
                else if ((ifFlags & XNET_INTERFACE_FLAG_POINTOPOINT)
                        == XNET_INTERFACE_FLAG_POINTOPOINT)
                {
                    IPHelperAddRtattr(&l_req->hdr, sizeof(*l_req),
                                      (uint8_t)IFA_ADDRESS, &sin->sin_addr,
                                      sizeof(struct in_addr));
                }
                else
                {
                    /* MISRA happy */
                }
            }
            else
            {
                /*
                 * If no broadcast or destination address,
                 * copy the address in IFA_ADDRESS struct.
                 */
                IPHelperAddRtattr(&l_req->hdr, sizeof(*l_req),
                                  (uint8_t)IFA_ADDRESS, &sin->sin_addr,
                                  sizeof(struct in_addr));
            }
            break;
        }
        case AF_INET6:
        {
            /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
            struct sockaddr_in6 *sin6 =
                (struct sockaddr_in6 *)&ifIpAddress->address;
            /*lint -restore */
            IPHelperAddRtattr(&l_req->hdr, sizeof(*l_req),
                              (uint8_t)IFA_LOCAL, &sin6->sin6_addr,
                              sizeof(struct in6_addr));
            /* Scope of the address */
            if ((ifFlags & XNET_INTERFACE_FLAG_LOOPBACK) == XNET_INTERFACE_FLAG_LOOPBACK)
            {
                l_req->msg_u.ifa.ifa_scope = (unsigned char)RT_SCOPE_HOST;
            }
            else if (IN6_IS_ADDR_LOOPBACK(&(sin6->sin6_addr)))
            {
                l_req->msg_u.ifa.ifa_scope = (unsigned char)RT_SCOPE_HOST;
            }
            else if (IN6_IS_ADDR_LINKLOCAL(&(sin6->sin6_addr)))
            {
                l_req->msg_u.ifa.ifa_scope = (unsigned char)RT_SCOPE_LINK;
            }
            else if (IN6_IS_ADDR_SITELOCAL(&(sin6->sin6_addr)))
            {
                l_req->msg_u.ifa.ifa_scope = (unsigned char)RT_SCOPE_SITE;
            }
            else
            {
                /* MISRA happy */
            }
            /*
             * As there is no broadcast address in IPv6,
             * only Point-to-Point case is managed.
             */
            if (((ifIpAddress->flags & XNET_IP_ADDRESS_FLAG_DESTINATION)
                    == XNET_IP_ADDRESS_FLAG_DESTINATION) &&
                    ((ifFlags & XNET_INTERFACE_FLAG_POINTOPOINT)
                        == XNET_INTERFACE_FLAG_POINTOPOINT))
            {
                /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
                sin6 = (struct sockaddr_in6 *)&ifIpAddress->associatedAddress.broadcast;
                /*lint -restore */
                IPHelperAddRtattr(&l_req->hdr, sizeof(*l_req),
                                  (uint8_t)IFA_ADDRESS, &sin6->sin6_addr,
                                  sizeof(struct in6_addr));
            }
            else
            {
                /*
                 * If no broadcast or destination address,
                 * copy the address in IFA_ADDRESS struct.
                 */
                IPHelperAddRtattr(&l_req->hdr, sizeof(*l_req),
                                  (uint8_t)IFA_ADDRESS, &sin6->sin6_addr,
                                  sizeof(struct in6_addr));
            }
            break;
        }
        default :
        {
           break; /* MISRA happy */
        }
    }
    l_req->msg_u.ifa.ifa_prefixlen = (unsigned char)ifIpAddress->prefixLength;
    l_req->msg_u.ifa.ifa_flags = xnet_translate_NDS2LNX_addrState(ifIpAddress->state);
    if ((ifIpAddress->flags & XNET_IP_ADDRESS_FLAG_LIFETIMES)
            == XNET_IP_ADDRESS_FLAG_LIFETIMES)
    {
        struct ifa_cacheinfo l_lifetimes;

        memset(&l_lifetimes, 0, sizeof(l_lifetimes));
        l_lifetimes.ifa_prefered = ifIpAddress->lifetimes.preferred;
        l_lifetimes.ifa_valid = ifIpAddress->lifetimes.valid;
        IPHelperAddRtattr(&l_req->hdr, sizeof(*l_req),
                          (uint8_t)IFA_CACHEINFO, &l_lifetimes,
                          sizeof(l_lifetimes));
    }

    /* Now, send the whole message */
    memset(&l_dst, 0, sizeof(l_dst));
    l_dst.nl_family = (sa_family_t)AF_NETLINK;

    if(action != RTM_DELADDR){
        IPHelperAddRtattr(&l_req->hdr, sizeof(*l_req),
                         (uint8_t)IFA_LABEL, ifName,
                         sizeof(XNetIfName));
    }

    if (IPHelperMsgSocketSendMessage(&nl_h, &l_dst, &l_req->hdr) < (ssize_t)l_req->hdr.nlmsg_len)
    {
        IPLIB_ERROR(("Can't add the address.\n"));
        l_ret = -1;
        goto end;
    }

    if (xnet_receive_kernel_msg (&nl_h, NULL, NULL, (uint16_t)action) == -1)
    {
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
        KEEP_LAST_ERRNO();
        XNetIfName if_Name;
        
        if (!if_indextoname(ifIndex, if_Name))
        {
            IPLIB_ERROR(("Error when %s an address on interface %s.\n",
                       action==RTM_NEWADDR?"adding":
                       action==RTM_DELADDR?"deleting":
                       action==RTM_CHGADDR?"changing":
                       "doing something with",
                       if_Name));
        }
        RESTORE_LAST_ERRNO_UNCOND();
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
    /* Close the netlnik socket */
    IPHelperMsgSocketClose(&nl_h);

    IPLIB_RETURN(TRACE, l_ret);
}

int32_t IPHelperIfInit(void)
{
    int32_t l_ret = 0;

    IPLIB_ENTER(TRACE, ("IPHelperIfInit"));

    if (s_IPHelperIfInitialized <= 0)
    {
        if ( pthread_mutex_init( &s_IPHelperIfFlagsMutex, NULL ) )
        {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
            KEEP_LAST_ERRNO();
            char str_err[XNET_STRERROR_R_BUFFER_SIZE];

            memset(str_err, 0, sizeof(str_err));
            strerror_r(errno, str_err, sizeof(str_err));
            RESTORE_LAST_ERRNO_UNCOND();
            IPLIB_ERROR(("Pb mutex creation, errno=%d: %s.\n",
                        errno, str_err));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
            KEEP_FIRST_ERRNO();
            l_ret = -1;
        }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
        else
            IPLIB_MESSAGE(("IP Helper interface library initialized(%li).\n",
                        s_IPHelperIfInitialized));
#endif
    }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    else
        IPLIB_MESSAGE(("IP Helper interface library already initialized(%li).\n",
                    s_IPHelperIfInitialized));
#endif
    s_IPHelperIfInitialized++;

    IPLIB_RETURN(TRACE, l_ret);
}

int32_t IPHelperIfTerm(void)
{
    int32_t l_ret = 0;
    IPLIB_ENTER(MESSAGE, ("IPHelperIfTerm"));

    if (s_IPHelperIfInitialized > 0)
    {
        if (s_IPHelperIfInitialized == 1)
        {
           l_ret = pthread_mutex_destroy( &s_IPHelperIfFlagsMutex );
           if (l_ret != 0)
           {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
                KEEP_LAST_ERRNO();
                char str_err[XNET_STRERROR_R_BUFFER_SIZE];

                memset(str_err, 0, sizeof(str_err));
                strerror_r(errno, str_err, sizeof(str_err));
                RESTORE_LAST_ERRNO_UNCOND();
                IPLIB_ERROR(("Pb mutex destroy(%d), errno=%d: %s.\n",
                            l_ret, errno, str_err));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
                KEEP_FIRST_ERRNO();
                l_ret = -1;
           }
        }
        if (l_ret == 0)
        {
            s_IPHelperIfInitialized--;
            IPLIB_MESSAGE(("IP Helper interface library terminated(%li).\n",
                           s_IPHelperIfInitialized));
        }
    }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    else
        IPLIB_MESSAGE(("IP Helper interface library not yet initialized(%li).\n",
                    s_IPHelperIfInitialized));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
    IPLIB_RETURN(MESSAGE, l_ret);
}


int32_t nh_if_get_hw_address(
    const XNetIfName                    ifName,
    XNetHWAddress               * const hwAddress)
{
    struct ifreq        l_ifr;
    int                 l_i = 0;
    int32_t             l_ret = 0;
    
    IPLIB_ENTER(INFO, ("nh_if_get_hw_address"));
    RESET_ERRNO();

    l_i = if_nametoindex(ifName);
    if (l_i == 0)
    {
        if (errno == ENODEV)
        {
            errno = ENOENT;
        }
        l_ret = -1;
        goto end;
    }
    /* For unknown reason, the errno = 124 after calling if_nametoindex on SAM_BCM_..._DARWIN_OX */
    RESTORE_ERRNO_UNCOND();

    strncpy( l_ifr.ifr_ifrn.ifrn_name, (const char *)ifName, (size_t)IF_NAMESIZE );
    
    if ( xnet_ioctl( (sa_family_t)AF_INET, (unsigned long)SIOCGIFHWADDR, &l_ifr ) < 0 )
    {
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
        KEEP_LAST_ERRNO();
        char str_err[XNET_STRERROR_R_BUFFER_SIZE];

        memset(str_err, 0, sizeof(str_err));
        strerror_r(errno, str_err, sizeof(str_err));
        RESTORE_LAST_ERRNO_UNCOND();
        IPLIB_MESSAGE(("Can't get the HW address: %s(%u).\n",
                    str_err, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
        if (errno == ENODEV)
        {
            errno = ENOENT;
        }
        l_ret = -1;
        goto end;
    }
    switch (l_ifr.ifr_ifru.ifru_hwaddr.sa_family)
    {
        case ARPHRD_ETHER:
        {
            hwAddress->addressType = XNET_HW_ADDR_TYPE_ETHERNET;
            memcpy( hwAddress->address.ethernet,
                    l_ifr.ifr_ifru.ifru_hwaddr.sa_data,
                    sizeof(hwAddress->address.ethernet));
            break;
        }
        default:
        {
#ifdef _NETWORK_HELPER_DEBUG 
            #ifdef ENABLE_LP64_SUPPORT
            memset(hwAddress, 0, sizeof(*hwAddress));
#else
 	     memset(hwAddress, 0, sizeof(hwAddress));
#endif
            IPLIB_INFO(("Get an unsupported family protocol.\n"));
#endif
			break;
        }
    }
end:
    KEEP_FIRST_ERRNO();
    IPLIB_RETURN(INFO, l_ret);
}

int32_t xnet_if_get_hw_address(
    const XNetIfName                    ifName,
    XNetHWAddress               * const hwAddress)
{
    int32_t             l_ret = 0;

    IPLIB_ENTER(INFO, ("xnet_if_get_hw_address"));
    RESET_ERRNO();
    
    l_ret = nh_if_get_hw_address(ifName, hwAddress);
    if(l_ret < 0)
    {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL 
        IPLIB_ERROR(("nh_if_get_hw_address failed\n"));
#endif    
    }
    IPLIB_RETURN(INFO, l_ret);
}

typedef struct
{
	__u8 family;
	__u8 bytelen;
	__s16 bitlen;
	__u32 flags;
	__u32 data[4];
} inet_prefix;

typedef struct filter_st
{
	int ifindex;
	int family;
	int oneline;
	int showqueue;
	inet_prefix pfx;
	int scope, scopemask;
	int flags, flagmask;
	int up;
	char *label;
	int flushed;
	char *flushb;
	int flushp;
	int flushe;
} filter_t;

struct nlmsg_list
{
  struct nlmsg_list *next;
  struct nlmsghdr    h;
};

struct idxmap
{
  struct idxmap * next;
  unsigned	idindex;
  int		type;
  unsigned int    alen;
  unsigned	flags;
  unsigned char	addr[8];
  char		name[16];
};

static void xnet_parse_stats(const struct nlmsghdr *msgheader, void *args)
{
    struct ifinfomsg *l_ifi = NLMSG_DATA(msgheader);
    int l_len = (int)(msgheader->nlmsg_len);
    XNetIfStatistics *stats = ((struct xnet_stats_args *)args)->data.stats;
    int32_t l_ifIndex = (int32_t)((struct xnet_stats_args *)args)->ifIndex;
    struct rtattr *l_rta;

    IPLIB_ENTER(TRACE, ("xnet_parse_stats"));

    if (l_ifIndex && (l_ifi->ifi_index != l_ifIndex))
    {
        IPLIB_MESSAGE(("This information does not concern this interface.\n"));
        goto end;
    }

    l_len -= NLMSG_LENGTH(sizeof(*l_ifi));
    if (l_len < 0)
    {
        IPLIB_ERROR(("ERROR processing message: Bytes of information = %d.\n", l_len));
        goto end;
    }

    for(l_rta = IFLA_RTA(l_ifi);
        RTA_OK(l_rta,l_len);
        l_rta = RTA_NEXT(l_rta, l_len))
    {
        if (l_rta->rta_type == (uint8_t)IFLA_STATS)
        {
            struct rtnl_link_stats slocal;
            struct rtnl_link_stats *s = RTA_DATA(l_rta);
            if (((unsigned long)s) & (sizeof(unsigned long)-1U))
            {
                memcpy(&slocal, s, sizeof(slocal));
                s = &slocal;
            }

            memset( stats, 0, sizeof(*stats) );
            stats->rx.bytes = (uint32_t)s->rx_bytes;
            stats->rx.packetsReceived = (uint32_t)s->rx_packets;
            stats->rx.packetErrors = (uint32_t)s->rx_errors;
            stats->rx.packetsDropped = (uint32_t)s->rx_dropped;
            stats->rx.multicast = (uint32_t)s->multicast;

            stats->tx.bytes = (uint32_t)s->tx_bytes;
            stats->tx.packetsSent = (uint32_t)s->tx_packets;
            stats->tx.packetErrors = (uint32_t)s->tx_errors;
            stats->tx.packetsDropped = (uint32_t)s->tx_dropped;
            stats->tx.collisions = (uint32_t)s->collisions;
 	    IPLIB_MESSAGE(("Statistics updated for the interface"));           
            break;
        }
    }
end:
    args = args;
    IPLIB_VOID_RETURN(TRACE);
}

static void xnet_parse_mtu(const struct nlmsghdr *msgheader, void *args)
{
    struct ifinfomsg *l_ifi = NLMSG_DATA(msgheader);
    int l_len = (int)(msgheader->nlmsg_len);
    int32_t l_ifIndex = (int32_t)((struct xnet_stats_args *)args)->ifIndex;
    struct rtattr *l_rta;

    IPLIB_ENTER(TRACE, ("xnet_parse_mtu"));

    if (l_ifIndex && (l_ifi->ifi_index != l_ifIndex))
    {
        IPLIB_MESSAGE(("This information does not concern this interface.\n"));
        goto end;
    }

    l_len -= NLMSG_LENGTH(sizeof(*l_ifi));
    if (l_len < 0)
    {
        IPLIB_ERROR(("ERROR processing message: Bytes of information = %d.\n", l_len));
        goto end;
    }

    for(l_rta = IFLA_RTA(l_ifi);
        RTA_OK(l_rta,l_len);
        l_rta = RTA_NEXT(l_rta, l_len))
    {
        if (l_rta->rta_type == (uint8_t)IFLA_MTU)
        {
            ((struct xnet_stats_args *)args)->data.mtu = *(uint32_t*)RTA_DATA(l_rta);

            break;
        }
    }
end:
    IPLIB_VOID_RETURN(TRACE);
}

#define K_MAX_SIZE      512
int32_t xnet_if_get_statistics(
    const XNetIfName            ifName,
    XNetIfStatistics    * const stats)
{
    struct sockaddr_nl     l_dst;
    nl_handle              nl_h;
    struct xnet_nlmsg      *l_req = NULL;
    struct xnet_stats_args l_args;
    int32_t                l_ret = 0;
    uint32_t               l_i = 0U;

    IPLIB_ENTER(INFO,("xnet_if_get_statistics"));
    RESET_ERRNO();
    memset(&nl_h, 0, sizeof(nl_h));
    nl_h.fd = -1; /* This structure is completely initialized by IPHelperMsgSocketOpen */

#ifdef _NETWORK_HELPER_DEBUG 
    if (stats == NULL)
    {
        IPLIB_ERROR(("stats is NULL.\n"));
        errno = ENOMEM;
        l_ret = -1;
        goto end;
    }
#endif
    l_i = if_nametoindex(ifName);
    if (l_i == 0U)
    {
        if (errno == ENODEV)
        {
            errno = ENOENT;
        }
        l_ret = -1;
        goto end;
    }
    /* For unknown reason, the errno = 124 after calling if_nametoindex on SAM_BCM_..._DARWIN_OX */
    errno = 0;
    KEEP_FIRST_ERRNO();
    /*
     *  Open a netlink socket
     *  XXX: Maybe the groups should be null
     */
    if (IPHelperMsgSocketOpen(&nl_h, (uint32_t)RTMGRP_IPV4_ROUTE) < 0)
    {
        IPLIB_ERROR(("Unexpected error from IPHelperMsgSocketOpen.\n"));
        /* errno = -1; / * Don't change errno  * / */
        l_ret = -1;
        goto end;
    }
    

  /* Allocate the netlink message */
    l_req = (struct xnet_nlmsg *)IPLIB_MALLOC(sizeof(*l_req));
    if (l_req == NULL)
    {
        IPLIB_ERROR(("Can't allocate the netlink message.\n"));
        errno = ENOMEM;
        l_ret = -1;
        goto end;
    }

    memset(l_req, 0, sizeof(*l_req));
    l_req->hdr.nlmsg_len = sizeof(*l_req);
    l_req->hdr.nlmsg_type = (uint16_t)RTM_GETLINK;
    l_req->hdr.nlmsg_flags = (uint16_t)NLM_F_ROOT | (uint16_t)NLM_F_MATCH | (uint16_t)NLM_F_REQUEST;
    l_req->hdr.nlmsg_pid = 0U;
    l_req->hdr.nlmsg_seq = (nl_h.seq = ++s_IPHelperSeqNumber);
    l_req->msg_u.gen.rtgen_family = (uint8_t)AF_PACKET;

    /* Now, send the whole message */
    memset(&l_dst, 0, sizeof(l_dst));
    l_dst.nl_family = (sa_family_t)AF_NETLINK;

    IPHelperAddRtattr(&l_req->hdr, sizeof(*l_req),
    		(uint8_t)IFA_LABEL, ifName,
    		sizeof(XNetIfName));

    if (IPHelperMsgSocketSendMessage(&nl_h, &l_dst, &l_req->hdr) < (ssize_t)l_req->hdr.nlmsg_len)
    {
        IPLIB_ERROR(("Can't get statistics.\n"));
        l_ret = -1;
        goto end;
    }

    l_args.data.stats = stats;
    l_args.ifIndex = l_i;

    if (xnet_receive_kernel_msg (&nl_h, xnet_parse_stats, &l_args, (uint16_t)NLMSG_DONE) == -1)
    {
        IPLIB_ERROR(("Error when getting link statistics on interface %s.\n", ifName));
        l_ret = -1;
    }
   
end:
    KEEP_FIRST_ERRNO();
    /* Free the allocated netlink message */
    if (l_req != NULL)
    {
        IPLIB_FREE(l_req);
    }
    
    /* Close the netlnik socket */
    IPHelperMsgSocketClose(&nl_h);
  
    IPLIB_RETURN(INFO, l_ret);
}

void xnet_if_get_statistics_types(uint32_t * const statsTypes)
{
    IPLIB_ENTER(INFO,("xnet_if_get_statistics_types"));
    RESET_ERRNO();

    if (statsTypes == NULL)
    {
        IPLIB_ERROR(("statsTypes is NULL.\n"));
        errno = ENOMEM;
        goto end;
    }

    *statsTypes = XNET_IF_STATISTICS_TYPE_TX_RX_STATS;

end:
    KEEP_FIRST_ERRNO();
    
    IPLIB_VOID_RETURN(INFO);
}

static void xnet_parse_stats_ex(const struct nlmsghdr *msgheader, void *args)
{
    struct ifinfomsg *l_ifi = NLMSG_DATA(msgheader);
    int l_len = (int)(msgheader->nlmsg_len);
    XNetIfStatisticsEx *stats = ((struct xnet_stats_args *)args)->data.statsEx;
    XNetIfPacketStatistics  *ifStats = &stats->statsData.ifStats;
    int32_t l_ifIndex = (int32_t)((struct xnet_stats_args *)args)->ifIndex;
    struct rtattr *l_rta;

    IPLIB_ENTER(TRACE, ("xnet_parse_stats_ex"));

    if (l_ifIndex && (l_ifi->ifi_index != l_ifIndex))
    {
        IPLIB_MESSAGE(("This information does not concern this interface.\n"));
        goto end;
    }

    l_len -= NLMSG_LENGTH(sizeof(*l_ifi));
    if (l_len < 0)
    {
        IPLIB_ERROR(("ERROR processing message: Bytes of information = %d.\n", l_len));
        goto end;
    }

    for(l_rta = IFLA_RTA(l_ifi);
        RTA_OK(l_rta,l_len);
        l_rta = RTA_NEXT(l_rta, l_len))
    {
        if (l_rta->rta_type == (uint8_t)IFLA_STATS)
        {
            struct rtnl_link_stats slocal;
            struct rtnl_link_stats *s = RTA_DATA(l_rta);
            if (((unsigned long)s) & (sizeof(unsigned long)-1U))
            {
                memcpy(&slocal, s, sizeof(slocal));
                s = &slocal;
            }

            memset( ifStats, 0, sizeof(*ifStats) );
            ifStats->rx.bytes = (uint32_t)s->rx_bytes;
            ifStats->rx.packetsReceived = (uint32_t)s->rx_packets;
            ifStats->rx.packetErrors = (uint32_t)s->rx_errors;
            ifStats->rx.packetsDropped = (uint32_t)s->rx_dropped;
            ifStats->rx.multicast = (uint32_t)s->multicast;
            ifStats->rx.overruns = (uint32_t)s->rx_fifo_errors;
            ifStats->rx.frames = (uint32_t)s->rx_frame_errors;

            ifStats->tx.bytes = (uint32_t)s->tx_bytes;
            ifStats->tx.packetsSent = (uint32_t)s->tx_packets;
            ifStats->tx.packetErrors = (uint32_t)s->tx_errors;
            ifStats->tx.packetsDropped = (uint32_t)s->tx_dropped;
            ifStats->tx.collisions = (uint32_t)s->collisions;
            ifStats->tx.overruns = (uint32_t)s->tx_fifo_errors;
            ifStats->tx.carriers = (uint32_t)s->tx_carrier_errors;

            IPLIB_MESSAGE(("Statistics updated for the interface"));
            break;
        }
    }
end:
    args = args;
    IPLIB_VOID_RETURN(TRACE);
}

static int32_t xnet_get_tx_rx_statistics(const XNetIfName ifName,
                                  const uint32_t l_i,
                                  XNetIfStatisticsEx * const stats)
{
    struct sockaddr_nl     l_dst;
    nl_handle              nl_h;
    struct xnet_nlmsg      *l_req = NULL;
    struct xnet_stats_args l_args;
    int32_t                l_ret = 0;

    IPLIB_ENTER(INFO,("xnet_get_tx_rx_statistics"));
    RESET_ERRNO();
    memset(&nl_h, 0, sizeof(nl_h));
    nl_h.fd = -1; /* This structure is completely initialized by IPHelperMsgSocketOpen */

    /*
     *  Open a netlink socket
     *  XXX: Maybe the groups should be null
     */
    if (IPHelperMsgSocketOpen(&nl_h, (uint32_t)RTMGRP_IPV4_ROUTE) < 0)
    {
        IPLIB_ERROR(("Unexpected error from IPHelperMsgSocketOpen.\n"));
        /* errno = -1; / * Don't change errno  * / */
        l_ret = -1;
        goto end;
    }
    
    /* Allocate the netlink message */
    l_req = (struct xnet_nlmsg *)IPLIB_MALLOC(sizeof(*l_req));
    if (l_req == NULL)
    {
        IPLIB_ERROR(("Can't allocate the netlink message.\n"));
        errno = ENOMEM;
        l_ret = -1;
        goto end;
    }
  
    memset(l_req, 0, sizeof(*l_req));
    l_req->hdr.nlmsg_len = sizeof(*l_req);
    l_req->hdr.nlmsg_type = (uint16_t)RTM_GETLINK;
    l_req->hdr.nlmsg_flags = (uint16_t)NLM_F_ROOT | (uint16_t)NLM_F_MATCH | (uint16_t)NLM_F_REQUEST;
    l_req->hdr.nlmsg_pid = 0U;
    l_req->hdr.nlmsg_seq = (nl_h.seq = ++s_IPHelperSeqNumber);
    l_req->msg_u.gen.rtgen_family = (uint8_t)AF_PACKET;
  
    /* Now, send the whole message */
    memset(&l_dst, 0, sizeof(l_dst));
    l_dst.nl_family = (sa_family_t)AF_NETLINK;
  
    IPHelperAddRtattr(&l_req->hdr, sizeof(*l_req),
            (uint8_t)IFA_LABEL, ifName,
            sizeof(XNetIfName));
  
    if (IPHelperMsgSocketSendMessage(&nl_h, &l_dst, &l_req->hdr) < (ssize_t)l_req->hdr.nlmsg_len)
    {
        IPLIB_ERROR(("Can't send NetLink message to Kernel to get statistics.\n"));
        l_ret = -1;
        goto end;
    }
  
    l_args.data.statsEx = stats;
    l_args.ifIndex = l_i;
  
    if (xnet_receive_kernel_msg (&nl_h, xnet_parse_stats_ex, &l_args, (uint16_t)NLMSG_DONE) == -1)
    {
        IPLIB_ERROR(("Error when getting rx tx statistics on interface %s.\n", ifName));
        l_ret = -1;
    }

end:
    KEEP_FIRST_ERRNO();
    /* Free the allocated netlink message */
    if (l_req != NULL)
    {
        IPLIB_FREE(l_req);
    }
    
    /* Close the netlnik socket */
    IPHelperMsgSocketClose(&nl_h);
  
    IPLIB_RETURN(INFO, l_ret);
}

int32_t xnet_if_get_statistics_ex(const XNetIfName ifName,
                                  const uint32_t statsType,
                                  XNetIfStatisticsEx * const stats)
{
    int32_t                l_ret = 0;
    uint32_t               l_i = 0U;

    IPLIB_ENTER(INFO,("xnet_if_get_statistics_ex"));
    RESET_ERRNO();

#ifdef _NETWORK_HELPER_DEBUG 
    if (stats == NULL)
    {
        IPLIB_ERROR(("stats is NULL.\n"));
        errno = ENOMEM;
        l_ret = -1;
        goto end;
    }
#endif
    l_i = if_nametoindex(ifName);
    if (l_i == 0U)
    {
        if (errno == ENODEV)
        {
            errno = ENOENT;
        }
        l_ret = -1;
        goto end;
    }

    if (statsType != XNET_IF_STATISTICS_TYPE_TX_RX_STATS)
    {
        errno = ENOENT;
        l_ret = -1;
        goto end;
    }
    
    /* For unknown reason, the errno = 124 after calling if_nametoindex on SAM_BCM_..._DARWIN_OX */
    errno = 0;
    KEEP_FIRST_ERRNO();

    switch (statsType)
    {
    case XNET_IF_STATISTICS_TYPE_TX_RX_STATS:
        {
            l_ret = xnet_get_tx_rx_statistics(ifName, l_i, stats);
            break;
        }
    default:
        {
            IPLIB_ERROR(("statsType: %d is not supported.\n", statsType));
            errno = ENOENT;
            l_ret = -1;
            break;
        }
    }
    
end:
    KEEP_FIRST_ERRNO();
  
    IPLIB_RETURN(INFO, l_ret);
}

int32_t xnet_if_reset_statistics_ex(const XNetIfName ifName,
                                    const uint32_t statsType)
{
#ifdef _NETWORK_HELPER_DEBUG
    int     l_i = 0;
#endif
    int32_t l_ret = 0;

    IPLIB_ENTER(INFO, ("xnet_if_reset_statistics_ex"));
    RESET_ERRNO();
#ifdef _NETWORK_HELPER_DEBUG
    l_i = if_nametoindex(ifName);
    if (l_i == 0)
    {
        if (errno == ENODEV)
        {
            errno = ENOENT;
        }
        l_ret = -1;
    }
    else
#endif /* _NETWORK_HELPER_DEBUG */
    {
        l_ret = -1;
        errno = EPERM;
    }
    KEEP_FIRST_ERRNO();
    /*
     * For unknown reason, the errno = 124 after calling if_nametoindex on SAM_BCM_..._DARWIN_OX
     * errno = 0;
     */
    IPLIB_ERROR(("xnet_if_reset_statistics not supported!\n"));

    IPLIB_RETURN(INFO, l_ret);
}

#if 0
#define K_STATS_FILE    "/proc/net/dev"
int32_t xnet_if_get_statistics(
    const XNetIfName            ifName,
    XNetIfStatistics    * const stats)
{
    char        l_str[K_MAX_SIZE], l_tmp[XNET_STRERROR_R_BUFFER_SIZE];
    int         l_ret = 0, l_fd = -1, l_i = 0, l_found_line = 0;
     
    IPLIB_ENTER(INFO, ("xnet_if_get_statistics"));
    pthread_mutex_lock( &s_IPHelperIfFlagsMutex );
#ifdef _NETWORK_HELPER_DEBUG
    l_i = if_nametoindex(ifName);
    if (l_i == 0)
    {
        if (errno == ENODEV)
            errno = ENOENT;
        l_ret = -1;
        goto found;
    }
#endif /* _NETWORK_HELPER_DEBUG */
    /* For unknown reason, the errno = 124 after calling if_nametoindex on SAM_BCM_..._DARWIN_OX */
    errno = 0;
    if (stats == NULL)
    {
        IPLIB_ERROR(("stats is NULL.\n"));
        errno = ENOMEM;
        l_ret = -1;
        goto found;
    }
    memset( stats, 0, sizeof(*stats) );
    
    l_fd = open( K_STATS_FILE, O_RDONLY );
    if (l_fd < 0)
    {
        IPLIB_ERROR(("cannot open %s.\n", K_STATS_FILE)); 

        l_ret = -1;
        goto found;
    }

next_line:    
    l_i = 0;
    l_found_line = 0;
    while ( (l_i<K_MAX_SIZE) && (read( l_fd, l_str+l_i, 1 ) > 0) )
    {
        if ( *(l_str+l_i) == 0x0A )
        {
            *(l_str+l_i) = '\n';
            l_found_line = 1;
            break;
        }
        else
        {
            l_i++;
        }
    }
    
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    if ( l_i >= K_MAX_SIZE )
        IPLIB_MESSAGE(("bad format file\n"));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */

    if ( l_found_line )
    {
        l_str[6] = 0;
        if ( sscanf(    l_str+7,
                        "%lu %lu %lu %lu %lu %lu %lu %lu "
                        "%lu %lu %lu %lu %lu %lu %lu %lu",
                        &stats->rx.bytes,
                        &stats->rx.packetsReceived,
                        &stats->rx.packetErrors,
                        &stats->rx.packetsDropped,
                        l_tmp,
                        l_tmp,
                        l_tmp,
                        &stats->rx.multicast,
                        &stats->tx.bytes,
                        &stats->tx.packetsSent,
                        &stats->tx.packetErrors,
                        &stats->tx.packetsDropped,
                        l_tmp,
                        &stats->tx.collisions,
                        l_tmp,
                        l_tmp ) == 16 )
        {
            l_i = 0;
            while( (l_i<6) && (l_str[l_i] == ' '))
            {
                l_i++;
            }
            IPLIB_MESSAGE(("found stats for '%s'.\n", l_str+l_i));
            if ( ( strlen(l_str+l_i) == strlen(ifName) ) &&
                    ( !strcmp(l_str+l_i,ifName) ) )
            {
                goto found;
            }
        }
        goto next_line;
    }
    if (!l_found_line)
        l_ret = -1;
found:
    if (l_fd > -1)
        close( l_fd );
    pthread_mutex_unlock( &s_IPHelperIfFlagsMutex );
    IPLIB_RETURN(INFO, l_ret);
}
#endif

int32_t xnet_if_reset_statistics(
    const XNetIfName          ifName)
{
#ifdef _NETWORK_HELPER_DEBUG
    int     l_i = 0;
#endif
    int32_t l_ret = 0;

    IPLIB_ENTER(INFO, ("xnet_if_reset_statistics"));
    RESET_ERRNO();
#ifdef _NETWORK_HELPER_DEBUG
    l_i = if_nametoindex(ifName);
    if (l_i == 0)
    {
        if (errno == ENODEV)
        {
            errno = ENOENT;
        }
        l_ret = -1;
    }
    else
#endif /* _NETWORK_HELPER_DEBUG */
    {
        l_ret = -1;
        errno = EPERM;
    }
    KEEP_FIRST_ERRNO();
    /*
     * For unknown reason, the errno = 124 after calling if_nametoindex on SAM_BCM_..._DARWIN_OX
     * errno = 0;
     */
    IPLIB_ERROR(("xnet_if_reset_statistics not supported!\n"));

    IPLIB_RETURN(INFO, l_ret);
}

#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL

void print_IpAddress(XNetIpAddress *IPAddress)
{
	if (!IPAddress)
	{
		printf ("NULL POINTER passed\n");
		return;
	}
	printf ("Address:");
	printSockAddr_st (&IPAddress->address);

	if(IPAddress->flags & XNET_IP_ADDRESS_FLAG_DESTINATION )
	{
		printf ("\nDestination:");
		printSockAddr_st (&IPAddress->associatedAddress.destination);
	}
        if(IPAddress->flags & XNET_IP_ADDRESS_FLAG_BROADCAST)	
	{
		printf ("\nBroadcast:");
		printSockAddr_st (&IPAddress->associatedAddress.broadcast);
	}
	printf ("\nPrefixLength:%d",IPAddress->prefixLength);

	if(IPAddress->flags & XNET_IP_ADDRESS_FLAG_STATE )
	{
		printf("\nState:");
		if( IPAddress->state == XNET_IP_ADDRESS_STATE_TENTATIVE  ) 
		{
			printf("XNET_IP_ADDRESS_STATE_TENTATIVE");
		}

		if( IPAddress->state == XNET_IP_ADDRESS_STATE_DEPRECATED ) 
		{
			printf("XNET_IP_ADDRESS_STATE_DEPRECATED");
		}

		if( IPAddress->state == XNET_IP_ADDRESS_STATE_DUPLICATED) 
		{
			printf("XNET_IP_ADDRESS_STATE_DUPLICATED");
		}

		if( IPAddress->state == XNET_IP_ADDRESS_STATE_NORMAL) 
		{
			printf("XNET_IP_ADDRESS_STATE_NORMAL");
		}
	}
	if(IPAddress->flags & XNET_IP_ADDRESS_FLAG_LIFETIMES)
	{
		printf ("\nPreferred lifetime in seconds:%d",
			              IPAddress->lifetimes.preferred);
		printf ("\nValid lifetime in seconds:%d",
				      IPAddress->lifetimes.valid);
	}

	printf("\nflags:0x%x\n",IPAddress->flags);
}

#endif

static void xnet_copy_LnxAddress_to_XNetIpAddress (const struct nlmsghdr *msgheader, void *args)
{
    struct xnet_addr_args *l_args  = (struct xnet_addr_args *)args;
    
    IPLIB_ENTER(INFO, ("xnet_copy_LnxAddress_to_XNetIpAddress"));
    
    if (((struct ifaddrmsg *)NLMSG_DATA(msgheader))->ifa_index != l_args->ifIndex)
    {
        IPLIB_MESSAGE(("Message is not for us.\n"));
        /* Not the good interface */
        /* ignore it */
    }
    else
    {
        XNetIpAddress *l_ifIpAddresses = l_args->ifIpAddresses;
        
        if (l_args->address_nb < l_args->numAddresses)
        {
            /*
            * Set the family we expect. xnet_parse_ifaddrmsg() will
            * ignore the address from the kernel is the family
            * doesn't match.
            */
            l_ifIpAddresses[l_args->address_nb].address.ss_family = l_args->family;
            if (xnet_parse_ifaddrmsg(msgheader, &l_ifIpAddresses[l_args->address_nb], l_args->ifFilter, l_args->ifName) < 0)
            {
                IPLIB_MESSAGE(("Netlink message ignored.\n"));
                /* If problem, don't count this address */
                memset(&l_ifIpAddresses[l_args->address_nb], 0, sizeof(l_ifIpAddresses[l_args->address_nb]));
            }
            else
            {
                IPLIB_MESSAGE(("%uth address is added.\n", l_args->address_nb+1));
                IPLIB_MESSAGE(("family: %u.\n",
                             l_ifIpAddresses[l_args->address_nb].address.ss_family));
#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
		print_IpAddress(&l_ifIpAddresses[l_args->address_nb]);
#endif
                l_args->address_nb++;
            }
        }
        else
        {
            /*
             * Don't use the table of addresses given by the caller
             * as we haven't enough space. But we need to know
             * whether the address from the kernel has to be counted
             * or not.
             */
            /*
             * Set the family we expect. xnet_parse_ifaddrmsg() will
             * ignore the address from the kernel is the family
             * doesn't match.
             */
            XNetIpAddress   l_xnet_addr;
            l_xnet_addr.address.ss_family = l_args->family;
            if (xnet_parse_ifaddrmsg(msgheader, &l_xnet_addr, l_args->ifFilter, l_args->ifName) < 0)
            {
                IPLIB_MESSAGE(("Netlink message ignored.\n"));
                /* If problem, don't count this address */
            }
            else
            {
                l_args->address_nb++;
                IPLIB_MESSAGE(("%uth address is counted.\n", l_args->address_nb));
                IPLIB_MESSAGE(("family: %u.\n",
                             l_xnet_addr.address.ss_family));
#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
		print_IpAddress (&l_xnet_addr);
#endif
            }
        }
    }
    IPLIB_VOID_RETURN(INFO);
}

#define L_AF_INET_INDEX       0
#define L_AF_INET6_INDEX      1
#define L_MAX_FAMILY_INDEX    2
int32_t xnet_if_get_addresses(
    const XNetIfName            ifName,
    XNetIpAddress       * const ifIpAddresses,
    const uint32_t              numAddresses,
    uint32_t            * const numAddressesReturned, 
    const uint32_t              ifFilter)
{
    int             l_index, l_i = 0;
    int32_t         l_ret = 0;
    uint32_t        l_groups = (uint32_t)RTMGRP_IPV4_ROUTE | (uint32_t)RTMGRP_IPV6_ROUTE;
    sa_family_t l_families[L_MAX_FAMILY_INDEX] = {(sa_family_t)AF_INET, (sa_family_t)AF_INET6};
    nl_handle nl_h;
    struct sockaddr_nl l_dst;
    struct xnet_nlmsg *l_request = NULL;
    struct xnet_addr_args l_args;
    unsigned int address_nb = 0U;

    IPLIB_ENTER(INFO, ("xnet_if_get_addresses"));
    RESET_ERRNO();
    memset(&nl_h, 0, sizeof(nl_h));
    nl_h.fd = -1; /* This structure is completely initialized by IPHelperMsgSocketOpen */
    
    /* Check if the interface exist */
    l_index = (int)if_nametoindex(ifName);
    if (l_index == 0)
    {
        if (errno == ENODEV)
        {
            errno = ENOENT;
        }
        l_ret = -1;
        goto end;
    }
    /* For unknown reason, the errno = 124 after calling if_nametoindex on SAM_BCM_..._DARWIN_OX */
    RESTORE_ERRNO_UNCOND();
#ifdef _NETWORK_HELPER_DEBUG
    /* Sanity check about parameters */
    if (((ifIpAddresses == NULL) &&
         (numAddresses != 0)) || 
        (numAddressesReturned == NULL))
    {
        IPLIB_ERROR(("Invalid Parameter !\n"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
    if ((ifFilter != 0) &&
        ((ifFilter & (!(XNET_FILTER_IPV4|XNET_FILTER_IPV6|XNET_FILTER_REACHABLE_ENTRIES))) != 0))
    {
        IPLIB_ERROR(("Invalid filter (%#x)!\n", ifFilter));
        l_ret = EINVAL;
        goto end;
    }


#endif /* _NETWORK_HELPER_DEBUG */
    /* Check which families to dump following the tabFilter.  */
    if (ifFilter != 0U)
    {
        if ((ifFilter & (XNET_FILTER_IPV4|XNET_FILTER_IPV6)) == XNET_FILTER_IPV4)
        {
            l_families[L_AF_INET6_INDEX] = 0U;
            l_groups = (uint32_t)RTMGRP_IPV4_ROUTE;
        }
        if ((ifFilter & (XNET_FILTER_IPV4|XNET_FILTER_IPV6)) == XNET_FILTER_IPV6)
        {
            l_families[L_AF_INET_INDEX] = 0U;
            l_groups = (uint32_t)RTMGRP_IPV6_ROUTE;
        }
    }


    if (IPHelperMsgSocketOpen(&nl_h, l_groups) < 0)
    {
        IPLIB_ERROR(("Unexpected error from IPHelperMsgSocketOpen.\n"));
        /* errno = -1; / * Don't change errno  * / */
        l_ret = -1;
        goto end;
    }

    /* Empty the buffer */
    if (ifIpAddresses != NULL)
    {
        memset((void *)ifIpAddresses, 0, numAddresses*sizeof(XNetIpAddress));
    }
    *numAddressesReturned = 0U;

    memset(&l_dst, 0, sizeof(l_dst));
    l_dst.nl_family = (sa_family_t)AF_NETLINK;

    /* Allocate and initialize the netlink messages */
    l_request = (struct xnet_nlmsg *)IPLIB_MALLOC(sizeof(*l_request));
    if (l_request == NULL)
    {
        IPLIB_ERROR(("Can't allocate the request netlink message.\n"));
        errno = ENOMEM;
        l_ret = -1;
        goto end;
    }

    l_args.ifIpAddresses = ifIpAddresses;
    l_args.address_nb = address_nb;
    l_args.numAddresses = numAddresses;
    l_args.ifFilter = ifFilter;
    l_args.ifIndex = l_index;
    strncpy(l_args.ifName, ifName, sizeof(XNetIfName));

    for (l_i = 0; l_i < L_MAX_FAMILY_INDEX; l_i++)
    {
        if (l_families[l_i] != 0U)
        {
            IPLIB_MESSAGE(("Request all %s addresses.\n",
                        l_families[l_i]==AF_INET?"IPv4":
                        l_families[l_i]==AF_INET6?"IPv6":"UNSPEC"));
            memset(l_request, 0, sizeof(*l_request));
            /* No need to align because nothing will be added after */
            l_request->hdr.nlmsg_len = sizeof(struct nlmsghdr) + sizeof(struct rtgenmsg);
            l_request->hdr.nlmsg_type = (uint16_t)RTM_GETADDR;
            l_request->hdr.nlmsg_flags = (uint16_t)NLM_F_ROOT | (uint16_t)NLM_F_MATCH | (uint16_t)NLM_F_REQUEST;
            l_request->hdr.nlmsg_pid = 0U;
            l_request->hdr.nlmsg_seq = (nl_h.seq = ++s_IPHelperSeqNumber);
            l_request->msg_u.gen.rtgen_family = (unsigned char)l_families[l_i];

            IPHelperAddRtattr(&l_request->hdr, sizeof(*l_request),
            		(uint8_t)IFA_LABEL, ifName,
            		sizeof(XNetIfName));

            if (IPHelperMsgSocketSendMessage(&nl_h, &l_dst, &l_request->hdr)
                    < (ssize_t)l_request->hdr.nlmsg_len)
            {
                IPLIB_ERROR(("Can't request to dump addresses.\n"));
                l_ret = -1;
                break;
            }
            
            l_args.family = l_families[l_i];
            if (xnet_receive_kernel_msg (&nl_h, xnet_copy_LnxAddress_to_XNetIpAddress, &l_args, (uint16_t)NLMSG_DONE) == -1)
            {
                IPLIB_ERROR(("Error when dumping all routes on interface %s.\n", ifName));
                l_ret = -1;
                break;
            }
        }
    }
    address_nb = l_args.address_nb;

end:
    KEEP_FIRST_ERRNO();
    if (address_nb > numAddresses)
    {
        /* There are not enough space to store all addresses */
        errno = EOVERFLOW;
        KEEP_FIRST_ERRNO();
        l_ret = -1;
    }

    /* In all cases, return the number of addresses */
    *numAddressesReturned = address_nb;

    /* Free the allocated netlink messages */
    if (l_request != NULL)
    {
        IPLIB_FREE(l_request);
    }
    /* Close the netlink socket */
    IPHelperMsgSocketClose(&nl_h);

    /*Print all the addresses which we return*/
#ifdef _NETWORK_HELPER_DEBUG
     int address_counter;
     if(numAddresses != 0)
     {
         printf("\nPrinting the Addresses:");
	 printf("\n======================================================");
         for(address_counter=0;address_counter<address_nb;address_counter++)
         {
             printf("\nAddress Number:%d",address_counter+1);
             print_IpAddress(&ifIpAddresses[address_counter]);
         }
         printf("\n======================================================");
     }
#endif

    IPLIB_RETURN(INFO, l_ret);
}
#undef L_AF_INET_INDEX
#undef L_AF_INET6_INDEX
#undef L_MAX_FAMILY_INDEX


int32_t xnet_if_add_address(
    const XNetIfName              ifName,
    const XNetIpAddress  * const ifIpAddress)
{
    int             l_i = 0;
    int32_t         l_ret = 0;
    char l_ret2=0;
    uint32_t        l_flags = 0U;
    nh_address *address;
    nhIfInfo *ifInfo;

    IPLIB_ENTER(INFO, ("xnet_if_add_address"));
    RESET_ERRNO();
    
    l_i = (int)if_nametoindex(ifName);
    if (l_i == 0)
    {
        if (errno == ENODEV)
        {
            errno = ENOENT;
        }
        KEEP_FIRST_ERRNO();
        l_ret = -1;
        goto end;
    }
    /* For unknown reason, the errno = 124 after calling if_nametoindex on SAM_BCM_..._DARWIN_OX */
    RESTORE_ERRNO_UNCOND();

    if ((l_ret = xnet_if_get_flags(ifName, &l_flags)) < 0)
    {
        IPLIB_ERROR(("Can't get the flags of %s.\n", ifName));
        goto end;
    }

    /*Populate the address from the from the parameters passed */
    if((l_ret2 = nh_add_address_from_interface_ipAddr(&address,&ifInfo,l_i,ifIpAddress))<0)
    {
	IPLIB_ERROR(("Could not the add the address structure to the interface list\n"));
#ifdef _NETWORK_HELPER_DEBUG
	print_Interface_address_list();
#endif
    }

    l_ret = xnet_adddel_ifaddr(RTM_NEWADDR,
                               l_i,
                               l_flags,
                               ifIpAddress,
                               ifName);

    if((l_ret2 == 0) && (l_ret < 0))
    {
	IPLIB_MESSAGE(("Removing Address from the internal interface list "));
	nh_remove_address_from_interface_list(address,ifInfo);
    }
   
end:
    IPLIB_RETURN(INFO, l_ret);
}


int32_t xnet_if_del_address( ifName, ifIpAddress)
    const XNetIfName            ifName;
    const XNetIpAddress * const ifIpAddress;
{
    uint32_t    l_flags = 0U;
    int32_t     l_ret   = 0;
    int         l_i     = 0;

    IPLIB_ENTER(INFO, ("xnet_if_del_address"));
    RESET_ERRNO();
    
    l_i = (int)if_nametoindex(ifName);
    if (l_i == 0)
    {
        if (errno == ENODEV)
        {
            errno = ENOENT;
        }
        KEEP_FIRST_ERRNO();
        l_ret = -1;
        goto end;
    }
    /* For unknown reason, the errno = 124 after calling if_nametoindex on SAM_BCM_..._DARWIN_OX */
    RESTORE_ERRNO_UNCOND();

    if ((l_ret = xnet_if_get_flags(ifName, &l_flags)) < 0)
    {
        IPLIB_ERROR(("Can't get the flags of %s.\n", ifName));
        goto end;
    }
    l_ret = xnet_adddel_ifaddr(RTM_DELADDR,
                               l_i,
                               l_flags,
                               ifIpAddress,
                               ifName);
end:
    IPLIB_RETURN(INFO, l_ret);
}


int32_t xnet_if_change_address( ifName, ifIpAddress)
    const XNetIfName            ifName;
    const XNetIpAddress * const ifIpAddress;
{
    uint32_t    l_flags = 0U;
    int32_t     l_ret   = 0;
    int         l_i     = 0;

    IPLIB_ENTER(INFO, ("xnet_if_change_address"));
    RESET_ERRNO();
    
    l_i = (int)if_nametoindex(ifName);
    if (l_i == 0)
    {
        if (errno == ENODEV)
        {
            errno = ENOENT;
        }
        KEEP_FIRST_ERRNO();
        l_ret = -1;
        goto end;
    }
    /* For unknown reason, the errno = 124 after calling if_nametoindex on SAM_BCM_..._DARWIN_OX */
    RESTORE_ERRNO_UNCOND();

    if ((l_ret = xnet_if_get_flags(ifName, &l_flags)) < 0)
    {
        IPLIB_ERROR(("Can't get the flags of %s.\n", ifName));
        goto end;
    }
    l_ret = xnet_adddel_ifaddr(RTM_CHGADDR,
                               l_i,
                               l_flags,
                               ifIpAddress,
                               ifName);
end:
    IPLIB_RETURN(INFO, l_ret);
}

int32_t xnet_if_get_MTU(
    const XNetIfName      ifName,
    uint32_t            * const mtu)
{
    struct sockaddr_nl     l_dst;
    nl_handle              nl_h;
    struct xnet_nlmsg      *l_req = NULL;
    struct xnet_stats_args l_args;
    uint32_t               l_i = 0U;
    int32_t                l_ret = 0;
    
    IPLIB_ENTER(INFO, ("xnet_if_get_MTU"));
    RESET_ERRNO();
    
    memset(&nl_h, 0, sizeof(nl_h));
    nl_h.fd = -1; /* This structure is completely initialized by IPHelperMsgSocketOpen */
    
    l_i = if_nametoindex(ifName);
    if (l_i == 0U)
    {
        if (errno == ENODEV)
        {
            errno = ENOENT;
        }
        l_ret = -1;
        goto end;
    }
    /* For unknown reason, the errno = 124 after calling if_nametoindex on SAM_BCM_..._DARWIN_OX */
    RESTORE_ERRNO_UNCOND();

    /*
     *  Open a netlink socket
     *  XXX: Maybe the groups should be null
     */
    if (IPHelperMsgSocketOpen(&nl_h, (uint32_t)RTMGRP_IPV4_ROUTE) < 0)
    {
        IPLIB_ERROR(("Unexpected error from IPHelperMsgSocketOpen.\n"));
        /* errno = -1; / * Don't change errno  * / */
        l_ret = -1;
        goto end;
    }
    

  /* Allocate the netlink message */
    l_req = (struct xnet_nlmsg *)IPLIB_MALLOC(sizeof(*l_req));
    if (l_req == NULL)
    {
        IPLIB_ERROR(("Can't allocate the netlink message.\n"));
        errno = ENOMEM;
        l_ret = -1;
        goto end;
    }

    memset(l_req, 0, sizeof(*l_req));
    l_req->hdr.nlmsg_len = sizeof(*l_req);
    l_req->hdr.nlmsg_type = (uint16_t)RTM_GETLINK;
    l_req->hdr.nlmsg_flags = (uint16_t)NLM_F_ROOT | (uint16_t)NLM_F_MATCH | (uint16_t)NLM_F_REQUEST;
    l_req->hdr.nlmsg_pid = 0U;
    l_req->hdr.nlmsg_seq = (nl_h.seq = ++s_IPHelperSeqNumber);
    l_req->msg_u.gen.rtgen_family = (uint8_t)AF_PACKET;

    /* Now, send the whole message */
    memset(&l_dst, 0, sizeof(l_dst));
    l_dst.nl_family = (sa_family_t)AF_NETLINK;

    IPHelperAddRtattr(&l_req->hdr, sizeof(*l_req),
    		(uint8_t)IFA_LABEL, ifName,
    		sizeof(XNetIfName));

    if (IPHelperMsgSocketSendMessage(&nl_h, &l_dst, &l_req->hdr) < (ssize_t)l_req->hdr.nlmsg_len)
    {
        IPLIB_ERROR(("Can't get mtu.\n"));
        l_ret = -1;
        goto end;
    }

    l_args.data.mtu = 0U;
    l_args.ifIndex = l_i;

    if (xnet_receive_kernel_msg (&nl_h, xnet_parse_mtu, &l_args, (uint16_t)NLMSG_DONE) == -1)
    {
        IPLIB_ERROR(("Error when getting mtu from interface %s.\n", ifName));
        l_ret = -1;
    }

    *mtu = l_args.data.mtu;
end:
    KEEP_FIRST_ERRNO();
    /* Free the allocated netlink message */
    if (l_req != NULL)
    {
        IPLIB_FREE(l_req);
    }
    
    /* Close the netlnik socket */
    IPHelperMsgSocketClose(&nl_h);
  
    IPLIB_RETURN(INFO, l_ret);
}


int32_t xnet_if_set_MTU(
    const XNetIfName          ifName,
    const uint32_t            mtu)
{
    int32_t l_ret = 0;
#ifdef _NETWORK_HELPER_DEBUG
    int l_i = 0;
#endif
    struct ifreq l_ifr;

    IPLIB_ENTER(INFO, ("xnet_if_set_MTU"));
    RESET_ERRNO();    
#ifdef _NETWORK_HELPER_DEBUG
    l_i = if_nametoindex(ifName);
    if (l_i == 0)
    {
        if (errno == ENODEV)
        {
            errno = ENOENT;
        }
        KEEP_FIRST_ERRNO();
        l_ret = -1;
        goto end;
    }
    /* For unknown reason, the errno = 124 after calling if_nametoindex on SAM_BCM_..._DARWIN_OX */
    RESTORE_ERRNO_UNCOND();
#endif /* _NETWORK_HELPER_DEBUG */
    
    /* Fill the structure ifreq */
    memset(&l_ifr, 0, sizeof(l_ifr));
    strncpy( l_ifr.ifr_ifrn.ifrn_name, (const char *)ifName, (size_t)IF_NAMESIZE );
    l_ifr.ifr_ifru.ifru_mtu = (int)mtu;
    if ( xnet_ioctl( (sa_family_t)AF_INET, (unsigned long)SIOCSIFMTU, &l_ifr ) < 0 )
    {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
        KEEP_LAST_ERRNO();
        char str_err[XNET_STRERROR_R_BUFFER_SIZE];

        memset(str_err, 0, sizeof(str_err));
        strerror_r(errno, str_err, sizeof(str_err));
        RESTORE_LAST_ERRNO_UNCOND();
        IPLIB_ERROR(("xnet_if_set_MTU ioctl pb, err=%s(%u).\n",
            str_err, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */

        if (errno == ENODEV)
        {
            errno = ENOENT;
        }
        KEEP_FIRST_ERRNO();
        l_ret = -1;
    }
#ifdef _NETWORK_HELPER_DEBUG
end:
#endif /* _NETWORK_HELPER_DEBUG */
    IPLIB_RETURN(INFO, l_ret);
}


int32_t xnet_if_get_flags(
    const XNetIfName            ifName,
    uint32_t            * const flags)
{
#ifdef _NETWORK_HELPER_DEBUG
    int             l_i = 0;
#endif
    int32_t         l_ret = 0;
    struct ifreq    l_ifr;

    IPLIB_ENTER(INFO, ("xnet_if_get_flags"));
    RESET_ERRNO();
#ifdef _NETWORK_HELPER_DEBUG
    l_i = if_nametoindex(ifName);
    if (l_i == 0)
    {
        if (errno == ENODEV)
        {
            errno = ENOENT;
        }
        l_ret = -1;
        goto end;
    }
    /* For unknown reason, the errno = 124 after calling if_nametoindex on SAM_BCM_..._DARWIN_OX */
    RESTORE_ERRNO_UNCOND();
#endif /* _NETWORK_HELPER_DEBUG */
    
    memset( &l_ifr, 0, sizeof(l_ifr));
    strncpy( l_ifr.ifr_ifrn.ifrn_name, (const char *)ifName, (size_t)IF_NAMESIZE );
    
    if ( xnet_ioctl( (sa_family_t)AF_INET, (unsigned long)SIOCGIFFLAGS, &l_ifr ) < 0 )
    {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
        KEEP_LAST_ERRNO();
        char str_err[XNET_STRERROR_R_BUFFER_SIZE];

        memset(str_err, 0, sizeof(str_err));
        strerror_r(errno, str_err, sizeof(str_err));
        RESTORE_LAST_ERRNO_UNCOND();
        IPLIB_ERROR(("xnet_if_get_flags ioctl pb, err=%s.\n",
            str_err, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
        if (errno == ENODEV)
        {
            errno = ENOENT;
        }
        l_ret = -1;
        goto end;
    }
    *flags = (uint32_t)xnet_translate_LNX2NDS_ifFlags((uint16_t)l_ifr.ifr_ifru.ifru_flags);
end:
    KEEP_FIRST_ERRNO();
    IPLIB_RETURN(INFO, l_ret);
}


int32_t xnet_if_set_flags(
    const XNetIfName          ifName,
    const uint32_t            flags)
{
    int32_t         l_ret   = 0;
#ifdef _NETWORK_HELPER_DEBUG
    int             l_i     = 0;
#endif
    uint32_t        l_flags = 0U;
    uint16_t        l_aux;    /* Auxiliary variable to make MISRA happy */
    struct ifreq    l_ifr;

    IPLIB_ENTER(INFO, ("xnet_if_set_flags"));
    RESET_ERRNO();    
#ifdef _NETWORK_HELPER_DEBUG
    l_i = if_nametoindex(ifName);
    if (l_i == 0)
    {
        if (errno == ENODEV)
        {
            errno = ENOENT;
        }
        l_ret = -1;
        goto end;
    }
    /* For unknown reason, the errno = 124 after calling if_nametoindex on SAM_BCM_..._DARWIN_OX */
    RESTORE_ERRNO_UNCOND();
#endif /* _NETWORK_HELPER_DEBUG */

    l_flags = xnet_translate_NDS2LNX_ifFlags(XNET_INTERFACE_FLAG_UP|
                                             XNET_INTERFACE_FLAG_DEBUG|
                                             XNET_INTERFACE_FLAG_PROMISC);
    strncpy( l_ifr.ifr_ifrn.ifrn_name, ifName, (size_t)IF_NAMESIZE );

    (void)pthread_mutex_lock( &s_IPHelperIfFlagsMutex );
    KEEP_FIRST_ERRNO();
    
    if ( xnet_ioctl( (sa_family_t)AF_INET, (unsigned long)SIOCGIFFLAGS, &l_ifr ) < 0 )
    {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
        KEEP_LAST_ERRNO();
        char str_err[XNET_STRERROR_R_BUFFER_SIZE];
        
        memset(str_err, 0, sizeof(str_err));
        strerror_r(errno, str_err, sizeof(str_err));
        RESTORE_LAST_ERRNO_UNCOND();
        IPLIB_ERROR(("xnet_if_set_flags get flags ioctl pb, err=%s(%u).\n",
            str_err, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
        if (errno == ENODEV)
        {
            errno = ENOENT;
        }
        KEEP_FIRST_ERRNO();
        (void)pthread_mutex_unlock( &s_IPHelperIfFlagsMutex );
        l_ret = -1;
        goto end;
    }
    l_aux = (uint16_t)l_ifr.ifr_ifru.ifru_flags & (uint16_t)(~l_flags);
    l_ifr.ifr_ifru.ifru_flags = (int16_t)l_aux;
    
    l_aux = (uint16_t)l_ifr.ifr_ifru.ifru_flags | (uint16_t)xnet_translate_NDS2LNX_ifFlags(flags & (uint32_t)(XNET_INTERFACE_FLAG_UP|
                                                                                                              XNET_INTERFACE_FLAG_DEBUG|
                                                                                                              XNET_INTERFACE_FLAG_PROMISC));
    l_ifr.ifr_ifru.ifru_flags = (int16_t)l_aux;
    if ( xnet_ioctl( (sa_family_t)AF_INET, (unsigned long)SIOCSIFFLAGS, &l_ifr ) < 0 )
    {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
        KEEP_LAST_ERRNO();
        char str_err[XNET_STRERROR_R_BUFFER_SIZE];

        memset(str_err, 0, sizeof(str_err));
        strerror_r(errno, str_err, sizeof(str_err));
        RESTORE_LAST_ERRNO_UNCOND();
        IPLIB_ERROR(("xnet_if_set_flags set flags ioctl pb, err=%s(%u).\n",
            str_err, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
        if (errno == ENODEV)
        {
            errno = ENOENT;
        }
        KEEP_FIRST_ERRNO();
        l_ret = -1;
    }
    (void)pthread_mutex_unlock( &s_IPHelperIfFlagsMutex );
end:
    KEEP_FIRST_ERRNO();
    IPLIB_RETURN(INFO, l_ret);
}

static int32_t nh_autoconf_open(char *configFile,const XNetIfName ifName,mode_t mode)
{
    char *fileName = NULL;
    int fd=-1;

    IPLIB_ENTER(INFO, ("nh_autoconf_open"));
    RESET_ERRNO();
  
    fileName = (char*)IPLIB_MALLOC(PATH_MAX);
    if(!fileName)
    {
	IPLIB_ERROR(("Could not allocate memory for filename\n"));
	goto E_EXIT;
    }
    
    sprintf(fileName,"%s%s%s",NH_PATH_IPV6AUTOCONF,ifName,configFile);

    IPLIB_MESSAGE(("fileName = %s \n",fileName));

    fd = open(fileName, mode);
    if(fd < 0)
    {                      
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
            KEEP_LAST_ERRNO();
            char str_err[XNET_STRERROR_R_BUFFER_SIZE];

            memset(str_err, 0, sizeof(str_err));
            strerror_r(errno, str_err, sizeof(str_err));
            RESTORE_LAST_ERRNO_UNCOND();

            IPLIB_ERROR(("nh_autoconf_open opening file %s failed, err=%s(%u).\n",
                fileName,str_err, errno));

#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
            
        if((errno == ENOENT) || (errno == ENODEV))
            {errno = ENOENT;}
        else
           {errno = ENOTSUPPORTED;}    
           goto E_EXIT; 
    }
    
    IPLIB_MESSAGE(("file: %s opened succesfully \n",fileName));

E_EXIT:
    if(fileName)
	{IPLIB_FREE(fileName);}

    IPLIB_RETURN(INFO,fd);
}

static int32_t nh_autoconf_write(char *configFile,const XNetIfName ifName,const char *newVal)
{
    int fd;
    int32_t ret = 0;

    IPLIB_ENTER(INFO, ("nh_autoconf_write"));
    RESET_ERRNO();

    fd = nh_autoconf_open(configFile,ifName,O_WRONLY);
    if(fd < 0)
    {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL 
        IPLIB_ERROR(("nh_autoconf_open failed.\n"));
#endif
        ret = -1;
    }
    else
    {
        IPLIB_MESSAGE(("writing value: %s\n",newVal));
        
        if(write(fd,newVal,strlen(newVal)) < 0)
        {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
            KEEP_LAST_ERRNO();
            char str_err[XNET_STRERROR_R_BUFFER_SIZE];

            memset(str_err, 0, sizeof(str_err));
            strerror_r(errno, str_err, sizeof(str_err));
            RESTORE_LAST_ERRNO_UNCOND();

            IPLIB_ERROR(("nh_autoconf_write write failed, err=%s(%u).\n",str_err, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
            ret = -1;
        }
        close(fd);

    }
    return ret;
}




int32_t nh_autoconf_get_status(const XNetIfName ifName,  int32_t * const status)
{

    int fd;
    char *buffer = NULL;
    int value = 0,l_index;
    int32_t l_ret   = -1;    

    IPLIB_ENTER(INFO, ("nh_autoconf_get_status"));
    RESET_ERRNO();

    /* Check if the interface exist */
    l_index = (int)if_nametoindex(ifName);
    if (l_index == 0)
    {
        if (errno == ENODEV)
        {
            errno = ENOENT;
        }
        IPLIB_RETURN(INFO, l_ret);        
    }
    /* For unknown reason, the errno = 124 after calling if_nametoindex on SAM_BCM_..._DARWIN_OX */
    RESTORE_ERRNO_UNCOND();
    
#ifdef _NETWORK_HELPER_DEBUG
    /* Sanity check about parameters */
    if (status == NULL)
    {
        IPLIB_ERROR(("Invalid Parameter !\n"));
        errno = EINVAL;
        IPLIB_RETURN(INFO, l_ret);
    }
#endif    

    fd = nh_autoconf_open("/autoconf",ifName,O_RDONLY);
    if(fd < 0)
    {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL 
        IPLIB_ERROR(("nh_autoconf_open failed.\n"));
#endif   
    }
    else
    {
        /* Allocate the buffer to get the file content */
        buffer = (char *)IPLIB_MALLOC(NH_IPV6AUTOCONF_FILE_BUFFER_SIZE);
        KEEP_FIRST_ERRNO();
        if (!buffer)
        {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL 
        IPLIB_ERROR(("nh_autoconf_open failed.\n"));
#endif 
        }
        else
        {
            if(read(fd,buffer,NH_IPV6AUTOCONF_FILE_BUFFER_SIZE) < 0)
            {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
                KEEP_LAST_ERRNO();
                char str_err[XNET_STRERROR_R_BUFFER_SIZE];

                memset(str_err, 0, sizeof(str_err));
                strerror_r(errno, str_err, sizeof(str_err));
                RESTORE_LAST_ERRNO_UNCOND();

                IPLIB_ERROR(("xnet_autoconf_get_status read failed, err=%s(%u).\n",str_err, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
            }
            else
            {
                value = atoi(buffer);
                if((value == NH_AUTOCONF_ENABLE_VAL) ||(value == NH_AUTOCONF_DISABLE_VAL))
                {
                    if(value == NH_AUTOCONF_ENABLE_VAL)
                    {
                        *status = XNET_AUTOCONF_STATUS_ENABLE;
                    }
                    if(value == NH_AUTOCONF_DISABLE_VAL)
                    {
                        *status = XNET_AUTOCONF_STATUS_DISABLE;
                    }
                    l_ret = 0; 
                }
            }           
	   IPLIB_FREE(buffer); 
        }
        close(fd);  
    }
    IPLIB_RETURN(INFO, l_ret);
}

int32_t xnet_autoconf_get_status(const XNetIfName ifName,  int32_t * const status)
{
    int32_t l_ret   = -1;

    IPLIB_ENTER(INFO, ("xnet_autoconf_get_status"));
    
    l_ret = nh_autoconf_get_status(ifName,status);
    if(l_ret < 0)
    {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL 
        IPLIB_ERROR(("nh_autoconf_get_status failed\n"));
#endif                
    }
    IPLIB_RETURN(INFO, l_ret); 
}

int32_t xnet_autoconf_enable(const XNetIfName ifName,const uint32_t flags)
{
    char *enable = NH_AUTOCONF_ENABLE_STRING;
    char *disable = NH_AUTOCONF_DISABLE_STRING;
    int32_t l_ret   = -1;
    int l_index;
    
    IPLIB_ENTER(INFO, ("xnet_autoconf_enable"));
    RESET_ERRNO();
    
    /* Check if the interface exist */
    l_index = (int)if_nametoindex(ifName);
    if (l_index == 0)
    {
        if (errno == ENODEV)
        {
            errno = ENOENT;
        }
        IPLIB_RETURN(INFO, l_ret);        
    }
    /* For unknown reason, the errno = 124 after calling if_nametoindex on SAM_BCM_..._DARWIN_OX */
    RESTORE_ERRNO_UNCOND();

    if(flags & XNET_AUTOCONF_FLAG_PRIVACY_EXTENSION)
    {
	 IPLIB_ERROR(("PRIVACY SUPPORTED IS NOT AVAILBLE IN THIS BASELINE\n"));
#if 0
        l_ret = nh_autoconf_write("/use_tempaddr",ifName,enable);    
        if(l_ret == -1)
        {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL 
            IPLIB_ERROR(("nh_autoconf_write for privacy extention failed.\n"));
#endif    
            IPLIB_RETURN(INFO, l_ret); 
        }
#endif
    }
   
    /*When IGNORE PREFIX flag is specified , autoconf shoud be turned off*/	
    if(flags & XNET_AUTOCONF_FLAG_IGNORE_PREFIX)
    {	
    	l_ret = nh_autoconf_write("/autoconf",ifName,disable);
	/*Set the flag to ignore prefix*/
	nh_modify_ignore_prefix_flag((XNetIfName*)&ifName,NH_AUTOCONF_IGNORE_PREFIX_ENABLED);
    }
    else 
    	{l_ret = nh_autoconf_write("/autoconf",ifName,enable);}

    if(!l_ret) {l_ret = nh_autoconf_write("/accept_ra",ifName,enable);}
    if(!l_ret) {l_ret = nh_autoconf_write("/accept_ra_pinfo",ifName,enable);}       
    
    IPLIB_RETURN(INFO, l_ret);
}

int32_t xnet_autoconf_disable(const XNetIfName ifName)
{
    char *disable = NH_AUTOCONF_DISABLE_STRING;
    int32_t l_ret = -1;
    int l_index;

    IPLIB_ENTER(INFO, ("xnet_autoconf_disable"));

    RESET_ERRNO();
    
    /* Check if the interface exist */
    l_index = (int)if_nametoindex(ifName);
    if (l_index == 0)
    {
        if (errno == ENODEV)
        {
            errno = ENOENT;
        }
        IPLIB_RETURN(INFO, l_ret);        
    }
    /* For unknown reason, the errno = 124 after calling if_nametoindex on SAM_BCM_..._DARWIN_OX */
    RESTORE_ERRNO_UNCOND();
    
    l_ret = nh_autoconf_write("/autoconf",ifName,disable);
    if(!l_ret) {l_ret = nh_autoconf_write("/accept_ra",ifName,disable);}
    if(!l_ret) {l_ret = nh_autoconf_write("/accept_ra_pinfo",ifName,disable);}        
    
    IPLIB_RETURN(INFO, l_ret);
}


int32_t xnet_autoconf_send_router_solicitation(
    const XNetIfName ifName)
{
    struct sockaddr_in6     l_dst;
    int32_t                l_ret = 0;
    uint32_t               if_index = 0U;
    int sockfd = -1,len=0;
    struct nd_router_solicit *rsolicit;
    struct nd_opts_src_link_layer_addr *nd_opt_src_ll_addr;    
    uint8_t *buf = NULL;
    XNetHWAddress hwAddress = {0};

    IPLIB_ENTER(INFO,("xnet_autoconf_send_router_solicitation"));
    RESET_ERRNO();

    /*Get the interface index*/
    if_index = if_nametoindex(ifName);
    if (if_index == 0U)
    {
        if (errno == ENODEV)
        {
            errno = ENOENT;
        }
        l_ret = -1;
        goto end;
    }
    /* For unknown reason, the errno = 124 after calling if_nametoindex on SAM_BCM_..._DARWIN_OX */
    errno = 0;
    KEEP_FIRST_ERRNO();   
    
    /*Get MAC address*/
    l_ret = nh_if_get_hw_address(ifName, &hwAddress);
    if(l_ret < 0)
    {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL 
        IPLIB_ERROR(("nh_if_get_hw_address failed\n"));
#endif 
        l_ret = -1;
        goto end;
    }

    /* Open a ICMPV6 Raw socket socket */
     sockfd = nhIcmpv6SocketOpen(if_index);
    if ( sockfd < 0)
    {
        IPLIB_ERROR(("Unexpected error from nhIcmpv6SocketOpen.\n"));
        l_ret = -1;
        goto end;
    }

    /* Allocate the buffer for ICMP packet */
    buf = (uint8_t *)IPLIB_MALLOC(NH_ICMP_BUF_SIZE);
    KEEP_FIRST_ERRNO();
    if (!buf)
    {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL 
        IPLIB_ERROR(("nh_autoconf_open failed.\n"));
#endif 
        l_ret = -1; 
        goto end;
    }

    memset(buf, 0, NH_ICMP_BUF_SIZE);
        
    /*Router solicitation icmp6 fields*/
    rsolicit = (struct nd_router_solicit *) buf;
	rsolicit->nd_rs_type  = ND_ROUTER_SOLICIT;
	rsolicit->nd_rs_code  = 0;
	rsolicit->nd_rs_cksum = 0;
    len = sizeof(struct nd_router_solicit);

    /*Router solicitation icmp6 options: Source Link-layer Address option*/
    nd_opt_src_ll_addr = (struct nd_opts_src_link_layer_addr *) (buf + len);
    nd_opt_src_ll_addr->nd_opt_slla_type = ND_OPT_SOURCE_LINKADDR;
    nd_opt_src_ll_addr->nd_opt_slla_len = 1;
    memcpy(nd_opt_src_ll_addr->nd_opt_slla_hwaddr, hwAddress.address.ethernet, NH_MAC_ADDR_SIZE);

    len += sizeof(*nd_opt_src_ll_addr);

    /* Now, send the whole message to multicast routers group*/
    memset(&l_dst, 0, sizeof(l_dst));
    l_dst.sin6_family = AF_INET6;
    l_dst.sin6_port = htons(IPPROTO_ICMPV6);        
    inet_pton(AF_INET6,NH_MCAST_ROUTERS_GROUP,&l_dst.sin6_addr);


    if( nhIcmpv6SocketSendMessage(sockfd, &l_dst, buf, len) < 0)
    {
        IPLIB_ERROR(("Router solicitation failed.\n"));
        IPLIB_ERROR(("errno:0x%x\n",errno));
        l_ret = -1;
        goto end;
    }
   
end:
    KEEP_FIRST_ERRNO();
    /* Free the allocated solicit message */
    if (buf != NULL)
    {
        IPLIB_FREE(buf);
    }

    /* Close the icmpv6 raw socket */
    nhIcmpv6SocketClose(sockfd);
  
    IPLIB_RETURN(INFO, l_ret);
}
