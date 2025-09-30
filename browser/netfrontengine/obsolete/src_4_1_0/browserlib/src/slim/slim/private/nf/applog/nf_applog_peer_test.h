/*
	nf_applog_peer_test.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef NF_APPLOG_PEER_TEST_H_PRIVATE
#define NF_APPLOG_PEER_TEST_H_PRIVATE

#include <slim/slim.h>

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_APPLOG_USE_UNITTEST

#define slimFileOpenPeer _widgetlogdebug_slimFileOpenPeer
#define slimFileWritePeer _widgetlogdebug_slimFileWritePeer
#define slimFileReadPeer _widgetlogdebug_slimFileReadPeer
#define slimFileSeekPeer _widgetlogdebug_slimFileSeekPeer
#define slimFileDeletePeer _widgetlogdebug_slimFileDeletePeer
#define slimFileSizePeer _widgetlogdebug_slimFileSizePeer
#define slimTCPOpenPeer _widgetlogdebug_slimTCPOpenPeer
#define slimTCPClosePeer _widgetlogdebug_slimTCPClosePeer
#define slimTCPIsConnectedPeer _widgetlogdebug_slimTCPIsConnectedPeer
#define slimTCPCanReadWritePeer _widgetlogdebug_slimTCPCanReadWritePeer
#define slimTCPConnectPeer _widgetlogdebug_slimTCPConnectPeer
#define slimTCPReadPeer _widgetlogdebug_slimTCPReadPeer
#define slimTCPWritePeer _widgetlogdebug_slimTCPWritePeer

slim_int _widgetlogdebug_slimFileOpenPeer(slim_char *in_fname, slim_int in_mode);
slim_int _widgetlogdebug_slimFileWritePeer(slim_int in_desc, void *in_buf, slim_int in_len);
slim_int _widgetlogdebug_slimFileReadPeer(slim_int in_desc, void *out_buf, slim_int in_len);
slim_int _widgetlogdebug_slimFileSeekPeer(slim_int in_desc, slim_int in_offset, slim_int in_origin);
slim_int _widgetlogdebug_slimFileDeletePeer(slim_char *in_fname);
slim_int _widgetlogdebug_slimFileSizePeer(slim_int in_desc);
slim_int _widgetlogdebug_slimTCPOpenPeer(slim_int in_domain);
void _widgetlogdebug_slimTCPClosePeer(slim_int in_desc);
slim_int _widgetlogdebug_slimTCPIsConnectedPeer(slim_int in_desc);
slim_int _widgetlogdebug_slimTCPCanReadWritePeer(slim_int in_desc, slim_int in_rw);
slim_int _widgetlogdebug_slimTCPConnectPeer(slim_int in_desc, slim_ip_addr *in_addr, slim_int in_port);
slim_int _widgetlogdebug_slimTCPReadPeer(slim_int in_desc, slim_byte *out_buf, slim_int in_len);
slim_int _widgetlogdebug_slimTCPWritePeer(slim_int in_desc, slim_byte *in_buf, slim_int in_len);

#endif /* SLIM_APPLOG_USE_UNITTEST */

SLIM_END_C_LINKAGE

#endif /*NF_APPLOG_PEER_TEST_H_PRIVATE*/

