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
FOS Helper Issue 3
*/

/*
FOS header file for the general helper.
This file is immutable. Do not edit.
*/

#ifndef __NDS_OSI_XIPTUN_H__
#define __NDS_OSI_XIPTUN_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include <nds/xnet.h>
int xnet_ipdatagram_tunnel_open(void);

void xnet_ipdatagram_tunnel_close(const int tunnelFd);

int32_t xnet_ipdatagram_tunnel_get_if(const int tunnelFd,
                                      XNetIfName * const ifName);

#ifdef __cplusplus
};
#endif

#endif /* __NDS_OSI_XIPTUN_H__ */
/* End of File. */
