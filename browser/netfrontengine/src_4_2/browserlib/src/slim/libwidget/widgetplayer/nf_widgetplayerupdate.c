/*
	nf_widgetplayerupdate.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file  nf_widgetplayerupdate.c
 */

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_WIDGET_UPDATE
#include <slim/private/widget/widgetplayer/widget/widgetplayerupdate.h>
#include <slim/private/widget/widgetplayer/widget/widget.h>


/* TWidgetPlayerUpdate */

static slim_int
slim_hex_decode(slim_byte *out_b, slim_char *in_s, slim_int in_len)
{
	slim_byte *b;
	slim_char *s;
	slim_int i, j;
	slim_bool higher_digit;

	b = out_b;
	s = in_s;

	higher_digit = slim_true;
	for (i = 0, j = 0; i < in_len; i++) {
		if (!slim_isxdigit(s[i])) {
				return SLIM_E_GENERIC;
		}

		if (higher_digit) {
			if (b) {
				b[j] = (slim_byte)slim_ctoi(s[i]);
				b[j] <<= 4;
			}
		} else {
			if (b) {
				b[j] = (slim_byte)(b[j] + (slim_byte)slim_ctoi(s[i])); /* for compile */
			}
			j++;
		}

		higher_digit = !higher_digit;
	}

	if (!higher_digit) {
		return SLIM_E_GENERIC;
	}

	return j;
}

static void
TWidgetPlayerUpdate_Initialize(TWidgetPlayerUpdate *self)
{
	slim_memset(self, 0, sizeof(TWidgetPlayerUpdate));
}

static void
TWidgetPlayerUpdate_Finalize(TWidgetPlayerUpdate *self)
{
	if (self->fId) {
		TString_Delete(self->fId);
		self->fId = slim_nil;
	}

	if (self->fVersion) {
		TString_Delete(self->fVersion);
		self->fVersion = slim_nil;
	}

	if (self->fLang) {
		TString_Delete(self->fLang);
		self->fLang = slim_nil;
	}

	if (self->fRequestURI) {
		TURLString_Delete(self->fRequestURI);
		self->fRequestURI = slim_nil;
	}

	if (self->fUpdateVersion) {
		TString_Delete(self->fUpdateVersion);
		self->fUpdateVersion = slim_nil;
	}

	if (self->fUpdateURI) {
		TURLString_Delete(self->fUpdateURI);
		self->fUpdateURI = slim_nil;
	}
}

static slim_int
TWidgetPlayerUpdate_SetRequestInfo(TWidgetPlayerUpdate *self, TWidgetPlayerInfo *in_info)
{
	if (!in_info) {
		return SLIM_E_INVAL;
	}
	if (!in_info->fId || in_info->fIdLen <= 0) {
		return SLIM_E_INVAL;
	}
	if (!in_info->fVersion || in_info->fVersionLen <= 0) {
		return SLIM_E_INVAL;
	}
	if (!in_info->fLang || in_info->fLangLen <= 0) {
		return SLIM_E_INVAL;
	}
	if (!in_info->fURI || in_info->fURILen <= 0) {
		return SLIM_E_INVAL;
	}

	self->fId = slim_nil;
	self->fVersion = slim_nil;
	self->fLang = slim_nil;
	self->fRequestURI = slim_nil;
	
	self->fId = String_NewSS(in_info->fId, in_info->fIdLen);
	if (!self->fId) {
		goto nomem;
	}

	self->fVersion = String_NewSS(in_info->fVersion, in_info->fVersionLen);
	if (!self->fVersion) {
		goto nomem;
	}

	self->fLang = String_NewSS(in_info->fLang, in_info->fLangLen);
	if (!self->fLang) {
		goto nomem;
	}

	self->fRequestURI = URLString_NewSS(in_info->fURI, in_info->fURILen);
	if (!self->fRequestURI) {
		goto nomem;
	}

	return SLIM_E_OK;

nomem:
	if (self->fId) {
		TString_Delete(self->fId);
	}
	if (self->fVersion) {
		TString_Delete(self->fVersion);
	}
	if (self->fLang) {
		TString_Delete(self->fLang);
	}
	if (self->fRequestURI) {
		TURLString_Delete(self->fRequestURI);
	}

	return SLIM_E_NOMEM;
}

static slim_int
TWidgetPlayerUpdate_SetResponseInfo(TWidgetPlayerUpdate *self, TWidgetPlayerResponseInfo *in_info)
{
	slim_int len;
	slim_char *s;
	slim_int s_len;

	self->fUpdateVersion = slim_nil;
	self->fUpdateURI = slim_nil;
	slim_memset(self->fHash, 0, sizeof(self->fHash));

	self->fUpdateStatus = in_info->fUpdateStatus;

	if (in_info->fVersion) {
		self->fUpdateVersion = String_NewTS(in_info->fVersion);
		if (!self->fUpdateVersion) {
			goto nomem;
		}
	}

	if (in_info->fUpdateURL) {
		self->fUpdateURI = URLString_NewTS(in_info->fUpdateURL);
		if (!self->fUpdateURI) {
			goto nomem;
		}
	}

	if (in_info->fHashHex) {
		s = TString_Lock(in_info->fHashHex);
		s_len = TString_Length(in_info->fHashHex);
		len = slim_hex_decode(slim_nil, s, s_len);
		if (len == sizeof(self->fHash)) {
			slim_hex_decode(self->fHash, s, s_len);
		}
		TString_Unlock(in_info->fHashHex);
	}

	return SLIM_E_OK;

nomem:
	if (self->fUpdateVersion) {
		TString_Delete(self->fUpdateVersion);
	}
	if (self->fUpdateURI) {
		TURLString_Delete(self->fUpdateURI);
	}

	return SLIM_E_NOMEM;
}

/* TWidgetPlayerUpdateProcessor */

/* Private methods */
#define TWidgetUpdateProcessor_GetPlayerUpdateProcessor(IF) ((TWidgetPlayerUpdateProcessor *)(IF))
static slim_int TWidgetPlayerUpdateProcessor_PreProgress(TWidgetUpdateProcessor *IF, slim_int *out_sleep);
static void TWidgetPlayerUpdateProcessor_NotifyRetrieverState(TWidgetUpdateProcessor *IF, slim_int in_state, slim_int in_error, TWidgetUpdateRetriever *in_retriever);

/* Private method called by TWidgetPlayerUpdateRetriever */
static slim_int TWidgetPlayerUpdateProcessor_SetUpdateInfo(TWidgetPlayerUpdateProcessor *self, TWidgetPlayerResponseInfo *in_info);

/* miscellaneous stuff */
static slim_int TWidgetPlayerUpdateProcessor_StartRetrievers(TWidgetPlayerUpdateProcessor *self);
#ifdef SLIM_CONFIG_DEBUG
#define IsValidRetrieversFinish(self) ((self)->fNumRetrievers == (self)->fNumRetrieverSuccess + (self)->fNumRetrieverError + (self)->fNumRetrieverAborted)
#endif

/* Private methods */

static slim_int
TWidgetPlayerUpdateProcessor_StartRetrievers(TWidgetPlayerUpdateProcessor *self)
{
	TWidgetPlayerUpdateRetriever *r;
	slim_pix p;

	r = WidgetPlayerUpdateRetriever_New(self, self->fContext->fBrowser, self->fInfo.fRequestURI,
										self->fInfo.fId, self->fInfo.fVersion, self->fInfo.fLang);
	if (!r) {
		return SLIM_E_NOMEM;
	}

	p = TWidgetUpdateRetrieverList_Append(&self->fContext->fRetrievers, TWidgetPlayerUpdateRetriever_GetBase(r));
	if (p == slim_pix_nil) {
		TWidgetUpdateRetriever_Delete(TWidgetPlayerUpdateRetriever_GetBase(r));
		return SLIM_E_NOMEM;
	}

#ifdef SLIM_CONFIG_DEBUG	
	self->fNumRetrievers++;
#endif

	return SLIM_E_OK;
}

static slim_int
TWidgetPlayerUpdateProcessor_PreProgress(TWidgetUpdateProcessor *IF, slim_int *out_sleep)
{
	TWidgetPlayerUpdateProcessor *self = TWidgetUpdateProcessor_GetPlayerUpdateProcessor(IF);
	slim_int result;

	SLIM_ASSERT(self->fState == SLIM_WIDGETPLAYER_UPDATECHECK_STATE_NONE);

	if (!TBrowser_PostWidgetPlayerUpdateCheckState(self->fContext->fBrowser, SLIM_WIDGETPLAYER_UPDATECHECK_STATE_SETUP)) {
		self->fError = SLIM_E_NOMEM;
		self->fState = SLIM_WIDGETPLAYER_UPDATECHECK_STATE_DONE;
		TBrowser_PostWidgetPlayerUpdateCheckState(self->fContext->fBrowser, self->fState);
		*out_sleep = SLIM_INT_MAX;
		return SLIM_POLL_ERROR;
	}
	self->fState = SLIM_WIDGETPLAYER_UPDATECHECK_STATE_SETUP;

	result = TWidgetPlayerUpdateProcessor_StartRetrievers(self);
	if (result != SLIM_E_OK) {
		self->fError = result;
		self->fState = SLIM_WIDGETPLAYER_UPDATECHECK_STATE_DONE;
		TBrowser_PostWidgetPlayerUpdateCheckState(self->fContext->fBrowser, self->fState);
		*out_sleep = SLIM_INT_MAX;
		return SLIM_POLL_ERROR;
	}

	return SLIM_POLL_DONE;
}

static void
TWidgetPlayerUpdateProcessor_NotifyRetrieverState(TWidgetUpdateProcessor *IF, slim_int in_state, slim_int in_error, TWidgetUpdateRetriever *in_retriever)
{
	TWidgetPlayerUpdateProcessor *self = TWidgetUpdateProcessor_GetPlayerUpdateProcessor(IF);

	switch (in_state) {
	case SLIM_UPDATERETRIEVER_STATE_NONE:
		SLIM_ASSERT(slim_false);
		break;
	case SLIM_UPDATERETRIEVER_STATE_PREPROCESSING:
		SLIM_ASSERT(slim_false);
		break;
	case SLIM_UPDATERETRIEVER_STATE_PROCESSING:
		SLIM_ASSERT(self->fState == SLIM_WIDGETPLAYER_UPDATECHECK_STATE_SETUP);
		if (self->fState != SLIM_WIDGETPLAYER_UPDATECHECK_STATE_RETRIEVING) {
			self->fState = SLIM_WIDGETPLAYER_UPDATECHECK_STATE_RETRIEVING;
			TBrowser_PostWidgetPlayerUpdateCheckState(self->fContext->fBrowser, self->fState);
		}
		break;
	case SLIM_UPDATERETRIEVER_STATE_POSTPROCESSING:
		SLIM_ASSERT(slim_false);
		break;
	case SLIM_UPDATERETRIEVER_STATE_DONE:
#ifdef SLIM_CONFIG_DEBUG
		self->fNumRetrieverSuccess++;
		SLIM_ASSERT(IsValidRetrieversFinish(self));
#endif
		self->fState = SLIM_WIDGETPLAYER_UPDATECHECK_STATE_DONE;
		TBrowser_PostWidgetPlayerUpdateCheckState(self->fContext->fBrowser, self->fState);
		break;
	case SLIM_UPDATERETRIEVER_STATE_ERROR:
#ifdef SLIM_CONFIG_DEBUG
		self->fNumRetrieverError++;
		SLIM_ASSERT(IsValidRetrieversFinish(self));
#endif
		self->fState = SLIM_WIDGETPLAYER_UPDATECHECK_STATE_DONE;
		self->fError = in_error;
		TBrowser_PostWidgetPlayerUpdateCheckState(self->fContext->fBrowser, self->fState);
		break;
	case SLIM_UPDATERETRIEVER_STATE_ABORTED:
#ifdef SLIM_CONFIG_DEBUG
		self->fNumRetrieverAborted++;
		SLIM_ASSERT(IsValidRetrieversFinish(self));
#endif
		self->fState = SLIM_WIDGETPLAYER_UPDATECHECK_STATE_DONE;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

static slim_int
TWidgetPlayerUpdateProcessor_SetUpdateInfo(TWidgetPlayerUpdateProcessor *self, TWidgetPlayerResponseInfo *in_info)
{
	return TWidgetPlayerUpdate_SetResponseInfo(&self->fInfo, in_info);
}

/* Public methods */

TWidgetPlayerUpdateProcessor *
WidgetPlayerUpdateProcessor_New(TWidgetUpdateCheckContext *in_context)
{
	TWidgetPlayerUpdateProcessor *processor;

	processor = slim_memory_zeroalloc(sizeof(TWidgetPlayerUpdateProcessor));
	if (!processor) {
		return slim_nil;
	}

	TWidgetUpdateProcessor_Initialize(&processor->fIF);
	processor->fIF.fPreProgress = TWidgetPlayerUpdateProcessor_PreProgress;
	processor->fIF.fNotifyRetrieverState = TWidgetPlayerUpdateProcessor_NotifyRetrieverState;

	processor->fContext = in_context;

	TWidgetPlayerUpdate_Initialize(&processor->fInfo);

#ifdef SLIM_CONFIG_DEBUG
	processor->fNumRetrievers = 0;
	processor->fNumRetrieverSuccess = 0;
	processor->fNumRetrieverError = 0;
	processor->fNumRetrieverAborted = 0;
#endif

	processor->fState = SLIM_WIDGETPLAYER_UPDATECHECK_STATE_NONE;
	processor->fError = SLIM_E_OK;

	return processor;
}

void
TWidgetPlayerUpdateProcessor_Delete(TWidgetPlayerUpdateProcessor *self)
{
	TWidgetPlayerUpdate_Finalize(&self->fInfo);
	slim_memory_free(self);
}

slim_int TWidgetPlayerUpdateProcessor_AddPlayer(TWidgetPlayerUpdateProcessor *self, TWidgetPlayerInfo *in_info)
{
	return TWidgetPlayerUpdate_SetRequestInfo(&self->fInfo, in_info);
}

slim_int
TWidgetPlayerUpdateProcessor_GetUpdateCheckState(TWidgetPlayerUpdateProcessor *self)
{
	return self->fState;
}

slim_int
TWidgetPlayerUpdateProcessor_GetErrorCode(TWidgetPlayerUpdateProcessor *self)
{
	return self->fError;
}

slim_bool
TWidgetPlayerUpdateProcessor_GetUpdateInfo(TWidgetPlayerUpdateProcessor *self, TWidgetPlayerUpdateInfo *out_info)
{
	if (self->fState != SLIM_WIDGETPLAYER_UPDATECHECK_STATE_DONE) {
		return slim_false;
	}

	if (out_info) {
		out_info->fStatus = self->fInfo.fUpdateStatus;
		out_info->fVersion = self->fInfo.fUpdateVersion;
		out_info->fUpdateURI = self->fInfo.fUpdateURI;
		out_info->fHash = self->fInfo.fHash;
		out_info->fHashLen = sizeof(self->fInfo.fHash);
	}

	return slim_true;
}


/* TWidgetPlayerUpdateRetriever */

#define SLIM_WIDGET_UPDATE_XML_DECLARATION SLIM_T("<?xml version=\"1.0\" encoding=\"utf-8\"?>")
#define SLIM_WIDGET_UPDATE_XMLNS SLIM_T("http://widgets.access-company.com/2.0/p/")
#define SLIM_WIDGET_UPDATE_REQUEST_HEADER SLIM_T("Content-Type: application/xml; charset=utf-8\015\012")

/* Private methods */
#define TWidgetUpdateRetriever_GetPlayerUpdateRetriever(base) ((TWidgetPlayerUpdateRetriever *)(base))
static void TWidgetPlayerUpdateRetriever_Delete(TWidgetUpdateRetriever *base);
static slim_int TWidgetPlayerUpdateRetriever_InitializeContentRequest(TWidgetUpdateRetriever *base, TContentRequest *out_req);
static slim_int TWidgetPlayerUpdateRetriever_ParseResponse(TWidgetUpdateRetriever *base, slim_char *in_response, slim_int in_len, slim_bool in_eof);

static void
TWidgetPlayerUpdateRetriever_Delete(TWidgetUpdateRetriever *base)
{
	TWidgetPlayerUpdateRetriever *self = TWidgetUpdateRetriever_GetPlayerUpdateRetriever(base);

	TWPlayerResXMLParser_Finalize(&self->fParser);
	WPlayerResXMLParser_Finalize(&self->fParserClass);
	TWidgetUpdateRetriever_Finalize(&self->fBase);
	slim_memory_free(self);
}

#define CHKERR(expr) { if (!(expr)) goto end_string_format; }

static TString
TWidgetPlayerUpdateRetriever_PlayerRequestXML(TWidgetPlayerUpdateRetriever *self)
{
	TStringFormatCookie cookie;
	TString str;

	str = String_NewCS(SLIM_T(""));
	if (!str) {
		return slim_nil;
	}

	TString_StartFormat(str, &cookie);
	CHKERR(TString_FormatCS(str, &cookie, SLIM_WIDGET_UPDATE_XML_DECLARATION));
	CHKERR(TString_FormatCS(str, &cookie, SLIM_T("<nfw xmlns=\"")));
	CHKERR(TString_FormatCS(str, &cookie, SLIM_WIDGET_UPDATE_XMLNS));
	CHKERR(TString_FormatCS(str, &cookie, SLIM_T("\">")));

	CHKERR(TString_FormatCS(str, &cookie, SLIM_T("<player id=\"")));
	CHKERR(TString_FormatTS(str, &cookie, self->fId));
	CHKERR(TString_FormatCS(str, &cookie, SLIM_T("\" version=\"")));
	CHKERR(TString_FormatTS(str, &cookie, self->fVersion));
	CHKERR(TString_FormatCS(str, &cookie, SLIM_T("\" lang=\"")));
	CHKERR(TString_FormatTS(str, &cookie, self->fLang));
	CHKERR(TString_FormatCS(str, &cookie, SLIM_T("\" />")));

	CHKERR(TString_FormatCS(str, &cookie, SLIM_T("</nfw>")));
	TString_EndFormat(str, &cookie);

	return str;

end_string_format:
	TString_EndFormat(str, &cookie);
	TString_Delete(str);
	return slim_nil;
}

static slim_int
TWidgetPlayerUpdateRetriever_InitializeContentRequest(TWidgetUpdateRetriever *base, TContentRequest *out_req)
{
	TWidgetPlayerUpdateRetriever *self = TWidgetUpdateRetriever_GetPlayerUpdateRetriever(base);
	TBrowser *browser;
	slim_int result;
	TURLString uri;
	TString postdata;
	slim_bool ok;

	browser = TWidgetPlayerUpdateRetriever_GetBase(self)->fBrowser;

	result = slim_www_make_html_url_nocdata(slim_nil, TURLString_Lock(self->fURL), TURLString_Length(self->fURL),
											SLIM_CHARSET_US_ASCII, SLIM_CHARSET_US_ASCII, &browser->fURLSchemeInfoClass, 
											&uri, slim_nil);
	TURLString_Unlock(self->fURL);
	if (result != SLIM_E_OK) {
		return result;
	}

	result = TContentRequest_I18NInitializeUS(out_req, &browser->fContentClass, SLIM_CONTENT_BY_USER, 
											  SLIM_CONTENT_METHOD_POST, slim_nil, uri, SLIM_CHARSET_US_ASCII, 
											  slim_nil);
	TURLString_Delete(uri);
	if (result != SLIM_E_OK) {
		return result;
	}

	postdata = TWidgetPlayerUpdateRetriever_PlayerRequestXML(self);
	if (postdata == slim_nil) {
		TContentRequest_Finalize(out_req);
		return SLIM_E_NOMEM;
	}
	ok = TContentRequest_SetPostDataSS(out_req, SLIM_CONTENT_POST_PLAINTEXT,
									   TString_Lock(postdata), TString_Length(postdata));
	TString_Unlock(postdata);
	TString_Delete(postdata);
	if (!ok) {
		TContentRequest_Finalize(out_req);
		return SLIM_E_NOMEM;
	}

	/* Specify the Content-Type */
	out_req->fHTTPHeader = String_NewCS(SLIM_WIDGET_UPDATE_REQUEST_HEADER);
	if (!out_req->fHTTPHeader) {
		TContentRequest_Finalize(out_req);
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

static slim_int
TWidgetPlayerUpdateRetriever_ParseResponse(TWidgetUpdateRetriever *base, slim_char *in_response, slim_int in_len, slim_bool in_eof)
{
	TWidgetPlayerUpdateRetriever *self = TWidgetUpdateRetriever_GetPlayerUpdateRetriever(base);
	TWidgetPlayerUpdateProcessor *processor = TWidgetUpdateProcessor_GetPlayerUpdateProcessor(base->fProcessor);
	slim_int result;

	result = TWPlayerResXMLParser_Parse(&self->fParser, in_response, in_len, in_eof);
	if (result != SLIM_E_OK) {
		return result;
	}

	result = TWidgetPlayerUpdateProcessor_SetUpdateInfo(processor, &self->fParser.fResponseInfo);

	return result;
}

TWidgetPlayerUpdateRetriever *
WidgetPlayerUpdateRetriever_New(TWidgetPlayerUpdateProcessor *in_processor, TBrowser *in_browser, TURLString in_url, TString in_player_id, TString in_player_version, TString in_player_lang)
{
	TWidgetPlayerUpdateRetriever *retriever;
	slim_bool ok;

	retriever = slim_memory_alloc(sizeof(TWidgetPlayerUpdateRetriever));
	if (!retriever) {
		return slim_nil;
	}

	TWidgetUpdateRetriever_Initialize(&retriever->fBase, in_browser, TWidgetPlayerUpdateProcessor_GetIF(in_processor));
	retriever->fBase.fDelete = TWidgetPlayerUpdateRetriever_Delete;
	retriever->fBase.fInitializeContentRequest = TWidgetPlayerUpdateRetriever_InitializeContentRequest;
	retriever->fBase.fParseResponse = TWidgetPlayerUpdateRetriever_ParseResponse;

	WPlayerResXMLParser_Initialize(&retriever->fParserClass);
	ok = TWPlayerResXMLParser_Initialize(&retriever->fParser, &retriever->fParserClass);
	if (!ok) {
		WPlayerResXMLParser_Finalize(&retriever->fParserClass);
		TWidgetUpdateRetriever_Finalize(&retriever->fBase);
		slim_memory_free(retriever);
		return slim_nil;
	}

	retriever->fURL = in_url;
	retriever->fId = in_player_id;
	retriever->fVersion = in_player_version;
	retriever->fLang = in_player_lang;

	return retriever;
}
#endif /* SLIM_CONFIG_USE_WIDGET_UPDATE */
