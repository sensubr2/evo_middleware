/*
	slim_helper_app.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#define THelperApp_TreeInitialize(self) (slim_true)
#define THelperApp_TreeFinalize(self) ((void)0)
#define THelperApp_NewItem(self,size) (TDataArena_NewItem((self)->fDataArena,(size)))
#define THelperApp_FirstChild(self,pix) (TDataArena_FirstChild((self)->fDataArena,(pix)))
#define THelperApp_NextItem(self,pix) (TDataArena_NextItem((self)->fDataArena,(pix)))
#define THelperApp_RemoveItem(self,pix) {TDataArena_RemoveItem((self)->fDataArena,(pix));}
#define THelperApp_LockItem(self,pix) (TDataArena_LockItem((self)->fDataArena,(pix)))
#define THelperApp_UnlockItem(self,pix) (TDataArena_UnlockItem((self)->fDataArena,(pix)))
#define THelperApp_LocateItem(self,pix) (TDataArena_LocateItem((self)->fDataArena,(pix)))
#define THelperApp_UnlocateItem(self,pix) (TDataArena_UnlocateItem((self)->fDataArena,(pix)))
#define THelperApp_ChainChildLast(self,parent,pix) (TDataArena_ChainChildLast((self)->fDataArena,(parent),(pix)))

static slim_int THelperApp_StreamProgress(THelperApp *self, slim_pix in_stream_pix, THelperStream *in_stream, THelperEntry *in_entry);

slim_bool
THelperApp_Initialize(THelperApp *self, TBrowser *in_browser)
{
	slim_pix pix;

	self->fFlag = SLIM_FLAG_NONE;
	self->fBrowser = in_browser;
	self->fDataArena = &in_browser->fDataArena;
	if (!THelperApp_TreeInitialize(self))
		return slim_false;
	self->fEntryList = slim_pix_nil;
	pix = THelperApp_NewItem(self, 1);
	if (!pix)
		goto memory_error;
	self->fEntryList = pix;
	return slim_true;

memory_error:
	THelperApp_TreeFinalize(self);
	return slim_false;
}

void
THelperApp_Finalize(THelperApp *self)
{
	slim_pix entry_pix, stream_pix;
	THelperEntry *entry;
	THelperStream *stream;

	entry_pix = THelperApp_FirstChild(self, self->fEntryList);
	while(entry_pix) {
		/* tidy stream */
		stream_pix = THelperApp_FirstChild(self, entry_pix);
		while(stream_pix) {
			stream = THelperApp_LockItem(self, stream_pix);
			if (stream->fStreamContent) {
				TStreamContent_Abort(stream->fStreamContent);
				TStreamContent_Close(stream->fStreamContent);
				stream->fStreamContent = slim_nil;
			}
			THelperApp_UnlockItem(self, stream_pix);
			stream_pix = THelperApp_NextItem(self, stream_pix);
		}
		/* entry finalize */
		entry = THelperApp_LockItem(self, entry_pix);
		if (entry->fFinalizeProc) {
			(*entry->fFinalizeProc)(entry, self);
		}
		THelperApp_UnlockItem(self, entry_pix);
		entry_pix = THelperApp_NextItem(self, entry_pix);
	}
	THelperApp_TreeFinalize(self);
}

slim_bool
THelperApp_Register(THelperApp *self, THelperEntry *in_entry)
{
	THelperEntry *entry;
	slim_pix pix;

	SLIM_ASSERT(in_entry->fSize >= sizeof(THelperEntry));
	SLIM_ASSERT(in_entry->fExecuteProc != slim_nil || in_entry->fTypeAvailProc != slim_nil);

	pix = THelperApp_NewItem(self, in_entry->fSize);
	if (pix) {
		entry = THelperApp_LocateItem(self, pix);
		slim_memcpy(entry, in_entry, in_entry->fSize);
		THelperApp_UnlocateItem(self, pix);
		THelperApp_ChainChildLast(self, self->fEntryList, pix);
	}
	return pix != slim_pix_nil;
}

slim_int
THelperApp_Progress(THelperApp *self)
{
	slim_pix entry_pix, stream_pix, next_pix;
	THelperStream *stream;
	THelperEntry *entry;
	slim_int sleep, min_sleep;
	slim_bool tidied;

	min_sleep = SLIM_INT_MAX;

	entry_pix = THelperApp_FirstChild(self, self->fEntryList);
	while(entry_pix) {
		entry = THelperApp_LockItem(self, entry_pix);
		stream_pix = THelperApp_FirstChild(self, entry_pix);
		while(stream_pix) {
			stream = THelperApp_LockItem(self, stream_pix);
			SLIM_LOG_FUNCENTER(THelperApp, StreamProgress, self, ("entry=%d", entry));
			sleep = THelperApp_StreamProgress(self, stream_pix, stream, entry);
			SLIM_LOG_FUNCEXIT(("ret=%d", sleep));
			if (min_sleep > sleep)
				min_sleep = sleep;
			tidied = (stream->fStreamState == SLIM_HELPSTREAM_EMPTY);
			SLIM_ASSERT(SLIM_IF_THEN(tidied, stream->fStreamContent == slim_nil));
			THelperApp_UnlockItem(self, stream_pix);
			next_pix = THelperApp_NextItem(self, stream_pix);
			if (tidied) {
				THelperApp_RemoveItem(self, stream_pix);
			}
			stream_pix = next_pix;
		}
		THelperApp_UnlockItem(self, entry_pix);
		entry_pix = THelperApp_NextItem(self, entry_pix);
	}
	return min_sleep;
}

static slim_pix
THelperApp_Find(THelperApp *self, TContent in_content)
{
	THelperEntry *entry;
	slim_pix pix;
	slim_int content_type, len;
	slim_char *s;
	TURLString url;

	content_type = TContent_ContentType(in_content);

	/* mimetype */
	pix = THelperApp_FirstChild(self, self->fEntryList);
	while(pix) {
		entry = THelperApp_LocateItem(self, pix);
		if (entry->fMIMEType != SLIM_MIME_UNCERTAIN && entry->fMIMEType == content_type) {
			THelperApp_UnlocateItem(self, pix);
			return pix;
		}
		THelperApp_UnlocateItem(self, pix);
		pix = THelperApp_NextItem(self, pix);
	}
	/* suffix */
	url = TContent_URL(in_content);
	s = TURLString_Locate(url);
	len = TURLString_Length(url);
	pix = THelperApp_FirstChild(self, self->fEntryList);
	while(pix) {
		entry = THelperApp_LocateItem(self, pix);
		if (entry->fExtension && slim_inet_check_suffix(s, len, entry->fExtension)) {
			THelperApp_UnlocateItem(self, pix);
			TURLString_Unlocate(url);
			return pix;
		}
		THelperApp_UnlocateItem(self, pix);
		pix = THelperApp_NextItem(self, pix);
	}
	TURLString_Unlocate(url);
	return slim_pix_nil;
}

static slim_pix
THelperApp_NewStream(THelperApp *self, slim_pix in_entry_pix, TContent in_content)
{
	slim_pix pix;
	THelperStream *stream;
	THelperEntry *entry;
	slim_int err;

	SLIM_ASSERT(TContent_ContentType(in_content) != SLIM_MIME_UNCERTAIN);

	pix = THelperApp_NewItem(self, sizeof(THelperStream));
	if (pix) {
		stream = THelperApp_LockItem(self, pix);
		stream->fStreamState = SLIM_HELPSTREAM_TYPEAVAIL;
		err = StreamContent_OpenByContent(&self->fBrowser->fContentClass, in_content, &stream->fStreamContent);
		if (err != SLIM_E_OK) {
			THelperApp_UnlockItem(self, pix);
			THelperApp_RemoveItem(self, pix);
			return slim_pix_nil;
		}
		entry = THelperApp_LocateItem(self, in_entry_pix);
		stream->fInfo.fRegisterType = entry->fMIMEType;
		stream->fInfo.fRegisterSuffixes = entry->fExtension;
		THelperApp_UnlocateItem(self, in_entry_pix);
		THelperApp_UnlockItem(self, pix);
		THelperApp_ChainChildLast(self, in_entry_pix, pix);
	}
	return pix;
}

slim_int
THelperApp_FindAndNewStream(THelperApp *self, TContent in_content)
{
	slim_pix entry_pix, stream_pix;
	entry_pix = THelperApp_Find(self, in_content);
	if (!entry_pix)
		return SLIM_E_NOTFOUND;
	stream_pix = THelperApp_NewStream(self, entry_pix, in_content);
	if (!stream_pix)
		return SLIM_E_NOMEM;
	return SLIM_E_OK;
}

static slim_int
THelperApp_StreamProgress(THelperApp *self, slim_pix in_stream_pix, THelperStream *in_stream,
						  THelperEntry *in_entry)
{
	slim_int sleep, ret, cur_len;
	TStreamContent content;
	TBrowserVisitInfo visit_info;
	sleep = SLIM_INT_MAX;

	switch(in_stream->fStreamState) {
	case SLIM_HELPSTREAM_TYPEAVAIL:
		if(!TStreamContent_IsContentAvail(in_stream->fStreamContent) &&
		   !TStreamContent_CheckDone(in_stream->fStreamContent))
			return sleep;
		in_stream->fStreamState = SLIM_HELPSTREAM_CONTENTDONE;
		if (in_entry->fTypeAvailProc) {
			ret = (*in_entry->fTypeAvailProc)(in_entry, self, in_stream_pix);
			if (ret != SLIM_E_OK) {
				in_stream->fStreamState = SLIM_HELPSTREAM_TIDYSTREAM;
				break;
			}
		}
		/* fall through */
	case SLIM_HELPSTREAM_CONTENTDONE:
		cur_len = TStreamContent_CurrentLength(in_stream->fStreamContent);
		if(cur_len > in_stream->fPrevLength){
			if(!TBrowser_PostHelperProgressInfo(self->fBrowser, in_stream_pix)){
				sleep = 0;
				break;
			}
		}
		in_stream->fPrevLength = cur_len;

		if (!TStreamContent_CheckDone(in_stream->fStreamContent))
			break;
		in_stream->fStreamState = SLIM_HELPSTREAM_DORMANT;
		if (in_entry->fExecuteProc) {
			ret = (*in_entry->fExecuteProc)(in_entry, self, in_stream_pix);
			if (ret != SLIM_E_OK) {
				sleep = 0;
				break;
			}
		}
		/* add url to visited list if TBrowserVisitClass::fMaxEntries > 0 */
		content = in_stream->fStreamContent;
		TBrowserVisitInfo_Initialize(&visit_info);
		visit_info.fURL = TStreamContent_URL(content);
		visit_info.fRequestFlag = TStreamContent_RequestFlag(content);
		visit_info.fReferer = TStreamContent_RefererX(content);
		visit_info.fTitle = slim_nil;
		visit_info.fTitleCharSet = SLIM_CHARSET_UNKNOWN;
		slim_time_currenttime(&visit_info.fVisitTime);
		visit_info.fContentSpec = TStreamContent_ContentSpec(content);
		TBrowserVisit_Add(&self->fBrowser->fBrowserWindowClass.fBrowserVisit, &visit_info);
		TBrowserVisitInfo_Finalize(&visit_info);
		break;
	case SLIM_HELPSTREAM_DORMANT:
		break;
	case SLIM_HELPSTREAM_TIDYSTREAM:
		THelperApp_DeleteStream(self, in_stream_pix);
		break;
	}
	return sleep;
}

SLIM_API void
THelperApp_DeleteStream(THelperApp *self, slim_pix in_pix)
{
	THelperStream *stream;

	stream = THelperApp_LockItem(self, in_pix);
	stream->fStreamState = SLIM_HELPSTREAM_EMPTY;
	if (stream->fStreamContent) {
		TStreamContent_Abort(stream->fStreamContent);
		TStreamContent_Close(stream->fStreamContent);
		stream->fStreamContent = slim_nil;
	}
	THelperApp_UnlockItem(self, in_pix);
	TBrowser_ZapHelperStreamRelatedCommands(self->fBrowser, in_pix);
}

SLIM_API TStreamContent
THelperApp_StreamContent(THelperApp *self, slim_pix in_pix)
{
	TStreamContent content;
	THelperStream *stream;
	stream = THelperApp_LocateItem(self, in_pix);
	content = stream->fStreamContent;
	THelperApp_UnlocateItem(self, in_pix);
	return content;
}

slim_int
THelperApp_StreamNum(THelperApp *self)
{
	slim_int n;
	slim_pix entry_pix, stream_pix;

	n = 0;
	entry_pix = THelperApp_FirstChild(self, self->fEntryList);
	while(entry_pix) {
		stream_pix = THelperApp_FirstChild(self, entry_pix);
		while(stream_pix) {
			n++;
			stream_pix = THelperApp_NextItem(self, stream_pix);
		}
		entry_pix = THelperApp_NextItem(self, entry_pix);
	}
	return n;
}

slim_pix
THelperApp_FindStreamByX(THelperApp *self, slim_opaque in_arg, slim_int in_which)
{
	slim_pix entry_pix, stream_pix, found;
	TURLString url, target_url;
	TContentSpec spec;
	iTContent *icont;
	iTStreamContent *istream;
	THelperStream *helper_stream;

	if(!in_arg)
		return slim_pix_nil;

	switch(in_which){
	case SLIM_HELPAPP_FINDSTREAM_BY_URL:
		url = (TURLString)in_arg;
		spec = slim_nil;
		break;
	case SLIM_HELPAPP_FINDSTREAM_BY_CONTENT:
		url = slim_nil;
		icont = TContent_Locate((TContent)in_arg);
		spec = icont->fContentSpec;
		TContent_Unlocate((TContent)in_arg);
		break;
	case SLIM_HELPAPP_FINDSTREAM_BY_STREAMCONTENT:
		url = slim_nil;
		istream = TStreamContent_Locate((TStreamContent)in_arg);
		spec = istream->fContentSpec;
		TStreamContent_Unlocate((TStreamContent)in_arg);
		break;
	default:
		url = slim_nil;
		spec = slim_nil;
		SLIM_ASSERT(slim_false);
		break;
	}

	found = slim_pix_nil;
	entry_pix = THelperApp_FirstChild(self, self->fEntryList);
	while(entry_pix) {
		stream_pix = THelperApp_FirstChild(self, entry_pix);
		while(stream_pix) {
			helper_stream = THelperApp_LocateItem(self, stream_pix);
			if(helper_stream->fStreamContent){
				if(url){
					target_url = TStreamContent_URL(helper_stream->fStreamContent);
					if(TURLString_EqualUS(target_url, url))
						found = stream_pix;
				}else{
					istream = TStreamContent_Locate(helper_stream->fStreamContent);
					if(istream->fContentSpec == spec)
						found = stream_pix;
					TStreamContent_Unlocate(helper_stream->fStreamContent);
				}
			}
			THelperApp_UnlocateItem(self, stream_pix);
			if(found)
				return found;
			stream_pix = THelperApp_NextItem(self, stream_pix);
		}
		entry_pix = THelperApp_NextItem(self, entry_pix);
	}
	return slim_pix_nil;
}

