/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009 ACCESS CO., LTD. All rights reserved.
 *
 */

#ifndef SII_SOCKET_H
#define SII_SOCKET_H

#ifndef SII_BASE_H
#include <sii/base.h>
#endif
#ifndef SII_PEER_NETWORK_H
#include <sii/peer_network.h>
#endif

SII_BEGIN_C_LINKAGE

/* Network Connection Manager */

/* By calling FNetworkConnectionManager_QueryProc,
   FNetworkConnectionManager asks application whether network connection is allowed by user */
typedef sii_int (*FNetworkConnectionManager_QueryProc)(sii_opaque in_userdata);
sii_int FNetworkConnectionManager_ReplyToQuery(sii_bool in_doconnect);
void FNetworkConnectionManager_SetQueryProc(FNetworkConnectionManager_QueryProc in_callback, sii_opaque in_userdata);

/* Caller of FNetworkConnectionManagerItem_Confirm() (such as nivFContentChannel) can know from FNetworkConnectionManager
   whether network connection is allowed */
typedef void (*FNetworkConnectionManager_ReplyConfirmProc)(sii_int in_ret, sii_opaque in_userdata);
typedef struct FNetworkConnectionManagerItem_ FNetworkConnectionManagerItem;
FNetworkConnectionManagerItem *FNetworkConnectionManagerItem_New(FNetworkConnectionManager_ReplyConfirmProc in_callback, sii_opaque in_userdata);
sii_int FNetworkConnectionManagerItem_Confirm(FNetworkConnectionManagerItem *self);
void FNetworkConnectionManagerItem_Delete(FNetworkConnectionManagerItem *self);


/* EVENT */
#define FSocket_EVENT_READ         FPeerSocket_EVENT_READ
#define FSocket_EVENT_WRITE        FPeerSocket_EVENT_WRITE
#define FSocket_EVENT_CONNECT      FPeerSocket_EVENT_CONNECT
#define FSocket_EVENT_DISCONNECT   FPeerSocket_EVENT_DISCONNECT

/* TCP */
typedef FPeerTCPSocket FTCPSocket;
typedef FPeerTCPSocket_Callback FTCPSocket_Callback;

#define FTCPSocket_Open(in_domain, in_callback, in_userdata, out_self) (FPeerTCPSocket_Open((in_domain), (in_callback), (in_userdata), (out_self)))
#define FTCPSocket_Close(self) (FPeerTCPSocket_Close(self))
#define FTCPSocket_Connect(self, in_addr, in_port) (FPeerTCPSocket_Connect((self), (in_addr), (in_port)))
#define FTCPSocket_Read(self, out_buf, in_len, out_read) (FPeerTCPSocket_Read((self), (out_buf), (in_len), (out_read)))
#define FTCPSocket_Write(self, in_buf, in_len, out_written) (FPeerTCPSocket_Write((self), (in_buf), (in_len), (out_written)))

SII_END_C_LINKAGE

#endif
