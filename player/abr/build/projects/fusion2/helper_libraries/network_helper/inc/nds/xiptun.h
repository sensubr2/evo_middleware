/**
 * @file       xiptun.h 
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
 * @project             $project $
 * @component           $component $
 * @interface           $filename$
 * @identifier          $id   $
 * @creation            $date $
 * @author              $author $
 * @version             $revision $
 * @modification        $author:$$date:$$modtime:$
 *
 * @brief       IP_TUN LIB interface 
 */
#ifndef _NDS_IPTUN_H_
#define _NDS_IPTUN_H_

#ifndef _NDS_XNET_H_
#error "You have to include xnet.h in your .c file!"
#endif

#ifdef __cplusplus
extern "C"
{
#endif

/* Posix headers */
#include <stdint.h>

/**
 * @mainpage IP_TUN
 * 
 * IP_TUN Header File
 *
 * The library is a set of functions which allows to 
 * manage the @li @b IP @b Datagram @b Tunnel group, 
 * in which the functions allow to open,
 * close and get the interface name of IP datagram tunnel.
 * The network helper header files xnet.h should be included
 * with this header file.
 *
 **/

/*!
 * @addtogroup  IP_DATAGRAM_TUNNEL
 * @brief
 *      Function to open, close and get the interface name of the IP datagram tunnel.
 * @{
 */
/*!
 * @brief
 *  Open a file descriptor on the IP datagram tunnel. From this fd, the client can get IP datagram send through the interface associated with the IP datagram.
 * @return
 *  @li >=0 the file descriptor value.
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM Insufficient memory to complete the operation.
 * @sa
 *  xnet_ipdatagram_tunnel_close, xnet_ipdatagram_tunnel_get_if
 */
int xnet_ipdatagram_tunnel_open(void);


/*!
 * @brief
 *  Close the file descriptor on the IP datagram tunnel.
 * @param[in]
 *  tunnelFd The file descriptor on the IP datagram tunnel.
 * @sa
 *  xnet_ipdatagram_tunnel_open, xnet_ipdatagram_tunnel_get_if
 */
void xnet_ipdatagram_tunnel_close(const int tunnelFd);

/*!
 * @brief
 *  Get the name of the interface to which the IP datagram tunnel
 *  is connected to.
 * @param[in]
 *  tunnelFd The file descriptor on the IP datagram tunnel.
 * @param[out]
 *  ifName The interface name.
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set:
 *  - @e ENOMEM Insufficient memory to complete the operation.
 * @sa
 *  xnet_ipdatagram_tunnel_open, xnet_ipdatagram_tunnel_close
 */
int32_t xnet_ipdatagram_tunnel_get_if(
        const int tunnelFd,
        XNetIfName * const ifName);

/** @} 
 * End of group belonging
 */

#ifdef __cplusplus
};
#endif

#endif /*_NDS_IPTUN_H_*/
