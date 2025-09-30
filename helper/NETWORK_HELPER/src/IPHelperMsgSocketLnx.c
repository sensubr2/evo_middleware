/**
 * @file       IPHelperMsgSocketLnx.c
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2007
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
 * @brief       IPHELPER LIB Netlink Socket functions
 */
/* INCLUDE */
#include <sys/types.h>
#include <nds/xnet.h>
#include <pthread.h>
#include <errno.h>
#include <IPHelperMsgSocketLnx.h>
#include <IPHelperInt.h>
#include <string.h>
#include <unistd.h>

#define NH_MAX_HOP_COUNT 255
/* STATIC */
uint32_t s_IPHelperSeqNumber = 0U;
static int32_t  s_IPHelperSockMsgInitialized = 0;

/* xnet_socket_message_initialize */
void xnet_socket_message_initialize(void)
{
    IPLIB_ENTER(MESSAGE, ("xnet_socket_message_initialize"));

    if (s_IPHelperSockMsgInitialized <= 0)
    {
        s_IPHelperSeqNumber = 0U;
        IPLIB_MESSAGE(("Socket Message initialized(%li).\n",
                    s_IPHelperSockMsgInitialized));
    }
#ifdef _NETWORK_HELPER_DEBUG
    else
    {
        IPLIB_MESSAGE(("Socket Message already initialized(%li).\n",
                    s_IPHelperSockMsgInitialized));
    }
#endif /* _NETWORK_HELPER_DEBUG */
    s_IPHelperSockMsgInitialized++;

    IPLIB_VOID_RETURN(MESSAGE);
}

/* xnet_socket_message_terminate */
void xnet_socket_message_terminate(void)
{
    IPLIB_ENTER(MESSAGE, ("xnet_socket_message_terminate"));

    if (s_IPHelperSockMsgInitialized > 0)
    {
        s_IPHelperSockMsgInitialized--;
        IPLIB_MESSAGE(("Socket Message terminated(%li).\n",
                    s_IPHelperSockMsgInitialized));
    }
#ifdef _NETWORK_HELPER_DEBUG
    else
    {
        IPLIB_MESSAGE(("Socket Message not yet initialized(%li).\n",
                    s_IPHelperSockMsgInitialized));
    }
#endif /* _NETWORK_HELPER_DEBUG */

    IPLIB_VOID_RETURN(MESSAGE);
}


/****************************************/
/* Functions to add routing attritute   */
/* (struct rtattr) to either a msg      */
/* (struct nlmsghdr) or another one     */
/* (struct rtattr)                      */
/****************************************/

/*!
 * \brief
 *  Add a struct rtattr at this end of the msg
 */
void IPHelperAddRtattr(
        struct nlmsghdr *n,
        size_t maxlen,
        uint8_t type,
        const void *data,
        size_t data_len)
{
    uint8_t l_len = RTA_LENGTH(data_len);
    struct rtattr *rta = NULL;
    IPLIB_ENTER(TRACE, ("IPHelperAddRtattr"));

    if ((size_t)(NLMSG_ALIGN(n->nlmsg_len) + RTA_ALIGN(l_len)) > maxlen) {
    /*IPLIB_ERROR converted to IPLIB_MESSAGE.
     the entire packet length.This check should be updated so that rt attributes are attached.
     This will be fixed when the linux kernel includes the implementation of NLM_F_MATCH.*/
        IPLIB_MESSAGE(("Message exceeded bound of %d.\n",maxlen));
        goto end;
    }
    rta = (struct rtattr *)((char *)n + NLMSG_ALIGN(n->nlmsg_len));
    rta->rta_type = type;
    rta->rta_len = l_len;
    memcpy(RTA_DATA(rta), data, data_len);
    n->nlmsg_len = NLMSG_ALIGN(n->nlmsg_len) + RTA_ALIGN(l_len);
end:
    IPLIB_VOID_RETURN(TRACE);
}

/*!
 * \brief
 *  Add a struct rtattr into a master one.
 */
void IPHelperConcatenateRtattr(
        struct rtattr *rta,
        size_t maxlen,
        uint8_t type,
        const void *data,
        size_t data_len)
{
    struct rtattr *subrta;
    int l_len = RTA_LENGTH(data_len);
    IPLIB_ENTER(TRACE, ("IPHelperConcatenateRtattr"));

    if (((size_t)RTA_ALIGN(rta->rta_len) + (size_t)RTA_ALIGN(l_len)) > maxlen) {
        IPLIB_ERROR(("Attribute exceeded bound of %d.\n", maxlen));
        goto end;
    }
    subrta = (struct rtattr*)(((char*)rta) + RTA_ALIGN(rta->rta_len));
    subrta->rta_type = type;
    subrta->rta_len = (uint8_t)l_len;
    memcpy(RTA_DATA(subrta), data, data_len);
    rta->rta_len = NLMSG_ALIGN(rta->rta_len) + RTA_ALIGN(l_len);
end:
    IPLIB_VOID_RETURN(TRACE);
}



/****************************************/
/* Internal function to support         */
/* netlink message                      */
/****************************************/

int32_t IPHelperMsgSocketOpen(nl_handle *nl_h, uint32_t groups)
{
    int32_t l_ret = 0, l_sndbuf = SOCKET_BUFFER_SIZE, l_rcvbuf = SOCKET_BUFFER_SIZE;
    size_t l_src_len = 0U;
    static int socketId =0;

    IPLIB_ENTER(TRACE, ("IPHelperMsgSocketOpen"));

    memset(nl_h, 0, sizeof(*nl_h));

    nl_h->fd = socket(AF_NETLINK, (int)SOCK_RAW, NETLINK_ROUTE);
    if (nl_h->fd < 0)
    {
        IPLIB_ERROR(("Cannot open netlink socket.\n"));
        nl_h->fd = -1;
        l_ret = -1;
        goto end;
    }

    if (setsockopt(nl_h->fd,SOL_SOCKET,SO_SNDBUF,&l_sndbuf,sizeof(l_sndbuf)) < 0)
    {
        IPLIB_ERROR(("setsockopt(SO_SNDBUF, %i).\n", l_sndbuf));
        (void)close(nl_h->fd);
        nl_h->fd = -1;
        l_ret = -1;
        goto end;
    }

    if (setsockopt(nl_h->fd,SOL_SOCKET,SO_RCVBUF,&l_rcvbuf,sizeof(l_rcvbuf)) < 0)
    {
        IPLIB_ERROR(("setsockeopt(SO_RCVBUF, %i).\n", l_rcvbuf));
        (void)close(nl_h->fd);
        nl_h->fd = -1;
        l_ret = -1;
        goto end;
    }

    memset(&nl_h->src, 0, sizeof(nl_h->src));
    nl_h->src.nl_family = (sa_family_t)AF_NETLINK;
    nl_h->src.nl_groups = groups;
   /*Generate a unique pid value everytime the function is called*/
    nl_h->src.nl_pid = (((uint32_t)getpid() << 16U) | (uint32_t)pthread_self()) + socketId;
   
    socketId++;

    if (bind(nl_h->fd, (struct sockaddr*)(void *)&nl_h->src, sizeof(nl_h->src)) < 0)
    {
        IPLIB_ERROR(("Cannot bind netlink socket.\n"));
        (void)close(nl_h->fd);
        nl_h->fd = -1;
        l_ret = -1;
        goto end;
    }
    l_src_len = sizeof(nl_h->src);
    if (getsockname(nl_h->fd, (struct sockaddr*)(void *)&nl_h->src, (socklen_t *)&l_src_len) < 0)
    {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
        KEEP_LAST_ERRNO();
        char msg_err[XNET_STRERROR_R_BUFFER_SIZE];

        memset(msg_err, 0, sizeof(msg_err));
        strerror_r(errno, msg_err, sizeof(msg_err));
        RESTORE_LAST_ERRNO_UNCOND();
        IPLIB_ERROR(("getsockname: %s(%u).\n", msg_err, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
        (void)close(nl_h->fd);
        nl_h->fd = -1;
        l_ret = -1;
        goto end;
    }
    if (l_src_len != sizeof(nl_h->src))
    {
        IPLIB_ERROR(("Wrong source address length (%d).\n", l_src_len));
        (void)close(nl_h->fd);
        nl_h->fd = -1;
        l_ret = -1;
        goto end;
    }
    if (nl_h->src.nl_family != (sa_family_t)AF_NETLINK)
    {
        IPLIB_ERROR(("Wrong address family %d.\n", nl_h->src.nl_family));
        (void)close(nl_h->fd);
        nl_h->fd = -1;
        l_ret = -1;
        goto end;
    }
/*   nl_h->seq = time(NULL); */

end:
    KEEP_FIRST_ERRNO();
    IPLIB_RETURN(TRACE, l_ret);
}

void IPHelperMsgSocketClose(nl_handle *nl_h)
{
    IPLIB_ENTER(TRACE, ("IPHelperMsgSocketClose"));
    if (nl_h->fd >= 0)
    {
        int l_ret;

        if ((l_ret = close(nl_h->fd)) != 0)
        {
            l_ret = close(nl_h->fd);
        }
        KEEP_FIRST_ERRNO();
        
        if (!l_ret)
        {
            nl_h->fd = -1;
        }
    }
    IPLIB_VOID_RETURN(TRACE);
}

/*!
 *\brief
 *  Send a message netlink for dst.
 *  The pid and the seq are managed by the function (unsed from the nl_handle).
 */
ssize_t IPHelperMsgSocketSendMessage(nl_handle *nl_h, struct sockaddr_nl *dst, struct nlmsghdr *nlmsg_h)
{
    ssize_t l_ret = 0;
    struct iovec iov = {
        .iov_base = (void *)nlmsg_h,
        .iov_len = nlmsg_h->nlmsg_len
    };
    struct msghdr msgheader = {
        .msg_name = dst,
        .msg_namelen = sizeof(*dst),
        .msg_iov = &iov,
        .msg_iovlen = 1,
        .msg_control = NULL,
        .msg_controllen = 0U,
        .msg_flags = 0
    };
    IPLIB_ENTER(TRACE, ("IPHelperMsgSocketSendMessage"));

    nlmsg_h->nlmsg_pid = nl_h->src.nl_pid;
    nlmsg_h->nlmsg_seq = ++nl_h->seq;
    l_ret = sendmsg(nl_h->fd, &msgheader, 0);
    if (l_ret < 0)
    {
        KEEP_FIRST_ERRNO();
        IPLIB_ERROR(("Unexpected error while sending message "\
                "to NETLINK socket.\n"));
    }

    nl_h = nl_h;       /* MISRA happy */
    IPLIB_RETURN(TRACE, l_ret);
}

/*!
 *\brief
 *  Receive a message netlink from dst.
 *  The client is resposible to allocate the buf with the size it has set in
 * nlmsg_h->nlmsg_len.
 */
ssize_t IPHelperMsgSocketReceiveMessage(
        nl_handle *nl_h,
        struct sockaddr_nl *dst,
        const struct nlmsghdr *nlmsg_h)
{
    ssize_t l_ret = 0;
    struct iovec iov = {
        .iov_base = (void *)nlmsg_h,
        .iov_len = nlmsg_h->nlmsg_len
    };
    struct msghdr msgheader = {
        .msg_name = dst,
        .msg_namelen = sizeof(*dst),
        .msg_iov = &iov,
        .msg_iovlen = 1,
        .msg_control = NULL,
        .msg_controllen = 0U,
        .msg_flags = 0
    };
    IPLIB_ENTER(TRACE, ("IPHelperMsgSocketReceiveMessage"));

    memset(dst, 0, sizeof(*dst));
    dst->nl_family = (sa_family_t)AF_NETLINK;
#ifdef _NETWORK_HELPER_DEBUG
    dst->nl_pid = 0;
    dst->nl_groups = 0;
#endif

    while(1) {
continu:
        l_ret = recvmsg(nl_h->fd, &msgheader, 0);
        if (l_ret == 0)
        {
            IPLIB_ERROR(("EOF on NETLINK socket.\n"));
            IPHelperMsgSocketClose(nl_h);
            errno = EPIPE;
            KEEP_FIRST_ERRNO();
            l_ret = -1;
            break;
        }
        else if (l_ret < 0)
        {
            KEEP_FIRST_ERRNO();
            if (errno == EINTR)
            {
                /* Make MISRA happy */
                goto continu;
            }
            IPLIB_ERROR(("Unknown error while receiving messages "\
                    "from NETLINK socket.\n"));
            break;
        }
        else if (l_ret < (int32_t)nlmsg_h->nlmsg_len)
        {
            if (!((uint32_t)msgheader.msg_flags & (uint32_t)MSG_TRUNC))
            {
                IPLIB_ERROR(("!!!malformed message: len=%d.\n", l_ret));
                l_ret = -1;
                goto end;
            }
            /* msghdr.msg_flags & MSG_TRUNC = MSG_TRUNC */
            IPLIB_ERROR(("Truncated message!.\n"));
            break;
        }
        else
        {
            /* Make MISRA happy */
        }
        if (msgheader.msg_namelen != sizeof(*dst))
        {
            IPLIB_ERROR(("!!!malformed message: len=%d.\n", l_ret));
            l_ret = -1;
            goto end;
        }

        IPLIB_MESSAGE(("No error while receiving message " \
                "from NETLINK socket.\n"));
        /* No error so break to the end */
        break;
    }
end:
    IPLIB_RETURN(TRACE, l_ret);
}

int32_t xnet_receive_kernel_msg(nl_handle *nl_h, xnet_process_kernel_msg_t function, void *args, uint16_t expected_msg_type)
{
    int32_t               l_ret = 0;
    int                   loop = (1==1);
    ssize_t               l_size = 0;
    struct sockaddr_nl    l_src;
    struct nlmsghdr       *p_h = NULL;
    struct xnet_nlmsg     *l_rsp = NULL;

    IPLIB_ENTER(INFO, ("xnet_receive_kernel_msg"));
    /* Allocate the netlink message */
    l_rsp = (struct xnet_nlmsg *)IPLIB_MALLOC(sizeof(*l_rsp));
    if (l_rsp == NULL)
    {
        IPLIB_ERROR(("Can't allocate the netlink message.\n"));
        errno = ENOMEM;
        KEEP_FIRST_ERRNO();
        l_ret = -1;
        goto end;
    }

    do
    {
	memset(l_rsp, 0, sizeof(*l_rsp));
	l_rsp->hdr.nlmsg_len = sizeof(*l_rsp);

        memset(&l_src, 0, sizeof(l_src));
        if ((l_size = IPHelperMsgSocketReceiveMessage(nl_h, &l_src, &l_rsp->hdr)) > (ssize_t)sizeof(*p_h))
        {
            for (p_h = &l_rsp->hdr;
                 NLMSG_OK(p_h, l_size);
                 p_h = NLMSG_NEXT(p_h, l_size)
                )
            {
                if (!NLMSG_OK(p_h, l_size))
                {
                    IPLIB_INFO(("nlmsg has not the good size.\n"));
                    /* Try to receive again */
                    break;
                }
                if ((p_h->nlmsg_pid != nl_h->src.nl_pid) ||
                    (p_h->nlmsg_seq != nl_h->seq) ||
                    (l_src.nl_pid != 0U))
                {
                    IPLIB_MESSAGE(("Message is not for us.\n"));
                    /*
                     * XXX: As there can be only one netlink socket
                     * by processus, we should manage a junk function.
                     */
                }
                else
                {
                    if (p_h->nlmsg_type == (uint16_t)NLMSG_ERROR)
                    {
                        struct nlmsgerr *err = (struct nlmsgerr*)NLMSG_DATA(p_h);

                        if ((p_h->nlmsg_len - NLMSG_ALIGN(sizeof(struct nlmsghdr)))
                                < sizeof(struct nlmsgerr))
                        {
                            IPLIB_INFO(("Message truncated.\n"));
                            /*
                             * As there is a error and the message is truncated,
                             * return the errno no enough memory
                             */
                            errno = ENOMEM;
                            KEEP_FIRST_ERRNO();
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
                            KEEP_FIRST_ERRNO();
                        }
                        if (errno != 0)
                        {
#if IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL
                            KEEP_LAST_ERRNO();
                            char msg_err[XNET_STRERROR_R_BUFFER_SIZE];

                            memset(msg_err, 0, sizeof(msg_err));
                            strerror_r(errno, msg_err, sizeof(msg_err));
                            RESTORE_LAST_ERRNO_UNCOND();
                            IPLIB_ERROR(("Error received in message: %s(%u).\n",
                                        msg_err, errno));
#endif /* IPLIB_LOG_LEVEL >= IPLIB_ERROR_LOG_LEVEL */
                            l_ret = -1;
                        }
                        /* Leave the loop */
                        loop = (1==0);
                        break;
                    }
                    else if (p_h->nlmsg_type == expected_msg_type)
                    {
                        IPLIB_MESSAGE(("Receive a ack done message.\n"));
                        /* Leave the loop */
                        loop = (1==0);
                        break;
                    }
                    else
                    {
                        /* MISRA happy */
                    }
                    
                    if(function)
                    {
                        function (p_h, args);
                    }
                }
            }
        }
    } while (loop);

end:
    if (l_rsp != NULL)
    {
        IPLIB_FREE(l_rsp);
    }
    IPLIB_RETURN(INFO, l_ret);
}

int nhIcmpv6SocketOpen(uint32_t if_index)
{
    int32_t unicast_hop = NH_MAX_HOP_COUNT, mcast_hop = NH_MAX_HOP_COUNT;
    int sockfd = -1;

    IPLIB_ENTER(TRACE, ("nhIcmpv6SocketOpen"));

    sockfd = socket(AF_INET6, (int)SOCK_RAW, IPPROTO_ICMPV6);
    if (sockfd < 0)
    {
        IPLIB_ERROR(("Cannot open Icmpv6 Raw socket.\n"));
        sockfd = -1;
        goto end;
    }
    /*
    The IPV6_MULTICAST_HOPS option to the setsockopt() function allows an application
    to specify a value between 0 and 255 for the hop limit field.
    Multicast datagrams with a hop limit value of 0 restrict distribution of the multicast
    datagram to applications running on the local host.
    Multicast datagrams with a hop limit value of 1 are forwarded only to hosts on the local link. 
    If a multicast datagram has a hop limit value greater than 1 and a multicast router is attached
    to the sending host's network, multicast datagrams can be forwarded beyond the local link.
    Multicast routers forward the datagram to known networks that have hosts belonging to
    the specified multicast group. The hop limit value is decremented by each multicast router in the path.
    When the hop limit value is decremented to 0, the datagram is not forwarded further.
    */
	if(setsockopt(sockfd, IPPROTO_IPV6, IPV6_UNICAST_HOPS, &unicast_hop, sizeof(unicast_hop)) < 0)
	{
        IPLIB_ERROR(("setsockopt(IPV6_UNICAST_HOPS, %i).\n", unicast_hop));
        (void)close(sockfd);
        sockfd = -1;
        goto end;
        
	}
	if(setsockopt(sockfd, IPPROTO_IPV6, IPV6_MULTICAST_HOPS, &mcast_hop, sizeof(mcast_hop)) < 0)
	{
        IPLIB_ERROR(("setsockopt(IPV6_MULTICAST_HOPS, %i).\n", mcast_hop));
        (void)close(sockfd);
        sockfd = -1;
        goto end;
        
	}
    
    /*set the interface from which multicast packets will be sent.*/
    if (setsockopt(sockfd, IPPROTO_IPV6, IPV6_MULTICAST_IF, &if_index,sizeof(if_index)) < 0)
	{
        IPLIB_ERROR(("setsockopt(IPV6_MULTICAST_IF, %i).\n", if_index));
        (void)close(sockfd);
        sockfd = -1;
        goto end;
        
	}               
    
end:
    KEEP_FIRST_ERRNO();
    IPLIB_RETURN(TRACE, sockfd);
}

void nhIcmpv6SocketClose(int sockfd)
{
    IPLIB_ENTER(TRACE, ("nhIcmpv6SocketClose"));
    if (sockfd >= 0)
    {
        int l_ret;

        if ((l_ret = close(sockfd)) != 0)
        {
            l_ret = close(sockfd);
        }
        KEEP_FIRST_ERRNO();
        
        if (!l_ret)
        {
            sockfd = -1;
        }
    }
    IPLIB_VOID_RETURN(TRACE);
}

/*!
 *\brief
 *  Send a message netlink for dst.
 *  The pid and the seq are managed by the function (unsed from the nl_handle).
 */
ssize_t nhIcmpv6SocketSendMessage(
    int sockfd,struct sockaddr_in6 *dst,uint8_t *buf, int bufLen)
{
    ssize_t l_ret = 0;
    struct iovec iov = {
        .iov_base = (void *)buf,
        .iov_len = bufLen
    };
    struct msghdr msgheader = {
        .msg_name = dst,
        .msg_namelen = sizeof(*dst),
        .msg_iov = &iov,
        .msg_iovlen = 1,
        .msg_control = NULL,
        .msg_controllen = 0U,
        .msg_flags = 0
    };
    IPLIB_ENTER(TRACE, ("nhIcmpv6SocketSendMessage"));


    l_ret = sendmsg(sockfd, &msgheader, 0);
    if (l_ret < 0)
    {
        KEEP_FIRST_ERRNO();
        IPLIB_ERROR(("Unexpected error while sending router solicit message \n"));
    }

    IPLIB_RETURN(TRACE, l_ret);
}
