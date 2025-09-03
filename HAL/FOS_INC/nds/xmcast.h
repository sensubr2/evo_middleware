/*
Copyright ((c)) NDS Limited 2005-2017

P R O P R I E T A R Y  &  C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

P L E A S E     N O T E :

This header file has been automatically generated from a source
Specification file in XML format.
*/
/*
FOS Helper Issue 19
*/

/*
FOS header file for the ipv4 multicast helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_OSI_XMCAST_H__
#define __NDS_OSI_XMCAST_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <sys/socket.h>
#include <netinet/in.h>
#include <stdint.h>

/* Definitions and types. */
/*  definitions. */
#define XNET_IPV4_MCAST_IS_MCAST_ADDRESS(a)    ((((in_addr_t)(a)) & 0xF0000000) == 0xE0000000)
#define XNET_IPV4_MCAST_IS_SSM_ADDRESS(a)      ((((in_addr_t)(a)) & 0xFF000000) == 0xE8000000)

/* XNetIPv4McastRequest structure */
typedef struct XNetIPv4McastRequest_cdi
{
    struct in_addr  groupAddress;
    struct in_addr  localAddress;
} XNetIPv4McastRequest;

/* XNetIPv4McastSsmRequest structure */
typedef struct XNetIPv4McastSsmRequest_cdi
{
    struct in_addr  groupAddress;
    struct in_addr  sourceAddress;
    struct in_addr  localAddress;
} XNetIPv4McastSsmRequest;

int32_t xnet_ipv4_mcast_get_ttl(int sockfd,
                                uint8_t *ttl);

int32_t xnet_ipv4_mcast_set_ttl(int sockfd,
                                uint8_t ttl);

int32_t xnet_ipv4_mcast_set_outgoing_interface(int sockfd,
                                               struct in_addr ifAddress);

int32_t xnet_ipv4_mcast_join_group(int sockfd,
                                   const XNetIPv4McastRequest *request);

int32_t xnet_ipv4_mcast_leave_group(int sockfd,
                                    const XNetIPv4McastRequest *request);

int32_t xnet_ipv4_mcast_join_ssm_group(int sockfd,
                                       const XNetIPv4McastSsmRequest *request);

int32_t xnet_ipv4_mcast_leave_ssm_group(int sockfd,
                                        const XNetIPv4McastSsmRequest *request);

#ifdef __cplusplus
};
#endif

#endif /* __NDS_OSI_XMCAST_H__ */
/* End of File. */
