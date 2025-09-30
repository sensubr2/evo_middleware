/*
	nf_download.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libnf.h>
#include <slim/private/token/hphdr.h>
#include <slim/private/token/hpstr.h>

/* private functions */

static void
TDownloader_WakeUp(TDownloader *self)
{
	if (self->fWakeUpProc)
		(*self->fWakeUpProc)(self);
}

static void
TDownloadItem_Tidy(TDownloadItem *self, slim_bool in_new)
{
	SLIM_ENTER(TDownloadItem_Tidy);

	if (!in_new) {
		if (self->fStreamContent) {
			TStreamContent_Abort(self->fStreamContent);
			TStreamContent_Close(self->fStreamContent);
		}
		if (self->fFileName)
			TFixedString_Delete(self->fFileName);
		if (self->fFileDesc != -1) {
			SLIM_LOG_FUNCENTER(File, Close, self->fFileDesc, ("(TDownloadItem Tidy)"));
			slimFileClosePeer(self->fFileDesc);
			SLIM_LOG_FUNCEXIT((""));
		}
		if (self->fRequestedURL)
			TURLString_Delete(self->fRequestedURL);
		if (self->fRefererURL)
			TURLString_Delete(self->fRefererURL);
		if (self->fValidatorETag)
			TString_Delete(self->fValidatorETag);
		if (self->fValidatorDate)
			TString_Delete(self->fValidatorDate);
	}
	self->fEntryPix = slim_pix_nil;
	self->fFlag = SLIM_FLAG_NONE;
	self->fStreamContent = slim_nil;
	self->fRequestedURL = slim_nil;
	self->fRefererURL = slim_nil;
	self->fContentType = SLIM_MIME_UNCERTAIN;
	self->fTotalLength = -1;
	self->fPartialLength = 0;
	self->fCurrentLength = 0;
	self->fValidatorETag = slim_nil;
	self->fValidatorDate = slim_nil;
	self->fFileName = slim_nil;
	self->fFileDesc = -1;
#ifdef EBL_PATCHES_Bug1042
	self->fStatus = 0;
#endif
	TDownloadItem_SetState(self, SLIM_NF_BRDWNLDR_ITEM_TIDIED);
}

static slim_int
TDownloadItem_CheckRange(TDownloadItem *self)
{
	slim_int status_code, cont_len, total_len;

	SLIM_ENTER(TDownloadItem_CheckRange);

	if (self->fStreamContent) {
		status_code = TStreamContent_StatusCode(self->fStreamContent);
		cont_len = TStreamContent_OriginLength(self->fStreamContent);
		if (slim_inet_parse_content_range(TStreamContent_HTTPHeader(self->fStreamContent),
				status_code, cont_len, slim_nil, slim_nil, &total_len) == SLIM_E_OK) {
			self->fTotalLength = total_len;
		} else {
			self->fTotalLength = cont_len;
		}
	}
	return self->fTotalLength;
}

static void
TDownloader_SetStateAndUpdateItem(TDownloader *self, TDownloadItem *item, slim_int in_state)
{
	slim_int state;

	SLIM_ENTER(TDownloader_SetStateAndUpdateItem);

	state = TDownloadItem_State(item);
	if (state == in_state)
		return;
	switch (state) {
	case SLIM_NF_BRDWNLDR_ITEM_DOWNLOAD:
		self->fDownloadingItems--;
		break;
	case SLIM_NF_BRDWNLDR_ITEM_WAITREQ:
		self->fWaitRequestItems--;
		break;
	}
	
	TDownloadItem_SetState(item, in_state);
	switch (in_state) {
	case SLIM_NF_BRDWNLDR_ITEM_DOWNLOAD:
		self->fDownloadingItems++;
		break;
	case SLIM_NF_BRDWNLDR_ITEM_WAITREQ:
		self->fWaitRequestItems++;
		break;
	}
	
	if (self->fDownloadingItems < 0) {
		SLIM_ASSERT(slim_false);
		self->fDownloadingItems = 0;
	}
	if (self->fWaitRequestItems < 0) {
		SLIM_ASSERT(slim_false);
		self->fWaitRequestItems = 0;
	}
}

static slim_int
TDownloader_OpenFile(TDownloader *self, TDownloadItem *in_item, slim_bool in_overwrite)
{
	slim_char *fname;
	slim_int flag, fd, off, err = SLIM_E_GENERIC;

	SLIM_ENTER(TDownloader_OpenFile);

	if (in_item->fFileDesc == -1 && in_item->fFileName) {
		fname = TFixedString_Lock(in_item->fFileName);
		flag = SLIM_STREAM_WRITE | SLIM_STREAM_CREATE;
		if (in_overwrite)
			flag |= SLIM_STREAM_TRUNCATE;	/* overwrite */
		SLIM_LOG_FUNCENTER(File, Open, 0, ("open %s 0x%08x (TDownloader OpenFile)", fname, flag));
		fd = slimFileOpenPeer(fname, flag);
		SLIM_LOG_FUNCEXIT(("ret=%d", fd));
		if (fd != -1) {
			if (in_overwrite) {
				err = SLIM_E_OK;
			} else {
				/* append: check file size */
				SLIM_LOG_FUNCENTER(File, Seek, fd, ("(TDownloader OpenFile)"));
				off = slimFileSeekPeer(fd, 0, SLIM_SEEK_END);
				SLIM_LOG_FUNCEXIT(("ret=%d", off));
				if (off == in_item->fPartialLength) {
					err = SLIM_E_OK;
				} else {
					SLIM_LOG_FUNCENTER(File, Close, fd, ("(TDownloader OpenFile)"));
					slimFileClosePeer(fd);
					SLIM_LOG_FUNCEXIT((""));
					fd = -1;
					err = SLIM_E_INVAL;
				}
			}
			in_item->fFileDesc = fd;
		}
		TFixedString_Unlock(in_item->fFileName);
	}
	return err;
}

static void
TDownloader_ItemCloseStream(TDownloader *self, TDownloadItem *in_item, slim_pix in_item_pix)
{
	TDownloadEntry *entry;
	slim_int avail_len;

	SLIM_ENTER(TDownloadItem_CloseStream);

	if (in_item->fStreamContent) {
		if (in_item->fCurrentLength > 0) {
			avail_len = TStreamContent_AvailLength(in_item->fStreamContent);
			in_item->fPartialLength += in_item->fCurrentLength - avail_len;	/* consumed length */
		}
		in_item->fCurrentLength = 0;
		if (TStreamContent_IsError(in_item->fStreamContent))
			in_item->fFlag |= SLIM_NF_BRDWNLDR_FLAG_ERROR;
		if (TStreamContent_CheckDone(in_item->fStreamContent)
			&& in_item->fTotalLength == -1)
			in_item->fTotalLength = in_item->fPartialLength;
#ifdef EBL_PATCHES_Bug1042
		if (in_item->fPartialLength == in_item->fTotalLength
			&& in_item->fStatus != 1)
#else
		if (in_item->fPartialLength == in_item->fTotalLength)
#endif
			in_item->fFlag |= SLIM_NF_BRDWNLDR_FLAG_COMPLETE;
		TStreamContent_Close(in_item->fStreamContent);
		in_item->fStreamContent = slim_nil;
		TDownloader_SetStateAndUpdateItem(self, in_item, SLIM_NF_BRDWNLDR_ITEM_DORMANT);
		if (in_item->fEntryPix) {
			entry = TDownloader_LockItem(self, in_item->fEntryPix);
			if (entry->fNotifyContentDoneProc)
				(*entry->fNotifyContentDoneProc)(self, in_item_pix);
			TDownloader_UnlockItem(self, in_item->fEntryPix);
		}
	}
	if (in_item->fFileDesc != -1) {
		SLIM_LOG_FUNCENTER(File, Close, in_item->fFileDesc, ("(TDownloader ItemCloseStream)"));
		slimFileClosePeer(in_item->fFileDesc);
		SLIM_LOG_FUNCEXIT((""));
		in_item->fFileDesc = -1;
	}
}

slim_int
TDownloader_RequestStreamDownload(TDownloader *self, TDownloadItem *in_item, TContentRequest *in_req)
{
	TContent cont;
	slim_int err;

	SLIM_ENTER(TDownloader_RequestStreamDownload);

	SLIM_ASSERT(in_item->fStreamContent == slim_nil);

	in_item->fFlag &= ~SLIM_NF_BRDWNLDR_FLAG_WAITREPLY;
	err = Content_Open(self->fContentClass, in_req, &cont);
	if (err == SLIM_E_OK) {
		if (in_item->fContentType != SLIM_MIME_UNCERTAIN)
			TContent_SetContentType(cont, in_item->fContentType);
		err = StreamContent_OpenByContent(self->fContentClass, cont, &in_item->fStreamContent);
		TContent_Close(cont);
		if (err == SLIM_E_OK) {
			if (in_item->fFileName && in_item->fFileDesc == -1)
				err = TDownloader_OpenFile(self, in_item, (in_item->fPartialLength == 0));
			TDownloader_SetStateAndUpdateItem(self, in_item, SLIM_NF_BRDWNLDR_ITEM_DOWNLOAD);
		}
	}
	return err;
}

static slim_int
TDownloader_QueryRequestStreamDownload(TDownloader *self, TDownloadItem *in_item, slim_pix in_item_pix)
{
	TContentRequest req;
	TString str;
	TStringFormatCookie cookie;
	slim_int len, err;
	slim_bool ok;
	slim_char buf[11];

	SLIM_ENTER(TDownloader_QueryRequestStreamDownload);

	SLIM_ASSERT(in_item->fStreamContent == slim_nil);

	if (in_item->fFlag & SLIM_NF_BRDWNLDR_FLAG_WAITREPLY)
		return SLIM_E_WOULDBLOCK;

	err = TContentRequest_I18NInitializeUS(&req, self->fContentClass,
				SLIM_CONTENT_CACHE_NOCACHE | SLIM_CONTENT_BY_USER
					| SLIM_CONTENT_INHIBIT_WRITE_CACHE | SLIM_CONTENT_DISABLE_INFLATE,
				SLIM_CONTENT_METHOD_GET, in_item->fRefererURL, in_item->fRequestedURL,
				SLIM_CHARSET_US_ASCII /* Ugh!: */, slim_nil);
	if (err != SLIM_E_OK)
		return err;

	if (in_item->fPartialLength > 0 && !(in_item->fFlag & SLIM_NF_BRDWNLDR_FLAG_NOT_RESUMABLE)) {
		str = in_item->fValidatorETag ? in_item->fValidatorETag : in_item->fValidatorDate;
		if (str) {
			ok = TContentRequest_AddHTTPHeaderByID(&req, SLIM_TKID_HPHDR_If_Range_,
												   TString_Lock(str), TString_Length(str));
			TString_Unlock(str);
			if (!ok) {
				err = SLIM_E_NOMEM;
				goto nomem;
			}
		}

		str = String_NewSS(SLIM_TKNAM_HPSTR_bytes_, SLIM_TKLEN_HPSTR_bytes_);
		if (!str) {
			err = SLIM_E_NOMEM;
			goto nomem;
		}
		len = slim_format_int(buf, in_item->fPartialLength);
		TString_ContinueFormat(str, &cookie, SLIM_TKLEN_HPSTR_bytes_);
		ok = TString_FormatSS(str, &cookie, buf, len) && TString_FormatCS(str, &cookie, SLIM_T("-"));
		TString_EndFormat(str, &cookie);
		if (ok) {
			ok = TContentRequest_AddHTTPHeaderByID(&req, SLIM_TKID_HPHDR_Range_,
												   TString_Lock(str), TString_Length(str));
			TString_Unlock(str);
		}
		TString_Delete(str);
		if (!ok) {
			err = SLIM_E_NOMEM;
			goto nomem;
		}
	}

	if (self->fQueryRequestContentProc)
		err = (*self->fQueryRequestContentProc)(self, in_item_pix, &req);
	else
		err = SLIM_E_GENERIC;	/* Ugh!: cancel request */

	switch (err) {
	case SLIM_E_OK:
		err = TDownloader_RequestStreamDownload(self, in_item, &req);
		break;
	case SLIM_E_WOULDBLOCK:
		in_item->fFlag |= SLIM_NF_BRDWNLDR_FLAG_WAITREPLY;
		break;
	default:
		break;
	}

nomem:
	TContentRequest_Finalize(&req);
	return err;
}

static slim_int
TDownloader_DownloadingItemProgress(TDownloader *self, TDownloadItem *in_item, slim_pix in_item_pix)
{
	TDownloadEntry *entry;
	TString validator;
	slim_int type, len, prev_len;
	slim_bool content_avail;

	SLIM_ENTER(TDownloader_DownloadingItemProgress);

	SLIM_ASSERT(in_item->fStreamContent);
	if (in_item->fStreamContent == slim_nil)
		return SLIM_INT_MAX;

	content_avail = TStreamContent_IsContentAvail(in_item->fStreamContent);
	type = TStreamContent_ContentType(in_item->fStreamContent);
	len = TStreamContent_CurrentLength(in_item->fStreamContent);
	prev_len = in_item->fCurrentLength;
	
	if (content_avail && prev_len == 0) {
		TDownloadItem_CheckRange(in_item);

		if (in_item->fValidatorETag) {
			TString_Delete(in_item->fValidatorETag);
			in_item->fValidatorETag = slim_nil;
		}
		validator = TContentSpec_ValidatorETag(TStreamContent_ContentSpec(in_item->fStreamContent));
		if (validator) {
			in_item->fValidatorETag = String_NewTS(validator);
			/* Ugh!: handle memory error */
		}

		if (in_item->fValidatorDate) {
			TString_Delete(in_item->fValidatorDate);
			in_item->fValidatorDate = slim_nil;
		}
		validator = TContentSpec_ValidatorDate(TStreamContent_ContentSpec(in_item->fStreamContent));
		if (validator) {
			in_item->fValidatorDate = String_NewTS(validator);
			if (in_item->fValidatorDate == slim_nil) {
				/* Ugh!: handle memory error */
			}
		}

		if (in_item->fEntryPix) {
			entry = TDownloader_LockItem(self, in_item->fEntryPix);
			if (entry->fNotifyContentAvailProc)
				(*entry->fNotifyContentAvailProc)(self, in_item_pix);
			TDownloader_UnlockItem(self, in_item->fEntryPix);
		}
	}
	if (len != prev_len || TStreamContent_AvailLength(in_item->fStreamContent) > 0) {
		SLIM_ASSERT(len > 0);
		SLIM_ASSERT(prev_len <= len);
		in_item->fCurrentLength = len;
		if (in_item->fEntryPix) {
			entry = TDownloader_LockItem(self, in_item->fEntryPix);
			if (entry->fNotifyContentProgressProc)
				(*entry->fNotifyContentProgressProc)(self, in_item_pix);
			TDownloader_UnlockItem(self, in_item->fEntryPix);
		}
	}
	if (type != in_item->fContentType) {
		SLIM_ASSERT(in_item->fContentType == SLIM_MIME_UNCERTAIN);
		in_item->fContentType = type;
		if (in_item->fEntryPix) {
#ifdef EBL_PATCHES_Bug1042
			if(in_item->fTotalLength != in_item->fPartialLength) {
#endif
			entry = TDownloader_LockItem(self, in_item->fEntryPix);
			if (entry->fNotifyContentTypeAvailProc)
				(*entry->fNotifyContentTypeAvailProc)(self, in_item_pix);
			TDownloader_UnlockItem(self, in_item->fEntryPix);
#ifdef EBL_PATCHES_Bug1042
			}
#endif
		}
	}
	if (TStreamContent_AvailLength(in_item->fStreamContent) == 0
		&& TStreamContent_CheckDone(in_item->fStreamContent)) {
		TDownloader_ItemCloseStream(self, in_item, in_item_pix);
	}
	if (in_item->fStreamContent == slim_nil)
		return SLIM_INT_MAX;
	return 0;
}

/* API */

SLIM_API slim_bool
TDownloader_Initialize(TDownloader *self, TDataArena *in_arena, TContentClass *in_content_class, slim_opaque in_userdata)
{
	slim_pix pix;

	SLIM_ENTER(TDownloader_Initialize);

	slim_memset(self, 0, sizeof(TDownloader));
	self->fFlag = SLIM_FLAG_NONE;
	self->fDataArena = in_arena;
	self->fContentClass = in_content_class;
	pix = TDownloader_NewItem(self, 1);
	if (pix == slim_pix_nil)
		return slim_false;
	self->fEntryList = pix;
	pix = TDownloader_NewItem(self, 1);
	if (pix == slim_pix_nil)
		return slim_false;
	self->fItemQueue = pix;
	self->fDownloadingItems = 0;
	self->fWaitRequestItems = 0;
	self->fMaxConnections = 0;
	self->fQueryRequestContentProc = slim_nil;
	self->fWakeUpProc = slim_nil;
	self->fUserData = in_userdata;
	return slim_true;
}

SLIM_API void
TDownloader_Finalize(TDownloader *self)
{
	slim_pix item_pix, entry_pix;
	TDownloadEntry *entry;
	TDownloadItem *item;

	SLIM_ENTER(TDownloader_Finalize);

	item_pix = TDownloader_FirstChild(self, self->fItemQueue);
	while (item_pix) {
		item = TDownloader_LockItem(self, item_pix);
		TDownloadItem_Tidy(item, slim_false);
		TDownloader_UnlockItem(self, item_pix);
		item_pix = TDownloader_NextItem(self, item_pix);
	}

	entry_pix = TDownloader_FirstChild(self, self->fEntryList);
	while (entry_pix) {
		entry = TDownloader_LockItem(self, entry_pix);
		if (entry->fTidyEntryProc)
			(*entry->fTidyEntryProc)(self, entry);
		TDownloader_UnlockItem(self, entry_pix);
		entry_pix = TDownloader_NextItem(self, entry_pix);
	}

	self->fDownloadingItems = 0;
	self->fWaitRequestItems = 0;
}

SLIM_API slim_int
TDownloader_Progress(TDownloader *self)
{
	TDownloadItem *item;
	slim_int result, state, sleep, min_sleep = SLIM_INT_MAX;
	slim_pix item_pix, next_item_pix;
	slim_bool need_del;

	SLIM_ENTER(TDownloader_Progress);

	item_pix = TDownloader_FirstChild(self, self->fItemQueue);
	while (item_pix) {
		need_del = slim_false;
		next_item_pix = TDownloader_NextItem(self, item_pix);
		item = TDownloader_LockItem(self, item_pix);
		state = TDownloadItem_State(item);
		switch (state) {
		case SLIM_NF_BRDWNLDR_ITEM_DORMANT:
		case SLIM_NF_BRDWNLDR_ITEM_WAITREQ:
			break;
		case SLIM_NF_BRDWNLDR_ITEM_DOWNLOAD:
		case SLIM_NF_BRDWNLDR_ITEM_NEEDCONSUME:
			SLIM_LOG_FUNCENTER(TDownloader, DownloadingItemProgress, self, (""));
			sleep = TDownloader_DownloadingItemProgress(self, item, item_pix);
			SLIM_LOG_FUNCEXIT(("ret=%d", sleep));
			min_sleep = SLIM_MIN(sleep, min_sleep);
			break;
		case SLIM_NF_BRDWNLDR_ITEM_WAITDELETE:
			TDownloadItem_Tidy(item, slim_false);
			need_del = slim_true;
			break;
		case SLIM_NF_BRDWNLDR_ITEM_TIDIED:
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		TDownloader_UnlockItem(self, item_pix);
		if (need_del)
			TDownloader_RemoveItem(self, item_pix);
		item_pix = next_item_pix;
	}

	item_pix = TDownloader_FirstChild(self, self->fItemQueue);
	while (item_pix) {
		next_item_pix = TDownloader_NextItem(self, item_pix);
		item = TDownloader_LockItem(self, item_pix);
		if (TDownloadItem_State(item) == SLIM_NF_BRDWNLDR_ITEM_WAITREQ &&
			!(item->fFlag & SLIM_NF_BRDWNLDR_FLAG_WAITREPLY) &&
		    (self->fMaxConnections <= 0 || self->fMaxConnections > self->fDownloadingItems)) {
			result = TDownloader_QueryRequestStreamDownload(self, item, item_pix);
			switch (result) {
			case SLIM_E_OK:
				/* TDownloader_SetStateAndUpdateItem(self, item, SLIM_NF_BRDWNLDR_ITEM_DOWNLOAD); */
				SLIM_LOG_FUNCENTER(TDownloader, DownloadingItemProgress, self, (""));
				sleep = TDownloader_DownloadingItemProgress(self, item, item_pix);
				SLIM_LOG_FUNCEXIT(("ret=%d", sleep));
				min_sleep = SLIM_MIN(sleep, min_sleep);
				break;
			case SLIM_E_WOULDBLOCK:
				break;
			default:
				/* Ugh!: error handling */
				TDownloader_SetStateAndUpdateItem(self, item, SLIM_NF_BRDWNLDR_ITEM_DORMANT);
				item->fFlag |= SLIM_NF_BRDWNLDR_FLAG_ERROR;
				break;
			}
		}
		TDownloader_UnlockItem(self, item_pix);
		item_pix = next_item_pix;
	}

	return min_sleep;
}

SLIM_API slim_pix
TDownloader_FindItemByURL(TDownloader *self, TURLString in_url)
{
	slim_pix item_pix;
	TDownloadItem *item;
	TURLString url;

	SLIM_ENTER(TDownloader_FindItemByURL);

	item_pix = TDownloader_FirstChild(self, self->fItemQueue);
	while (item_pix) {
		item = TDownloader_LocateItem(self, item_pix);
		url = item->fRequestedURL;
		TDownloader_UnlocateItem(self, item_pix);
		if (URLSchemeInfo_CompareURL(self->fContentClass->fURLSchemeInfoClass,
			in_url, url, SLIM_URLSS_CMP_NOFRAGMENT))
			return item_pix;
		item_pix = TDownloader_NextItem(self, item_pix);
	}
	return slim_pix_nil;
}

SLIM_API slim_pix
TDownloader_RegisterEntry(TDownloader *self, TDownloadEntry *in_entry)
{
	TDownloadEntry *entry;
	slim_pix entry_pix;

	SLIM_ENTER(TDownloader_RegisterEntry);

	entry_pix = TDownloader_NewItem(self, in_entry->fSize);
	if (entry_pix == slim_pix_nil)
		return slim_pix_nil;
	entry = TDownloader_LocateItem(self, entry_pix);
	slim_memcpy(entry, in_entry, in_entry->fSize);
	TDownloader_UnlocateItem(self, entry_pix);
	TDownloader_ChainChildLast(self, self->fEntryList, entry_pix);
	return entry_pix;
}

SLIM_API slim_pix
TDownloader_FindEntry(TDownloader *self, slim_int in_entry_type, slim_int in_mimetype, slim_char *in_s)
{
	TDownloadEntry *entry;
	slim_int len;
	slim_pix entry_pix;

	SLIM_ENTER(TDownloader_FindEntry);

	entry_pix = TDownloader_FirstChild(self, self->fEntryList);
	while (entry_pix) {
		entry = TDownloader_LocateItem(self, entry_pix);
		if (in_entry_type == SLIM_NF_BRDWNLDR_ENTRYTYPE_ALL || in_entry_type == entry->fEntryType) {
			if (in_mimetype == entry->fMIMEType && entry->fMIMEType != SLIM_MIME_UNCERTAIN) {
				TDownloader_UnlocateItem(self, entry_pix);
				break;
			}
		}
		TDownloader_UnlocateItem(self, entry_pix);
		entry_pix = TDownloader_NextItem(self, entry_pix);
	}
	if (entry_pix)
		return entry_pix;
	
	/* in_s is URL or File-Path or Suffix */
	len = slim_strlen(in_s);
	entry_pix = TDownloader_FirstChild(self, self->fEntryList);
	while (entry_pix) {
		entry = TDownloader_LocateItem(self, entry_pix);
		if (in_entry_type == SLIM_NF_BRDWNLDR_ENTRYTYPE_ALL || in_entry_type == entry->fEntryType) {
			if (entry->fSuffix && slim_inet_check_suffix(in_s, len, entry->fSuffix)) {
				TDownloader_UnlocateItem(self, entry_pix);
				break;
			}
		}
		TDownloader_UnlocateItem(self, entry_pix);
		entry_pix = TDownloader_NextItem(self, entry_pix);
	}
	return entry_pix;
}

/* item operation */

SLIM_API slim_pix
TDownloader_AppendItemByURL(TDownloader *self, TURLString in_url, TURLString in_referer)
{
	TDownloadItem *item;
	slim_pix item_pix;
	slim_bool ok = slim_true;

	SLIM_ENTER(TDownloader_AppendItemByURL);

	item_pix = TDownloader_FindItemByURL(self, in_url);
	if (item_pix)
		return item_pix;

	item_pix = TDownloader_NewItem(self, sizeof(TDownloadItem));
	if (item_pix == slim_pix_nil)
		return slim_pix_nil;

	item = TDownloader_LockItem(self, item_pix);
	TDownloadItem_Tidy(item, slim_true);
	TDownloader_SetStateAndUpdateItem(self, item, SLIM_NF_BRDWNLDR_ITEM_DORMANT);
	if (in_url) {
		item->fRequestedURL = URLString_NewUS(in_url);
		if (item->fRequestedURL == slim_nil)
			ok = slim_false;
	}
	if (in_referer) {
		item->fRefererURL = URLString_NewUS(in_referer);
		if (item->fRefererURL == slim_nil)
			ok = slim_false;
	}
	if (!ok)
		TDownloadItem_Tidy(item, slim_false);
	TDownloader_UnlockItem(self, item_pix);

	if (ok) {
		TDownloader_ChainChildLast(self, self->fItemQueue, item_pix);
	} else {
		TDownloader_RemoveItem(self, item_pix);
		item_pix = slim_pix_nil;
	}
	TDownloader_WakeUp(self);
	return item_pix;
}

SLIM_API slim_pix
TDownloader_AppendItemByContent(TDownloader *self, TContent in_content)
{
	TDownloadItem *item;
	TURLString url;
	TString validator;
	slim_pix item_pix = slim_pix_nil;
	slim_bool ok = slim_true;

	SLIM_ENTER(TDownloader_AppendItemByContent);

	if (in_content == slim_nil)
		return slim_pix_nil;

	url = TContent_OriginalURL(in_content);
	if (url)
		item_pix = TDownloader_FindItemByURL(self, url);
	if (item_pix == slim_pix_nil) {
		url = TContent_URL(in_content);
		item_pix = TDownloader_FindItemByURL(self, url);
	}
	if (item_pix) {
		item = TDownloader_LockItem(self, item_pix);
		if (item->fStreamContent) {
			TContent_Abort(in_content);
		} else {
/*//    				ok = (StreamContent_OpenByContent(self->fContentClass,
//    						in_content, &item->fStreamContent) == SLIM_E_OK); //pause->download again
*/
				/* TODO: replace state, url, referer, type, len, validator */
		}
		item->fFlag |=SLIM_NF_BRDWNLDR_ITEM_AGAIN;
		TDownloader_UnlockItem(self, item_pix);
		if (!ok)
			return slim_pix_nil;
		return item_pix;
	}

	item_pix = TDownloader_NewItem(self, sizeof(TDownloadItem));
	if (item_pix == slim_pix_nil)
		return slim_pix_nil;

	item = TDownloader_LockItem(self, item_pix);
	TDownloadItem_Tidy(item, slim_true);
	TDownloader_SetStateAndUpdateItem(self, item, SLIM_NF_BRDWNLDR_ITEM_DOWNLOAD);
	url = TContent_OriginalURL(in_content);
	if (url == slim_nil)
		url = TContent_URL(in_content);
	if (ok && url) {
		item->fRequestedURL = URLString_NewUS(url);
		if (item->fRequestedURL == slim_nil)
			ok = slim_false;
	}
	url = TContent_RefererX(in_content);
	if (ok && url) {
		item->fRefererURL = URLString_NewUS(url);
		if (item->fRefererURL == slim_nil)
			ok = slim_false;
	}
	item->fTotalLength = TContent_OriginLength(in_content);
	/* item->fPartialLength = 0; */
	item->fCurrentLength = TContent_CurrentLength(in_content);
	item->fContentType = TContent_ContentType(in_content);
	validator = TContentSpec_ValidatorETag(TContent_ContentSpec(in_content));
	if (ok && validator) {
		item->fValidatorETag = String_NewTS(validator);
		if (item->fValidatorETag == slim_nil)
			ok = slim_false;
	}
	validator = TContentSpec_ValidatorDate(TContent_ContentSpec(in_content));
	if (ok && validator) {
		item->fValidatorDate = String_NewTS(validator);
		if (item->fValidatorDate == slim_nil)
			ok = slim_false;
	}
	if (ok) {
		ok = (StreamContent_OpenByContent(self->fContentClass,
				in_content, &item->fStreamContent) == SLIM_E_OK);
		if (ok && TStreamContent_CheckDone(item->fStreamContent)
		    && TStreamContent_AvailLength(item->fStreamContent) == 0)
			TDownloader_ItemCloseStream(self, item, item_pix);
	}

	if (!ok)
		TDownloadItem_Tidy(item, slim_false);
	TDownloader_UnlockItem(self, item_pix);

	if (ok) {
		TDownloader_ChainChildLast(self, self->fItemQueue, item_pix);
	} else {
		TDownloader_RemoveItem(self, item_pix);
		item_pix = slim_pix_nil;
	}
	TDownloader_WakeUp(self);
	return item_pix;
}

SLIM_API slim_pix
TDownloader_AppendItemByStreamContent(TDownloader *self, TStreamContent in_stream)
{
	TDownloadItem *item;
	TURLString url;
	TString validator;
	slim_pix item_pix = slim_pix_nil;
	slim_bool ok = slim_true;

	SLIM_ENTER(TDownloader_AppendItemByStreamContent);

	if (in_stream == slim_nil)
		return slim_pix_nil;

	url = TStreamContent_OriginalURL(in_stream);
	if (url)
		item_pix = TDownloader_FindItemByURL(self, url);
	if (item_pix == slim_pix_nil) {
		url = TStreamContent_URL(in_stream);
		item_pix = TDownloader_FindItemByURL(self, url);
	}
	if (item_pix) {
		item = TDownloader_LockItem(self, item_pix);
		if (item->fStreamContent) {
			TStreamContent_Abort(in_stream);
			TStreamContent_Close(in_stream);
		} else {
			item->fStreamContent = in_stream;
			/* TODO: replace state, url, referer, type, len, validator */
		}
		TDownloader_UnlockItem(self, item_pix);
		if (!ok)
			return slim_pix_nil;
		return item_pix;
	}

	item_pix = TDownloader_NewItem(self, sizeof(TDownloadItem));
	if (item_pix == slim_pix_nil)
		return slim_pix_nil;

	item = TDownloader_LockItem(self, item_pix);
	TDownloadItem_Tidy(item, slim_true);
	TDownloader_SetStateAndUpdateItem(self, item, SLIM_NF_BRDWNLDR_ITEM_DOWNLOAD);
	url = TStreamContent_OriginalURL(in_stream);
	if (url == slim_nil)
		url = TStreamContent_URL(in_stream);
	if (ok && url) {
		item->fRequestedURL = URLString_NewUS(url);
		if (item->fRequestedURL == slim_nil)
			ok = slim_false;
	}
	url = TStreamContent_RefererX(in_stream);
	if (ok && url) {
		item->fRefererURL = URLString_NewUS(url);
		if (item->fRefererURL == slim_nil)
			ok = slim_false;
	}
	item->fTotalLength = TStreamContent_OriginLength(in_stream);
	/* item->fPartialLength = 0; */
	item->fCurrentLength = TStreamContent_CurrentLength(in_stream);
	item->fContentType = TStreamContent_ContentType(in_stream);
	validator = TContentSpec_ValidatorETag(TStreamContent_ContentSpec(in_stream));
	if (ok && validator) {
		item->fValidatorETag = String_NewTS(validator);
		if (item->fValidatorETag == slim_nil)
			ok = slim_false;
	}
	validator = TContentSpec_ValidatorDate(TStreamContent_ContentSpec(in_stream));
	if (ok && validator) {
		item->fValidatorDate = String_NewTS(validator);
		if (item->fValidatorDate == slim_nil)
			ok = slim_false;
	}
	if (ok) {
		item->fStreamContent = in_stream;
		if (TStreamContent_CheckDone(item->fStreamContent)
		    && TStreamContent_AvailLength(item->fStreamContent) == 0)
			TDownloader_ItemCloseStream(self, item, item_pix);
	}

	if (!ok)
		TDownloadItem_Tidy(item, slim_false);
	TDownloader_UnlockItem(self, item_pix);

	if (ok) {
		TDownloader_ChainChildLast(self, self->fItemQueue, item_pix);
	} else {
		TDownloader_RemoveItem(self, item_pix);
		item_pix = slim_pix_nil;
	}
	TDownloader_WakeUp(self);
	return item_pix;
}

SLIM_API void
TDownloader_DeleteItem(TDownloader *self, slim_pix in_item_pix)
{
	TDownloadItem *item;

	SLIM_ENTER(TDownloader_DeleteItem);

	/* Item is not deleted immediately. It will be deleted in TDownloader_Progress(). */

	TDownloader_StopItem(self, in_item_pix);
	item = TDownloader_LocateItem(self, in_item_pix);
	TDownloader_SetStateAndUpdateItem(self, item, SLIM_NF_BRDWNLDR_ITEM_WAITDELETE);
	TDownloader_UnlocateItem(self, in_item_pix);
	TDownloader_WakeUp(self);
}

SLIM_API void
TDownloader_BindItemAndEntry(TDownloader *self, slim_pix in_item_pix, slim_pix in_entry_pix)
{
	TDownloadItem *item;
	TDownloadEntry *entry;

	SLIM_ENTER(TDownloader_BindItemAndEntry);

	item = TDownloader_LockItem(self, in_item_pix);
	item->fEntryPix = in_entry_pix;
	entry = TDownloader_LockItem(self, item->fEntryPix);
	if (item->fStreamContent
		&& TStreamContent_IsContentAvail(item->fStreamContent)
		&& entry->fNotifyContentAvailProc)
		(*entry->fNotifyContentAvailProc)(self, in_item_pix);
	if (item->fContentType != SLIM_MIME_UNCERTAIN
		&& entry->fNotifyContentTypeAvailProc)
		(*entry->fNotifyContentTypeAvailProc)(self, in_item_pix);
	if (item->fCurrentLength > 0
		&& entry->fNotifyContentProgressProc)
		(*entry->fNotifyContentProgressProc)(self, in_item_pix);
	if ((item->fFlag & SLIM_NF_BRDWNLDR_FLAG_COMPLETE)
		&& entry->fNotifyContentDoneProc)
		(*entry->fNotifyContentDoneProc)(self, in_item_pix);
	TDownloader_UnlockItem(self, item->fEntryPix);
	TDownloader_UnlockItem(self, in_item_pix);
}

SLIM_API slim_int
TDownloader_StartItemX(TDownloader *self, slim_pix in_item_pix, slim_bool in_force)
{
	TDownloadItem *item;
	slim_int state, ret;

	SLIM_ENTER(TDownloader_StartItemX);

	item = TDownloader_LocateItem(self, in_item_pix);
	state = TDownloadItem_State(item);
	if (state == SLIM_NF_BRDWNLDR_ITEM_DORMANT
		&& !(item->fFlag & SLIM_NF_BRDWNLDR_FLAG_COMPLETE)
		&& (in_force || !(item->fFlag & SLIM_NF_BRDWNLDR_FLAG_ERROR))) {
		TDownloader_SetStateAndUpdateItem(self, item, SLIM_NF_BRDWNLDR_ITEM_WAITREQ);
		item->fFlag &= ~SLIM_NF_BRDWNLDR_FLAG_ERROR;
		ret = SLIM_E_OK;
	} else {
		ret = SLIM_E_INVAL;
	}
	TDownloader_UnlocateItem(self, in_item_pix);
	TDownloader_WakeUp(self);
	return ret;
}

SLIM_API slim_int
TDownloader_StopItem(TDownloader *self, slim_pix in_item_pix)
{
	TDownloadItem *item;

	SLIM_ENTER(TDownloader_StopItem);

	if (!TDownloader_ItemIsActive(self, in_item_pix))
		return SLIM_E_INVAL;

	item = TDownloader_LockItem(self, in_item_pix);
	if (item->fStreamContent) {
		TStreamContent_Abort(item->fStreamContent);
		TDownloader_SetStateAndUpdateItem(self, item, SLIM_NF_BRDWNLDR_ITEM_NEEDCONSUME);
	} else {
		SLIM_ASSERT(item->fStreamContent);
	}
	TDownloader_UnlockItem(self, in_item_pix);
	TDownloader_WakeUp(self);
	return SLIM_E_OK;
}

SLIM_API slim_int
TDownloader_SetFileName(TDownloader *self, slim_pix in_item_pix, slim_char *in_filename)
{
	TDownloadItem *item;
	TFixedString fname;
	slim_int err = SLIM_E_OK;

	SLIM_ENTER(TDownloader_SetFileName);

	item = TDownloader_LockItem(self, in_item_pix);
	if (item->fFileDesc == -1) {
		fname = FixedString_NewCS(in_filename);
		if (fname) {
			if (item->fFileName)
				TFixedString_Delete(item->fFileName);
			item->fFileName = fname;
		} else {
			if (item->fFileDesc != -1) {
				SLIM_LOG_FUNCENTER(File, Close, item->fFileDesc, ("(TDownloader SetFileName)"));
				slimFileClosePeer(item->fFileDesc);
				SLIM_LOG_FUNCEXIT((""));
				item->fFileDesc = -1;
			}
			err = SLIM_E_NOMEM;
		}
		if (err == SLIM_E_OK && item->fStreamContent)
			err = TDownloader_OpenFile(self, item, (item->fPartialLength == 0));
		if (err == SLIM_E_INVAL) {
			/* should query overwriting? */
		}
	} else {
		/* now writing, error */
	}
	TDownloader_UnlockItem(self, in_item_pix);
	return err;
}

SLIM_API TStreamContent
TDownloader_StreamContent(TDownloader *self, slim_pix in_item_pix)
{
	TDownloadItem *item;
	TStreamContent stream;

	SLIM_ENTER(TDownloader_StreamContent);

	item = TDownloader_LocateItem(self, in_item_pix);
	stream = item->fStreamContent;
	TDownloader_UnlocateItem(self, in_item_pix);
	return stream;
}

SLIM_API slim_int
TDownloader_WriteStreamData(TDownloader *self, slim_pix in_item_pix, slim_int in_len)
{
	TDownloadItem *item;
	slim_byte *p;
	slim_int len, w, w_len = 0;

	SLIM_ENTER(TDownloader_WriteStreamData);

	item = TDownloader_LockItem(self, in_item_pix);
	if (item->fStreamContent) {
		len = TStreamContent_AvailLength(item->fStreamContent);
		len = SLIM_MIN(len, in_len);
		p = TStreamContent_LockData(item->fStreamContent);
		if (item->fFileDesc == -1) {
			w_len = len;
		} else {
			for (; len > 0; p += w, len -= w) {
				SLIM_LOG_FUNCENTER(File, Write, item->fFileDesc, ("size=%d (TDownloader WriteStreamData)", len));
				w = slimFileWritePeer(item->fFileDesc, p, len);
				SLIM_LOG_FUNCEXIT(("ret=%d", w));
				if (w <= 0)
					break;
				w_len += w;
			}
		}
		TStreamContent_UnlockData(item->fStreamContent);
		TStreamContent_Consume(item->fStreamContent, w_len);
	}
	TDownloader_UnlockItem(self, in_item_pix);
	return w_len;
}

SLIM_API TURLString
TDownloader_ItemURL(TDownloader *self, slim_pix in_item_pix)
{
	TDownloadItem *item;
	TURLString url;

	SLIM_ENTER(TDownloader_ItemURL);

	item = TDownloader_LocateItem(self, in_item_pix);
	url = item->fRequestedURL;
	TDownloader_UnlocateItem(self, in_item_pix);
	return url;		/* reference */
}

SLIM_API TURLString
TDownloader_ItemReferer(TDownloader *self, slim_pix in_item_pix)
{
	TDownloadItem *item;
	TURLString url;

	SLIM_ENTER(TDownloader_ItemReferer);

	item = TDownloader_LocateItem(self, in_item_pix);
	url = item->fRefererURL;
	TDownloader_UnlocateItem(self, in_item_pix);
	return url;		/* reference */
}

SLIM_API slim_int
TDownloader_ItemMIMEType(TDownloader *self, slim_pix in_item_pix)
{
	TDownloadItem *item;
	slim_int type;

	SLIM_ENTER(TDownloader_ItemMIMEType);

	item = TDownloader_LocateItem(self, in_item_pix);
	type = item->fContentType;
	TDownloader_UnlocateItem(self, in_item_pix);
	return type;
}

SLIM_API TFixedString
TDownloader_ItemFileName(TDownloader *self, slim_pix in_item_pix)
{
	TDownloadItem *item;
	TFixedString filename;

	SLIM_ENTER(TDownloader_ItemFileName);

	item = TDownloader_LocateItem(self, in_item_pix);
	filename = item->fFileName;
	TDownloader_UnlocateItem(self, in_item_pix);
	return filename;
}

SLIM_API slim_int
TDownloader_ItemTotalSize(TDownloader *self, slim_pix in_item_pix)
{
	TDownloadItem *item;
	slim_int len;

	SLIM_ENTER(TDownloader_ItemTotalSize);

	item = TDownloader_LocateItem(self, in_item_pix);
	len = item->fTotalLength;
	TDownloader_UnlocateItem(self, in_item_pix);
	return len;
}

SLIM_API slim_int
TDownloader_ItemAvailSize(TDownloader *self, slim_pix in_item_pix)
{
	TDownloadItem *item;
	slim_int len;

	SLIM_ENTER(TDownloader_ItemAvailSize);

	item = TDownloader_LocateItem(self, in_item_pix);
	len = item->fPartialLength;
	if (item->fStreamContent)
		len += TStreamContent_AvailLength(item->fStreamContent);
	TDownloader_UnlocateItem(self, in_item_pix);
	return len;
}

SLIM_API slim_bool
TDownloader_ItemIsActive(TDownloader *self, slim_pix in_item_pix)
{
	TDownloadItem *item;
	slim_int state;

	SLIM_ENTER(TDownloader_ItemIsActive);

	item = TDownloader_LocateItem(self, in_item_pix);
	state = TDownloadItem_State(item);
	TDownloader_UnlocateItem(self, in_item_pix);

	switch (state) {
	case SLIM_NF_BRDWNLDR_ITEM_WAITREQ:
	case SLIM_NF_BRDWNLDR_ITEM_DOWNLOAD:
		return slim_true;
	default:
		return slim_false;
	}
}

SLIM_API slim_bool
TDownloader_ItemStreamDataIsAvail(TDownloader *self, slim_pix in_item_pix)
{
	TDownloadItem *item;
	slim_bool avail;

	SLIM_ENTER(TDownloader_ItemStreamDataIsActive);

	item = TDownloader_LocateItem(self, in_item_pix);
	avail = (item->fStreamContent && TStreamContent_AvailLength(item->fStreamContent) > 0) ? slim_true : slim_false;
	TDownloader_UnlocateItem(self, in_item_pix);
	return avail;
}

SLIM_API slim_bool
TDownloader_ItemIsResumable(TDownloader *self, slim_pix in_item_pix)
{
	TDownloadItem *item;
	slim_bool resumable;

	SLIM_ENTER(TDownloader_ItemIsActive);

	item = TDownloader_LocateItem(self, in_item_pix);
	resumable = (item->fFlag & SLIM_NF_BRDWNLDR_FLAG_NOT_RESUMABLE) ? slim_false : slim_true;
	TDownloader_UnlocateItem(self, in_item_pix);
	return resumable;
}

SLIM_API slim_pix
TDownloader_ItemEntry(TDownloader *self, slim_pix in_item_pix)
{
	TDownloadItem *item;
	slim_pix entry_pix;

	SLIM_ENTER(TDownloader_ItemEntry);

	item = TDownloader_LocateItem(self, in_item_pix);
	entry_pix = item->fEntryPix;
	TDownloader_UnlocateItem(self, in_item_pix);
	return entry_pix;
}

#ifdef SLIM_CONFIG_DEBUG
void
TDownloader_DumpEntryList(TDownloader *self)
{
	slim_pix entry_pix;
	TDownloadEntry *entry;

	SLIM_DP(("------------ Start DownloadEntry dump --------------"));

	entry_pix = TDownloader_FirstChild(self, self->fEntryList);
	while (entry_pix) {
		entry = TDownloader_LockItem(self, entry_pix);
		SLIM_DP(("size = %d, entry type = %d, MIMEType = '%s', suffix = '%s'",
			entry->fSize, entry->fEntryType,
			MIMEInfo_IDToCS(self->fContentClass->fMIMEInfoClass, entry->fMIMEType), entry->fSuffix));
		TDownloader_UnlockItem(self, entry_pix);
		entry_pix = TDownloader_NextItem(self, entry_pix);
	}

	SLIM_DP(("------------ Finish DownloadEntry dump --------------"));
}

void
TDownloader_DumpItemList(TDownloader *self)
{
	slim_int state, download = 0, wait_req = 0;
	SLIM_ROM slim_char * str;
	slim_pix item_pix;
	TDownloadItem *item;
	SLIM_PRIVATE SLIM_ROM slim_char * SLIM_ROM state_str[SLIM_NF_BRDWNLDR_ITEM_STATES] = {
		SLIM_T("Tidied"), SLIM_T("Dormant"), SLIM_T("WaitReq"),
		SLIM_T("Download"), SLIM_T("NeedConsume"), SLIM_T("WaitDelete")
	};

	SLIM_DP(("------------ Start DownloadItem dump --------------"));

	item_pix = TDownloader_FirstChild(self, self->fItemQueue);
	while (item_pix) {
		item = TDownloader_LockItem(self, item_pix);
		state = TDownloadItem_State(item);
		if (state >= 0 && state < SLIM_NF_BRDWNLDR_ITEM_STATES)
			str = state_str[state];
		else
			str = SLIM_T("Unknown State");
		if (state == SLIM_NF_BRDWNLDR_ITEM_DOWNLOAD)
			download++;
		else if (state ==SLIM_NF_BRDWNLDR_ITEM_WAITREQ)
			wait_req++;
		SLIM_DP(("entry = %8x, state = %s, stream = %8x, url = '%s', referer = '%s',",
			item->fEntryPix, str, item->fStreamContent,
			item->fRequestedURL ? TURLString_Lock(item->fRequestedURL) : SLIM_T("(nil)"),
			item->fRefererURL ? TURLString_Lock(item->fRefererURL) : SLIM_T("(nil)")));
		if (item->fRequestedURL)
			TURLString_Unlock(item->fRequestedURL);
		if (item->fRefererURL)
			TURLString_Unlock(item->fRefererURL);
		SLIM_DP(("    MIMEType = '%s', total len = %d, partial len = %d, current len = %d,",
			MIMEInfo_IDToCS(self->fContentClass->fMIMEInfoClass, item->fContentType),
			item->fTotalLength, item->fPartialLength, item->fCurrentLength));
		SLIM_DP(("    ETag = '%s', Date = '%s', file = '%s', desc = %d",
			item->fValidatorETag ? TString_Lock(item->fValidatorETag) : SLIM_T("(nil)"),
			item->fValidatorDate ? TString_Lock(item->fValidatorDate) : SLIM_T("(nil)"),
			item->fFileName ? TFixedString_Lock(item->fFileName) : SLIM_T("(nil)"), item->fFileDesc));
		if (item->fValidatorETag)
			TString_Unlock(item->fValidatorETag);
		if (item->fValidatorDate)
			TString_Unlock(item->fValidatorDate);
		if (item->fFileName)
			TFixedString_Unlock(item->fFileName);
		TDownloader_UnlockItem(self, item_pix);
		item_pix = TDownloader_NextItem(self, item_pix);
	}

	SLIM_DP(("downloading items = %d (%d)", self->fDownloadingItems, download));
	SLIM_DP(("downloading items = %d (%d)", self->fWaitRequestItems, wait_req));

	SLIM_DP(("------------ Finish DownloadItem dump --------------"));
}
#endif
