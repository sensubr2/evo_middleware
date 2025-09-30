#include <sys/types.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <linux/netlink.h>
#include <linux/filter.h>
#include <linux/rtnetlink.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <pthread.h>
#include <errno.h>
#include <poll.h>
#include <unistd.h>
#include <assert.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <netinet/ip6.h>
#include <netinet/icmp6.h>
#include <linux/if_ether.h>
#include <semaphore.h>


#include <nds/xnet.h>
#include <IPHelperMsgSocketLnx.h>
#include "singleLinkList.h"
#include "IPHelperInt.h"

#define READ_FD     (0)
#define WRITE_FD    (1)

#define ENTRY_PRESENT (1)
#define ENTRY_ABSENT (0)

#define INCLUDE_LIFETIMES (1)
#define EXCLUDE_LIFETIMES (0)


#define NH_NETLINK_SOCKET (0)
#define NH_INTERNAL_FD (1)
#define NH_ICMPV6_FD (2)

#define NO_OF_POLLFDS (3)
#define NO_OF_POLLFDS_IPV6_DISABLED (2)

#define POLL_TIMEOUT (-1)

/*All events using the internal fifo should be exactly 4 bytes*/
#define NH_INTERNAL_FIFO_BUFFER_SIZE       4 
#define NH_DNS_UPDATED_NOTIFICATION        "DNS0"
#define NH_THREAD_TERMINATION_NOTIFICATION "EXIT"


#define MAX_NET_EVENT_SIZE (10)

#define NETWORK_HELPER_FIFO "/fifo/network_helper_fifo"

#define EVENT_NOTIFY_STR "NH"

#define FALSE (0)
#define TRUE (1)

#define RESOLV_CONF_NONE (0)
#define RESOLV_CONF_IN_ETC (1)
#define RESOLV_CONF_IN_ETC_CONFIG (2)

#define NH_ADDR_TYPE_UNSPECIFIED (0x00)
#define NH_ADDR_TYPE_AUTOCONF (0x01)
#define NH_ADDR_TYPE_STATIC (0x02)

#define ND_OPT_RDNSS 25
#define NH_MAX_ICMPV6_BUFFER (1024)
#define MAX_PROC_ENTRY_READ_BUF (10)
#define MAX_NH_PROC_ENTRY 128

/*Adding addtional flag for static address to identify it as address just added*/
#define NH_IP_ADDRESS_STATE_BEFORE_TENTATIVE (10U)

/* Flags to identify if IPv6 is supported or not*/
#define NH_IPV6_DISABLED (-1)
#define NH_IPV6_ENABLED (0) 

typedef struct
{
	uint32_t event;		/* One of XNET_EVENT_* constants */
	union
	{
		XNetIPAddressEvent ipEvent;
		XNetRouteEntryEx routeEntry;
		XNetIfMTUEvent mtuEvent;
		struct sockaddr_storage dnsAddress;
		XNetDNSEventEx dnsEventEx;
	} eventInfo;			/* Depending on the event, the appropriate member in the union has to be used */
} nhInternalEvent;

typedef struct
{
	struct sockaddr_storage DNSaddrs[XNET_DNS_MAX_NAMESERVERS];
	/*The number of DNS Addrs cannot be more then XNET_DNS_MAX_NAMESERVERS */
	uint8_t numDNSAddrs;
} DNSEntries_t;

/* The structre for recursive dns is not defined in the header files.*/
struct nh_opt_rec_dns
{
	uint8_t  nh_opt_rec_dns_type;
	uint8_t  nh_opt_rec_dns_len;
	uint16_t nh_opt_rec_dns_reserved;
	uint32_t nh_opt_rec_dns_lifetime;
	struct   in6_addr nh_opt_rec_dns_address;
};


/*****************************************************************************/
/*** GLOBAL ******************************************************************/
/*****************************************************************************/

/**
 *   @brief pthread_t variable for network helper thread
 **/
static pthread_t nh_kernel_device_listener_Thread;

static pthread_mutex_t nh_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t nh_iface_mutex= PTHREAD_MUTEX_INITIALIZER;


static sem_t nh_thread_sem;

/* network helper thread creation status */
#define NH_THREAD_CREATED               (0)
#define NH_THREAD_DNS_INITIALIZED       (1)
#define NH_THREAD_RESOLVE_CONF_CREATED  (2)
#define NH_THREAD_SOCKET_CREATED        (3)
#define NH_THREAD_PIPE_CREATED          (4)
#define NH_THREAD_ICMP_SOCKET_CREATED   (5)
#define NH_THREAD_INITIALIZED           (6)


/**
 *   @brief to store the event queue file descriptors
 *   
 *   [0] - stores the read fd
 *   [1] - stores the write fd
 */
static int nh_client_pipe_fd[2] = { (-1), (-1) };

/**
 *   @brief to store the termination pipe file descriptors
 *   
 *   [0] - stores the read fd
 *   [1] - stores the write fd
 *
 *   Used to notify the network helper thread to terminate itself
 */
static int nh_internal_fifo_fd[2] = { (-1), (-1) };

/**
 *   @brief stores the event mask. OR of XNETWORK_EVENT_DEVICE_*
 */
static uint32_t nh_subscribed_events = 0u;


/**
 *   @brief poll timeout value 
 *   The network helper thread polls the netlink socket fd for the kernel messages. 
 *   This variable defines the timeout value for this poll
 *   
 */
static int nh_poll_timeout;


/**
 *   @brief DNSEntries 
 *   The DNSEntries structure caches DNS Entries 
 *   
 */
static DNSEntries_t DNSEntries;


/**
 *   @brief nh_internal_queueLength 
 *   The nh_internal_queueLength lists the maximum size of the internal 
 *   event queue length   
 */
static uint8_t nh_internal_queueLength;

/**
 *   @brief s_NetEventInitialized 
 *   The s_NetEventInitialized is a flag which checks if the library is initalized or not. 
 *   All function of the Event mechanism can only be called after initalization has happened.
 */
static uint8_t s_NetEventInitialized;

char gResolvConfPathMacro = RESOLV_CONF_NONE;

/**
 *   @brief Linked list head for event and interfaces 
 */
static singleLinkedList *nh_event_head;
static singleLinkedList *nh_interfaces_head;


static void nh_dispatchMsg (nhInternalEvent * net_event);

static void *nh_kernel_device_listener_main (void *arg);
static int nh_createPipe (int pipe_fd[2]);

static void nh_event_copy_LnxLink_to_XNetIfMTUEvent (const struct nlmsghdr
		*msgheader,
		XNetIfMTUEvent *
		ifMtuEvent);

static int nh_event_copy_LnxRoute_to_XNetRouteEntryEx (const struct nlmsghdr
		*msgheader,
		XNetRouteEntryEx *
		routeEntry);

static int32_t nh_get_interfaces(void);

static void nh_event_update_address_list(const struct nlmsghdr *msgheader,
		void *dummy);

static void
nh_parse_interfaces (const struct nlmsghdr *msgheader, void *dummy);

static int8_t nh_event_parse_ifaddrmsg (const struct nlmsghdr *const p_h,
		XNetIPAddressEvent *
		const ipAddressEvent);

static void ComputeNSendDNSEvent(void);

static char
compareNUpdateDNS (DNSEntries_t const * LoDNSEntr, DNSEntries_t * UpDNSEntr);

static int32_t
nh_receive_kernel_event (nl_handle * nl_h, nhInternalEvent * netEvent);

static int8_t
nh_event_parse_rtmsgex (const struct nlmsghdr *const p_h,
		XNetRouteEntryEx * const routeEntry);

static int32_t nh_get_addresses(void);

static int nh_event_copy_LnxAddress_to_nhIpAddressEvent (const struct nlmsghdr *msgheader,
			XNetIPAddressEvent *netIPAddressEvent);

char nh_get_address_entry_from_interfaces_list(char type,void const *nh_addr,nh_address **address,nhIfInfo **ifInfo);

int nh_icmpv6_recv(int nh_icmpv6Socket);

char nh_get_proc_value(char const * proc_entry,uint32_t *value);

char nh_add_address_entry_to_interfaces_list(nh_address *address,nhIfInfo *ifInfo);

char nh_dispatch_addressMsg(uint32_t event,const nh_address *address,const nhIfInfo *ifInfo);

char nh_populate_address_from_rtrAdvt(nh_address **address,const struct in6_addr *nh_in6_addr,uint32_t ifIndex,nhIfInfo **ifInfo);

void nh_parse_ra_options(struct icmp6_hdr* nh_icmp6_hdr,ssize_t nh_icmp6_len,uint32_t ifIndex);

int nh_createICMPV6Socket(int *nh_icmpv6Socket);

static void destroy_interface_address_list(void);

char nh_find_interface_from_NA(struct in6_addr* nh_in6_addr,uint32_t *ifIndex);
#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
void
print_routeEntry (XNetRouteEntryEx * routeEntry);

void
print_IpAddressEvent (XNetIPAddressEvent * netIPAddressEvent);

void
print_DNSEntries (DNSEntries_t * DNSEntr);

void print_in6_address(const struct in6_addr *addr6);

void print_nh_address(nh_address *address);

void print_address_list(singleLinkedList *address_head);

void print_rtrAdvt(singleLinkedList *nh_prefix_head);

void print_nhIfInfo(nhIfInfo *ifInfo);

void print_Interface_address_list(void);

void print_ROUTER_ADVERT(void * nh_icmp6_hdr);

void print_NEIGHBOR_SOLICIT(void * nh_icmp6_hdr);

void print_NEIGHBOR_ADVERT(void * nh_icmp6_hdr);

void print_nd_opt_prefix_info(struct nd_opt_prefix_info *prefix_info);

void print_netEvent(XNetEvent *event);

void print_DNSEventEx(XNetDNSEventEx *dnsEventEx);

#endif

	static int8_t
nh_event_parse_rtmsgex (const struct nlmsghdr *const p_h,
		XNetRouteEntryEx * const routeEntry)
{
	int8_t l_ret = 0;
	int32_t l_len = 0;
	struct rtmsg *l_rtm = NULL;
	struct rtattr *l_rta = NULL;
	IPLIB_ENTER (TRACE, ("nh_event_parse_rtmsgex"));

	if ((p_h->nlmsg_type != (uint32_t) RTM_NEWROUTE) &&
			(p_h->nlmsg_type != (uint32_t) RTM_DELROUTE))
	{
		IPLIB_MESSAGE (("Bad message type.\n"));
		l_ret = -1;
		/*goto end;*/
		IPLIB_RETURN (TRACE, l_ret);
	}
	if (p_h->nlmsg_len < (sizeof (struct nlmsghdr) + sizeof (struct rtmsg)))
	{
		IPLIB_ERROR (("Message too short.\n"));
		l_ret = -1;
		/*goto end;*/
		IPLIB_RETURN (TRACE, l_ret);
	}
	l_rtm = (struct rtmsg*)NLMSG_DATA (p_h);
	if (l_rtm->rtm_table != (unsigned char) RT_TABLE_MAIN)
	{
		IPLIB_MESSAGE (("Unexpected table entry: %u. Ignore.\n",
					l_rtm->rtm_table));
		l_ret = -1;
		/*goto end;*/
		IPLIB_RETURN (TRACE, l_ret);
	}
	/* Ignore unsupported route type .
	   Following are ignored:
	   RTN_THROW,               Not in this table            
	   RTN_NAT,                 Translate this address       
	   RTN_XRESOLVE,            Use external resolver        

	 */
	if ((l_rtm->rtm_type != (uint32_t) RTN_UNICAST) &&
			(l_rtm->rtm_type != (uint32_t) RTN_LOCAL) &&
			(l_rtm->rtm_type != (uint32_t) RTN_BROADCAST) &&
			(l_rtm->rtm_type != (uint32_t) RTN_ANYCAST) &&
			(l_rtm->rtm_type != (uint32_t) RTN_MULTICAST) &&
			(l_rtm->rtm_type != (uint32_t) RTN_BLACKHOLE) &&
			(l_rtm->rtm_type != (uint32_t) RTN_UNREACHABLE) &&
			(l_rtm->rtm_type != (uint32_t) RTN_PROHIBIT))
	{
		IPLIB_MESSAGE (("Unsupported route type. Ignore.\n"));
		l_ret = -1;
		/*goto end;*/
		IPLIB_RETURN (TRACE, l_ret);
	}

	/*
	 * Now, the route is accepted.
	 * So, the following instruction is to translate
	 * the route came from the netlink socket to
	 * the route for the client.
	 */
	memset (routeEntry, 0, sizeof (*routeEntry));
	/* Get the type of the route */
	routeEntry->type =
		xnet_translate_type_from_netlink_to_nds ((uint32_t) l_rtm->rtm_type);
	/* Set the family of the route entry */
	routeEntry->destination.ss_family = l_rtm->rtm_family;
	switch (l_rtm->rtm_family)
	{
		case AF_INET:
			{
				/*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
				struct sockaddr_in *sin =
					(struct sockaddr_in *) &routeEntry->destination;
				/*lint -restore */
				/* First of all, initialize Destination family */
				sin->sin_family = l_rtm->rtm_family;
				if (l_rtm->rtm_dst_len != 32U)
				{
					/* Secondly, fill the netmask */
					/*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
					sin = (struct sockaddr_in *) &routeEntry->netmask;
					/*lint -restore */
					sin->sin_family = l_rtm->rtm_family;
					if (xnet_translate_prefix_to_netmask
							(l_rtm->rtm_dst_len, &routeEntry->netmask) < 0)
					{
						IPLIB_ERROR (("Can't parse the prefix length.\n"));
						l_ret = -1;
					}
					routeEntry->flags |= XNET_ROUTE_FLAG_NET;
					IPLIB_TRACE(("Destination address represents a Network\n"));
				}
				else
				{
					routeEntry->flags |= XNET_ROUTE_FLAG_HOST;
					IPLIB_TRACE(("Destination address represents a Host\n"));
				}
				break;
			}
		case AF_INET6:
			{
				/*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
				struct sockaddr_in6 *sin6 =
					(struct sockaddr_in6 *) &routeEntry->destination;
				/*lint -restore */
				/* First of all, initialize destination family */
				sin6->sin6_family = l_rtm->rtm_family;
				if (l_rtm->rtm_dst_len != 128U)
				{
					/* Secondly, fill the netmask */
					/*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
					sin6 = (struct sockaddr_in6 *) &routeEntry->netmask;
					/*lint -restore */
					sin6->sin6_family = l_rtm->rtm_family;
					if (xnet_translate_prefix_to_netmask
							(l_rtm->rtm_dst_len, &routeEntry->netmask) < 0)
					{
						IPLIB_ERROR (("Can't parse the prefix length.\n"));
						l_ret = -1;
					}
					routeEntry->flags |= XNET_ROUTE_FLAG_NET;
					IPLIB_TRACE(("Destination address represents a Network\n"));
				}
				else
				{
					routeEntry->flags |= XNET_ROUTE_FLAG_HOST;
					IPLIB_TRACE(("Destination address represents a Host\n"));
				}
				break;
			}
		default:
			{
				IPLIB_MESSAGE (("Unsupported route family. Ignore.\n"));
				l_ret = -1;
				/*goto end;*/
				IPLIB_RETURN (TRACE, l_ret);
			}
	}
	l_len = (int32_t)NLMSG_PAYLOAD (p_h, sizeof (struct rtmsg));
	for (l_rta = RTM_RTA (l_rtm);
			RTA_OK (l_rta, l_len); l_rta = RTA_NEXT (l_rta, l_len))
	{
		switch (l_rta->rta_type)
		{
			case RTA_DST:
				{
					switch (l_rtm->rtm_family)
					{
						case AF_INET:
							{
								/*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
								struct sockaddr_in *sin =
									(struct sockaddr_in *) &routeEntry->destination;
								/*lint -restore */
								sin->sin_family = l_rtm->rtm_family;
								memcpy (&(sin->sin_addr), RTA_DATA (l_rta),
										sizeof (sin->sin_addr));
								break;
							}
						case AF_INET6:
							{
								/*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
								struct sockaddr_in6 *sin6 =
									(struct sockaddr_in6 *) &routeEntry->destination;
#ifdef NH_FILTER_IPV6_MULTICAST_ROUTES
								char *str=NULL;
								char addr[INET6_ADDRSTRLEN];
#endif
								/*lint -restore */
								sin6->sin6_family = l_rtm->rtm_family;
								memcpy (&(sin6->sin6_addr), RTA_DATA (l_rta),
										sizeof (sin6->sin6_addr));
#ifdef NH_FILTER_IPV6_MULTICAST_ROUTES
								str=inet_ntop(sin6->sin6_family, &sin6->sin6_addr,addr, sizeof(addr));
								if(str && strncmp(NH_FILTER_ADDRESS,str,strlen(NH_FILTER_ADDRESS)) == 0)
								{
									/*comparing for unwanted multicast address*/
									IPLIB_MESSAGE((" Igonre  address %s\n",str));
									l_ret=-1;
									/*goto end;*/
									IPLIB_RETURN (TRACE, l_ret);
						                }
#endif
								break;
							}
						default:
							{
								break;/* MISRA happy */
							}
					}
					break;
				}
			case RTA_OIF:
				{
					if (if_indextoname (*(uint32_t *) RTA_DATA (l_rta),
								(char *) routeEntry->interface) == NULL)
					{
						KEEP_FIRST_ERRNO ();
						IPLIB_ERROR (("Can't find the interface name of this index (%u).\n", *(uint32_t *) RTA_DATA (l_rta)));
						l_ret = -1;
						memset (routeEntry->interface, 0,
								sizeof (routeEntry->interface));
						break;
					}
					/* For unknown reason, the errno = 124 after calling if_indextoname on SAM_BCM_..._DARWIN_OX */
					errno = 0;
					KEEP_FIRST_ERRNO ();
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
									(struct sockaddr_in *) &routeEntry->source;
								/*lint -restore */
								sin->sin_family = l_rtm->rtm_family;
								memcpy (&(sin->sin_addr),
										RTA_DATA (l_rta), sizeof (sin->sin_addr));
								IPLIB_MESSAGE (("AF_INET is the family for  RTA_PREFSRC\n"));
								break;
							}
						case AF_INET6:
							{
								/*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
								struct sockaddr_in6 *sin6 =
									(struct sockaddr_in6 *) &routeEntry->source;
								/*lint -restore */
								sin6->sin6_family = l_rtm->rtm_family;
								memcpy (&(sin6->sin6_addr),
										RTA_DATA (l_rta), sizeof (sin6->sin6_addr));
								IPLIB_MESSAGE (("AF_INET6 is the family for  RTA_PREFSRC\n"));
								break;
							}
						default:
							{
								break;/* MISRA happy */
							}
					}
					IPLIB_MESSAGE (("XNET_ROUTE_FLAG_SOURCE is set\n"));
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
									(struct sockaddr_in *) &routeEntry->gateway;
								/*lint -restore */
								sin->sin_family = l_rtm->rtm_family;
								memcpy (&(sin->sin_addr),
										RTA_DATA (l_rta), sizeof (sin->sin_addr));
								break;
							}
						case AF_INET6:
							{
								/*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
								struct sockaddr_in6 *sin6 =
									(struct sockaddr_in6 *) &routeEntry->gateway;
								/*lint -restore */
								sin6->sin6_family = l_rtm->rtm_family;
								memcpy (&(sin6->sin6_addr),
										RTA_DATA (l_rta), sizeof (sin6->sin6_addr));
								break;
							}
						default:
							{
								break;/* MISRA happy */
							}
					}
					routeEntry->flags |= XNET_ROUTE_FLAG_GATEWAY;
					break;
				}
#if 0				/* SMA REMOVE FROM ICD Issue2 */
			case RTA_PRIORITY:
				{
					routeEntry->Metric = *(uint32_t *) RTA_DATA (l_rta);
					routeEntry->flags |= XNET_ROUTE_FLAG_METRIC;
					break;
				}
#endif /* SMA REMOVE FROM ICD Issue2 */
			case RTA_METRICS:
				{
					struct rtattr *l_subrta = RTA_DATA (l_rta);
					int32_t l_rta_len = RTA_PAYLOAD (l_rta);
					for (l_subrta = RTA_DATA (l_rta);
							l_rta_len > (int32_t) sizeof (struct rtattr);
							l_subrta = RTA_NEXT (l_subrta, l_rta_len))
					{
						switch (l_subrta->rta_type)
						{
							case RTAX_MTU:
								{
									/* Get the MTU of the route */
									routeEntry->MTU = *(uint32_t *) RTA_DATA (l_subrta);
									routeEntry->flags |= XNET_ROUTE_FLAG_MTU;
									break;
								}
							case RTAX_RTT:
								{
									/* Get the Initial Round-Trip Time of the route */
									routeEntry->initialRTT =
										*(uint32_t *) RTA_DATA (l_subrta);
									routeEntry->flags |= XNET_ROUTE_FLAG_IRTT;
									break;
								}
							default:
								{
									break;/* MISRA happy */
								}
						}
					}
					break;
				}
			default:
				{
					break;/* MISRA happy */
				}
		}
	}
/*end:*/
	IPLIB_RETURN (TRACE, l_ret);
}


#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
	void
printSockAddr_st (const struct sockaddr_storage * const sock_st)
{
	char in_addr[INET_ADDRSTRLEN];
	char in_addr6[INET6_ADDRSTRLEN];
	struct sockaddr_in *sock_in;
	struct sockaddr_in6 *sock6_in;

	sock_in = (struct sockaddr_in *) sock_st;

	switch (sock_in->sin_family)
	{
		case AF_INET:
			printf (" Family:AF_INET");
			if (inet_ntop
					(AF_INET, (const void *) &(sock_in->sin_addr), in_addr,
					 INET_ADDRSTRLEN))
			{
				printf (" Address:%s", in_addr);
			}
			else
			{
				printf ("\nInvalid address");
			}
			printf (" port:%hu", sock_in->sin_port);
			break;
		case AF_INET6:
			printf (" family:AF_INET6");
			sock6_in = (struct sockaddr_in6 *) sock_st;
			if (inet_ntop
					(AF_INET6, (const void *) &(sock6_in->sin6_addr), in_addr6,
					 INET6_ADDRSTRLEN))
			{
				printf (" address:%s", in_addr6);
			}
			else
			{
				printf ("  Invalid address");
			}
			printf ("  port:%u", ntohl (sock6_in->sin6_port));
			break;
		default:
			printf ("  Invalid family:%d", sock_in->sin_family);
	}
}

	void
print_routeEntry (XNetRouteEntryEx * routeEntry)
{
	printf ("\nDestination:");
	printSockAddr_st (&routeEntry->destination);
	printf ("\nNetmask:");
	printSockAddr_st (&routeEntry->netmask);
	printf ("\nGateway");
	printSockAddr_st (&routeEntry->gateway);
	printf ("\nSource");
	printSockAddr_st (&routeEntry->source);
	printf ("\nInterface:%s\n", routeEntry->interface);
}
#endif

static	int
nh_event_copy_LnxRoute_to_XNetRouteEntryEx (const struct nlmsghdr *msgheader,
		XNetRouteEntryEx * routeEntry)
{
	int res = -1;
	IPLIB_ENTER (INFO, ("nh_event_copy_LnxRoute_to_XNetRouteEntryEx"));

	if (nh_event_parse_rtmsgex (msgheader, routeEntry) < 0)
	{
		IPLIB_MESSAGE (("Netlink message ignored.\n"));
		/* If problem, don't count this route */
		memset (routeEntry, 0, sizeof (XNetRouteEntryEx));
		/*goto E_EXIT;*/
		IPLIB_RETURN (INFO, res);
	}
	else
	{
		IPLIB_MESSAGE (("route added.\n"));
		IPLIB_MESSAGE (("family: %u:\n", routeEntry->destination.ss_family));
#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
		switch (routeEntry->destination.ss_family)
		{
			case AF_INET:
				printf ("AF_INET");
				break;
			case AF_INET6:
				printf ("AF_INET6");
				break;
			default:
				printf ("Invalid type");
		}

		print_routeEntry (routeEntry);
#endif
	}
	res = 0;
/*E_EXIT:*/
	IPLIB_RETURN (INFO, res);
}

static	int8_t
nh_event_parse_ifaddrmsg (const struct nlmsghdr *const p_h,
		XNetIPAddressEvent * const ipAddressEvent)
{
	int8_t l_ret = 0;
	int32_t l_len = 0;
	struct ifaddrmsg *l_ifa = NULL;
	struct rtattr *l_rta = NULL;
	void *l_p_address = NULL;
	void *l_p_destination = NULL;
	size_t l_size = 0U;
	XNetIpAddress *ifIpAddress = &ipAddressEvent->ipAddress;
	XNetIfName *ifName = &(ipAddressEvent->ifName);

	IPLIB_ENTER (TRACE, ("nh_event_parse_ifaddrmsg"));

	if ((p_h->nlmsg_type != (uint16_t) RTM_NEWADDR) &&
			(p_h->nlmsg_type != (uint16_t) RTM_DELADDR))
	{
		IPLIB_MESSAGE (("Bad message type.%d:\n",p_h->nlmsg_type));
		l_ret = -1;
		/*goto end;*/
		IPLIB_RETURN (TRACE, l_ret);
	}
	if (p_h->nlmsg_len < (sizeof (struct nlmsghdr) + sizeof (struct ifaddrmsg)))
	{
		IPLIB_INFO (("Message too short.\n"));
		l_ret = -1;
		/*goto end;*/
		IPLIB_RETURN (TRACE, l_ret);
	}
	l_ifa = NLMSG_DATA (p_h);
	/*
	 * Filter non valid address
	 * till we haven't flags
	 * in XnetIfAddress structure
	 */
	memset (ifIpAddress, 0, sizeof (*ifIpAddress));

	ifIpAddress->prefixLength = l_ifa->ifa_prefixlen;
	ifIpAddress->state =
		xnet_translate_LNX2NDS_addrState ((uint32_t) l_ifa->ifa_flags);

	if ((l_ifa->ifa_family == (sa_family_t) AF_INET) &&	/* No state in IPv4 address */
			(ifIpAddress->state != XNET_IP_ADDRESS_STATE_NORMAL))	/* except for state != normal */
	{
		ifIpAddress->flags |= XNET_IP_ADDRESS_FLAG_STATE;
	}
	else if(l_ifa->ifa_family == (sa_family_t) AF_INET6)
	{
		ifIpAddress->flags |= XNET_IP_ADDRESS_FLAG_STATE;
	}
	else
	{
		/*MISRA HAPPY*/
	}	

	switch (l_ifa->ifa_family)
	{
		case AF_INET:
			{
				IPLIB_MESSAGE (("IPv4 address.\n"));
				/* Prepare the next step */
				/*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
				l_p_address =
					(void *) &((struct sockaddr_in *) &ifIpAddress->address)->sin_addr;
				l_p_destination =
					(void *) &((struct sockaddr_in *) &ifIpAddress->associatedAddress.
							destination)->sin_addr;
				/*lint -restore */
				l_size = sizeof (struct in_addr);
				break;
			}
		case AF_INET6:
			{
				IPLIB_MESSAGE (("IPv6 address.\n"));
				/* Prepare the next step */
				/*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
				l_p_address =
					(void *) &((struct sockaddr_in6 *) &ifIpAddress->address)->
					sin6_addr;
				l_p_destination =
					(void *) &((struct sockaddr_in6 *) &ifIpAddress->associatedAddress.
							destination)->sin6_addr;
				/*lint -restore */
				l_size = sizeof (struct in6_addr);
				break;
			}
		default:
			{
				IPLIB_MESSAGE (("Unsupported address family. Ignore it.\n"));
				l_ret = -1;
				/*goto end;*/
				IPLIB_RETURN (TRACE, l_ret);
			}
	}

	if(if_indextoname(l_ifa->ifa_index,(char*)ifName) == NULL)
	{

		/* This can happen if Interface delete event is received before the address delete event is received. We simulate the
		IP address delete event if any addresses are present on the interface when interface delete event is received. */
		IPLIB_INFO(("Could not get the Interface name for the index:%d\n",l_ifa->ifa_index));
                IPLIB_INFO(("This can happen if Interface delete event is received before address delete event.Ignore this Address Event\n"));
		l_ret = -1;
		/*goto end;*/
		IPLIB_RETURN (TRACE, l_ret);
	}

	l_len = NLMSG_PAYLOAD (p_h, sizeof (struct ifaddrmsg));
	for (l_rta = IFA_RTA (l_ifa);
			RTA_OK (l_rta, l_len); l_rta = RTA_NEXT (l_rta, l_len))
	{
		switch (l_rta->rta_type)
		{
			case IFA_LOCAL:
				{
					IPLIB_MESSAGE (("IFA_LOCAL with ifIpAddress->address.ss_family = %i.\n", ifIpAddress->address.ss_family));
					if (ifIpAddress->address.ss_family != 0U)
					{
						/*
						 * If the IFA_ADDRESS data are the same as IFA_LOCAL one,
						 * Delete them, else move IFA_ADDRESS in destination. 
						 */
						if (memcmp (RTA_DATA (l_rta), l_p_address, l_size) != 0)
						{
							IPLIB_MESSAGE (("IFA_LOCAL is different from address.\n"));
							IPLIB_MESSAGE (("So, copy IFA_ADDRESS in destination and IFA_LOCAL to address.\n"));
							memcpy (&ifIpAddress->associatedAddress.destination,
									&ifIpAddress->address,
									sizeof (ifIpAddress->address));
							ifIpAddress->flags |= XNET_IP_ADDRESS_FLAG_DESTINATION;
						}
						else
						{
							IPLIB_MESSAGE (("IFA_LOCAL is equal to address.\n"));
							IPLIB_MESSAGE (("So, remove the broadcast because it will come later.\n"));
							memset (&ifIpAddress->associatedAddress.broadcast, 0,
									sizeof (ifIpAddress->associatedAddress.
										broadcast));
							ifIpAddress->flags &=
								~(uint32_t) XNET_IP_ADDRESS_FLAG_BROADCAST;
						}
					}
					xnet_copy_rta_to_sockaddr ((sa_family_t) l_ifa->ifa_family,
							l_rta, &ifIpAddress->address);
					break;
				}
			case IFA_BROADCAST:
				{
					/*
					 * No Broadcast address on IPv6.
					 */
					IPLIB_MESSAGE (("IFA_BROADCAST.\n"));
					if (l_ifa->ifa_family != (sa_family_t) AF_INET6)
					{
						xnet_copy_rta_to_sockaddr ((sa_family_t) l_ifa->ifa_family,
								l_rta,
								&ifIpAddress->associatedAddress.
								broadcast);
						ifIpAddress->flags |= XNET_IP_ADDRESS_FLAG_BROADCAST;
					}
#if IPLIB_LOG_LEVEL >= IPLIB_INFO_LOG_LEVEL
					else
						IPLIB_INFO (("Got an IPv6 broadcast address?!? Ignore it.\n"));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_INFO_LOG_LEVEL */
					break;
				}
			case IFA_ADDRESS:
				{
					IPLIB_MESSAGE (("IFA_ADDRESS.\n"));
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
						IPLIB_MESSAGE (("IFA_ADDRESS maybe contains the address.\n"));
						xnet_copy_rta_to_sockaddr ((sa_family_t) l_ifa->ifa_family,
								l_rta, &ifIpAddress->address);
					}
					else
						if (copy_if_AddrFamilyNotZero
								(ifIpAddress, RTA_DATA (l_rta), l_p_destination, l_size))
						{
							IPLIB_MESSAGE (("IFA_ADDRESS contains the destination address.\n"));
							xnet_copy_rta_to_sockaddr ((sa_family_t) l_ifa->ifa_family,
									l_rta,
									&ifIpAddress->associatedAddress.
									destination);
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
					struct ifa_cacheinfo *l_lifetimes = RTA_DATA (l_rta);
					/* Get the preferred and valid lifetime */
					IPLIB_MESSAGE (("IFA_CACHEINFO.\n"));
					ifIpAddress->lifetimes.preferred = l_lifetimes->ifa_prefered;
					ifIpAddress->lifetimes.valid = l_lifetimes->ifa_valid;
					ifIpAddress->flags |= XNET_IP_ADDRESS_FLAG_LIFETIMES;
					break;
				}
			case IFA_LABEL:
				{
					if (memcpy (ifName, RTA_DATA (l_rta), sizeof (XNetIfName)) != ifName)
					{
						IPLIB_ERROR (("Could not copy the interface address"));
					}
					IPLIB_MESSAGE (("IFA_LABEL:%s\n", ifName));
					break;
				}
			default:
				{
					break;/* MISRA happy */
				}
		}
	}
/*end:*/
	IPLIB_RETURN (TRACE, l_ret);
}

#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
	void
print_IpAddressEvent (XNetIPAddressEvent * netIPAddressEvent)
{
	if (!netIPAddressEvent)
	{
		printf ("\nNULL Pointer passed");
		return;
	}

	printf ("\nAddress:");
	printSockAddr_st (&netIPAddressEvent->ipAddress.address);

	if(netIPAddressEvent->ipAddress.flags & XNET_IP_ADDRESS_FLAG_DESTINATION )
	{
		printf ("\nDestination:");
		printSockAddr_st (&netIPAddressEvent->ipAddress.associatedAddress.destination);
	}
	if(netIPAddressEvent->ipAddress.flags & XNET_IP_ADDRESS_FLAG_BROADCAST)	
	{
		printf ("\nBroadcast:");
		printSockAddr_st (&netIPAddressEvent->ipAddress.associatedAddress.broadcast);
	}

	printf ("\nprefixLength:%d", netIPAddressEvent->ipAddress.prefixLength);

	if(netIPAddressEvent->ipAddress.flags & XNET_IP_ADDRESS_FLAG_STATE )
	{
		printf("\nState:");
		if( netIPAddressEvent->ipAddress.state  == XNET_IP_ADDRESS_STATE_TENTATIVE  ) 
		{
			printf("XNET_IP_ADDRESS_STATE_TENTATIVE");
		}

		if( netIPAddressEvent->ipAddress.state == XNET_IP_ADDRESS_STATE_DEPRECATED ) 
		{
			printf("XNET_IP_ADDRESS_STATE_DEPRECATED");
		}

		if( netIPAddressEvent->ipAddress.state == XNET_IP_ADDRESS_STATE_DUPLICATED) 
		{
			printf("XNET_IP_ADDRESS_STATE_DUPLICATED");
		}

		if( netIPAddressEvent->ipAddress.state == XNET_IP_ADDRESS_STATE_NORMAL) 
		{
			printf("XNET_IP_ADDRESS_STATE_NORMAL");
		}
	}

	if(netIPAddressEvent->ipAddress.flags & XNET_IP_ADDRESS_FLAG_LIFETIMES)
	{
		printf ("\nPreferred lifetime in seconds:%d",
				netIPAddressEvent->ipAddress.lifetimes.preferred);
		printf ("\nValid lifetime in seconds:%d",
				netIPAddressEvent->ipAddress.lifetimes.valid);
	}

	printf("\nstate:0x%x",netIPAddressEvent->ipAddress.state);
	printf("\nflags:0x%x",netIPAddressEvent->ipAddress.flags);
	printf ("\nInterface:%s\n", &netIPAddressEvent->ifName);
}
#endif

static int
nh_event_copy_LnxAddress_to_nhIpAddressEvent (const struct nlmsghdr
		*msgheader,
		XNetIPAddressEvent *
		netIPAddressEvent)
{
	int res = -1;
	IPLIB_ENTER (INFO, ("nh_event_copy_LnxAddress_to_nhIpAddressEvent"));

	if (nh_event_parse_ifaddrmsg (msgheader, netIPAddressEvent) < 0)
	{
		IPLIB_MESSAGE (("Netlink message ignored.\n"));
		/* If problem, don't count this address */
		memset (netIPAddressEvent, 0, sizeof (XNetIPAddressEvent));
		/*goto E_EXIT;*/
		IPLIB_RETURN (INFO, res);
	}
	else
	{
		IPLIB_MESSAGE (("address is converted to XNetIpAddressEvent.\n"));
		IPLIB_MESSAGE (("family: %u.\n",
					netIPAddressEvent->ipAddress.address.ss_family));
#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
		print_IpAddressEvent (netIPAddressEvent);
#endif
	}
	res = 0;
/*E_EXIT:*/
	IPLIB_RETURN (INFO, res);
}


static void  nh_event_update_address_list(const struct nlmsghdr *msgheader,
		void *dummy)
{
	int res = -1;
	nhIfInfo *ifInfo;
	nh_address *address;
	int no_of_interfaces,counter,lock_res=-1;
	XNetIPAddressEvent *netIPAddressEvent = NULL;
	int inside_loop = 0;
 
	IPLIB_ENTER (MESSAGE, ("nh_event_update_address_list"));
	RESET_ERRNO ();

	netIPAddressEvent = IPLIB_MALLOC(sizeof(XNetIPAddressEvent));
	do {
		if(netIPAddressEvent == NULL)
		{
			IPLIB_ERROR(("Could not allocate memory for IPAddressEvent\n"));
			return;
		}

		if (nh_event_parse_ifaddrmsg (msgheader, netIPAddressEvent) < 0)
		{
			IPLIB_MESSAGE (("Netlink message ignored.\n"));
			/* If problem, free this address */
			/*goto end;*/
			break;
		}
		else
		{
			IPLIB_MESSAGE (("address is converted to XNetIpAddressEvent.\n"));
			IPLIB_MESSAGE (("family: %u.\n",
						netIPAddressEvent->ipAddress.address.ss_family));

			lock_res = pthread_mutex_lock (&nh_iface_mutex);
			if (lock_res < 0)
			{
				IPLIB_ERROR (("Could not lock mutex.lock_res=%d ", lock_res));
				res = -1;
				/*goto end;*/
				break;
			}

			/*Select the right interface from the interface list and update the address structure*/

			GET_LIST_SIZE (nh_interfaces_head, no_of_interfaces);

			IPLIB_INFO (("No of interfaces availble :%d\n",
						no_of_interfaces));
			for (counter = 1; counter <= no_of_interfaces; counter++)
			{
				GET_ELEMENT_FROM_LIST_BY_INDEX (counter,nh_interfaces_head,ifInfo, nhIfInfo);
				IPLIB_MESSAGE (("Interface Retrieved from the interface list:%s for counter:%d and mtu:%d\n", ifInfo->ifName, counter, ifInfo->mtu));
				if(!memcmp(&ifInfo->ifName,&netIPAddressEvent->ifName,strlen((char*)&netIPAddressEvent->ifName)))
				{
					address = (nh_address*)IPLIB_MALLOC(sizeof(nh_address));
					if(address == NULL)
					{
						IPLIB_ERROR(("Could not allocate memory for address \n"));
						/*goto end;*/
						inside_loop++;
						break;
					}
					memset(address,0,sizeof(nh_address));
					memcpy(&address->address,&netIPAddressEvent->ipAddress.address,sizeof(struct sockaddr_storage));
					address->prefix_length = netIPAddressEvent->ipAddress.prefixLength;
					address->preferred_lifetime =	netIPAddressEvent->ipAddress.lifetimes.preferred;
					address->valid_lifetime = netIPAddressEvent->ipAddress.lifetimes.valid;
					address->flags = netIPAddressEvent->ipAddress.flags; 
					address->state = XNET_IP_ADDRESS_STATE_NORMAL; 
					address->type = NH_ADDR_TYPE_UNSPECIFIED;

	#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
					printf("Interface %s has the address ",ifInfo->ifName);
					printSockAddr_st(&address->address);	
					printf("\n");	
	#endif

					ADD_ELEMENT_TO_LIST(address,ifInfo->nh_address_head,res);
					if (res < 0)
					{
						IPLIB_ERROR (("Could not add elements to the address list\n"));
						IPLIB_FREE(address);
						break;
					}
					res = 0;
					break;
				}
			}
			if(inside_loop) { break; }
			if(res == 0)	
			{
				IPLIB_MESSAGE (("IP Address Added to the Cached list"));
	#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
				print_IpAddressEvent (netIPAddressEvent);
	#endif
			}
			else
			{
				IPLIB_ERROR(("Could nt find a suitable interface to add the address\n"));
	#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
				printf("The interface name:%s does not match for the address",&netIPAddressEvent->ifName);	
	#endif

			}
		}
	} while(0);
/*E_EXIT:*/
	if(lock_res == 0) {
		pthread_mutex_unlock(&nh_iface_mutex);
	}
	if(netIPAddressEvent) {
		IPLIB_FREE(netIPAddressEvent);
	}
	IPLIB_VOID_RETURN (TRACE);
}

static	void
nh_parse_interfaces (const struct nlmsghdr *msgheader, void *dummy)
{
	struct ifinfomsg *l_ifi = NLMSG_DATA (msgheader);
	int l_len = (int) (msgheader->nlmsg_len);
	struct rtattr *l_rta;
	XNetIfName ifName;
	nhIfInfo *ifInfo;
	uint32_t mtu = 0;
	int32_t res;

	IPLIB_ENTER (TRACE, ("nh_parse_interfaces"));

	memset (ifName, 0, sizeof (XNetIfName));

	l_len -= NLMSG_LENGTH (sizeof (*l_ifi));
	if (l_len < 0)
	{
		IPLIB_ERROR (("ERROR processing message: Bytes of information = %d.\n",
					l_len));
		/*goto E_EXIT;*/
		IPLIB_VOID_RETURN (TRACE);
	}

	for (l_rta = IFLA_RTA (l_ifi);
			RTA_OK (l_rta, l_len); l_rta = RTA_NEXT (l_rta, l_len))
	{
		if (l_rta->rta_type == (uint8_t) IFLA_IFNAME)
		{
			memcpy (ifName, (char *) RTA_DATA (l_rta), sizeof (XNetIfName));
	                ifName[IF_NAMESIZE-1] = '\0';  
			IPLIB_INFO (("Interface %d : %s\n", l_ifi->ifi_index,
						(char *) ifName));
			if (mtu != 0) {
				break;
			}
		}
		if (l_rta->rta_type == (uint8_t) IFLA_MTU)
		{
			mtu = *(uint32_t *) RTA_DATA (l_rta);
			IPLIB_INFO (("Interface %d : mtu %d\n", l_ifi->ifi_index, mtu));
			if (strlen (ifName) > 0) {
				break;
			}
		}
	}

	if ((mtu != 0) && (strlen (ifName) > 0))
	{
		/*Store details of interface to check for MTU changes later */
		ifInfo = (nhIfInfo *) IPLIB_MALLOC (sizeof (nhIfInfo));
		if (ifInfo == NULL)
		{
			IPLIB_ERROR (("Can't allocate the IfInfo message.\n"));
			errno = ENOMEM;
			/*goto E_EXIT;*/
			IPLIB_VOID_RETURN (TRACE);
		}

		memset((void*)ifInfo,0,sizeof(nhIfInfo));

		memcpy (ifInfo->ifName, ifName, sizeof (ifName));
		ifInfo->mtu = mtu;
		ifInfo->ifIndex = l_ifi->ifi_index;
		ADD_ELEMENT_TO_LIST (ifInfo, nh_interfaces_head, res);
		if (res < 0)
		{
			IPLIB_ERROR (("Could not add elements to the interface list"));
			IPLIB_FREE (ifInfo);
			/*goto E_EXIT;*/
			IPLIB_VOID_RETURN (TRACE);
		}
		IPLIB_INFO (("Interface added to the list index:%d name:%s : mtu %d\n",
					ifInfo->ifIndex, ifInfo->ifName, ifInfo->mtu));
	}

/*E_EXIT:*/
	IPLIB_VOID_RETURN (TRACE);
}

/****************************************************************************/
/**
 *   @brief writes an network event into the event queue
 *   
 *   @param[in] network_event - network event to be written to the event queue
 *   
 *   @return void
 *   
 **/
static	void
nh_dispatchMsg (nhInternalEvent * net_event)
{
	int lock_res = -1;
	int res = -1;
	int sendEvent = 0;
	char no_net_events;

	IPLIB_ENTER (INFO, ("nh_dispatchMsg"));
	
	do {
		/* since checking event mask is a critical section (we do not want nh_subscribed_events
		   to change checking if a specific message should be send to the client)   we do lock and unlock */
		lock_res = pthread_mutex_lock (&nh_mutex);
		if (lock_res != 0)
		{
			IPLIB_ERROR (("Could not lock mutex.lock_res=%d \n", lock_res));
			IPLIB_FREE(net_event);		 
			/*goto E_EXIT;*/
			break;
		}

		/* check if the network event is in the client event mask */
		if ((nh_subscribed_events & net_event->event) != 0) {
			sendEvent = 1;
		}

		pthread_mutex_unlock (&nh_mutex);

		/* write network internal event into client queue */
		IPLIB_INFO (("sendEvent = %d\n", sendEvent));

		lock_res = -1;
		if (sendEvent)
		{
			lock_res = pthread_mutex_lock (&nh_mutex);
			if (lock_res != 0)
			{
				IPLIB_ERROR (("Could not lock mutex.lock_res=%d \n",lock_res));
				IPLIB_FREE(net_event);		 
				/*goto E_EXIT;*/
				break;
			}

			GET_LIST_SIZE (nh_event_head, no_net_events);
			IPLIB_INFO (("the list size of net_event is:%d\n", no_net_events));
			if (no_net_events >= nh_internal_queueLength)
			{
				errno = -EOVERFLOW;
				IPLIB_ERROR (("The number of internal net messages in the queue is greater then or equal to queue size specified :%d\n", nh_internal_queueLength));

				/*Release the net event Structure.This event will be lost because the queue is full */
				IPLIB_FREE (net_event);
				/*goto E_EXIT;*/
				break;
			}
			ADD_ELEMENT_TO_LIST (net_event, nh_event_head, res);
			if (res != 0)
			{
				IPLIB_ERROR (("Could add the internal net event to the list\n"));
				IPLIB_FREE (net_event);
				/*goto E_EXIT;*/
				break;
			}

			IPLIB_INFO (("Added the element to the element queue for event:%d\n",
						net_event->event));
			pthread_mutex_unlock (&nh_mutex);
			lock_res = -1;
			IPLIB_INFO (("writing to the write fd : %d and data:%s\n",
						nh_client_pipe_fd[WRITE_FD], EVENT_NOTIFY_STR));
			res = write (nh_client_pipe_fd[WRITE_FD], EVENT_NOTIFY_STR,
					strlen (EVENT_NOTIFY_STR));
			if (res != strlen (EVENT_NOTIFY_STR))
			{
				IPLIB_ERROR (("Write to the client pipe failed\n"));
				/*Remove the first element from the list as the fifo is LIFO*/
				REMOVE_ELEMENT_FROM_LIST_BY_INDEX (1, nh_event_head);
				IPLIB_FREE (net_event);
				/*goto E_EXIT;*/
				break;
			}

		}
		else
		{
			IPLIB_INFO (("Not Subscribed to the Event:%d\n", net_event->event));
			IPLIB_FREE(net_event);		 
		}
	} while(0);
/*E_EXIT:*/
	if (lock_res == 0) {
		pthread_mutex_unlock (&nh_mutex);
	}
	IPLIB_VOID_RETURN (INFO);
}

#ifdef _NETWORK_HELPER_DEBUG

void print_nh_address(nh_address *address)
{
	printf("address: ");
	printSockAddr_st(&address->address);
	printf("\nprefix_length:%d\n",address->prefix_length);
	printf("preferred_lifetime:%d\n",address->preferred_lifetime);
	printf("valid_lifetime:%d\n",address->valid_lifetime);
	printf("flags:%d\n", address->flags);
	/*State can either be tentative,duplicated ,normal or deprecated*/
	printf("state:0x%x\n", address->state);
	printf("type:%d\n",address->type);
}

void print_address_list(singleLinkedList *address_head)
{
	int counter=0;
	singleLinkedList *element;

	element = address_head; 
	if(!element)
		printf("The Cached Address list is empty\n");

	printf("Printing all Address Cached\n");
	printf("--------------------------------------------------\n");
	while(element)
	{
		printf(":%d\n",++counter);
		print_nh_address((nh_address*)element->data);
		printf("--------------------------------------------------\n");
		element = element->next;	
	}
}

void print_rtrAdvt(singleLinkedList *nh_prefix_head)
{
    singleLinkedList *l_element = nh_prefix_head;
    nhRtrAdvt *l_prefix = NULL;

    IPLIB_ENTER (TRACE, ("print_rtrAdvt"));

    uint32_t l_i = 0U;
    while (NULL != l_element)
    {
        l_prefix = (nhRtrAdvt *)l_element->data;
        IPLIB_MESSAGE(("Prefix #%u:", l_i++));
        print_in6_address(&l_prefix->prefix);
		printf("\n");
        IPLIB_MESSAGE(("prefix_length:%d\n",l_prefix->prefix_length));
        IPLIB_MESSAGE(("preferred_lifetime:%d\n",l_prefix->preferred_lifetime));
        IPLIB_MESSAGE(("valid_lifetime:%d\n",l_prefix->valid_lifetime));
        l_element = l_element->next;
    }

	IPLIB_VOID_RETURN (TRACE);
}


void print_nhIfInfo(nhIfInfo *ifInfo)
{
	printf("Interface name:%s\n",ifInfo->ifName);
	printf("mtu:%u\n",ifInfo->mtu);

	if(ifInfo->nh_prefix_head)
	{
		printf("Router Advt Structure:\n");
		print_rtrAdvt(ifInfo->nh_prefix_head);
	}
	else
		printf("No Router Advertisement Available\n");
	if(ifInfo->nh_address_head)
		print_address_list(ifInfo->nh_address_head);
	else
		printf("No address present on the interface\n");
}

void print_Interface_address_list(void)
{

	int no_of_interfaces,counter;
	nhIfInfo *ifInfo = NULL;

	printf("Printing all Interfaces Cached\n");
	GET_LIST_SIZE (nh_interfaces_head, no_of_interfaces);

	printf("===================================================\n");
	printf("No of interfaces availble :%d\n", no_of_interfaces);
	for (counter = 1; counter <= no_of_interfaces; counter++)
	{
		printf("\nInterface :%d\n",counter);
		GET_ELEMENT_FROM_LIST_BY_INDEX (counter, nh_interfaces_head, ifInfo, nhIfInfo);
		print_nhIfInfo(ifInfo);
	}
	printf("===================================================\n");

}


#endif

	static int32_t
nh_get_interfaces (void)
{

	struct sockaddr_nl l_dst;
	nl_handle nl_h;
	struct xnet_nlmsg *l_req = NULL;
	int l_args;
	int32_t l_ret = 0;

	IPLIB_ENTER (MESSAGE, ("nh_get_interfaces"));
	RESET_ERRNO ();
	do {
		memset (&nl_h, 0, sizeof (nl_h));
		nl_h.fd = -1;			/* This structure is completely initialized by IPHelperMsgSocketOpen */

		/* For unknown reason, the errno = 124 after calling if_nametoindex on SAM_BCM_..._DARWIN_OX */
		RESTORE_ERRNO_UNCOND ();

		/*
		 *  Open a netlink socket
		 *  XXX: Maybe the groups should be null
		 */
		if (IPHelperMsgSocketOpen (&nl_h, (uint32_t) RTMGRP_IPV4_ROUTE) < 0)
		{
			IPLIB_ERROR (("Unexpected error from IPHelperMsgSocketOpen.\n"));
			l_ret = -1;
			/*goto end;*/
			break;
		}


		/* Allocate the netlink message */
		l_req = (struct xnet_nlmsg *) IPLIB_MALLOC (sizeof (*l_req));
		if (l_req == NULL)
		{
			IPLIB_ERROR (("Can't allocate the netlink message.\n"));
			errno = ENOMEM;
			l_ret = -1;
			/*goto end;*/
			break;
		}

		memset (l_req, 0, sizeof (*l_req));
		l_req->hdr.nlmsg_len = sizeof (*l_req);
		l_req->hdr.nlmsg_type = (uint16_t) RTM_GETLINK;
		l_req->hdr.nlmsg_flags = (uint16_t)
			((uint16_t) NLM_F_ROOT | (uint16_t) NLM_F_DUMP | (uint16_t) NLM_F_REQUEST);
		l_req->hdr.nlmsg_pid = 0U;
		l_req->hdr.nlmsg_seq = (nl_h.seq = ++s_IPHelperSeqNumber);
		l_req->msg_u.gen.rtgen_family = (uint8_t) AF_PACKET;

		/* Now, send the whole message */
		memset (&l_dst, 0, sizeof (l_dst));
		l_dst.nl_family = (sa_family_t) AF_NETLINK;

		if (IPHelperMsgSocketSendMessage (&nl_h, &l_dst, &l_req->hdr) <
				(ssize_t) l_req->hdr.nlmsg_len)
		{
			IPLIB_ERROR (("Can't get mtu.\n"));
			l_ret = -1;
			/*goto end;*/
			break;
		}

		if (xnet_receive_kernel_msg
				(&nl_h, nh_parse_interfaces, &l_args, (uint16_t) NLMSG_DONE) == -1)
		{
			IPLIB_ERROR (("Error when getting interfaces"));
			l_ret = -1;
		}
	#ifdef _NETWORK_HELPER_DEBUG
		print_Interface_address_list();
	#endif
	} while(0);
/*end:*/
	KEEP_FIRST_ERRNO ();
	/* Free the allocated netlink message */
	if (l_req != NULL)
	{
		IPLIB_FREE (l_req);
	}

	/* Close the netlnik socket */
	IPHelperMsgSocketClose (&nl_h);

	IPLIB_RETURN (INFO, l_ret);
}


static int32_t nh_get_addresses(void)
{
	int32_t         l_ret = 0;
	uint32_t        l_groups = (uint32_t)RTMGRP_IPV4_ROUTE | (uint32_t)RTMGRP_IPV6_ROUTE;
	nl_handle nl_h;
	struct sockaddr_nl l_dst;
	struct xnet_nlmsg *l_request = NULL;
	int l_args;

	IPLIB_ENTER(INFO, ("nh_get_addresses"));

	RESET_ERRNO();
	do {
		memset(&nl_h, 0, sizeof(nl_h));
		nl_h.fd = -1; /* This structure is completely initialized by IPHelperMsgSocketOpen */

		/* For unknown reason, the errno = 124 after calling if_nametoindex on SAM_BCM_..._DARWIN_OX */
		RESTORE_ERRNO_UNCOND();

		if (IPHelperMsgSocketOpen(&nl_h, l_groups) < 0)
		{
			IPLIB_ERROR(("Unexpected error from IPHelperMsgSocketOpen.\n"));
			/* errno = -1; / * Don't change errno  * / */
			l_ret = -1;
			/*goto end;*/
			break;
		}

		memset(&l_dst, 0, sizeof(l_dst));
		l_dst.nl_family = (sa_family_t)AF_NETLINK;

		/* Allocate and initialize the netlink messages */
		l_request = (struct xnet_nlmsg *)IPLIB_MALLOC(sizeof(*l_request));
		if (l_request == NULL)
		{
			IPLIB_ERROR(("Can't allocate the request netlink message.\n"));
			errno = ENOMEM;
			l_ret = -1;
			/*goto end;*/
			break;
		}

		memset(l_request, 0, sizeof(*l_request));
		/* No need to align because nothing will be added after */
		l_request->hdr.nlmsg_len = sizeof(struct nlmsghdr) + sizeof(struct rtgenmsg);
		l_request->hdr.nlmsg_type = (uint16_t)RTM_GETADDR;
		l_request->hdr.nlmsg_flags = (uint16_t)NLM_F_ROOT | (uint16_t)NLM_F_REQUEST;
		l_request->hdr.nlmsg_pid = 0U;
		l_request->hdr.nlmsg_seq = (nl_h.seq = ++s_IPHelperSeqNumber);

		/* Query the IPV4 address*/
		l_request->msg_u.gen.rtgen_family = ((sa_family_t)AF_INET);

		if (IPHelperMsgSocketSendMessage(&nl_h, &l_dst, &l_request->hdr)
				< (ssize_t)l_request->hdr.nlmsg_len)
		{
			IPLIB_ERROR(("Can't request to dump addresses.\n"));
			l_ret = -1;
			/*goto end;*/
			break;
		}

		if (xnet_receive_kernel_msg (&nl_h, nh_event_update_address_list,&l_args, (uint16_t)NLMSG_DONE) == -1)
		{
			IPLIB_ERROR(("Error when dumping all addressess.\n"));
			l_ret = -1;
		}

		/* Query the IPV6 address*/
		l_request->msg_u.gen.rtgen_family = (sa_family_t)AF_INET6;

		if (IPHelperMsgSocketSendMessage(&nl_h, &l_dst, &l_request->hdr)
				< (ssize_t)l_request->hdr.nlmsg_len)
		{
			IPLIB_ERROR(("Can't request to dump addresses.\n"));
			l_ret = -1;
			/*goto end;*/
			break;
		}

		if (xnet_receive_kernel_msg (&nl_h, nh_event_update_address_list,&l_args, (uint16_t)NLMSG_DONE) == -1)
		{
			IPLIB_ERROR(("Error when dumping all addressess.\n"));
			l_ret = -1;
		}
	#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL

		print_Interface_address_list();
	#endif
	}while(0);
/*end:*/
	KEEP_FIRST_ERRNO();

	/* Free the allocated netlink messages */
	if (l_request != NULL)
	{
		IPLIB_FREE(l_request);
	}
	/* Close the netlink socket */
	IPHelperMsgSocketClose(&nl_h);

	IPLIB_RETURN(INFO, l_ret);
}

static	void
nh_event_copy_LnxLink_to_XNetIfMTUEvent (const struct nlmsghdr *msgheader,
		XNetIfMTUEvent * ifMtuEvent)
{

	struct ifinfomsg *l_ifi = NLMSG_DATA (msgheader);
	int l_len = (int) (msgheader->nlmsg_len);
	struct rtattr *l_rta;
	XNetIfName ifName;
	uint32_t mtu = 0;

	IPLIB_ENTER (TRACE, ("nh_event_copy_LnxLink_to_XNetIfMTUEvent"));

	memset (ifName, 0, sizeof (XNetIfName));

	l_len -= NLMSG_LENGTH (sizeof (*l_ifi));
	if (l_len < 0)
	{
		IPLIB_ERROR (("ERROR processing message: Bytes of information = %d.\n",
					l_len));
		/*goto end;*/
		IPLIB_VOID_RETURN (TRACE);
	}

	for (l_rta = IFLA_RTA (l_ifi);
			RTA_OK (l_rta, l_len); l_rta = RTA_NEXT (l_rta, l_len))
	{
		if (l_rta->rta_type == (uint8_t) IFLA_IFNAME)
		{
			IPLIB_INFO (("Interface %d : %s\n", l_ifi->ifi_index,
						(char *) RTA_DATA (l_rta)));
			memcpy (ifName, (char *) RTA_DATA (l_rta), sizeof (ifName));
		        ifName[IF_NAMESIZE-1] = '\0';   
			if (mtu != 0) {
				break;
			}
		}
		if (l_rta->rta_type == (uint8_t) IFLA_MTU)
		{
			mtu = *(uint32_t *) RTA_DATA (l_rta);
			IPLIB_INFO (("Interface %d : mtu %d\n", l_ifi->ifi_index, mtu));
			if (strlen (ifName) > 0) {
				break;
			}
		}
	}

	if ((mtu != 0) && (strlen (ifName) > 0))
	{
		/*Store details of interface to check for MTU changes later */
		if (ifMtuEvent == NULL)
		{
			IPLIB_ERROR (("Invalid IfMTUEvent message.\n"));
			errno = ENOMEM;
			/*goto end;*/
			IPLIB_VOID_RETURN (TRACE);
		}
		memcpy (ifMtuEvent->ifName, ifName, sizeof (ifName));
		ifMtuEvent->mtu = mtu;
	}

/*end:*/
	IPLIB_VOID_RETURN (TRACE);
}


	static int32_t
nh_receive_kernel_event (nl_handle * nl_h, nhInternalEvent * netEvent)
{
	int32_t l_ret = -1;
	ssize_t l_size = 0;
	struct sockaddr_nl l_src;
	struct sockaddr_in *sock_in;
	struct nlmsghdr *p_h = NULL;
	struct xnet_nlmsg *l_rsp = NULL;
	int no_of_interfaces = 0;
	int counter = -1,address_counter=-1,no_of_address;
	char entry_found=ENTRY_ABSENT;
	nh_address *address=NULL;
	nhIfInfo   *ifInfo=NULL;
	int lock_res=-1;
	int inside_loop = 0;



	IPLIB_ENTER (INFO, "nh_receive_kernel_event");
	
	do {
		/* Allocate the netlink message */
		l_rsp = (struct xnet_nlmsg *) IPLIB_MALLOC (sizeof (*l_rsp));
		if (l_rsp == NULL)
		{
			IPLIB_ERROR (("Can't allocate the netlink message.\n"));
			errno = ENOMEM;
			KEEP_FIRST_ERRNO ();
			/*goto E_EXIT;*/
			break;
		}

		memset (netEvent, 0, sizeof (nhInternalEvent));

		memset (l_rsp, 0, sizeof (struct xnet_nlmsg));
		l_rsp->hdr.nlmsg_len = sizeof (*l_rsp);

		memset (&l_src, 0, sizeof (l_src));
		if ((l_size = IPHelperMsgSocketReceiveMessage (nl_h, &l_src, &l_rsp->hdr)) >
				(ssize_t) sizeof (*p_h))
		{
			for (p_h = &l_rsp->hdr;
					NLMSG_OK (p_h, l_size); p_h = NLMSG_NEXT (p_h, l_size))
			{
				if (!NLMSG_OK (p_h, l_size))
				{
					IPLIB_INFO (("nlmsg has not the good size.\n"));
					/* Try to receive again */
					break;
				}

				if (p_h->nlmsg_type == (uint16_t) NLMSG_ERROR)
				{
					struct nlmsgerr *err = (struct nlmsgerr *) NLMSG_DATA (p_h);

					if ((p_h->nlmsg_len - NLMSG_ALIGN (sizeof (struct nlmsghdr)))
							< sizeof (struct nlmsgerr))
					{
						IPLIB_INFO (("Message truncated.\n"));
						/*
						 * As there is a error and the message is truncated,
						 * return the errno no enough memory
						 */
						errno = ENOMEM;
						KEEP_FIRST_ERRNO ();
					}
					else
					{
						if ((-err->error) == ESRCH)
						{
							errno = ENOENT;
						}
						else
						{
							errno = -err->error;
						}
						KEEP_FIRST_ERRNO ();
					}
					if (errno != 0)
					{
	#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
						KEEP_LAST_ERRNO ();
						char msg_err[XNET_STRERROR_R_BUFFER_SIZE];

						memset (msg_err, 0, sizeof (msg_err));
						strerror_r (errno, msg_err, sizeof (msg_err));
						RESTORE_LAST_ERRNO_UNCOND ();
						IPLIB_ERROR (("Error received in message: %s(%u).\n",
									msg_err, errno));
	#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
					}
					break;
				}
				else if (p_h->nlmsg_type == RTM_NEWROUTE
						|| p_h->nlmsg_type == RTM_DELROUTE)
				{

					if (p_h->nlmsg_type == RTM_NEWROUTE)
					{
						IPLIB_MESSAGE (("Receive a Route Addition message.\n"));
						netEvent->event = XNET_EVENT_ROUTE_ADDED;
					}
					else if (p_h->nlmsg_type == RTM_DELROUTE)
					{
						IPLIB_MESSAGE (("Receive a Route deletion message.\n"));
						netEvent->event = XNET_EVENT_ROUTE_DELETED;
					}
					else
					{
						/*MISRA HAPPY*/	
					}

					if (nh_event_copy_LnxRoute_to_XNetRouteEntryEx
							(p_h, &netEvent->eventInfo.routeEntry) < 0)
					{
						IPLIB_MESSAGE (("Ignoring the Route Message\n"));
						/*goto E_EXIT;*/
						inside_loop++;
						break;
					}

					/* Leave the loop */
					break;
				}
				else if (p_h->nlmsg_type == RTM_NEWADDR
						|| p_h->nlmsg_type == RTM_DELADDR)
				{
					if (p_h->nlmsg_type == RTM_NEWADDR)
					{
						IPLIB_MESSAGE (("Receive a Address Addition message.\n"));
						netEvent->event = XNET_EVENT_IPADDRESS_ADDED;
					}
					else if (p_h->nlmsg_type == RTM_DELADDR)
					{
						IPLIB_MESSAGE (("Receive a Address deletion message.\n"));
						netEvent->event = XNET_EVENT_IPADDRESS_DELETED;
					}
					else
					{
						/*MISRA HAPPY*/	
					}

					if (nh_event_copy_LnxAddress_to_nhIpAddressEvent
							(p_h, &netEvent->eventInfo.ipEvent) < 0)
					{
						IPLIB_MESSAGE (("Ignoring the Address Message\n"));
						/*goto E_EXIT;*/
						inside_loop++;
						break;

					}
					else 
					{
						sock_in = (struct sockaddr_in *)&netEvent->eventInfo.ipEvent.ipAddress.address;
						/* For IPV4 update the structures*/
						if(sock_in->sin_family == AF_INET)
						{
							if(netEvent->event == XNET_EVENT_IPADDRESS_ADDED)
							{
								/*Since in IPv4, this entry should already be present. The only way to
								add IPv4 address is through NH. We always add this entry in the xnet_if_add_address*/
	#ifdef _NETWORK_HELPER_DEBUG
								IPLIB_MESSAGE (("Ignoring the Address Message\n"));
								printSockAddr_st(&netEvent->eventInfo.ipEvent.ipAddress.address);	
	#endif
							}
							else if(netEvent->event == XNET_EVENT_IPADDRESS_DELETED)
							{
								/*Remove this from the list*/
									
								if(nh_get_address_entry_from_interfaces_list(AF_INET,(void*)&(((struct sockaddr_in*)&netEvent->eventInfo.ipEvent.ipAddress.address)->sin_addr),&address,&ifInfo)<0)
								{
									IPLIB_ERROR(("Could not find the entry from the list\n"));
								}
								else
								{
									/*We need to delete this IPADDRESS entry from the list.*/
									nh_remove_address_from_interface_list(address,ifInfo);
								}
							}
							else
							{
								/*MISRA HAPPY*/	
							}
						}
						if(sock_in->sin_family == AF_INET6)
						{

							/* To prevent the address notification each time a RA is received,we maintain a list and compare against this list later*/

							if(nh_get_address_entry_from_interfaces_list(AF_INET6,(void*)&(((struct sockaddr_in6*)&netEvent->eventInfo.ipEvent.ipAddress.address)->sin6_addr),&address,&ifInfo)<0)
							{
								entry_found = ENTRY_ABSENT;
								IPLIB_MESSAGE(("ENTRY_ABSENT\n"));
							}
							else
							{
								entry_found = ENTRY_PRESENT;
								IPLIB_MESSAGE(("ENTRY_PRESENT\n"));
							}

							lock_res = pthread_mutex_lock (&nh_iface_mutex);
							if (lock_res != 0)
							{
								IPLIB_ERROR (("Could not lock mutex.lock_res=%d \n",lock_res));
								/*goto E_EXIT;*/
								inside_loop++;
								break;
							}

							if(entry_found == ENTRY_ABSENT)
							{
								/*Sent IP ADDRESS ADDED Event and Params modified Event */ 
								if(netEvent->event == XNET_EVENT_IPADDRESS_ADDED) 
								{
									struct in6_addr *nh_in6_addr= (struct in6_addr *)&(((struct sockaddr_in6*)&netEvent->eventInfo.ipEvent.ipAddress.address)->sin6_addr) ;
									uint32_t ifIndex = 0;

									IPLIB_MESSAGE(("Received an IP ADDRESS ADDED EVENT for an address which is not present in our list\n"));	
	#ifdef _NETWORK_HELPER_DEBUG
									print_in6_address(nh_in6_addr);
									printf("\n");
	#endif	
									/* Check if this address is from the Router Advertisement.If yes,then send the IPAddress Added Event and IP Address Modified Event with the state set to normal */

									if(( ifIndex = if_nametoindex((char*)&netEvent->eventInfo.ipEvent.ifName)) == 0)
									{
										IPLIB_ERROR(("\n Could not populate the Index for the Interface Name:%s",(char*)&netEvent->eventInfo.ipEvent.ifName));
										/*goto E_EXIT;*/
										inside_loop++;
										break;
									}

									if(nh_populate_address_from_rtrAdvt(&address,nh_in6_addr,ifIndex,&ifInfo) <0)
									{
										IPLIB_ERROR(("Could not populate the address from Router Advertisement\n"));
										/*goto E_EXIT;*/
										inside_loop++;
										break;
									}

									IPLIB_MESSAGE(("This is the case when IP Address added event is received for autoconf Address\n"));

									if(nh_dispatch_addressMsg(XNET_EVENT_IPADDRESS_ADDED,address,ifInfo) != 0)
									{
										IPLIB_ERROR(("Could not dispatch the IP Address Event"));
										/*goto E_EXIT;*/
										inside_loop++;
										break;									
									}

									address->state = XNET_IP_ADDRESS_STATE_NORMAL;

									/*Post the IP Address Normal Event*/
									if(nh_dispatch_addressMsg(XNET_EVENT_IPADDRESS_PARAMS_MODIFIED,address,ifInfo) != 0)
									{
										IPLIB_ERROR(("Could not dispatch the IP Address Event"));
										/*goto E_EXIT;*/	
										inside_loop++;
										break;
									}
									/* Since we have already sent all the events. Go to EXIT*/
									/*goto E_EXIT;*/
									inside_loop++;
									break;
								}
								/*  If IP ADDRESS DELETED Event is received and if the entry does not exists in the list. FLAG IT*/
								else if(netEvent->event == XNET_EVENT_IPADDRESS_DELETED) 
								{
									/* If an entry has not be found, and DELETED Address is received,
									   this is DAD Scenario for autoconf address. The DAD dedection happens when we received the 									neighbour Advertisement. */
									IPLIB_MESSAGE(("Received an IP ADDRESS DELETE EVENT for an address which is not present in the list:"));
	#ifdef _NETWORK_HELPER_DEBUG
									print_in6_address((struct in6_addr *)&(((struct sockaddr_in6*)&netEvent->eventInfo.ipEvent.ipAddress.address)->sin6_addr));
									printf("\n");
	#endif
									/*goto E_EXIT;*/
									inside_loop++;
									break;								
								}
								else
								{
									/*MISRA HAPPY*/
								}
							}		
							else if(entry_found == ENTRY_PRESENT)
							{
								if(netEvent->event == XNET_EVENT_IPADDRESS_DELETED)
								{
									if((address->state ==  NH_IP_ADDRESS_STATE_BEFORE_TENTATIVE) || (address->state == XNET_IP_ADDRESS_STATE_TENTATIVE))
									{
										/*This has happened because the IP Addresses Deleted event from the DAD for a static address has been reported before NA was processed. Since we are deleting the address when NA is received do not process it.*/

										IPLIB_MESSAGE(("Received an IP ADDRESS DELETE EVENT for address which is still in pre-tentative /tentative state\n"));									
	#ifdef _NETWORK_HELPER_DEBUG
										print_in6_address((struct in6_addr*)&(((struct sockaddr_in6*)&address->address)->sin6_addr));	
	#endif								
										/*goto E_EXIT;*/
										inside_loop++;
										break;

									}
									else if(address->state ==  XNET_IP_ADDRESS_STATE_DEPRECATED)
									{
										IPLIB_MESSAGE(("Received an IP ADDRESS DELETE EVENT for depricated address \n"));									
	#ifdef _NETWORK_HELPER_DEBUG
										print_in6_address((struct in6_addr*)&(((struct sockaddr_in6*)&address->address)->sin6_addr));	
	#endif									
										netEvent->eventInfo.ipEvent.ipAddress.state = XNET_IP_ADDRESS_STATE_DEPRECATED;	
									}
									else if(address->state == XNET_IP_ADDRESS_STATE_DUPLICATED) 
									{
										IPLIB_MESSAGE(("Received an IP ADDRESS DELETE EVENT for duplicated address \n"));									
	#ifdef _NETWORK_HELPER_DEBUG
										print_in6_address((struct in6_addr*)&(((struct sockaddr_in6*)&address->address)->sin6_addr));	
	#endif		
										netEvent->eventInfo.ipEvent.ipAddress.state = XNET_IP_ADDRESS_STATE_DUPLICATED;	
									}
									else
									{
										/* No Deprecated Event received. Delete Event directly received*/
										IPLIB_MESSAGE(("Received an IP ADDRESS DELETE EVENT for normal address:"));									
	#ifdef _NETWORK_HELPER_DEBUG
										print_in6_address((struct in6_addr*)&(((struct sockaddr_in6*)&address->address)->sin6_addr));	
										printf("\n");
	#endif		
									}

									/*We need to delete this IPADDRESS entry from the list.And send a notifcation*/ 
									nh_remove_address_from_interface_list(address,ifInfo);
								}	
								else if(netEvent->event == XNET_EVENT_IPADDRESS_ADDED)
								{
									if(address->state ==  NH_IP_ADDRESS_STATE_BEFORE_TENTATIVE) 
									{
										IPLIB_MESSAGE(("IP ADDRESS ADDED EVENT received for Tentative Address\n "));
	#ifdef _NETWORK_HELPER_DEBUG
										print_in6_address((struct in6_addr*)&(((struct sockaddr_in6*)&address->address)->sin6_addr));	
										printf("\n");
	#endif
										/*Report the IP Address Added Event and IP Address Modified Event since we have received this when an Address is permanent */
										IPLIB_MESSAGE(("Received An IP Address added event for a static address:\n"));
	#ifdef _NETWORK_HELPER_DEBUG
										print_in6_address((struct in6_addr*)&(((struct sockaddr_in6*)&address->address)->sin6_addr));
	#endif
										/*Send the IPAddress Added event and
										  IP Address Params modified event with the normal flag set*/
										address->state = XNET_IP_ADDRESS_STATE_TENTATIVE;

										/*Post the IP Address Added Event*/
										if(nh_dispatch_addressMsg(XNET_EVENT_IPADDRESS_ADDED,address,ifInfo) != 0)
										{
											IPLIB_ERROR(("Could not dispatch the IP Address Event"));
											/*goto E_EXIT;*/ 
											inside_loop++;
											break;
										}

										address->state = XNET_IP_ADDRESS_STATE_NORMAL;

										/*Post the IP Address Params modified Event*/
										if(nh_dispatch_addressMsg(XNET_EVENT_IPADDRESS_PARAMS_MODIFIED,address,ifInfo) != 0)
										{
											IPLIB_ERROR(("Could not dispatch the IP Address Event"));
											/*goto E_EXIT;*/ 
											inside_loop++;
											break;
										}
										/*goto E_EXIT;*/
										inside_loop++;
										break;
									}
									else
									{
										/*If the Address is in normal or deprecate state, report this event as IP ADDRESS PARAMS MODIFIED Event */
										/*Even for autoconf cases, when the lifetime changes because of new RA is received, we ll report params modified event because the entry is also present */
										IPLIB_MESSAGE(("IP ADDRESS MODIFIED EVENT received for normal address\n"));
										netEvent->event = XNET_EVENT_IPADDRESS_PARAMS_MODIFIED;

										/*Update the parmaters of the internal structure in case any parameters have changed*/

										address->prefix_length = netEvent->eventInfo.ipEvent.ipAddress.prefixLength;

										address->preferred_lifetime = netEvent->eventInfo.ipEvent.ipAddress.lifetimes.preferred;
										address->valid_lifetime = netEvent->eventInfo.ipEvent.ipAddress.lifetimes.valid;
										address->flags = netEvent->eventInfo.ipEvent.ipAddress.flags;
										address->state =  netEvent->eventInfo.ipEvent.ipAddress.state;


										/* If the preferred lifetime is zero then the address is deprecated*/	
										if(netEvent->eventInfo.ipEvent.ipAddress.lifetimes.preferred == 0)
										{
											netEvent->eventInfo.ipEvent.ipAddress.state = XNET_IP_ADDRESS_STATE_DEPRECATED;
											address->state = XNET_IP_ADDRESS_STATE_DEPRECATED;

	#ifdef _NETWORK_HELPER_DEBUG
											printf("Following Address is depricated:\n");
											print_nh_address(address);
	#endif
										}	
									}

								}
								else
								{
									/*MISRA HAPPY*/
								}
							}
							else
							{
								/*MISRA HAPPY*/
							}
						}
					}
					/* Leave the loop */
					break;
				}
				else if (p_h->nlmsg_type == RTM_NEWLINK
						|| p_h->nlmsg_type == RTM_DELLINK)
				{
					if (p_h->nlmsg_type == RTM_NEWLINK)
					{
						IPLIB_MESSAGE (("Receive a Link Addition message.\n"));
						nh_event_copy_LnxLink_to_XNetIfMTUEvent (p_h,&netEvent->eventInfo.mtuEvent);
						IPLIB_MESSAGE (("MTU value for the interface :%s reported as:%d\n", netEvent->eventInfo.mtuEvent.ifName, netEvent->eventInfo.mtuEvent.mtu));

						lock_res = pthread_mutex_lock (&nh_iface_mutex);
						if (lock_res != 0)
						{
							IPLIB_ERROR (("Could not lock mutex.lock_res=%d \n",lock_res));
							/*goto E_EXIT;*/
							inside_loop++;
							break;
						}

						GET_LIST_SIZE (nh_interfaces_head, no_of_interfaces);

						IPLIB_INFO (("No of interfaces availble :%d\n",
									no_of_interfaces));
						for (counter = 1; counter <= no_of_interfaces; counter++)
						{
							GET_ELEMENT_FROM_LIST_BY_INDEX (counter,nh_interfaces_head,ifInfo, nhIfInfo);
							IPLIB_MESSAGE (("Interface Retrieved from the interface list:%s for counter:%d and mtu:%d\n", ifInfo->ifName, counter, ifInfo->mtu));
							if (!strncmp(&(ifInfo->ifName[0]),&(netEvent->eventInfo.mtuEvent.ifName[0]),
										strlen ((char*)&ifInfo->ifName)))
							{
								entry_found = ENTRY_PRESENT;
								counter = -1;
								if (ifInfo->mtu == netEvent->eventInfo.mtuEvent.mtu)
								{
									/*goto E_EXIT;*/
									inside_loop++;
									break;
								}
								else
								{
									netEvent->event = XNET_EVENT_MTU_MODIFIED;
									ifInfo->mtu = netEvent->eventInfo.mtuEvent.mtu;
									IPLIB_INFO (("Posting Event:%d for Interface:%s and mtu:%d\n", netEvent->event, netEvent->eventInfo.mtuEvent.ifName, netEvent->eventInfo.mtuEvent.mtu));
								}
								break;
							}
						}
						if(entry_found == ENTRY_ABSENT)
						{
							int ret;

							IPLIB_MESSAGE(("New Interface :%s reported \n",&(netEvent->eventInfo.mtuEvent.ifName[0])));

							/* Add the Interface structure to the Interface/Addres structure */
							ifInfo = (nhIfInfo*)IPLIB_MALLOC(sizeof(nhIfInfo));
							if(ifInfo == NULL)
							{
								IPLIB_ERROR(("Could not allocate memory for Interface structure\n"));
								/*goto E_EXIT;*/
								inside_loop++;
								break;
							}
							memset(ifInfo,0,sizeof(nhIfInfo));

							memcpy(&(ifInfo->ifName[0]),&(netEvent->eventInfo.mtuEvent.ifName[0]),
									strlen ((char*)&(netEvent->eventInfo.mtuEvent.ifName[0])));
							ifInfo->mtu =  netEvent->eventInfo.mtuEvent.mtu;

							IPLIB_MESSAGE(("Quering the Interface index for the interface Name:%s",&(ifInfo->ifName[0])));
							if(( ifInfo->ifIndex = if_nametoindex((char*)&ifInfo->ifName)) == 0)
							{
								IPLIB_ERROR(("Could find the interface Id for the interface name:%s\n",&(ifInfo->ifName[0])));
								IPLIB_FREE(ifInfo);
								/*goto E_EXIT;*/
								inside_loop++;
								break;
							}

							ADD_ELEMENT_TO_LIST (ifInfo, nh_interfaces_head, ret);
							if(ret != 0)
							{
								IPLIB_ERROR(("Could find the interface Id for the interface name\n"));
								IPLIB_FREE(ifInfo);
							}
	#ifdef _NETWORK_HELPER_DEBUG
							print_Interface_address_list();
	#endif
							/*goto E_EXIT;*/
							inside_loop++;
							break;
						}
					}
					else if(p_h->nlmsg_type == RTM_DELLINK)
					{
						IPLIB_MESSAGE (("Receive a Link Deletion message.\n"));
						nh_event_copy_LnxLink_to_XNetIfMTUEvent (p_h,&netEvent->eventInfo.mtuEvent);
						/*Get the Interface Name*/

						GET_LIST_SIZE (nh_interfaces_head, no_of_interfaces);
						IPLIB_INFO (("No of interfaces availble :%d\n", no_of_interfaces));

						for (counter = 1; counter <= no_of_interfaces; counter++)
						{		
							GET_ELEMENT_FROM_LIST_BY_INDEX (counter, nh_interfaces_head,ifInfo,nhIfInfo);
							if(!memcmp(&ifInfo->ifName,&(netEvent->eventInfo.mtuEvent.ifName[0]),strlen((char*)&ifInfo->ifName)))
							{
								IPLIB_MESSAGE(("Removing the Interface element with the interface name:%s\n",&ifInfo->ifName));
								DESTROY_LIST(ifInfo->nh_prefix_head);
								/*If there are any addresses present on the interface, then this impiles that the Interface delete events were received before Address delete event.Simulate the Address delete events*/
								if(ifInfo->nh_address_head)
								{

									GET_LIST_SIZE (ifInfo->nh_address_head, no_of_address);

									IPLIB_MESSAGE(("The number of addresses present on the Interface %s is:%d\n",&ifInfo->ifName,no_of_address));
									for(address_counter=1;address_counter <=no_of_address; address_counter++)
									{
										GET_ELEMENT_FROM_LIST_BY_INDEX(address_counter,ifInfo->nh_address_head,address,nh_address);
										if(nh_dispatch_addressMsg(XNET_EVENT_IPADDRESS_DELETED,address,ifInfo) != 0)
										{
											IPLIB_ERROR(("Could not dispatch the IP Address Event"));
										}
									}
								}	
								DESTROY_LIST(ifInfo->nh_address_head);

								/* Remove the Interface Structure from the Interface/Address Structure*/
								REMOVE_ELEMENT_FROM_LIST_BY_INDEX(counter,nh_interfaces_head);
	#ifdef _NETWORK_HELPER_DEBUG
								print_Interface_address_list();
	#endif
								/*goto E_EXIT;*/
								inside_loop++;
								break;
							}

						}
						/*goto E_EXIT;*/
						inside_loop++;
						break;
					}
					else
					{
						/*No processing of any link message is required*/
						/*goto E_EXIT;*/
						inside_loop++;
						break;
					}
				}
				else
				{
					/*No processing of any other type of netlink message required*/
					/*goto E_EXIT;*/
					inside_loop++;
					break;
				}

			}
			if(inside_loop) {
				break;
			}
		}
		nh_dispatchMsg (netEvent);
		l_ret = 0;
	}while(0);
/*E_EXIT:*/
	if (l_rsp != NULL)
	{
		IPLIB_FREE (l_rsp);
	}
	if(lock_res == 0)
	{	
		pthread_mutex_unlock (&nh_iface_mutex);
	}
	IPLIB_RETURN (INFO, l_ret);
}

#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL

	void
print_DNSEntries (DNSEntries_t * DNSEntr)
{
	int counter;
	printf ("\n ===========Printing DNSEnties=============");
	for (counter = 0; counter < DNSEntr->numDNSAddrs; counter++)
	{
		printf ("\nIndex:%d ", counter);
		printSockAddr_st (DNSEntr->DNSaddrs + counter);
	}
	printf ("\n ===========Finished DNSEnties=============\n");
}
#endif


/* Compare the cached DNS entries with the current DNS entries.If there are new DNS servers in 
   Current entries update the UpdatedDNSEntr */
	static char
compareNUpdateDNS (DNSEntries_t const * LoDNSEntr, DNSEntries_t * UpDNSEntr)
{
	int loIndex = 0, gIndex = 0;
	char entrFound = 0;

	IPLIB_ENTER (MESSAGE, ("compareNUpdateDNS"));
	memset (UpDNSEntr, 0, sizeof (DNSEntries_t));
	for (loIndex = 0; loIndex < LoDNSEntr->numDNSAddrs; loIndex++)
	{
		entrFound = 0;

#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
		IPLIB_MESSAGE(("Comparing from current table-----------------\n"));
		printSockAddr_st (&LoDNSEntr->DNSaddrs[loIndex]);
#endif
		for (gIndex = 0; gIndex < DNSEntries.numDNSAddrs; gIndex++)
		{
#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
			IPLIB_MESSAGE (("Comparing from global table-----------------\n"));
			printSockAddr_st (&DNSEntries.DNSaddrs[gIndex]);
#endif
			if (memcmp(&LoDNSEntr->DNSaddrs[loIndex], &DNSEntries.DNSaddrs[gIndex],
						sizeof (struct sockaddr_storage)) == 0)
			{
				entrFound = 1;
				break;
			}
		}
		/*The current DNS Entry is not same as Cached Entries.Update DNS Entry in the Update DNS Struct */
		if (entrFound == 0)
		{
#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
			IPLIB_TRACE ((" New DNS Entry found in resolv.conf \n"));
			printSockAddr_st (&LoDNSEntr->DNSaddrs[loIndex]);
#endif
			memcpy (&UpDNSEntr->DNSaddrs[UpDNSEntr->numDNSAddrs],
					&LoDNSEntr->DNSaddrs[loIndex],
					sizeof (struct sockaddr_storage));
			UpDNSEntr->numDNSAddrs++;
		}
	}
	IPLIB_MESSAGE ((" Number of DNS Entries Updated:%d\n",
				UpDNSEntr->numDNSAddrs));
	IPLIB_RETURN (MESSAGE, UpDNSEntr->numDNSAddrs);
}

/**
 *   @brief creates a fifo 
 *   
 *   This fifo is used as an event queue.
 *   The read end of this fifo is passed onto the client when it calls xnet_open_event_queue
 *   
 *   @param[out] pipe_fd - this function stores the read fd and write fd in this parameter
 *   
 *   @return - returns 0 on success, -1 on failure
 */
static	int
nh_createPipe (int pipe_fd[2])
{
	int res = -1;
	char file_name[32] = NETWORK_HELPER_FIFO;
	int uniq_id = 0;

	IPLIB_ENTER (MESSAGE, ("nh_createPipe"));

	pipe_fd[READ_FD] = -1;
	pipe_fd[WRITE_FD] = -1;
	
	do {
		/* create fifo */
		while (((res = mkfifo (file_name, S_IRWXU)) < 0) && (errno == EEXIST)
				&& (uniq_id < 5))
			/* while it fails because of existing file */
		{

			uniq_id++;
			/* create new file name */
			snprintf (file_name,32,"%s%d", NETWORK_HELPER_FIFO, uniq_id);
		}
		if (res != 0)
		{
			IPLIB_ERROR (("Could not create fifo.res=%d errno:%d\n", res, errno));
			/*goto E_EXIT;*/
			break;
		}				/* if have an error other than EEXIST */

		IPLIB_MESSAGE (("Fifo:%s Created\n", file_name));

		pipe_fd[READ_FD] =
			open (file_name, (unsigned) O_RDONLY | (unsigned) O_NONBLOCK);
		if (pipe_fd[READ_FD] < 0)
		{
			IPLIB_ERROR (("Could not open a read fd on the file.pipe_fd[READ_FD]=%d errno:%d\n", pipe_fd[READ_FD], errno));
			/*goto E_EXIT;*/
			break;
		}

		res = fcntl (pipe_fd[READ_FD], F_SETFL, O_RDONLY);	/* remove the o_nonblock flag */
		if (res != 0)
		{
			IPLIB_ERROR (("Could not set the fd to read only.res=%d errno:%d\n",
						res, errno));
			/*goto E_EXIT;*/
			break;
		}

		pipe_fd[WRITE_FD] =
			open (file_name, (unsigned) O_WRONLY | (unsigned) O_NONBLOCK);
		if (pipe_fd[WRITE_FD] < 0)
		{
			IPLIB_ERROR (("Could not open a write fd on the file. pipe_fd[WRITE_FD]=%d errno:%d\n", pipe_fd[WRITE_FD], errno));
			/*goto E_EXIT;*/
			break;
		}

		res = fcntl (pipe_fd[WRITE_FD], F_SETFL, O_WRONLY);	/* remove the o_nonblock flag */
		if (res != 0)
		{
			IPLIB_ERROR (("Could not set the fd to write only.res=%d errno:%d\n",
						res, errno));
			/*goto E_EXIT;*/
			break;
		}

		/* unlink the file */
		res = unlink (file_name);
		if (res != 0)
		{
			IPLIB_ERROR (("Could not obtain all the interfaces.res=%d errno:%d\n",
						res, errno));
			/*goto E_EXIT;*/
			break;
		}
	}while(0);

/*E_EXIT:*/
	/* in case of an error close opend fd's */
	if (res < 0)
	{
		if (pipe_fd[WRITE_FD] < 0)
		{
			close (pipe_fd[WRITE_FD]);
			pipe_fd[WRITE_FD] = -1;
		}
		if (pipe_fd[READ_FD] < 0)
		{
			close (pipe_fd[READ_FD]);
			pipe_fd[READ_FD] = -1;
		}
		IPLIB_ERROR (("Failed to create pipe.errno"));
	}
	IPLIB_RETURN (MESSAGE, res);
}


static void ComputeNSendDNSEvent(void)
{
	DNSEntries_t LoDNSEntr, UpdatedDNSEntr;
	nhInternalEvent *netEvent = NULL;
	int counter;

	IPLIB_ENTER (MESSAGE, ("ComputeNSendDNSEvent"));

	if (nh_dns_get_servers(LoDNSEntr.DNSaddrs, XNET_DNS_MAX_NAMESERVERS,
				&LoDNSEntr.numDNSAddrs) < 0)
	{
		IPLIB_ERROR (("Could not Cache DNS Entries\n"));
		return;
	}
	else
	{
#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
		IPLIB_MESSAGE (("Printing the current dns entries"));
		print_DNSEntries (&LoDNSEntr);
#endif
		compareNUpdateDNS (&LoDNSEntr, &UpdatedDNSEntr);

		/*Copy the current table entries to the cached table */
		memcpy (&DNSEntries, &LoDNSEntr, sizeof (DNSEntries_t));
	}

	for (counter = 0; counter < UpdatedDNSEntr.numDNSAddrs; counter++)
	{
		netEvent = (nhInternalEvent *) IPLIB_MALLOC (sizeof (nhInternalEvent));
#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
		IPLIB_MESSAGE (("Sending DNS MODIFIED EVENT for the dns address\n"));
		printSockAddr_st (&(UpdatedDNSEntr.DNSaddrs[counter]));
#endif
		netEvent->event = XNET_EVENT_DNS_UPDATED;
		memcpy (&netEvent->eventInfo.dnsAddress,
				&(UpdatedDNSEntr.DNSaddrs[counter]),
				sizeof (struct sockaddr_storage));
		nh_dispatchMsg (netEvent);
	}
	IPLIB_VOID_RETURN(MESSAGE);	
}


/**
 *   This function check where resolv.conf exists 
 *
 */
static char nh_resolv_conf_path(void)
{
	char resolvConfPath;

	if (access (_PATH_RESCONF, F_OK) < 0)
	{
		if (access (_PATH_CONFIG_RESCONF, F_OK) < 0)
		{
			resolvConfPath = RESOLV_CONF_NONE;
		}
		else
		{
			resolvConfPath = RESOLV_CONF_IN_ETC_CONFIG;
		}	
	}
	else
	{
		resolvConfPath = RESOLV_CONF_IN_ETC;
	}
	return resolvConfPath;
}


void  nh_dns_write_internal_fifo(void)
{
	IPLIB_ENTER (MESSAGE, ("nh_dns_write_internal_fifo"));
	if(nh_internal_fifo_fd[WRITE_FD] <= 0 )     
	{
		IPLIB_TRACE(("Invalid Write FD. DNS server events will not be udpated\n"));	
	}
	else
	{
		IPLIB_TRACE(("Write DNS events updated to the internal fifo fd.:%d\n",nh_internal_fifo_fd[WRITE_FD]));

		if(write(nh_internal_fifo_fd[WRITE_FD],NH_DNS_UPDATED_NOTIFICATION,strlen(NH_DNS_UPDATED_NOTIFICATION)) != strlen(NH_DNS_UPDATED_NOTIFICATION))
		{
			IPLIB_ERROR(("Could not write to the internal fifo\n"));
		}
	}
	IPLIB_VOID_RETURN (MESSAGE);
}

int nh_createICMPV6Socket(int *nh_icmpv6Socket)
{
	struct icmp6_filter ic6filter;

	IPLIB_ENTER (MESSAGE, ("nh_createICMPV6Socket"));

	/*Create an Raw socket to trap all packets*/
	if ((*nh_icmpv6Socket=socket(AF_INET6, SOCK_RAW,IPPROTO_ICMPV6))<0) 
	{
		IPLIB_ERROR(("Could not create the Raw socket to trap the packets"));
		IPLIB_RETURN(MESSAGE,-1);	
	}

	/* set ICMPv6 filter to pass only the router advertisement and neighbour advertisement and block other
	   icmpv6 packets*/

	ICMP6_FILTER_SETPASSALL(&ic6filter)
		ICMP6_FILTER_SETBLOCKALL (&ic6filter);
	ICMP6_FILTER_SETPASS (ND_ROUTER_ADVERT, &ic6filter);
	ICMP6_FILTER_SETPASS (ND_NEIGHBOR_ADVERT, &ic6filter);

	if(setsockopt (*nh_icmpv6Socket, SOL_ICMPV6, ICMP6_FILTER, &ic6filter, sizeof (ic6filter))<0)
	{
		IPLIB_ERROR(("setsockopt failed for ICMP6_FILTER"));
		IPLIB_RETURN(MESSAGE,-1);
	}

	IPLIB_RETURN(MESSAGE,0);
}

#ifdef _NETWORK_HELPER_DEBUG

void print_in6_address(const struct in6_addr *addr6)
{
	int counter=0;
	for(counter=0;counter<7;counter++)
		printf("%04x:",ntohs(addr6->s6_addr16[counter] & 0xffff));
	printf("%04x\n ",ntohs(addr6->s6_addr16[counter] & 0xffff));
#if 0
	for(counter=0;counter<16;counter+=2)
		printf("%02x%02x:",addr6->s6_addr[counter] & 0xff,addr6->s6_addr[counter+1] & 0xff);
#endif

}


void print_ROUTER_ADVERT(void * nh_icmp6_hdr)
{
	struct nd_router_advert *nh_icmp6_ra = (struct nd_router_advert*) nh_icmp6_hdr;

	if(nh_icmp6_hdr == NULL)
	{
		printf("Pointer is NULL\n");	
		return;
	}

	printf("flags:%u ",nh_icmp6_ra->nd_ra_flags_reserved);
	if(nh_icmp6_ra->nd_ra_flags_reserved & ND_RA_FLAG_MANAGED)
		printf("MANAGED ");	
	else if(nh_icmp6_ra->nd_ra_flags_reserved & ND_RA_FLAG_OTHER)
		printf("OTHER");
	else if(nh_icmp6_ra->nd_ra_flags_reserved & ND_RA_FLAG_HOME_AGENT)
		printf("HOME AGENT");
	else
		printf("\n");

	printf("Router Lifetime:%d\n",nh_icmp6_ra->nd_ra_router_lifetime);
	printf("Reachable time:%d\n",nh_icmp6_ra->nd_ra_reachable);
	printf("ReTrans time:%d\n",nh_icmp6_ra->nd_ra_retransmit);
}

void print_NEIGHBOR_SOLICIT(void * nh_icmp6_hdr)
{
	struct nd_neighbor_solicit *nh_icmp6_ns = (struct nd_neighbor_solicit*) nh_icmp6_hdr;
	print_in6_address(&nh_icmp6_ns->nd_ns_target);
}

void print_NEIGHBOR_ADVERT(void * nh_icmp6_hdr)
{
	struct nd_neighbor_advert *nh_icmp6_na = (struct nd_neighbor_advert*) nh_icmp6_hdr;
	print_in6_address(&nh_icmp6_na->nd_na_target);
}

void print_nd_opt_prefix_info(struct nd_opt_prefix_info *prefix_info)
{

	if(prefix_info->nd_opt_pi_type == ND_OPT_PREFIX_INFORMATION )
	{
		printf("type:ND_OPT_PREFIX_INFORMATION\n");
	}
	else
	{
		printf("type:Invalid type:%0x",prefix_info->nd_opt_pi_type);
		return;
	}

	printf("len:%u\n",prefix_info->nd_opt_pi_len<<3);
	printf("prefix len:%u\n",prefix_info->nd_opt_pi_prefix_len);
	printf("valid time:%u\n",ntohl(prefix_info->nd_opt_pi_valid_time));
	printf("preferred time:%u\n",ntohl(prefix_info->nd_opt_pi_preferred_time));
	printf("prefix:");
	print_in6_address(&prefix_info->nd_opt_pi_prefix);
	printf("\n");
}

void print_DNSEventEx(XNetDNSEventEx *dnsEventEx)
{
	int counter=0;

	printf("\n------------XNetDNSEventEx-----------");
	printf("\nNo of DNS Address:%d",dnsEventEx->dnsEntryCount);
	for(counter = 0;counter < dnsEventEx->dnsEntryCount;counter++)
	{
		printf("\nAddress %d",counter);
		printSockAddr_st(&dnsEventEx->DNSEntry[counter].address);
		printf("\nlifetime:%u",dnsEventEx->DNSEntry[counter].lifetime);
	}
	printf("\n-------------------------------------");
}

#endif

void nh_modify_ignore_prefix_flag(XNetIfName *ifName,char value)
{
	int lock_res = -1,counter;
	int no_of_interfaces;
	nhIfInfo *ifInfo;

	IPLIB_ENTER (MESSAGE, ("nh_modify_ignore_prefix_flag"));

	lock_res = pthread_mutex_lock (&nh_iface_mutex);
	
	if (lock_res != 0)
	{
		IPLIB_ERROR (("Could not lock mutex.lock_res=%d \n",lock_res));
		/*goto FUNC_EXIT;*/	
	}
	else {
		GET_LIST_SIZE (nh_interfaces_head, no_of_interfaces);

		IPLIB_INFO (("No of interfaces availble :%d\n", no_of_interfaces));
		for (counter = 1; counter <= no_of_interfaces; counter++)
		{
			GET_ELEMENT_FROM_LIST_BY_INDEX (counter,nh_interfaces_head,ifInfo,nhIfInfo);
			if(!memcmp(ifName,&ifInfo->ifName,strlen((char*)ifName)))
			{
				IPLIB_MESSAGE(("Interface found.Setting the interface flag of %s to:%d",ifName,value));
				ifInfo->ignore_prefix_flag = value;
				break;		
			}
		}
	}

/*FUNC_EXIT:*/
	if(lock_res == 0)
	{
		pthread_mutex_unlock(&nh_iface_mutex);
	}

	IPLIB_VOID_RETURN(MESSAGE);
}



void nh_parse_ra_options(struct icmp6_hdr* nh_icmp6_hdr,ssize_t nh_icmp6_len,uint32_t ifIndex) 
{

	struct nd_opt_prefix_info *nh_prefix_info;
	struct nh_opt_rec_dns *nh_rec_dns;
	/* The RA options start at the end of the router advert*/
	struct nd_opt_hdr *nh_opt_hdr=NULL;
	size_t nh_rem_pack_len = nh_icmp6_len - sizeof(struct nd_router_advert) ;
	size_t nh_opt_len=0;
	nhInternalEvent *netEvent,*netEventDNSEx=NULL;
	nhRtrAdvt *RtrAdvt = NULL;
	nhIfInfo *ifInfo = NULL;
	struct sockaddr_in6 *sock_in6=NULL;
	int lock_res = -1;
	XNetDNSEventEx *dnsEventEx = NULL;
	char noOfDNSAddr=0,*dnsAddr,dnsCounter=0;
	int32_t l_ret = 0;
	singleLinkedList *l_element = NULL;
	nhRtrAdvt *l_prefix = NULL;

	IPLIB_ENTER (MESSAGE, ("nh_parse_ra_options"));

#ifdef _NETWORK_HELPER_DEBUG
	printf("Size of RA packet:%d size of RA options:%d\n",nh_icmp6_len,nh_rem_pack_len);
#endif
	if(nh_icmp6_len < sizeof(struct nd_router_advert))
	{
		IPLIB_ERROR(("The length of RA is smaller that the size of router advertisment\n"));
		goto FUNC_EXIT;
	}


	nh_opt_hdr = (struct nd_opt_hdr*)((char*)nh_icmp6_hdr +  sizeof(struct nd_router_advert ));

	while((nh_rem_pack_len!=0) &&  (nh_opt_hdr!=NULL))
	{

		nh_opt_len = nh_opt_hdr->nd_opt_len << 3;
#ifdef _NETWORK_HELPER_DEBUG
		printf(" Opt type:%x Len:%d Remaning Len:%d\n",nh_opt_hdr->nd_opt_type,nh_opt_len,nh_rem_pack_len);
#endif
		/*If the length of the remaning packet is less the length of opt*/
		if(nh_rem_pack_len < nh_opt_len) 
		{
			IPLIB_ERROR(("The length of the remaning packet is less that the length of RA opt\n"));
			goto FUNC_EXIT;
		}

		if(nh_rem_pack_len == 0)
		{
			IPLIB_MESSAGE(("All RA options are processed\n"));
			goto FUNC_EXIT;
		}
		if (nh_opt_hdr->nd_opt_type == ND_OPT_RDNSS)
		{
			nh_rec_dns = (struct nh_opt_rec_dns*)nh_opt_hdr;

			/* Please refer to RFC 6106. Section 5.1*/		
			noOfDNSAddr = (nh_rec_dns->nh_opt_rec_dns_len - 1)/2;
			
			IPLIB_MESSAGE(("No of DNS address present in the RA with the same lifetime is:%d\n",noOfDNSAddr));

			for(dnsCounter=0;dnsCounter<noOfDNSAddr;dnsCounter++)
			{
				/*This is the old DNS event structure. This functionality has been 
				deprecated and will be removed in the later version of Network Helper*/
				netEvent = (nhInternalEvent *) IPLIB_MALLOC (sizeof (nhInternalEvent));
				if (netEvent == NULL)
				{
					IPLIB_ERROR (("Could not Allocate Memory for netEvent"));
					goto FUNC_EXIT;	
				}

				memset(netEvent,0,sizeof(nhInternalEvent));

				/*Populate the DNS Event Structure*/
				netEvent->event = XNET_EVENT_AUTOCONF_DNS_RECEIVED;
				sock_in6 = (struct sockaddr_in6*)&netEvent->eventInfo.dnsAddress;
				sock_in6->sin6_family = AF_INET6;
				dnsAddr = ((char*)&nh_rec_dns->nh_opt_rec_dns_address);
				dnsAddr += sizeof(struct in6_addr)*dnsCounter;
				memcpy((struct in6_addr*)&sock_in6->sin6_addr,dnsAddr,sizeof(struct in6_addr) ); 

				IPLIB_MESSAGE(("DNS Address Received in RA Opts:"));
#ifdef _NETWORK_HELPER_DEBUG
				print_in6_address((struct in6_addr*)&sock_in6->sin6_addr);
#endif
				/* Post it to the event Queue*/
				nh_dispatchMsg (netEvent);
			}

			/* Updating the new XNetDNSEventEx structure */
			if(netEventDNSEx == NULL)
			{
				netEventDNSEx = (nhInternalEvent*) IPLIB_MALLOC(sizeof(nhInternalEvent));
				if (netEventDNSEx == NULL)
				{
					IPLIB_ERROR (("Could not Allocate memory for netEventDNSEx\n"));
					goto FUNC_EXIT;
				}

				memset(netEventDNSEx,0,sizeof(nhInternalEvent));

				/*Set the New Extended DNS structure*/
				netEventDNSEx->event = XNET_EVENT_AUTOCONF_DNS_RECEIVED_EX; 
			}

			dnsEventEx = &netEventDNSEx->eventInfo.dnsEventEx;

			for(dnsCounter=0;dnsCounter<noOfDNSAddr;dnsCounter++)
			{
				/* We only process 3 DNS Addresses. Therefore, we report only the first three DNS Entries received in RA.*/
				if(dnsEventEx->dnsEntryCount == 3)
				{
					IPLIB_ERROR(("Router Advertisement has more than 3 DNS Addresses\n"));
				}	
				else
				{
					/* Update the DNS addresses in the new DNSEventEx structure. We update all the DNS entries in the Structure
					and send them at the end of this function.*/
					dnsEventEx->DNSEntry[dnsEventEx->dnsEntryCount].lifetime = ntohl(nh_rec_dns->nh_opt_rec_dns_lifetime);
					sock_in6 = (struct sockaddr_in6*)&dnsEventEx->DNSEntry[dnsEventEx->dnsEntryCount].address;
					sock_in6->sin6_family = AF_INET6;
					dnsAddr = ((char*)&nh_rec_dns->nh_opt_rec_dns_address); 
					dnsAddr += sizeof(struct in6_addr)*dnsCounter;
					memcpy((struct in6_addr*)&sock_in6->sin6_addr,dnsAddr,sizeof(struct in6_addr));
					dnsEventEx->dnsEntryCount++;
					IPLIB_MESSAGE(("%d DNS addresses updated in the DNS Address Ex structure:",dnsEventEx->dnsEntryCount));
#ifdef _NETWORK_HELPER_DEBUG
					print_in6_address((struct in6_addr*)&sock_in6->sin6_addr);
#endif
				}
			}
		}
		else if (nh_opt_hdr->nd_opt_type == ND_OPT_PREFIX_INFORMATION) 
		{
			nh_prefix_info  = (struct nd_opt_prefix_info*)nh_opt_hdr;
			ifInfo = NULL;
			RtrAdvt = NULL;

			lock_res = pthread_mutex_lock (&nh_iface_mutex);
			if (lock_res != 0)
			{
				IPLIB_ERROR (("Could not lock mutex.lock_res=%d \n",lock_res));
				goto FUNC_EXIT;	
			}

			GET_ELEMENT_FROM_LIST_BY_VALUE(ifIndex,nh_interfaces_head,nhIfInfo,ifInfo,ifIndex);
			if(ifInfo == NULL)
			{	
				IPLIB_ERROR(("Could not the interface for the router Advertisement is received"));
		        pthread_mutex_unlock(&nh_iface_mutex);
				goto FUNC_EXIT;	
			}

			/* Ignore the prefix is IGNORE_PREFIX_FLAG is set*/
			if(ifInfo->ignore_prefix_flag == NH_AUTOCONF_IGNORE_PREFIX_ENABLED)
			{
				IPLIB_MESSAGE(("The Ignore Prefix flag is set for :%s\n",ifInfo->ifName));
		        pthread_mutex_unlock(&nh_iface_mutex);
				goto LOOP_EXIT; 
			}


			IPLIB_MESSAGE(("Router Advertisement is received on the interface:%s\n",&ifInfo->ifName));

			if(ifInfo->nh_prefix_head)
			{
				l_element = ifInfo->nh_prefix_head;
				while (NULL != l_element)
				{
					l_prefix = (nhRtrAdvt *)l_element->data;
					if(memcmp(&l_prefix->prefix,&nh_prefix_info->nd_opt_pi_prefix,sizeof(struct in6_addr)) == 0)
				{
						IPLIB_MESSAGE(("The prefix from the RA is already known\n"));
						//RtrAdvt = ifInfo->RtrAdvt;
						RtrAdvt = l_prefix;
						break;
				}
					l_element = l_element->next;
			}		

			}		
			if (NULL == RtrAdvt)
			{
				/* Cache the Router Advertisement Internal sturcture and
				   update the global interface structure for this interface */
				RtrAdvt =(nhRtrAdvt*)IPLIB_MALLOC(sizeof(nhRtrAdvt)); 
				if (RtrAdvt == NULL)
				{
					IPLIB_ERROR (("Could not Allocate Memory for RtrAdvt"));
		            pthread_mutex_unlock(&nh_iface_mutex);
					goto FUNC_EXIT; 
				}
				/*Update the Interface structure with RA information*/
				ADD_ELEMENT_TO_LIST(RtrAdvt, ifInfo->nh_prefix_head, l_ret);
				if (0 != l_ret)
			{
					IPLIB_ERROR (("Could not Allocate Memory for RtrAdvt node"));
		        pthread_mutex_unlock(&nh_iface_mutex);
				goto FUNC_EXIT;	
			}
			}

			memset(RtrAdvt,0,sizeof(nhRtrAdvt));
			memcpy(&RtrAdvt->prefix,&nh_prefix_info->nd_opt_pi_prefix,sizeof(struct in6_addr));
			RtrAdvt->prefix_length = nh_prefix_info->nd_opt_pi_prefix_len; 
			RtrAdvt->preferred_lifetime = ntohl(nh_prefix_info->nd_opt_pi_preferred_time);	
			RtrAdvt->valid_lifetime = ntohl(nh_prefix_info->nd_opt_pi_valid_time);

			if (0U == RtrAdvt->valid_lifetime)
			{
#ifdef _NETWORK_HELPER_DEBUG
				IPLIB_MESSAGE(("Deleting RtrAdvt to the interface ifIndex:%d\n",ifIndex));
#endif
				REMOVE_ELEMENT_FROM_LIST_BY_ELEMENT(ifInfo->nh_prefix_head, nhRtrAdvt, RtrAdvt);
			}
			else
			{
#ifdef _NETWORK_HELPER_DEBUG
				IPLIB_MESSAGE(("Adding RtrAdvt to the interface ifIndex:%d\n",ifIndex));
#endif
			}

#ifdef _NETWORK_HELPER_DEBUG
			printf("Adding RtrAdvt to the interface ifIndex:%d\n",ifIndex);
			IPLIB_MESSAGE(("Prefix Received in RA Opts:"));
			print_nd_opt_prefix_info(nh_prefix_info);
			printf("\nPrinting the interface/address list after adding RA\n");
			print_Interface_address_list();
#endif
		    pthread_mutex_unlock(&nh_iface_mutex);
		}
		else
		{
			/*MISRA HAPPY*/
		}
LOOP_EXIT:
		nh_rem_pack_len = nh_rem_pack_len - nh_opt_len; 
		nh_opt_hdr = (struct nd_opt_hdr*)((uint8_t*)nh_opt_hdr + nh_opt_len); 
	}
FUNC_EXIT:
	/*If this structure is allocated, this implies that we need to post the event*/
	if(netEventDNSEx)
	{
#ifdef _NETWORK_HELPER_DEBUG
		printf("Posting the DNS Extended Event\n");
		print_DNSEventEx(&netEventDNSEx->eventInfo.dnsEventEx);	
#endif
		/* Post it to the event Queue*/
		nh_dispatchMsg (netEventDNSEx);

	}

	IPLIB_VOID_RETURN (MESSAGE);
}

char nh_get_proc_value(char const * proc_entry,uint32_t *value)
{
	int proc_fd,ret;
	char buffer[MAX_PROC_ENTRY_READ_BUF];

	IPLIB_ENTER (MESSAGE, ("nh_get_proc_value"));

	*value = 0;

#ifdef _NETWORK_HELPER_DEBUG
	printf("Reading proc value for the proc_entry:%s\n",proc_entry);
#endif

	proc_fd = open(proc_entry,O_RDONLY); 
	if(proc_fd<0)
	{
		IPLIB_ERROR(("Could not open the proc entry"));
		IPLIB_RETURN (MESSAGE, -1);
	}

	if((ret=read(proc_fd,buffer,MAX_PROC_ENTRY_READ_BUF))<=0)
	{
		IPLIB_ERROR(("Could not read the proc entry"));	
		IPLIB_RETURN (MESSAGE, -1);
	}

	*value = atoi((const char*)buffer);
	close(proc_fd);

#ifdef _NETWORK_HELPER_DEBUG
	printf("Value read from the proc file system:%d\n",*value);
#endif
	IPLIB_RETURN (MESSAGE, 0);
}

char nh_add_address_entry_to_interfaces_list(nh_address *address,nhIfInfo *ifInfo)
{
	int ret;
	IPLIB_ENTER (MESSAGE, ("nh_add_address_entry_to_interfaces_list"));

#ifdef _NETWORK_HELPER_DEBUG
	printf("Adding address ");
	print_in6_address((struct in6_addr*)&(((struct sockaddr_in6*)&address->address)->sin6_addr));
	printf("to the interface:%s\n",ifInfo->ifName);
#endif
	ADD_ELEMENT_TO_LIST(address,ifInfo->nh_address_head,ret);
	IPLIB_RETURN(MESSAGE,ret);
}

char nh_get_address_entry_from_interfaces_list(char type,void const *nh_addr,nh_address **address,nhIfInfo **ifInfo)
{

	int no_of_interfaces,counter,no_of_addresses,counter2,lock_res;

	IPLIB_ENTER (MESSAGE, ("nh_get_address_entry_from_interfaces_list"));

	/*Check if the mutex is alread locked by the calling function*/

	lock_res = pthread_mutex_lock (&nh_iface_mutex);
	if (lock_res != 0)
	{
		IPLIB_ERROR (("Could not lock mutex.lock_res=%d \n",lock_res));
		IPLIB_RETURN(MESSAGE,-1);
	}

	GET_LIST_SIZE (nh_interfaces_head, no_of_interfaces);

	IPLIB_INFO (("No of interfaces availble :%d\n", no_of_interfaces));
	for (counter = 1; counter <= no_of_interfaces; counter++)
	{
		GET_ELEMENT_FROM_LIST_BY_INDEX (counter, nh_interfaces_head, *ifInfo,nhIfInfo);
		IPLIB_MESSAGE (("Interface Retrieved from the interface list:%s for Interface counter:%d \n", (*ifInfo)->ifName, (*ifInfo)->ifIndex));
#ifdef _NETWORK_HELPER_DEBUG
		printf("Followig Interface/address entry is to be queried:");
		print_nhIfInfo(*ifInfo);
#endif
		GET_LIST_SIZE((*ifInfo)->nh_address_head,no_of_addresses);
		for(counter2=1;counter2<=no_of_addresses;counter2++)
		{
			GET_ELEMENT_FROM_LIST_BY_INDEX (counter2, (*ifInfo)->nh_address_head,(*address),nh_address);
			if((type == AF_INET) && (((struct sockaddr_in*)&(*address)->address)->sin_family == AF_INET))
			{
				if(!memcmp(&(((struct sockaddr_in*)&(*address)->address)->sin_addr),(struct in_addr *)nh_addr,sizeof(struct in_addr)))
				{
					pthread_mutex_unlock(&nh_iface_mutex);
					/*Entry found.Structures are udpated*/
					IPLIB_RETURN (MESSAGE, 0);
				}	

			}
			else if((type == AF_INET6) && (((struct sockaddr_in6*)&(*address)->address)->sin6_family == AF_INET6))
			{
				if(!memcmp(&(((struct sockaddr_in6*)&(*address)->address)->sin6_addr),(struct in6_addr *)nh_addr,sizeof(struct in6_addr)))
				{
#ifdef _NETWORK_HELPER_DEBUG
					printf("Followig Interface/address entry corresponds the address:");
					print_in6_address((struct in6_addr*)nh_addr);
					printf("\n"); 
					print_nhIfInfo(*ifInfo);

#endif
					pthread_mutex_unlock(&nh_iface_mutex);
					/*Entry found.Structures are udpated*/
					IPLIB_RETURN (MESSAGE, 0);
				}	
			}
			else
			{
				/*MISRA HAPPY*/
			}
		}								
	}
	/*Entry not found*/
	*address = NULL;
	*ifInfo = NULL;
	pthread_mutex_unlock(&nh_iface_mutex);
	IPLIB_RETURN (MESSAGE, -1);
}

void nh_remove_address_from_interface_list(const nh_address *address,nhIfInfo *ifInfo)
{

	int no_of_address,counter;
	nh_address *search_address;

	IPLIB_ENTER (MESSAGE, ("nh_remove_address_from_interface_list"));

	GET_LIST_SIZE (ifInfo->nh_address_head, no_of_address);

	IPLIB_MESSAGE(("No of addresses present on the interface %s is:%d\n",ifInfo->ifName,no_of_address));
	for (counter = 1; counter <= no_of_address; counter++)
	{
		GET_ELEMENT_FROM_LIST_BY_INDEX (counter, ifInfo->nh_address_head,search_address,nh_address);
		if(search_address == address)
		{
			IPLIB_MESSAGE(("Found the address which should be removed from the interface list\n"));
			REMOVE_ELEMENT_FROM_LIST_BY_INDEX(counter,ifInfo->nh_address_head);
			break;
		}
	}

#ifdef _NETWORK_HELPER_DEBUG
	printf("Printing The Interface/address after deleting address:\n");
	print_Interface_address_list();
	printf("\n");
#endif
	IPLIB_VOID_RETURN(MESSAGE);	
}

char nh_dispatch_addressMsg(uint32_t event,const nh_address *address,const nhIfInfo *ifInfo)
{
	nhInternalEvent *netEvent;
	XNetIpAddress *netIPAddress;


	IPLIB_ENTER (MESSAGE, ("nh_dispatch_addressMsg"));

#ifdef _NETWORK_HELPER_DEBUG
	if(address == NULL)
		printf("nh_address is null \n");
	if(ifInfo == NULL)
		printf("ifInfo is null\n");
#endif


	/*Populate the netEvent Structure and send it*/
	netEvent = (nhInternalEvent *) IPLIB_MALLOC (sizeof (nhInternalEvent));
	if (netEvent == NULL)
	{
		IPLIB_ERROR (("Could not Allocate Memory for netEvent"));
		IPLIB_RETURN (MESSAGE, -1);
	}

	memset(netEvent,0,sizeof(nhInternalEvent));

	/*Populate the IP Address Added Event Structure with state set to tentative.Then dispatch it*/
	netEvent->event = event; 

	netIPAddress = &netEvent->eventInfo.ipEvent.ipAddress;
	memcpy(&netEvent->eventInfo.ipEvent.ifName,&ifInfo->ifName,sizeof(XNetIfName));

	memcpy(&netIPAddress->address,&address->address,sizeof(struct sockaddr_storage)); 
	
	netIPAddress->prefixLength = address->prefix_length;  
	netIPAddress->flags = address->flags; 
	netIPAddress->state = address->state; 
	netIPAddress->lifetimes.preferred = address->preferred_lifetime; 
	netIPAddress->lifetimes.valid = address->valid_lifetime;

	nh_dispatchMsg(netEvent);
	IPLIB_RETURN (MESSAGE, 0);
}

char  nh_add_address_from_interface_ipAddr(nh_address **address,nhIfInfo **ifInfo,uint32_t ifIndex,const XNetIpAddress * const ifIpAddress)
{
	int no_of_interfaces,counter,lock_res;

	IPLIB_ENTER (MESSAGE, ("nh_add_address_from_interface_ipAddr"));

	lock_res = pthread_mutex_lock (&nh_iface_mutex);
	if (lock_res != 0)
	{
		IPLIB_ERROR (("Could not lock mutex.lock_res=%d \n",lock_res));
		IPLIB_RETURN(MESSAGE,-1);
	}

	GET_LIST_SIZE (nh_interfaces_head, no_of_interfaces);
	for (counter = 1; counter <= no_of_interfaces; counter++)
	{
		GET_ELEMENT_FROM_LIST_BY_INDEX (counter, nh_interfaces_head,*ifInfo,nhIfInfo);

		if(ifIndex == (*ifInfo)->ifIndex)
		{

#ifdef _NETWORK_HELPER_DEBUG
			IPLIB_MESSAGE(("Found the interface:%s for adding the address:",(*ifInfo)->ifName));
			printSockAddr_st(&ifIpAddress->address);
#endif

			*address =(nh_address*) IPLIB_MALLOC(sizeof(nh_address));

			if(*address == NULL)
			{
				IPLIB_ERROR(("Could not allocate memory for address structure\n"));
				pthread_mutex_unlock(&nh_iface_mutex);	
				IPLIB_RETURN(MESSAGE,-1);
			} 		

			memset(*address,0,sizeof(nh_address));
			memcpy(&(*address)->address,&ifIpAddress->address,sizeof(struct sockaddr_storage));
			(*address)->prefix_length = ifIpAddress->prefixLength;
			(*address)->preferred_lifetime = ifIpAddress->lifetimes.preferred;
			(*address)->valid_lifetime = ifIpAddress->lifetimes.valid;
			(*address)->flags = ifIpAddress->flags | XNET_IP_ADDRESS_FLAG_STATE;

			if((((struct sockaddr*)&(*address)->address)->sa_family) == AF_INET)
			{
				/*If IPv4 State is normal*/
				(*address)->state = XNET_IP_ADDRESS_STATE_NORMAL; 
			}
			else if((((struct sockaddr*)&(*address)->address)->sa_family) == AF_INET6)
			{
				/*State can either be tentative,duplicated ,normal or deprecated for IPv6*/
				(*address)->state = NH_IP_ADDRESS_STATE_BEFORE_TENTATIVE;
			}
			else
			{
				/*MISRA HAPPY*/
			}
			(*address)->type =  NH_ADDR_TYPE_STATIC ;	
			if(nh_add_address_entry_to_interfaces_list(*address,*ifInfo)<0)
			{
				IPLIB_ERROR(("Could not add address entry to the interface list\n"));
				IPLIB_FREE(*address);
				pthread_mutex_unlock(&nh_iface_mutex);	
				IPLIB_RETURN (MESSAGE, -1);
			}
			else
			{
				IPLIB_MESSAGE(("Address Successfully added to the Address list\n"));
#ifdef _NETWORK_HELPER_DEBUG
				print_Interface_address_list();
#endif
				pthread_mutex_unlock(&nh_iface_mutex);	
				IPLIB_RETURN (MESSAGE, 0);
			}
		}
	}

	pthread_mutex_unlock(&nh_iface_mutex);	
	IPLIB_RETURN (MESSAGE, -1);
}

/*If Failure happens because of malloc , we return -1 and if failure happens because of no match for this address and RA return -2*/

char nh_populate_address_from_rtrAdvt(nh_address **address,const struct in6_addr *nh_in6_addr,uint32_t ifIndex,nhIfInfo **ifInfo)
{
	nhRtrAdvt *l_prefix = NULL;
        singleLinkedList *l_element = NULL;

	IPLIB_ENTER (MESSAGE, ("nh_populate_address_from_rtrAdvt"));

	GET_ELEMENT_FROM_LIST_BY_VALUE(ifIndex,nh_interfaces_head,nhIfInfo,(*ifInfo),ifIndex);

	if(!(*ifInfo))		
	{
		IPLIB_MESSAGE(("Could not find the interface structure id:%d\n",ifIndex));
		IPLIB_RETURN(MESSAGE,-1);
	}

#ifdef _NETWORK_HELPER_DEBUG
	IPLIB_MESSAGE(("The Interface on which address is populated is:%s and the address is:",(*ifInfo)->ifName));
	print_in6_address(nh_in6_addr);
	printf("\n");
#endif

	if((*ifInfo)->nh_prefix_head)
	{
#ifdef _NETWORK_HELPER_DEBUG
		IPLIB_MESSAGE(("The prefix received by Router Advertisement on the interface \"%s\" are:", (*ifInfo)->ifName));
		print_rtrAdvt((*ifInfo)->nh_prefix_head);
#endif
		l_element = (*ifInfo)->nh_prefix_head;
		while (NULL != l_element)
		{
			l_prefix = (nhRtrAdvt *)l_element->data;
			if ((NULL != l_prefix) && (!memcmp(nh_in6_addr,&l_prefix->prefix,(l_prefix->prefix_length)/8)))
	{
#ifdef _NETWORK_HELPER_DEBUG
				IPLIB_MESSAGE(("The following prefix has matched the address:"));
				print_in6_address(&l_prefix->prefix);
		printf("\n");
				IPLIB_MESSAGE(("prefix_length:%d\n",l_prefix->prefix_length));
				IPLIB_MESSAGE(("preferred_lifetime:%d\n",l_prefix->preferred_lifetime));
				IPLIB_MESSAGE(("valid_lifetime:%d\n",l_prefix->valid_lifetime));
#endif
				break;
			}
			l_element = l_element->next;
		}
	}
	else
	{
#ifdef _NETWORK_HELPER_DEBUG
		IPLIB_MESSAGE(("No Prefix received in Router Advertisement on the Interface \"%s\"\n ", (*ifInfo)->ifName));
#endif
	}

	if (NULL != l_prefix)
	{
		/* This is  a Router Advertisement Address */
		IPLIB_MESSAGE(("Creating Address entry for Autoconf Address:"));
#ifdef _NETWORK_HELPER_DEBUG
		print_in6_address(nh_in6_addr);
		printf("\n");
#endif
		*address = (nh_address*)malloc(sizeof(nh_address));

		if(*address == NULL)	
		{
			IPLIB_ERROR(("Could not allocate memory for nh_address"));
			IPLIB_RETURN(MESSAGE,-1);	
		}

		memset(*address,0,sizeof(nh_address));
		/* Since we do not have an structure for this.Populating it.*/
		((struct sockaddr_in6*)&(*address)->address)->sin6_family = AF_INET6;

		memcpy((struct in6_addr*)&(((struct sockaddr_in6*)&(*address)->address)->sin6_addr),nh_in6_addr,sizeof(struct in6_addr)); 
		(*address)->prefix_length = l_prefix->prefix_length;
		(*address)->preferred_lifetime = l_prefix->preferred_lifetime;
		(*address)->valid_lifetime= l_prefix->valid_lifetime;
		(*address)->flags = XNET_IP_ADDRESS_FLAG_STATE | XNET_IP_ADDRESS_FLAG_LIFETIMES; 
		(*address)->type = NH_ADDR_TYPE_AUTOCONF; 
		(*address)->state = XNET_IP_ADDRESS_STATE_TENTATIVE;

		/*Add the ADDRESS to the interface list*/
		if(nh_add_address_entry_to_interfaces_list(*address,(*ifInfo))<0)
		{
			IPLIB_ERROR(("Could not Add element to the list\n"));
			IPLIB_FREE(*address);
		}
		else
		{
			IPLIB_MESSAGE(("Successfully added address to the Interface list\n"));
#ifdef _NETWORK_HELPER_DEBUG
			print_Interface_address_list();
#endif	
			IPLIB_RETURN(MESSAGE,0);
		}

	}
	IPLIB_RETURN(MESSAGE,-2);	
}

char nh_find_interface_from_NA(struct in6_addr* nh_in6_addr,uint32_t *ifIndex)
{
	int counter,no_of_interfaces,entry_found = ENTRY_ABSENT,no_of_address;
	int address_counter;
	nhIfInfo *ifInfo= NULL;
	char res=-1;
	nh_address *address = NULL;
	struct in6_addr *linklocal_address = NULL;
	nhRtrAdvt *l_prefix = NULL;
        singleLinkedList *l_element = NULL;

	IPLIB_ENTER (MESSAGE, ("nh_find_interface_from_NA"));

	GET_LIST_SIZE (nh_interfaces_head, no_of_interfaces);

	IPLIB_INFO (("No of interfaces availble :%d\n",no_of_interfaces));

	for (counter = 1; counter <= no_of_interfaces; counter++)
	{
		GET_ELEMENT_FROM_LIST_BY_INDEX (counter,nh_interfaces_head,ifInfo, nhIfInfo);
		IPLIB_MESSAGE (("Interface Retrieved from the interface list:%s for counter:%d and mtu:%d\n", ifInfo->ifName, counter, ifInfo->mtu));

		if(ifInfo->nh_prefix_head)
		{
			l_element = ifInfo->nh_prefix_head;
			while (NULL != l_element)
			{
				l_prefix = (nhRtrAdvt *)l_element->data;
				if ((NULL != l_prefix) && (!memcmp(nh_in6_addr,&l_prefix->prefix,(l_prefix->prefix_length)/8)))
				{
	#ifdef _NETWORK_HELPER_DEBUG
					IPLIB_MESSAGE(("The following prefix has matched the address:"));
					print_in6_address(&l_prefix->prefix);
					printf("\n");
					IPLIB_MESSAGE(("On interface %s :", ifInfo->ifName));
					IPLIB_MESSAGE(("prefix_length:%d\n",l_prefix->prefix_length));
					IPLIB_MESSAGE(("preferred_lifetime:%d\n",l_prefix->preferred_lifetime));
					IPLIB_MESSAGE(("valid_lifetime:%d\n",l_prefix->valid_lifetime));
	#endif
					break;
				}
				l_element = l_element->next;
			}
			l_prefix = NULL;
		}
		else
		{
			/*MISRA*/
		}

		if (NULL == l_prefix)
		{
			GET_LIST_SIZE (ifInfo->nh_address_head, no_of_address);

			IPLIB_MESSAGE(("The number of addresses present on the Interface %s is:%d\n",&ifInfo->ifName,no_of_address));

			for(address_counter=1;address_counter <=no_of_address; address_counter++)
			{
				GET_ELEMENT_FROM_LIST_BY_INDEX(address_counter,ifInfo->nh_address_head,address,nh_address);
#ifdef _NETWORK_HELPER_DEBUG
				IPLIB_MESSAGE(("Check if the address is linklocal:"));
				print_in6_address((struct in6_addr*)&(((struct sockaddr_in6*)&address->address)->sin6_addr));
				printf("\n");
#endif
				if IN6_IS_ADDR_LINKLOCAL((struct in6_addr*)&(((struct sockaddr_in6*)&address->address)->sin6_addr))
				{
					linklocal_address = (struct in6_addr*)&(((struct sockaddr_in6*)&address->address)->sin6_addr);
#ifdef _NETWORK_HELPER_DEBUG
					IPLIB_MESSAGE(("Found the link local entry for the address on the interface::%s and interface id:%d ",&ifInfo->ifName,ifInfo->ifIndex));
					print_in6_address(linklocal_address);
					printf("\n");
#endif
					if(memcmp(((uint8_t*)linklocal_address)+8,((uint8_t*)nh_in6_addr)+8,8) != 0)
					{
						IPLIB_MESSAGE(("This NA is not meant for us\n"));
						/*goto E_EXIT;*/
						IPLIB_RETURN(MESSAGE,res);
					}
					entry_found = ENTRY_PRESENT;
					*ifIndex = ifInfo->ifIndex;
					res = 0; 
					break;
				}
			}
		}
	}	

/*E_EXIT:*/	
	IPLIB_RETURN(MESSAGE,res);

}


int nh_icmpv6_recv(int nh_icmpv6Socket)
{
	struct icmp6_hdr *nh_icmp6_hdr;
	struct sockaddr_in6 nh_srcAddr;
	struct iovec nh_iovec[1];
	struct msghdr nh_msghdr;
	ssize_t nh_recvLen;
	char res=-1,entry_found=0;
	struct nd_neighbor_advert *nh_icmp6_na;
	struct in6_addr nh_in6_addr;
	nhIfInfo *ifInfo=NULL;
	nh_address *address=NULL;
	uint8_t *nh_packet_buffer;
	int lock_res=-1;
	int inside_loop = 0;

	IPLIB_ENTER (MESSAGE, ("nh_icmpv6_recv"));

	do {
		nh_packet_buffer = IPLIB_MALLOC(NH_MAX_ICMPV6_BUFFER*sizeof(uint8_t));
		if(nh_packet_buffer == NULL)
		{
			IPLIB_ERROR(("Could not Allocate Memory for packet buffer"));
			/*goto NH_ICMPV6_RECV_END;*/
			break;
		}

		#ifdef ENABLE_LP64_SUPPORT
		memset(nh_packet_buffer,0,NH_MAX_ICMPV6_BUFFER*sizeof(uint8_t));
		#else
		memset(nh_packet_buffer,0,sizeof(NH_MAX_ICMPV6_BUFFER*sizeof(uint8_t)));
		#endif

		/* Setup  the iovec structure*/
		nh_iovec[0].iov_base = nh_packet_buffer;
		nh_iovec[0].iov_len = NH_MAX_ICMPV6_BUFFER;

		/* Setup the msghdr strcture*/
		nh_msghdr.msg_iov = nh_iovec;
		nh_msghdr.msg_iovlen = sizeof (nh_iovec) / sizeof (nh_iovec[0]);
		nh_msghdr.msg_name = &nh_srcAddr;
		nh_msghdr.msg_namelen = sizeof (nh_srcAddr);
		nh_msghdr.msg_control = NULL;
		nh_msghdr.msg_controllen = 0; 
		nh_msghdr.msg_flags = 0;

		nh_recvLen = recvmsg(nh_icmpv6Socket,(struct msghdr*)&nh_msghdr,0); 
		if(nh_recvLen <  0)
		{
			IPLIB_ERROR(("Error in recvmsg"));
			/*goto NH_ICMPV6_RECV_END;*/	
			break;
		}

	#ifdef _NETWORK_HELPER_DEBUG
		/* RAW sockets is used here to trap only RA,NA and NS, therefore the type is ICMPV6*/
		printf("Length of the packet received:%d\n",nh_recvLen);		
		printf("ICMPV6 type:%x\n",((struct icmp6_hdr*)nh_packet_buffer)->icmp6_type);
		printf("Family:%d\n",nh_srcAddr.sin6_family);
		printf("Interface Id:%d\n",nh_srcAddr.sin6_scope_id);
		printf("Source Address:");
		print_in6_address(&nh_srcAddr.sin6_addr);
		printf("\n");
	#ifdef DUMP_PACKET
		int counter=0;
		printf("Packet Recieved on the icmpv6 socet:");
		for(counter=0;counter<nh_recvLen;counter++)
			printf("%02x ",nh_packet_buffer[counter] & 0xff);
		printf("\n");
	#endif
	#endif
		/*Check if the length is less that the icmp6_hdr  or if the packet is truncated*/
		if ((nh_recvLen < (ssize_t)sizeof (struct icmp6_hdr)) || (nh_msghdr.msg_flags & MSG_TRUNC)) 
		{
			IPLIB_ERROR(("ICMPV6 packet is smaller that icmp6_hdr or the packet is truncated.\n"));
	#ifdef _NETWORK_HELPER_DEBUG
			printf("msg.flags=%x\n",nh_msghdr.msg_flags);
	#endif
			/*goto NH_ICMPV6_RECV_END;*/ 
			break;
		}

		/*Since the ICMPV6 Packet of RA,NS and NA starts at the same offset which is 54 */
		nh_icmp6_hdr = (struct icmp6_hdr*) ((uint8_t*)nh_packet_buffer );

		switch(nh_icmp6_hdr->icmp6_type)
		{
			case ND_ROUTER_ADVERT:
				IPLIB_MESSAGE(("ND_ROUTER_ADVERT Received"));
	#ifdef _NETWORK_HELPER_DEBUG
				print_ROUTER_ADVERT((void*)nh_icmp6_hdr);
	#endif
	#if 0
				/* Do we need to check if managed/other configuration flag is set before we
				   consider the address*/

				/* The second byte corresponds to the flag in RA*/
				if(icmp6_ra->nd_ra_flags_reserved & ND_RA_FLAG_MANAGED)
					p
					{

					}
				else if(icmp6_ra->nd_ra_flags_reserved & ND_RA_FLAG_OTHER)
				{

				}
	#endif

				/* All the required Router Advertisement information is present in the RA options.Therefore, 
				   parse the  Router Advertisement options. Two options should be processed :prefix information
				   and rddns address.
				   The length of the icmpv6 packet is total received length - offset of ICMPV6*/
				/*Should we ingnore the parsing if IGNORE_PREFIX is set ??*/
				nh_parse_ra_options((struct icmp6_hdr*)nh_icmp6_hdr,nh_recvLen,nh_srcAddr.sin6_scope_id); 

				break;
			case ND_NEIGHBOR_ADVERT:
				IPLIB_MESSAGE(("ND_NEIGHBOR_ADVERT Received "));
	#ifdef _NETWORK_HELPER_DEBUG
				print_NEIGHBOR_ADVERT((void*)nh_icmp6_hdr);
				printf("\n");	
	#endif
				nh_icmp6_na = (struct nd_neighbor_advert*) nh_icmp6_hdr;
				memcpy(&nh_in6_addr,&nh_icmp6_na->nd_na_target,sizeof(struct in6_addr));


				/*Find the address from the state and update the list */

				if(nh_get_address_entry_from_interfaces_list(AF_INET6,(void*)&nh_in6_addr,&address,&ifInfo) == 0)
				{
					entry_found = ENTRY_PRESENT;

					if(address->state == NH_IP_ADDRESS_STATE_BEFORE_TENTATIVE) 
					{
						IPLIB_MESSAGE(("Received A neighbour advertisement for a static address:\n"));
	#ifdef _NETWORK_HELPER_DEBUG
						print_in6_address(&nh_in6_addr);
	#endif
						/*Send the IPAddress Added event and
						  IP Address Params modified event with the duplicated flag set*/
						address->state = XNET_IP_ADDRESS_STATE_TENTATIVE;

						/*Post the IP Address Added Event*/
						if(nh_dispatch_addressMsg(XNET_EVENT_IPADDRESS_ADDED,address,ifInfo) != 0)
						{
							IPLIB_ERROR(("Could not dispatch the IP Address Event"));
							/*goto NH_ICMPV6_RECV_END;*/
							inside_loop++;
							break;
						}

						address->state = XNET_IP_ADDRESS_STATE_DUPLICATED;

						/*Post the IP Address Duplicated Event*/
						if(nh_dispatch_addressMsg(XNET_EVENT_IPADDRESS_DELETED,address,ifInfo) != 0)
						{
							IPLIB_ERROR(("Could not dispatch the IP Address Event"));
							/*goto NH_ICMPV6_RECV_END;*/	
							inside_loop++;
							break;
						}
				
						lock_res = pthread_mutex_lock (&nh_iface_mutex);
						if (lock_res != 0)
						{
							IPLIB_ERROR (("Could not lock mutex.lock_res=%d \n",lock_res));
							/*goto NH_ICMPV6_RECV_END;*/
							inside_loop++;
							break;							
						}

						REMOVE_ELEMENT_FROM_LIST_BY_ELEMENT(ifInfo->nh_address_head,nh_address,address);
	#ifdef _NETWORK_HELPER_DEBUG
						printf("Printing the list of addresses after deleting the duplicated address:\n");
						print_address_list(ifInfo->nh_address_head);
	#endif

					}			
					else	
					{
						IPLIB_ERROR(("Received a duplicate neighbour advertisement for the address:"));
	#ifdef _NETWORK_HELPER_DEBUG
						print_in6_address(&nh_in6_addr);
	#endif

					}	
				}

				if(entry_found == ENTRY_ABSENT)
				{
					uint32_t ifIndex;

					/*In case of NA, the Interface ID is not received, therefore check for the RA and the address generation*/

					if(nh_find_interface_from_NA(&nh_in6_addr,&ifIndex)<0)
					{
						IPLIB_MESSAGE(("Error occured or This NA is not meant for us\n" ));
						/*goto NH_ICMPV6_RECV_END;*/
						inside_loop++;
							break;
					}

					/*Send the IPAddress Added Event and IP Address Modified Event with the state set to duplicated */
					if(nh_populate_address_from_rtrAdvt(&address,&nh_in6_addr,ifIndex,&ifInfo) <0)
					{
						IPLIB_ERROR(("Could not relate this address as either static or Autoconf \n"));
						/*goto NH_ICMPV6_RECV_END;*/
						inside_loop++;
							break;
					}

					IPLIB_MESSAGE(("This is the case when NA is received Autoconf Address\n"));

					if(nh_dispatch_addressMsg(XNET_EVENT_IPADDRESS_ADDED,address,ifInfo) != 0)
					{
						IPLIB_ERROR(("Could not dispatch the IP Address Event"));
						REMOVE_ELEMENT_FROM_LIST_BY_ELEMENT(ifInfo->nh_address_head,nh_address,address);
						/*goto NH_ICMPV6_RECV_END;*/	
						inside_loop++;
							break;
					}

					address->state = XNET_IP_ADDRESS_STATE_DUPLICATED;

					/*Post the IP Address Duplicated Event*/
					if(nh_dispatch_addressMsg(XNET_EVENT_IPADDRESS_DELETED,address,ifInfo) != 0)
					{
						IPLIB_ERROR(("Could not dispatch the IP Address Event"));
						REMOVE_ELEMENT_FROM_LIST_BY_ELEMENT(ifInfo->nh_address_head,nh_address,address);
						/*goto NH_ICMPV6_RECV_END;*/	
						inside_loop++;
							break;
					}

					REMOVE_ELEMENT_FROM_LIST_BY_ELEMENT(ifInfo->nh_address_head,nh_address,address);
	#ifdef _NETWORK_HELPER_DEBUG
					printf("Printing the list of addresses after deleting the duplicated address:\n");
					print_address_list(ifInfo->nh_address_head);
	#endif
				}

				break;
			default:
				IPLIB_ERROR(("INVALID ICMPV6 PACKET\n"));
				break;
		}
		if(inside_loop) {
			break;
		}
		res = 0;
	}while(0);
	
/*NH_ICMPV6_RECV_END:*/
	if(nh_packet_buffer != NULL)
	{
		IPLIB_FREE(nh_packet_buffer);
	}

	if(lock_res == 0)
	{
		pthread_mutex_unlock(&nh_iface_mutex);
	}

	IPLIB_RETURN(MESSAGE,res);

}

/**
 *   @brief network helper thread function
 *
 *   This function is the core of the network helper. 
 *   
 *   This function does the following
 *       - creates netlink socket to receive the kernel messages for the route events
 *       
 *       - creates a termination pipe for the termination notification
 *       
 *       - starts polling for the kernel messages in a loop
 *       
 *       - receives the kernel message if the poll signals
 *       
 *       - checks that the message 
 *       
 *       - calls the function network_parse_and_process_msg to parse and process the received message and goes back to poll
 *       
 *       - comes out of the loop if it receives the termination notification when the client calls network_terminate
 *       
 *       - closes the netlink socket, does some clean up and exits
 */
static	void *
nh_kernel_device_listener_main (void *arg)
{

	int res = -1;
	struct pollfd fds[NO_OF_POLLFDS];
	nl_handle nl_h;
	uint32_t l_groups;
	nhInternalEvent *netEvent = NULL;
	int length;
	int nh_kernel_socket = (-1);
	int nh_icmpv6Socket = (-1);
	nfds_t nfds;
	char is_nh_ipv6_enabled = NH_IPV6_DISABLED;
	char nh_internal_fifo_buffer[NH_INTERNAL_FIFO_BUFFER_SIZE];
	struct stat stat_buf; 
    int nh_thread_status = NH_THREAD_CREATED; /* thread created successfully */
    

	IPLIB_ENTER (MESSAGE, ("nh_kernel_device_listener_main"));
    IPLIB_MESSAGE(("Entered nh_kernel_device_listener_main\n\n"));
	RESET_ERRNO ();

 

#ifdef _NETWORK_HELPER_DEBUG
	{
		struct sched_param thread_sched_param;
		char policy[30];

		memset (&thread_sched_param, 0, sizeof (thread_sched_param));
		pthread_getschedparam (nh_kernel_device_listener_Thread, &res,
				&thread_sched_param);

		memset (policy, 0, sizeof (policy));
		switch (res)
		{
			case SCHED_RR:
				memcpy (policy, "SCHED_RR", strlen ("SCHED_RR"));
				break;
			case SCHED_FIFO:
				memcpy (policy, "SCHED_FIFO", strlen ("SCHED_FIFO"));
				break;
			case SCHED_OTHER:
				memcpy (policy, "SCHED_OTHER", strlen ("SCHED_OTHER"));
				break;
			default:
				memcpy (policy, "UNKNOWN", strlen ("UNKNOWN"));
				break;

		}
		IPLIB_MESSAGE (("Network thread created with policy [%d - %s] : priority [%d]\n", res, policy, thread_sched_param.sched_priority));
	}
#endif

       IPLIB_MESSAGE((" : nh_kernel_device_listener_main :  calling stat\n\n"));
    	/*Check if ipv6 support is avaiable on the platform or not.*/
	res = stat(NH_PATH_IPV6, &stat_buf);
	if (res < 0)
    	{
		is_nh_ipv6_enabled = NH_IPV6_DISABLED;	
    	}
	else
	{
		is_nh_ipv6_enabled = NH_IPV6_ENABLED;
	}

	memset (&nl_h, 0, sizeof (nl_h));
	nl_h.fd = -1;

	/* Cache the nameservers(DNS) entries in the /etc/resolv.conf or /etc/config/resolv.conf .This will be used
	   later for verifying any dns entries updation */

	if (nh_dns_get_servers
			(DNSEntries.DNSaddrs, XNET_DNS_MAX_NAMESERVERS,
			 &DNSEntries.numDNSAddrs) < 0)
	{
		IPLIB_ERROR (("Could not Cache DNS Entries"));
		goto E_EXIT;
	}

    nh_thread_status = NH_THREAD_DNS_INITIALIZED;
    
#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
	print_DNSEntries (&DNSEntries);
#endif

	memset (fds, 0, sizeof (struct pollfd) * NO_OF_POLLFDS);

	gResolvConfPathMacro = nh_resolv_conf_path();

	/*If resolv.conf is not found in /etc or /et/config, create resolv.conf in /etc*/
	if(gResolvConfPathMacro == RESOLV_CONF_NONE)
	{
		IPLIB_INFO(("resolv.conf not found.A resolv.conf will be created in /etc\n"));
		if(nh_create_empty_resolvConf() <0)
		{
			IPLIB_ERROR(("Could not create an empty resolv.conf\n"));
			goto E_EXIT;
		}
		else
		{
			memset(&DNSEntries,0,sizeof(DNSEntries));	
			gResolvConfPathMacro = RESOLV_CONF_IN_ETC;
		}
	}

        nh_thread_status = NH_THREAD_RESOLVE_CONF_CREATED;
    

	/* This structure is completely initialized by IPHelperMsgSocketOpen */

	l_groups =
		(uint32_t) RTMGRP_IPV4_ROUTE | (uint32_t) RTMGRP_IPV6_ROUTE | (uint32_t)
		RTMGRP_IPV4_IFADDR | (uint32_t) RTMGRP_IPV6_IFADDR | (uint32_t)
		RTMGRP_LINK;

	/* create a new socket with the kerenl for receive kernel device notifications */
	if (IPHelperMsgSocketOpen (&nl_h, l_groups) < 0)
	{
		IPLIB_ERROR (("Unexpected error from IPHelperMsgSocketOpen\n"));
		/* errno = -1; / * Don't change errno  * / */
		goto E_EXIT;
	}

	nh_kernel_socket = nl_h.fd;

    nh_thread_status = NH_THREAD_SOCKET_CREATED;
    
	/* create a pipe for termination notifications  and dns event notifications*/
	res = nh_createPipe (nh_internal_fifo_fd);
	if (res != 0)
	{
		IPLIB_ERROR (("Could not create a termination pipe.res:%d errno:%d\n",
					res, errno));
		goto E_EXIT;
	}

    nh_thread_status = NH_THREAD_PIPE_CREATED;
        
	IPLIB_MESSAGE (("Open internal pipe on fd[r]:%d, fd[w]:%d\n",
				nh_internal_fifo_fd[READ_FD],
				nh_internal_fifo_fd[WRITE_FD]));

	if(is_nh_ipv6_enabled == NH_IPV6_ENABLED)
	{

		/* Create a raw socket to trap the Router Advertisement,Neighbour Solicitation and Neighbour Advertisement.
		   This can listen on all the interfaces.*/
		res = nh_createICMPV6Socket(&nh_icmpv6Socket);
		if (res != 0)
		{
			IPLIB_ERROR (("Could not create a icmpv6 socket.res:%d errno:%d\n",
						res, errno));
			goto E_EXIT;
		}
		
	}

    nh_thread_status = NH_THREAD_ICMP_SOCKET_CREATED;
        
	IPLIB_MESSAGE (("Open icmpv6 Socket on fd:%d\n",nh_icmpv6Socket));

	fds[NH_NETLINK_SOCKET].fd = nh_kernel_socket;
	fds[NH_NETLINK_SOCKET].events = POLLIN;

	/* set pollfd for termination notifications and dns events */
	fds[NH_INTERNAL_FD].fd = nh_internal_fifo_fd[READ_FD];
	fds[NH_INTERNAL_FD].events = POLLIN;

	if(is_nh_ipv6_enabled == NH_IPV6_ENABLED)
	{
		/*set pollfd for trapping the RA,NA and NS*/
		fds[NH_ICMPV6_FD].fd = nh_icmpv6Socket;
		fds[NH_ICMPV6_FD].events = POLLIN;
	}

	/* the next while block is an endless loop. It is used for:
	   1. recieving and handle kernel notifications.
	   2. breaking the loop when there is data written on the internal fifo.
	   The internal fifo receives notification when either dns events are 
	   updated or this thread should be terminated
	   This is being done by polling on the file descriptors */

	if(is_nh_ipv6_enabled == NH_IPV6_ENABLED)
	{
		nfds = NO_OF_POLLFDS;
	}
	else
	{
		nfds = NO_OF_POLLFDS_IPV6_DISABLED;
	}
	nh_poll_timeout = POLL_TIMEOUT; 


    nh_thread_status = NH_THREAD_INITIALIZED;
    /* good to go. Notify that the thread is created successfully and initalized */
    (* (int *)arg) = (int)nh_thread_status; /* notify parent */

	/*Inform parent that child is done with baseic setup*/
    IPLIB_MESSAGE((" nh_kernel_device_listener_main\n\n : calling sem_post"));
	if(sem_post(&nh_thread_sem) < 0)
	{
	    IPLIB_ERROR(("Releasing the semaphore failed"));	
	}
    
	while (1)
	{
		/* set fds for socket notifications to 0 */
		fds[NH_NETLINK_SOCKET].revents = 0;
		fds[NH_INTERNAL_FD].revents = 0;

		if(is_nh_ipv6_enabled == NH_IPV6_ENABLED)
		{
			fds[NH_ICMPV6_FD].revents = 0;
		}

		IPLIB_TRACE(("Polling  for events in Network Helper..."));

		res = poll (fds, nfds , nh_poll_timeout);

		if (res == 0)
		{
			continue;
		}
		else if (res == -1)
		{
			IPLIB_ERROR (("Network Thread poll failed.errno:%d\n", errno));
			break;
		}
		else
		{
			/*MISRA HAPPY*/
		}

		if((is_nh_ipv6_enabled == NH_IPV6_ENABLED) && (((unsigned short)fds[NH_ICMPV6_FD].revents) & POLLIN))
		{
			if(nh_icmpv6_recv(nh_icmpv6Socket)<0)
			{
				IPLIB_MESSAGE(("nh_icmpv6_recv posted an ERROR or an unwanted event received!!\n"));
			}
		}


		if (fds[NH_NETLINK_SOCKET].revents & POLLIN)
		{
			netEvent = (nhInternalEvent *) IPLIB_MALLOC (sizeof (nhInternalEvent));
			if (netEvent == NULL)
			{
				IPLIB_ERROR (("Could not Allocate Memory for netEvent"));
				break;
			}
			memset(netEvent,0,sizeof(nhInternalEvent));
			/* If the api nh_receive_kernel_event() is successful (i.e., valid event) the netEvent variable would be added to the linked list.If there is a failure, we are freeing the memory allocated to this member */

			if (nh_receive_kernel_event (&nl_h, netEvent) == -1)
			{
				/*The receive can fail because even if the message is ignored.Therefore printing it as a MESSAGE rather than error*/
				IPLIB_MESSAGE (("Netlink events Ignored or Error Occurred while processing the Netlink message. \n"));
				IPLIB_FREE(netEvent);
			}
		}

		/* In case the activity was on the pipe break the loop and terminate the thread */
		if (fds[NH_INTERNAL_FD].revents & POLLIN)
		{
			length = read(nh_internal_fifo_fd[READ_FD],nh_internal_fifo_buffer,NH_INTERNAL_FIFO_BUFFER_SIZE);
			IPLIB_TRACE(("Notification received on the internal fifo\n"));
			if(length <=0)
			{
				IPLIB_ERROR(("Could not read from the nh_internal_fifo\n"));
			}

			if(!memcmp(nh_internal_fifo_buffer,NH_DNS_UPDATED_NOTIFICATION,NH_INTERNAL_FIFO_BUFFER_SIZE))
			{
				IPLIB_MESSAGE (("Received a DNS Update Event.\n"));
				ComputeNSendDNSEvent();
			}
			else if(!memcmp(nh_internal_fifo_buffer,NH_THREAD_TERMINATION_NOTIFICATION,NH_INTERNAL_FIFO_BUFFER_SIZE))
			{
				IPLIB_MESSAGE (("Received a Termination notice.Exiting from the main thread\n"));
				res = 0;
				break;
			}
			else
			{
				/*MISRA HAPPY*/
				res = res;
				IPLIB_ERROR(("Invalid Event Received on the internal fifo:%s\n",nh_internal_fifo_buffer));
			}
		}

	}				/* end of endless loop */

E_EXIT:

    if(nh_thread_status < (int) NH_THREAD_INITIALIZED)
    {
	    IPLIB_MESSAGE(("nw thread not initialized successfully. status = [%d]",nh_thread_status));
        
	    /* thread has not been initialized. post the semaphore so that the parent of this thread wakes up */
		(* (int *)arg) = (int)nh_thread_status; /* notify parent */
		if(sem_post(&nh_thread_sem) < 0)
		{
	    	IPLIB_MESSAGE(("Releasing the semaphore failed, errno:%d",errno));	
		}
	}
    
	/* Close the netlink socket */
	IPHelperMsgSocketClose (&nl_h);

	IPLIB_MESSAGE (("closing termination pipe on fd[r]:%d, fd[w]:%d\n",
				nh_internal_fifo_fd[READ_FD],
				nh_internal_fifo_fd[WRITE_FD]));

	/* close termination pipe by closing both file descriptiors */
	close (nh_internal_fifo_fd[READ_FD]);
	close (nh_internal_fifo_fd[WRITE_FD]);

	nh_internal_fifo_fd[READ_FD] = -1;
	nh_internal_fifo_fd[WRITE_FD] = -1;
	IPLIB_MESSAGE (("Kernel listener thread terminated res = %d\n", res));
#ifdef _NETWORK_HELPER_DEBUG
	assert(res == 0);
#endif
	pthread_exit (&res);
}

/**
 *   @brief Initialiases the network helper
 *
 *   This function creates the network helper thread with the specified priority, wait for the thread to signal
 *   that it is created.
 *
 *   This function returns immediately with success when called more than once.
 *   
 *   @param[in] priority the priority to be used by the network helper to create network helper thread
 *
 *   @return On success returns 0, else returns -1
 */
	int32_t
IPHelperEventInit (const int priority)
{
	pthread_attr_t thread_attrib;
	struct sched_param thread_sched_param;
	char thrAttrInitalized =0;

	int32_t  res = -1;
	static int net_thread_created = 0;

    
	IPLIB_ENTER (MESSAGE, ("IPHelperEventInit"));
    IPLIB_MESSAGE((" INFO## IPHelperEventInit entered \n\n"));
	do {
		/* Sanity check: avoid multiple initialization */
		if (s_NetEventInitialized > 0)
		{
			/*
			 * As NETWORK_HELPER has already been initialised,
			 * the macro IPLIB_MESSAGE can be used.
			 */
			IPLIB_MESSAGE(("IP Event Mechanism already initialised with xnet_initalise_ex:(%d).\n",
						s_NetEventInitialized));
			/*goto E_EXIT;*/
			break;
		}


		/* initialize the client event mask */
		nh_subscribed_events = 0u;

		/*Obtain data about all interface present in the system and preserve them to detect MTU Change */
		res = nh_get_interfaces ();
		if (res != 0)
		{
			IPLIB_ERROR (("Could not obtain all the interfaces.res=%d errno:%d\n",
						res, errno));
			/*goto E_EXIT;*/
			break;
		}

		/*Obtain data about all addressess present in the system and preserve them to track the state of all the addresses on the system*/ 
		res = nh_get_addresses();
		if(res != 0)
		{
			IPLIB_ERROR (("Could not obtain addressess.res=%d errno:%d\n",
						res, errno));
			/*goto E_EXIT;*/
			break;
		}

        IPLIB_MESSAGE((" INFO## Calling  pthread_attr_init \n\n"));
		/* initialize new pthred attrib */
		res = pthread_attr_init (&thread_attrib);
		if (res != 0)
		{
			IPLIB_ERROR (("Could not initialize pthread attr.res=%d \n",res));
			/*goto E_EXIT;*/
			break;
		}

		thrAttrInitalized = 1;

        IPLIB_MESSAGE((" INFO## pthread_attr_setschedpolicy  \n\n"));
		/* set sched policy */
		res = pthread_attr_setschedpolicy (&thread_attrib, SCHED_RR);
		if (res != 0)
		{
			IPLIB_ERROR (("Could not set the sched policy.res=%d \n", res));
			/*goto E_EXIT;*/
			break;
		}

        IPLIB_MESSAGE((" INFO## pthread_attr_getschedparam \n\n"));
		/* set pthread priority */
		res = pthread_attr_getschedparam (&thread_attrib, &thread_sched_param);
		if (res != 0)
		{
			IPLIB_ERROR (("Could not set pthread priority.res=%d \n", res));
			/*goto E_EXIT;*/
			break;
		}

		thread_sched_param.sched_priority = priority;

        IPLIB_MESSAGE((" INFO## pthread_attr_setschedparam \n\n"));
		res = pthread_attr_setschedparam (&thread_attrib, &thread_sched_param);
		if (res != 0)
		{
			IPLIB_ERROR (("Could not set the sched param.res=%d \n", res));
			/*goto E_EXIT;*/
			break;
		}

		/* set inherit sched */
        IPLIB_MESSAGE((" INFO## pthread_attr_setinheritsched \n\n"));
		res = pthread_attr_setinheritsched (&thread_attrib, PTHREAD_EXPLICIT_SCHED);
		if (res != 0)
		{
			IPLIB_ERROR (("Could not set inherit sched.res=%d \n", res));
			/*goto E_EXIT;*/
			break;
		}

        IPLIB_MESSAGE((" INFO## calling sem_init \n\n"));
		/* initialize the thread semaphore */
		res = sem_init(&nh_thread_sem, 0, 0);
        IPLIB_MESSAGE((" INFO## sem_init finished \n\n"));
		if(res != 0)
		{
			IPLIB_ERROR(("sem_init failed. res = %d\n", res));
			/*goto E_EXIT;*/
			break;
		}
		
		/* create listener thread */
        IPLIB_MESSAGE((" INFO## calling pthread_create\n\n"));
		res = pthread_create (&nh_kernel_device_listener_Thread, &thread_attrib,
				nh_kernel_device_listener_main, &net_thread_created);
		if (res != 0)
		{
			IPLIB_ERROR (("Could not create the kernel listener thread.res=%d \n", res));
			/*goto E_EXIT;*/
			break;
		}
        IPLIB_MESSAGE((" INFO## pthread_create finished\n\n"));
		/* wait till the thread is created */
	  
		/* acquire the semaphore */
        IPLIB_MESSAGE((" INFO## calling sem_wait \n\n"));
		if(sem_wait(&nh_thread_sem) < 0)
		{
			IPLIB_MESSAGE(("Waiting for semaphore failed, errno:%d",errno));	
		}
			
        IPLIB_MESSAGE((" INFO## sem_wait returned \n\n"));
		/* destroy the semaphore */
		/* destroy semaphore */
		if(sem_destroy(&nh_thread_sem) < 0)
		{
			IPLIB_MESSAGE((" semaphore destroy failed, errno:%d",errno));	
		}
			
	   
		if (net_thread_created == NH_THREAD_INITIALIZED)
		{
			IPLIB_MESSAGE (("Event Thread Created.\n"));
		}
		else
		{
			IPLIB_ERROR (("Event Thread Creation failed for Network Helper. net_thread_created = [%d]\n",net_thread_created));
			res = -1;
			/*goto E_EXIT;*/
			break;
		}

		res = 0;
		IPLIB_MESSAGE(("IP Helper Library initialised with xnet_initialise_ex(%d).\n",s_NetEventInitialized));
		s_NetEventInitialized++;
	} while(0);

/*E_EXIT:*/
	if(thrAttrInitalized)
	{
		/*destroy the pthread attribute */
		pthread_attr_destroy (&thread_attrib);
	}

	if (res != 0)
	{
		res = (-1);
	}

	IPLIB_RETURN (MESSAGE, res);
}

/**
 *   @brief Open the event queue and return a file descriptor to the client 
 *
 *   The file descriptor can be used by the client to poll for events from this API library. 
 *
 *   @see xnet_close_event_queue
 *   @sa xnet_subscribe_events
 *   @sa xnet_get_event
 *
 *   @return file descriptor of the event queue
 *
 */

	int
xnet_open_event_queue (const uint8_t queueLength)
{
	int res = 0;

	IPLIB_ENTER (MESSAGE, ("xnet_open_event_queue"));

	/* Sanity check: return failure as the library is not initalized */
	if (s_NetEventInitialized != 1)
	{
		/*
		 * As NETWORK_HELPER has already been initialised,
		 * the macro IPLIB_MESSAGE can be used.
		 */
		IPLIB_MESSAGE(("IP Helper Library should be initialise with xnet_initialise_ex before calling this function(%d).\n",s_NetEventInitialized));
		/*goto E_EXIT;*/
		/* return the FD. The client will listen for notifications on this FD. */
		IPLIB_RETURN (MESSAGE, nh_client_pipe_fd[READ_FD]);
	}

	nh_internal_queueLength = queueLength;

	/* create pipe for passing device notification to client */
	res = nh_createPipe (nh_client_pipe_fd);

	/* in case of error return -1 */
	if (res != 0)
	{
		IPLIB_ERROR (("Could not create the pipe.res=%d errno=%d \n", res,
					errno));
		return (-1);
	}

	IPLIB_MESSAGE (("open client_pipe fd[r]:%d, fd[w]:%d",
				nh_client_pipe_fd[READ_FD], nh_client_pipe_fd[WRITE_FD]));

/*E_EXIT:*/
	/* return the FD. The client will listen for notifications on this FD. */
	IPLIB_RETURN (MESSAGE, nh_client_pipe_fd[READ_FD]);

}


/**
 *   @brief Close the event queue previously opened using xnet_open_event_queue
 *
 *   The file descriptor previosly opened by the client is closed. All event subscriptions are cancelled and
 *   any pending events are cleared .
 *
 *   @param[in] fd - file descriptor of the event queue to be closed
 *   @see xnet_open_event_queue
 *   @sa xnet_subscribe_events
 *   @sa xnet_get_event
 *   @return void
 *
 */

	void
xnet_close_event_queue (const int fd)
{

	IPLIB_ENTER (MESSAGE, ("xnet_close_event_queue"));
	IPLIB_MESSAGE (("closing client write fd %d,client read fd: %d",
				nh_client_pipe_fd[WRITE_FD], fd));

	/* Sanity check: return failure as the library is not initalized */
	if (s_NetEventInitialized != 1)
	{
		/*
		 * As NETWORK_HELPER has already been initialised,
		 * the macro IPLIB_MESSAGE can be used.
		 */
		IPLIB_MESSAGE(("IP Helper Library should be initialised with xnet_initialise_ex before calling this function(%d).\n",s_NetEventInitialized));
		/*goto E_EXIT;*/
		IPLIB_VOID_RETURN (MESSAGE);
	}

	/* close client pipe */
	close (fd);
	close (nh_client_pipe_fd[WRITE_FD]);
	nh_client_pipe_fd[WRITE_FD] = -1;
	nh_client_pipe_fd[READ_FD] = -1;

	/* The subscribed event mask is reset */
	nh_subscribed_events = 0;  

/*E_EXIT:*/
	IPLIB_VOID_RETURN (MESSAGE);
}


/**
 *   @brief Subscribe to the events that the network library can report to the client.
 *
 *   This client is reported of the events which it subsribes to using this function.
 *   
 *   @param[in] fd - file descriptor of the event queue
 *   @param[in] eventMask - A bitmask of events to be subscribed for. Zero or more of the XNETWORK_* constants.
 *
 *   @see xnet_open_event_queue
 *   @sa xnet_close_event_queue
 *   @sa xnet_get_event
 *
 *   @return On success returns 0, else returns -1
 *
 */
	int32_t
xnet_subscribe_events (const int fd, const uint32_t eventMask)
{
	int res = 0;

	IPLIB_ENTER (MESSAGE, ("xnet_subscribe_events"));
	IPLIB_MESSAGE (("subscribe events on fd: %d, eventmask: 0x%x", fd,
				eventMask));

	/* Sanity check: return failure as the library is not initalized */
	if (s_NetEventInitialized != 1)
	{
		/*
		 * As NETWORK_HELPER has already been initialised,
		 * the macro IPLIB_MESSAGE can be used.
		 */
		IPLIB_MESSAGE(("IP Helper Library should be initialised with xnet_initialise_ex before calling this function(%d).\n",s_NetEventInitialized));
		res = -1;
		/*goto E_EXIT;*/
		IPLIB_RETURN (MESSAGE, res);
	}

	/* since setting event mask is a critical section (we do not want nh_subscribed_events
	   to change checking if a specific message should be send to the client)   we do lock and unlock */
	res = pthread_mutex_lock (&nh_mutex);
	if (res < 0)
	{
		IPLIB_ERROR (("Could not lock mutex.res=%d ", res));
		/*goto E_EXIT;*/
		IPLIB_RETURN (MESSAGE, res);
	}

	nh_subscribed_events = eventMask;
	pthread_mutex_unlock (&nh_mutex);

/*E_EXIT:*/
	IPLIB_RETURN (MESSAGE, res);
}


	void
xnet_get_supported_events (uint32_t * const eventMask)
{

	*eventMask = 0;

	IPLIB_ENTER (MESSAGE, ("xnet_get_supported_events"));

	/* Sanity check: return failure as the library is not initalized */
	if (s_NetEventInitialized != 1)
	{
		/*
		 * As NETWORK_HELPER has already been initialised,
		 * the macro IPLIB_MESSAGE can be used.
		 */
		IPLIB_MESSAGE(("IP Helper Library should be initialised with xnet_initialise_ex before calling this function(%d).\n",s_NetEventInitialized));
		/*goto E_EXIT;*/
		IPLIB_VOID_RETURN (INFO);
	}

	*eventMask =
		XNET_EVENT_ROUTE_ADDED | XNET_EVENT_ROUTE_DELETED |
		XNET_EVENT_IPADDRESS_ADDED | XNET_EVENT_IPADDRESS_DELETED |
		XNET_EVENT_MTU_MODIFIED | XNET_EVENT_DNS_UPDATED |
		XNET_EVENT_IPADDRESS_PARAMS_MODIFIED | XNET_EVENT_AUTOCONF_DNS_RECEIVED;
/*E_EXIT:*/
	IPLIB_VOID_RETURN (INFO);

}

#ifdef _NETWORK_HELPER_DEBUG
void print_netEvent(XNetEvent *event)
{
	if(event == NULL)
	{
		printf("NULL POINTER Passed");
		return;
	}

	printf("----------------------------------------------------------------\n");
	printf("Event:");
	switch (event->event)
	{
		case XNET_EVENT_ROUTE_ADDED:
			printf("XNET_EVENT_ROUTE_ADDED");
			print_routeEntry(&event->eventInfo.routeEvent.routeEntry);
			break;
		case XNET_EVENT_ROUTE_DELETED:
			printf("XNET_EVENT_ROUTE_DELETED");
			print_routeEntry(&event->eventInfo.routeEvent.routeEntry);
			break;
		case XNET_EVENT_IPADDRESS_ADDED:
			printf("XNET_EVENT_IPADDRESS_ADDED");
			print_IpAddressEvent(&event->eventInfo.ipEvent);
			break;
		case XNET_EVENT_IPADDRESS_DELETED:
			printf("XNET_EVENT_IPADDRESS_DELETED");
			print_IpAddressEvent(&event->eventInfo.ipEvent);
			break;
		case XNET_EVENT_IPADDRESS_PARAMS_MODIFIED:
			printf("XNET_EVENT_IPADDRESS_PARAMS_MODIFIED");
			print_IpAddressEvent(&event->eventInfo.ipEvent);
			break;
		case XNET_EVENT_DNS_UPDATED:
			printf("XNET_EVENT_DNS_UPDATED");
			printSockAddr_st(&event->eventInfo.dnsEvent.address);
			break;
		case XNET_EVENT_MTU_MODIFIED:
			printf("XNET_EVENT_MTU_MODIFIED");
			printf("Interface:%s mtu:%d \n",event->eventInfo.mtuEvent.ifName,
					event->eventInfo.mtuEvent.mtu);
			break;
		case XNET_EVENT_AUTOCONF_DNS_RECEIVED:
			printf("XNET_EVENT_AUTOCONF_DNS_RECEIVED");
			printSockAddr_st(&event->eventInfo.dnsEvent.address);
			printf("\n");
			break;
		case XNET_EVENT_AUTOCONF_DNS_RECEIVED_EX:
			printf("XNET_EVENT_AUTOCONF_DNS_RECEIVED_EX");
			print_DNSEventEx(&event->eventInfo.dnsEventEx);
			printf("\n");
			break;
		default:
			printf("\nImproper Event Received:%d\n",event->event);	
	}
	printf("----------------------------------------------------------------\n");
}

#endif



/**
 *   @brief retrieves an event from the event queue
 *
 *   Prerequisites:
 *       -   The event queue is open
 *       -   The client has polled the event queue file descriptor and detected an event
 *
 *   @param[in] fd - file descriptor of the event queue
 *
 *   @param[out] event - Pointer to a structure XNetEvent containing the event generated by the network helper library
 *
 *   @return On success returns 0, else returns -1   
 */
	int32_t
xnet_get_event (const int fd, XNetEvent * const event)
{
	int res = 0;
	int lock_res = 0, no_of_events;
	char notifyStr[strlen (EVENT_NOTIFY_STR) + 1];
	nhInternalEvent *netEvent;
	IPLIB_ENTER (MESSAGE, ("xnet_get_event"));

	do {
	/* Sanity check: return failure as the library is not initalized */
		if (s_NetEventInitialized != 1)
		{
			/*
			 * As NETWORK_HELPER has already been initialised,
			 * the macro IPLIB_MESSAGE can be used.
			 */
			IPLIB_MESSAGE(("IP Helper Library should be initialised with xnet_initialise_ex before calling this function(%d).\n",s_NetEventInitialized));
			res = -1;
			/*goto E_EXIT;*/
			break;
		}

	#if IPLIB_LOG_LEVEL >= IPLIB_TRACE_LOG_LEVEL
		if (fd == nh_client_pipe_fd[READ_FD])
			IPLIB_TRACE (("\n The fd desc provided matches the read end of the pipe\n"));
		else
			IPLIB_TRACE (("\n The fd desc provided does not match the read end of the pipe\n"));
	#endif

		/* Since the data that is written to the pipe is allways in size of EVENT_NOTIFY_STR.
		   We read from the queue the same size */
		if ((res = read (fd, notifyStr, strlen (EVENT_NOTIFY_STR))) <= 0)
		{
			IPLIB_ERROR ((" Could not read notification String%s.res:%d\n",
						notifyStr, res));
			IPLIB_ERROR ((" Errno:%d", errno));
			/*goto E_EXIT;*/
			break;
		}

		notifyStr[strlen (EVENT_NOTIFY_STR)] = '\0';

		/*Compare if EVENT_NOTIFY_STR is received */
		if (strncmp (notifyStr, EVENT_NOTIFY_STR, strlen (EVENT_NOTIFY_STR)) != 0)
		{
			IPLIB_INFO (("Invalid notification String Received:%s and length:%d\n",
						notifyStr, strlen (notifyStr)));
			res = -1;
			/*goto E_EXIT;*/
			break;
		}

		IPLIB_INFO (("Event notification Received\n"));
		lock_res = pthread_mutex_lock (&nh_mutex);
		if (lock_res < 0)
		{
			IPLIB_ERROR (("Could not lock mutex.lock_res=%d\n",lock_res));
			res = -1;
			/*goto E_EXIT;*/
			break;
		}

		/*Since the Stack operates in LIFO we check out the last element to retrieve the first one which was added */
		GET_LIST_SIZE (nh_event_head, no_of_events);
		IPLIB_INFO (("No of the elements available in the event queue:%d\n",
					no_of_events));
		GET_ELEMENT_FROM_LIST_BY_INDEX (no_of_events, nh_event_head, netEvent,
				nhInternalEvent);

		/* copy the data from struct to struct XNetworkEvent */
		event->event = netEvent->event;
		IPLIB_INFO (("fd: %d, event:%d \n", fd, event->event));
		switch (event->event)
		{
			case XNET_EVENT_ROUTE_ADDED:
			case XNET_EVENT_ROUTE_DELETED:
				memcpy (&event->eventInfo.routeEvent.routeEntry,
						&netEvent->eventInfo.routeEntry, sizeof (XNetRouteEntryEx));
				break;
			case XNET_EVENT_IPADDRESS_ADDED:
			case XNET_EVENT_IPADDRESS_DELETED:
			case XNET_EVENT_IPADDRESS_PARAMS_MODIFIED:
				memcpy (&event->eventInfo.ipEvent, &(netEvent->eventInfo.ipEvent),
						sizeof (XNetIPAddressEvent));
				break;
			case XNET_EVENT_DNS_UPDATED:
				memcpy (&event->eventInfo.dnsEvent.address,
						&netEvent->eventInfo.dnsAddress,
						sizeof (struct sockaddr_storage));
				break;
			case XNET_EVENT_MTU_MODIFIED:
				memcpy (&event->eventInfo.mtuEvent, &netEvent->eventInfo.mtuEvent,
						sizeof (XNetIfMTUEvent));
				break;
			case XNET_EVENT_AUTOCONF_DNS_RECEIVED:
				memcpy (&event->eventInfo.dnsEvent.address,
						&netEvent->eventInfo.dnsAddress,
						sizeof (struct sockaddr_storage));
				break;
			case XNET_EVENT_AUTOCONF_DNS_RECEIVED_EX:
				memcpy(&event->eventInfo.dnsEventEx,&netEvent->eventInfo.dnsEventEx,
						sizeof(XNetDNSEventEx));
				break;
			default:
				IPLIB_ERROR (("Improper Event Received"));
				break;

		}

		IPLIB_FREE (netEvent);
		REMOVE_ELEMENT_FROM_LIST_BY_INDEX (no_of_events, nh_event_head);

		pthread_mutex_unlock (&nh_mutex);
		res = 0;
	} while(0);
/*E_EXIT:*/
#ifdef _NETWORK_HELPER_DEBUG
	if(res == 0)
	{
		/*Print the Event which is reported*/
		print_netEvent(event);
	}
#endif
	IPLIB_RETURN (INFO, res);
}

static void destroy_interface_address_list(void)
{
	nhIfInfo *ifInfo;
	int no_of_interfaces,counter,lock_res;

	IPLIB_ENTER(MESSAGE,("destroy_interface_address_list"));

	lock_res = pthread_mutex_lock (&nh_iface_mutex);
	if (lock_res != 0)
	{
		IPLIB_ERROR (("Could not lock mutex.lock_res=%d \n",lock_res));
		IPLIB_VOID_RETURN(MESSAGE);
	}

	GET_LIST_SIZE (nh_interfaces_head, no_of_interfaces);

	IPLIB_INFO (("No of interfaces availble :%d\n", no_of_interfaces));

	for (counter = 1; counter <= no_of_interfaces; counter++)
	{
		GET_ELEMENT_FROM_LIST_BY_INDEX (counter, nh_interfaces_head, ifInfo,nhIfInfo);
#ifdef _NETWORK_HELPER_DEBUG
		printf("Deleting Addresses for interface:%s\n",ifInfo->ifName);
#endif
		if(ifInfo->nh_address_head)
			DESTROY_LIST(ifInfo->nh_address_head)

	}

	DESTROY_LIST(nh_interfaces_head);
	nh_interfaces_head = NULL;

	pthread_mutex_unlock(&nh_iface_mutex);
	IPLIB_VOID_RETURN(MESSAGE);
}


/**
 *   @brief Terminates the network helper 
 *
 *   This function signals for the network helper thread to terminate. 
 *   This function returns after the network helper thread is terminated.
 *
 *   @return void
 *
 */
	int32_t
IPHelperEventTerm(void)
{
	int ret=-1;
	IPLIB_ENTER (MESSAGE, ("IPHelperEventTerm"));


	/* Sanity check: return failure as the library is not initalized */
	if (s_NetEventInitialized != 1)
	{
		/*If the Event mechanism is not initalized, we set the return value to 0*/
		ret=0;
		/*goto E_EXIT;*/
		IPLIB_RETURN (MESSAGE,ret);
	}

	/* signal the kernel listerner theread to shut down by writing to the termination pipe */
	IPLIB_MESSAGE (("terminating kernel listener thread, waiting for the thread to terminate"));
	ret = write (nh_internal_fifo_fd[WRITE_FD], NH_THREAD_TERMINATION_NOTIFICATION, strlen (NH_THREAD_TERMINATION_NOTIFICATION));

	/* wait for kernel listerner theread to terminate */
	pthread_join (nh_kernel_device_listener_Thread, NULL);

	nh_kernel_device_listener_Thread = 0;

	DESTROY_LIST (nh_event_head);
	destroy_interface_address_list();
	DESTROY_LIST (nh_interfaces_head);

	/* Decrement Intialized flag for this library.This library can be re-initalized*/
	s_NetEventInitialized--;

	ret=0;
/*E_EXIT:*/
	IPLIB_RETURN (MESSAGE,ret);
}


