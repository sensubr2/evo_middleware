/*
	slim_content.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libinet.h>
#include <slim/private/token/hphdr.h>
#include <slim/private/token/hpstr.h>

/*
	Global Flag that will be set if we are in memory crisis.
	Thus it will prevent the browser to use reallocation functions during a memory crisis
*/
#ifdef STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP
extern slim_bool gInMemCrisisHandling;
#endif /* STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP */

/* declare */
static void iTContent_Init(iTContent *self);

/*
 * Content Authentication Information
 */
TContentAuth
ContentAuth_New(slim_int in_type, slim_int in_target)
{
	slim_handle obj;
	iTContentAuth *iobj;

	obj = slim_handle_zeroalloc(sizeof(iTContentAuth));
	if (obj != slim_nil) {
		iobj = (iTContentAuth *)slim_handle_locate(obj);
		iobj->fType = in_type;
		iobj->fTarget = in_target;
		slim_handle_unlocate(obj);
	}

	return (TContentAuth)obj;
}

void
TContentAuth_Delete(TContentAuth self)
{
	iTContentAuth *iself;

	iself = TContentAuth_Locate(self);
	if (iself->fChallenge != slim_nil) {
		TString_Delete(iself->fChallenge);
	}
	if (iself->fRealm != slim_nil) {
		TString_Delete(iself->fRealm);
	}
	if (iself->fUser != slim_nil) {
		TString_Delete(iself->fUser);
	}
	if (iself->fPass != slim_nil) {
		TString_Delete(iself->fPass);
	}
	if (iself->fProxyHost != slim_nil) {
		TFixedString_Delete(iself->fProxyHost);
	}
	TContentAuth_Unlocate(self);

	slim_handle_free((slim_handle)self);
}

void
TContentAuth_SetFlag(TContentAuth self, slim_int in_flag, slim_bool in_set)
{
	iTContentAuth *iself;

	iself = TContentAuth_Locate(self);
	if (in_set) {
		iself->fFlag |= in_flag;
	} else {
		iself->fFlag &= ~in_flag;
	}
	TContentAuth_Unlocate(self);
}

slim_bool
TContentAuth_SetRealm(TContentAuth self, slim_char *in_str, slim_int in_len)
{
	TString str;
	iTContentAuth *iself;

	if (in_str != slim_nil && in_len >= 0) {
		str = String_NewSS(in_str, in_len);
		if (str == slim_nil) {
			return slim_false;
		}
	} else {
		str = slim_nil;
	}

	iself = TContentAuth_Locate(self);
	if (iself->fRealm != slim_nil) {
		TString_Delete(iself->fRealm);
	}
	iself->fRealm = str;
	TContentAuth_Unlocate(self);

	return slim_true;
}

slim_bool
TContentAuth_SetChallenge(TContentAuth self, slim_char *in_str, slim_int in_len)
{
	TString str;
	iTContentAuth *iself;

	if (in_str != slim_nil && in_len > 0) {
		str = String_NewSS(in_str, in_len);
		if (str == slim_nil) {
			return slim_false;
		}
	} else {
		str = slim_nil;
	}

	iself = TContentAuth_Locate(self);
	if (iself->fChallenge != slim_nil) {
		TString_Delete(iself->fChallenge);
	}
	iself->fChallenge = str;
	TContentAuth_Unlocate(self);

	return slim_true;
}

slim_bool
TContentAuth_SetUserID(TContentAuth self, slim_char *in_str, slim_int in_len, slim_bool in_keep)
{
	TString str;
	iTContentAuth *iself;

	if (in_str != slim_nil && in_len >= 0) {
		str = String_NewSS(in_str, in_len);
		if (str == slim_nil) {
			return slim_false;
		}
	} else {
		str = slim_nil;
	}

	iself = TContentAuth_Locate(self);
	if (iself->fUser != slim_nil) {
		TString_Delete(iself->fUser);
	}
	iself->fUser = str;
	if (in_keep) {
		iself->fFlag |= SLIM_CNTAUTH_FLAG_KEEP_USERID;
	} else {
		iself->fFlag &= ~SLIM_CNTAUTH_FLAG_KEEP_USERID;
	}
	TContentAuth_Unlocate(self);

	return slim_true;
}

slim_bool
TContentAuth_SetPassword(TContentAuth self, slim_char *in_str, slim_int in_len, slim_bool in_keep)
{
	TString str;
	iTContentAuth *iself;

	if (in_str != slim_nil && in_len >= 0) {
		str = String_NewSS(in_str, in_len);
		if (str == slim_nil) {
			return slim_false;
		}
	} else {
		str = slim_nil;
	}

	iself = TContentAuth_Locate(self);
	if (iself->fPass != slim_nil) {
		TString_Delete(iself->fPass);
	}
	iself->fPass = str;
	if (in_keep) {
		iself->fFlag |= SLIM_CNTAUTH_FLAG_KEEP_PASSWD;
	} else {
		iself->fFlag &= ~SLIM_CNTAUTH_FLAG_KEEP_PASSWD;
	}
	TContentAuth_Unlocate(self);

	return slim_true;
}

slim_bool
TContentAuth_SetProxyHostPort(TContentAuth self, TFixedString in_host, slim_int in_port)
{
	TFixedString str;
	iTContentAuth *iself;

	SLIM_ASSERT(in_host != slim_nil);

	str = FixedString_NewFS(in_host);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
	if (str == slim_nil) {
		return slim_false;
	}
#endif

	iself = TContentAuth_Locate(self);
	if (iself->fProxyHost != slim_nil) {
		TFixedString_Delete(iself->fProxyHost);
	}
	iself->fProxyHost = str;
	iself->fProxyPort = in_port;
	TContentAuth_Unlocate(self);

	return slim_true;
}

/*
 * ContentRequest
 */

/* throw SLIM_E_INVAL, SLIM_E_NOMEM */
slim_int
TContentRequest_InitializeByContent(TContentRequest *self, slim_int in_flag, TContent in_content)
{
	iTContent *icont;
	TContentSpec spec;
	slim_int method, err, url_chset, frag_chset;
	TURLString url, referer;
	TString fragment;
	TContentClass *content_class;
	TPostData postdata;
	
	icont = TContent_Lock(in_content);
	spec = icont->fContentSpec;
	content_class = TContentSpec_Class(spec);
	method = TContentSpec_Method(spec);
	url = TContentSpec_URL(spec);
	postdata = TContentSpec_PostData(spec);
	fragment = icont->fFragment;
	url_chset = icont->fURLCharSet;
	frag_chset = icont->fFragmentCharSet;
	referer = TContent_RefererX(in_content);
	TContent_Unlock(in_content);

	err = TContentRequest_I18NInitializeUS(self, content_class, in_flag, method, referer, url, url_chset, in_content);
	if (err != SLIM_E_OK)
		return err;

	if(fragment){
		self->fFragment = String_NewTS(fragment);
		self->fFragmentCharSet = frag_chset;
		if(!self->fFragment){
			TContentRequest_Finalize(self);
			return SLIM_E_NOMEM;
		}
	}

	if (postdata){
		if(!TContentRequest_SetPostData(self, postdata)){
			TContentRequest_Finalize(self);
			return SLIM_E_NOMEM;
		}
	}			

	return SLIM_E_OK;
}

/* throw SLIM_E_INVAL, SLIM_E_NOMEM */
slim_int
TContentRequest_I18NInitializeSS(TContentRequest *self, TContentClass *in_content_class, slim_int in_flag,
								 slim_int in_method, TURLString in_referer_url,
								 TURLString in_base, slim_char *in_s, slim_int in_len, slim_int in_charset,
								 TContent in_referer_content)
{
	slim_int err, to_charset;
	TURLString url;

	SLIM_ASSERT(in_charset >= 0);
	if (CharSetInfo_GetLangSet(in_charset) == SLIM_I18N_LANGSET_UNIVERSAL) {
		to_charset = SLIM_CHARSET_UTF_8;
	} else {
		to_charset = in_charset;
	}

	/* in_url may be not escaped, so escape it (nocdata) */
	/* If in_url has already been escaped, url will be equal to in_url */
	err = URLString_MakeEscapedAbsURL(in_base, in_s, in_len, in_charset, to_charset,
		in_content_class->fURLSchemeInfoClass, &url, &to_charset);
	if (err == SLIM_E_OK){
		err = TContentRequest_I18NInitializeUS(self, in_content_class, in_flag, in_method,
			in_referer_url, url, to_charset, in_referer_content);
		TURLString_Delete(url);
	}
	return err;
}

/* throw SLIM_E_NOMEM */
slim_int
TContentRequest_I18NInitializeUS(TContentRequest *self, TContentClass *in_content_class,
	slim_int in_flag, slim_int in_method, TURLString in_referer_url, 
	TURLString in_url, slim_int in_url_charset, TContent in_referer_content )
{
	slim_split_ss ss[SLIM_SPLITURL_SPLITS];
	slim_char *s;
	slim_int i, err;

	self->fClass = in_content_class;
	self->fMethod = in_method;
	self->fFlag = in_flag;
	self->fURL = slim_nil;
	self->fFragment = slim_nil;
	self->fReferer = slim_nil;
	self->fPostData = slim_nil;
	self->fHTTPHeader = slim_nil;
	self->fRequestTypeFlag = SLIM_FLAG_NONE;
	self->fPageAuth = slim_nil;
	self->fProxyAuth = slim_nil;

	if (in_content_class->fFlag & SLIM_CNTCLS_DISABLE_SEND_COOKIE)
		self->fFlag |= SLIM_CONTENT_DISABLE_COOKIE;
	else
		self->fFlag &= ~SLIM_CONTENT_DISABLE_COOKIE;
	if (in_content_class->fFlag & SLIM_CNTCLS_DISABLE_SEND_REFERER)
		self->fFlag |= SLIM_CONTENT_DISABLE_REFERER;
	else
		self->fFlag &= ~SLIM_CONTENT_DISABLE_REFERER;

	SLIM_ASSERT(!(CharSetInfo_GetLangSet(in_url_charset) == SLIM_I18N_LANGSET_UNIVERSAL &&
		      in_url_charset != SLIM_CHARSET_UTF_8));
	SLIM_ASSERT(in_url_charset >= 0);

	self->fURLCharSet = self->fFragmentCharSet = in_url_charset;

	if(in_referer_content){
		self->fRefererContent = TContent_Duplicate(in_referer_content);
		if(!self->fRefererContent)
			return SLIM_E_NOMEM;
	}else{
		self->fRefererContent = slim_nil;
	}

	s = TURLString_Lock(in_url);
	URLSchemeInfo_SplitURLX(in_content_class->fURLSchemeInfoClass,
		s, TURLString_Length(in_url), ss, &self->fSchemeID, slim_nil, slim_nil, slim_nil);
	for (i = 0; i < SLIM_SPLITURL_SPLITS; i++){
		self->fSplit[i].off = ss[i].s - s;
		self->fSplit[i].len = ss[i].len;
	}
	if (ss[SLIM_SPLITURL_FRAGMENT].len > 0) {
		self->fURL = URLString_NewSS(s, self->fSplit[SLIM_SPLITURL_FRAGMENT].off);
		if (self->fURL == slim_nil)
			goto error_exit;
		self->fFragment = String_NewSS(ss[SLIM_SPLITURL_FRAGMENT].s, ss[SLIM_SPLITURL_FRAGMENT].len);
		if (self->fFragment == slim_nil)
			goto error_exit;
	} else {
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
		SLIM_ASSERT(in_url != slim_nil);
#endif
		self->fURL = URLString_NewUS(in_url);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
		if (self->fURL == slim_nil)
			goto error_exit;
#endif
	}

	if (in_referer_url) {
		err = TURLString_MakeURLWithoutUserinfo(in_referer_url, &self->fReferer);
		if (err != SLIM_E_OK) {
			goto error_exit;
		}
	}
	TURLString_Unlock(in_url);

	return SLIM_E_OK;

error_exit:
	TURLString_Unlock(in_url);
	if (self->fURL)
		TURLString_Delete(self->fURL);
	if (self->fFragment)
		TString_Delete(self->fFragment);
	if (self->fReferer)
		TURLString_Delete(self->fReferer);
	if(self->fRefererContent)
		TContent_Close(self->fRefererContent);

	return SLIM_E_NOMEM;
}

slim_bool
TContentRequest_SetQueryX(TContentRequest *self, TString in_query, slim_bool in_add)
{
	TURLString url;
	slim_char *s;

	s = TString_Lock(in_query);
	url = URLSchemeInfo_MakeURLWithQueryX(self->fClass->fURLSchemeInfoClass,
		self->fURL, s, slim_strlen(s), in_add);
	TString_Unlock(in_query);
	if (url == slim_nil)
		return slim_false;
	TURLString_Delete(self->fURL);
	self->fURL = url;
	return slim_true;
}

slim_bool
TContentRequest_SetFragment(TContentRequest *self, slim_char *in_s, slim_int in_len, slim_int in_charset)
{
	TString fragment;

	if (in_s == slim_nil) {
		fragment = slim_nil;
	} else {
		/* (in_s, in_len) MUST start with '#' and be percent-encoded */
		fragment = String_NewSS(in_s, in_len);
		if (fragment == slim_nil)
			return slim_false;
	}
	if (self->fFragment != slim_nil)
		TString_Delete(self->fFragment);
	self->fFragment = fragment;
	self->fFragmentCharSet = in_charset;
	return slim_true;
}

slim_bool
TContentRequest_SetPostData(TContentRequest *self, TPostData in_postdata)
{
	if(in_postdata){
		self->fPostData = TPostData_Duplicate(in_postdata);
		return (self->fPostData) ? slim_true : slim_false;
	}
	return slim_false;
}

slim_bool
TContentRequest_SetPostDataSS(TContentRequest *self, slim_int in_post_encoding, slim_char *in_post_data,
							slim_int in_post_data_len)
{
	slim_int err;
	TPostData post;
	
	SLIM_ASSERT(self->fPostData == slim_nil);
	post = PostData_New(SLIM_POSTDATA_TYPE_ACTUAL, in_post_encoding);
	if(!post)
		return slim_false;
	
	err = TPostData_SetData(post, in_post_data, in_post_data_len);
	if(err == SLIM_E_OK){
		self->fPostData = post;
		return slim_true;
	}
	TPostData_Delete(post);
	return slim_false;
}

void
TContentRequest_SetPageAuth(TContentRequest *self, TContentAuth in_auth)
{
	if (self->fPageAuth != slim_nil) {
		TContentAuth_Delete(self->fPageAuth);
	}
	self->fPageAuth = in_auth;
}

void
TContentRequest_SetProxyAuth(TContentRequest *self, TContentAuth in_auth)
{
	if (self->fProxyAuth != slim_nil) {
		TContentAuth_Delete(self->fProxyAuth);
	}
	self->fProxyAuth = in_auth;
}

void
TContentRequest_Move(TContentRequest *iself, TContentRequest *in_src)
{
	slim_memcpy(iself, in_src, sizeof(TContentRequest));
	slim_memset(in_src, 0, sizeof(TContentRequest));
}

slim_bool
TContentRequest_IsSame(TContentRequest *self, TContentRequest *in_another, slim_int in_flag)
{
	if(self->fSchemeID != in_another->fSchemeID)
		return slim_false;
	if(!URLSchemeInfo_CompareURL(self->fClass->fURLSchemeInfoClass,
		self->fURL, in_another->fURL, SLIM_URLSS_CMP_ALL))
		return slim_false;
	if(self->fMethod != in_another->fMethod)
		return slim_false;
	if(self->fMethod == SLIM_CONTENT_METHOD_POST){
		if(self->fPostData && in_another->fPostData){
			if(!TPostData_Equal(self->fPostData, in_another->fPostData))
				return slim_false;
		}else if(self->fPostData != in_another->fPostData)
			return slim_false;
	}

	if(in_flag & SLIM_CONTREQ_CMP_REFERER){
		if(self->fReferer && in_another->fReferer){
			if(!URLSchemeInfo_CompareURL(self->fClass->fURLSchemeInfoClass,
				self->fReferer, in_another->fReferer, SLIM_URLSS_CMP_ALL))
				return slim_false;
		}else if(self->fReferer != in_another->fReferer)
			return slim_false;
	}
	if(in_flag & SLIM_CONTREQ_CMP_HTTPHEADER){
		if(self->fHTTPHeader && in_another->fHTTPHeader){
			if(!TString_EqualTS(self->fHTTPHeader, in_another->fHTTPHeader))
				return slim_false;
		}else if(self->fHTTPHeader != in_another->fHTTPHeader)
			return slim_false;
	}
	if(in_flag & SLIM_CONTREQ_CMP_ISFORM){
		if(TContentRequest_IsFormSubmit(self) != TContentRequest_IsFormSubmit(in_another))
			return slim_false;
	}
	return slim_true;
}

void
TContentRequest_Finalize(TContentRequest *self)
{
	if (self->fURL)
		TURLString_Delete(self->fURL);
	if (self->fFragment)
		TString_Delete(self->fFragment);
	if (self->fReferer)
		TURLString_Delete(self->fReferer);
	if (self->fPostData)
		TPostData_Delete(self->fPostData);
	if (self->fHTTPHeader)
		TString_Delete(self->fHTTPHeader);
	if (self->fRefererContent)
		TContent_Close(self->fRefererContent);
	if (self->fPageAuth != slim_nil) {
		TContentAuth_Delete(self->fPageAuth);
	}
	if (self->fProxyAuth != slim_nil) {
		TContentAuth_Delete(self->fProxyAuth);
	}
}

SLIM_API TURLString
TContentRequest_Referer(TContentRequest *self)
{
	TContentClass *classe;

	classe = TContentRequest_Class(self);
	return (*classe->fRestrictRefererProc)(classe,
		TContentRequest_URL(self), TContentRequest_RefererX(self), TContentRequest_By(self));
}

#ifdef SLIM_CONFIG_USE_HTTP
SLIM_API slim_bool
TContentRequest_AddHTTPHeaderX(TContentRequest *self, slim_opaque in_name, slim_int in_name_len, slim_char *in_val, slim_int in_val_len)
{
	TStringFormatCookie format;
	slim_bool result = slim_false;
	slim_split_ss ss;
	slim_split_ss ss_header[3];
	slim_char *s;
	slim_bool add_colon = slim_false;
	slim_bool found;
	slim_int add_pos;

	if (in_val == slim_nil && in_val_len > 0)
		return slim_true;

	if (in_name_len < 0) {
		SLIM_SPLIT_SS_SET(ss, HTTPHeaderInfo_GetItemName((slim_int)in_name), HTTPHeaderInfo_GetItemNameLen((slim_int)in_name));
	}else{
		SLIM_SPLIT_SS_SET(ss, (slim_char *)in_name, in_name_len);
		slim_ss_zapwhite(&ss.s, &ss.len);
		add_colon = (ss.s[ss.len -1] != SLIM_C(':'));
	}

	if (!self->fHTTPHeader) {
		self->fHTTPHeader = String_NewSS(slim_nil, 0);
		if (!self->fHTTPHeader)
			return slim_false;
		TString_ContinueFormat(self->fHTTPHeader, &format, 0);
	} else if (TContentRequest_IsXMLHttpRequest(self)) {
		s = TString_Lock(self->fHTTPHeader);
		SLIM_SPLIT_SS_SET(ss_header[0], s, slim_strlen(s));
		found = slim_inet_find_header(ss_header, ss.s, ss.len - (add_colon?0:1));
		if (found) {
			add_pos = ss_header[1].s - s + ss_header[1].len;
			TString_Unlock(self->fHTTPHeader);
			result = TString_InsertSS(self->fHTTPHeader, add_pos, SLIM_T(", "), 2);
			result = result & TString_InsertSS(self->fHTTPHeader, add_pos + 2, in_val, in_val_len);
			return result;
		}
		TString_Unlock(self->fHTTPHeader);
		TString_StartFormat(self->fHTTPHeader, &format);
	} else {
		TString_StartFormat(self->fHTTPHeader, &format);
	}

	if (!TString_FormatSS(self->fHTTPHeader, &format, ss.s, ss.len))
		goto cleanup;
	if (add_colon) {
		if (!TString_FormatChar(self->fHTTPHeader, &format, SLIM_C(':')))
			goto cleanup;
	}
	if (!TString_FormatChar(self->fHTTPHeader, &format, SLIM_C(' ')))
		goto cleanup;
	if (!TString_FormatSS(self->fHTTPHeader, &format, in_val, in_val_len))
		goto cleanup;
	if (!TString_FormatCS(self->fHTTPHeader, &format, SLIM_HTTP_STREAM_TEXT_CRLF))
		goto cleanup;
	result = slim_true;
cleanup:
	TString_EndFormat(self->fHTTPHeader, &format);

	return result;
}
#endif

SLIM_API slim_int
TContentRequest_MakeURLReadableString(TContentRequest *self, slim_int in_to_charset, slim_int in_mode, TString *out_str)
{
	TURLSchemeInfoClass *scheme_class;
	TURLString url;
	TString encoded_fragment;
	slim_char *s;
	slim_int frag_chset, url_chset, len, err;

	*out_str = slim_nil;

	scheme_class = self->fClass->fURLSchemeInfoClass;
	url = self->fURL;
	url_chset = self->fURLCharSet;
	encoded_fragment = self->fFragment;
	frag_chset = self->fFragmentCharSet;

	SLIM_ASSERT(frag_chset >= 0);
	SLIM_ASSERT(CharSetInfo_GetLangSet(frag_chset) != SLIM_I18N_LANGSET_UNIVERSAL ||
		    frag_chset == SLIM_CHARSET_UTF_8);

	if (encoded_fragment == slim_nil) {
		s = slim_nil;
		len = 0;
	} else {
		s = TString_Lock(encoded_fragment);
		len = slim_strlen(s);
	}
	err = URLSchemeInfo_ConvertURLReadableX(scheme_class, url, url_chset,
		s, len, frag_chset, in_to_charset, in_mode, out_str);
	if (encoded_fragment != slim_nil) {
		TString_Unlock(encoded_fragment);
	}
	return err;
}

SLIM_API slim_bool
TContentRequest_IsNetworkConnectionRequired(TContentRequest *self)
{
#ifndef SLIM_CONFIG_USE_HTTP
	return slim_false;
#else
	TContentChannelClass *channel_class;
	slim_int cache, retriever, flag, type;

	/* check fragment */
	if (TContentRequest_IsFragmentJump(self))
		return slim_false;

	/* Ugh!: MultiContent */

	/* check scheme */
	if (TContentRequest_SchemeID(self) != SLIM_URL_SCHEME_HTTP &&
		TContentRequest_SchemeID(self) != SLIM_URL_SCHEME_HTTPS)
		return slim_false;

	/* cache mode precedence */
	cache = TContentRequest_CacheMode(self);
	if (cache == SLIM_CONTENT_CACHE_INHERIT) {
		if (TContentRequest_RefererContent(self) != slim_nil)
			cache = TContent_CacheMode(TContentRequest_RefererContent(self));
		else
			cache = SLIM_CONTENT_CACHE_USEDEFAULT;
	}
	if (cache == SLIM_CONTENT_CACHE_USEDEFAULT)
		cache = self->fClass->fDefaultCacheMode;
	if (self->fClass->fDefaultCacheMode == SLIM_CONTENT_CACHE_CACHEONLY)
		cache = SLIM_CONTENT_CACHE_CACHEONLY;

	/* check retriever */
	channel_class = Content_ChannelClass(self->fClass,
		TContentRequest_URL(self), TContentRequest_SchemeID(self));
	flag = SLIM_FLAG_NONE;
	if (cache == SLIM_CONTENT_CACHE_CACHEONLY)
		flag |= SLIM_RETRIEVER_FLAG_RESOLVE_REDIRECT_URL;
	if (TContentRequest_By(self) & SLIM_CONTENT_BY_HISTORY)
		flag |= (SLIM_RETRIEVER_FLAG_BY_HISTORY | SLIM_RETRIEVER_FLAG_RESOLVE_REDIRECT_URL);
	retriever = (*channel_class->fDetermineRetrieverProc)(channel_class,
					TContentRequest_URL(self), TContentRequest_Method(self),
					TContentRequest_PostData(self), cache, flag, &type);
	if (retriever == SLIM_CONTENT_RETRIEVER_CHANNEL ||
		retriever == SLIM_CONTENT_RETRIEVER_VALIDATOR)
		return slim_true;
	else
		return slim_false;
#endif
}

/*
 * Content Channel
 */

static TContentChannel
ContentChannel_New(TContentChannelClass *in_class, TContentSpec in_spec, slim_int in_flag)
{
	SLIM_ASSERT(slim_false);
	return slim_nil;
}

static void
ContentChannel_Delete(TContentChannel self, TContentSpec in_spec)
{
	SLIM_ASSERT(slim_false);
}

static slim_int
ContentChannel_Progress(TContentChannel self, TContentSpec in_spec, slim_int *out_sleep)
{
	SLIM_ASSERT(slim_false);
	*out_sleep = 0;
	return SLIM_POLL_ERROR;
}

static void
ContentChannel_Abort(TContentChannel self, TContentSpec in_spec)
{
	SLIM_ASSERT(slim_false);
}

static void
ContentChannel_MakePersistent(TContentChannel self, slim_bool in_persistent)
{
}

static void
ContentChannel_SetCachePin(TContentChannel self, slim_bool in_pin)
{
}

static slim_int
ContentChannel_DetermineRetriever(TContentChannelClass *in_class, 
								  TURLString in_url, slim_int in_method, TPostData in_post_data, 
								  slim_int in_cache_mode, slim_int in_flag, slim_int *out_cache_type)
{
	if (out_cache_type)
		*out_cache_type = SLIM_CONTENT_CACHE_TYPE_NONE;
	return SLIM_CONTENT_RETRIEVER_CHANNEL;
}

static void
ContentChannel_SyncPersistentInfo(TContentChannelClass *in_class)
{
}

void
ContentChannel_Initialize(TContentChannelClass *in_class, 
						  TMIMEInfoClass *in_mime_class, TURLSchemeInfoClass *in_scheme_class)
{
	in_class->fNewProc = ContentChannel_New;
	in_class->fDeleteProc = ContentChannel_Delete;
	in_class->fProgressProc = ContentChannel_Progress;
	in_class->fAbortProc = ContentChannel_Abort;
	in_class->fMakePersistentProc = ContentChannel_MakePersistent;
	in_class->fSetCachePinProc = ContentChannel_SetCachePin;
	in_class->fDetermineRetrieverProc = ContentChannel_DetermineRetriever;
	in_class->fSyncPersistentInfoProc = ContentChannel_SyncPersistentInfo;
	in_class->fMIMEInfoClass = in_mime_class;
	in_class->fURLSchemeInfoClass = in_scheme_class;
	in_class->fUserData = (slim_opaque)0;
}

void
ContentChannel_Finalize(TContentChannelClass *in_class)
{
}

/*
 * ContentSpecList
 */
/** private **/
static slim_opaque
ContentSpec_GetHashKey(void *in_located_item)
{
	return (slim_opaque)in_located_item;
}

static slim_int
ContentSpec_ItemHash(slim_opaque in_key_coll, slim_opaque in_item_key)
{
	iTContentSpec *ispec;
	ispec = (iTContentSpec*)in_item_key;
	return TURLString_Hash(ispec->fURL);
}

static slim_int
ContentSpec_ExtHash(slim_opaque in_ext_key)
{
	TContentSpecKey *key;
	key = (TContentSpecKey*)in_ext_key;
	return TURLString_Hash(key->fURL);
}

static slim_bool
ContentSpec_HashEqual(slim_opaque in_key_coll, slim_opaque in_item_key, slim_opaque in_ext_key, slim_int in_full_hash)
{
	iTContentSpec *ispec;
	TContentSpecKey *key;
	ispec = (iTContentSpec*)in_item_key;
	key = (TContentSpecKey*)in_ext_key;
	
	return TURLString_EqualUS(ispec->fURL, key->fURL) && (ispec->fMethod == key->fMethod) &&
		( ((ispec->fPostData == slim_nil) && (key->fPostData == slim_nil)) || 
		  ((ispec->fPostData != slim_nil) && (key->fPostData != slim_nil) && 
		   TPostData_Equal(ispec->fPostData, key->fPostData))
		);
}

static void *
ContentSpec_HashLock(slim_opaque in_item_coll, slim_opaque in_item)
{
	return TContentSpec_Locate((TContentSpec)in_item);
}

static void
ContentSpec_HashUnlock(slim_opaque in_item_coll, slim_opaque in_item)
{
	TContentSpec_Unlocate((TContentSpec)in_item);
}

static slim_int
TContentSpecList_ExtCompactHash(TContentSpecList *self, TContentSpecKey *in_ext_key)
{
	slim_int full_hash;
	full_hash = ContentSpec_ExtHash((slim_opaque)in_ext_key);
	if (self->fHash.fTableSizeMask)
		return full_hash & self->fHash.fTableSizeMask;
	else
		return SLIM_POSITIVE_MOD(full_hash, self->fHash.fTableSize);
}

/** public **/

slim_pix
TContentSpecList_FirstItem(TContentSpecList *self)
{
	slim_pix pix;
	pix = TTree_FirstChild(&self->fList, self->fRootPix);
	if(pix == self->fDoneSpecPix)
		return slim_pix_nil;
	return pix;
}

slim_pix
TContentSpecList_NextItem(TContentSpecList *self, slim_pix in_pix)
{
	slim_pix pix;
	pix = TTree_Next(&self->fList, in_pix);
	if(pix == self->fDoneSpecPix)
		return slim_pix_nil;
	return pix;
}

void
TContentSpecList_ChangeState(TContentSpecList *self, TContentSpec in_spec, slim_bool in_inactive)
{
	slim_pix pix;

	pix = (slim_pix)TContentSpec_GetPtr(in_spec, SLIM_OFFSETOF(iTContentSpec, fPix));
	if (!pix)
		return;
	if (in_inactive) {
		TTree_ChainChildLast(&self->fList, self->fRootPix, pix);
	} else {
		TTree_ChainChildBefore(&self->fList, self->fRootPix, self->fDoneSpecPix, pix);
	}

	if(in_inactive){
		if(!self->fDoneSpecPix)
			self->fDoneSpecPix = pix;
	}else{
		if(self->fDoneSpecPix == pix)
			self->fDoneSpecPix = TTree_Next(&self->fList, pix);
	}
}

void
TContentSpecList_DoNotShare(TContentSpecList *self, TContentSpec in_spec)
{
	slim_pix pix;

	pix = TContentSpec_GetPtr(in_spec, SLIM_OFFSETOF(iTContentSpec, fPix));
	if(!pix){
		SLIM_ASSERT(slim_false);
		return;
	}
	THash_Remove1(&self->fHash, (slim_opaque)in_spec);
	TContentSpec_SetSharable(in_spec, slim_false);
}

slim_pix
TContentSpecList_Append(TContentSpecList *self, TContentSpec in_spec, slim_int in_flag)
{
	slim_pix pix;
	iTContentSpec *ispec;
	TContentSpecKey key;

	ispec = TContentSpec_Lock(in_spec);
	pix = ispec->fPix = TTree_NewItem(&self->fList, sizeof(TContentSpec));
	if (pix){
		TTree_SetItem(&self->fList, pix, &in_spec, sizeof(TContentSpec));
		if (TContentSpec_HasHighPriority(in_spec))
			self->fHighPriorityItems++;
		key.fURL = TContentSpec_URL(in_spec);
		key.fMethod = TContentSpec_Method(in_spec);
		key.fPostData = TContentSpec_PostData(in_spec);
		if (in_flag & SLIM_CONTSPCLIST_FLAG_INHIBIT_SHARE) {
			TContentSpec_SetSharable(in_spec, slim_false);
		} else {
			THash_Insert1(&self->fHash, (slim_opaque)in_spec, ispec, TContentSpecList_ExtCompactHash(self, &key));
			TContentSpec_SetSharable(in_spec, slim_true);
		}
		if (in_flag & SLIM_CONTSPCLIST_FLAG_INACTIVE)
			TContentSpecList_Deactivate(self, in_spec);
		else
			TContentSpecList_Activate(self, in_spec);
	}
	TContentSpec_Unlock(in_spec);
	return pix;
}

void
TContentSpecList_Remove(TContentSpecList *self, TContentSpec in_spec)
{
	iTContentSpec *ispec;
	ispec = TContentSpec_Lock(in_spec);
	if(ispec->fPix){
		if (TContentSpec_HasHighPriority(in_spec)) {
			self->fHighPriorityItems--;
			SLIM_ASSERT(self->fHighPriorityItems >= 0);
		}
		THash_Remove1(&self->fHash, (slim_opaque)in_spec);
		TContentSpec_SetSharable(in_spec, slim_false);
		if(ispec->fPix == self->fDoneSpecPix)
			self->fDoneSpecPix = TTree_Next(&self->fList, ispec->fPix);
		TTree_Remove(&self->fList, ispec->fPix);
		ispec->fPix = slim_pix_nil;
	}
	TContentSpec_Unlock(in_spec);
}

TContentSpec
TContentSpecList_Find(TContentSpecList *self, TContentSpecKey *in_key)
{
	slim_int hash;
	return (TContentSpec)THash_Find1(&self->fHash, (slim_opaque)in_key, &hash);
}

void
TContentSpecList_ClearPriority(TContentSpecList *self)
{
	TContentSpec spec;
	slim_pix pix;

	if (self->fHighPriorityItems <= 0)
		return;
	pix = TTree_FirstChild(&self->fList, self->fRootPix);
	while (pix != slim_pix_nil) {
		TContentSpecList_GetItem(self, pix, &spec);
		if (TContentSpec_HasHighPriority(spec)) {
			TContentSpec_SetPriority(spec, slim_false);
		}
		pix = TTree_Next(&self->fList, pix);
	}
	self->fHighPriorityItems = 0;
}

void
TContentSpecList_ClearVisited(TContentSpecList *self)
{
	TContentSpec spec;
	slim_pix pix;

	pix = TTree_FirstChild(&self->fList, self->fRootPix);
	while (pix != slim_pix_nil) {
		TContentSpecList_GetItem(self, pix, &spec);
		TContentSpec_SetVisited(spec, slim_false);
		pix = TTree_Next(&self->fList, pix);
	}
}

slim_bool
TContentSpecList_Initialize(TContentSpecList *self)
{
	if(!TTree_Initialize(&self->fList))
		return slim_false;
	self->fRootPix = TTree_NewItem(&self->fList, 1);
	if (self->fRootPix == slim_pix_nil) {
		TTree_Finalize(&self->fList);
		return slim_false;
	}
	self->fDoneSpecPix = slim_pix_nil;
	self->fHighPriorityItems = 0;
	slim_memset(self->fTable, 0, sizeof(self->fTable));
	THash_Initialize(&self->fHash, SLIM_CONTSPECLIST_HASHSIZE, SLIM_OFFSETOF(iTContentSpec, fHashNext),
		slim_nil, slim_nil, ContentSpec_GetHashKey, ContentSpec_ItemHash, ContentSpec_ExtHash,
		ContentSpec_HashEqual, ContentSpec_HashLock, ContentSpec_HashUnlock, self->fTable);
	return slim_true;
}

void
TContentSpecList_Finalize(TContentSpecList *self)
{
	THash_Finalize(&self->fHash);
	TTree_Finalize(&self->fList);
}

/*
 * ContentCoreSpec
 */

static void
iTContentCoreSpec_Tidy(iTContentCoreSpec *iself, slim_bool in_new)
{
	if (!in_new) {
		if (iself->fHeader)
			TString_Delete(iself->fHeader);
		if (iself->fContent)
			slim_vhandle_free(iself->fContent);
		if (iself->fValidatorETag)
			TString_Delete(iself->fValidatorETag);
		if (iself->fValidatorDate)
			TString_Delete(iself->fValidatorDate);
		if (iself->fCertList)
			TCertList_Delete(iself->fCertList);
	}
	iself->fFlag = SLIM_FLAG_NONE;
	iself->fRefCount = 1;
	iself->fTime.day = iself->fTime.msec = 0;
	iself->fHeader = slim_nil;
	iself->fContent = slim_nil;
	iself->fCurrentLength = 0;
	iself->fContentLength = -1;
	iself->fOriginLength = -1;
	iself->fContentType = SLIM_MIME_UNCERTAIN;
	iself->fValidatorETag = slim_nil;
	iself->fValidatorDate = slim_nil;
	iself->fExpireType = SLIM_CONTENT_EXPIRE_NONE;
	iself->fExpires.day = iself->fExpires.msec = 0;
	iself->fCertList = slim_nil;
	iself->fCertListSize = 0;
}

static slim_int
iTContentCoreSpec_UseX(iTContentCoreSpec *iself, slim_int in_count)
{
	slim_int ref_count;

	iself->fRefCount += in_count;
	ref_count = iself->fRefCount;

	return ref_count;
}

#define iTContentCoreSpec_Use(iself)	(iTContentCoreSpec_UseX(iself, 1))
#define iTContentCoreSpec_Disuse(iself)	(iTContentCoreSpec_UseX(iself, -1))

static void *
iTContentCoreSpec_WriteAlloc(iTContentCoreSpec *iself, slim_int in_reserve, slim_int *out_size)
{
	slim_byte *p;
	slim_int alloc_len;
	slim_vhandle content;

	SLIM_ASSERT(in_reserve >= 0);
	SLIM_ASSERT(iself->fContent == slim_nil);

	/* preallocate buffer of conent length or in_reserve or PRESERVE_MAX to reduce unnecessary realloc */
	alloc_len = SLIM_MAX(SLIM_MIN(iself->fOriginLength, SLIM_CONTENT_PRESERVE_MAX), in_reserve);

	SLIM_FROM_PUSH(SLIM_CONTENT_FROM_CONTENTBUF);
	content = slim_vhandle_alloc(alloc_len);
	SLIM_FROM_POP();
	if (content != slim_nil) {
		iself->fContent = content;
		*out_size = slim_vhandle_size(content);
		p = slim_vhandle_lock(content);
	} else {
		*out_size = 0;
		p = slim_nil;
	}

	return p;
}

static void *
iTContentCoreSpec_WriteStreaming(iTContentCoreSpec *iself, slim_int in_window_size, 
								 slim_int in_consumed_length, slim_int *out_size)
{
	slim_byte *p;
	slim_vhandle content;
	slim_int avail_length;

	SLIM_ASSERT(out_size != slim_nil);
	SLIM_ASSERT(iself->fContent != slim_nil);

	content = iself->fContent;
	avail_length = iself->fCurrentLength - in_consumed_length;

	if (in_window_size == 0 || avail_length >= in_window_size) {
		*out_size = 0;
		return slim_vhandle_lock(content);
	}

	if (!slim_vhandle_realloc(content, in_window_size)) {
		slim_vhandle_lock(content);	/* Ugh!: adjust lock count */
		return slim_nil;
	}

	*out_size = in_window_size - avail_length;
	SLIM_ASSERT(*out_size >= 0);

	p = slim_vhandle_lock(content);
	p += avail_length;	/* points to EOB */

	return p;
}

static void *
iTContentCoreSpec_WriteNormal(iTContentCoreSpec *iself, slim_int in_reserve, 
							  slim_int in_consumed_length, slim_int *out_size)
{
	slim_byte *p;
	slim_vhandle content;
	slim_int avail_length, alloc_length;

	content = iself->fContent;
	avail_length = iself->fCurrentLength - in_consumed_length;
	alloc_length = avail_length + in_reserve;

#ifdef STB_PATCHES_143
/*	SLIM_DP(("cur: %x consum %x avail %x in_reserve %x origin %x size %x\n", iself->fCurrentLength,in_consumed_length,avail_length,in_reserve, iself->fOriginLength, slim_vhandle_size(content));*/
	if(iself->fCurrentLength >=in_reserve)
 	{
/*		SLIM_DP(("CUR > 64k")); */
#endif /*STB_PATCHES_143*/
	/* window size is not specified */
	if (slim_vhandle_size(content) < alloc_length) {
		if (!slim_vhandle_realloc(content, alloc_length)) {
			slim_vhandle_lock(content);	/* Ugh!: adjust lock count */
			return slim_nil;
		}
	}

	*out_size = slim_vhandle_size(content) - avail_length;
	SLIM_ASSERT(*out_size >= 0);
#ifdef STB_PATCHES_143
	}
	else
	{
		*out_size = in_reserve - avail_length;
		SLIM_ASSERT(*out_size >= 0);
	}
#endif /*STB_PATCHES_143*/

	p = slim_vhandle_lock(content);
	p += avail_length;	/* points to EOB */

	return p;
}

void
TContentCoreSpec_WriteOpen(TContentCoreSpec self, slim_int in_len)
{
	iTContentCoreSpec *iself;

	iself = TContentCoreSpec_Locate(self);
	if (iself->fTime.day == 0 && iself->fTime.msec == 0)
		slim_time_currenttime(&iself->fTime);
	if (iself->fContentLength < 0) {
		iself->fCurrentLength = 0;
		iself->fContentLength = in_len;	/* Ugh!: need? */
		iself->fOriginLength = in_len;
	} else if (in_len >= 0) {
		SLIM_ASSERT((iself->fFlag & SLIM_CORESPEC_FLAG_PARTIAL) != 0);
		SLIM_ASSERT(iself->fCurrentLength == iself->fContentLength);
		iself->fContentLength += in_len;
	} else {
		SLIM_ASSERT((iself->fFlag & SLIM_CORESPEC_FLAG_PARTIAL) != 0);
		SLIM_ASSERT(iself->fCurrentLength == iself->fContentLength);
		iself->fContentLength = -1;
	}
	TContentCoreSpec_Unlocate(self);
}

slim_bool
TContentCoreSpec_WriteEnd(TContentCoreSpec self, slim_int in_written_len)
{
	slim_bool content_avail;
	iTContentCoreSpec *iself;

	content_avail = slim_false;

	iself = TContentCoreSpec_Locate(self);
	if (iself->fContent != slim_nil) {
		slim_vhandle_unlock(iself->fContent);
		if (in_written_len > 0) {
			iself->fCurrentLength += in_written_len;
			content_avail = slim_true;
		}
	}
	TContentCoreSpec_Unlocate(self);

	return content_avail;
}

slim_bool
TContentCoreSpec_WriteClose(TContentCoreSpec self, slim_int in_window_size, slim_int in_consumed_length)
{
	slim_bool content_avail;
	iTContentCoreSpec *iself;

	content_avail = slim_false;

	iself = TContentCoreSpec_Lock(self);
	iself->fContentLength = iself->fCurrentLength;
#ifdef STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP
	/* If we are in memory crisis state, we are not allowed to call a realloc or alloc function */
	if(!gInMemCrisisHandling)
	{
#endif /* STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP */
	if (iself->fContent != slim_nil && iself->fContentLength >= 0) {
		if (in_window_size > 0 && in_window_size > iself->fContentLength - in_consumed_length)
			slim_vhandle_realloc(iself->fContent, in_window_size);
		else if (iself->fContentLength == 0)
			slim_vhandle_realloc(iself->fContent, 1);	/* Ugh!: realloc(0) may be unsafe on some memory managers */
		else
			slim_vhandle_realloc(iself->fContent, iself->fContentLength - in_consumed_length);
		content_avail = slim_true;
	}
#ifdef STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP
	}
#endif /* STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP */
	TContentCoreSpec_Unlock(self);

	return content_avail;
}

void
TContentCoreSpec_ReadOpen(TContentCoreSpec self, void **out_buf, slim_int *out_len)
{
	iTContentCoreSpec *iself;

	SLIM_ASSERT(out_buf != slim_nil);
	SLIM_ASSERT(out_len != slim_nil);

	iself = TContentCoreSpec_Locate(self);
	if (iself->fContent != slim_nil) {
		*out_buf = slim_vhandle_lock(iself->fContent);
		*out_len = iself->fCurrentLength;
	} else {
		*out_buf = slim_nil;
		*out_len = 0;
	}
	TContentCoreSpec_Unlocate(self);
}

void
TContentCoreSpec_ReadClose(TContentCoreSpec self)
{
	iTContentCoreSpec *iself;

	iself = TContentCoreSpec_Locate(self);
	if (iself->fContent != slim_nil)
		slim_vhandle_unlock(iself->fContent);
	TContentCoreSpec_Unlocate(self);
}

TContentCoreSpec
ContentCoreSpec_New(void)
{
	void *iobj;
	slim_handle obj;

	SLIM_FROM_PUSH(SLIM_CONTENT_FROM_CORESPEC);
	obj = slim_handle_alloc(sizeof(iTContentCoreSpec));
	SLIM_FROM_POP();
	if (obj == slim_nil)
		return slim_nil;

	iobj = slim_handle_locate(obj);
	iTContentCoreSpec_Tidy((iTContentCoreSpec *)iobj, slim_true);
	slim_handle_unlocate(obj);

	return (TContentCoreSpec)obj;
}

void
TContentCoreSpec_Delete(TContentCoreSpec self)
{
	slim_int ref_count;
	iTContentCoreSpec *iself;

	iself = TContentCoreSpec_Locate(self);
	ref_count = iTContentCoreSpec_Disuse(iself);
	SLIM_ASSERT(ref_count >= 0);
	if (ref_count <= 0)
		iTContentCoreSpec_Tidy(iself, slim_false);
	TContentCoreSpec_Unlocate(self);

	if (ref_count <= 0)
		slim_handle_free((slim_handle)self);
}

TContentCoreSpec
TContentCoreSpec_Copy(TContentCoreSpec self)
{
	iTContentCoreSpec *iself;

	iself = TContentCoreSpec_Locate(self);
	iTContentCoreSpec_Use(iself);
	TContentCoreSpec_Unlocate(self);

	return self;
}

void
TContentCoreSpec_Time(TContentCoreSpec self, slim_time *out_time)
{
	iTContentCoreSpec *iself;

	SLIM_ASSERT(out_time != slim_nil);

	iself = TContentCoreSpec_Locate(self);
	*out_time = iself->fTime;
	TContentCoreSpec_Unlocate(self);
}

void
TContentCoreSpec_Expires(TContentCoreSpec self, slim_int *out_type, slim_time *out_expires)
{
	iTContentCoreSpec *iself;

	SLIM_ASSERT(out_type != slim_nil);
	SLIM_ASSERT(out_expires != slim_nil);

	iself = TContentCoreSpec_Locate(self);
	*out_type = iself->fExpireType;
	*out_expires = iself->fExpires;
	TContentCoreSpec_Unlocate(self);
}

void
TContentCoreSpec_SetFlag(TContentCoreSpec self, slim_int in_flag, slim_bool in_set)
{
	iTContentCoreSpec *iself;

	iself = TContentCoreSpec_Locate(self);
	if (in_set)
		iself->fFlag |= in_flag;
	else
		iself->fFlag &= ~in_flag;
	TContentCoreSpec_Unlocate(self);
}

void
TContentCoreSpec_SetCurrentLength(TContentCoreSpec self, slim_int in_length)
{
	iTContentCoreSpec *iself;

	iself = TContentCoreSpec_Locate(self);
	iself->fCurrentLength = in_length;
	TContentCoreSpec_Unlocate(self);
}

void
TContentCoreSpec_SetContentLength(TContentCoreSpec self, slim_int in_length)
{
	iTContentCoreSpec *iself;

	iself = TContentCoreSpec_Locate(self);
	iself->fContentLength = in_length;
	TContentCoreSpec_Unlocate(self);
}

void
TContentCoreSpec_SetOriginLength(TContentCoreSpec self, slim_int in_length)
{
	iTContentCoreSpec *iself;

	iself = TContentCoreSpec_Locate(self);
	iself->fOriginLength = in_length;
	TContentCoreSpec_Unlocate(self);
}

void
TContentCoreSpec_SetContentType(TContentCoreSpec self, slim_int in_type)
{
	iTContentCoreSpec *iself;

	iself = TContentCoreSpec_Locate(self);
	iself->fContentType = in_type;
	TContentCoreSpec_Unlocate(self);
}

void
TContentCoreSpec_SetHeader(TContentCoreSpec self, TString in_header)
{
	iTContentCoreSpec *iself;

	iself = TContentCoreSpec_Locate(self);
	if (iself->fHeader != slim_nil)
		TString_Delete(iself->fHeader);
	iself->fHeader = in_header;
	TContentCoreSpec_Unlocate(self);
}

/* Ugh!: encapsulation violation */
void
TContentCoreSpec_SetContent(TContentCoreSpec self, slim_vhandle in_content)
{
	iTContentCoreSpec *iself;

	iself = TContentCoreSpec_Locate(self);
	if (iself->fContent != slim_nil)
		slim_vhandle_free(iself->fContent);
	iself->fContent = in_content;
	TContentCoreSpec_Unlocate(self);
}

void
TContentCoreSpec_SetCertList(TContentCoreSpec self, TCertList in_list)
{
	iTContentCoreSpec *iself;

	iself = TContentCoreSpec_Locate(self);
	if (iself->fCertList != slim_nil)
		TCertList_Delete(iself->fCertList);
	iself->fCertList = in_list;
	if (in_list != slim_nil)
		iself->fCertListSize = TCertList_SerializeSize(in_list);	/* Ugh!: need? */
	else
		iself->fCertListSize = 0;
	TContentCoreSpec_Unlocate(self);
}

void
TContentCoreSpec_SetValidatorETag(TContentCoreSpec self, TString in_etag)
{
	iTContentCoreSpec *iself;

	iself = TContentCoreSpec_Locate(self);
	if (iself->fValidatorETag != slim_nil)
		TString_Delete(iself->fValidatorETag);
	iself->fValidatorETag = in_etag;
	TContentCoreSpec_Unlocate(self);
}

void
TContentCoreSpec_SetValidatorDate(TContentCoreSpec self, TString in_date)
{
	iTContentCoreSpec *iself;

	iself = TContentCoreSpec_Locate(self);
	if (iself->fValidatorDate != slim_nil)
		TString_Delete(iself->fValidatorDate);
	iself->fValidatorDate = in_date;
	TContentCoreSpec_Unlocate(self);
}

void
TContentCoreSpec_SetExpiresX(TContentCoreSpec self, slim_int in_type, slim_time *in_expires)
{
	iTContentCoreSpec *iself;

	iself = TContentCoreSpec_Locate(self);
	iself->fExpireType = in_type;
	switch (in_type) {
	case SLIM_CONTENT_EXPIRE_VALID:
		SLIM_ASSERT(in_expires != slim_nil);
		iself->fExpires = *in_expires;
		break;
	default:
		SLIM_ASSERT(in_type == SLIM_CONTENT_EXPIRE_NONE || in_type == SLIM_CONTENT_EXPIRE_MUST_REVALIDATE);
		break;
	}
	TContentCoreSpec_Unlocate(self);
}

void
TContentCoreSpec_SetTime(TContentCoreSpec self, slim_time *in_time)
{
	iTContentCoreSpec *iself;

	SLIM_ASSERT(in_time != slim_nil);

	iself = TContentCoreSpec_Locate(self);
	iself->fTime = *in_time;
	TContentCoreSpec_Unlocate(self);
}

void
TContentCoreSpec_GetCoreSpecInfo(TContentCoreSpec self, TContentCoreSpecInfo *out_info)
{
	slim_time tmp_time;
	slim_int tmp_type;

	/* shallow copy */
	slim_memset(out_info, 0, sizeof(TContentCoreSpecInfo));
	TContentCoreSpecInfo_SetFlag(out_info, TContentCoreSpec_Flag(self), slim_true);
	TContentCoreSpecInfo_SetContentLength(out_info, TContentCoreSpec_ContentLength(self));
	TContentCoreSpecInfo_SetOriginLength(out_info, TContentCoreSpec_OriginLength(self));
	TContentCoreSpecInfo_SetContentType(out_info, TContentCoreSpec_ContentType(self));
	TContentCoreSpecInfo_SetValidatorETag(out_info, TContentCoreSpec_ValidatorETag(self));
	TContentCoreSpecInfo_SetValidatorDate(out_info, TContentCoreSpec_ValidatorDate(self));
	TContentCoreSpec_Time(self, &tmp_time);
	TContentCoreSpecInfo_SetTime(out_info, &tmp_time);
	TContentCoreSpec_Expires(self, &tmp_type, &tmp_time);
	TContentCoreSpecInfo_SetExpireType(out_info, tmp_type);
	TContentCoreSpecInfo_SetExpires(out_info, &tmp_time);
}

/*
 * ContentCoreSpecInfo
 */

void
TContentCoreSpecInfo_Initialize(TContentCoreSpecInfo *self)
{
	slim_memset(self, 0, sizeof(TContentCoreSpecInfo));
	self->fContentLength = -1;
	self->fOriginLength = -1;
}

void
TContentCoreSpecInfo_Finalize(TContentCoreSpecInfo *self)
{
	if (self->fValidatorETag)
		TString_Delete(self->fValidatorETag);
	if (self->fValidatorDate)
		TString_Delete(self->fValidatorDate);
	slim_memset(self, 0, sizeof(TContentCoreSpecInfo));
}

/* make CoreSpecInfo from HTTP header string */
slim_int
TContentCoreSpecInfo_ReadHTTPHeaderSS(TContentCoreSpecInfo *self, slim_char* in_header, slim_int in_header_len,
									  slim_time *in_current_time, slim_int in_default_expire,
									  slim_int in_flag)
{
	TString validator_etag, validator_date;
	slim_split_ss ss[3];
	slim_char *date_s, *fmt;
	slim_int date_len, slen, max_age, diff, err = SLIM_E_OK;
	slim_time date_header_time, expires;
	slim_date date;
	slim_bool ok, no_cache, no_store, must_revalidate;
	slim_bool current_time_is_valid, date_header_is_specified, date_header_is_valid, expires_is_valid;

	SLIM_STRUCT_UNINITIALIZE(date_header_time);

	if (in_header == slim_nil)
		return SLIM_E_OK;

	validator_etag = validator_date = slim_nil;
	current_time_is_valid = (in_current_time->day != 0 || in_current_time->msec != 0);	

	SLIM_SPLIT_SS_SET(ss[0], in_header, in_header_len);
	if (slim_inet_split_header_id(ss, SLIM_TKID_HPHDR_Date_) && ss[1].len > 0) {
		date_header_is_specified = slim_true;
		date_s = ss[1].s;
		date_len = ss[1].len;
		date_header_is_valid = slim_time_parse(date_s, date_len,
			SLIM_TIME_YEAR_CORRECT_DYNAMIC|SLIM_TIME_TMZ_CORRECT_GMT, &date_header_time);
	} else {
		date_header_is_specified = date_header_is_valid = slim_false;
		date_s = slim_nil;
		date_len = 0;
	}

	/* get cache validator ETag: is stronger validator than Date: */
	SLIM_SPLIT_SS_SET(ss[0], in_header, in_header_len);
	ok = slim_inet_split_header_id(ss, SLIM_TKID_HPHDR_ETag_) && (ss[1].len > 0);
	if (ok) {
		/* new validator and overwrite it */
		SLIM_FROM_PUSH(SLIM_CONTENT_FROM_THTTPCHANNEL);
		validator_etag = String_NewSS(ss[1].s, ss[1].len);
		SLIM_FROM_POP();
		if (validator_etag == slim_nil) {
			err = SLIM_E_NOMEM;
			goto error_exit;
		}
	}
	if (validator_etag)
		TContentCoreSpecInfo_SetValidatorETag(self, validator_etag);

	/* Last-Modified: is stronger than Date: */
	SLIM_SPLIT_SS_SET(ss[0], in_header, in_header_len);
	ok = slim_inet_split_header_id(ss, SLIM_TKID_HPHDR_Last_Modified_) && (ss[1].len > 0);
	if (!ok && date_header_is_specified && 
		(in_flag & SLIM_CNTCLS_USE_DATE_AS_VALIDATOR) == SLIM_CNTCLS_USE_DATE_AS_VALIDATOR) {
		ss[1].s = date_s;
		ss[1].len = date_len;
		ok = slim_true;
	}
	if (ok) {
		/* new validator and overwrite it */
		SLIM_FROM_PUSH(SLIM_CONTENT_FROM_THTTPCHANNEL);
		validator_date = String_NewSS(ss[1].s, ss[1].len);
		SLIM_FROM_POP();
		if (validator_date == slim_nil) {
			err = SLIM_E_NOMEM;
			goto error_exit;
		}
	}
	if (validator_date == slim_nil &&
		(in_flag & SLIM_CNTCLS_USE_CURDATE_AS_VALIDATOR) == SLIM_CNTCLS_USE_CURDATE_AS_VALIDATOR) {
		/* validator none, use current time for the weakest validator */
		fmt = SLIM_T("%a, %d %b %Y %H:%M:%S GMT");
		if (current_time_is_valid) {
			slim_time_utcdate(in_current_time, &date);
			slen = slim_time_format(slim_nil, 0, fmt, &date);
			validator_date = String_NewSS(slim_nil, slen);
			if (validator_date != slim_nil) {
				slim_time_format(TString_Locate(validator_date), slen, fmt, &date);
				TString_Unlocate(validator_date);
			}
		}
	}
	if (validator_date)
		TContentCoreSpecInfo_SetValidatorDate(self, validator_date);

	/* get exipres */
	/* RFC 2616 14.9.3
	   If a response includes both an Expires header and a max-age
	   directive, the max-age directive overrides the Expires header, even
	   if the Expires header is more restrictive.
	*/
	SLIM_SPLIT_SS_SET(ss[0], in_header, in_header_len);
	ok = slim_inet_split_header_id(ss, SLIM_TKID_HPHDR_Expires_);
	if (ok) {
		expires_is_valid = slim_false;
		if (slim_time_parse(ss[1].s, ss[1].len, SLIM_TIME_YEAR_CORRECT_DYNAMIC|SLIM_TIME_TMZ_CORRECT_GMT, &expires)) {
			expires_is_valid = slim_true;
			/* find date header and calc the age value, and use current time as base time */
			if (current_time_is_valid && date_header_is_valid) {
				diff = slim_time_difference_sec(&expires, &date_header_time);
				if (diff < 0)
					diff = 0;
				expires = *in_current_time;
				slim_time_offset_sec(&expires, diff);
			}			
		} else {
			expires_is_valid = slim_true;
			expires = *in_current_time;
		}
		if (expires_is_valid) {
			TContentCoreSpecInfo_SetExpireType(self, SLIM_CONTENT_EXPIRE_VALID);
			TContentCoreSpecInfo_SetExpires(self, &expires);
		}
	}
	if (!ok && date_header_is_valid && validator_date && (in_flag & SLIM_CNTCLS_USE_HEURISTIC_EXPIRATION) == SLIM_CNTCLS_USE_HEURISTIC_EXPIRATION) {
		/* RFC2616 13.2.4
		   Also, if the response does have a Last-Modified time, the
		   heuristic expiration value SHOULD be no more than some
		   fraction of the interval since that time. A typical setting
		   of this fraction might be 10%. */
		SLIM_ASSERT((in_flag & SLIM_CNTCLS_USE_DATE_AS_VALIDATOR) != SLIM_CNTCLS_USE_DATE_AS_VALIDATOR);
		SLIM_ASSERT((in_flag & SLIM_CNTCLS_USE_CURDATE_AS_VALIDATOR) != SLIM_CNTCLS_USE_CURDATE_AS_VALIDATOR);
		date_len = TString_Length(validator_date);
		date_s = TString_Locate(validator_date);
		ok = slim_time_parse(date_s, date_len, SLIM_TIME_YEAR_CORRECT_DYNAMIC|SLIM_TIME_TMZ_CORRECT_GMT, &expires);
		TString_Unlocate(validator_date);
		if (ok) {
			if (current_time_is_valid) {
				diff = slim_time_difference_sec(&date_header_time, &expires);
				if (diff < 0)
					diff = 0;
				expires = *in_current_time;
				slim_time_offset_sec(&expires, diff / 10);
			} else {
				expires.day = expires.msec = 0;
			}
			TContentCoreSpecInfo_SetExpireType(self, SLIM_CONTENT_EXPIRE_VALID);
			TContentCoreSpecInfo_SetExpires(self, &expires);
			SLIM_ASSERT(ok); /* we intentionally use this value in the
								next if statement. */
		}
	}
	if (!ok && in_default_expire >= 0) {
		/* if default expire period is specified, set expires */
		/* if current_time is not valid, it equals day == msec == 0, which cause immediate expiration */
		if (current_time_is_valid) {
			expires = *in_current_time;
			slim_time_offset_sec(&expires, in_default_expire);
		} else {
			/* if not, expire immediately (current time is day=msec=0) */
			expires.day = expires.msec = 0;
		}
		TContentCoreSpecInfo_SetExpireType(self, SLIM_CONTENT_EXPIRE_VALID);
		TContentCoreSpecInfo_SetExpires(self, &expires);
	}

	/* get other cache control */
	SLIM_SPLIT_SS_SET(ss[0], in_header, in_header_len);
	ok = slim_inet_split_header_id(ss, SLIM_TKID_HPHDR_Pragma_);
	if (ok && slim_ss_istreq_ss(ss[1].s, ss[1].len, SLIM_TKNAM_HPSTR_no_cache, SLIM_TKLEN_HPSTR_no_cache))
		TContentCoreSpecInfo_SetHistoryOnly(self, slim_true);

	SLIM_SPLIT_SS_SET(ss[0], in_header, in_header_len);
	ok = slim_inet_split_header_id(ss, SLIM_TKID_HPHDR_Cache_Control_);
	if (ok) {
		slim_inet_read_cache_control(ss[1].s, ss[1].len, &max_age, &no_cache, &no_store, &must_revalidate);
		if (no_cache)
			TContentCoreSpecInfo_SetHistoryOnly(self, slim_true);
		if (no_store)
			TContentCoreSpecInfo_SetMemoryOnly(self, slim_true);
		if (max_age >= 0) {
			/* use current time as base time, if current time is not valid, use Date: header */
			if (current_time_is_valid) {
				expires = *in_current_time;
			} else if (date_header_is_valid) {
				expires = date_header_time;
			} else {
				/* if not, expire immediately (current time is day=msec=0) */
				expires.day = expires.msec = max_age = 0;
			}
			/* if not, it is not valid expire */
			slim_time_offset_sec(&expires, max_age);
			TContentCoreSpecInfo_SetExpireType(self, SLIM_CONTENT_EXPIRE_VALID);
			TContentCoreSpecInfo_SetExpires(self, &expires);
		}
		if (must_revalidate)
			TContentCoreSpecInfo_SetExpireType(self, SLIM_CONTENT_EXPIRE_MUST_REVALIDATE);
	}

error_exit:
	if (err != SLIM_E_OK)
		TContentCoreSpecInfo_Finalize(self);
	return err;
}

slim_int
TContentCoreSpecInfo_ReadHTTPHeader(TContentCoreSpecInfo *self, TString in_header, 
									slim_time *in_current_time, slim_int in_default_expire,
									slim_int in_flag)
{
	slim_int err;

	err = TContentCoreSpecInfo_ReadHTTPHeaderSS(self, TString_Lock(in_header), TString_Length(in_header), 
		in_current_time, in_default_expire, in_flag);
	TString_Unlock(in_header);

	return err;
}

/*
 * ContentSpec
 */
static void
iTContentSpec_Abort(iTContentSpec *iself, TContentSpec self)
{
	if ((iself->fFlag & SLIM_CONTENT_DONE) != 0)
		return;
	SLIM_ASSERT(iself->fRefCount == iself->fAbortCount);
	iself->fFlag |= SLIM_CONTENT_DONE | SLIM_CONTENT_ABORT;

	if (iself->fContentChannel) {
		(*iself->fContentChannelClass->fAbortProc)(iself->fContentChannel, self);
	}

	if ((iself->fFlag & SLIM_CONTENT_WRITEOPEN) != 0) {
		SLIM_ASSERT(slim_false);
		if (TContentCoreSpec_WriteClose(iself->fCoreSpec, iself->fWindowSize, iself->fCoreConsumedLength))
			iself->fFlag |= SLIM_CONTENT_CONTENTAVAIL;
		iself->fFlag &= ~SLIM_CONTENT_WRITEOPEN;
	}
}

static void *
iTContentSpec_WriteStartForAlloc(iTContentSpec *iself, slim_int in_reserve, slim_int *out_size)
{
	void *p;
	iTContentCoreSpec *icore_spec;

	SLIM_ASSERT(out_size != slim_nil);
	SLIM_ASSERT(iself->fCoreSpec != slim_nil);

	icore_spec = TContentCoreSpec_Lock(iself->fCoreSpec);
	p = iTContentCoreSpec_WriteAlloc(icore_spec, in_reserve, out_size);
	TContentCoreSpec_Unlock(iself->fCoreSpec);

	return p;
}

static void *
iTContentSpec_WriteStartForStreaming(iTContentSpec *iself, slim_int *out_size)
{
	void *p;
	iTContentCoreSpec *icore_spec;

	SLIM_ASSERT(out_size != slim_nil);
	SLIM_ASSERT(iself->fWindowSize >= 0);
	SLIM_ASSERT(iself->fCoreSpec != slim_nil);

	icore_spec = TContentCoreSpec_Lock(iself->fCoreSpec);
	p = iTContentCoreSpec_WriteStreaming(icore_spec, iself->fWindowSize, iself->fCoreConsumedLength, out_size);
	TContentCoreSpec_Unlock(iself->fCoreSpec);

	return p;
}

static void *
iTContentSpec_WriteStartForNormal(iTContentSpec *iself, slim_int in_reserve, slim_int *out_size)
{
	void *p;
	iTContentCoreSpec *icore_spec;

	SLIM_ASSERT(out_size != slim_nil);
	SLIM_ASSERT(iself->fWindowSize < 0);
	SLIM_ASSERT(iself->fCoreSpec != slim_nil);

	icore_spec = TContentCoreSpec_Lock(iself->fCoreSpec);
	p = iTContentCoreSpec_WriteNormal(icore_spec, in_reserve, iself->fCoreConsumedLength, out_size);
	TContentCoreSpec_Unlock(iself->fCoreSpec);

	return p;
}

static void
TContentSpec_MakePersistent(TContentSpec self)
{
	iTContentSpec *iself;

	iself = TContentSpec_Lock(self);
	if (iself->fContentChannel)
		(*iself->fContentChannelClass->fMakePersistentProc)(iself->fContentChannel, slim_true /* persistent */);
	TContentSpec_Unlock(self);
}

slim_int
TContentSpec_AllocChannel(TContentSpec self, slim_int in_scheme_id)
{
	iTContentSpec *iself;
	TContentChannelClass *channel_class;

	iself = TContentSpec_Lock(self);
	/* analyze url */
	channel_class = Content_ChannelClass(iself->fClass, iself->fURL, in_scheme_id);
	if (channel_class == slim_nil) {
		TContentSpec_SetErrorCode(self, SLIM_E_GENERIC);
		TContentSpec_Unlock(self);
		return SLIM_E_NOTFOUND;
	}
	
	/* create content channel */
	iself->fContentChannelClass = channel_class;
	iself->fContentChannel = (*channel_class->fNewProc)(channel_class, self, iself->fFlag);
	if (iself->fContentChannel == slim_nil) {
		TContentSpec_SetErrorCode(self, SLIM_E_NOMEM);
		TContentSpec_Unlock(self);
		return SLIM_E_NOMEM;
	}
	TContentSpec_Unlock(self);
	return SLIM_E_OK;
}

static void
TContentSpec_FreeChannel(TContentSpec self)
{
	iTContentSpec *iself;

	iself = TContentSpec_Lock(self);
	/* make content persistent in free channel (if necessary) */
	if (iself->fContentChannel) {
		(*iself->fContentChannelClass->fDeleteProc)(iself->fContentChannel, self);
		iself->fContentChannel = slim_nil;
	}
	TContentSpec_Unlock(self);
}

static slim_bool
TContentSpec_ReOpen(TContentSpec self)
{
	/* retry signal is sent from channel. new url has been already set to content spec 	*/
	/* (even scheme might have been changed by channel)								   	*/
	/* clear unnecessary data and preserve necessary one,								*/
	/* and allocate new channel, continue progressing.     								*/
	iTContentSpec *iself;
	TContentCoreSpec core_spec;
	TURLString new_url = slim_nil;
	slim_bool result = slim_false;
	slim_int err, flag, core_spec_flag, cont_spc_list_flag;

	if (!TContentSpec_IsReopen(self)) {
		return slim_false;
	}

	iself = TContentSpec_Lock(self);

	iself->fExtFlag &= ~SLIM_CNTSPEC_EXT_REOPEN;

	/* clear redirect infomation, and redirect to new location		*/
	/* clear unnecessary data and preserve necessary one. 			*/
	/* see TContentSpec_Tidy(). general, request data is necessary,	*/
	/* com data is reset by TContentSpec_FreeChannel().				*/
	/* response data should be reset.								*/

	if (iself->fRedirectURL) {
		/* Ugh!:
			TContentSpec::fRedirectURL may include a fragment.
			TContentSpec::fURL must not include a fragment.
			it is necessary to replace TContent::fFragment to new fragment.
		*/
		SLIM_FROM_PUSH(SLIM_CONTENT_FROM_TCONTENTSPEC);
		err = TURLString_MakeURLWithoutFragment(iself->fRedirectURL, iself->fClass->fURLSchemeInfoClass, &new_url);
		SLIM_FROM_POP();
		TURLString_Delete(iself->fRedirectURL);
		iself->fRedirectURL = slim_nil;
		if (err != SLIM_E_OK) {
			TContentSpec_Unlock(self);
			TContentSpec_SetErrorCode(self, SLIM_E_NOMEM);
			return slim_false;
		}
	}

	/* remove content spec from hash, and insert new content spec to hash, because url has changed */
	TContentSpecList_Remove(&iself->fClass->fContentSpecList, self);

	if (new_url != slim_nil) {
		if (iself->fOriginalURL == slim_nil)
			iself->fOriginalURL = iself->fURL; /* move */
		else
			TURLString_Delete(iself->fURL);	/* delete */
		/* redirect is done by original method */
		iself->fURL = new_url;
	}

	/* flag maintenance, clear content related flags */
	flag = iself->fFlag & ~(SLIM_POLL_DONEBIT | SLIM_CONTENT_TYPEAVAIL | SLIM_CONTENT_CONTENTAVAIL);								
	if (new_url != slim_nil)
		flag |= SLIM_CONTENT_REDIRECTED;
 	core_spec_flag = TContentCoreSpec_Flag(iself->fCoreSpec) & ~(SLIM_CORESPEC_FLAG_HISTORY_ONLY | SLIM_CORESPEC_FLAG_MEMORY_ONLY);

	/* com */
	TContentSpec_FreeChannel(self);

	core_spec = ContentCoreSpec_New();
	if (core_spec == slim_nil) {
		TContentSpec_Unlock(self);
		TContentSpec_SetErrorCode(self, SLIM_E_NOMEM);
		return slim_false;
	}

	TContentCoreSpec_SetFlag(core_spec, core_spec_flag, slim_true);
	TContentSpec_ChangeCoreSpec(self, core_spec);

	iself->fFlag = flag;

	/* alloc channel */
	if (TContentSpec_AllocChannel(self, SLIM_URL_SCHEME_UNKNOWN) == SLIM_E_OK) {
		if (TURLString_EqualUS(iself->fOriginalURL, iself->fURL)) {
			TURLString_Delete(iself->fOriginalURL);
			iself->fOriginalURL = slim_nil;
			iself->fFlag &= ~SLIM_CONTENT_REDIRECTED;
		}
		cont_spc_list_flag = TContentSpec_IsSharable(self) ? SLIM_FLAG_NONE : SLIM_CONTSPCLIST_FLAG_INHIBIT_SHARE;
		result = (TContentSpecList_Append(&iself->fClass->fContentSpecList, self, cont_spc_list_flag) != slim_pix_nil);
	}

	TContentSpec_Unlock(self);
	return result;
}

void
TContentSpec_AbortAll(TContentSpec self)
{
	iTContentSpec *iself;

	if(TContentSpec_IsDone(self))
		return;

	iself = TContentSpec_Lock(self);
	iself->fAbortCount = iself->fRefCount;
	iTContentSpec_Abort(iself, self);
	TContentSpec_Unlock(self);
}

static void
TContentSpec_AbortOne(TContentSpec self)
{
	iTContentSpec *iself;

	iself = TContentSpec_Lock(self);
	iself->fAbortCount++;

	/*
	 * Ugh!: There is a possibility that iself->fAbortCount > iself->fRefCount. 
	 *       Because SLIM_CONTENTINSTANCE_FLAG_ABORTED flag was not set to 
	 *       any TContent related to aborted TContentSpec when the TContentSpec
	 *       was aborted.
	 */
	SLIM_ASSERT(iself->fAbortCount >= 0 && iself->fAbortCount <= iself->fRefCount);

	if(iself->fAbortCount >= iself->fRefCount){
		iTContentSpec_Abort(iself, self);
		iself->fAbortCount = iself->fRefCount;
	}
	TContentSpec_Unlock(self);
}

slim_int
TContentSpec_Use(TContentSpec self)
{
	iTContentSpec *iself;
	slim_int count;

	iself = TContentSpec_Locate(self);
	iself->fRefCount++;
	count = iself->fRefCount;
	TContentSpec_Unlocate(self);

	return count;
}

slim_int
TContentSpec_DisuseX(TContentSpec self, slim_bool in_aborted)
{
	iTContentSpec *iself;
	slim_int count;

	if (!in_aborted) {
		TContentSpec_AbortOne(self);
	}

	iself = TContentSpec_Lock(self);

	if (iself->fRefCount <= 1) {
		SLIM_ASSERT(iself->fRefCount == 1);
		SLIM_ASSERT(iself->fAbortCount == 1);
		/* Ugh!: for safety, but is it necessary? */
		iTContentSpec_Abort(iself, self);
		/* hash table maintenance */
		TContentSpecList_Remove(&iself->fClass->fContentSpecList, self);
		TContentSpec_Unlock(self);

		/* make content persistent in tidy (in free channel)  (if necessary) */
		/* this content spec is no more used from any content, free it */
		TContentSpec_Tidy(self, slim_false);
		TContentSpec_Delete0(self);
		return 0;
	}

	iself->fRefCount--;
	iself->fAbortCount--;
	count = iself->fRefCount;
	SLIM_ASSERT(iself->fAbortCount >= 0);

	TContentSpec_Unlock(self);
	return count;
}

void
TContentSpec_SetStatusCode(TContentSpec self, slim_int in_code)
{
	iTContentSpec *iself;

	iself = TContentSpec_Locate(self);
	iself->fStatusCode = in_code;
	TContentSpec_Unlocate(self);
}

void
TContentSpec_SetCacheType(TContentSpec self, slim_int in_cache_type)
{
	iTContentSpec *iself;

	iself = TContentSpec_Locate(self);
	iself->fCacheType = in_cache_type;
	TContentSpec_Unlocate(self);
}

void
TContentSpec_SetChannelState(TContentSpec self, slim_int in_state)
{
	iTContentSpec *iself;

	iself = TContentSpec_Locate(self);
	iself->fChannelState = in_state;
	TContentSpec_Unlocate(self);
}

void
TContentSpec_SetErrorCode(TContentSpec self, slim_int in_error)
{
	iTContentSpec *ispec;
	ispec = TContentSpec_Locate(self);
	ispec->fErrorCode = in_error;
	if(in_error != SLIM_E_OK)
		ispec->fFlag |= SLIM_CONTENT_ERROR;
	TContentSpec_Unlocate(self);
}

void
TContentSpec_SetRedirectURL(TContentSpec self, TURLString in_url)
{
	iTContentSpec *iself;

	iself = TContentSpec_Locate(self);
	SLIM_ASSERT(iself->fRedirectURL == slim_nil);
	iself->fRedirectURL = in_url;
	iself->fExtFlag |= SLIM_CNTSPEC_EXT_REOPEN;
	TContentSpec_Unlocate(self);
}

void
TContentSpec_SetURL(TContentSpec self, TURLString in_url)
{
	iTContentSpec *iself;

	iself = TContentSpec_Locate(self);
	SLIM_ASSERT(!TContentSpec_IsSharable(self));
	if (iself->fURL != slim_nil)
		TURLString_Delete(iself->fURL);
	iself->fURL = in_url;
	TContentSpec_Unlocate(self);
}

void
TContentSpec_SetMethod(TContentSpec self, slim_int in_method)
{
	iTContentSpec *iself;

	iself = TContentSpec_Locate(self);
	iself->fMethod = in_method;
	TContentSpec_Unlocate(self);
}

void
TContentSpec_SetPostData(TContentSpec self, TPostData in_post_data)
{
	iTContentSpec *iself;

	iself = TContentSpec_Locate(self);
	if (iself->fPostData != slim_nil)
		TPostData_Delete(iself->fPostData);
	iself->fPostData = in_post_data;
	TContentSpec_Unlocate(self);
}

void
TContentSpec_SetRequestSent(TContentSpec self, slim_int in_req_len, slim_int in_req_sent)
{
	iTContentSpec *iself;

	iself = TContentSpec_Locate(self);
	iself->fRequestLen = in_req_len;
	iself->fRequestSent = in_req_sent;
	TContentSpec_Unlocate(self);
}

void
TContentSpec_SetURLByRedirect(TContentSpec self, TURLString in_url)
{
	iTContentSpec *iself;

	iself = TContentSpec_Locate(self);
	SLIM_ASSERT(iself->fPix == slim_pix_nil);
	SLIM_ASSERT(iself->fURL != slim_nil);
	if (iself->fOriginalURL == slim_nil)
		iself->fOriginalURL = iself->fURL;	/* move */
	else
		TURLString_Delete(iself->fURL);
	iself->fURL = in_url;
	if (TURLString_EqualUS(in_url, iself->fOriginalURL)) {
		TURLString_Delete(iself->fOriginalURL);
		iself->fOriginalURL = slim_nil;
	}
	TContentSpec_Unlocate(self);
}

void
TContentSpec_DoNotCache(TContentSpec self)
{
	iTContentSpec *ispec;

	ispec = TContentSpec_Lock(self);
	if (ispec->fContentChannel){
		/* do not make it persistent */
		(*ispec->fContentChannelClass->fMakePersistentProc)(ispec->fContentChannel, slim_false);
	}
	TContentSpec_Unlock(self);
}

void
TContentSpec_SetFlag(TContentSpec self, slim_int in_flag, slim_bool in_set)
{
	iTContentSpec *iself;

	iself = TContentSpec_Locate(self);
	if (in_set)
		iself->fFlag |= in_flag;
	else
		iself->fFlag &= ~in_flag;
	TContentSpec_Unlocate(self);
}

void
TContentSpec_SetExtFlag(TContentSpec self, slim_int in_flag, slim_bool in_set)
{
	iTContentSpec *iself;

	iself = TContentSpec_Locate(self);
	if (in_set)
		iself->fExtFlag |= in_flag;
	else
		iself->fExtFlag &= ~in_flag;
	TContentSpec_Unlocate(self);
}

void
TContentSpec_SetCacheMode(TContentSpec self, slim_int in_cache_mode)
{
	iTContentSpec *iself;

	iself = TContentSpec_Locate(self);
	iself->fFlag &= ~SLIM_CONTENT_CACHEMASK;
	iself->fFlag |= (in_cache_mode & SLIM_CONTENT_CACHEMASK);
	TContentSpec_Unlocate(self);
}

void
TContentSpec_SetWindowSize(TContentSpec self, slim_int in_window_size)
{
	iTContentSpec *iself;

	iself = TContentSpec_Locate(self);
	iself->fWindowSize = in_window_size;
	TContentSpec_Unlocate(self);
}

void
TContentSpec_SetPriority(TContentSpec self, slim_bool in_high)
{
	iTContentSpec *iself;

	iself = TContentSpec_Locate(self);
	if (in_high) {
		if (!(iself->fExtFlag & SLIM_CNTSPEC_EXT_HIGH_PRIORITY)) {
			iself->fExtFlag |= SLIM_CNTSPEC_EXT_HIGH_PRIORITY;
			iself->fClass->fContentSpecList.fHighPriorityItems++;
		}
	} else {
		if (iself->fExtFlag & SLIM_CNTSPEC_EXT_HIGH_PRIORITY) {
			iself->fExtFlag &= ~SLIM_CNTSPEC_EXT_HIGH_PRIORITY;
			iself->fClass->fContentSpecList.fHighPriorityItems--;
			SLIM_ASSERT(iself->fClass->fContentSpecList.fHighPriorityItems >= 0);
		}
	}
	TContentSpec_Unlocate(self);
}

void
TContentSpec_ChangeCoreSpec(TContentSpec self, TContentCoreSpec in_core_spec)
{
	iTContentSpec *iself;

	iself = TContentSpec_Locate(self);
	if (iself->fCoreSpec != slim_nil)
		TContentCoreSpec_Delete(iself->fCoreSpec);
	iself->fCoreSpec = in_core_spec;
	if (TContentCoreSpec_Content(in_core_spec) != slim_nil) {
		iself->fFlag |= SLIM_CONTENT_CONTENTAVAIL;
	}
	if (TContentCoreSpec_ContentType(in_core_spec) != SLIM_MIME_UNCERTAIN) {
		iself->fFlag |= SLIM_CONTENT_TYPEAVAIL;
	}
	/* TODO: set abort flag */
	TContentSpec_Unlocate(self);
}

void
TContentSpec_RobContentCoreSpecInfo(TContentSpec self, TContentCoreSpecInfo *in_info)
{
	slim_time cur_time, expire_time;

	if (TContentCoreSpecInfo_IsViaProxy(in_info))
		TContentSpec_SetViaProxy(self, slim_true);
	if (TContentCoreSpecInfo_IsHistoryOnly(in_info))
		TContentSpec_SetHistoryOnly(self, slim_true);
	if (TContentCoreSpecInfo_IsMemoryOnly(in_info))
		TContentSpec_SetMemoryOnly(self, slim_true);
	if (TContentCoreSpecInfo_IsDeferPersistent(in_info))
		TContentSpec_SetDeferPersistent(self, slim_true);
	if (TContentCoreSpecInfo_IsPartial(in_info))
		TContentSpec_SetPartial(self, slim_true);
	if (TContentCoreSpecInfo_IsValidatedPerSession(in_info))
		TContentSpec_SetValidatedPerSession(self, slim_true);
	if (TContentCoreSpecInfo_IsDeleteASAP(in_info))
		TContentSpec_SetDeleteASAP(self, slim_true);
	if (TContentCoreSpecInfo_IsExpired(in_info))
		TContentSpec_SetExpired(self, slim_true);
	if (TContentCoreSpecInfo_IsForwardLock(in_info))
		TContentSpec_SetForwardLock(self, slim_true);

	if (TContentCoreSpecInfo_ContentLength(in_info) >= 0)
		TContentSpec_SetContentLength(self, TContentCoreSpecInfo_ContentLength(in_info));
	if (TContentCoreSpecInfo_OriginLength(in_info) >= 0)
		TContentSpec_SetOriginLength(self, TContentCoreSpecInfo_OriginLength(in_info));
	TContentCoreSpecInfo_Time(in_info, &cur_time);
	if (cur_time.day != 0 || cur_time.msec != 0)
		TContentSpec_SetTime(self, &cur_time);
	switch (TContentCoreSpecInfo_ExpireType(in_info)) {
	case SLIM_CONTENT_EXPIRE_VALID:
		TContentCoreSpecInfo_Expires(in_info, &expire_time);
		TContentSpec_SetExpires(self, &expire_time);
		break;
	case SLIM_CONTENT_EXPIRE_MUST_REVALIDATE:
		TContentSpec_SetRevalidate(self);
		break;
	default:
		break;
	}

	/* move */
	if (TContentCoreSpecInfo_ValidatorETag(in_info)) {
		TContentSpec_SetValidatorETag(self, TContentCoreSpecInfo_ValidatorETag(in_info));
		TContentCoreSpecInfo_SetValidatorETag(in_info, slim_nil);
	}
	if (TContentCoreSpecInfo_ValidatorDate(in_info)) {
		TContentSpec_SetValidatorDate(self, TContentCoreSpecInfo_ValidatorDate(in_info));
		TContentCoreSpecInfo_SetValidatorDate(in_info, slim_nil);
	}
}

slim_bool
TContentSpec_CheckAuthCount(TContentSpec self, slim_int in_target)
{
	iTContentSpec *iself;
	slim_bool do_auth;

	iself = TContentSpec_Locate(self);
	if (in_target == SLIM_HTTP_AUTH_TARGET_PAGE) {
		iself->fPageAuthCount++;
		do_auth = (iself->fClass->fMaxPageAuth <= 0 || iself->fPageAuthCount <= iself->fClass->fMaxPageAuth);
	} else {
		SLIM_ASSERT(in_target == SLIM_HTTP_AUTH_TARGET_PROXY);
		iself->fProxyAuthCount++;
		do_auth = (iself->fClass->fMaxProxyAuth <= 0 || iself->fProxyAuthCount <= iself->fClass->fMaxProxyAuth);
	}
	TContentSpec_Unlocate(self);

	return do_auth;
}

slim_bool
TContentSpec_CheckRedirectCount(TContentSpec self)
{
	iTContentSpec *iself;
	slim_bool do_redirect;

	iself = TContentSpec_Locate(self);
	iself->fRedirectCount++;
	do_redirect = (iself->fClass->fMaxRedirect < 0 || iself->fRedirectCount <= iself->fClass->fMaxRedirect);
	TContentSpec_Unlocate(self);

	return do_redirect;
}

void
TContentSpec_DetermineMIMEType(TContentSpec self)
{
	iTContent *idummy;
	iTContentSpec *iself;
	TContentDeterminer determiner;
	void *data;
	slim_int len;
	slim_int guessed;

	iself = TContentSpec_Lock(self);
	if (!(iself->fFlag & SLIM_CONTENT_TYPEAVAIL)) {
		if (iself->fClass->fDeterminerClass && iself->fClass->fDummy) {
			idummy = TContent_Locate(iself->fClass->fDummy);
			iTContent_Init(idummy);
			idummy->fContentSpec = self;
			TContent_Unlocate(iself->fClass->fDummy);

			TContentDeterminer_Start(&determiner, iself->fClass->fDeterminerClass, iself->fClass->fDummy, slim_nil);
			TContentDeterminer_OmitCharSetProcess(&determiner);
			TContentDeterminer_Progress(&determiner);
			TContentDeterminer_Tidy(&determiner);

			idummy = TContent_Locate(iself->fClass->fDummy);
			idummy->fContentSpec = slim_nil;
			TContent_Unlocate(iself->fClass->fDummy);
		} else if (TContentCoreSpec_Content(iself->fCoreSpec) != slim_nil) {
			TContentCoreSpec_ReadOpen(iself->fCoreSpec, &data, &len);
			guessed = MIMEInfo_Guess(data, len, iself->fFlag, SLIM_MIME_UNCERTAIN);
			TContentCoreSpec_ReadClose(iself->fCoreSpec);
			if (guessed >= 0 || (iself->fFlag & SLIM_CONTENT_DONE)) {
				if (guessed < 0)
					guessed = SLIM_MIME_UNKNOWN;
				TContentCoreSpec_SetContentType(iself->fCoreSpec, guessed);
				iself->fFlag |= SLIM_CONTENT_TYPEAVAIL;
			}
		} else if (iself->fFlag & SLIM_CONTENT_DONE) {
			TContentCoreSpec_SetContentType(iself->fCoreSpec, SLIM_MIME_UNKNOWN);
			iself->fFlag |= SLIM_CONTENT_TYPEAVAIL;
		}
	}
	TContentSpec_Unlock(self);
}

void
TContentSpec_Tidy(TContentSpec self, slim_bool in_new)
{
	iTContentSpec *iself;

	iself = TContentSpec_Lock(self);

	if (!in_new) {
		/* delete channel */
		TContentSpec_FreeChannel(self);
	
		/* free allocated memory */
		if (iself->fURL)
			TURLString_Delete(iself->fURL);
		if (iself->fReferer)
			TURLString_Delete(iself->fReferer);
		if (iself->fPostData)
			TPostData_Delete(iself->fPostData);
		if (iself->fRedirectURL)
			TURLString_Delete(iself->fRedirectURL);
		if (iself->fOriginalURL)
			TURLString_Delete(iself->fOriginalURL);
		if (iself->fHTTPHeader)
			TString_Delete(iself->fHTTPHeader);
		if (iself->fCoreSpec != slim_nil)
			TContentCoreSpec_Delete(iself->fCoreSpec);
		if (iself->fPageAuth != slim_nil)
			TContentAuth_Delete(iself->fPageAuth);
		if (iself->fProxyAuth != slim_nil)
			TContentAuth_Delete(iself->fProxyAuth);
	}

	/* general */
	iself->fPix = slim_pix_nil;
	iself->fFlag = SLIM_FLAG_NONE;
	iself->fHashNext = (slim_opaque)slim_pix_nil;
	iself->fRefCount = 1;
	/* request */
	iself->fURL = slim_nil;
	iself->fReferer = slim_nil;
	iself->fPostData = slim_nil;
	iself->fRedirectURL = slim_nil;
	iself->fOriginalURL = slim_nil;
	iself->fHTTPHeader = slim_nil;
	iself->fMethod = SLIM_CONTENT_METHOD_GET;
	/* comm */
	iself->fContentChannelClass = slim_nil;
	iself->fContentChannel = slim_nil;
	iself->fCacheType = SLIM_CONTENT_CACHE_TYPE_NONE;
	iself->fExtFlag = SLIM_FLAG_NONE;
	iself->fChannelState = -1;
	iself->fStatusCode = -1;
	iself->fErrorCode = SLIM_E_OK;

	iself->fCoreSpec = slim_nil;

	/* for streaming */
	iself->fWindowSize = -1;	/* means no limit */
	iself->fCoreConsumedLength = 0;

	iself->fPageAuth = slim_nil;
	iself->fProxyAuth = slim_nil;

	TContentSpec_Unlock(self);
}

slim_int
TContentSpec_Progress(TContentSpec self, slim_int *out_sleep)
{
	iTContentSpec *iself;
	TContentChannelClass *classe;
	slim_int poll = SLIM_POLL_DONE;

	SLIM_ENTER(TContentSpec_Progress);
	iself = TContentSpec_Lock(self);
	classe = iself->fContentChannelClass;
	/* will return POLL_DONEBIT, SIGBIT, CONTINUE, SLEEP */
	if (iself->fContentChannel) {
		SLIM_LOG_FUNCENTER(TContentChannelClass, ProgressProc, self, (""));
		poll = (*classe->fProgressProc)(iself->fContentChannel, self, out_sleep);
		SLIM_LOG_FUNCEXIT(("ret=%s sleep=%d", slimGetPollName(poll), *out_sleep));
	}
	if (poll & SLIM_POLL_DONEBIT)
		iself->fFlag |= SLIM_CONTENT_DONE;
	if (SLIM_POLL_FLAG(poll) == SLIM_POLL_ERROR)
		iself->fFlag |= SLIM_CONTENT_ERROR;
	TContentSpec_Unlock(self);
	return poll;
}

TURLString
TContentSpec_Referer(TContentSpec self)
{
	TContentClass *classe;

	classe = TContentSpec_Class(self);
	return (*classe->fRestrictRefererProc)(classe,
		TContentSpec_URL(self), TContentSpec_RefererX(self), TContentSpec_By(self));
}

slim_bool
TContentSpec_FindHTTPHeaderByX(TContentSpec self, slim_char *in_s, slim_int in_id_or_len, slim_offlen *out_offlen)
{
	TString header;
	slim_char *str;
	slim_bool found;
	slim_split_ss ss[3];

	header = TContentSpec_Header(self);
	if(!header)
		return slim_false;
	str = TString_Locate(header);
	SLIM_SPLIT_SS_SET(ss[0], str, slim_strlen(str));
	found = slim_inet_find_http_headerX(ss, in_s, in_id_or_len);
	if(found){
		out_offlen->off = ss[1].s - str;
		out_offlen->len = ss[1].len;
	}
	TString_Unlocate(header);
	return found;
}

static slim_int
iTContentSpec_HeaderMIMEType(iTContentSpec *iself)
{
	TString header;
	slim_split_ss ss[3];
	slim_int mimetype = SLIM_MIME_UNKNOWN;
	slim_char *str;

	SLIM_ASSERT(iself->fCoreSpec != slim_nil);

	header = TContentCoreSpec_Header(iself->fCoreSpec);
	if (header == slim_nil)
		return SLIM_MIME_UNKNOWN;

	str = TString_Locate(header);
	SLIM_SPLIT_SS_SET(ss[0], str, slim_strlen(str));
	if (!slim_inet_split_header_id(ss, SLIM_TKID_HPHDR_Content_Type_)) {
		TString_Unlocate(header);
		return SLIM_MIME_UNKNOWN;
	}
	MIMEInfo_ReadContentTypeHeader(iself->fClass->fMIMEInfoClass, ss[1].s, ss[1].len, &mimetype, slim_nil);
	TString_Unlocate(header);
	return mimetype;
}

slim_int
TContentSpec_HeaderMIMEType(TContentSpec self)
{
	iTContentSpec *iself;
	slim_int type;

	iself = TContentSpec_Locate(self);
	type = iTContentSpec_HeaderMIMEType(iself);
	TContentSpec_Unlocate(self);
	return type;
}

slim_int
TContentSpec_SuffixMIMEType(TContentSpec self)
{
	slim_int type;
	if (TContentSpec_SuffixMIMETypeOrMakeFileNameX(self, slim_nil, &type, SLIM_CONTSPC_MKFNAME_DISPOSITION|SLIM_CONTSPC_MKFNAME_URL|SLIM_CONTSPC_MKFNAME_SUFFIXMIMETYPE) != SLIM_E_OK)
		return SLIM_MIME_UNKNOWN;
	return type;
}

static slim_int
iTContentSpec_HeaderCharSet(iTContentSpec *iself)
{
	TString header;
	slim_split_ss ss[3];
	slim_int chset = SLIM_CHARSET_UNKNOWN;
	slim_char *str;

	SLIM_ASSERT(iself->fCoreSpec != slim_nil);

	header = TContentCoreSpec_Header(iself->fCoreSpec);
	if (header == slim_nil)
		return SLIM_CHARSET_UNKNOWN;

	str = TString_Locate(header);
	SLIM_SPLIT_SS_SET(ss[0], str, slim_strlen(str));
	if (!slim_inet_split_header_id(ss, SLIM_TKID_HPHDR_Content_Type_)) {
		goto cleanup;
	}
	MIMEInfo_ReadContentTypeHeader(iself->fClass->fMIMEInfoClass, ss[1].s, ss[1].len, slim_nil, &chset);
cleanup:
	TString_Unlocate(header);
	return chset;
}

slim_int
TContentSpec_HeaderCharSet(TContentSpec self)
{
	iTContentSpec *iself;
	slim_int chset;

	iself = TContentSpec_Locate(self);
	chset = iTContentSpec_HeaderCharSet(iself);
	TContentSpec_Unlocate(self);
	return chset;
}

slim_int
TContentSpec_SuffixMIMETypeOrMakeFileNameX(TContentSpec self, TString *out_fname, slim_int *out_mimetype, slim_int in_which)
{
	TURLSchemeInfoClass *scheme_class;
	slim_int err;
	iTContentSpec *iself;
	TURLString orig_url, url;
	TString header;
	slim_split_ss ss[SLIM_SPLITURL_SPLITS];
	slim_char *str;

	iself = TContentSpec_Locate(self);
	SLIM_ASSERT(iself->fCoreSpec != slim_nil);
	scheme_class = iself->fClass->fURLSchemeInfoClass;
	header = TContentCoreSpec_Header(iself->fCoreSpec);
	orig_url = iself->fOriginalURL;
	url = iself->fURL;
	TContentSpec_Unlocate(self);

	err = SLIM_E_NOTFOUND;
	if(header && (in_which & SLIM_CONTSPC_MKFNAME_DISPOSITION)){
		str = TString_Lock(header);
		SLIM_SPLIT_SS_SET(ss[0], str, slim_strlen(str));
		if (slim_inet_split_header_id(ss, SLIM_TKID_HPHDR_Content_Disposition_)) {
			ss[0] = ss[1];
			if (slim_inet_read_content_disposition(ss, slim_nil) && ss[1].len > 0){
				if (in_which & SLIM_CONTSPC_MKFNAME_SUFFIXMIMETYPE) {
					/* SLIM_SPLITURL_SPLITS >= 3 */
					if(slim_rsplbefore_char(&ss[1], SLIM_C('.'))) {
						*out_mimetype = MIMEInfo_IDFindBySuffix(iself->fClass->fMIMEInfoClass, ss[2].s, ss[2].len);
					} else {
						*out_mimetype = SLIM_MIME_UNKNOWN;
					}
					err = SLIM_E_OK;
				} else {
					*out_fname = String_NewSS(ss[1].s, ss[1].len);
					if(*out_fname)
						err = SLIM_E_OK;
					else
						err = SLIM_E_NOMEM;
				}
			}
		}
		TString_Unlock(header);
	}
	if(err != SLIM_E_NOTFOUND)
		return err;
	if(!(in_which & (SLIM_CONTSPC_MKFNAME_ORIG_URL|SLIM_CONTSPC_MKFNAME_URL)))
		return SLIM_E_NOTFOUND;

	if((in_which & (SLIM_CONTSPC_MKFNAME_ORIG_URL|SLIM_CONTSPC_MKFNAME_URL)) == SLIM_CONTSPC_MKFNAME_ORIG_URL)
		url = orig_url;
again:
	if(url){
		URLSchemeInfo_SplitURL(scheme_class, TURLString_Lock(url), TURLString_Length(url), ss);
		if(ss[SLIM_SPLITURL_PATH].len > 0){
			ss[0] = ss[SLIM_SPLITURL_PATH];
			if(slim_rsplboth_char(ss, SLIM_C('/'))){
				if (in_which & SLIM_CONTSPC_MKFNAME_SUFFIXMIMETYPE) {
					/* SLIM_SPLITURL_SPLITS >= 3 */
					if(slim_rsplbefore_char(&ss[1], SLIM_C('.'))) {
						*out_mimetype = MIMEInfo_IDFindBySuffix(iself->fClass->fMIMEInfoClass, ss[2].s, ss[2].len);
					} else {
						*out_mimetype = SLIM_MIME_UNKNOWN;
					}
					err = SLIM_E_OK;
				} else {
					*out_fname = String_NewSS(ss[1].s, ss[1].len);
					if(*out_fname)
						err = SLIM_E_OK;
					else
						err = SLIM_E_NOMEM;
				}
			}
		}
		TURLString_Unlock(url);
	}
	if(err == SLIM_E_NOTFOUND && url != orig_url &&
	   (in_which & SLIM_CONTSPC_MKFNAME_ORIG_URL)){
		url = orig_url;
		goto again;
	}
	return err;
}

void
TContentSpec_WriteOpen(TContentSpec self, slim_int in_content_len)
{
	iTContentSpec *iself;

	SLIM_ENTER(TContentSpec_WriteOpen);

	SLIM_ASSERT(!TContentSpec_IsWriteOpen(self));

	iself = TContentSpec_Locate(self);
	SLIM_ASSERT(iself->fCoreSpec != slim_nil);
	TContentCoreSpec_WriteOpen(iself->fCoreSpec, in_content_len);
	iself->fFlag |= SLIM_CONTENT_WRITEOPEN;
	TContentSpec_Unlocate(self);
}

void
TContentSpec_WriteClose(TContentSpec self)
{
	iTContentSpec *iself;

	SLIM_ENTER(TContentSpec_WriteClose);

	SLIM_ASSERT(TContentSpec_IsWriteOpen(self));

	iself = TContentSpec_Lock(self);
/* This flag will avoid some over computation on pointer of content that is already being computed */
#ifdef STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP
	iself->fFlag |= SLIM_CONTENT_FLAG_MUTEX;
#endif /* STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP */
	SLIM_ASSERT(iself->fCoreSpec != slim_nil);
	if (TContentCoreSpec_WriteClose(iself->fCoreSpec, iself->fWindowSize, iself->fCoreConsumedLength))
		iself->fFlag |= SLIM_CONTENT_CONTENTAVAIL;
	iself->fFlag &= ~SLIM_CONTENT_WRITEOPEN;
#ifdef STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP
	iself->fFlag &= ~SLIM_CONTENT_FLAG_MUTEX;
#endif /* STB_CONFIG_USE_IMAGE_CONTENT_CLEANUP */
	TContentSpec_Unlock(self);
}

void *
TContentSpec_WriteStart(TContentSpec self, slim_int in_reserve, slim_int *out_size)
{
	void *p;
	iTContentSpec *iself;

	SLIM_ENTER(TContentSpec_WriteStart);

	SLIM_ASSERT(out_size != slim_nil);
	SLIM_ASSERT(TContentSpec_IsWriteOpen(self));

	iself = TContentSpec_Lock(self);
	if (TContentCoreSpec_Content(iself->fCoreSpec) == slim_nil)
		p = iTContentSpec_WriteStartForAlloc(iself, in_reserve, out_size);
	else if (iself->fWindowSize >= 0)
		p = iTContentSpec_WriteStartForStreaming(iself, out_size);
	else
		p = iTContentSpec_WriteStartForNormal(iself, in_reserve, out_size);
	TContentSpec_Unlock(self);

	return p;
}

void
TContentSpec_WriteEnd(TContentSpec self, slim_int in_nwritten)
{
	iTContentSpec *iself;

	SLIM_ENTER(TContentSpec_WriteEnd);

	SLIM_ASSERT(TContentSpec_IsWriteOpen(self));

	iself = TContentSpec_Locate(self);
	if (TContentCoreSpec_WriteEnd(iself->fCoreSpec, in_nwritten))
		iself->fFlag |= SLIM_CONTENT_CONTENTAVAIL;
	TContentSpec_Unlocate(self);
}

void
TContentSpec_ClearAuth(TContentSpec self)
{
	iTContentSpec *iself;

	iself = TContentSpec_Locate(self);
	if (iself->fPageAuth != slim_nil) {
		TContentAuth_Delete(iself->fPageAuth);
		iself->fPageAuth = slim_nil;
	}
	if (iself->fProxyAuth != slim_nil) {
		TContentAuth_Delete(iself->fProxyAuth);
		iself->fProxyAuth = slim_nil;
	}
	TContentAuth_Unlocate(self);
}

void
TContentSpec_RemoveBOM(TContentSpec self, slim_int in_chset)
{
	slim_vhandle h;
	slim_split_ss ss;
	slim_int bom_len;
	slim_char *s;
	slim_int s_len;

	h = TContentSpec_Content(self);
	s = slim_vhandle_lock(h);
	s_len = TContentSpec_ContentLength(self);
	SLIM_SPLIT_SS_SET(ss, s, s_len);
	bom_len = 0;
	switch (in_chset) {
	case SLIM_CHARSET_UTF_8:
		if (ss.len > 3 && ss.s[0] == 0xef && ss.s[1] == 0xbb && ss.s[2] == 0xbf) { /* BOM */
			SLIM_SS_FORWARD(ss.s, ss.len, 3);
			bom_len = 3;
		}
		break;
	case SLIM_CHARSET_UTF_16BE:
		if (ss.len > 2 && ss.s[0] == 0xfe && ss.s[1] == 0xff) { /* BOM 0xffef */
			SLIM_SS_FORWARD(ss.s, ss.len, 2);
			bom_len = 2;
		}
		break;
	case SLIM_CHARSET_UTF_16LE:
		if (ss.len > 2 && ss.s[0] == 0xff && ss.s[1] == 0xfe) { /* BOM 0xffef */
			SLIM_SS_FORWARD(ss.s, ss.len, 2);
			bom_len = 2;
		}
		break;
	default:
		break;
	}
	slim_memmove(s, ss.s, ss.len);
	TContentSpec_SetContentLength(self, ss.len);
	slim_vhandle_unlock(h);
}

/*
 * ContentSpecFactory
 */

slim_bool
TContentSpecFactory_Initialize(TContentSpecFactory *self, TContentClass *in_class, ContentSpecFactory_PrepareProc in_proc, slim_opaque in_userdata)
{
	if(!in_class || !in_proc)
		return slim_false;

	self->fContentClass = in_class;
	self->fPrepare = in_proc;
	self->fUserData = in_userdata;
	return slim_true;
}

/*
 * ContentClass
 */

#define SLIM_CONTENT_REQFLAG_MASK	\
	(SLIM_CONTENT_DONE | SLIM_CONTENT_ABORT | SLIM_CONTENT_ERROR | SLIM_CONTENT_TYPEAVAIL | SLIM_CONTENT_CONTENTAVAIL)

TContentSpec
Content_NewContentSpec(TContentClass *in_class, TContentRequest *in_req)
{
	TContentSpec spec;
	iTContentSpec *ispec;
	TContentCoreSpec core_spec;

	/* NOTE: in_req may be nil */

	/* create content spec */
	SLIM_FROM_PUSH(SLIM_CONTENT_FROM_TCONTENTSPEC);
	spec = ContentSpec_New0();
	SLIM_FROM_POP();
	if (spec == slim_nil)
		return slim_nil;

	SLIM_FROM_PUSH(SLIM_CONTENT_FROM_CORESPEC);
	core_spec = ContentCoreSpec_New();
	SLIM_FROM_POP();
	if (core_spec == slim_nil) {
		TContentSpec_Delete0(spec);
		return slim_nil;
	}

	TContentSpec_Tidy(spec, slim_true);

	ispec = TContentSpec_Lock(spec);
	ispec->fClass = in_class;

	if(in_req){
		ispec->fFlag = TContentRequest_Flag(in_req) & ~SLIM_CONTENT_REQFLAG_MASK;

		ispec->fMethod = TContentRequest_Method(in_req);

		SLIM_ASSERT(TContentRequest_URL(in_req) != slim_nil);
		ispec->fURL = URLString_NewUS(TContentRequest_URL(in_req));
		if (TContentRequest_RefererX(in_req))
			ispec->fReferer = URLString_NewUS(TContentRequest_RefererX(in_req));

		ispec->fPostData = TContentRequest_PostData(in_req);
		TContentRequest_ForgetPostData(in_req);

		ispec->fHTTPHeader = TContentRequest_HTTPHeader(in_req);
		TContentRequest_ForgetHTTPHeader(in_req);

		ispec->fPageAuth = TContentRequest_PageAuth(in_req);
		TContentRequest_ForgetPageAuth(in_req);

		ispec->fProxyAuth = TContentRequest_ProxyAuth(in_req);
		TContentRequest_ForgetProxyAuth(in_req);

		if (TContentRequest_IsXMLHttpRequest(in_req)) {
			ispec->fExtFlag |= SLIM_CNTSPEC_EXT_XMLHTTPREQUEST;
		}
	}
	ispec->fCoreSpec = core_spec;
	TContentSpec_Unlock(spec);
	return spec;
}

#define SLIM_CONTENT_NULLSPECFLAG	(SLIM_CONTENT_DONE | SLIM_CONTENT_ERROR)

TContentSpec
Content_NewNullContentSpec(TContentClass *in_class, TContentRequest *in_req)
{
	TContentSpec spec;

	spec = Content_NewContentSpec(in_class, in_req);
	if (spec == slim_nil)
		return slim_nil;

	TContentSpec_SetFlag(spec, SLIM_CONTENT_NULLSPECFLAG, slim_true);
	TContentSpec_SetErrorCode(spec, SLIM_E_GENERIC);
	TContentSpec_SetChannelState(spec, SLIM_CONTENTSTATE_READINGCACHE);	/* Ugh!: suitable state? */
	TContentSpec_SetCurrentLength(spec, 0);
	TContentSpec_SetContentLength(spec, -1);
	TContentSpec_SetOriginLength(spec, -1);
	TContentSpec_SetContentType(spec, SLIM_MIME_UNKNOWN);

	return spec;
}

TContent
Content_New(TContentClass *in_class, TContentRequest *in_req)
{
	TContent cont;
	iTContent *icont;

	/* NOTE: in_req may be nil */

	cont = Content_New0();
	if (cont == slim_nil)
		return slim_nil;

	icont = TContent_Locate(cont);
	iTContent_Init(icont);
	TContent_Unlocate(cont);

	if (in_req == slim_nil)
		return cont;

	icont = TContent_Locate(cont);
	icont->fRequestFlag = TContentRequest_Flag(in_req);
	icont->fURLCharSet = icont->fFragmentCharSet = TContentRequest_URLCharSet(in_req);
	TContent_Unlocate(cont);

	if (TContentRequest_RefererX(in_req)){
		if(!TContent_SetReferer(cont, TContentRequest_RefererX(in_req))){
			TContent_Delete0(cont);
			return slim_nil;
		}
	}

	if (TContentRequest_Fragment(in_req)){
		if(!TContent_SetFragmentTS(cont, TContentRequest_Fragment(in_req), TContentRequest_FragmentCharSet(in_req))){
			TContent_SetReferer(cont, slim_nil);
			TContent_Delete0(cont);
			return slim_nil;
		}
	}

	return cont;
}

static void
Content_ChannelSyncPersistentInfo(TContentClass *in_class)
{
	slim_int i;

	for (i = 0; i < SLIM_CONTENT_MAX_CHANNELS; i++)
		if (in_class->fChannelTable[i].fContentChannelClass)
			(in_class->fChannelTable[i].fContentChannelClass->fSyncPersistentInfoProc)
				(in_class->fChannelTable[i].fContentChannelClass);
}

static void
Content_CheckSizeLimit(TContentClass *in_class, TContentSpec in_spec)
{
	TSpecList *list;
	slim_pix pix;
	slim_int content_type;
	slim_int current_length;
	TContentSizeLimit *limit;

	list = &in_class->fSizeLimit;
	if (TSpecList_Length(list) == 0)
		return;

	content_type = TContentSpec_ContentType(in_spec);
	current_length = TContentSpec_CurrentLength(in_spec);

	pix = TSpecList_First(list);
	while (pix) {
		limit = TSpecList_LockItem(list, pix);
		if ((limit->fMIMEType == content_type)
		    && (limit->fLimit < current_length)) {
			TContentSpec_AbortAll(in_spec);
			TContentSpec_SetErrorCode(in_spec, SLIM_CONTENT_E_SIZEOVER);
		}
		TSpecList_UnlockItem(list, pix);
		pix = TSpecList_Next(list, pix);
	}
}

static TURLString
Content_RestrictReferer(TContentClass *in_class, TURLString in_url, TURLString in_referer, slim_int in_by)
{

	if (in_referer == slim_nil) {
		return slim_nil;
	} else if (TURLString_IsHTTP(in_referer)) {
		return in_referer;
	} else if (!TURLString_IsHTTPS(in_referer)) {
		return slim_nil;
	} else if (TURLString_IsHTTPS(in_url)) {
		/* Both in_url and in_referer are https now. check cross-domain */
		if (!TURLString_CompareUS(in_url, in_referer,
			SLIM_URLSS_CMP_SCHEME|SLIM_URLSS_CMP_HOST|SLIM_URLSS_CMP_PORT)) {
			return slim_nil;
		}
		return in_referer;
	} else {
		return slim_nil;
	}
}

slim_bool
Content_Initialize(TContentClass *in_class, Content_NotifyProc in_proc, slim_opaque in_aux,
				   TMIMEInfoClass *in_mime_class, TURLSchemeInfoClass *in_scheme_class)
{
	slim_bool result;
	slim_int i;

	SLIM_ENTER(Content_Initialize);

	slim_memset(in_class, 0, sizeof(TContentClass));
	SLIM_FROM_PUSH(SLIM_CONTENT_FROM_TCONTENT);
	result = TContentSpecList_Initialize(&in_class->fContentSpecList);
	SLIM_FROM_POP();
	if (!result) {
		return slim_false;
	}
	SLIM_FROM_PUSH(SLIM_CONTENT_FROM_TCONTENT);
	result = TSpecList_Initialize(&in_class->fSizeLimit, sizeof(TContentSizeLimit));
	SLIM_FROM_POP();
	if (!result) {
		TContentSpecList_Finalize(&in_class->fContentSpecList);
		return slim_false;
	}
	SLIM_FROM_PUSH(SLIM_CONTENT_FROM_TCONTENT);
	in_class->fDummy = Content_New(in_class, slim_nil);
	SLIM_FROM_POP();
	if (!in_class->fDummy) {
		TSpecList_Finalize(&in_class->fSizeLimit);
		TContentSpecList_Finalize(&in_class->fContentSpecList);
		return slim_false;
	}

	for (i = 0; i < SLIM_CONTENT_MAX_CHANNELS; i++)
		in_class->fChannelTable[i].fSchemeID = SLIM_URL_SCHEME_UNKNOWN;
	in_class->fFlag = SLIM_CNTCLS_USE_HEURISTIC_EXPIRATION;

	in_class->fDefaultCacheMode = SLIM_CONFIG_CONTENT_DEFAULT_CACHE_MODE;
	in_class->fL2CacheTiming = SLIM_CONFIG_CONTENT_DEFAULT_L2CACHE_TIMING;
	in_class->fDeferPersistent = slim_false;
	in_class->fNotifyProc = in_proc;
	in_class->fAux = in_aux;
	in_class->fMIMEInfoClass = in_mime_class;
	in_class->fURLSchemeInfoClass = in_scheme_class;
	in_class->fMaxRedirect = SLIM_CONFIG_CONTENT_MAXREDIRECT;
	in_class->fMaxPageAuth = SLIM_CONFIG_CONTENT_MAXPAGEAUTH;
	in_class->fMaxProxyAuth = SLIM_CONFIG_CONTENT_MAXPROXYAUTH;
	in_class->fPersistentMaxStayTime = SLIM_CONFIG_CONTENT_PERSISTENT_MAXSTAYTIME;
	in_class->fDeterminerClass = slim_nil;
	in_class->fDRMManager = slim_nil;
	in_class->fContentSpecFactory = slim_nil;
	in_class->fRestrictRefererProc = Content_RestrictReferer;
	return slim_true;
}

void
Content_Finalize(TContentClass *in_class)
{
	SLIM_ENTER(Content_Finalize);

	TContent_Delete0(in_class->fDummy);	
	TSpecList_Finalize(&in_class->fSizeLimit);
	TContentSpecList_Finalize(&in_class->fContentSpecList);
}

slim_bool
Content_RegisterChannel(TContentClass *in_class, slim_int in_scheme, TContentChannelClass *in_channel_class)
{
	slim_int i;

	for (i = 0; i < SLIM_CONTENT_MAX_CHANNELS; i++){
		if (in_class->fChannelTable[i].fSchemeID == SLIM_URL_SCHEME_UNKNOWN
		    || in_class->fChannelTable[i].fSchemeID == in_scheme){
			in_class->fChannelTable[i].fSchemeID = in_scheme;
			in_class->fChannelTable[i].fContentChannelClass = in_channel_class;
			return slim_true;
		}
	}
	return slim_false;
}

void
Content_UnregisterChannel(TContentClass *in_class, slim_int in_scheme)
{
	slim_int i;

	for (i = 0; i < SLIM_CONTENT_MAX_CHANNELS; i++){
		if (in_class->fChannelTable[i].fSchemeID == in_scheme){
			in_class->fChannelTable[i].fSchemeID = SLIM_URL_SCHEME_UNKNOWN;
			in_class->fChannelTable[i].fContentChannelClass = slim_nil;
			return;
		}
	}
}

TContentChannelClass *
Content_ChannelClass(TContentClass *in_class, TURLString in_url, slim_int in_scheme_id)
{
	TContentChannelClass *ret;
	slim_int i;
	slim_split_ss ss[2];
	slim_char *s;

	if (in_scheme_id == SLIM_URL_SCHEME_UNKNOWN){
		s = TURLString_Locate(in_url);
		SLIM_SPLIT_SS_SET(ss[0], s, TURLString_Length(in_url));
		slim_splafter_char(ss, SLIM_C(':'));
		in_scheme_id = URLSchemeInfo_IDFindSS(in_class->fURLSchemeInfoClass, s, ss[1].len);
		TURLString_Unlocate(in_url);
		if (in_scheme_id == SLIM_URL_SCHEME_UNKNOWN)
			return slim_nil;
	}
	ret = slim_nil;
	for (i = 0; i < SLIM_CONTENT_MAX_CHANNELS; i++){
		if (in_class->fChannelTable[i].fSchemeID == in_scheme_id){
			ret = in_class->fChannelTable[i].fContentChannelClass;
			break;
		}
	}
	return ret;
}

static slim_int
Content_ProgressActiveContentSpec(TContentClass *in_class, slim_bool in_high_priority, slim_int *out_count)
{
	slim_pix pix, next_pix;
	TContentSpec cur;
	slim_int err, sleep, min_sleep, num_online, status_code;
	slim_bool high_priority;

	min_sleep = SLIM_INT_MAX;
	num_online = 0;
	pix = TContentSpecList_FirstItem(&in_class->fContentSpecList);
	while (pix != slim_pix_nil) {
		TContentSpecList_GetItem(&in_class->fContentSpecList, pix, &cur);
		high_priority = TContentSpec_HasHighPriority(cur);
		SLIM_LOG_MSG(("Spec 0x%08x HighPriority=%s", cur, high_priority ? "true" : "false"));
		if ((high_priority && !in_high_priority) ||
			(!high_priority && in_high_priority)) {
			pix = TContentSpecList_NextItem(&in_class->fContentSpecList, pix);
			continue;
		}

		if (TContentSpec_IsDone(cur)) {
			SLIM_LOG_MSG(("Spec 0x%08x is DONE", cur));
			err = SLIM_POLL_DONE;
		} else {
			SLIM_LOG_FUNCENTER(TContentSpec, Progress, cur, (""));
			err = TContentSpec_Progress(cur, &sleep);
			SLIM_LOG_FUNCEXIT(("ret=%d sleep=%d", err, sleep));
			if (err == SLIM_POLL_CONTINUE || err == SLIM_POLL_SLEEP) {
				if(TContentSpec_IsUseNet(cur)) {
					SLIM_LOG_MSG(("Spec 0x%08x is using net.", cur));
					num_online++;
				}
				if (err == SLIM_POLL_CONTINUE)
					min_sleep = 0;
				min_sleep = SLIM_MIN(min_sleep, sleep);
				SLIM_ASSERT(min_sleep >= 0);
			}
		}

		if ((err & SLIM_POLL_DONEBIT) != 0 && TContentSpec_IsWriteOpen(cur)) {
			SLIM_ASSERT(slim_false);
			SLIM_LOG_MSG(("WriteClose"));
			TContentSpec_WriteClose(cur);
		}

		if (TContentSpec_IsContentAvail(cur) && !TContentSpec_IsTypeAvail(cur)) {
			TContentSpec_DetermineMIMEType(cur);
			if (in_class->fDRMManager != slim_nil && TContentSpec_IsTypeAvail(cur) &&
				MIMEInfo_IDIsDRM(in_class->fMIMEInfoClass, TContentSpec_ContentType(cur))) {
				TContentSpec_SetForwardLock(cur, slim_true);
			}
		}

		if (TContentSpec_IsTypeAvail(cur)) {
			SLIM_LOG_MSG(("CheckSizeLimit"));
			Content_CheckSizeLimit(in_class, cur);
		}

		next_pix = TContentSpecList_NextItem(&in_class->fContentSpecList, pix);

		if ((err & SLIM_POLL_BITMASK) == SLIM_POLL_SIGBIT) {
			SLIM_ASSERT(err & SLIM_CONTENT_SIGREOPEN);
			/* retry signal is sent from channel, try to re-open content spec */
			/* first check break bit, because redirection has occurred and connection is abnormally closed (DONEBIT) */
			/* if redirection but error has occurred in connection,
			   SLIM_POLL_SIGBIT and SLIM_POLL_DONE are set, so check redirect URL */
			if (TContentSpec_ReOpen(cur)) {
				/* retry TContentSpec_Progress() -- for http, create stream and request */
				next_pix = (slim_pix)TContentSpec_GetPtr(cur, SLIM_OFFSETOF(iTContentSpec, fPix));
			} else {
				TContentSpec_AbortAll(cur);
				TContentSpecList_Deactivate(&in_class->fContentSpecList, cur);
			}
		} else if (err & SLIM_POLL_DONEBIT) {
			/* unlink cur entry form list (still exist in hash table) */
			TContentSpecList_Deactivate(&in_class->fContentSpecList, cur);

			/* make content persistent */
			if (in_class->fL2CacheTiming == SLIM_CONTENT_L2CACHE_TIMING_ON_CONTENT_DONE) {
				/* make content persistent on content done */
				TContentSpec_MakePersistent(cur);
			} else if (in_class->fL2CacheTiming == SLIM_CONTENT_L2CACHE_TIMING_ON_IDLE) {
				/* defer make content persistent (reuse hash next) */
				in_class->fDeferPersistent = slim_true; /* hint */
				TContentSpec_SetCoreSpecFlag(cur, SLIM_CORESPEC_FLAG_DEFER_PERSISTENT, slim_true);
			}

			/* zero length and status code is not 200 OK always leads to error */
			if (SLIM_POLL_FLAG(err) == SLIM_POLL_DONE && !TContentSpec_IsAllowEmpty(cur)) {
				status_code = TContentSpec_StatusCode(cur);
				if (status_code != -1 && /* status code is available */
					status_code != SLIM_HTTP_CODE_OK && 
					status_code != SLIM_HTTP_CODE_Not_Modified && 
					TContentSpec_ContentLength(cur) == 0 &&
					TContentSpec_ErrorCode(cur) == SLIM_E_OK) {
					TContentSpec_SetErrorCode(cur, SLIM_CONTENT_E_NO_CONTENT);
					err = SLIM_POLL_ERROR;
				}
			}
		}
		pix = next_pix;
	}

	*out_count += num_online;
	return min_sleep;
}

static slim_int
Content_HTTPCacheProgress(TContentClass *in_class)
{
	THTTPChannelClass *channel_class;
	slim_int result;

	/* Ugh!: HTTP specific */
	channel_class = (THTTPChannelClass *)Content_ChannelClass(in_class, slim_nil, SLIM_URL_SCHEME_HTTP);
	if (channel_class == slim_nil)
		return SLIM_INT_MAX;
	SLIM_LOG_FUNCENTER(THTTPChannelClass, CacheProgressProc, channel_class, (""));
	result = (*channel_class->fCacheProgressProc)(channel_class);
	SLIM_LOG_FUNCEXIT(("ret=%d", result));
	return result;
}

/* return sleep time, according to the number of POLL_CONTINUE and POLL_SLEEP */
slim_int
Content_Progress(TContentClass *in_class, slim_int *out_count)
{
	slim_pix pix, next_pix;
	TContentSpec cur;
	slim_int sleep, min_sleep, tick;

	SLIM_ENTER(Content_Progress);

	*out_count = 0;
	SLIM_LOG_FUNCENTER(Content, HTTPCacheProgress, in_class, (""));
	min_sleep = Content_HTTPCacheProgress(in_class);
	SLIM_LOG_FUNCEXIT(("ret=%d", min_sleep));
	pix = TContentSpecList_FirstItem(&in_class->fContentSpecList);
	if (pix == slim_pix_nil) {
		/* if idle, make content persistent and sync persistent info to l2 cache */
		if ((in_class->fL2CacheTiming == SLIM_CONTENT_L2CACHE_TIMING_ON_IDLE) && in_class->fDeferPersistent) {
			next_pix = TContentSpecList_DoneSpecPix(&in_class->fContentSpecList);
			if (next_pix != slim_pix_nil) {
				tick = slimGetTickCount();
				for (;;) {
					TContentSpecList_GetItem(&in_class->fContentSpecList, next_pix, &cur);
					if (TContentSpec_IsDeferPersistent(cur)) {
						TContentSpec_SetCoreSpecFlag(cur, SLIM_CORESPEC_FLAG_DEFER_PERSISTENT, slim_false);
						TContentSpec_MakePersistent(cur);
					}
					next_pix = TContentSpecList_NextItem(&in_class->fContentSpecList, next_pix);
					if (next_pix == slim_pix_nil) {
						in_class->fDeferPersistent = slim_false;
						break;
					}
					if (in_class->fPersistentMaxStayTime >= 0 && slimGetTickCountPeer() - tick > in_class->fPersistentMaxStayTime) {
						min_sleep = 0;
						break;
					}
				}
			} else {
				in_class->fDeferPersistent = slim_false;
			}
		}
		Content_ChannelSyncPersistentInfo(in_class);
	} else {
		if (in_class->fContentSpecList.fHighPriorityItems > 0) {
			SLIM_LOG_FUNCENTER(Content, ProgressActiveContentSpec, in_class, ("slim_true"));
			min_sleep = Content_ProgressActiveContentSpec(in_class, slim_true, out_count);
			SLIM_LOG_FUNCEXIT(("ret=%d count=%d", min_sleep, *out_count));
		}
		SLIM_LOG_FUNCENTER(Content, ProgressActiveContentSpec, in_class, ("slim_false"));
		sleep = Content_ProgressActiveContentSpec(in_class, slim_false, out_count);
		SLIM_LOG_FUNCEXIT(("ret=%d count=%d", sleep, *out_count));
		min_sleep = SLIM_MIN(min_sleep, sleep);
	}
	return min_sleep;
}


TContentSpec
Content_FindContentSpec(TContentClass *in_class, TContentRequest *in_req, slim_bool *out_can_share, slim_int *out_cachemode)
{
	slim_int cache_mode;
	TContentSpec existing_spec;
	TContentSpecKey key;

	cache_mode = TContentRequest_CacheMode(in_req);
	if (out_cachemode)
		*out_cachemode = cache_mode;

	/* obtain hash value */
	key.fURL = TContentRequest_URL(in_req);
	key.fMethod = TContentRequest_Method(in_req);
	key.fPostData = TContentRequest_PostData(in_req);
	existing_spec = TContentSpecList_Find(&in_class->fContentSpecList, &key);

	if (!existing_spec)
		return slim_nil;

	if (out_can_share) {
		if (cache_mode == SLIM_CONTENT_CACHE_NOCACHE
			|| cache_mode == SLIM_CONTENT_CACHE_NETONLY
			|| (TContentSpec_Flag(existing_spec) & (SLIM_CONTENT_BY_DOCWRITE))
			|| TContentRequest_IsShareInhibited(in_req)
			|| TContentRequest_Method(in_req) != SLIM_CONTENT_METHOD_GET
			|| TContentSpec_IsDone(existing_spec)
			|| TContentSpec_CoreConsumedLength(existing_spec) > 0)
			*out_can_share = slim_false;
		else
			*out_can_share = slim_true;
	}

	return existing_spec;

}

slim_int
Content_PrepareContentSpecWithChannel(TContentClass *in_class, TContentRequest *in_req, TContentSpec *out_spec)
{
	slim_int err, cont_spc_list_flag;
	TContentSpec spec;

	SLIM_ASSERT(out_spec != slim_nil);

	*out_spec = slim_nil;
	
	spec = Content_NewContentSpec(in_class, in_req);
	if (spec == slim_nil)
		return SLIM_E_NOMEM;

	TContentSpec_SetChannelState(spec, SLIM_CONTENTSTATE_OPEN);

	err = TContentSpec_AllocChannel(spec, in_req->fSchemeID);
	if (err == SLIM_E_OK) {
		cont_spc_list_flag = TContentRequest_IsShareInhibited(in_req) ? SLIM_CONTSPCLIST_FLAG_INHIBIT_SHARE : SLIM_FLAG_NONE;
		if(!TContentSpecList_Append(&in_class->fContentSpecList, spec, cont_spc_list_flag))
			err = SLIM_E_NOMEM;
	}

	if (err == SLIM_E_OK)
		*out_spec = spec;
	else
		TContentSpec_Disuse(spec);

	return err;
}

slim_int
Content_DefaultPrepareContentSpec(TContentClass *in_class, TContentRequest *in_req, TContentSpec *out_spec)
{
	slim_int err, cachemode;
	TContentSpec existing_spec;
	slim_bool can_share;

	SLIM_ASSERT(out_spec != slim_nil);

	existing_spec = Content_FindContentSpec(in_class, in_req, &can_share, &cachemode);

	if (existing_spec && can_share) {
		TContentSpec_Use(existing_spec);
		*out_spec = existing_spec;
		return SLIM_E_OK;
	}

	TContentRequest_SetCacheMode(in_req, cachemode);

	/* retrieve data by channel */
	err = Content_PrepareContentSpecWithChannel(in_class, in_req, out_spec);
	return err;
}

slim_int
Content_Open(TContentClass *in_class, TContentRequest *in_req, TContent *out_cont)  
{
	TContentSpec spec;
	slim_int err, cache_mode;
	TContent ref_cont, cont;
	TMultiContent mul_cont;

	ref_cont = TContentRequest_RefererContent(in_req);

	/* cache mode maintenance */
	cache_mode = TContentRequest_CacheMode(in_req);
	if (cache_mode == SLIM_CONTENT_CACHE_INHERIT) {
		/* for safety */
		SLIM_ASSERT(slim_false);
		if (ref_cont != slim_nil)
			cache_mode = TContent_CacheMode(ref_cont);
		else
			cache_mode = SLIM_CONTENT_CACHE_USEDEFAULT;
	}
	if ((cache_mode == SLIM_CONTENT_CACHE_USEDEFAULT) ||
		(in_class->fDefaultCacheMode == SLIM_CONTENT_CACHE_CACHEONLY /* strongest */))
		cache_mode = in_class->fDefaultCacheMode;
	TContentRequest_SetCacheMode(in_req, cache_mode);

	/* try to find from MultiContent */
	if (ref_cont != slim_nil) {
		mul_cont = TContent_MultiContent(ref_cont);
	} else {
		mul_cont = slim_nil;
	}
	if (mul_cont != slim_nil &&
		(TContentRequest_By(in_req) & SLIM_CONTENT_BY_RELOAD) == SLIM_CONTENT_BY_RELOAD &&
		(TContentRequest_By(in_req) & SLIM_CONTENT_BY_INCLUSION) != SLIM_CONTENT_BY_INCLUSION) {
		TMultiContentInfo multi_info;
		if (TMultiContent_GetInfo(mul_cont, &multi_info) == SLIM_E_OK && multi_info.fURL != slim_nil) {
			/* Force to retrieve a content by using the content channel. */
			TURLString multi_url;
			multi_url = URLString_NewUS(multi_info.fURL);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
			if (multi_url == slim_nil) {
				return SLIM_E_NOMEM;
			}
#endif
			if (in_req->fURL != slim_nil) {
				TURLString_Delete(in_req->fURL);
			}
			in_req->fURL = multi_url;
			mul_cont = slim_nil;
		}
	}
	if (mul_cont != slim_nil) {
		err = TMultiContent_OpenContent(mul_cont, in_req, out_cont);
		if (err != SLIM_E_NOTFOUND) {
			return err;
		}
	}

	SLIM_FROM_PUSH(SLIM_CONTENT_FROM_TCONTENT);
	cont = Content_New(in_class, in_req);
	SLIM_FROM_POP();
	if (cont == slim_nil)
		return SLIM_E_NOMEM;

	if (in_class->fContentSpecFactory)
		err = TContentSpecFactory_Prepare(in_class->fContentSpecFactory, in_req, &spec);
	else
		err = Content_DefaultPrepareContentSpec(in_class, in_req, &spec);

	if (err != SLIM_E_OK) {
		TContent_Close(cont);
		return err;
	}

	TContent_SetContentSpec(cont, spec);
	*out_cont = cont;
	return SLIM_E_OK;
}

void
Content_NotifyStartReload(TContentClass *in_class)
{
	/* clear SLIM_CONTENT_RELOADING flags of the contents in the hash which are already done */
}

void
Content_RegisterSizeLimit(TContentClass *in_class, slim_int in_mimetype, slim_int in_limit)
{
	TSpecList *list;
	slim_pix pix;
	TContentSizeLimit *limit, new_limit;
	slim_bool found;

	list = &in_class->fSizeLimit;
	found = slim_false;
	pix = TSpecList_First(list);
	while (pix) {
		limit = TSpecList_LocateItem(list, pix);
		if (limit->fMIMEType == in_mimetype) {
			limit->fLimit = in_limit;
			found = slim_true;
		}
		TSpecList_UnlocateItem(list, pix);
		pix = TSpecList_Next(list, pix);
	}
	if (!found) {
		new_limit.fMIMEType = in_mimetype;
		new_limit.fLimit = in_limit;
		TSpecList_Append(list, &new_limit);
	}
}

/*
 * Content
 */

static void
iTContent_Init(iTContent *self)
{
	self->fContentSpec = slim_nil;
	self->fRequestFlag = SLIM_FLAG_NONE;
	self->fReferer = slim_nil;
	self->fFragment = slim_nil;
	self->fURLCharSet = SLIM_CHARSET_US_ASCII;
	self->fFragmentCharSet = SLIM_CHARSET_US_ASCII;
	self->fRequestedMIMEType = SLIM_MIME_UNKNOWN;
	self->fForcedCharSet = SLIM_CHARSET_UNCERTAIN;
	self->fInstanceFlag = SLIM_FLAG_NONE;
	self->fMultiContent = slim_nil;
	self->fSafeDataLen = -1;
	self->fSafeDataDone = slim_false;
	self->fMediaObject = slim_nil;
	self->fUsageContext = slim_nil;
}

void
TContent_SetCacheMode(TContent self, slim_int in_cache_mode)
{
	iTContent *iself;

	iself = TContent_Locate(self);
	iself->fRequestFlag &= ~SLIM_CONTENT_CACHEMASK;
	iself->fRequestFlag |= (in_cache_mode & SLIM_CONTENT_CACHEMASK);
	TContent_Unlocate(self);
}

void
TContent_SetContentSpec(TContent self, TContentSpec in_spec)
{
	iTContent *iself;
	iself = TContent_Lock(self);
	if(iself->fContentSpec){
		TContentSpec_DisuseX(iself->fContentSpec, (iself->fInstanceFlag & SLIM_CONTENTINSTANCE_FLAG_ABORTED));
		iself->fInstanceFlag &= ~SLIM_CONTENTINSTANCE_FLAG_ABORTED;
	}
	iself->fContentSpec = in_spec;
	TContent_Unlock(self);
}

slim_bool
TContent_SetReferer(TContent self, TURLString in_referer)
{
	iTContent *iself;
	slim_bool ok = slim_true;

	iself = TContent_Lock(self);
	if (iself->fReferer)
		TURLString_Delete(iself->fReferer);
	if (in_referer) {
		iself->fReferer = URLString_NewUS(in_referer);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
		ok = (iself->fReferer != slim_nil);
#endif
	} else {
		iself->fReferer = slim_nil;
	}
	TContent_Unlock(self);
	return ok;
}

TURLString
TContent_Referer(TContent self)
{
	TContentClass *classe;

	classe = TContent_Class(self);
	return (*classe->fRestrictRefererProc)(classe,
		TContent_URL(self), TContent_RefererX(self), TContent_By(self));
}

void
TContent_SetMultiContent(TContent self, TMultiContent in_multicont)
{
	iTContent *iself;

	iself = TContent_Lock(self);
	if(iself->fMultiContent)
		TMultiContent_Close(iself->fMultiContent);
	iself->fMultiContent = in_multicont;
	TContent_Unlock(self);
}

slim_bool
TContent_CheckMultiContentClassID(TContent self, slim_int in_id)
{
	TMultiContent mulcont;

	mulcont = TContent_MultiContent(self);
	if(!mulcont)
		return slim_false;
	return (TMultiContent_ClassID(mulcont) == in_id);
}

TContent
TContent_Duplicate(TContent self)
{
	TContent cont;
	iTContent *icont, *iself;
	slim_bool ok;
	
	SLIM_FROM_PUSH(SLIM_CONTENT_FROM_TCONTENT);
	cont = Content_New(TContent_Class(self), slim_nil);
	SLIM_FROM_POP();
	ok = slim_true;
	if (!cont)
		return slim_nil;

	iself = TContent_Lock(self);
	icont = TContent_Lock(cont);
	icont->fRequestFlag = iself->fRequestFlag;
	icont->fInstanceFlag = iself->fInstanceFlag;
	icont->fRequestedMIMEType = iself->fRequestedMIMEType;
	icont->fForcedCharSet = iself->fForcedCharSet;
	if(iself->fMultiContent)
		icont->fMultiContent = TMultiContent_Copy(iself->fMultiContent);
	if(iself->fContentSpec){
		TContentSpec_Use(iself->fContentSpec);
		icont->fContentSpec = iself->fContentSpec;
	}
	if (icont->fInstanceFlag & SLIM_CONTENTINSTANCE_FLAG_ABORTED) {
		TContentSpec_AbortOne(icont->fContentSpec);
	}
	if(ok && iself->fReferer){
		icont->fReferer = URLString_NewUS(iself->fReferer);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
		ok = (icont->fReferer != slim_nil);
#endif
	}
	if(ok && iself->fFragment){
		icont->fFragment = String_NewTS(iself->fFragment);
		ok = (icont->fFragment != slim_nil);
	}
	icont->fURLCharSet = iself->fURLCharSet;
	icont->fFragmentCharSet = iself->fFragmentCharSet;
	TContent_Unlock(cont);
	TContent_Unlock(self);
	if(!ok){
		TContent_Close(cont);
		cont = slim_nil;
	}
	return cont;
}

void
TContent_Close(TContent self)
{
	iTContent *iself;

	iself = TContent_Lock(self);

	if(iself->fContentSpec)
		TContentSpec_DisuseX(iself->fContentSpec, (TContent_InstanceFlag(self) & SLIM_CONTENTINSTANCE_FLAG_ABORTED));	/* decrement reference count */
	if(iself->fReferer)
		TURLString_Delete(iself->fReferer);
	if (iself->fFragment)
		TString_Delete(iself->fFragment);

	if(iself->fUsageContext)
		TDRMUsageContext_Delete(iself->fUsageContext);
	if(iself->fMediaObject)
		TDRMMediaObject_Delete(iself->fMediaObject);
	if(iself->fMultiContent)
		TMultiContent_Close(iself->fMultiContent);
	TContent_Unlock(self);
	TContent_Delete0(self);
}

TString
TContent_TextContentX(TContent self, TI18NConverter *in_i18n_conv, TContentDeterminer *in_determiner, slim_int *out_len, slim_bool in_convert)
{
	TString s;
	slim_int charset, err;
	slim_bool ok;
	slim_split_ss ss;
	TStringFormatCookie format;
	slim_int s_len, cont_len;

	SLIM_ASSERT(TContent_CheckDone(self));
	SLIM_ASSERT(TContent_Content(self) != slim_nil);
	SLIM_ASSERT(MIMEInfo_IDIsText(TContent_MIMEInfoClass(self), TContent_ContentType(self)));

	s = String_NewSS(slim_nil, 0);
	if (!s) {
		return slim_nil;
	}
	if (!TContent_CheckDone(self) ||
		!TContent_Content(self)) {
		if (out_len) {
			*out_len = TContent_ContentLength(self);
		}
		return s;
	}

	cont_len = TContent_ContentLength(self);
	if (cont_len == 0) {
		if (out_len) {
			*out_len = 0;
		}		
		return s;
	}

	charset = TI18NConverter_DeterminedCharSet(in_i18n_conv);
	if(charset < 0){
		err = TContentDeterminer_Progress(in_determiner);
		if(err == SLIM_POLL_DONE){
			TContentDeterminer_InitI18NConverter(in_determiner, in_i18n_conv);
			charset = TI18NConverter_DeterminedCharSet(in_i18n_conv);
		}
	}
	TString_ContinueFormat(s, &format, 0);
	SLIM_SPLIT_SS_SET(ss, slim_vhandle_lock(TContent_Content(self)), cont_len);
	if (charset < 0) {
		ok = TString_FormatSS(s, &format, ss.s, ss.len);
	} else if (in_convert) {
		ok = TString_FormatSS(s, &format, ss.s, ss.len);
	} else {
		ok = TString_FormatConvertedSS(s, &format, ss.s, ss.len, TI18NConverter_ConvertedCharSet(in_i18n_conv), charset, slim_nil);
	}
	slim_vhandle_unlock(TContent_Content(self));
	s_len = TString_EndFormat(s, &format);

	if(!ok){
		TString_Delete(s);
		return slim_nil;
	}
	if (out_len) {
		*out_len = s_len;
	}
	return s;
}

TURLString
TContent_MakeURLWithFragment(TContent self)
{
	TURLString url;
	slim_int len;
	TString tmpstr, fragment;
	TStringFormatCookie format;
	slim_bool ok;

	url = TContent_URL(self);
	fragment = TContent_Fragment(self);

	if (!TContent_Fragment(self)){
		url = URLString_NewUS(url);
	}else{
		len = TURLString_Length(url) + TString_Length(fragment);
		tmpstr = String_NewSS(slim_nil, len);
		if (!tmpstr)
			return slim_nil;

		TString_ContinueFormat(tmpstr, &format, 0);
		ok = TString_FormatFS(tmpstr, &format, url);
		if (ok)
			ok = TString_FormatTS(tmpstr, &format, fragment);
		TString_EndFormat(tmpstr, &format);
		if (ok)
			url = URLString_NewTS(tmpstr);
		else
			url = slim_nil;
		TString_Delete(tmpstr);
	}
	return url;
}

slim_int
TContent_MakeURLReadableString(TContent self, slim_int in_charset, slim_int in_mode, TURLString in_url, TString *out_str)
{
	iTContent *iself;
	TURLSchemeInfoClass *scheme_class;
	TURLString url;
	TString encoded_fragment;
	slim_char *s;
	slim_int frag_chset, url_chset, len, err;

	*out_str = slim_nil;

	iself = TContent_Locate(self);
	scheme_class = TContentSpec_Class(iself->fContentSpec)->fURLSchemeInfoClass;
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
	if (in_url != slim_nil) {
		url = in_url;
	} else {
		url = TContentSpec_URL(iself->fContentSpec);
	}
#else
	url = TContentSpec_URL(iself->fContentSpec);
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
	url_chset = iself->fURLCharSet;
	encoded_fragment = iself->fFragment;
	frag_chset = iself->fFragmentCharSet;
	TContent_Unlocate(self);

	SLIM_ASSERT(frag_chset >= 0);
	SLIM_ASSERT(CharSetInfo_GetLangSet(frag_chset) != SLIM_I18N_LANGSET_UNIVERSAL ||
		    frag_chset == SLIM_CHARSET_UTF_8);

	if (encoded_fragment == slim_nil) {
		s = slim_nil;
		len = 0;
	} else {
		s = TString_Lock(encoded_fragment);
		len = slim_strlen(s);
	}
	err = URLSchemeInfo_ConvertURLReadableX(scheme_class, url, url_chset,
		s, len, frag_chset, in_charset, in_mode, out_str);
	if (encoded_fragment != slim_nil) {
		TString_Unlock(encoded_fragment);
	}
	return err;
}

slim_bool
TContent_SetFragmentTS(TContent self, TString in_url, slim_int in_charset)
{
	slim_char *s;
	slim_int len;
	slim_bool ok;

	SLIM_ASSERT(!in_url || in_charset >= 0);

	if(in_url){
		s = TString_Lock(in_url);
		len = slim_strlen(s);
	}else{
		s = slim_nil;
		len = 0;
	}
		
	ok = TContent_SetFragmentSS(self, s, len, in_charset);
	if(in_url)
		TString_Unlock(in_url);
	return ok;
}

slim_bool
TContent_SetFragmentSS(TContent self, slim_char *in_s, slim_int in_len, slim_int in_charset)
{
	iTContent *iself;
	TString frag;

	/* UCS-{2,4} and UTF-16 is not allowed */
	SLIM_ASSERT(CharSetInfo_GetLangSet(in_charset) != SLIM_I18N_LANGSET_UNIVERSAL ||
		    in_charset == SLIM_CHARSET_UTF_8);
	SLIM_ASSERT(in_charset >= 0);

	frag = slim_nil;
	if(in_len > 0){
		slim_char *buf;
		slim_int len;

		frag = String_NewSS(slim_nil, in_len * 3 + 1);
		if(!frag)
			return slim_false;
		buf = TString_Locate(frag);
		len = slim_url_format_escape_ss(buf, in_s, in_len, in_charset);
		TString_Unlocate(frag);
		SLIM_ASSERT(len <= (in_len * 3));
		slim_vhandle_realloc((slim_vhandle)frag, len + 1); /* Ugh!: highly depend on implementation of TString */
	}

	iself = TContent_Lock(self);
	if(iself->fFragment)
		TString_Delete(iself->fFragment);
	iself->fFragment = frag;
	iself->fFragmentCharSet = in_charset;
	TContent_Unlock(self);
	return slim_true;
}

TString
TContent_Fragment(TContent self)
{
	TString frag;
	iTContent *iself;

	iself = TContent_Locate(self);
	frag = iself->fFragment;
	TContent_Unlocate(self);
	return frag;
}

/* NOTE: caller MUST check TContent_Fragment. 
 * returned value MUST be deleted by caller.
 */
TString
TContent_MakeUnescapedFragment(TContent self)
{
	TString frag, unesc_frag;
	iTContent *iself;
	slim_char *buf;
	slim_int len;

	iself = TContent_Locate(self);
	frag = iself->fFragment;
	TContent_Unlocate(self);
	if (!frag) {
		return slim_nil;
	}
	SLIM_ASSERT(frag != slim_nil);

	len = TString_Length(frag);
	unesc_frag = String_NewSS(slim_nil, len + 1);
	if(!unesc_frag)
		return slim_nil;
	buf = TString_Locate(unesc_frag);
	len = slim_url_format_unescape_ss(buf, TString_Locate(frag), len);
	TString_Unlocate(frag);
	TString_Unlocate(unesc_frag);
	SLIM_ASSERT(len <= (TString_Length(frag) + 1));
	slim_vhandle_realloc((slim_vhandle)unesc_frag, len + 1); /* Ugh!: highly depended */
	return unesc_frag;
}

slim_int
TContent_FragmentCharSet(TContent self)
{
	slim_int charset;
	iTContent *iself;

	iself = TContent_Locate(self);
	charset = iself->fFragmentCharSet;
	TContent_Unlocate(self);
	return charset;
}

slim_int
TContent_URLCharSet(TContent self)
{
	slim_int charset;
	iTContent *iself;

	iself = TContent_Locate(self);
	charset = iself->fURLCharSet;
	TContent_Unlocate(self);
	return charset;
}

void
TContent_SetClearInstanceFlag(TContent self, slim_int in_flag, slim_bool in_clear)
{
	iTContent *iself;

	iself = TContent_Locate(self);
	if(in_clear){
		iself->fInstanceFlag &= ~in_flag;
	}else{
		iself->fInstanceFlag |= in_flag;
	}
	TContent_Unlocate(self);
}

slim_int
Content_OpenDocumentWrite(TContentClass *in_class, TURLString in_pretended_url, slim_int in_content_type,
		slim_int in_charset, slim_int in_flag, TContent *out_content)
{
	TContent cont;
	iTContent *icont;
	TContentSpec spec;
	TURLString url;

	SLIM_FROM_PUSH(SLIM_CONTENT_FROM_TCONTENT);
	cont = Content_New(in_class, slim_nil);
	SLIM_FROM_POP();
	if (cont == slim_nil)
		return SLIM_E_NOMEM;
	SLIM_FROM_PUSH(SLIM_CONTENT_FROM_TCONTENTSPEC);
	spec = Content_NewContentSpec(in_class, slim_nil);
	SLIM_FROM_POP();
	if (spec == slim_nil){
		TContent_Close(cont);
		return SLIM_E_NOMEM;
	}

	SLIM_FROM_PUSH(SLIM_CONTENT_FROM_TCONTENTSPEC);
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
	SLIM_ASSERT(in_pretended_url != slim_nil);
#endif
	url = URLString_NewUS(in_pretended_url);
	SLIM_FROM_POP();
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
	if (url == slim_nil) {
		TContentSpec_Disuse(spec);
		TContent_Close(cont);
		return SLIM_E_NOMEM;
	}
#endif

	icont = TContent_Locate(cont);
	icont->fForcedCharSet = in_charset;
	icont->fContentSpec = spec;
	icont->fRequestFlag = ((in_flag & ~SLIM_CONTENT_CACHEMASK) | SLIM_CONTENT_CACHE_NOCACHE);
	TContent_Unlocate(cont);

	TContentSpec_SetFlag(spec, in_flag, slim_true);
	TContentSpec_SetCacheMode(spec, SLIM_CONTENT_CACHE_NOCACHE);
	TContentSpec_SetChannelState(spec, SLIM_CONTENTSTATE_READINGCACHE);	/* Ugh!: suitable state? */
	TContentSpec_SetURL(spec, url);
	TContentSpec_SetContentType(spec, in_content_type);

	TContentSpec_WriteOpen(spec, -1);

	*out_content = cont;
	return SLIM_E_OK;
}

slim_bool
TContent_DocumentWrite(TContent self, void *in_data, slim_int in_len)
{
	iTContent *icont;
	TContentSpec spec;
	slim_int size;
	slim_bool ok;
	slim_byte *p;

	ok = slim_true;
	icont = TContent_Lock(self);
	spec = icont->fContentSpec;

	if (!TContentSpec_IsTypeAvail(spec) && TContentSpec_ContentType(spec) >= 0)
		TContentSpec_SetFlag(spec, SLIM_CONTENT_TYPEAVAIL, slim_true);

	if (!TContentSpec_IsWriteOpen(spec))
		TContentSpec_WriteOpen(spec, -1);

	p = TContentSpec_WriteStart(spec, in_len, &size);
	if (p){
		slim_memcpy(p, in_data, in_len);
		TContentSpec_WriteEnd(spec, in_len);
	}else{
		ok = slim_false;
		TContentSpec_WriteEnd(spec, 0);
		TContentSpec_SetErrorCode(icont->fContentSpec, SLIM_E_NOMEM);
	}

	TContent_Unlock(self);
	return ok;
}

void
TContent_CloseDocumentWrite(TContent self)
{
	iTContent *icont;

	icont = TContent_Lock(self);
	TContentSpec_WriteClose(icont->fContentSpec);
	TContentSpec_SetFlag(icont->fContentSpec, SLIM_CONTENT_DONE, slim_true);
	TContent_Unlock(self);
}

slim_int
TContent_Progress(TContent self, slim_int *out_sleep)
{
	slim_int err;
	iTContent *iself;
	iself = TContent_Lock(self);
	if (TContentSpec_IsDone(iself->fContentSpec)) {
		*out_sleep = SLIM_INT_MAX;
		err = SLIM_POLL_DONE;
	} else {
		SLIM_LOG_FUNCENTER(TContentSpec, Progress, iself->fContentSpec, (""));
		err = TContentSpec_Progress(iself->fContentSpec, out_sleep);
		SLIM_LOG_FUNCEXIT(("ret=%d sleep=%d", err, *out_sleep));
	}
	TContent_Unlock(self);
	return err;
}

slim_int
TContent_DRMMediaContentType(TContent self)
{
	iTContent *iself;
	slim_int media_mime;
	
	if(!TContent_IsDRM(self))
		return SLIM_MIME_UNKNOWN;

	iself = TContent_Locate(self);
	if(iself->fMediaObject){
		media_mime = TDRMMediaObject_ContentType(iself->fMediaObject);
	}else{
		media_mime = SLIM_MIME_UNKNOWN;
	}
	TContent_Unlocate(self);
	return media_mime;
}

void
TContent_SetContentTypeX(TContent self, slim_int in_mime, slim_bool in_is_requested)
{
	iTContent *iself;

	iself = TContent_Locate(self);
	if (in_is_requested) {
		iself->fRequestedMIMEType = in_mime;
	} else {
		TContentSpec_SetContentType(iself->fContentSpec, in_mime);
		TContentSpec_SetFlag(iself->fContentSpec, SLIM_CONTENT_TYPEAVAIL, slim_true);
	}
	TContent_Unlocate(self);
}


/* DRM related extention */

slim_bool
TContent_IsDRM(TContent self)
{
	slim_int orig_mime;
	TContentClass *myclass;

	orig_mime = TContent_OriginalContentType(self);
	myclass = TContent_Class(self);
	return MIMEInfo_IDIsDRM(myclass->fMIMEInfoClass, orig_mime);
}

#ifndef SLIM_CONFIG_INLINE_TContent_HasDRMMediaContent
slim_bool
TContent_HasDRMMediaContent(TContent self)
{
	iTContent *iself;
	slim_bool has;
	iself = TContent_Locate(self);
	has = (iself->fMediaObject != slim_nil);
	TContent_Unlocate(self);
	return has;
}
#endif /* end SLIM_CONFIG_INLINE_TContent_HasDRMMediaContent */

enum {
	SLIM_DRMCONT_GET_CONTLEN,
	SLIM_DRMCONT_GET_CURLEN,
	SLIM_DRMCONT_GET_CONTENT
};

#if !defined STB_PATCHES_144 || defined BROWSERLIB_CONFIG_USE_DRM
static slim_opaque TDRMContent_GetX(TContent self, slim_int in_type);


static slim_opaque
TDRMContent_GetX(TContent self, slim_int in_type)
{
	slim_int cont_len, cur_len;
	slim_vhandle cont;
	iTContent *iself;

	iself = TContent_Locate(self);
	if(iself->fMediaObject){
		cont_len = TDRMMediaObject_ContentLength(iself->fMediaObject);
		cur_len = TDRMMediaObject_CurrentLength(iself->fMediaObject);
		cont = TDRMMediaObject_Content(iself->fMediaObject);
	}else{
		cont_len = 0;
		cur_len = 0;
		cont = slim_nil;
	}
	TContent_Unlocate(self);

	switch(in_type){
	case SLIM_DRMCONT_GET_CONTLEN:
		return (slim_opaque)cont_len;
	case SLIM_DRMCONT_GET_CURLEN:
		return (slim_opaque)cur_len;
	case SLIM_DRMCONT_GET_CONTENT:
		return (slim_opaque)cont;
	default:
		return (slim_opaque)-1;
	}
}
#endif /* !defined STB_PATCHES_144 || defined BROWSERLIB_CONFIG_USE_DRM */

slim_int
TContent_GetDRMMediaObject(TContent self, TDRMUsageContext *in_context, TDRMMediaObject *out_object)
{
	slim_int err;
	slim_bool same_usage;
	iTContent *iself;
	TContentClass *myclass;
	TDRMUsageContext *cur_ctx;
	TDRMMediaObject medobj, *cur_obj;

	if(!TContent_IsDRM(self))
		return SLIM_E_INVAL;

	iself = TContent_Locate(self);
	cur_ctx = iself->fUsageContext;
	cur_obj = iself->fMediaObject;
	TContent_Unlocate(self);

	same_usage = (cur_ctx != slim_nil && TDRMUsageContext_IsEqual(cur_ctx, in_context));
	if(same_usage && cur_obj){
		if(out_object)
			TDRMMediaObject_Copy(out_object, cur_obj);
		return SLIM_E_OK;
	}

	myclass = TContent_Class(self);
	TDRMMediaObject_Initialize(&medobj);
	if(!myclass->fDRMManager){
		err = SLIM_DRMMAN_E_DENIED;
	}else{
		if(!TContent_CheckDone(self))
			return SLIM_E_WOULDBLOCK;
		err = TDRMManager_GetMediaObject(myclass->fDRMManager, self, in_context, &medobj);
	}
	if(err != SLIM_E_OK){
		TDRMMediaObject_Finalize(&medobj);
		if(cur_obj)
			TDRMMediaObject_Delete(cur_obj);
		if(cur_ctx)
			TDRMUsageContext_Delete(cur_ctx);
		iself = TContent_Lock(self);
		iself->fUsageContext = slim_nil;
		iself->fMediaObject = slim_nil;
		if(err == SLIM_DRMMAN_E_DENIED) {
			iself->fMediaObject = DRMMediaObject_New(); /* empty data */
			if (iself->fMediaObject == slim_nil) {
				err = SLIM_E_NOMEM;
			}
		}
		TContent_Unlock(self);
		return err;
	}

	if(!same_usage){
		if(cur_ctx){
			TDRMUsageContext_Finalize(cur_ctx);
		}else{
			iself = TContent_Lock(self);
			iself->fUsageContext = DRMUsageContext_New();
			cur_ctx = iself->fUsageContext;
			TContent_Unlock(self);
			if(!cur_ctx){
				TDRMMediaObject_Finalize(&medobj);
				return SLIM_E_NOMEM;
			}
		}
		TDRMUsageContext_Copy(cur_ctx, in_context);
	}

	if(cur_obj){
		TDRMMediaObject_Finalize(cur_obj);
	}else{
		iself = TContent_Lock(self);
		iself->fMediaObject = DRMMediaObject_New();
		cur_obj = iself->fMediaObject;
		TContent_Unlock(self);
		if(!cur_obj){
			TDRMMediaObject_Finalize(&medobj);
			return SLIM_E_NOMEM;
		}
	}
	TDRMMediaObject_Copy(cur_obj, &medobj);
	if(out_object)
		TDRMMediaObject_Copy(out_object, &medobj);

	return SLIM_E_OK;
}

slim_bool
TContent_IsForwardLocked(TContent self)
{
	TContentClass *myclass;

	if(!TContent_IsDRM(self))
		return slim_false;
	myclass = TContent_Class(self);
	if(!myclass->fDRMManager)
		return slim_true; /* safeguard */
	return TDRMManager_IsForwardLocked(myclass->fDRMManager, self);
}

slim_int 
TContent_OriginalLength(TContent self)
{
#if !defined STB_PATCHES_144 || defined BROWSERLIB_CONFIG_USE_DRM
	if(!TContent_HasDRMMediaContent(self))
#endif
		return TContent_OriginalOriginalLength(self);
#if !defined STB_PATCHES_144 || defined BROWSERLIB_CONFIG_USE_DRM
	return (slim_int)TDRMContent_GetX(self, SLIM_DRMCONT_GET_CONTLEN);
#endif
}

slim_bool
TContent_IsKeepingReloaded(TContent self)
{
	iTContent *iself;
	TContentSpec spec;

	if (!(TContent_By(self) & SLIM_CONTENT_BY_RELOAD))
		return slim_false;
	iself = TContent_Locate(self);
	spec = iself->fContentSpec;
	TContent_Unlocate(self);

	return (!TContentSpec_IsRedirected(spec));
}


/* API */

SLIM_API slim_int
(TContent_By)(TContent self)
{
	return (TContent_RequestFlag(self) & SLIM_CONTENT_BYMASK);
}

SLIM_API void
(TContent_DoNotCache)(TContent self)
{
	TContentSpec_DoNotCache(TContent_ContentSpec(self));
}

SLIM_API slim_int
(TContent_ErrorCode)(TContent self)
{
	return TContentSpec_ErrorCode(TContent_ContentSpec(self));
}

SLIM_API slim_int
(TContent_HeaderCharSet)(TContent self)
{
	return TContentSpec_HeaderCharSet(TContent_ContentSpec(self));
}

SLIM_API TString
(TContent_HTTPHeader)(TContent self)
{
	return TContentSpec_HTTPHeader(TContent_ContentSpec(self));
}

SLIM_API slim_bool
(TContent_IsAbort)(TContent self)
{
	return TContentSpec_IsAborted(TContent_ContentSpec(self));
}

SLIM_API slim_bool
(TContent_IsError)(TContent self)
{
	return TContentSpec_IsError(TContent_ContentSpec(self));
}

SLIM_API slim_bool
(TContent_IsComplete)(TContent self)
{
	return TContentSpec_IsComplete(TContent_ContentSpec(self));
}

SLIM_API slim_bool
(TContent_IsHTTPS)(TContent self)
{
	return TContentSpec_IsHTTPS(TContent_ContentSpec(self));
}

SLIM_API slim_bool
TContent_IsSecure(TContent self)
{
	return TContent_CertList(self) != slim_nil;
}

SLIM_API TCertList
TContent_CertList(TContent self)
{
	slim_int result;
	iTContent *icontent;
	TURLString url;
	TCertList cert_list;
	TMultiContent multi_content;
	TMultiContentInfo info;
	TURLSchemeInfoClass *scheme_class;

	icontent = TContent_Locate(self);
	scheme_class = TContentSpec_Class(icontent->fContentSpec)->fURLSchemeInfoClass;
	url = TContentSpec_URL(icontent->fContentSpec);
	cert_list = TContentSpec_CertList(icontent->fContentSpec);
	multi_content = icontent->fMultiContent;
	TContent_Unlocate(self);

	if (cert_list != slim_nil) {
		return cert_list;
	}

	if (multi_content == slim_nil || url == slim_nil || !TURLString_IsHTTPS(url)) {
		return slim_nil;
	}

	result = TMultiContent_GetInfo(multi_content, &info);
	if (result != SLIM_E_OK) {
		return slim_nil;
	}

	if (info.fCertList != slim_nil && info.fURL != slim_nil &&
		URLSchemeInfo_CompareURL(scheme_class, url, info.fURL,
			SLIM_URLSS_CMP_SCHEME|SLIM_URLSS_CMP_HOST|SLIM_URLSS_CMP_PORT)) {
		return info.fCertList;
	}

	return slim_nil;
}

SLIM_API slim_int
(TContent_MakeDispositionFileName)(TContent self, TString *out_fname)
{
	return TContentSpec_MakeDispositionFileName(TContent_ContentSpec(self), out_fname);
}

SLIM_API slim_int
(TContent_MakeFileName)(TContent self, TString *out_fname)
{
	return TContentSpec_MakeFileName(TContent_ContentSpec(self), out_fname);
}

SLIM_API slim_int
(TContent_StatusCode)(TContent self)
{
	return TContentSpec_StatusCode(TContent_ContentSpec(self));
}

SLIM_API void
(TContent_Time)(TContent self, slim_time *out_time)
{
	TContentSpec_Time(TContent_ContentSpec(self), out_time);
}

SLIM_API TURLString
(TContent_URL)(TContent self)
{
	return TContentSpec_URL(TContent_ContentSpec(self));
}

SLIM_API slim_bool
TContent_CheckDone(TContent self)
{
	slim_bool is_done;
	iTContent *iself;
	iself = TContent_Locate(self);
	if(iself->fSafeDataLen >= 0){
		is_done = iself->fSafeDataDone;
	}else{
		is_done = TContentSpec_IsDone(iself->fContentSpec);
	}
	TContent_Unlocate(self);
	return is_done;
}

SLIM_API void
TContent_Abort(TContent self)
{
	iTContent *iself;
	if(TContent_CheckDone(self))
		return;
	if(TContent_InstanceFlag(self) & SLIM_CONTENTINSTANCE_FLAG_ABORTED)
		return;
	TContentSpec_AbortOne(TContent_ContentSpec(self));
	iself = TContent_Lock(self);
	if (iself->fMultiContent != slim_nil) {
		TMultiContent_Abort(iself->fMultiContent);
	}
	iself->fInstanceFlag |= SLIM_CONTENTINSTANCE_FLAG_ABORTED;
	TContent_Unlock(self);
}

SLIM_API slim_int
TContent_ContentType(TContent self)
{
	slim_int type;
	type = TContent_RequestedMIMEType(self);
	if(type >= 0)
		return type;
#if !defined STB_PATCHES_144 || defined BROWSERLIB_CONFIG_USE_DRM
	type = TContent_DRMMediaContentType(self);
	if(type >= 0)
		return type;
#endif
	return TContent_OriginalContentType(self);
}


SLIM_API slim_int 
TContent_ContentLength(TContent self)
{
	slim_int safe_len;
	iTContent *iself;
	iself = TContent_Locate(self);
	safe_len = -1;
	if(iself->fSafeDataLen >= 0){
		if(iself->fSafeDataDone)
			safe_len = iself->fSafeDataLen;
	}
	TContent_Unlocate(self);
	if(safe_len >= 0)
		return safe_len;
#if !defined STB_PATCHES_144 || defined BROWSERLIB_CONFIG_USE_DRM
	if(!TContent_HasDRMMediaContent(self)){
#endif
		return TContent_OriginalContentLength(self);
#if !defined STB_PATCHES_144 || defined BROWSERLIB_CONFIG_USE_DRM
	}
	return (slim_int)TDRMContent_GetX(self, SLIM_DRMCONT_GET_CONTLEN);
#endif
}

SLIM_API slim_int 
TContent_CurrentLength(TContent self)
{
	slim_int safe_len;
	iTContent *iself;
	iself = TContent_Locate(self);
	safe_len = iself->fSafeDataLen;
	TContent_Unlocate(self);
	if(safe_len >= 0)
		return safe_len;
#if !defined STB_PATCHES_144 || defined BROWSERLIB_CONFIG_USE_DRM
	if(!TContent_HasDRMMediaContent(self))
#endif
		return TContent_OriginalCurrentLength(self);
#if !defined STB_PATCHES_144 || defined BROWSERLIB_CONFIG_USE_DRM
	return (slim_int)TDRMContent_GetX(self, SLIM_DRMCONT_GET_CURLEN);
#endif
}

SLIM_API slim_vhandle
TContent_Content(TContent self)
{
#if !defined STB_PATCHES_144 || defined BROWSERLIB_CONFIG_USE_DRM
	if(!TContent_HasDRMMediaContent(self))
#endif
		return TContent_OriginalContent(self);
#if !defined STB_PATCHES_144 || defined BROWSERLIB_CONFIG_USE_DRM
	return (slim_vhandle)TDRMContent_GetX(self, SLIM_DRMCONT_GET_CONTENT);
#endif
}

/* debug */

#ifdef SLIM_CONFIG_DEBUG
/* compile type checker */
slim_handle 
TContent_Check(TContent self)
{
	return (slim_handle)self;
}

void
TContent_DebugDump(TContent self, slim_bool in_precise)
{
	iTContent *iself;
	TContentSpec spec;
	iTContentSpec *ispec;
	iTContentCoreSpec *core_spec;
	slim_char *s;

	iself = TContent_Lock(self);

	SLIM_DP(("\n**** Content ****"));

	SLIM_DP(("---- Content Spec ----"));
	spec = iself->fContentSpec;
	ispec = TContentSpec_Lock(spec);
	core_spec = TContentCoreSpec_Lock(ispec->fCoreSpec);

	SLIM_DP(("\tRefCount       = %d", ispec->fRefCount));
	if (ispec->fURL) {
		s = TURLString_Locate(ispec->fURL);
		SLIM_DP(("\tURL            = %s", s));
		TString_Unlocate(ispec->fURL);
	} else {
		SLIM_DP(("\tURL            = slim_nil"));
	}
	if (ispec->fReferer) {
		s = TURLString_Locate(ispec->fReferer);
		SLIM_DP(("\tReferer        = %s", s));
		TString_Unlocate(ispec->fReferer);
	} else {
		SLIM_DP(("\tReferer        = slim_nil"));
	}
	if (in_precise){
		if (ispec->fPostData) {
			slim_int err, len;
			slim_vhandle vhdl;
				
			err = TPostData_MakeData(ispec->fPostData, &vhdl, &len);
			if (err == SLIM_E_OK && vhdl) {
				SLIM_DP(("\tPostData       = %.*s", len, slim_vhandle_lock(vhdl)));
				slim_vhandle_unlock(vhdl);
				slim_vhandle_free(vhdl);
			}
		} else {
			SLIM_DP(("\tPostData       = slim_nil"));
		}
	}
	SLIM_DP(("---- Content Core Spec ----"));
	/*SLIM_DP(("\tFlag           = %d", core_spec->fFlag_));*/
	SLIM_DP(("\tTime           = %d,%d", core_spec->fTime.day, core_spec->fTime.msec));
	if (in_precise){
		if (core_spec->fHeader) {
			s = TString_Locate(core_spec->fHeader);
			SLIM_DP(("\tHeader         =\n%s", s));
			TString_Unlocate(core_spec->fHeader);
		} else {
			SLIM_DP(("\tHeader         = slim_nil"));
		}
	}
	if (in_precise){
		if (core_spec->fContent) {
			s = slim_vhandle_locate(core_spec->fContent);
			SLIM_DP(("\tContent        =\n%.180s", s));
			slim_vhandle_unlocate(core_spec->fContent);
		} else {
			SLIM_DP(("\tContent        = slim_nil"));
		}
	}
	SLIM_DP(("\tContentLength  = %d", core_spec->fContentLength));
	SLIM_DP(("\tCurrentLength  = %d", core_spec->fCurrentLength));
	SLIM_DP(("\tContentType    = %d", core_spec->fContentType));
	SLIM_DP(("\tCertList       = %x", (slim_int)core_spec->fCertList));
	SLIM_DP(("\tCertListSize   = %d", core_spec->fCertListSize));

	TContentCoreSpec_Unlock(ispec->fCoreSpec);
	TContentSpec_Unlock(spec);
	SLIM_DP(("**** Content end ****"));
	TContent_Unlock(self);
}
#endif /* SLIM_CONFIG_DEBUG */

/* 
 * StreamContent
 */

slim_int 
StreamContent_OpenByContent(TContentClass *in_class, TContent in_src, TStreamContent *out_content)
{
	iTContent *isrc;
	iTStreamContent *icont;
	TContentSpec spec;
	TMultiContent mul_cont;
	TURLString referer;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
	slim_bool ok = slim_true;
#endif
#endif

	*out_content = (TStreamContent)slim_handle_zeroalloc(sizeof(iTStreamContent));
	if (*out_content == slim_nil)
		return SLIM_E_NOMEM;
	icont = TStreamContent_Lock(*out_content);
	isrc = TContent_Locate(in_src);
	spec = isrc->fContentSpec;
	TContentSpec_Use(spec);
	icont->fContentSpec = spec;
	icont->fRequestFlag = isrc->fRequestFlag;
	icont->fURLCharSet = isrc->fURLCharSet;
	referer = isrc->fReferer;
	icont->fRequestedMIMEType = isrc->fRequestedMIMEType;
	mul_cont = isrc->fMultiContent;
	TContent_Unlocate(in_src);
	if (referer) {
		icont->fReferer = URLString_NewUS(referer);
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
		ok = (icont->fReferer != slim_nil);
#endif
	}
	if (mul_cont)
		icont->fMultiContent = TMultiContent_Copy(mul_cont);
	icont->fConsumedLength = 0;
	TStreamContent_Unlock(*out_content);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
	if (!ok) {
		TStreamContent_Close(*out_content);
		*out_content = slim_nil;
		return SLIM_E_NOMEM;
	}
#endif
#endif
	return SLIM_E_OK;
}


void
TStreamContent_Close(TStreamContent self)
{
	iTStreamContent *iself;

	iself = TStreamContent_Lock(self);
	TContentSpec_Disuse(iself->fContentSpec);
	if (iself->fReferer)
		TURLString_Delete(iself->fReferer);
	if (iself->fMultiContent)
		TMultiContent_Close(iself->fMultiContent);
	TStreamContent_Unlock(self);
	slim_handle_free((slim_handle)(self));
}

TURLString
TStreamContent_Referer(TStreamContent self)
{
	TContentClass *classe;

	classe = TStreamContent_Class(self);
	return (*classe->fRestrictRefererProc)(classe,
		TStreamContent_URL(self), TStreamContent_RefererX(self), TStreamContent_By(self));
}

/* API */

SLIM_API slim_bool
(TStreamContent_CheckDone)(TStreamContent self)
{
	return TContentSpec_IsDone(TStreamContent_ContentSpec(self));
}

SLIM_API slim_vhandle
(TStreamContent_Content)(TStreamContent self)
{
	return TContentSpec_Content(TStreamContent_ContentSpec(self));
}

SLIM_API slim_int
(TStreamContent_ContentLength)(TStreamContent self)
{
	return TContentSpec_ContentLength(TStreamContent_ContentSpec(self));
}

SLIM_API slim_int
(TStreamContent_CurrentLength)(TStreamContent self)
{
	return TContentSpec_CurrentLength(TStreamContent_ContentSpec(self));
}

SLIM_API void
(TStreamContent_DoNotCache)(TStreamContent self)
{
	TContentSpec_DoNotCache(TStreamContent_ContentSpec(self));
}

SLIM_API slim_int 
(TStreamContent_ErrorCode)(TStreamContent self)
{
	return TContentSpec_ErrorCode(TStreamContent_ContentSpec(self));
}

SLIM_API TString
(TStreamContent_HTTPHeader)(TStreamContent self)
{
	return TContentSpec_HTTPHeader(TStreamContent_ContentSpec(self));
}

SLIM_API slim_int
(TStreamContent_HeaderCharSet)(TStreamContent self)
{
	return TContentSpec_HeaderCharSet(TStreamContent_ContentSpec(self));
}

SLIM_API slim_bool
(TStreamContent_IsAbort)(TStreamContent self)
{
	return TContentSpec_IsAborted(TStreamContent_ContentSpec(self));
}

SLIM_API slim_bool
(TStreamContent_IsError)(TStreamContent self)
{
	return TContentSpec_IsError(TStreamContent_ContentSpec(self));
}

SLIM_API slim_bool
(TStreamContent_IsComplete)(TStreamContent self)
{
	return TContentSpec_IsComplete(TStreamContent_ContentSpec(self));
}

SLIM_API slim_bool
(TStreamContent_IsHTTPS)(TStreamContent self)
{
	return TContentSpec_IsHTTPS(TStreamContent_ContentSpec(self));
}

SLIM_API slim_bool
(TStreamContent_IsSecure)(TStreamContent self)
{
	return TContentSpec_IsSecure(TStreamContent_ContentSpec(self));
}

SLIM_API TCertList
(TStreamContent_CertList)(TStreamContent self)
{
	return TContentSpec_CertList(TStreamContent_ContentSpec(self));
}

SLIM_API slim_int
(TStreamContent_MakeDispositionFileName)(TStreamContent self, TString *out_fname)
{
	return TContentSpec_MakeDispositionFileName(TStreamContent_ContentSpec(self), out_fname);
}

SLIM_API slim_int 
(TStreamContent_MakeFileName)(TStreamContent self, TString *out_fname)
{
	return TContentSpec_MakeFileName(TStreamContent_ContentSpec(self), out_fname);
}

SLIM_API slim_int
(TStreamContent_StatusCode)(TStreamContent self)
{
	return TContentSpec_StatusCode(TStreamContent_ContentSpec(self));
}

SLIM_API void 
(TStreamContent_Time)(TStreamContent self, slim_time *out_time)
{
	TContentSpec_Time(TStreamContent_ContentSpec(self), out_time);
}

SLIM_API TURLString
(TStreamContent_URL)(TStreamContent self)
{
	return TContentSpec_URL(TStreamContent_ContentSpec(self));
}

SLIM_API slim_int 
TStreamContent_Consume(TStreamContent self, slim_int in_len)
{
	slim_int consumed_len, avail_len, len, remain;
	iTStreamContent *iself;
	TContentSpec spec;
	iTContentSpec *ispec;
	slim_vhandle h;
	slim_byte *p;
	slim_bool shared, cached;

	spec = TStreamContent_ContentSpec(self);
	TContentSpec_SetConsumed(spec, slim_true);

	if (in_len <= 0)
		return 0;

	shared = TContentSpec_IsShared(spec);
	ispec = TContentSpec_Locate(spec);
	SLIM_ASSERT(ispec->fCoreSpec != slim_nil);
	cached = TContentCoreSpec_IsShared(ispec->fCoreSpec);
	TContentSpec_Unlocate(spec);

	if (!shared && !cached) {
		/* mark as DoNotCache when not-cached/not-shared streaming */
		TContentSpec_DoNotCache(spec);
	}

	avail_len = TStreamContent_AvailLength(self);
	len = SLIM_MIN(in_len, avail_len);

	/* update iTStreamContent::fConsumedLength */
	iself = TStreamContent_Locate(self);
	iself->fConsumedLength += len;
	consumed_len = iself->fConsumedLength;
	TStreamContent_Unlocate(self);

	if (!shared && !cached) {
		ispec = TContentSpec_Lock(spec);
		h = TContentCoreSpec_Content(ispec->fCoreSpec);

		/* consume */
		remain = avail_len - len;
		p = slim_vhandle_locate(h);
		slim_memmove(p, p + consumed_len - ispec->fCoreConsumedLength, remain);
		slim_vhandle_unlocate(h);

		/* reallocate buffer */
#ifndef SLIM_ENABLE_BUFFER_SHRINK
		if (SLIM_CONTENT_PRESERVE_MAX < slim_vhandle_size(h)) {
			SLIM_ASSERT(slim_false); /* Reduce sleep time during download in order to avoid realloc */
			if (ispec->fWindowSize < 0 && !slim_vhandle_realloc(h, remain)) {
				/* realloc to smaller handle is always success */
				SLIM_ASSERT(slim_false);
			}
		}
#else
		if (ispec->fWindowSize < 0 && !slim_vhandle_realloc(h, remain)) {
			/* realloc to smaller handle is always success */
			SLIM_ASSERT(slim_false);
		}
#endif
		/* update iTContentSpec::fCoreConsumedLength */
		ispec->fCoreConsumedLength = consumed_len;
		TContentSpec_Unlock(spec);
	}

	return len;
}

SLIM_API slim_int 
TStreamContent_AvailLength(TStreamContent self)
{
	return TContentSpec_CurrentLength(TStreamContent_ContentSpec(self)) - TStreamContent_ConsumedLength(self);
}

SLIM_API void 
TStreamContent_SetWindowSize(TStreamContent self, slim_int in_size)
{
	TContentSpec spec;
	iTContentSpec *ispec;
	slim_bool shared, cached;

	spec = TStreamContent_ContentSpec(self);
	shared = TContentSpec_IsShared(spec);
	ispec = TContentSpec_Locate(spec);
	SLIM_ASSERT(ispec->fCoreSpec != slim_nil);
	cached = TContentCoreSpec_IsShared(ispec->fCoreSpec);
	TContentSpec_Unlocate(spec);

	if (!shared && !cached) {
		/* mark as DoNotCache when not-cached/not-shared streaming */
		TContentSpec_DoNotCache(spec);
		TContentSpec_SetWindowSize(spec, in_size);
	}
}

SLIM_API void* 
TStreamContent_LockData(TStreamContent self)
{
	TContentSpec spec;
	slim_vhandle content;
	void *data;
	slim_int offset;

	content = TStreamContent_Content(self);
	data = slim_vhandle_lock(content);
	spec = TStreamContent_ContentSpec(self);
	offset = TStreamContent_ConsumedLength(self) - TContentSpec_CoreConsumedLength(spec);
	return (slim_byte *)data + offset;
}

SLIM_API void 
TStreamContent_UnlockData(TStreamContent self)
{
	slim_vhandle content;
	content = TStreamContent_Content(self);
	slim_vhandle_unlock(content);
}

SLIM_API void
TStreamContent_Abort(TStreamContent self)
{
	iTStreamContent *iself;
	TContentSpec spec;

	spec = TStreamContent_ContentSpec(self);
	TContentSpec_AbortAll(spec);

	iself = TStreamContent_Lock(self);
	if (iself->fMultiContent)
		TMultiContent_Abort(iself->fMultiContent);
	TStreamContent_Unlock(self);
}

SLIM_API slim_int
TStreamContent_ContentType(TStreamContent self)
{
	iTStreamContent *iself;
	TContentSpec spec;
	slim_int content_type;
	
	iself = TStreamContent_Locate(self);
	spec = iself->fContentSpec;
	if (TContentSpec_IsTypeAvail(spec)) {
		if(iself->fRequestedMIMEType >= 0)
			content_type = iself->fRequestedMIMEType;
		else
			content_type = TContentSpec_ContentType(spec);
	} else {
		content_type = SLIM_MIME_UNCERTAIN;
	}
	TStreamContent_Unlocate(self);

	return content_type;
}

/*
 * ContentReader
 */
/** protected **/

static slim_bool
TContentReader_Initialize(TContentReader *self, TContent in_cont, ContentReader_ProgressProc in_progress, ContentReader_TidyProc in_tidy,
	ContentReader_ReadProc in_read, ContentReader_WriteProc in_write, ContentReader_RewindProc in_rewind, slim_opaque in_arg)
{
	self->fContent = in_cont;
	self->fProgress = in_progress;
	self->fTidy = in_tidy;
	self->fRead = in_read;
	self->fWrite = in_write;
	self->fRewind = in_rewind;
	self->fUserData = in_arg;

	self->fFlag = SLIM_FLAG_NONE;
	self->fOffset = 0;
	return slim_true;
}

/** public **/

void
TContentReader_SetReadProc(TContentReader *self, ContentReader_ReadProc in_read, slim_opaque in_arg)
{
	self->fUserData = in_arg;
	self->fRead = in_read;
}

slim_int
TContentReader_Progress(TContentReader *self)
{
	slim_int err;
	if(!self->fRead){
		return SLIM_POLL_DONE;
	}
	if (self->fFlag & SLIM_POLL_DONEBIT){
		err = (self->fFlag & SLIM_POLL_BITMASK);
		return err;
	}
	if(!TContent_IsContentAvail(self->fContent)){
		if (TContent_CheckDone(self->fContent)){
			self->fFlag |= (TContent_SpecFlag(self->fContent) & SLIM_POLL_BITMASK);
		}			
		err = (self->fFlag & SLIM_POLL_BITMASK);
		return err;
	}
	err = (*self->fProgress)(self);
	return err;
}

void
TContentReader_Finalize(TContentReader *self)
{
	if(self->fTidy)
		(*self->fTidy)(self);
}

slim_bool
TContentReader_Write(TContentReader *self, void *in_data, slim_int in_len)
{
	if (self->fWrite)
		return (*self->fWrite)(self, in_data, in_len);
	else
		return slim_true;
}

slim_bool
TContentReader_Rewind(TContentReader *self, slim_int in_rewind_offset)
{
	if (self->fRewind) {
		return (*self->fRewind)(self, in_rewind_offset);
	} else {
		SLIM_ASSERT(slim_false);
		return slim_true;
	}
}

/*
 * BinaryContentReader
 */
/** private **/

static slim_int
TBinaryContentReader_Progress(TContentReader *base)
{
	TBinaryContentReader *self = (TBinaryContentReader *)base;
	slim_int err, len, current_length;
	slim_bool eod;
	slim_byte *content;
	slim_vhandle h_content;

	current_length = TContent_CurrentLength(base->fContent);
	len = current_length - self->fBase.fOffset; SLIM_ASSERT(len >= 0);
	eod = TContent_CheckDone(base->fContent) && !TContent_IsWriteOpen(base->fContent);

	/* check if any incoming data is available */
	if (len == 0 && !eod){
		/* Even if no additional data is available (len == 0),
		   the last call to readproc (eod == true) should be performed */
		err = SLIM_POLL_CONTINUE;
		goto escape;
	}

	h_content = TContent_Content(base->fContent);

	content = slim_vhandle_lock(h_content);
	err = (*base->fRead)(base->fContent, content + self->fBase.fOffset, &len,
		self->fBase.fOffset, SLIM_CHARSET_UNKNOWN, eod, base->fUserData);
	slim_vhandle_unlock(h_content);

	self->fBase.fOffset += len;
	base->fFlag |= (err & SLIM_POLL_BITMASK);
escape:
	return err;
}

/** public **/

slim_bool
TBinaryContentReader_Initialize(TBinaryContentReader *self, TContent in_cont, ContentReader_ReadProc in_read, slim_opaque in_arg)
{
	return TContentReader_Initialize(&self->fBase, in_cont, TBinaryContentReader_Progress, slim_nil, in_read, slim_nil, slim_nil, in_arg);
}

/*
 * TextContentReader
 */
/** private **/

static slim_int
TTextContentReader_ConvertText(TTextContentReader *self)
{
	slim_byte *content;
	slim_char *text_buffer;
	slim_vhandle cont_vh;
	slim_split_ss ss;
	slim_int len, cur_len, bom_len;

	/* examine necessary bytes */

	cont_vh = TContent_Content(self->fBase.fContent);
	if (!cont_vh){
		self->fBase.fFlag |= SLIM_POLL_ERROR;
		return SLIM_POLL_ERROR;
	}
	
	content = slim_vhandle_lock(cont_vh);
	cur_len = TContent_CurrentLength(self->fBase.fContent);

	SLIM_SPLIT_SS_SET(ss, content, cur_len);
	SLIM_SS_FORWARD(ss.s, ss.len, self->fConvSrcLength);

	bom_len = 0;
	if (self->fConvSrcLength == 0) {
		switch (self->fI18NConverter->fDeterminedCharSet) {
		case SLIM_CHARSET_UTF_8:
			if (ss.len > 3 && ss.s[0] == 0xef && ss.s[1] == 0xbb && ss.s[2] == 0xbf) { /* BOM */
				SLIM_SS_FORWARD(ss.s, ss.len, 3);
				bom_len = 3;
			}
			break;
		case SLIM_CHARSET_UTF_16BE:
			if (ss.len > 2 && ss.s[0] == 0xfe && ss.s[1] == 0xff) { /* BOM 0xffef */
				SLIM_SS_FORWARD(ss.s, ss.len, 2);
				bom_len = 2;
			}
			break;
		case SLIM_CHARSET_UTF_16LE:
			if (ss.len > 2 && ss.s[0] == 0xff && ss.s[1] == 0xfe) { /* BOM 0xffef */
				SLIM_SS_FORWARD(ss.s, ss.len, 2);
				bom_len = 2;
			}
			break;
		default:
			break;
		}
	}
	len = TI18NConverter_Convert(self->fI18NConverter, slim_nil, &ss);

	/* allocate memory */
	if (!slim_vhandle_realloc(self->fTextBuffer, self->fTextBufLength + len)){
		slim_vhandle_realloc(self->fTextBuffer, self->fTextBufLength);
		self->fBase.fFlag |= SLIM_POLL_ERROR;
		slim_vhandle_unlock(cont_vh);
		return SLIM_POLL_ERROR;
	}

	/* convert */
	text_buffer = slim_vhandle_lock(self->fTextBuffer);
	len = TI18NConverter_Convert(self->fI18NConverter, text_buffer + self->fTextBufLength, &ss);
	slim_vhandle_unlock(self->fTextBuffer);

	slim_vhandle_unlock(cont_vh);

	self->fTextBufLength += len;
	self->fConvSrcLength += ss.len + bom_len;
	return SLIM_POLL_CONTINUE;
}

static slim_int
TTextContentReader_Progress(TContentReader *base)
{
	TTextContentReader *self = (TTextContentReader *)base;
	slim_int err, len, len2, current_length, charset, converted_charset;
	slim_char *text_buffer;
	slim_bool eod;

	charset = TI18NConverter_DeterminedCharSet(self->fI18NConverter);
	err = SLIM_POLL_DONE;
	if(charset < 0){
		err = TContentDeterminer_Progress(self->fDeterminer);
		if(err == SLIM_POLL_DONE){
			TContentDeterminer_InitI18NConverter(self->fDeterminer, self->fI18NConverter);
			charset = TI18NConverter_DeterminedCharSet(self->fI18NConverter);
		}
	}
	if(err != SLIM_POLL_DONE){
		return err;
	}

	current_length = TContent_CurrentLength(base->fContent);
	if (self->fConvSrcLength > current_length){
		/* if content total size limit is set, converted length is bigger than current length. so truncate it */
		self->fConvSrcLength = current_length;
	}

	/* allocate destination buffer */
	if (self->fTextBuffer == slim_nil){
		SLIM_FROM_PUSH(SLIM_CONTENT_FROM_CONTENTBUF);
		self->fTextBuffer = slim_vhandle_alloc(current_length);
		SLIM_FROM_POP();
		if (self->fTextBuffer == slim_nil){
			self->fBase.fFlag |= SLIM_POLL_ERROR;
			return SLIM_POLL_ERROR;
		}
	}

	/* convert */
	SLIM_ASSERT(current_length - self->fConvSrcLength >= 0);
	if (current_length - self->fConvSrcLength > 0){
		err = TTextContentReader_ConvertText(self);
		if (err != SLIM_POLL_CONTINUE)
			return err;
	}
	converted_charset = TI18NConverter_ConvertedCharSet(self->fI18NConverter);

	/* callback */
	eod = TContent_CheckDone(base->fContent) && !TContent_IsWriteOpen(base->fContent);
	if (eod) {
		SLIM_ASSERT(TContent_ContentLength(base->fContent) == self->fConvSrcLength);
#ifdef SLIM_CONFIG_DEBUG
		if (TContent_ContentLength(base->fContent) != self->fConvSrcLength)
			SLIM_DP(("%d characters are skipped", TContent_ContentLength(base->fContent) - self->fConvSrcLength));
#endif
	}

	len = self->fTextBufLength;
	if (len == 0 && !eod){
		return SLIM_POLL_CONTINUE;
	}

	if (eod){
		/* TI18NConverter_GiveUpGuess(&self->fI18NConverter); */
/*		SLIM_DP(("\n********** charset = %d, cont_len = %d, text_len = %d [%d%%;%d bytes save] **********", TI18NConverter_DeterminedCharSet(&self->fI18NConverter), ispec->fCoreSpec.fContentLength, self->fTextBufLength, self->fTextBufLength ? self->fTextBufLength * 100 / ispec->fCoreSpec.fContentLength : 0, ispec->fCoreSpec.fContentLength - self->fTextBufLength)); */
	}

	text_buffer = slim_vhandle_lock(self->fTextBuffer);
	err = (*base->fRead)(base->fContent, text_buffer, &len,
		self->fBase.fOffset, converted_charset, eod, base->fUserData);
	slim_vhandle_unlock(self->fTextBuffer);

	if(err & SLIM_CONTREADER_NOTIFYRESTART){
		/* for WML */
		slim_vhandle_free(self->fTextBuffer);
		self->fTextBuffer = slim_nil;
		self->fTextBufLength = 0;
		self->fConvSrcLength = 0;
		self->fBase.fOffset = 0;
		self->fWrittenLength = 0;
		return SLIM_POLL_CONTINUE;
	}

	base->fFlag |= (err & SLIM_POLL_BITMASK);
	if (err & SLIM_POLL_DONEBIT){
		slim_vhandle_free(self->fTextBuffer);
		self->fTextBuffer = slim_nil;
		self->fTextBufLength = 0;
		self->fWrittenLength = 0;
	}else if (len != 0){
		SLIM_ASSERT(len > 0); SLIM_ASSERT(len <= self->fTextBufLength);
		self->fWrittenLength -= len;
		if (self->fWrittenLength < 0) {
			self->fBase.fOffset -= self->fWrittenLength;
			self->fWrittenLength = 0;
		}
		text_buffer = slim_vhandle_locate(self->fTextBuffer);
		len2 = self->fTextBufLength - len;
		if (len2 > 0)
			slim_memmove(text_buffer, text_buffer + len, len2);
		self->fTextBufLength = len2;
		slim_vhandle_unlocate(self->fTextBuffer);
		slim_vhandle_realloc(self->fTextBuffer, len2);	/* may ignore error when shrinking */
	}
	SLIM_ASSERT(self->fWrittenLength >= 0 && self->fWrittenLength <= self->fTextBufLength);
	return err;
}

static void
TTextContentReader_Tidy(TContentReader *base)
{
	TTextContentReader *self = (TTextContentReader *)base;
	if (self->fTextBuffer)
		slim_vhandle_free(self->fTextBuffer);
}

static slim_bool
TTextContentReader_Write(TContentReader *base, void *in_data, slim_int in_len)
{
	TTextContentReader *self = (TTextContentReader *)base;
	slim_int old_len;
	slim_char *text_buffer;

	if (in_len <= 0)
		return slim_true;

	if (self->fTextBuffer == slim_nil){
		SLIM_FROM_PUSH(SLIM_CONTENT_FROM_CONTENTBUF);
		self->fTextBuffer = slim_vhandle_alloc(in_len);
		SLIM_FROM_POP();
		if (self->fTextBuffer == slim_nil){
			self->fBase.fFlag |= SLIM_POLL_ERROR;
			return slim_false;
		}
		old_len = 0;
		self->fTextBufLength = in_len;
	} else {
		if (!slim_vhandle_realloc(self->fTextBuffer, self->fTextBufLength + in_len)){
			self->fBase.fFlag |= SLIM_POLL_ERROR;
			return slim_false;
		}
		old_len = self->fTextBufLength;
		self->fTextBufLength += in_len;
	}
	text_buffer = slim_vhandle_locate(self->fTextBuffer);
	slim_memmove(text_buffer + in_len, text_buffer, old_len);
	slim_memcpy(text_buffer, in_data, in_len);
	slim_vhandle_unlocate(self->fTextBuffer);
	self->fWrittenLength += in_len;
	return slim_true;
}

static slim_bool
TTextContentReader_Rewind(TContentReader *base, slim_int in_rewind_offset)
{
	TTextContentReader *self = (TTextContentReader *)base;
	slim_int err, len, len2;
	slim_char *text_buffer;

	self->fBase.fOffset = 0;
	self->fTextBufLength = 0;
	self->fConvSrcLength = 0;
	self->fWrittenLength = 0;

	err = TTextContentReader_ConvertText(self);
	if (err != SLIM_POLL_CONTINUE)
		return slim_false;

	len = in_rewind_offset;
	if (len <= 0) {
		SLIM_ASSERT(len == 0);
		return slim_true;
	}
	SLIM_ASSERT(len <= self->fTextBufLength);
	self->fWrittenLength -= len;
	if (self->fWrittenLength < 0) {
		self->fBase.fOffset -= self->fWrittenLength;
		self->fWrittenLength = 0;
	}
	text_buffer = slim_vhandle_locate(self->fTextBuffer);
	len2 = self->fTextBufLength - len;
	if (len2 > 0)
		slim_memmove(text_buffer, text_buffer + len, len2);
	self->fTextBufLength = len2;
	slim_vhandle_unlocate(self->fTextBuffer);
	slim_vhandle_realloc(self->fTextBuffer, len2);	/* may ignore error when shrinking */
	return slim_true;
}

/** public **/

slim_bool
TTextContentReader_Initialize(TTextContentReader *self, TContent in_cont, ContentReader_ReadProc in_read, slim_opaque in_arg, TI18NConverter *in_conv, TContentDeterminer *in_dtmn)
{
	TCharSetGuessParam param;

	if(!TContentReader_Initialize(&self->fBase, in_cont, TTextContentReader_Progress, TTextContentReader_Tidy, in_read, TTextContentReader_Write, TTextContentReader_Rewind, in_arg))
		return slim_false;

	TContentDeterminer_SkipMIMETypeProcess(in_dtmn);
	if (TContent_ForcedCharSet(self->fBase.fContent) >= 0){
		param.fRequestedCharSet = TContent_ForcedCharSet(self->fBase.fContent);
		param.fAutoDetectLangSet = SLIM_I18N_LANGSET_ANON;
		TContentDeterminer_SetCharSetGuessParam(in_dtmn, &param);
	}
	self->fI18NConverter = in_conv;
	self->fDeterminer = in_dtmn;
	self->fTextBuffer = slim_nil;
	self->fTextBufLength = 0;
	self->fConvSrcLength = 0;
	self->fWrittenLength = 0;
	return slim_true;
}
