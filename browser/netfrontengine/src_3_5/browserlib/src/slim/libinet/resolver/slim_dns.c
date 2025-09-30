/*
	slim_dns.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libinet.h>

#ifdef SLIM_CONFIG_USE_DNS

/* API */

slim_int
TDNS_Initialize(TDNS *self, TDNSWakeUpCallbackProc in_callback, slim_opaque in_callback_aux)
{
	slim_int err;
	SLIM_LOG_FUNCENTER(DNS, Initialize, self, (""));
	err = slimDNSInitializePeer(in_callback, in_callback_aux, (TDNSPeer *)self);
	SLIM_LOG_FUNCEXIT(("ret=%d", err));
	if (err != SLIM_E_OK)
		return err;
	SLIM_LOG_FUNCENTER(DNS, SetMode, self, ("IPV4Only"));
	err = slimDNSSetModePeer((TDNSPeer)*self, SLIM_DNS_MODE_IPV4_ONLY);
	SLIM_LOG_FUNCEXIT(("ret=%d", err));
	if (err != SLIM_E_OK) {
		TDNS_Finalize((TDNSPeer *)self);
		return err;
	}
	return err;
}

void
TDNS_Finalize(TDNS *self)
{
	SLIM_LOG_FUNCENTER(DNS, Finalize, self, (""));
	slimDNSFinalizePeer((TDNSPeer)*self);
	SLIM_LOG_FUNCEXIT((""));
	*self = slim_nil;
}

void
TDNS_SetServer(TDNS *self, slim_ip_addr *in_prim_svr, slim_ip_addr *in_sec_svr)
{
	SLIM_LOG_FUNCENTER(DNS, SetServer, self,
					   ("prime=%d.%d.%d.%d second=%d.%d.%d.%d",
						in_prim_svr ? in_prim_svr->fAddr[0] : 0,
						in_prim_svr ? in_prim_svr->fAddr[1] : 0,
						in_prim_svr ? in_prim_svr->fAddr[2] : 0,
						in_prim_svr ? in_prim_svr->fAddr[3] : 0,
						in_sec_svr ? in_sec_svr->fAddr[0] : 0,
						in_sec_svr ? in_sec_svr->fAddr[1] : 0,
						in_sec_svr ? in_sec_svr->fAddr[2] : 0,
						in_sec_svr ? in_sec_svr->fAddr[3] : 0));
	slimDNSSetServerPeer((TDNSPeer)*self, in_prim_svr, in_sec_svr);
	SLIM_LOG_FUNCEXIT((""));
}

slim_int
TDNS_GetTicket(TDNS *self, slim_char *in_domain, slim_int in_len)
{
	slim_int err;
	SLIM_LOG_FUNCENTER(DNS, RequestResolve, self, ("%s", in_domain));
	err = slimDNSRequestResolvePeer((TDNSPeer)*self, in_domain, in_len);
	SLIM_LOG_FUNCEXIT(("ret=%d", err));
#ifdef SLIM_CONFIG_DEBUG
	if (err == SLIM_E_GENERIC) {
		SLIM_DP(("DNS: GENERIC Error has occured."));
	} else if (err == SLIM_E_IOSLEEP) {
		SLIM_DP(("DNS: enter IO SLEEP."));
	}
#endif
	return err;
}

void
TDNS_ReleaseTicket(TDNS *self, slim_int in_ticket_id)
{
	SLIM_LOG_FUNCENTER(DNS, RequestCancel, self, ("ticket=%d", in_ticket_id));
	slimDNSRequestCancelPeer((TDNSPeer)*self, in_ticket_id);
	SLIM_LOG_FUNCEXIT((""));
}

slim_int
TDNS_LookUp(TDNS *self, slim_int in_ticket_id)
{
	slim_int err;
	SLIM_LOG_FUNCENTER(DNS, IsResolved, self, ("ticket=%d", in_ticket_id));
	err = slimDNSIsResolvedPeer((TDNSPeer)*self, in_ticket_id);
	SLIM_LOG_FUNCEXIT(("ret=%d", err));
#ifdef SLIM_CONFIG_DEBUG
	if (err == SLIM_E_GENERIC) {
		SLIM_DP(("DNS: GENERIC Error has occured."));
	} else if (err == SLIM_E_IOSLEEP) {
		SLIM_DP(("DNS: enter IO SLEEP."));
	} else if (err == SLIM_E_TIMEDOUT) {
		SLIM_DP(("DNS: Request has been timed out."));
	}
#endif
	return err;
}

slim_int
TDNS_GetAddress(TDNS *self, slim_int in_ticket_id, slim_ip_addr *out_addr, slim_int in_n, slim_word *out_ttl)
{
	slim_int err;
	SLIM_LOG_FUNCENTER(DNS, GetAddress, self, ("ticker=%d n=%d", in_ticket_id, in_n));
	err = slimDNSGetAddressPeer((TDNSPeer)*self, in_ticket_id, out_addr, in_n, out_ttl);
	SLIM_LOG_FUNCEXIT(("ret=%d addr=%d.%d.%d.%d ttl=%d", err,
					   out_addr->fAddr[0], out_addr->fAddr[1],
					   out_addr->fAddr[2], out_addr->fAddr[3], *out_ttl));
#ifdef SLIM_CONFIG_DEBUG
	if (err == SLIM_E_GENERIC) {
		SLIM_DP(("DNS: GENERIC Error has occured."));
	} else if (err == SLIM_E_NOTFOUND) {
		SLIM_DP(("DNS: No entry."));
	}
#endif
	return err;
}

/* Change Lookup mode
 *   in_mode: SLIM_DNS_MODE_IPV4_ONLY: Lookup A record only
 *            SLIM_DNS_MODE_IPV6:      First,  Lookup AAAA record and then lookup A record.
 */
void
TDNS_SetMode(TDNS *self, slim_int in_mode)
{
	slim_int err;
	SLIM_LOG_FUNCENTER(DNS, SetMode, self, ("mode=%s", (in_mode == SLIM_DNS_MODE_IPV4_ONLY) ? "IPV4Only" : "IPV6"));
	err = slimDNSSetModePeer((TDNSPeer)*self, in_mode);
	SLIM_LOG_FUNCEXIT(("ret=%d", err));
#ifdef SLIM_CONFIG_DEBUG
	if (err == SLIM_E_GENERIC) {
		SLIM_DP(("DNS: GENERIC Error has occured."));
	}
#endif
}

void
TDNS_SetDNSPort(TDNS *self, slim_int in_port)
{
	SLIM_LOG_FUNCENTER(DNS, SetDNSPort, self, ("port=%d", in_port));
	slimDNSSetDNSPortPeer((TDNSPeer)*self, in_port);
	SLIM_LOG_FUNCEXIT((""));
}

void
TDNS_SetMaxRetry(TDNS *self, slim_int in_retry)
{
	SLIM_LOG_FUNCENTER(DNS, SetMaxRetry, self, ("retry=%d", in_retry));
	slimDNSSetMaxRetryPeer((TDNSPeer)*self, in_retry);
	SLIM_LOG_FUNCEXIT((""));
}

void
TDNS_SetRetryInterval(TDNS *self, slim_int in_interval)
{
	SLIM_LOG_FUNCENTER(DNS, SetRetryInterval, self, ("interval=%d", in_interval));
	slimDNSSetRetryIntervalPeer((TDNSPeer)*self, in_interval);
	SLIM_LOG_FUNCEXIT((""));
}

#endif /* SLIM_CONFIG_USE_DNS */
