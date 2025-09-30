/*
	nf_autocruise.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libnf.h>

/* hash */

static slim_opaque
WWWCruiserHost_GetHashKey(void *in_located_item)
{
	SLIM_ENTER(WWWCruiserHost_GetHashKey);

	return (slim_opaque)((TWWWCruiserHost *)in_located_item)->fHost;
}

static slim_int
WWWCruiserHost_ItemHash(slim_opaque in_key_coll, slim_opaque in_item_key)
{
	TString host;

	SLIM_ENTER(WWWCruiserHost_ItemHash);

	host = (TString)in_item_key;
	SLIM_ASSERT(host);
	return TString_Hash(host);
}

static slim_int
WWWCruiserHost_ExtHash(slim_opaque in_ext_key)
{
	slim_split_ss *ss;

	SLIM_ENTER(WWWCruiserHost_ExtHash);

	ss = (slim_split_ss *)in_ext_key;
	return slim_ss_hash(ss->s, ss->len);
}

static slim_bool
WWWCruiserHost_HashEqual(slim_opaque in_key_coll, slim_opaque in_item_key, slim_opaque in_ext_key, slim_int in_full_hash)
{
	slim_split_ss *ss;

	SLIM_ENTER(WWWCruiserHost_HashEqual);

	ss = (slim_split_ss *)in_ext_key;
	return TString_IEqualSS((TString)in_item_key, ss->s, ss->len);
}

static void *
WWWCruiserHost_HashLock(slim_opaque in_item_coll, slim_opaque in_item)
{
	SLIM_ENTER(WWWCruiserHost_HashLock);

	return TWWWCruiser_LocateHost((TWWWCruiser *)in_item_coll, (slim_pix)in_item);
}

static void
WWWCruiserHost_HashUnlock(slim_opaque in_item_coll, slim_opaque in_item)
{
	SLIM_ENTER(WWWCruiserHost_HashUnlock);

	TWWWCruiser_UnlocateHost((TWWWCruiser *)in_item_coll, (slim_pix)in_item);
}


static slim_opaque
WWWCruiserURL_GetHashKey(void *in_located_item)
{
	SLIM_ENTER(WWWCruiserURL_GetHashKey);

	return (slim_opaque)((TWWWCruiserURL *)in_located_item)->fURL;
}

static slim_int
WWWCruiserURL_ItemHash(slim_opaque in_key_coll, slim_opaque in_item_key)
{
	SLIM_ENTER(WWWCruiserURL_ItemHash);

	return TURLString_Hash((TURLString)in_item_key);
}

static slim_int
WWWCruiserURL_ExtHash(slim_opaque in_ext_key)
{
	SLIM_ENTER(WWWCruiserURL_ExtHash);

	return TURLString_Hash((TURLString)in_ext_key);
}

static slim_bool
WWWCruiserURL_HashEqual(slim_opaque in_key_coll, slim_opaque in_item_key, slim_opaque in_ext_key, slim_int in_full_hash)
{
	SLIM_ENTER(WWWCruiserURL_HashEqual);

	return TURLString_EqualUS((TURLString)in_item_key, (TURLString)in_ext_key);
}

static void *
WWWCruiserURL_HashLock(slim_opaque in_item_coll, slim_opaque in_item)
{
	SLIM_ENTER(WWWCruiserURL_HashLock);

	return TWWWCruiser_LocateURL((TWWWCruiser *)in_item_coll, (slim_pix)in_item);
}

static void
WWWCruiserURL_HashUnlock(slim_opaque in_item_coll, slim_opaque in_item)
{
	SLIM_ENTER(WWWCruiserURL_HashUnlock);

	TWWWCruiser_UnlocateURL((TWWWCruiser *)in_item_coll, (slim_pix)in_item);
}


/* private */

static void
TWWWCruiser_TidyEntry(TWWWCruiser *self, slim_pix in_entry_pix)
{
	TWWWCruiserEntry *entry;

	SLIM_ENTER(TWWWCruiser_TidyEntry);

	entry = TWWWCruiser_LocateEntry(self, in_entry_pix);
	if (entry->fURL)
		TURLString_Delete(entry->fURL);
	entry->fURL = slim_nil;	/* for safety */
	TWWWCruiser_UnlocateEntry(self, in_entry_pix);
}

static void
TWWWCruiser_TidyItem(TWWWCruiser *self, slim_pix in_item_pix)
{
	TWWWCruiserItem *item;

	SLIM_ENTER(TWWWCruiser_TidyItem);

	item = TWWWCruiser_LocateItem(self, in_item_pix);
	if (item->fURL)
		TURLString_Delete(item->fURL);
	if (item->fReferer)
		TURLString_Delete(item->fReferer);
	item->fURL = slim_nil;	/* for safety */
	item->fReferer = slim_nil;	/* for safety */
	TWWWCruiser_UnlocateItem(self, in_item_pix);
}

static void
TWWWCruiser_TidyHost(TWWWCruiser *self, slim_pix in_host_pix)
{
	TWWWCruiserHost *host;

	SLIM_ENTER(TWWWCruiser_TidyHost);

	THash_Remove1(&self->fACLHash, (slim_opaque)in_host_pix);
	host = TWWWCruiser_LocateHost(self, in_host_pix);
	if (host->fHost)
		TString_Delete(host->fHost);
	host->fHost = slim_nil;	/* for safety */
	TWWWCruiser_UnlocateHost(self, in_host_pix);
}

static void
TWWWCruiser_TidyPath(TWWWCruiser *self, slim_pix in_path_pix)
{
	TWWWCruiserPath *path;

	SLIM_ENTER(TWWWCruiser_TidyPath);

	path = TWWWCruiser_LocatePath(self, in_path_pix);
	if (path->fPath)
		TFixedString_Delete(path->fPath);
	path->fPath = slim_nil;	/* for safety */
	TWWWCruiser_UnlocatePath(self, in_path_pix);
}

static void
TWWWCruiser_TidyURL(TWWWCruiser *self, slim_pix in_url_pix)
{
	TWWWCruiserURL *url;

	SLIM_ENTER(TWWWCruiser_TidyURL);

	THash_Remove1(&self->fURLHash, (slim_opaque)in_url_pix);
	url = TWWWCruiser_LocateURL(self, in_url_pix);
	if (url->fURL)
		TURLString_Delete(url->fURL);
	url->fURL = slim_nil;	/* for safety */
	TWWWCruiser_UnlocateURL(self, in_url_pix);
}

static void
TWWWCruiser_MakeEmptyACL(TWWWCruiser *self)
{
	slim_pix host_pix, path_pix, next_host_pix, next_path_pix;

	SLIM_ENTER(TWWWCruiser_MakeEmptyACL);

	host_pix = TWWWCruiser_FirstChild(self, self->fURLAccessControlList);
	while (host_pix != slim_pix_nil) {
		path_pix = TWWWCruiser_FirstChild(self, host_pix);
		while (path_pix != slim_pix_nil) {
			next_path_pix = TWWWCruiser_NextItem(self, path_pix);
			TWWWCruiser_TidyPath(self, path_pix);
			TWWWCruiser_RemovePath(self, path_pix);
			path_pix = next_path_pix;
		}
		next_host_pix = TWWWCruiser_NextItem(self, host_pix);
		TWWWCruiser_TidyHost(self, host_pix);
		TWWWCruiser_RemoveHost(self, host_pix);
		host_pix = next_host_pix;
	}
}

static void
TWWWCruiser_MakeEmpty0(TWWWCruiser *self)
{
	slim_pix pix, next_pix;

	SLIM_ENTER(TWWWCruiser_MakeEmpty0);

	pix = TWWWCruiser_FirstChild(self, self->fEntryRoot);
	while (pix != slim_pix_nil) {
		next_pix = TWWWCruiser_NextItem(self, pix);
		TWWWCruiser_TidyEntry(self, pix);
		TWWWCruiser_RemoveEntry(self, pix);
		pix = next_pix;
	}
	
	pix = TWWWCruiser_FirstChild(self, self->fItemQueue);
	while (pix != slim_pix_nil) {
		next_pix = TWWWCruiser_NextItem(self, pix);
		TWWWCruiser_TidyItem(self, pix);
		TWWWCruiser_RemoveItem(self, pix);
		pix = next_pix;
	}

	TWWWCruiser_MakeEmptyACL(self);

	if (self->fCollectedURLList != slim_pix_nil) {
		pix = TWWWCruiser_FirstChild(self, self->fCollectedURLList);
		while (pix != slim_pix_nil) {
			next_pix = TWWWCruiser_NextItem(self, pix);
			TWWWCruiser_TidyURL(self, pix);
			TWWWCruiser_RemoveURL(self, pix);
			pix = next_pix;
		}
	}
}

static slim_pix
TWWWCruiser_AddEntry(TWWWCruiser *self, TURLString in_url, slim_int in_depth, slim_int in_flag)
{
	TWWWCruiserEntry *entry;
	TURLString url;
	slim_pix pix;

	SLIM_ENTER(TWWWCruiser_AddEntry);

	url = URLString_NewUS(in_url);
	if (url == slim_nil)
		return slim_pix_nil;

	pix = TWWWCruiser_NewEntry(self);
	if (pix == slim_pix_nil) {
		TURLString_Delete(url);
		return slim_pix_nil;
	}

	entry = TWWWCruiser_LocateEntry(self, pix);
	entry->fURL = url;
	entry->fDepth = in_depth;
	entry->fFlag = in_flag;
	TWWWCruiser_UnlocateEntry(self, pix);
	TWWWCruiser_ChainChildLast(self, self->fEntryRoot, pix);

	return pix;
}

static slim_pix
TWWWCruiser_AddItem(TWWWCruiser *self, slim_pix in_entry_pix, TURLString in_url, TURLString in_referer,
					slim_int in_depth, slim_bool in_as_child)
{
	TWWWCruiserItem *item;
	TURLString url, referer;
	slim_pix pix;

	SLIM_ENTER(TWWWCruiser_AddItem);

	url = URLString_NewUS(in_url);
	if (url == slim_nil)
		return slim_pix_nil;

	if (in_referer) {
		referer = URLString_NewUS(in_referer);
		if (referer == slim_nil) {
			TURLString_Delete(url);
			return slim_pix_nil;
		}
	} else {
		referer = slim_nil;
	}

	pix = TWWWCruiser_NewItem(self);
	if (pix == slim_pix_nil) {
		if (referer)
			TURLString_Delete(referer);
		TURLString_Delete(url);
		return slim_pix_nil;
	}

	item = TWWWCruiser_LocateItem(self, pix);
	item->fURL = url;
	item->fReferer = referer;
	item->fEntryPix = in_entry_pix;
	item->fDepth = in_depth;
	TWWWCruiser_UnlocateItem(self, pix);
	TWWWCruiser_ChainChildLast(self, self->fItemQueue, pix);

	return pix;
}

static slim_pix
TWWWCruiser_FindHost(TWWWCruiser *self, slim_char *in_host, slim_int in_host_len)
{
	slim_split_ss ss;

	SLIM_ENTER(TWWWCruiser_FindHost);
	
	SLIM_SPLIT_SS_SET(ss, in_host, in_host_len);
	return (slim_pix)THash_Find1(&self->fACLHash, (slim_opaque)&ss, slim_nil);
}

static slim_pix
TWWWCruiser_AddHost(TWWWCruiser *self, slim_char *in_host, slim_int in_host_len)
{
	TWWWCruiserHost *host;
	TString str;
	slim_split_ss ss;
	slim_int hash_val;
	slim_pix host_pix;

	SLIM_ENTER(TWWWCruiser_AddHost);

	host_pix = TWWWCruiser_FindHost(self, in_host, in_host_len);
	if (host_pix != slim_pix_nil)
		return host_pix;

	str = String_NewSS(in_host, in_host_len);
	if (str == slim_nil)
		return slim_pix_nil;

	host_pix = TWWWCruiser_NewHost(self);
	if (host_pix == slim_pix_nil) {
		TString_Delete(str);
		return slim_pix_nil;
	}

	SLIM_SPLIT_SS_SET(ss, in_host, in_host_len);
	host = TWWWCruiser_LockPath(self, host_pix);
	host->fHost = str;
	if (!THash_Find1(&self->fACLHash, (slim_opaque)&ss, &hash_val)) {
		THash_Insert1(&self->fACLHash, (slim_opaque)host_pix, &host, hash_val);
	} else {
		SLIM_ASSERT(slim_false);
	}
	TWWWCruiser_UnlockPath(self, host_pix);
	TWWWCruiser_ChainChildLast(self, self->fURLAccessControlList, host_pix);

	return host_pix;
}

static slim_pix
TWWWCruiser_AddPath(TWWWCruiser *self, slim_pix in_host_pix,
					slim_char *in_path, slim_int in_path_len, slim_int in_flag)
{
	TWWWCruiserPath *path;
	TFixedString str;
	slim_pix path_pix;

	SLIM_ENTER(TWWWCruiser_AddPath);

	str = FixedString_NewSS(in_path, in_path_len);
	if (str == slim_nil)
		return slim_pix_nil;

	path_pix = TWWWCruiser_NewPath(self);
	if (path_pix == slim_pix_nil) {
		TFixedString_Delete(str);
		return slim_pix_nil;
	}

	path = TWWWCruiser_LocatePath(self, path_pix);
	path->fPath = str;
	path->fFlag = in_flag;
	TWWWCruiser_UnlocatePath(self, path_pix);
	TWWWCruiser_ChainChildLast(self, in_host_pix, path_pix);

	return path_pix;
}

static slim_pix
TWWWCruiser_FindCollectedURL(TWWWCruiser *self, TURLString in_url)
{
	SLIM_ENTER(TWWWCruiser_FindCollectedURL);

	return (slim_pix)THash_Find1(&self->fURLHash, (slim_opaque)in_url, slim_nil);
}

static slim_pix
TWWWCruiser_AddCollectedURL(TWWWCruiser *self, TURLString in_url, slim_int in_flag)
{
	TWWWCruiserURL *url;
	TURLString str;
	slim_int lacked, requested;
	slim_pix url_pix;

	SLIM_ENTER(TWWWCruiser_AddCollectedURL);

	SLIM_ASSERT(self->fCollectedURLList != slim_pix_nil);

	url_pix = TWWWCruiser_FindCollectedURL(self, in_url);
	if (url_pix != slim_pix_nil) {
		url = TWWWCruiser_LocateURL(self, url_pix);
		lacked = (in_flag & url->fFlag) & SLIM_NF_CRUISE_LACKED_MASK;
		requested = (in_flag | url->fFlag) & SLIM_NF_CRUISE_REQUESTED_MASK;
		url->fFlag = lacked | requested;
		TWWWCruiser_UnlocateURL(self, url_pix);
		return url_pix;
	}

	str = URLString_NewUS(in_url);
	if (str == slim_nil)
		return slim_pix_nil;

	url_pix = TWWWCruiser_NewURL(self);
	if (url_pix == slim_pix_nil) {
		TURLString_Delete(str);
		return slim_pix_nil;
	}

	url = TWWWCruiser_LocateURL(self, url_pix);
	url->fURL = str;
	url->fFlag = in_flag;
	TWWWCruiser_UnlocateURL(self, url_pix);
	TWWWCruiser_ChainChildLast(self, self->fCollectedURLList, url_pix);

	return url_pix;
}

static slim_bool
TWWWCruiser_CollectedURLFlag(TWWWCruiser *self, TURLString in_url, slim_int *out_flag)
{
	TWWWCruiserURL *url;
	slim_pix pix;

	SLIM_ENTER(TWWWCruiser_CollectedURLFlag);

	pix = TWWWCruiser_FindCollectedURL(self, in_url);
	if (pix == slim_pix_nil)
		return slim_false;
	if (out_flag) {
		url = TWWWCruiser_LocateURL(self, pix);
		*out_flag = url->fFlag;
		TWWWCruiser_UnlocateURL(self, pix);
	}
	return slim_true;
}

static void
TWWWCruiserCookie_Tidy(TWWWCruiserCookie *self, slim_bool in_new)
{
	SLIM_ENTER(TWWWCruiserCookie_Tidy);

	if (!in_new) {
		if (self->fRobotsTxtContent != slim_nil)
			TContent_Close(self->fRobotsTxtContent);
	}
	self->fTraversing = slim_false;
	self->fEventTargetPix = slim_pix_nil;
	self->fListenerPix = slim_pix_nil;
	self->fInclusionPix = slim_pix_nil;
	self->fRobotsTxtContent = slim_nil;
	self->fLinkAnalysisIsAbort = slim_false;
}

static slim_int
TWWWCruiser_DownloadProgress(TWWWCruiser *self, TContent in_content, slim_int *out_sleep)
{
	TBrowserCommand *cmd;
	slim_int err, poll;

	SLIM_ENTER(TWWWCruiser_DownloadProgress);

	if (TBrowser_CommandNum(self->fBrowser) > 0) {
		cmd = TBrowser_CommandFetch(self->fBrowser, 0);
		err = TBrowserCommandHandler_HandleCommand(self->fDownloadCmdHandler, cmd);
		SLIM_ASSERT(TBrowserCommand_IsTidied(cmd));
		if (!TBrowserCommand_IsTidied(cmd)) {
			TBrowserCommand_Abort(cmd);
			TBrowserCommand_Finalize(cmd);
		}
		if (err == SLIM_E_IOSLEEP) {
			*out_sleep = SLIM_INT_MAX;
		} else {
			*out_sleep = 0;
			err = SLIM_E_WOULDBLOCK;
		}
	} else {
		SLIM_LOG_FUNCENTER(TContent, Progress, in_content, (""));
		poll = TContent_Progress(in_content, out_sleep);
		SLIM_LOG_FUNCEXIT(("ret=%s sleep=%d", slimGetPollName(poll), *out_sleep));
		switch (SLIM_POLL_FLAG(poll)) {
		case SLIM_POLL_CONTINUE:
			err = poll == SLIM_POLL_SLEEP ? SLIM_E_IOSLEEP : SLIM_E_WOULDBLOCK;
			break;
		case SLIM_POLL_BREAK:
			err = SLIM_E_WOULDBLOCK;
			break;
		case SLIM_POLL_DONE:
			err = SLIM_E_OK;
			break;
		case SLIM_POLL_ERROR:
		default:
			err = SLIM_E_GENERIC;
			break;
		}
	}
	return err;
}

static slim_bool
TWWWCruiser_InterpretRobotsTxt(TWWWCruiser *self, slim_char *in_s, slim_int in_len,
							   slim_pix in_host_pix)
{
	slim_pix path_pix;
	slim_char *s, *def_start, *nf_start, *def_end, *nf_end;
	slim_split_ss ss[3];
	slim_bool def, nf;

	SLIM_ENTER(TWWWCruiser_InterpretRobotsTxt);

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	def_start = nf_start = def_end = nf_end = slim_nil;
	def = nf = slim_false;
	while (slim_splboth_eol(ss)) {
		s = ss[1].s;
		if (ss[1].len == 0) {
			if (def_start)
				def_end = s;
			if (nf_start)
				nf_end = s;
			def = nf = slim_false;
		} else {
			slim_splbefore_char(&ss[1], SLIM_C('#'));
			SLIM_SPLIT_SS_SET(ss[1], ss[2].s, ss[2].len);
			slim_ss_zapwhite(&ss[1].s, &ss[1].len);
			if (ss[1].len == 0)
				continue;
			slim_splboth_char(&ss[1], SLIM_C(':'));
			slim_ss_zapwhite(&ss[1].s, &ss[1].len);
			slim_ss_zapwhite(&ss[2].s, &ss[2].len);
			if (slim_ss_istreq_cs(ss[2].s, ss[2].len, SLIM_T("User-agent"))) {
				if (ss[1].len > 0 && ss[1].s[0] == SLIM_C('*'))
					def = slim_true;
				if (slim_ss_istreq_cs(ss[1].s, ss[1].len, SLIM_CONFIG_CRUISE_ROBOTS_TXT_UA))
					nf = slim_true;
			}
			if (def || nf) {
				if (slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_T("Disallow"), 8)
					|| slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_T("Allow"), 5)) {
					if (def) {
						def_start = s;
						def = slim_false;
					}
					if (nf) {
						nf_start = s;
						nf = slim_false;
					}
				}
			}
		}
		if (nf_end)
			break;
	}
	if (def_start && !def_end)
		def_end = in_s + in_len;
	if (nf_start && !nf_end)
		nf_end = in_s + in_len;

	if (nf_start) {
		SLIM_SPLIT_SS_SET(ss[0], nf_start, nf_end - nf_start);
	} else if (def_start) {
		SLIM_SPLIT_SS_SET(ss[0], def_start, def_end - def_start);
	} else {
		return slim_true;
	}

	while (slim_splboth_eol(ss)) {
		slim_splbefore_char(&ss[1], SLIM_C('#'));
		SLIM_SPLIT_SS_SET(ss[1], ss[2].s, ss[2].len);
		slim_ss_zapwhite(&ss[1].s, &ss[1].len);
		if (ss[1].len == 0)
			continue;
		slim_splboth_char(&ss[1], SLIM_C(':'));
		slim_ss_zapwhite(&ss[1].s, &ss[1].len);
		slim_ss_zapwhite(&ss[2].s, &ss[2].len);
		if (ss[1].len == 0)
			continue;	/* line as "Disallow: " has no effect */
		if (slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_T("Disallow"), 8)) {
			path_pix = TWWWCruiser_AddPath(self, in_host_pix,
				ss[1].s, ss[1].len, SLIM_NF_CRUISE_PATH_DISALLOWED);
			if (path_pix == slim_pix_nil)
				return slim_false;
		} else if (slim_ss_istreq_ss(ss[2].s, ss[2].len, SLIM_T("Allow"), 5)) {
			path_pix = TWWWCruiser_AddPath(self, in_host_pix,
				ss[1].s, ss[1].len, SLIM_NF_CRUISE_PATH_ALLOWED);
			if (path_pix == slim_pix_nil)
				return slim_false;
		}
	}
	return slim_true;
}

static slim_int
TWWWCruiser_RequestRobotsTxt(TWWWCruiser *self, TURLString in_url)
{
	TURLString url;
	TContentRequest req;
	slim_int len, err, sleep;
	slim_vhandle data;
	slim_char *p, *q;
	slim_split_ss ss[SLIM_SPLITURL_SPLITS];
	slim_pix host_pix;

	SLIM_ENTER(TWWWCruiser_RequestRobotsTxt);

	slim_split_url_ss(TURLString_Lock(in_url), TURLString_Length(in_url), ss);
	len = ss[SLIM_SPLITURL_FILE].s - ss[SLIM_SPLITURL_SCHEME].s;
	host_pix = TWWWCruiser_AddHost(self, ss[SLIM_SPLITURL_SCHEME].s, len);
	if (host_pix == slim_pix_nil) {
		TURLString_Unlock(in_url);
		return SLIM_E_NOMEM;
	}

	if (self->fCookie.fRobotsTxtContent) {
		TURLString_Unlock(in_url);
	} else {
		p = (slim_char *)slim_memory_alloc(len + 11); /* "/robots.txt" */
		if (p == slim_nil) {
			TURLString_Unlock(in_url);
			return SLIM_E_NOMEM;
		}
		q = p;
		q += slim_format_ss(q, ss[SLIM_SPLITURL_SCHEME].s, len);
		q += slim_format_ss(q, SLIM_T("/robots.txt"), 11);
		len += 11;
		url = URLString_NewSS(p, len);
		slim_memory_free(p);
		TURLString_Unlock(in_url);
		if (url == slim_nil)
			return SLIM_E_NOMEM;

		err = TContentRequest_I18NInitializeUS(
			&req, &self->fBrowser->fContentClass, SLIM_CONTENT_BY_USER | SLIM_CONTENT_INHIBIT_WRITE_CACHE,
			SLIM_CONTENT_METHOD_GET, slim_nil, url, SLIM_CHARSET_US_ASCII/*Ugh!:*/, slim_nil);
		TURLString_Delete(url);
		if (err != SLIM_E_OK)
			return err;

		err = Content_Open(&self->fBrowser->fContentClass, &req, &self->fCookie.fRobotsTxtContent);
		TContentRequest_Finalize(&req);
		if (err != SLIM_E_OK) {
			self->fCookie.fRobotsTxtContent = slim_nil;
			return err;
		}
	}

	SLIM_LOG_FUNCENTER(TWWWCruiser, DownloadProgress, self, (""));
	err = TWWWCruiser_DownloadProgress(self, self->fCookie.fRobotsTxtContent, &sleep);
	SLIM_LOG_FUNCEXIT(("ret=%d sleep=%d", err, sleep));
	if (err == SLIM_E_IOSLEEP || err == SLIM_E_WOULDBLOCK)
		return err;	/* Ugh!: notify sleep time */

	if (err == SLIM_E_OK && TContent_IsComplete(self->fCookie.fRobotsTxtContent)) {
		len = TContent_ContentLength(self->fCookie.fRobotsTxtContent);
		data = TContent_Content(self->fCookie.fRobotsTxtContent);
		if (data) {
			p = (slim_char*)slim_vhandle_lock(data);
			if (!TWWWCruiser_InterpretRobotsTxt(self, p, len, host_pix))
				err = SLIM_E_NOMEM;
			slim_vhandle_unlock(data);
		}
	}
	TContent_Close(self->fCookie.fRobotsTxtContent);
	self->fCookie.fRobotsTxtContent = slim_nil;
	return err;
}

static slim_int
TWWWCruiser_DetermineURLIsAllowed(TWWWCruiser *self, TURLString in_url)
{
	TWWWCruiserPath *path;
	slim_split_ss ss[SLIM_SPLITURL_SPLITS];
	slim_pix host_pix, path_pix;
	slim_int len, max_len;
	slim_bool allowed;

	SLIM_ENTER(TWWWCruiser_DetermineURLIsAllowed);

	slim_split_url_ss(TURLString_Lock(in_url), TURLString_Length(in_url), ss);
	host_pix = TWWWCruiser_FindHost(self, ss[SLIM_SPLITURL_SCHEME].s,
		ss[SLIM_SPLITURL_FILE].s - ss[SLIM_SPLITURL_SCHEME].s);
	if (host_pix == slim_pix_nil) {
		TURLString_Unlock(in_url);
		return SLIM_E_NOTFOUND;
	}

	allowed = slim_true;
	max_len = 0;
	path_pix = TWWWCruiser_FirstChild(self, host_pix);
	while (path_pix != slim_pix_nil) {
		path = TWWWCruiser_LocatePath(self, path_pix);
		len = TFixedString_Length(path->fPath);
		if (len > max_len) {
			if (slim_ss_prefix_ss(ss[SLIM_SPLITURL_FILE].s,
				ss[SLIM_SPLITURL_FILE].len, TFixedString_Locate(path->fPath), len)) {
				max_len = len;
				allowed = !(path->fFlag & SLIM_NF_CRUISE_PATH_DISALLOWED);
			}
			TFixedString_Unlocate(path->fPath);
		}
		TWWWCruiser_UnlocatePath(self, path_pix);
		path_pix = TWWWCruiser_NextItem(self, path_pix);
	}
	TURLString_Unlock(in_url);
	
	return allowed ? SLIM_E_OK : SLIM_E_GENERIC;
}

static slim_bool
TWWWCruiser_MakeURLInfo(TWWWCruiser *self, TURLString in_url,
						slim_int *out_scheme, TString *out_host, TFixedString *out_path)
{
	slim_char *s;
	slim_int len;
	slim_split_ss ss[SLIM_SPLITURL_SPLITS], tmp[2];

	SLIM_ENTER(TWWWCruiser_MakeURLInfo);

	s = TURLString_Lock(in_url);
	len = TURLString_Length(in_url);
	slim_split_url_ss(s, len, ss);
	
	SLIM_ASSERT(ss[SLIM_SPLITURL_SCHEME].len > 0);
	if (out_scheme) 
		*out_scheme = URLSchemeInfo_IDFindSS(&self->fBrowser->fURLSchemeInfoClass,
						ss[SLIM_SPLITURL_SCHEME].s, ss[SLIM_SPLITURL_SCHEME].len);
	if (out_host) {
		*out_host = String_NewSS(ss[SLIM_SPLITURL_HOST].s, ss[SLIM_SPLITURL_HOST].len);
		if (*out_host == slim_nil) {
			TURLString_Unlock(in_url);
			return slim_false;
		}
	}
	if (out_path) {
		if (ss[SLIM_SPLITURL_PATH].len > 0) {
			SLIM_SPLIT_SS_SET(tmp[0], ss[SLIM_SPLITURL_PATH].s, ss[SLIM_SPLITURL_PATH].len);
			if (!slim_rsplbefore_char(tmp, SLIM_C('/')))
				SLIM_SPLIT_SS_SET(tmp[0], slim_nil, 0);
		} else {
			SLIM_SPLIT_SS_SET(tmp[0], slim_nil, 0);
		}
		*out_path = FixedString_NewSS(tmp[0].s, tmp[0].len);
		if (*out_path == slim_nil) {
			if (out_host && *out_host)
				TString_Delete(*out_host);
			TURLString_Unlock(in_url);
			return slim_false;
		}
	}
	TURLString_Unlock(in_url);
	return slim_true;
}

static slim_bool
TWWWCruiser_CheckRelation(TWWWCruiser *self, TURLString in_entry_url, TURLString in_url, TURLString in_child_url,
						  slim_int in_entry_flag)
{
	TString entry_host, host, child_host;
	TFixedString path, child_path;
	slim_int entry_scheme, scheme, child_scheme, cmp;
	slim_bool ok;

	SLIM_ENTER(TWWWCruiser_CheckRelation);

	entry_host = host = child_host = slim_nil;
	path = child_path = slim_nil;
	if (!TWWWCruiser_MakeURLInfo(self, in_entry_url, &entry_scheme, &entry_host, slim_nil)) {
		ok = slim_false;
		goto error_exit;
	}
	if (!TWWWCruiser_MakeURLInfo(self, in_url, &scheme, &host, &path)) {
		ok = slim_false;
		goto error_exit;
	}
	if (!TWWWCruiser_MakeURLInfo(self, in_child_url, &child_scheme, &child_host, &child_path)) {
		ok = slim_false;
		goto error_exit;
	}

	ok = slim_true;
	if (child_scheme != SLIM_URL_SCHEME_HTTP &&
		child_scheme != SLIM_URL_SCHEME_HTTPS) {
		ok = slim_false;
	} else {
		if (entry_scheme == child_scheme && TString_EqualTS(entry_host, child_host)) {
			cmp = slim_inet_cmp_path(TFixedString_Locate(path), TFixedString_Length(path),
					 TFixedString_Locate(child_path), TFixedString_Length(child_path));
			TFixedString_Unlocate(path);
			TFixedString_Unlocate(child_path);
			switch (cmp) {
			case SLIM_INET_PATH_SAME:
			case SLIM_INET_PATH_DESCENDANT:
				if (in_entry_flag & SLIM_NF_CRUISE_FLAG_IGNORE_DESCENDANT_LINK)
					ok = slim_false;
				break;
			case SLIM_INET_PATH_ANCESTOR:
			case SLIM_INET_PATH_COUSIN:
				if (in_entry_flag & SLIM_NF_CRUISE_FLAG_IGNORE_UPPER_LINK)
					ok = slim_false;
				break;
			}
		} else {
			if (in_entry_flag & SLIM_NF_CRUISE_FLAG_IGNORE_EXTERNAL_LINK)
				ok = slim_false;
		}
	}

error_exit:
	if (entry_host)
		TString_Delete(entry_host);
	if (host)
		TString_Delete(host);
	if (child_host)
		TString_Delete(child_host);
	if (path)
		TFixedString_Delete(path);
	if (child_path)
		TFixedString_Delete(child_path);

	return ok;
}

static slim_bool
TWWWCruiser_CheckNextURL(TWWWCruiser *self, TURLString in_url, TURLString in_referer)
{
	SLIM_ENTER(TWWWCruiser_CheckNextURL);

	if (in_url == slim_nil)
		return slim_false;
	if (in_referer != slim_nil && TURLString_EqualUS(in_url, in_referer))
		return slim_false;
	if (!TURLString_IsHTTP(in_url) && !TURLString_IsHTTPS(in_url))
		return slim_false;
	return slim_true;
}

static slim_bool
TWWWCruiser_CheckAnchor(TWWWCruiser *self, TURLString in_url, TURLString in_referer, TURLString in_entry_url,
						TBrowserPane *in_pane, slim_pix in_event_target_pix)
{
	TWWWCruiserEntry *entry;
	TWWWCruiserItem *item;
	TPageDepot *depot;
	TPageEventTarget *evt;
	slim_pix entry_pix;
	slim_int depth, max_depth, entry_flag;
	slim_bool cannot_activate;

	SLIM_ENTER(TWWWCruiser_CheckAnchor);

	SLIM_ASSERT(in_referer != slim_nil);

	if (!TWWWCruiser_CheckNextURL(self, in_url, in_referer))
		return slim_false;
	if (in_event_target_pix != slim_pix_nil) {
		depot = TBrowserPane_PageDepot(in_pane);
		evt = TPageDepot_LocateItem(depot, in_event_target_pix);
		cannot_activate = (evt->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_INHIBITTABSTOP)
						  && (evt->fAccessKey == 0);
		TPageDepot_UnlocateItem(depot, in_event_target_pix);
		if (cannot_activate)
			return slim_false;
	}

	item = TWWWCruiser_LocateItem(self, self->fCurrentItem);
	depth = item->fDepth;
	entry_pix = item->fEntryPix;
	TWWWCruiser_UnlocateItem(self, self->fCurrentItem);
	entry = TWWWCruiser_LocateEntry(self, entry_pix);
	max_depth = entry->fDepth;
	entry_flag = entry->fFlag;
	TWWWCruiser_UnlocateEntry(self, entry_pix);

	if (depth >= max_depth)
		return slim_false;
	if (!TWWWCruiser_CheckRelation(self, in_entry_url, in_referer, in_url, entry_flag))
		return slim_false;
	if (in_pane && in_pane->fContent) {
		if (!(entry_flag & SLIM_NF_CRUISE_FLAG_IGNORE_META_ROBOTS)
		    && (in_pane->fPageDepot.fFlag & SLIM_DEPOT_ROBOTS_NOFOLLOW))
			return slim_false;
	}

	return slim_true;
}

static slim_int
TWWWCruiser_DetermineAnchor(TWWWCruiser *self, TURLString in_url,
							TBrowserPane *in_pane, slim_pix in_event_target_pix,
							slim_pix in_entry_pix, slim_int in_depth)
{
	TWWWCruiserEntry *entry;
	TURLString entry_url, referer;
	slim_int entry_flag, err;
	slim_pix item_pix;

	SLIM_ENTER(TWWWCruiser_DetermineAnchor);

	referer = TBrowserPane_URL(in_pane);
	entry = TWWWCruiser_LocateEntry(self, in_entry_pix);
	entry_url = entry->fURL;
	entry_flag = entry->fFlag;
	TWWWCruiser_UnlocateEntry(self, in_entry_pix);

	if (!TWWWCruiser_CheckAnchor(self, in_url, referer, entry_url, in_pane, in_event_target_pix))
		return SLIM_E_OK;

	if (!(entry_flag & SLIM_NF_CRUISE_FLAG_IGNORE_TEXT_ROBOTS)) {
		if (self->fCookie.fRobotsTxtContent != slim_nil) {
			err = SLIM_E_NOTFOUND;		/* now requesting robots.txt */
		} else {
			err = TWWWCruiser_DetermineURLIsAllowed(self, in_url);
			if (err == SLIM_E_GENERIC)	/* disallowed */
				return SLIM_E_OK;
		}
		if (err == SLIM_E_NOTFOUND) {
			err = TWWWCruiser_RequestRobotsTxt(self, in_url);
			if (err != SLIM_E_OK)
				return err;
			err = TWWWCruiser_DetermineURLIsAllowed(self, in_url);
			SLIM_ASSERT(err != SLIM_E_NOTFOUND);
			if (err == SLIM_E_GENERIC)	/* disallowed */
				return SLIM_E_OK;
		}
	}

	item_pix = TWWWCruiser_AddItem(self, in_entry_pix, in_url, referer, in_depth, slim_true /* child */);
	if (item_pix == slim_pix_nil)
		return SLIM_E_NOMEM;
	return SLIM_E_OK;
}

static slim_bool
TWWWCruiser_CollectClientPull(TWWWCruiser *self)
{
	TBrowserPane *pane, *root;
	TBrowserPaneTraverse trav;
	TWWWCruiserItem *item;
	TURLString url, referer;
	slim_pix entry_pix, item_pix;
	slim_int depth, dir;

	SLIM_ENTER(TWWWCruiser_CollectClientPull);

	item = TWWWCruiser_LocateItem(self, self->fCurrentItem);
	entry_pix = item->fEntryPix;
	depth = item->fDepth;
	TWWWCruiser_UnlocateItem(self, self->fCurrentItem);

	root = TWWWAutoCrawler_BrowserWindow(&self->fCrawler)->fRootPane;
	TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
	TBrowserPaneTraverse_Next(&trav, &pane, &dir);
	while (!TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP)) {
		if (dir == SLIM_DOWN && pane->fContent) {
			url = pane->fPageDepot.fClientPullURL;
			referer = TBrowserPane_URL(pane);
			if (TWWWCruiser_CheckNextURL(self, url, referer)) {
				item_pix = TWWWCruiser_AddItem(self, entry_pix, url, referer, depth, slim_false /* sibling */ );
				if (item_pix == slim_pix_nil)
					return slim_false;
			}
		}
		TBrowserPaneTraverse_Next(&trav, &pane, &dir);
	}
	return slim_true;
}

static slim_int
TWWWCruiser_CollectPaneAnchorsX(TWWWCruiser *self, TBrowserPane *in_pane)
{
	TPageDepot *depot;
	TPageEventListener *listener;
	TPageInclusion *inclusion;
	TWWWCruiserItem *item;
	TURLString url;
	slim_int depth, err;
	slim_pix entry_pix;

	SLIM_ENTER(TWWWCruiser_CollectPaneAnchorsX);

	depot = TBrowserPane_PageDepot(in_pane);
	item = TWWWCruiser_LocateItem(self, self->fCurrentItem);
	entry_pix = item->fEntryPix;
	depth = item->fDepth + 1;
	TWWWCruiser_UnlocateItem(self, self->fCurrentItem);

	TPageDepot_SyncEventTargetRect(depot);

	if (self->fCookie.fEventTargetPix == slim_pix_nil)
		self->fCookie.fEventTargetPix = TPageDepot_FirstChild(depot, depot->fEventTargetList);
	while (self->fCookie.fEventTargetPix != slim_pix_nil) {
		if (self->fCookie.fListenerPix == slim_pix_nil)
			self->fCookie.fListenerPix = TPageDepot_FirstChild(depot, self->fCookie.fEventTargetPix);
		while (self->fCookie.fListenerPix != slim_pix_nil) {
			listener = (TPageEventListener *)TPageDepot_LockItem(depot, self->fCookie.fListenerPix);
			switch (listener->uObject.fEventListenerType) {
			case SLIM_PAGEEVENT_LISTENER_TYPE_SRCANCHOR:	/* Ugh!: WML anchor has callback listener */
				if (listener->uSrcAnchor.fURL) {
					err = TURLString_MakeURLWithoutFragment(listener->uSrcAnchor.fURL,
						TBrowser_URLSchemeInfoClass(self->fBrowser), &url);
					break;
				}
				/* fall through */
			default:
				err = SLIM_E_OK;
				url = slim_nil;
				break;
			}
			TPageDepot_UnlockItem(depot, self->fCookie.fListenerPix);
			if (err == SLIM_E_OK) {
				err = TWWWCruiser_DetermineAnchor(self, url, in_pane,
					self->fCookie.fEventTargetPix, entry_pix, depth);
				if (url)
					TURLString_Delete(url);
			}
			if (err == SLIM_E_WOULDBLOCK || err == SLIM_E_IOSLEEP)
				return err;
			if (err != SLIM_E_OK) {
				self->fCookie.fListenerPix = slim_pix_nil;
				self->fCookie.fEventTargetPix = slim_pix_nil;
				return err;
			}

			self->fCookie.fListenerPix = TPageDepot_NextItem(depot, self->fCookie.fListenerPix);
		}
		self->fCookie.fEventTargetPix = TPageDepot_NextItem(depot, self->fCookie.fEventTargetPix);
	}

	if (self->fCookie.fInclusionPix == slim_pix_nil)
		self->fCookie.fInclusionPix = TPageDepot_FirstChild(depot, depot->fPageInclusionList);
	while (self->fCookie.fInclusionPix != slim_pix_nil) {
		inclusion = TPageDepot_LockItem(depot, self->fCookie.fInclusionPix);
		if (inclusion->fContent != slim_nil &&
			inclusion->fInclusionType == SLIM_PAGEINCL_TYPE_NSP_STREAM) {
			switch (TContent_ContentType(inclusion->fContent)) {
			case SLIM_MIME_APPLICATION_X_SHOCKWAVE_FLASH:
				/* TODO: collect URL of GetActionURL action in Flash content */
				break;
			case SLIM_MIME_IMAGE_SVG:
				/* TODO: collect URL of SVG Anchor */
				break;
			default:
				break;
			}
		}
		TPageDepot_UnlockItem(depot, self->fCookie.fInclusionPix);
		self->fCookie.fInclusionPix = TPageDepot_NextItem(depot, self->fCookie.fInclusionPix);
	}

	return SLIM_E_OK;
}

static slim_int
TWWWCruiser_CollectPaneAnchors(TWWWCruiser *self)
{
	TBrowserPane *pane, *root;
	slim_int dir, err;

	SLIM_ENTER(TWWWCruiser_CollectPaneAnchors);

	err = SLIM_E_OK;
	root = TWWWAutoCrawler_BrowserWindow(&self->fCrawler)->fRootPane;
	if (!self->fCookie.fTraversing) {
		TBrowserPaneTraverse_Initialize(&self->fCookie.fPaneTrav, root, SLIM_DOWN);
		self->fCookie.fTraversing = slim_true;
	}
	do {
		if (self->fCookie.fEventTargetPix == slim_pix_nil
			&& self->fCookie.fInclusionPix == slim_pix_nil) {
			TBrowserPaneTraverse_Next(&self->fCookie.fPaneTrav, &pane, &dir);
		} else {
			TBrowserPaneTraverse_LastVisited(&self->fCookie.fPaneTrav, &pane, &dir);
			SLIM_ASSERT(pane != slim_nil);
		}
		if (dir == SLIM_DOWN && pane->fContent) {
			err = TWWWCruiser_CollectPaneAnchorsX(self, pane);
			if (err == SLIM_E_WOULDBLOCK || err == SLIM_E_IOSLEEP)
				return err;
			if (err != SLIM_E_OK)
				break;
		}
	} while (!TBrowserPaneTraverse_Visited(&self->fCookie.fPaneTrav, root, SLIM_UP));
	self->fCookie.fTraversing = slim_false;
	return err;
}

static slim_bool
TWWWCruiser_SetWindowPref(TWWWCruiser *self, TURLString in_url, slim_pix in_entry_pix)
{
	TWWWCruiserEntry *entry;
	slim_int flag;
	slim_bool image, css, script, plugin, lack;

	SLIM_ENTER(TWWWCruiser_SetWindowPref);

	entry = TWWWCruiser_LocateEntry(self, in_entry_pix);
	image  = !(entry->fFlag & SLIM_NF_CRUISE_FLAG_NO_IMAGE);
	css    = !(entry->fFlag & SLIM_NF_CRUISE_FLAG_NO_EXT_CSS);
	script = !(entry->fFlag & SLIM_NF_CRUISE_FLAG_NO_EXT_SCRIPT);
	plugin = !(entry->fFlag & SLIM_NF_CRUISE_FLAG_NO_NSP_STREAM);
	TWWWCruiser_UnlocateEntry(self, in_entry_pix);

#ifdef SLIM_CONFIG_USE_PAGESAVE_CACHE
	if (TBrowser_PageSaveCacheMode(self->fBrowser)
			& (SLIM_PSCACHE_MODE_FLAG_USE_PSCACHE|SLIM_PSCACHE_MODE_FLAG_FOR_COLLECTING)
		== (SLIM_PSCACHE_MODE_FLAG_USE_PSCACHE|SLIM_PSCACHE_MODE_FLAG_FOR_COLLECTING)) {
		TPageSaveCacheInfo psc_info;

		if (TPageSaveCache_FindInfoByURL(&self->fBrowser->fPageSaveCache, in_url, slim_true, &psc_info) != slim_pix_nil
			&& (psc_info.fFlag & SLIM_PSCACHE_FLAG_COLLECTED)) {

			/* If all of the required resources have been collected in this
			   cruising session, skip unnecessary requesting for this URL. */ 
			lack = slim_false;
			if (image  && (psc_info.fFlag & SLIM_PSCACHE_FLAG_IMAGE_LACKED))
				lack = slim_true;
			if (css    && (psc_info.fFlag & SLIM_PSCACHE_FLAG_EXTCSS_LACKED))
				lack = slim_true;
			if (script && (psc_info.fFlag & SLIM_PSCACHE_FLAG_EXTSCRIPT_LACKED))
				lack = slim_true;
			if (plugin && (psc_info.fFlag & SLIM_PSCACHE_FLAG_NSPSTREAM_LACKED))
				lack = slim_true;
			if (!lack)
				return slim_false;	/* skip this URL */

			/* merge with already collected resources */
			if (!image  && (psc_info.fFlag & SLIM_PSCACHE_FLAG_IMAGE_REQUESTED))
				image  = slim_true;
			if (!css    && (psc_info.fFlag & SLIM_PSCACHE_FLAG_EXTCSS_REQUESTED))
				css    = slim_true;
			if (!script && (psc_info.fFlag & SLIM_PSCACHE_FLAG_EXTSCRIPT_REQUESTED))
				script = slim_true;
			if (!plugin && (psc_info.fFlag & SLIM_PSCACHE_FLAG_NSPSTREAM_REQUESTED))
				plugin = slim_true;
		}
	} else
#endif
	{
		if (TWWWCruiser_CollectedURLFlag(self, in_url, &flag)) {
			/* If all of the required resources have been collected in this
			   cruising session, skip unnecessary requesting for this URL. */ 
			lack = slim_false;
			if (image  && (flag & SLIM_NF_CRUISE_IMAGE_LACKED))
				lack = slim_true;
			if (css    && (flag & SLIM_NF_CRUISE_EXTCSS_LACKED))
				lack = slim_true;
			if (script && (flag & SLIM_NF_CRUISE_EXTSCRIPT_LACKED))
				lack = slim_true;
			if (plugin && (flag & SLIM_NF_CRUISE_NSPSTREAM_LACKED))
				lack = slim_true;
			if (!lack)
				return slim_false;	/* skip this URL */

			/* merge with already collected resources */
			if (!image  && (flag & SLIM_NF_CRUISE_IMAGE_REQUESTED))
				image  = slim_true;
			if (!css    && (flag & SLIM_NF_CRUISE_EXTCSS_REQUESTED))
				css    = slim_true;
			if (!script && (flag & SLIM_NF_CRUISE_EXTSCRIPT_REQUESTED))
				script = slim_true;
			if (!plugin && (flag & SLIM_NF_CRUISE_NSPSTREAM_REQUESTED))
				plugin = slim_true;
		}
	}
	TBrowser_WindowSetImageDisables(self->fBrowser, TWWWAutoCrawler_BrowserWindow(&self->fCrawler),
		image ? self->fPrefImageEnabled : self->fPrefImageDisabled);
	TBrowser_WindowSetCSSDisables(self->fBrowser, TWWWAutoCrawler_BrowserWindow(&self->fCrawler),
		css ? self->fPrefCSSEnabled : self->fPrefCSSDisabled);
	TBrowser_WindowSetScriptDisables(self->fBrowser, TWWWAutoCrawler_BrowserWindow(&self->fCrawler),
		script ? self->fPrefScriptEnabled : self->fPrefScriptDisabled);
	TBrowser_WindowSetEnableEmbed(self->fBrowser, TWWWAutoCrawler_BrowserWindow(&self->fCrawler), plugin);
	return slim_true;
}

static slim_int
WWWCruiser_HandleCommand(TBrowserCommandHandler *in_handler, TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	TWWWCruiser *self;
	TWWWCruiserItem *item;
	TString username, password;
	TURLString url, referer;
	slim_int depth;
	slim_pix entry_pix, item_pix;
	slim_bool downloading;

	SLIM_ENTER(WWWCruiser_HandleCommand);

	self = (TWWWCruiser *)in_handler->fUserData;
	downloading = (self->fCookie.fRobotsTxtContent != slim_nil);
	switch (in_cmd->fCommandID) {
	case SLIM_BRCOMMAND_QUERY_SETLOCATION:
		SLIM_ASSERT(!downloading);
		in_cmd->u.SetLocation.fContentRequest.fFlag |= SLIM_CONTENT_INHIBIT_WRITE_CACHE;
		if (TContentRequest_By(&in_cmd->u.SetLocation.fContentRequest) & SLIM_CONTENT_BY_SCRIPT) {
			/* enqueue JavaScript SetLocation URL and request later */
			/* Ugh!: config */
			item = TWWWCruiser_LocateItem(self, self->fCurrentItem);
			entry_pix = item->fEntryPix;
			depth = item->fDepth;
			TWWWCruiser_UnlocateItem(self, self->fCurrentItem);
			url = TContentRequest_URL(&in_cmd->u.SetLocation.fContentRequest);
			referer = TContentRequest_RefererX(&in_cmd->u.SetLocation.fContentRequest);
			if (TWWWCruiser_CheckNextURL(self, url, referer)) {
				item_pix = TWWWCruiser_AddItem(self, entry_pix, url, referer, depth, slim_false /* sibling */ );
				if (item_pix == slim_pix_nil) {
					TBrowserCommand_Abort(in_cmd);
					TBrowserCommand_Finalize(in_cmd);
					self->fCookie.fLinkAnalysisIsAbort = slim_true;
					return SLIM_E_NOMEM;
				}
			}
			in_reply->uSetLocation.fDoRequestContent = slim_false;
		}
		break;
	case SLIM_BRCOMMAND_QUERY_REQUESTINCLUSION:
		in_cmd->u.RequestInclusion.fContentRequest.fFlag |= SLIM_CONTENT_INHIBIT_WRITE_CACHE;
		break;
	case SLIM_BRCOMMAND_QUERY_HISTORYBACKFORW:
		SLIM_ASSERT(!downloading);
		in_reply->uHistoryBackForw.fDoHistoryBackForw = slim_false;
		break;
	case SLIM_BRCOMMAND_QUERY_COOKIE_DIALOG:
		in_reply->uCookieDialog.fAcceptCookie = slim_true;
		break;
	case SLIM_BRCOMMAND_QUERY_CONNECT_DIALOG:
		in_reply->uConnectDialog.fDoConnect = !TBrowserCommand_ConnectDialog_IsReposting(&in_cmd->u.ConnectDialog);
		break;
	case SLIM_BRCOMMAND_QUERY_AUTH_DIALOG:
		in_reply->uAuthDialog.fConfirmed = slim_false;
		if (in_cmd->u.AuthDialog.fUserName &&
			in_cmd->u.AuthDialog.fPassword &&
			HTTPStream_IsAuthorized(TBrowser_HTTPStreamClass(in_handler->fBrowser),
				in_cmd->u.AuthDialog.fURL, in_cmd->u.AuthDialog.fTarget,
				in_cmd->u.AuthDialog.fProxyHost, in_cmd->u.AuthDialog.fProxyPort,
				&in_cmd->u.AuthDialog.fRealm)) {
			username = String_NewTS(in_cmd->u.AuthDialog.fUserName);
			if (username) {
				password = String_NewTS(in_cmd->u.AuthDialog.fPassword);
				if (password) {
					in_reply->uAuthDialog.fConfirmed = slim_true;
					in_reply->uAuthDialog.fKeepUserName = in_cmd->u.AuthDialog.fKeepUserName;
					in_reply->uAuthDialog.fKeepPassword = in_cmd->u.AuthDialog.fKeepPassword;
					in_reply->uAuthDialog.fUserName = TString_Lock(username);
					in_reply->uAuthDialog.fPassword = TString_Lock(password);
					TBrowser_ReplyToCommand(in_handler->fBrowser, in_cmd, in_reply);
					TString_Unlock(password);
					TString_Unlock(username);
					TString_Delete(username);
					TString_Delete(password);
					return SLIM_E_OK;
				}
				TString_Delete(username);
			}
		}
		break;
	case SLIM_BRCOMMAND_QUERY_SERVER_CERT_CONFIRM_DIALOG:
		in_reply->uServerCertConfirmDialog.fConfirmed = slim_true;
		break;
	case SLIM_BRCOMMAND_QUERY_START_SCRIPT:
		SLIM_ASSERT(!downloading);
		in_reply->uStartScript.fAllowStart = slim_true;
		break;
	case SLIM_BRCOMMAND_QUERY_OPEN_WINDOW:
		SLIM_ASSERT(!downloading);
		in_reply->uOpenWindow.fDoRequestContent = slim_false;
		break;
	case SLIM_BRCOMMAND_QUERY_CLOSE_WINDOW:
		SLIM_ASSERT(!downloading);
		in_reply->uCloseWindow.fClose = slim_false;
		break;
	case SLIM_BRCOMMAND_QUERY_START_PLUGIN:
		SLIM_ASSERT(!downloading);
		in_reply->uStartPlugin.fAllowStart = slim_true;
		break;
	case SLIM_BRCOMMAND_NOTIFY_WINDOW_STATE:
		SLIM_ASSERT(!downloading);
		if (in_cmd->u.WindowState.fState == SLIM_BROWSER_WINSTATE_DOCDONE)
			TWWWAutoCrawler_SetContentDone(&self->fCrawler);
		break;
	case SLIM_BRCOMMAND_NOTIFY_PANE_STATE:
		SLIM_ASSERT(!downloading);
		if (in_cmd->u.PaneState.fState == SLIM_BROWSER_PANESTATE_DOCCHANGE
			&& in_cmd->u.PaneState.fPane == TWWWCruiser_BrowserWindow(self)->fRootPane)
			TWWWAutoCrawler_SetContentChanged(&self->fCrawler);
		break;
	default:
		break;
	}
	TBrowser_ReplyToCommand(in_handler->fBrowser, in_cmd, in_reply);
	return SLIM_E_OK;
}

#ifdef SLIM_CONFIG_USE_PAGESAVE
static slim_int
WWWCruiser_NotifyPageSaveItem(TBrowserPageSaveInfo *in_info, TBrowserPageSaveItem *in_item)
{
	TWWWCruiser *self;
	slim_int flag;
	slim_pix pix;

	SLIM_ENTER(WWWCruiser_NotifyPageSaveItem);

	if (in_item == slim_nil)
		return SLIM_E_OK;

	self = (TWWWCruiser *)TBrowserPageSaveInfo_NotificationReceiver(in_info);
	if (self->fCollectedURLList != slim_pix_nil) {
		flag = SLIM_FLAG_NONE;

		if (in_item->fInclusionInfo & SLIM_PAGESAVE_REQ_IMAGE)
			flag |= SLIM_NF_CRUISE_IMAGE_REQUESTED;
		if (in_item->fInclusionInfo & SLIM_PAGESAVE_REQ_EXT_CSS)
			flag |= SLIM_NF_CRUISE_EXTCSS_REQUESTED;
		if (in_item->fInclusionInfo & SLIM_PAGESAVE_REQ_EXT_SCRIPT)
			flag |= SLIM_NF_CRUISE_EXTSCRIPT_REQUESTED;
		if (in_item->fInclusionInfo & SLIM_PAGESAVE_REQ_NSP_STREAM)
			flag |= SLIM_NF_CRUISE_NSPSTREAM_REQUESTED;

		if (in_item->fInclusionInfo & SLIM_PAGESAVE_CTSHAS_IMAGE) {
			if (!(in_item->fInclusionInfo & SLIM_PAGESAVE_REQ_IMAGE) ||
				!(in_item->fInclusionInfo & SLIM_PAGESAVE_SAVE_IMAGE))
				flag |= SLIM_NF_CRUISE_IMAGE_LACKED;
		}
		if (in_item->fInclusionInfo & SLIM_PAGESAVE_CTSHAS_EXT_CSS) {
			if (!(in_item->fInclusionInfo & SLIM_PAGESAVE_REQ_EXT_CSS) ||
				!(in_item->fInclusionInfo & SLIM_PAGESAVE_SAVE_EXT_CSS))
				flag |= SLIM_NF_CRUISE_EXTCSS_LACKED;
		}
		if (in_item->fInclusionInfo & SLIM_PAGESAVE_CTSHAS_EXT_SCRIPT) {
			if (!(in_item->fInclusionInfo & SLIM_PAGESAVE_REQ_EXT_SCRIPT) ||
				!(in_item->fInclusionInfo & SLIM_PAGESAVE_SAVE_EXT_SCRIPT))
				flag |= SLIM_NF_CRUISE_EXTSCRIPT_LACKED;
		}
		if (in_item->fInclusionInfo & SLIM_PAGESAVE_CTSHAS_NSP_STREAM) {
			if (!(in_item->fInclusionInfo & SLIM_PAGESAVE_REQ_NSP_STREAM) ||
				!(in_item->fInclusionInfo & SLIM_PAGESAVE_SAVE_NSP_STREAM))
				flag |= SLIM_NF_CRUISE_NSPSTREAM_LACKED;
		}

		pix = TWWWCruiser_AddCollectedURL(self, in_item->fURL, flag);
		if (pix == slim_pix_nil)
			return SLIM_E_NOMEM;
	}
	return SLIM_E_OK;
}

static slim_int
WWWCruiser_NotifyAliasURL(TBrowserPageSaveInfo *in_info, TURLString in_url,
						  TURLString in_alias_url, slim_int in_alias_type)
{
	TWWWCruiser *self;
	slim_int flag;
	slim_pix pix;

	SLIM_ENTER(WWWCruiser_NotifyAliasURL);

	self = (TWWWCruiser *)TBrowserPageSaveInfo_NotificationReceiver(in_info);
	if (self->fCollectedURLList != slim_pix_nil) {
		if (TWWWCruiser_CollectedURLFlag(self, in_url, &flag)) {
			pix = TWWWCruiser_AddCollectedURL(self, in_alias_url, flag);
			if (pix == slim_pix_nil)
				return SLIM_E_NOMEM;
		} else {
			SLIM_ASSERT(slim_false);
		}
	}
	return SLIM_E_OK;
}
#endif

/* API */

SLIM_API slim_bool
TWWWCruiser_Initialize(TWWWCruiser *self, TBrowser *in_browser,
					   slim_int in_cache_mode, slim_int in_pscache_mode)
{
	TBrowserWindow *window;
	slim_pix pix;

	SLIM_ENTER(TWWWCruiser_Initialize);

	slim_memset(self, 0, sizeof(TWWWCruiser));
	if (!TWWWCruiser_TreeInitialize(self))
		return slim_false;

	self->fEntryRoot = slim_pix_nil;
	self->fItemQueue = slim_pix_nil;
	self->fURLAccessControlList = slim_pix_nil;

	pix = TWWWCruiser_NewDummy(self);
	if (pix == slim_pix_nil)
		goto error_exit;
	self->fEntryRoot = pix;
	pix = TWWWCruiser_NewDummy(self);
	if (pix == slim_pix_nil)
		goto error_exit;
	self->fItemQueue = pix;
	pix = TWWWCruiser_NewDummy(self);
	if (pix == slim_pix_nil)
		goto error_exit;
	self->fURLAccessControlList = pix;

	pix = slim_pix_nil;
#ifdef SLIM_CONFIG_USE_PAGESAVE_CACHE
	if ((in_pscache_mode & (SLIM_PSCACHE_MODE_FLAG_USE_PSCACHE|SLIM_PSCACHE_MODE_FLAG_FOR_COLLECTING))
		!= (SLIM_PSCACHE_MODE_FLAG_USE_PSCACHE|SLIM_PSCACHE_MODE_FLAG_FOR_COLLECTING)) {
		pix = TWWWCruiser_NewDummy(self);
		if (pix == slim_pix_nil)
			goto error_exit;
	}
#endif
	self->fCollectedURLList = pix;

	if (!TWWWAutoCrawler_Initialize(&self->fCrawler, in_browser, in_cache_mode))
		goto error_exit;

	THash_Initialize(&self->fACLHash, SLIM_CONFIG_CRUISE_ACL_HASHSIZE,
					 SLIM_OFFSETOF(TWWWCruiserHost, fHashNext), (slim_opaque)self, slim_nil,
					 WWWCruiserHost_GetHashKey, WWWCruiserHost_ItemHash, WWWCruiserHost_ExtHash,
					 WWWCruiserHost_HashEqual, WWWCruiserHost_HashLock, WWWCruiserHost_HashUnlock,
					 &self->fACLHashTable[0]);
	THash_Initialize(&self->fURLHash, SLIM_CONFIG_CRUISE_COL_HASHSIZE,
					 SLIM_OFFSETOF(TWWWCruiserURL, fHashNext), (slim_opaque)self, slim_nil,
					 WWWCruiserURL_GetHashKey, WWWCruiserURL_ItemHash, WWWCruiserURL_ExtHash,
					 WWWCruiserURL_HashEqual, WWWCruiserURL_HashLock, WWWCruiserURL_HashUnlock,
					 &self->fURLHashTable[0]);
	self->fCurrentItem = slim_pix_nil;
	self->fPrefImageEnabled = SLIM_FLAG_NONE;
	self->fPrefImageDisabled = SLIM_DEPOT_IMAGE_DISABLES;
	self->fPrefCSSEnabled = SLIM_FLAG_NONE;
	self->fPrefCSSDisabled = SLIM_DEPOT_DISABLE_CSS_LINK|SLIM_DEPOT_DISABLE_CSS_IMPORT;
	self->fPrefScriptEnabled = SLIM_FLAG_NONE;
	self->fPrefScriptDisabled = SLIM_DEPOT_DISABLE_SCRIPT_SRC;
	self->fBrowser = in_browser;
	self->fClientPullSave = in_browser->fPageDepotClass.fFlag & SLIM_DEPOT_DISABLE_CLIENTPULL;

	window = TWWWAutoCrawler_BrowserWindow(&self->fCrawler);
	TBrowser_WindowSetQueryRequestInclMask(in_browser, window,
		SLIM_BRWIN_QUERY_REQINCL_IMAGE | SLIM_BRWIN_QUERY_REQINCL_EXT_CSS | SLIM_BRWIN_QUERY_REQINCL_EXT_SCRIPT |
		SLIM_BRWIN_QUERY_REQINCL_NSP_STREAM | SLIM_BRWIN_QUERY_REQINCL_OBJECT | SLIM_BRWIN_QUERY_REQINCL_DOM);

	/* avoid needless image decoding */
	TBrowser_WindowDeleteDispensableImage(in_browser, window, SLIM_INT_MIN);
	TBrowser_WindowSetWaitDecodeImage(in_browser, window, SLIM_PREF_WAITDECODEIMAGE_ONDEMAND);

	/* not collect src anchor in NF3 core */
	self->fCrawler.fCollectAnchors = slim_false;

#ifdef SLIM_CONFIG_USE_PAGESAVE_CACHE
	/* PageSaveCache */
	self->fPSCacheModeSave = TBrowser_PageSaveCacheMode(in_browser);
	switch (in_pscache_mode) {
	case SLIM_PSCACHE_MODE_COLLECT_SINGLE:
	case SLIM_PSCACHE_MODE_COLLECT_HYBRID:
		break;
	default:
		in_pscache_mode = SLIM_PSCACHE_MODE_DISABLE;
		break;
	}
	TBrowser_SetPageSaveCacheMode(in_browser, in_pscache_mode);
#endif

	/* command handlers */
	TBrowserCommandHandler_Initialize(&self->fDefDownloadCmdHandler,
		in_browser, WWWCruiser_HandleCommand, (slim_opaque)self);
	TBrowserCommandHandler_Initialize(&self->fDefCruiseCmdHandler,
		in_browser, WWWCruiser_HandleCommand, (slim_opaque)self);
	TWWWAutoCrawler_SetCommandHandler(&self->fCrawler, &self->fDefCruiseCmdHandler);
	self->fDownloadCmdHandler = &self->fDefDownloadCmdHandler;

	TWWWCruiserCookie_Tidy(&self->fCookie, slim_true);

	return slim_true;

error_exit:
	TWWWCruiser_TreeFinalize(self);
	return slim_false;
}

SLIM_API void
TWWWCruiser_Finalize(TWWWCruiser *self)
{
	SLIM_ENTER(TWWWCruiser_Finalize);

	TWWWCruiserCookie_Tidy(&self->fCookie, slim_false);

	TBrowserCommandHandler_Finalize(&self->fDefCruiseCmdHandler);
	TBrowserCommandHandler_Finalize(&self->fDefDownloadCmdHandler);
#ifdef SLIM_CONFIG_USE_PAGESAVE_CACHE
	TBrowser_SetPageSaveCacheMode(self->fBrowser, self->fPSCacheModeSave);
#endif
	self->fBrowser->fPageDepotClass.fFlag &= ~SLIM_DEPOT_DISABLE_CLIENTPULL;
	self->fBrowser->fPageDepotClass.fFlag |= (self->fClientPullSave & SLIM_DEPOT_DISABLE_CLIENTPULL);
	TWWWAutoCrawler_Finalize(&self->fCrawler);
	TWWWCruiser_MakeEmpty0(self);
	TWWWCruiser_TreeFinalize(self);
	THash_Finalize(&self->fURLHash);
	THash_Finalize(&self->fACLHash);
}

SLIM_API TBrowserWindow *
TWWWCruiser_BrowserWindow(TWWWCruiser *self)
{
	SLIM_ENTER(TWWWCruiser_BrowserWindow);

	return TWWWAutoCrawler_BrowserWindow(&self->fCrawler);
}

SLIM_API void
TWWWCruiser_SetDownloadCommandHandler(TWWWCruiser *self, TBrowserCommandHandler *in_handler)
{
	SLIM_ENTER(TWWWCruiser_SetDownloadCommandHandler);

	if (in_handler == slim_nil)
		self->fDownloadCmdHandler = &self->fDefDownloadCmdHandler;
	else
		self->fDownloadCmdHandler = in_handler;
}

SLIM_API void
TWWWCruiser_SetCruiseCommandHandler(TWWWCruiser *self, TBrowserCommandHandler *in_handler)
{
	SLIM_ENTER(TWWWCruiser_SetCruiseCommandHandler);

	if (in_handler == slim_nil)
		TWWWAutoCrawler_SetCommandHandler(&self->fCrawler, &self->fDefCruiseCmdHandler);
	else
		TWWWAutoCrawler_SetCommandHandler(&self->fCrawler, in_handler);
}

SLIM_API slim_bool
TWWWCruiser_RegisterEntrySpec(TWWWCruiser *self, TWWWCruiserEntrySpec *in_spec)
{
	slim_pix entry_pix, item_pix;

	SLIM_ENTER(TWWWCruiser_RegisterEntrySpec);

	if (in_spec->fBase.fURL == slim_nil)
		return slim_true;

	entry_pix = TWWWCruiser_AddEntry(self, in_spec->fBase.fURL, in_spec->fBase.fDepth, in_spec->fBase.fFlag);
	if (entry_pix == slim_pix_nil)
		return slim_false;
	item_pix = TWWWCruiser_AddItem(self, entry_pix, in_spec->fBase.fURL, in_spec->fReferer, 0, slim_true);
	if (item_pix == slim_pix_nil)
		return slim_false;
	return slim_true;
}

SLIM_API TURLString
TWWWCruiser_CurrentURL(TWWWCruiser *self)
{
	TWWWCruiserItem *item;
	TURLString url;

	SLIM_ENTER(TWWWCruiser_CurrentURL);

	if (self->fCurrentItem == slim_pix_nil)
		return slim_nil;

	item = TWWWCruiser_LocateItem(self, self->fCurrentItem);
	url = item->fURL;
	TWWWCruiser_UnlocateItem(self, self->fCurrentItem);

	return url;
}

SLIM_API TURLString
TWWWCruiser_CurrentRefererURL(TWWWCruiser *self)
{
	TWWWCruiserItem *item;
	TURLString url;

	SLIM_ENTER(TWWWCruiser_CurrentRefererURL);

	if (self->fCurrentItem == slim_pix_nil)
		return slim_nil;

	item = TWWWCruiser_LocateItem(self, self->fCurrentItem);
	url = item->fReferer;
	TWWWCruiser_UnlocateItem(self, self->fCurrentItem);

	return url;
}

SLIM_API TURLString
TWWWCruiser_CurrentTopURL(TWWWCruiser *self)
{
	TWWWCruiserEntry *entry;
	TWWWCruiserItem *item;
	TURLString url;
	slim_pix entry_pix;

	SLIM_ENTER(TWWWCruiser_CurrentTopURL);

	if (self->fCurrentItem == slim_pix_nil)
		return slim_nil;

	item = TWWWCruiser_LocateItem(self, self->fCurrentItem);
	entry_pix = item->fEntryPix;
	TWWWCruiser_UnlocateItem(self, self->fCurrentItem);

	entry = TWWWCruiser_LocateEntry(self, entry_pix);
	url = entry->fURL;
	TWWWCruiser_UnlocateEntry(self, entry_pix);

	return url;
}

SLIM_API slim_int
TWWWCruiser_CurrentDepth(TWWWCruiser *self)
{
	TWWWCruiserItem *item;
	slim_int depth;

	SLIM_ENTER(TWWWCruiser_CurrentDepth);

	if (self->fCurrentItem == slim_pix_nil)
		return -1;

	item = TWWWCruiser_LocateItem(self, self->fCurrentItem);
	depth = item->fDepth;
	TWWWCruiser_UnlocateItem(self, self->fCurrentItem);

	return depth;
}

SLIM_API TURLString
TWWWCruiser_NextURL(TWWWCruiser *self)
{
	TWWWCruiserEntry *entry;
	TWWWCruiserItem *item;
	TURLString url;
	slim_pix search_entry_pix, entry_pix, item_pix;
	slim_bool depth_first;

	SLIM_ENTER(TWWWCruiser_NextURL);

	TWWWCruiserCookie_Tidy(&self->fCookie, slim_false);

retry:
	if (self->fCurrentItem) {
		item = TWWWCruiser_LocateItem(self, self->fCurrentItem);
		search_entry_pix = item->fEntryPix;
		TWWWCruiser_UnlocateItem(self, self->fCurrentItem);
		TWWWCruiser_TidyItem(self, self->fCurrentItem);
		TWWWCruiser_RemoveItem(self, self->fCurrentItem);
		self->fCurrentItem = slim_pix_nil;
	} else {
		search_entry_pix = slim_pix_nil;
	}
	if (search_entry_pix != slim_pix_nil) {
		entry = TWWWCruiser_LocateEntry(self, search_entry_pix);
		depth_first = (entry->fFlag & SLIM_NF_CRUISE_FLAG_DEPTH_FIRST_TRAV);
		TWWWCruiser_UnlocateEntry(self, search_entry_pix);
		if (!depth_first)
			search_entry_pix = slim_pix_nil;
	}

	url = slim_nil;
	item_pix = TWWWCruiser_FirstChild(self, self->fItemQueue);
	entry_pix = slim_pix_nil;
	while (item_pix != slim_pix_nil) {
		item = TWWWCruiser_LocateItem(self, item_pix);
		if (search_entry_pix == slim_pix_nil || search_entry_pix == item->fEntryPix) {
			url = item->fURL;	/* just refernece */
			entry_pix = item->fEntryPix;
		}
		TWWWCruiser_UnlocateItem(self, item_pix);
		if (url)
			break;
		item_pix = TWWWCruiser_NextItem(self, item_pix);
	}

	self->fCurrentItem = item_pix;
	if (url != slim_nil) {
		SLIM_ASSERT(entry_pix != slim_pix_nil);
		if (!TWWWCruiser_SetWindowPref(self, url, entry_pix))
			goto retry;
	}
	return url;
}

SLIM_API slim_int
TWWWCruiser_StartCurrentURL(TWWWCruiser *self)
{
	TURLString url, referer;
	slim_int err;

	SLIM_ENTER(TWWWCruiser_StartCurrentURL);

	url = TWWWCruiser_CurrentURL(self);
	if (url == slim_nil)
		return SLIM_E_INVAL;
	referer = TWWWCruiser_CurrentRefererURL(self);
	err = TWWWAutoCrawler_SetLocationWithReferer(&self->fCrawler,
			TURLString_Lock(url), TURLString_Length(url), referer);
	TURLString_Unlock(url);

	return err;
}

SLIM_API slim_int
TWWWCruiser_Progress(TWWWCruiser *self)
{
	slim_int poll;

	SLIM_ENTER(TWWWCruiser_Progress);

	if (!self->fCookie.fTraversing) {
		SLIM_LOG_FUNCENTER(TWWWAutoCrawler, Progress, &self->fCrawler, (""));
		poll = TWWWAutoCrawler_Progress(&self->fCrawler);
		SLIM_LOG_FUNCEXIT(("ret=%s", slimGetPollName(poll)));
		if (poll != SLIM_E_OK) {
			return poll;
		}
		if (self->fCookie.fLinkAnalysisIsAbort) {
			return SLIM_E_NOMEM;
		}
		if (!TWWWCruiser_CollectClientPull(self)) {
			return SLIM_E_NOMEM;
		}
	}

	poll = TWWWCruiser_CollectPaneAnchors(self);
	if (poll == SLIM_E_WOULDBLOCK || poll == SLIM_E_IOSLEEP)
		return poll;

	TWWWCruiserCookie_Tidy(&self->fCookie, slim_false);
	if (poll != SLIM_E_OK)
		return poll;

	return SLIM_E_OK;
}

#ifdef SLIM_CONFIG_USE_PAGESAVE
SLIM_API void
TWWWCruiser_PreparePageSaveSerialize(TWWWCruiser *self, TBrowserPageSaveInfo *in_info,
									 slim_char *in_filename, slim_int in_len)
{
	slim_bool use_psc, collect;

	SLIM_ENTER(TWWWCruiser_PreparePageSaveSerialize);

	use_psc = collect = slim_false;
#ifdef SLIM_CONFIG_USE_PAGESAVE_CACHE
	if (TBrowser_PageSaveCacheMode(self->fBrowser) & SLIM_PSCACHE_MODE_FLAG_USE_PSCACHE) {
		use_psc = slim_true;
		if (TBrowser_PageSaveCacheMode(self->fBrowser) & SLIM_PSCACHE_MODE_FLAG_FOR_COLLECTING)
			collect = slim_true;
	}
#endif

	if (use_psc) {
		SLIM_ASSERT(collect);
#ifdef SLIM_CONFIG_USE_PAGESAVE_CACHE
		TBrowser_PageSaveInfoSetNotifyCache(self->fBrowser, in_info, in_filename, in_len);
#endif
	} else {
		TBrowserPageSaveInfo_SetNotificationReceiver(in_info, (slim_opaque)self);
		TBrowserPageSaveInfo_SetNtfyItemCompletedProc(in_info, WWWCruiser_NotifyPageSaveItem);
		TBrowserPageSaveInfo_SetNtfyAliasURLProc(in_info, WWWCruiser_NotifyAliasURL);
	}
}
#endif

SLIM_API void
TWWWCruiserEntrySpec_Initialize(TWWWCruiserEntrySpec *self)
{
	SLIM_ENTER(TWWWCruiserEntrySpec_Initialize);

	self->fBase.fURL = slim_nil;
	self->fBase.fFlag = SLIM_FLAG_NONE;
	self->fBase.fDepth = 0;
	self->fReferer = slim_nil;
}

SLIM_API void
TWWWCruiserEntrySpec_Finalize(TWWWCruiserEntrySpec *self)
{
	SLIM_ENTER(TWWWCruiserEntrySpec_Finalize);

	if (self->fBase.fURL)
		TURLString_Delete(self->fBase.fURL);
	if (self->fReferer)
		TURLString_Delete(self->fReferer);
	TWWWCruiserEntrySpec_Initialize(self);
}

SLIM_API slim_bool
TWWWCruiserEntrySpec_SetURL(TWWWCruiserEntrySpec *self, TURLString in_url)
{
	TURLString url;

	SLIM_ENTER(TWWWCruiserEntrySpec_SetURL);

	if (in_url == slim_nil)
		return slim_true;
	url = URLString_NewUS(in_url);
	if (url == slim_nil)
		return slim_false;
	if (self->fBase.fURL)
		TURLString_Delete(self->fBase.fURL);
	self->fBase.fURL = url;
	return slim_true;
}

SLIM_API slim_bool
TWWWCruiserEntrySpec_SetReferer(TWWWCruiserEntrySpec *self, TURLString in_referer)
{
	TURLString url;

	SLIM_ENTER(TWWWCruiserEntrySpec_SetReferer);

	if (in_referer == slim_nil)
		return slim_true;
	url = URLString_NewUS(in_referer);
	if (url == slim_nil)
		return slim_false;
	if (self->fReferer)
		TURLString_Delete(self->fReferer);
	self->fReferer = url;
	return slim_true;
}

SLIM_API void
TWWWCruiserEntrySpec_SetFlag(TWWWCruiserEntrySpec *self, slim_int in_flag)
{
	SLIM_ENTER(TWWWCruiserEntrySpec_SetFlag);

	self->fBase.fFlag = in_flag;
}

SLIM_API void
TWWWCruiserEntrySpec_SetDepth(TWWWCruiserEntrySpec *self, slim_int in_depth)
{
	SLIM_ENTER(TWWWCruiserEntrySpec_SetDepth);

	self->fBase.fDepth = in_depth;
}

