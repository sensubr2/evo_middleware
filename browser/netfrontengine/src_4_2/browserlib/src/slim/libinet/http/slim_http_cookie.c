/*
	slim_http_cookie.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libinet.h>
#include <slim/private/token/hpstr.h>

#ifdef SLIM_CONFIG_USE_HTTP

/* #undef SLIM_CONFIG_MORESPEED */

/* macro */
#define DATE_FORMAT_ANSIC_VARIANT_LEN (28)
#define WEEKDAY_MAX_LEN (9)
#define DATE_FORMAT_MOST_SHORT_LEN (26)
#define DATE_FORMAT_MOST_LONG_LEN (35)
#define HH_MM_SS_TIMEZONE_LEN (12)

/* type */

/* function */
#define iTHTTPCookieEntry_LockDomain(iself)		(TString_Lock((iself)->fDomain))
#define iTHTTPCookieEntry_UnlockDomain(iself)	(TString_Unlock((iself)->fDomain))
#define iTHTTPCookieEntry_LockPath(iself)		(TString_Lock((iself)->fPath))
#define iTHTTPCookieEntry_UnlockPath(iself)		(TString_Unlock((iself)->fPath))
#define iTHTTPCookieEntry_LockName(iself)		(TString_Lock((iself)->fName))
#define iTHTTPCookieEntry_UnlockName(iself)		(TString_Unlock((iself)->fName))
#define iTHTTPCookieEntry_LockValue(iself)		(TString_Lock((iself)->fValue))
#define iTHTTPCookieEntry_UnlockValue(iself)	(TString_Unlock((iself)->fValue))

#ifdef SLIM_CONFIG_MORESPEED
#define iTHTTPCookieEntry_DomainLength(iself)	((iself)->fDomainLen)
#define iTHTTPCookieEntry_PathLength(iself)		((iself)->fPathLen)
#define iTHTTPCookieEntry_NameLength(iself)		((iself)->fNameLen)
#define iTHTTPCookieEntry_ValueLength(iself)	((iself)->fValueLen)
#else
#define iTHTTPCookieEntry_DomainLength(iself)	(TString_Length((iself)->fDomain))
#define iTHTTPCookieEntry_PathLength(iself)		(TString_Length((iself)->fPath))
#define iTHTTPCookieEntry_NameLength(iself)		(TString_Length((iself)->fName))
#define iTHTTPCookieEntry_ValueLength(iself)	(TString_Length((iself)->fValue))
#endif

static void
THTTPCookies_AppendEntry(THTTPCookies *self, THTTPCookieEntry in_entry)
{
	iTHTTPCookieEntry *ientry;

	SLIM_ENTER(THTTPCookies_AppendEntry);

	if (self->fTail != slim_nil) { /* not empty list */
		SLIM_ASSERT(self->fHead != slim_nil);
		ientry = THTTPCookieEntry_Locate(self->fTail);
		SLIM_ASSERT(ientry->fNext == slim_nil);
		ientry->fNext = in_entry;
		THTTPCookieEntry_Unlocate(self->fTail);
	} else { /* empty list */
		SLIM_ASSERT(self->fHead == slim_nil);
		self->fHead = in_entry;
	}
	ientry = THTTPCookieEntry_Locate(in_entry);
	ientry->fNext = slim_nil;
	ientry->fPrev = self->fTail;
	self->fTotalCookiesLen += iTHTTPCookieEntry_NameLength(ientry) + iTHTTPCookieEntry_ValueLength(ientry);
	THTTPCookieEntry_Unlocate(in_entry);
	self->fTail = in_entry;
}


static void
THTTPCookies_RemoveEntry(THTTPCookies *self, THTTPCookieEntry in_entry)
{
	THTTPCookieEntry prev, next;
	iTHTTPCookieEntry *ientry;

	SLIM_ENTER(THTTPCookies_RemoveEntry);

	ientry = THTTPCookieEntry_Locate(in_entry);
	prev = ientry->fPrev;
	next = ientry->fNext;
	THTTPCookieEntry_Unlocate(in_entry);

	if (prev != slim_nil) { /* in_entry is not head */
		ientry = THTTPCookieEntry_Locate(prev);
		ientry->fNext = next;
		THTTPCookieEntry_Unlocate(prev);
	} else { /* in_entry is head */
		self->fHead = next;
		if (next != slim_nil) {
			ientry = THTTPCookieEntry_Locate(next);
			ientry->fPrev = slim_nil;
			THTTPCookieEntry_Unlocate(next);
		}
	}
	if (next != slim_nil) { /* in_entry is not tail */
		ientry = THTTPCookieEntry_Locate(next);
		ientry->fPrev = prev;
		THTTPCookieEntry_Unlocate(next);
	} else { /* in_entry is tail */
		self->fTail = prev;
		if (prev != slim_nil) {
			ientry = THTTPCookieEntry_Locate(prev);
			ientry->fNext = slim_nil;
			THTTPCookieEntry_Unlocate(prev);
		}
	}
	ientry = THTTPCookieEntry_Locate(in_entry);
	self->fTotalCookiesLen -= iTHTTPCookieEntry_NameLength(ientry) + iTHTTPCookieEntry_ValueLength(ientry);
	SLIM_ASSERT(self->fTotalCookiesLen >= 0);
	THTTPCookieEntry_Unlocate(in_entry);
}

static void
THTTPCookies_DeleteEntry(THTTPCookies *self, THTTPCookieEntry in_entry)
{
	iTHTTPCookieEntry *ientry;

	SLIM_ENTER(THTTPCookies_DeleteEntry);

#ifdef SLIM_CONFIG_HTTP_COOKIE_DEBUG
	if (self->fDebugNotifyProc != slim_nil) {
		(*self->fDebugNotifyProc)(in_entry, SLIM_HTTPCOOKIE_DBGNOTIFY_DELETE, self->fDebugNotifyAux);
	}
#endif

	ientry = THTTPCookieEntry_Locate(in_entry);
	if (ientry->fName != slim_nil)
		TString_Delete(ientry->fName);
	if (ientry->fValue != slim_nil)
		TString_Delete(ientry->fValue);
	if (ientry->fDomain != slim_nil)
		TString_Delete(ientry->fDomain);
	if (ientry->fPath != slim_nil)
		TString_Delete(ientry->fPath);
	if (ientry->fURLHost != slim_nil)
		TString_Delete(ientry->fURLHost);
	THTTPCookieEntry_Unlocate(in_entry);

	THTTPCookieEntry_Delete0(in_entry);
}

static void
HTTPCookie_HostPath(slim_char *in_url, slim_int in_len, slim_split_ss *out_host, slim_split_ss *out_path)
{
	/*	out_ss should point to slim_split_ss[2] or more.
		output:	out_ss[0] is host. out_ss[1] is path. */

	slim_split_ss url_ss[SLIM_SPLITURL_SPLITS];

	SLIM_ENTER(HTTPCookie_HostPath);

	slim_split_url_ss(in_url, in_len, url_ss);

	/* host is url_ss[SLIM_SPLITURL_HOST] itself. */
	SLIM_SPLIT_SS_SET(*out_host, url_ss[SLIM_SPLITURL_HOST].s, url_ss[SLIM_SPLITURL_HOST].len);

	if (url_ss[SLIM_SPLITURL_PATH].len <= 1) {
		/* when len is 0 or 1, path is root. */
		SLIM_SPLIT_SS_SET(*out_path, SLIM_T("/"), 1);
	} else {
		SLIM_SPLIT_SS_SET(*out_path, url_ss[SLIM_SPLITURL_PATH].s, url_ss[SLIM_SPLITURL_PATH].len);
	}
}

static slim_bool
HTTPCookie_IsHostWithinDomain(slim_char *in_domain, slim_int in_domainlen, 
							  slim_char *in_host, slim_int in_hostlen, slim_bool in_remove_dot)
{
	slim_char *host;

	SLIM_ENTER(HTTPCookie_IsHostWithinDomain);

	if (in_domainlen == 0) {
		if (in_hostlen == 0) {
			return slim_true; /* Maybe, protocol is file. */
		}
		return slim_false;
	}
	if (in_remove_dot && in_domainlen - 1 == in_hostlen) {
		if (in_domain[0] == SLIM_C('.')) {
			SLIM_SS_INC(in_domain, in_domainlen);
			SLIM_ASSERT(in_domainlen > 0);
		}
	}
	if (in_domainlen > in_hostlen) {
		return slim_false;
	}
	host = in_host + (in_hostlen - in_domainlen);
	if (in_domain[0] == SLIM_C('.')) {
		if (host[0] != SLIM_C('.')) {
			return slim_false;
		}
	} else {
		if (in_domainlen < in_hostlen && host[-1] != SLIM_C('.')) {
			return slim_false;
		}
	}
	if (slim_ss_istreq_ss(in_domain, in_domainlen, host, in_domainlen)) {
		return slim_true;
	}
	return slim_false;
}

static void
THTTPCookie_Initialize(THTTPCookie *iself, slim_split_ss *in_host, slim_split_ss *in_path)
{
	slim_memset(iself, 0, sizeof(THTTPCookie));

	if (in_host != slim_nil)
		iself->fURLHost = *in_host;
	if (in_path != slim_nil)
		iself->fURLPath = *in_path;
}

static void
THTTPCookie_Finalize(THTTPCookie *iself)
{
}

static slim_int
THTTPCookie_IsValidNSCookie(THTTPCookies *self, THTTPCookie *in_cookie, slim_bool in_remove_dot)
{
	if (in_cookie->fDomain.s == slim_nil)
		return SLIM_E_OK;
	if (!TDomainNameDB_IsLegalDomain(self->fDomainNameDB, in_cookie->fDomain.s, in_cookie->fDomain.len))
		return SLIM_E_INVAL;
	if (!HTTPCookie_IsHostWithinDomain(in_cookie->fDomain.s, in_cookie->fDomain.len, in_cookie->fURLHost.s, in_cookie->fURLHost.len, in_remove_dot))
		return SLIM_E_INVAL;

	return SLIM_E_OK;
}

static slim_bool
HTTPCookie_IsValidHost(slim_char *in_domain, slim_int in_domainlen, 
					   slim_char *in_host, slim_int in_hostlen, slim_bool in_remove_dot)

{
	slim_int i, hostlen;

	if (in_domainlen <= 0)
		return slim_false;

	if (in_remove_dot && in_domain[0] == SLIM_C('.')) {
		SLIM_SS_INC(in_domain, in_domainlen);
		SLIM_ASSERT(in_domainlen > 0);
	}

	if (in_domainlen == in_hostlen) {
		return slim_true;
	}

	if (!in_remove_dot && in_domain[0] == SLIM_C('.')) {
		hostlen = in_hostlen - in_domainlen;		/* in_domain includes lead dot */
	} else {
		hostlen = in_hostlen - (in_domainlen + 1);	/* 1 is length of lead dot */
	}
	if (hostlen <= 0)
		return slim_false;

	for (i = 0; i < hostlen; ++i) {
		if (in_host[i] == SLIM_C('.'))
			return slim_false;
	}

	return slim_true;
}

static slim_int
THTTPCookie_IsValidRFCCookie(THTTPCookies *self, THTTPCookie *in_cookie, slim_bool in_remove_dot, slim_bool in_need_dot)
{
	if (in_cookie->fPath.s != slim_nil) {
		if (in_cookie->fPath.len <= 0)
			return SLIM_E_INVAL;
		if (!slim_ss_prefix_ss(in_cookie->fURLPath.s, in_cookie->fURLPath.len, in_cookie->fPath.s, in_cookie->fPath.len))
			return SLIM_E_INVAL;
	}

	if (in_cookie->fDomain.s != slim_nil) {
		if (in_cookie->fDomain.len <= 0)
			return SLIM_E_INVAL;

		if (in_cookie->fDomain.s[0] != SLIM_C('.')) {
			if (in_need_dot)
				return SLIM_E_INVAL;
		}
		if (!TDomainNameDB_IsLegalDomain(self->fDomainNameDB, in_cookie->fDomain.s, in_cookie->fDomain.len))
			return SLIM_E_INVAL;
		if (!HTTPCookie_IsHostWithinDomain(in_cookie->fDomain.s, in_cookie->fDomain.len, in_cookie->fURLHost.s, in_cookie->fURLHost.len, in_remove_dot))
			return SLIM_E_INVAL;
		if (!HTTPCookie_IsValidHost(in_cookie->fDomain.s, in_cookie->fDomain.len, in_cookie->fURLHost.s, in_cookie->fURLHost.len, in_remove_dot))
			return SLIM_E_INVAL;
	}

	return SLIM_E_OK;
}

static slim_int
THTTPCookie_IsValid(THTTPCookies *self, THTTPCookie *in_cookie, slim_bool in_remove_dot, slim_bool in_need_dot)
{
	slim_int err;

	if (in_cookie->fName.len <= 0 && in_cookie->fValue.len <= 0) {
		return SLIM_E_INVAL;
	}

	if ((in_cookie->fFlag & SLIM_HTTPCOOKIE_RFC2109_COOKIE) != 0) {
		/* RFC2109 Cookie */
		err = THTTPCookie_IsValidRFCCookie(self, in_cookie, in_remove_dot, in_need_dot);
	} else {
		/* Netscape Cookie */
		err = THTTPCookie_IsValidNSCookie(self, in_cookie, in_remove_dot);
	}

	return err;
}


enum {
	SLIM_HTTPCOOKIE_STATE_NAME,
	SLIM_HTTPCOOKIE_STATE_ATTR,
	SLIM_HTTPCOOKIE_STATE_VALUE,
	SLIM_HTTPCOOKIE_STATE_EXPIRES,
	SLIM_HTTPCOOKIE_STATE_QUOTEDSTRING,
	SLIM_HTTPCOOKIE_STATES
};

enum {
	SLIM_HTTPCOOKIE_DELIM_QUOTE,
	SLIM_HTTPCOOKIE_DELIM_EQUAL,
	SLIM_HTTPCOOKIE_DELIM_SEMICOLON,
	SLIM_HTTPCOOKIE_DELIM_COMMA,
	SLIM_HTTPCOOKIE_DELIM_EOL,
	SLIM_HTTPCOOKIE_DELIMS
};

enum {
	SLIM_HTTPCOOKIE_ATTR_UNKNOWN,
	SLIM_HTTPCOOKIE_ATTR_NAME,
	SLIM_HTTPCOOKIE_ATTR_COMMENT,
	SLIM_HTTPCOOKIE_ATTR_DOMAIN,
	SLIM_HTTPCOOKIE_ATTR_EXPIRES,
	SLIM_HTTPCOOKIE_ATTR_MAXAGE,
	SLIM_HTTPCOOKIE_ATTR_PATH,
	SLIM_HTTPCOOKIE_ATTR_SECURE,
	SLIM_HTTPCOOKIE_ATTR_VERSION,
	SLIM_HTTPCOOKIE_ATTR_HTTPONLY,
	SLIM_HTTPCOOKIE_ATTRS
};

#define HTTPCookie_IsAttrComment(ss)	(slim_ss_istreq_ss((ss)->s, (ss)->len, SLIM_T("comment"), 7))
#define HTTPCookie_IsAttrDomain(ss)		(slim_ss_istreq_ss((ss)->s, (ss)->len, SLIM_T("domain"), 6))
#define HTTPCookie_IsAttrExpires(ss)	(slim_ss_istreq_ss((ss)->s, (ss)->len, SLIM_T("expires"), 7))
#define HTTPCookie_IsAttrMaxAge(ss)		(slim_ss_istreq_ss((ss)->s, (ss)->len, SLIM_T("max-age"), 7))
#define HTTPCookie_IsAttrPath(ss)		(slim_ss_istreq_ss((ss)->s, (ss)->len, SLIM_T("path"), 4))
#define HTTPCookie_IsAttrSecure(ss)		(slim_ss_istreq_ss((ss)->s, (ss)->len, SLIM_T("secure"), 6))
#define HTTPCookie_IsAttrVersion(ss)	(slim_ss_istreq_ss((ss)->s, (ss)->len, SLIM_T("version"), 7))
#define HTTPCookie_IsAttrHttpOnly(ss)	(slim_ss_istreq_ss((ss)->s, (ss)->len, SLIM_T("httponly"), 8))

struct THTTPCookieParser_ {
	slim_int fFlag;
	slim_int fState;
	slim_int fPrevState;	/**< for quoted-string */
	slim_split_ss fSS[2];
	slim_char *fStrStart;
	slim_int fAttr;
	slim_bool fTimeAvail;
	slim_time fCurrentTime;
	slim_char *fDelimiters;
};
typedef struct THTTPCookieParser_ THTTPCookieParser;

static slim_int
THTTPCookieParser_Attr(THTTPCookieParser *self)
{
	slim_split_ss *ss;

	ss = &self->fSS[1];

	if (ss->s == slim_nil || ss->len <= 0) {
		return SLIM_HTTPCOOKIE_ATTR_UNKNOWN;
	}
	if (HTTPCookie_IsAttrComment(ss)) {
		return SLIM_HTTPCOOKIE_ATTR_COMMENT;
	}
	if (HTTPCookie_IsAttrDomain(ss)) {
		return SLIM_HTTPCOOKIE_ATTR_DOMAIN;
	}
	if (HTTPCookie_IsAttrExpires(ss)) {
		if ((self->fFlag & SLIM_HTTPCOOKIES_IGNORE_EXPIRES) != 0) {
			return SLIM_HTTPCOOKIE_ATTR_UNKNOWN;
		} else {
			return SLIM_HTTPCOOKIE_ATTR_EXPIRES;
		}
	}
	if (HTTPCookie_IsAttrMaxAge(ss)) {
		if ((self->fFlag & SLIM_HTTPCOOKIES_IGNORE_MAXAGE) != 0) {
			return SLIM_HTTPCOOKIE_ATTR_UNKNOWN;
		} else {
			return SLIM_HTTPCOOKIE_ATTR_MAXAGE;
		}
	}
	if (HTTPCookie_IsAttrPath(ss)) {
		return SLIM_HTTPCOOKIE_ATTR_PATH;
	}
	if (HTTPCookie_IsAttrSecure(ss)) {
		return SLIM_HTTPCOOKIE_ATTR_SECURE;
	}
	if (HTTPCookie_IsAttrVersion(ss)) {
		if ((self->fFlag & SLIM_HTTPCOOKIES_IGNORE_VERSION) != 0) {
			return SLIM_HTTPCOOKIE_ATTR_UNKNOWN;
		} else {
			return SLIM_HTTPCOOKIE_ATTR_VERSION;
		}
	}
	if (HTTPCookie_IsAttrHttpOnly(ss)) {
		return SLIM_HTTPCOOKIE_ATTR_HTTPONLY;
	}
	return SLIM_HTTPCOOKIE_ATTR_UNKNOWN;
}

static void
HTTPCookie_UnquoteSS(slim_split_ss *inout_ss)
{
	if (inout_ss->len < 2) {
		return;
	}

	if (inout_ss->s[0] != SLIM_C('\"') ||
		inout_ss->s[inout_ss->len - 1] != SLIM_C('\"')) {
		return;
	}

	inout_ss->s++;
	inout_ss->len -= 2;
}

static void
THTTPCookieParser_Initialize(THTTPCookieParser *self, slim_char *in_str, slim_int in_len,
							 slim_time *in_cur_time, slim_int in_flag)
{
	self->fFlag = in_flag;
	SLIM_SPLIT_SS_SET(self->fSS[0], in_str, in_len);
	slim_ss_zapwhite(&self->fSS[0].s, &self->fSS[0].len);
	self->fStrStart = slim_nil;
	if (in_cur_time == slim_nil) {
		self->fTimeAvail = slim_false;
	} else {
		self->fTimeAvail = slim_true;
		slim_memcpy(&self->fCurrentTime, in_cur_time, sizeof(slim_time));
	}
}

static void
THTTPCookieParser_Finalize(THTTPCookieParser *self)
{
}

/**
 * @return  SLIM_HTTPCOOKIE_DELIM_XXX.
 */
static slim_int
THTTPCookieParser_SplitByDelim(THTTPCookieParser *self)
{
	slim_bool found;
	slim_int delim;

	found = slim_splbefore_delim(&self->fSS[0], self->fDelimiters);
	slim_ss_zapwhite(&self->fSS[1].s, &self->fSS[1].len);

	if (!found) {
		return SLIM_HTTPCOOKIE_DELIM_EOL;
	}

	if (self->fSS[0].s[0] == SLIM_C('\"')) {
		delim = SLIM_HTTPCOOKIE_DELIM_QUOTE;
	} else if (self->fSS[0].s[0] == SLIM_C('=')) {
		delim = SLIM_HTTPCOOKIE_DELIM_EQUAL;
	} else if (self->fSS[0].s[0] == SLIM_C(';')) {
		delim = SLIM_HTTPCOOKIE_DELIM_SEMICOLON;
	} else {
		delim = SLIM_HTTPCOOKIE_DELIM_COMMA;
	}
	SLIM_SS_INC(self->fSS[0].s, self->fSS[0].len);
	slim_ss_zapwhite(&self->fSS[0].s, &self->fSS[0].len);
	if (delim == SLIM_HTTPCOOKIE_DELIM_SEMICOLON && self->fSS[0].len <= 0) {
		/*
		 * In this case, we return DELIM_EOL in order to reduce
		 * unnecessary parsing.
		 */
		delim = SLIM_HTTPCOOKIE_DELIM_EOL;
	}

	return delim;
}

/**
 * Parse NAME filed of HTTP cookie.
 *
 * @param[in,out]  self        Pointer to an HTTP cookie parser object.
 * @param[in]      in_delim    SLIM_HTTPCOOKIE_DELIM_XXX.
 * @param[out]     out_cookie  Pointer to an HTTP cookie struct.
 *
 * @retval  SLIM_POLL_CONTINUE  Continue to parse.
 * @retval  SLIM_POLL_DONE      Finish to parse.
 * @retval  SLIM_POLL_ERROR     Error.
 */
static slim_int
THTTPCookieParser_ParseName(THTTPCookieParser *self, slim_int in_delim, THTTPCookie *out_cookie)
{
	slim_int len;

	SLIM_ASSERT(self->fStrStart != slim_nil);

	if (in_delim == SLIM_HTTPCOOKIE_DELIM_QUOTE) {
		if ((self->fFlag & SLIM_HTTPCOOKIES_IGNORE_AQUOTE) != 0) {
			/*
			 * IE/Mozilla which support only NS cookie don't treat 
			 * QUOTE as delimiter surrounding quoted-string.
			 *
			 * Please use this flag if you want to support only NS
			 * cookie.
			 */
			return SLIM_POLL_CONTINUE;
		}

		/*
		 * We treat this case as error if STRICT_ATTR_FORMAT
		 *
		 * In RFC2109, "attr" is defined as "token".
		 * But IE/Mozilla which support only NS cookie allow quotes in "attr".
		 * We have to provide this mode to keep compatibility with these browsers.
		 */
		if ((self->fFlag & SLIM_HTTPCOOKIES_STRICT_ATTR_FORMAT) != 0) {
			return SLIM_POLL_ERROR;
		}
		self->fPrevState = SLIM_HTTPCOOKIE_STATE_NAME;
		self->fState = SLIM_HTTPCOOKIE_STATE_QUOTEDSTRING;
		return SLIM_POLL_CONTINUE;
	}

	len = (self->fSS[1].s - self->fStrStart) + self->fSS[1].len;
	SLIM_SPLIT_SS_SET(out_cookie->fName, self->fStrStart, len);
	self->fStrStart = slim_nil;

	if (in_delim == SLIM_HTTPCOOKIE_DELIM_EQUAL) {
		self->fAttr = SLIM_HTTPCOOKIE_ATTR_NAME;
		self->fStrStart = self->fSS[0].s;
		self->fState = SLIM_HTTPCOOKIE_STATE_VALUE;
		return SLIM_POLL_CONTINUE;
	}

	if ((self->fFlag & SLIM_HTTPCOOKIES_TREAT_NONPAIRDATA_AS_NAME) == SLIM_FLAG_NONE) {
		/* If no VALUE is specified, NAME is handled as VALUE. */
		/* This behavior is IE/Mozilla compatible. */
		out_cookie->fValue = out_cookie->fName;
		SLIM_SPLIT_SS_SET(out_cookie->fName, slim_nil, 0);
	}

	if (in_delim == SLIM_HTTPCOOKIE_DELIM_SEMICOLON) {
		self->fState = SLIM_HTTPCOOKIE_STATE_ATTR;
		return SLIM_POLL_CONTINUE;
	}

	/* EOL or Delim(,) */
	return SLIM_POLL_DONE;
}

/**
 * Parse attr filed of HTTP cookie.
 *
 * @param[in,out]  self        Pointer to an HTTP cookie parser object.
 * @param[in]      in_delim    SLIM_HTTPCOOKIE_DELIM_XXX.
 * @param[out]     out_cookie  Pointer to an HTTP cookie struct.
 *
 * @retval  SLIM_POLL_CONTINUE  Continue to parse.
 * @retval  SLIM_POLL_DONE      Finish to parse.
 * @retval  SLIM_POLL_ERROR     Error.
 */
static slim_int
THTTPCookieParser_ParseAttr(THTTPCookieParser *self, slim_int in_delim, THTTPCookie *out_cookie)
{
	if (in_delim == SLIM_HTTPCOOKIE_DELIM_QUOTE) {
		if ((self->fFlag & SLIM_HTTPCOOKIES_IGNORE_AQUOTE) != 0) {
			/*
			 * IE/Mozilla which support only NS cookie don't treat 
			 * QUOTE as delimiter surrounding quoted-string.
			 *
			 * Please use this flag if you want to support only NS
			 * cookie.
			 */
			return SLIM_POLL_CONTINUE;
		}

		/*
		 * We treat this case as error if STRICT_ATTR_FORMAT.
		 *
		 * In RFC2109, "attr" is defined as "token".
		 * But IE/Mozilla which support only NS cookie allow quotes in "attr".
		 * We have to provide this mode to keep compatibility with these browsers.
		 */
		if ((self->fFlag & SLIM_HTTPCOOKIES_STRICT_ATTR_FORMAT) != 0) {
			return SLIM_POLL_ERROR;
		}
		self->fPrevState = SLIM_HTTPCOOKIE_STATE_ATTR;
		self->fState = SLIM_HTTPCOOKIE_STATE_QUOTEDSTRING;
		return SLIM_POLL_CONTINUE;
	}

	self->fAttr = THTTPCookieParser_Attr(self);

	if (self->fAttr == SLIM_HTTPCOOKIE_ATTR_SECURE) {
		/*
		 * Other browsers mark as "secure" in spite of having a value.
		 * For example, Set-Cookie: NAME=VALUE; Secure=0;
		 */
		out_cookie->fFlag |= SLIM_HTTPCOOKIE_IS_SECURE;
	}
	
	if (self->fAttr == SLIM_HTTPCOOKIE_ATTR_HTTPONLY) {
		out_cookie->fFlag |= SLIM_HTTPCOOKIE_IS_HTTPONLY;
	}

	if (in_delim == SLIM_HTTPCOOKIE_DELIM_EQUAL) {
		self->fStrStart = self->fSS[0].s;
		if (self->fAttr == SLIM_HTTPCOOKIE_ATTR_EXPIRES) {
			self->fState = SLIM_HTTPCOOKIE_STATE_EXPIRES;
		} else {
			if (self->fAttr == SLIM_HTTPCOOKIE_ATTR_VERSION) {
				/*
				 * Once version attribute has been found, the parser
				 * starts to perse the string as RFC cookie.
				 */
				self->fDelimiters = SLIM_T("\"=;,");
			}
			self->fState = SLIM_HTTPCOOKIE_STATE_VALUE;
		}
		return SLIM_POLL_CONTINUE;
	}

	if (in_delim == SLIM_HTTPCOOKIE_DELIM_SEMICOLON) {
		return SLIM_POLL_CONTINUE;
	}

	/* EOL or Delim(,) */
	return SLIM_POLL_DONE;
}

/**
 * Parse value filed of HTTP cookie.
 *
 * @param[in,out]  self        Pointer to an HTTP cookie parser object.
 * @param[in]      in_delim    SLIM_HTTPCOOKIE_DELIM_XXX.
 * @param[out]     out_cookie  Pointer to an HTTP cookie struct.
 *
 * @retval  SLIM_POLL_CONTINUE  Continue to parse.
 * @retval  SLIM_POLL_DONE      Finish to parse.
 */
static slim_int
THTTPCookieParser_ParseValue(THTTPCookieParser *self, slim_int in_delim, THTTPCookie *out_cookie)
{
	slim_int len, value, rest_len;
	slim_split_ss ss;

	SLIM_ASSERT(self->fStrStart != slim_nil);

	if (in_delim == SLIM_HTTPCOOKIE_DELIM_QUOTE) {
		if ((self->fFlag & SLIM_HTTPCOOKIES_IGNORE_VQUOTE) != 0) {
			/*
			 * IE ignores quote in value.
			 */
			return SLIM_POLL_CONTINUE;
		}

		/*
		 * In RFC2109, "value" is defined as  "token | quoted-string".
		 */
		self->fPrevState = SLIM_HTTPCOOKIE_STATE_VALUE;
		self->fState = SLIM_HTTPCOOKIE_STATE_QUOTEDSTRING;
		return SLIM_POLL_CONTINUE;
	}

	if (in_delim == SLIM_HTTPCOOKIE_DELIM_EQUAL) {
		return SLIM_POLL_CONTINUE;
	}

	len = (self->fSS[1].s - self->fStrStart) + self->fSS[1].len;

	/*
	 * Value already set is overwritten.
	 *
	 * This is as same behavior as IE/Mozilla.
	 * Opera adopts the first value.
	 */

	switch (self->fAttr) {
	case SLIM_HTTPCOOKIE_ATTR_NAME:
		SLIM_SPLIT_SS_SET(out_cookie->fValue, self->fStrStart, len);
		break;
	case SLIM_HTTPCOOKIE_ATTR_COMMENT:
		SLIM_SPLIT_SS_SET(out_cookie->fComment, self->fStrStart, len);
		HTTPCookie_UnquoteSS(&out_cookie->fComment);
		break;
	case SLIM_HTTPCOOKIE_ATTR_DOMAIN:
		SLIM_SPLIT_SS_SET(out_cookie->fDomain, self->fStrStart, len);
		HTTPCookie_UnquoteSS(&out_cookie->fDomain);
		out_cookie->fFlag |= SLIM_HTTPCOOKIE_DOMAIN_SPECIFIED;
		break;
	case SLIM_HTTPCOOKIE_ATTR_MAXAGE:
		SLIM_SPLIT_SS_SET(ss, self->fStrStart, len);
		HTTPCookie_UnquoteSS(&ss);
		slim_ss_zapwhite(&ss.s, &ss.len);
		value = slim_ss_atoi(ss.s, ss.len, slim_nil, &rest_len);
		if (ss.len <= 0 || rest_len != 0 || value <= 0) {
			/*
			 * Invalid format.
			 * In this case, we treat as "Max-Age=0".
			 *
			 * We have to set value -1 in order to prevent from storing it.
			 */
			value = -1;
		}
		if (self->fTimeAvail) {
			out_cookie->fExpires = self->fCurrentTime;
			slim_time_offset_sec(&out_cookie->fExpires, value);
			out_cookie->fFlag |= SLIM_HTTPCOOKIE_VALID_EXPIRES;
		}
		break;
	case SLIM_HTTPCOOKIE_ATTR_PATH:
		if(self->fStrStart != slim_nil && len > 0) {
			SLIM_SPLIT_SS_SET(out_cookie->fPath, self->fStrStart, len);
		} else {
			SLIM_SPLIT_SS_SET(out_cookie->fPath, SLIM_T("/"), 1);
		}
		HTTPCookie_UnquoteSS(&out_cookie->fPath);
		out_cookie->fFlag |= SLIM_HTTPCOOKIE_PATH_SPECIFIED;
		break;
	case SLIM_HTTPCOOKIE_ATTR_VERSION:
		/*
		 * Cookie whose verion value is not 1 is treated as
		 * NS cookie. Version information of THTTPCookie is
		 * overridden by letter version attribute.
		 */
		SLIM_SPLIT_SS_SET(ss, self->fStrStart, len);
		HTTPCookie_UnquoteSS(&ss);
		out_cookie->fFlag &= ~SLIM_HTTPCOOKIE_RFC2109_COOKIE;
		value = slim_ss_atoi(ss.s, ss.len, slim_nil, &rest_len);
		if (rest_len != 0) {
			break;
		}
		if (value == 1) {
			out_cookie->fFlag |= SLIM_HTTPCOOKIE_RFC2109_COOKIE;
		}
		break;
	default:
		/*
		 * Ignore unknown an av-pair and a value of Secure.
		 */
		break;
	}

	self->fStrStart = slim_nil;

	if (in_delim == SLIM_HTTPCOOKIE_DELIM_SEMICOLON) {
		self->fState = SLIM_HTTPCOOKIE_STATE_ATTR;
		return SLIM_POLL_CONTINUE;
	}

	/* EOL or Delim(,) */
	return SLIM_POLL_DONE;
}

static slim_bool
HTTPCookieParser_IsValidDateFormatANSICVariant(slim_char in_str[], slim_int in_len)
{
	/*
	 * Variant of ANSI C's asctime() format
	 *
	 *         Wdy Mon DD HH:MM:SS YYYY         ; ANSI C's asctime() format
	 *         Wdy Mon DD HH:MM:SS YYYY GMT     ; variant.
	 *
	 *   e.g.) Thu Jan  1 00:00:00 1970 GMT
	 *         Thu Jan 01 00:00:00 1970 GMT
	 *         Sat Jan 10 00:00:00 1970 GMT
	 */

	if (in_len != DATE_FORMAT_ANSIC_VARIANT_LEN) {
		return slim_false;
	}

	if (!slim_isalpha(in_str[0])
	 || !slim_isalpha(in_str[1])
	 || !slim_isalpha(in_str[2])
	 || in_str[3] != ' '
	 || !slim_isalpha(in_str[4])
	 || !slim_isalpha(in_str[5])
	 || !slim_isalpha(in_str[6])
	 || in_str[7] != ' '
	 || !(slim_isdigit(in_str[8]) || in_str[8] == ' ')
	 || !slim_isdigit(in_str[9])
	 || in_str[10] != ' '
	 || !slim_isdigit(in_str[11])
	 || !slim_isdigit(in_str[12])
	 || in_str[13] != ':'
	 || !slim_isdigit(in_str[14])
	 || !slim_isdigit(in_str[15])
	 || in_str[16] != ':'
	 || !slim_isdigit(in_str[17])
	 || !slim_isdigit(in_str[18])
	 || in_str[19] != ' '
	 || !slim_isdigit(in_str[20])
	 || !slim_isdigit(in_str[21])
	 || !slim_isdigit(in_str[22])
	 || !slim_isdigit(in_str[23])
	 || in_str[24] != ' '
	 || !slim_isalpha(in_str[25])
	 || !slim_isalpha(in_str[26])
	 || !slim_isalpha(in_str[27])
	) {
		return slim_false;
	}

	return slim_true;
}

static slim_bool
HTTPCookieParser_IsValidDateFormatRFC2109Variant(slim_char in_str[], slim_int in_len)
{
	slim_int i;

	/*
	 * The following descriptions are variant of RFC2109 date format 
	 *
	 * 1. RFC 822, updated by RFC 1123 and RFC 2109
	 *
	 *         Wdy, DD-Mon-YYYY HH:MM:SS GMT
	 *          or
	 *         Wdy, DD Mon YYYY HH:MM:SS GMT
	 *
	 *   e.g.) Thu, 01-Jan-1970 00:00:00 GMT
	 *         Thu, 01 Jan 1970 00:00:00 GMT
	 *
	 *
	 * 2. RFC 850, obsoleted by RFC 1036 and RFC 2109
	 *
	 *         Weekday, DD-Mon-YY HH:MM:SS GMT
	 *          or
	 *         Weekday, DD Mon YY HH:MM:SS GMT
	 *
	 *   e.g.) Thu, 01-Jan-70 00:00:00 GMT
	 *         Thu, 01 Jan 70 00:00:00 GMT
	 *         Thu, 1-Jan-70 00:00:00 GMT
	 *         Thursday, 1-Jan-70 00:00:00 GMT
	 *
	 *
	 * 3. Weekday complied with 2 and others complied with 1
	 *
	 *   e.g.) Thursday, 01-Jan-1970 00:00:00 GMT
	 *
	 */

	if (in_len < DATE_FORMAT_MOST_SHORT_LEN
	 || in_len > DATE_FORMAT_MOST_LONG_LEN) {
		return slim_false;
	}

	/*
	 * Weekday, DD-Mon-YYYY HH:MM:SS GMT
	 * ~~~~~~~~~
	 */
	i = 0;
	if (!slim_isalpha(in_str[i])) {
		return slim_false;
	} else {
		i++;
		for (; i < WEEKDAY_MAX_LEN; i++) {
			if (!slim_isalpha(in_str[i])) {
				break;
			}
		}
		if (in_str[i] != ','
		 || in_str[i+1] != ' ') {
			return slim_false;
		}
		i+=2;
	}

	/*
	 * Weekday, DD-Mon-YYYY HH:MM:SS GMT
	 *          ~~~
	 */
	if (!slim_isdigit(in_str[i])) {
		return slim_false;
	} else {
		i++;
		if (slim_isdigit(in_str[i])) {
			i++;
		}
		if (in_str[i] != ' '
		 && in_str[i] != '-') {
			return slim_false;
		}
		i++;
	}

	/*
	 * Weekday, DD-Mon-YYYY HH:MM:SS GMT
	 *             ~~~~
	 */
	if (!slim_isalpha(in_str[i])
	 || !slim_isalpha(in_str[i+1])
	 || !slim_isalpha(in_str[i+2])) {
		return slim_false;
	}
	i+=3;
	if (in_str[i] != ' '
	 && in_str[i] != '-') {
		return slim_false;
	}
	i++;

	/*
	 * Weekday, DD-Mon-YYYY HH:MM:SS GMT
	 *                 ~~~~~
	 */
	if (!slim_isdigit(in_str[i])) {
		return slim_false;
	} else {
		if (!slim_isdigit(in_str[i])
		 || !slim_isdigit(in_str[i+1])) {
			return slim_false;
		}
		i+=2;
		if (slim_isdigit(in_str[i])
		 && slim_isdigit(in_str[i+1])) {
			i+=2;
		}
		if (in_str[i] != ' ') {
			return slim_false;
		}
		i++;
	}

	if (in_len - i != HH_MM_SS_TIMEZONE_LEN) {
		return slim_false;
	}

	/*
	 * Weekday, DD-Mon-YYYY HH:MM:SS GMT
	 *                      ~~~~~~~~~~~~
	 */
	if (!slim_isdigit(in_str[i])
	 || !slim_isdigit(in_str[i+1])
	 || in_str[i+2]!=':'
	 || !slim_isdigit(in_str[i+3])
	 || !slim_isdigit(in_str[i+4])
	 || in_str[i+5]!=':'
	 || !slim_isdigit(in_str[i+6])
	 || !slim_isdigit(in_str[i+7])
	 || in_str[i+8]!=' '
	 || !slim_isalpha(in_str[i+9])
	 || !slim_isalpha(in_str[i+10])
	 || !slim_isalpha(in_str[i+11])) {
		return slim_false;
	}

	return slim_true;
}

/**
 * Validate a date format of a string.
 *
 * @param[in]      in_str      Pointer to a string array.
 * @param[in]      in_len      Length of a string.
 *
 * @retval  slim_true          Valid date format.
 * @retval  slim_false         Invalid date format.
 */
static slim_bool
HTTPCookieParser_IsValidDateFormat(slim_char in_str[], slim_int in_len)
{
	return HTTPCookieParser_IsValidDateFormatANSICVariant(in_str, in_len)
	    || HTTPCookieParser_IsValidDateFormatRFC2109Variant(in_str, in_len);
}

/**
 * Parse value of "Expires" of HTTP cookie.
 *
 * @param[in,out]  self        Pointer to an HTTP cookie parser object.
 * @param[in]      in_delim    SLIM_HTTPCOOKIE_DELIM_XXX.
 * @param[out]     out_cookie  Pointer to an HTTP cookie struct.
 *
 * @retval  SLIM_POLL_CONTINUE  Continue to parse.
 * @retval  SLIM_POLL_DONE      Finish to parse.
 */
static slim_int
THTTPCookieParser_ParseExpires(THTTPCookieParser *self, slim_int in_delim, THTTPCookie *out_cookie)
{
	slim_bool valid;
	slim_int len;
	slim_split_ss ss;
	slim_time expires;

	SLIM_ASSERT(self->fStrStart != slim_nil);

	if (in_delim == SLIM_HTTPCOOKIE_DELIM_QUOTE) {
		if ((self->fFlag & SLIM_HTTPCOOKIES_IGNORE_VQUOTE) != 0) {
			/*
			 * IE ignores quote in value.
			 */
			return SLIM_POLL_CONTINUE;
		}

		self->fPrevState = SLIM_HTTPCOOKIE_STATE_EXPIRES;
		self->fState = SLIM_HTTPCOOKIE_STATE_QUOTEDSTRING;
		return SLIM_POLL_CONTINUE;
	}

	if (in_delim == SLIM_HTTPCOOKIE_DELIM_COMMA) {
		/*
		 * We treat Delim(,) as mere character, not separator
		 * for elements in list (see RFC2616 "#rule").
		 */
		return SLIM_POLL_CONTINUE;
	}

	len = (self->fSS[1].s - self->fStrStart) + self->fSS[1].len;
	SLIM_SPLIT_SS_SET(ss, self->fStrStart, len);
	self->fStrStart = slim_nil;

	HTTPCookie_UnquoteSS(&ss);
	if (!HTTPCookieParser_IsValidDateFormat(ss.s, ss.len)) {
		return SLIM_POLL_ERROR;
	}
	valid = slim_time_parse(ss.s, ss.len, SLIM_TIME_YEAR_CORRECT_DYNAMIC|SLIM_TIME_TMZ_CORRECT_GMT, &expires);

	if (valid) {
		out_cookie->fExpires = expires;
		out_cookie->fFlag |= SLIM_HTTPCOOKIE_VALID_EXPIRES;
	} else {
		out_cookie->fFlag &= ~SLIM_HTTPCOOKIE_VALID_EXPIRES;
	}

	if (in_delim == SLIM_HTTPCOOKIE_DELIM_SEMICOLON) {
		self->fState = SLIM_HTTPCOOKIE_STATE_ATTR;
		return SLIM_POLL_CONTINUE;
	}

	/* EOL */
	return SLIM_POLL_DONE;
}

/**
 * Parse quoted-string of HTTP cookie.
 *
 * @param[in,out]  self        Pointer to an HTTP cookie parser object.
 * @param[in]      in_delim    SLIM_HTTPCOOKIE_DELIM_XXX.
 * @param[out]     out_cookie  Pointer to an HTTP cookie struct.
 *
 * @retval  SLIM_POLL_CONTINUE  Continue to parse.
 * @retval  SLIM_POLL_DONE      Finish to parse.
 * @retval  SLIM_POLL_ERROR     Error.
 */
static slim_int
THTTPCookieParser_ParseQuotedString(THTTPCookieParser *self, slim_int in_delim, THTTPCookie *out_cookie)
{
	slim_int poll;

	switch (in_delim) {
	case SLIM_HTTPCOOKIE_DELIM_QUOTE:
		self->fState = self->fPrevState;
		poll = SLIM_POLL_CONTINUE;
		break;
	case SLIM_HTTPCOOKIE_DELIM_EOL:
		poll = SLIM_POLL_ERROR;
		break;
	default:
		/* Delim(=), Delim(;), Delim(,) */
		poll = SLIM_POLL_CONTINUE;
		break;
	}

	return poll;
}

/**
 * Parse HTTP cookie.
 *
 * @param[in,out]  self        Pointer to an HTTP cookie parser object.
 * @param[out]     out_cookie  Pointer to an HTTP cookie struct.
 *
 * @retval  SLIM_POLL_CONTINUE  Continue to parse.
 * @retval  SLIM_POLL_DONE      Finish to parse.
 * @retval  SLIM_POLL_ERROR     Error.
 */
static slim_int
THTTPCookieParser_Parse(THTTPCookieParser *self, THTTPCookie *out_cookie)
{
	slim_int delim, poll;

	self->fState = SLIM_HTTPCOOKIE_STATE_NAME;

	/*
	 * The cookie string is parsed as NS cookie until version
	 * attribute is found.
	 */
	self->fDelimiters = SLIM_T("\"=;");

	/*
	 * We use fStrStart in order to parse string 
	 * which has quoted-string within itself.
	 */
	self->fStrStart = self->fSS[0].s;

	do {
		delim = THTTPCookieParser_SplitByDelim(self);

		switch (self->fState) {
		case SLIM_HTTPCOOKIE_STATE_NAME:
			poll = THTTPCookieParser_ParseName(self, delim, out_cookie);
			break;
		case SLIM_HTTPCOOKIE_STATE_ATTR:
			poll = THTTPCookieParser_ParseAttr(self, delim, out_cookie);
			break;
		case SLIM_HTTPCOOKIE_STATE_VALUE:
			poll = THTTPCookieParser_ParseValue(self, delim, out_cookie);
			break;
		case SLIM_HTTPCOOKIE_STATE_EXPIRES:
			poll = THTTPCookieParser_ParseExpires(self, delim, out_cookie);
			break;
		case SLIM_HTTPCOOKIE_STATE_QUOTEDSTRING:
			poll = THTTPCookieParser_ParseQuotedString(self, delim, out_cookie);
			break;
		default:
			SLIM_ASSERT(slim_false);
			poll = SLIM_POLL_ERROR;
			break;
		}
	} while (poll == SLIM_POLL_CONTINUE);

	if (poll == SLIM_POLL_ERROR) {
		return SLIM_POLL_ERROR;
	}

	return (self->fSS[0].len > 0 ? SLIM_POLL_CONTINUE : SLIM_POLL_DONE);
}

/* SLIM_E_OK */
static slim_int
THTTPCookies_ComplementCookie(THTTPCookies *self, THTTPCookie *inout_cookie, slim_time *in_cur_time)
{
	slim_char *p, *path;
	slim_int pathlen;
	if (!(inout_cookie->fFlag & SLIM_HTTPCOOKIE_DOMAIN_SPECIFIED)) {
		inout_cookie->fDomain.s = inout_cookie->fURLHost.s;
		inout_cookie->fDomain.len = inout_cookie->fURLHost.len;
	}
	if (!(inout_cookie->fFlag & SLIM_HTTPCOOKIE_PATH_SPECIFIED)) {
		path = inout_cookie->fURLPath.s;
		pathlen = inout_cookie->fURLPath.len;
		p = path + pathlen - 1;
		while (pathlen > 0 && *p != SLIM_C('/')) {
			p--;
			pathlen--;
		}
		inout_cookie->fPath.s = path;
		inout_cookie->fPath.len = pathlen;
	}
	return SLIM_E_OK;
}

/* returns SLIM_E_OK, SLIM_E_NOMEM and
   SLIM_E_INVAL = does not set cookie because of other reason except for no memory
*/
static slim_int
THTTPCookies_AddCookie(THTTPCookies *self, THTTPCookie *in_cookie, slim_time *in_cur_time)
{
	THTTPCookieEntry cur_entry, same_entry, tmp_entry, next_entry;
	THTTPCookieEntry total_least_entry, domain_least_entry;
	iTHTTPCookieEntry *icur_entry, *itmp_entry;
	slim_char *tmp_name, *tmp_domain, *tmp_path, *domain_in;
	slim_int tmp_namelen, tmp_domainlen, tmp_pathlen, domain_in_len;
	slim_int total_count, domain_count;
	slim_int entry_len;

	SLIM_ENTER(THTTPCookies_AddCookie);

	entry_len = in_cookie->fName.len + in_cookie->fValue.len;

	if (entry_len > self->fMaxLenPerCookie) {
		/*
		 * In Netscape's specification, we can find the following
		 * sentence.
		 *
		 *   When a cookie larger than 4 kilobytes is encountered the
		 *   cookie should be trimmed to fit, but the name should
		 *   remain intact as long as it is less than 4 kilobytes
		 *
		 * But Mozilla and Opera never accept such a cookie. This
		 * behavior is corresponding to RFC2109 specific one.
		 */
		return SLIM_E_INVAL;
	}

	if (self->fMaxTotalCookiesLen >= 0) {
		if (entry_len > self->fMaxTotalCookiesLen) {
			return SLIM_E_INVAL;
		}
	}

	SLIM_FROM_PUSH(SLIM_HTTP_FROM_COOKIES);
	cur_entry = HTTPCookieEntry_New0();
	SLIM_FROM_POP();
	if (cur_entry == slim_nil) {
		return SLIM_E_NOMEM; /* FAILED : out of memory. */
	}
	icur_entry = THTTPCookieEntry_Lock(cur_entry);
	SLIM_FROM_PUSH(SLIM_HTTP_FROM_COOKIES);
	icur_entry->fName = String_NewSS(in_cookie->fName.s, in_cookie->fName.len);
	icur_entry->fValue = String_NewSS(in_cookie->fValue.s, in_cookie->fValue.len);
	icur_entry->fDomain = String_NewSS(in_cookie->fDomain.s, in_cookie->fDomain.len);
	icur_entry->fPath = String_NewSS(in_cookie->fPath.s, in_cookie->fPath.len);
	icur_entry->fURLHost= String_NewSS(in_cookie->fURLHost.s, slim_strlen(in_cookie->fURLHost.s));
	SLIM_FROM_POP();
	if (icur_entry->fName == slim_nil || icur_entry->fValue == slim_nil || 
		icur_entry->fDomain == slim_nil || icur_entry->fPath == slim_nil || icur_entry->fURLHost == slim_nil) {
		THTTPCookieEntry_Unlock(cur_entry);
		THTTPCookies_DeleteEntry(self, cur_entry);
		return SLIM_E_NOMEM; /* FAILED : out of memory. */
	}
#ifdef SLIM_CONFIG_MORESPEED
	SLIM_ASSERT(in_cookie->fName.len <= SLIM_SHORT_MAX);
	SLIM_ASSERT(in_cookie->fValue.len <= SLIM_SHORT_MAX);
	SLIM_ASSERT(in_cookie->fDomain.len <= SLIM_SHORT_MAX);
	SLIM_ASSERT(in_cookie->fPath.len <= SLIM_SHORT_MAX);
	SLIM_ASSERT(slim_strlen(in_cookie->fURLHost.s) <= SLIM_SHORT_MAX);

	SLIM_ASSERT_TYPE(icur_entry->fNameLen, slim_short);
	SLIM_ASSERT_TYPE(icur_entry->fValueLen, slim_short);
	SLIM_ASSERT_TYPE(icur_entry->fDomainLen, slim_short);
	SLIM_ASSERT_TYPE(icur_entry->fPathLen, slim_short);
	SLIM_ASSERT_TYPE(slim_strlen(in_cookie->fURLHost.s), slim_short);

	icur_entry->fNameLen = (slim_short)in_cookie->fName.len;
	icur_entry->fValueLen = (slim_short)in_cookie->fValue.len;
	icur_entry->fDomainLen = (slim_short)in_cookie->fDomain.len;
	icur_entry->fPathLen = (slim_short)in_cookie->fPath.len;
	icur_entry->fURLHostLen = (slim_short)slim_strlen(in_cookie->fURLHost.s);

#endif
	icur_entry->fExpires = in_cookie->fExpires;
	icur_entry->fFlag = in_cookie->fFlag;
	THTTPCookieEntry_Unlock(cur_entry);

	same_entry = slim_nil;
	total_least_entry = slim_nil;
	domain_least_entry = slim_nil;
	total_count = 0;
	domain_count = 0;
	
	/* default implementation for find same_entry, total_least_entry, domain_least_entry */
	tmp_entry = self->fHead;
	while (tmp_entry != slim_nil) {
		itmp_entry = THTTPCookieEntry_Lock(tmp_entry);
		next_entry = itmp_entry->fNext;
		if (in_cur_time != slim_nil && (itmp_entry->fFlag & SLIM_HTTPCOOKIE_VALID_EXPIRES) != 0 &&
				slim_time_cmp_less_than(&itmp_entry->fExpires, in_cur_time)) {
			/* delete entry which has already done expire. */
			THTTPCookieEntry_Unlock(tmp_entry);
			THTTPCookies_RemoveEntry(self, tmp_entry);
			THTTPCookies_DeleteEntry(self, tmp_entry);
		} else {
			/*	the head entry is a deleted candidate, because it is being sorted according to least-recently-used. */
			if (total_least_entry == slim_nil) {
				total_least_entry = tmp_entry;
			}
			total_count++;
			tmp_domain = iTHTTPCookieEntry_LockDomain(itmp_entry);
			tmp_domainlen = iTHTTPCookieEntry_DomainLength(itmp_entry);
			domain_in = in_cookie->fDomain.s;
			domain_in_len = in_cookie->fDomain.len;
			if ((self->fFlag & SLIM_HTTPCOOKIES_STRICT_DOMAIN) == SLIM_FLAG_NONE) {
				/* .mysite.com is treated same as mysite.com */
				if (tmp_domain[0] == SLIM_C('.')) {
					SLIM_SS_INC(tmp_domain, tmp_domainlen);
				}
				if (domain_in[0] == SLIM_C('.')) {
					SLIM_SS_INC(domain_in, domain_in_len);
				}
			}
			if (slim_ss_istreq_ss(domain_in, domain_in_len, tmp_domain, tmp_domainlen)) {
				/*	the entry which is close at the head is a deleted candidate,
					because it is being sorted accordance to least-recently-used. */
				if (domain_least_entry == slim_nil) {
					domain_least_entry = tmp_entry;
				}
				domain_count++;
				tmp_path = iTHTTPCookieEntry_LockPath(itmp_entry);
				tmp_pathlen = iTHTTPCookieEntry_PathLength(itmp_entry);
				if (slim_ss_streq_ss(in_cookie->fPath.s, in_cookie->fPath.len, tmp_path, tmp_pathlen)) {
					tmp_name = iTHTTPCookieEntry_LockName(itmp_entry);
					tmp_namelen = iTHTTPCookieEntry_NameLength(itmp_entry);
					if (slim_ss_streq_ss(in_cookie->fName.s, in_cookie->fName.len, tmp_name, tmp_namelen)) {
						same_entry = tmp_entry;
						iTHTTPCookieEntry_UnlockName(itmp_entry);
						iTHTTPCookieEntry_UnlockPath(itmp_entry);
						iTHTTPCookieEntry_UnlockDomain(itmp_entry);
						THTTPCookieEntry_Unlock(tmp_entry);
						break; /* get out of top level while loop. */
					}
					iTHTTPCookieEntry_UnlockName(itmp_entry);
				}
				iTHTTPCookieEntry_UnlockPath(itmp_entry);
			}
			iTHTTPCookieEntry_UnlockDomain(itmp_entry);
			THTTPCookieEntry_Unlock(tmp_entry);
		}
		tmp_entry = next_entry;
	}

	/* if callback is specified, it can override the entires */
	if (self->fRemoveCandidateCallback) {
		if (!(*self->fRemoveCandidateCallback)(self, cur_entry, &same_entry, &total_least_entry, &domain_least_entry)) {
			THTTPCookies_DeleteEntry(self, cur_entry);
			return SLIM_E_OK; /* skip this cookie */
		}
	}

	if (in_cur_time != slim_nil && (in_cookie->fFlag & SLIM_HTTPCOOKIE_VALID_EXPIRES) != 0 &&
			slim_time_cmp_less_than(&in_cookie->fExpires, in_cur_time)) {
		THTTPCookies_DeleteEntry(self, cur_entry);
		if (same_entry != slim_nil) {
			THTTPCookies_RemoveEntry(self, same_entry);
			THTTPCookies_DeleteEntry(self, same_entry);
		}
		return SLIM_E_OK; /* SUCCEEDED : current cookie was deleted by past expiers. */
	}

	/* Ugh!: need confirm. */

	if (same_entry != slim_nil) {
		if (in_cur_time == slim_nil) {
			/*	for the silly target that doesn't know time at present.
				the following is compatible with NetFront2.x, not normal browser. */
			itmp_entry = THTTPCookieEntry_Lock(same_entry);
			if ((in_cookie->fFlag & SLIM_HTTPCOOKIE_VALID_EXPIRES) != 0 &&
					((itmp_entry->fFlag & SLIM_HTTPCOOKIE_VALID_EXPIRES) == 0 ||
					slim_time_cmp_less_than(&in_cookie->fExpires, &itmp_entry->fExpires))) {
				THTTPCookies_DeleteEntry(self, cur_entry);
				THTTPCookieEntry_Unlock(same_entry);
				THTTPCookies_RemoveEntry(self, same_entry);
				THTTPCookies_DeleteEntry(self, same_entry);
				return SLIM_E_OK; /* SUCCEEDED : current cookie was deleted by expiers. */
			}
			THTTPCookieEntry_Unlock(same_entry);
		}
		THTTPCookies_RemoveEntry(self, same_entry);
		THTTPCookies_DeleteEntry(self, same_entry);
	} else if (domain_count >= self->fMaxCookiesPerDomain) {
		SLIM_ASSERT(domain_count == self->fMaxCookiesPerDomain);
		SLIM_ASSERT(domain_least_entry != slim_nil);
		THTTPCookies_RemoveEntry(self, domain_least_entry);
		THTTPCookies_DeleteEntry(self, domain_least_entry);
		SLIM_TRACE();
	} else if (total_count >= self->fMaxTotalCookies) {
		SLIM_ASSERT(total_count == self->fMaxTotalCookies);
		SLIM_ASSERT(total_least_entry != slim_nil);
		THTTPCookies_RemoveEntry(self, total_least_entry);
		THTTPCookies_DeleteEntry(self, total_least_entry);
		SLIM_TRACE();
	}

	if (self->fMaxTotalCookiesLen >= 0) {
		while (self->fTotalCookiesLen + entry_len > self->fMaxTotalCookiesLen && self->fHead != slim_nil) {
			tmp_entry = self->fHead;
			THTTPCookies_RemoveEntry(self, tmp_entry);
			THTTPCookies_DeleteEntry(self, tmp_entry);
			SLIM_TRACE();
		}
	}

	THTTPCookies_AppendEntry(self, cur_entry);

#ifdef SLIM_CONFIG_HTTP_COOKIE_DEBUG
	if (self->fDebugNotifyProc != slim_nil) {
		(*self->fDebugNotifyProc)(cur_entry, SLIM_HTTPCOOKIE_DBGNOTIFY_ADD, self->fDebugNotifyAux);
	}
#endif

	return SLIM_E_OK; /* SUCCEEDED : current cookie was appended. */
}

/* API */
slim_bool
THTTPCookies_Initialize(THTTPCookies *self, slim_int in_max_total_cookies, slim_int in_max_cookies_per_domain,
						slim_int in_max_len_per_cookie, TDomainNameDB *in_domainname_db)

{
	SLIM_ENTER(THTTPCookies_Initialize);

	slim_memset(self, 0, sizeof(THTTPCookies));

	self->fFlag = SLIM_HTTPCOOKIES_DEFAULT_FLAG;
	self->fHead = slim_nil;
	self->fTail = slim_nil;

	THTTPCookies_SetMax(self, in_max_total_cookies, in_max_cookies_per_domain, in_max_len_per_cookie);

#ifdef SLIM_CONFIG_HTTP_COOKIE_DEBUG
	self->fDebugNotifyProc = slim_nil;
#endif
	SLIM_ASSERT(self->fHandleReceivedCookieProc == slim_nil);
	self->fTotalCookiesLen = 0;
	self->fMaxTotalCookiesLen = -1;
	self->fDomainNameDB = in_domainname_db;
	self->fAllowProtocols = slim_false;
	return slim_true;
}

void
THTTPCookies_Finalize(THTTPCookies *self)
{
	SLIM_ENTER(THTTPCookies_Finalize);

	THTTPCookies_MakeEmpty(self);
}


void
THTTPCookies_SetAllowCookieProtocols(THTTPCookies *self, slim_bool in_allow_cookies){
	if(in_allow_cookies){
		self->fAllowProtocols = slim_true;
	}
	else{
		self->fAllowProtocols = slim_false;
	}
}


void
THTTPCookies_SetMax(THTTPCookies *self, slim_int in_max_total_cookies, slim_int in_max_cookies_per_domain,
					slim_int in_max_len_per_cookie)
{
	SLIM_ASSERT(in_max_total_cookies > 0);		/* As for Netscape, 300. */
	SLIM_ASSERT(in_max_cookies_per_domain > 0);	/* As for Netscape, 20. */
	SLIM_ASSERT(in_max_len_per_cookie > 0);		/* As for Netscape, 4096. */

	self->fMaxTotalCookies = in_max_total_cookies;
	self->fMaxCookiesPerDomain = in_max_cookies_per_domain;
	self->fMaxLenPerCookie = in_max_len_per_cookie;
}

void
THTTPCookies_SetMaxTotalCookiesLen(THTTPCookies *self, slim_int in_max_len)
{
	THTTPCookieEntry tmp_entry;
	if (in_max_len >= 0) {
		while (self->fTotalCookiesLen > in_max_len && self->fHead != slim_nil) {
			tmp_entry = self->fHead;
			THTTPCookies_RemoveEntry(self, tmp_entry);
			THTTPCookies_DeleteEntry(self, tmp_entry);
		}
	}
	self->fMaxTotalCookiesLen = in_max_len;
}

/* returns SLIM_E_OK, SLIM_E_NOMEM and
   SLIM_E_INVAL = does not set cookie because of other reason except for no memory
   This function also is called when the cookie is not acceptable, e.g.
   for example namelen + valuelen > fMaxLenPerCookie. This check is done
   inside THTTPCookies_AddCookie. */
slim_int
THTTPCookies_Default_HandleReceivedCookie(THTTPCookies *self, THTTPCookie *inout_cookie, slim_time *in_cur_time)
{
	slim_bool remove_dot, need_dot;
	slim_int err;

	remove_dot = ((self->fFlag & SLIM_HTTPCOOKIES_STRICT_DOMAIN) == SLIM_FLAG_NONE);
	need_dot = ((self->fFlag & SLIM_HTTPCOOKIES_ALLOW_NONLEADDOT_DOMAIN) == SLIM_FLAG_NONE);

	err = THTTPCookie_IsValid(self, inout_cookie, remove_dot, need_dot);
	if (err != SLIM_E_OK) return SLIM_E_INVAL;
	err = THTTPCookies_ComplementCookie(self, inout_cookie, in_cur_time);
	if (err != SLIM_E_OK) return err;
	err = THTTPCookies_AddCookie(self, inout_cookie, in_cur_time);
	return err;
}

/*
* slim_true: cookie valid for Dom
* slim_false: cookie invalid for Dom
*
* Judge  in_cookie invalid in one of the cases below:
*	a) Cookie has "httponly" flag
*	b) Same cookie(domain, path and name) with "httponly" flag already exists.
*/
static slim_bool
THTTPCookies_CheckValidForDOMX(THTTPCookies *self, THTTPCookie *in_cookie)
{
	THTTPCookieEntry tmp_entry, next_entry;
	iTHTTPCookieEntry *itmp_entry;
	slim_char *tmp_name, *tmp_domain, *tmp_path;
	slim_int tmp_namelen, tmp_domainlen, tmp_pathlen;
	slim_bool result;

	result = slim_true;
	/* Can not set httponly cookie by dom */
	if ((in_cookie->fFlag & SLIM_HTTPCOOKIE_IS_HTTPONLY) != SLIM_FLAG_NONE) {
		return slim_false;
	}

	tmp_entry = self->fHead;
	while (tmp_entry != slim_nil) {
		itmp_entry = THTTPCookieEntry_Lock(tmp_entry);
		next_entry = itmp_entry->fNext;

		tmp_domain = iTHTTPCookieEntry_LockDomain(itmp_entry);
		tmp_domainlen = iTHTTPCookieEntry_DomainLength(itmp_entry);
		if (slim_ss_istreq_ss(in_cookie->fDomain.s, in_cookie->fDomain.len, tmp_domain, tmp_domainlen)) {
			tmp_path = iTHTTPCookieEntry_LockPath(itmp_entry);
			tmp_pathlen = iTHTTPCookieEntry_PathLength(itmp_entry);
			if (slim_ss_streq_ss(in_cookie->fPath.s, in_cookie->fPath.len, tmp_path, tmp_pathlen)) {
				tmp_name = iTHTTPCookieEntry_LockName(itmp_entry);
				tmp_namelen = iTHTTPCookieEntry_NameLength(itmp_entry);
				if (slim_ss_streq_ss(in_cookie->fName.s, in_cookie->fName.len, tmp_name, tmp_namelen)) {
					if ((itmp_entry->fFlag & SLIM_HTTPCOOKIE_IS_HTTPONLY) != SLIM_FLAG_NONE){
						/* Can not rewrite existing httponly cookie by dom */
						result = slim_false;
					} else {
						/* OK, Could rewrite */
						result = slim_true;
					}
					iTHTTPCookieEntry_UnlockName(itmp_entry);
					iTHTTPCookieEntry_UnlockPath(itmp_entry);
					iTHTTPCookieEntry_UnlockDomain(itmp_entry);
					THTTPCookieEntry_Unlock(tmp_entry);
					break; /* get out of top level while loop. */
				}
				iTHTTPCookieEntry_UnlockName(itmp_entry);
			}
			iTHTTPCookieEntry_UnlockPath(itmp_entry);
		}
		iTHTTPCookieEntry_UnlockDomain(itmp_entry);
		THTTPCookieEntry_Unlock(tmp_entry);

		tmp_entry = next_entry;
	}

	return result;
}

static slim_bool
THTTPCookies_CheckValidForDOM(THTTPCookies *self, THTTPCookie *in_cookie)
{
	slim_bool remove_dot, need_dot;
	slim_int err;

	remove_dot = ((self->fFlag & SLIM_HTTPCOOKIES_STRICT_DOMAIN) == SLIM_FLAG_NONE);
	need_dot = ((self->fFlag & SLIM_HTTPCOOKIES_ALLOW_NONLEADDOT_DOMAIN) == SLIM_FLAG_NONE);

	err = THTTPCookie_IsValid(self, in_cookie, remove_dot, need_dot);
	if (err != SLIM_E_OK) {
		return slim_false;
	}
	err = THTTPCookies_ComplementCookie(self, in_cookie, slim_nil);
	if (err != SLIM_E_OK) {
		return slim_false;
	}

	return THTTPCookies_CheckValidForDOMX(self, in_cookie);
}


slim_bool
THTTPCookies_IsProtocolValid(TURLString in_url, slim_bool in_expand_protcols)
{
	slim_bool isValid = slim_false;
	
	/* default check */
	if (TURLString_IsHTTP(in_url) || TURLString_IsHTTPS(in_url)){
		isValid = slim_true;
	}		

	/* additional protocol support */
	if(in_expand_protcols && !isValid){
		if (TURLString_IsDVB(in_url) || TURLString_IsFILE(in_url)){
			isValid = slim_true;
		}				

		
	}
	return isValid;
}


slim_int
THTTPCookies_PreSetDOMCookie(THTTPCookies *self, TURLString in_url, slim_char *in_header, slim_int in_headerlen, TString *out_str)
{
	slim_int poll;
	slim_char *url_str;
	slim_int url_len;
	slim_int off;
	slim_split_ss host, path;
	slim_time dummy_time, *dummy_time_ptr;
	THTTPCookieParser parser;
	THTTPCookie cookie;
	TStringFormatCookie fmt_cookie;
	slim_bool isValidProtocol = slim_false;


	SLIM_ASSERT(out_str != slim_nil);
	*out_str = String_NewCS(SLIM_T(""));
	if (*out_str == slim_nil) {
		return SLIM_E_NOMEM;
	}

	if(self == slim_nil){
		return SLIM_E_INVAL;
	}

	isValidProtocol = THTTPCookies_IsProtocolValid(in_url, self->fAllowProtocols);

	if(!isValidProtocol)
		return SLIM_E_OK;


	url_str = TURLString_Lock(in_url);
	url_len = TURLString_Length(in_url);

	HTTPCookie_HostPath(url_str, url_len, &host, &path);

	if (slim_time_currenttime(&dummy_time)) {
		dummy_time_ptr = &dummy_time;
	} else {
		dummy_time_ptr = slim_nil;
	}

	TString_StartFormat(*out_str, &fmt_cookie);
	off = 0;

	THTTPCookieParser_Initialize(&parser, in_header, in_headerlen, dummy_time_ptr, self->fFlag);
	for (;;) {
		THTTPCookie_Initialize(&cookie, &host, &path);
		poll = THTTPCookieParser_Parse(&parser, &cookie);
		if (poll == SLIM_POLL_ERROR) {
			/* Ignore error */
			break;
		}
		
		if (THTTPCookies_CheckValidForDOM(self, &cookie)) {
			/* cookie pass pre check, reserve it */
			TString_FormatSS(*out_str, &fmt_cookie, in_header + off,  parser.fSS[0].s - (in_header + off));
		}
		off = parser.fSS[0].s - in_header;

		THTTPCookie_Finalize(&cookie);
		if (poll == SLIM_POLL_DONE) {
			break;
		}
	}
	TString_EndFormat(*out_str, &fmt_cookie);
	THTTPCookieParser_Finalize(&parser);

	TURLString_Unlock(in_url);

	return SLIM_E_OK;
}

/* returns SLIM_E_OK, SLIM_E_NOMEM and
   SLIM_E_INVAL = does not set cookie because of other reason except for no memory
*/
slim_int
THTTPCookies_SetCookieX(THTTPCookies *self, TURLString in_url, slim_char *in_header, slim_int in_headerlen)
{
	slim_int poll, err, i;
	slim_char *url_str;
	slim_int url_len;
	slim_split_ss host, path;
	slim_time cur_time, *cur_time_ptr;
	THTTPCookieParser parser;
	THTTPCookie cookie;
	slim_bool isValidProtocol = slim_false;


	SLIM_ENTER(THTTPCookies_SetCookieX);

	/* check control code (0x00-0x08, 0x0A-0x1F and 0x7F) and 2byte char */
	for (i = 0; i < in_headerlen; i++) {
		if ((in_header[i] < 0x20 && in_header[i] != 0x09) || (0x7E < in_header[i])) {
			return SLIM_E_OK;
		}
	}

	if(self == slim_nil){
		return SLIM_E_INVAL;
	}

	isValidProtocol = THTTPCookies_IsProtocolValid(in_url, self->fAllowProtocols);

	if(!isValidProtocol)
		return SLIM_E_OK;


	url_str = TURLString_Lock(in_url);
	url_len = TURLString_Length(in_url);

	HTTPCookie_HostPath(url_str, url_len, &host, &path);

	err = SLIM_E_OK;

	if (slim_time_currenttime(&cur_time)) {
		cur_time_ptr = &cur_time;
	} else {
		cur_time_ptr = slim_nil;
	}

	THTTPCookieParser_Initialize(&parser, in_header, in_headerlen, cur_time_ptr, self->fFlag);
	for (;;) {
		THTTPCookie_Initialize(&cookie, &host, &path);
		poll = THTTPCookieParser_Parse(&parser, &cookie);
		if (poll == SLIM_POLL_ERROR) {
			/* Ignore error */
			err = SLIM_E_OK;
			break;
		}
		if (self->fHandleReceivedCookieProc != slim_nil) {
			err = self->fHandleReceivedCookieProc(self, &cookie, cur_time_ptr, self->fHandleReceivedCookieAux);
		} else {
			err = THTTPCookies_Default_HandleReceivedCookie(self, &cookie, cur_time_ptr);
		}
		SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_NOMEM || err == SLIM_E_INVAL);
		THTTPCookie_Finalize(&cookie);
		if (err == SLIM_E_NOMEM || poll == SLIM_POLL_DONE) {
			break;
		}
	}
	THTTPCookieParser_Finalize(&parser);

	TURLString_Unlock(in_url);

	return (err == SLIM_E_NOMEM ? SLIM_E_NOMEM : SLIM_E_OK);
}

slim_int
THTTPCookies_SetCookie(THTTPCookies *self, TURLString in_url, slim_char *in_header, slim_int in_headerlen)
{
#ifdef STB_PATCHES_CISCO_CUSTOM_COOKIE_HANDLING
	
	TString		tStr = slim_nil;
	slim_int	len = 0;
	slim_int	filehandle = -1;
	slim_byte*	buf;
	slim_int	iToWrite = 0;
	slim_int	iPartWritten = 0;
	slim_char*	filename = SLIM_T("nf_cookies_tmp.txt");
	slim_int ret;
	iTHTTPCookieEntry*	ientry;
	slim_time tmp_time = {0}; 
#endif /*STB_PATCHES_CISCO_CUSTOM_COOKIE_HANDLING*/	
	
	SLIM_ENTER(THTTPCookies_SetCookie);
	
	switch (self->fCookieMode) {
	case SLIM_HTTP_COOKIE_NOTIFY_BEFORE_SET:
		/* ask user before set */
		if (self->fCookieCallback)
			if (!(*self->fCookieCallback)(self, in_url, in_header, in_headerlen, self->fCookieAux))
				return SLIM_E_GENERIC;
		return SLIM_E_OK;
	case SLIM_HTTP_COOKIE_ALWAYS_SET:
		/* always set */
		return THTTPCookies_SetCookieX(self, in_url, in_header, in_headerlen);
#ifdef STB_PATCHES_CISCO_CUSTOM_COOKIE_HANDLING
		ret = THTTPCookies_SetCookieX(self, in_url, in_header, in_headerlen);				  
		ientry = THTTPCookieEntry_Lock(self->fTail);

		if(slim_time_cmp_equal(&ientry->fExpires,&tmp_time)){
			tStr = THTTPCookies_SaveEntries(self, &len);
			if (tStr)
			{
				slimFileDeletePeer(filename);
				
				if (len > 0)
				{
					filehandle = slimFileOpenPeer(filename, SLIM_STREAM_WRITE |
						SLIM_STREAM_CREATE);
					
					if (filehandle != -1)
					{
						buf = (slim_byte *)TString_Lock(tStr);
						
						while (iToWrite < len)
						{
							iPartWritten = slimFileWritePeer(filehandle, &buf[iToWrite],
								len-iToWrite);
							
							/* An error occured... may be disc is full */
							if (iPartWritten < 0)
							{
								break;
							}
							iToWrite += iPartWritten;  
						}
					}
					slimFileClosePeer(filehandle);
					TString_Unlock(tStr);
				}

				TString_Delete(tStr);
			}
		}
		THTTPCookieEntry_Unlock(self->fTail);
		return ret ;
#else
		return THTTPCookies_SetCookieX(self, in_url, in_header, in_headerlen);
#endif /*STB_PATCHES_CISCO_CUSTOM_COOKIE_HANDLING*/	

	default:
		return SLIM_E_OK;
	}
}

TString
THTTPCookies_MakeCookiesString(THTTPCookies *self, slim_char *in_url, slim_int in_urllen, slim_bool in_secure,
							   slim_int *out_len, slim_bool in_script)
{
	slim_split_ss url_host, url_path;
	THTTPCookieEntry entry, next;
	iTHTTPCookieEntry *ientry;
	slim_char *domain, *path, *name, *value;
	slim_int domainlen, pathlen, namelen, valuelen;
	slim_time present_time;
	slim_bool time_valid, remove_dot, secure_entry;
	slim_vhandle entry_array_h;
	THTTPCookieEntry *entry_array_p;
	slim_int entry_array_items;
	slim_int i, j, m, n;
	TString result_string;
	TStringFormatCookie result_format;
	slim_int slen;
	slim_int flag = SLIM_FLAG_NONE;	/* default: netscape cookie */

	SLIM_ENTER(THTTPCookies_MakeCookiesString);

	entry_array_h = slim_nil;
	result_string = slim_nil;
	remove_dot = ((self->fFlag & SLIM_HTTPCOOKIES_STRICT_DOMAIN) == SLIM_FLAG_NONE);

	HTTPCookie_HostPath(in_url, in_urllen, &url_host, &url_path);

	SLIM_FROM_PUSH(SLIM_HTTP_FROM_COOKIES);
	entry_array_h = slim_vhandle_alloc(0);
	SLIM_FROM_POP();
	if (entry_array_h == slim_nil) {
		goto escape0; /* FAILD : out of memory. */
	}
	entry_array_items = 0;

	time_valid = slim_time_currenttime(&present_time);
	entry = self->fHead;
	while (entry != slim_nil) {
		ientry = THTTPCookieEntry_Lock(entry);
		next = ientry->fNext;
		if (time_valid && (ientry->fFlag & SLIM_HTTPCOOKIE_VALID_EXPIRES) != 0 &&
				slim_time_cmp_less_than(&ientry->fExpires, &present_time)) {
			/* delete entry which has already done expire. */
			THTTPCookieEntry_Unlock(entry);
			THTTPCookies_RemoveEntry(self, entry);
			THTTPCookies_DeleteEntry(self, entry);
		} else {
			domain = iTHTTPCookieEntry_LockDomain(ientry);
			domainlen = iTHTTPCookieEntry_DomainLength(ientry);
			if (HTTPCookie_IsHostWithinDomain(domain, domainlen, url_host.s, url_host.len, remove_dot)) {
				path = iTHTTPCookieEntry_LockPath(ientry);
				pathlen = iTHTTPCookieEntry_PathLength(ientry);
				if (pathlen == url_path.len ||
					(pathlen < url_path.len && (path[pathlen - 1] == SLIM_C('/') || url_path.s[pathlen] == SLIM_C('/')))) {
					if (slim_ss_streq_ss(path, pathlen, url_path.s, pathlen)) {
						if ((ientry->fFlag & SLIM_HTTPCOOKIE_IS_SECURE) == SLIM_FLAG_NONE) {
							secure_entry = slim_false;
						} else {
							secure_entry = slim_true;
						}
						if ((secure_entry && in_secure) || !secure_entry) {
							if (in_script && ((ientry->fFlag & SLIM_HTTPCOOKIE_IS_HTTPONLY) != SLIM_FLAG_NONE)) {
								secure_entry = slim_true; /* set httponly. NOT create cookie string*/
							} else {
								secure_entry = slim_false;
							}
							if (!secure_entry) {
								if (!slim_vhandle_realloc(entry_array_h, sizeof(THTTPCookieEntry) * (entry_array_items + 1))) {
									iTHTTPCookieEntry_UnlockPath(ientry);
									iTHTTPCookieEntry_UnlockDomain(ientry);
									THTTPCookieEntry_Unlock(entry);
									goto escape0; /* FAILD : out of memory. */
								}
								entry_array_p = (THTTPCookieEntry *)slim_vhandle_locate(entry_array_h);
								*(entry_array_p + entry_array_items) = entry;
								slim_vhandle_unlocate(entry_array_h);
								entry_array_items++;
								flag |= (ientry->fFlag & SLIM_HTTPCOOKIE_VERSION_MASK);
							}
						}
					}
				}
				iTHTTPCookieEntry_UnlockPath(ientry);
			}
			iTHTTPCookieEntry_UnlockDomain(ientry);
			THTTPCookieEntry_Unlock(entry);
		}
		entry = next;
	}

	if (entry_array_items == 0) {
		goto escape0; /* SUCCEEDED : there is no cookie that matches in_url. */
	}

	entry_array_p = (THTTPCookieEntry *)slim_vhandle_lock(entry_array_h);

	/*	"http://www.netscape.com/newsref/std/cookie_spec.html" states as follows.

			When sending cookies to a server, all cookies with a more specific path mapping
			should be sent before cookies with less specific path mappings.
			For example, a cookie "name1=foo" with a path mapping of "/" should be sent
			after a cookie "name1=foo2" with a path mapping of "/bar" if they are both to be sent.

		Used sort algorithm is INSERTION SORT.
		Though generally it is late, it isn't thought a problem very much. Because, for the following reason.

			* There are not many entries to send usually. At most, 3 or 4?

			* If it lines up to a certain extent, INSERTION SORT is high speed comparatively.
			  The result sorted according to the length of path is held by the sort according to least-recently-used.
			  Therefore, it will keep lining up for a while to a certain extent. */

	for (i = 1; i < entry_array_items; i++) {
		entry = entry_array_p[i];
		ientry = THTTPCookieEntry_Locate(entry);
		m = iTHTTPCookieEntry_PathLength(ientry);
		THTTPCookieEntry_Unlocate(entry);
		for (j = i - 1; j >= 0; j--) {
			ientry = THTTPCookieEntry_Locate(entry_array_p[j]);
			n = iTHTTPCookieEntry_PathLength(ientry);
			THTTPCookieEntry_Unlocate(entry_array_p[j]);
			if (n >= m) {
				break;
			}
			entry_array_p[j + 1] = entry_array_p[j];
		}
		entry_array_p[j + 1] = entry;
	}

	SLIM_FROM_PUSH(SLIM_HTTP_FROM_COOKIES);
	result_string = String_NewSS(slim_nil, 0);
	SLIM_FROM_POP();
	if (result_string == slim_nil) {
		goto escape1; /* FAILD : out of memory. */
	}
	TString_ContinueFormat(result_string, &result_format, 0);
	if ((flag & SLIM_HTTPCOOKIE_RFC2109_COOKIE) != 0) {
		if (!TString_FormatSS(result_string, &result_format, SLIM_T("$Version=\"1\"; "), 14)) {
			TString_EndFormat(result_string, &result_format);
			goto escape1;
		}
	}
	for (i = 0; i < entry_array_items; i++) {
		/* sort according to least-recently-used */
		THTTPCookies_RemoveEntry(self, entry_array_p[i]);
		THTTPCookies_AppendEntry(self, entry_array_p[i]);

		ientry = THTTPCookieEntry_Lock(entry_array_p[i]);
		name = iTHTTPCookieEntry_LockName(ientry);
		value = iTHTTPCookieEntry_LockValue(ientry);
		domain = iTHTTPCookieEntry_LockDomain(ientry);
		path = iTHTTPCookieEntry_LockPath(ientry);
		namelen = iTHTTPCookieEntry_NameLength(ientry);
		valuelen = iTHTTPCookieEntry_ValueLength(ientry);
		domainlen = iTHTTPCookieEntry_DomainLength(ientry);
		pathlen = iTHTTPCookieEntry_PathLength(ientry);
		flag = ientry->fFlag;
		if (i != 0) { /* This means not to be first. */
			if (!TString_FormatSS(result_string, &result_format, SLIM_T("; "), 2)) {
				goto escape2; /* FAILD : out of memory. */
			}
		}
		if (!TString_FormatSS(result_string, &result_format, name, namelen)) {
			goto escape2; /* FAILD : out of memory. */
		}
		if (!TString_FormatChar(result_string, &result_format, SLIM_C('='))) {
			goto escape2; /* FAILD : out of memory. */
		}
		if (!TString_FormatSS(result_string, &result_format, value, valuelen)) {
			goto escape2; /* FAILD : out of memory. */
		}
		if ((flag & SLIM_HTTPCOOKIE_RFC2109_COOKIE) != 0) {
			if ((flag & SLIM_HTTPCOOKIE_PATH_SPECIFIED) != 0) {
				if (!TString_FormatSS(result_string, &result_format, SLIM_T("; "), 2)) {
					goto escape2; /* FAILD : out of memory. */
				}
				if (!TString_FormatSS(result_string, &result_format, SLIM_T("$Path=\""), 7)) {
					goto escape2; /* FAILD : out of memory. */
				}
				if (!TString_FormatSS(result_string, &result_format, path, pathlen)) {
					goto escape2; /* FAILD : out of memory. */
				}
				if (!TString_FormatChar(result_string, &result_format, SLIM_C('\"'))) {
					goto escape2; /* FAILD : out of memory. */
				}
			}
			if ((flag & SLIM_HTTPCOOKIE_DOMAIN_SPECIFIED) != 0) {
				if (!TString_FormatSS(result_string, &result_format, SLIM_T("; "), 2)) {
					goto escape2; /* FAILD : out of memory. */
				}
				if (!TString_FormatSS(result_string, &result_format, SLIM_T("$Domain=\""), 9)) {
					goto escape2; /* FAILD : out of memory. */
				}
				if (!TString_FormatSS(result_string, &result_format, domain, domainlen)) {
					goto escape2; /* FAILD : out of memory. */
				}
				if (!TString_FormatChar(result_string, &result_format, SLIM_C('\"'))) {
					goto escape2; /* FAILD : out of memory. */
				}
			}
		}
		iTHTTPCookieEntry_UnlockPath(ientry);
		iTHTTPCookieEntry_UnlockDomain(ientry);
		iTHTTPCookieEntry_UnlockValue(ientry);
		iTHTTPCookieEntry_UnlockName(ientry);
		THTTPCookieEntry_Unlock(entry_array_p[i]);
	}
	slen = TString_EndFormat(result_string, &result_format);

	slim_vhandle_unlock(entry_array_h);
	slim_vhandle_free(entry_array_h);
	if (out_len != slim_nil) {
		*out_len = slen;
	}
	return result_string; /* SUCCEEDED : there are cookies that matches in_url. */

escape2:
	iTHTTPCookieEntry_UnlockPath(ientry);
	iTHTTPCookieEntry_UnlockDomain(ientry);
	iTHTTPCookieEntry_UnlockValue(ientry);
	iTHTTPCookieEntry_UnlockName(ientry);
	THTTPCookieEntry_Unlock(entry_array_p[i]);
	TString_EndFormat(result_string, &result_format);
escape1:
	slim_vhandle_unlock(entry_array_h);
escape0:
	if (entry_array_h != slim_nil) {
		slim_vhandle_free(entry_array_h);
	}
	if (result_string != slim_nil) {
		TString_Delete(result_string);
	}
	if (out_len != slim_nil) {
		*out_len = 0;
	}
	return slim_nil;
}

static slim_int
THTTPCookies_SerializeEntry(THTTPCookies *self, slim_time *in_time, THTTPCookieEntry *inout_entry,
							TString *out_string)
{
	slim_time expires;
	slim_date date;
	slim_int flag;
	slim_char *time_format;
	slim_char s[32];	/* you have to change the size if you change time_format. */
	slim_int slen;
	slim_char *domain, *path, *name, *value;
	slim_int domainlen, pathlen, namelen, valuelen;
	TString string;
	TStringFormatCookie format_cookie;
	THTTPCookieEntry entry;
	iTHTTPCookieEntry *ientry;

	SLIM_ASSERT(inout_entry != slim_nil);
	SLIM_ASSERT(out_string != slim_nil);

	*out_string = slim_nil;

	time_format = SLIM_T("%d %b %Y %H:%M:%S GMT"); /* rfc1123 HTTP format w/o week-day. 24bytes. */
	string = slim_nil;

	entry = *inout_entry;

	ientry = THTTPCookieEntry_Lock(entry);

	name = iTHTTPCookieEntry_LockName(ientry);
	value = iTHTTPCookieEntry_LockValue(ientry);
	domain = iTHTTPCookieEntry_LockDomain(ientry);
	path = iTHTTPCookieEntry_LockPath(ientry);

	namelen = iTHTTPCookieEntry_NameLength(ientry);
	valuelen = iTHTTPCookieEntry_ValueLength(ientry);
	domainlen = iTHTTPCookieEntry_DomainLength(ientry);
	pathlen = iTHTTPCookieEntry_PathLength(ientry);
	expires = ientry->fExpires;
	flag = ientry->fFlag;

	/* 	the entry which doesn't have expires and the entry which has already done expire are excluded. */
#ifdef STB_PATCHES_CISCO_CUSTOM_COOKIE_HANDLING
	if (1) {
#else
	if ((flag & SLIM_HTTPCOOKIE_VALID_EXPIRES) != 0 &&
		(in_time == slim_nil || slim_time_cmp_less_than(in_time, &expires))) {
#endif
		SLIM_FROM_PUSH(SLIM_HTTP_FROM_COOKIES);
		string = String_NewSS(slim_nil, 0);
		SLIM_FROM_POP();
		if (string == slim_nil) {
			goto error_exit;
		}

		TString_ContinueFormat(string, &format_cookie, 0);
		if (!TString_FormatSS(string, &format_cookie, domain, domainlen)) {
			goto error_exit;
		}
		if (!TString_FormatChar(string, &format_cookie, SLIM_C('\t'))) {
			goto error_exit;
		}
		if (!TString_FormatSS(string, &format_cookie, path, pathlen)) {
			goto error_exit;
		}
		if (!TString_FormatChar(string, &format_cookie, SLIM_C('\t'))) {
			goto error_exit;
		}
		if (!TString_FormatInt(string, &format_cookie, flag)) {
			goto error_exit;
		}
		if (!TString_FormatChar(string, &format_cookie, SLIM_C('\t'))) {
			goto error_exit;
		}
		slim_time_utcdate(&expires, &date);
		slen = slim_time_format(s, 32, time_format, &date);
		SLIM_ASSERT(slen <= 32);
		if (!TString_FormatSS(string, &format_cookie, s, slen)) {
			goto error_exit;
		}
		if (!TString_FormatChar(string, &format_cookie, SLIM_C('\t'))) {
			goto error_exit;
		}
		if (!TString_FormatSS(string, &format_cookie, name, namelen)) {
			goto error_exit;
		}
		if (!TString_FormatChar(string, &format_cookie, SLIM_C('\t'))) {
			goto error_exit;
		}
		if (!TString_FormatSS(string, &format_cookie, value, valuelen)) {
			goto error_exit;
		}
		if (!TString_FormatChar(string, &format_cookie, SLIM_C('\n'))) {
			goto error_exit;
		}
		TString_EndFormat(string, &format_cookie);

		*out_string = string;
	}

	iTHTTPCookieEntry_UnlockPath(ientry);
	iTHTTPCookieEntry_UnlockDomain(ientry);
	iTHTTPCookieEntry_UnlockValue(ientry);
	iTHTTPCookieEntry_UnlockName(ientry);

	*inout_entry = ientry->fNext;

	THTTPCookieEntry_Unlock(entry);

	return SLIM_E_OK;

error_exit:
	if (string != slim_nil) {
		TString_EndFormat(string, &format_cookie);
		TString_Delete(string);
	}
	
	iTHTTPCookieEntry_UnlockPath(ientry);
	iTHTTPCookieEntry_UnlockDomain(ientry);
	iTHTTPCookieEntry_UnlockValue(ientry);
	iTHTTPCookieEntry_UnlockName(ientry);
	THTTPCookieEntry_Unlock(entry);

	return SLIM_E_NOMEM;
}

TString
THTTPCookies_SaveEntries(THTTPCookies *self, slim_int *out_len)
{
	slim_bool ok;
	slim_int result, len;
	slim_time time, *time_ptr;
	TString entry_string, result_string;
	TStringFormatCookie result_format;
	THTTPCookieEntry entry;

	SLIM_ENTER(THTTPCookies_SaveEntries);

	if (out_len != slim_nil) {
		*out_len = 0;
	}

	SLIM_FROM_PUSH(SLIM_HTTP_FROM_COOKIES);
	result_string = String_NewSS(slim_nil, 0);
	SLIM_FROM_POP();
	if (result_string == slim_nil) {
		return slim_nil;
	}

	if (slim_time_currenttime(&time)) {
		time_ptr = &time;
	} else {
		time_ptr = slim_nil;
	}

	TString_ContinueFormat(result_string, &result_format, 0);
	entry = self->fHead;
	while (entry != slim_nil) {
		result = THTTPCookies_SerializeEntry(self, time_ptr, &entry, &entry_string);
		if (result != SLIM_E_OK) {
			SLIM_ASSERT(entry_string == slim_nil);
			break;
		}
		if (entry_string != slim_nil) {
			ok = TString_FormatTS(result_string, &result_format, entry_string);
			TString_Delete(entry_string);
			if (!ok) {
				break;
			}
		}
	}
	len = TString_EndFormat(result_string, &result_format);

	if (out_len != slim_nil) {
		*out_len = len;
	}

	return result_string; /* do delete this TString on the call side. */
}

slim_bool
THTTPCookies_LoadEntries(THTTPCookies *self, slim_char *in_s, slim_int in_slen)
{
	slim_bool ok = slim_true;
	slim_int err;
	slim_split_ss ss[3];
	slim_time cur_time, *cur_time_ptr;
	THTTPCookie cookie;

	SLIM_ENTER(THTTPCookies_LoadEntries);

	if (in_slen == 0) {
		return slim_true;
	}

	THTTPCookie_Initialize(&cookie, slim_nil, slim_nil);

	if (slim_time_currenttime(&cur_time)) {
		cur_time_ptr = &cur_time;
	} else {
		cur_time_ptr = slim_nil;
	}

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_slen);
	while (slim_splboth_char(&ss[0], SLIM_C('\n'))) {
		ok = slim_splboth_char(&ss[1], SLIM_C('\t'));	/* url host */
		if (!ok)
			break;
		cookie.fURLHost = cookie.fDomain = ss[2];
		ok = slim_splboth_char(&ss[1], SLIM_C('\t'));	/* url path */
		if (!ok)
			break;
		cookie.fURLPath = cookie.fPath = ss[2];
		ok = slim_splboth_char(&ss[1], SLIM_C('\t'));	/* flag */
		if (!ok)
			break;
		cookie.fFlag = slim_ss_atoi(ss[2].s, ss[2].len, slim_nil, slim_nil);
		SLIM_ASSERT((cookie.fFlag & SLIM_HTTPCOOKIE_VALID_EXPIRES) != 0);
		ok = slim_splboth_char(&ss[1], SLIM_C('\t'));	/* expires */
		if (!ok)
			break;
		ok = slim_time_parse(ss[2].s, ss[2].len, SLIM_TIME_YEAR_CORRECT_DYNAMIC|SLIM_TIME_TMZ_CORRECT_GMT, &cookie.fExpires);
		if (!ok)
			break;
		/*	It doesn't have expire check here. Expires is checked only by HTTPCookie_AddCookie().
			Because, Cookie can be removed by using this function. */
		ok = slim_splboth_char(&ss[1], SLIM_C('\t'));	/* name and value */
		if (!ok)
			break;
		cookie.fName = ss[2];
		cookie.fValue = ss[1];

		/* ugh!: THTTPCookies_ComplementCookie overrides domain and path
		   after fHandleReceivedCookie modifies it.
		   this THTTPCookies_ComplementCookie should be removed after
		   we check if it can really be done. */
		err = THTTPCookies_ComplementCookie(self, &cookie, cur_time_ptr);
		if (err == SLIM_E_OK)
			err = THTTPCookies_AddCookie(self, &cookie, cur_time_ptr);
		if (err == SLIM_E_NOMEM) {
			ok = slim_false;
			break;
		}
	}
	THTTPCookie_Finalize(&cookie);
	return ok;
}

void
THTTPCookies_MakeEmpty(THTTPCookies *self)
{
	THTTPCookieEntry entry;

	SLIM_ENTER(THTTPCookies_MakeEmpty);

	while (self->fHead != slim_nil) {
		entry = self->fHead;
		THTTPCookies_RemoveEntry(self, entry);
		THTTPCookies_DeleteEntry(self, entry);
	}
}

/*
This utility function is size limitter of saved-entries string.

Usage:
	s = THTTPCookies_SaveEntries(self, &n);
	if (s != slim_nil) {
		p = TString_Locate(s);
		HTTPCookies_LimitSizeSavedEntries(size, &p, &n);
		xxxWriteFile(desc, p, n); // in this case, must be locate-safe
		TString_Unlocate(s);
	}
*/
slim_bool
HTTPCookies_LimitSizeSavedEntries(slim_int in_limit, slim_char **inout_s, slim_int *inout_len)
{
	slim_split_ss ss[2];

	SLIM_ENTER(HTTPCookies_LimitSizeSavedEntries);

	SLIM_SPLIT_SS_SET(ss[0], *inout_s, *inout_len);
	if (in_limit < 0 || in_limit >= ss[0].len) {
		return slim_false;
	}
	while (slim_splafter_char(&ss[0], SLIM_C('\n'))) {
		if (in_limit >= ss[0].len) {
			break;
		}
	}
	*inout_s = ss[0].s;
	*inout_len = ss[0].len;
	return slim_true;
}

#ifdef SLIM_CONFIG_HTTP_COOKIE_DEBUG
SLIM_API void
THTTPCookies_SetDebugNotifyProc(THTTPCookies *self, THTTPCookiesDebugNotifyProc in_proc, slim_opaque in_aux)
{
	self->fDebugNotifyProc = in_proc;
	self->fDebugNotifyAux = in_aux;
}

SLIM_API iTHTTPCookieEntry *
THTTPCookies_Debug_LockEntry(THTTPCookies *self, THTTPCookieEntry in_entry)
{
	SLIM_ASSERT(in_entry != slim_nil);

	return THTTPCookieEntry_Lock(in_entry);
}

SLIM_API void
THTTPCookies_Debug_UnlockEntry(THTTPCookies *self, THTTPCookieEntry in_entry)
{
	SLIM_ASSERT(in_entry != slim_nil);

	THTTPCookieEntry_Unlock(in_entry);
}

SLIM_API void
THTTPCookies_Debug_DeleteCookieEntry(THTTPCookies *self, THTTPCookieEntry in_entry)
{
	THTTPCookies_RemoveEntry(self, in_entry);
	THTTPCookies_DeleteEntry(self, in_entry);
}
#endif

#endif /* SLIM_CONFIG_USE_HTTP */
