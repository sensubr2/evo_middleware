/*
	slim_channel_http.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libinet.h>
#include <slim/private/token/hphdr.h>
#include <slim/private/token/hpstr.h>

#ifdef SLIM_CONFIG_USE_HTTP

#define HTTPChannel_New0() ((THTTPChannel)slim_handle_zeroalloc(sizeof(iTHTTPChannel)))
#define THTTPChannel_Delete0(self) (slim_handle_free((slim_handle)self))

#define HTTPChannel_StreamClass(self) (&((self)->fStreamClass))
#define iTHTTPChannel_GetClass(iself) ((THTTPChannelClass *)(iself)->fBase.fClass)
#define iTHTTPChannel_GetCacheClass(iself) (&((THTTPChannelClass *)(iself)->fBase.fClass)->fCache)

#ifdef SLIM_CONFIG_HTTP_CHANNEL_DEBUG
#define SLIM_DP_CHANNEL_CLASS(in_class, arg)	{if ((in_class)->fPrintfProc) {(*(in_class)->fPrintfProc) arg;}}
#define SLIM_DP_CHANNEL(iself, arg)				SLIM_DP_CHANNEL_CLASS(iTHTTPChannel_GetClass(iself), arg)
#else
#define SLIM_DP_CHANNEL_CLASS(in_class, arg)	{}
#define SLIM_DP_CHANNEL(iself, arg)				{}
#endif /* SLIM_CONFIG_HTTP_CHANNEL_DEBUG */

/*
	state

	iself->fBase.fState <  0  --> SLIM_HTTP_CHANNEL_ST_XXX
	iself->fBase.fState >= 0  --> SLIM_HTTP_STREAM_ST_XXX
*/
#define SLIM_HTTP_CHANNEL_ST_CHECK_CONNECT	-2
#define SLIM_HTTP_CHANNEL_ST_CREATE_STREAM	-1

#define iTHTTPChannel_IsPreparing(iself)		((iself)->fBase.fState < 0)

#ifdef SLIM_CONFIG_DEBUG_LOG
static slim_char* slimGetHTTPStreamStateName(slim_int in_state)
{
	switch (in_state) {
	case SLIM_HTTP_STREAM_ST_NEW: return SLIM_T("NEW");
	case SLIM_HTTP_STREAM_ST_DORMANT: return SLIM_T("DORMANT");
	case SLIM_HTTP_STREAM_ST_REQ_CREATED: return SLIM_T("REQ_CREATED");
	case SLIM_HTTP_STREAM_ST_REQ_RESOLVE: return SLIM_T("REQ_RESOLVE");
	case SLIM_HTTP_STREAM_ST_REQ_RESOLVING: return SLIM_T("REQ_RESOLVING");
	case SLIM_HTTP_STREAM_ST_REQ_OPEN: return SLIM_T("REQ_OPEN");
	case SLIM_HTTP_STREAM_ST_REQ_CONNECT: return SLIM_T("REQ_CONNECT");
	case SLIM_HTTP_STREAM_ST_REQ_CONNECTING: return SLIM_T("REQ_CONNECTING");
	case SLIM_HTTP_STREAM_ST_REQ_PROXY_CONNECT: return SLIM_T("REQ_PROXY_CONNECT");
	case SLIM_HTTP_STREAM_ST_REQ_PROXY_CONNECTING: return SLIM_T("REQ_PROXY_CONNECTING");
	case SLIM_HTTP_STREAM_ST_REQ_SSL_HANDSHAKING: return SLIM_T("REQ_SSL_HANDSHAKING");
	case SLIM_HTTP_STREAM_ST_REQ_SSL_HANDSHAKED: return SLIM_T("REQ_SSL_HANDSHAKED");
	case SLIM_HTTP_STREAM_ST_REQ_SENDING: return SLIM_T("REQ_SENDING");
	case SLIM_HTTP_STREAM_ST_REQ_SENT: return SLIM_T("REQ_SENT");
	case SLIM_HTTP_STREAM_ST_RSP_HEADER_WAITING: return SLIM_T("RSP_HEADER_WAITING");
	case SLIM_HTTP_STREAM_ST_RSP_CONTINUE: return SLIM_T("RSP_CONTINUE");
	case SLIM_HTTP_STREAM_ST_RSP_HEADER_RECEIVING: return SLIM_T("RSP_HEADER_RECEIVING");
	case SLIM_HTTP_STREAM_ST_RSP_HEADER_RECEIVED: return SLIM_T("RSP_HEADER_RECEIVED");
	case SLIM_HTTP_STREAM_ST_RSP_ENTITY_RECEIVING: return SLIM_T("RSP_ENTITY_RECEIVING");
	case SLIM_HTTP_STREAM_ST_RSP_ENTITY_RECEIVED: return SLIM_T("RSP_ENTITY_RECEIVED");
	case SLIM_HTTP_STREAM_ST_OBSOLETE: return SLIM_T("OBSOLETE");
	case SLIM_HTTP_STREAM_ST_DELETE: return SLIM_T("DELETE");
	default:
		break;
	};
	return SLIM_T("Unknown");
}
#endif

/* function */

static slim_bool
iTHTTPChannel_SetUserPass(iTHTTPChannel *iself, slim_int in_type, slim_int in_target,
						  slim_split_ss *in_challenge_ss, slim_split_ss *in_realm_ss,
						  TString in_user, TString in_pass, TFixedString in_proxy_host, slim_int in_proxy_port,
						  slim_bool in_keep_user, slim_bool in_keep_pass)
{
	slim_char *str;
	slim_int len;
	slim_bool ok;
	TContentAuth auth;
	iTContentSpec *ispec;
	THTTPChannelClass *channel_class;

	auth = ContentAuth_New(in_type, in_target);
	if (auth == slim_nil) {
		return slim_false;
	}
	ok = TContentAuth_SetRealm(auth, in_realm_ss->s, in_realm_ss->len);
	if (!ok) {
		goto err_exit;
	}
	ok = TContentAuth_SetChallenge(auth, in_challenge_ss->s, in_challenge_ss->len);
	if (!ok) {
		goto err_exit;
	}
	if (in_user != slim_nil) {
		str = TString_Lock(in_user);
		len = slim_strlen(str);
		ok = TContentAuth_SetUserID(auth, str, len, in_keep_user);
		TString_Unlock(in_user);
		if (!ok) {
			goto err_exit;
		}
	}
	if (in_pass != slim_nil) {
		str = TString_Lock(in_pass);
		len = slim_strlen(str);
		ok = TContentAuth_SetPassword(auth, str, len, in_keep_pass);
		TString_Unlock(in_pass);
		if (!ok) {
			goto err_exit;
		}
	}
	if (in_target == SLIM_HTTP_AUTH_TARGET_PROXY) {
		if (in_proxy_host == slim_nil) {
			SLIM_ASSERT(slim_false);
			goto err_exit;
		}
		ok = TContentAuth_SetProxyHostPort(auth, in_proxy_host, in_proxy_port);
		if (!ok) {
			goto err_exit;
		}
	}
	TContentAuth_SetFlag(auth, SLIM_CNTAUTH_FLAG_AVAIL, slim_true);

	channel_class = iTHTTPChannel_GetClass(iself);
	/*
	 * For backward-compatibility.
	 * We add the authentication information to THTTPAuthCache in this function.
	 */
	ok = HTTPStream_SetUserPassX(
			HTTPChannel_StreamClass(channel_class),
			in_type, in_target, in_challenge_ss, in_realm_ss,
			in_user, in_pass, iself->fURL, in_proxy_host, in_proxy_port,
			in_keep_user, in_keep_pass);
	if (!ok) {
		goto err_exit;
	}

	ispec = TContentSpec_Locate(iself->fContentSpec);
	if (in_target == SLIM_HTTP_AUTH_TARGET_PROXY) {
		if (ispec->fProxyAuth != slim_nil) {
			TContentAuth_Delete(ispec->fProxyAuth);
		}
		ispec->fProxyAuth = auth;
	} else {
		if (ispec->fPageAuth != slim_nil) {
			TContentAuth_Delete(ispec->fPageAuth);
		}
		ispec->fPageAuth = auth;
	}
	TContentSpec_Unlocate(iself->fContentSpec);
	return slim_true;

err_exit:
	TContentAuth_Delete(auth);
	return slim_false;
}

static slim_int
iTHTTPChannel_AddSessionAuthInfo(iTHTTPChannel *iself, TContentAuth in_auth)
{
	THTTPChannelClass *channel_class;
	iTContentAuth *iauth;
	slim_char *str;
	slim_int len;
	slim_split_ss challenge, realm;
	slim_bool ok, keep_user, keep_pass;

	SLIM_ASSERT(in_auth != slim_nil);

	channel_class = iTHTTPChannel_GetClass(iself);
	iauth = TContentAuth_Lock(in_auth);

	if (iauth->fChallenge != slim_nil) {
		str = TString_Lock(iauth->fChallenge);
		len = slim_strlen(str);
	} else {
		str = SLIM_T("");
		len = 0;
	}
	SLIM_SPLIT_SS_SET(challenge, str, len);

	if (iauth->fRealm != slim_nil) {
		str = TString_Lock(iauth->fRealm);
		len = slim_strlen(str);
	} else {
		str = SLIM_T("");
		len = 0;
	}
	SLIM_SPLIT_SS_SET(realm, str, len);

	if ((iauth->fFlag & SLIM_CNTAUTH_FLAG_KEEP_USERID) == SLIM_CNTAUTH_FLAG_KEEP_USERID) {
		keep_user = slim_true;
	} else {
		keep_user = slim_false;
	}

	if ((iauth->fFlag & SLIM_CNTAUTH_FLAG_KEEP_PASSWD) == SLIM_CNTAUTH_FLAG_KEEP_PASSWD) {
		keep_pass = slim_true;
	} else {
		keep_pass = slim_false;
	}

	/*
	 * We add the authentication information again because authentication
	 * information we previously added may be removed from THTTPAuthCache.
	 */
	ok = HTTPStream_SetUserPassX(
			HTTPChannel_StreamClass(channel_class), 
			iauth->fType, iauth->fTarget,
			&challenge, &realm, iauth->fUser,
			iauth->fPass, iself->fURL,
			iauth->fProxyHost, iauth->fProxyPort,
			keep_user, keep_pass);

	if (iauth->fRealm != slim_nil) {
		TString_Unlock(iauth->fRealm);
	}
	if (iauth->fChallenge != slim_nil) {
		TString_Unlock(iauth->fChallenge);
	}

	TContentAuth_Unlock(in_auth);

	return (ok ? SLIM_E_OK : SLIM_E_NOMEM);
}

#define iTHTTPChannel_GetErrorCode(iself) (TContentSpec_ErrorCode((iself)->fContentSpec))
#define iTHTTPChannel_SetErrorCode(iself,err) TContentSpec_SetErrorCode((iself)->fContentSpec,(err));

static void
iTHTTPChannel_UpdateRedirectURLCache(iTHTTPChannel *iself)
{
	TContentSpec spec;
	THTTPContentCache *cache;

	spec = iself->fContentSpec;
	cache = iTHTTPChannel_GetCacheClass(iself);

	if (TContentSpec_OriginalURL(spec) != slim_nil) {
		THTTPContentCache_PrependRedirectURL(
			cache, TContentSpec_URL(spec), TContentSpec_OriginalURL(spec));
	} else {
		/* it is necessary to remove RedirectURLEntry from RedirectURLCache
			if the old request for ispec->fURL was redirected */
		THTTPContentCache_RemoveRedirectURL(cache, TContentSpec_URL(spec));
	}
}

static slim_bool
iTHTTPChannel_ReadValidatedCache(iTHTTPChannel *iself)
{
	THTTPChannelClass *classe;
	TContentSpec spec;
	slim_int err;

	classe = iTHTTPChannel_GetClass(iself);
	spec = iself->fContentSpec;
	err = (*classe->fReadCacheProc)(iself, slim_false, slim_true);
	if (err != SLIM_E_OK) {
		TContentSpec_SetErrorCode(spec, SLIM_HTTP_E_CACHE_NONE);
		return slim_false;
	}
	return slim_true;
}

slim_bool
iTHTTPChannel_ResetValidating(iTHTTPChannel *iself)
{
	THTTPChannelClass *classe;
	slim_int i;
	slim_bool result;

	classe = iTHTTPChannel_GetClass(iself);
	if (iTHTTPChannel_IsValidating(iself)) {
		/* CAUSION!!!
			THTTPContent is NOT tidied here.
			Usage counter is decreased only, or sticky bit is reset only.

			THTTPContent must be tidied after return from this function if necessary.
		*/
		(*classe->fUseOrStickCacheProc)(iself, -1, &result);
		iself->fCacheItemID = slim_nil;
		iself->fCacheType = SLIM_CONTENT_CACHE_TYPE_NONE;
		iTHTTPChannel_SetValidating(iself, slim_false);
		for (i = 0; i < SLIM_HTTP_VALIDATOR_STRS; i++) {
			if (iself->fValidatorStr[i] != slim_nil) {
				TString_Delete(iself->fValidatorStr[i]);
				iself->fValidatorStr[i] = slim_nil;
			}
		}
		if (iself->fCookieStr != slim_nil) {
			TString_Delete(iself->fCookieStr);
			iself->fCookieStr = slim_nil;
		}
		return result;
	} else {
		return slim_false;
	}
}

slim_int
HTTPChannel_CacheProgress(THTTPChannelClass *in_class)
{
	return SLIM_INT_MAX;
}

void
iTHTTPChannel_CacheMaintenance(iTHTTPChannel *iself)
{
	slim_int status_code;
	THTTPChannelClass *classe;
	THTTPContentCache *cache;
	TContentSpec spec;
	slim_pix memory_pix;

	classe = iTHTTPChannel_GetClass(iself);
	spec = iself->fContentSpec;
	cache = iTHTTPChannel_GetCacheClass(iself);
	SLIM_DP_CHANNEL(iself, ("CacheMaintenance"));

	/* no content */
	if (!TContentSpec_IsContentAvail(spec))
		return;

	if (iself->fCacheType != SLIM_CONTENT_CACHE_TYPE_NONE
		&& iself->fCacheType != SLIM_HTTP_CACHE_TYPE_L1
		&& iself->fCacheType != SLIM_HTTP_CACHE_TYPE_L2) {
		/* already cached in L0 or page save cache */
		SLIM_ASSERT(iself->fCacheType == SLIM_HTTP_CACHE_TYPE_MEMORY || iself->fCacheType == SLIM_CONTENT_CACHE_TYPE_PAGESAVECACHE);
		return;
	}

	/* new content, put it in memory */
	switch (iself->fResult) {
	case SLIM_POLL_DONE:
	case SLIM_POLL_ERROR:
		status_code = iself->fStatusCode;
		/* if error, mark as history only */
		if ((status_code != SLIM_HTTP_CODE_OK) &&
			(status_code != SLIM_HTTP_CODE_Not_Modified) &&
			(status_code != SLIM_HTTP_CODE_Partial_Content))
			TContentSpec_SetHistoryOnly(spec, slim_true);
		break;
	case SLIM_POLL_BREAK:
		/* redirection, mark as history only */
		TContentSpec_SetHistoryOnly(spec, slim_true);
		break;
	default:
		break;
	}

	/* error, close stream and if partial content is availavle, put it into cache */
	if (TContentSpec_CurrentLength(spec) <= 0 ||
		(TContentSpec_IsPartial(spec) && !iTHTTPChannel_IsAcceptRangesBytes(iself))) {
		/* can not perform range request to this content, make it history only */
		TContentSpec_SetHistoryOnly(spec, slim_true);
	}

	if (iTHTTPChannel_IsSkipCacheMaintenance(iself) ||
		iTHTTPChannel_WritingCacheIsInhibited(iself))
		return;

	/* range request for encoded content does not work correctly, so inhibit putting it into cache */
	if (!HTTPChannel_IsAllowCachePartialEncoded(classe) &&
		iTHTTPChannel_IsContentEncoded(iself) && TContentSpec_IsPartial(spec))
		return;

	/* check partial content */
	if (TContentSpec_IsPartial(spec))
		HTTP_CHANNEL_STATS_INC_PARTIAL_CONTENTS(classe);

	iTHTTPChannel_ResetValidating(iself);	/* unstick if cached content is validated */
	/* it is not necessary to call THTTPContentCache_Delete() 
		in order to delete cached contents which have the same URL as TContentSpec_URL(),
		because this work is processed in THTTPCache_Write() called from THTTPContentCache_Use() */
	memory_pix = THTTPContentCache_Write(cache, spec);
	if (memory_pix != slim_pix_nil) {
		iself->fCacheType = SLIM_HTTP_CACHE_TYPE_MEMORY;
		iself->fCacheItemID = (slim_opaque)memory_pix;
	} else {
		iself->fResult = SLIM_POLL_ERROR;
	}
}

static void
THTTPChannel_DoneAbort(THTTPChannel self, slim_bool in_abort)
{
	iTHTTPChannel *iself;
	THTTPChannelClass *channel_class;
	TContentSpec spec;

	iself = THTTPChannel_Lock(self);
	channel_class = iTHTTPChannel_GetClass(iself);
	spec = iself->fContentSpec;

	TContentSpec_SetFlag(spec, SLIM_CONTENT_DONE, slim_true);
	TContentSpec_SetFlag(spec, SLIM_CONTENT_ABORT, in_abort);

	/* content maintenance */
	if (TContentSpec_IsWriteOpen(spec))
		TContentSpec_WriteClose(spec);

	/* stream maintenance */
	if (iself->fStream) {
		if (iTHTTPChannel_IsWaitforRedirectDialog(iself) || iTHTTPChannel_IsWaitforAuthDialog(iself)) {
			/* http stream timer was suspended. resume the timer before the stream is deleted */
			/* don't worry that the timer was suspended twice.
				because only one application can read simultaneously for a socket */
			THTTPStream_ResumeTimer(iself->fStream);
		}

		if (iself->fResult == SLIM_POLL_DONE && !THTTPStream_IsHeaderReceived(iself->fStream)) {
			/* no headers. used protocol is HTTP/0.9 */
			/* set fCoreSpec.fFlag HISTORY_ONLY
				because no cache-control headers is defined in HTTP/0.9 */
			/* in SLIM, window history is implemented by using cache.
				therefore, need to cache this content got by HTTP/0.9 */
			TContentSpec_SetHistoryOnly(spec, slim_true);
		}

		THTTPStream_GetResponseRecv(iself->fStream, &iself->fResponseLen, &iself->fBytesRecv);
		THTTPStream_Delete(iself->fStream);
		iself->fStream = slim_nil;
		channel_class->fHTTPStreams--;
		SLIM_ASSERT(channel_class->fHTTPStreams >= 0);

		(*channel_class->fCacheMaintenanceProc)(iself);
	}

	if (TContentSpec_IsUseNet(spec) && 
		iself->fCacheType == SLIM_HTTP_CACHE_TYPE_MEMORY)
		iTHTTPChannel_UpdateRedirectURLCache(iself);

	THTTPChannel_Unlock(self);
}

static void
THTTPChannel_Tidy(THTTPChannel self, slim_bool in_new)
{
	iTHTTPChannel *iself;
	slim_int i;

	/* this method should be called after cache maintenance */

	iself = THTTPChannel_Lock(self);

	if (!in_new) {
		if (iself->fURL)
			TURLString_Delete(iself->fURL);
		for (i = 0; i < SLIM_HTTP_VALIDATOR_STRS; i++) {
			if (iself->fValidatorStr[i] != slim_nil)
				TString_Delete(iself->fValidatorStr[i]);
		}
		if (iself->fCookieStr != slim_nil)
			TString_Delete(iself->fCookieStr);
	}

	iself->fURL = slim_nil;
	iself->fPostDataLen = -1;
	iself->fStream = slim_nil;
	iself->fFlag = SLIM_FLAG_NONE;
	iself->fStatusCode = -1;
	iself->fResult = SLIM_POLL_CONTINUE;
	iself->fCacheType = SLIM_CONTENT_CACHE_TYPE_NONE;
	iself->fCacheItemID = slim_nil;
	iself->fUserData = slim_nil;

	for (i = 0; i < SLIM_HTTP_VALIDATOR_STRS; i++)
		iself->fValidatorStr[i] = slim_nil;
	iself->fCookieStr = slim_nil;

	THTTPChannel_Unlock(self);
}

static void
iTHTTPChannel_UpdatePersistentContent(iTHTTPChannel *iself)
{
	if (iself->fCacheItemID != (slim_opaque)slim_pix_nil && iself->fCacheType == SLIM_HTTP_CACHE_TYPE_MEMORY)
		THTTPContentCache_UpdatePersistentContent(iTHTTPChannel_GetCacheClass(iself), (slim_pix)iself->fCacheItemID);
}

static void
THTTPChannel_DeleteX(THTTPChannel self)
{
	THTTPChannelClass *classe;
	iTHTTPChannel *iself;

	iself = THTTPChannel_Lock(self);
	classe = iTHTTPChannel_GetClass(iself);

	SLIM_ASSERT(iself->fContentSpec);

	/* channel should not wait for dialog, when deleted */
	SLIM_ASSERT(!iTHTTPChannel_IsWaitforConnectDialog(iself));
	SLIM_ASSERT(!iTHTTPChannel_IsWaitforRedirectDialog(iself));
	SLIM_ASSERT(!iTHTTPChannel_IsWaitforAuthDialog(iself));

	/* reset Validating, if necessary */
	iTHTTPChannel_ResetValidating(iself);

	/* maintain content, stream and cache */
	THTTPChannel_DoneAbort(self, slim_true);

	if (iTHTTPChannel_IsPersistentContent(iself)) {
		iTHTTPChannel_UpdatePersistentContent(iself);
	} else {
		/* make it persistent, if necessary */
		(*classe->fBase.fMakePersistentProc)((TContentChannel)self, slim_true);
	}

	(*classe->fUseOrStickCacheProc)(iself, -1, slim_nil);	/* may alloc memory */
	if (iself->fCacheType == SLIM_HTTP_CACHE_TYPE_MEMORY) {
		SLIM_ASSERT(iself->fCacheItemID != slim_nil);
		/* if delete ASAP, delete */
		if (iTHTTPChannel_IsDeleteASAP(iself)
			&& !iTHTTPChannel_WritingCacheIsInhibited(iself))
			(*classe->fDeleteCacheProc)(iself);
	}

	THTTPChannel_Unlock(self);

	THTTPChannel_Tidy(self, slim_false);

	THTTPChannel_Delete0(self);
}

void
THTTPChannel_Delete(TContentChannel self, TContentSpec in_spec)
{
	iTHTTPChannel *iself;
	THTTPChannelClass *myclass;
	iself = THTTPChannel_Locate(self);
	myclass = (THTTPChannelClass *)iself->fBase.fClass;
	THTTPChannel_Unlocate(self);
	if(myclass->fOnDeleteCallback){
		(*myclass->fOnDeleteCallback)((THTTPChannel)self, myclass->fOnDeleteCallbackArg);
	}

	SLIM_D(iself = THTTPChannel_Locate(self))
	SLIM_ASSERT(iself->fContentSpec == in_spec);
	SLIM_DP_CHANNEL(iself, ("Delete"));
	SLIM_ASSERT(!iTHTTPChannel_IsWaitforConnectDialog(iself));
	SLIM_ASSERT(!iTHTTPChannel_IsWaitforRedirectDialog(iself));
	SLIM_ASSERT(!iTHTTPChannel_IsWaitforAuthDialog(iself));
	SLIM_D(THTTPChannel_Unlocate(self))

	THTTPChannel_DeleteX((THTTPChannel)self);
}

static slim_int
iTHTTPChannel_PrepareValidating(iTHTTPChannel *iself, slim_int in_cache_type, slim_opaque in_cache_item_id)
{
	THTTPChannelClass *classe;
	TContentCoreSpecInfo info;
	TString etag, date, str;
	TStringFormatCookie cookie;
	slim_int len, i;
	slim_bool ok;
	slim_char buf[11];

	classe = iTHTTPChannel_GetClass(iself);

	ok = (*classe->fGetCoreSpecInfoProc)(classe, in_cache_type, in_cache_item_id, &info);
	if (!ok)
		return SLIM_E_NOMEM;
	etag = TContentCoreSpecInfo_ValidatorETag(&info);
	date = TContentCoreSpecInfo_ValidatorDate(&info);

	/* range request */
	/* partial is true, only if former response is partial and contains Accept-Range header (HTTP/1.1) */
	if (TContentCoreSpecInfo_IsPartial(&info)) {
		/* if there is validator, set validator by If-Range */
		if (etag || date) {
			SLIM_DP_CHANNEL(iself, ("SET VALIDATOR (If-Range)"));
			/* add If-Range: ETag or Date */
			SLIM_FROM_PUSH(SLIM_CONTENT_FROM_THTTPCHANNEL);
			str = String_NewTS(etag ? etag : date);
			SLIM_FROM_POP();
			if (str == slim_nil)
				goto no_memory;
			iself->fValidatorStr[SLIM_HTTP_VALIDATOR_STR_If_Range] = str;
		}
		/* add range request */
		SLIM_FROM_PUSH(SLIM_CONTENT_FROM_THTTPCHANNEL);
		str = String_NewSS(SLIM_TKNAM_HPSTR_bytes_, SLIM_TKLEN_HPSTR_bytes_);
		SLIM_FROM_POP();
		if (str == slim_nil)
			goto no_memory;
		len = slim_format_int(buf, TContentCoreSpecInfo_ContentLength(&info));
		TString_ContinueFormat(str, &cookie, SLIM_TKLEN_HPSTR_bytes_);
		ok = TString_FormatSS(str, &cookie, buf, len);
		ok = ok && TString_FormatCS(str, &cookie, SLIM_T("-"));
		TString_EndFormat(str, &cookie);
		if (!ok) {
			TString_Delete(str);
			goto no_memory;
		}
		iself->fValidatorStr[SLIM_HTTP_VALIDATOR_STR_Range] = str;
	} else {
		/* complete content is found */

		if (etag == slim_nil && date == slim_nil) {
			/* not validate */
			(*classe->fTidyCoreSpecInfoProc)(classe, in_cache_type, in_cache_item_id, &info);
			return SLIM_E_OK;
		}

		/* set validator */
		/*
		  in RFC2616 page 89
		        - If both an entity tag and a Last-Modified value have been
				provided by the origin server, SHOULD use both validators in
				cache-conditional requests. This allows both HTTP/1.0 and
				HTTP/1.1 caches to respond appropriately.
		*/
		if (etag) {
			/* add If-None-Match: ETag header (this header is stronger than If-Modified-Sice) */
			SLIM_FROM_PUSH(SLIM_CONTENT_FROM_THTTPCHANNEL);
			str = String_NewTS(etag);
			SLIM_FROM_POP();
			if (str == slim_nil)
				goto no_memory;
			SLIM_DP_CHANNEL(iself, ("SET VALIDATOR (If-None-Match)"));
			iself->fValidatorStr[SLIM_HTTP_VALIDATOR_STR_If_None_Match] = str;
		}
		if (date) {
			/* add If-Modified-Since: Date header */
			SLIM_FROM_PUSH(SLIM_CONTENT_FROM_THTTPCHANNEL);
			str = String_NewTS(date);
			SLIM_FROM_POP();
			if (str == slim_nil)
				goto no_memory;
			SLIM_DP_CHANNEL(iself, ("SET VALIDATOR (If-Modified-Since)"));
			iself->fValidatorStr[SLIM_HTTP_VALIDATOR_STR_If_Modified_Since] = str;
		}
	}
	(*classe->fTidyCoreSpecInfoProc)(classe, in_cache_type, in_cache_item_id, &info);

	iself->fCacheType = in_cache_type;
	iself->fCacheItemID = in_cache_item_id;
	if ((*classe->fUseOrStickCacheProc)(iself, 1, slim_nil)) {
		iTHTTPChannel_SetValidating(iself, slim_true);
		return SLIM_E_OK;
	}

	return SLIM_E_NOTFOUND;

no_memory:
	for (i = 0; i < SLIM_HTTP_VALIDATOR_STRS; i++) {
		if (iself->fValidatorStr[i] != slim_nil) {
			TString_Delete(iself->fValidatorStr[i]);
			iself->fValidatorStr[i] = slim_nil;
		}
	}
	(*classe->fTidyCoreSpecInfoProc)(classe, in_cache_type, in_cache_item_id, &info);
	return SLIM_E_NOMEM;
}

static slim_int
iTHTTPChannel_CreateHTTPStream(iTHTTPChannel *iself)
{
	THTTPChannelClass *classe;
	TContentSpec spec;
	slim_int method, err, cache_control;
	slim_bool nomem, ok;
	TStringFormatCookie cookie;
	TString aux_header;
	TURLString referer;
	
	classe = iTHTTPChannel_GetClass(iself);
	spec = iself->fContentSpec;

	SLIM_DP_CHANNEL(iself, ("USE STREAM"));
	/* create HTTP stream */
	SLIM_FROM_PUSH(SLIM_CONTENT_FROM_THTTPCHANNEL);
	iself->fStream = HTTPStream_New(HTTPChannel_StreamClass(classe));
	SLIM_FROM_POP();
	if (!iself->fStream)
		return SLIM_E_NOMEM;

	/* create HTTP request */
	TContentSpec_SetChannelState(spec, SLIM_CONTENTSTATE_CONNECTING);
	method = TContentSpec_Method(spec);
	nomem = slim_false;

	aux_header = String_NewSS(slim_nil, 0);
	if (aux_header) {
		if (classe->fAuxHeader || TContentSpec_RequestHeader(spec)) {
			TString_ContinueFormat(aux_header, &cookie, 0);
			if (classe->fAuxHeader)
				nomem = !TString_FormatTS(aux_header, &cookie, classe->fAuxHeader);
			if (TContentSpec_RequestHeader(spec) && !nomem)
				nomem = !TString_FormatTS(aux_header, &cookie, TContentSpec_RequestHeader(spec));
			TString_EndFormat(aux_header, &cookie);
		}
	} else {
		nomem = slim_true;
	}
	if (nomem) {
		if (aux_header)
			TString_Delete(aux_header);
		err = SLIM_E_NOMEM;
		goto err_exit;
	}
	switch (iTHTTPChannel_CacheMode(iself)) {
	case SLIM_CONTENT_CACHE_NOCACHE:
		cache_control = SLIM_HTTP_CACHECONTROL_NOCACHE;
		break;
	case SLIM_CONTENT_CACHE_REVALIDATE:
		cache_control = SLIM_HTTP_CACHECONTROL_REVALIDATE;
		break;
	default:
		cache_control = SLIM_HTTP_CACHECONTROL_NORMAL;
		break;
	}
	err = THTTPStream_CreateSimpleRequest(
			iself->fStream, method, iself->fURL, aux_header, classe->fVersion, 
			cache_control, HTTPChannel_IsPipeline(classe), classe->fSSLFlag);
	TString_Delete(aux_header);

	if (err != SLIM_E_OK) {
		goto err_exit;
	}

	if ((TContentSpec_Flag(spec) & SLIM_CONTENT_DISABLE_REFERER) == SLIM_FLAG_NONE) {
		referer = TContentSpec_Referer(iself->fContentSpec);
		if (referer != slim_nil) {
			TURLString tmp_referer = slim_nil;
			if (HTTPChannel_IsRemoveQueryFromReferer(classe)) {
				err = TURLString_MakeURLWithoutQuery(referer,
					iself->fBase.fClass->fURLSchemeInfoClass, &tmp_referer);
				if (err != SLIM_E_OK) {
					goto err_exit;
				}
				referer = tmp_referer;
			}
			if (TURLString_Length(referer) > 0) {
				ok = THTTPStream_AddHeaderSS(
						iself->fStream, SLIM_HTTPHDR_REFERER, 
						TURLString_Lock(referer), TURLString_Length(referer));
				TURLString_Unlock(referer);
			} else {
				ok = slim_true;
			}
			if (tmp_referer != slim_nil) {
				TURLString_Delete(tmp_referer);
			}
			if (!ok) {
				err = SLIM_E_NOMEM;
				goto err_exit;
			}
		}
	}
	if ((TContentSpec_Flag(spec) & SLIM_CONTENT_DISABLE_COOKIE) == SLIM_FLAG_NONE
		&& iself->fCookieStr != slim_nil && TString_Length(iself->fCookieStr) > 0) {
		if (!THTTPStream_AddHeaderTS(iself->fStream, SLIM_HTTPHDR_COOKIE, iself->fCookieStr)) {
			err = SLIM_E_NOMEM;
			goto err_exit;
		}
	}
	if ((TContentSpec_Flag(spec) & SLIM_CONTENT_DISABLE_INFLATE) != SLIM_FLAG_NONE) {
		if (!THTTPStream_AddHeaderSS(iself->fStream, SLIM_HTTPHDR_ACCEPT_ENCODING, SLIM_T("identity"), 8)) {
			err = SLIM_E_NOMEM;
			goto err_exit;
		}
		THTTPStream_SetFlag(iself->fStream, SLIM_HTTP_STREAM_FLAG_DISABLE_INFLATE, slim_true);
	}

	/* cache validator */
	if (iTHTTPChannel_IsValidating(iself)) {
		err = SLIM_E_NOMEM;
		if (iself->fValidatorStr[SLIM_HTTP_VALIDATOR_STR_If_Range]) {
			if (!THTTPStream_AddHeaderTS(iself->fStream, SLIM_TKID_HPHDR_If_Range_,
				iself->fValidatorStr[SLIM_HTTP_VALIDATOR_STR_If_Range])) {
				goto err_exit;
			}
			TString_Delete(iself->fValidatorStr[SLIM_HTTP_VALIDATOR_STR_If_Range]);
			iself->fValidatorStr[SLIM_HTTP_VALIDATOR_STR_If_Range] = slim_nil;
		}
		if (iself->fValidatorStr[SLIM_HTTP_VALIDATOR_STR_Range]) {
			if (!THTTPStream_AddHeaderTS(iself->fStream, SLIM_TKID_HPHDR_Range_,
				iself->fValidatorStr[SLIM_HTTP_VALIDATOR_STR_Range])) {
				goto err_exit;
			}
			TString_Delete(iself->fValidatorStr[SLIM_HTTP_VALIDATOR_STR_Range]);
			iself->fValidatorStr[SLIM_HTTP_VALIDATOR_STR_Range] = slim_nil;
		}
		if (iself->fValidatorStr[SLIM_HTTP_VALIDATOR_STR_If_None_Match]) {
			if (!THTTPStream_AddHeaderTS(iself->fStream, SLIM_TKID_HPHDR_If_None_Match_,
				iself->fValidatorStr[SLIM_HTTP_VALIDATOR_STR_If_None_Match])) {
				goto err_exit;
			}
			TString_Delete(iself->fValidatorStr[SLIM_HTTP_VALIDATOR_STR_If_None_Match]);
			iself->fValidatorStr[SLIM_HTTP_VALIDATOR_STR_If_None_Match] = slim_nil;
		}
		if (iself->fValidatorStr[SLIM_HTTP_VALIDATOR_STR_If_Modified_Since]) {
			if (!THTTPStream_AddHeaderTS(iself->fStream, SLIM_TKID_HPHDR_If_Modified_Since_,
				iself->fValidatorStr[SLIM_HTTP_VALIDATOR_STR_If_Modified_Since])) {
				goto err_exit;
			}
			TString_Delete(iself->fValidatorStr[SLIM_HTTP_VALIDATOR_STR_If_Modified_Since]);
			iself->fValidatorStr[SLIM_HTTP_VALIDATOR_STR_If_Modified_Since] = slim_nil;
		}
	}

	/* post data */
	if (method == SLIM_HTTP_METHOD_POST) {
		err = THTTPStream_SetPostData(iself->fStream, TContentSpec_PostData(spec));
		if (err != SLIM_E_OK) {
			goto err_exit;
		}
	}

	/* set state, timeout */
	iself->fResult = SLIM_POLL_CONTINUE;
	iself->fBase.fState = THTTPStream_GetState(iself->fStream);
	iself->fLastSentState = iself->fBase.fState;

	return SLIM_E_OK;

err_exit:
	THTTPStream_Delete(iself->fStream);
	iself->fStream = slim_nil;
	return err;
}

static TContentChannel
HTTPChannel_New(TContentChannelClass *in_class, TContentSpec in_spec, slim_int in_flag)
{
	THTTPChannelClass *classe;
	THTTPChannel self;
	iTHTTPChannel *iself;
	THTTPCacheKey key;
	TURLString url;
	slim_int cache_mode, retriever, result, flag, type;
	slim_opaque item_id;
	slim_bool resolve_redirect_url, found;

	/* find already opened and now progressing HTTPChannel in hash */
	url = TContentSpec_URL(in_spec);
	classe = (THTTPChannelClass*)in_class;
	SLIM_DP_CHANNEL_CLASS(classe, ("NEW: THERE IS NO OPENED THTTPChannel, CREATE NEW ONE"));

	/* new http channel */
	SLIM_FROM_PUSH(SLIM_CONTENT_FROM_THTTPCHANNEL);
	self = HTTPChannel_New0();
	SLIM_FROM_POP();
	if (self == slim_nil)
		return slim_nil;
	THTTPChannel_Tidy(self, slim_true);
	iself = THTTPChannel_Lock(self);
	
	/* initialize */
	iself->fBase.fClass = in_class;
	iself->fSelf = self;
	iself->fCacheFlag = in_flag;
	SLIM_FROM_PUSH(SLIM_CONTENT_FROM_THTTPCHANNEL);
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
	SLIM_ASSERT(url != slim_nil);
#endif
	iself->fURL = URLString_NewUS(url);
	iself->fMethod = TContentSpec_Method(in_spec);
	SLIM_FROM_POP();
	iself->fContentSpec = in_spec;
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
	if (!iself->fURL)
		goto nomemory;
#endif
	
	/* HTTP stream create state */
	iself->fBase.fState = SLIM_HTTP_CHANNEL_ST_CHECK_CONNECT;
	iself->fLastSentState = SLIM_HTTP_CHANNEL_ST_CHECK_CONNECT; /* initial state */

	iself->fBytesRecv = 0;
	iself->fResponseLen = -1;

	HTTP_CHANNEL_STATS_INC_CHANNELS(classe);
	
	/* channel initialization, set and clear appropriate value */
	iself->fStream = slim_nil;
	iTHTTPChannel_SetCheckHeader(iself, slim_false);
	iTHTTPChannel_SetSkipContent(iself, slim_false);
	iTHTTPChannel_SetRedirect(iself, slim_false);
	iTHTTPChannel_SetAuthRetry(iself, slim_false);
	iTHTTPChannel_SetWaitforConnectDialog(iself, slim_false);
	iTHTTPChannel_SetWaitforRedirectDialog(iself, slim_false);
	iTHTTPChannel_SetWaitforAuthDialog(iself, slim_false);
	iTHTTPChannel_SetValidating(iself, slim_false);
	iTHTTPChannel_SetPersistentContent(iself, slim_false);
	iTHTTPChannel_SetContentEncoded(iself, slim_false);

	/* determine content retriever */
	cache_mode = iTHTTPChannel_CacheMode(iself);
	resolve_redirect_url = slim_false;
	flag = SLIM_FLAG_NONE;
	if (cache_mode == SLIM_CONTENT_CACHE_CACHEONLY) {
		resolve_redirect_url = slim_true;
		flag |= SLIM_RETRIEVER_FLAG_RESOLVE_REDIRECT_URL;
	}
	if (iTHTTPChannel_IsDoingHistory(iself)) {
		resolve_redirect_url = slim_true;
		flag |= (SLIM_RETRIEVER_FLAG_BY_HISTORY | SLIM_RETRIEVER_FLAG_RESOLVE_REDIRECT_URL);
	}
retry:
	retriever = (*in_class->fDetermineRetrieverProc)(in_class,
		iself->fURL, iself->fMethod, TContentSpec_PostData(iself->fContentSpec), cache_mode, flag, &type);

	key.fURL = iself->fURL;
	key.fMethod = iself->fMethod;
	key.fPostData = TContentSpec_PostData(iself->fContentSpec);
	switch (retriever) {
	case SLIM_CONTENT_RETRIEVER_VALIDATOR:	/* validate if possible */
		found = (*classe->fFindCacheProc)(classe, &key, resolve_redirect_url, &type, &item_id);
		SLIM_ASSERT(found);
		result = iTHTTPChannel_PrepareValidating(iself, type, item_id);
		switch (result) {
		case SLIM_E_OK:
			break;
		case SLIM_E_NOTFOUND:
			flag |= SLIM_RETRIEVER_FLAG_WITHOUT_CACHE;
			goto retry;
		default:
			goto nomemory;
		}
		/* fall through */
	case SLIM_CONTENT_RETRIEVER_CHANNEL:	/* read content from net */
		TContentSpec_SetUseNet(in_spec, slim_true);
		iself->fCookieStr = HTTPStream_MakeCookiesString(
			HTTPChannel_StreamClass(classe), iself->fURL, TURLString_IsHTTPS(iself->fURL));
		break;
	case SLIM_CONTENT_RETRIEVER_CACHE:		/* use cached content as is */
		SLIM_DP_CHANNEL(iself, ("GET CONTENT FROM CACHE"));
		found = (*classe->fFindCacheProc)(classe, &key, resolve_redirect_url, &type, &item_id);
		SLIM_ASSERT(found);
		iself->fCacheType = type;
		iself->fCacheItemID = item_id;
		if (!(*classe->fUseOrStickCacheProc)(iself, 1, slim_nil)) {
			result = SLIM_E_NOTFOUND;
		} else {
			result = (*classe->fReadCacheProc)(iself, resolve_redirect_url, slim_false);
		}
		switch (result) {
		case SLIM_E_OK:
			if (!TURLString_EqualUS(TContentSpec_URL(in_spec), iself->fURL)) {
				/* URL is resolved by redirect URL cache */
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
				SLIM_ASSERT(TContentSpec_URL(in_spec) != slim_nil);
#endif
				url = URLString_NewUS(TContentSpec_URL(in_spec));
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
				if (!url)
					goto nomemory;
#endif
				TURLString_Delete(iself->fURL);
				iself->fURL = url;
			}
			break;
		case SLIM_E_NOTFOUND:
			iself->fCacheItemID = slim_nil;
			iself->fCacheType = SLIM_CONTENT_CACHE_TYPE_NONE;
			flag |= SLIM_RETRIEVER_FLAG_WITHOUT_CACHE;
			goto retry;
		default:
			goto nomemory;
		}
		iself->fStatusCode = 
			(slim_short)slim_inet_read_http_status_line(TContentSpec_HTTPHeader(in_spec), slim_nil, slim_nil, slim_nil, slim_nil);
		iself->fResult = SLIM_POLL_DONE;
		iTHTTPChannel_SetPersistentContent(iself, slim_true);
		TContentSpec_SetCacheType(in_spec, iself->fCacheType);
		TContentSpec_SetStatusCode(in_spec, iself->fStatusCode);
		TContentSpec_SetChannelState(in_spec, SLIM_CONTENTSTATE_READINGCACHE);
		break;
	case SLIM_CONTENT_RETRIEVER_NONE:		/* cache none error */
		SLIM_DP_CHANNEL(iself, ("CACHE NONE ERROR"));
		iself->fResult = SLIM_POLL_ERROR;
		TContentSpec_SetCacheType(in_spec, SLIM_CONTENT_CACHE_TYPE_ANON);
		TContentSpec_SetErrorCode(in_spec, SLIM_HTTP_E_CACHE_NONE);
		break;
	case SLIM_E_NOMEM:
		goto nomemory;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	THTTPChannel_Unlock(self);
	return (TContentChannel)self;	/* cast to base class */

 nomemory:
	THTTPChannel_Unlock(self);
	THTTPChannel_DeleteX(self);
	return slim_nil;
}

static slim_bool
iTHTTPChannel_CheckAuthenticate(iTHTTPChannel *iself, slim_char *in_header)
{
	/* get type, realm of authencication */
	slim_int header, ofs, len;
	slim_split_ss ss[2], challenge_ss, realm_ss, stale_ss;
	slim_int type, result;
	THTTPChannelClass *classe;
	TFixedString proxy_host = slim_nil;
	slim_int proxy_port = -1;
	slim_int proxy_http_port, proxy_https_port;
	slim_bool is_connectViaProxy, ok, stale;
	slim_int target;
	iTContentSpec *ispec;
	TContentAuth auth;
	iTHTTPStream *istream;

	/* check status code and header */
	switch (iself->fStatusCode) {
	case SLIM_HTTP_CODE_Unauthorized:
		target = SLIM_HTTP_AUTH_TARGET_PAGE;
		header = SLIM_TKID_HPHDR_WWW_Authenticate_;
		break;
	case SLIM_HTTP_CODE_Proxy_Authentication_Required:
		/* No need to continue if there is no proxy */
		istream = THTTPStream_Locate(iself->fStream);
		is_connectViaProxy = iTHTTPStream_IsConnectViaProxy(istream);
		THTTPStream_Unlocate(iself->fStream);
		if (!is_connectViaProxy)
			return slim_true;
		target = SLIM_HTTP_AUTH_TARGET_PROXY;
		header = SLIM_TKID_HPHDR_Proxy_Authenticate_;
		break;
	default:
		return slim_true;	/* ignore */
	}

	if (!THTTPStream_GetHeaderSSWithOffset(iself->fStream, header, 0, &ofs, &len)) {
		/* status code is 401, 407 but no header */
		iTHTTPChannel_SetErrorCode(iself, SLIM_HTTP_E_AUTH_NOHEADER);
		return slim_true; /* ignore */
	}

	TContentSpec_SetHistoryOnly(iself->fContentSpec, slim_true);
	classe = iTHTTPChannel_GetClass(iself);

	type = SLIM_HTTP_AUTH_TYPE_NONE;
	do {
		SLIM_SPLIT_SS_SET(ss[0], in_header + ofs, len);
		type = slim_http_auth_read_header(&ss[0], &challenge_ss);
		if (type != SLIM_HTTP_AUTH_TYPE_NONE)
			break;
	} while (THTTPStream_GetHeaderSSWithOffset(iself->fStream, header, ofs + len, &ofs, &len));

#ifdef SLIM_CONFIG_HTTP_CHANNEL_DEBUG
	switch (type) {
	case SLIM_HTTP_AUTH_TYPE_BASIC:
		/* Basic authenticaton 		*/
		/* Basic 1*SP realm="....." */
		SLIM_DP_CHANNEL(iself, ("---- Authentication (Basic) ----"));
		break;
	case SLIM_HTTP_AUTH_TYPE_DIGEST:
		/* Digest authenticaton */
		/* Digest 1*SP realm, domain, nonce, opaque, stale, algorithm, qop-options, auth-param */
		SLIM_DP_CHANNEL(iself, ("---- Authentication (Digest) ----"));
		break;
	default:
		SLIM_DP_CHANNEL(iself, ("---- Authentication (Unknown) ----"));
		break;
	}
#endif

	if (type == SLIM_HTTP_AUTH_TYPE_NONE) {
		iTHTTPChannel_SetErrorCode(iself, SLIM_HTTP_E_AUTH_UNKNOWN);
		return slim_true; /* ignore */
	}

	/* get challenge, realm */
	if (!slim_http_auth_read_challenge(&challenge_ss, SLIM_TKNAM_HPSTR_realm_, &realm_ss)) {
		iTHTTPChannel_SetErrorCode(iself, SLIM_HTTP_E_AUTH_FORMAT);
		return slim_true; /* ignore */
	}

	/* get stale flag */
	if (slim_http_auth_read_challenge(&challenge_ss, SLIM_TKNAM_HPSTR_stale_, &stale_ss)) {
		stale = slim_ss_istreq_ss(stale_ss.s, stale_ss.len, SLIM_TKNAM_HPSTR_true, SLIM_TKLEN_HPSTR_true);
	} else {
		stale = slim_false;
	}

	if (target == SLIM_HTTP_AUTH_TARGET_PROXY) {
		HTTPStream_MakeProxy(HTTPChannel_StreamClass(classe), &proxy_host, &proxy_http_port, &proxy_https_port, slim_nil);
		proxy_port = (TURLString_IsHTTPS(iself->fURL) ? proxy_https_port : proxy_http_port);
	}

	/*
	 * If there is a session authentication information in the TContentSpec
	 * and it is not available, set realm and challenge to it and use it.
	 */
	ispec = TContentSpec_Locate(iself->fContentSpec);
	if (target == SLIM_HTTP_AUTH_TARGET_PROXY) {
		auth = ispec->fProxyAuth;
	} else {
		auth = ispec->fPageAuth;
	}
	TContentSpec_Unlocate(iself->fContentSpec);
	if (auth != slim_nil && !TContentAuth_IsAvail(auth)) {
		if (proxy_host != slim_nil) {
			ok = TContentAuth_SetProxyHostPort(auth, proxy_host, proxy_port);
			if (!ok) {
				iTHTTPChannel_SetErrorCode(iself, SLIM_E_NOMEM);
				goto end;
			}
		}
		ok = TContentAuth_SetRealm(auth, realm_ss.s, realm_ss.len);
		if (!ok) {
			iTHTTPChannel_SetErrorCode(iself, SLIM_E_NOMEM);
			goto end;
		}
		ok = TContentAuth_SetChallenge(auth, challenge_ss.s, challenge_ss.len);
		if (!ok) {
			iTHTTPChannel_SetErrorCode(iself, SLIM_E_NOMEM);
			goto end;
		}
		TContentAuth_SetFlag(auth, SLIM_CNTAUTH_FLAG_AVAIL, slim_true);
		iTHTTPChannel_SetSkipContent(iself, slim_true);
		iTHTTPChannel_SetAuthRetry(iself, slim_true);
		goto end;
	}

	/* Digest and stale = true, retry same user pass with new challenge 1 time */
	if (!TContentSpec_IsAuthAutoRetried(iself->fContentSpec)) {
		if (type == SLIM_HTTP_AUTH_TYPE_DIGEST && stale) {
			if (iTHTTPChannel_SetUserPass(
					iself, type, target, &challenge_ss, &realm_ss,
					slim_nil /* do not change user */,
					slim_nil /* do not change pass */,
					proxy_host, proxy_port,
					slim_false, slim_false)) {
				iTHTTPChannel_SetSkipContent(iself, slim_true);
				iTHTTPChannel_SetAuthRetry(iself, slim_true);
				TContentSpec_SetAuthAutoRetried(iself->fContentSpec, slim_true);
				ok = slim_true;
				goto end;
			}
		}
	}

	/* check authentication count */
	if (!TContentSpec_CheckAuthCount(iself->fContentSpec, target)) {
		/* WARNING page. too many authentication */
		iTHTTPChannel_SetErrorCode(iself, SLIM_CONTENT_E_TOOMANYAUTH);
		ok = slim_false;
		goto end;
	}

	/* callback to input user name and password
	   if user name and password are specified, retry user name and password, otherwise do nothing */
	if (HTTPChannel_IsEnableAuthCallback(classe) && classe->fAuthCallback) {
		result = (*classe->fAuthCallback)(iself->fSelf, target, type, &challenge_ss, &realm_ss, 
					iself->fURL, proxy_host, proxy_port, classe->fAuthCallbackAux);
		switch (result) {
		case SLIM_E_OK:
			iTHTTPChannel_SetWaitforAuthDialog(iself, slim_true);
			iTHTTPChannel_SetSkipContent(iself, slim_true);
			iTHTTPChannel_SetAuthRetry(iself, slim_true);
			THTTPStream_SuspendTimer(iself->fStream);
			ok = slim_true;
			break;
		case SLIM_HTTP_E_AUTH_IGNORED:
			ok = slim_true;
			break;
		default:
			/* SLIM_E_NOMEM, SLIM_HTTP_E_AUTH_UNKNOWN */
			iTHTTPChannel_SetErrorCode(iself, result);
			ok = slim_false;
			break;
		}
	} else {
		ok = slim_false;
	}

end:
	if (proxy_host)
		TFixedString_Delete(proxy_host);
	return ok;
}

static slim_bool
iTHTTPChannel_CheckRedirect(iTHTTPChannel *iself, slim_char *in_header)
{
	THTTPChannelClass *classe;
	slim_int status_code, ofs, len, err;
	TURLString new_url;
	slim_int result;
	slim_bool same_origin;

	/* check redirect or not */
	classe = iTHTTPChannel_GetClass(iself);
	status_code = iself->fStatusCode;
	if ((status_code == SLIM_HTTP_CODE_Moved_Permanently) ||	/* 301 */
		(status_code == SLIM_HTTP_CODE_Found) ||				/* 302 */
		(status_code == SLIM_HTTP_CODE_See_Other) ||			/* 303 */
		(status_code == SLIM_HTTP_CODE_Temporary_Redirect)) {	/* 307 */
		if (!HTTPChannel_IsPassSessionAuthToNext(classe)) {
			TContentSpec_ClearAuth(iself->fContentSpec);
		}
		if (THTTPStream_GetHeaderSS(iself->fStream, SLIM_TKID_HPHDR_Location_, &ofs, &len)) {
			/*
				Location = "Location" ":" absoluteURI

				where
		 			absoluteURI = scheme ":" ( hier_part | opaque_part )
					scheme = alpha *( alpha | digit | "+" | "-" | "." )

				therefore, strlen(sbsoluteURI) > 0
			*/
			if (len > 0) {
				/* check redirect count */
				if (!TContentSpec_CheckRedirectCount(iself->fContentSpec)) {
					/* WARNING page. too many redirection */
					iTHTTPChannel_SetErrorCode(iself, SLIM_CONTENT_E_TOOMANYREDIRECT);
					return slim_false;
				}

				/* set new url to validator (specified by Location header) for redirection */
				/* and mark iself as need to redirect */
				err = URLString_MakeEscapedAbsURL(iself->fURL, in_header + ofs, len, 
						SLIM_CHARSET_US_ASCII, SLIM_CHARSET_US_ASCII, /* Ugh!: only ascii... */
						iself->fBase.fClass->fURLSchemeInfoClass, &new_url, slim_nil);
				if (err != SLIM_E_OK)	/* Ugh!: there is no way to distinguish NOMEM or INVAL */
					return slim_false;

				/* check origins */
				same_origin = TURLString_CompareUS(iself->fURL, new_url,
					SLIM_URLSS_CMP_SCHEME | SLIM_URLSS_CMP_HOST|SLIM_URLSS_CMP_PORT);
				if (TContentSpec_IsXMLHttpRequest(iself->fContentSpec) && !same_origin) {
					TURLString_Delete(new_url);
					/*
					 * set SLIM_HTTP_E_REDIRECT_SOP and handle it in TXMLHttpReqInfo_Progress()
					 * if you want to throw a security exception
					 */
					iTHTTPChannel_SetErrorCode(iself, SLIM_HTTP_E_REDIRECT_FORMAT);
					return slim_false;
				}

				/* callback */
				if (HTTPChannel_IsEnableRedirectCallback(classe) && classe->fRedirectCallback) {
					result = (*classe->fRedirectCallback)(iself->fSelf, status_code, iTHTTPChannel_By(iself), 
								iself->fMethod, iself->fURL, new_url, classe->fRedirectCallbackAux);
				} else {
					result = SLIM_E_OK;
				}

				if (result != SLIM_E_OK) {
					TURLString_Delete(new_url);
					switch (result) {
					case SLIM_E_WOULDBLOCK:
						iTHTTPChannel_SetWaitforRedirectDialog(iself, slim_true);
						THTTPStream_SuspendTimer(iself->fStream);
						/* fall through */
					case SLIM_HTTP_E_REDIRECT_IGNORED:
						break;
					default:
						/* SLIM_E_NOMEM, SLIM_HTTP_E_REDIRECT_FORMAT */
						iTHTTPChannel_SetErrorCode(iself, result);
						return slim_false;
					}
				} else {
					/* automatic redirection */
					if (status_code != SLIM_HTTP_CODE_Temporary_Redirect) {
						/* for compatibility with other browsers. */
						/* POST -> GET, if the status code isn't 307. */
						TContentSpec_SetMethod(iself->fContentSpec, SLIM_CONTENT_METHOD_GET);
						iself->fMethod = SLIM_CONTENT_METHOD_GET;
						if (TContentSpec_PostData(iself->fContentSpec)) {
							TContentSpec_SetPostData(iself->fContentSpec, slim_nil);
							iself->fPostDataLen = -1;
						}
					}
					TContentSpec_SetRedirectURL(iself->fContentSpec, new_url);
					iTHTTPChannel_SetRedirect(iself, slim_true);
					iTHTTPChannel_SetSkipContent(iself, slim_true);
					SLIM_DP_CHANNEL(iself, ("---- Redirection ----"));
				}
			} else {
				iTHTTPChannel_SetErrorCode(iself, SLIM_HTTP_E_REDIRECT_FORMAT);
				return slim_false;
			}
		} else {
			/* there is no Location header field, do not redirect */
			iTHTTPChannel_SetErrorCode(iself, SLIM_HTTP_E_REDIRECT_FORMAT);
			return slim_false;
		}
	}
	return slim_true;
}

static slim_int
iTHTTPChannel_CheckFinishReceiveHeader(iTHTTPChannel *iself, slim_int in_result)
{
	THTTPStream stream;
	slim_int poll, err;
	slim_short status_code;
	TContentSpec spec;
	TContentClass *content_class;
	THTTPChannelClass *classe;

	classe = iTHTTPChannel_GetClass(iself);
	stream = iself->fStream;
	poll = in_result;

	/* this is the first time of process received header, and header is received (ready to copy) */
	if (iTHTTPChannel_IsCheckHeader(iself) || !THTTPStream_IsHeaderReceived(stream))
		return poll;

	spec = iself->fContentSpec;
	content_class = TContentSpec_Class(spec);

	SLIM_ASSERT_TYPE(iself->fStatusCode, slim_short);
	SLIM_ASSERT_TYPE(status_code, slim_short);
	iself->fStatusCode = status_code = (slim_short)THTTPStream_GetStatusCode(stream);
	TContentSpec_SetStatusCode(spec, status_code);

	/* check use-cache and not-modified or partial content */
	if (iTHTTPChannel_IsValidating(iself) &&
		((status_code == SLIM_HTTP_CODE_Not_Modified) ||
		 (status_code == SLIM_HTTP_CODE_Partial_Content))) {
		/* get header and content from cache, and use it . partial content is append to cached content */

		if (status_code == SLIM_HTTP_CODE_Not_Modified) {
			SLIM_DP_CHANNEL(iself, ("NOT_MODIFIED"));
			iTHTTPChannel_SetSkipContent(iself, slim_true);
			TContentSpec_SetCacheType(spec, iself->fCacheType);
			/* Ugh!: it's a dirty trick...
				delay unsticking and reliazing
				until finish to skip a whole of response-body, 
				in order to avoid size limit checking trap */
		} else if (status_code == SLIM_HTTP_CODE_Partial_Content) {
			SLIM_DP_CHANNEL(iself, ("PARTIAL_CONTENT, clear SetValidating and Unstick"));
			iTHTTPChannel_SetValidating(iself, slim_false);
			if (!iTHTTPChannel_ReadValidatedCache(iself))
				return SLIM_POLL_ERROR;
		}
	} else {
		/* copy header data to fHeader */
		slim_vhandle h;
		slim_char *header;
		slim_int ofs, len;
		slim_time current_time;
		TString header_str;
		TCertList cert_list;
		TContentCoreSpecInfo info;
		
		/* reset Validating, if necessary */
		if (iTHTTPChannel_ResetValidating(iself)) {
			switch (status_code) {
			case SLIM_HTTP_CODE_Unauthorized:
			case SLIM_HTTP_CODE_Proxy_Authentication_Required:
				iTHTTPChannel_SetSkipCacheMaintenance(iself, slim_true);
				break;
			default:
				if (!iTHTTPChannel_WritingCacheIsInhibited(iself)) {
					SLIM_DP_CHANNEL(iself, ("Delete sticked cached data (new content will be written in memory)"));
					(*classe->fDeleteCacheProc)(iself);
				}
				break;
			}
		}

		TContentSpec_SetPartial(spec, slim_true);

		if (THTTPStream_GetFlag(stream) & SLIM_HTTP_STREAM_FLAG_CONTENT_ENCODED) {
			iTHTTPChannel_SetContentEncoded(iself, slim_true);
		}

		/* copy header data to fHeader */
		h = THTTPStream_GetResponseHeader(stream);
		if (h == slim_nil) {
			poll = SLIM_POLL_ERROR;
			goto no_header;
		}
		header = slim_vhandle_lock(h);
		SLIM_FROM_PUSH(SLIM_CONTENT_FROM_THTTPCHANNEL);
		header_str = String_NewSS(header, THTTPStream_GetResponseHeaderLength(stream));
		SLIM_FROM_POP();
		if (header_str == slim_nil) {
			poll = SLIM_POLL_ERROR;
			goto unlock_header;
		}
		TContentSpec_SetHeader(spec, header_str);

		/* make cert list */
		cert_list = THTTPStream_MakeCertList(iself->fStream);
		TContentSpec_SetCertList(spec, cert_list);

		/* set time */
		if (slim_time_currenttime(&current_time))
			TContentSpec_SetTime(spec, &current_time);

		/* interpret validators, expires, cache-control */
		TContentCoreSpecInfo_Initialize(&info);
		err = TContentCoreSpecInfo_ReadHTTPHeader(&info, TContentSpec_Header(spec),
			&current_time, classe->fDefaultCacheExpirePeriod, content_class->fFlag);
		if (err == SLIM_E_OK)
			TContentSpec_RobContentCoreSpecInfo(spec, &info);
		TContentCoreSpecInfo_Finalize(&info);
		if (err != SLIM_E_OK) {
			poll = SLIM_POLL_ERROR;
			goto unlock_header;
		}
		
		/* get accept-range */
		iTHTTPChannel_SetAcceptRangesBytes(iself, slim_false);
		if (THTTPStream_GetHeaderSS(stream, SLIM_TKID_HPHDR_Accept_Ranges_, &ofs, &len))
			if (slim_ss_istreq_ss(header + ofs, len, SLIM_TKNAM_HPSTR_bytes, SLIM_TKLEN_HPSTR_bytes))
				iTHTTPChannel_SetAcceptRangesBytes(iself, slim_true);

		/* check authentication or not */
		if (!iTHTTPChannel_CheckAuthenticate(iself, header)) {
			poll = SLIM_POLL_ERROR;
			goto unlock_header;
		}

		/* check redirect or not */
		if (!iTHTTPChannel_CheckRedirect(iself, header)) {
			poll = SLIM_POLL_ERROR;
			goto unlock_header;
		}

		/* reset content */
		if (status_code == SLIM_HTTP_CODE_Reset_Content)
			iTHTTPChannel_SetSkipContent(iself, slim_true);

	unlock_header:
		slim_vhandle_unlock(h);
	}

no_header:
	iTHTTPChannel_SetCheckHeader(iself, slim_true);
	/* callback header received */
	if (classe->fHeaderReceivedCallback)
		poll = classe->fHeaderReceivedCallback(iself, poll, classe->fHeaderReceivedCallbackAux);
	return poll;
}

static slim_int
iTHTTPChannel_CheckRedirectAuth(iTHTTPChannel *iself)
{
	/* check redirection, delete old HTTP stream, and create new one */
	if (iTHTTPChannel_IsRedirect(iself)) {
		HTTP_CHANNEL_STATS_INC_REDIRECTS(iTHTTPChannel_GetClass(iself));
		goto retry;
	}

	/* check authentication, delete old HTTP stream, and create new one */
	if (iTHTTPChannel_IsAuthRetry(iself)) {
		TURLString new_url;
		HTTP_CHANNEL_STATS_INC_AUTH_RETRIES(iTHTTPChannel_GetClass(iself));
		/* re-create all of request. (use more time and resource than change only Authorization field)	*/
		/* if you want to reduce time and resource, try to change only Authorization field in fRequest	*/
		SLIM_FROM_PUSH(SLIM_CONTENT_FROM_THTTPCHANNEL);
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
		SLIM_ASSERT(iself->fURL != slim_nil);
#endif
		new_url = URLString_NewUS(iself->fURL);
		SLIM_FROM_POP();
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
		if (!new_url)
			return SLIM_POLL_ERROR;
#endif
		TContentSpec_SetRedirectURL(iself->fContentSpec, new_url);
		iTHTTPChannel_SetRedirect(iself, slim_true);
		goto retry;
	}

	return SLIM_POLL_DONE;

 retry:
	/* reset Validating, if necessary */
	iTHTTPChannel_ResetValidating(iself);
	return SLIM_POLL_BREAK | SLIM_CONTENT_SIGREOPEN;
}

static slim_int
iTHTTPChannel_PrepareAuthInfo(iTHTTPChannel *iself)
{
	slim_int result, type;
	THTTPChannelClass *channel_class;
	THTTPAuthInfo info;
	TURLString proxy_url;
	iTContentSpec *ispec;

	result = SLIM_E_OK;
	channel_class = iTHTTPChannel_GetClass(iself);

	THTTPAuthInfo_Tidy(&info, slim_true);

	ispec = TContentSpec_Lock(iself->fContentSpec);
	if (ispec->fPageAuth == slim_nil) {
		if (channel_class->fFetchAuthInfoProc != slim_nil) {
			/* Fetch auth info from external database */
			result = (*channel_class->fFetchAuthInfoProc)(iself->fURL, &type, &info, channel_class->fExternalAuthDB);
			if (result == SLIM_E_OK) {
				result = HTTPStream_SetUserPassByInfo(&channel_class->fStreamClass, 
							SLIM_HTTP_AUTH_TARGET_PAGE, iself->fURL, type, &info);
				THTTPAuthInfo_Tidy(&info, slim_false);
			} else if (result == SLIM_E_NOTFOUND) {
				HTTPStream_InvalidateAuthInfo(&channel_class->fStreamClass, iself->fURL);
				result = SLIM_E_OK;
			}
		}
	} else if (TContentAuth_IsAvail(ispec->fPageAuth)) {
		/* Use session auth info */
		result = iTHTTPChannel_AddSessionAuthInfo(iself, ispec->fPageAuth);
		TContentAuth_Delete(ispec->fPageAuth);
		ispec->fPageAuth = slim_nil;
	}
	TContentSpec_Unlock(iself->fContentSpec);
	if (result != SLIM_E_OK)
		return result;

	if (!HTTPStream_IsUseProxy(&channel_class->fStreamClass))
		return SLIM_E_OK;
	result = HTTPStream_MakeProxyURL(&channel_class->fStreamClass, TURLString_IsHTTP(iself->fURL), &proxy_url);
	if (result == SLIM_E_NOTFOUND)
		return SLIM_E_OK;
	if (result != SLIM_E_OK)
		return result;
	ispec = TContentSpec_Lock(iself->fContentSpec);
	if (ispec->fProxyAuth == slim_nil) {
		if (channel_class->fFetchAuthInfoProc != slim_nil) {
			/* Fetch auth info from external database */
			result = (*channel_class->fFetchAuthInfoProc)(proxy_url, &type, &info, channel_class->fExternalAuthDB);
			if (result == SLIM_E_OK) {
				result = HTTPStream_SetUserPassByInfo(&channel_class->fStreamClass, 
							SLIM_HTTP_AUTH_TARGET_PROXY, proxy_url, type, &info);
				THTTPAuthInfo_Tidy(&info, slim_false);
			} else if (result == SLIM_E_NOTFOUND) {
				HTTPStream_InvalidateAuthInfo(&channel_class->fStreamClass, proxy_url);
				result = SLIM_E_OK;
			}
		}
	} else if (TContentAuth_IsAvail(ispec->fProxyAuth)) {
		/* Use session auth info */
		result = iTHTTPChannel_AddSessionAuthInfo(iself, ispec->fProxyAuth);
		TContentAuth_Delete(ispec->fProxyAuth);
		ispec->fProxyAuth = slim_nil;
	}
	TContentSpec_Unlock(iself->fContentSpec);
	TURLString_Delete(proxy_url);

	return result;
}

static slim_int
iTHTTPChannel_Prepare(iTHTTPChannel *iself, slim_int *out_sleep)
{
	slim_int err, poll;
	TContentSpec spec;
	THTTPChannelClass *channel_class;

	*out_sleep = 0;

	err = SLIM_E_OK;
	poll = SLIM_POLL_CONTINUE;
	spec = iself->fContentSpec;
	channel_class = iTHTTPChannel_GetClass(iself);

	switch (iself->fBase.fState) {
	case SLIM_HTTP_CHANNEL_ST_CHECK_CONNECT:
		iself->fBase.fState = SLIM_HTTP_CHANNEL_ST_CREATE_STREAM;
		if (channel_class->fConnectCallback != slim_nil) {
			err = (*channel_class->fConnectCallback)(iself->fSelf, iself->fURL, iself->fMethod, TContentSpec_PostData(iself->fContentSpec),
					channel_class->fConnectCallbackAux);
			if (err != SLIM_E_OK) {
				if (err == SLIM_E_WOULDBLOCK) {
					iTHTTPChannel_SetWaitforConnectDialog(iself, slim_true);
					err = SLIM_E_OK;
				} else {
					/* it should not be connected automatically */
					/* Ugh!: show "invalid page" predefined contents */
					err = SLIM_HTTP_E_CACHE_EXPIRE;
				}
				break;
			}
		}	/* auto-connect */
		/* fall through */
	case SLIM_HTTP_CHANNEL_ST_CREATE_STREAM:
		if ((channel_class->fHTTPMaxStreams < 0) ||
			(channel_class->fHTTPMaxStreams > channel_class->fHTTPStreams)) {
			err = iTHTTPChannel_PrepareAuthInfo(iself);
			if (err != SLIM_E_OK) {
				break;
			}
			err = iTHTTPChannel_CreateHTTPStream(iself);	/* iself->fBase.fState is updated in this function */
			if (iself->fStream) {
				channel_class->fHTTPStreams++;
				if ((THTTPStream_GetFlag(iself->fStream) & SLIM_HTTP_STREAM_FLAG_CONNECT_VIA_PROXY) != 0)
					TContentSpec_SetCoreSpecFlag(spec, SLIM_CORESPEC_FLAG_VIA_PROXY, slim_true);
				else
					TContentSpec_SetCoreSpecFlag(spec, SLIM_CORESPEC_FLAG_VIA_PROXY, slim_false);
			}
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		err = SLIM_E_GENERIC;
		break;
	}

	if (err != SLIM_E_OK) {
		TContentSpec_SetErrorCode(iself->fContentSpec, err);
		poll = SLIM_POLL_ERROR;
	} else {
		/* reduce unnecessary progress if iself->fStream != slim_nil */
		if (iself->fStream == slim_nil)
			poll = SLIM_POLL_BREAK;
	}

	return poll;
}

static slim_int
iTHTTPChannel_Progress(iTHTTPChannel *iself, slim_int *out_sleep)
{
	THTTPChannelClass *channel_class;
	THTTPStream stream;
	slim_int cur_state;
	slim_int state, result, err, len;
	TContentSpec spec;
	slim_vhandle h;
	slim_time current_time;
	TContentCoreSpecInfo info;
	TContentClass *content_class;
	slim_int stream_flag;
	slim_bool retry;

retry:
	retry = slim_false;

	channel_class = iTHTTPChannel_GetClass(iself);
	stream = iself->fStream;
	spec = iself->fContentSpec;
	content_class = TContentSpec_Class(spec);
	state = THTTPStream_GetState(iself->fStream);
	len = 0;
	result = SLIM_E_WOULDBLOCK;
	err = SLIM_POLL_ERROR;

	/* state transition */
	if (state <= SLIM_HTTP_STREAM_ST_REQ_SENT) {
		slim_int req_len, req_sent;

		/* send request */
		result = THTTPStream_SendRequest(stream, out_sleep);

		/* handle result */
		switch (result) {
		case SLIM_E_WOULDBLOCK:
			err = SLIM_POLL_CONTINUE;
			break;
		case SLIM_E_IOSLEEP:
			err = SLIM_POLL_SLEEP;
			break;
		case SLIM_E_OK:
			err = SLIM_POLL_CONTINUE;
			break;
		case SLIM_HTTP_E_REQTIMEDOUT:
		case SLIM_HTTP_E_RSPTIMEDOUT:
			err = SLIM_POLL_ERROR;
			break;
		default:
			/* otherwise SLIM_POLL_ERROR */
			if (THTTPStream_GetState(stream) == SLIM_HTTP_STREAM_ST_REQ_PROXY_CONNECTING) {
				/* receive response from a proxy if using SSL with a proxy */
				iself->fStatusCode = (slim_short)THTTPStream_GetStatusCode(stream);
				TContentSpec_SetStatusCode(spec, iself->fStatusCode);
			}
			iTHTTPChannel_SetErrorCode(iself, result);
			break;
		}

		THTTPStream_GetRequestSent(iself->fStream, &req_len, &req_sent);
		TContentSpec_SetRequestSent(spec, req_len, req_sent);

		state = THTTPStream_GetState(stream);
		if (state > SLIM_HTTP_STREAM_ST_REQ_SENT) {
			SLIM_DP_CHANNEL(iself, ("iTHTTPChannel_Progress: state > SLIM_HTTP_STREAM_ST_REQ_SENT, result=%d", result));
			if (result == SLIM_E_WOULDBLOCK) {
				retry = slim_true;
			}
		}
	} else if (state <= SLIM_HTTP_STREAM_ST_RSP_HEADER_RECEIVED) {

		/* receive response header */
		result = THTTPStream_ReceiveResponse(stream, slim_nil, 0, &len, out_sleep);

		/* handle result */
		switch (result) {
		case SLIM_E_WOULDBLOCK:
			err = iTHTTPChannel_CheckFinishReceiveHeader(iself, SLIM_POLL_CONTINUE);
			break;
		case SLIM_E_IOSLEEP:
			err = iTHTTPChannel_CheckFinishReceiveHeader(iself, SLIM_POLL_SLEEP);
			break;
		case SLIM_E_OK:
			break;
		case SLIM_HTTP_E_RSPTIMEDOUT:
			err = SLIM_POLL_ERROR;
			break;
		default:
			/* otherwise SLIM_POLL_ERROR */
			iTHTTPChannel_SetErrorCode(iself, result);
			break;
		}

		state = THTTPStream_GetState(stream);
		if (state > SLIM_HTTP_STREAM_ST_RSP_HEADER_RECEIVED) {
			SLIM_DP_CHANNEL(iself, ("iTHTTPChannel_Progress: state > SLIM_HTTP_STREAM_ST_RSP_HEADER_RECEIVED, result=%d", result));
			if (result == SLIM_E_WOULDBLOCK) {
				retry = slim_true;
			}
		}
	} else if (state <= SLIM_HTTP_STREAM_ST_RSP_ENTITY_RECEIVED) {

		if (iTHTTPChannel_IsSkipContent(iself)) {
			/* skip receive content */
			result = THTTPStream_ReceiveResponse(stream, slim_nil, channel_class->fReadChunk, &len, out_sleep);

			/* handle result */
			switch (result) {
			case SLIM_E_WOULDBLOCK:
				err = SLIM_POLL_CONTINUE;
				break;
			case SLIM_E_IOSLEEP:
				err = SLIM_POLL_SLEEP;
				break;
			case SLIM_E_OK:
				if (iTHTTPChannel_IsValidating(iself) && iself->fStatusCode == SLIM_HTTP_CODE_Not_Modified) {
					SLIM_DP_CHANNEL(iself, ("NOT_MODIFIED, clear SetValidating and Unstick"));
					iTHTTPChannel_SetValidating(iself, slim_false);
					if (!iTHTTPChannel_ReadValidatedCache(iself)) {
						err = SLIM_POLL_ERROR;
						break;
					}
					/* update expires */
					slim_time_currenttime(&current_time);
					h = THTTPStream_GetResponseHeader(iself->fStream);

					TContentCoreSpecInfo_Initialize(&info);
					err = TContentCoreSpecInfo_ReadHTTPHeaderSS(&info, slim_vhandle_lock(h), THTTPStream_GetResponseHeaderLength(iself->fStream),
						&current_time, channel_class->fDefaultCacheExpirePeriod, content_class->fFlag);
					if (err == SLIM_E_OK) {
						if (info.fExpireType == SLIM_CONTENT_EXPIRE_VALID) {
							TContentSpec_SetExpires(spec, &info.fExpires);
							TContentSpec_SetExpired(spec, slim_false);
						} else if (info.fExpireType == SLIM_CONTENT_EXPIRE_MUST_REVALIDATE) {
							TContentSpec_SetRevalidate(spec);
						} else {
							/*
							 * No Expires, max-age and must-revalidate in the response headers.
							 * In this case, current value of expiration is used.
							 */
						}
					}
					TContentCoreSpecInfo_Finalize(&info);
					slim_vhandle_unlock(h);
					iTHTTPChannel_SetPersistentContent(iself, slim_true);
				} else {
					SLIM_ASSERT(!TContentSpec_IsWriteOpen(spec));
					TContentSpec_WriteOpen(spec, 0);	/* empty content */
					TContentSpec_WriteClose(spec);
				}
				err = iTHTTPChannel_CheckRedirectAuth(iself);
				break;
			case SLIM_HTTP_E_RSPTIMEDOUT:
				err = SLIM_POLL_ERROR;
				break;
			default:
				/* otherwise SLIM_POLL_DONE == ignore any communication error */
				err = iTHTTPChannel_CheckRedirectAuth(iself);
				break;
			}
		} else {
			/* receive response body */
			void *p;
			slim_int size;
			
			if (!TContentSpec_IsWriteOpen(spec)) {
				/* get content-length */
				TContentSpec_WriteOpen(spec, THTTPStream_GetContentLength(stream));
			}
			p = TContentSpec_WriteStart(spec, channel_class->fReadChunk, &size);
			if (p == slim_nil) {
				/* there is not enough memory to store content */
				TContentSpec_WriteEnd(spec, 0);
				iTHTTPChannel_SetErrorCode(iself, SLIM_E_NOMEM);
			} else {
				/* receive request */
				if (HTTPChannel_IsReadGreedy(channel_class))
					result = THTTPStream_ReceiveResponse(stream, p, size, &len, out_sleep);
				else
					result = THTTPStream_ReceiveResponse(
								stream, p, SLIM_MIN(size, channel_class->fReadChunk), &len, out_sleep);
				TContentSpec_WriteEnd(spec, len);

				/* handle result */
				switch (result) {
				case SLIM_E_WOULDBLOCK:
					/* core spec is not closed yet */
					err = SLIM_POLL_CONTINUE;
					break;
				case SLIM_E_IOSLEEP:
					/* core spec is not closed yet */
					err = SLIM_POLL_SLEEP;
					break;
				case SLIM_E_OK:
					TContentSpec_WriteClose(spec);
					stream_flag = THTTPStream_GetFlag(stream);
					if (stream_flag & SLIM_HTTP_STREAM_FLAG_CHUNKED && 
						!(stream_flag & SLIM_HTTP_STREAM_FLAG_ENCODED_GZIP ||
						  stream_flag & SLIM_HTTP_STREAM_FLAG_ENCODED_DEFLATE)) {
						/* Ugh!:
							No "Content-Length" header if "Transfer-Encoding: chunked".
							In this case, fOriginLength = -1.
							Set fOriginLength total chunk-size
							in order to distinguish "Transfer-Encoding: chunked" from 
							no "Content-Length" and no "Transfer-Encoding: chunked".
						*/
						TContentSpec_SetOriginLength(spec, THTTPStream_GetContentLength(stream));
					}
					if (TContentSpec_OriginLength(spec) < 0 || 
						TContentSpec_OriginLength(spec) == TContentSpec_CurrentLength(spec))
						TContentSpec_SetPartial(spec, slim_false);
					err = iTHTTPChannel_CheckRedirectAuth(iself);
					break;
				case SLIM_HTTP_E_RSPTIMEDOUT:
					err = SLIM_POLL_ERROR;
					break;
				default:
					/* otherwise SLIM_POLL_ERROR */
					iTHTTPChannel_SetErrorCode(iself, result);
					TContentSpec_WriteClose(spec);
				}
			}
		}

		THTTPStream_GetResponseRecv(stream, &iself->fResponseLen, &iself->fBytesRecv);
	} else {
		/* state is OBSOLETE, err = SLIM_POLL_ERROR */
	}

	/* check stream errors */
	/* Ugh!: not check SLIM_HTTP_E_XXX */
	if ((result != SLIM_E_OK) && (result != SLIM_E_WOULDBLOCK) && (result != SLIM_E_IOSLEEP))
		HTTP_CHANNEL_STATS_INC_STREAM_ERRORS(channel_class, -result);

	cur_state = THTTPStream_GetState(stream);
	if (iself->fLastSentState != cur_state) {
		/* update state */
		iself->fBase.fState = cur_state;
		iself->fLastSentState = cur_state;
		state = cur_state;
	}
	
	if (result == SLIM_HTTP_E_RSPTIMEDOUT || result == SLIM_HTTP_E_REQTIMEDOUT) {
		iTHTTPChannel_SetErrorCode(iself, result);
		err = SLIM_POLL_ERROR;	
		if (state <= SLIM_HTTP_STREAM_ST_REQ_SENT) {
			SLIM_DP_CHANNEL(iself, ("TIMEOUT SENDING REQUEST"));
			HTTP_CHANNEL_STATS_INC_TIMEOUT_SENDINGS(channel_class);
		} else if (state <= SLIM_HTTP_STREAM_ST_RSP_HEADER_RECEIVED) {
			SLIM_DP_CHANNEL(iself, ("TIMEOUT RECEIVING RESPONSE HEADER"));
			HTTP_CHANNEL_STATS_INC_TIMEOUT_RECEIVING_HEADERS(channel_class);
		} else if (state <= SLIM_HTTP_STREAM_ST_RSP_ENTITY_RECEIVED) {
			SLIM_DP_CHANNEL(iself, ("TIMEOUT RECEIVING RESPONSE ENTITY"));
			HTTP_CHANNEL_STATS_INC_TIMEOUT_RECEIVING_ENTITIES(channel_class);
		}
	}

	/* update state */
	if (state <= SLIM_HTTP_STREAM_ST_REQ_CONNECTING) {
		TContentSpec_SetChannelState(spec, SLIM_CONTENTSTATE_CONNECTING);
	} else if (state <= SLIM_HTTP_STREAM_ST_REQ_PROXY_CONNECTING) {
		;	/* do nothing */
	} else if (state <= SLIM_HTTP_STREAM_ST_REQ_SSL_HANDSHAKING) {	/* change state after ssl tunneling */
		TContentSpec_SetChannelState(spec, SLIM_CONTENTSTATE_SSLHANDSHAKING);
	} else if (state <= SLIM_HTTP_STREAM_ST_RSP_HEADER_WAITING) {
		TContentSpec_SetChannelState(spec, SLIM_CONTENTSTATE_REQUESTING);
	} else if (state <= SLIM_HTTP_STREAM_ST_RSP_HEADER_RECEIVING) {
		TContentSpec_SetChannelState(spec, SLIM_CONTENTSTATE_TRANSFERSTART);
	} else if (state <= SLIM_HTTP_STREAM_ST_RSP_ENTITY_RECEIVING) {
		TContentSpec_SetChannelState(spec, SLIM_CONTENTSTATE_TRANSFERRING);
	} else {
		if (iself->fStatusCode != SLIM_HTTP_CODE_Not_Modified)	/* Ugh!: it's dirty... */
			TContentSpec_SetChannelState(spec, SLIM_CONTENTSTATE_TRANSFERRED);
	}

	if (err == SLIM_POLL_CONTINUE && retry) {
		SLIM_DP_CHANNEL(iself, ("iTHTTPChannel_Progress: retry"));
		if (!(iTHTTPChannel_IsWaitforConnectDialog(iself) ||
			iTHTTPChannel_IsWaitforRedirectDialog(iself) ||
			iTHTTPChannel_IsWaitforAuthDialog(iself))) {
			goto retry;
		}
	}
	return err;
}

static slim_int
THTTPChannel_Progress(TContentChannel self, TContentSpec in_spec, slim_int *out_sleep)
{
	THTTPChannel channel;
	iTHTTPChannel *iself;
	slim_int result;

	channel = (THTTPChannel)self;
	iself = THTTPChannel_Lock(channel);

	*out_sleep = SLIM_INT_MAX;

	/* restore previous result for multi-use */
	if ((iself->fResult == SLIM_POLL_CONTINUE) || (iself->fResult == SLIM_POLL_SLEEP)) {
		do {
			/* check wait for dialog or not */
			if (iTHTTPChannel_IsWaitforConnectDialog(iself) ||
				iTHTTPChannel_IsWaitforRedirectDialog(iself) ||
				iTHTTPChannel_IsWaitforAuthDialog(iself)) {
				iself->fResult = SLIM_POLL_BREAK;
			} else if (iTHTTPChannel_IsPreparing(iself)) {
				/* check re-post and create stream */
				SLIM_LOG_FUNCENTER(iTHTTPChannel, Prepare, iself, (""));
				iself->fResult = iTHTTPChannel_Prepare(iself, out_sleep);
				SLIM_LOG_FUNCEXIT(("ret=%d sleep=%d", iself->fResult, *out_sleep));
			} else {
				/* if stream is allocated, progress on net */
				SLIM_LOG_FUNCENTER(iTHTTPChannel, Progress, iself, ("state=%s", slimGetHTTPStreamStateName(THTTPStream_GetState(iself->fStream))));
				iself->fResult = iTHTTPChannel_Progress(iself, out_sleep);
				SLIM_LOG_FUNCEXIT(("ret=%s state=%s sleep=%d", slimGetPollName(iself->fResult), slimGetHTTPStreamStateName(THTTPStream_GetState(iself->fStream)), *out_sleep));
				if (iself->fResult == SLIM_POLL_CONTINUE) {
					/* todo: exit from the loop only when needed */
					iself->fResult = SLIM_POLL_BREAK;
				}
			}
		} while (iself->fResult == SLIM_POLL_CONTINUE);
	}

	if (SLIM_POLL_FLAG(iself->fResult) == SLIM_POLL_SIGBIT) {
		if (!(iself->fResult & SLIM_CONTENT_SIGREOPEN)) {
			/* to be called again in the next progress */
			iself->fResult = SLIM_POLL_CONTINUE;
		}
	}

	/* if DONE or BREAK or ERROR, free stream if allocated */
	if (SLIM_POLL_FLAG(iself->fResult) != SLIM_FLAG_NONE)
		THTTPChannel_DoneAbort(channel, slim_false);

	result = iself->fResult;
	THTTPChannel_Unlock(channel);
	return result;
}

static void
THTTPChannel_Abort(TContentChannel self, TContentSpec in_spec)
{
	THTTPChannel channel;
	iTHTTPChannel *iself;

	channel = (THTTPChannel)self;
	iself = THTTPChannel_Locate(channel);
	iself->fResult = SLIM_POLL_ERROR;
	THTTPChannel_Unlocate(channel);
	THTTPChannel_DoneAbort(channel, slim_true);
}

void
THTTPChannel_MakePersistent(TContentChannel self, slim_bool in_persistent)
{
	THTTPChannel channel;
	iTHTTPChannel *iself;
	
	channel = (THTTPChannel)self;
	iself = THTTPChannel_Lock(channel);
	if (in_persistent
			&& iself->fCacheType == SLIM_HTTP_CACHE_TYPE_MEMORY
			&& !iTHTTPChannel_IsPersistentContent(iself)) {
		SLIM_ASSERT(iself->fCacheItemID != slim_nil);
		if (THTTPContentCache_MakePersistent(iTHTTPChannel_GetCacheClass(iself), (slim_pix)iself->fCacheItemID))
			iTHTTPChannel_SetPersistentContent(iself, slim_true);
	}
	if (!in_persistent) {
		iTHTTPChannel_SetPersistentContent(iself, slim_false);
		iTHTTPChannel_SetDeleteASAP(iself, slim_true);
		iTHTTPChannel_SetSkipCacheMaintenance(iself, slim_true);
	}
	THTTPChannel_Unlock(channel);
}

static void
THTTPChannel_SetCachePin(TContentChannel self, slim_bool in_pin)
{
}

slim_int
THTTPChannel_DetermineRetriever(TContentChannelClass *in_class,
								TURLString in_url, slim_int in_method, TPostData in_post_data,
								slim_int in_cache_mode, slim_int in_flag, slim_int *out_cache_type)
{
	THTTPChannelClass *classe;
	THTTPCacheKey key;
	TContentCoreSpecInfo info;
	slim_time present_time, expire_time;
	slim_int type, retriever;
	slim_opaque item_id;
	slim_bool by_history, resolve_redirect_url, cache_is_looked_up, use_cache, ok;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(&info, 0, sizeof(info));
#endif

	SLIM_STRUCT_UNINITIALIZE(info);
	classe = (THTTPChannelClass *)in_class;

	if ((in_cache_mode == SLIM_CONTENT_CACHE_NOCACHE)
		|| (in_cache_mode == SLIM_CONTENT_CACHE_NETONLY)
		|| ((in_cache_mode != SLIM_CONTENT_CACHE_CACHEONLY) &&
			(in_cache_mode != SLIM_CONTENT_CACHE_CACHEFIRST) &&
			TURLString_IsHTTPS(in_url) &&
			!HTTPChannel_IsLookupHTTPSCache(classe))) {
		/* NOCACHE or NETONLY or (Not CACHEONLY and Not CACHEFIRST and HTTPS) */
		if (out_cache_type)
			*out_cache_type = SLIM_CONTENT_CACHE_TYPE_NONE;
		return SLIM_CONTENT_RETRIEVER_CHANNEL;
	}

	/* cache lookup */
	key.fURL = in_url;
	key.fMethod = in_method;
	key.fPostData = in_post_data;
	by_history = (in_flag & SLIM_RETRIEVER_FLAG_BY_HISTORY);
	resolve_redirect_url = (in_flag & SLIM_RETRIEVER_FLAG_RESOLVE_REDIRECT_URL);
	ok = slim_false;

#ifndef SLIM_CONFIG_USE_CACHE_EXCLUSION_LIST
	if (in_flag & SLIM_RETRIEVER_FLAG_WITHOUT_CACHE) {
#else
	if ((THTTPCache_CheckExcludeByURLSuffix(classe,in_url)) || (in_flag & SLIM_RETRIEVER_FLAG_WITHOUT_CACHE))
	{
#endif	/*SLIM_CONFIG_USE_CACHE_EXCLUSION_LIST*/

		type = SLIM_CONTENT_CACHE_TYPE_NONE;
		item_id = slim_nil;
		cache_is_looked_up = use_cache = slim_false;
	} else {
		type = SLIM_CONTENT_CACHE_TYPE_HTTPCACHE;
		cache_is_looked_up = use_cache =
			(*classe->fFindCacheProc)(classe, &key, resolve_redirect_url, &type, &item_id);
		if (cache_is_looked_up) {
			ok = (*classe->fGetCoreSpecInfoProc)(classe, type, item_id, &info);
			if (!ok)
				return SLIM_E_NOMEM;
		}
	}

	if (!by_history
		&& ok
		&& in_cache_mode != SLIM_CONTENT_CACHE_CACHEONLY
		&& TContentCoreSpecInfo_IsHistoryOnly(&info))
		use_cache = slim_false;
	if (!use_cache) {
		if (in_cache_mode == SLIM_CONTENT_CACHE_CACHEONLY)
			retriever = SLIM_CONTENT_RETRIEVER_NONE;
		else
			retriever = SLIM_CONTENT_RETRIEVER_CHANNEL;
	} else {
		HTTP_CHANNEL_STATS_INC_CACHE_HITS(classe);
		TContentCoreSpecInfo_Expires(&info, &expire_time);
		if (in_cache_mode == SLIM_CONTENT_CACHE_CACHEONLY) {
			retriever = SLIM_CONTENT_RETRIEVER_CACHE;
		} else if (TContentCoreSpecInfo_IsPartial(&info)) {
			retriever = SLIM_CONTENT_RETRIEVER_VALIDATOR;
		} else if (!by_history && TContentCoreSpecInfo_ExpireType(&info) == SLIM_CONTENT_EXPIRE_MUST_REVALIDATE) {
			retriever = SLIM_CONTENT_RETRIEVER_VALIDATOR;
		} else if (in_cache_mode == SLIM_CONTENT_CACHE_CACHEFIRST) {
			retriever = SLIM_CONTENT_RETRIEVER_CACHE;
		} else if (in_cache_mode == SLIM_CONTENT_CACHE_NETFIRST_ONCE
				   && TContentCoreSpecInfo_IsValidatedPerSession(&info)) {
			retriever = SLIM_CONTENT_RETRIEVER_CACHE;
		} else if (in_cache_mode == SLIM_CONTENT_CACHE_REVALIDATE) {
			retriever = SLIM_CONTENT_RETRIEVER_VALIDATOR;
		} else if (TContentCoreSpecInfo_IsExpired(&info)) {
			retriever = SLIM_CONTENT_RETRIEVER_VALIDATOR;
		} else if (TContentCoreSpecInfo_ExpireType(&info) != SLIM_CONTENT_EXPIRE_VALID) {
			/* expiration time is not specified */
			retriever = SLIM_CONTENT_RETRIEVER_VALIDATOR;
		} else if (slim_time_currenttime(&present_time)
				   && slim_time_cmp_less_than_equal(&present_time, &expire_time)) {
			/* not expired */
			retriever = SLIM_CONTENT_RETRIEVER_CACHE;
		} else {
			/* expired */
			retriever = SLIM_CONTENT_RETRIEVER_VALIDATOR;
		}
	}

	if (in_method == SLIM_CONTENT_METHOD_POST && retriever == SLIM_CONTENT_RETRIEVER_VALIDATOR)
		retriever = SLIM_CONTENT_RETRIEVER_CHANNEL;

	if (out_cache_type) {
		if (retriever == SLIM_CONTENT_RETRIEVER_CHANNEL
			|| retriever == SLIM_CONTENT_RETRIEVER_NONE) {
			*out_cache_type = SLIM_CONTENT_CACHE_TYPE_NONE;
		} else {
			*out_cache_type = type;
		}
	}

	if (cache_is_looked_up)
		(*classe->fTidyCoreSpecInfoProc)(classe, type, item_id, &info);
	return retriever;
}

static void
THTTPChannel_SyncPersistentInfo(TContentChannelClass *in_class)
{
	THTTPContentCache_SyncL2CacheInfo(&((THTTPChannelClass*)in_class)->fCache);
}

slim_bool
HTTPChannel_FindCache(THTTPChannelClass *in_class, THTTPCacheKey *in_key,
					  slim_bool in_resolve_redirect_url,
					  slim_int *inout_cache_type, slim_opaque *out_cache_item_id)
{
	slim_pix pix;

	switch (*inout_cache_type & SLIM_CONTENT_CACHE_TYPE_MASK) {
	case SLIM_CONTENT_CACHE_TYPE_HTTPCACHE:
		pix = THTTPContentCache_Find(&in_class->fCache, in_resolve_redirect_url, in_key, inout_cache_type);
		if (out_cache_item_id)
			*out_cache_item_id = (slim_opaque)pix;
		return (pix == slim_pix_nil) ? slim_false : slim_true;
	default:
		if (out_cache_item_id)
			*out_cache_item_id = slim_nil;
		return slim_false;
	}
}

slim_bool
HTTPChannel_GetCoreSpecInfo(THTTPChannelClass *in_class, slim_int in_cache_type,
							slim_opaque in_cache_item_id, TContentCoreSpecInfo *out_info)
{
	switch (in_cache_type & SLIM_CONTENT_CACHE_TYPE_MASK) {
	case SLIM_CONTENT_CACHE_TYPE_HTTPCACHE:
		THTTPContentCache_GetCoreSpecInfo(&in_class->fCache,
			in_cache_type, (slim_pix)in_cache_item_id, out_info);
		return slim_true;
	default:
		SLIM_ASSERT(slim_false);
		return slim_true;
	}
}

void
HTTPChannel_TidyCoreSpecInfo(THTTPChannelClass *in_class, slim_int in_cache_type,
							 slim_opaque in_cache_item_id, TContentCoreSpecInfo *in_info)
{
	switch (in_cache_type & SLIM_CONTENT_CACHE_TYPE_MASK) {
	case SLIM_CONTENT_CACHE_TYPE_HTTPCACHE:
		/* DO NOT free CoreSpecInfo because it is shallow-copied */
		return;
	default:
		SLIM_ASSERT(slim_false);
		return;
	}
}

slim_bool
iTHTTPChannel_UseOrStickCache(iTHTTPChannel *iself, slim_int in_delta, slim_bool *out_stick)
{
	THTTPContentCache *cache;
	THTTPCacheKey key;

	switch (iself->fCacheType & SLIM_CONTENT_CACHE_TYPE_MASK) {
	case SLIM_CONTENT_CACHE_TYPE_HTTPCACHE:
		cache = iTHTTPChannel_GetCacheClass(iself);
		if (iself->fCacheType == SLIM_HTTP_CACHE_TYPE_MEMORY) {
			if (out_stick != slim_nil) {
				*out_stick = slim_false;
			}
			SLIM_ASSERT(iself->fCacheItemID != slim_nil);
			THTTPContentCache_Use(cache, (slim_pix)iself->fCacheItemID, in_delta);
			return slim_true;
		} else {
			if (out_stick != slim_nil) {
				*out_stick = slim_true;
			}
			key.fURL = iself->fURL;
			key.fMethod = iself->fMethod;
			key.fPostData = TContentSpec_PostData(iself->fContentSpec);
			return THTTPContentCache_Stick(cache, &key, in_delta, iTHTTPChannel_IsDoingHistory(iself));
		}
	default:
		if (out_stick != slim_nil) {
			*out_stick = slim_false;
		}
		return slim_false;
	}
}

slim_int
iTHTTPChannel_ReadCache(iTHTTPChannel *iself, slim_bool in_resolve_redirect_url, slim_bool in_validated)
{
	THTTPContentCache *cache;
	THTTPCacheKey key;
	slim_int err;
	slim_pix memory_pix;

	switch (iself->fCacheType & SLIM_CONTENT_CACHE_TYPE_MASK) {
	case SLIM_CONTENT_CACHE_TYPE_HTTPCACHE:
		cache = iTHTTPChannel_GetCacheClass(iself);
		if (iself->fCacheType == SLIM_HTTP_CACHE_TYPE_MEMORY) {
			SLIM_ASSERT(iself->fCacheItemID != slim_nil);
			memory_pix = (slim_pix)iself->fCacheItemID;
			SLIM_DP_CHANNEL(iself, ("share content in memory"));
			THTTPContentCache_Read(cache, memory_pix, iself->fContentSpec, in_resolve_redirect_url);
			err = SLIM_E_OK;
		} else {
			SLIM_DP_CHANNEL(iself, ("use cached content"));
			key.fURL = iself->fURL;
			key.fMethod = iself->fMethod;
			key.fPostData = TContentSpec_PostData(iself->fContentSpec);
			err = THTTPContentCache_Realize(cache, &key, &memory_pix, iself->fContentSpec, in_resolve_redirect_url);
			if (memory_pix) {
				iself->fCacheType = SLIM_HTTP_CACHE_TYPE_MEMORY;
				iself->fCacheItemID = (slim_opaque)memory_pix;
			}
		}
		break;
	default:
		err = SLIM_E_NOTFOUND;
		break;
	}
	if (err == SLIM_E_OK && in_validated)
		TContentSpec_SetValidatedPerSession(iself->fContentSpec, slim_true);
	return err;
}

slim_int
iTHTTPChannel_DeleteCache(iTHTTPChannel *iself)
{
	THTTPContentCache *cache;
	THTTPCacheKey key;

	switch (iself->fCacheType & SLIM_CONTENT_CACHE_TYPE_MASK) {
	case SLIM_CONTENT_CACHE_TYPE_HTTPCACHE:
		cache = iTHTTPChannel_GetCacheClass(iself);
		key.fURL = iself->fURL;
		key.fMethod = iself->fMethod;
		key.fPostData = TContentSpec_PostData(iself->fContentSpec);
		THTTPContentCache_Delete(cache, &key);
		return SLIM_E_OK;
	default:
		return SLIM_E_GENERIC;
	}
}

/* API */

/* HTTPChannel Class Method */
slim_bool
HTTPChannel_Initialize(THTTPChannelClass *in_class, TMIMEInfoClass *in_mime_class, TURLSchemeInfoClass *in_scheme_class)
{
	SLIM_ENTER(HTTPChannel_Initialize);
	slim_memset(in_class, 0, sizeof(THTTPChannelClass));

	ContentChannel_Initialize(&in_class->fBase, in_mime_class, in_scheme_class);

	/* Override */
	in_class->fBase.fNewProc = HTTPChannel_New;
	in_class->fBase.fDeleteProc = THTTPChannel_Delete;
	in_class->fBase.fProgressProc = THTTPChannel_Progress;
	in_class->fBase.fAbortProc = THTTPChannel_Abort;
	in_class->fBase.fMakePersistentProc = THTTPChannel_MakePersistent;
	in_class->fBase.fSetCachePinProc = THTTPChannel_SetCachePin;
	in_class->fBase.fDetermineRetrieverProc = THTTPChannel_DetermineRetriever;
	in_class->fBase.fSyncPersistentInfoProc = THTTPChannel_SyncPersistentInfo;

	in_class->fContentClass = slim_nil;	/* Ugh!: */
	in_class->fReadChunk = SLIM_HTTP_CHANNEL_DEFAULT_READ_CHUNK;
	in_class->fVersion = SLIM_HTTP_CHANNEL_DEFAULT_VERSION;
	SLIM_FROM_PUSH(SLIM_CONTENT_FROM_THTTPCHANNEL);
	in_class->fAuxHeader = String_NewCS(SLIM_HTTP_CHANNEL_DEFAULT_AUX_HEADER);
	in_class->fDefaultCacheExpirePeriod = -1; /* none */
	SLIM_FROM_POP();
	if (in_class->fAuxHeader == slim_nil)
		goto error_exit;

	in_class->fConnectCallback = slim_nil;	/* default skip connecting by automatically */
	in_class->fRedirectCallback = slim_nil;	/* default redirect automatically */
	in_class->fAuthCallback = slim_nil;	/* default skip authentication */
	in_class->fHeaderReceivedCallback = slim_nil;	/* default no notification */
	in_class->fOnDeleteCallback = slim_nil;
	in_class->fSSLFlag = SLIM_HTTP_CHANNEL_DEFAULT_SSL_FLAG;
	in_class->fHTTPMaxStreams = -1; /* infinite */
	in_class->fHTTPStreams = 0;

	in_class->fFindCacheProc = HTTPChannel_FindCache;
	in_class->fGetCoreSpecInfoProc = HTTPChannel_GetCoreSpecInfo;
	in_class->fTidyCoreSpecInfoProc = HTTPChannel_TidyCoreSpecInfo;
	in_class->fUseOrStickCacheProc = iTHTTPChannel_UseOrStickCache;
	in_class->fReadCacheProc = iTHTTPChannel_ReadCache;
	in_class->fDeleteCacheProc = iTHTTPChannel_DeleteCache;
	in_class->fCacheMaintenanceProc = iTHTTPChannel_CacheMaintenance;
	in_class->fCacheProgressProc = HTTPChannel_CacheProgress;

	in_class->fFetchAuthInfoProc = slim_nil;

	HTTPChannel_SetPipeline(in_class, SLIM_HTTP_CHANNEL_DEFAULT_PIPELINE);
	HTTPChannel_SetReadGreedy(in_class, slim_true);
	HTTPChannel_SetLookupHTTPSCache(in_class, SLIM_HTTP_CHANNEL_DEFAULT_LOOKUP_HTTPS_CACHE);
	HTTPChannel_SetEnableRedirectCallback(in_class, SLIM_HTTP_CHANNEL_DEFAULT_REDIRECT_CB);
	HTTPChannel_SetEnableAuthCallback(in_class, SLIM_HTTP_CHANNEL_DEFAULT_AUTH_CB);

	if (!THTTPContentCache_Initialize(&in_class->fCache))
		goto error_exit;
	/* set default L2 cache directory */
	if (THTTPContentCache_ChangeL2CacheDir(
			&in_class->fCache, SLIM_HTTP_L2CACHE_DEFAULT_DIR_NAME, slim_strlen(SLIM_HTTP_L2CACHE_DEFAULT_DIR_NAME)) != SLIM_E_OK) {
		THTTPContentCache_Finalize(&in_class->fCache);
		goto error_exit;
	}

	if (!HTTPStream_Initialize(HTTPChannel_StreamClass(in_class))) {
		THTTPContentCache_Finalize(&in_class->fCache);
		goto error_exit;
	}
	/* if you want to override stream peer funciton, set function pointer to	*/
	/*  HTTPChannel_StreamClass(in_class)->fStreamPool.fTCP...Peer after call this api		*/

#ifdef SLIM_CONFIG_HTTP_CHANNEL_DEBUG
	in_class->fPrintfProc = slim_nil;
#endif /* SLIM_CONFIG_HTTP_CHANNEL_DEBUG */

#ifdef SLIM_CONFIG_HTTP_CHANNEL_RECORD_STATS
	{
		slim_int i;
		in_class->fStats.fChannels = 0;
		in_class->fStats.fCacheHits = 0;
		in_class->fStats.fRedirects = 0;
		in_class->fStats.fAuthRetries = 0;
		for (i=0; i<SLIM_HTTP_ERROR_MAX; i++)
			in_class->fStats.fStreamErrors[i] = 0;
		in_class->fStats.fTimeoutSendings = 0;
		in_class->fStats.fTimeoutReceivingHeaders = 0;
		in_class->fStats.fTimeoutReceivingEntities = 0;
		in_class->fStats.fPartialContents = 0;
	}
#endif /* SLIM_CONFIG_HTTP_CHANNEL_RECORD_STATS */

#ifdef SLIM_CONFIG_USE_CACHE_EXCLUSION_LIST
	TSpecList_Initialize(&in_class->fExcludedList, sizeof(TString));
#endif /* SLIM_CONFIG_USE_CACHE_EXCLUSION_LIST*/

	return slim_true;

 error_exit:
	if (in_class->fAuxHeader)
		TString_Delete(in_class->fAuxHeader);
	return slim_false;
}

void
HTTPChannel_SetConnectCallback(THTTPChannelClass *in_class, THTTPChannel_ConnectCallback in_cb, slim_opaque in_aux)
{
	SLIM_ENTER(HTTPChannel_SetConnectCallback);
	in_class->fConnectCallback = in_cb;
	in_class->fConnectCallbackAux = in_aux;
}

void
HTTPChannel_SetRedirectCallback(THTTPChannelClass *in_class, THTTPChannel_RedirectCallback in_cb, slim_opaque in_aux)
{
	SLIM_ENTER(HTTPChannel_SetRedirectCallback);
	in_class->fRedirectCallback = in_cb;
	in_class->fRedirectCallbackAux = in_aux;
}

void
HTTPChannel_SetAuthCallback(THTTPChannelClass *in_class, THTTPChannel_AuthCallback in_cb, slim_opaque in_aux)
{
	SLIM_ENTER(HTTPChannel_SetAuthCallback);
	in_class->fAuthCallback = in_cb;
	in_class->fAuthCallbackAux = in_aux;
}

void
HTTPChannel_SetHeaderReceivedCallback(THTTPChannelClass *in_class, THTTPChannel_HeaderReceivedCallback in_cb, slim_opaque in_aux)
{
	SLIM_ENTER(HTTPChannel_SetHeaderReceivedCallback);
	in_class->fHeaderReceivedCallback = in_cb;
	in_class->fHeaderReceivedCallbackAux = in_aux;
}

void
HTTPChannel_Finalize(THTTPChannelClass *in_class)
{
	SLIM_ENTER(HTTPChannel_Finalize);
	THTTPContentCache_Finalize(&in_class->fCache);
	HTTPStream_Finalize(HTTPChannel_StreamClass(in_class));
	if (in_class->fAuxHeader)
		TString_Delete(in_class->fAuxHeader);
	ContentChannel_Finalize(&in_class->fBase);
}

void
HTTPChannel_SetFetchAuthInfoProc(THTTPChannelClass *in_class, HTTPChannel_FetchAuthInfoProc in_proc, slim_opaque in_aux)
{
	in_class->fFetchAuthInfoProc = in_proc;
	in_class->fExternalAuthDB = in_aux;
}

/* method */
void
THTTPChannel_ConfirmRedirectDialog(THTTPChannel self, slim_int in_method, TURLString in_new_url)
{
	iTHTTPChannel *iself;
	TContentSpec spec;
	TURLString url;

	SLIM_ENTER(THTTPChannel_ConfirmRedirectDialog);

#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
	SLIM_ASSERT(in_new_url != slim_nil);
#endif
	url = URLString_NewUS(in_new_url);
	iself = THTTPChannel_Lock(self);
	spec = iself->fContentSpec;
	iself->fMethod = in_method;
	TContentSpec_SetMethod(spec, in_method);
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
	iTHTTPChannel_SetWaitforRedirectDialog(iself, slim_false);
	TContentSpec_SetRedirectURL(spec, url);
	if (in_method != SLIM_CONTENT_METHOD_POST && TContentSpec_PostData(spec)) {
		TContentSpec_SetPostData(spec, slim_nil);
		iself->fPostDataLen = -1;
	}
	iTHTTPChannel_SetRedirect(iself, slim_true);
	iTHTTPChannel_SetSkipContent(iself, slim_true);
#else
	if (url) {
		iTHTTPChannel_SetWaitforRedirectDialog(iself, slim_false);
		TContentSpec_SetRedirectURL(spec, url);
		if (in_method != SLIM_CONTENT_METHOD_POST && TContentSpec_PostData(spec)) {
			TContentSpec_SetPostData(spec, slim_nil);
			iself->fPostDataLen = -1;
		}
		iTHTTPChannel_SetRedirect(iself, slim_true);
		iTHTTPChannel_SetSkipContent(iself, slim_true);
	} else {
		iTHTTPChannel_SetErrorCode(iself, SLIM_E_NOMEM);
		iTHTTPChannel_SetWaitforRedirectDialog(iself, slim_false);
		iself->fResult = SLIM_POLL_ERROR;
	}
#endif
	if (iself->fStream != slim_nil) {
		/* iself->fStream is euqal to slim_nil if a pane has been already aborted 
			by user cancel, history back/forw and etc... */
		THTTPStream_ResumeTimer(iself->fStream);
	}
	THTTPChannel_Unlock(self);
}

void
THTTPChannel_AbortRedirectDialog(THTTPChannel self)
{
	iTHTTPChannel *iself;

	SLIM_ENTER(THTTPChannel_AbortRedirectDialog);

	iself = THTTPChannel_Lock(self);
	iTHTTPChannel_SetErrorCode(iself, SLIM_HTTP_E_REDIRECT_CANCELED);
	iTHTTPChannel_SetWaitforRedirectDialog(iself, slim_false);
	if (iself->fStream != slim_nil) {
		/* iself->fStream is euqal to slim_nil if a pane has been already aborted 
			by user cancel, history back/forw and etc... */
		THTTPStream_ResumeTimer(iself->fStream);
	}
	THTTPChannel_Unlock(self);
}

slim_bool
THTTPChannel_IsReposting(THTTPChannel self)
{
	iTHTTPChannel *iself;
	slim_bool repost;

	SLIM_ENTER(THTTPChannel_IsReposting);

	iself = THTTPChannel_Locate(self);
	if (iself->fMethod == SLIM_HTTP_METHOD_POST && TContentSpec_PostData(iself->fContentSpec) != slim_nil
		&& (iTHTTPChannel_IsDoingHistory(iself) || iTHTTPChannel_IsDoingReload(iself))) {
		repost = slim_true;
	} else {
		repost = slim_false;
	}
	THTTPChannel_Unlocate(self);
	return repost;
}

void
THTTPChannel_ConfirmConnectDialog(THTTPChannel self)
{
	iTHTTPChannel *iself;

	SLIM_ENTER(THTTPChannel_ConfirmConnectDialog);

	iself = THTTPChannel_Lock(self);
	iTHTTPChannel_SetWaitforConnectDialog(iself, slim_false);
	THTTPChannel_Unlock(self);
}

void
THTTPChannel_AbortConnectDialog(THTTPChannel self)
{
	iTHTTPChannel *iself;

	SLIM_ENTER(THTTPChannel_AbortConnectDialog);

	iself = THTTPChannel_Lock(self);
	iTHTTPChannel_SetErrorCode(iself, SLIM_HTTP_E_CACHE_EXPIRE);
	iTHTTPChannel_SetWaitforConnectDialog(iself, slim_false);
	iself->fResult = SLIM_POLL_ERROR;
	iTHTTPChannel_ResetValidating(iself);
	THTTPChannel_Unlock(self);
}

void
THTTPChannel_ConfirmAuthDialogX(THTTPChannel self, slim_int in_type, slim_int in_target,
							   slim_split_ss *in_challenge_ss, slim_split_ss *in_realm_ss,
							   TString in_user, TString in_pass, TFixedString in_proxy_host, slim_int in_proxy_port,
							   slim_bool in_keep_user, slim_bool in_keep_pass)
{
	iTHTTPChannel *iself;

	SLIM_ENTER(THTTPChannel_ConfirmAuthDialog);
	
	iself = THTTPChannel_Lock(self);
	if (iTHTTPChannel_SetUserPass(
			iself, in_type, in_target, in_challenge_ss, in_realm_ss,
			in_user, in_pass, in_proxy_host, in_proxy_port,
			in_keep_user, in_keep_pass)) {
		iTHTTPChannel_SetWaitforAuthDialog(iself, slim_false);
	} else {
		THTTPChannel_AbortAuthDialog(self);
	}
	if (iself->fStream != slim_nil) {
		/* iself->fStream is euqal to slim_nil if a pane has been already aborted 
			by user cancel, history back/forw and etc... */
		THTTPStream_ResumeTimer(iself->fStream);
	}
	THTTPChannel_Unlock(self);
}

void
THTTPChannel_AbortAuthDialog(THTTPChannel self)
{
	iTHTTPChannel *iself;
	SLIM_ENTER(THTTPChannel_AbortAuthDialog);

	iself = THTTPChannel_Locate(self);
	iTHTTPChannel_SetWaitforAuthDialog(iself, slim_false);
	iTHTTPChannel_SetSkipContent(iself, slim_false);
	iTHTTPChannel_SetAuthRetry(iself, slim_false);
	iTHTTPChannel_SetSkipCacheMaintenance(iself, slim_false);
	if (iself->fStream != slim_nil) {
		/* iself->fStream is euqal to slim_nil if a pane has been already aborted 
			by user cancel, history back/forw and etc... */
		THTTPStream_ResumeTimer(iself->fStream);
	}
	THTTPChannel_Unlocate(self);
}

slim_bool
THTTPChannel_IsSecure(THTTPChannel self)
{
	iTHTTPChannel *iself;
	slim_bool result;

	iself = THTTPChannel_Locate(self);
	result = TContentSpec_IsSecure(iself->fContentSpec);
	THTTPChannel_Unlocate(self);
	return result;
}

slim_opaque
THTTPChannel_UserData(THTTPChannel self)
{
	iTHTTPChannel *iself;
	slim_opaque user_data;

	SLIM_ENTER(THTTPChannel_UserData);

	iself = THTTPChannel_Locate(self);
	user_data = iself->fUserData;
	THTTPChannel_Unlocate(self);

	return user_data;
}

void
THTTPChannel_SetUserData(THTTPChannel self, slim_opaque in_user_data)
{
	iTHTTPChannel *iself;

	SLIM_ENTER(THTTPChannel_SetUserData);

	iself = THTTPChannel_Locate(self);
	iself->fUserData = in_user_data;
	THTTPChannel_Unlocate(self);
}

#ifdef SLIM_CONFIG_HTTP_CHANNEL_DEBUG
void
HTTPChannel_SetDebugProc(THTTPChannelClass *in_class, void (*in_printf_proc)(char *in_format, ...))
{
	in_class->fPrintfProc = in_printf_proc;
}
#endif /* SLIM_CONFIG_HTTP_CHANNEL_DEBUG */

#ifdef SLIM_CONFIG_HTTP_CHANNEL_RECORD_STATS
void
HTTPChannel_ShowStatistic(THTTPChannelClass *in_class)
{
	THTTPChannelStatistic *pstat;
	slim_int i;
	
	SLIM_ENTER(HTTPChannel_ShowStatistic);
	pstat = &in_class->fStats;
	SLIM_DP(("\n**** HTTP CHANNEL STATISTIC begin ****"));
	SLIM_DP(("Channel         = %d", pstat->fChannels));
	SLIM_DP(("Cache Hits      = %d", pstat->fCacheHits));
	SLIM_DP(("Redirect        = %d", pstat->fRedirects));
	SLIM_DP(("AuthRetry       = %d", pstat->fAuthRetries));
	SLIM_DP(("Stream Errors"));
	for (i=0; i<SLIM_HTTP_ERROR_MAX; i++)
		if (pstat->fStreamErrors[i])
			SLIM_DP(("\tcode %2d          = %d", -i, pstat->fStreamErrors[i]));
	SLIM_DP(("Timeout Abort"));
	SLIM_DP(("\tSending          = %d", pstat->fTimeoutSendings));
	SLIM_DP(("\tReceiving Header = %d", pstat->fTimeoutReceivingHeaders));
	SLIM_DP(("\tReceiving Entity = %d", pstat->fTimeoutReceivingEntities));
	SLIM_DP(("PartialContents = %d", pstat->fPartialContents));
	SLIM_DP(("**** HTTP CHANNEL STATISTIC end ****"));
}
#endif /* SLIM_CONFIG_HTTP_CHANNEL_RECORD_STATS */

#endif /* SLIM_CONFIG_USE_HTTP */
