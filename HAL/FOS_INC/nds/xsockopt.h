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
FOS header file for the socket options helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_OSI_XSOCKOPT_H__
#define __NDS_OSI_XSOCKOPT_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <sys/socket.h>

/* Definitions and types. */
/*  definitions. */
#define XSOCKET_SO_PRIORITY    (12U)

/*  definitions. */
#define XSOCKET_IP_TOS    (1U)
#define XSOCKET_IP_TTL    (2U)

/*  definitions. */
#define XSOCKET_IPV6_TCLASS    (67U)

/* Socket Priorities for Use With XSOCKET_IP_TOS or XSOCKET_IPV6_TCLASS definitions. */
#define XSOCKET_IP_QOS_L2P1_BK    (0x20U)
#define XSOCKET_IP_QOS_L2P0_BE    (0x00U)
#define XSOCKET_IP_QOS_L2P5_VI    (0xA0U)
#define XSOCKET_IP_QOS_L2P7_V0    (0xE0U)
#define XSOCKET_IP_QOS_L2P6_VO    (0xC0U)

/* Socket Priorities Independent of the Protocol definitions. */
#define XSOCKET_SO_PRIORITY_BACKGROUND     (0x1U)
#define XSOCKET_SO_PRIORITY_BEST_EFFORT    (0x0U)
#define XSOCKET_SO_PRIORITY_VIDEO          (0x5U)
#define XSOCKET_SO_PRIORITY_VOICE          (0x7U)

int xsetsockopt(int sockfd,
                int level,
                int optname,
                const void *optval,
                socklen_t optlen);

#ifdef __cplusplus
};
#endif

#endif /* __NDS_OSI_XSOCKOPT_H__ */
/* End of File. */
