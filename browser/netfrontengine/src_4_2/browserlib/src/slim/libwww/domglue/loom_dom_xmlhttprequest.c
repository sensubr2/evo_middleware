/*
	loom_dom_xmlhttprequest.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/loom_dom.h>
#include <slim/private/www/loom_dom.h>
#include <slim/private/www/dombind.h>
#include <slim/private/www/loom_vocab_domglueid.h>
#include <libwww/dom/slim_dom_ext_private.h>

#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM

struct TDOMBindWindow_Secondary_ {
	TDOMBindWindow fBase;
	TXHRDocument *fXHRDocument;
};
typedef struct TDOMBindWindow_Secondary_ TDOMBindWindow_Secondary;

static void
DOMBind_SecondaryWindowFinalizeProc(TDOMBindWindow *in_window)
{
	TDOMBindWindow_Secondary *window = (TDOMBindWindow_Secondary *)in_window;

	TXHRDocument_Delete(window->fXHRDocument);
	window->fXHRDocument = slim_nil;
}

static slim_pix
DOMBind_NewXHRDocumentWindow(TDOMBindClass *in_class, TBrowserPane *in_pane, TDOMBind *in_bind)
{
	slim_pix pix;
	TDOMBindWindow_Secondary *window;
	TXHRDocument *doc;

	doc = XHRDocument_New(in_pane->fClass->fBrowser);
	if (!doc)
		return slim_pix_nil;

	pix = DOMBind_NewItem(in_class, sizeof(TDOMBindWindow_Secondary));
	if (!pix) {
		TXHRDocument_Delete(doc);
		return pix;
	}
	window = DOMBind_LocateItem(in_class, pix);
	window->fBase.fPane = in_pane;
	window->fBase.fNetDoc = slim_nil;
	window->fBase.fBind = in_bind;
	window->fBase.fWindowFlag = SLIM_DOM_BIND_WINDOW_FLAG_SECONDARY;
	window->fBase.fUseCount = 1;
	window->fBase.fFinalizeProc = DOMBind_SecondaryWindowFinalizeProc;
	window->fXHRDocument = doc;
	DOMBind_UnlocateItem(in_class, pix);
	DOMBind_ChainChildFirst(in_class, in_class->fWindowList, pix);
#if 0
	SLIM_DPW(("[New %x]", pix));
#endif
	return pix;
}

slim_int
DOMBind_NewXMLDocumentWindow(TDOMBindClass *in_class, TBrowserPane *in_pane, TDOMBind *in_bind,
	slim_split_ss *in_uri, slim_split_ss *in_prefix, slim_split_ss *in_localname, slim_int in_charset,
	slim_pix *out_window_pix, slim_pix *out_root_pix)
{
	slim_pix window_pix;
	TDOMBindWindow_Secondary *window;
	TXHRDocument *document;
	slim_int err;
	TNetDoc *netdoc;

	window_pix = DOMBind_NewXHRDocumentWindow(in_class, in_pane, in_bind);
	if (!window_pix)
		return SLIM_E_NOMEM;
	window = DOMBind_LocateItem(in_class, window_pix);
	document = window->fXHRDocument;
	DOMBind_UnlocateItem(in_class, window_pix);

	err = TXHRDocument_StartNS(document, in_uri, in_prefix, in_localname, in_charset);
	if (err != SLIM_E_OK) {
		DOMBind_DeleteDOMBindWindow(in_class, window_pix);
		return err;
	}
	netdoc = TXHRDocument_NetDoc(document);
	window = DOMBind_LocateItem(in_class, window_pix);
	window->fBase.fNetDoc = netdoc;
	DOMBind_UnlocateItem(in_class, window_pix);
	*out_window_pix = window_pix;
	*out_root_pix = TPageOutline_Root(TNetDoc_PageOutline(netdoc));
	return SLIM_E_OK;
}

/* XMLHttpRequest internal object */

/* iTXMLHttpReqInfo::fXHRFlag */
#define SLIM_XMLHTTPREQ_FLAG_ASYNC 0x00000001
#define SLIM_XMLHTTPREQ_FLAG_CONTREQ_INITIALIZED 0x00000002
#define SLIM_XMLHTTPREQ_FLAG_QUERY_HTTP_REQUEST		0x00000004
#define SLIM_XMLHTTPREQ_FLAG_PERMIT_HTTP_REQUEST	0x00000008

#define SLIM_XMLHTTPREQ_READYSTATE_NONE -1
#define SLIM_XMLHTTPREQ_READYSTATE_UNINITIALIZED 0
#define SLIM_XMLHTTPREQ_READYSTATE_LOADING 1
#define SLIM_XMLHTTPREQ_READYSTATE_LOADED 2
#define SLIM_XMLHTTPREQ_READYSTATE_INTERACTIVE 3
#define SLIM_XMLHTTPREQ_READYSTATE_COMPLETED 4

struct iTXMLHttpReqInfo_ {
	slim_int fXHRFlag;
	TContentRequest fContentRequest;
	TURLString fBaseURL;
	slim_int fReadyState;
	TContentClass *fContentClass;
	TBrowserPane *fPane;
	TDOMBind *fDOMBind;
	TDOMBindClass *fDOMBindClass;

	slim_pix fWindowPix;
};
typedef struct iTXMLHttpReqInfo_ iTXMLHttpReqInfo;
typedef struct iTXMLHttpReqInfo_ **TXMLHttpReqInfo;

#define TXMLHttpReqInfo_Lock(self) (slim_handle_lock((slim_handle)(self)))
#define TXMLHttpReqInfo_Unlock(self) (slim_handle_unlock((slim_handle)(self)))
#define TXMLHttpReqInfo_Locate(self) (slim_handle_locate((slim_handle)(self)))
#define TXMLHttpReqInfo_Unlocate(self) (slim_handle_unlocate((slim_handle)(self)))

static TXMLHttpReqInfo
XMLHttpReqInfo_New(TBrowser *in_browser, TBrowserPane *in_pane, TDOMBind *in_bind, TURLString in_base_url)
{
	TXMLHttpReqInfo self;
	iTXMLHttpReqInfo *iself;
	TURLString base_url;

	SLIM_FROM_PUSH(SLIM_BROWSER_FROM_DOM);
#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
	SLIM_ASSERT(in_base_url != slim_nil);
#endif
	base_url = URLString_NewUS(in_base_url);
	SLIM_FROM_POP();
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
	if (!base_url)
		return slim_nil;
#endif
	SLIM_FROM_PUSH(SLIM_BROWSER_FROM_DOM);
	self = (TXMLHttpReqInfo)slim_handle_zeroalloc(sizeof(iTXMLHttpReqInfo));
	SLIM_FROM_POP();
	if (!self) {
		TURLString_Delete(base_url);
		return self;
	}
	iself = TXMLHttpReqInfo_Locate(self);
	iself->fContentClass = &in_browser->fContentClass;
	iself->fPane = in_pane;
	iself->fDOMBind = in_bind;
	iself->fDOMBindClass = in_bind->fClass;
	iself->fReadyState = SLIM_XMLHTTPREQ_READYSTATE_UNINITIALIZED;
	iself->fBaseURL = base_url;
	TXMLHttpReqInfo_Unlocate(self);
	return self;
}

static void
iTXMLHttpReqInfo_Abort(iTXMLHttpReqInfo *iself)
{
	if (iself->fXHRFlag & SLIM_XMLHTTPREQ_FLAG_CONTREQ_INITIALIZED) {
		TContentRequest_Finalize(&iself->fContentRequest);
		slim_memset(&iself->fContentRequest, 0, sizeof(TContentRequest));
		iself->fXHRFlag &= ~SLIM_XMLHTTPREQ_FLAG_CONTREQ_INITIALIZED;
	}
	if (iself->fWindowPix) {
		DOMBind_DeleteDOMBindWindow(iself->fDOMBindClass, iself->fWindowPix);
		iself->fWindowPix = slim_pix_nil;
	}
	iself->fXHRFlag = SLIM_FLAG_NONE;
	iself->fReadyState = SLIM_XMLHTTPREQ_READYSTATE_UNINITIALIZED;
}

static void
TXMLHttpReqInfo_Abort(TXMLHttpReqInfo self)
{
	iTXMLHttpReqInfo *iself;

	iself = TXMLHttpReqInfo_Lock(self);
	iTXMLHttpReqInfo_Abort(iself);
	TXMLHttpReqInfo_Unlock(self);
}

static void
TXMLHttpReqInfo_Delete(TXMLHttpReqInfo self)
{
	iTXMLHttpReqInfo *iself;

	iself = TXMLHttpReqInfo_Lock(self);
	iTXMLHttpReqInfo_Abort(iself);
	if (iself->fBaseURL) {
		TURLString_Delete(iself->fBaseURL);
		iself->fBaseURL = slim_nil;
	}
	TXMLHttpReqInfo_Unlock(self);
	slim_handle_free((slim_handle)self);
}

static slim_int
TXMLHttpReqInfo_ReadyState(TXMLHttpReqInfo self)
{
	iTXMLHttpReqInfo *iself;
	slim_int ready_state;

	iself = TXMLHttpReqInfo_Locate(self);
	ready_state = iself->fReadyState;
	TXMLHttpReqInfo_Unlocate(self);
	return ready_state;
}

static slim_int
TXMLHttpReqInfo_Method(TXMLHttpReqInfo self)
{
	iTXMLHttpReqInfo *iself;
	slim_int method;

	iself = TXMLHttpReqInfo_Locate(self);
	method = TContentRequest_Method(&iself->fContentRequest);
	TXMLHttpReqInfo_Unlocate(self);
	return method;
}

static slim_int
TXMLHttpReqInfo_XHRFlag(TXMLHttpReqInfo self)
{
	iTXMLHttpReqInfo *iself;
	slim_int flag;

	iself = TXMLHttpReqInfo_Locate(self);
	flag = iself->fXHRFlag;
	TXMLHttpReqInfo_Unlocate(self);
	return flag;
}

#define TXMLHttpReqInfo_IsAsync(self) (TXMLHttpReqInfo_XHRFlag(self) & SLIM_XMLHTTPREQ_FLAG_ASYNC)

static TXHRDocument *
TXMLHttpReqInfo_Document(TXMLHttpReqInfo self)
{
	iTXMLHttpReqInfo *iself;
	TDOMBindWindow_Secondary *window;
	TDOMBindClass *bind_class;
	TXHRDocument *document = slim_nil;;

	iself = TXMLHttpReqInfo_Locate(self);
	if (iself->fWindowPix) {
		bind_class = iself->fDOMBindClass;
		window = DOMBind_LocateItem(bind_class, iself->fWindowPix);
		document = window->fXHRDocument;
		DOMBind_UnlocateItem(bind_class, iself->fWindowPix);
	}
	TXMLHttpReqInfo_Unlocate(self);
	return document;
}

static TContent
TXMLHttpReqInfo_Content(TXMLHttpReqInfo self)
{
	TXHRDocument *document;

	document = TXMLHttpReqInfo_Document(self);
	if (document)
		return document->fContent;
	return slim_nil;
}

static slim_int
TXMLHttpReqInfo_Status(TXMLHttpReqInfo self)
{
	TContent content;

	content = TXMLHttpReqInfo_Content(self);
	if (!content)
		return 0;
	return TContent_StatusCode(content);
}

static TURLString
TXMLHttpReqInfo_URL(TXMLHttpReqInfo self)
{
	iTXMLHttpReqInfo *iself;
	TURLString url;

	iself = TXMLHttpReqInfo_Locate(self);
	SLIM_ASSERT(iself->fXHRFlag & SLIM_XMLHTTPREQ_FLAG_CONTREQ_INITIALIZED);
	url = TContentRequest_URL(&iself->fContentRequest);
	TXMLHttpReqInfo_Unlocate(self);
	return url;
}

static slim_int
TXMLHttpReqInfo_Open(TXMLHttpReqInfo self, TScriptEngine in_engine, slim_int in_method, slim_char *in_url_s, slim_int in_url_len,
	slim_bool in_async, slim_bool in_do_auth, slim_char *in_user_s, slim_int in_user_len, slim_char *in_pass_s, slim_int in_pass_len)
{
	TContentAuth auth;
	iTXMLHttpReqInfo *iself;
	slim_int err;
#ifdef STB_PATCHES_222
	slim_int to_charset;
	TURLString url;
#endif

	auth = slim_nil;
	if (in_do_auth) {
		/*
		 * Don't set AVAIL flag to TContentAuth because of no realm.
		 * This TContentAuth will be used as a session authentication information
		 * if the server will require to authenticate the user.
		 */
		auth = ContentAuth_New(SLIM_HTTP_AUTH_TYPE_BASIC, SLIM_HTTP_AUTH_TARGET_PAGE);
		if (auth == slim_nil) {
			return SLIM_E_NOMEM;
		}
		if (!TContentAuth_SetUserID(auth, in_user_s, in_user_len, slim_false)) {
			TContentAuth_Delete(auth);
			return SLIM_E_NOMEM;
		}
		if (!TContentAuth_SetPassword(auth, in_pass_s, in_pass_len, slim_false)) {
			TContentAuth_Delete(auth);
			return SLIM_E_NOMEM;
		}
	}

	iself = TXMLHttpReqInfo_Lock(self);
	iTXMLHttpReqInfo_Abort(iself);
#ifdef STB_PATCHES_222
	to_charset = TScriptEngine_CharSet(in_engine);
	SLIM_ASSERT(to_charset >= 0);
	if (CharSetInfo_GetLangSet(to_charset) == SLIM_I18N_LANGSET_UNIVERSAL) {
		to_charset = SLIM_CHARSET_UTF_8;
	}
	
	err = slim_www_make_html_url(iself->fBaseURL, in_url_s, in_url_len, to_charset, iself->fContentClass->fURLSchemeInfoClass, slim_nil, &url, &to_charset);
	if (err == SLIM_E_OK){
		err = TContentRequest_I18NInitializeUS(&iself->fContentRequest, iself->fContentClass, SLIM_CONTENT_CACHE_NOCACHE|SLIM_CONTENT_BY_SCRIPT|SLIM_CONTENT_INHIBIT_WRITE_CACHE, in_method,
			slim_nil, url, to_charset, slim_nil);
		TURLString_Delete(url);
	}
#else
	err = TContentRequest_I18NInitializeSS(&iself->fContentRequest, iself->fContentClass, SLIM_CONTENT_CACHE_NOCACHE|SLIM_CONTENT_BY_SCRIPT|SLIM_CONTENT_INHIBIT_WRITE_CACHE,
		in_method, slim_nil, iself->fBaseURL, in_url_s, in_url_len, TScriptEngine_CharSet(in_engine), slim_nil);
#endif
	if (err != SLIM_E_OK) {
		TXMLHttpReqInfo_Unlock(self);
		if (auth != slim_nil) {
			TContentAuth_Delete(auth);
		}
		return err;
	}
	if (auth != slim_nil) {
		TContentRequest_SetPageAuth(&iself->fContentRequest, auth);
		TContentAuth_SetFlag(auth, SLIM_CNTAUTH_FLAG_AVAIL, slim_true);
	}
	iself->fContentRequest.fRequestTypeFlag |= SLIM_CONTENT_REQUEST_INHIBIT_SHARE | SLIM_CONTENT_REQUEST_XMLHTTPREQUEST;
	iself->fContentRequest.fRequestTypeFlag |= SLIM_CONTENT_REQUEST_XMLHTTPREQUEST;
	iself->fReadyState = SLIM_XMLHTTPREQ_READYSTATE_LOADING;
	iself->fXHRFlag |= SLIM_XMLHTTPREQ_FLAG_CONTREQ_INITIALIZED;
	if (in_async)
		iself->fXHRFlag |= SLIM_XMLHTTPREQ_FLAG_ASYNC;
	else
		iself->fXHRFlag &= ~SLIM_XMLHTTPREQ_FLAG_ASYNC;
	TXMLHttpReqInfo_Unlock(self);
	return SLIM_E_OK;
}

static slim_int
TXMLHttpReqInfo_Send(TXMLHttpReqInfo self, slim_char *in_body_s, slim_int in_body_len, slim_int in_charset)
{
	iTXMLHttpReqInfo *iself;
	TContent content;
	slim_int err, converted_len;
	slim_char *s, *converted_str;
	slim_split_ss ss[3];
	slim_bool content_type_specified, ok;
	TDOMBindWindow_Secondary *window;

	iself = TXMLHttpReqInfo_Lock(self);
	switch(iself->fReadyState) {
	case SLIM_XMLHTTPREQ_READYSTATE_LOADING:
		/* Ugh!: check DOMBind is valid */
		SLIM_ASSERT(iself->fWindowPix == slim_pix_nil);
		iself->fWindowPix = DOMBind_NewXHRDocumentWindow(iself->fDOMBindClass, iself->fPane, iself->fDOMBind);
		if (iself->fWindowPix == slim_pix_nil) {
			iTXMLHttpReqInfo_Abort(iself);
			err = SLIM_E_NOMEM;
			break;
		}
		if (in_body_s) {
			content_type_specified = slim_false;
			if (iself->fContentRequest.fHTTPHeader) {
				s = TString_Locate(iself->fContentRequest.fHTTPHeader);
				SLIM_SPLIT_SS_SET(ss[0], s, slim_strlen(s));
				content_type_specified = slim_inet_split_header_id(ss, SLIM_HTTPHDR_CONTENT_TYPE);
				TString_Unlocate(iself->fContentRequest.fHTTPHeader);
			} else {
				content_type_specified = slim_false;
			}
			if (!content_type_specified) {
				ok = TContentRequest_AddHTTPHeaderByID(&iself->fContentRequest, SLIM_HTTPHDR_CONTENT_TYPE, SLIM_T("text/xml"), 8);
				if (!ok) {
					iTXMLHttpReqInfo_Abort(iself);
					err = SLIM_E_NOMEM;
					break;
				}
			}
			SLIM_SPLIT_SS_SET(ss[0], in_body_s, in_body_len);
			converted_len = CharSet_Convert(slim_nil, &ss[0], SLIM_CHARSET_UTF_8, in_charset);
			if (converted_len <= 0) {
				/* invalid character */
				converted_str = slim_nil;
				converted_len = 0;
			} else {
				converted_str = slim_memory_alloc(converted_len);
				if(!converted_str) {
					iTXMLHttpReqInfo_Abort(iself);
					err = SLIM_E_NOMEM;
					break;
				}
				converted_len = CharSet_Convert(converted_str, &ss[0], SLIM_CHARSET_UTF_8, in_charset);
			}
			ok = TContentRequest_SetPostDataSS(&iself->fContentRequest, SLIM_CONTENT_POST_PLAINTEXT, converted_str, converted_len);
			if (converted_str)
				slim_memory_free(converted_str);
			if (!ok) {
				iTXMLHttpReqInfo_Abort(iself);
				err = SLIM_E_NOMEM;
				break;
			}
		}
		err = Content_Open(iself->fContentClass, &iself->fContentRequest, &content);
		if (err != SLIM_E_OK) {
			iTXMLHttpReqInfo_Abort(iself);
			break;
		}
		window = DOMBind_LocateItem(iself->fDOMBindClass, iself->fWindowPix);
		TXHRDocument_SetContent(window->fXHRDocument, content);
		DOMBind_UnlocateItem(iself->fDOMBindClass, iself->fWindowPix);
		iself->fReadyState = SLIM_XMLHTTPREQ_READYSTATE_LOADED;
		TContent_SetRequestedMIMEType(content, SLIM_MIME_TEXT_XML);
		err = SLIM_E_OK;
		break;
	default:
		SLIM_ASSERT(slim_false);
		err = SLIM_E_OK;
		break;
	}
	TXMLHttpReqInfo_Unlock(self);
	return err;
}

static slim_int
TXMLHttpReqInfo_Progress(TXMLHttpReqInfo self, slim_int *out_state)
{
	iTXMLHttpReqInfo *iself;
	TXHRDocument *document;
	slim_int err, poll, sleep;

	*out_state = SLIM_XMLHTTPREQ_READYSTATE_NONE;
	iself = TXMLHttpReqInfo_Lock(self);
	switch(iself->fReadyState) {
	case SLIM_XMLHTTPREQ_READYSTATE_UNINITIALIZED:
	case SLIM_XMLHTTPREQ_READYSTATE_LOADING:
		err = SLIM_E_OK;
		break;
	case SLIM_XMLHTTPREQ_READYSTATE_LOADED:
		document = TXMLHttpReqInfo_Document(self);
		/* Abort if timeout */
		err = TContent_ErrorCode(document->fContent);
		if (err != SLIM_E_OK) {
			if (iself->fPane->fBrowserWindow->fApp->fPref.fNotifyInclError) {
				TBrowser_PostContentError(iself->fPane->fBrowserWindow->fApp, iself->fPane, err, TContent_StatusCode(document->fContent),
#ifdef SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS
					TContent_URL(document->fContent), TContent_By(document->fContent), slim_true /* not root content */, slim_false /* this content */,slim_nil);
#else /* SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS */
					TContent_URL(document->fContent), TContent_By(document->fContent), slim_true /* not root content */, slim_false /* this content */);
#endif /* SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS */
			}
			iTXMLHttpReqInfo_Abort(iself);
			iself->fReadyState = SLIM_XMLHTTPREQ_READYSTATE_COMPLETED;
			*out_state = iself->fReadyState;
			err = SLIM_E_OK;
			break;
		}
		if ((TContent_StatusCode(document->fContent) < 0) &&
			!TContent_CheckDone(document->fContent) &&
			((TContent_SpecFlag(document->fContent) & (SLIM_CONTENT_CONTENTAVAIL|SLIM_CONTENT_TYPEAVAIL)) !=
			 (SLIM_CONTENT_CONTENTAVAIL|SLIM_CONTENT_TYPEAVAIL))) {
			err = SLIM_E_WOULDBLOCK;
			break;
		}
		if (!TXHRDocument_Start(document)) {
			iTXMLHttpReqInfo_Abort(iself);
			err = SLIM_E_OK;
			break;
		}
		iself->fReadyState = SLIM_XMLHTTPREQ_READYSTATE_INTERACTIVE;
		*out_state = iself->fReadyState;
		err = SLIM_E_WOULDBLOCK;
		break;
	case SLIM_XMLHTTPREQ_READYSTATE_INTERACTIVE:
		sleep = SLIM_INT_MAX;
		document = TXMLHttpReqInfo_Document(self);
		/* Abort if timeout */
		err = TContent_ErrorCode(document->fContent);
		if (err != SLIM_E_OK) {
			if (iself->fPane->fBrowserWindow->fApp->fPref.fNotifyInclError) {
				TBrowser_PostContentError(iself->fPane->fBrowserWindow->fApp, iself->fPane, err, TContent_StatusCode(document->fContent),
#ifdef SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS
					TContent_URL(document->fContent), TContent_By(document->fContent), slim_true /* not root content */, slim_false /* this content */,slim_nil);
#else /* SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS */
					TContent_URL(document->fContent), TContent_By(document->fContent), slim_true /* not root content */, slim_false /* this content */);
#endif /* SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS */
			}
			iTXMLHttpReqInfo_Abort(iself);
			iself->fReadyState = SLIM_XMLHTTPREQ_READYSTATE_COMPLETED;
			*out_state = iself->fReadyState;
			err = SLIM_E_OK;
			break;
		}
		poll = TXHRDocument_Progress(document, &sleep);
		if (poll == SLIM_POLL_ERROR) {
			iTXMLHttpReqInfo_Abort(iself);
			err = SLIM_E_OK;
			break;
		} else if (poll != SLIM_POLL_DONE) {
			err = SLIM_E_WOULDBLOCK;
			break;
		}
		/* If a sax error occured, content may not be done. */
		if (!TContent_CheckDone(document->fContent)) {
			err = SLIM_E_WOULDBLOCK;
			break;
		}
#if 0
#ifdef SLIM_CONFIG_DEBUG
		TPageOutline_DebugDump(TNetDoc_PageOutline(TXHRDocument_NetDoc(document)));
#endif
#endif
		iself->fReadyState = SLIM_XMLHTTPREQ_READYSTATE_COMPLETED;
		*out_state = iself->fReadyState;
		/* through */
	case SLIM_XMLHTTPREQ_READYSTATE_COMPLETED:
		err = SLIM_E_OK;
		break;
	default:
		SLIM_ASSERT(slim_false);
		err = SLIM_E_OK;
		break;
	}
	TXMLHttpReqInfo_Unlock(self);
	return err;
}

/* wrapper */

static slim_int
TXMLHttpReqInfo_MakeResponseDOMString(TXMLHttpReqInfo self, TDOMString *out_result)
{
	iTXMLHttpReqInfo *iself;
	TContent content;
	slim_int ready_state, len;
	TI18NConverter i18n_conv;
	TContentDeterminer determiner;
	TContentDeterminerClass *dtmnclass;
	TString ts;
	slim_char *str;

	iself = TXMLHttpReqInfo_Locate(self);
	ready_state = iself->fReadyState;
	TXMLHttpReqInfo_Unlocate(self);
	content = TXMLHttpReqInfo_Content(self);
	if (ready_state != SLIM_XMLHTTPREQ_READYSTATE_COMPLETED ||
		!content || !TContent_Content(content)) {
		*out_result = DOMString_NewSS(slim_nil, 0);
	} else {

		dtmnclass = iself->fContentClass->fDeterminerClass;
		TI18NConverter_Initialize(dtmnclass->fI18NConverterClass, &i18n_conv);
		TContentDeterminer_Start(&determiner, dtmnclass, content, slim_nil);
		TContentDeterminer_SkipMIMETypeProcess(&determiner);
		TContentDeterminer_SetMaxGuessLen(&determiner, SLIM_CONTDTMN_STATE_CHSET_DETECTING, SLIM_INT_MAX);
		TContentDeterminer_SetMaxGuessLen(&determiner, SLIM_CONTDTMN_STATE_CHSET_GUESSING, SLIM_INT_MAX);
		TContentDeterminer_SetMaxGuessLen(&determiner, SLIM_CONTDTMN_STATE_CHSET_UCS_GUESS, SLIM_INT_MAX);
		ts = TContent_TextContent(content, &i18n_conv, &determiner, &len);
		TContentDeterminer_Tidy(&determiner);
		if (!ts)
			return SLIM_E_NOMEM;
		str = TString_Lock(ts);
		*out_result = DOMString_NewSS(str, len);
		TString_Unlock(ts);
		TString_Delete(ts);
	}
	if (!*out_result)
		return SLIM_E_NOMEM;
	return SLIM_E_OK;
}

static slim_int
iTXMLHttpReqInfo_MakeXMLDocument(TScriptEngine in_engine, iTXMLHttpReqInfo *iself, TDOMValue *out_value)
{
	slim_pix window_pix, root_pix;
	TDOMBindWindow_Secondary *window;
	TDOMBindClass *bind_class;
	TNetDoc *netdoc;

	if (iself->fReadyState != SLIM_XMLHTTPREQ_READYSTATE_COMPLETED) {
		TDOMValue_SetNull(out_value);
		return SLIM_E_OK;
	}
	window_pix = iself->fWindowPix;
	if (window_pix == slim_pix_nil) {
		TDOMValue_SetNull(out_value);
		return SLIM_E_OK;
	}
	bind_class = iself->fDOMBindClass;
	window = DOMBind_LocateItem(bind_class, window_pix);
	netdoc = TXHRDocument_NetDoc(window->fXHRDocument);
	DOMBind_UnlocateItem(bind_class, window_pix);
	if (!TNetDoc_IsStarted(netdoc)) {
		TDOMValue_SetNull(out_value);
		return SLIM_E_OK;
	}
	root_pix = TPageOutline_Root(TNetDoc_PageOutline(netdoc));
	if (root_pix == slim_pix_nil) {
		TDOMValue_SetNull(out_value);
		return SLIM_E_OK;
	}
	window = DOMBind_LocateItem(bind_class, window_pix);
	window->fBase.fNetDoc = netdoc;
	DOMBind_UnlocateItem(bind_class, window_pix);
	if (TDOMObj_IsNil(DOMBind_CreateNodeObj(bind_class, in_engine, window_pix, root_pix, SLIM_DOM_READONLY, SLIM_DOM1_IF_Document, out_value)))
		return SLIM_E_NOMEM;
	return SLIM_E_OK;
}

static TDOMString
TXMLHttpReqInfo_MakeStatusTextString(TXMLHttpReqInfo self)
{
	TContent content;
	TString all_header = slim_nil;
	slim_int off, len;
	slim_char *str;
	TDOMString result;

	content = TXMLHttpReqInfo_Content(self);
	if (content)
		all_header = TContent_HTTPHeader(content);
	if (!all_header)
		return DOMString_NewSS(slim_nil, 0);

	slim_inet_read_http_status_line(all_header, slim_nil, slim_nil, &off, &len);
	if (off >= 0) {
		str = TString_Lock(all_header);
		result = DOMString_NewSS(str + off, len);
		TString_Unlock(all_header);
	} else {
		result = DOMString_NewSS(SLIM_T("OK"), 2);
	}
	return result;
}

/* XMLHttpRequest DOMObject */

static slim_char *
TDOMXMLHttpReqObj_NameProc(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	return SLIM_T("XMLHttpRequest");
}

static TXMLHttpReqInfo iTDOMObj_PeekXMLHttpReqInfo(TDOMObj self);

/*
onreadystatechange
open
readyState
responseText
send
status
*/

enum {
	SLIM_TKID_DOMXHR_onreadystatechange,
	SLIM_TKID_DOMXHR_open,
	SLIM_TKID_DOMXHR_readyState,
	SLIM_TKID_DOMXHR_responseText,
	SLIM_TKID_DOMXHR_responseXML,
	SLIM_TKID_DOMXHR_send,
	SLIM_TKID_DOMXHR_status,
	SLIM_TKID_DOMXHR_statusText,
	SLIM_TKID_DOMXHR_setRequestHeader,
	SLIM_TKID_DOMXHR_getAllResponseHeaders,
	SLIM_TKID_DOMXHR_getResponseHeader,
	SLIM_TKID_DOMXHR_ENUMS
};

#define SLIM_TKNAM_DOMXHR_onreadystatechange SLIM_T("onreadystatechange")
#define SLIM_TKLEN_DOMXHR_onreadystatechange 18
#define SLIM_TKNAM_DOMXHR_open SLIM_T("open")
#define SLIM_TKLEN_DOMXHR_open 4
#define SLIM_TKNAM_DOMXHR_readyState SLIM_T("readyState")
#define SLIM_TKLEN_DOMXHR_readyState 10 
#define SLIM_TKNAM_DOMXHR_responseText SLIM_T("responseText")
#define SLIM_TKLEN_DOMXHR_responseText 12
#define SLIM_TKNAM_DOMXHR_responseXML SLIM_T("responseXML")
#define SLIM_TKLEN_DOMXHR_responseXML 11
#define SLIM_TKNAM_DOMXHR_send SLIM_T("send")
#define SLIM_TKLEN_DOMXHR_send 4
#define SLIM_TKNAM_DOMXHR_status SLIM_T("status")
#define SLIM_TKLEN_DOMXHR_status 6
#define SLIM_TKNAM_DOMXHR_statusText SLIM_T("statusText")
#define SLIM_TKLEN_DOMXHR_statusText 10
#define SLIM_TKNAM_DOMXHR_setRequestHeader SLIM_T("setRequestHeader")
#define SLIM_TKLEN_DOMXHR_setRequestHeader 16
#define SLIM_TKNAM_DOMXHR_getAllResponseHeaders SLIM_T("getAllResponseHeaders")
#define SLIM_TKLEN_DOMXHR_getAllResponseHeaders 21
#define SLIM_TKNAM_DOMXHR_getResponseHeader SLIM_T("getResponseHeader")
#define SLIM_TKLEN_DOMXHR_getResponseHeader 17
#define SLIM_TKNAM_DOMXHR_abort SLIM_T("abort")
#define SLIM_TKLEN_DOMXHR_abort 5

#if 0
#define SLIM_TKNAM_DOMXHR_ SLIM_T("")
#define SLIM_TKLEN_DOMXHR_
#endif

#ifndef SLIM_CONFIG_LOOM /* [loom] be obsolete */
static slim_int
TDOMXHRInfo_FindAttribute(slim_char *in_str, slim_int in_len)
{
	if (slim_ss_streq_ss(in_str, in_len, SLIM_TKNAM_DOMXHR_readyState, SLIM_TKLEN_DOMXHR_readyState))
		return SLIM_TKID_DOMXHR_readyState;
	if (slim_ss_streq_ss(in_str, in_len, SLIM_TKNAM_DOMXHR_responseText, SLIM_TKLEN_DOMXHR_responseText))
		return SLIM_TKID_DOMXHR_responseText;
	if (slim_ss_streq_ss(in_str, in_len, SLIM_TKNAM_DOMXHR_responseXML, SLIM_TKLEN_DOMXHR_responseXML))
		return SLIM_TKID_DOMXHR_responseXML;
	if (slim_ss_streq_ss(in_str, in_len, SLIM_TKNAM_DOMXHR_status, SLIM_TKLEN_DOMXHR_status))
		return SLIM_TKID_DOMXHR_status;
	if (slim_ss_streq_ss(in_str, in_len, SLIM_TKNAM_DOMXHR_statusText, SLIM_TKLEN_DOMXHR_statusText))
		return SLIM_TKID_DOMXHR_statusText;
	return -1;
}
#endif /* end !SLIM_CONFIG_LOOM */

static slim_int
TDOMXHRInfo_FindAttributeW(sii_wchar *in_str, sii_int in_len)
{
	if (sii_uc_ss_streq_ss(in_str, in_len, LOOM_VCNAM_DOMGLUEID_readyState, LOOM_VCLEN_DOMGLUEID_readyState))
		return SLIM_TKID_DOMXHR_readyState;
	if (sii_uc_ss_streq_ss(in_str, in_len, LOOM_VCNAM_DOMGLUEID_responseText, LOOM_VCLEN_DOMGLUEID_responseText))
		return SLIM_TKID_DOMXHR_responseText;
	if (sii_uc_ss_streq_ss(in_str, in_len, LOOM_VCNAM_DOMGLUEID_responseXML, LOOM_VCLEN_DOMGLUEID_responseXML))
		return SLIM_TKID_DOMXHR_responseXML;
	if (sii_uc_ss_streq_ss(in_str, in_len, LOOM_VCNAM_DOMGLUEID_status, LOOM_VCLEN_DOMGLUEID_status))
		return SLIM_TKID_DOMXHR_status;
	if (sii_uc_ss_streq_ss(in_str, in_len, LOOM_VCNAM_DOMGLUEID_statusText, LOOM_VCLEN_DOMGLUEID_statusText))
		return SLIM_TKID_DOMXHR_statusText;
	return -1;
}

#ifndef SLIM_CONFIG_LOOM /* [loom] be obsolete */
static slim_bool
TDOMXMLHttpReqObj_Get(TScriptEngine self, TDOMObj in_obj, TFixedString in_prop, slim_int in_flag, TDOMValue *out_v)
{
	TXMLHttpReqInfo httpreq;
	iTXMLHttpReqInfo *ihttpreq;
	slim_int err, tkid, ready_state, status;
	TDOMString domstr;

	if (TScriptEngine_DefaultGet(self, in_obj, in_prop, in_flag, out_v))
		return slim_true;
	httpreq = iTDOMObj_PeekXMLHttpReqInfo(in_obj);
	SLIM_ASSERT(httpreq != slim_nil);

	tkid = TDOMXHRInfo_FindAttribute(TFixedString_Lock(in_prop), TFixedString_Length(in_prop));
	TFixedString_Unlock(in_prop);
	switch(tkid) {
	case SLIM_TKID_DOMXHR_readyState:
		ready_state = TXMLHttpReqInfo_ReadyState(httpreq);
		return TDOMValue_SetInt(self, out_v, ready_state);
		break;
	case SLIM_TKID_DOMXHR_responseText:
		err = TXMLHttpReqInfo_MakeResponseDOMString(httpreq, &domstr);
		if (err == SLIM_E_NOMEM) {
			TScriptEngine_SetMemoryError(self);
			return slim_false;
		}
		if (!TDOMValue_SetNewDOMString(self, out_v, domstr)) {
			SLIM_ASSERT(0); /* ugh!; */
			return slim_false;
		}
		return slim_true;
	case SLIM_TKID_DOMXHR_responseXML:
		ihttpreq = TXMLHttpReqInfo_Lock(httpreq);
		err = iTXMLHttpReqInfo_MakeXMLDocument(self, ihttpreq, out_v);
		TXMLHttpReqInfo_Unlock(httpreq);
		if (err != SLIM_E_OK)
			return slim_false;
		return slim_true;
	case SLIM_TKID_DOMXHR_status:
		status = TXMLHttpReqInfo_Status(httpreq);
		return TDOMValue_SetInt(self, out_v, status);
	case SLIM_TKID_DOMXHR_statusText:
		domstr = TXMLHttpReqInfo_MakeStatusTextString(httpreq);
		if (!domstr) {
			TScriptEngine_SetMemoryError(self);
			return slim_false;
		}
		if (!TDOMValue_SetNewDOMString(self, out_v, domstr)) {
			SLIM_ASSERT(0); /* ugh!; */
			return slim_false;
		}
		return slim_true;
	}
	return slim_false;
}

static slim_bool
TDOMXMLHttpReqObj_HasProperty(TScriptEngine self, TDOMObj in_obj, TFixedString in_prop, slim_int in_attr)
{
	slim_int tkid;

	if (TScriptEngine_DefaultHasProperty(self, in_obj, in_prop, in_attr))
		return slim_true;
	if (in_attr & JS_HASPROP_IGNOREHOST) {
		return slim_false;
	}

	tkid = TDOMXHRInfo_FindAttribute(TFixedString_Lock(in_prop), TFixedString_Length(in_prop));
	TFixedString_Unlock(in_prop);
	if (tkid >= 0)
		return slim_true;
	return slim_false;
}
#endif /* end !SLIM_CONFIG_LOOM */

static void
TDOMXMLHttpReqObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TXMLHttpReqInfo req;
	req = iTDOMObj_PeekXMLHttpReqInfo(in_obj);
	TXMLHttpReqInfo_Delete(req);
}

static void
TDOMXMLHttpReqObj_ObjGCMark(TJSClass *in_class, TDOMObj in_obj, jsFGlobalState *in_gs)
{
	TXMLHttpReqInfo httpreq;
	iTXMLHttpReqInfo *ihttpreq;
	TDOMBindClass *bind_class;
	slim_pix window_pix, root_pix;
	TDOMBindWindow *window;
	TDOMBind *bind;
	TNetDoc *netdoc = slim_nil;
	TDOMObj obj;

	httpreq = iTDOMObj_PeekXMLHttpReqInfo(in_obj);

	/* mark document object */
	ihttpreq = TXMLHttpReqInfo_Locate(httpreq);
	bind_class = ihttpreq->fDOMBindClass;
	window_pix = ihttpreq->fWindowPix;
	TXMLHttpReqInfo_Unlocate(httpreq);
	if (window_pix) {
		window = DOMBind_LocateItem(bind_class, window_pix);
		if (!TDOMBindWindow_IsInvalid(window)) {
			bind = window->fBind;
			netdoc = window->fNetDoc;
			if (bind && netdoc && TNetDoc_IsStarted(netdoc)) {
				root_pix = TPageOutline_Root(TNetDoc_PageOutline(netdoc));
				if (root_pix != slim_pix_nil) {
					obj = TDOMBind_FindNodeObj(bind, window_pix, root_pix, slim_true);
					if (obj) {
						TDOMObj_SetGCGray(in_class, obj, in_gs);
					}
				}
			}
		}
		DOMBind_UnlocateItem(bind_class, window_pix);
	}
}

static void
DOMBind_XMLHttpReqClass_Init(TDOMObjClass *in_class, TScriptEngineClass *in_engine_class)
{
	slim_memset(in_class, 0, sizeof(TDOMObjClass));
	in_class->fID = SLIM_OBJCLASS_DOM_XMLHTTPREQ;
	in_class->fNameProc = TDOMXMLHttpReqObj_NameProc;
	in_class->fGCMark = TDOMXMLHttpReqObj_ObjGCMark;
	in_class->fFinalize = TDOMXMLHttpReqObj_Finalize;
	in_class->fJSClass = in_engine_class;
#ifndef SLIM_CONFIG_LOOM /* [loom] be obsolete */
	in_class->fTypeofProc = TScriptEngine_DefaultTypeofProc;
	in_class->fGet = TDOMXMLHttpReqObj_Get;
	in_class->fPut = TScriptEngine_DefaultPut;
	in_class->fCanPut = TScriptEngine_DefaultCanPut;
	in_class->fHasProperty = TDOMXMLHttpReqObj_HasProperty;
	in_class->fDelete = TScriptEngine_DefaultDelete;
	in_class->fDefaultValue = TScriptEngine_DefaultDefaultValue;

	in_class->fEnumerate = TScriptEngine_DefaultEnumerate;

	in_class->fDefineGetterSetter = TScriptEngine_DefaultDefineGetterSetter;
#endif /* end !SLIM_CONFIG_LOOM */
}

#if 0
static void
DOMUtil_Method_NewXMLHttpRequest(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMBindClass *bind_class;
	TScriptEngineClass *engine_class;
	TXMLHttpReqInfo http_req;
	TJSValue value;
	TDOMValue dom_value;
	TDOMObj obj, prototype;
	TDOMBind *bind;
	TNetDoc *netdoc;

	/* Ugh!: Which netdoc should be used? */
	bind = TScriptEngine_GetBind(in_engine);
	netdoc = TBrowserPane_NetDoc(bind->fSelfPane);
	bind_class = bind->fClass;
	http_req = XMLHttpReqInfo_New(bind_class->fBrowser, bind->fSelfPane, bind, TNetDoc_BaseURL(netdoc));
	if (!http_req) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	obj = JSObject_New(in_engine, SLIM_JSGC_GEN_TEMPORARY);
	if (!obj) {
		TXMLHttpReqInfo_Delete(http_req);
		return;
	}
	engine_class = TScriptEngine_Class(in_engine);
	TDOMObj_SetClass(engine_class, obj, &bind_class->fDOMXMLHttpReqClass);
	TJSValue_SetUserData(&value, (slim_opaque)http_req);
	TDOMObj_SetJSValue(engine_class, obj, &value);

	/* obj.[[prototype]] = XMLHttpRequest.prototype; */
	TJSObject_InvokeGet(in_engine, in_func, engine_class->fFS_prototype, JS_OBJECTGET_FLAG_NONE, &dom_value);
	if (TDOMValue_IsObj(&dom_value)) {
		prototype = TDOMValue_GetObj(&dom_value);
		TDOMObj_SetPrototype(engine_class, obj, prototype);
	}
	TDOMValue_DeleteNewDOMString(&dom_value);
	TScriptEngine_SetReturn_obj(in_engine, obj);
	TDOMObj_GCUnlock(engine_class, obj);
}
#endif

SII_ROM jsbFNativeFunctionProc nivFXMLHttpReq__construct__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_CCodeProcCommon_Call,
};

/* [loom] XHR object */

#define jsFCellXMLHttpRequestObject__ValueVTable JSObject__ValueVTable

#define jsFCellXMLHttpRequestObject__Tidy JSObject__Tidy

#define jsFCellXMLHttpRequestObject__CountChildCells JSObject__CountChildCells

#define jsFCellXMLHttpRequestObject__GetNthField JSObject__GetNthField

static jsFValue
jsFOwnPropertyRef__XHRAttrGet(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
	TScriptEngine engine;
	TXMLHttpReqInfo httpreq;
	iTXMLHttpReqInfo *ihttpreq;
	slim_int err, tkid, ready_state, status;
	TDOMString domstr;
	jsbFObject *obj;
	jsFValue value;

	engine = sii_reint_cast(TScriptEngine, jsbFThread_PeekUserData(in_js));
	obj = self->fPropertyOwner;

	httpreq = iTDOMObj_PeekXMLHttpReqInfo(sii_down_cast(TDOMObj, obj));
	SLIM_ASSERT(httpreq != slim_nil);
	tkid = jsFValue_GetNumberInteger(self->uHolder.Value);
	switch(tkid) {
	case SLIM_TKID_DOMXHR_readyState:
		ready_state = TXMLHttpReqInfo_ReadyState(httpreq);
		if (!TDOMValue_SetInt(engine, &value, ready_state))
			return jsFValue_ValueOfError();
		return value;
	case SLIM_TKID_DOMXHR_responseText:
		err = TXMLHttpReqInfo_MakeResponseDOMString(httpreq, &domstr);
		if (err == SLIM_E_NOMEM) {
			TScriptEngine_SetMemoryError(engine);
			return jsFValue_ValueOfError();
		}
		if (!TDOMValue_SetNewDOMString(engine, &value, domstr)) {
			SLIM_ASSERT(0); /* ugh!; */
			return jsFValue_ValueOfError();
		}
		return value;
	case SLIM_TKID_DOMXHR_responseXML:
		ihttpreq = TXMLHttpReqInfo_Lock(httpreq);
		err = iTXMLHttpReqInfo_MakeXMLDocument(engine, ihttpreq, &value);
		TXMLHttpReqInfo_Unlock(httpreq);
		if (err != SLIM_E_OK)
			return jsFValue_ValueOfError();
		return value;
	case SLIM_TKID_DOMXHR_status:
		status = TXMLHttpReqInfo_Status(httpreq);
		if (!TDOMValue_SetInt(engine, &value, status))
			return jsFValue_ValueOfError();
		return value;
	case SLIM_TKID_DOMXHR_statusText:
		domstr = TXMLHttpReqInfo_MakeStatusTextString(httpreq);
		if (!domstr) {
			TScriptEngine_SetMemoryError(engine);
			return jsFValue_ValueOfError();
		}
		if (!TDOMValue_SetNewDOMString(engine, &value, domstr)) {
			SLIM_ASSERT(0); /* ugh!; */
			return jsFValue_ValueOfError();
		}
		return value;
	}
	return jsFValue_ValueOfError();
}

static sii_bool
jsFOwnPropertyRef__XHRAttrPut(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target, jsFValue in_value, sii_int in_flag)
{
    return sii_true;
}

SII_PRIVATE SII_ROM jsFOwnPropertyRef_vtbl jsFCellObject_gPropRefVTable_FoundXHRAttr = {
    jsFOwnPropertyRef__XHRAttrGet,
    jsFOwnPropertyRef__XHRAttrPut,
    jsFOwnPropertyRef__DeleteNone,
};

static jsFPropertyRef_EError
jsFCellXMLHttpRequestObject__GetOwnRefX(jsFCellObject *self, jsFState *in_js, jsFCellString *in_propname, jsFOwnPropertyRef *out_ownpropref)
{
	slim_int tkid;

	SII_ASSERT(jsFCellString_IsFixedString(in_propname));
	out_ownpropref->uKey.String = in_propname;
	tkid = TDOMXHRInfo_FindAttributeW(jsFCellString_GetBuffer(in_propname), jsFCellString_Length(in_propname)); /* charcode */
	if (tkid >= 0) {
		out_ownpropref->fPropertyOwner = self;
		out_ownpropref->v = &jsFCellObject_gPropRefVTable_FoundXHRAttr;
		out_ownpropref->uHolder.Value = jsFValue_ValueOfNumberInteger(tkid); /* Ugh!: [loom] */
		out_ownpropref->fPropertyFlag = jsFProperty_FLAG_DONTDELETE; /* Ugh!: [loom] probably true. */
		out_ownpropref->fPropertyIndex = jsFPropertyTable_INVALID_INDEX;
		return jsFPropertyRef_E_FOUND;
	}

	return jsFPropertyRef_E_NOTFOUND;
}

static jsFPropertyRef_EError
jsFCellXMLHttpRequestObject__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
	jsFCellString *propname;

	SII_ASSERT(jsFValue_IsString(in_propname));
	propname = jsFValue_GetString(in_propname);
	if (!jsFCellString_IsFixedString(propname)) {
		propname = jsFState_NewCellFixedStringFCS(in_js, propname);
		if (!propname) {
			return jsFPropertyRef_E_FATAL;
		}
	}
	if (jsFCellXMLHttpRequestObject__GetOwnRefX(self, in_js, propname, out_ownpropref) == jsFPropertyRef_E_FOUND) {
		return jsFPropertyRef_E_FOUND;
	}
	return jsFCellObject__GetOwnRef(self, in_js, in_propname, out_ownpropref);
}

static jsFPropertyRef_EError
jsFCellXMLHttpRequestObject__GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
	jsFCellString *propname;

	SII_ASSERT(jsFValue_IsString(in_propname));
	propname = jsFValue_GetString(in_propname); SII_ASSERT(jsFCellString_IsFixedString(propname));
	if (jsFCellXMLHttpRequestObject__GetOwnRefX(self, in_js, propname, out_ownpropref) == jsFPropertyRef_E_FOUND) {
		return jsFPropertyRef_E_FOUND;
	}
	return jsFCellObject__GetOwnRef(self, in_js, in_propname, out_ownpropref);
}

#define jsFCellXMLHttpRequestObject__DefaultValue jsFCellObject__DefaultValue

#define jsFCellXMLHttpRequestObject__Construct jsFCellObject__Construct

#define jsFCellXMLHttpRequestObject__Call jsFCellObject__Call

#define jsFCellXMLHttpRequestObject__ExecProgress jsFCellObject__ExecProgress

#define jsFCellXMLHttpRequestObject__EnumeratePropertyName jsFCellObject__EnumeratePropertyName

#define jsFCellXMLHttpRequestObject__HasInstance jsFCellObject__HasInstance

#define jsFCellXMLHttpRequestObject__GetEqValue jsFCellObject__GetEqValue

static jsFCellObject *
jsFCellXMLHttpRequestObject__InitialPrototype(jsFCellObject *self, jsFState *in_js)
{
    SII_ASSERT(jsFState_HostStock(in_js)->fObjectProto);
    return jsFState_HostStock(in_js)->fObjectProto;
}

SII_ROM jsFObjectClass jsFCellXMLHttpRequestObject_gClass = {
    &JSObject_gClass,
    LOOM_VCNAM_DOMGLUEID_XMLHttpRequest,
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellXMLHttpRequestObject_gVTable = {
    { jsFCellXMLHttpRequestObject__ValueVTable, jsFCellXMLHttpRequestObject__Tidy, jsFCellXMLHttpRequestObject__CountChildCells, jsFCellXMLHttpRequestObject__GetNthField, sii_nil, },
    jsFCellXMLHttpRequestObject__GetOwnRef,
    jsFCellXMLHttpRequestObject__GetOwnRefK,
    jsFCellXMLHttpRequestObject__DefaultValue,
    jsFCellXMLHttpRequestObject__Construct,
    jsFCellXMLHttpRequestObject__Call,
    jsFCellXMLHttpRequestObject__ExecProgress,
    jsFCellXMLHttpRequestObject__InitialPrototype,
    jsFCellXMLHttpRequestObject__EnumeratePropertyName,
    jsFCellXMLHttpRequestObject__HasInstance,
    jsFCellXMLHttpRequestObject__GetEqValue,
    &jsFCellXMLHttpRequestObject_gClass,
};

#define jsFCellObject_BelongsToXMLHttpRequestClass_(self) jsFCellObject_BelongsToClass(self, &jsFCellXMLHttpRequestObject_gClass)
#define jsFCellObject_BelongsToXMLHttpRequestClass(self) jsFCellObject_BelongsToXMLHttpRequestClass_(self)

static TXMLHttpReqInfo
iTDOMObj_PeekXMLHttpReqInfo(TDOMObj self)
{
	TJSValue *value;
	TXMLHttpReqInfo http_req;

	if (!jsFCellObject_BelongsToXMLHttpRequestClass(iTJSObject_CellObject(self)))
		return slim_nil;
	value = iTDOMObj_JSValue(self);
	http_req = (TXMLHttpReqInfo)TJSValue_UserData(value);
	return http_req;
}

static sii_bool
DOMUtil_jlXMLHttpRequestObjectInitialize(TDOMObj self, jsFState *in_js, TScriptEngineClass *in_engine_class, TDOMBindClass *in_bind_class, TXMLHttpReqInfo in_http_req)
{
	TJSValue value;

    if (!jsFCellObject_Initialize(&self->u.CellObject, in_js))
        return sii_false;
	TDOMObj_SetClass(in_engine_class, self, &in_bind_class->fDOMXMLHttpReqClass);
	TJSValue_SetUserData(&value, (slim_opaque)in_http_req);
	TDOMObj_SetJSValue(in_engine_class, self, &value);
	return sii_true;
}

static void
DOMUtil_Method_NewXMLHttpRequest(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMBindClass *bind_class;
	TScriptEngineClass *engine_class;
	TXMLHttpReqInfo http_req;
	TDOMObj o, prototype;
	TDOMBind *bind;
	TNetDoc *netdoc;
	TDOMValue value;

	/* Ugh!: Which netdoc should be used? */
	bind = TScriptEngine_GetBind(in_engine);
	netdoc = TBrowserPane_NetDoc(bind->fSelfPane);
	bind_class = bind->fClass;
	engine_class = TScriptEngine_Class(in_engine);
	http_req = XMLHttpReqInfo_New(bind_class->fBrowser, bind->fSelfPane, bind, TNetDoc_BaseURL(netdoc));
	if (!http_req) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

	o = JSObject_New(in_engine, SLIM_JSGC_GEN_TEMPORARY);
	if (!o) {
		TXMLHttpReqInfo_Delete(http_req);
		TDOMObj_GCUnlock(engine_class, o);
		return;
	}
    jsFCell_SetVTable(&o->u.CellObject.b, &jsFCellXMLHttpRequestObject_gVTable.b);
    if (!DOMUtil_jlXMLHttpRequestObjectInitialize(o, sii_reint_cast(jsbFThread *, in_engine->fThread), engine_class, bind_class, http_req)) {
		TDOMObj_GCUnlock(engine_class, o);
        return;
	}

	/* obj.[[prototype]] = XMLHttpRequest.prototype; */
	TJSObject_InvokeGetSSW(in_engine, in_func, SII_VCNAM_JSID_prototype, SII_VCLEN_JSID_prototype, JS_OBJECTGET_FLAG_NONE, &value);
	if (TDOMValue_IsObj(&value)) {
		prototype = TDOMValue_GetObj(&value);
		TDOMObj_SetPrototype(engine_class, o, prototype);
	}
#if 0
	TJSValue_DeleteNTS(&value); /* Ugh!: [loom] */
#endif
	TScriptEngine_SetReturn_obj(in_engine, o);
	TDOMObj_GCUnlock(engine_class, o);
}

/* XMLHttpRequest.prototype */

static slim_int
TScriptEngine_NotifyReadyStateChange(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_httpreq_obj, TDOMArgs* in_argv)
{
	TDOMValue value;
	TDOMObj listener;
	jsbFThread *thread;

	TJSObject_InvokeGetSSW(in_engine, in_httpreq_obj, LOOM_VCNAM_DOMGLUEID_onreadystatechange, LOOM_VCLEN_DOMGLUEID_onreadystatechange, 0, &value);
	listener = TDOMValue_FObj(&value);
	if (!TDOMObj_IsNil(listener)) {
#ifdef SLIM_CONFIG_LOOM /* todo */
		thread = sii_reint_cast(jsbFThread *, in_engine->fThread);
		jsFState_PushObject(thread, &listener->u.CellObject); /* func */
		jsFState_PushValue(thread, jsFValue_ValueOfObject(&in_obj->u.CellObject)); /* this */
		if (!jsFState_DoCall(thread, 0)) {
			TScriptEngine_SetMemoryError(in_engine);
			return SLIM_E_GENERIC;
		}
		return SLIM_E_GENERIC;
#else
		SLIM_ASSERT(TDOMArgs_Length(in_argv) == 2);
		in_argv->fArgc = 0;
		in_argv->fRet = 1;
		in_argv->fRefSize = 1;
		TJSThread_EndVisitCode(in_engine);
		TJSFunctionObject_InvokeCall(in_engine, in_obj, listener, in_argv);
		TJSThread_BeginVisitCode(in_engine);
		return SLIM_E_GENERIC; /* break function */
#endif
	}
	TDOMValue_DeleteNewDOMString(&value);
	/* onreadystatechange is not a function object. */
	return SLIM_E_OK;
}

void TScriptEngine_ThrowSecurityException(TScriptEngine self);
/* open(method, url[, async, user, password]); */
static void
XMLHttpReqPrototype_open(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TXMLHttpReqInfo http_req;
	TDOMString method_arg, url_arg;
	TDOMString username, password;
	slim_bool async_arg, do_auth;
	slim_int method, err, framestate, argc;
	TDOMBind *bind;

	do_auth = slim_false;
	bind = TScriptEngine_GetBind(in_engine);

	framestate = TScriptEngine_FrameUserState(in_engine);
	switch(framestate) {
	case SLIM_DOM_FRAME_USERSTATE_INIT:
		http_req = iTDOMObj_PeekXMLHttpReqInfo(in_obj);
		if (!http_req) {
			TScriptEngine_SetTypeError(in_engine);
			return;
		}
		method_arg = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!method_arg)
			return;
		url_arg = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!url_arg) {
			TDOMString_Delete(method_arg);
			return;
		}
		argc = TDOMArgs_Length(in_argv);
		if (argc >= 3)
			async_arg = TDOMArgs_ToBoolean(in_engine, in_argv, 2);
		else
			async_arg = slim_true; /* default value is true */
		if (argc >= 4) {
			username = TDOMArgs_ToString(in_engine, in_argv, 3); /* Loom: this argument should be converted to primitive in the previous progressive phase */
			if (username == slim_nil) {
				TDOMString_Delete(method_arg);
				TDOMString_Delete(url_arg);
				return;
			}
			do_auth = slim_true;
		} else {
			username = bind->fEmptyDOMString;
		}
		if (argc >= 5) {
			password = TDOMArgs_ToString(in_engine, in_argv, 4); /* Loom: this argument should be converted to primitive in the previous progressive phase */
			if (password == slim_nil) {
				TDOMString_Delete(method_arg);
				TDOMString_Delete(url_arg);
				return;
			}
		} else {
			password = bind->fEmptyDOMString;
		}
		method = TDOMString_IEqualCS(method_arg, SLIM_T("post")) ? SLIM_CONTENT_METHOD_POST : SLIM_CONTENT_METHOD_GET;
		TDOMString_Delete(method_arg);
		err = TXMLHttpReqInfo_Open(http_req, in_engine, method, TDOMString_Lock(url_arg), TDOMString_Length(url_arg), async_arg,
			do_auth, TDOMString_Lock(username), TDOMString_Length(username), TDOMString_Lock(password), TDOMString_Length(password));
		TDOMString_Unlock(password);
		if (password != bind->fEmptyDOMString) {
			TDOMString_Delete(password);
		}
		TDOMString_Unlock(username);
		if (username != bind->fEmptyDOMString) {
			TDOMString_Delete(username);
		}
		TDOMString_Unlock(url_arg);
		TDOMString_Delete(url_arg);
		if (err == SLIM_E_NOMEM) {
			TScriptEngine_SetMemoryError(in_engine);
			return;
		} else if (err != SLIM_E_OK) {
			/* Ugh!: throw error? */
			break;
		}
		if (!TScriptEngine_CheckXHRPolicy(in_engine, TXMLHttpReqInfo_URL(http_req))) {
			TXMLHttpReqInfo_Abort(http_req);
			TScriptEngine_ThrowSecurityException(in_engine);
			return;
		}
		TScriptEngine_SetFrameUserState(in_engine, (SLIM_DOM_FRAME_USERSTATE_INIT + 1));
#if 0 /* disable NF3 JS origin code */
		if (!TJSRegArray_SetLength(in_argv, 2)) {
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
#endif
		err = TScriptEngine_NotifyReadyStateChange(in_engine, in_obj, in_obj, in_argv);
		if (err != SLIM_E_OK)
			return;
		break;
	}
	TScriptEngine_SetReturn_void(in_engine);
}

/* asynchronous process */

struct TXHRProgressEntry_ {
	TDOMBindProgressEntry fBase;
	TDOMObj fXHRObj;
	slim_pix fPageThread;
};
typedef struct TXHRProgressEntry_ TXHRProgressEntry;

static void
DOMBind_NotifyReadyStateChangeDone(TPageDepotScriptEngine *in_page_depot_script_engine, slim_opaque in_thread, slim_opaque in_userdata, slim_pix in_page_thread_pix, slim_int in_err)
{
	TDOMBindClass *bind_class = &in_page_depot_script_engine->fClass->fDOMBindClass;
	TXHRProgressEntry *entry;
	slim_pix entry_pix = (slim_pix)in_userdata;

	entry = DOMBind_LocateItem(bind_class, entry_pix);
	SLIM_ASSERT(entry->fPageThread == in_page_thread_pix);
	entry->fPageThread = slim_pix_nil;
	DOMBind_UnlocateItem(bind_class, entry_pix);
}

static slim_int
TDOMBind_NotifyReadyStateChange(TDOMBind *self, slim_pix in_entry_pix, TDOMObj in_httpreq_obj, slim_pix *out_page_thread_pix)
{
	TScriptEngine script_engine;
	TDOMValue value;
	TDOMObj listener;
	slim_int err;
	jsbFThread *thread;

	script_engine = JSThread_New(self->fScriptEngineContext);
	if (!script_engine)
		return SLIM_E_NOMEM;

	TJSObject_InvokeGetSSW(script_engine, in_httpreq_obj, LOOM_VCNAM_DOMGLUEID_onreadystatechange, LOOM_VCLEN_DOMGLUEID_onreadystatechange, 0, &value);
	listener = TDOMValue_FObj(&value);
	if (TDOMObj_IsNil(listener)) {
		/* onreadystatechange is not a function object. */
		TDOMValue_DeleteNewDOMString(&value);
		TJSThread_Delete(script_engine);
		return SLIM_E_OK;
	}
	if (!TJSThread_Begin(script_engine)) {
		TJSThread_Delete(script_engine);
		return SLIM_E_NOMEM;
	}
#ifdef SLIM_CONFIG_LOOM
	thread = sii_reint_cast(jsbFThread *, script_engine->fThread);
	jsFState_PushObject(thread, &listener->u.CellObject); /* func */
	jsFState_PushValue(thread, jsFValue_ValueOfObject(&in_httpreq_obj->u.CellObject)); /* this */
	if (!jsFState_DoCall(thread, 0)) {
		return SLIM_E_NOMEM;
	}
#else
	if (!TJSThread_InvokeCall(script_engine, in_httpreq_obj, listener)) {
		TScriptEngine_Delete(script_engine);
		return SLIM_E_NOMEM;
	}
#endif
	err = TPageDepot_NewPageThread_Timer(TBrowserPane_PageDepot(self->fSelfPane), self->fPageDepotScriptEngine,
		(slim_opaque)script_engine, (slim_opaque)in_entry_pix, DOMBind_NotifyReadyStateChangeDone, slim_nil, out_page_thread_pix);
	if (err != SLIM_E_OK) {
		TScriptEngine_Delete(script_engine);
		return SLIM_E_NOMEM;
	}
	return SLIM_E_GENERIC; /* fire onreadystatechange */
}

static slim_int
TDOMBind_XHRProgressEntryProgress(TDOMBind *self, slim_pix in_entry_pix, TDOMBindProgressEntry *in_entry, slim_int in_limit_time, slim_int *out_sleep)
{
	TXHRProgressEntry *entry = (TXHRProgressEntry*)in_entry;
	TXMLHttpReqInfo httpreq;
	slim_int err, err2, state, sleep;
	slim_pix page_thread_pix;
	TPageDepot *depot = TBrowserPane_PageDepot(self->fSelfPane);

	*out_sleep = sleep = SLIM_INT_MAX;
	httpreq = iTDOMObj_PeekXMLHttpReqInfo(entry->fXHRObj);
	if (!httpreq) {
		return SLIM_E_OK;
	}
	do {
		if (entry->fPageThread) {
			err = TPageDepot_PageTimerThreadProgress(depot, entry->fPageThread, &sleep);
			if (*out_sleep > sleep)
				*out_sleep = sleep;
			if (err != SLIM_E_OK) {
				SLIM_ASSERT(err == SLIM_E_WOULDBLOCK || err == SLIM_E_IOSLEEP);
				return err;
			}
			SLIM_ASSERT(entry->fPageThread == slim_pix_nil);
		}
		err = TXMLHttpReqInfo_Progress(httpreq, &state);
		if (state != SLIM_XMLHTTPREQ_READYSTATE_NONE) {
			SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_WOULDBLOCK);
			err2 = TDOMBind_NotifyReadyStateChange(self, in_entry_pix, entry->fXHRObj, &page_thread_pix);
			if (err2 == SLIM_E_NOMEM)
				return SLIM_E_NOMEM;
			else if (err2 == SLIM_E_GENERIC) {
				entry->fPageThread = page_thread_pix;
			} else {
				SLIM_ASSERT(err2 == SLIM_E_OK);
			}
			/* retry */
		} else {
			if (err == SLIM_E_OK) {
				return SLIM_E_OK;
			} else {
				*out_sleep = 0;
				return SLIM_E_IOSLEEP;
			}
		}
	}while((slimGetTickCount() - in_limit_time < 0) && !slimIsYielding());
	*out_sleep = 0;
	return SLIM_E_WOULDBLOCK;
}

static void
TDOMBind_XHRProgressEntryFinalize(TDOMBind *self, slim_pix in_pix, TDOMBindProgressEntry *in_entry, slim_int in_err)
{
	TXHRProgressEntry *entry = (TXHRProgressEntry*)in_entry;
	if (entry->fPageThread) {
		TPageDepot_AbortPageThreadPix(TBrowserPane_PageDepot(self->fSelfPane), entry->fPageThread);
	}
	TDOMObj_GCUnlock(self->fScriptEngineClass, entry->fXHRObj);
}

static slim_pix
TDOMBind_NewXHRProgresssEntry(TDOMBind *self, TDOMObj in_xmlhttpreq)
{
	slim_pix pix;
	TXHRProgressEntry *entry;

	if (!TDOMObj_GCLock(self->fScriptEngineClass, in_xmlhttpreq))
		return slim_pix_nil;
	pix = TDOMBind_NewProgressEntry(self, TDOMBind_XHRProgressEntryProgress, TDOMBind_XHRProgressEntryFinalize, sizeof(TXHRProgressEntry));
	if (!pix) {
		TDOMObj_GCUnlock(self->fScriptEngineClass, in_xmlhttpreq);
		return slim_pix_nil;
	}
	entry = DOMBind_LocateItem(self->fClass, pix);
	entry->fXHRObj = in_xmlhttpreq;
	entry->fPageThread = slim_pix_nil;
	DOMBind_UnlocateItem(self->fClass, pix);
	return pix;
}

static slim_int
TDOMBind_StartXHRProgress(TDOMBind *self, TScriptEngine in_engine, TDOMObj in_xmlhttpreq)
{
	slim_pix pix;
	pix = TDOMBind_NewXHRProgresssEntry(self, in_xmlhttpreq);
	if (!pix) {
		TScriptEngine_SetMemoryError(in_engine);
		return SLIM_E_NOMEM;
	}
	return SLIM_E_OK;
}

static slim_int
TScriptEngine_QueryHttpRequest(TScriptEngine self, TDOMBind *in_bind, TDOMObj in_obj, TXMLHttpReqInfo in_request)
{
	iTXMLHttpReqInfo *ihttpreq;
	TInvokerInfo invoker;
	TContentRequest req;

	ihttpreq = TXMLHttpReqInfo_Locate(in_request);
	if (!(ihttpreq->fXHRFlag & SLIM_XMLHTTPREQ_FLAG_QUERY_HTTP_REQUEST)) {
		/* Ugh!: shallow copy */
		slim_memcpy(&req, &ihttpreq->fContentRequest, sizeof(TContentRequest));
		TScriptEngine_DetermineInvoker(self, in_obj, &invoker);
		if (!TBrowser_PostJSHttpRequest(in_bind->fClass->fBrowser, TScriptEngine_Class(self), in_obj, in_bind->fSelfPane, &req, &invoker)) {
			TScriptEngine_SetMemoryError(self);
			TXMLHttpReqInfo_Unlocate(in_request);
			return SLIM_E_NOMEM;
		}
		ihttpreq->fXHRFlag |= SLIM_XMLHTTPREQ_FLAG_QUERY_HTTP_REQUEST;
	}
	if (ihttpreq->fXHRFlag & SLIM_XMLHTTPREQ_FLAG_PERMIT_HTTP_REQUEST) {
		TXMLHttpReqInfo_Unlocate(in_request);
		return SLIM_E_OK;
	}
	TXMLHttpReqInfo_Unlocate(in_request);
	TScriptEngine_WouldBlock(self);
	return SLIM_E_WOULDBLOCK;
}

void
DOMBind_PermitHttpRequest(TScriptEngineClass *in_class, TDOMObj in_request_object)
{
	TXMLHttpReqInfo httpreq;
	iTXMLHttpReqInfo *ihttpreq;

	httpreq = iTDOMObj_PeekXMLHttpReqInfo(in_request_object);

	ihttpreq = TXMLHttpReqInfo_Locate(httpreq);
	ihttpreq->fXHRFlag |= SLIM_XMLHTTPREQ_FLAG_PERMIT_HTTP_REQUEST;
	TXMLHttpReqInfo_Unlocate(httpreq);
}

void
DOMBind_AbortHttpRequest(TScriptEngineClass *in_class, TDOMObj in_request_object)
{
	TXMLHttpReqInfo httpreq;

	httpreq = iTDOMObj_PeekXMLHttpReqInfo(in_request_object);
	SLIM_ASSERT(httpreq != slim_nil);
	TXMLHttpReqInfo_Abort(httpreq);
}

#define SLIM_DOM_FRAME_USERSTATE_SEND_STARTPROGRESS 1
#define SLIM_DOM_FRAME_USERSTATE_SEND_CHECKDONE 2

static slim_bool
TDOMUtil_IsDocumentType(TScriptEngineClass *in_engine_class, TDOMValue in_value)
{
	TDOMObj dom_obj;
	slim_int iftype;
	slim_bool ok, is_obj, is_dom_obj;
	TDOMBindClass *bind_class;

	bind_class = TScriptEngineClass_GetBindClass(in_engine_class);

	ok = is_obj = is_dom_obj = slim_false;
	is_obj = TDOMValue_IsObj(&in_value);
	if (is_obj) {
		dom_obj = TDOMValue_GetObj(&in_value);
		is_dom_obj = TDOMObj_IsDOMObj(in_engine_class, dom_obj);
		if (is_dom_obj) {
			iftype = TDOMObj_GetInterface(in_engine_class, dom_obj);
			ok = DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Document, iftype);
		}
	}
	return ok;
}

static slim_bool
TDOMArgs_IsDocumentType(TScriptEngineClass *in_engine_class, TDOMArgs *self)
{
	TDOMValue value;

	TDOMArgs_GetItem(self, 0, &value);
	return TDOMUtil_IsDocumentType(in_engine_class, value);
}

/* send(body); */
static void
XMLHttpReqPrototype_send(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TXMLHttpReqInfo http_req;
	slim_int err, userstate, state, body_len;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMBind *bind = TScriptEngine_GetBind(in_engine);
	TDOMString body;
	slim_char *body_s;
	slim_bool is_document = slim_false;

	http_req = iTDOMObj_PeekXMLHttpReqInfo(in_obj);
	if (!http_req) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
retry:
	userstate = TScriptEngine_FrameUserState(in_engine);
	switch (userstate) {
	case SLIM_DOM_FRAME_USERSTATE_INIT:
		if (TXMLHttpReqInfo_ReadyState(http_req) != SLIM_XMLHTTPREQ_READYSTATE_LOADING) {
			TScriptEngine_SetTypeError(in_engine);
			return;
		}
		body = slim_nil;
		if (TXMLHttpReqInfo_Method(http_req) == SLIM_CONTENT_METHOD_POST) {
			is_document = TDOMArgs_IsDocumentType(engine_class, in_argv);
			if (is_document) {
				err = DOMUtil_SerializeToString(in_engine, in_argv, &body); /* TODO; [loom] */
				if (err == SLIM_E_WOULDBLOCK) {
					TScriptEngine_WouldBlock(in_engine);
					return;
				} else if (err == SLIM_E_NOMEM) {
					TScriptEngine_SetMemoryError(in_engine);
					return;
				} else if (err == SLIM_E_EXCEPTION) {
					TScriptEngine_ThrowSecurityException(in_engine);
					return;
				}
			} else {
				body = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
				if (!body)
					return;
			}
		}
		if (TBrowserPane_QueryRequestInclMask(bind->fSelfPane) & SLIM_BRWIN_QUERY_REQINCL_DOM) {
			err = TScriptEngine_QueryHttpRequest(in_engine, bind, in_obj, http_req);
			if (err != SLIM_E_OK) {
				SLIM_ASSERT(err == SLIM_E_WOULDBLOCK || err == SLIM_E_NOMEM);
				return;
			}
		}
		if (body) {
			body_s = TDOMString_Lock(body);
			body_len = TDOMString_Length(body);
		} else {
			body_s = slim_nil;
			body_len = 0;
		}
		err = TXMLHttpReqInfo_Send(http_req, body_s, body_len, TScriptEngine_CharSet(in_engine));
		if (body) {
			TDOMString_Unlock(body);
			TDOMString_Delete(body);
		}

		if (err == SLIM_E_NOMEM) {
			TScriptEngine_SetMemoryError(in_engine);
			return;
		} else if (err != SLIM_E_OK)
			break;
		if (!TXMLHttpReqInfo_IsAsync(http_req)) {
			TScriptEngine_SetFrameUserState(in_engine, SLIM_DOM_FRAME_USERSTATE_SEND_CHECKDONE);
		} else {
			TScriptEngine_SetFrameUserState(in_engine, SLIM_DOM_FRAME_USERSTATE_SEND_STARTPROGRESS);
		}
#if 0 /* disable NF3 JS origin code */
		if (!TJSRegArray_SetLength(in_argv, 2)) {
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
#endif
		err = TScriptEngine_NotifyReadyStateChange(in_engine, in_obj, in_obj, in_argv);
		if (err != SLIM_E_OK)
			return;
		goto retry;
	case SLIM_DOM_FRAME_USERSTATE_SEND_STARTPROGRESS:
		SLIM_ASSERT(TXMLHttpReqInfo_ReadyState(http_req) == SLIM_XMLHTTPREQ_READYSTATE_LOADED);
		err = TDOMBind_StartXHRProgress(bind, in_engine, in_obj);
		if (err != SLIM_E_OK)
			return;
		break;
	case SLIM_DOM_FRAME_USERSTATE_SEND_CHECKDONE:
		err = TXMLHttpReqInfo_Progress(http_req, &state);
		if (state != SLIM_XMLHTTPREQ_READYSTATE_NONE) {
			SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_WOULDBLOCK);
#if 0 /* disable NF3 JS origin code */
			if (!TJSRegArray_SetLength(in_argv, 2)) {
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
#endif
			err = TScriptEngine_NotifyReadyStateChange(in_engine, in_obj, in_obj, in_argv);
			if (err != SLIM_E_OK)
				return;
			goto retry;
		} else if (err == SLIM_E_WOULDBLOCK) {
			TScriptEngine_WouldBlock(in_engine);
			return;
		}
		break;
	}
	TScriptEngine_SetReturn_void(in_engine);
}

/* abort(); */
static void
XMLHttpReqPrototype_abort(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TXMLHttpReqInfo http_req;

	http_req = iTDOMObj_PeekXMLHttpReqInfo(in_obj);
	if (!http_req) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
	TXMLHttpReqInfo_Abort(http_req);
	TScriptEngine_SetReturn_void(in_engine);
}

#define SLIM_SETREQHEADER_SEPARATORS			SLIM_T("()<>@,;:\\\"[]?={} \t\r\n/")		/* RFC 2616 4.2 */
#define SLIM_SETREQHEADER_VALUE_SEPARATORS		SLIM_T("\r\n") /*for "field_value" in message-header*/
#define SLIM_SETREQHEADER_SECURITYNAMES			SLIM_T(			\
	"Accept-Charset Accept-Encoding Connection Content-Length "	\
	"Content-Transfer-Encoding Date Expect Host Keep-Alive "	\
	"Referer TE Trailer Transfer-Encoding Upgrade Via "			\
	"User-Agent ")
#define SLIM_SETREQHEADER_SECURITYNAMES_LEN		171

/* setRequestHeader(header, value) */
static void
XMLHttpReqPrototype_setRequestHeader(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TXMLHttpReqInfo httpreq;
	iTXMLHttpReqInfo *ihttpreq;
	TDOMString header, value;
	TString temporary_header;
	slim_char *header_s, *value_s, *temporary_header_s;
	slim_int header_len, value_len, temporary_header_len;
	THTTPHeaderInfo *info;
	slim_int xml_flag, charset;
	slim_int userstate;
	slim_bool memory_ok = slim_true;
	slim_split_ss ss[2];
	TI18NString str;
	slim_bool use_ascii = slim_true;
	slim_bool err = slim_false;

	httpreq = iTDOMObj_PeekXMLHttpReqInfo(in_obj);
	if (!httpreq) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}

	xml_flag = TXMLHttpReqInfo_XHRFlag(httpreq);
	if ((xml_flag & SLIM_XMLHTTPREQ_FLAG_CONTREQ_INITIALIZED) == SLIM_FLAG_NONE
		|| TXMLHttpReqInfo_ReadyState(httpreq) != SLIM_XMLHTTPREQ_READYSTATE_LOADING) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
		return;
	}

	userstate = TScriptEngine_FrameUserState(in_engine);
	if (userstate != SLIM_DOM_FRAME_USERSTATE_INIT) {
		SLIM_ASSERT(TXMLHttpReqInfo_IsAsync(httpreq));
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
		return;
	}

	header = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!header)
		return;
	value = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!value) {
		TDOMString_Delete(header);
		return;
	}

	header_s = TDOMString_Lock(header);
	header_len = TDOMString_Length(header);
	value_s = TDOMString_Lock(value);
	value_len = TDOMString_Length(value);
	if (header_len <= 0 || value_len <= 0) {
		err = slim_true;
		goto terminate;
	}
	charset = TScriptEngine_CharSet(in_engine);
	TI18NString_Init(&str, header_s, header_len, charset);
	use_ascii = TI18NString_IsASCII(&str);
	if (!use_ascii) {
		err = slim_true;
		goto terminate;
	}
	SLIM_SPLIT_SS_SET(ss[0], header_s, header_len);
	if (slim_splboth_delim_ctype_or_chars(ss, SLIM_CLIB_CTYPE_CNTRL_LOW, SLIM_SETREQHEADER_SEPARATORS)) {
		err = slim_true;
		goto terminate;
	}
	TI18NString_Init(&str, value_s, value_len, charset);
	use_ascii = TI18NString_IsASCII(&str);
	if (!use_ascii) {
		err = slim_true;
		goto terminate;
	}
	SLIM_SPLIT_SS_SET(ss[0], value_s, value_len);
	if (slim_splboth_delim_ctype_or_chars(ss, SLIM_CLIB_CTYPE_CNTRL_LOW, SLIM_SETREQHEADER_VALUE_SEPARATORS)) {
		err = slim_true;
		goto terminate;
	}

	SLIM_SPLIT_SS_SET(ss[0], SLIM_SETREQHEADER_SECURITYNAMES, SLIM_SETREQHEADER_SECURITYNAMES_LEN);
	while (slim_splbefore_char(ss, SLIM_C(' '))) {
		if (slim_ss_istreq_ss(header_s, header_len, ss[1].s, ss[1].len)) {
			goto terminate;
		}
		SLIM_SS_INC(ss[0].s, ss[0].len);
	}
	if (slim_ss_iprefix_cs(header_s, header_len, SLIM_T("Proxy-"))) {
		goto terminate;
	}

#ifdef STB_PATCHES_251_HTTP_HEADER_NO_LOWER_CONVERT
	temporary_header = String_NewSS(header_s, header_len);
#else
	temporary_header = String_NewSSLower(header_s, header_len);
#endif /* STB_PATCHES_251_HTTP_HEADER_NO_LOWER_CONVERT */
	if (temporary_header == slim_nil) {
		memory_ok = slim_false;
		goto terminate;
	}
	memory_ok = TString_AppendCS(temporary_header, SLIM_T(":"));
	if (!memory_ok) {
		TString_Delete(temporary_header);
		goto terminate;
	}
	temporary_header_s = TString_Lock(temporary_header);
	temporary_header_len = slim_strlen(temporary_header_s);
	info = HTTPHeaderInfo_FindSS(temporary_header_s, temporary_header_len);
	ihttpreq = TXMLHttpReqInfo_Lock(httpreq);

	if (info != slim_nil) {
		memory_ok = TContentRequest_AddHTTPHeaderByID(&ihttpreq->fContentRequest, (slim_int)info->fBase.fID, value_s, value_len);
	} else {
		memory_ok = TContentRequest_AddHTTPHeaderX(&ihttpreq->fContentRequest, (slim_opaque)temporary_header_s, temporary_header_len, value_s, value_len);
	}
	TXMLHttpReqInfo_Unlock(httpreq);
	TString_Unlock(temporary_header);
	TString_Delete(temporary_header);

terminate:
	TDOMString_Unlock(header);
	TDOMString_Delete(header);
	TDOMString_Unlock(value);
	TDOMString_Delete(value);
	if (err) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}
	if (!memory_ok) {
		TScriptEngine_SetMemoryError(in_engine);
	} else {
		TScriptEngine_SetReturn_void(in_engine);
	}
}

static TDOMString
DOMString_MakeHeaderRemovedHTTPOnlyCookie(slim_char *in_header, slim_int in_header_len)
{
	slim_split_ss ss[2];
	slim_split_ss ss1[2];
	slim_split_ss ss2[3];
	TDOMString result;
	TDOMStringFormatCookie cookie;
	slim_bool bskip;

	SLIM_SPLIT_SS_SET(ss[0], in_header, in_header_len);
	if (!slim_splafter_istr(ss, SLIM_T("httponly"))) {
		return DOMString_NewSS(in_header, in_header_len);
	}

	result = DOMString_NewSS(slim_nil, 0);
	if (result == slim_nil) {
		return slim_nil;
	}
	TDOMString_StartFormat(result, &cookie);
	
	SLIM_SPLIT_SS_SET(ss[0], in_header, in_header_len);
	while (slim_splafter_eol(ss)) {
		bskip = slim_false;
		SLIM_SPLIT_SS_SET(ss2[0], ss[1].s, ss[1].len);
		if (slim_inet_find_http_headerX(ss2, SLIM_T("set-cookie"), slim_strlen(SLIM_T("set-cookie")))){
			SLIM_SPLIT_SS_SET(ss1[0], ss2[1].s, ss2[1].len);
			if (slim_splafter_istr(ss1, SLIM_T("httponly"))) {
				bskip = slim_true;
			}
		}
		if (!bskip) {
			if (!TDOMString_FormatSS(result, &cookie, ss[1].s, ss[1].len)){
				TDOMString_EndFormat(result, &cookie);
				TDOMString_Delete(result);
				return slim_nil;
			}
		}
	}
	TDOMString_EndFormat(result, &cookie);

	return result;
}

static void
XMLHttpReqPrototype_getAllResponseHeaders(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TXMLHttpReqInfo httpreq;
	TContent content;
	TString all_header;
	slim_split_ss ss[3];
	TDOMString result;

	httpreq = iTDOMObj_PeekXMLHttpReqInfo(in_obj);
	if (!httpreq) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
	content = TXMLHttpReqInfo_Content(httpreq);
	if (!content) {
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	all_header = TContent_HTTPHeader(content);
	if (!all_header) {
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	/* skip start-line */
	SLIM_SPLIT_SS_SET(ss[0], TString_Lock(all_header), TString_Length(all_header));
	slim_splafter_eol(&ss[0]);
	result = DOMString_MakeHeaderRemovedHTTPOnlyCookie(ss[0].s, ss[0].len);
	TString_Unlock(all_header);
	if (!result) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	if (!TScriptEngine_SetReturn_DOMString(in_engine, result)) {
		SLIM_ASSERT(0); /* ugh!; nothing to do ? */
	}
}

/* getResponseHeader(header) */
static void
XMLHttpReqPrototype_getResponseHeader(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TXMLHttpReqInfo httpreq;
	TContent content;
	TString all_header;
	TDOMString name, result;
	slim_char *str;
	slim_int len;
	slim_offlen value;
	slim_bool b;
	slim_split_ss ss[2];

	SLIM_OFFLEN_UNINITIALIZE(value);

	httpreq = iTDOMObj_PeekXMLHttpReqInfo(in_obj);
	if (!httpreq) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
	name = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!name)
		return;
	content = TXMLHttpReqInfo_Content(httpreq);
	if (!content) {
		TDOMString_Delete(name);
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	all_header = TContent_HTTPHeader(content);
	if (!all_header) {
		TDOMString_Delete(name);
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	str = TDOMString_Lock(name);
	len = TDOMString_Length(name);
	b = TContent_FindHTTPHeaderBySS(content, str, len, &value);
		TDOMString_Unlock(name);
		TDOMString_Delete(name);

	if (!b) {
		value.off = value.len = 0;
	}

	/* return null if result is "set-cookie: ...; httponly" */
	b = slim_false;
	SLIM_SPLIT_SS_SET(ss[0], TDOMString_Lock(name), TDOMString_Length(name));
	if (slim_splafter_istr(ss, SLIM_T("set-cookie"))){
		SLIM_SPLIT_SS_SET(ss[0], TString_Lock(all_header) + value.off, value.len);
		if (slim_splafter_istr(ss, SLIM_T("httponly"))) {
			b = slim_true;
		}
		TString_Unlock(all_header);
	}
	TDOMString_Unlock(name);
	if (b) {
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}

	str = TString_Lock(all_header);
	result = DOMString_NewSS(str + value.off, value.len);
	TString_Unlock(all_header);
	if (!result) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	if (!TScriptEngine_SetReturn_DOMString(in_engine, result)) {
		SLIM_ASSERT(0); /* ugh!; nothing to do ? */
	}
}

SII_ROM jsbFNativeFunctionProc nivFXMLHttpReq__method__open__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	DOMUtil_ToBooleanProgressive2,
	DOMUtil_ToStringProgressive3,
	DOMUtil_ToStringProgressive4,
	jsbFBindObject_CCodeProcCommon_Call,
	DOMUtil_Common_DOMMethodRetry,
};

static sii_bool
DOMUtil_ToStringIfNotDocumentTypeProgressive0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TScriptEngine engine;
	jsFValue v;

	if (in_nargs < 1) {
		jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
		jsFState_PushUndefined(in_js);
		return jsFState_DoCall(in_js, 0);
	}
	v = jsFState_GetArgument(in_js, 0);
    if (jsFValue_IsPrimitive(v)) {
        if (!jsFValue_IsString(v)) {
            v = jsFValue_PrimitiveToString(v, in_js);
            if (jsFValue_Failed(v))
                return sii_false;
        }
        jsFState_PushValue(in_js, v);
        return sii_true;
    }

	engine = (TScriptEngine)jsbFThread_PeekUserData(in_js);
	if (TDOMUtil_IsDocumentType(TScriptEngine_Class(engine), v)) {
        jsFState_PushValue(in_js, v);
		return sii_true;
	}
	jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
	jsFState_PushValue(in_js, v);
	return jsFState_DoCall(in_js, 0);
}

SII_ROM jsbFNativeFunctionProc nivFXMLHttpReq__method__send__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringIfNotDocumentTypeProgressive0,
	jsbFBindObject_CCodeProcCommon_Call,
	DOMUtil_Common_DOMMethodRetry,
};

SII_ROM jsbFNativeFunctionProc nivFXMLHttpReq__method__setRequestHeader__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_CCodeProcCommon_Call,
	DOMUtil_Common_DOMMethodRetry,
};

SII_ROM jsbFNativeFunctionProc nivFXMLHttpReq__method__getAllResponseHeaders__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_CCodeProcCommon_Call,
	DOMUtil_Common_DOMMethodRetry,
};

SII_ROM jsbFNativeFunctionProc nivFXMLHttpReq__method__getResponseHeader__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_CCodeProcCommon_Call,
	DOMUtil_Common_DOMMethodRetry,
};

SII_ROM jsbFNativeFunctionProc nivFXMLHttpReq__method__abort__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_CCodeProcCommon_Call,
	DOMUtil_Common_DOMMethodRetry,
};

static void
DOMBind_XMLHttpReqObjMethodList_Init(TJSDelayCCodeObject *out_list)
{
	SLIM_ASSERT(SLIM_DOMBIND_XMLHTTPREQ_METHODS == 6);

	slim_memset(out_list, 0, sizeof(TJSDelayCCodeObject) * (SLIM_DOMBIND_XMLHTTPREQ_METHODS + 1));

	out_list[0].fDelayNewProc = JSDelayCCodeObject_New;
	out_list[0].fName = LOOM_DOMGLUE_ID_NAME(LOOM_VCID_DOMGLUEID_open);
	out_list[0].fLen =  LOOM_DOMGLUE_ID_NAME_LEN(LOOM_VCID_DOMGLUEID_open);
	out_list[0].fAttr = JS_A_DONTENUM;
	out_list[0].fCCodeInfo.fFuncName = out_list[0].fName;
	out_list[0].fCCodeInfo.fCCodeProc = XMLHttpReqPrototype_open;
	out_list[0].fCCodeInfo.fArgc = 0;
	out_list[0].fCCodeInfo.fCallProcArray = nivFXMLHttpReq__method__open__ProcArray;
	/* [loom] need call/constructor proc array ? */

	out_list[1].fDelayNewProc = JSDelayCCodeObject_New;
	out_list[1].fName = LOOM_DOMGLUE_ID_NAME(LOOM_VCID_DOMGLUEID_send);
	out_list[1].fLen = LOOM_DOMGLUE_ID_NAME_LEN(LOOM_VCID_DOMGLUEID_send);
	out_list[1].fAttr = JS_A_DONTENUM;
	out_list[1].fCCodeInfo.fFuncName = out_list[1].fName;
	out_list[1].fCCodeInfo.fCCodeProc = XMLHttpReqPrototype_send;
	out_list[1].fCCodeInfo.fArgc = 0;
	out_list[1].fCCodeInfo.fCallProcArray = nivFXMLHttpReq__method__send__ProcArray;
	/* [loom] need call/constructor proc array ? */

	out_list[2].fDelayNewProc = JSDelayCCodeObject_New;
	out_list[2].fName = LOOM_DOMGLUE_ID_NAME(LOOM_VCID_DOMGLUEID_setRequestHeader);
	out_list[2].fLen = LOOM_DOMGLUE_ID_NAME_LEN(LOOM_VCID_DOMGLUEID_setRequestHeader);
	out_list[2].fAttr = JS_A_DONTENUM;
	out_list[2].fCCodeInfo.fFuncName = out_list[2].fName;
	out_list[2].fCCodeInfo.fCCodeProc = XMLHttpReqPrototype_setRequestHeader;
	out_list[2].fCCodeInfo.fArgc = 0;
	out_list[2].fCCodeInfo.fCallProcArray = nivFXMLHttpReq__method__setRequestHeader__ProcArray;
	/* [loom] need call/constructor proc array ? */

	out_list[3].fDelayNewProc = JSDelayCCodeObject_New;
	out_list[3].fName = LOOM_DOMGLUE_ID_NAME(LOOM_VCID_DOMGLUEID_getAllResponseHeaders);
	out_list[3].fLen = LOOM_DOMGLUE_ID_NAME_LEN(LOOM_VCID_DOMGLUEID_getAllResponseHeaders);
	out_list[3].fAttr = JS_A_DONTENUM;
	out_list[3].fCCodeInfo.fFuncName = out_list[3].fName;
	out_list[3].fCCodeInfo.fCCodeProc = XMLHttpReqPrototype_getAllResponseHeaders;
	out_list[3].fCCodeInfo.fArgc = 0;
	out_list[3].fCCodeInfo.fCallProcArray = nivFXMLHttpReq__method__getAllResponseHeaders__ProcArray;
	/* [loom] need call/constructor proc array ? */

	out_list[4].fDelayNewProc = JSDelayCCodeObject_New;
	out_list[4].fName =  LOOM_DOMGLUE_ID_NAME(LOOM_VCID_DOMGLUEID_getResponseHeader);
	out_list[4].fLen = LOOM_DOMGLUE_ID_NAME_LEN(LOOM_VCID_DOMGLUEID_getResponseHeader);
	out_list[4].fAttr = JS_A_DONTENUM;
	out_list[4].fCCodeInfo.fFuncName = out_list[4].fName;
	out_list[4].fCCodeInfo.fCCodeProc = XMLHttpReqPrototype_getResponseHeader;
	out_list[4].fCCodeInfo.fArgc = 0;
	out_list[4].fCCodeInfo.fCallProcArray = nivFXMLHttpReq__method__getResponseHeader__ProcArray;
	/* [loom] need call/constructor proc array ? */

	out_list[5].fDelayNewProc = JSDelayCCodeObject_New;
	out_list[5].fName = LOOM_DOMGLUE_ID_NAME(LOOM_VCID_DOMGLUEID_abort);
	out_list[5].fLen = LOOM_DOMGLUE_ID_NAME_LEN(LOOM_VCID_DOMGLUEID_abort);
	out_list[5].fAttr = JS_A_DONTENUM;
	out_list[5].fCCodeInfo.fFuncName = out_list[5].fName;
	out_list[5].fCCodeInfo.fCCodeProc = XMLHttpReqPrototype_abort;
	out_list[5].fCCodeInfo.fArgc = 0;
	out_list[5].fCCodeInfo.fCallProcArray = nivFXMLHttpReq__method__abort__ProcArray;
	/* [loom] need call/constructor proc array ? */

#if 0
	out_list[].fDelayNewProc = JSDelayCCodeObject_New;
	out_list[].fName = SLIM_TKNAM_DOMXHR_;
	out_list[].fLen = SLIM_TKLEN_DOMXHR_;
	out_list[].fAttr = JS_A_DONTENUM;
	out_list[].fCCodeInfo.fFuncName = out_list[].fName;
	out_list[].fCCodeInfo.fCCodeProc = XMLHttpReqPrototype_;
	out_list[].fCCodeInfo.fArgc = 0;
#endif
}

static TDOMObj
DOMUtil_NewXMLHttpReqPrototype(TScriptEngine in_engine, TDOMBindClass *in_bind_class, slim_pix in_window_pix)
{
	TDOMObj obj, context_object;
	TDOMBind *bind;

	bind = DOMBind_WindowTargetBind(in_bind_class, in_window_pix);
	if (!bind) {
		TScriptEngine_SetMemoryError(in_engine);
		return TDOMObj_Nil;
	}
	if (bind->fXMLHttpReqProtoObj) {
		return bind->fXMLHttpReqProtoObj;
	} else {
		context_object = TDOMBind_ContextObject(bind);
		obj = JSObjectObject_New(in_engine, context_object, JS_OBJ_PERMANENT);
		if (!obj)
			return obj;
		/* initialize method */
		TJSObject_PutDelayCCodeObj(in_engine, obj, context_object, &in_bind_class->fXMLHttpReqObj_MethodList[0], SLIM_DOMBIND_XMLHTTPREQ_METHODS);
		bind->fXMLHttpReqProtoObj = obj;
		return obj;
	}
}

/* XMLHttpRequest constructor */

slim_int
DOMBind_NewXMLHttpRequest(TDOMBindClass *self, TScriptEngine in_engine, slim_pix in_window_pix, TDOMValue *out_val)
{
	TDOMObj obj, proto;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);;

	if (!out_val)
		return SLIM_E_OK;
	proto = DOMUtil_NewXMLHttpReqPrototype(in_engine, self, in_window_pix);
	if (TDOMObj_IsNil(proto))
		return SLIM_E_NOMEM;
	obj = DOMBind_NewMethodBind(in_engine, self, in_window_pix, SLIM_DOM0_IF_Window,
		proto, &self->fXMLHttpRequestProcInfo, slim_nil);
	if (TDOMObj_IsNil(obj))
		return SLIM_E_NOMEM;
	TDOMValue_SetObj(out_val, engine_class, obj);
	return SLIM_E_OK;
}

void
DOMBind_XMLHttpRequest_Initialize(TDOMBindClass *in_class, TScriptEngineClass *in_engine_class)
{
	DOMBind_XMLHttpReqClass_Init(&in_class->fDOMXMLHttpReqClass, in_engine_class);
	DOMBind_XMLHttpReqObjMethodList_Init(&in_class->fXMLHttpReqObj_MethodList[0]);
	in_class->fXMLHttpRequestProcInfo.fFuncName = LOOM_DOMGLUE_ID_NAME(LOOM_VCID_DOMGLUEID_XMLHttpRequest);
	in_class->fXMLHttpRequestProcInfo.fCCodeProc = DOMUtil_Method_NewXMLHttpRequest;
	in_class->fXMLHttpRequestProcInfo.fArgc = 0;
	in_class->fXMLHttpRequestProcInfo.fPreCheckProc = slim_nil;
	in_class->fXMLHttpRequestProcInfo.fConstructProcArray = nivFXMLHttpReq__construct__ProcArray;
	in_class->fXMLHttpRequestProcInfo.fCallProcArray = nivFXMLHttpReq__construct__ProcArray;
}

#define SLIM_DOM_FRAME_USERSTATE_PARSER_PROGRESS 1

static void
DOM_Destructor_parseFromString(TScriptEngine in_engine, slim_opaque *in_userdata)
{
	TXMLHttpReqInfo httpreq;

	httpreq = (TXMLHttpReqInfo)in_userdata[1];
	SLIM_ASSERT(httpreq != slim_nil);
	TXMLHttpReqInfo_Delete(httpreq);
}

/* DOMParser::parseFromString */
void
TScriptEngine_parseFromString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMString str, content_type;
	TDOMBind *bind;
	TDOMBindClass *bind_class;
	TXMLHttpReqInfo httpreq;
	iTXMLHttpReqInfo *ihttpreq;
	slim_pix window_pix;
	TDOMBindWindow_Secondary *window;
	TContentClass *content_class;
	TContent content;
	TURLString url;
	slim_bool ok;
	slim_int mimetype_id, framestate, err, charset, httpreq_state;
	TDOMValue value;

	framestate = TScriptEngine_FrameUserState(in_engine);
	switch(framestate) {
	case SLIM_DOM_FRAME_USERSTATE_INIT:
		str = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!str)
			return;
		content_type = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!content_type) {
			TDOMString_Delete(str);
			return;
		}

		if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
			TDOMString_Delete(str);
			TDOMString_Delete(content_type);
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
		bind = TDOMObj_GetBind(engine_class, in_obj);
		bind_class = TScriptEngineClass_GetBindClass(engine_class);
		mimetype_id = MIMEInfo_IDFindSS(&bind_class->fBrowser->fMIMEInfoClass, TDOMString_Lock(content_type), TDOMString_Length(content_type));
		TDOMString_Unlock(content_type);
		TDOMString_Delete(content_type);
		if (!MIMEInfo_IDIsXML(&bind_class->fBrowser->fMIMEInfoClass, mimetype_id)) {
			TDOMString_Delete(str);
			TScriptEngine_SetTypeError(in_engine);
			return;
		}
		/* dummy url */
		url = URLString_NewSS(SLIM_T("about:blank"), 11);
		if (!url) {
			TDOMString_Delete(str);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		httpreq = XMLHttpReqInfo_New(bind_class->fBrowser, bind->fSelfPane, bind, url);
		TURLString_Delete(url);
		if (!httpreq) {
			TDOMString_Delete(str);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		ihttpreq = TXMLHttpReqInfo_Lock(httpreq);
		SLIM_ASSERT(ihttpreq->fWindowPix == slim_pix_nil);
		window_pix = DOMBind_NewXHRDocumentWindow(ihttpreq->fDOMBindClass, ihttpreq->fPane, ihttpreq->fDOMBind);
		if (window_pix == slim_pix_nil) {
			TXMLHttpReqInfo_Unlock(httpreq);
			TXMLHttpReqInfo_Delete(httpreq);
			TDOMString_Delete(str);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		ihttpreq->fWindowPix = window_pix;
		content_class = &bind_class->fBrowser->fContentClass;
		charset = TScriptEngine_CharSet(in_engine);
		err = Content_OpenDocumentWrite(content_class, ihttpreq->fBaseURL, mimetype_id, charset, SLIM_CONTENT_BY_SCRIPT, &content);
		if (err != SLIM_E_OK) {
			TXMLHttpReqInfo_Unlock(httpreq);
			TXMLHttpReqInfo_Delete(httpreq);
			TDOMString_Delete(str);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		window = DOMBind_LocateItem(bind_class, window_pix);
		TXHRDocument_SetContent(window->fXHRDocument, content);
		DOMBind_UnlocateItem(bind_class, window_pix);
		ihttpreq->fReadyState = SLIM_XMLHTTPREQ_READYSTATE_LOADED;
		TXMLHttpReqInfo_Unlock(httpreq);

		ok = TContent_DocumentWrite(content, TDOMString_Lock(str), TDOMString_Length(str));
		TDOMString_Unlock(str);
		TDOMString_Delete(str);
		TContent_CloseDocumentWrite(content);
		if (!ok) {
			TXMLHttpReqInfo_Delete(httpreq);
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		TScriptEngine_SetFrameUserState(in_engine, SLIM_DOM_FRAME_USERSTATE_SEND_STARTPROGRESS);
		TScriptEngine_SetFrameUserData(in_engine, 1, (slim_opaque)httpreq);
		TScriptEngine_SetFrameUserDataDeleteProc(in_engine, DOM_Destructor_parseFromString);

		/* through */
	case SLIM_DOM_FRAME_USERSTATE_SEND_STARTPROGRESS:
	default:
		httpreq = (TXMLHttpReqInfo)TScriptEngine_FrameUserData(in_engine, 1);
		err = TXMLHttpReqInfo_Progress(httpreq, &httpreq_state);
		if (err == SLIM_E_WOULDBLOCK) {
			TScriptEngine_WouldBlock(in_engine);
			return;
		}
		ihttpreq = TXMLHttpReqInfo_Lock(httpreq);
		err = iTXMLHttpReqInfo_MakeXMLDocument(in_engine, ihttpreq, &value);
		TXMLHttpReqInfo_Unlock(httpreq);
		if (err != SLIM_E_OK)
			return;
		TScriptEngine_SetReturn_value(in_engine, &value);
		return;
	}
}

#ifdef SLIM_CONFIG_USE_HBBTV
/* HbbTV: Capabilities, create XML Document from string */
slim_int
HbbTVCapabilities_createXMLDocument(TScriptEngine in_engine, slim_char* in_str, TCapabilitiesObjectValue* in_uData, TDOMValue* out_v)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMBind *bind;
	TDOMBindClass *bind_class;
	TXMLHttpReqInfo httpreq;
	iTXMLHttpReqInfo *ihttpreq;
	slim_pix window_pix;
	TDOMBindWindow_Secondary *window;
	TContentClass *content_class;
	TContent content;
	TURLString url;
	slim_bool ok;
	slim_int err, charset, httpreq_state;
	TJSContext ctx;
	
	switch(in_uData->fuserState) {
	case OIPF_CAPABILITIES_STATE_INIT:
		ctx = TJSThread_Context(in_engine);
		bind_class = TScriptEngineClass_GetBindClass(engine_class);
		ctx = TJSThread_Context(in_engine);
		bind = (TDOMBind*)TJSContext_UserData(ctx);
		
		/* dummy url */
		url = URLString_NewSS(SLIM_T("about:blank"), 11);
		if (!url) {
			TScriptEngine_SetMemoryError(in_engine);
			return OIPF_CAPABILITIES_CREATEXML_FALSE;
		}
		httpreq = XMLHttpReqInfo_New(bind_class->fBrowser, bind->fSelfPane, bind, url);
		TURLString_Delete(url);
		if (!httpreq) {
			TScriptEngine_SetMemoryError(in_engine);
			return OIPF_CAPABILITIES_CREATEXML_FALSE;
		}
		ihttpreq = TXMLHttpReqInfo_Lock(httpreq);
		SLIM_ASSERT(ihttpreq->fWindowPix == slim_pix_nil);
		window_pix = DOMBind_NewXHRDocumentWindow(ihttpreq->fDOMBindClass, ihttpreq->fPane, ihttpreq->fDOMBind);
		if (window_pix == slim_pix_nil) {
			TXMLHttpReqInfo_Unlock(httpreq);
			TXMLHttpReqInfo_Delete(httpreq);
			TScriptEngine_SetMemoryError(in_engine);
			return OIPF_CAPABILITIES_CREATEXML_FALSE;
		}
		ihttpreq->fWindowPix = window_pix;
		content_class = &bind_class->fBrowser->fContentClass;
		charset = TScriptEngine_CharSet(in_engine);
		err = Content_OpenDocumentWrite(content_class, ihttpreq->fBaseURL, SLIM_MIME_TEXT_XML, charset, SLIM_CONTENT_BY_SCRIPT, &content);
		if (err != SLIM_E_OK) {
			TXMLHttpReqInfo_Unlock(httpreq);
			TXMLHttpReqInfo_Delete(httpreq);
			TScriptEngine_SetMemoryError(in_engine);
			return OIPF_CAPABILITIES_CREATEXML_FALSE;
		}
		window = DOMBind_LocateItem(bind_class, window_pix);
		TXHRDocument_SetContent(window->fXHRDocument, content);
		DOMBind_UnlocateItem(bind_class, window_pix);
		ihttpreq->fReadyState = SLIM_XMLHTTPREQ_READYSTATE_LOADED;
		TXMLHttpReqInfo_Unlock(httpreq);
		
		ok = TContent_DocumentWrite(content, in_str, slim_strlen(in_str));
		TContent_CloseDocumentWrite(content);
		if (!ok) {
			TXMLHttpReqInfo_Delete(httpreq);
			TScriptEngine_SetMemoryError(in_engine);
			return OIPF_CAPABILITIES_CREATEXML_FALSE;
		}
		in_uData->fuserState = OIPF_CAPABILITIES_STATE_START_PROGRESS;
		in_uData->fxmlHttpReqInfo = (slim_opaque)httpreq;
		
		/* through */
	case OIPF_CAPABILITIES_STATE_START_PROGRESS:
	default:
		httpreq = (TXMLHttpReqInfo)(in_uData->fxmlHttpReqInfo);
		err = TXMLHttpReqInfo_Progress(httpreq, &httpreq_state);
		if (err == SLIM_E_WOULDBLOCK) {
			TScriptEngine_WouldBlock(in_engine);
			return OIPF_CAPABILITIES_CREATEXML_WOULDBLOCK;
		}
		ihttpreq = TXMLHttpReqInfo_Lock(httpreq);
		err = iTXMLHttpReqInfo_MakeXMLDocument(in_engine, ihttpreq, out_v);
		TXMLHttpReqInfo_Unlock(httpreq);
		if (err != SLIM_E_OK) {
			in_uData->fuserState = OIPF_CAPABILITIES_STATE_INIT;
			return OIPF_CAPABILITIES_CREATEXML_FALSE;
		}
		in_uData->fuserState = OIPF_CAPABILITIES_STATE_INIT;
		TXMLHttpReqInfo_Delete(httpreq);
		return OIPF_CAPABILITIES_CREATEXML_TRUE;
	}
}
#endif /* SLIM_CONFIG_USE_HBBTV */

#endif /* SLIM_CONFIG_DOM */
#endif /* SLIM_CONFIG_LOOM */

