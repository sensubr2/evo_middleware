#include <nds/xnet.h>
#include <IPHelperInt.h>
#include <IPHelperMsgSocketLnx.h>
#include <errno.h>

/* Is the Link-layer level initialized */
static int32_t s_IPHelperLLInitialized = 0;

static void nh_parse_mac_addr (const struct nlmsghdr *msgheader, void *args);

typedef struct 
{
    uint32_t ip_addr;
    uint8_t ethernet[6];
    uint8_t match_found;
}nhGWInfo;

#define ETH_LEN (6)
#define FALSE (0)
#define TRUE (1)

/*****************************************************************/
/*           I P    H E L P E R    I N T E R F A C E             */
/*****************************************************************/
/* Initialize the Link-Layer Managment part */
int32_t IPHelperLLInit(void)
{
    IPLIB_ENTER(MESSAGE, ("IPHelperLLInit"));

    if (s_IPHelperLLInitialized <= 0)
    {
        xnet_socket_message_initialize();

        IPLIB_MESSAGE(("IP Helper Link-Layer Library initialized(%li).\n",
                    s_IPHelperLLInitialized));
    }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    else
        IPLIB_MESSAGE(("IP Helper Link-Layer Library already initialized(%li).\n",
                    s_IPHelperLLInitialized));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
    s_IPHelperLLInitialized++;

    IPLIB_RETURN(MESSAGE, 0);
}

/* Terminate the Link-Layer Managment part */
int32_t IPHelperLLTerm(void)
{
    IPLIB_ENTER(MESSAGE, ("IPHelperLLTerm"));

    if (s_IPHelperLLInitialized > 0)
    {
        xnet_socket_message_terminate();

        s_IPHelperLLInitialized--;

        IPLIB_MESSAGE(("IP Helper Link-Layer Library terminated(%li).\n",
                      s_IPHelperLLInitialized));
    }
#if IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL
    else
        IPLIB_MESSAGE(("IP Helper Link-Layer Library not yet initialized(%li).\n",
                    s_IPHelperLLInitialized));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_MESSAGE_LOG_LEVEL */
    IPLIB_RETURN(MESSAGE, 0);
}

static void nh_parse_mac_addr (const struct nlmsghdr *msgheader, void *args)
{
	struct ndmsg *l_ndm = NULL;
	struct rtattr *l_rta = NULL;
	size_t l_len = 0;
	uint32_t ip = 0;
	nhGWInfo *nh_gw = (nhGWInfo *)args;
	uint8_t nh_mac[ETH_LEN] = {0};
	
	IPLIB_ENTER(INFO, ("nh_parse_mac_addr"));
    RESET_ERRNO();

	l_ndm = (struct ndmsg *) NLMSG_DATA (msgheader);
	l_len = RTM_PAYLOAD (msgheader);

	l_rta = (struct rtattr *)RTM_RTA(l_ndm);

	for (; RTA_OK(l_rta, l_len); l_rta = RTA_NEXT(l_rta, l_len))
	{
		if (l_rta->rta_type == NDA_LLADDR)
		{
			memcpy(nh_mac, RTA_DATA(l_rta), ETH_LEN);

		}
	
		if (l_rta->rta_type == NDA_DST)
		{
			ip = *((uint32_t *)(RTA_DATA(l_rta)));
		}
	}

    if (ip && (ip == nh_gw->ip_addr))
   	{
	    memcpy(nh_gw->ethernet, nh_mac, 6);
	    nh_gw->match_found = TRUE;
        }
	IPLIB_VOID_RETURN (TRACE);
}

int32_t xnet_hw_addr_lookup(
        const struct sockaddr_storage * const ipAddress,
        XNetHWAddress                 * const hwAddress)
{
    struct sockaddr_nl l_dst;
    nl_handle nl_h;
    uint32_t l_groups = (uint32_t) RTMGRP_NEIGH;
    struct xnet_nlmsg *l_req;
    nhGWInfo l_args;
    int32_t l_ret = 0;

    IPLIB_ENTER(INFO, ("xnet_hw_addr_lookup"));
    RESET_ERRNO();
    
#ifdef _NETWORK_HELPER_DEBUG
    if ((ipAddress == NULL) || (hwAddress == NULL))
    {
        IPLIB_ERROR(("Invalid parameter: %s.\n", ipAddress?"hwAddress":"ipAddress"));
        l_ret = -1;
        errno = EINVAL;
    }
    else
#endif
    {
    	do
		{
			memset (&nl_h, 0, sizeof (nl_h));
			nl_h.fd = -1;		  /* This structure is completely initialized by IPHelperMsgSocketOpen */
		
			RESTORE_ERRNO_UNCOND ();

			/*	Open a netlink socket */
			if (IPHelperMsgSocketOpen (&nl_h, l_groups) < 0)
			{
				IPLIB_ERROR (("Unexpected error from IPHelperMsgSocketOpen.\n"));
				l_ret = -1;
				/*goto end;*/
				break;
    		}

			memset(&l_args, 0, sizeof (nhGWInfo));
			l_args.ip_addr = (uint32_t) (((struct sockaddr_in *)(ipAddress))->sin_addr.s_addr);

			/* Allocate the netlink message */
			l_req = (struct xnet_nlmsg *) IPLIB_MALLOC (sizeof (*l_req));
			if (l_req == NULL)
			{
				IPLIB_ERROR (("Can't allocate the beffer for netlink message.\n"));
				errno = ENOMEM;
				l_ret = -1;
				/*goto end;*/
				break;
			}
				
			memset (l_req, 0, sizeof (*l_req));
			l_req->hdr.nlmsg_len = sizeof (*l_req);
			l_req->hdr.nlmsg_type = (uint16_t) RTM_GETNEIGH;
			l_req->hdr.nlmsg_flags = (uint16_t) NLM_F_DUMP | (uint16_t) NLM_F_REQUEST;
			l_req->hdr.nlmsg_pid = 0U;
			l_req->hdr.nlmsg_seq = (nl_h.seq = ++s_IPHelperSeqNumber);
			l_req->msg_u.gen.rtgen_family = (uint8_t) AF_INET;
			
			memset (&l_dst, 0, sizeof (l_dst));
			l_dst.nl_family = (sa_family_t) AF_NETLINK;

			if ((IPHelperMsgSocketSendMessage (&nl_h, &l_dst, &l_req->hdr)) <
					(ssize_t) l_req->hdr.nlmsg_len)
			{
				IPLIB_ERROR (("Error while sending RTM_GETNEIGH request.\n"));
				l_ret = -1;
				/*goto end;*/
				break;
			}
				
			if (xnet_receive_kernel_msg (&nl_h, nh_parse_mac_addr,
					&l_args, (uint16_t) NLMSG_DONE) == -1)
			{
				IPLIB_ERROR (("Error while parsing netlink response for RTM_GETNEIGH.\n"));
    			l_ret = -1;
			}

			if (l_args.match_found == TRUE)
			{
				hwAddress->addressType = XNET_HW_ADDR_TYPE_ETHERNET;
				memcpy( hwAddress->address.ethernet,
	                    l_args.ethernet,
	                    sizeof(hwAddress->address.ethernet));
			}
			else
			{
				IPLIB_ERROR (("Could Not Find MAC Address for IP Address Provided. \n"));
			}
		}while(0);
	}

	/* Close the netlnik socket */
	IPHelperMsgSocketClose (&nl_h);

    IPLIB_RETURN(INFO, l_ret);
}

void xnet_hw_addr_flush(const uint32_t hwAddrCache)
{
    IPLIB_ENTER(INFO, ("xnet_hw_addr_flush"));
    RESET_ERRNO();
#ifdef _NETWORK_HELPER_DEBUG
    if ((hwAddrCache & (XNET_HW_ADDR_CACHE_ARP|XNET_HW_ADDR_CACHE_NDP)) == 0)
    {
        IPLIB_ERROR(("Unknown address protocol.\n"));
    }
#endif /* _NETWORK_HELPER_DEBUG */
    IPLIB_ERROR(("Function not supported.\n"));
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
    if ((addressProtocol & (XNET_ADDRESS_PROTOCOL_ARP|XNET_ADDRESS_PROTOCOL_NDP)) == 0)
    {
        IPLIB_ERROR(("Unknown address protocol.\n"));
        errno = EINVAL;
        l_ret = -1;
        goto end;
    }
    if ((cacheEntries == NULL) &&
        (numEntries != 0))
    {
        IPLIB_ERROR(("Invalid argument: cacheEntries == NULL wheras numEntries != 0.\n"));
        l_ret = -1;
        errno = EINVAL;
        goto end;
    }
    if (numEntriesReturned == NULL)
    {
        IPLIB_ERROR(("Invalid argument: numEntriesReturned == NULL.\n"));
        l_ret = -1;
        errno = EINVAL;
        goto end;
    }
#endif /* _NETWORK_HELPER_DEBUG */
    IPLIB_ERROR(("Function not yet supported.\n"));
#ifdef _NETWORK_HELPER_DEBUG
end:
#endif
    IPLIB_RETURN(INFO, l_ret);

}
#endif /* SMA REMOVE FROM ICD Issue2 */
