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
#include <stdio.h>
#if defined(__linux__)
#include <string.h>
#include <errno.h>

#include <nds/xmcast.h>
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

    l_st = setsockopt(sockfd,IPPROTO_IP,IP_MULTICAST_IF,&ifAddress,sizeof(struct in_addr));

    OSI_UTILITIES_EXIT(l_st);
    return l_st;
}


int32_t xnet_ipv4_mcast_join_group(int sockfd,const XNetIPv4McastRequest  *request )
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

#endif

