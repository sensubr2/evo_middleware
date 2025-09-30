/*!
 * @file    utils_sockopt.c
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
 *
 * @project         : FusionOS Helper
 * @component       : Utlilies Helper
 * @interface       : utils_sockopt.c
 * @author          : Helpers Team
 * @description     : The client requires the ability to manipulate socket options. The restricted 
 *                    subset of IEEE Std 1003.1-2004, which is the basis of Fusion-OS, does provide 
 *                    the function setsockopt(), however this only supports a limited set of socket 
 *                    options. This additional function and set of socket options, allow setting 
 *                    socket options not contained in IEEE Std 1003.1-2004.
 * @endverbatim
 *
 */

/* Public includes */
#if defined (_STORAGE_UTILITIES_DEBUG)
#include    <stdio.h>
#endif
#include    <sys/types.h>
#include    <string.h>
#include    <errno.h>

/* Private include */
#include    <utils_priv_int.h>
#include    "nds/xsockopt.h"

/*!
 * @brief       Set options on sockets
 *
 * @pre         The socket has been opened
 *
 * @param[in]   sockfd      Socket file descriptor.
 * @param[in]   level       The level at which the socket option is to be applied.
 *                          The value of this parameter shall be chosen appropriately from the values
 *                          @b SOL_SOCKET, @b IPPROTOTO_IP or @b IPPROTOTO_IPV6 
 * @param[in]   optname     The name of the option to change.
 * @param[in]   optval      Pointer to the new option value.
 * @param[in]   optlen      The size of the option value.
 * @return      @li Return @t 0 to indicate success
 *              @li Return @t -1 to indicate an error, with @e errno set to one of the following error conditions:
 *                          - @e EBADF - The argument @t sockfd is not valid.
 *                          - @e EINVAL - The specified option is invalid at the socket level, or the socket has been shut down.
 *                          - @e EISCONN - The socket is already connected, and the specified option cannot be set while the socket is connected.
 *                          - @e ENOPROTOOPT - The option is unknown at the specified socket level.
 *                          - @e ENOMEM - There was insufficient memory available for the opeartion to complete.
 *                          - @e ENOBUFS - Insufficient resources are available in the system to complete the call.
 * @sa          @t setsockopt @n
 *
 * @b Example 
 * @li Code snippet for IPv4 and socket priority:
 * @code
    unsigned int    ip_opt      = XSOCKET_IP_QOS_L2P5_VI;
    int             sock_opt    = XSOCKET_SO_PRIORITY_VIDEO;
    // For IPv4 traffic
    if(xsetsockopt(fd, IPPROTO_IP, XSOCKET_IP_TOS, &ip_opt, sizeof(ip_opt)) == 0)
    {
        if((xsetsockopt(fd, SOL_SOCKET, XSOCKET_SO_PRIORITY,&sock_opt, sizeof(sock_opt)) == 0))
        {
            // The IPv4 datagrams sent out of socket fd will now carry the value 0xA0 in the TOS field.
        }
        else
        {
            // Error.
        }
    }
 *
 * @endcode
 *
 * @li Code snippet for IPv6 and socket priority:
 * @code
    unsigned int    ip_opt      = XSOCKET_IP_QOS_L2P5_VI;
    int             sock_opt    = XSOCKET_SO_PRIORITY_VIDEO;
    // For IPv6 traffic
    if(xsetsockopt(fd, IPPROTO_IPV6, XSOCKET_IPV6_TCLASS, &ip_opt,sizeof(ip_opt)) == 0)
    {
        if ((xsetsockopt(fd, SOL_SOCKET, XSOCKET_SO_PRIORITY,&sock_opt, sizeof(sock_opt)) == 0))
        {
            // The IPv6 datagrams sent out of socket fd will now carry the value 0xA0 in the TOS field.
        }
        else
        {
            // Error.
        }
    }
 * @endcode
 */
int xsetsockopt (   int sockfd,
                    int level,
                    int optname,
                    const void *optval,
                    socklen_t optlen )
{
    if(setsockopt(sockfd, level, optname, optval, optlen) < 0)
    {
        /* Error */
        OSI_UTILITIES_ERROR(("setsockopt failed :: errno[%d][%s]",errno,strerror(errno)));
        return -1;
    }

    return 0;
}

