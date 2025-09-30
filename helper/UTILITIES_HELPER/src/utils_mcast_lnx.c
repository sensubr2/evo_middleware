/**
 * @file    utils_mcast.c
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2011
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
 * @project         $project $
 * @component       $component $
 * @interface       $filename$
 * @identifier      $id   $
 * @creation        $date $
 * @author          $author $
 * @version         $revision $
 * @modification    $author:$$date:$$modtime:$
 *
 * @brief
 *
 */
 /*This file has to be compiled for linux platforms only, 
thats why below macro is introduced. CQ975835*/
#ifdef _STORAGE_UTILITIES_DEBUG
#include <stdio.h>
#endif
#if defined(__linux__)
#include <string.h>
#include <errno.h>

#include <nds/xmcast.h>
#ifdef _STORAGE_UTILITIES_DEBUG
#include <arpa/inet.h> 
#endif /* _STORAGE_UTILITIES_DEBUG */

#ifdef _WIN_OS_2
#include <private/private_xmcast.h>
#endif
/* private include*/
#include <utils_priv_int.h>

/**
 ******************************************************************************
 * @brief This function will execute the switch of user context.
 * @return 0/-1 on success/fail
 ******************************************************************
 */
int32_t xnet_ipv4_mcast_get_ttl(int sockfd,uint8_t *ttl)
{
    int32_t         l_st;
    socklen_t       l_len;
    OSI_UTILITIES_ENTER();
	
    if (ttl == NULL)
    {
        OSI_UTILITIES_ERROR(("No memory for ttl: pointer is NULL.\n"));
        l_st = -1;
        errno = ENOMEM;
    }
    else
    {
        l_len = sizeof(*ttl);
        l_st = getsockopt(sockfd,IPPROTO_IP,IP_MULTICAST_TTL,ttl,&l_len );
    }

    OSI_UTILITIES_EXIT(l_st);
    return l_st;
}

int32_t xnet_ipv4_mcast_set_ttl(int sockfd, uint8_t ttl )
{
    int32_t         l_st;
    OSI_UTILITIES_ENTER();

    l_st = setsockopt(sockfd,IPPROTO_IP,IP_MULTICAST_TTL,&ttl,sizeof(ttl));

    OSI_UTILITIES_EXIT(l_st);
    return l_st;
}

int32_t xnet_ipv4_mcast_set_outgoing_interface(int sockfd,struct in_addr ifAddress )
{
    int32_t         l_st;
    OSI_UTILITIES_ENTER();

	display_baseline_version();
	 
    l_st = setsockopt(sockfd,IPPROTO_IP,IP_MULTICAST_IF,&ifAddress,sizeof(struct in_addr));

    OSI_UTILITIES_EXIT(l_st);
    return l_st;
}


int32_t xnet_ipv4_mcast_join_group(int sockfd,const XNetIPv4McastRequest  *request )
{
    struct ip_mreq  l_mreq;
    int32_t         l_st;
    OSI_UTILITIES_ENTER();
	
	display_baseline_version();

    if (request == NULL)
    {
        OSI_UTILITIES_ERROR(("No memory for ip_mreq: request is NULL.\n"));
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

        l_st = setsockopt(sockfd,IPPROTO_IP,IP_ADD_MEMBERSHIP,&l_mreq,sizeof(l_mreq));
    }

    OSI_UTILITIES_EXIT(l_st);
    return l_st;
}

int32_t xnet_ipv4_mcast_leave_group(int sockfd,const XNetIPv4McastRequest  *request )
{
    struct ip_mreq  l_mreq;
    int32_t         l_st;
    OSI_UTILITIES_ENTER();

    if (request == NULL)
    {
        OSI_UTILITIES_ERROR(("No memory for ip_mreq: request is NULL.\n"));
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
    
        l_st = setsockopt(sockfd,IPPROTO_IP,IP_DROP_MEMBERSHIP,&l_mreq,sizeof(l_mreq));
    }

    OSI_UTILITIES_EXIT(l_st);
    return l_st;
}

/*!
 * @brief       Join an IGMPv3 multicast group
 * @param[in]   sockfd Socket
 * @param[in]   request Information about the group to join
 * @return
 *  @li  0      if no error
 *  @li -1      if an error occurs, and the @e errno variable is set to:
 *              - @e ENOMEM: insufficient memory.
 *
 * @sa          xnet_ipv4_mcast_leave_ssm_group
 */
int32_t xnet_ipv4_mcast_join_ssm_group(int sockfd,const XNetIPv4McastSsmRequest  *request )
{
    struct utils_mcast_mreq_src l_mreq_source;
    int32_t         l_st;

    OSI_UTILITIES_ENTER();
	
    if (request == NULL)
    {
        OSI_UTILITIES_ERROR(("No memory for utils_mcast_mreq_src: request is NULL.\n"));
        l_st = -1;
        errno = ENOMEM;
    }
    else
    {
        memset( &l_mreq_source, 0, sizeof(l_mreq_source));

        /* Copying the necessary multicast group details to join ssm group */
        memcpy( &l_mreq_source.umcast_multiaddr.s_addr,
                &request->groupAddress,
                sizeof(struct in_addr));
        memcpy( &l_mreq_source.umcast_srcaddr.s_addr,
                &request->sourceAddress,
                sizeof(struct in_addr));
        memcpy( &l_mreq_source.umcast_iface.s_addr,
                &request->localAddress,
                sizeof(struct in_addr));

        OSI_UTILITIES_INFO(("JoinSSM {MulticastGroup[%s] localInterface[%s] PeerAddr[%s]}\n",
                inet_ntoa(l_mreq_source.umcast_multiaddr),
                inet_ntoa(l_mreq_source.umcast_iface),
                inet_ntoa(l_mreq_source.umcast_srcaddr))); 

        /* Setting up to join in the IGMPv3 multicast group */
        l_st = setsockopt(sockfd,IPPROTO_IP,UTILITIES_MCAST_ADD_SOURCE_MEMBERSHIP,&l_mreq_source,sizeof(l_mreq_source));
        if(l_st < 0)
        {
            /* if an error occurs, and the @e errno variable is set to: ENOMEM: insufficient memory */
            errno = ENOMEM;
        }
    }

    OSI_UTILITIES_EXIT(l_st);
    return l_st;
}

/*!
 * @brief       Leave an IGMPv3 multicast group
 * @param[in]   sockfd Socket
 * @param[in]   request Information about the group to leave
 * @return
 *  @li  0      if no error
 *  @li -1      if an error occurs, and the @e errno variable is set to:
 *              - @e ENOMEM: insufficient memory.
 *  
 * @sa          xnet_ipv4_mcast_join_ssm_group
 */
int32_t xnet_ipv4_mcast_leave_ssm_group(int sockfd,const XNetIPv4McastSsmRequest  *request )
{
    struct utils_mcast_mreq_src l_mreq_source;
    int32_t         l_st;

    OSI_UTILITIES_ENTER();
	
    if (request == NULL)
    {
        OSI_UTILITIES_ERROR(("No memory for utils_mcast_mreq_src: request is NULL.\n"));
        l_st = -1;
        errno = ENOMEM;
    }
    else
    {
        memset( &l_mreq_source, 0, sizeof(l_mreq_source) );

        /* Copying the necessary multicast group details to leave from ssm group */
        memcpy( &l_mreq_source.umcast_multiaddr.s_addr,
                &request->groupAddress,
                sizeof(struct in_addr));
        memcpy( &l_mreq_source.umcast_srcaddr.s_addr,
                &request->sourceAddress,
                sizeof(struct in_addr));
        memcpy( &l_mreq_source.umcast_iface.s_addr,
                &request->localAddress,
                sizeof(struct in_addr));

        OSI_UTILITIES_INFO(("LeaveSSM {MulticastGroup[%s] localInterface[%s] PeerAddr[%s]}\n",
                inet_ntoa(l_mreq_source.umcast_multiaddr),
                inet_ntoa(l_mreq_source.umcast_iface),
                inet_ntoa(l_mreq_source.umcast_srcaddr))); 

        /* Setting up to leave from the IGMPv3 multicast group */
        l_st = setsockopt(sockfd,IPPROTO_IP,UTILITIES_MCAST_DROP_SOURCE_MEMBERSHIP,&l_mreq_source,sizeof(l_mreq_source));
        if(l_st < 0)
        {
            /* if an error occurs, and the @e errno variable is set to: ENOMEM: insufficient memory */
            errno = ENOMEM;
        }
    }

    OSI_UTILITIES_EXIT(l_st);
    return l_st;
}
#endif

