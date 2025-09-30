/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#ifndef SII_PEER_NETWORK_H
#define SII_PEER_NETWORK_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif

SII_BEGIN_C_LINKAGE

/* socket */
typedef sii_opaque FPeerTCPSocket;
typedef sii_opaque FPeerUDPSocket;

typedef void (*FPeerTCPSocket_Callback)(FPeerTCPSocket self, sii_int in_event_type, sii_int in_ret, sii_opaque in_userdata);
typedef void (*FPeerUDPSocket_Callback)(FPeerUDPSocket self, sii_int in_event_type, sii_int in_ret, sii_opaque in_userdata);

#define FPeerSocket_EVENT_READ       0x00000001
#define FPeerSocket_EVENT_WRITE      0x00000002
#define FPeerSocket_EVENT_CONNECT    0x00000004
#define FPeerSocket_EVENT_DISCONNECT 0x00000008

sii_int FPeerTCPSocket_Open(sii_int in_domain, FPeerTCPSocket_Callback in_callback, sii_opaque in_userdata, FPeerTCPSocket *out_self);
void FPeerTCPSocket_Close(FPeerTCPSocket self);
sii_int FPeerTCPSocket_Connect(FPeerTCPSocket self, sii_ip_addr *in_addr, sii_int in_port);
sii_int FPeerTCPSocket_Read(FPeerTCPSocket self, void *out_buf, sii_int in_len, sii_int *out_read);
sii_int FPeerTCPSocket_Write(FPeerTCPSocket self, void *in_buf, sii_int in_len, sii_int *out_written);

sii_int FPeerUDPSocket_Open(sii_int in_domain, FPeerUDPSocket_Callback in_callback, sii_opaque in_userdata, FPeerUDPSocket *out_self);
void FPeerUDPSocket_Close(FPeerUDPSocket self);
sii_int FPeerUDPSocket_RecvFrom(FPeerUDPSocket self, void *out_buf, sii_int in_len, sii_int *out_read, sii_ip_addr *out_addr, sii_int *out_port);
sii_int FPeerUDPSocket_SendTo(FPeerUDPSocket self, void *in_buf, sii_int in_len, sii_int *out_written, sii_ip_addr *in_addr, sii_int in_port);

/* dns */
typedef sii_opaque FPeerDNSTicket;
typedef void (*FPeerDNS_Callback)(FPeerDNSTicket self, sii_int in_ret, sii_opaque in_userdata);

sii_int FPeerDNSTicket_New(sii_char* in_domain, FPeerDNS_Callback in_callback, sii_opaque in_userdata, FPeerDNSTicket *out_self);
void FPeerDNSTicket_Delete(FPeerDNSTicket self);
sii_int FPeerDNSTicket_Resolve(FPeerDNSTicket self, sii_ip_addr *out_addr, sii_word *out_ttl, sii_word in_len, sii_word *out_len);

SII_END_C_LINKAGE

#endif /* SII_PEER_NETWORK_H*/
