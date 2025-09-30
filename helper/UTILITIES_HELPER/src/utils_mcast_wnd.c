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
#include <string.h>
#include <errno.h>

#include <nds/xmcast.h>

#ifdef _WIN_OS_2
#include <private/private_xmcast.h>
#endif

/* private include*/
#include <utils_priv_int.h>

int32_t xnet_ipv4_mcast_get_ttl(int sockfd,uint8_t *ttl)
{
    int32_t         l_st;

    OSI_UTILITIES_ENTER();

    if (ttl == NULL)
    {
        OSI_UTILITIES_ERROR(("No memory for ttl: pointer is NULL.\n"));
        l_st = -1;
        errno = ENOMEM;
    }
    else
    {
        l_st = 0;
        OSI_UTILITIES_INFO(("The current implementation is a stubbed one.Success will be returned for all invocations\n")); 
    }

    OSI_UTILITIES_EXIT(l_st);
    return l_st;
}

int32_t xnet_ipv4_mcast_set_ttl(int sockfd, uint8_t ttl )
{
    int32_t         l_st;
    OSI_UTILITIES_ENTER();
    
    l_st = 0;
    OSI_UTILITIES_INFO(("The current implementation is a stubbed one.Success will be returned for all invocations\n")); 

    OSI_UTILITIES_EXIT(l_st);
    return l_st;
}

int32_t xnet_ipv4_mcast_set_outgoing_interface(int sockfd,struct in_addr ifAddress )
{
    int32_t         l_st;
    OSI_UTILITIES_ENTER();

    l_st = 0;
    OSI_UTILITIES_INFO(("The current implementation is a stubbed one.Success will be returned for all invocations\n")); 

    OSI_UTILITIES_EXIT(l_st);
    return l_st;
}


int32_t xnet_ipv4_mcast_join_group(int sockfd,const XNetIPv4McastRequest  *request )
{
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
    	l_st = 0;
	OSI_UTILITIES_INFO(("The current implementation is a stubbed one.Success will be returned for all invocations\n")); 
    }

    OSI_UTILITIES_EXIT(l_st);
    return l_st;
}

int32_t xnet_ipv4_mcast_leave_group(int sockfd,const XNetIPv4McastRequest  *request )
{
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
    	l_st = 0;
	OSI_UTILITIES_INFO(("The current implementation is a stubbed one.Success will be returned for all invocations\n")); 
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
    int32_t         l_st;

    OSI_UTILITIES_ENTER();
	
    if (request == NULL)
    {
        OSI_UTILITIES_ERROR(("No memory for ip_mreq_source: request is NULL.\n"));
        l_st = -1;
        errno = ENOMEM;
    }
    else
    {
    	l_st = 0;
	    OSI_UTILITIES_INFO(("The current implementation is a stubbed one.Success will be returned for all invocations\n")); 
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
    int32_t         l_st;

    OSI_UTILITIES_ENTER();
	
    if (request == NULL)
    {
        OSI_UTILITIES_ERROR(("No memory for ip_mreq_source: request is NULL.\n"));
        l_st = -1;
        errno = ENOMEM;
    }
    else
    {
    	l_st = 0;
	    OSI_UTILITIES_INFO(("The current implementation is a stubbed one.Success will be returned for all invocations\n")); 
    }

    OSI_UTILITIES_EXIT(l_st);
    return l_st;
}


