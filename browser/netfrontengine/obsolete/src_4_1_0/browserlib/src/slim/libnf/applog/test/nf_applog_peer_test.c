/*
 * Copyright(c) 2008-2010 ACCESS CO., LTD.
 *
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 */

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_APPLOG
#include <slim/private/nf/applog/nf_applog_test.h>
#include <slim/nf/applog/nf_applog_peer.h>

static slim_bool gRandomPeerFailure = slim_false;

void
set_random_peer_failure(slim_bool in_enable)
{
	gRandomPeerFailure = in_enable;
}

static slim_bool
check_random_peer_fail(void)
{
	if (!gRandomPeerFailure) {
		return slim_false;
	}
	return hit_test(20);
}

slim_int
_widgetlogdebug_slimFileOpenPeer(slim_char *in_fname, slim_int in_mode)
{
	if (check_random_peer_fail()) {
		APPLOG_DP(("AppLog: INFO: slimFileOpenPeer PEER is failed by peer fail test"));
		return SLIM_E_GENERIC;
	}
	return slimFileOpenPeer(in_fname, in_mode);
}

slim_int
_widgetlogdebug_slimFileWritePeer(slim_int in_desc, void *in_buf, slim_int in_len)
{
	if (check_random_peer_fail()) {
		APPLOG_DP(("AppLog: INFO: slimFileWritePeer PEER is failed by peer fail test"));
		return SLIM_E_GENERIC;
	}
	return slimFileWritePeer(in_desc, in_buf, in_len);
}

slim_int
_widgetlogdebug_slimFileReadPeer(slim_int in_desc, void *out_buf, slim_int in_len)
{
	if (check_random_peer_fail()) {
		APPLOG_DP(("AppLog: INFO: slimFileReadPeer PEER is failed by peer fail test"));
		return SLIM_E_GENERIC;
	}
	return slimFileReadPeer(in_desc, out_buf, in_len);
}

slim_int
_widgetlogdebug_slimFileSeekPeer(slim_int in_desc, slim_int in_offset, slim_int in_origin)
{
	if (check_random_peer_fail()) {
		APPLOG_DP(("AppLog: INFO: slimFileSeekPeer PEER is failed by peer fail test"));
		return SLIM_E_GENERIC;
	}
	return slimFileSeekPeer(in_desc, in_offset, in_origin);
}


slim_int
_widgetlogdebug_slimFileDeletePeer(slim_char *in_fname)
{
	if (check_random_peer_fail()) {
		APPLOG_DP(("AppLog: INFO: slimFileDeletePeer PEER is failed by peer fail test"));
		return SLIM_E_GENERIC;
	}
	return slimFileDeletePeer(in_fname);
}

slim_int 
_widgetlogdebug_slimFileSizePeer(slim_int in_desc)
{
	if (check_random_peer_fail()) {
		APPLOG_DP(("AppLog: INFO: slimFileSizePeer PEER is failed by peer fail test"));
		return SLIM_E_GENERIC;
	}
	return slimFileSizePeer(in_desc);
}

slim_int 
_widgetlogdebug_slimTCPOpenPeer(slim_int in_domain)
{
	if (check_random_peer_fail()) {
		APPLOG_DP(("AppLog: INFO: slimTCPOpenPeer PEER is failed by peer fail test"));
		return SLIM_E_GENERIC;
	}
	return slimTCPOpenPeer(in_domain);
}

void 
_widgetlogdebug_slimTCPClosePeer(slim_int in_desc)
{
	if (check_random_peer_fail()) {
		APPLOG_DP(("AppLog: INFO: slimTCPClosePeer PEER is failed by peer fail test"));
		return;
	}
	slimTCPClosePeer(in_desc);
}

slim_int
_widgetlogdebug_slimTCPIsConnectedPeer(slim_int in_desc)
{
	if (check_random_peer_fail()) {
		APPLOG_DP(("AppLog: INFO: slimTCPIsConnectedPeer PEER is failed by peer fail test"));
		return SLIM_E_GENERIC;
	}
	return slimTCPIsConnectedPeer(in_desc);
}

slim_int
_widgetlogdebug_slimTCPCanReadWritePeer(slim_int in_desc, slim_int in_rw)
{
	if (check_random_peer_fail()) {
		APPLOG_DP(("AppLog: INFO: slimTCPCanReadWritePeer PEER is failed by peer fail test"));
		return SLIM_E_GENERIC;
	}
	return slimTCPCanReadWritePeer(in_desc, in_rw);
}

slim_int
_widgetlogdebug_slimTCPConnectPeer(slim_int in_desc, slim_ip_addr *in_addr, slim_int in_port)
{
	if (check_random_peer_fail()) {
		APPLOG_DP(("AppLog: INFO: slimTCPConnectPeer PEER is failed by peer fail test"));
		return SLIM_E_GENERIC;
	}
	return slimTCPConnectPeer(in_desc, in_addr, in_port);
}

slim_int
_widgetlogdebug_slimTCPReadPeer(slim_int in_desc, slim_byte *out_buf, slim_int in_len)
{
	if (check_random_peer_fail()) {
		APPLOG_DP(("AppLog: INFO: slimTCPReadPeer PEER is failed by peer fail test"));
		return SLIM_E_GENERIC;
	}
	return slimTCPReadPeer(in_desc, out_buf, in_len);
}

slim_int
_widgetlogdebug_slimTCPWritePeer(slim_int in_desc, slim_byte *in_buf, slim_int in_len)
{
	if (check_random_peer_fail()) {
		APPLOG_DP(("AppLog: INFO: slimTCPWritePeer PEER is failed by peer fail test"));
		return SLIM_E_GENERIC;
	}
	return slimTCPWritePeer(in_desc, in_buf, in_len);
}

#endif /* SLIM_CONFIG_USE_APPLOG */
