/*
	pushpeer.h
	Copyright(c) 2003-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_PUSH_PEER_H
#define SLIM_PUSH_PEER_H

SLIM_BEGIN_C_LINKAGE

SLIM_API slim_int appPushOpenPeer(void);
SLIM_API slim_int appPushGetDataPeer(slim_int in_session,
							slim_bool in_delete,
                            slim_char *out_header_buf,
                            slim_int *inout_header_len,
                            slim_char *out_body_buf,
                            slim_int *inout_body_len);
SLIM_API void appPushClosePeer(slim_int in_session);

SLIM_END_C_LINKAGE

#endif

