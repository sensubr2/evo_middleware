/**
 * @file       xmcast.h 
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2008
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
 * @brief       IP_HELPER LIB interface 
 */
#ifndef _NDS_XMCAST_H_
#define _NDS_XMCAST_H_

#include <sys/socket.h>
#include <netinet/in.h>
#include <stdint.h>

/*!
 * @addtogroup  NETWORK_MULTICAST
 * @brief
 *      Functions related to multicast.
 * @{
 */

#define XNET_IPV4_MCAST_IS_MCAST_ADDRESS(a) \
    ((((in_addr_t)(a)) & 0xF0000000) == 0xE0000000)

#define XNET_IPV4_MCAST_IS_SSM_ADDRESS(a) \
    ((((in_addr_t)(a)) & 0xFF000000) == 0xE8000000)


/*!
 * @brief
 *  Request that defines a multicast group:
 *  @li @e groupAddress specifies the group IP address.
 *  @li @e localAddress 
 * @sa
 *  xnet_ipv4_mcast_join_group, xnet_ipv4_mcast_leave_group
 */
typedef struct
{
    struct in_addr  groupAddress;
    struct in_addr  localAddress;
} XNetIPv4McastRequest;

/*!
 * @brief
 *  Request that defines an IGMPv3 multicast group:
 *  @li @e groupAddress specifies the group IP address.
 *  @li @e sourceAddress 
 *  @li @e localAddress 
 * @sa
 *  xnet_ipv4_mcast_join_ssm_group, xnet_ipv4_mcast_leave_ssm_group
 */
typedef struct
{
    struct in_addr  groupAddress;
    struct in_addr  sourceAddress;
    struct in_addr  localAddress;
} XNetIPv4McastSsmRequest;


/*!
 * @brief
 *  Retrieve the default TTL of a packet sent by the socket
 * @param[in]
 *   sockfd Socket
 * @param[out]
 *   ttl The retrieved TTL
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set to:
 *  - @e ENOMEM: insufficient memory.
 * @par Description
 *  
 * @sa
 *  xnet_ipv4_mcast_set_ttl
 */
extern int32_t xnet_ipv4_mcast_get_ttl(
    int         sockfd,
    uint8_t     *ttl );

/*!
 * @brief
 *  Set the TTL for multicast packets
 * @param[in]
 *   sockfd Socket
 * @param[out]
 *   ttl The TTL to set
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set to:
 *  - @e ENOMEM: insufficient memory.
 * @par Description
 *  
 * @sa
 *  xnet_ipv4_mcast_get_ttl
 */
extern int32_t xnet_ipv4_mcast_set_ttl(
    int         sockfd,
    uint8_t     ttl );


/*!
 * @brief
 *  Set the outgoing interface of multicast packets sent by the socket
 * @param[in]
 *   sockfd Socket
 * @param[in]
 *   sockfd Address of the outgoing interface
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set to:
 *  - @e ENOMEM: insufficient memory.
 * @par Description
 *  The multicast traffic generated in this socket will be ouput to the
 *    chosen interface
 * @sa
 *  
 */
extern int32_t xnet_ipv4_mcast_set_outgoing_interface(
    int             sockfd,
    struct in_addr  ifAddress );


/*!
 * @brief
 *  Join a multicast group
 * @param[in]
 *   sockfd Socket
 * @param[in]
 *   request Information about the group to join
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set to:
 *  - @e ENOMEM: insufficient memory.
 * @par Description
 *  
 * @sa
 *  xnet_ipv4_mcast_leave_group
 */
extern int32_t xnet_ipv4_mcast_join_group(
    int                         sockfd,
    const XNetIPv4McastRequest  *request );

/*!
 * @brief
 *  Leave a multicast group
 * @param[in]
 *   sockfd Socket
 * @param[in]
 *   request Information about the group to leave
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set to:
 *  - @e ENOMEM: insufficient memory.
 * @par Description
 *  
 * @sa
 *  xnet_ipv4_mcast_join_group
 */
extern int32_t xnet_ipv4_mcast_leave_group(
    int                         sockfd,
    const XNetIPv4McastRequest  *request );

/*!
 * @brief
 *  Join an IGMPv3 multicast group
 * @param[in]
 *   sockfd Socket
 * @param[in]
 *   request Information about the group to join
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set to:
 *  - @e ENOMEM: insufficient memory.
 * @par Description
 *  
 * @sa
 *  xnet_ipv4_mcast_leave_ssm_group
 */
extern int32_t xnet_ipv4_mcast_join_ssm_group(
    int                         sockfd,
    const XNetIPv4McastSsmRequest  *request );

/*!
 * @brief
 *  Leave an IGMPv3 multicast group
 * @param[in]
 *   sockfd Socket
 * @param[in]
 *   request Information about the group to leave
 * @return
 *  @li  0 if no error
 *  @li -1 if an error occurs, and the @e errno variable is set to:
 *  - @e ENOMEM: insufficient memory.
 * @par Description
 *  
 * @sa
 *  xnet_ipv4_mcast_join_ssm_group
 */
extern int32_t xnet_ipv4_mcast_leave_ssm_group(
    int                         sockfd,
    const XNetIPv4McastSsmRequest  *request );



/*! @} */

#endif
