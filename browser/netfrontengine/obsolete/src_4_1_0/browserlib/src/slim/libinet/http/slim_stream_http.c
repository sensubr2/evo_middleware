/*
	slim_stream_http.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libinet.h>
#include <slim/private/token/hphdr.h>
#include <slim/private/token/hpstr.h>

#ifdef SLIM_CONFIG_USE_HTTP

#define HTTPStream_New0() ((THTTPStream)slim_handle_alloc(sizeof(iTHTTPStream)))
#define THTTPStream_Delete0(self) (slim_handle_free((slim_handle)self))

#define SLIM_HTTP_SCHEME_START	SLIM_TKID_HPSTR_http_
#define SLIM_HTTP_METHOD_START	SLIM_TKID_HPSTR_OPTIONS
#define SLIM_HTTP_VERSION_START	SLIM_TKID_HPSTR_HTTP_0_9

#define HTTPStreamDelim SLIM_T(" ,")

/*
  The functions below will return SLIM_E_IOSLEEP.
	THTTPStreamPool_IsHandshakeFinished()
	THTTPStreamPool_Connect()
	THTTPStreamPool_Write()
	THTTPStreamPool_Read()
*/

/* function */

static void
slim_stream_http_parse_ka_val(slim_split_ss *inout_ss, slim_int *out_timeout, slim_int *out_maxreq)
{
	SLIM_ENTER(slim_stream_http_parse_keep_alive);

	SLIM_ASSERT(out_timeout);
	SLIM_ASSERT(out_maxreq);

	while (slim_spltoken_delim(&inout_ss[0], HTTPStreamDelim)) {
		slim_ss_zapwhite(&inout_ss[1].s, &inout_ss[1].len);
		if (slim_ss_iprefix_ss(inout_ss[1].s, inout_ss[1].len, SLIM_TKNAM_HPSTR_timeout_, SLIM_TKLEN_HPSTR_timeout_)) {
			/* inout_ss[1] is timeout= "xxxx" */
			SLIM_SS_FORWARD(inout_ss[1].s, inout_ss[1].len, SLIM_TKLEN_HPSTR_timeout_);
			*out_timeout = slim_ss_atoi(inout_ss[1].s, inout_ss[1].len, slim_nil, slim_nil) * 1000
							- SLIM_HTTP_STREAM_KEEP_ALIVE_LATENCY;
		} else if (slim_ss_iprefix_ss(inout_ss[1].s, inout_ss[1].len, SLIM_TKNAM_HPSTR_maxreq_, SLIM_TKLEN_HPSTR_maxreq_)) {
			/* inout_ss[1] is maxreq="xxxx"*/
			SLIM_SS_FORWARD(inout_ss[1].s, inout_ss[1].len, SLIM_TKLEN_HPSTR_maxreq_);
			*out_maxreq = slim_ss_atoi(inout_ss[1].s, inout_ss[1].len, slim_nil, slim_nil);
		}
	}
}

/*
  Local function: Replace TString TS
  		slim_true:	succeed
		slim_false:	fail(= SLIM_E_NOMEM)
*/
static slim_bool
TString_ReplaceTS(TString *inout_dest, TString in_src) {
	SLIM_ENTER(TString_ReplaceTS);
	if (*inout_dest)
		TString_Delete(*inout_dest);
	if (in_src) {
		SLIM_FROM_PUSH(SLIM_HTTP_FROM_STREAM);
		*inout_dest = String_NewTS(in_src);
		SLIM_FROM_POP();
		if (!*inout_dest)
			return slim_false;
	} else {
		*inout_dest = slim_nil;
	}
	return slim_true;
}

/*
  Local function: Replace TFixedString SS
  		slim_true:	succeed
		slim_false:	fail(= SLIM_E_NOMEM)
*/
static slim_bool
TFixedString_ReplaceSS(TFixedString *inout_dest, slim_char *in_s, slim_int in_len) {
	SLIM_ENTER(TFixedString_ReplaceSS);
	if (*inout_dest)
		TFixedString_Delete(*inout_dest);
	if (in_s) {
		SLIM_FROM_PUSH(SLIM_HTTP_FROM_STREAM);
		*inout_dest = FixedString_NewSS(in_s, in_len);
		SLIM_FROM_POP();
		if (!*inout_dest)
			return slim_false;
	} else {
		*inout_dest = slim_nil;
	}
	return slim_true;
}

/*
  Local function: Replace TFixedString US
  		slim_true:	succeed
		slim_false:	fail(= SLIM_E_NOMEM)
*/
static slim_bool
TFixedString_ReplaceFS(TFixedString *inout_dest, TFixedString in_src) {
	SLIM_ENTER(TFixedString_ReplaceUS);
	if (*inout_dest)
		TFixedString_Delete(*inout_dest);
	if (in_src) {
		SLIM_FROM_PUSH(SLIM_HTTP_FROM_STREAM);
		*inout_dest = FixedString_NewFS(in_src);
		SLIM_FROM_POP();
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
		if (!*inout_dest)
			return slim_false;
#endif
	} else {
		*inout_dest = slim_nil;
	}
	return slim_true;
}

/*
  Local function: Replace TURLString US
  		slim_true:	succeed
		slim_false:	fail(= SLIM_E_NOMEM)
*/
#define TURLString_ReplaceUS(inout_dest, in_src)	TFixedString_ReplaceFS((inout_dest), (in_src))

/*
  Local function: Tidy it
*/
static void
THTTPStream_Tidy(THTTPStream self, slim_bool in_new)
{
	slim_int i;
	iTHTTPStream *iself;
	SLIM_ENTER(THTTPStream_Tidy);

	iself = THTTPStream_Lock(self);
	if (!in_new) {
		/* free string handles  (in case of SLIM_E_NOMEM after string is allocated) */
		TURLString_ReplaceUS(&iself->fURL, slim_nil);
		TFixedString_ReplaceFS(&iself->fURLHost, slim_nil);
		if (iself->fPostData)
			slim_handle_free(iself->fPostData);
		if (iself->fPostDataCursor)
			TPostDataCursor_Delete(iself->fPostDataCursor);
		if (iself->fPostOnDemand)
			TPostData_Delete(iself->fPostOnDemand);
		TString_ReplaceTS(&iself->fRequest, slim_nil);
		iself->fRequestLen = 0;
		TString_ReplaceTS(&iself->fSSLConnectRequest, slim_nil);
		TFixedString_ReplaceFS(&iself->fConnectHost, slim_nil);
		/* free DNS ticket, if allocated (in case of SLIM_E_NOMEM after ticket is allocated) */
		if (iself->fDnsTicket >= 0)
			TDNS_ReleaseTicket(&iself->fClass->fDNS, iself->fDnsTicket);
		/* free vhandle, if allocated (in case of SLIM_E_NOMEM after vhandle is allocated) */
		if (iself->fHeader)
			slim_vhandle_free(iself->fHeader);
#ifdef SLIM_CONFIG_USE_ZLIB
		if (iself->fInflate)
			THTTPStreamInflate_Delete(iself->fInflate);
#endif
	}

	iself->fState = SLIM_HTTP_STREAM_ST_DORMANT;
	iself->fRetryCount = 0;
	iself->fFlag = 0;
	iself->fURL = slim_nil;
	iself->fURLHost = slim_nil;
	iself->fPostDataLen = -1;
	iself->fPostData = slim_nil;
	iself->fProgressivePostData = slim_nil;
	iself->fProgressivePostDataLen = -1;
	iself->fProgressivePostDataWritten = -1;
	iself->fPostOnDemand = slim_nil;
	iself->fPostDataCursor = slim_nil;
	iself->fRequest = slim_nil;
	iself->fRequestLen = 0;
	iself->fSSLFlag = 0;
	iself->fSSLConnectRequest = slim_nil;
	iself->fConnectHost = slim_nil;
	iself->fDnsTicket = -1;
	iself->fHeader = slim_nil;
	iself->fStreamDesc = -1;
	iself->fBytesSent = 0;
	iself->fBytesRecv = 0;
	iself->fResponseLen = -1;
	iself->fContentLength = -1;
	iself->fPageAuthInfoPix = slim_pix_nil;
	iself->fProxyAuthInfoPix = slim_pix_nil;
	iself->f100Continue = 0;
	iself->fInflate = slim_nil;
	for (i = 0; i < SLIM_HTTP_STREAM_TMEVS; ++i)
		iself->fTimeLimit[i] = iself->fClass->fTimeLimit[i];
	/*chunk post*/
	iself->fChunkPostState = SLIM_HTTP_STREAM_POST_CHUNK_ST_SIZE_PREPARE;
	THTTPStream_Unlock(self);
}

/*
  Local function: Copy header restriction
*/
static void
THTTPHdrRestriction_Copy(THTTPHdrRestriction *iself, THTTPHdrRestriction *in_src)
{
	SLIM_ENTER(THTTPHdrRestriction_Copy);
	SLIM_ASSERT(in_src != slim_nil);
	slim_memcpy(iself->fWords, in_src->fWords, SLIM_HPHDR_RESTRICT_BYTES);
}

/*
  Local function: Check header restriction
		slim_true:	allowed or out of restriction
		slim_false:	not allowed
*/
static slim_bool
THTTPHdrRestriction_IsAllowed(THTTPHdrRestriction *iself, slim_int in_type)
{
	slim_int i, j;

	SLIM_ENTER(THTTPHdrRestriction_IsAllowed);
	SLIM_ASSERT(in_type >= 0);
	SLIM_ASSERT(in_type < SLIM_TOKEN_HPHDR_ENUMS);

	if (in_type < 0 || in_type >= SLIM_TOKEN_HPHDR_ENUMS)
		return slim_true;

	i = in_type / SLIM_HPHDR_RESTRICT_BITS_PER_WORD;
	j = in_type % SLIM_HPHDR_RESTRICT_BITS_PER_WORD;

	SLIM_ASSERT(i < SLIM_HPHDR_RESTRICT_WORDS);

	return SLIM_HPHDR_RESTRICT_BIT_CK(iself->fWords[i], j);
}

/* 
  Local function: add header line string helper
		slim_true:	succeed or not allowed to use this header line
		slim_false:	fail(= SLIM_E_NOMEM)
*/
static slim_bool
TString_AddHeaderLineSSCookie(TString self, TStringFormatCookie *in_cookie, 
						  slim_char *in_token_name, slim_int in_token_len,
						  slim_char *in_str, slim_int in_len, THTTPHdrRestriction *in_restriction)
{
	SLIM_ENTER(TString_AddHeaderLineSSCookie);
	SLIM_ASSERT(!(in_token_name == slim_nil && 0 < in_token_len));

	/* if slim_nil, do nothing */
	if (in_str == slim_nil)
		return slim_true;
	if (in_token_name != slim_nil && in_token_len > 0) {
		THTTPHeaderInfo *info;
		info = HTTPHeaderInfo_FindSS(in_token_name, in_token_len);
		if (info && !THTTPHdrRestriction_IsAllowed(in_restriction, info->fBase.fID))
			return slim_true;
		if (!TString_FormatSS(self, in_cookie, in_token_name, in_token_len))
			return slim_false;
	}
	if (!TString_FormatChar(self, in_cookie, SLIM_C(' ')))
		return slim_false;
	if (!TString_FormatSS(self, in_cookie, in_str, in_len))
		return slim_false;
	if (!TString_FormatCS(self, in_cookie, SLIM_HTTP_STREAM_TEXT_CRLF))
		return slim_false;
	return slim_true;
}
/*
  Local function: add header string helper
		slim_true:	succeed or not allowed to use this header
		slim_false:	fail(= SLIM_E_NOMEM)
*/
static slim_bool
TString_AddHeaderSSCookie(TString self, TStringFormatCookie *in_cookie, slim_int in_type,
						  slim_char *in_str, slim_int in_len, THTTPHdrRestriction *in_restriction)
{
	SLIM_ENTER(TString_AddHeaderSSCookie);
	SLIM_ASSERT(0 <= in_type);
	SLIM_ASSERT(in_type < SLIM_TOKEN_HPHDR_ENUMS);

	/* if slim_nil, do nothing */
	if (in_str == slim_nil)
		return slim_true;
	if (!THTTPHdrRestriction_IsAllowed(in_restriction, in_type))
		return slim_true;
	if (!TString_FormatSS(self, in_cookie, HTTPHeaderInfo_GetItemName(in_type), HTTPHeaderInfo_GetItemNameLen(in_type)))
		return slim_false;
	if (!TString_FormatChar(self, in_cookie, SLIM_C(' ')))
		return slim_false;
	if (!TString_FormatSS(self, in_cookie, in_str, in_len))
		return slim_false;
	if (!TString_FormatCS(self, in_cookie, SLIM_HTTP_STREAM_TEXT_CRLF))
		return slim_false;
	return slim_true;
}

/*
  Local function: add header string helper
		slim_true:	succeed or not allowed to use this header
		slim_false:	fail(= SLIM_E_NOMEM)
*/
#define TString_AddHeaderCSCookie(self, in_cookie, in_type, in_str, in_restriction) \
  ((in_str) ? TString_AddHeaderSSCookie((self),(in_cookie),(in_type),(in_str),slim_strlen(in_str), in_restriction) : slim_true)

/*
  Local function: add header string helper
		slim_true:	succeed or not allowed to use this header
		slim_false:	fail(= SLIM_E_NOMEM)
*/
static slim_bool
TString_AddHeaderTSCookie(TString self, TStringFormatCookie *in_cookie, slim_int in_type, TString in_str, 
						  THTTPHdrRestriction *in_restriction)
{
	slim_bool result;
	slim_char * str;

	SLIM_ENTER(TString_AddHeaderTSCookie);
	/* if slim_nil, do nothing */
	if (in_str == slim_nil)
		return slim_true;
	str = TString_Lock(in_str);
	result = TString_AddHeaderSSCookie(self, in_cookie, in_type, str, slim_strlen(str), in_restriction);
	TString_Unlock(in_str);
	return result;
}

/*
  Local function: add header string helper
		slim_true:	succeed or not allowed to use this header
		slim_false:	fail(= SLIM_E_NOMEM)
*/
static slim_bool
TString_AddHeaderFSCookie(TString self, TStringFormatCookie *in_cookie, slim_int in_type, TFixedString in_str, 
						  THTTPHdrRestriction *in_restriction)
{
	slim_bool result;
	slim_char * str;

	SLIM_ENTER(TString_AddHeaderFSCookie);
	/* if slim_nil, do nothing */
	if (in_str == slim_nil)
		return slim_true;
	str = TFixedString_Lock(in_str);
	result = TString_AddHeaderSSCookie(self, in_cookie, in_type, str, TFixedString_Length(in_str), in_restriction);
	TURLString_Unlock(in_str);
	return result;
}

/*
  Local function: add header string helper
		slim_true:	succeed or not allowed to use this header
		slim_false:	fail(= SLIM_E_NOMEM)
*/
#define TString_AddHeaderUSCookie(self, in_cookie, in_type, in_str, in_restriction) \
	TString_AddHeaderFSCookie(self, in_cookie, in_type, in_str, in_restriction)

/*
  Local function: CacheDNSEntry 	look up entry from the DNSCache
		SLIM_E_OK:	succeed, the entry is found in the DNSCache
		SLIM_E_NOTFOUND:	failed, the entry is not found in the DNSCache
		SLIM_E_INVAL:	failed, the entry is found in the DNSCache but it has expired already
*/
static slim_int
HTTPStream_FindDNSCacheEntry(THTTPStreamClass *in_class, TFixedString in_name, slim_ip_addr *out_addr)
{
	slim_pix p, q, first;
	TDNSCache *cache;
	TDNSCacheEntry entry;
	slim_bool time_avail;
	slim_time cur_time;

	SLIM_ENTER(HTTPStream_FindDNSCache);
	SLIM_ASSERT(in_name);
	time_avail = slim_time_currenttime(&cur_time);
	cache = &in_class->fDNSCache;
	first = p = TSpecList_First(cache);
	while (p){
		q = p;
		p = TSpecList_Next(cache, p);
		TSpecList_GetItem(cache, q, &entry);
		if (TFixedString_EqualFS(entry.name, in_name)) {
			if (time_avail && !(entry.flag & SLIM_DNSCACHE_ENTRY_FLAG_IGNORE_EXPIRATION) 
				&& slim_time_cmp_greater_than_equal(&cur_time, &entry.expire_time)) {
				/* this entry has expired */
				HTTP_STREAM_DP(in_class, ("HTTPStreamClass TDNSCache: Entry has expired. IP:%d.%d.%d.%d",
					DUMP_IPADDR(entry.addr.fAddr)));
				TFixedString_ReplaceFS(&entry.name, slim_nil);
				TSpecList_Remove(cache, q);
				return SLIM_E_INVAL;
			}
			*out_addr = entry.addr;
			if (first != q) {
				TSpecList_Remove(cache, q);
				TSpecList_Prepend(cache, &entry);
			}
			HTTPStream_DebugDump_CacheDNSEntry(in_class, &entry);
			return SLIM_E_OK;
		}
	}
	return SLIM_E_NOTFOUND;
}

/*
  Local function: CacheDNSEntry 	add entry, and maintain list by LRU
		SLIM_E_OK:	succeed
		SLIM_E_NOMEM:	failed by no memory
		SLIM_E_INVAL:	failed, this entry shouldn't be cached
*/
static slim_int
HTTPStream_CacheDNSEntry(THTTPStreamClass *in_class, TFixedString in_name, slim_ip_addr *in_addr, slim_word in_ttl)
{
	slim_pix first, last;
	TDNSCache *cache;
	TDNSCacheEntry entry;
	slim_time cur_time;

	SLIM_ENTER(HTTPStream_FindDNSCache);
	SLIM_ASSERT(in_name);
	if (in_ttl == 0) {
		HTTP_STREAM_DP(in_class, ("HTTPStreamClass TDNSCache: TTL = 0, this entry shouldn't be cached. IP:%d.%d.%d.%d",
			DUMP_IPADDR(in_addr->fAddr)));
		return SLIM_E_INVAL;	/* TTL = 0 means that this RR shouldn't be cached. */
	}
	cache = &in_class->fDNSCache;
	SLIM_FROM_PUSH(SLIM_HTTP_FROM_DNS_CACHE);
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
	SLIM_ASSERT(in_name != slim_nil);
#endif
	entry.name = FixedString_NewFS(in_name);
	SLIM_FROM_POP();
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
	if (entry.name == slim_nil)
		return SLIM_E_NOMEM;
#endif
	entry.addr = *in_addr;
	entry.flag = SLIM_DNSCACHE_ENTRY_FLAG_NONE;
	if (slim_time_currenttime(&cur_time) && (in_ttl != SLIM_WORD_MAX)) {
		entry.expire_time = cur_time;
		if (in_ttl > SLIM_INT_MAX) {
			slim_time_offset_sec(&entry.expire_time, SLIM_INT_MAX);
			in_ttl -= SLIM_INT_MAX;
		}
		slim_time_offset_sec(&entry.expire_time, in_ttl);
	} else {
		entry.flag |= SLIM_DNSCACHE_ENTRY_FLAG_IGNORE_EXPIRATION;
	}
	first = TSpecList_First(cache);
	TSpecList_InsertBefore(cache, first, &entry);
	while (TSpecList_Length(cache) > in_class->fDNSMaxCacheEntries) {
		last = TSpecList_Last(cache);
		TSpecList_GetItem(cache, last, &entry);
		TFixedString_ReplaceFS(&entry.name, slim_nil);
		TSpecList_Remove(cache, last);
	}
	return SLIM_E_OK;
}

static slim_bool
HTTPStream_MakeHostPortPath(THTTPStreamClass *in_class, TURLString in_url,
							TFixedString *out_host, slim_int *out_port, TString *out_path)
{
	slim_split_ss ss[SLIM_SPLITURL_SPLITS];
	slim_char *s;
	slim_int len;
	slim_int scheme;
		
	SLIM_ASSERT(in_url);

	s = TURLString_Lock(in_url);
	len = TURLString_Length(in_url);
	slim_split_url_ss(s, len, ss);

	scheme = SLIM_HTTP_SCHEME_HTTP;	/* default scheme */
	if (ss[SLIM_SPLITURL_SCHEME].len) {			/* not specified or not identified is considerd as default */
		for (scheme = 0; scheme < SLIM_HTTP_SCHEMES; scheme++) {
			if (slim_ss_istreq_ss(ss[SLIM_SPLITURL_SCHEME].s, ss[SLIM_SPLITURL_SCHEME].len,
								  HTTPStringInfo_GetItemName(SLIM_HTTP_SCHEME_START + scheme),
								  HTTPStringInfo_GetItemNameLen(SLIM_HTTP_SCHEME_START + scheme))) {
				break;
			}
		}
	}

	/* host */
	if (out_host) {
		SLIM_FROM_PUSH(SLIM_HTTP_FROM_AUTH_CACHE);
		*out_host = FixedString_NewSS(ss[SLIM_SPLITURL_HOST].s, ss[SLIM_SPLITURL_HOST].len);
		SLIM_FROM_POP();

		if (*out_host == slim_nil) {
			TURLString_Unlock(in_url);
			return slim_false;
		}
	}

	/* port */
	if (out_port) {
		if (ss[SLIM_SPLITURL_PORT].len > 0)
			*out_port = slim_ss_atoi(ss[SLIM_SPLITURL_PORT].s, ss[SLIM_SPLITURL_PORT].len, slim_nil, slim_nil);
		else if (scheme == SLIM_HTTP_SCHEME_HTTP)
			*out_port = in_class->fHTTPPort;
		else
			*out_port = in_class->fHTTPSPort;
	}

	/* path */
	if (out_path) {
		slim_split_ss tmp[2];

		if (ss[SLIM_SPLITURL_PATH].len > 0) {
			SLIM_SPLIT_SS_SET(tmp[0], ss[SLIM_SPLITURL_PATH].s, ss[SLIM_SPLITURL_PATH].len);
			if (!slim_rsplbefore_char(tmp, SLIM_C('/'))) {
				tmp[0].s = slim_nil;
				tmp[0].len = 0;
			}
		} else {
			tmp[0].s = slim_nil;
			tmp[0].len = 0;
		}

		SLIM_FROM_PUSH(SLIM_HTTP_FROM_AUTH_CACHE);
		*out_path = String_NewSS(tmp[0].s, tmp[0].len);
		SLIM_FROM_POP();

		if (*out_path == slim_nil) {
			if (out_host && *out_host)
				TFixedString_Delete(*out_host);
			TURLString_Unlock(in_url);
			return slim_false;
		}
	}

	TURLString_Unlock(in_url);

	return slim_true;
}

void
HTTPStream_FindAuthCandidate(THTTPStreamClass *in_class, TURLString in_url, slim_int in_target,
							 TFixedString in_proxy_host, slim_int in_proxy_port,
							 TString *inout_realm, TString *out_user, TString *out_pass,
							 slim_bool *out_keep_user, slim_bool *out_keep_pass)
{
	TFixedString host;
	slim_int port;
	TString path;
	slim_bool found;

	SLIM_ENTER(HTTPStream_FindAuthCadidate);

	found = slim_false;
	if (in_target == SLIM_HTTP_AUTH_TARGET_PAGE) {
		if (HTTPStream_MakeHostPortPath(in_class, in_url, &host, &port, &path)) {
			found = THTTPAuthCache_FindCandidate(&in_class->fAuthCache,
						host, port, path, inout_realm, out_user, out_pass,
						out_keep_user, out_keep_pass);
			TString_Delete(path);
			TFixedString_Delete(host);
		}
	} else {
		found = THTTPAuthCache_FindCandidate(&in_class->fAuthCache,
						in_proxy_host, in_proxy_port, slim_nil, inout_realm,
						out_user, out_pass, out_keep_user, out_keep_pass);
	}
	if (!found) {
		*out_user = *out_pass = slim_nil;
		*out_keep_user = *out_keep_pass = slim_false;
	}
}

slim_bool
HTTPStream_IsAuthorized(THTTPStreamClass *in_class, TURLString in_url, slim_int in_target,
						TFixedString in_proxy_host, slim_int in_proxy_port,
						TString *inout_realm)
{
	TFixedString host;
	slim_int port;
	TString path;
	slim_bool ok;

	SLIM_ENTER(HTTPStream_IsAutorized);

	ok = slim_false;
	if (in_target == SLIM_HTTP_AUTH_TARGET_PAGE) {
		if (HTTPStream_MakeHostPortPath(in_class, in_url, &host, &port, &path)) {
			ok = THTTPAuthCache_IsAuthorized(&in_class->fAuthCache,
					host, port, path, inout_realm);
			TString_Delete(path);
			TFixedString_Delete(host);
		}
	} else {
		ok = THTTPAuthCache_IsAuthorized(&in_class->fAuthCache,
				in_proxy_host, in_proxy_port, slim_nil, inout_realm);
	}
	return ok;
}

slim_pix
HTTPStream_FindAuthInfoPix(THTTPStreamClass *in_class, slim_int in_target, TURLString in_url, 
						   TFixedString in_proxy_host, slim_int in_proxy_port, slim_split_ss *in_realm_ss, 
						   slim_pix *out_pix)
{
	slim_pix pix = slim_pix_nil;
	TString realm = slim_nil;

	SLIM_ENTER(HTTPStream_FindAuthInfoPix);

	if (in_realm_ss && in_realm_ss->s && in_realm_ss->len >= 0)
		realm = String_NewSS(in_realm_ss->s, in_realm_ss->len);

	if (in_target == SLIM_HTTP_AUTH_TARGET_PAGE) {
		TFixedString host;
		slim_int port;
		TString path;

		if (HTTPStream_MakeHostPortPath(in_class, in_url, &host, &port, &path)) {
			if (realm)
				pix = THTTPAuthCache_FindByRealm(&in_class->fAuthCache, host, port, realm);
			else
				pix = THTTPAuthCache_FindByPath(&in_class->fAuthCache, host, port, path, out_pix);

			TString_Delete(path);
			TFixedString_Delete(host);
		}
	} else {
		if (realm)
			pix = THTTPAuthCache_FindByRealm(&in_class->fAuthCache, in_proxy_host, in_proxy_port, realm);
		else
			pix = THTTPAuthCache_FindByPath(&in_class->fAuthCache, in_proxy_host, in_proxy_port, slim_nil, out_pix);
	}

	if (realm)
		TString_Delete(realm);

	return pix;
}

static slim_bool
HTTPStream_SetPageUserPass(THTTPStreamClass *in_class, slim_int in_type, 
						   TString in_challenge, TString in_realm,
						   TString in_user, TString in_pass, TURLString in_url,
						   slim_bool in_keep_user, slim_bool in_keep_pass)
{
	slim_pix pix;
	TFixedString host;
	slim_int port;
	TString path;

	if (!HTTPStream_MakeHostPortPath(in_class, in_url, &host, &port, &path))
		return slim_false;

	pix = THTTPAuthCache_SetUserPassX(
			&in_class->fAuthCache, SLIM_HTTP_AUTH_TARGET_PAGE, in_type, 
			host, port, in_user, in_pass, path, in_realm, in_challenge,
			in_keep_user, in_keep_pass);

	TString_Delete(path);
	TFixedString_Delete(host);

	return (pix ? slim_true : slim_false);
}

static slim_bool
HTTPStream_SetProxyUserPassX(THTTPStreamClass *in_class, slim_int in_type, 
						   TString in_challenge, TString in_realm,
						   TString in_user, TString in_pass,
						   TFixedString in_host, slim_int in_port,
						   slim_bool in_keep_user, slim_bool in_keep_pass)
{
	slim_pix pix;

	pix = THTTPAuthCache_SetUserPassX(
			&in_class->fAuthCache, SLIM_HTTP_AUTH_TARGET_PROXY, in_type, 
			in_host, in_port, in_user, in_pass, slim_nil, in_realm, in_challenge,
			in_keep_user, in_keep_pass);

	return (pix ? slim_true : slim_false);
}

/*
  Local function: SetURL
	   URL MUST be absolute URL [http(s):][//HOST[:PORT]]/FILE
		slim_true:	succeed
		slim_false:	fail(= SLIM_E_NOMEM)
*/
static slim_bool
iTHTTPStream_SetURL(iTHTTPStream *iself, TURLString in_url)
{
	/* break up geven URL into host, port, (file) */
	slim_char *url_str, *host_str, *str;
	slim_int url_len, host_len, port;
	slim_split_ss url_ss[SLIM_SPLITURL_SPLITS], ss[2];
	slim_bool no_proxy;
	THTTPStreamClass *classe;

	SLIM_ENTER(iTHTTPStream_SetURL);
	SLIM_ASSERT(in_url);
	classe = iself->fClass;
	if (!TURLString_ReplaceUS(&iself->fURL, in_url))
		return slim_false;
	url_str = TURLString_Lock(in_url);
	url_len = TURLString_Length(in_url);

	/* parse url */
	slim_split_url_ss(url_str, url_len, url_ss);

	/* scheme */
	iself->fScheme = SLIM_HTTP_SCHEME_HTTP;	/* default scheme */
	if (url_ss[SLIM_SPLITURL_SCHEME].len) {			/* not specified or not identified is considerd as default */
		slim_short i;
		for (i=0; i<SLIM_HTTP_SCHEMES; i++)
			if (slim_ss_istreq_ss(url_ss[SLIM_SPLITURL_SCHEME].s, url_ss[SLIM_SPLITURL_SCHEME].len,
								  HTTPStringInfo_GetItemName(SLIM_HTTP_SCHEME_START + i),
								  HTTPStringInfo_GetItemNameLen(SLIM_HTTP_SCHEME_START + i))) {
				iself->fScheme = i;
				break;
			}
	}

	/* host */
	host_str = url_ss[SLIM_SPLITURL_HOST].s;
	host_len = url_ss[SLIM_SPLITURL_HOST].len;

	/* port */
	if (url_ss[SLIM_SPLITURL_PORT].len) {
		port = slim_ss_atoi(url_ss[SLIM_SPLITURL_PORT].s, url_ss[SLIM_SPLITURL_PORT].len, slim_nil, slim_nil);
		iTHTTPStream_SetPortSpecified(iself, slim_true);
	} else if (iself->fScheme == SLIM_HTTP_SCHEME_HTTP) {
		port = iself->fClass->fHTTPPort;
	} else {
		SLIM_ASSERT(iself->fScheme == SLIM_HTTP_SCHEME_HTTPS);
		port = iself->fClass->fHTTPSPort;
	}

	/* file */
	SLIM_ASSERT_TYPE(iself->fFileOfs, slim_int);
	SLIM_ASSERT_TYPE(iself->fFileLen, slim_int);
	iself->fFileOfs = url_ss[SLIM_SPLITURL_FILE].s - url_str;
	iself->fFileLen = url_ss[SLIM_SPLITURL_FILE].len;
	
	/* There is no need to free allocated strings 	*/
	/* when fail allocating all strings, because 	*/
	/* destructor Tidy will free them if allocated 	*/

	/* check if usePoxy and host is not included in noProxyHosts */
	/* noProxyHosts should be comma separated hostname list, such as "aaa.bbb.ccc, ... , xxx.yyy.zzz"  */
	if (!TFixedString_ReplaceSS(&iself->fURLHost, host_str, host_len))
		goto no_memory;
	str = TString_Locate(classe->fNoProxyHosts);
	SLIM_SPLIT_SS_SET(ss[0], str, slim_strlen(str));
	no_proxy = slim_false;
	if (host_len)
		while (ss[0].len) {
			slim_splboth_char(ss, SLIM_C(','));
			slim_ss_zapwhite(&ss[1].s, &ss[1].len);
			if (ss[1].len == host_len) {
				/* check host_str match to string of no proxy host */
				if (slim_ss_streq_ss(ss[1].s, ss[1].len, host_str, host_len)) {
					no_proxy = slim_true;
					break;
				}
			} else if (ss[1].len < host_len) {
				/* check host_str match to tail-substring of no proxy host */
				if ((slim_ss_streq_ss(ss[1].s, ss[1].len, host_str+(host_len-ss[1].len), ss[1].len)) &&
					(*(host_str+(host_len-ss[1].len)-1) == SLIM_C('.'))) {
					no_proxy = slim_true;
					break;
				}
			}
		}
	TString_Unlocate(classe->fNoProxyHosts);

	iself->fURLPort = port;
	if (no_proxy || !HTTPStream_IsUseProxy(classe)) {
		/* no proxy, connect to direct */
		if (!TFixedString_ReplaceFS(&iself->fConnectHost, iself->fURLHost))
			goto no_memory;
		iTHTTPStream_SetConnectViaProxy(iself, slim_false);
		iself->fConnectPort = port;
	} else {
		/* connect via proxy */
		if (!TFixedString_ReplaceFS(&iself->fConnectHost, classe->fProxyHost))
			goto no_memory;
		iTHTTPStream_SetConnectViaProxy(iself, slim_true);
		if (iTHTTPStream_IsSSL(iself))
			iself->fConnectPort = classe->fProxyHTTPSPort;
		else
			iself->fConnectPort = classe->fProxyHTTPPort;
	}
	TURLString_Unlock(in_url);
	return slim_true;

 no_memory:
	TURLString_Unlock(in_url);
	return slim_false;
}

/* set sleepable time to out_sleep if out_sleep != slim_nil */
static slim_int
iTHTTPStream_CheckTimer(iTHTTPStream *iself, slim_int *out_sleep)
{
	slim_int time;
	slim_int timer_event;

	slim_int result = SLIM_E_OK;
	slim_int sleep = SLIM_INT_MAX;

	SLIM_ENTER(iTHTTPStream_CheckTimer);

	time = THTTPStreamPool_CheckTimer(&iself->fClass->fStreamPool, iself->fStreamDesc, &timer_event);
	if (time >= 0 && iself->fTimeLimit[timer_event] >= 0) {
		sleep = iself->fTimeLimit[timer_event] - time;
		if (sleep <= 0) {
			THTTP_STREAM_DP(iself,("Time Out !!"));
			sleep = 0;
			switch (timer_event) {
			case SLIM_HTTP_STREAM_TMEV_CONNECT:
				result = SLIM_HTTP_E_TCP_CONNECT;	/* Ugh!: SLIM_HTTP_E_TCP_TIMEDOUT ? */
				break;
			case SLIM_HTTP_STREAM_TMEV_READ:
				result = SLIM_HTTP_E_RSPTIMEDOUT;
				break;
			case SLIM_HTTP_STREAM_TMEV_WRITE:
				result = SLIM_HTTP_E_REQTIMEDOUT;
				break;
			default:
				SLIM_ASSERT(slim_false);
				result = SLIM_E_GENERIC;
			}
			THTTPStreamPool_Shutdown(&iself->fClass->fStreamPool, iself->fStreamDesc);
		}
	}

	if (out_sleep)
		*out_sleep = sleep;

	return result;
}

static slim_bool
iTHTTPStream_IsReqMsgHeaderSizeOver(iTHTTPStream *iself)
{
	slim_char *request;
	slim_split_ss ss[2];

	slim_bool size_over = slim_false;

	SLIM_ENTER(iTHTTPStream_CheckReqMsgHeaderSize);

	if (iself->fMaxReqMsgHeader >= 0) {
		/* check a message header size */
		/* iself->fRequest includes request-line. split */
		request = TString_Locate(iself->fRequest);
		SLIM_SPLIT_SS_SET(ss[0], request, iself->fRequestLen);
		if (slim_splafter_eol(ss)) {
			size_over = (ss[0].len > iself->fMaxReqMsgHeader ? slim_true : slim_false);
		} else {
			SLIM_ASSERT(slim_false);
		}
		TString_Unlocate(iself->fRequest);
	}

	return size_over;
}

static slim_bool
iTHTTPStream_CustomizeHeader(iTHTTPStream *iself)
{
	slim_int err;
	THTTPStream self;

	SLIM_ASSERT(iself->fClass->fCustomizeHeaderProc != slim_nil);

	SLIM_ASSERT(iself->fPix != slim_pix_nil);
	self = TObjectList_GetItem(&iself->fClass->fList, iself->fPix);
	SLIM_ASSERT(self != slim_nil);

	err = (*iself->fClass->fCustomizeHeaderProc)(self, iself->fClass->fCustomizeHeaderAux);

	return (err == SLIM_E_OK ? slim_true : slim_false);
}

/*				*/
/* state proc 	*/
/*				*/

/*
  create request
	SLIM_E_WOULDBLOCK 	and go on next state
	SLIM_E_NOMEM		memory error
*/
static slim_int
iTHTTPStream_DoReqCreated(iTHTTPStream *iself)
{
	TStringFormatCookie fmt;
	TString request = iself->fRequest;
	slim_char *s;
	slim_int len;
	slim_split_ss ss[3];
	slim_bool has_content_type, has_content_length;
	SLIM_ENTER(iTHTTPStream_DoReqCreated);
	
	if (!iTHTTPStream_IsHeaderCreated(iself)) {
		/* add header for post data (optional) */
		TString_ContinueFormat(request, &fmt, iself->fRequestLen);

		/* if content-type header is already exist, skip adding header */
		s = TString_Locate(request);
		len = slim_strlen(s);
		SLIM_SPLIT_SS_SET(ss[0], s, len);
		has_content_type = slim_inet_split_header_id(ss, SLIM_TKID_HPHDR_Content_Type_);
		SLIM_SPLIT_SS_SET(ss[0], s, len);
		has_content_length = slim_inet_split_header_id(ss, SLIM_TKID_HPHDR_Content_Length_);
		TString_Unlocate(request);
		
		if (iself->fPostDataLen >= 0) {
			slim_char cont_len_buf[11];
			slim_int cont_len;
			cont_len = slim_format_int(cont_len_buf, iself->fPostDataLen);
			/* skip or not */
			if (!has_content_type) {
				if (iTHTTPStream_IsPostAsString(iself)) {
					/* post data as string */
					if (!TString_AddHeaderCSCookie(request, &fmt, SLIM_TKID_HPHDR_Content_Type_,
												   iTHTTPStream_IsPostAsPlainText(iself)
												   ? SLIM_T("text/plain")
												   : SLIM_T("application/x-www-form-urlencoded"),
												   &iself->fClass->fReqHdrRestriction))
						goto format_error;
				} else {
					/* post data as byte stream */
					if (!TString_FormatSS(request, &fmt, SLIM_TKNAM_HPHDR_Content_Type_,
										  SLIM_TKLEN_HPHDR_Content_Type_))
						goto format_error;
					if (!TString_FormatSS(request, &fmt, SLIM_T(" multipart/form-data; boundary="), 31))
						goto format_error;
					if (iself->fPostOnDemand && iself->fPostDataCursor) {
						if (!TString_FormatTS(request, &fmt, iself->fPostDataCursor->fBoundary))
							goto format_error;
						if (!TString_FormatCS(request, &fmt, SLIM_HTTP_STREAM_TEXT_CRLF))
							goto format_error;
					} else {
						if (!TString_FormatCS(request, &fmt, slim_inet_get_mime_boundary(slim_false)))
							goto format_error;
					}
				}
			}
			/*chunk post*/
			if (iTHTTPStream_IsPostChunked(iself)) {
				if (!TString_AddHeaderSSCookie(request, &fmt, SLIM_TKID_HPHDR_Transfer_Encoding_, SLIM_T("chunked"), 7,
											   &iself->fClass->fReqHdrRestriction))
					goto format_error;
			} else {
				if (!has_content_length) {
					if (!TString_AddHeaderSSCookie(request, &fmt, SLIM_TKID_HPHDR_Content_Length_, cont_len_buf, cont_len,
												   &iself->fClass->fReqHdrRestriction))
						goto format_error;
				}
			}
		}

		if (iself->fClass->fCustomizeHeaderProc != slim_nil) {
			iself->fRequestLen = TString_EndFormat(request, &fmt);	/* end format in order to customize */
			if (!iTHTTPStream_CustomizeHeader(iself))
				return SLIM_E_NOMEM;	/* Ugh!: should return suitable value */
			TString_StartFormat(request, &fmt); /* NOTE: the actual length of request may be changed in iTHTTPStream_CustomizeHeader() */
		}

		/* add CRLF to finish header */
		if (!TString_FormatCS(request, &fmt, SLIM_HTTP_STREAM_TEXT_CRLF))
			goto format_error;
		/* finish create header */
		iself->fRequestLen = TString_EndFormat(request, &fmt);

		if (iTHTTPStream_IsReqMsgHeaderSizeOver(iself))
			return SLIM_HTTP_E_REQ_MSGHDR_SIZEOVER;

		iTHTTPStream_SetHeaderCreated(iself, slim_true);
		/* mark flag as finish create header, to skip forat when retry */
	}
	iself->fState = SLIM_HTTP_STREAM_ST_REQ_RESOLVE;
	THTTP_STREAM_NTFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
	
format_error:
	iself->fRequestLen = TString_EndFormat(request, &fmt);
	return SLIM_E_NOMEM;
}

/*
  resolve request
	SLIM_E_WOULDBLOCK		wait for ticket or go on next state
	SLIM_HTTP_E_DNS_INVAL	invalid value is specified to the DNS entry
*/
static slim_int
iTHTTPStream_DoReqResolve(iTHTTPStream *iself)
{
	THTTPStreamClass *classe = iself->fClass;
	slim_char *host_name;
	slim_int host_len;
	SLIM_ENTER(iTHTTPStream_DoReqResolve);
	/* start resolving host ip address */
	/* check ConnectHost is IP address formatted string or not */

	/* check proxy and resolved */
	if (iTHTTPStream_IsConnectViaProxy(iself) && HTTPStream_IsProxyResolved(classe)) {
		iself->fConnectAddr = classe->fProxyAddr;
		/* next state */
		iself->fState = SLIM_HTTP_STREAM_ST_REQ_OPEN;
		THTTP_STREAM_NTFY_STATE(iself);
		return SLIM_E_WOULDBLOCK;
	}
	
	host_name = TFixedString_Lock(iself->fConnectHost);
	host_len = TFixedString_Length(iself->fConnectHost);
	if (slim_inet_read_netaddr(host_name, host_len, &iself->fConnectAddr) ||
		(HTTPStream_FindDNSCacheEntry(classe, iself->fConnectHost, &iself->fConnectAddr) == SLIM_E_OK)) {
		THTTP_STREAM_DP( iself, ("HTTPStream-Resolve CacheHIT"));
		/* skip resolving host ip address, skip resolving */
		if (iTHTTPStream_IsConnectViaProxy(iself) && !HTTPStream_IsProxyResolved(classe)) {
			/* set proxy as resolved */
			classe->fProxyAddr = iself->fConnectAddr;
			HTTPStream_SetProxyResolved(classe, slim_true);
			THTTP_STREAM_DP( iself,("HTTPStream-Resolve ProxyResolved:%d.%d.%d.%d",
									DUMP_IPADDR(classe->fProxyAddr.fAddr)));
		}
		/* next state */
		iself->fState = SLIM_HTTP_STREAM_ST_REQ_OPEN;
		THTTP_STREAM_NTFY_STATE(iself);
	} else {
		/* entry isn't found in cache or has already expired */
		slim_int dns_ticket;
		dns_ticket = TDNS_GetTicket(&iself->fClass->fDNS, host_name, host_len);
		THTTP_STREAM_DP( iself, ("HTTPStream-GetDNSTicket %d", dns_ticket));
		if (dns_ticket >= 0) {
			/* tickect is allocated, start resolving */
			iself->fDnsTicket = dns_ticket;
			/* next state */
			iself->fState = SLIM_HTTP_STREAM_ST_REQ_RESOLVING;
			THTTP_STREAM_NTFY_STATE(iself);
		} else if (dns_ticket == SLIM_E_GENERIC) {
			TFixedString_Unlock(iself->fConnectHost);
			return SLIM_HTTP_E_DNS_INVAL;
		} else {
			SLIM_ASSERT(dns_ticket == SLIM_E_IOSLEEP);
			TFixedString_Unlock(iself->fConnectHost);
			return SLIM_E_IOSLEEP;
		}
		/* else, need retry to get ticket, still this state */
	}
	TFixedString_Unlock(iself->fConnectHost);
			
	return SLIM_E_WOULDBLOCK;
}

/*
  resolving
	SLIM_E_WOULDBLOCK	wait for resolving or go on next state
	SLIM_E_IOSLEEP		wait for resolving
	SLIM_E_GENERIC		other error
	SLIM_HTTP_E_DNS_TIMEDOUT	timeout
	SLIM_HTTP_E_DNS_NOTFOUTND	result is not found
	SLIM_HTTP_E_DNS_NOSERVER no DNS server is registered
*/
static slim_int
iTHTTPStream_DoReqResolving(iTHTTPStream *iself)
{
	slim_int result, err;
	slim_word ttl;
	THTTPStreamClass *classe = iself->fClass;
	SLIM_ENTER(iTHTTPStream_DoReqResolving);

	/* wait for resolving host ip address */
	if ((result = TDNS_LookUp(&iself->fClass->fDNS, iself->fDnsTicket)) == SLIM_E_OK) {
		/* address is resolved */
		ttl = 0;
		result = TDNS_GetAddress(&iself->fClass->fDNS, iself->fDnsTicket, &iself->fConnectAddr, 1, &ttl);
		THTTP_STREAM_DP( iself,("THTTPStreamResolving-Resolved: Ticket%d IP:%d.%d.%d.%d TTL: %d", iself->fDnsTicket,
								DUMP_IPADDR(iself->fConnectAddr.fAddr), ttl));
		TDNS_ReleaseTicket(&iself->fClass->fDNS, iself->fDnsTicket);
		iself->fDnsTicket = -1;
		if (result >= 0) {
			/* next state */
			iself->fState = SLIM_HTTP_STREAM_ST_REQ_OPEN;
			THTTP_STREAM_NTFY_STATE(iself);
			/* maintain DNS cache entry */
			err = HTTPStream_CacheDNSEntry(classe, iself->fConnectHost, &iself->fConnectAddr, ttl);
			if (err == SLIM_E_NOMEM)
				return SLIM_E_NOMEM;
			if (iTHTTPStream_IsConnectViaProxy(iself) && !HTTPStream_IsProxyResolved(classe)) {
				/* set proxy as resolved */
				classe->fProxyAddr = iself->fConnectAddr;
				HTTPStream_SetProxyResolved(classe, slim_true);
			}
			return SLIM_E_WOULDBLOCK;
		} else {
			/* return slimDNSGetAddress error SLIM_E_GENERIC, SLIM_E_NOTFOUND */
			THTTP_STREAM_DP( iself,("THTTPStreamResolving-GetAdderError: Ticket%d, %d", iself->fDnsTicket, result ));
			if (result == SLIM_E_NOTFOUND)
				return SLIM_HTTP_E_DNS_NOTFOUND;
			return result;
		}
	} else {
		switch (result) {
		case SLIM_E_GENERIC:
			THTTP_STREAM_DP( iself,("THTTPStreamResolving-LookupError: Ticket%d, %d", iself->fDnsTicket, result ));
			return SLIM_HTTP_E_DNS_NOSERVER;
		case SLIM_E_WOULDBLOCK:
		case SLIM_E_IOSLEEP:
			return result;
		case SLIM_E_TIMEDOUT:
			THTTP_STREAM_DP( iself,("THTTPStreamResolving-LookupError: Ticket%d, %d", iself->fDnsTicket, result ));
			return SLIM_HTTP_E_DNS_TIMEDOUT;
		default:
			SLIM_ASSERT(slim_false);
			THTTP_STREAM_DP( iself,("THTTPStreamResolving-LookupError: Ticket%d, %d", iself->fDnsTicket, result ));
			return SLIM_E_GENERIC;
		}
	}
}

/*
  open
	SLIM_E_WOULDBLOCK		wait for stream pool descriptor is available
*/
static slim_int
iTHTTPStream_DoReqOpen(iTHTTPStream *iself)
{
	THTTPStreamPool *stream_pool = &iself->fClass->fStreamPool;
	SLIM_ENTER(iTHTTPStream_DoReqOpen);
	
	/* finish resolving host ip address, open and start connecting to host */
	if ((iself->fStreamDesc = THTTPStreamPool_Open(stream_pool)) < 0) {
		/* return THTTPStreamPool_Open error (it also returns SLIM_E_WOULDBLOCK when need retry) */
		return iself->fStreamDesc;
	}
	/* next state */
	iself->fState = SLIM_HTTP_STREAM_ST_REQ_CONNECT;
	THTTP_STREAM_NTFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}

/*
  connect
	SLIM_E_WOULDBLOCK	go on next state
	SLIM_E_IOSLEEP		wait for connecting
	SLIM_E_NOMEM		memory error
	SLIM_E_GENERIC		other error
	SLIM_HTTP_E_TCP_OPEN	TCP open error
	SLIM_HTTP_E_TCP_CONNECT TCP connect error
*/
static slim_int
iTHTTPStream_DoReqConnect(iTHTTPStream *iself)
{
	slim_int result;
	THTTPStreamPool *stream_pool = &iself->fClass->fStreamPool;
	SLIM_ENTER(iTHTTPStream_DoReqConnect);

	/* start connect to host */
	result = THTTPStreamPool_Connect(stream_pool, iself->fStreamDesc, &iself->fConnectAddr, iself->fConnectPort,
									 iTHTTPStream_IsPipeline(iself), iTHTTPStream_IsSSL(iself),
									 iTHTTPStream_IsConnectViaProxy(iself),
									 iself->fURLHost, iself->fURLPort);

	if ((result == SLIM_E_OK) || (result == SLIM_E_IOSLEEP)) {
		/* stream is allocated, next state */
		/* SLIM_E_OK means stream is allocated (ready to go on next state immediately) */
		/* SLIM_E_IOSLEEP means stream is allocated, but is not connected */
		iself->fState = SLIM_HTTP_STREAM_ST_REQ_CONNECTING;
		THTTP_STREAM_NTFY_STATE(iself);
		return result;	/* SLIM_E_OK: in order to notify content state CONNECTING */
	} else if (result == SLIM_E_WOULDBLOCK) {
		/* wait for entry */
		/* there are may entries before this, so this entry is not the minimum sleep */
		return SLIM_E_IOSLEEP;
	} else {
		/* return THTTPStreamPool_Connect error (it also returns SLIM_E_WOULDBLOCK when need retry) */
		return result;
	}
}

/*
  connecting
	SLIM_E_OK:				connected
	SLIM_E_WOULDBLOCK:		wait for connect
	SLIM_E_IOSLEEP:			wait for connect (can sleep)
	SLIM_E_STRPIPE:			pipeline stalled
	SLIM_E_GENERIC:			other error
	SLIM_HTTP_E_TCP_CONNECT	fail to connect
*/
static slim_int
iTHTTPStream_DoReqConnecting(iTHTTPStream *iself)
{
	slim_int result;
	THTTPStreamPool *stream_pool = &iself->fClass->fStreamPool;
	SLIM_ENTER(iTHTTPStream_DoReqConnecting);

	/* wait for connecting to host */
	if ((result = THTTPStreamPool_IsConnected(stream_pool, iself->fStreamDesc)) < 0) {
		/* return THTTPStreamPool_IsConnected error (it also returns SLIM_E_WOULDBLOCK when need retry) */
		return result;
	}
	/* initialize buffer */
	iself->fBytesSent = 0;
	/* next state */
	if (iTHTTPStream_IsSSL(iself)) {
		iself->fState = SLIM_HTTP_STREAM_ST_REQ_PROXY_CONNECT;
	} else {
		iself->fState = SLIM_HTTP_STREAM_ST_REQ_SENDING;
	}
	THTTP_STREAM_NTFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}

/*
  SSL tunneling
	SLIM_E_OK:			tunneling finished
	SLIM_E_WOULDBLOCK:	wait for finishing tunneling
	SLIM_E_IOSLEEP:		wait for finishing tunneling (can sleep)
	SLIM_E_STRPIPE:		pipeline stalled
	SLIM_E_GENERIC:		other error
	SLIM_HTTP_E_TCP_WRITE 	TCP write error for SSL tunneling
*/
static slim_int
iTHTTPStream_DoReqProxyConnect(iTHTTPStream *iself)
{
	slim_int result;
	THTTPStreamPool *stream_pool;

	SLIM_ENTER(iTHTTPStream_DoReqProxyConnect);

	stream_pool = &iself->fClass->fStreamPool;

	/* wait for connecting to host */
	result = THTTPStreamPool_ProxyConnect(stream_pool, iself->fStreamDesc, iself->fSSLConnectRequest);
	if (result != SLIM_E_OK) {
		/* return error 
		   (it also returns SLIM_E_WOULDBLOCK/IOSLEEP when need retry) */
		return result;
	}

	/* next state */
	switch (THTTPStreamPool_SSLState(stream_pool, iself->fStreamDesc)) {
	case SLIM_HTTP_STREAM_POOL_SSL_ST_RECV_PROXY:
		iself->fState = SLIM_HTTP_STREAM_ST_REQ_PROXY_CONNECTING;
		result = SLIM_E_WOULDBLOCK;
		break;
	case SLIM_HTTP_STREAM_POOL_SSL_ST_HANDSHAKE:
		/* no proxy */
		result = THTTPStreamPool_StartSSL(stream_pool, iself->fStreamDesc, iself->fSSLFlag);
		if (result != SLIM_E_OK)
			return result;
		iself->fState = SLIM_HTTP_STREAM_ST_REQ_SSL_HANDSHAKING;
		/* result = SLIM_E_OK */	/* in order to notify content state HANDSHAKING */
		break;
	case SLIM_HTTP_STREAM_POOL_SSL_ST_DONE:
		/* reuse keep-alive socket */
		iself->fState = SLIM_HTTP_STREAM_ST_REQ_SENDING;
		result = SLIM_E_WOULDBLOCK;
		break;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}

	THTTP_STREAM_NTFY_STATE(iself);
	return result;
}

/*
  SSL tunneling
	SLIM_E_OK:			tunneling finished
	SLIM_E_WOULDBLOCK:	wait for finishing tunneling
	SLIM_E_IOSLEEP:		wait for finishing tunneling (can sleep)
	SLIM_E_STRPIPE:		pipeline stalled
	SLIM_E_GENERIC:		other error
	SLIM_HTTP_E_TCP_READ	TCP read error for SSL tunneling
	SLIM_HTTP_E_SSL_CONNECT SSL tunneling error
*/
static slim_int
iTHTTPStream_DoReqProxyConnecting(iTHTTPStream *iself)
{
	slim_int result;
	slim_byte *buf;
	slim_int len;
	THTTPStreamPool *stream_pool;

	SLIM_ENTER(iTHTTPStream_DoReqSSLCONNECT);

	stream_pool = &iself->fClass->fStreamPool;

	/* wait for connecting to host */
	result = THTTPStreamPool_IsProxyConnected(stream_pool, iself->fStreamDesc, &buf, &len);
	if (result != SLIM_E_OK) {
		/* return error 
		   (it also returns SLIM_E_WOULDBLOCK/IOSLEEP when need retry) */
		return result;
	}

	if (buf != slim_nil) {
		/* upcall to application to check connect tunneling result */
		if (iself->fClass->fTunnelingCallback) {
			/* result
				SLIM_E_OK						succeed to tunneling or 
												need proxy-authentication or display error content.
				SLIM_E_WOULDBLOCK				reopen http stream (stream state is changed by callback function)
				SLIM_E_XXX or SLIM_HTTP_E_XXX	error
			*/
			result = (*iself->fClass->fTunnelingCallback)(iself, buf, len, iself->fClass->fTunnelingAux);
			if (result != SLIM_E_OK)
				return result;
		}
	}

	/* next state */
	if (THTTPStreamPool_IsSSLProxyAuthFail(stream_pool, iself->fStreamDesc) ||
		THTTPStreamPool_IsSSLConFailContent(stream_pool, iself->fStreamDesc)  ) {
		iself->fState = SLIM_HTTP_STREAM_ST_REQ_SENT;		/* because of receiving header and body */
		result = SLIM_E_WOULDBLOCK;
	} else {
		result = THTTPStreamPool_StartSSL(stream_pool, iself->fStreamDesc, iself->fSSLFlag);
		if (result != SLIM_E_OK)
			return result;
		iself->fState = SLIM_HTTP_STREAM_ST_REQ_SSL_HANDSHAKING;
		/* result = SLIM_E_OK */	/* in order to notify content state HANDSHAKING */
	}
	THTTP_STREAM_NTFY_STATE(iself);
	return result;
}

/*
  SSL handshake
	SLIM_E_OK:			handshake finished
	SLIM_E_WOULDBLOCK:	wait for finishing handshake
	SLIM_E_IOSLEEP:		wait for finishing handshake (can sleep)
	SLIM_E_STRPIPE:		pipeline stalled
	SLIM_E_GENERIC:		other error
	SLIM_HTTP_E_TCP_READ	TCP read error for SSL handshake
	SLIM_HTTP_E_TCP_WRITE 	TCP write error for SSL handshake
	SLIM_HTTP_E_SSL_HANDSHAKE 	SSL handshake error
*/
static slim_int
iTHTTPStream_DoReqSSLHandshaking(iTHTTPStream *iself)
{
	slim_int result;
	THTTPStreamPool *stream_pool = &iself->fClass->fStreamPool;
	SLIM_ENTER(iTHTTPStream_DoReqSSLHandshaking);

	if (iTHTTPStream_IsWaitProxyRspConfirm(iself))
		return SLIM_E_WOULDBLOCK;

	/* wait for connecting to host */
	result = THTTPStreamPool_IsHandshakeFinished(stream_pool, iself->fStreamDesc);
	if (result != SLIM_E_OK) {
		/* return THTTPStreamPool_IsHandshakeFinished error
		   (it also returns SLIM_E_WOULDBLOCK/IOSLEEP when need retry) */
		return result;
	}

	/* check ssl session reuse info */
	if (THTTPStreamPool_IsSSLReuseTry(stream_pool, iself->fStreamDesc))
		iTHTTPStream_SetSSLReuseTry(iself, slim_true);
	if (THTTPStreamPool_IsSSLReuseSuccess(stream_pool, iself->fStreamDesc))
		iTHTTPStream_SetSSLReuseSuccess(iself, slim_true);

	iself->fState = SLIM_HTTP_STREAM_ST_REQ_SSL_HANDSHAKED;
	THTTP_STREAM_NTFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}

/*
  SSL handshaked
	SLIM_E_WOULDBLOCK:	
*/
static slim_int
iTHTTPStream_DoReqSSLHandshaked(iTHTTPStream *iself)
{
	iself->fState = SLIM_HTTP_STREAM_ST_REQ_SENDING;
	THTTP_STREAM_NTFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}

/*chunk post*/
static slim_bool
iTHTTPStream_HasPostRemain(iTHTTPStream *iself, slim_int in_post_remain_len)
{
	slim_bool ok, need_to_send_last_chunk;

	ok = (iself->fPostDataLen >= 0) && (in_post_remain_len > 0);
	if (ok) {
		return slim_true;
	}

	/*All data is sent. Check last-chunk is sent or not.
	  last-chunk     = 1*("0") [ chunk-extension ] CRLF
	*/
	need_to_send_last_chunk = iTHTTPStream_IsPostChunked(iself) &&
		(iself->fPostDataLen >= 0) && (in_post_remain_len == 0);
	return need_to_send_last_chunk;
}

static slim_int
iTHTTPStream_DoReqSendingChunkPost(iTHTTPStream *iself, slim_byte *in_post_data, slim_int in_post_remain_len)
{
	slim_int result;
	THTTPStreamPool *stream_pool = &iself->fClass->fStreamPool;
	
	switch (iself->fChunkPostState) {
		case SLIM_HTTP_STREAM_POST_CHUNK_ST_SIZE_PREPARE:
			iself->fChunkPostSplitterRemain = slim_format_uintX(iself->fChunkPostSplitter, in_post_remain_len,
				16/*radix*/, SLIM_C('0'), 0/*minw*/, slim_false/*upper*/);
			slim_strncpy(iself->fChunkPostSplitter + iself->fChunkPostSplitterRemain, SLIM_T("\r\n"), 2);
			iself->fChunkPostSplitterRemain += 2;
			iself->fChunkPostSplitterOffset = 0;
			iself->fChunkPostDataRemain = in_post_remain_len;

			iself->fChunkPostState = SLIM_HTTP_STREAM_POST_CHUNK_ST_SIZE_SENDING;
			/* FALL THROUGH */
		case SLIM_HTTP_STREAM_POST_CHUNK_ST_SIZE_SENDING:
			result = THTTPStreamPool_Write(stream_pool, iself->fStreamDesc, iself->fChunkPostSplitter + iself->fChunkPostSplitterOffset,
				iself->fChunkPostSplitterRemain);
			if (result > 0) {
				iself->fChunkPostSplitterOffset += result;
				iself->fChunkPostSplitterRemain -= result;
				if (iself->fChunkPostSplitterRemain <= 0) {
					/* Prepare for sendinf SLIM_HTTP_STREAM_TEXT_CRLF */
					iself->fChunkPostSplitterOffset = 0;
					iself->fChunkPostSplitterRemain = 2;/*the length of SLIM_HTTP_STREAM_TEXT_CRLF*/
					if (in_post_remain_len <= 0) {
						/*trailer*/
						iTHTTPStream_SetLastPostChunk(iself, slim_true);
						iself->fChunkPostState = SLIM_HTTP_STREAM_POST_CHUNK_ST_CRLF_SENDING;
					} else {
						iself->fChunkPostState = SLIM_HTTP_STREAM_POST_CHUNK_ST_DATA_SENDING;
					}
				}
			}
			break;
		case SLIM_HTTP_STREAM_POST_CHUNK_ST_DATA_SENDING:
			result = THTTPStreamPool_Write(stream_pool, iself->fStreamDesc, in_post_data, iself->fChunkPostDataRemain);
			if (result > 0) {
				iself->fBytesSent += result;
				if (iself->fPostOnDemand && iself->fPostDataCursor)
					TPostDataCursor_Consume(iself->fPostDataCursor, result);
				iself->fChunkPostDataRemain -= result;
				if (iself->fChunkPostDataRemain <= 0) {
					iself->fChunkPostState = SLIM_HTTP_STREAM_POST_CHUNK_ST_CRLF_SENDING;	
				}
			}
			break;
		case SLIM_HTTP_STREAM_POST_CHUNK_ST_CRLF_SENDING:
			result = THTTPStreamPool_Write(stream_pool, iself->fStreamDesc, 
				iself->fChunkPostSplitterOffset + SLIM_HTTP_STREAM_TEXT_CRLF, iself->fChunkPostSplitterRemain);
			if (result > 0) {
				iself->fChunkPostSplitterOffset += result;
				iself->fChunkPostSplitterRemain -= result;
				if (iself->fChunkPostSplitterRemain <= 0) {
					if (iTHTTPStream_IsLastPostChunk(iself)) {
						/*trailer is sent. Go next state */
						iself->fState = SLIM_HTTP_STREAM_ST_REQ_SENT;
						THTTP_STREAM_NTFY_STATE(iself);
					} else {
						iself->fChunkPostState = SLIM_HTTP_STREAM_POST_CHUNK_ST_SIZE_PREPARE;
					}
				}
			}
			break;
		default:
			SLIM_ASSERT(slim_false);
			result = SLIM_E_GENERIC;
			break;
	}
	return result;
}

/*
	SLIM_E_WOULDBLOCK:	no data is written, continue writing
	SLIM_E_IOSLEEP:		no data is written, continue writing (can sleep)
	SLIM_E_STRPIPE:		pipeline stalled
	SLIM_E_GENERIC:		other error
	SLIM_HTTP_E_TCP_WRITE TCP write error
	SLIM_HTTP_E_SSL_WRITE SSL write error
*/
static slim_int
iTHTTPStream_DoReqSending(iTHTTPStream *iself)
{
	slim_int result, request_remain_len, post_remain_len;
	THTTPStreamPool *stream_pool = &iself->fClass->fStreamPool;
	slim_byte *post_data;
	slim_char *read_buf;
	SLIM_ENTER(iTHTTPStream_DoReqSending);

	/* wait for sending request */
	request_remain_len = iself->fRequestLen - iself->fBytesSent;
	if (request_remain_len > 0) {
		result = THTTPStreamPool_Write(stream_pool, iself->fStreamDesc,
									   TString_Lock(iself->fRequest) + iself->fBytesSent, request_remain_len);
		TString_Unlock(iself->fRequest);
		if (result > 0) {
			iself->fBytesSent += result;
			if (result >= request_remain_len) {
				if (!((iself->fPostOnDemand && iself->fPostDataCursor) ||
					  iself->fPostData ||
					  iself->fProgressivePostData)) {
					/* There's no post data to be sent */
					iself->fState = SLIM_HTTP_STREAM_ST_REQ_SENT;
					THTTP_STREAM_NTFY_STATE(iself);
				}
			}
		} else {
			/* return THTTPStreamPool_Write error (it also returns SLIM_E_WOULDBLOCK/IOSLEEP when need retry) */
			return result;
		}
	} else {
		/* wait for sending post data */
		if (iself->fPostOnDemand && iself->fPostDataCursor) {
			slim_int err = TPostDataCursor_Fetch(iself->fPostDataCursor);
			if (err != SLIM_E_WOULDBLOCK && err != SLIM_E_OK)
				return err;
			
			post_data = TPostDataCursor_Buffer(iself->fPostDataCursor);
			post_remain_len = TPostDataCursor_BufferLength(iself->fPostDataCursor);
		} else if (iself->fPostData) {
			/* when post data is set */
			post_data = (slim_byte*)slim_handle_lock(iself->fPostData) + iself->fBytesSent - iself->fRequestLen;
			post_remain_len = iself->fPostDataLen + iself->fRequestLen - iself->fBytesSent;
		} else if (iself->fProgressivePostData) {
			/* when post data is given */
			post_data = iself->fProgressivePostData;
			post_remain_len = iself->fProgressivePostDataLen;
			if (post_remain_len > iself->fPostDataLen + iself->fRequestLen - iself->fBytesSent)
				return SLIM_E_GENERIC;
		} else {
			/* no more post data */
			post_data = slim_nil;
			post_remain_len = 0;
		}

		if (iTHTTPStream_HasPostRemain(iself, post_remain_len)) {
			/* before sending post data, check response.
			   because several http server/proxy immediately returns the responce
			   when it receives only the request header (does not wait the request body finishes).
			   if http client want to write request body, it may brake socket received data */
			result = THTTPStreamPool_Read(stream_pool, iself->fStreamDesc, &read_buf, SLIM_HTTP_STREAM_READ_CHUNK,
										  SLIM_FLAG_NONE);
			if (result > 0) {
				/* Ugh!!!!!!!: stop sending (all read buffer should be bufferd and all post data should be sent,
				   but it is very difficult to support it) */
				slim_split_ss ss[3];
				slim_int status_code = 0;
				SLIM_SPLIT_SS_SET(ss[0], read_buf, result);
				if (slim_splafter_istr(ss, SLIM_T("HTTP"))) {
					if (slim_splafter_eol(ss)) {
						if (slim_spltoken_delim_ctype(&ss[1], SLIM_CLIB_CTYPE_WHITE)) {
							slim_ss_skipwhite(&ss[1].s, &ss[1].len);
							/* status code is represented as 3 digit */
							status_code = (slim_short)slim_ss_atoi(ss[1].s, 3, slim_nil, slim_nil);
						}
					}
				}
				if (status_code != 100) {
					iself->fState = SLIM_HTTP_STREAM_ST_REQ_SENT;
					if (iself->fPostData)
						slim_handle_unlock(iself->fPostData);
					return SLIM_E_WOULDBLOCK;
				}
				/* special case, continue to post, when receive 100 continue, go through */
			}
			/*chunk post*/
			if (iTHTTPStream_IsPostChunked(iself)) {
				result = iTHTTPStream_DoReqSendingChunkPost(iself, post_data, post_remain_len);
				if (result <= 0) {
					if (iself->fPostData) {
						slim_handle_unlock(iself->fPostData);
					}
					return result;
				}
			} else {
				result = THTTPStreamPool_Write(stream_pool, iself->fStreamDesc, post_data, post_remain_len);
				if (result > 0) {
					iself->fBytesSent += result;
					iself->fProgressivePostDataWritten = result;
					if (iself->fPostOnDemand && iself->fPostDataCursor)
						TPostDataCursor_Consume(iself->fPostDataCursor, result);
				} else {
					/* return THTTPStreamPool_Write error (it also returns SLIM_E_WOULDBLOCK/IOSLEEP when need retry) */
					if (iself->fPostData)
						slim_handle_unlock(iself->fPostData);
					return result;
				}
			}
		} else {
			/* next state */
			iself->fState = SLIM_HTTP_STREAM_ST_REQ_SENT;
			THTTP_STREAM_NTFY_STATE(iself);
		}
		if (iself->fPostData)
			slim_handle_unlock(iself->fPostData);
	}
	return SLIM_E_WOULDBLOCK;
}

/*
	SLIM_E_OK:		no data is written, continue writing
	SLIM_E_NOMEM:	memory error
*/
static slim_int
iTHTTPStream_DoReqSent(iTHTTPStream *iself)
{
	slim_int result;

	SLIM_ENTER(iTHTTPStream_DoReqSent);
	
	/* wait for status line */
	result = THTTPStreamPool_FinishWrite(&iself->fClass->fStreamPool, iself->fStreamDesc);
	if (result != SLIM_E_OK) {
		/* return error
		   (it also returns SLIM_E_WOULDBLOCK/IOSLEEP when need retry) */
		return result;
	}

	iself->fServerVersion = iself->fStatusCode = -1;
	iself->fStatusLen =	iself->fReasonOfs = iself->fReasonLen =
		iself->fHeaderOfs = iself->fHeaderLen =	iself->fEntityOfs = iself->fEntityLen =	-1;
	iself->fHeaderBufLen = 0;
	if (iself->fHeader) {
		slim_vhandle_free(iself->fHeader);
		iself->fHeader = slim_nil;
	}
	
	/* next state */
	iself->fState = SLIM_HTTP_STREAM_ST_RSP_HEADER_WAITING;
	THTTP_STREAM_NTFY_STATE(iself);
	/* finish sending */
	return SLIM_E_OK;
}

/*
	SLIM_E_WOULDBLOCK:	no data is read, continue reading
	SLIM_E_IOSLEEP:		no data is read, continue reading (can sleep)
	SLIM_E_STRPIPE:		pipeline stalled
	SLIM_E_NOMEM:		memory error
	SLIM_E_GENERIC:		other error
	SLIM_HTTP_E_TCP_READ TCP read error
	SLIM_HTTP_E_SSL_READ SSL read error
*/
static slim_int
iTHTTPStream_DoRspHeaderWaiting(iTHTTPStream *iself, slim_char* out_buf, slim_int in_len, slim_int *out_len)
{
	slim_int result;
	THTTPStreamPool *stream_pool = &iself->fClass->fStreamPool;
	slim_char *read_buf;
	/* receive response header */
	result = THTTPStreamPool_Read(stream_pool, iself->fStreamDesc, &read_buf,
								  SLIM_HTTP_STREAM_READ_CHUNK, SLIM_FLAG_NONE);
	if (result > 0) {
		iself->fState = SLIM_HTTP_STREAM_ST_RSP_HEADER_RECEIVING;
		THTTP_STREAM_NTFY_STATE(iself);
		return SLIM_E_WOULDBLOCK;
	} else if (result == 0) {
		/* received TCP FIN or SSL CloseNotify. retry */
		return SLIM_HTTP_E_TCP_READ;
	} else {
		return result;
	}
}

/*
	SLIM_E_WOULDBLOCK:	no data is read, continue reading
	SLIM_E_IOSLEEP:		no data is read, continue reading (can sleep)
	SLIM_E_STRPIPE:		pipeline stalled
	SLIM_E_NOMEM:		memory error
	SLIM_E_GENERIC:		other error
	SLIM_HTTP_E_TCP_READ TCP read error
	SLIM_HTTP_E_SSL_READ SSL read error
	SLIM_HTTP_E_REQ_TOOMANYCONTINUE too many 100 continue error
*/
static slim_int
iTHTTPStream_DoRspEntityReceiving(iTHTTPStream *iself, slim_char* out_buf, slim_int in_len, slim_int *out_len);
static slim_int
iTHTTPStream_DoRspContinue(iTHTTPStream *iself, slim_char* out_buf, slim_int in_len, slim_int *out_len)
{
	slim_int result, len;

	SLIM_ASSERT(iself->fHeader);

	/* check 100 continue count */
	if (iself->fClass->fMax100Continue >= 0 && (iself->f100Continue >= iself->fClass->fMax100Continue))
		return SLIM_HTTP_E_REQ_TOOMANYCONTINUE;

	if (iself->fContentLength >= 0 || iTHTTPStream_IsChunked(iself) || iTHTTPStream_IsEncoded(iself)) {
		/* skip continue body */
		result = iTHTTPStream_DoRspEntityReceiving(iself, slim_nil, SLIM_HTTP_STREAM_READ_CHUNK, &len);
		if (result != SLIM_E_WOULDBLOCK ||
			iself->fState != SLIM_HTTP_STREAM_ST_RSP_ENTITY_RECEIVED) {	/* Ugh!: dirty.. */
			return result;
		}
	}

	/* finish skip continue body or no content-length field in header */
	iself->fServerVersion = iself->fStatusCode = -1;
	iself->fStatusLen =	iself->fReasonOfs = iself->fReasonLen =
		iself->fHeaderOfs = iself->fHeaderLen =	iself->fEntityOfs = iself->fEntityLen =	-1;
	iself->fHeaderBufLen = 0;
	slim_vhandle_free(iself->fHeader);
	iself->fHeader = slim_nil;
	iself->fState = SLIM_HTTP_STREAM_ST_RSP_HEADER_RECEIVING;
	iself->f100Continue++;
	THTTP_STREAM_NTFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}



/* 
	HTTP-Version   = "HTTP" "/" 1*DIGIT "." 1*DIGIT 

	Ugh!: HTTP 1.X
*/
static slim_bool
iTHTTPStream_ValidHTTPVersion(slim_char *in_s, slim_int in_len)
{
	slim_char *s = in_s;
	slim_int len = in_len;

	if(len <= 8) 
		return slim_false;
	
	/* Ugh!: Only 1.X */
	if(!slim_ss_iprefix_ss(s, len, SLIM_T("HTTP/1."), 7))
		return slim_false;
	SLIM_SS_FORWARD(s, len, 7);

	/* Check Minor version */
	if(!slim_isdigit(*s))
		return slim_false;
	while((0 < len) && slim_isdigit(*s)){
		SLIM_SS_INC(s, len);
	}
	if((0 >= len) || !slim_iswhite(*s))
		return slim_false;

	return slim_true;
}

/*
	SLIM_E_WOULDBLOCK:	no data is read, continue reading
	SLIM_E_IOSLEEP:		no data is read, continue reading (can sleep)
	SLIM_E_STRPIPE:		pipeline stalled
	SLIM_E_NOMEM:		memory error
	SLIM_E_GENERIC:		other error
	SLIM_HTTP_E_TCP_READ TCP read error
	SLIM_HTTP_E_SSL_READ SSL read error
	SLIM_HTTP_E_RSP_HEADER_SIZEOVER header size over error
*/
static slim_int
iTHTTPStream_DoRspHeaderReceiving(iTHTTPStream *iself, slim_char* out_buf, slim_int in_len, slim_int *out_len)
{
	slim_int result;
	slim_int flag = SLIM_FLAG_NONE;
	THTTPStreamPool *stream_pool = &iself->fClass->fStreamPool;
	slim_char *header_buf, *read_buf;
	slim_split_ss ss;
	SLIM_ENTER(iTHTTPStream_DoRspHeaderReceiving);

retry:
	/* receive response header */
	result = THTTPStreamPool_Read(
				stream_pool, iself->fStreamDesc, &read_buf, SLIM_HTTP_STREAM_READ_CHUNK, flag);
	if (result > 0) {
		if (iself->fHeader == slim_nil) {
			ss.s = read_buf;
			ss.len = result;
			slim_ss_skipwhite(&ss.s, &ss.len);
			if (ss.len > 8) {
				if (!iTHTTPStream_ValidHTTPVersion(ss.s, ss.len)) {
					/* HTTP 0.9 */
					/* There are no headers in response, only entity */
					SLIM_ASSERT(iself->fHeader == slim_nil);
					iself->fState = SLIM_HTTP_STREAM_ST_RSP_ENTITY_RECEIVING;
					iself->fServerVersion = SLIM_HTTP_VERSION_0_9;
					iself->fEntityLen = 0;
					iTHTTPStream_SetChunked(iself, slim_false);
					THTTP_STREAM_NTFY_STATE(iself);
					if(!THTTPStreamPool_VerifyVersionForKeepAlive(stream_pool, iself->fStreamDesc, iself->fServerVersion)){
						THTTPStreamPool_SetKeepAlive(stream_pool, iself->fStreamDesc, slim_false, 0, 0);
						iTHTTPStream_SetKeepAlive(iself, slim_false);
						return SLIM_E_STRPIPE;
					}
					return SLIM_E_WOULDBLOCK;
				}

				SLIM_FROM_PUSH(SLIM_HTTP_FROM_RECEIVED_HEADER);
				iself->fHeader = slim_vhandle_alloc(SLIM_HTTP_STREAM_READ_CHUNK);
				SLIM_FROM_POP();
				if (iself->fHeader == slim_nil)
					return SLIM_E_NOMEM;

				/* go through */
			} else {
				slim_bool eof;

				if (ss.len < result) {
					/* zap white */
					THTTPStreamPool_SkipReadBuf(stream_pool, iself->fStreamDesc, result - ss.len);
				}

				if (flag == SLIM_FLAG_NONE) {
					flag = SLIM_HTTP_STREAM_POOL_READ_FORCE;
					goto retry;
				}

				if (THTTPStreamPool_PeekReadBuf(stream_pool, iself->fStreamDesc, slim_nil, slim_nil, &eof) != SLIM_E_OK) {
					return SLIM_E_GENERIC;
				} else if (eof) {
					return SLIM_HTTP_E_TCP_READ;
				} else {
					return SLIM_E_WOULDBLOCK;
				}
			}
		}

		/* store response header into buffer */
		SLIM_ASSERT(iself->fHeader);

		if (iself->fHeaderBufLen + result > slim_vhandle_size(iself->fHeader))
			if (!slim_vhandle_realloc(iself->fHeader,
									  SLIM_ROUNDUP(iself->fHeaderBufLen + result, SLIM_HTTP_STREAM_READ_CHUNK)))
				return SLIM_E_NOMEM;
		header_buf = slim_vhandle_locate(iself->fHeader);
		slim_memcpy(header_buf + iself->fHeaderBufLen, read_buf, result);
		iself->fHeaderBufLen += result;
		
		/* search CRLFCRLF or CRCR from CR[LF] of StatusLine, use minimum value to avoid misreading TEXT and BINARY */
		SLIM_LOG_FUNCENTER(HTTPStreamUtil, FindEndOfResponse, 0, ("len=%d ofs=%d", iself->fHeaderBufLen, iself->fEntityOfs));
		iself->fEntityOfs = HTTPStreamUtil_FindEndOfResponse(header_buf, iself->fHeaderBufLen);
		SLIM_LOG_FUNCEXIT(("ret=%d", iself->fEntityOfs));
		slim_vhandle_unlocate(iself->fHeader);
		
		if (iself->fEntityOfs < 0) {
			/* buffer does never reached CRLFCRLF, CRCR, LFLF wait for next ReceiveResponse */
			THTTPStreamPool_SkipReadBuf(stream_pool, iself->fStreamDesc, result);
			/* check response header length */
			if (iself->fClass->fMaxResponseHeader > 0 && (iself->fHeaderBufLen > iself->fClass->fMaxResponseHeader)) {
				return SLIM_HTTP_E_RSP_HEADER_SIZEOVER;
			}
			return SLIM_E_WOULDBLOCK;
		} 

		/* boundary between header and entity is found */
		slim_vhandle_realloc(iself->fHeader, iself->fEntityOfs);

		/* skip header buffer for preparing next ReceiveResponse */
		THTTPStreamPool_SkipReadBuf(stream_pool, iself->fStreamDesc,
									result - (iself->fHeaderBufLen - iself->fEntityOfs));
		iself->fEntityLen = 0;
		iself->fHeaderBufLen = iself->fEntityOfs;
		/* check response header length */
		if (iself->fClass->fMaxResponseHeader > 0 && (iself->fHeaderBufLen > iself->fClass->fMaxResponseHeader)) {
			return SLIM_HTTP_E_RSP_HEADER_SIZEOVER;
		}

		/* next state */
		iself->fState = SLIM_HTTP_STREAM_ST_RSP_HEADER_RECEIVED;
		THTTP_STREAM_NTFY_STATE(iself);
		return SLIM_E_WOULDBLOCK;
	} else {
		return result;
	}
}

/*
	SLIM_E_WOULDBLOCK:	no data is read, continue reading
	SLIM_E_IOSLEEP:		no data is read, continue reading (can sleep)
	SLIM_E_STRPIPE:		pipeline stalled
	SLIM_E_NOMEM:		memory error
	SLIM_E_GENERIC:		other error
	SLIM_HTTP_E_TCP_READ TCP read error
	SLIM_HTTP_E_SSL_READ SSL read error
*/
static slim_int
iTHTTPStream_DoRspHeaderReceived(iTHTTPStream *iself, slim_char* out_buf, slim_int in_len, slim_int *out_len)
{
	slim_int result = SLIM_E_WOULDBLOCK;
	slim_int ret;
	THTTPStreamPool *stream_pool = &iself->fClass->fStreamPool;
	THTTPAuthCache *iauth = &iself->fClass->fAuthCache;
	THTTPHdrRestriction *restriction = &iself->fClass->fRspHdrRestriction;
	slim_char * header_buf;
	slim_split_ss ss[4];
	THTTPHeaderInfo *info;
	slim_int remain_len;
	slim_int timeout = -1, max = -1;	/* keep alive infinity */
	slim_bool is_version_same = slim_true;
	THTTPTCPStream *pStream;
	SLIM_ENTER(iTHTTPStream_DoRspHeaderReceived);

	ret = slim_inet_normalize_http_multiline_headers(iself->fHeader, &iself->fHeaderBufLen);
	if (ret != SLIM_E_OK)
		return ret;

	/* try to parse Status-Code 			*/
	/* xxxxxx CR  LF xxxxxx 				*/
	/* ---------s0--------- start			*/
	/* -----s1------ --s0-- splafter_eol	*/
	/* --s2-- --s1-- --s0-- splbefore_eol	*/
	header_buf = slim_vhandle_lock(iself->fHeader);
	SLIM_SPLIT_SS_SET(ss[0], header_buf, iself->fHeaderBufLen);
	/* skip leading garbage */
	if (!slim_splbefore_istr(ss, SLIM_T("HTTP"))) {
		slim_vhandle_unlock(iself->fHeader);
		return SLIM_E_WOULDBLOCK;
	} else {
		if (ss[1].len > 0) {
			iself->fHeaderBufLen -= ss[1].len;
			slim_memmove(header_buf, header_buf + ss[1].len, iself->fHeaderBufLen);
			SLIM_SPLIT_SS_SET(ss[0], header_buf, iself->fHeaderBufLen);
		}
	}
	if (slim_splafter_eol(ss)) {
		iself->fStatusLen = iself->fHeaderOfs = ss[1].len;
		iself->fHeaderLen = iself->fHeaderBufLen - ss[1].len;
		slim_splbefore_eol(&ss[1]);
		/* find first "CR[LF]", then try to parse Status-Code by split first SP 		*/
		/* status line SHOULD be "HTTP-Version SP Status-Code SP Reason-Phrase CRLF"	*/
		if (slim_ss_iprefix_ss(ss[2].s, ss[2].len, SLIM_TKNAM_HPSTR_HTTP_1_0, SLIM_TKLEN_HPSTR_HTTP_1_0)) {
			iself->fServerVersion = SLIM_HTTP_VERSION_1_0;
		} else if (slim_ss_iprefix_ss(ss[2].s, ss[2].len, SLIM_TKNAM_HPSTR_HTTP_1_1, SLIM_TKLEN_HPSTR_HTTP_1_1)) {
			iself->fServerVersion = SLIM_HTTP_VERSION_1_1;
		} else if(ss[2].len > 7 && iTHTTPStream_ValidHTTPVersion(ss[2].s, ss[2].len)){
			/* 	HTTP/1.X (X > 1) 
				Ugh!: Please check iTHTTPStream_ValidHTTPVersion()
			*/ 
			iself->fServerVersion = SLIM_HTTP_VERSION_1_1;
		}
		is_version_same = THTTPStreamPool_VerifyVersionForKeepAlive(
								stream_pool, iself->fStreamDesc, iself->fServerVersion);

		/* if unknown version, iself->fServerVersion = -1 */

		if (slim_spltoken_delim_ctype(&ss[2], SLIM_CLIB_CTYPE_WHITE)) {
			slim_ss_skipwhite(&ss[2].s, &ss[2].len);
			/* status code is represented as 3 digit */
			SLIM_ASSERT_TYPE(iself->fStatusCode, slim_short);
			iself->fStatusCode = (slim_short)slim_ss_atoi(ss[2].s, 3, slim_nil, slim_nil);
			if (slim_spltoken_delim_ctype(&ss[2], SLIM_CLIB_CTYPE_WHITE)) {
				slim_ss_skipwhite(&ss[2].s, &ss[2].len);
				/* reason phrase */
				iself->fReasonOfs = ss[2].s - header_buf;
				iself->fReasonLen = ss[2].len;
			}
		}
	} else {
		/* cannot find CRLF, header format error */
		slim_vhandle_unlock(iself->fHeader);
		return SLIM_E_GENERIC;
	}

	/* parse hedaer from fHeaderOfs of fHeadrLen bytes in header_buf */
	SLIM_SPLIT_SS_SET(ss[0], header_buf + iself->fHeaderOfs, iself->fHeaderLen);
	iself->fContentLength = -1;
	iTHTTPStream_SetChunked(iself, slim_false);
	iTHTTPStream_SetKeepAlive(iself, slim_false);
	iTHTTPStream_SetConnectionClose(iself, slim_false);
	while (slim_splboth_eol(ss)) {
		slim_ss_zapwhite(&ss[1].s, &ss[1].len);
		if (!slim_splafter_char(&ss[1], SLIM_C(':')))
			continue;
		/* find header */
		info = HTTPHeaderInfo_FindSS(ss[2].s, ss[2].len);
		if (!info || !THTTPHdrRestriction_IsAllowed(restriction, info->fBase.fID))
			continue;
		slim_ss_zapwhite(&ss[1].s, &ss[1].len);
		switch (info->fBase.fID) {
		case SLIM_TKID_HPHDR_Content_Length_:
			/* Content-Length */
			if (ss[1].len <= 0) {
				break;
			}
			if (iTHTTPStream_IsChunked(iself)) {
				/* this header is overrided by Chunked transfer (RFC2616 pp33) */
				/* treat as "no Content-Length header" if Content-Length value consists of only whites */
				break;
			}
			iself->fResponseLen = slim_ss_atoi(ss[1].s, ss[1].len, slim_nil, &remain_len);
			if (remain_len != 0) {
				/* bad format. treat as "no Content-Length header" */
				iself->fResponseLen = -1;
			}
			if (!iTHTTPStream_IsEncoded(iself)) {
				iself->fContentLength = iself->fResponseLen;
			}
			break;
		case SLIM_TKID_HPHDR_Transfer_Encoding_:
			/* Transfer-Encoding */
			/* this header overrides Content-Length (RFC2616 pp33) */
			if (slim_ss_iprefix_ss(ss[1].s, ss[1].len, SLIM_TKNAM_HPSTR_chunked, SLIM_TKLEN_HPSTR_chunked)) {
				iTHTTPStream_SetChunked(iself, slim_true);
				iTHTTPStream_SetLastChunk(iself, slim_false);
				iTHTTPStream_SetTrailer(iself, slim_false);
				iself->fChunkRemain = 0;
				iself->fContentLength = -1;
				iself->fResponseLen = -1;
			}
			break;
		case SLIM_TKID_HPHDR_Set_Cookie_:
			/* Set-Cookie */
			ret = THTTPCookies_SetCookie(&iself->fClass->fCookie, iself->fURL, ss[1].s, ss[1].len);
			if (ret == SLIM_E_GENERIC || ret == SLIM_E_NOMEM)
				result = ret;
			break;
		case SLIM_TKID_HPHDR_Keep_Alive_:
			/* Keep-Alive: */
			slim_stream_http_parse_ka_val(&ss[1], &timeout, &max);
			/* if Connection: Keep-Alive is not specified, Keep-Alive: header is not valid,
			   do not set specified value, just reserve specified value */
			/* if Connection: Keep-Alive is specified, over write by specified value */
			if (iTHTTPStream_IsKeepAlive(iself))
				THTTPStreamPool_SetKeepAlive(stream_pool, iself->fStreamDesc, slim_true, timeout, max);
			break;
		case SLIM_TKID_HPHDR_Connection_:
			/* Connection: close or Keep-Alive */
			/*
			  			Proxy
				SSL |	yes					no
				-------------------------------
				yes	|	KA(tunneling)		KA
				no	|	not KA				KA
			*/
			while (slim_spltoken_delim(&ss[1], SLIM_T(","))) {
				slim_ss_zapwhite(&ss[2].s, &ss[2].len);
				if (slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_TKNAM_HPSTR_close, SLIM_TKLEN_HPSTR_close)) {
					THTTPStreamPool_SetKeepAlive(stream_pool, iself->fStreamDesc, slim_false, 0, 0);
					iTHTTPStream_SetConnectionClose(iself, slim_true);
				} else if (slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_TKNAM_HPSTR_Keep_Alive, SLIM_TKLEN_HPSTR_Keep_Alive)) {
					/* if Keep-Alive: is not specified yet, set default value */
					/* if Keep-Alive: is already specified, set specified value */
					THTTPStreamPool_SetKeepAlive(stream_pool, iself->fStreamDesc, slim_true, timeout, max);
					iTHTTPStream_SetKeepAlive(iself, slim_true);
				}
			}
			break;
		case SLIM_TKID_HPHDR_Proxy_Connection_:
			/* Proxy_Connection: close or keep-Alive, timeout=, maxreq= */
			if (!HTTPStream_IsSendProxyKeepAlive(iself->fClass))
				break;
			while (slim_spltoken_delim(&ss[1], HTTPStreamDelim)) {
				slim_ss_zapwhite(&ss[2].s, &ss[2].len);
				if (slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_TKNAM_HPSTR_close, SLIM_TKLEN_HPSTR_close)) {
					THTTPStreamPool_SetKeepAlive(stream_pool, iself->fStreamDesc, slim_false, 0, 0);
					iTHTTPStream_SetConnectionClose(iself, slim_true);
				} else if (slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_TKNAM_HPSTR_Keep_Alive, SLIM_TKLEN_HPSTR_Keep_Alive)) {
					slim_stream_http_parse_ka_val(&ss[1], &timeout, &max);
					THTTPStreamPool_SetKeepAlive(stream_pool, iself->fStreamDesc, slim_true, timeout, max);
					iTHTTPStream_SetKeepAlive(iself, slim_true);
				}
			}
			break;
		case SLIM_TKID_HPHDR_Authentication_Info_:
			if (iself->fPageAuthInfoPix && 
				!THTTPAuthCache_UpdateNextNonce(iauth, iself->fPageAuthInfoPix, &ss[1]))
				result = SLIM_E_GENERIC;
			break;
		case SLIM_TKID_HPHDR_Proxy_Authentication_Info_:
			if (iself->fProxyAuthInfoPix && 
				!THTTPAuthCache_UpdateNextNonce(iauth, iself->fProxyAuthInfoPix, &ss[1]))
				result = SLIM_E_GENERIC;
			break;
		case SLIM_TKID_HPHDR_Content_Encoding_:
			/* Content-Encoding: gzip, x-gzip, deflate, etc... */
#ifdef SLIM_CONFIG_USE_ZLIB
			{
				slim_int inflate_type;

				if (iself->fInflate != slim_nil) {
					/*
					 * We have to delete inflate instance already allocated.
					 * Because we have to consider the following situation.
					 *
					 *   HTTP/1.1 100 Continue
					 *   Content-Encoding: gzip
					 *   ...
					 *
					 *   HTTP/1.1 200 OK
					 *   Content-Encoding: identity
					 *   ...
					 */
					THTTPStreamInflate_Delete(iself->fInflate);
					iself->fInflate = slim_nil;
				}
				if (slim_ss_iprefix_ss(ss[1].s, ss[1].len, SLIM_T("gzip"), 4) ||
					slim_ss_iprefix_ss(ss[1].s, ss[1].len, SLIM_T("x-gzip"), 6) ) {
					inflate_type = SLIM_INFLATE_TYPE_GZIP;
				} else if (slim_ss_iprefix_ss(ss[1].s, ss[1].len, SLIM_T("deflate"), 7)) {
					inflate_type = SLIM_INFLATE_TYPE_DEFLATE;
				} else {
					inflate_type = SLIM_INFLATE_TYPE_IDENTITY;
				}

				if (inflate_type != SLIM_INFLATE_TYPE_IDENTITY) {
					iTHTTPStream_SetContentEncoded(iself, slim_true);
					if (!iTHTTPStream_IsDisableInflate(iself)) {
						iself->fInflate = HTTPStreamInflate_New(
											inflate_type, &iself->fClass->fStreamPool, iself->fStreamDesc);
						if (iself->fInflate != slim_nil) {
							if (inflate_type == SLIM_INFLATE_TYPE_GZIP) {
								iTHTTPStream_SetEncodedGzip(iself, slim_true);
							} else {
								iTHTTPStream_SetEncodedDeflate(iself, slim_true);
							}
							iself->fContentLength = -1;
						} else {
							result = SLIM_E_NOMEM;
						}
					}
				}
			}
#endif			
			break;

			/* insert other parse hedaer function here */

		default:
			break;
		}
	}

	slim_vhandle_unlock(iself->fHeader);

#ifdef SLIM_CONFIG_USE_ZLIB
	if (!iself->fInflate) {
		iself->fInflate = HTTPStreamInflate_New(SLIM_INFLATE_TYPE_IDENTITY, &iself->fClass->fStreamPool, iself->fStreamDesc);
		if (!iself->fInflate)
			result = SLIM_E_NOMEM;
	}
#endif

	switch(iself->fStatusCode){
	case SLIM_HTTP_CODE_Continue:
	case SLIM_HTTP_CODE_Not_Modified:
		/* 1.Any response message which "MUST NOT" include a message-body (such
		   as the 1xx, 204, and 304 responses and any response to a HEAD
		   request) is always terminated by the first empty line after the
		   header fields, regardless of the entity-header fields present in
		   the message. */
		/* BUT, Netfront does not have normal behavior of 101 & 204.
		   So, both are omited */
		if (iTHTTPStream_IsChunked(iself)){
			/* There are some illegal proxies which send to attach chunked data '0\r\n\r\n'
			   with 'Content-Encoding: Chunked' if original response has no no-content. */
			pStream = stream_pool->fEntries[iself->fStreamDesc].fPStream;
			if (pStream->fBufLen >= 5 &&
				!slim_memcmp(pStream->fBuf+pStream->fBufOfs, SLIM_T("0\r\n\r\n"), 5)) {
				pStream->fBufOfs += 5;
				pStream->fBufLen -= 5;
				result = SLIM_E_WOULDBLOCK;
				break;
			}
		}
		if (iTHTTPStream_IsChunked(iself)
			|| iTHTTPStream_IsEncoded(iself)
			|| !is_version_same
			|| (iself->fContentLength > 0) ) {
			THTTPStreamPool_SetKeepAlive(stream_pool, iself->fStreamDesc, slim_false, 0, 0);
			iTHTTPStream_SetKeepAlive(iself, slim_false);
			result = SLIM_E_WOULDBLOCK;
			if(iself->fContentLength > 0){
				iself->fContentLength = 0;
			}
			if(iself->fStatusCode == SLIM_HTTP_CODE_Continue){
				result = SLIM_E_GENERIC;
			}
		} else {
			/* treat as no body if no "Content-Length" header */
			iself->fContentLength = 0;
			if ((iself->fServerVersion == SLIM_HTTP_VERSION_1_1)
				&& !iTHTTPStream_IsConnectionClose(iself)
				&& !iTHTTPStream_IsKeepAlive(iself)) {
				/* set keep alive when HTTP/1.1 and does not find Connection: close */
				THTTPStreamPool_SetKeepAlive(stream_pool, iself->fStreamDesc, slim_true, -1, -1);
				iTHTTPStream_SetKeepAlive(iself, slim_true);
			}
		}
		break;
	default:
		if (!iTHTTPStream_IsChunked(iself) && !iTHTTPStream_IsEncoded(iself) && iself->fContentLength < 0) {
			/* there is no "Content-Length" header or only invalid "Content-Length" header.
			   close this connection in order to avoid reading "garbage" data by reusing the socket. */
			THTTPStreamPool_SetKeepAlive(stream_pool, iself->fStreamDesc, slim_false, 0, 0);
			iTHTTPStream_SetKeepAlive(iself, slim_false);
		} else if ((iself->fServerVersion == SLIM_HTTP_VERSION_1_1) && !iTHTTPStream_IsConnectionClose(iself) &&
				   !iTHTTPStream_IsKeepAlive(iself)) {
			/* set keep alive when HTTP/1.1 and does not find Connection: close */
			THTTPStreamPool_SetKeepAlive(stream_pool, iself->fStreamDesc, slim_true, -1, -1);
			iTHTTPStream_SetKeepAlive(iself, slim_true);
		} else if ((iself->fServerVersion != SLIM_HTTP_VERSION_1_1) && !iTHTTPStream_IsKeepAlive(iself)) {
			/* clear keep-alive flag */
			THTTPStreamPool_SetKeepAlive(stream_pool, iself->fStreamDesc, slim_false, 0, 0);
		}
		break;
	}

	/* auth cache maintanance */
	/* remove auth info from cache if http auth cred was invalid */
	if (iself->fStatusCode == SLIM_HTTP_CODE_Unauthorized && iself->fPageAuthInfoPix) {
		if (HTTPStream_FindAuthInfoPix(
				iself->fClass, SLIM_HTTP_AUTH_TARGET_PAGE, 
				iself->fURL, slim_nil, -1, slim_nil, slim_nil) == iself->fPageAuthInfoPix) {
			THTTPAuthCache_InvalidateInfo(&iself->fClass->fAuthCache, iself->fPageAuthInfoPix);
			iself->fPageAuthInfoPix = slim_pix_nil;
		}
	} else if (iself->fStatusCode == SLIM_HTTP_CODE_Proxy_Authentication_Required && iself->fProxyAuthInfoPix) {
		if (HTTPStream_FindAuthInfoPix(
				iself->fClass, SLIM_HTTP_AUTH_TARGET_PROXY, slim_nil, 
				iself->fConnectHost, iself->fConnectPort, slim_nil, slim_nil) == iself->fProxyAuthInfoPix) {
			THTTPAuthCache_InvalidateInfo(&iself->fClass->fAuthCache, iself->fProxyAuthInfoPix);
			iself->fProxyAuthInfoPix = slim_pix_nil;
		}
	} else if (
		iself->fStatusCode == SLIM_HTTP_CODE_No_Content ||
		iself->fStatusCode == SLIM_HTTP_CODE_Not_Modified) {
		if (iself->fContentLength < 0) {
			/* treat as no body if no "Content-Length" header */
			iself->fContentLength = 0;
		}
	}

	/* error check */
	if (result == SLIM_E_GENERIC)
		return result;

	/* next state */
	if (iself->fStatusCode == SLIM_HTTP_CODE_Continue) {
		/* skip this response */
		iself->fState = SLIM_HTTP_STREAM_ST_RSP_CONTINUE;
	} else {
		iTHTTPStream_SetHeaderReceived(iself, slim_true);
		iself->fState = SLIM_HTTP_STREAM_ST_RSP_ENTITY_RECEIVING;
		/* for safety */
		if (iTHTTPStream_IsChunked(iself)) {
			iself->fBytesRecv = -1;
		} else {
			iself->fBytesRecv = 0;
		}
	}
	THTTP_STREAM_NTFY_STATE(iself);
	return SLIM_E_WOULDBLOCK;
}

/*
	SLIM_E_WOULDBLOCK:	no data is read, continue reading
	SLIM_E_IOSLEEP:		no data is read, continue reading (can sleep)
	SLIM_E_STRPIPE:		pipeline stalled
	SLIM_E_NOMEM:		memory error
	SLIM_E_GENERIC:		other error
	SLIM_HTTP_E_TCP_READ TCP read error
	SLIM_HTTP_E_SSL_READ SSL read error
*/
slim_int
iTHTTPStream_DoRspEntityReceivingX(iTHTTPStream *iself, slim_char *out_buf, slim_int in_len, slim_int *out_len)
{
	slim_int result, buf_len;
	THTTPStreamPool *stream_pool = &iself->fClass->fStreamPool;
	slim_char *read_buf;
	slim_split_ss ss[4];
	slim_bool eof;
	SLIM_ENTER(iTHTTPStream_DoRspEntityReceivingX);

	/* receiving entity with processing chunked encoding */
	*out_len = 0;

	if (iTHTTPStream_IsChunked(iself)) {
		/*					*/
		/* chunked encoding */
		/*					*/

		/* RFC 2616 Secion 3.6.1
			Chunked-Body   = *chunk last-chunk trailer CRLF

			chunk          = chunk-size [ chunk-extension ] CRLF chunk-data CRLF
            chunk-size     = 1*HEX
			last-chunk     = 1*("0") [ chunk-extension ] CRLF

			chunk-extension= *( ";" chunk-ext-name [ "=" chunk-ext-val ] )
			chunk-ext-name = token
			chunk-ext-val  = token | quoted-string
			chunk-data     = chunk-size(OCTET)
			trailer        = *(entity-header CRLF)
		*/

		slim_int flag = SLIM_FLAG_NONE;

		/* buffer start  Chunk or Last-chunk or Trailer or CRLF */
		if (iself->fChunkRemain == 0) {
			/* xxxxxx CR  LF xxxxxx 				*/
			/* ---------s0--------- start			*/
			/* -----s1------ --s0-- splafter_eol	*/
			/* --s2-- --s1-- --s0-- splbefore_eol	*/
		parse_chunk:
			flag = SLIM_FLAG_NONE;
			if (THTTPStreamPool_PeekReadBuf(stream_pool, iself->fStreamDesc, &read_buf, &buf_len, &eof) != SLIM_E_OK)
				return SLIM_E_GENERIC;
			SLIM_SPLIT_SS_SET(ss[0], read_buf, buf_len);
			if ((slim_splafter_eol(ss)) && (slim_splbefore_eol(&ss[1]))) {
				if ((ss[1].len == 1) && (ss[0].len == 0)) {
					if (!eof) {
						/* find only one CR or LF and buffer ends.
						   need to read more forcely to avoid misreading split CRLF */
						flag |= SLIM_HTTP_STREAM_POOL_READ_FORCE;
					} else {
						/* invalid format */
						return SLIM_E_GENERIC;
					}
				} else if (ss[2].len == 0) {
					/* skip chunk contol CRLF of chunk in buffer */
					THTTPStreamPool_SkipReadBuf(stream_pool, iself->fStreamDesc, ss[1].len);
					if (iTHTTPStream_IsLastChunk(iself)) {
						/* this means just CRLF (empty-line after last chunk) */
						/* next state */
						iself->fState = SLIM_HTTP_STREAM_ST_RSP_ENTITY_RECEIVED;
						THTTP_STREAM_NTFY_STATE(iself);
						return SLIM_E_WOULDBLOCK;
					}
					/* else, this CRLF means end of chunk (not the last chunk), continue parsing next chunk */
					goto parse_chunk;
				} else {
					/* there are some characters before CRLF */
					if (!iTHTTPStream_IsLastChunk(iself)) {
						slim_int remain_len;

						/* these characters are Chunk or Last-chunk, get next chunk size */
						/* chunk = 1*HEX [*(";" chunk-ext-name ["=" chunk-extval])] CRLF */
						/* skip chunk-ext-name and chun-extvalue 						 */
						slim_splbefore_char(&ss[2], SLIM_C(';'));
						slim_ss_zapwhite(&ss[3].s, &ss[3].len);
						iself->fChunkRemain = slim_ss_strtoi(ss[3].s, ss[3].len, slim_nil, &remain_len, 16);

						/* if remain_len != 0, bad format!! */
						if (remain_len != 0)
							return SLIM_E_GENERIC;

						/* skip chunk contol characters in buffer */
						THTTPStreamPool_SkipReadBuf(stream_pool, iself->fStreamDesc, buf_len - ss[0].len);
						if (iself->fChunkRemain == 0) {
							/* check trailer header or last CRLF */
							iTHTTPStream_SetLastChunk(iself, slim_true);
							goto parse_chunk;
						}
						/* go through to read direct */
					} else {
						/* these characters are Trailer Headers */
						/* Read one trailer Header 				*/
						iTHTTPStream_SetTrailer(iself, slim_true);
						iself->fChunkRemain = buf_len - ss[0].len;
					}
				}
			} else {
				/* can't find first CRLF of chunk, need to read more forcely */
				/* check infinite loop by invalid chunk format */
				/* if read buffer is full or received FIN, invalid chunk encoding */
				/* Ugh!: or SKIP buffer ???? */
				if (buf_len == SLIM_HTTP_STREAM_READ_CHUNK || eof)
					return SLIM_E_GENERIC;
				flag |= SLIM_HTTP_STREAM_POOL_READ_FORCE;
			}
		}

		/* check whether read or not */
		/*    data in buffer is smaller than in_len 			*/
		/*    chunked data to be read is smaller than in_len	*/
		/*    trailer is expected								*/
		if (iself->fChunkRemain == 0) {
			/* check chunk control block, read forcely to obtain chunk control block */
			result = THTTPStreamPool_Read(stream_pool, iself->fStreamDesc, &read_buf, in_len, flag);
			if (result > 0)
				goto parse_chunk;
		} else if (out_buf == slim_nil) {
			/* or out_buf == slim_nil (means skip content) */
			/* if skip content, data is read into stream poll, skip it */
			result = THTTPStreamPool_Read(stream_pool, iself->fStreamDesc, &read_buf, iself->fChunkRemain, flag);
			if (result > 0)
				THTTPStreamPool_SkipReadBuf(stream_pool, iself->fStreamDesc, result);
		} else if (iTHTTPStream_IsTrailer(iself)) {
			/* there is some trailer of chunked encoding, copy to fHeader */
			slim_char *header_buf;
			if (!slim_vhandle_realloc(iself->fHeader, iself->fHeaderBufLen + iself->fChunkRemain))
				return SLIM_E_NOMEM;
			header_buf = (slim_char*)slim_vhandle_locate(iself->fHeader) + iself->fHeaderBufLen;
			result = THTTPStreamPool_Read(stream_pool, iself->fStreamDesc, &header_buf, iself->fChunkRemain,
										  SLIM_HTTP_STREAM_POOL_READ_DIRECT);
			slim_vhandle_unlocate(iself->fHeader);
			if (result > 0)
				iself->fHeaderBufLen += result;
		} else {
			/* there is chunk remain, read directly */
			result = THTTPStreamPool_Read(stream_pool, iself->fStreamDesc, &out_buf,
										  SLIM_MIN(in_len, iself->fChunkRemain), SLIM_HTTP_STREAM_POOL_READ_DIRECT);
			if (result > 0) {
				*out_len += result;
				if (!iTHTTPStream_IsEncoded(iself)) {
					iself->fEntityLen += result;
				}
				/* for reduce unnecessary progress, because huge contents encoded by chunk, need many read progress,
				   and format every time. it ends very slow rendering */
				if (in_len > iself->fChunkRemain) {
					iself->fChunkRemain -= result;
					in_len -= result;
					out_buf += result;
					if (iself->fChunkRemain) {
						return SLIM_E_WOULDBLOCK;
					} else {
						goto parse_chunk;
					}
				}
			}
		}
		
		/* if fail, return error code */
		if (result == 0) {
			/* received TCP FIN or SSL CloseNotify */
			/* no last-chunk or no last <CR><LF>. error */
			return SLIM_HTTP_E_TCP_READ;
		} else if (result < 0) {
			/* return THTTPStreamPool_Read error (it also returns SLIM_E_WOULDBLOCK/IOSLEEP when need retry) */
			return result;
		}
		/* safely read */
		iself->fChunkRemain -= result;
		return SLIM_E_WOULDBLOCK;

	} else {
		/*					*/
		/* normal encoding 	*/
		/*					*/
		slim_int cp_len, read_len;
		if (iself->fResponseLen >= 0) {
			read_len = SLIM_MIN(in_len, iself->fResponseLen - iself->fBytesRecv);
		} else {
			read_len = in_len;
		}

		/* check skip content or not */
		if (out_buf == slim_nil)
			result = THTTPStreamPool_Read(stream_pool, iself->fStreamDesc, &read_buf, read_len, SLIM_FLAG_NONE);
		else
			result = THTTPStreamPool_Read(stream_pool, iself->fStreamDesc, &out_buf, read_len, SLIM_HTTP_STREAM_POOL_READ_DIRECT);

		/* if fail, return error code */
		if (result == 0) {
			if ( iself->fContentLength > iself->fEntityLen ) {
				return SLIM_HTTP_E_TCP_READ;
			}
			/* finish reading */
			/* next state */
			iself->fState = SLIM_HTTP_STREAM_ST_RSP_ENTITY_RECEIVED;
			THTTP_STREAM_NTFY_STATE(iself);
			return SLIM_E_WOULDBLOCK;
		} else if (result < 0) {
			/* return THTTPStreamPool_Read (it also returns SLIM_E_WOULDBLOCK/IOSLEEP when need retry) */
			return result;
		}

		/* copy to out_buf */
		iself->fBytesRecv += result;
		cp_len = result;
		if (cp_len > 0) {
			*out_len = cp_len;
			iself->fEntityLen += cp_len;
			/* if skip content, data is read into stream poll, skip it */
			if (out_buf == slim_nil)
				THTTPStreamPool_SkipReadBuf(stream_pool, iself->fStreamDesc, cp_len);
		}
		/* check content is complete */
		if ((!iTHTTPStream_IsEncoded(iself)) &&(iself->fContentLength >= 0) && (iself->fEntityLen >= iself->fContentLength)) {
			/* next state */
			iself->fState = SLIM_HTTP_STREAM_ST_RSP_ENTITY_RECEIVED;
			THTTP_STREAM_NTFY_STATE(iself);
		}
		return SLIM_E_WOULDBLOCK;
	}
}

/*
	SLIM_E_WOULDBLOCK:	no data is read, continue reading
	SLIM_E_IOSLEEP:		no data is read, continue reading (can sleep)
	SLIM_E_STRPIPE:		pipeline stalled
	SLIM_E_NOMEM:		memory error
	SLIM_E_GENERIC:		other error
	SLIM_HTTP_E_TCP_READ TCP read error
	SLIM_HTTP_E_SSL_READ SSL read error
*/
static slim_int
iTHTTPStream_DoRspEntityReceiving(iTHTTPStream *iself, slim_char *out_buf, slim_int in_len, slim_int *out_len)
{
	SLIM_ENTER(iTHTTPStream_DoRspEntityReceiving);

	if (in_len <= 0)
		return SLIM_E_WOULDBLOCK;

	if (iself->fContentLength == 0) {
		/* it is not necessary to read */
		iself->fState = SLIM_HTTP_STREAM_ST_RSP_ENTITY_RECEIVED;
		THTTP_STREAM_NTFY_STATE(iself);
		return SLIM_E_WOULDBLOCK;
	}

#ifdef SLIM_CONFIG_USE_ZLIB
	if (iself->fInflate)
		return THTTPStreamInflate_Read(iself->fInflate, iself, out_buf, in_len, out_len);
	else
#endif
		return iTHTTPStream_DoRspEntityReceivingX(iself, out_buf, in_len, out_len);
}

/*
	SLIM_E_OK:	
*/
static slim_int
iTHTTPStream_DoRspEntityReceived(iTHTTPStream *iself, slim_char* out_buf, slim_int in_len, slim_int *out_len)
{
	THTTPStreamPool *stream_pool = &iself->fClass->fStreamPool;
	SLIM_ENTER(iTHTTPStream_DoRspEntityReceived);

	/* after received entity */
	THTTPStreamPool_FinishRead(stream_pool, iself->fStreamDesc);
	/* if content length is not specifyed explicitly, use entity length for conetnt length */
	if (iself->fContentLength < 0)
		iself->fContentLength = iself->fEntityLen;
	/* next state */
	iself->fState = SLIM_HTTP_STREAM_ST_OBSOLETE;
	THTTP_STREAM_NTFY_STATE(iself);
	/* finish receiving */
	return SLIM_E_OK;
}

static slim_bool
THTTPStream_RetrySSLRequest(THTTPStream self)
{
	iTHTTPStream *iself;
	slim_bool retry;

	SLIM_ENTER(THTTPStream_RetrySSLRequest);

	iself = THTTPStream_Lock(self);
	SLIM_ASSERT(iself->fSSLFlag & SLIM_SSL_FLAG_CONN_TLS);
	retry = ((iself->fSSLFlag & SLIM_SSL_FLAG_CONN_V2V3) != 0);
	if (retry) {
		/* close stream, and retry from REQUEST_OPEN (re-open stream) */
		THTTPStream_Close(self);
		iself->fState = SLIM_HTTP_STREAM_ST_REQ_OPEN;
		iself->fSSLFlag &= ~SLIM_SSL_FLAG_CONN_TLS;
		THTTP_STREAM_NTFY_STATE(iself);
	}
	THTTPStream_Unlock(self);

	return retry;
}

static void
THTTPStream_RetryStalledRequest(THTTPStream self)
{
	iTHTTPStream *iself;

	SLIM_ENTER(THTTPStream_RetryStalledRequest);
	iself = THTTPStream_Lock(self);
	if (iself->fState > SLIM_HTTP_STREAM_ST_REQ_OPEN) {
		/* close stream, and retry from REQUEST_OPEN (re-open stream) */
		THTTPStream_Close(self);
		iself->fState = SLIM_HTTP_STREAM_ST_REQ_OPEN;
		THTTP_STREAM_NTFY_STATE(iself);
	}
	THTTPStream_Unlock(self);
}

slim_int
iTHTTPStream_Request_Default(iTHTTPStream *iself, slim_int in_state)
{
	switch (in_state) {
	case SLIM_HTTP_STREAM_ST_REQ_CREATED:
		return iTHTTPStream_DoReqCreated(iself);
	case SLIM_HTTP_STREAM_ST_REQ_RESOLVE:
		return iTHTTPStream_DoReqResolve(iself);
	case SLIM_HTTP_STREAM_ST_REQ_RESOLVING:
		return iTHTTPStream_DoReqResolving(iself);
	case SLIM_HTTP_STREAM_ST_REQ_OPEN:
		return iTHTTPStream_DoReqOpen(iself);
	case SLIM_HTTP_STREAM_ST_REQ_CONNECT:
		return iTHTTPStream_DoReqConnect(iself);
	case SLIM_HTTP_STREAM_ST_REQ_CONNECTING:
		return iTHTTPStream_DoReqConnecting(iself);
	case SLIM_HTTP_STREAM_ST_REQ_PROXY_CONNECT:
		return iTHTTPStream_DoReqProxyConnect(iself);
	case SLIM_HTTP_STREAM_ST_REQ_PROXY_CONNECTING:
		return iTHTTPStream_DoReqProxyConnecting(iself);
	case SLIM_HTTP_STREAM_ST_REQ_SSL_HANDSHAKING:
		return iTHTTPStream_DoReqSSLHandshaking(iself);
	case SLIM_HTTP_STREAM_ST_REQ_SSL_HANDSHAKED:
		return iTHTTPStream_DoReqSSLHandshaked(iself);
	case SLIM_HTTP_STREAM_ST_REQ_SENDING:
		return iTHTTPStream_DoReqSending(iself);
	case SLIM_HTTP_STREAM_ST_REQ_SENT:
		return iTHTTPStream_DoReqSent(iself);
	default:
		return SLIM_E_OK;
	}
}

slim_int
iTHTTPStream_Response_Default(iTHTTPStream *iself, slim_int in_state,
							  slim_char *out_buf, slim_int in_len, slim_int *out_len)
{
	switch (in_state) {
	case SLIM_HTTP_STREAM_ST_RSP_HEADER_WAITING:
		return iTHTTPStream_DoRspHeaderWaiting(iself, out_buf, in_len, out_len);
	case SLIM_HTTP_STREAM_ST_RSP_CONTINUE:
		return iTHTTPStream_DoRspContinue(iself, out_buf, in_len, out_len);
	case SLIM_HTTP_STREAM_ST_RSP_HEADER_RECEIVING:
		return iTHTTPStream_DoRspHeaderReceiving(iself, out_buf, in_len, out_len);
	case SLIM_HTTP_STREAM_ST_RSP_HEADER_RECEIVED:
		return iTHTTPStream_DoRspHeaderReceived(iself, out_buf, in_len, out_len);
	case SLIM_HTTP_STREAM_ST_RSP_ENTITY_RECEIVING:
		return iTHTTPStream_DoRspEntityReceiving(iself, out_buf, in_len, out_len);
	case SLIM_HTTP_STREAM_ST_RSP_ENTITY_RECEIVED:
		return iTHTTPStream_DoRspEntityReceived(iself, out_buf, in_len, out_len);
	default:
		*out_len = 0;
		return SLIM_E_OK;
	}
}

/* API */

SLIM_API slim_bool
HTTPStream_Initialize(THTTPStreamClass *in_class)
{
	slim_bool result;
	slim_int err;
	SLIM_ENTER(HTTPStream_Initialize);

	/* set default parameters */
	in_class->fFlag = 0;
	HTTPStream_SetSendReferer(in_class, SLIM_HTTP_STREAM_DEFAULT_SEND_REFERER);
	HTTPStream_SetSendProxyKeepAlive(in_class, SLIM_HTTP_STREAM_DEFAULT_SEND_PROXYKEEPALIVE);
	HTTPStream_SetSendCookie(in_class, SLIM_HTTP_STREAM_DEFAULT_SEND_COOKIE);
	HTTPStream_SetUseProxy(in_class, SLIM_HTTP_STREAM_DEFAULT_USE_PROXY);
	HTTPStream_SetHTTP11OverProxy(in_class, SLIM_HTTP_STREAM_DEFAULT_HTTP11_OVER_PROXY);

	SLIM_FROM_PUSH(SLIM_HTTP_FROM_STREAM);
	in_class->fHTTPPort = SLIM_HTTP_STREAM_DEFAULT_HTTP_PORT;
	in_class->fHTTPSPort = SLIM_HTTP_STREAM_DEFAULT_HTTPS_PORT;
	in_class->fMaxRequestHeader = -1; /* no limit */
	in_class->fMaxReqMsgHeader = -1; /* no limit */
	in_class->fMaxRequestBody = -1; /* no limit */
	HTTPStream_SetConnectTimeOut(in_class, SLIM_HTTP_STREAM_DEFAULT_TIME_OUT);
	HTTPStream_SetReqTimeOut(in_class, SLIM_HTTP_STREAM_DEFAULT_TIME_OUT);
	HTTPStream_SetRspTimeOut(in_class, SLIM_HTTP_STREAM_DEFAULT_TIME_OUT);
	in_class->fProxyHost = FixedString_NewCS(SLIM_HTTP_STREAM_DEFAULT_PROXY_HOST);
	in_class->fProxyHTTPPort = SLIM_HTTP_STREAM_DEFAULT_PROXY_HTTP_PORT;
	in_class->fProxyHTTPSPort = SLIM_HTTP_STREAM_DEFAULT_PROXY_HTTPS_PORT;
	in_class->fNoProxyHosts = String_NewCS(SLIM_HTTP_STREAM_DEFAULT_NO_PROXY_HOSTS);
	in_class->fUserAgent = FixedString_NewCS(SLIM_HTTP_STREAM_DEFAULT_USER_AGENT);
	in_class->fDefaultHeaders = String_NewCS(SLIM_HTTP_STREAM_DEFAULT_HEADERS);
	in_class->fDefaultConnectHeaders = String_NewCS(SLIM_HTTP_STREAM_DEFAULT_CONNECT_HEADERS);
	in_class->fCustomizeHeaderProc = slim_nil;
	in_class->fTunnelingCallback = slim_nil;
	in_class->fTunnelingAux = slim_nil;
	in_class->fMaxResponseHeader = -1; /* no limit */
	in_class->fMax100Continue = -1; /* no limit */
	in_class->fDNSMaxCacheEntries = SLIM_HTTP_STREAM_MAX_DNS_CACHE;
	in_class->fReqStateProc = slim_nil;
	in_class->fRspStateProc = slim_nil;
	in_class->fDNS = slim_nil;
	SLIM_FROM_POP();

	SLIM_FROM_PUSH(SLIM_HTTP_FROM_DNS_CACHE);
	result = TSpecList_Initialize(&in_class->fDNSCache, sizeof(TDNSCacheEntry));
	SLIM_FROM_POP();
	if (!result)
		return slim_false;

	err = TDNS_Initialize(&in_class->fDNS, (TDNSWakeUpCallbackProc)HTTPStream_WakeUpByDNS, (slim_opaque)in_class);
	if (err != SLIM_E_OK) {
		TSpecList_Finalize(&in_class->fDNSCache);
		return slim_false;
	}
	if (!THTTPStreamPool_Initialize(&in_class->fStreamPool)) {
		TDNS_Finalize(&in_class->fDNS);
		TSpecList_Finalize(&in_class->fDNSCache);
		return slim_false;
	}
	if (!THTTPAuthCache_Initialize(&in_class->fAuthCache, SLIM_HTTP_STREAM_MAX_AUTH_ENTRIES)) {
		THTTPStreamPool_Finalize(&in_class->fStreamPool);
		TDNS_Finalize(&in_class->fDNS);
		TSpecList_Finalize(&in_class->fDNSCache);
		return slim_false;
	}
	if (!TObjectList_Initialize(&in_class->fList)) {
		THTTPAuthCache_Finalize(&in_class->fAuthCache);
		THTTPStreamPool_Finalize(&in_class->fStreamPool);
		TDNS_Finalize(&in_class->fDNS);
		TSpecList_Finalize(&in_class->fDNSCache);
		return slim_false;
	}
	in_class->fCallbackProc = slim_nil;
	in_class->fCallbackAux = slim_nil;
	in_class->fSSLConfirmProc = slim_nil;
	in_class->fSSLConfirmAux = slim_nil;
	in_class->fSSLSelectProc = slim_nil;
	in_class->fSSLSelectAux = slim_nil;
	in_class->fSSLDeleteProc = slim_nil;
	in_class->fSSLDeleteAux = slim_nil;
	in_class->fNotifyStateProc = slim_nil;
	in_class->fNotifyStateAux = slim_nil;

	TDomainNameDB_Initialize(&in_class->fDomainNameDB);

	THTTPCookies_Initialize(&in_class->fCookie, SLIM_HTTP_STREAM_COOKIE_MAX_ENTRIES,
							SLIM_HTTP_STREAM_COOKIE_MAX_ENTRIES_PER_DOMAIN, SLIM_HTTP_STREAM_COOKIE_MAX_LEN,
							&in_class->fDomainNameDB);
	/* cookie default is always set */
	in_class->fCookie.fCookieMode = SLIM_HTTP_COOKIE_ALWAYS_SET;
	in_class->fCookie.fCookieCallback = slim_nil;

	/* header restriction */
	THTTPHdrRestriction_Clear(&in_class->fReqHdrRestriction, slim_true /* allow all header */);
	THTTPHdrRestriction_Clear(&in_class->fRspHdrRestriction, slim_true /* allow all header */);

	/* time limits */
	in_class->fTimeLimit[SLIM_HTTP_STREAM_TMEV_CONNECT] = SLIM_HTTP_STREAM_DEFAULT_TIME_OUT;
	in_class->fTimeLimit[SLIM_HTTP_STREAM_TMEV_READ] = SLIM_HTTP_STREAM_DEFAULT_TIME_OUT;
	in_class->fTimeLimit[SLIM_HTTP_STREAM_TMEV_WRITE] = SLIM_HTTP_STREAM_DEFAULT_TIME_OUT;

#ifdef SLIM_CONFIG_HTTP_STREAM_DEBUG
	in_class->fPrintfProc = slim_nil;
	in_class->fNotifyProc = slim_nil;
#endif /* SLIM_CONFIG_HTTP_STREAM_DEBUG */
	
	return slim_true;
}

void
HTTPStream_SetTunnelingCallback(THTTPStreamClass *in_class,
								slim_int (*in_tunneling_callback)(iTHTTPStream *iself, slim_char *in_buf, slim_int in_len, slim_opaque in_aux),
								slim_opaque in_tunneling_aux)
{
	SLIM_ENTER(HTTPStream_SetTunnelingCallback);

	in_class->fTunnelingCallback = in_tunneling_callback;
	in_class->fTunnelingAux = in_tunneling_aux;
}

SLIM_API slim_int
HTTPStream_SetCookie(THTTPStreamClass *in_class, TURLString in_url, slim_char *in_cookie, slim_int in_cookie_len)
{
	return THTTPCookies_SetCookie(&in_class->fCookie, in_url, in_cookie, in_cookie_len);
}

SLIM_API TString
HTTPStream_MakeCookiesString(THTTPStreamClass *in_class, TURLString in_url, slim_bool in_secure)
{
	slim_int len;
	TString cookie;

	SLIM_ASSERT(in_url != slim_nil);
	if (in_url == slim_nil)
		return slim_nil;
	if (!TURLString_IsHTTP(in_url) && !TURLString_IsHTTPS(in_url))
		return slim_nil;

	cookie = THTTPCookies_MakeCookiesString(
				&in_class->fCookie, TURLString_Lock(in_url), TURLString_Length(in_url), in_secure, &len, slim_false);
	TURLString_Unlock(in_url);

	return cookie;
}

void
HTTPStream_SetMakeCredProc(THTTPStreamClass *in_class, slim_int in_type, THTTPAuthMakeCredProc in_proc)

{
	SLIM_ENTER(HTTPStream_SetMakeCredProc);

	THTTPAuthCache_SetMakeCredProc(&in_class->fAuthCache, in_type, in_proc);
}

slim_bool
HTTPStream_FindAuthInfo(THTTPStreamClass *in_class, slim_int in_target, TURLString in_url, 
						TFixedString in_proxy_host, slim_int in_proxy_port, slim_split_ss *in_realm_ss, 
						THTTPAuthInfo *out_info)
{
	slim_pix pix;

	SLIM_ENTER(HTTPStream_FindAuthInfo);

	pix = HTTPStream_FindAuthInfoPix(in_class, in_target, in_url, in_proxy_host, in_proxy_port, in_realm_ss, slim_nil);
	if (pix) {
		THTTPAuthCache_GetInfo(&in_class->fAuthCache, pix, out_info);
		return slim_true;
	} else {
		return slim_false;
	}
}

/* out_info is already initialized */
SLIM_API slim_bool
HTTPStream_MakeAuthInfo(THTTPStreamClass *in_class, slim_int in_target, TURLString in_url,
						TFixedString in_proxy_host, slim_int in_proxy_port, slim_split_ss *in_realm_ss,
						THTTPAuthInfo *out_info)
{
	slim_pix pix;

	SLIM_ENTER(HTTPStream_MakeAuthInfo);

	SLIM_ASSERT(out_info);

	pix = HTTPStream_FindAuthInfoPix(in_class, in_target, in_url, in_proxy_host, in_proxy_port, in_realm_ss, slim_nil);
	if (pix)
		return THTTPAuthCache_MakeInfo(&in_class->fAuthCache, pix, out_info);
	else
		return slim_false;
}

slim_int
HTTPStream_InvalidateAuthInfo(THTTPStreamClass *in_class, TURLString in_url)
{
	TFixedString host;
	slim_int port;
	TString path;
	slim_pix pix;
	THTTPAuthCache *auth;

	if (!HTTPStream_MakeHostPortPath(in_class, in_url, &host, &port, &path)) {
		return SLIM_E_NOMEM;
	}

	auth = &in_class->fAuthCache;

	pix = THTTPAuthCache_FindByPath(auth, host, port, path, slim_nil);
	if (pix != slim_pix_nil) {
		THTTPAuthCache_InvalidateInfo(auth, pix);
	}

	TString_Delete(path);
	TFixedString_Delete(host);

	return SLIM_E_OK;
}

SLIM_API void
HTTPStream_CloseAllKeepAlive(THTTPStreamClass *in_class)
{
	SLIM_ENTER(HTTPStream_CloseAllKeepAlive);
	THTTPStreamPool_CloseAllKeepAlive(&in_class->fStreamPool);
}

SLIM_API slim_bool
HTTPStream_SetUserPassX(THTTPStreamClass *in_class, slim_int in_type, slim_int in_target,
					   slim_split_ss *in_challenge_ss, slim_split_ss *in_realm_ss,
					   TString in_user, TString in_pass, TURLString in_url, 
					   TFixedString in_host, slim_int in_port,
					   slim_bool in_keep_user, slim_bool in_keep_pass)
{
	TString realm = slim_nil;
	TString challenge = slim_nil;
	slim_bool result = slim_false;

	SLIM_ENTER(HTTPStream_SetUserPass);

	SLIM_ASSERT(in_realm_ss);
	SLIM_ASSERT(in_realm_ss->s);
	SLIM_ASSERT(in_realm_ss->len >= 0);
	SLIM_ASSERT(in_challenge_ss);
	SLIM_ASSERT(in_challenge_ss->s);
	SLIM_ASSERT(in_challenge_ss->len >= 0);

	realm = String_NewSS(in_realm_ss->s, in_realm_ss->len);
	if (!realm)
		goto end;

	if (in_type != SLIM_HTTP_AUTH_TYPE_BASIC) {
		challenge = String_NewSS(in_challenge_ss->s, in_challenge_ss->len);
		if (!challenge)
			goto end;
	}

	if (in_target == SLIM_HTTP_AUTH_TARGET_PAGE) {
		result = HTTPStream_SetPageUserPass(
					in_class, in_type, challenge, realm, in_user, in_pass,
					in_url, in_keep_user, in_keep_pass);
	} else {
		result = HTTPStream_SetProxyUserPassX(
					in_class, in_type, challenge, realm, in_user, in_pass,
					in_host, in_port, in_keep_user, in_keep_pass);
	}

end:
	if (realm)
		TString_Delete(realm);
	if (challenge)
		TString_Delete(challenge);

	return result;
}

slim_int
HTTPStream_SetUserPassByInfo(THTTPStreamClass *in_class, slim_int in_target, TURLString in_url, 
							 slim_int in_type, THTTPAuthInfo *in_info)
{
	slim_int result;
	TFixedString host;
	slim_int port;
	TString path;
	slim_pix pix;

	if (in_target == SLIM_HTTP_AUTH_TARGET_PAGE) {
		if (!HTTPStream_MakeHostPortPath(in_class, in_url, &host, &port, &path))
			return SLIM_E_NOMEM;
	} else {
		if (!HTTPStream_MakeHostPortPath(in_class, in_url, &host, &port, slim_nil))
			return SLIM_E_NOMEM;
		path = slim_nil;
	}

	pix = THTTPAuthCache_SetUserPass(
			&in_class->fAuthCache, in_target, in_type, host, port, in_info->fUser, in_info->fPass, path, in_info->fRealm, in_info->fChallenge);
	if (pix == slim_pix_nil)
		result = SLIM_E_NOMEM;
	else if (in_info->fNextNonce != slim_nil)
		result = THTTPAuthCache_SetNextNonce(&in_class->fAuthCache, pix, in_info->fNextNonce, in_info->fNC);
	else
		result = SLIM_E_OK;

	if (host != slim_nil)
		TFixedString_Delete(host);
	if (path != slim_nil)
		TString_Delete(path);

	return result;
}

#ifdef SLIM_CONFIG_HTTP_STREAM_DEBUG
SLIM_API void
HTTPStream_SetDebugProc(THTTPStreamClass *in_class,
						void (*in_printf_proc)(char *in_format, ...),
						void (*in_notify_proc)(iTHTTPStream *stream))
{
	in_class->fPrintfProc = in_printf_proc;
	in_class->fNotifyProc = in_notify_proc;
}
#endif /* SLIM_CONFIG_HTTP_STREAM_DEBUG */

SLIM_API void
HTTPStream_Finalize(THTTPStreamClass *in_class)
{
	TListVisit visit;
	TDNSCache *cache;
	TDNSCacheEntry *entry;

	SLIM_ENTER(HTTPStream_Finalize);
	cache = &in_class->fDNSCache;
	TFixedString_ReplaceFS(&in_class->fProxyHost, slim_nil);
	TString_ReplaceTS(&in_class->fNoProxyHosts, slim_nil);
	TFixedString_ReplaceFS(&in_class->fUserAgent, slim_nil);
	TString_ReplaceTS(&in_class->fDefaultHeaders, slim_nil);
	TString_ReplaceTS(&in_class->fDefaultConnectHeaders, slim_nil);
	if (TSpecList_BeginVisit(cache, slim_pix_nil, &visit)) {
		entry = TSpecList_VisitFirst(cache, &visit);
		while (entry) {
			TFixedString_ReplaceFS(&entry->name, slim_nil);
			entry = TSpecList_VisitNext(cache, &visit);
		}
		TSpecList_EndVisit(cache, &visit);
	}
	TSpecList_MakeEmpty(cache);
	TSpecList_Finalize(cache);
	TObjectList_Finalize(&in_class->fList);
	THTTPStreamPool_Finalize(&in_class->fStreamPool);
	THTTPCookies_Finalize(&in_class->fCookie);
	TDomainNameDB_Finalize(&in_class->fDomainNameDB);
	THTTPAuthCache_Finalize(&in_class->fAuthCache);
	TDNS_Finalize(&in_class->fDNS);
}

/*
  SetProxy (ProxyHost, ProxyPort, NoProxyHosts)
  	if in_proxy_host == slim_nil, do not change fProxyHost and fProxyPort
  	if in_no_proxy_hosts == slim_nil, do not change fNoProxyHosts
	this call does not close streams which are connected with former proxy host and port
*/
SLIM_API slim_bool
HTTPStream_SetProxy(THTTPStreamClass *in_class, TFixedString in_proxy_host,
					slim_int in_proxy_http_port, slim_int in_proxy_https_port, TString in_no_proxy_hosts)
{
	SLIM_ENTER(HTTPStream_SetProxy);
	if ((in_proxy_http_port <= 0) || (in_proxy_https_port <= 0))
		return slim_false;
	if (in_proxy_host) {
		if (!TFixedString_ReplaceFS(&in_class->fProxyHost, in_proxy_host))
			return slim_false;
		in_class->fProxyHTTPPort = in_proxy_http_port;
		in_class->fProxyHTTPSPort = in_proxy_https_port;
	}
	if (in_no_proxy_hosts)
		if (!TString_ReplaceTS(&in_class->fNoProxyHosts, in_no_proxy_hosts))
			return slim_false;
	HTTPStream_SetProxyResolved(in_class, slim_false);
	return slim_true;
}

/* MakeProxy (if slim_nil, do not set value) */
SLIM_API void
HTTPStream_MakeProxy(THTTPStreamClass *in_class, TFixedString *out_proxy_host,
					 slim_int *out_proxy_http_port, slim_int *out_proxy_https_port,	TString *out_no_proxy_hosts)
{
	SLIM_ENTER(HTTPStream_MakeProxy);
	SLIM_FROM_PUSH(SLIM_HTTP_FROM_STREAM);
	if (out_proxy_host) {
		*out_proxy_host = FixedString_NewFS(in_class->fProxyHost);
		*out_proxy_http_port = in_class->fProxyHTTPPort;
		*out_proxy_https_port = in_class->fProxyHTTPSPort;
	}
	if (out_no_proxy_hosts)
		*out_no_proxy_hosts = String_NewTS(in_class->fNoProxyHosts);
	SLIM_FROM_POP();
}

slim_int
HTTPStream_MakeProxyURL(THTTPStreamClass *in_class, slim_bool in_secure, TURLString *out_url)
{
	slim_bool ok;
	slim_int port, len;
	TString str;
	TStringFormatCookie cookie;
	slim_char *s;

	if (in_class->fProxyHost == slim_nil)
		return SLIM_E_NOTFOUND;

	port = (in_secure ? in_class->fProxyHTTPSPort : in_class->fProxyHTTPPort);

	SLIM_FROM_PUSH(SLIM_HTTP_FROM_STREAM);
	str = String_NewSS(slim_nil, 0);
	SLIM_FROM_POP();
	if (str == slim_nil)
		return SLIM_E_NOMEM;

	TString_ContinueFormat(str, &cookie, 0);
	ok = TString_FormatSS(str, &cookie, SLIM_T("http://"), 7);
	ok = ok && TString_FormatFS(str, &cookie, in_class->fProxyHost);
	ok = ok && TString_FormatChar(str, &cookie, SLIM_C(':'));
	ok = ok && TString_FormatInt(str, &cookie, port);
	len = TString_EndFormat(str, &cookie);

	if (!ok) {
		TString_Delete(str);
		*out_url = slim_nil;
		return SLIM_E_NOMEM;
	}
	s = TString_Lock(str);
	*out_url = URLString_NewSS(s, len);
	TString_Unlock(str);
	if (*out_url == slim_nil) {
		TString_Delete(str);
		return SLIM_E_NOMEM;
	}
	TString_Delete(str);
	return SLIM_E_OK;
}

SLIM_API slim_bool
HTTPStream_SetUserAgent(THTTPStreamClass *in_class, TFixedString in_user_agent)
{
	SLIM_ENTER(HTTPStream_SetUserAgent);
	return TFixedString_ReplaceFS(&in_class->fUserAgent, in_user_agent);
}

SLIM_API slim_bool
HTTPStream_SetDefaultHeaders(THTTPStreamClass *in_class, TString in_default_headers)
{
	SLIM_ENTER(HTTPStream_SetDefaultHeaders);
	return TString_ReplaceTS(&in_class->fDefaultHeaders, in_default_headers);
}

SLIM_API slim_bool
HTTPStream_SetDefaultConnectHeaders(THTTPStreamClass *in_class, TString in_default_headers)
{
	SLIM_ENTER(HTTPStream_SetDefaultConnectHeaders);
	return TString_ReplaceTS(&in_class->fDefaultConnectHeaders, in_default_headers);
}

void
HTTPStream_SetHeaderRestrictions(THTTPStreamClass *in_class, 
								 THTTPHdrRestriction *in_req, THTTPHdrRestriction *in_rsp)
{
	if (in_req)
		THTTPHdrRestriction_Copy(&in_class->fReqHdrRestriction, in_req);
	if (in_rsp)
		THTTPHdrRestriction_Copy(&in_class->fRspHdrRestriction, in_rsp);
}

SLIM_API void
HTTPStream_SetCookieMode(THTTPStreamClass *in_class, slim_int in_cookie_mode,
						 slim_bool (*in_cookie_callback)(THTTPCookies *in_cookies, TURLString in_url, slim_char *in_cookie_str, slim_int in_cookie_len, slim_opaque in_aux),
						 slim_opaque in_cookie_aux)
{
	SLIM_ENTER(HTTPStream_SetCookieMode);
	in_class->fCookie.fCookieMode = in_cookie_mode;
	in_class->fCookie.fCookieCallback = in_cookie_callback;
	in_class->fCookie.fCookieAux = in_cookie_aux;
}

SLIM_API void
HTTPStream_SetMaxTotalCookiesLen(THTTPStreamClass *in_class, slim_int in_max_len)
{
	THTTPCookies_SetMaxTotalCookiesLen(&in_class->fCookie, in_max_len);
}

SLIM_API void
HTTPStream_ClearDNSCache(THTTPStreamClass *in_class)
{
	slim_pix last;
	TDNSCache *cache;
	TDNSCacheEntry entry;
	SLIM_ENTER(HTTPStream_ClearDNSCache);
	cache = &in_class->fDNSCache;
	while (TSpecList_Length(cache) > 0) {
		last = TSpecList_Last(cache);
		TSpecList_GetItem(cache, last, &entry);
		TFixedString_ReplaceFS(&entry.name, slim_nil);
		TSpecList_Remove(cache, last);
	}
}

SLIM_API void
HTTPStream_ClearAuthCache(THTTPStreamClass *in_class)
{
	THTTPAuthCache_MakeEmpty(&in_class->fAuthCache);
}

SLIM_API void
HTTPStream_SetNotifyStateProc(THTTPStreamClass *in_class, THTTPStreamNotifyStateProc in_proc, slim_opaque in_aux)
{
	in_class->fNotifyStateProc = in_proc;
	in_class->fNotifyStateAux = in_aux;
}

SLIM_API void
HTTPStream_SetDNSPort(THTTPStreamClass *in_class, slim_int in_port)
{
	TDNS_SetDNSPort(&in_class->fDNS, in_port);
}

SLIM_API void
HTTPStream_SetDNSServer(THTTPStreamClass *in_class, slim_ip_addr *in_prim_svr, slim_ip_addr *in_sec_svr)
{
	TDNS_SetServer(&in_class->fDNS, in_prim_svr, in_sec_svr);
}

SLIM_API slim_int
HTTPStream_KeepAliveTimeout(THTTPStreamClass *in_class)
{
	return THTTPStreamPool_KeepAliveTimeout(&in_class->fStreamPool);
}

SLIM_API THTTPStream
HTTPStream_New(THTTPStreamClass *in_class)
{
	THTTPStream obj;
	iTHTTPStream *iobj;
	slim_pix pix;

	SLIM_ENTER(HTTPStream_New);

	SLIM_FROM_PUSH(SLIM_HTTP_FROM_STREAM);
	obj = HTTPStream_New0();
	SLIM_FROM_POP();
	if (obj == slim_nil)
		return slim_nil;
	pix = TObjectList_Append(&in_class->fList, obj);
	if (pix == slim_pix_nil) {
		THTTPStream_Delete0(obj);
		return slim_nil;
	}
	iobj = THTTPStream_Locate(obj);
	iobj->fClass = in_class;
	iobj->fPix = pix;
	iobj->fMaxReqMsgHeader = in_class->fMaxReqMsgHeader;
	iobj->fNotifyStateProc = in_class->fNotifyStateProc;
	iobj->fNotifyStateAux = in_class->fNotifyStateAux;
	THTTPStream_Unlocate(obj);
	THTTPStream_Tidy(obj, slim_true);
	return obj;
}

SLIM_API void
THTTPStream_Delete(THTTPStream self)
{
	iTHTTPStream *iself;
	SLIM_ENTER(THTTPStream_Delete);
	THTTPStream_Close(self);
	iself = THTTPStream_Lock(self);
	if (iself->fNotifyStateProc != slim_nil)
		(*iself->fNotifyStateProc)(self, iself->fURL, SLIM_HTTP_STREAM_ST_DELETE, iself->fNotifyStateAux);
	THTTPStream_Unlock(self);
	THTTPStream_Tidy(self, slim_false);
	iself = THTTPStream_Lock(self);
	TObjectList_Remove(&iself->fClass->fList, iself->fPix);
	THTTPStream_Unlock(self);
	THTTPStream_Delete0(self);
}

static void
slim_htstrm_remove_header_x(TString in_header, slim_int *inout_header_len, slim_char *in_str, slim_int in_len, slim_int in_id)
{
	slim_char *start;
	slim_split_ss ss[3];
	slim_bool found = slim_false;
	slim_int pos, len;

	SLIM_INT_UNINITIALIZE(pos);
	SLIM_INT_UNINITIALIZE(len);

	start = TString_Locate(in_header);
	SLIM_ASSERT(*inout_header_len > 0);
	SLIM_SPLIT_SS_SET(ss[0], start , *inout_header_len);
	if (in_str != slim_nil && in_len > 0) {
		found = slim_inet_split_header_ss(&ss[0], in_str, in_len);
	} else if (in_id >= 0) {
		found = slim_inet_split_header_id(&ss[0], in_id);
	}
	if (!found) {
		TString_Unlocate(in_header);
		return;
	}
	pos = ss[2].s - start;
	len = ss[0].s - ss[2].s;
	TString_Unlocate(in_header);
	TString_SpliceX(in_header, pos, len, inout_header_len);
}

#define slim_htstrm_remove_header_ss(header, header_len, str, str_len)\
	(slim_htstrm_remove_header_x((header), (header_len), (str), (str_len), (-1)))
#define slim_htstrm_remove_header_id(header, header_len, id)\
	(slim_htstrm_remove_header_x((header), (header_len), (slim_nil), (-1), (id)))

/*
  API: add header line string Sub-String
		slim_true:	succeed or not allowed to use this header
		slim_false:	fail(= SLIM_E_NOMEM)
*/
SLIM_API slim_bool
THTTPStream_AddHeaderLineSS(THTTPStream self, slim_char *in_str, slim_int in_len)
{
	iTHTTPStream *iself;
	slim_bool result;
	TStringFormatCookie cookie;
	TString token = slim_nil;
	slim_split_ss token_ss[2];
	slim_int key_len;
	slim_char *key;

	SLIM_ENTER(THTTPStream_AddHeaderLineSS);

	if(in_str == slim_nil && in_len > 0) {
		return slim_true;
	}

	/* check header */
	SLIM_SPLIT_SS_SET(token_ss[0], in_str, in_len);
	if (slim_splbefore_str(token_ss, SLIM_T(": "))) {
		token = String_NewSS(token_ss[1].s, token_ss[1].len + 1);
		if (token == slim_nil) 
			return slim_false;

		key = TString_Lock(token);
		key_len = slim_strlen(key);
		/* skip ':' + ' ' */
		SLIM_SS_FORWARD(token_ss[0].s, token_ss[0].len, 2);
	} else {
		key = slim_nil;
		key_len = 0;
		token_ss[0].s = in_str;
		token_ss[0].len = in_len;
	}

	iself = THTTPStream_Lock(self);
	result = slim_false;

	if (iself->fRequest) {
		if (key_len > 0) {
			/* if there is same header, remove it */
			slim_htstrm_remove_header_ss(iself->fRequest, &iself->fRequestLen, key, key_len);
		}

		/* add header */
		TString_ContinueFormat(iself->fRequest, &cookie, iself->fRequestLen);
		result = TString_AddHeaderLineSSCookie(iself->fRequest, &cookie, 
					key, key_len, token_ss[0].s, token_ss[0].len, &iself->fClass->fReqHdrRestriction);
		iself->fRequestLen = TString_EndFormat(iself->fRequest, &cookie);
	}

	if(token != slim_nil) {
		TString_Unlock(token);
		TString_Delete(token);
	}

	THTTPStream_Unlock(self);
	return result;
}

/*
  API: add header string Sub-String
		slim_true:	succeed or not allowed to use this header
		slim_false:	fail(= SLIM_E_NOMEM)
*/
SLIM_API slim_bool
THTTPStream_AddHeaderSS(THTTPStream self, slim_int in_type, slim_char *in_str, slim_int in_len)
{
	iTHTTPStream *iself;
	slim_bool result;
	TStringFormatCookie cookie;

	SLIM_ENTER(THTTPStream_AddHeaderSS);
	SLIM_ASSERT(0 <= in_type);
	SLIM_ASSERT(in_type < SLIM_TOKEN_HPHDR_ENUMS);

	iself = THTTPStream_Lock(self);
	result = slim_false;

	if (iself->fRequest) {
		/* if there is same header, remove it */
		slim_htstrm_remove_header_id(iself->fRequest, &iself->fRequestLen, in_type);

		/* append new header */
		TString_ContinueFormat(iself->fRequest, &cookie, iself->fRequestLen);
		result = TString_AddHeaderSSCookie(iself->fRequest, &cookie, in_type, in_str, in_len, &iself->fClass->fReqHdrRestriction);
		iself->fRequestLen = TString_EndFormat(iself->fRequest, &cookie);
	}
	THTTPStream_Unlock(self);
	return result;
}

/*
  API: add header string TString
		slim_true:	succeed or not allowed to use this header
		slim_false:	fail(= SLIM_E_NOMEM)
*/
SLIM_API slim_bool
THTTPStream_AddHeaderTS(THTTPStream self, slim_int in_type, TString in_str)
{
	slim_bool result;
	slim_char* str;

	SLIM_ENTER(THTTPStream_AddHeaderTS);
	/* if slim_nil, do nothing */
	if (in_str == slim_nil)
		return slim_true;

	str = TString_Lock(in_str);
	result = THTTPStream_AddHeaderSS(self, in_type, str, slim_strlen(str));
	TString_Unlock(in_str);
	return result;
}

/*
  API: retrieve header sub string
		slim_true:	found sub string
		slim_false:	not found sub string or not allowed to use this header
*/
SLIM_API slim_bool
THTTPStream_GetHeaderSSWithOffset(THTTPStream self, slim_int in_type, slim_int in_ofs, slim_int *out_ofs, slim_int *out_len)
{
	iTHTTPStream *iself;
	slim_bool result;
	slim_split_ss ss[3];
	slim_char *header_buf;

	SLIM_ENTER(THTTPStream_GetHeaderSSWithOffset);
	SLIM_ASSERT(0 <= in_type);
	SLIM_ASSERT(in_type < SLIM_TOKEN_HPHDR_ENUMS);
	SLIM_ASSERT(out_ofs);
	SLIM_ASSERT(out_len);

	iself = THTTPStream_Locate(self);
	SLIM_ASSERT(iTHTTPStream_IsHeaderReceived(iself));

	result = THTTPHdrRestriction_IsAllowed(&iself->fClass->fRspHdrRestriction, in_type);

	if (result) {
		/* allowed */
		if (iself->fHeaderBufLen > in_ofs) {
			header_buf = slim_vhandle_locate(iself->fHeader);
			SLIM_SPLIT_SS_SET(ss[0], header_buf + in_ofs, iself->fHeaderBufLen - in_ofs);
			result = slim_inet_split_header_id(ss, in_type);
			if(result){
				*out_ofs = ss[1].s - header_buf;
				*out_len = ss[1].len;
			}
			slim_vhandle_unlocate(iself->fHeader);
		}
	}

	THTTPStream_Unlocate(self);
	return result;
}

static slim_bool
HTTPHeader_Find(TString in_header, slim_char *in_str)
{
	slim_split_ss ss[2];
	slim_bool found = slim_false;
	slim_char *str;

	str = TString_Locate(in_header);
	SLIM_SPLIT_SS_SET(ss[0], str, slim_strlen(str));
	if (slim_splafter_istr(ss, in_str)) {
		found = slim_true;
	}
	TString_Unlocate(in_header);
	return found;
}

static slim_bool
HTTPStream_AddHeader_Host(TString in_header, TStringFormatCookie *in_cookie, 
						  TFixedString in_host, slim_int in_port, slim_bool in_add_port, THTTPHdrRestriction *in_restriction)
{
	if (THTTPHdrRestriction_IsAllowed(in_restriction, SLIM_TKID_HPHDR_Host_)) {
		if (!TString_FormatSS(in_header, in_cookie, SLIM_TKNAM_HPHDR_Host_, SLIM_TKLEN_HPHDR_Host_))
			return slim_false;
		if (!TString_FormatChar(in_header, in_cookie, SLIM_C(' ')))
			return slim_false;
		if (!TString_FormatFS(in_header, in_cookie, in_host))
			return slim_false;
		if (in_add_port) {
			if (!TString_FormatChar(in_header, in_cookie, SLIM_C(':')))
				return slim_false;
			if (!TString_FormatInt(in_header, in_cookie, in_port))
				return slim_false;
		}
		if (!TString_FormatCS(in_header, in_cookie, SLIM_HTTP_STREAM_TEXT_CRLF))
			return slim_false;
	}
	return slim_true;	
}

static slim_int
iTHTTPStream_CreateCONNECTRequest(iTHTTPStream *iself, slim_int in_version, TURLString in_url, TFixedString in_ua)
{
	slim_pix auth_info_pix;
	slim_pix auth_node_pix;
	THTTPStreamClass *http_class;
	THTTPAuthCache *auth_cache;
	TString request, cred;
	TStringFormatCookie format_cookie;
	THTTPHdrRestriction *restriction;

	SLIM_FROM_PUSH(SLIM_HTTP_FROM_STREAM);
	request = String_NewSS(slim_nil, 16);
	SLIM_FROM_POP();
	if (request == slim_nil)
		return SLIM_E_NOMEM;

	iself->fSSLConnectRequest = request;

	http_class = iself->fClass;
	auth_cache = &http_class->fAuthCache;
	restriction = &http_class->fReqHdrRestriction;

	TString_ContinueFormat(request, &format_cookie, 0);
	if (!TString_FormatSS(request, &format_cookie, SLIM_TKNAM_HPSTR_CONNECT, SLIM_TKLEN_HPSTR_CONNECT))
		goto format_error;
	if (!TString_FormatChar(request, &format_cookie, SLIM_C(' ')))
		goto format_error;
	if (!TString_FormatFS(request, &format_cookie, iself->fURLHost))
		goto format_error;
	if (!TString_FormatChar(request, &format_cookie, SLIM_C(':')))
		goto format_error;
	if (!TString_FormatInt(request, &format_cookie, iself->fURLPort))
		goto format_error;
	if (!TString_FormatChar(request, &format_cookie, SLIM_C(' ')))
		goto format_error;
	if (!TString_FormatSS(request, &format_cookie,
		HTTPStringInfo_GetItemName(SLIM_HTTP_VERSION_START + in_version),
		HTTPStringInfo_GetItemNameLen(SLIM_HTTP_VERSION_START + in_version)))
		goto format_error;
	if (!TString_FormatCS(request, &format_cookie, SLIM_HTTP_STREAM_TEXT_CRLF))
		goto format_error;
	if (!HTTPStream_AddHeader_Host(request, &format_cookie, iself->fURLHost, iself->fURLPort,
								   slim_true /* port is always specified (RFC2817) */, restriction))
		goto format_error;
	if (in_ua != slim_nil && TFixedString_Length(in_ua) > 0) {
		if (!TString_FormatCS(request, &format_cookie, (slim_char*)SLIM_TKNAM_HPHDR_User_Agent_))
			goto format_error;
		if (!TString_FormatChar(request, &format_cookie, SLIM_C(' ')))
			goto format_error;
		if (!TString_FormatFS(request, &format_cookie, in_ua))
			goto format_error;
		if (!TString_FormatCS(request, &format_cookie, SLIM_HTTP_STREAM_TEXT_CRLF))
			goto format_error;
	}
	
	/*	Basic Proxy-Authentication: (optional) */
	auth_info_pix = HTTPStream_FindAuthInfoPix(
						http_class, SLIM_HTTP_AUTH_TARGET_PROXY, slim_nil, 
						iself->fConnectHost, iself->fConnectPort, slim_nil, &auth_node_pix);
	if (auth_info_pix != slim_pix_nil) {
		/* specified proxy is equal to auth proxy, try to authenticate */
		SLIM_ASSERT(auth_node_pix != slim_pix_nil);

		cred = THTTPAuthCache_MakeCred(auth_cache, auth_info_pix, auth_node_pix,
			SLIM_TKNAM_HPSTR_CONNECT, in_url, slim_nil);
		if (cred == slim_nil)
			goto format_error;

		if (!TString_AddHeaderTSCookie(request, &format_cookie, SLIM_TKID_HPHDR_Proxy_Authorization_, cred, restriction)) {
			TString_Delete(cred);
			goto format_error;
		}

		TString_Delete(cred);
		iself->fProxyAuthInfoPix = auth_info_pix;
	}

	/* default connect headers */
	if (http_class->fDefaultConnectHeaders && !TString_FormatTS(request, &format_cookie, http_class->fDefaultConnectHeaders))
		goto format_error;

	if (!TString_FormatCS(request, &format_cookie, SLIM_HTTP_STREAM_TEXT_CRLF))
		goto format_error;

	TString_EndFormat(request, &format_cookie);
	return SLIM_E_OK;

format_error:
	TString_EndFormat(request, &format_cookie);
	return SLIM_E_NOMEM;
}

SLIM_API slim_int
THTTPStream_CreateSimpleRequest(THTTPStream self, slim_int in_method, TURLString in_url, TString in_header, 
								slim_int in_version, slim_int in_cache_control, slim_bool in_pipeline, slim_int in_ssl_flag)
{
	iTHTTPStream *iself;
	THTTPStreamClass *classe;
	TStringFormatCookie fmt;
	TString request;	/* short cut for iselfl->fRequest */
	slim_char *url_str;
	slim_int err, hint_len;
	THTTPAuthCache *iauth;
	slim_pix auth_info_pix;
	slim_pix auth_node_pix;
	TString cred;
	THTTPHdrRestriction *restriction;

	SLIM_ENTER(THTTPStream_CreateSimpleRequuest);

	iself = THTTPStream_Lock(self);
	classe = iself->fClass;
	iauth = &classe->fAuthCache;
	restriction = &classe->fReqHdrRestriction;
	SLIM_ASSERT(iself->fState == SLIM_HTTP_STREAM_ST_DORMANT);
	SLIM_ASSERT(0 <= in_method);
	SLIM_ASSERT(in_method < SLIM_HTTP_METHODS);
	SLIM_ASSERT(0 <= in_version);
	SLIM_ASSERT(in_version < SLIM_HTTP_VERSIONS);
	SLIM_ASSERT(in_url);
	SLIM_ASSERT(classe->fUserAgent);
	SLIM_ASSERT(in_pipeline ? (in_version == SLIM_HTTP_VERSION_1_1) : slim_true);

	/* clear string handles */
	THTTPStream_Tidy(self, slim_false);
	iself->fMethod = in_method;

	/* CRLF and entity will be added by SendRequest or SetEntity mehtod */
	/*
		Create Request
	 	Request = 	Request-Line
					(Header CRLF)*
					CRLF
					[entity-body]

		There is no need to free allocated strings
		when fail allocating all strings, because
	 	destructor Tidy will free them if allocated
	*/

	/* 35 + Length(defaultHeader) + Length(in_header) is hint for reducing frequent realloc
	   (METHOD > 4, VERSION > 11, CRLF) + Host: + Connection: */
	hint_len = 35;
	if (in_header)
		hint_len += TString_Length(in_header);
	if (classe->fDefaultHeaders)
		hint_len += TString_Length(classe->fDefaultHeaders);
	SLIM_FROM_PUSH(SLIM_HTTP_FROM_STREAM);
	request = iself->fRequest = String_NewSS(slim_nil, hint_len);
	iself->fRequestLen = 0;
	SLIM_FROM_POP();
	if (!request) {
		THTTPStream_Unlock(self);
		return SLIM_E_NOMEM;
	}

	/* parse url and set parameters */
	if (!iTHTTPStream_SetURL(iself, in_url)) {
		THTTPStream_Unlock(self);
		return SLIM_E_NOMEM;
	}

	/* Blocked Ports
	 	under 1024 (!= 80(http), 443(https))
		2049 (nfs)
		4045 (lockd)
		6000 (X11)
	*/
	if ((iself->fURLPort != SLIM_HTTP_STREAM_DEFAULT_HTTP_PORT 
				&& iself->fURLPort != SLIM_HTTP_STREAM_DEFAULT_HTTPS_PORT 
				&& iself->fURLPort < 1024) 
			|| (iself->fURLPort == 2049) 
			|| (iself->fURLPort == 4045) 
			|| (iself->fURLPort == 6000)) {
		THTTPStream_Unlock(self);
		return SLIM_HTTP_E_TCP_OPEN;
	}

	/* check use HTTP1.1 over proxy */
	if (!HTTPStream_IsHTTP11OverProxy(iself->fClass) && iTHTTPStream_IsConnectViaProxy(iself)) {
		in_version = SLIM_HTTP_VERSION_1_0;
	}

	/* if SSL and proxy, add "CONNECT host:port HTTP/1.x CRLF and proxy authentication CRLFCRLF" before request */
	iself->fSSLFlag = in_ssl_flag;
	if (iTHTTPStream_IsSSL(iself) && iTHTTPStream_IsConnectViaProxy(iself)) {
		err = iTHTTPStream_CreateCONNECTRequest(iself, in_version, in_url, classe->fUserAgent);
		if (err != SLIM_E_OK) {
			THTTPStream_Unlock(self);
			return err;
		}
	}

	/* format request */
	TString_ContinueFormat(request, &fmt, iself->fRequestLen);
	url_str = TURLString_Lock(in_url);

	/* format request line */
	/* request line MUST be "METHOD SP Request-URI SP HTTP-Version CRLF" */
	if (!TString_FormatSS(request, &fmt,
		HTTPStringInfo_GetItemName(SLIM_HTTP_METHOD_START + in_method),
		HTTPStringInfo_GetItemNameLen(SLIM_HTTP_METHOD_START + in_method)))
		goto no_memory;
	if (!TString_FormatChar(request, &fmt, SLIM_C(' ')))
		goto no_memory;
	/* In case of connecting directly, we don't need to specify the full URL.
	   Only the filename is specified. */
	if (iTHTTPStream_IsConnectViaProxy(iself) && !iTHTTPStream_IsSSL(iself)) {
		/* specify full URL for proxy (in case SSL, proxy is just used as tunnel) */
		/* scheme */
		if (!TString_FormatSS(request, &fmt, HTTPStringInfo_GetItemName(SLIM_HTTP_SCHEME_START + iself->fScheme),
			HTTPStringInfo_GetItemNameLen(SLIM_HTTP_SCHEME_START + iself->fScheme)))
			goto no_memory;
		if (!TString_FormatSS(request, &fmt, SLIM_T("//"), 2))
			goto no_memory;
		/* userinfo is omitted */
		/* host */
		if (!TString_FormatFS(request, &fmt, iself->fURLHost))
			goto no_memory;
		/* port */
		if (iTHTTPStream_IsPortSpecified(iself)) {
			if (!TString_FormatChar(request, &fmt, SLIM_C(':')))
				goto no_memory;
			if (!TString_FormatInt(request, &fmt, iself->fURLPort))
				goto no_memory;
		}
	}
	/* specify filename */
	if (!TString_FormatSS(request, &fmt, url_str + iself->fFileOfs, iself->fFileLen))
		goto no_memory;

	if (!TString_FormatChar(request, &fmt, SLIM_C(' ')))
		goto no_memory;
	if (!TString_FormatSS(request, &fmt,
		HTTPStringInfo_GetItemName(SLIM_HTTP_VERSION_START + in_version),
		HTTPStringInfo_GetItemNameLen(SLIM_HTTP_VERSION_START + in_version)))
		goto no_memory;
	if (!TString_FormatCS(request, &fmt, SLIM_HTTP_STREAM_TEXT_CRLF))
		goto no_memory;
	iself->fVersion = (slim_short)in_version;
	iself->fState = SLIM_HTTP_STREAM_ST_REQ_CREATED;
	THTTP_STREAM_NTFY_STATE(iself);

	if (classe->fMaxRequestHeader > 0) {
		/* check request-line length */
		if (classe->fMaxRequestHeader < TStringFormatCookie_CurrentLength(&fmt)) {
			iself->fRequestLen = TString_EndFormat(request, &fmt);
			TURLString_Unlock(in_url);
			THTTPStream_Unlock(self);
			return SLIM_HTTP_E_REQ_HEADER_SIZEOVER;
		}
	}

	/* default headers */
	if (classe->fDefaultHeaders && !TString_FormatTS(request, &fmt, classe->fDefaultHeaders))
		goto no_memory;

	/*	Host: */
	if(!HTTPStream_AddHeader_Host(request, &fmt, iself->fURLHost, iself->fURLPort, 
				iTHTTPStream_IsPortSpecified(iself), restriction))
		goto no_memory;

	/*	UserAgent: */
	if (classe->fUserAgent && TFixedString_Length(classe->fUserAgent)
		&& (in_header == slim_nil || !HTTPHeader_Find(in_header, SLIM_TKNAM_HPHDR_User_Agent_)) )
		if (!TString_AddHeaderFSCookie(request, &fmt, SLIM_TKID_HPHDR_User_Agent_, classe->fUserAgent, restriction))
			goto no_memory;

	/*	Basic Authorization: (optional) */
	auth_info_pix = HTTPStream_FindAuthInfoPix(
						classe, SLIM_HTTP_AUTH_TARGET_PAGE, in_url, slim_nil, -1, slim_nil, &auth_node_pix);
	if (auth_info_pix) {
		SLIM_ASSERT(auth_node_pix);

		cred = THTTPAuthCache_MakeCred(
				iauth, auth_info_pix, auth_node_pix, 
				HTTPStringInfo_GetItemName(SLIM_HTTP_METHOD_START + in_method), in_url, slim_nil);

		if (!cred)
			goto no_memory;

		if (!TString_AddHeaderTSCookie(request, &fmt, SLIM_TKID_HPHDR_Authorization_, cred, restriction)) {
			TString_Delete(cred);
			goto no_memory;
		}

		TString_Delete(cred);
		iself->fPageAuthInfoPix = auth_info_pix;

		if (THTTPAuthCache_AuthType(iauth, auth_node_pix) == SLIM_HTTP_AUTH_TYPE_DIGEST) {
			/* if digest authentication, do not pipeline */
			iTHTTPStream_SetPipeline(iself, slim_false);
		}
	}

	/*	Basic Proxy-Authentication: (optional) */
	if (iself->fProxyAuthInfoPix) {
		auth_info_pix = iself->fProxyAuthInfoPix;
	} else {
		auth_info_pix = HTTPStream_FindAuthInfoPix(
							classe, SLIM_HTTP_AUTH_TARGET_PROXY, 
							slim_nil, iself->fConnectHost, iself->fConnectPort, slim_nil, &auth_node_pix);
	}
	if (iTHTTPStream_IsConnectViaProxy(iself) && !iTHTTPStream_IsSSL(iself) && auth_info_pix) {
		/* specified proxy is equal to auth proxy, try to authenticate */
		SLIM_ASSERT(auth_node_pix);

		cred = THTTPAuthCache_MakeCred(iauth, auth_info_pix, auth_node_pix, 
				HTTPStringInfo_GetItemName(SLIM_HTTP_METHOD_START + in_method), in_url, slim_nil);

		if (!cred)
			goto no_memory;

		if (!TString_AddHeaderTSCookie(request, &fmt, SLIM_TKID_HPHDR_Proxy_Authorization_, cred, restriction)) {
			TString_Delete(cred);
			goto no_memory;
		}

		TString_Delete(cred);
		iself->fProxyAuthInfoPix = auth_info_pix;

		if (THTTPAuthCache_AuthType(iauth, auth_node_pix) == SLIM_HTTP_AUTH_TYPE_DIGEST) {
			/* if digest authentication, do not pipeline */
			iTHTTPStream_SetPipeline(iself, slim_false);
		}
	}

	/*	Pragma: no-cache -> Cache-Contorol (1.1) (optional) */
	switch (in_cache_control) {
	case SLIM_HTTP_CACHECONTROL_NORMAL:
		break;
	case SLIM_HTTP_CACHECONTROL_REVALIDATE:
		if (iself->fVersion == SLIM_HTTP_VERSION_1_1) {
			if (!TString_AddHeaderSSCookie(request, &fmt, SLIM_TKID_HPHDR_Cache_Control_, SLIM_T("max-age=0"), 9, restriction))
				goto no_memory;
		} else {
			if (!TString_AddHeaderSSCookie(request, &fmt, SLIM_TKID_HPHDR_Pragma_, SLIM_TKNAM_HPSTR_no_cache, SLIM_TKLEN_HPSTR_no_cache, restriction))
				goto no_memory;
		}
		break;
	case SLIM_HTTP_CACHECONTROL_NOCACHE:
		if (!TString_AddHeaderSSCookie(request, &fmt, SLIM_TKID_HPHDR_Pragma_, SLIM_TKNAM_HPSTR_no_cache, SLIM_TKLEN_HPSTR_no_cache, restriction))
			goto no_memory;
		if (iself->fVersion == SLIM_HTTP_VERSION_1_1)
			if (!TString_AddHeaderSSCookie(request, &fmt, 
					SLIM_TKID_HPHDR_Cache_Control_, SLIM_TKNAM_HPSTR_no_cache, SLIM_TKLEN_HPSTR_no_cache, restriction))
				goto no_memory;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	/*	Keep-Alive: */
	if (iTHTTPStream_IsConnectViaProxy(iself) && !iTHTTPStream_IsSSL(iself)) {
		if (HTTPStream_IsSendProxyKeepAlive(classe))
			if (!TString_AddHeaderSSCookie(request, &fmt, SLIM_TKID_HPHDR_Proxy_Connection_,
										   SLIM_TKNAM_HPSTR_Keep_Alive, SLIM_TKLEN_HPSTR_Keep_Alive, restriction))
				goto no_memory;
	} else {
		/* if proxy and ssl, proxy provides tunneling */
		if (!TString_AddHeaderSSCookie(request, &fmt, 
				SLIM_TKID_HPHDR_Connection_, SLIM_TKNAM_HPSTR_Keep_Alive, SLIM_TKLEN_HPSTR_Keep_Alive, restriction))
			goto no_memory;
	}

#ifdef SLIM_CONFIG_USE_ZLIB
	/* Accept-Encoding: */
	if (!TString_AddHeaderSSCookie(request, &fmt, SLIM_TKID_HPHDR_Accept_Encoding_,
										   SLIM_SS("deflate, gzip"), restriction))
	goto no_memory;
#endif

	/* add specified header */
	if (in_header != slim_nil && !TString_FormatTS(request, &fmt, in_header))
		goto no_memory;

	/* pipeline flag (not SSL) */
	if (!iTHTTPStream_IsSSL(iself)) {
		/* RFC 2616 Secion 8.1.2.2 Pipelining
			Clients SHOULD NOT pipeline requests using non-idempotent methods or
			non-idempotent sequences of methods (see section 9.1.2). 			
		*/
		switch(iself->fMethod) {
		case SLIM_HTTP_METHOD_OPTIONS:
		case SLIM_HTTP_METHOD_GET:
		case SLIM_HTTP_METHOD_HEAD:
		case SLIM_HTTP_METHOD_PUT:
		case SLIM_HTTP_METHOD_DELETE:
		case SLIM_HTTP_METHOD_TRACE:
			iTHTTPStream_SetPipeline(iself, in_pipeline);
			break;
		default:
			iTHTTPStream_SetPipeline(iself, slim_false);
			break;
		}
	}

	TURLString_Unlock(in_url);
	iself->fRequestLen = TString_EndFormat(request, &fmt);

	/* Ugh!: */
	if (iself->fNotifyStateProc != slim_nil)
		(*iself->fNotifyStateProc)(self, in_url, SLIM_HTTP_STREAM_ST_NEW, iself->fNotifyStateAux);

	THTTPStream_Unlock(self);

	return SLIM_E_OK;
		
 no_memory:
	TURLString_Unlock(in_url);
	iself->fRequestLen = TString_EndFormat(request, &fmt);
	THTTPStream_Unlock(self);
	return SLIM_E_NOMEM;
}

/*
  API: create request for http stream
		SLIM_E_OK
		SLIM_E_NOMEM
		SLIM_HTTP_E_REQ_HEADER_SIZEOVER	header is too big
*/
SLIM_API slim_int
THTTPStream_CreateRequest(THTTPStream self, slim_int in_method, TURLString in_url, TString in_header,
						  TURLString in_referer, slim_int in_version, slim_int in_cache_control,
						  slim_bool in_pipeline, slim_int in_ssl_flag)
{
	slim_int err;
	slim_bool ok;
	TString cookie;
	THTTPStreamClass *http_class;
	iTHTTPStream *iself;

	err = THTTPStream_CreateSimpleRequest(
			self, in_method, in_url, in_header, 
			in_version, in_cache_control, in_pipeline, in_ssl_flag);
	if (err != SLIM_E_OK)
		return err;

	err = SLIM_E_NOMEM;

	iself = THTTPStream_Lock(self);
	http_class = iself->fClass;

	/*	Referer: */
	if (HTTPStream_IsSendReferer(http_class) && in_referer != slim_nil && TURLString_Length(in_referer) > 0) {
		ok = THTTPStream_AddHeaderSS(
				self, SLIM_TKID_HPHDR_Referer_, 
				TURLString_Lock(in_referer), TURLString_Length(in_referer));
		TURLString_Unlock(in_referer);
		if (!ok)
			goto end;
	}

	/*	Cookie: (optional) */
	if (HTTPStream_IsSendCookie(http_class)) {
		cookie = HTTPStream_MakeCookiesString(http_class, in_url, iTHTTPStream_IsSSL(iself));
		if (cookie != slim_nil) {
			ok = THTTPStream_AddHeaderTS(self, SLIM_TKID_HPHDR_Cookie_, cookie);
			TString_Delete(cookie);
			if (!ok)
				goto end;
		}
	}

	err = SLIM_E_OK;

end:
	THTTPStream_Unlock(self);
	return err;
}

/*
  API: send request for http stream
		SLIM_E_OK:				finish sending
		SLIM_E_WOULDBLOCK:		not finished yet, need retry
		SLIM_E_IOSLEEP:			not finished yet, need retry (can sleep)
		SLIM_HTTP_E_REQTIMEDOUT:time out error
		SLIM_HTTP_E_RSPTIMEDOUT:time out error (SSL Tunneling)
		other:					other error
*/
SLIM_API slim_int
THTTPStream_SendRequest(THTTPStream self, slim_int *out_sleep)
{
	slim_int state;
	iTHTTPStream *iself;
	THTTPStreamClass *classe;
	THTTPStreamPool *stream_pool;

	slim_int result = SLIM_E_OK;

	SLIM_ENTER(THTTPStream_SendRequest);
	
	iself = THTTPStream_Lock(self);
	classe = iself->fClass;
	stream_pool = &classe->fStreamPool;

 retry:
	state = iself->fState;
	if (state >= SLIM_HTTP_STREAM_ST_REQ_CREATED
		&& state <= SLIM_HTTP_STREAM_ST_REQ_SENT) {
		slim_int bytes_sent = iself->fBytesSent;
		result = iTHTTPStream_CheckTimer(iself, out_sleep);	/* timeout check */
		if (result == SLIM_E_OK) {
			if (classe->fReqStateProc)
				result = (classe->fReqStateProc)(iself, state);
			else
				result = iTHTTPStream_Request_Default(iself, state);
			if (result == SLIM_E_OK || result == SLIM_E_WOULDBLOCK || result == SLIM_E_IOSLEEP) {
				slim_int tm_result;
				tm_result = iTHTTPStream_CheckTimer(iself, out_sleep);	/* get sleepable time */
				if (tm_result != SLIM_E_OK)
					result = tm_result;
			}
		}

		if (iself->fNotifyStateProc != slim_nil && iself->fState != state)
			(*iself->fNotifyStateProc)(self, iself->fURL, iself->fState, iself->fNotifyStateAux);

		if ((iself->fState != state) && (result == SLIM_E_WOULDBLOCK) &&
			(iself->fState != SLIM_HTTP_STREAM_ST_REQ_SSL_HANDSHAKING) &&
			(iself->fState != SLIM_HTTP_STREAM_ST_REQ_SSL_HANDSHAKED)) {
			/* do not yield */
			goto retry;
		} else if ((iself->fState != state) &&
					(iself->fState == SLIM_HTTP_STREAM_ST_REQ_CONNECTING) &&
					(result == SLIM_E_OK)) {
			/* In Keep-Alive, the connection could be available without
			   waiting */
			goto retry;
		} else if ((iself->fState == SLIM_HTTP_STREAM_ST_REQ_SENDING) &&
					(iself->fProgressivePostData == slim_nil) &&
					(iself->fBytesSent > bytes_sent)) {
			/* We send as much as possible */
			goto retry;
		} else if (result == SLIM_HTTP_E_TLS_INTOLERANT) {
			if (THTTPStream_RetrySSLRequest(self)) {
				state = iself->fState;
				result = SLIM_E_WOULDBLOCK;
			} else {
				result = SLIM_HTTP_E_SSL_HANDSHAKE;
			}
		} else if (result == SLIM_E_STRPIPE) {
			THTTP_STREAM_DP(iself,("PIPELINE STALL in SendRequest, AUTOMATIC RETRY"));
			THTTPStream_RetryStalledRequest(self);
			state = iself->fState;
			result = SLIM_E_WOULDBLOCK;
		} else if (result == SLIM_HTTP_E_TCP_WRITE) {
			/* error when sending request,
			   if keep alive stream is used, and retry count is smaller than config, retry */
			if (THTTPStreamPool_IsKeepAlive(stream_pool, iself->fStreamDesc)) {
				if (iself->fRetryCount++ < SLIM_HTTP_STREAM_MAX_RETRY) {
					THTTP_STREAM_DP(iself,("com error before receive header, retry"));
					THTTPStream_RetryStalledRequest(self);
					state = iself->fState;
					result = SLIM_E_WOULDBLOCK;
				}
			}
		} else if (result == SLIM_E_OK && iself->fState != SLIM_HTTP_STREAM_ST_RSP_HEADER_WAITING) {
			result = SLIM_E_WOULDBLOCK;
		}
	}

	THTTPStream_Unlock(self);
	return result;
}

/*
  API: send request for http stream
		SLIM_E_OK:				finish sending
		SLIM_E_WOULDBLOCK:		not finished yet, need retry
		SLIM_E_IOSLEEP:			not finished yet, need retry (can sleep)
		SLIM_HTTP_E_REQTIMEDOUT:time out error
		SLIM_HTTP_E_RSPTIMEDOUT:time out error (SSL Tunneling)
		other:					other error
*/
SLIM_API slim_int
THTTPStream_SendRequestWithPostData(THTTPStream self, slim_byte *in_buf, 
									slim_int in_len, slim_int *out_len, slim_int *out_sleep)
{
	iTHTTPStream *iself;
	slim_int result;

	SLIM_ENTER(THTTPStream_SendRequestWithPostData);
	
	iself = THTTPStream_Lock(self);
	iself->fProgressivePostData = in_buf;
	iself->fProgressivePostDataLen = in_len;
	iself->fProgressivePostDataWritten = -1;
	result = THTTPStream_SendRequest(self, out_sleep);
	*out_len = iself->fProgressivePostDataWritten;
	THTTPStream_Unlock(self);
	return result;
}

/*
  API: receive response for http stream
		SLIM_E_OK:				finish receiving
		SLIM_E_WOULDBLOCK:		not finished yet, need retry
		SLIM_E_IOSLEEP:			not finished yet, need retry (can sleep)
		SLIM_HTTP_E_RSPTIMEDOUT:time out error
		other:					other error
*/
SLIM_API slim_int
THTTPStream_ReceiveResponse(THTTPStream self, slim_char* out_buf, slim_int in_len, slim_int *out_len, 
							slim_int *out_sleep)
{
	slim_int state;
	iTHTTPStream *iself;
	THTTPStreamClass *classe;
	THTTPStreamPool *stream_pool;

	slim_int result = SLIM_E_OK;

	SLIM_ENTER(THTTPStream_ReceiveResponse);
	
	*out_len = 0;
	iself = THTTPStream_Lock(self);
	classe = iself->fClass;
	stream_pool = &classe->fStreamPool;

 retry:
	state = iself->fState;
	if (state >= SLIM_HTTP_STREAM_ST_RSP_HEADER_WAITING
		&& state <= SLIM_HTTP_STREAM_ST_RSP_ENTITY_RECEIVED) {
		result = iTHTTPStream_CheckTimer(iself, out_sleep);	/* timeout check */
		if (result == SLIM_E_OK) {
			if (classe->fRspStateProc)
				result = (classe->fRspStateProc)(iself, state, out_buf, in_len, out_len);
			else
				result = iTHTTPStream_Response_Default(iself, state, out_buf, in_len, out_len);
			if (result == SLIM_E_OK || result == SLIM_E_WOULDBLOCK || result == SLIM_E_IOSLEEP) {
				slim_int tm_result;
				tm_result = iTHTTPStream_CheckTimer(iself, out_sleep);	/* get sleepable time */
				if (tm_result != SLIM_E_OK)
					result = tm_result;
			}
		}

		if (iself->fNotifyStateProc != slim_nil && iself->fState != state)
			(*iself->fNotifyStateProc)(self, iself->fURL, iself->fState, iself->fNotifyStateAux);

		if ((iself->fState != state) && (result == SLIM_E_WOULDBLOCK) &&
			((iself->fState < SLIM_HTTP_STREAM_ST_RSP_HEADER_RECEIVING) ||
			 (iself->fState == SLIM_HTTP_STREAM_ST_RSP_HEADER_RECEIVED) ||
			 (iself->fState == SLIM_HTTP_STREAM_ST_RSP_ENTITY_RECEIVED))) {
			/* do not yield, retry again */
			goto retry;
		} else if ((iself->fState != state) && (result == SLIM_E_WOULDBLOCK) &&
					(iself->fState == SLIM_HTTP_STREAM_ST_RSP_HEADER_RECEIVING)) {
			/* TContentSpec_SetChannelState won't be called from
			   iTHTTPChannel_Progress */
			THTTP_STREAM_DP(iself, ("retry with HEADER_WAITING"));
			goto retry;
		} else if (iself->fState <= SLIM_HTTP_STREAM_ST_RSP_HEADER_RECEIVED) {
			if (result == SLIM_E_STRPIPE) {
				THTTP_STREAM_DP(iself,("PIPELINE STALL when receiving header, AUTOMATIC RETRY"));
				THTTPStream_RetryStalledRequest(self);
				state = iself->fState;
				result = SLIM_E_WOULDBLOCK;
			} else if (result == SLIM_HTTP_E_TCP_READ) {
				/* error when receiving header,
				   if keep alive stream is used, and retry count is smaller than config, retry */
				if (THTTPStreamPool_IsKeepAlive(stream_pool, iself->fStreamDesc)) {
					if (iself->fRetryCount++ < SLIM_HTTP_STREAM_MAX_RETRY) {
						THTTP_STREAM_DP(iself,("retry"));
						THTTPStream_RetryStalledRequest(self);
						state = iself->fState;
						result = SLIM_E_WOULDBLOCK;
					}
				}
			}
		}

		if (result == SLIM_E_STRPIPE) {
			if(iself->fState == SLIM_HTTP_STREAM_ST_RSP_ENTITY_RECEIVING){
				THTTP_STREAM_DP(iself,("PIPELINE STALL when receiving header, AUTOMATIC RETRY"));
				THTTPStream_RetryStalledRequest(self);
				result = SLIM_E_WOULDBLOCK;
			}
			else {
				THTTP_STREAM_DP(iself,("PIPELINE STALL when receiving response, treat as com error"));
				result = SLIM_E_GENERIC;
			}
		}
	}

	THTTP_STREAM_DP(iself, ("HTTP Stream: BytesRecv = %d, ResponseLen = %d", iself->fBytesRecv, iself->fResponseLen));
	THTTPStream_Unlock(self);
	return result;
}

SLIM_API void
THTTPStream_Close(THTTPStream self)
{
	iTHTTPStream *iself;

	SLIM_ENTER(THTTPStream_Close);
	iself = THTTPStream_Lock(self);
	if (iself->fStreamDesc >= 0) {
		if (iself->fState != SLIM_HTTP_STREAM_ST_OBSOLETE) {
			/* in this case, there is a possibility that "garbages" are left in the TCPStrem buffer */
			/* for safety, the TCPStream is actually closed */
			THTTPStreamPool_SetKeepAlive(&iself->fClass->fStreamPool, iself->fStreamDesc, slim_false, 0, 0);
		}
		THTTPStreamPool_Close(&iself->fClass->fStreamPool, iself->fStreamDesc);
	}
	iself->fState = SLIM_HTTP_STREAM_ST_OBSOLETE;
	THTTP_STREAM_NTFY_STATE(iself);
	iself->fStreamDesc = -1;
	THTTPStream_Unlock(self);
}

SLIM_API slim_int
THTTPStream_GetScheme(THTTPStream self)
{
	iTHTTPStream *iself;
	slim_int scheme;

	SLIM_ENTER(THTTPStream_GetScheme);
	iself = THTTPStream_Locate(self);
	scheme = iself->fScheme;
	THTTPStream_Unlocate(self);
	return scheme;
}

SLIM_API slim_int
THTTPStream_GetState(THTTPStream self)
{
	iTHTTPStream *iself;
	slim_int state;

	SLIM_ENTER(THTTPStream_GetState);
	iself = THTTPStream_Locate(self);
	state = iself->fState;
	THTTPStream_Unlocate(self);
	return state;
}

void
THTTPStream_GetRequestSent(THTTPStream self, slim_int *out_total, slim_int *out_sent)
{
	iTHTTPStream *iself;

	SLIM_ENTER(THTTPStream_GetRequestSent);
	iself = THTTPStream_Locate(self);
	*out_total = iself->fRequestLen;
	if (iself->fPostDataLen > 0)
		*out_total += iself->fPostDataLen;
	*out_sent = iself->fBytesSent;
	THTTPStream_Unlocate(self);
}

void
THTTPStream_GetResponseRecv(THTTPStream self, slim_int *out_total, slim_int *out_recv)
{
	iTHTTPStream *iself;

	SLIM_ENTER(THTTPStream_GetResponseRecv);

	SLIM_ASSERT(out_total != slim_nil);
	SLIM_ASSERT(out_recv != slim_nil);

	iself = THTTPStream_Locate(self);
	*out_total = iself->fResponseLen;
	*out_recv = iself->fBytesRecv;
	THTTPStream_Unlocate(self);
}

SLIM_API slim_bool
THTTPStream_IsHeaderReceived(THTTPStream self)
{
	iTHTTPStream *iself;
	slim_bool result;

	SLIM_ENTER(THTTPStream_IsHeaderReceived);
	iself = THTTPStream_Locate(self);
	result = iTHTTPStream_IsHeaderReceived(iself);
	THTTPStream_Unlocate(self);
	return result;
}

SLIM_API slim_int
THTTPStream_GetStatusCode(THTTPStream self)
{
	iTHTTPStream *iself;
	slim_int result = -1;

	SLIM_ENTER(THTTPStream_GetStatusCode);
	iself = THTTPStream_Locate(self);
	if (iTHTTPStream_IsHeaderReceived(iself))
		result = iself->fStatusCode;
	THTTPStream_Unlocate(self);
	return result;
}

SLIM_API slim_int
THTTPStream_GetResponseHeaderLength(THTTPStream self)
{
	iTHTTPStream *iself;
	slim_int result;

	SLIM_ENTER(THTTPStream_GetResponseHeaderLength);
	iself = THTTPStream_Locate(self);
	result = iself->fHeaderBufLen;
	THTTPStream_Unlocate(self);
	return result;
}

SLIM_API slim_vhandle
THTTPStream_GetResponseHeader(THTTPStream self)
{
	iTHTTPStream *iself;
	slim_vhandle handle = slim_nil;

	SLIM_ENTER(THTTPStream_GetResponseHeader);
	iself = THTTPStream_Locate(self);
	if (iTHTTPStream_IsHeaderReceived(iself))
		handle = iself->fHeader;
	THTTPStream_Unlocate(self);
	return handle;
}

SLIM_API slim_int
THTTPStream_GetContentLength(THTTPStream self)
{
	slim_int len;
	iTHTTPStream *iself;

	SLIM_ENTER(THTTPStream_GetContentLength);
	iself = THTTPStream_Locate(self);
	len = iself->fContentLength;
	THTTPStream_Unlocate(self);
	return len;
}

SLIM_API slim_int
THTTPStream_GetEntityLength(THTTPStream self)
{
	slim_int len;
	iTHTTPStream *iself;

	SLIM_ENTER(THTTPStream_GetEntityLength);
	iself = THTTPStream_Locate(self);
	len = iself->fEntityLen;
	THTTPStream_Unlocate(self);
	return len;
}

slim_int
THTTPStream_GetFlag(THTTPStream self)
{
	slim_int flag;
	iTHTTPStream *iself;

	SLIM_ENTER(THTTPStream_GetFlag);
	iself = THTTPStream_Locate(self);
	flag = iself->fFlag;
	THTTPStream_Unlocate(self);
	return flag;
}

void
THTTPStream_SetFlag(THTTPStream self, slim_int in_flag, slim_bool in_set)
{
	iTHTTPStream *iself;

	iself = THTTPStream_Locate(self);
	if (in_set)
		iself->fFlag |= in_flag;
	else
		iself->fFlag &= ~in_flag;
	THTTPStream_Unlocate(self);
}

/*
	SLIM_E_OK
	SLIM_E_NOMEM
	SLIM_HTTP_E_REQ_BODY_SIZEOVER	body is too big
*/
SLIM_API slim_int
THTTPStream_SetPostDataSS(THTTPStream self, slim_int in_encoding, slim_char *in_data, slim_int in_len)
{
	iTHTTPStream *iself;

	slim_int result = SLIM_E_OK;

	SLIM_ENTER(THTTPStream_SetPostDataSS);

	iself = THTTPStream_Lock(self);
	if ((iself->fClass->fMaxRequestBody > 0) && (iself->fClass->fMaxRequestBody < in_len)) {
		THTTPStream_Unlock(self);
		return SLIM_HTTP_E_REQ_BODY_SIZEOVER;
	}
	
	iTHTTPStream_SetPostAsString(iself, in_encoding != SLIM_CONTENT_POST_MULTIPART);
	iTHTTPStream_SetPostAsPlainText(iself, in_encoding == SLIM_CONTENT_POST_PLAINTEXT);

	iself->fPostDataLen = in_len;
	if (in_data) {
		if (iself->fPostData)
			slim_handle_free(iself->fPostData);
		SLIM_FROM_PUSH(SLIM_HTTP_FROM_STREAM);
		iself->fPostData = slim_handle_alloc(in_len);
		SLIM_FROM_POP();

		if (iself->fPostData) {
			result = SLIM_E_OK;
			slim_memcpy(slim_handle_locate(iself->fPostData), in_data, in_len);
			slim_handle_unlocate(iself->fPostData);
		} else {
			result = SLIM_E_NOMEM;
		}
	}
	THTTPStream_Unlock(self);
	return result;
}

SLIM_API slim_int
THTTPStream_SetPostData(THTTPStream self, TPostData in_postdata)
{
	iTHTTPStream *iself;
	TPostDataCursor *cursor;
	slim_int len;
	slim_int result = SLIM_E_OK;
	slim_bool chunked;

	if (!in_postdata) {
		return SLIM_HTTP_E_CACHE_EXPIRE;
	}
	
	cursor = TPostData_Cursor(in_postdata, SLIM_POSTDATA_BUFFER_SIZE);
	if (!cursor)
		return SLIM_E_NOMEM;

	/*chunk post*/
	iself = THTTPStream_Locate(self);
	chunked = iTHTTPStream_IsPostChunked(iself);
	THTTPStream_Unlocate(self);
	if (!chunked) {
		len = TPostDataCursor_MeasureLength(cursor);
		if (len < 0) {
			TPostDataCursor_Delete(cursor);
			return SLIM_E_GENERIC;
		}
	} else {
		len = 0;
	}
	
	iself = THTTPStream_Lock(self);
	if ((iself->fClass->fMaxRequestBody > 0) && (iself->fClass->fMaxRequestBody < len)) {
		TPostDataCursor_Delete(cursor);
		THTTPStream_Unlock(self);
		return SLIM_HTTP_E_REQ_BODY_SIZEOVER;
	}
	
	if (iself->fPostOnDemand) { /* Ugh!: also check fPostData? */
		if (iself->fPostDataCursor)
			TPostDataCursor_Delete(iself->fPostDataCursor);
		TPostData_Delete(iself->fPostOnDemand);
	}

	iself->fPostOnDemand = TPostData_Duplicate(in_postdata);

	if (iself->fPostOnDemand) {
		iself->fPostDataCursor = cursor;
		iself->fPostDataLen = len;
		iTHTTPStream_SetPostAsString(iself, TPostData_Encoding(in_postdata) != SLIM_CONTENT_POST_MULTIPART);
		iTHTTPStream_SetPostAsPlainText(iself, TPostData_Encoding(in_postdata) == SLIM_CONTENT_POST_PLAINTEXT);
		result = SLIM_E_OK;
	} else {
		TPostDataCursor_Delete(cursor);
		result = SLIM_E_NOMEM;
	}

	THTTPStream_Unlock(self);
	return result;
}

SLIM_API slim_bool
THTTPStream_SSLVersion(THTTPStream self, TSSLVersion *out_version)
{
	slim_bool result;
	iTHTTPStream *iself;

	iself = THTTPStream_Lock(self);
	result = THTTPStreamPool_SSLVersion(&iself->fClass->fStreamPool, iself->fStreamDesc, out_version);
	THTTPStream_Unlock(self);

	return result;
}

SLIM_API slim_bool
THTTPStream_SSLCipherSuite(THTTPStream self, TSSLCipherSuite *out_cipher_suite)
{
	slim_bool result;
	iTHTTPStream *iself;

	iself = THTTPStream_Lock(self);
	result = THTTPStreamPool_SSLCipherSuite(&iself->fClass->fStreamPool, iself->fStreamDesc, out_cipher_suite);
	THTTPStream_Unlock(self);

	return result;
}

SLIM_API TCertList
THTTPStream_MakeCertList(THTTPStream self)
{
	iTHTTPStream *iself;
	TCertList cert_list;

	cert_list = slim_nil;

	iself = THTTPStream_Lock(self);
	cert_list = THTTPStreamPool_MakeServerCertList(&iself->fClass->fStreamPool, iself->fStreamDesc);
	THTTPStream_Unlock(self);

	return cert_list;
}

void
THTTPStream_SetTimeLimit(THTTPStream self, slim_int in_tmev, slim_int in_msec)
{
	iTHTTPStream *iself;

	SLIM_ENTER(THTTPStream_SetTimeLimit);

	if (self == slim_nil ||
		in_tmev <= SLIM_HTTP_STREAM_TMEV_NONE || in_tmev >= SLIM_HTTP_STREAM_TMEVS)
		return;

	iself = THTTPStream_Locate(self);
	iself->fTimeLimit[in_tmev] = in_msec;
	THTTPStream_Unlocate(self);
}

SLIM_API void
THTTPStream_SuspendTimer(THTTPStream self)
{
	iTHTTPStream *iself;

	SLIM_ENTER(THTTPStream_SuspendTimer);

	iself = THTTPStream_Locate(self);
	THTTPStreamPool_SuspendTimer(&iself->fClass->fStreamPool, iself->fStreamDesc);
	THTTPStream_Unlocate(self);
}

SLIM_API void
THTTPStream_ResumeTimer(THTTPStream self)
{
	iTHTTPStream *iself;

	SLIM_ENTER(THTTPStream_ResumeTimer);

	iself = THTTPStream_Locate(self);
	THTTPStreamPool_ResumeTimer(&iself->fClass->fStreamPool, iself->fStreamDesc);
	THTTPStream_Unlocate(self);
}

void
THTTPStream_SetMaxReqMsgHeader(THTTPStream self, slim_int in_size)
{
	iTHTTPStream *iself;

	SLIM_ENTER(THTTPStream_SetMaxReqMsgHeader);

	iself = THTTPStream_Locate(self);
	iself->fMaxReqMsgHeader = in_size;
	THTTPStream_Unlocate(self);
}

void
THTTPStream_SetNotifyStateProc(THTTPStream self, THTTPStreamNotifyStateProc in_proc, slim_opaque in_aux)
{
	iTHTTPStream *iself;

	iself = THTTPStream_Locate(self);
	iself->fNotifyStateProc = in_proc;
	iself->fNotifyStateAux = in_aux;
	THTTPStream_Unlocate(self);
}

/* Header Restriction */
void
THTTPHdrRestriction_Clear(THTTPHdrRestriction *iself, slim_bool in_on)
{
	SLIM_ENTER(THTTPHdrRestriction_Clear);
	slim_memset(iself->fWords, in_on ? 0xff : 0x00, SLIM_HPHDR_RESTRICT_BYTES);
}

void
THTTPHdrRestriction_Set(THTTPHdrRestriction *iself, slim_int in_type, slim_bool in_on)
{
	slim_int i, j;

	SLIM_ENTER(THTTPHdrRestriction_Set);
	SLIM_ASSERT(in_type >= 0);
	SLIM_ASSERT(in_type < SLIM_TOKEN_HPHDR_ENUMS);

	if (in_type < 0 || in_type >= SLIM_TOKEN_HPHDR_ENUMS)
		return;

	i = in_type / SLIM_HPHDR_RESTRICT_BITS_PER_WORD;
	j = in_type % SLIM_HPHDR_RESTRICT_BITS_PER_WORD;

	SLIM_ASSERT(i < SLIM_HPHDR_RESTRICT_WORDS);

	SLIM_HPHDR_RESTRICT_BIT_OP(iself->fWords[i], j, in_on);
}

/* multi application */
SLIM_API slim_bool 
HTTPStream_SetWakeUpCallback(THTTPStreamClass *in_class, HTTPStreamWakeUpCallbackProc in_proc, slim_opaque in_aux)
{
	in_class->fCallbackProc = in_proc;
	in_class->fCallbackAux = in_aux;
	return slim_true;
}

static slim_bool
HTTPStream_IsRelatedToSSL(THTTPStreamClass *in_class, TSSL in_ssl)
{
	slim_pix pix;
	THTTPStream self;
	iTHTTPStream *iself;

	pix = TObjectList_First(&in_class->fList);
	while (pix) {
		self = TObjectList_GetItem(&in_class->fList, pix);
		iself = THTTPStream_Locate(self);
		if (THTTPStreamPool_IsRelatedToSSL(&in_class->fStreamPool, iself->fStreamDesc, in_ssl)) {
			THTTPStream_Unlocate(self);
			return slim_true;
		}
		THTTPStream_Unlocate(self);
		pix = TObjectList_Next(&in_class->fList, pix);
	}
	return slim_false;
}

static slim_bool
HTTPStream_SSLServerCertConfirmCallback(TSSL in_ssl, slim_int in_verify_result, TCertList in_list, slim_opaque in_aux)
{
	THTTPStreamClass *in_class = (THTTPStreamClass *)in_aux;
	if (in_class->fSSLConfirmProc) {
		if (HTTPStream_IsRelatedToSSL(in_class, in_ssl))
			return in_class->fSSLConfirmProc(in_ssl, in_verify_result, in_list, in_class->fSSLConfirmAux);
	}
	return slim_false;
}

static slim_bool
HTTPStream_SSLClientCertSelectCallback(TSSL in_ssl, TClientCertList in_list, slim_opaque in_aux)
{
	THTTPStreamClass *in_class = (THTTPStreamClass *)in_aux;
	if (in_class->fSSLSelectProc) {
		if (HTTPStream_IsRelatedToSSL(in_class, in_ssl))
			return in_class->fSSLSelectProc(in_ssl, in_list, in_class->fSSLSelectAux);
	}
	return slim_false;
}

static void
HTTPStream_SSLDeleteCallback(TSSL in_ssl, slim_opaque in_aux)
{
	THTTPStreamClass *in_class = (THTTPStreamClass *)in_aux;
	if (in_class->fSSLDeleteProc) {
		if (HTTPStream_IsRelatedToSSL(in_class, in_ssl))
			in_class->fSSLDeleteProc(in_ssl, in_class->fSSLDeleteAux);
	}
}

static slim_bool
HTTPStream_SSLPrivateKeyEncryptCallback(TSSL in_ssl, slim_byte *in_key, slim_int in_key_len, slim_byte *in_buf, slim_int in_len, slim_opaque in_aux)
{
	THTTPStreamClass *in_class = (THTTPStreamClass *)in_aux;
	if (in_class->fSSLEncryptProc) {
		if (HTTPStream_IsRelatedToSSL(in_class, in_ssl))
			return in_class->fSSLEncryptProc(in_ssl, in_key, in_key_len, in_buf, in_len, in_class->fSSLEncryptAux);
	}
	return slim_false;
}

SLIM_API slim_bool 
HTTPStream_SetSSLServerCertConfirmProc(THTTPStreamClass *in_class, TSSLServerCertConfirmProc in_proc, slim_opaque in_aux)
{
	in_class->fSSLConfirmProc = in_proc;
	in_class->fSSLConfirmAux = in_aux;
	SSL_SetServerCertConfirmProc(HTTPStream_SSLClass(in_class), HTTPStream_SSLServerCertConfirmCallback, (slim_opaque)in_class);
	return slim_true;
}

SLIM_API slim_bool 
HTTPStream_SetSSLClientCertSelectProc(THTTPStreamClass *in_class, TSSLClientCertSelectProc in_proc, slim_opaque in_aux)
{
	in_class->fSSLSelectProc = in_proc;
	in_class->fSSLSelectAux = in_aux;
	SSL_SetClientCertSelectProc(HTTPStream_SSLClass(in_class), HTTPStream_SSLClientCertSelectCallback, (slim_opaque)in_class);
	return slim_true;
}

slim_bool 
HTTPStream_SetSSLDeleteCallback(THTTPStreamClass *in_class, TSSLDeleteCallback in_proc, slim_opaque in_aux)
{
	in_class->fSSLDeleteProc = in_proc;
	in_class->fSSLDeleteAux = in_aux;
	SSL_SetDeleteCallback(HTTPStream_SSLClass(in_class), HTTPStream_SSLDeleteCallback, (slim_opaque)in_class);
	return slim_true;
}

slim_bool 
HTTPStream_SetSSLPrivateKeyEncryptProc(THTTPStreamClass *in_class, TSSLPrivateKeyEncryptProc in_proc, slim_opaque in_aux)
{
	in_class->fSSLEncryptProc = in_proc;
	in_class->fSSLEncryptAux = in_aux;
	SSL_SetPrivateKeyEncryptProc(HTTPStream_SSLClass(in_class), HTTPStream_SSLPrivateKeyEncryptCallback, (slim_opaque)in_class);
	return slim_true;
}

SLIM_API slim_int
HTTPStream_RegisterSSLSessionDB(THTTPStreamClass *in_class, TSSLSessionDB *in_db, TSSLSessionDB *out_old)
{
	return SSL_RegisterSessionDB(HTTPStream_SSLClass(in_class), in_db, out_old);
}

SLIM_API slim_int
HTTPStream_RegisterCertStore(THTTPStreamClass *in_class, TCertStore *in_store)
{
	return SSL_RegisterCertStore(HTTPStream_SSLClass(in_class), in_store);
}

SLIM_API void 
HTTPStream_WakeUpByTCP(THTTPStreamClass *in_class, slim_int in_desc)
{
	if (in_class->fCallbackProc != slim_nil) {
		if (THTTPStreamPool_IsRelatedToTCP(&in_class->fStreamPool, in_desc)) {
			(*in_class->fCallbackProc)(in_class->fCallbackAux);
			return;
		}
	}
	SLIM_ASSERT(slim_false);
}

SLIM_API void 
HTTPStream_WakeUpByDNS(THTTPStreamClass *in_class, slim_int in_ticket_id)
{
	slim_pix pix;
	THTTPStream self;
	iTHTTPStream *iself;

	pix = TObjectList_First(&in_class->fList);
	while (pix) {
		self = TObjectList_GetItem(&in_class->fList, pix);
		iself = THTTPStream_Lock(self);
		if (iself->fDnsTicket == in_ticket_id)
			if (in_class->fCallbackProc)
				in_class->fCallbackProc(in_class->fCallbackAux);
		THTTPStream_Unlock(self);
		pix = TObjectList_Next(&in_class->fList, pix);
	}
}

SLIM_API slim_int
HTTPStream_AddCookie(THTTPStreamClass *in_class, TURLString in_url, slim_char *in_str, slim_int in_len)
{
	return THTTPCookies_SetCookieX(&in_class->fCookie, in_url, in_str, in_len);
}

SLIM_API slim_bool
THTTPStream_AddHeaderCS(THTTPStream self, slim_int in_type, slim_char *in_str)
{
	if(in_str){
		return THTTPStream_AddHeaderSS(self, in_type, in_str, slim_strlen(in_str));
	}
	else {
		return slim_false;
	}
}

#ifdef SLIM_CONFIG_HTTP_STREAM_DEBUG
SLIM_PRIVATE slim_char* SLIM_ROM cSlim_HTTPStreamStateString[SLIM_HTTP_STREAM_STS] = {
	SLIM_T("SLIM_HTTP_STREAM_ST_NEW"),
	SLIM_T("SLIM_HTTP_STREAM_ST_DORMANT"),
	SLIM_T("SLIM_HTTP_STREAM_ST_REQ_CREATED"),
	SLIM_T("SLIM_HTTP_STREAM_ST_REQ_RESOLVE"),
	SLIM_T("SLIM_HTTP_STREAM_ST_REQ_RESOLVING"),
	SLIM_T("SLIM_HTTP_STREAM_ST_REQ_OPEN"),
	SLIM_T("SLIM_HTTP_STREAM_ST_REQ_CONNECT"),
	SLIM_T("SLIM_HTTP_STREAM_ST_REQ_CONNECTING"),
	SLIM_T("SLIM_HTTP_STREAM_ST_REQ_PROXY_CONNECT"),
	SLIM_T("SLIM_HTTP_STREAM_ST_REQ_PROXY_CONNECTING"),
	SLIM_T("SLIM_HTTP_STREAM_ST_REQ_SSL_HANDSHAKING"),
	SLIM_T("SLIM_HTTP_STREAM_ST_REQ_SSL_HANDSHAKED"),
	SLIM_T("SLIM_HTTP_STREAM_ST_REQ_SENDING"),
	SLIM_T("SLIM_HTTP_STREAM_ST_REQ_SENT"),
	SLIM_T("SLIM_HTTP_STREAM_ST_RSP_HEADER_WAITING"),
	SLIM_T("SLIM_HTTP_STREAM_ST_RSP_CONTINUE"),
	SLIM_T("SLIM_HTTP_STREAM_ST_RSP_HEADER_RECEIVING"),
	SLIM_T("SLIM_HTTP_STREAM_ST_RSP_HEADER_RECEIVED"),
	SLIM_T("SLIM_HTTP_STREAM_ST_RSP_ENTITY_RECEIVING"),
	SLIM_T("SLIM_HTTP_STREAM_ST_RSP_ENTITY_RECEIVED"),
	SLIM_T("SLIM_HTTP_STREAM_ST_OBSOLETE"),
	SLIM_T("SLIM_HTTP_STREAM_ST_DELETE"),
};

void
THTTPStream_DebugDump(THTTPStream self, slim_bool in_precise)
{
	iTHTTPStream *iself;
	slim_char *s;

	SLIM_ENTER(THTTPStream_Dump);
	iself = THTTPStream_Locate(self);
	if (in_precise)
		THTTP_STREAM_DP(iself,("\n**** HTTP Stream Info begin ****"));
	THTTP_STREAM_DP(iself,("State:%s(%d)", cSlim_HTTPStreamStateString[iself->fState], iself->fState));
	if (in_precise) {
		THTTP_STREAM_DP(iself,("Scheme:%d", iself->fScheme));
		THTTP_STREAM_DP(iself,("ConnectViaProxy:%d", iTHTTPStream_IsConnectViaProxy(iself)));
		if (iself->fConnectHost) {
			s = TString_Lock(iself->fConnectHost);
			THTTP_STREAM_DP(iself,("ConnectHost:%s", s));
			TString_Unlock(iself->fConnectHost);
		}
		THTTP_STREAM_DP(iself,("ConnectPort:%d", iself->fConnectPort));
		if (iself->fRequest) {
			s = TString_Lock(iself->fRequest);
			THTTP_STREAM_DP(iself,("---- Request begin ----\n%s", s));
			TString_Unlock(iself->fRequest);
			THTTP_STREAM_DP(iself,("---- Request end ----"));
		}
		if (iTHTTPStream_IsHeaderReceived(iself)) {
			s = slim_vhandle_lock(iself->fHeader);
			THTTP_STREAM_DP(iself,("---- Response Header begin ----\n%.50s . . .", s));
			slim_vhandle_unlock(iself->fHeader);
			THTTP_STREAM_DP(iself,("---- Response Header end ----"));
			THTTP_STREAM_DP(iself,("TransferEncoding Chunked = %d", iTHTTPStream_IsChunked(iself)));
			THTTP_STREAM_DP(iself,("Content-Length = %d", iself->fContentLength));
			THTTP_STREAM_DP(iself,("HTTPVersion = %d", iself->fServerVersion));
			THTTP_STREAM_DP(iself,("StatusCode = %d", iself->fStatusCode));
			THTTP_STREAM_DP(iself,("StatusLen = %d", iself->fStatusLen));
			THTTP_STREAM_DP(iself,("ReasonOfs = %d", iself->fReasonOfs));
			THTTP_STREAM_DP(iself,("ReasonLen = %d", iself->fReasonLen));
			THTTP_STREAM_DP(iself,("HeaderOfs = %d", iself->fHeaderOfs));
			THTTP_STREAM_DP(iself,("HeaderLen = %d", iself->fHeaderLen));
			THTTP_STREAM_DP(iself,("EntityOfs = %d", iself->fEntityOfs));
			THTTP_STREAM_DP(iself,("EntityLen = %d", iself->fEntityLen));
			THTTP_STREAM_DP(iself,("KeepAlive = %d", iTHTTPStream_IsKeepAlive(iself)));
			THTTP_STREAM_DP(iself,("ConnectionClose = %d", iTHTTPStream_IsConnectionClose(iself)));
		}
		THTTP_STREAM_DP(iself,("**** HTTP Stream Info end ****"));
	}
	THTTPStream_Unlocate(self);
}

void
HTTPStream_DebugDump_CacheDNSEntry(THTTPStreamClass *in_class, TDNSCacheEntry *in_entry)
{
	TString date_str;
	slim_date expire_date;
	slim_int len;
	slim_char *fmt, *s;

	SLIM_ENTER(HTTPStream_DebugDump_CacheDNSEntry);
	if (in_entry == slim_nil)
		return;

	if (!(in_entry->flag & SLIM_DNSCACHE_ENTRY_FLAG_IGNORE_EXPIRATION)) {
		slim_time_regiondate(&in_entry->expire_time, &expire_date);
		fmt = SLIM_T("%A, %d-%b-%y %H:%M:%S GMT%Z");
		len = slim_time_format(slim_nil, 0, fmt, &expire_date);
		date_str = String_NewSS(slim_nil, len);
		if (date_str != slim_nil) {
			slim_time_format(TString_Locate(date_str), len, fmt, &expire_date);
			TString_Unlocate(date_str);
		}
	} else {
		date_str = String_NewCS(SLIM_T("Cannot be Specified."));
	}
	if (date_str != slim_nil)
		s = TString_Lock(date_str);
	else
		s = SLIM_T("");

	{
		slim_char *name_s = TURLString_Lock(in_entry->name);
		HTTP_STREAM_DP(in_class,("\tname = %-20s,\taddr = %d.%d.%d.%d,\tExpire Date: %s", name_s, DUMP_IPADDR(in_entry->addr.fAddr), s));
		TURLString_Unlock(in_entry->name);
	}

	if (date_str != slim_nil) {
		TString_Unlock(date_str);
		TString_Delete(date_str);
	}
}

void
HTTPStream_DebugDump(THTTPStreamClass *in_class)
{
	TListVisit visit;
	TDNSCache *cache;
	TDNSCacheEntry *entry;

	SLIM_ENTER(HTTPStream_Dump);
	cache = &in_class->fDNSCache;
	HTTP_STREAM_DP(in_class,("\n**** DNS Cache (LRU List) begin ****"));
	if (TSpecList_BeginVisit(cache, slim_pix_nil, &visit)) {
		entry = TSpecList_VisitFirst(cache, &visit);
		while (entry) {
			HTTPStream_DebugDump_CacheDNSEntry(in_class, entry);
			entry = TSpecList_VisitNext(cache, &visit);
		}
		TSpecList_EndVisit(cache, &visit);
	}
	HTTP_STREAM_DP(in_class,("**** DNS Cache (LRU List) end ****"));
}
#endif /* SLIM_CONFIG_HTTP_STREAM_DEBUG */

#endif /* SLIM_CONFIG_USE_HTTP */
