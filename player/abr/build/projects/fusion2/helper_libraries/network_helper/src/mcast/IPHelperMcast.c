#include <string.h>
#include <errno.h>

#include <nds/xmcast.h>
#include <IPHelperInt.h>
#ifdef _WIN_OS_2
#include <private/private_xmcast.h>
#endif

int32_t xnet_ipv4_mcast_get_ttl(
    int         sockfd,
    uint8_t     *ttl )
{
    int32_t         l_st;
    socklen_t       l_len;
    IPLIB_ENTER(INFO,("xnet_ipv4_mcast_get_ttl"));

    if (ttl == NULL)
    {
        IPLIB_ERROR(("No memory for ttl: pointer is NULL.\n"));
        l_st = -1;
        errno = ENOMEM;
    }
    else
    {
        l_len = sizeof(*ttl);
        l_st = getsockopt(
                    sockfd,
                    IPPROTO_IP,
                    IP_MULTICAST_TTL,
                    ttl,
                    &l_len );
    }

    IPLIB_RETURN(INFO, l_st);
}

int32_t xnet_ipv4_mcast_set_ttl(
    int         sockfd,
    uint8_t     ttl )
{
    int32_t         l_st;
    IPLIB_ENTER(INFO,("xnet_ipv4_mcast_set_ttl"));

    l_st = setsockopt(
                sockfd,
                IPPROTO_IP,
                IP_MULTICAST_TTL,
                &ttl,
                sizeof(ttl));

    IPLIB_RETURN(INFO, l_st);
}

int32_t xnet_ipv4_mcast_set_outgoing_interface(
    int             sockfd,
    struct in_addr  ifAddress )
{
    int32_t         l_st;
    IPLIB_ENTER(INFO,("xnet_ipv4_mcast_set_outgoing_interface"));

    l_st = setsockopt(
                sockfd,
                IPPROTO_IP,
                IP_MULTICAST_IF,
                &ifAddress,
                sizeof(struct in_addr));

    IPLIB_RETURN(INFO, l_st);
}


int32_t xnet_ipv4_mcast_join_group(
    int                         sockfd,
    const XNetIPv4McastRequest  *request )
{
    struct ip_mreq  l_mreq;
    int32_t         l_st;
    IPLIB_ENTER(INFO,("xnet_ipv4_mcast_join_group"));

    if (request == NULL)
    {
        IPLIB_ERROR(("No memory for ip_mreq: request is NULL.\n"));
        l_st = -1;
        errno = ENOMEM;
    }
    else
    {
        memset( &l_mreq, 0, sizeof(l_mreq) );
        memcpy( &l_mreq.imr_multiaddr.s_addr,
                &request->groupAddress,
                sizeof(struct in_addr) );
        memcpy( &l_mreq.imr_interface.s_addr,
                &request->localAddress,
                sizeof(struct in_addr) );

        l_st = setsockopt(
                    sockfd,
                    IPPROTO_IP,
                    IP_ADD_MEMBERSHIP,
                    &l_mreq,
                    sizeof(l_mreq));
    }
    IPLIB_RETURN(INFO, l_st);
}

int32_t xnet_ipv4_mcast_leave_group(
    int                         sockfd,
    const XNetIPv4McastRequest  *request )
{
    struct ip_mreq  l_mreq;
    int32_t         l_st;
    IPLIB_ENTER(INFO,("xnet_ipv4_mcast_leave_group"));

    if (request == NULL)
    {
        IPLIB_ERROR(("No memory for ip_mreq: request is NULL.\n"));
        l_st = -1;
        errno = ENOMEM;
    }
    else
    {
        memset( &l_mreq, 0, sizeof(l_mreq) );
        memcpy( &l_mreq.imr_multiaddr.s_addr,
                &request->groupAddress,
                sizeof(struct in_addr) );
        memcpy( &l_mreq.imr_interface.s_addr,
                &request->localAddress,
                sizeof(struct in_addr) );
    
        l_st = setsockopt(
                    sockfd,
                    IPPROTO_IP,
                    IP_DROP_MEMBERSHIP,
                    &l_mreq,
                    sizeof(l_mreq));
    }
    IPLIB_RETURN(INFO, l_st);
}



