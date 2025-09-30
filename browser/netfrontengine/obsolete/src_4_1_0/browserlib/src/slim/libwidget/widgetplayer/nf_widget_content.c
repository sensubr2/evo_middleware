/*
	nf_widget_content.c
	Copyright(c) 2007-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file  nf_widget_content.c
 */

#include <slim/slim.h>
#ifdef SLIM_CONFIG_USE_WIDGET

#include <slim/widget/widgetplayer/widget/widget.h>
#include <slim/private/widget/widgetplayer/widget/widget.h>
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
#include <slim/private/widget/widgetutil/signature_xml/wsgtxml.h>
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
#include <slim/private/widget/widgetutil/reserved_name/slim_widget_reserved_name.h>

/* TWidgetContentChannel */

#define TWidgetContentChannel_Lock(self)		((iTWidgetContentChannel *)slim_handle_lock((slim_handle)(self)))
#define TWidgetContentChannel_Unlock(self)		(slim_handle_unlock((slim_handle)(self)))
#define TWidgetContentChannel_Locate(self)		((iTWidgetContentChannel *)slim_handle_locate((slim_handle)(self)))
#define TWidgetContentChannel_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

#define TWidgetContentChannel_PeekOpaque(self, name)					\
	(slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTWidgetContentChannel, name)))

#define TWidgetContentChannel_ContentEntryHandle(self)				\
	(TWidgetContentChannel_PeekOpaque(self, fContentEntryHandle))

#define TContentSpec_ContentChannelClass(self)	((TContentChannelClass *)(slim_handle_peek_ptr((slim_handle)(self), SLIM_OFFSETOF(iTContentSpec, fContentChannelClass))))
#define iTWidgetContent_MIMEInfoClass(iself) ((iself)->fBase.fClass->fMultiContentChannelClass->fBase.fMIMEInfoClass)

#define SLIM_WIDGET_DEFAULT_CONTENT_TYPE (SLIM_TKID_MIME_text_html)
#define SLIM_WIDGET_DEFAULT_CONTENT_ENCODING (SLIM_TKID_CHSET_UTF_8)
#define SLIM_WIDGET_DUMMY_MIMETYPE (SLIM_T("dummy/unknown-mimetype"))

static TContentChannel
WidgetContentChannel_New(TContentChannelClass *in_class, TContentSpec in_spec, slim_int in_flag)
{
	slim_handle obj;
	iTWidgetContentChannel *iobj;

	obj = slim_handle_zeroalloc(sizeof(iTWidgetContentChannel));
	if(obj == slim_nil) {
		return slim_nil;
	}

	iobj = (iTWidgetContentChannel *)slim_handle_locate(obj);
	iobj->fBase.fBase.fClass = in_class;
	slim_handle_unlocate(obj);

	return (TContentChannel)obj;
}

static void TWidgetContentChannel_SetContentEntryHandle(TWidgetContentChannel self, slim_opaque in_entry_handle);
static void TWidgetContentChannel_ClearContentEntryHandle(TWidgetContentChannel self);

static void
WidgetContentChannel_DeleteX(TContentChannel base, TContentSpec in_spec)
{
	iTWidgetContentChannel *iself;
	iTWidgetContent *icontent;

	iself = TWidgetContentChannel_Lock((TWidgetContentChannel)base);
	if (iself->fHasEntryHandle) {
		icontent = TWidgetContent_Lock((TWidgetContent)iself->fBase.fContent);
		slimWidgetContentEntryClosePeer(icontent->fStorage,
			TWidget_WidgetHandle(icontent->fWidget), iself->fContentEntryHandle);
		icontent->fReaders--;
		TWidgetContent_Unlock((TWidgetContent)iself->fBase.fContent);
	}
	TWidgetContentChannel_Unlock((TWidgetContentChannel)base);
}

static void
WidgetContentChannel_Delete(TContentChannel base, TContentSpec in_spec)
{
	WidgetContentChannel_DeleteX(base, in_spec);
	slim_handle_free((slim_handle)base);
}

static
void WidgetContentCannel_Abort(TContentChannel base, TContentSpec in_spec)
{
	WidgetContentChannel_DeleteX(base, in_spec);
	TWidgetContentChannel_ClearContentEntryHandle((TWidgetContentChannel)base);
}

static slim_int
WidgetContentChannel_Progress(TContentChannel base, TContentSpec in_spec, slim_int *out_sleep)
{
	iTWidgetContentChannel *iself;
	iTMultiContent *impcont;
	slim_int poll, err;

	*out_sleep = 0;
	iself = TWidgetContentChannel_Lock((TWidgetContentChannel)base);
	impcont = TMultiContent_Lock(iself->fBase.fContent);
	err = iTMultiContent_UpdateContentSpec(impcont, in_spec);
	TMultiContent_Unlock(iself->fBase.fContent);
	TWidgetContentChannel_Unlock((TWidgetContentChannel)base);

	switch(err){
	case SLIM_E_OK:
		if(TContentSpec_IsDone(in_spec)){
			poll = SLIM_POLL_DONE;
			break;
		}
		/* fall through */
	case SLIM_E_WOULDBLOCK:
		poll = SLIM_POLL_CONTINUE;
		break;
	case SLIM_E_IOSLEEP:
		*out_sleep = SLIM_INT_MAX;
		poll = SLIM_POLL_SLEEP;
		break;
	case SLIM_E_NOTFOUND:
		if (TContentSpec_IsReopen(in_spec)) {
			poll = SLIM_POLL_BREAK;
			break;
		}
		/* fall through */
	default:
		poll = SLIM_POLL_ERROR;
		TContentSpec_SetErrorCode(in_spec, err);
		break;
	}
	return poll;
}

void
WidgetContentChannel_Initialize(TWidgetContentChannelClass *in_class, TMIMEInfoClass *in_mime_class,
	TURLSchemeInfoClass *in_scheme_class)
{
	MultiContentChannel_Initialize(&in_class->fBase, in_mime_class, in_scheme_class);
	in_class->fBase.fBase.fNewProc = WidgetContentChannel_New;
	in_class->fBase.fBase.fDeleteProc = WidgetContentChannel_Delete;
	in_class->fBase.fBase.fProgressProc = WidgetContentChannel_Progress;
	in_class->fBase.fBase.fAbortProc = WidgetContentCannel_Abort;
}

void
WidgetContentChannel_Finalize(TWidgetContentChannelClass *in_class)
{
	MultiContentChannel_Finalize(&in_class->fBase);
}

/**
 * Setter of TwidgetContentChannel::fContentEntryHandle
 *
 * @param  self			TwidgetContentChannel instance
 * @param  in_entry_handle	Widget Entry Handle. It can be get by slimWidgetContentEntryOpenPeer()
 */
static void
TWidgetContentChannel_SetContentEntryHandle(TWidgetContentChannel self, slim_opaque in_entry_handle)
{
	iTWidgetContentChannel *iself;

	iself = TWidgetContentChannel_Locate(self);
	iself->fHasEntryHandle = slim_true;
	iself->fContentEntryHandle = in_entry_handle;
	TWidgetContentChannel_Unlocate(self);
}

static void
TWidgetContentChannel_ClearContentEntryHandle(TWidgetContentChannel self)
{
	iTWidgetContentChannel *iself;

	iself = TWidgetContentChannel_Locate(self);
	iself->fHasEntryHandle = slim_false;
	TWidgetContentChannel_Unlocate(self);
}

/* TWidgetContent */

#define SLIM_WIDGET_DEFAULT_READ_FILE_CHUNK_SIZE	4096

TWidgetContent
WidgetContent_New(TWidgetContentClass *in_class, slim_opaque in_storage, slim_opaque in_content_id)
{
	slim_bool ok;
	TWidgetContent self;
	iTWidgetContent *iself;
	TWidgetPref pref;

	self = (TWidgetContent)MultiContent_New0(sizeof(iTWidgetContent));
	if (self == slim_nil) {
		return slim_nil;
	}

	pref = WidgetPref_New(self, in_content_id, SLIM_CONFIG_WIDGET_MAX_PREF_FILE_SIZE);
	if (pref == slim_nil) {
		return slim_nil;
	}

	iself = TWidgetContent_Lock(self);
	ok = iTMultiContent_Init(&iself->fBase, (TMultiContent)self, &in_class->fBase);
	if (ok) {
		iself->fStorage = in_storage;
		iself->fContentID = in_content_id;
		iself->fState = SLIM_WIDGET_CONTENT_STATE_LOAD_CONTENT;
		iself->fPref = pref;
		TWidgetConfigXMLInfo_Initialize(&iself->fConfigXMLInfo);
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
		TWidgetSignatureCNInfo_Initialize(&iself->fSignatureCNInfo);
		TWidgetSignatureCNInfo_Initialize(&iself->fDistributorSignatureCNInfo);
		TWidgetSignatureCNInfo_Initialize(&iself->fAuthorSignatureCNInfo);
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	}
	TWidgetContent_Unlock(self);
	if (!ok) {
		TMultiContent_Delete0((TMultiContent)self);
		goto error_exit;
	}

	return self;

error_exit:
	TWidgetPref_Delete(pref);

	return slim_nil;
}

static slim_int
iTWidgetContent_NewContentSpec(iTMultiContent *base, TContentRequest *in_req, TContentSpec *out_spec)
{
	slim_int ret;
	iTWidgetContent *iself;
	iTContent *ireferer;

	SLIM_ASSERT(out_spec != slim_nil);

	iself = (iTWidgetContent*)(base);

	if (in_req == slim_nil) {
		*out_spec = Content_NewContentSpec(base->fClass->fContentClass, in_req);
		if (*out_spec == slim_nil) {
			return SLIM_E_GENERIC;
		}
		return SLIM_E_OK;
	}

	if (!TWidget_IsWidgetURL(iself->fWidget, in_req->fURL)) {
		in_req->fFlag |= SLIM_CONTENT_DISABLE_REFERER;
		return SLIM_E_NOTFOUND;
	}

	if (in_req->fRefererContent != slim_nil) {
		ireferer = TContent_Locate(in_req->fRefererContent);
		if (ireferer->fReferer != slim_nil &&
			!TWidget_IsWidgetURL(iself->fWidget, ireferer->fReferer)) {
			TWidgetContent_Unlocate(in_req->fRefererContent);
			return SLIM_E_NOTFOUND;
		}
		TContent_Unlocate(in_req->fRefererContent);
	}

	ret = iTMultiContent_NewPendingContentSpec(base, in_req, out_spec);
	if (ret != SLIM_E_OK) {
		return SLIM_E_GENERIC;
	}

	return SLIM_E_OK;
}

static slim_int
iTWidgetContent_OpenConfigXML(iTWidgetContent *iself)
{
	slim_bool ok;
	slim_int result;
	slim_opaque storage, widget_handle;
	TWidgetContentClass *content_class;
	TWidgetConfigXMLParser *parser;

	SLIM_ASSERT(iself->fFileBuf == slim_nil);
	SLIM_ASSERT(iself->fFileBufLen == 0);
	SLIM_ASSERT((TWidgetConfigXMLParser *)iself->fData == slim_nil);

	storage = iself->fStorage;
	content_class = iTWidgetContent_Class(iself);
	widget_handle = TWidget_WidgetHandle(iself->fWidget);

	result = slimWidgetContentEntryOpenPeer(storage, widget_handle, &iself->fFileHandle,
		SLIM_T("config.xml"), 10);
	if (result != SLIM_E_OK) {
		return result;
	}

	iself->fFileBuf = slim_vhandle_alloc(content_class->fReadFileChunkSize);
	if (iself->fFileBuf == slim_nil) {
		result = SLIM_E_NOMEM;
		goto exit_file;
	}

	parser = slim_memory_alloc(sizeof(TWidgetConfigXMLParser));
	if (parser == slim_nil) {
		result = SLIM_E_NOMEM;
		goto exit_buf;
	}

	ok = TWidgetConfigXMLParser_Initialize(parser, &content_class->fConfigXMLParserClass);
	if (!ok) {
		result = SLIM_E_NOMEM;
		goto exit_parser;
	}

	iself->fData = (slim_opaque)parser;

	return SLIM_E_OK;

exit_parser:
	slim_memory_free(parser);
exit_buf:
	slim_vhandle_free(iself->fFileBuf);
	iself->fFileBuf = slim_nil;
exit_file:
	slimWidgetContentEntryClosePeer(storage, widget_handle, iself->fFileHandle);
	iself->fFileHandle = (slim_opaque)0;
	return result;
}

static void
iTWidgetContent_CloseConfigXML(iTWidgetContent *iself)
{
	slim_opaque storage, widget_handle;
	TWidgetConfigXMLParser *parser;

	SLIM_ASSERT(iself->fFileBuf != slim_nil);

	storage = iself->fStorage;
	widget_handle = TWidget_WidgetHandle(iself->fWidget);
	parser = (TWidgetConfigXMLParser *)iself->fData;

	SLIM_ASSERT(parser != slim_nil);
	TWidgetConfigXMLParser_Finalize(parser);
	slim_memory_free(parser);
	iself->fData = (slim_opaque)0;

	SLIM_ASSERT(iself->fFileBuf != slim_nil);
	slim_vhandle_free(iself->fFileBuf);
	iself->fFileBuf = slim_nil;
	iself->fFileBufLen = 0;

	slimWidgetContentEntryClosePeer(storage, widget_handle, iself->fFileHandle);
	iself->fFileHandle = (slim_opaque)0;
}

static slim_int
iTWidgetContent_OpenPrefFile(iTWidgetContent *iself)
{
	slim_int result;
	slim_opaque storage;
	TWidgetContentClass *content_class;
	TWidgetPrefCookie *cookie;

	SLIM_ASSERT(iself->fFileBuf == slim_nil);
	SLIM_ASSERT(iself->fFileBufLen == 0);
	SLIM_ASSERT((TWidgetPrefCookie *)iself->fData == slim_nil);

	storage = iself->fStorage;
	content_class = iTWidgetContent_Class(iself);

	result = slimWidgetOpenPreferenceFilePeer(storage, iself->fContentID, SLIM_STREAM_READ,
		&iself->fFileHandle);
	if (result != SLIM_E_OK) {
		return result;
	}

	iself->fFileBuf = slim_vhandle_alloc(content_class->fReadFileChunkSize);
	if (iself->fFileBuf == slim_nil) {
		result = SLIM_E_NOMEM;
		goto exit_file;
	}

	cookie = slim_memory_alloc(sizeof(TWidgetPrefCookie));
	if (cookie == slim_nil) {
		result = SLIM_E_NOMEM;
		goto exit_buf;
	}

	TWidgetPref_BeginDeserialize(iself->fPref, cookie);

	iself->fData = (slim_opaque)cookie;

	return SLIM_E_OK;

exit_buf:
	slim_vhandle_free(iself->fFileBuf);
	iself->fFileBuf = slim_nil;
exit_file:
	slimWidgetClosePreferenceFilePeer(storage, iself->fFileHandle);
	iself->fFileHandle = (slim_opaque)0;
	return result;
}

static void
iTWidgetContent_ClosePrefFile(iTWidgetContent *iself)
{
	slim_opaque storage;
	TWidgetPrefCookie *cookie;

	storage = iself->fStorage;
	cookie = (TWidgetPrefCookie *)iself->fData;

	SLIM_ASSERT(cookie != slim_nil);
	TWidgetPref_EndDeserialize(iself->fPref, cookie);
	slim_memory_free(cookie);
	iself->fData = (slim_opaque)0;

	SLIM_ASSERT(iself->fFileBuf != slim_nil);
	slim_vhandle_free(iself->fFileBuf);
	iself->fFileBuf = slim_nil;
	iself->fFileBufLen = 0;

	slimWidgetClosePreferenceFilePeer(storage, iself->fFileHandle);
	iself->fFileHandle = (slim_opaque)0;
}

static TString
iTWidgetContent_NewHeader(iTWidgetContent *iself, slim_int in_charset_id)
{
	TString str;
	TStringFormatCookie cookie;
	slim_int ok;
	slim_char *s;
	TMIMEInfoClass *mime_class;
	
	mime_class = iTWidgetContent_MIMEInfoClass(iself);
	SLIM_ASSERT(mime_class != slim_nil);
	
	str = String_NewCS(SLIM_T("Content-Type: "));
	if(!str) {
		return slim_nil;
	}
	TString_StartFormat(str, &cookie);
	
	/* SLIM_WIDGET_DUMMY_MIMETYPE is unknown mime type.
	   When http header has unknown content-type, nf core guesses mime type. */
	ok = TString_FormatCS(str, &cookie, SLIM_WIDGET_DUMMY_MIMETYPE);
	if (in_charset_id > 0) {
		s = CharSetInfo_GetItemName(in_charset_id);
		ok = ok && TString_FormatCS(str, &cookie, SLIM_T("; charset="));
		ok = ok && TString_FormatCS(str, &cookie, s);
	}
	ok = ok && TString_FormatCS(str, &cookie, SLIM_MIME_CRLF);
	
	TString_EndFormat(str, &cookie);
	if(!ok){
		TString_Delete(str);
		return slim_nil;
	}
	return str;
	
}

static slim_int
iTWidgetContent_SetContentSrc(iTWidgetContent *iself, TContentSpec in_spec, slim_char *in_src)
{
	slim_int result;
	TURLString url;
	TURLSchemeInfoClass *schemeinfo_class;
	TContentChannelClass *content_class;
	
	content_class = TContentSpec_ContentChannelClass(in_spec);
	schemeinfo_class = content_class->fURLSchemeInfoClass;
	
	result = URLSchemeInfo_MakeResolvedURL(schemeinfo_class, TWidget_BaseURI(iself->fWidget), in_src, slim_strlen(in_src),
		SLIM_CHARSET_US_ASCII, SLIM_CHARSET_US_ASCII, SLIM_URL_NORMALIZE_DEFAULT_IDN, &url, slim_nil);
	if (result != SLIM_E_OK) {
		return result;
	}
	
	TContentSpec_SetURL(in_spec, url);
	
	/* "url" is deleted by TContentSpec */
	
	return SLIM_E_OK;
}

static slim_int
iTWidgetContent_SetHeader(iTWidgetContent *iself, TContentSpec in_spec, slim_int in_charset_id)
{
	TString header;
	
	header = iTWidgetContent_NewHeader(iself, in_charset_id);
	if (header == slim_nil) {
		return SLIM_E_NOMEM;
	}
	
	TContentSpec_SetHeader(in_spec, header);
	/* "header" is deleted by TContentSpec */
	return SLIM_E_OK;
}

static slim_int
iTWidgetContent_CheckStartFileByContentElement(iTWidgetContent *iself, TContentSpec in_spec,
											   TString *out_startfile, slim_int *out_charset_id)
{
	slim_int charset_id;
	slim_char *str;
	TContentChannelClass *content_class;
	TCharSetInfo *charset_info;

	SLIM_ASSERT(iself->fWidget != slim_nil);
	if (iself->fConfigXMLInfo.fContent.fSrc == slim_nil) {
		return SLIM_E_NOTFOUND;
	}

	if (out_startfile != slim_nil) {
		*out_startfile = iself->fConfigXMLInfo.fContent.fSrc;
	}

	content_class = TContentSpec_ContentChannelClass(in_spec);

	if (out_charset_id != slim_nil) {
		*out_charset_id = SLIM_CHARSET_UNKNOWN;
	}

	/* disregarding "type" attribute */

	if (iself->fConfigXMLInfo.fContent.fEncoding != slim_nil) {
		str = TString_Lock(iself->fConfigXMLInfo.fContent.fEncoding);
		charset_info = CharSetInfo_Find(str, slim_strlen(str));
		TString_Unlock(iself->fConfigXMLInfo.fContent.fEncoding);
		if (charset_info != slim_nil) {
			charset_id = TCharSetInfo_InfoToID(charset_info);
		} else {
			charset_id = SLIM_CHARSET_UNKNOWN;
		}
		if (charset_id == SLIM_CHARSET_UNKNOWN) {
			charset_id = SLIM_WIDGET_DEFAULT_CONTENT_ENCODING;
		}
		if (out_charset_id != slim_nil) {
			*out_charset_id = charset_id;
		}
	}

	return SLIM_E_OK;
}

static slim_int
iTWidgetContent_CheckStartFileByDefaultStartFile(iTWidgetContent *iself, slim_char **out_startfile, 
												 TWidgetReservedName *in_reserved_name)
{
	slim_int result, i;
	slim_opaque storage, widget_handle;
	TWidgetContentClass *content_class;
	slim_char *filename;

	result = SLIM_E_NOTFOUND;

	storage = iself->fStorage;
	content_class = iTWidgetContent_Class(iself);
	widget_handle = TWidget_WidgetHandle(iself->fWidget);

	for (i = 0; i < in_reserved_name->fDefaultStartFileNames; i++) {
		filename = in_reserved_name->fDefaultStartFileNameTable[i];
		result = slimWidgetContentEntryOpenPeer(storage, widget_handle, &iself->fFileHandle,
			filename, slim_strlen(filename));
		if (result == SLIM_E_NOMEM) {
			break;
		}
		if (result == SLIM_E_OK) {
			slimWidgetContentEntryClosePeer(storage, widget_handle, iself->fFileHandle);
			*out_startfile = filename;
			break;
		}
	}

	return result;
}

static slim_int
iTWidgetContent_SetStartFile(iTWidgetContent *iself, TContentSpec in_spec)
{
	slim_int result, charset_id;
	TString content_src;
	slim_char *startfile, *defaultstartfile;
	TWidgetReservedName reserved_name;

	content_src = slim_nil;
	defaultstartfile = slim_nil;
	charset_id = SLIM_CHARSET_UNKNOWN;

	result = TWidgetReservedName_Initialize(&reserved_name);
	if (result != SLIM_E_OK) {
		return result;
	}

	result = iTWidgetContent_CheckStartFileByContentElement(iself, in_spec, &content_src, &charset_id);
	if (result != SLIM_E_OK) {
		result = iTWidgetContent_CheckStartFileByDefaultStartFile(iself, &defaultstartfile, &reserved_name);
		if (result == SLIM_E_NOMEM) {
			TWidgetReservedName_Finalize(&reserved_name);
			return result;
		}
		if (result != SLIM_E_OK) {
			result = SLIM_E_NOTFOUND;
		}
	}

	if (result == SLIM_E_OK) {
		if (content_src != slim_nil) {
			startfile = TString_Lock(content_src);
			result = iTWidgetContent_SetContentSrc(iself, in_spec, startfile);
			TString_Unlock(content_src);
		} else {
			result = iTWidgetContent_SetContentSrc(iself, in_spec, defaultstartfile);
		}
		if (result != SLIM_E_OK) {
			TWidgetReservedName_Finalize(&reserved_name);
			return result;
		}

		if (charset_id != SLIM_CHARSET_UNKNOWN) {
			result = iTWidgetContent_SetHeader(iself, in_spec, charset_id);
		}
	}
	TWidgetReservedName_Finalize(&reserved_name);
	return result;
}

static slim_int
iTWidgetContent_OpenEntry(iTWidgetContent *iself, TContentSpec in_spec, slim_opaque *out_entry_handle)
{
	slim_char *url_str;
	slim_int result, url_len;
	slim_opaque storage, widget_handle, entry_handle;
	TWidgetContentChannel content_channel;
	TWidgetContentClass *content_class;
	TURLString url;
	slim_split_ss url_ss[SLIM_SPLITURL_SPLITS];
	TString path;
	TStringFormatCookie cookie;
	slim_bool ok;
	slim_char *path_str;
	slim_int path_len;

	storage = iself->fStorage;
	widget_handle = TWidget_WidgetHandle(iself->fWidget);
	content_class = iTWidgetContent_Class(iself);
	entry_handle = slim_nil;

	url = TContentSpec_URL(in_spec);
	content_channel = (TWidgetContentChannel)TContentSpec_ContentChannel(in_spec);

	if (TContentSpec_IsWriteOpen(in_spec)) {
		entry_handle = TWidgetContentChannel_ContentEntryHandle(content_channel);
		*out_entry_handle = entry_handle;
		return SLIM_E_OK;
	}

	if (content_class->fMaxReadersPerContent >= 0 &&
			iself->fReaders >= content_class->fMaxReadersPerContent) {
		return SLIM_E_WOULDBLOCK;
	}

	iself->fReaders++;

	TContentSpec_WriteOpen(in_spec, SLIM_FILEP_DEFREADCHUNK);

	url_str = TURLString_Lock(url);
	url_len = TURLString_Length(url);
	slim_split_url_ss(url_str, url_len, url_ss);
	SLIM_SS_INC(url_ss[SLIM_SPLITURL_PATH].s, url_ss[SLIM_SPLITURL_PATH].len);	/* skip '/' */
	if (url_ss[SLIM_SPLITURL_PATH].len > 1) {
		/* unescape. see also iTFilepChannel_PrepareDoOpen() in slim_channel_filep.c */
		path = String_NewSS(slim_nil, url_ss[SLIM_SPLITURL_PATH].len);
		if (path != slim_nil) {
			TString_StartFormat(path, &cookie);
			ok = TString_FormatUnescapeSS(path, &cookie, url_ss[SLIM_SPLITURL_PATH].s,
					url_ss[SLIM_SPLITURL_PATH].len);
			path_len = TString_EndFormat(path, &cookie);
			if (ok) {
				path_str = TString_Lock(path);
				result = slimWidgetContentEntryOpenPeer(storage, widget_handle, &entry_handle,
						path_str, path_len);
				TString_Unlock(path);
			} else {
				result = SLIM_E_NOMEM;
			}
			TString_Delete(path);
		} else {
			result = SLIM_E_NOMEM;
		}
	} else {
		result = SLIM_E_INVAL;
	}
	TURLString_Unlock(url);

	if (result != SLIM_E_OK) {
		goto open_error;
	}

	TWidgetContentChannel_SetContentEntryHandle(content_channel, entry_handle);
	*out_entry_handle = entry_handle;
	return result;

open_error:
	TContentSpec_WriteClose(in_spec);
	TContentSpec_SetErrorCode(in_spec, result);
	iself->fReaders--;
	return SLIM_E_GENERIC;
}

static void
iTWidgetContent_CloseEntry(iTWidgetContent *iself, TContentSpec in_spec, slim_opaque in_entry_handle)
{
	slim_opaque storage, widget_handle;
	TWidgetContentChannel content_channel;

	storage = iself->fStorage;
	widget_handle = TWidget_WidgetHandle(iself->fWidget);
	content_channel = (TWidgetContentChannel)TContentSpec_ContentChannel(in_spec);

	slimWidgetContentEntryClosePeer(storage, widget_handle, in_entry_handle);
	TWidgetContentChannel_ClearContentEntryHandle(content_channel);
	TContentSpec_WriteClose(in_spec);
	iself->fReaders--;
}

static slim_int
iTWidgetContent_OnLoadContent(iTWidgetContent *iself, TContentSpec in_spec)
{
	slim_int result;
	slim_opaque storage, widget_handle;

	storage = iself->fStorage;
	widget_handle = TWidget_WidgetHandle(iself->fWidget);

	result = slimWidgetContentLoadPeer(storage, widget_handle);
	if (result != SLIM_E_OK) {
		return result;
	}

	iself->fState = SLIM_WIDGET_CONTENT_STATE_OPEN_CONFIG_XML;

	return SLIM_E_OK;
}

static slim_int
iTWidgetContent_OnOpenConfigXML(iTWidgetContent *iself, TContentSpec in_spec)
{
	slim_int result;

	result = iTWidgetContent_OpenConfigXML(iself);
	if (result != SLIM_E_OK) {
		return result;
	}

	iself->fState = SLIM_WIDGET_CONTENT_STATE_LOAD_CONFIG_XML;

	return SLIM_E_OK;
}

static slim_int
iTWidgetContent_OnLoadConfigXML(iTWidgetContent *iself, TContentSpec in_spec)
{
	slim_bool ok;
	slim_char *buf;
	slim_int rest, len, result;
	slim_opaque storage, widget_handle;
	TWidgetContentClass *content_class;

	SLIM_ASSERT(iself->fFileBuf != slim_nil);

	storage = iself->fStorage;
	widget_handle = TWidget_WidgetHandle(iself->fWidget);
	content_class = iTWidgetContent_Class(iself);

	rest = slim_vhandle_size(iself->fFileBuf) - iself->fFileBufLen;
	if (rest < content_class->fReadFileChunkSize) {
		ok = slim_vhandle_realloc(iself->fFileBuf,
			iself->fFileBufLen + content_class->fReadFileChunkSize);
		if (!ok) {
			return SLIM_E_NOMEM;
		}
		rest = slim_vhandle_size(iself->fFileBuf) - iself->fFileBufLen;
	}

	buf = slim_vhandle_lock(iself->fFileBuf);
	buf += iself->fFileBufLen;

	result = slimWidgetContentEntryReadPeer(storage, widget_handle, iself->fFileHandle, buf, rest,
		&len);

	iself->fFileBufLen += len;

	slim_vhandle_unlock(iself->fFileBuf);

	if (result != SLIM_E_OK) {
		return result;
	}

	iself->fState = SLIM_WIDGET_CONTENT_STATE_PARSE_CONFIG_XML;

	return SLIM_E_OK;
}

static slim_int
iTWidgetContent_OnParseConfigXML(iTWidgetContent *iself, TContentSpec in_spec)
{
	slim_char *buf;
	slim_int result;
	TWidgetConfigXMLParser *parser;
	TWidgetConfigPreferenceXMLInfo *preference;
	slim_int i, key_len, value_len;
	slim_char *key, *value;

	SLIM_ASSERT(iself->fFileBuf != slim_nil);

	parser = (TWidgetConfigXMLParser *)iself->fData;
	SLIM_ASSERT(parser != slim_nil);

	buf = slim_vhandle_lock(iself->fFileBuf);
	result = TWidgetConfigXMLParser_Parse(parser, buf, iself->fFileBufLen, SLIM_CHARSET_UTF_8,
		&iself->fConfigXMLInfo);
	slim_vhandle_unlock(iself->fFileBuf);

	if (result != SLIM_E_OK) {
		return result;
	}
	if (iself->fConfigXMLInfo.fPreferenceList != slim_nil) {
		SLIM_ASSERT(0 < iself->fConfigXMLInfo.fPreferences);
		preference = slim_vhandle_lock(iself->fConfigXMLInfo.fPreferenceList);
		for (i = 0; i < iself->fConfigXMLInfo.fPreferences; i++) {
			key = (slim_char*)TString_Lock(preference[i].fName);
			key_len = TString_Length(preference[i].fName);
			if (key_len <= 0) {
				TString_Unlock(preference[i].fName);
				continue;
			}
			if (preference[i].fValue != slim_nil) {
				value = TString_Lock(preference[i].fValue);
				value_len = TString_Length(preference[i].fValue);
			} else {
				/* disregard a preference element which does not have value attribute */
				TString_Unlock(preference[i].fName);
				continue;
			}
			result = TWidgetPref_Set(iself->fPref, key, key_len, value, value_len, SLIM_WIDGET_PREF_TYPE_W3C);
			TString_Unlock(preference[i].fName);
			TString_Unlock(preference[i].fValue);
			if (result != SLIM_E_OK) {
				slim_vhandle_unlock(iself->fConfigXMLInfo.fPreferenceList);
				return result;
			}
		}
		slim_vhandle_unlock(iself->fConfigXMLInfo.fPreferenceList);
	}
	TWidgetPref_SetDirty(iself->fPref, slim_false);

	iself->fState = SLIM_WIDGET_CONTENT_STATE_CLOSE_CONFIG_XML;

	return SLIM_E_OK;
}

#ifdef SLIM_CONFIG_USE_BONDI
static slim_int
iTWidgetContent_CopyNetworkAccess(iTWidgetContent *iself)
{
	slim_int i;
	TWidgetConfigBONDINetworkAccessXMLInfo *src;
	TString *dst, *ascii_dst;
	slim_char *s;
	slim_split_ss url_ss[SLIM_SPLITURL_SPLITS];
	TURLSchemeInfoClass *urlscheme_class;

	if (iself->fConfigXMLInfo.fBondiInfo.fNetworkAccesses <= 0 || iself->fConfigXMLInfo.fBondiInfo.fNetworkAccessList == slim_nil) {
		return SLIM_E_OK;
	}

	iself->fNetworkAccessList = slim_nil;
	iself->fAsciiNetworkAccessList = slim_nil;

	iself->fNetworkAccessList = slim_handle_alloc(sizeof(TString) * iself->fConfigXMLInfo.fBondiInfo.fNetworkAccesses);
	if (iself->fNetworkAccessList == slim_nil) {
		return SLIM_E_NOMEM;
	}
	iself->fAsciiNetworkAccessList = slim_handle_alloc(sizeof(TString) * iself->fConfigXMLInfo.fBondiInfo.fNetworkAccesses);
	if (iself->fAsciiNetworkAccessList == slim_nil) {
		slim_handle_free(iself->fNetworkAccessList);
		return SLIM_E_NOMEM;
	}

	urlscheme_class = iself->fBase.fClass->fContentClass->fURLSchemeInfoClass;

	src = slim_vhandle_lock(iself->fConfigXMLInfo.fBondiInfo.fNetworkAccessList);
	dst = slim_handle_lock(iself->fNetworkAccessList);
	ascii_dst = slim_handle_lock(iself->fAsciiNetworkAccessList);
	for (i=0; i<iself->fConfigXMLInfo.fBondiInfo.fNetworkAccesses; i++) {
		*dst = String_NewTS(src->fURI);
		if (*dst == slim_nil) {
			break;
		}
		s = TString_Lock(src->fURI);
		slim_split_url_ss(s, TString_Length(src->fURI), url_ss);
		*ascii_dst = URLSchemeInfo_CompositURL(urlscheme_class, url_ss, SLIM_CHARSET_UTF_8,
		/* scheme */	SLIM_FLAG_NONE,
		/* userinfo */	SLIM_FLAG_NONE,
		/* host */		SLIM_URI_CONV_IDN_TO_ASCII,
		/* port */		SLIM_FLAG_NONE,
		/* path */		SLIM_FLAG_NONE,
		/* query */		SLIM_FLAG_NONE,
		/* fragment */	SLIM_FLAG_NONE);
		TString_Unlock(src->fURI);
		if (*ascii_dst == slim_nil) {
			TString_Delete(*dst);
			break;
		}
		src++;
		dst++;
		ascii_dst++;
	}
	slim_handle_unlock(iself->fAsciiNetworkAccessList);
	slim_handle_unlock(iself->fNetworkAccessList);
	slim_vhandle_unlock(iself->fConfigXMLInfo.fBondiInfo.fNetworkAccessList);

	if (i != iself->fConfigXMLInfo.fBondiInfo.fNetworkAccesses) {
		goto error_exit;
	}

	iself->fNetworkAccesses = iself->fConfigXMLInfo.fBondiInfo.fNetworkAccesses;

	return SLIM_E_OK;

error_exit:
	dst = slim_handle_lock(iself->fNetworkAccessList);
	ascii_dst = slim_handle_lock(iself->fAsciiNetworkAccessList);
	for (; i>0; i--) {
		TString_Delete(*dst);
		TString_Delete(*ascii_dst);
		dst++;
		ascii_dst++;
	}
	slim_handle_unlock(iself->fAsciiNetworkAccessList);
	slim_handle_unlock(iself->fNetworkAccessList);
	slim_handle_free(iself->fNetworkAccessList);
	slim_handle_free(iself->fAsciiNetworkAccessList);
	return SLIM_E_NOMEM;
}
#endif /* SLIM_CONFIG_USE_BONDI */

static slim_int
iTWidgetContent_OnCloseConfigXML(iTWidgetContent *iself, TContentSpec in_spec)
{
	slim_int ret;
	ret = SLIM_E_OK;

	iTWidgetContent_CloseConfigXML(iself);

	iself->fState = SLIM_WIDGET_CONTENT_STATE_OPEN_PREF_FILE;

#ifdef SLIM_CONFIG_USE_BONDI
	ret = iTWidgetContent_CopyNetworkAccess(iself);
#endif

	return ret;
}

static slim_int
iTWidgetContent_OnOpenPrefFile(iTWidgetContent *iself, TContentSpec in_spec)
{
	slim_int result;

	result = iTWidgetContent_OpenPrefFile(iself);
	if (result != SLIM_E_OK) {
		return result;
	}

	iself->fState = SLIM_WIDGET_CONTENT_STATE_LOAD_PREF_FILE;

	return SLIM_E_OK;
}

static slim_int
iTWidgetContent_OnLoadPrefFile(iTWidgetContent *iself, TContentSpec in_spec)
{
	slim_int total, buf_len, len, result;
	slim_byte *buf;
	slim_opaque storage;
	TWidgetContentClass *content_class;
	TWidgetPrefCookie *cookie;

	SLIM_ASSERT(iself->fFileBuf != slim_nil);

	storage = iself->fStorage;
	content_class = iTWidgetContent_Class(iself);

	result = slimWidgetGetPreferenceFileSizePeer(storage, iself->fFileHandle, &total);
	if (result != SLIM_E_OK) {
		return result;
	}

	if (total == 0) {
		iself->fState = SLIM_WIDGET_CONTENT_STATE_CLOSE_PREF_FILE;
		return SLIM_E_OK;
	}

	if (iself->fFileBufLen + content_class->fReadFileChunkSize > total) {
		buf_len = total - iself->fFileBufLen;
	} else {
		buf_len = content_class->fReadFileChunkSize;
	}

	buf = slim_vhandle_lock(iself->fFileBuf);

	result = slimWidgetReadPreferenceFilePeer(storage, iself->fFileHandle, buf, buf_len, &len);
	if (result == SLIM_E_OK) {
		cookie = (TWidgetPrefCookie *)iself->fData;
		SLIM_ASSERT(cookie != slim_nil);
		result = TWidgetPref_Deserialize(iself->fPref, cookie, buf, len);
	}
	if (result == SLIM_E_OK) {
		iself->fFileBufLen += len;
		if (iself->fFileBufLen >= total) {
			SLIM_ASSERT(iself->fFileBufLen == total);
			iself->fState = SLIM_WIDGET_CONTENT_STATE_CLOSE_PREF_FILE;
		} else {
			result = SLIM_E_WOULDBLOCK;
		}
	}

	slim_vhandle_unlock(iself->fFileBuf);

	return result;
}

static slim_int
iTWidgetContent_OnClosePrefFile(iTWidgetContent *iself, TContentSpec in_spec)
{
	iTWidgetContent_ClosePrefFile(iself);

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	iself->fState = SLIM_WIDGET_CONTENT_STATE_SIGNATURE_XML;
#else /* SLIM_CONFIG_USE_BONDI_SECURITY */
	iself->fState = SLIM_WIDGET_CONTENT_STATE_LOAD_STARTFILE;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	return SLIM_E_OK;
}

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
static slim_int
iTWidgetContent_OpenSignatureXML(iTWidgetContent *iself, slim_char *in_sig_filename)
{
	slim_bool ok;
	slim_int result;
	slim_opaque storage, widget_handle;
	TWidgetContentClass *content_class;
	TWidgetSignatureXMLParser *parser;
	slim_int filename_len;

	SLIM_ASSERT(iself->fFileBuf == slim_nil);
	SLIM_ASSERT(iself->fFileBufLen == 0);
	SLIM_ASSERT((TWidgetSignatureXMLParser *)iself->fData == slim_nil);
	SLIM_ASSERT(in_sig_filename);

	storage = iself->fStorage;
	content_class = iTWidgetContent_Class(iself);
	widget_handle = TWidget_WidgetHandle(iself->fWidget);

	filename_len = slim_strlen(in_sig_filename);
	result = slimWidgetContentEntryOpenPeer(storage, widget_handle, &iself->fFileHandle,
		in_sig_filename, filename_len);
	if (result != SLIM_E_OK) {
		return result;
	}

	iself->fFileBuf = slim_vhandle_alloc(content_class->fReadFileChunkSize);
	if (iself->fFileBuf == slim_nil) {
		result = SLIM_E_NOMEM;
		goto exit_file;
	}

	parser = slim_memory_alloc(sizeof(TWidgetSignatureXMLParser));
	if (parser == slim_nil) {
		result = SLIM_E_NOMEM;
		goto exit_buf;
	}

	WidgetSignatureXMLParser_Initialize(&content_class->fSignatureXMLParserClass);
	ok = TWidgetSignatureXMLParser_Initialize(parser, &content_class->fSignatureXMLParserClass);
	if (!ok) {
		result = SLIM_E_NOMEM;
		goto exit_parser;
	}

	iself->fData = (slim_opaque)parser;

	return SLIM_E_OK;

exit_parser:
	slim_memory_free(parser);
exit_buf:
	slim_vhandle_free(iself->fFileBuf);
	iself->fFileBuf = slim_nil;
exit_file:
	slimWidgetContentEntryClosePeer(storage, widget_handle, iself->fFileHandle);
	iself->fFileHandle = (slim_opaque)0;
	return result;
}

static void
iTWidgetContent_CloseSignatureXML(iTWidgetContent *iself)
{
	slim_opaque storage, widget_handle;
	TWidgetSignatureXMLParser *parser;

	SLIM_ASSERT(iself->fFileBuf != slim_nil);

	storage = iself->fStorage;
	widget_handle = TWidget_WidgetHandle(iself->fWidget);
	parser = (TWidgetSignatureXMLParser *)iself->fData;

	SLIM_ASSERT(parser != slim_nil);
	TWidgetSignatureXMLParser_Finalize(parser);
	slim_memory_free(parser);
	iself->fData = (slim_opaque)0;

	SLIM_ASSERT(iself->fFileBuf != slim_nil);
	slim_vhandle_free(iself->fFileBuf);
	iself->fFileBuf = slim_nil;
	iself->fFileBufLen = 0;

	slimWidgetContentEntryClosePeer(storage, widget_handle, iself->fFileHandle);
	iself->fFileHandle = (slim_opaque)0;
}

static slim_int
iTWidgetContent_OnOpenSignatureXML(iTWidgetContent *iself, TContentSpec in_spec, slim_char *in_sig_filename)
{
	slim_int result;

	result = iTWidgetContent_OpenSignatureXML(iself, in_sig_filename);

	return result;
}

static slim_int
iTWidgetContent_OnLoadSignatureXML(iTWidgetContent *iself, TContentSpec in_spec)
{
	slim_bool ok;
	slim_char *buf;
	slim_int rest, len, result;
	slim_opaque storage, widget_handle;
	TWidgetContentClass *content_class;

	SLIM_ASSERT(iself->fFileBuf != slim_nil);

	storage = iself->fStorage;
	widget_handle = TWidget_WidgetHandle(iself->fWidget);
	content_class = iTWidgetContent_Class(iself);

	rest = slim_vhandle_size(iself->fFileBuf) - iself->fFileBufLen;
	if (rest < content_class->fReadFileChunkSize) {
		ok = slim_vhandle_realloc(iself->fFileBuf,
			iself->fFileBufLen + content_class->fReadFileChunkSize);
		if (!ok) {
			return SLIM_E_NOMEM;
		}
		rest = slim_vhandle_size(iself->fFileBuf) - iself->fFileBufLen;
	}

	buf = slim_vhandle_lock(iself->fFileBuf);
	buf += iself->fFileBufLen;

	result = slimWidgetContentEntryReadPeer(storage, widget_handle, iself->fFileHandle, buf, rest,
		&len);

	iself->fFileBufLen += len;

	slim_vhandle_unlock(iself->fFileBuf);

	return result;
}

static slim_int
iTWidgetContent_OnParseSignatureXML(iTWidgetContent *iself, TContentSpec in_spec)
{
	slim_char *buf;
	slim_int result;
	TWidgetSignatureXMLParser *parser;
	TWidgetSignatureXMLInfo info;
	TCert *subject;
	slim_char *substr;
	slim_int len;

	SLIM_ASSERT(iself->fFileBuf != slim_nil);

	parser = (TWidgetSignatureXMLParser *)iself->fData;
	SLIM_ASSERT(parser != slim_nil);

	result = TWidgetSignatureXMLInfo_Initialize(&info);
	if (result != SLIM_E_OK) {
		return result;
	}

	buf = slim_vhandle_lock(iself->fFileBuf);
	result = TWidgetSignatureXMLParser_Parse(parser, buf, iself->fFileBufLen, SLIM_CHARSET_UTF_8,
		&info);
	if (result != SLIM_E_OK) {
		if (result == SLIM_E_INVAL) {
			/* According to NFW spec, ignore signature */
			result = SLIM_E_OK;
		}
		goto exit;
	}

	result = TCertList_BeginDecodeFirst(info.fCertList, &subject);
	if (result == SLIM_CERT_E_NOMEM) {
		result = SLIM_E_NOMEM;
		goto exit;
	} else if (result != SLIM_CERT_E_OK) {
		result = SLIM_E_GENERIC;
		goto exit;
	}
	if (TCert_BeginPeekSubjectRDN(subject, SLIM_CERT_NAME_CN)) {
		len = TCert_PeekSubjectRDN(subject, &substr);
		if (0 < len) {
			switch (iself->fSigState) {
			case SLIM_WIDGET_CONTENT_SIGSTATE_PARSE_SIGNATURE_XML:
				iself->fSignatureCNInfo.fKeyCN = String_NewSS(substr, len);
				break;
			case SLIM_WIDGET_CONTENT_SIGSTATE_PARSE_DISTRIBUTORSIGNATURE_XML:
				iself->fDistributorSignatureCNInfo.fKeyCN = String_NewSS(substr, len);
				break;
			case SLIM_WIDGET_CONTENT_SIGSTATE_PARSE_AUTHORSIGNATURE_XML:
				iself->fAuthorSignatureCNInfo.fKeyCN = String_NewSS(substr, len);
				break;
			default:
				SLIM_ASSERT(slim_false);
				break;
			}
		}
		TCert_EndPeekSubjectRDN(subject);
		result = SLIM_E_OK;
	} else {
		result = SLIM_E_GENERIC;
	}
	TCertList_EndDecode(info.fCertList, subject);

exit:
	slim_vhandle_unlock(iself->fFileBuf);
	TWidgetSignatureXMLInfo_Finalize(&info);

	return result;
}

static slim_int
iTWidgetContent_OnCloseSignatureXML(iTWidgetContent *iself, TContentSpec in_spec)
{
	iTWidgetContent_CloseSignatureXML(iself);
	return SLIM_E_OK;
}

static slim_int
iTWidgetContent_MakeDistributorSigXMLFilename(iTWidgetContent *iself, TString *out_str)
{
	slim_int file_id;
	slim_opaque widget_handle;
	TStringFormatCookie cookie;
	slim_int ok, ret;

	widget_handle = TWidget_WidgetHandle(iself->fWidget);

	TString_StartFormat(*out_str, &cookie);
	file_id = slimWidgetDistributorFileIDPeer(iself->fStorage, widget_handle);
	if (0 < file_id) {
		ok = TString_FormatCS(*out_str, &cookie, SLIM_T("signature"));
		if (!ok) {
			ret = SLIM_E_NOMEM;
			goto exit;
		}
		ok = TString_FormatInt(*out_str, &cookie, file_id);
		if (!ok) {
			ret = SLIM_E_NOMEM;
			goto exit;
		}
		ok = TString_FormatCS(*out_str, &cookie, SLIM_T(".xml"));
		if (!ok) {
			ret = SLIM_E_NOMEM;
			goto exit;
		}
		ret = SLIM_E_OK;
	} else {
		ret = SLIM_E_NOTFOUND;
	}

exit:
	TString_EndFormat(*out_str, &cookie);
	return ret;
}

static slim_int
iTWidgetContent_OnSignatureXML(iTWidgetContent *iself, TContentSpec in_spec)
{
	slim_int result;
	slim_char *distributor_signature_filename;
	TString distributor_str;

	SLIM_ASSERT(iself != slim_nil);
	SLIM_ASSERT(in_spec != slim_nil);

	switch (iself->fSigState) {
	case SLIM_WIDGET_CONTENT_SIGSTATE_OPEN_SIGNATURE_XML:
		result = iTWidgetContent_OnOpenSignatureXML(iself, in_spec, SLIM_T("signature.xml"));
		if (result == SLIM_E_OK) {
			iself->fSigState = SLIM_WIDGET_CONTENT_SIGSTATE_LOAD_SIGNATURE_XML;
		} else {
			iself->fSigState = SLIM_WIDGET_CONTENT_SIGSTATE_OPEN_DISTRIBUTORSIGNATURE_XML;
			result = SLIM_E_OK;
		}
		break;
	case SLIM_WIDGET_CONTENT_SIGSTATE_LOAD_SIGNATURE_XML:
		result = iTWidgetContent_OnLoadSignatureXML(iself, in_spec);
		if (result == SLIM_E_OK) {
			iself->fSigState = SLIM_WIDGET_CONTENT_SIGSTATE_PARSE_SIGNATURE_XML;
		}
		break;
	case SLIM_WIDGET_CONTENT_SIGSTATE_PARSE_SIGNATURE_XML:
		result = iTWidgetContent_OnParseSignatureXML(iself, in_spec);
		if (result == SLIM_E_OK) {
			iself->fSigState = SLIM_WIDGET_CONTENT_SIGSTATE_CLOSE_SIGNATURE_XML;
		}
		break;
	case SLIM_WIDGET_CONTENT_SIGSTATE_CLOSE_SIGNATURE_XML:
		result = iTWidgetContent_OnCloseSignatureXML(iself, in_spec);
		if (result == SLIM_E_OK) {
			iself->fSigState = SLIM_WIDGET_CONTENT_SIGSTATE_OPEN_AUTHORSIGNATURE_XML;
		}
		break;
	case SLIM_WIDGET_CONTENT_SIGSTATE_OPEN_DISTRIBUTORSIGNATURE_XML:
		distributor_str = String_NewCS(SLIM_T(""));
		result = iTWidgetContent_MakeDistributorSigXMLFilename(iself, &distributor_str);
		if (result == SLIM_E_OK) {
			distributor_signature_filename = TString_Lock(distributor_str);
			result = iTWidgetContent_OnOpenSignatureXML(iself, in_spec, distributor_signature_filename);
			if (result == SLIM_E_OK) {
				iself->fSigState = SLIM_WIDGET_CONTENT_SIGSTATE_LOAD_DISTRIBUTORSIGNATURE_XML;
			} else {
				iself->fSigState = SLIM_WIDGET_CONTENT_SIGSTATE_OPEN_AUTHORSIGNATURE_XML;
				result = SLIM_E_OK;
			}
			TString_Unlock(distributor_str);
		} else {
			iself->fSigState = SLIM_WIDGET_CONTENT_SIGSTATE_OPEN_AUTHORSIGNATURE_XML;
			result = SLIM_E_OK;
		}
		TString_Delete(distributor_str);
		break;
	case SLIM_WIDGET_CONTENT_SIGSTATE_LOAD_DISTRIBUTORSIGNATURE_XML:
		result = iTWidgetContent_OnLoadSignatureXML(iself, in_spec);
		if (result == SLIM_E_OK) {
			iself->fSigState = SLIM_WIDGET_CONTENT_SIGSTATE_PARSE_DISTRIBUTORSIGNATURE_XML;
		}
		break;
	case SLIM_WIDGET_CONTENT_SIGSTATE_PARSE_DISTRIBUTORSIGNATURE_XML:
		result = iTWidgetContent_OnParseSignatureXML(iself, in_spec);
		if (result == SLIM_E_OK) {
			iself->fSigState = SLIM_WIDGET_CONTENT_SIGSTATE_CLOSE_DISTRIBUTORSIGNATURE_XML;
		}
		break;
	case SLIM_WIDGET_CONTENT_SIGSTATE_CLOSE_DISTRIBUTORSIGNATURE_XML:
		result = iTWidgetContent_OnCloseSignatureXML(iself, in_spec);
		if (result == SLIM_E_OK) {
			iself->fSigState = SLIM_WIDGET_CONTENT_SIGSTATE_OPEN_AUTHORSIGNATURE_XML;
		}
		break;
	case SLIM_WIDGET_CONTENT_SIGSTATE_OPEN_AUTHORSIGNATURE_XML:
		result = iTWidgetContent_OnOpenSignatureXML(iself, in_spec, SLIM_T("author-signature.xml"));
		if (result == SLIM_E_OK) {
			iself->fSigState = SLIM_WIDGET_CONTENT_SIGSTATE_LOAD_AUTHORSIGNATURE_XML;
		} else {
			iself->fState = SLIM_WIDGET_CONTENT_STATE_LOAD_STARTFILE;
			result = SLIM_E_OK;
		}
		break;
	case SLIM_WIDGET_CONTENT_SIGSTATE_LOAD_AUTHORSIGNATURE_XML:
		result = iTWidgetContent_OnLoadSignatureXML(iself, in_spec);
		if (result == SLIM_E_OK) {
			iself->fSigState = SLIM_WIDGET_CONTENT_SIGSTATE_PARSE_AUTHORSIGNATURE_XML;
		}
		break;
	case SLIM_WIDGET_CONTENT_SIGSTATE_PARSE_AUTHORSIGNATURE_XML:
		result = iTWidgetContent_OnParseSignatureXML(iself, in_spec);
		if (result == SLIM_E_OK) {
			iself->fSigState = SLIM_WIDGET_CONTENT_SIGSTATE_CLOSE_AUTHORSIGNATURE_XML;
		}
		break;
	case SLIM_WIDGET_CONTENT_SIGSTATE_CLOSE_AUTHORSIGNATURE_XML:
		result = iTWidgetContent_OnCloseSignatureXML(iself, in_spec);
		if (result == SLIM_E_OK) {
			iself->fState = SLIM_WIDGET_CONTENT_STATE_LOAD_STARTFILE;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		result = SLIM_E_GENERIC;
	}

	return result;
}

#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

static slim_int
iTWidgetContent_OnLoadStartFile(iTWidgetContent *iself, TContentSpec in_spec)
{
	void *buf;
	slim_int result, size, len;
	slim_opaque storage, widget_handle, entry_handle;

	storage = iself->fStorage;
	widget_handle = TWidget_WidgetHandle(iself->fWidget);

	result = iTWidgetContent_SetStartFile(iself, in_spec);
	if (result != SLIM_E_OK) {
		return result;
	}

	result = iTWidgetContent_OpenEntry(iself, in_spec, &entry_handle);
	if (result == SLIM_E_WOULDBLOCK) {
		return SLIM_E_WOULDBLOCK;
	}
	if (result != SLIM_E_OK) {
		return result;
	}

	buf = TContentSpec_WriteStart(in_spec, SLIM_FILEP_DEFREADCHUNK, &size);
	if (buf == slim_nil) {
		result = SLIM_E_NOMEM;
		goto error;
	}

	result = slimWidgetContentEntryReadPeer(storage, widget_handle, entry_handle, buf, SLIM_FILEP_DEFREADCHUNK, &len);
	TContentSpec_WriteEnd(in_spec, len);

	if (result == SLIM_E_WOULDBLOCK) {
		/* In next step, it does not necessary to check content type. */
		iself->fState = SLIM_WIDGET_CONTENT_STATE_AVAILABLE;
		return SLIM_E_WOULDBLOCK;
	}
	if (result != SLIM_E_OK) {
		goto error;
	}

	TContentSpec_SetFlag(in_spec, SLIM_CONTENT_DONE, slim_true);
	iTWidgetContent_CloseEntry(iself, in_spec, entry_handle);

	iself->fState = SLIM_WIDGET_CONTENT_STATE_AVAILABLE;
	return SLIM_E_OK;
error:
	TContentSpec_SetErrorCode(in_spec, result);
	iTWidgetContent_CloseEntry(iself, in_spec, entry_handle);
	return result;
}

static slim_int
iTWidgetContent_OnAvailable(iTWidgetContent *iself, TContentSpec in_spec)
{
	void *buf;
	slim_int result, size, len;
	slim_opaque storage, widget_handle, entry_handle;

	storage = iself->fStorage;
	widget_handle = TWidget_WidgetHandle(iself->fWidget);

	result = iTWidgetContent_OpenEntry(iself, in_spec, &entry_handle);

	if (result == SLIM_E_WOULDBLOCK) {
		return SLIM_E_WOULDBLOCK;
	}
	if (result != SLIM_E_OK) {
		return result;
	}

	buf = TContentSpec_WriteStart(in_spec, SLIM_FILEP_DEFREADCHUNK, &size);
	if (buf == slim_nil) {
		result = SLIM_E_NOMEM;
		goto error;
	}

	result = slimWidgetContentEntryReadPeer(storage, widget_handle, entry_handle, buf, SLIM_FILEP_DEFREADCHUNK, &len);
	TContentSpec_WriteEnd(in_spec, len);

	if (result == SLIM_E_WOULDBLOCK) {
		return SLIM_E_WOULDBLOCK;
	}
	if (result != SLIM_E_OK) {
		goto error;
	}

	TContentSpec_SetFlag(in_spec, SLIM_CONTENT_DONE, slim_true);
	iTWidgetContent_CloseEntry(iself, in_spec, entry_handle);
	return SLIM_E_OK;

error:
	TContentSpec_SetErrorCode(in_spec, result);
	iTWidgetContent_CloseEntry(iself, in_spec, entry_handle);
	return result;
}

slim_int
iTWidgetContent_UpdateContentSpec(iTMultiContent *base, TContentSpec in_spec)
{
	slim_int result;
	iTWidgetContent *iself;

	SLIM_ASSERT(base != slim_nil);
	SLIM_ASSERT(in_spec != slim_nil);

	iself = (iTWidgetContent *)base;

	if (iself->fFlag & SLIM_WIDGET_CONTENT_FLAG_SUSPEND) {
		return SLIM_E_IOSLEEP;
	}

	switch (iself->fState) {
	case SLIM_WIDGET_CONTENT_STATE_LOAD_CONTENT:
		result = iTWidgetContent_OnLoadContent(iself, in_spec);
		break;
	case SLIM_WIDGET_CONTENT_STATE_OPEN_CONFIG_XML:
		result = iTWidgetContent_OnOpenConfigXML(iself, in_spec);
		break;
	case SLIM_WIDGET_CONTENT_STATE_LOAD_CONFIG_XML:
		result = iTWidgetContent_OnLoadConfigXML(iself, in_spec);
		break;
	case SLIM_WIDGET_CONTENT_STATE_PARSE_CONFIG_XML:
		result = iTWidgetContent_OnParseConfigXML(iself, in_spec);
		break;
	case SLIM_WIDGET_CONTENT_STATE_CLOSE_CONFIG_XML:
		result = iTWidgetContent_OnCloseConfigXML(iself, in_spec);
		break;
	case SLIM_WIDGET_CONTENT_STATE_OPEN_PREF_FILE:
		result = Widget_StartPrefReadWrite(TWidget_Class(iself->fWidget));
		if (result != SLIM_E_OK) {
			break;
		}
		result = iTWidgetContent_OnOpenPrefFile(iself, in_spec);
		if (result != SLIM_E_OK && result != SLIM_E_WOULDBLOCK) {
			Widget_EndPrefReadWrite(TWidget_Class(iself->fWidget));
		}
		break;
	case SLIM_WIDGET_CONTENT_STATE_LOAD_PREF_FILE:
		result = iTWidgetContent_OnLoadPrefFile(iself, in_spec);
		if (result != SLIM_E_OK && result != SLIM_E_WOULDBLOCK) {
			Widget_EndPrefReadWrite(TWidget_Class(iself->fWidget));
		}
		break;
	case SLIM_WIDGET_CONTENT_STATE_CLOSE_PREF_FILE:
		result = iTWidgetContent_OnClosePrefFile(iself, in_spec);
		Widget_EndPrefReadWrite(TWidget_Class(iself->fWidget));
		break;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	case SLIM_WIDGET_CONTENT_STATE_SIGNATURE_XML:
		result = iTWidgetContent_OnSignatureXML(iself, in_spec);
		break;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	case SLIM_WIDGET_CONTENT_STATE_LOAD_STARTFILE:
		result = iTWidgetContent_OnLoadStartFile(iself, in_spec);
		break;
	case SLIM_WIDGET_CONTENT_STATE_AVAILABLE:
		result = iTWidgetContent_OnAvailable(iself, in_spec);
		break;
	default:
		SLIM_ASSERT(slim_false);
		result = SLIM_E_GENERIC;
		break;
	}

	return result;
}

/**
 * @todo blocking...
 */
static slim_int
iTWidgetContent_SavePref(iTWidgetContent *iself)
{
	slim_byte *buf;
	slim_int len, l, result;
	slim_opaque file;
	slim_opaque storage;
	TWidgetPrefCookie cookie;

	storage = iself->fStorage;

	len = TWidgetPref_SerializedSize(iself->fPref);

	if (!TWidgetPref_IsChanged(iself->fPref)) {
		return SLIM_E_OK;
	}

	if (len == 0) {
		result = slimWidgetOpenPreferenceFilePeer(storage, iself->fContentID, SLIM_STREAM_WRITE,
			&file);
		if (result == SLIM_E_OK) {
			slimWidgetClosePreferenceFilePeer(storage, file);
		}
		return result;
	}

	buf = slim_memory_alloc(len);
	if (buf == slim_nil) {
		return SLIM_E_NOMEM;
	}

	TWidgetPref_BeginSerialize(iself->fPref, &cookie);
	result = TWidgetPref_Serialize(iself->fPref, &cookie, buf, len, &l);
	TWidgetPref_EndSerialize(iself->fPref, &cookie);
	if (result != SLIM_E_OK) {
		slim_memory_free(buf);
		return result;
	}

	result = slimWidgetOpenPreferenceFilePeer(storage, iself->fContentID, SLIM_STREAM_WRITE, &file);
	if (result != SLIM_E_OK) {
		slim_memory_free(buf);
		return result;
	}

	result = slimWidgetWritePreferenceFilePeer(storage, file, buf, len, &l);
	slimWidgetClosePreferenceFilePeer(storage, file);

	slim_memory_free(buf);

	return result;
}

static void
iTWidgetContent_Tidy(iTMultiContent *base)
{
	iTWidgetContent *iself;
	slim_int result;
#ifdef SLIM_CONFIG_USE_BONDI
	slim_int i;
	TString *networkaccess;
#endif
	iself = (iTWidgetContent *)base;

	switch (iself->fState) {
	case SLIM_WIDGET_CONTENT_STATE_LOAD_CONFIG_XML:
	case SLIM_WIDGET_CONTENT_STATE_PARSE_CONFIG_XML:
	case SLIM_WIDGET_CONTENT_STATE_CLOSE_CONFIG_XML:
		iTWidgetContent_CloseConfigXML(iself);
		break;
	case SLIM_WIDGET_CONTENT_STATE_LOAD_PREF_FILE:
	case SLIM_WIDGET_CONTENT_STATE_CLOSE_PREF_FILE:
		iTWidgetContent_ClosePrefFile(iself);
		break;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	case SLIM_WIDGET_CONTENT_STATE_SIGNATURE_XML:
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	case SLIM_WIDGET_CONTENT_STATE_LOAD_STARTFILE:
	case SLIM_WIDGET_CONTENT_STATE_AVAILABLE:
		result = Widget_StartPrefReadWrite(TWidget_Class(iself->fWidget));
		if (result != SLIM_E_OK) {
			/* ugh! Cannot save pref when updatelib is locking */
			break;
		}
		iTWidgetContent_SavePref(iself);
		Widget_EndPrefReadWrite(TWidget_Class(iself->fWidget));
#ifdef SLIM_CONFIG_USE_BONDI
		if (iself->fNetworkAccessList != slim_nil) {
			networkaccess = slim_handle_lock(iself->fNetworkAccessList);
			for (i=0; i<iself->fNetworkAccesses; i++) {
				TString_Delete(*networkaccess);
				networkaccess++;
			}
			slim_handle_unlock(iself->fNetworkAccessList);
			slim_handle_free(iself->fNetworkAccessList);
			networkaccess = slim_handle_lock(iself->fAsciiNetworkAccessList);
			for (i=0; i<iself->fNetworkAccesses; i++) {
				TString_Delete(*networkaccess);
				networkaccess++;
			}
			slim_handle_unlock(iself->fAsciiNetworkAccessList);
			slim_handle_free(iself->fAsciiNetworkAccessList);
		}
#endif
		break;
	default:
		break;
	}

	TWidgetPref_Delete(iself->fPref);
	TWidgetConfigXMLInfo_Finalize(&iself->fConfigXMLInfo);
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	TWidgetSignatureCNInfo_Finalize(&iself->fSignatureCNInfo);
	TWidgetSignatureCNInfo_Finalize(&iself->fDistributorSignatureCNInfo);
	TWidgetSignatureCNInfo_Finalize(&iself->fAuthorSignatureCNInfo);
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	iTMultiContent_Tidy(base);
}

void
WidgetContent_Initialize(TWidgetContentClass *in_class, TContentClass *in_cont_cls, TDataArena *in_arena,
	TWidgetContentChannelClass *in_channelcls, TURLSchemeInfoClass *in_url_scheme_info_class)
{
	MultiContent_Initialize(&in_class->fBase, in_cont_cls, in_arena, (TMultiContentChannelClass *)in_channelcls);
	in_class->fBase.fClassID = SLIM_MULTICONT_CLSID_EXT_START + 1;	/**< @todo Change ID */
	in_class->fBase.fNewContentSpec = iTWidgetContent_NewContentSpec;
	in_class->fBase.fUpdateContentSpec = iTWidgetContent_UpdateContentSpec;
	in_class->fBase.fTidy = iTWidgetContent_Tidy;
	in_class->fBase.fMultiContentChannelClass = &in_channelcls->fBase;
	in_class->fReadFileChunkSize = SLIM_WIDGET_DEFAULT_READ_FILE_CHUNK_SIZE;
	in_class->fMaxReadersPerContent = -1;	/* unlimited */
	WidgetConfigXMLParser_Initialize(&in_class->fConfigXMLParserClass);
}

void
WidgetContent_Finalize(TWidgetContentClass *in_class)
{
	WidgetConfigXMLParser_Finalize(&in_class->fConfigXMLParserClass);
	MultiContent_Finalize(&in_class->fBase);
}

void
TWidgetContent_SetWidget(TWidgetContent self, TWidget in_widget)
{
	TWidgetContent_Locate(self)->fWidget = in_widget;
	TWidgetContent_Unlocate(self);
}

slim_bool
TWidgetContent_CloneConfigXMLInfo(TWidgetContent self, TWidgetConfigXMLInfo *out_info)
{
	slim_bool ok;
	iTWidgetContent *iself;

	iself = TWidgetContent_Lock(self);
	ok = TWidgetConfigXMLInfo_Clone(&iself->fConfigXMLInfo, out_info);
	TWidgetContent_Unlock(self);

	return ok;
}

slim_bool
TWidgetContent_ConfigXMLIsNetworkAccessAllowed(TWidgetContent self)
{
	slim_bool allowed;
	iTWidgetContent *iself;

	iself = TWidgetContent_Locate(self);
	allowed = (iself->fConfigXMLInfo.fAccess.fPermissionFlag & SLIM_WIDGET_ACCESS_ENABLED_FLAG_NETWORK);
	TWidgetContent_Unlocate(self);

	return allowed;
}

slim_opaque
TWidgetContent_ContentID(TWidgetContent self)
{
	slim_opaque content_id;
	iTWidgetContent *iself;

	iself = TWidgetContent_Locate(self);
	content_id = iself->fContentID;
	TWidgetContent_Unlocate(self);

	return content_id;
}

slim_int
TWidgetContent_GetPref(TWidgetContent self, slim_char *in_key, slim_int in_key_len,
	slim_char **out_value, slim_int *out_value_len)
{
	slim_int result;
	iTWidgetContent *iself;

	iself = TWidgetContent_Lock(self);
	result = TWidgetPref_Get(iself->fPref, in_key, in_key_len, out_value, out_value_len);
	TWidgetContent_Unlock(self);

	return result;
}

slim_int
TWidgetContent_SetPref(TWidgetContent self, slim_char *in_key, slim_int in_key_len,
	slim_char *in_value, slim_int in_value_len)
{
	slim_int result;
	iTWidgetContent *iself;

	iself = TWidgetContent_Lock(self);
	result = TWidgetPref_Set(iself->fPref, in_key, in_key_len, in_value, in_value_len,
							SLIM_WIDGET_PREF_TYPE_UNSPECIFIED);
	TWidgetContent_Unlock(self);

	return result;
}

slim_int
TWidgetContent_RemovePref(TWidgetContent self, slim_char *in_key, slim_int in_key_len)
{
	slim_int result;
	iTWidgetContent *iself;

	iself = TWidgetContent_Lock(self);
	result = TWidgetPref_Remove(iself->fPref, in_key, in_key_len);
	TWidgetContent_Unlock(self);

	return result;
}

slim_int
TWidgetContent_SavePref(TWidgetContent self)
{
	slim_int result;
	iTWidgetContent *iself;

	iself = TWidgetContent_Lock(self);
	result = Widget_StartPrefReadWrite(TWidget_Class(iself->fWidget));
	if (result != SLIM_E_OK) {
		TWidgetContent_Unlock(self);
		return result;
	}
	result = iTWidgetContent_SavePref(iself);
	Widget_EndPrefReadWrite(TWidget_Class(iself->fWidget));
	TWidgetContent_Unlock(self);

	return result;
}

slim_bool
TWidgetContent_IsPrefChanged(TWidgetContent self)
{
	slim_bool changed;
	iTWidgetContent *iself;

	iself = TWidgetContent_Lock(self);
	changed = TWidgetPref_IsChanged(iself->fPref);
	TWidgetContent_Unlock(self);

	return changed;
}

slim_int
TWidgetContent_PrefSize(TWidgetContent self)
{
	slim_int size;
	iTWidgetContent *iself;

	iself = TWidgetContent_Lock(self);
	size = TWidgetPref_SerializedSize(iself->fPref);
	TWidgetContent_Unlock(self);

	return size;
}

slim_int
TWidgetContent_SerializePref(TWidgetContent self, slim_byte *out_buf, slim_int in_len,
	slim_int *out_len)
{
	slim_int result;
	iTWidgetContent *iself;
	TWidgetPrefCookie cookie;

	iself = TWidgetContent_Lock(self);
	TWidgetPref_BeginSerialize(iself->fPref, &cookie);
	result = TWidgetPref_Serialize(iself->fPref, &cookie, out_buf, in_len, out_len);
	TWidgetPref_EndSerialize(iself->fPref, &cookie);
	TWidgetContent_Unlock(self);

	return result;
}

void
TWidgetContent_Suspend(TWidgetContent self)
{
	iTWidgetContent *iself;

	iself = TWidgetContent_Lock(self);
	iself->fFlag |= SLIM_WIDGET_CONTENT_FLAG_SUSPEND;
	TWidgetContent_Unlock(self);
}

void
TWidgetContent_Resume(TWidgetContent self)
{
	iTWidgetContent *iself;

	iself = TWidgetContent_Lock(self);
	iself->fFlag &= ~SLIM_WIDGET_CONTENT_FLAG_SUSPEND;
	TWidgetContent_Unlock(self);
}

#endif /* SLIM_CONFIG_USE_WIDGET */
