/*
	slim_peer_dns.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/*
	 Architecture Overview

				 +--+				 +--+
	 Descriptor	 |	|				 |	|	0..SLIM_DNS_MAX_DESCRIPTORS
				 +--+				 +--+
				   |\\__			/  |
				   | \	\__		   /   |
				   |  \	   \	  /	   |
				 +--+ +--+ +--+ +--+ +--+
	 Ticket		 |	| |	 | |  | |  | |	|	0..SLIM_DNS_MAX_TICKETS
				 +--+ +--+ +--+ +--+ +--+
				  |	 __/  __/	_/	__/
				  |	/___/	 __/___/
				  |/		/ /
				 +--+	   +--+		 +--+
	 Server		 |	|	   |  |		 |	|	0..SLIM_DNS_MAX_NUM_SERVERS
				 +--+	   +--+		 +--+

   Ticket: One for each transaction. A ticket issue DNS requests to
           the servers retrying one by one if the requests fails. A
           ticket has a reference counter and shared by multiple
           entity on the upper layer in the browser's case, by
           THTTPStream's.

           For performance reason, we need to implement reference
           counter for each platform, or serialize all the request,
           i.e. only allow one ticket.

   Server: One for each DNS server. A server has an IP address. We
           have two server by default. One for the primary DNS server
           and the other for the secondary DNS server.

   Descriptor: One for each DNS server in the current implementation.
               A descriptor has one UDP socket. Windows uses separate
               sockets for each concurrent transaction and reuse it
               when one finishes it.
 */

#include <slim/libcore.h>

#ifdef SLIM_CONFIG_USE_DNS

#ifndef SLIM_CONFIG_USE_DNSPEER
#ifdef STB_PATCHES_133 
/* empty define only to mark the addition of the above line to this file 
	which excludes the compilation of this internal DNS peer 
	and allows the inclusion of an external DNS peer*/
#endif

/* macro */

#ifdef SLIM_CONFIG_DNS_DEBUG
#define SLIM_DNS_DP(self, msg) SLIM_DP(msg)
#else
#define SLIM_DNS_DP(self, msg) ((void)0)
#endif

/* Resource Record type */
#define	SLIM_DNS_RR_TYPE_A		0x01
#define	SLIM_DNS_RR_TYPE_AAAA	0x1c

/* configurations */
#define SLIM_DNS_MAX_DOMAINNAME 255
#define SLIM_DNS_BUFSIZE		512
#define SLIM_DNS_MAX_TICKETS	8
#define SLIM_DNS_RETRY_INTERVAL	5000	/* 5 sec */
#define SLIM_DNS_MAX_NUM_SERVERS 2

/* below is not customizable */
#define SLIM_DNS_DESCRIPTORS		2	/* For the primary and secondary DNS */

/* constants below are based on RFC 883 */
#define SLIM_DNS_MAX_DOMAINLABEL	63
#define SLIM_DNS_DEFAULT_PORT		53
#define SLIM_DNS_DEFAULT_MAX_RETRY	2


/* constants for DNSTicket.fState */
enum {
	SLIM_DNS_STATE_DORMANT,
	SLIM_DNS_STATE_OPEN,
	SLIM_DNS_STATE_SENDING,
	SLIM_DNS_STATE_RECEIVING,
	SLIM_DNS_STATE_RECEIVED,
	SLIM_DNS_STATE_DONE,
	SLIM_DNS_STATES
};


typedef struct DNSTicket_ DNSTicket;
struct DNSTicket_ {
	slim_int fState;
	slim_byte fDomainName[SLIM_DNS_MAX_DOMAINNAME + 1];
	slim_byte fRecvBuf[SLIM_DNS_BUFSIZE];
	slim_short fRecvLen;
	slim_half fRequestID;
	slim_int fStartTick;
	slim_half fQueryType;
	slim_byte fCurServer;
	slim_byte fRetryCount;
	slim_int fRefCount;
	slim_int fErrorCode;
};

typedef struct DNSResolver_ DNSResolver;
struct DNSResolver_ {
	/* configs */
	slim_int fDNSPort;
	slim_int fMaxRetry;
	slim_int fInitialRetryInterval;
	/* data */
	DNSTicket fTicket[SLIM_DNS_MAX_TICKETS];
	slim_half fRequestNo;
	slim_int fDescritorTable[SLIM_DNS_DESCRIPTORS];
	slim_byte fBuf[SLIM_DNS_BUFSIZE];
	slim_ip_addr fServer[SLIM_DNS_MAX_NUM_SERVERS];
	slim_byte fNumOfServer;
	slim_byte fLastOKSvr;
	slim_int fMode;
	/* callback */
	TDNSWakeUpCallbackProc fWakeUpCallbackProc;
	slim_opaque fWakeUpCallbackAux;
	slim_int fSleep;
};

/* composing DNS request packet utility */
static slim_int
dns_name_copy(slim_byte *in_dest, slim_int in_destlen, slim_byte *in_name)
{
	slim_byte *dest, *p_len, c;
	slim_int comp_len;

	if (in_destlen < 1)
		return -1;
	dest = in_dest;
	comp_len = 0;
	p_len = dest;
	dest++; in_destlen--;
	for (;;){
		if (in_destlen < 1)
			return -1;
		c = *in_name++;
		if (c == 0){
			if (comp_len > SLIM_DNS_MAX_DOMAINLABEL || comp_len == 0)
				return -1;
			*p_len = (slim_byte)comp_len;
			*dest++ = 0;
			return dest - in_dest;
		}else if (c == '.'){
			if (comp_len > SLIM_DNS_MAX_DOMAINLABEL || comp_len == 0)
				return -1;
			*p_len = (slim_byte)comp_len;
			p_len = dest; comp_len = 0;
			dest++; in_destlen--;
		}else{
			*dest++ = c; in_destlen--;
			comp_len++;
		}
	}
}

/* parsing DNS response packet utility */
static slim_bool
dns_name_skip(slim_byte **inout_buf, slim_int *inout_len)
{
	slim_byte *p;
	slim_int c, len;

	p = *inout_buf; len = *inout_len;
	while (len > 0){
		c = *p++; len--;
		if (c == 0)
			break;
		switch (c & 0xC0){
		case 0:
			if (len < c)
				return slim_false;
			p += c; len -= c;
			continue;
		case 0xC0:
			if (len < 1)
				return slim_false;
			p++; len--;
			break;
		default:
			return slim_false;
		}
		break;
	}
	*inout_buf = p;
	*inout_len = len;
	return slim_true;
}

static slim_int
dns_address_get(slim_byte *in_buf, slim_int in_len, slim_ip_addr *out_addr, slim_int in_n, slim_word *out_ttl)
{
	slim_byte *p = in_buf;
	slim_int len = in_len;
	slim_int res_code, queries, answers, n, type, klass, founds, size;
	slim_word ttl;

	/* analyse header */
	if (in_len <= 12)
		return SLIM_E_GENERIC;
	p += 3;
	res_code = *p++ & 0x000F;
	queries = (slim_int)*p++ << 8; queries |= (slim_int)*p++;
	answers = (slim_int)*p++ << 8; answers |= (slim_int)*p++;
	if (res_code == 3 || answers == 0)	/* res_code == 3 .. NOTFOUND */
		return SLIM_E_NOTFOUND;
	p += 4;
	len -= 12;

	/* skip query record(s) */
	for (; queries > 0; queries--){
		if (!dns_name_skip(&p, &len))
			return SLIM_E_GENERIC;
		if (len < 4)
			return SLIM_E_GENERIC;
		p += 4; len -= 4;
	}

	/* collect A RR (C_IN) */
	size = sizeof(slim_ip_addr);
	size -= SLIM_OFFSETOF(slim_ip_addr, fAddr);
	founds = 0;
	for (; answers > 0; answers--){
		if (!dns_name_skip(&p, &len))
			break;
		if (len < 10)
			break;
		type = (slim_int)*p++ << 8; type |= (slim_int)*p++;
		klass = (slim_int)*p++ << 8; klass |= (slim_int)*p++;
		ttl = (slim_word)*p++ << 24; ttl |= (slim_word)*p++ << 16;
		ttl |= (slim_word)*p++ << 8; ttl |= (slim_word)*p++;
		n = (slim_int)*p++ << 8; n |= (slim_int)*p++;
		len -= 10;
		if (len < n)
			break;
		if (type == SLIM_DNS_RR_TYPE_A && klass == 1 && n == 4){	/* type 1 .. A RR; klass 1 .. C_IN */
			if (founds < in_n && out_addr) {
				out_addr[founds].fType = SLIM_IP_ADDR_TYPE_V4;
				slim_memcpy(&out_addr[founds].fAddr[0], p, size);
				if (out_ttl)
					out_ttl[founds] = ttl;
			}
			founds++;
			if (founds == in_n)
				break;
		} else if (type == SLIM_DNS_RR_TYPE_AAAA && klass == 1 && n == 16){ /* type 0x1c .. AAAA RR; klass 1 .. C_IN */
			if (founds < in_n && out_addr) {
				out_addr[founds].fType = SLIM_IP_ADDR_TYPE_V6;
				slim_memcpy(&out_addr[founds].fAddr[0], p, size);
				if (out_ttl)
					out_ttl[founds] = ttl;
			}
			founds++;
			if (founds == in_n)
				break;
		}
		p += n; len -= n;
	}
	return founds;
}

#ifdef SLIM_CONFIG_DNS_DEBUG
slim_char *
DNSResolver_DebugStateName(slim_int in_state)
{
	switch (in_state) {
	case SLIM_DNS_STATE_DORMANT:
		return SLIM_T("DORMANT");
	case SLIM_DNS_STATE_OPEN:
		return SLIM_T("OPEN");
	case SLIM_DNS_STATE_SENDING:
		return SLIM_T("SENDING");
	case SLIM_DNS_STATE_RECEIVING:
		return SLIM_T("RECEIVING");
	case SLIM_DNS_STATE_RECEIVED:
		return SLIM_T("RECEIVED");
	case SLIM_DNS_STATE_DONE:
		return SLIM_T("DONE");
	}
	SLIM_ASSERT(slim_false);
	return SLIM_T("");
}
#endif

/* already allocated? */
static slim_int
DNSResolver_AlreadyAllocateName(DNSResolver *self, slim_char* in_domain, slim_int in_len)
{
	slim_int i;

	for (i = 0; i < SLIM_DNS_MAX_TICKETS; i++) {
		if (self->fTicket[i].fState != SLIM_DNS_STATE_DORMANT) {
			if (!slim_memcmp(self->fTicket[i].fDomainName, in_domain, in_len)) {
				self->fTicket[i].fRefCount++;
				return i;
			}
		}
	}
	return -1;
}

/* allocate unused ticket */
static slim_int
DNSResolver_AllocTicket(DNSResolver *self)
{
	DNSTicket *ticket;
	slim_int i;

	for (i = 0; i < SLIM_DNS_MAX_TICKETS; i++)
		if (self->fTicket[i].fState == SLIM_DNS_STATE_DORMANT)
			break;
	if (i == SLIM_DNS_MAX_TICKETS)
		return -1;
	ticket = &self->fTicket[i];
	ticket->fState = SLIM_DNS_STATE_OPEN;
	ticket->fRecvLen    = 0;
	ticket->fRequestID  = 0;
	ticket->fStartTick  = 0;
	ticket->fQueryType  = SLIM_DNS_RR_TYPE_AAAA;
	ticket->fCurServer  = 0;
	ticket->fRetryCount = 0;
	ticket->fRefCount   = 1;
	ticket->fErrorCode  = SLIM_E_OK;
	return i;
}

/* free ticket */
static void
DNSResolver_FreeTicket(DNSResolver *self, slim_int in_ticket_id)
{
	SLIM_ASSERT(self->fTicket[in_ticket_id].fRefCount > 0);
	self->fTicket[in_ticket_id].fRefCount--;
	if(self->fTicket[in_ticket_id].fRefCount < 1) {
		self->fTicket[in_ticket_id].fState = SLIM_DNS_STATE_DORMANT;
	}
}

/*
  These functions are meant for customizing the behavior of the
  name resolver. However, their API's are not well defined yet.
  More work will be needed.

  DNSResolver_TicketDescriptor
  DNSResolver_NextQuery
  DNSResolver_CheckTimer
 */

/*
  Determine which socket the ticket use for commuunication
 */
static slim_int
DNSResolver_TicketDescriptor(DNSResolver *self, DNSTicket *in_ticket)
{
	slim_int server_id;

	server_id = in_ticket->fCurServer;
	SLIM_ASSERT(server_id >= 0 && server_id < self->fNumOfServer);
	/* Ugh!: The server address might be changed after request is
	   issued. In that case fServer[in_server_id] is changed.  The
	   logic is not strict in the current implementation.  We should
	   cancel all the request waiting for the response. */
	/* Or someone just didn't set any DNS server */
	if (server_id >= self->fNumOfServer) {
		return -1;
	}
	return server_id;
}

/*
  This function set the parameters of in_ticket for the next query. It
  returns slim_false if the current query is the last one.
  Note: This function is not called on the first request.

  in_action
    SLIM_E_OK - Reserved (for the first time)
	SLIM_E_GENERIC - Non-recoverable error on the server
	SLIM_E_NOTFOUND - Recoverable error on the server, i.e. AAAA not found

  slim_true - Next query available
  slim_false - No next query
*/
static slim_bool
DNSResolver_NextQuery(DNSResolver *self, DNSTicket *in_ticket, slim_int in_action)
{
	/* Our strategy in the SLIM_DNS_MODE_IPV6 mode is 

	   - Try the "AAAA" record against the next server in network
	     error or the DNS rervers rejected the answer as there's no
	     point trying "A" record when we konow that there's no server
	     available or the server is reluctant to answer.

	   - Try the "A" record against the same server when the server
	     responses with "name error", if the previous query was for
	     "AAAA" record.

       - Abandon when the server responses with "name error", if the
	     previous query was for "A" record because "AAAA" record
		 was already tried.
	*/
	switch (in_action) {
	case SLIM_E_OK:
		SLIM_ASSERT(slim_false);
		return slim_false;
	case SLIM_E_NOTFOUND:
		if (in_ticket->fQueryType == SLIM_DNS_RR_TYPE_AAAA) {
			in_ticket->fQueryType = SLIM_DNS_RR_TYPE_A;
			return slim_true;
		}
		return slim_false;
	case SLIM_E_GENERIC:
		in_ticket->fRetryCount++;
		if (in_ticket->fRetryCount >= self->fNumOfServer * self->fMaxRetry) {
			SLIM_DNS_DP(in_ticket, ("DNSTicket: Time out, max retry reached"));
			return slim_false;
		}
		SLIM_DNS_DP(in_ticket, ("DNSTicket: Time out, try again"));
		++in_ticket->fCurServer;
		if (in_ticket->fCurServer >= self->fNumOfServer)
			in_ticket->fCurServer = 0;
		in_ticket->fQueryType = SLIM_DNS_RR_TYPE_AAAA;
		return slim_true;
	}
	SLIM_ASSERT(slim_false);
	return slim_false;
}

/*
  Give the duration in msec that the current request times out in
  *out_sleep use SLIM_INT_MAX if timeout is not needed.

  SLIM_E_TIMEDOUT - timeout
  SLIM_E_OK
 */
static slim_int
DNSResolver_CheckTimer(DNSResolver *self, DNSTicket *in_ticket, slim_int *out_sleep)
{
	slim_int sleep;
	sleep = self->fInitialRetryInterval * (in_ticket->fRetryCount + 1) + in_ticket->fStartTick - slimGetTickCount();
	if (out_sleep != slim_nil)
		*out_sleep = sleep;
	return sleep <= 0 ? SLIM_E_TIMEDOUT : SLIM_E_OK;
}

/*
  Check the socket. If A response is received the function changes the
  state of ticket waiting for the response SLIM_DNS_STATE_RECEIVED.
  If network error occurs it change the state of all the ticket
  waiting on the same socket SLIM_DNS_STATE_RECEIVED.

  SLIM_E_GENERIC    - Critical error, ends resolving
  SLIM_E_WOULDBLOCK
  SLIM_E_IOSLEEP
*/
static slim_int
DNSResolver_PollSocket(DNSResolver *self, DNSTicket *in_ticket)
{
	DNSTicket *ticket;
	slim_int i, result, port;
	slim_half res_id;
	slim_ip_addr addr;
	slim_byte *p;
	slim_int sock, desc;

	desc = DNSResolver_TicketDescriptor(self, in_ticket);
	if (desc == -1)
		return SLIM_E_GENERIC;
	sock = self->fDescritorTable[desc];
	if (sock == -1)
		return SLIM_E_GENERIC;

	for (;;) {
		/* recv packet, will return E_WOULDBLOCK/E_IOSLEEP */
		SLIM_LOG_FUNCENTER(UDP, RecvFrom, sock, ("(DNS Progress)"));
		result = slimUDPRecvFromPeer(sock, self->fBuf, SLIM_DNS_BUFSIZE, &addr, &port);
		SLIM_LOG_FUNCEXIT(("ret=%d, %d.%d.%d.%d:%d",
						   result,
						   addr.fAddr[0], addr.fAddr[1], addr.fAddr[2], addr.fAddr[3],
						   port));
		if (result == SLIM_E_WOULDBLOCK || result == SLIM_E_IOSLEEP)
			return result;
		/* 12 is the size of header */
		if (result <= 12) /* There's something strange */
			result = SLIM_E_GENERIC;
		if (result < 0) {
			/* Notify all the ticket of the network error and let them
			   retry again. */
			for (i = 0; i < SLIM_DNS_MAX_TICKETS; i++) {
				ticket = &self->fTicket[i];
				
				if (ticket->fState == SLIM_DNS_STATE_RECEIVING && DNSResolver_TicketDescriptor(self, ticket) == desc) {
					ticket->fState = SLIM_DNS_STATE_RECEIVED;
					ticket->fErrorCode = result;
				}
			}
			return SLIM_E_WOULDBLOCK;
		}
		
		SLIM_ASSERT(result <= SLIM_DNS_BUFSIZE);
		p = self->fBuf;
		res_id = (slim_half)(*p++ << 8); res_id |= (slim_half)*p++;
		/* find the request that has the same request ID as the incoming packet */
		for (i = 0; i < SLIM_DNS_MAX_TICKETS; i++) {
			ticket = &self->fTicket[i];
			if (ticket->fState == SLIM_DNS_STATE_RECEIVING && ticket->fRequestID == res_id) {
				ticket->fState = SLIM_DNS_STATE_RECEIVED;
				ticket->fErrorCode = SLIM_E_OK;
				slim_memcpy(ticket->fRecvBuf, self->fBuf, result);
				ticket->fRecvLen = (slim_short)result; /* This cast is safe as result is SLIM_DNS_BUFSIZE or less */
				break;
			}
		}
	}
}

static slim_int
DNSResolver_GetAddress(DNSResolver *self, DNSTicket *in_ticket, slim_ip_addr *out_addr, slim_int in_n, slim_word *out_ttl)
{
	if (in_ticket->fState != SLIM_DNS_STATE_RECEIVED &&
		in_ticket->fState != SLIM_DNS_STATE_DONE)
		return SLIM_E_GENERIC;
	if (in_ticket->fState == SLIM_DNS_STATE_DONE &&
		in_ticket->fErrorCode != SLIM_E_OK)
		return in_ticket->fErrorCode;

	return dns_address_get(in_ticket->fRecvBuf, in_ticket->fRecvLen, out_addr, in_n, out_ttl);
}

/*
  opening
  SLIM_E_OK
  SLIM_E_GENERIC
*/
static slim_int
DNSResolver_Open(DNSResolver *self, DNSTicket *in_ticket)
{
	slim_int sock, type, desc;

	desc = DNSResolver_TicketDescriptor(self, in_ticket);
	if (desc == -1)
		goto error_exit;

	/* if socket is not ready, open new one */
	if (self->fDescritorTable[desc] == -1) {
		type = self->fServer[in_ticket->fCurServer].fType;
		SLIM_LOG_FUNCENTER(UDP, Open, 0, ("type=%d (DNS Request)", type));
		sock = slimUDPOpenPeer(type);
		SLIM_LOG_FUNCEXIT(("ret=%d", sock));
		SLIM_DNS_DP(in_ticket, ("DNSTicket: Open %d", sock));
		if (sock == -1) {
			/* There's a chance that opening with SLIM_IP_ADDR_TYPE_V6
			   fail, but SLIM_IP_ADDR_TYPE_V4 can succeed. However, we
			   don't retry this for now. */
			goto error_exit;
		}
		self->fDescritorTable[desc] = sock;
	}

	in_ticket->fState = SLIM_DNS_STATE_SENDING;
	return SLIM_E_OK;
 error_exit:
	in_ticket->fErrorCode = SLIM_E_GENERIC;
	in_ticket->fState = SLIM_DNS_STATE_DONE;
	return SLIM_E_GENERIC;
}

/*
  requesting
  SLIM_E_OK
  SLIM_E_GENERIC
  SLIM_E_WOULDBLOCK
  SLIM_E_IOSLEEP
 */
static slim_int
DNSResolver_Request(DNSResolver *self, DNSTicket *in_ticket)
{
	slim_byte *p;
	slim_int err, buflen;
	slim_int sock, desc, type;
	slim_ip_addr *server;

	if (self->fMode == SLIM_DNS_MODE_IPV4_ONLY)
		in_ticket->fQueryType = SLIM_DNS_RR_TYPE_A;

	desc = DNSResolver_TicketDescriptor(self, in_ticket);
	if (desc == -1)
		goto error_exit;
	
	sock = self->fDescritorTable[desc];
	
	if (sock == -1) /* Another ticket can close the socket */
		goto error_exit;

	/* check capability for writing */
	SLIM_LOG_FUNCENTER(UDP, CanReadWrite, sock, ("(DNS Request)"));
	err = slimUDPCanReadWritePeer(sock, SLIM_STREAM_WRITE);
	SLIM_LOG_FUNCEXIT(("ret=%d", err));
	if (err == -1)
		goto error_exit_net;
	if ((err & SLIM_STREAM_WRITE) == 0)
		return SLIM_E_WOULDBLOCK;

	/* create request packet */
	in_ticket->fRequestID = (slim_half)(self->fRequestNo++ & 0xFFFF);
	p = self->fBuf; buflen = SLIM_DNS_BUFSIZE;
	slim_memset(p, 0, SLIM_DNS_BUFSIZE);
	*p++ = (slim_byte)((in_ticket->fRequestID & 0xFF00) >> 8);
	*p++ = (slim_byte)in_ticket->fRequestID;
	*p++ = 1; *p++ = 0;		/* recursion desired */
	*p++ = 0; *p++ = 1;		/* # of questions */
	p += 6;					/* # of answers etc (all zero) */
	buflen -= p - self->fBuf;
	err = dns_name_copy(p, buflen, &in_ticket->fDomainName[0]);
	if (err == -1)
		goto error_exit;	/* buffer overrun or bad domain name */
	p += err; buflen -= err;
	if (buflen < 4)
		goto error_exit;
	type = in_ticket->fQueryType;
	*p++ = (slim_byte)((type >> 8) & 0xff); *p++ = (slim_byte)(type & 0xff);		/* Type */
	*p++ = 0; *p++ = 1;		/* Class (IN) */

	server = &self->fServer[in_ticket->fCurServer];
	/* send packet, will return E_WOULDBLOCK/E_IOSLEEP */
	SLIM_LOG_FUNCENTER(UDP, SendTo, sock,
					   ("dns=%d.%d.%d.%d:%d size=%d (DNS Request)",
						server->fAddr[0], server->fAddr[2],
						server->fAddr[3], server->fAddr[4],
						self->fDNSPort, p - self->fBuf));
	err = slimUDPSendToPeer(sock, &self->fBuf, p - self->fBuf, server, self->fDNSPort);
	SLIM_LOG_FUNCEXIT(("ret=%d", err));
	if (err >= p - self->fBuf) {
		/* succeed */
		in_ticket->fStartTick = slimGetTickCount();
		in_ticket->fState = SLIM_DNS_STATE_RECEIVING;
		return SLIM_E_OK;
	} else if (err >= 0)
		return SLIM_E_WOULDBLOCK;
	else if (err == SLIM_E_WOULDBLOCK || err == SLIM_E_IOSLEEP)
		return err;
	/* goto error_exit_net otherwise */
 error_exit_net:
	/* Ugh!: If we close the socket here, all the other ticket
	   waiting on the same socket is disturbed. Some causes an
	   error, the other wait on another socket and end up with
	   time-out. However, error on write is rare.

	   We should notify all the ticket waiting on this socket of the
	   error.
	*/
	slimUDPClosePeer(sock);
	self->fDescritorTable[desc] = -1;
 error_exit:
	in_ticket->fState = SLIM_DNS_STATE_DONE;
	in_ticket->fErrorCode = SLIM_E_GENERIC;
	return SLIM_E_GENERIC;
}

/*
  receiving
  SLIM_E_OK
  SLIM_E_GENERIC
  SLIM_E_WOULDBLOCK
  SLIM_E_TIMEDOUT
*/
static slim_int
DNSResolver_Receiving(DNSResolver *self, DNSTicket *in_ticket, slim_int *out_sleep)
{
	slim_int result, sleep;

	if (out_sleep != slim_nil)
		*out_sleep = 0;

	/* Be careful, DNSResolver_PollSocket may change the state of
	   in_ticket or other tickets which share the same socket. */
	SLIM_LOG_FUNCENTER(DNSResolver, PollSocket, self, (""));
	result = DNSResolver_PollSocket(self, in_ticket);
	SLIM_LOG_FUNCEXIT(("ret=%d", result));
	SLIM_ASSERT(result != SLIM_E_OK);
	if (result != SLIM_E_WOULDBLOCK && result != SLIM_E_IOSLEEP)
		goto error_exit;
	if (in_ticket->fState == SLIM_DNS_STATE_RECEIVED)
		return SLIM_E_OK;
	if (DNSResolver_CheckTimer(self, in_ticket, &sleep) != SLIM_E_OK) {
		if (!DNSResolver_NextQuery(self, in_ticket, SLIM_E_GENERIC)) {
			result = SLIM_E_TIMEDOUT;
			goto error_exit;
		}
		in_ticket->fState = SLIM_DNS_STATE_OPEN;
		return SLIM_E_OK;
	}
	if (result == SLIM_E_IOSLEEP) {
		if (out_sleep != slim_nil)
			*out_sleep = sleep;
	}
	return result;
 error_exit:
	in_ticket->fState = SLIM_DNS_STATE_DONE;
	in_ticket->fErrorCode = result;
	return result;
}

/*
  received, or network error
  SLIM_E_OK
  SLIM_E_TIMEDOUT
*/
static slim_int
DNSResolver_Received(DNSResolver *self, DNSTicket *in_ticket)
{
	slim_int action, res_flag;
	slim_byte *p;

	/* Analyzes the status of the transaction and determine the action
	   to take. Please refer DNSResolver_NextQuery for the possible
	   action. */
	if (in_ticket->fErrorCode != SLIM_E_OK) {
		/* Network error */
		action = SLIM_E_GENERIC;
	} else {
		p = in_ticket->fRecvBuf;
		p += 2;
		res_flag = (slim_int)*p++ << 8; res_flag |= (slim_int)*p++;
		if ((res_flag & 0xF80F) != 0x8000 && (res_flag & 0xF80F) != 0x8003){
			/* (res_flag & 0xF800) == 0x8000 means "response and opcode == 0" */
			/* (res_flag & 0x000F): 0 -- NOERROR, 3 -- NOTFOUND */
			action = SLIM_E_GENERIC;
		} else {
			p += 2; /* skip query */
			if ((in_ticket->fQueryType == SLIM_DNS_RR_TYPE_AAAA) &&
				(DNSResolver_GetAddress(self, in_ticket, slim_nil, 0, slim_nil) <= 0)) {
				action = SLIM_E_NOTFOUND;
			} else {
				/* When query type is A but DNSResolver_GetAddress fails,
				   we return SLIM_E_OK (i.e. success) here. This works as
				   slimDNSGetAddressPeer fails later anyway. */
				action = SLIM_E_OK;
			}
		}
	}

	/* Take the action which has been determined above */
	if (action != SLIM_E_OK) {
		if (!DNSResolver_NextQuery(self, in_ticket, action)) {
			in_ticket->fState = SLIM_DNS_STATE_DONE;
			in_ticket->fErrorCode = SLIM_E_TIMEDOUT;
			return SLIM_E_TIMEDOUT; /* Ugh!: This is not always correct error code. */
		}
		in_ticket->fState = SLIM_DNS_STATE_OPEN;
		return SLIM_E_OK;
	}

	self->fLastOKSvr = in_ticket->fCurServer;
	in_ticket->fState = SLIM_DNS_STATE_DONE;
	in_ticket->fErrorCode = SLIM_E_OK;
	return SLIM_E_OK;
}

static slim_int
DNSResolver_Progress(DNSResolver *self, slim_int in_ticket_id, slim_int *out_sleep)
{
	DNSTicket *ticket;
	slim_int err;

	if (out_sleep != slim_nil)
		*out_sleep = SLIM_INT_MAX;
	if (self->fNumOfServer == 0)
		return SLIM_E_GENERIC;
	ticket = &self->fTicket[in_ticket_id];
 again:
	SLIM_DNS_DP(ticket, ("DNSTicket: Progress: fState=%s", DNSResolver_DebugStateName(ticket->fState)));
	switch (ticket->fState) {
	case SLIM_DNS_STATE_DORMANT:
		SLIM_ASSERT(slim_false);
		return SLIM_E_OK;
	case SLIM_DNS_STATE_OPEN:
		err = DNSResolver_Open(self, ticket);
		break;
	case SLIM_DNS_STATE_SENDING:
		err = DNSResolver_Request(self, ticket);
		if (err == SLIM_E_OK) /* we give the platform some time to receive data */
			return SLIM_E_WOULDBLOCK;
		break;
	case SLIM_DNS_STATE_RECEIVING:
		err = DNSResolver_Receiving(self, ticket, out_sleep);
		break;
	case SLIM_DNS_STATE_RECEIVED:
		err = DNSResolver_Received(self, ticket);
		break;
	case SLIM_DNS_STATE_DONE:
		SLIM_ASSERT(ticket->fErrorCode <= 0);
		return ticket->fErrorCode;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}
	if (err == SLIM_E_OK)
		goto again;
	return err;
}

slim_int
slimDNSInitializePeer(TDNSWakeUpCallbackProc in_callback, slim_opaque in_callback_aux, TDNSPeer *out_obj)
{
	DNSResolver *obj;
	slim_int i;

	obj = (DNSResolver *)slim_memory_alloc(sizeof(DNSResolver));
	if (!obj)
		return SLIM_E_GENERIC;
	obj->fDNSPort = SLIM_DNS_DEFAULT_PORT;
	obj->fMaxRetry = SLIM_DNS_DEFAULT_MAX_RETRY;
	obj->fInitialRetryInterval = SLIM_DNS_RETRY_INTERVAL;

	for (i = 0; i < SLIM_DNS_MAX_TICKETS; i++)
		obj->fTicket[i].fState = SLIM_DNS_STATE_DORMANT;
	obj->fRequestNo = 0;
	for (i = 0; i < SLIM_DNS_DESCRIPTORS; i++) {
		obj->fDescritorTable[i] = -1;
	}
	obj->fLastOKSvr = 0;
	slim_memset(&obj->fServer[0], 0, sizeof(obj->fServer[0]));
	slim_memset(&obj->fServer[1], 0, sizeof(obj->fServer[1]));
	obj->fMode = SLIM_DNS_MODE_IPV4_ONLY;
	obj->fNumOfServer = 0;
	obj->fWakeUpCallbackProc = in_callback;
	obj->fWakeUpCallbackAux = in_callback_aux;
	obj->fSleep = SLIM_INT_MAX;
	*out_obj = (TDNSPeer)obj;
	return SLIM_E_OK;
}

void
slimDNSFinalizePeer(TDNSPeer self)
{
	DNSResolver *resolver;
	slim_int i, sock;

	resolver = (DNSResolver *)self;
	SLIM_ASSERT(resolver);
	for (i = 0; i < SLIM_DNS_DESCRIPTORS; i++) {
		sock = resolver->fDescritorTable[i];
		if (sock != -1) {
			SLIM_LOG_FUNCENTER(UDP, Close, sock, ("(DNS Finalize)"));
			slimUDPClosePeer(sock);
			SLIM_LOG_FUNCEXIT((""));
		}
	}
	slim_memory_free(resolver);
}

void
slimDNSSetServerPeer(TDNSPeer self, slim_ip_addr* in_prim_svr, slim_ip_addr* in_sec_svr)
{
	DNSResolver *resolver;
	slim_int i, sock;

	resolver = (DNSResolver *)self;
	SLIM_ASSERT(resolver);

	/* Ugh!: This is not a very elegant solition as the ongoing
	   DNSTicket's observe that the sudden change in
	   self->fNumOfServer. We guard possible disaster by checking
	   self->fNumOfServer is within the range in the progress, but
	   this is not strict. */
	resolver->fNumOfServer = 0;
	if (in_prim_svr)
		resolver->fServer[resolver->fNumOfServer++] = *in_prim_svr;
	if (in_sec_svr)
		resolver->fServer[resolver->fNumOfServer++] = *in_sec_svr;
	resolver->fLastOKSvr = 0;

	/* Close all the socket as the address family might be changed,
	   the socket may not be reused. */
	for (i = 0; i < SLIM_DNS_DESCRIPTORS; i++) {
		sock = resolver->fDescritorTable[i];
		if (sock != -1)
			slimUDPClosePeer(sock);
		resolver->fDescritorTable[i] = -1;
	}
}

slim_int
slimDNSRequestResolvePeer(TDNSPeer self, slim_char* in_domain, slim_int in_len)
{
	DNSResolver *resolver;
	DNSTicket *ticket;
	slim_int ticket_id;

	resolver = (DNSResolver *)self;
	SLIM_ASSERT(resolver);

	if (in_len > SLIM_DNS_MAX_DOMAINNAME || in_len <= 0)
		return SLIM_E_GENERIC;

	ticket_id = DNSResolver_AlreadyAllocateName(resolver, in_domain, in_len);
	if (ticket_id != -1) {
		return ticket_id;
	}

	ticket_id = DNSResolver_AllocTicket(resolver);
	if (ticket_id == -1) {
		/* there are may entries before this, so this entry is not the minimum sleep */
		return SLIM_E_IOSLEEP;
	}
	ticket = &resolver->fTicket[ticket_id];
	slim_memcpy(ticket->fDomainName, in_domain, in_len);
	ticket->fDomainName[in_len] = 0;
	ticket->fCurServer = resolver->fLastOKSvr;
	return ticket_id;
}

void
slimDNSRequestCancelPeer(TDNSPeer self, slim_int in_ticket_id)
{
	DNSResolver *resolver;

	resolver = (DNSResolver *)self;
	SLIM_ASSERT(resolver);

	DNSResolver_FreeTicket(resolver, in_ticket_id);
}

slim_int
slimDNSIsResolvedPeer(TDNSPeer self, slim_int in_ticket_id)
{
	DNSResolver *resolver;
	slim_int err;
	slim_int sleep;

	resolver = (DNSResolver *)self;
	SLIM_ASSERT(resolver);
	err = DNSResolver_Progress(resolver, in_ticket_id, &sleep);
	if (err == SLIM_E_IOSLEEP) {
		SLIM_DNS_DP(self->fTicket[in_ticket_id], ("DNSTicket: sleeping for %d msec", sleep));
		resolver->fSleep = sleep;
		/* Ugh!: There's no way to give sleep time from the peer to
		   the browser nor the platform. When DNS peer is implemented
		   by the platform API, then DNS peer can pass sleep time to
		   the platform.  However when we use slim DNS implementation,
		   because the browser doesn't know when to wake up itself for
		   DNS time out, we cannot return SLIM_E_IOSLEEP. So sad... */
		return SLIM_E_WOULDBLOCK;
	}
	return err;
}

slim_int
slimDNSGetAddressPeer(TDNSPeer self, slim_int in_ticket_id, slim_ip_addr* out_addr, slim_int in_n, slim_word *out_ttl)
{
	DNSResolver *resolver;

	resolver = (DNSResolver *)self;
	SLIM_ASSERT(resolver);

	return DNSResolver_GetAddress(resolver, &resolver->fTicket[in_ticket_id], out_addr, in_n, out_ttl);
}

slim_int
slimDNSSetModePeer(TDNSPeer self, slim_int in_mode)
{
	DNSResolver *resolver;

	resolver = (DNSResolver *)self;
	SLIM_ASSERT(resolver);
	if (in_mode != SLIM_DNS_MODE_IPV4_ONLY && in_mode != SLIM_DNS_MODE_IPV6)
		return SLIM_E_GENERIC;
	resolver->fMode = in_mode;
	resolver->fLastOKSvr = 0;
	return SLIM_E_OK;
}

void
slimDNSSetDNSPortPeer(TDNSPeer self, slim_int in_port)
{
	DNSResolver *resolver;

	resolver = (DNSResolver *)self;
	SLIM_ASSERT(resolver);
	SLIM_ASSERT(in_port > 0);
	resolver->fDNSPort = in_port;
	resolver->fLastOKSvr = 0;
}

void
slimDNSSetMaxRetryPeer(TDNSPeer self, slim_int in_retry)
{
	DNSResolver *resolver;

	resolver = (DNSResolver *)self;
	SLIM_ASSERT(resolver);
	SLIM_ASSERT(in_retry > 0);
	if (in_retry < 0)
		in_retry = 1;
	else if (in_retry >= 255)
		in_retry = 255;
	resolver->fMaxRetry = in_retry;
}

void
slimDNSSetRetryIntervalPeer(TDNSPeer self, slim_int in_interval)
{
	DNSResolver *resolver;

	resolver = (DNSResolver *)self;
	SLIM_ASSERT(resolver);
	SLIM_ASSERT(in_interval > 0);
	resolver->fInitialRetryInterval = in_interval;
}

#endif /* STB_PATCHES_133 && !SLIM_CONFIG_USE_DNSPEER */
#endif	/* SLIM_CONFIG_USE_DNS */
