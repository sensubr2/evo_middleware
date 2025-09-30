/*
	slim_browser_app.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#ifdef SLIM_CONFIG_USE_VIRTUALPOINTER
#include <slim/private/nf/browser/brwplvp.h>
#endif

/* default builtin image data */
SLIM_PRIVATE SLIM_ROM slim_byte cSlim_DefaultLoadingGIF[] = {
	0x47,0x49,0x46,0x38,0x39,0x61,0x10,0x00,0x10,0x00,0xC4,0x00,0x00,0x22,0x39,0x85,
	0xA1,0xA8,0xC1,0xC2,0x44,0x00,0xA1,0xA1,0xA1,0xDB,0xD9,0xD5,0xD9,0xC3,0xAE,0xFF,
	0x73,0x00,0x54,0x4B,0x6E,0xE5,0x67,0x00,0xC0,0xC0,0xC0,0x2A,0x40,0x89,0xC0,0xC5,
	0xD0,0xB7,0xB8,0xC6,0xE2,0xB6,0x8E,0xEA,0xE8,0xE3,0xB9,0xBD,0xCC,0xFE,0x01,0x02,
	0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
	0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
	0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x21,0xF9,0x04,
	0x04,0x14,0x00,0xFF,0x00,0x2C,0x00,0x00,0x00,0x00,0x10,0x00,0x10,0x00,0x00,0x05,
	0x63,0x60,0x22,0x8E,0xC9,0x30,0x90,0xE8,0x68,0x3A,0x8E,0x99,0x8A,0x2B,0x2B,0xBB,
	0xE4,0xA0,0xC8,0x38,0x7B,0x8A,0x80,0xB3,0x28,0x01,0x42,0xAE,0x60,0x10,0xF0,0x16,
	0x0E,0x00,0x90,0x21,0x6B,0x18,0x10,0xC6,0x84,0xD2,0xA7,0x5C,0x3A,0xA1,0x23,0x25,
	0xB2,0xAA,0x38,0x3C,0x05,0x8E,0x68,0x95,0xAA,0xE8,0x3E,0x1D,0x45,0x5E,0xF9,0x91,
	0x2C,0x7B,0x11,0x5F,0x75,0x99,0xEC,0x8D,0xCB,0x15,0x6C,0xE5,0x3B,0x7A,0xBF,0x2D,
	0x00,0x5E,0x7C,0x59,0x55,0x79,0x81,0x2F,0x52,0x53,0x0B,0x07,0x58,0x87,0x52,0x2D,
	0x07,0x82,0x09,0x21,0x00,0x3B
};

SLIM_PRIVATE SLIM_ROM slim_byte cSlim_DefaultCorruptGIF[] = {
	0x47,0x49,0x46,0x38,0x39,0x61,0x10,0x00,0x10,0x00,0xA2,0x00,0x00,0xC6,0xC3,0xC6,
	0xCC,0x33,0x00,0xFF,0x71,0x00,0xFF,0x00,0x00,0xFE,0x01,0x02,0x00,0x00,0x00,0x00,
	0x00,0x00,0x00,0x00,0x00,0x21,0xF9,0x04,0x04,0x14,0x00,0xFF,0x00,0x2C,0x00,0x00,
	0x00,0x00,0x10,0x00,0x10,0x00,0x00,0x03,0x28,0x08,0xBA,0xDC,0xFE,0x30,0xBA,0x21,
	0x9C,0x18,0x2E,0x50,0x76,0xC3,0xD3,0x15,0xD0,0x45,0xE0,0x28,0x69,0x83,0x27,0x89,
	0xC3,0x26,0x75,0x60,0x64,0xC6,0x56,0xCA,0xD0,0x8C,0xDD,0x68,0x6B,0xEF,0xFF,0x80,
	0x04,0x00,0x3B
};

/* function */

/* callbacks for memory crisis */
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_DECLARED_NOT_REFERENCED
#ifndef STB_CONFIG_USE_ALT_MEMORY_CUSTOM_HANDLER
static slim_bool
Browser_MemoryCrisis(slim_opaque in_arg, slim_int in_size)
{
	TBrowser* self = (TBrowser*)in_arg;

	if ((self->fPref.fCacheProtectInMemoryCrisis == SLIM_BROWSER_MEMORYCRISIS_CACHE_NOPROTECT) ||
		((self->fPref.fCacheProtectInMemoryCrisis == SLIM_BROWSER_MEMORYCRISIS_CACHE_PROTECT_WHEN_IMAGE) &&
		 (self->fMemoryCrisisType != SLIM_BROWSER_MEMORYCRISIS_IMAGE))) {
		/* if 1 item is cleared, retry again */
		if (THTTPContentCache_ClearL1LRUEntry(TBrowser_Cache(self)))
			return slim_true;
	}

	/* if not image related case, delete all pixelmap */
	if (!self->fPref.fPixelMapProtectInMemoryCrisis &&
		self->fMemoryCrisisType != SLIM_BROWSER_MEMORYCRISIS_IMAGE) {
		TRect r;
		TBrowserWindow *window, *start;
		TBrowserPane *root, *pane;
		TBrowserPaneTraverse trav;
		TRect_SetXYWH(&r, 0, 0, 0, 0);
		window = start = self->fBrowserWindowClass.fBrowserWindow;
		
		while(window){
			slim_int dir;
			/* Ugh!: should return sleep time */
			root = pane = TBrowserWindow_RootPane(window);
			if (root) {
				TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
				dir = SLIM_DOWN;
				while (!TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP)) {
					if (dir == SLIM_DOWN) {
						if (TPageDepot_CheckFlag(&pane->fPageDepot, SLIM_DEPOT_STARTED) &&
							TPageDepot_DelAllPixmapOutsideRegion(&pane->fPageDepot, &r))
							return slim_true;
					}
					TBrowserPaneTraverse_Next(&trav, &pane, &dir);
				}
			}
			window = window->fNext;
			if(window == start)
				break;
		}
	}
	
	switch(self->fMemoryCrisisType){
	case SLIM_BROWSER_MEMORYCRISIS_IMAGE:
		TBrowser_PostError(self, SLIM_BROWSER_ERROR_TYPE_APP, slim_nil, SLIM_BROWSER_ERROR_NOMEMORY_IMAGE, slim_nil, in_size);
		break;
	default:
		TBrowser_PostError(self, SLIM_BROWSER_ERROR_TYPE_APP, slim_nil, SLIM_BROWSER_ERROR_NOMEMORY, slim_nil, in_size);
	}
	return slim_false;
}
#endif
#else
static slim_bool
Browser_MemoryCrisis(slim_opaque in_arg, slim_int in_size)
{
	TBrowser* self = (TBrowser*)in_arg;
	
	if ((self->fPref.fCacheProtectInMemoryCrisis == SLIM_BROWSER_MEMORYCRISIS_CACHE_NOPROTECT) ||
		((self->fPref.fCacheProtectInMemoryCrisis == SLIM_BROWSER_MEMORYCRISIS_CACHE_PROTECT_WHEN_IMAGE) &&
		(self->fMemoryCrisisType != SLIM_BROWSER_MEMORYCRISIS_IMAGE))) {
		/* if 1 item is cleared, retry again */
		if (THTTPContentCache_ClearL1LRUEntry(TBrowser_Cache(self)))
			return slim_true;
	}
	
	/* if not image related case, delete all pixelmap */
	if (!self->fPref.fPixelMapProtectInMemoryCrisis &&
		self->fMemoryCrisisType != SLIM_BROWSER_MEMORYCRISIS_IMAGE) {
		TRect r;
		TBrowserWindow *window, *start;
		TBrowserPane *root, *pane;
		TBrowserPaneTraverse trav;
		TRect_SetXYWH(&r, 0, 0, 0, 0);
		window = start = self->fBrowserWindowClass.fBrowserWindow;
		
		while(window){
			slim_int dir;
			/* Ugh!: should return sleep time */
			root = pane = TBrowserWindow_RootPane(window);
			if (root) {
				TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
				dir = SLIM_DOWN;
				while (!TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP)) {
					if (dir == SLIM_DOWN) {
						if (TPageDepot_CheckFlag(&pane->fPageDepot, SLIM_DEPOT_STARTED) &&
							TPageDepot_DelAllPixmapOutsideRegion(&pane->fPageDepot, &r))
							return slim_true;
					}
					TBrowserPaneTraverse_Next(&trav, &pane, &dir);
				}
			}
			window = window->fNext;
			if(window == start)
				break;
		}
	}
	
	switch(self->fMemoryCrisisType){
	case SLIM_BROWSER_MEMORYCRISIS_IMAGE:
		TBrowser_PostError(self, SLIM_BROWSER_ERROR_TYPE_APP, slim_nil, SLIM_BROWSER_ERROR_NOMEMORY_IMAGE, slim_nil, in_size);
		break;
	default:
		TBrowser_PostError(self, SLIM_BROWSER_ERROR_TYPE_APP, slim_nil, SLIM_BROWSER_ERROR_NOMEMORY, slim_nil, in_size);
	}
	return slim_false;
}
#endif
/* callbacks for modal dialogs */


/* callbacks for event */
static void
Browser_ContentNotifyCallback(TContentSpec in_content, slim_int in_notify, slim_opaque in_aux)
{
	/* Ugh!: notify content state */
}

#ifdef SLIM_CONFIG_USE_HTTP
/* automatic connect */

static slim_int
Browser_ConnectCallback(THTTPChannel in_channel, TURLString in_url, slim_int in_method,
						TPostData in_post_data, slim_opaque in_aux)
{
	TBrowser *browser;
	slim_bool auto_connect;

	browser = (TBrowser *)in_aux;
	auto_connect = slim_false;

	if (!THTTPChannel_IsReposting(in_channel)){
		if (browser->fConnectCallback) {
			auto_connect = browser->fConnectCallback(browser, 
								in_channel, in_url, in_method, in_post_data, browser->fConnectCallbackAux);
		}
	}

	if (auto_connect) {
		return SLIM_E_OK;
	} else {
		return (TBrowser_PostConnectDialog((TBrowser *)in_aux,
					in_channel, in_url, in_method, in_post_data) ?
					SLIM_E_WOULDBLOCK : SLIM_E_NOMEM);
	}
}

/* redirection */
static slim_int
Browser_RedirectCallback(THTTPChannel in_channel, slim_int in_status_code, slim_int in_content_by, 
						 slim_int in_method, TURLString in_url, TURLString in_new_url, slim_opaque in_aux)
{
	TBrowser *browser;

	browser = (TBrowser *)in_aux;

	if (browser->fBrowserFlag & SLIM_BROWSER_FLAG_REDIRECT_SIMPLIFIED) {
		if (in_method != SLIM_CONTENT_METHOD_POST || in_status_code != SLIM_HTTP_CODE_Temporary_Redirect) {
			return SLIM_E_OK;
		}
	}

	return (TBrowser_PostRedirectDialog(browser, 
				in_channel, in_status_code, in_content_by, in_method, in_url, in_new_url) ?
				SLIM_E_WOULDBLOCK: SLIM_E_NOMEM);
}

/* automatic post */

static slim_int
Browser_PostCallback(THTTPChannel in_channel, TURLString in_url, slim_int in_method,
					 TPostData in_post_data, slim_opaque in_aux)
{
	if (THTTPChannel_IsReposting(in_channel)) {
		SLIM_ASSERT(((TBrowser *)in_aux) != slim_nil);
		return (TBrowser_PostPostDialog((TBrowser *)in_aux, in_channel, in_url, in_post_data) ?
				SLIM_E_WOULDBLOCK : SLIM_E_NOMEM);
	}

	return SLIM_E_OK;
}

/* authentication */

static slim_int
Browser_AuthCallback(THTTPChannel in_channel, slim_int in_target, slim_int in_type, slim_split_ss *in_challenge_ss,
						slim_split_ss *in_realm_ss, TURLString in_url,
						TFixedString in_host, slim_int in_port, slim_opaque in_aux)
{
	return (TBrowser_PostAuthDialog((TBrowser *)in_aux, 
				in_channel, in_target, in_type, in_challenge_ss, in_realm_ss, in_url, in_host, in_port) ?
			SLIM_E_OK : SLIM_E_NOMEM);
}

static void
Browser_OnDeleteHTTPChannelCallback(THTTPChannel channel, slim_opaque in_arg)
{
	TBrowser *self = (TBrowser *)in_arg;
	TBrowser_ZapHTTPChannelRelatedCommands(self, channel);
}

static void
Browser_SSLDeleteCallback(TSSL in_ssl, slim_opaque in_aux)
{
	TBrowser_ZapSSLRelatedCommands((TBrowser *)in_aux, in_ssl);
}
#endif /* SLIM_CONFIG_USE_HTTP */

SLIM_API slim_int
TBrowser_SerializeAuthInfo(TBrowser *self, slim_byte *out_buf, slim_int in_len, slim_byte *in_key)
{
	return THTTPAuthCache_Serialize(&TBrowser_HTTPStreamClass(self)->fAuthCache,
		out_buf, in_len, in_key);
}

SLIM_API slim_int
TBrowser_DeserializeAuthInfo(TBrowser *self, slim_byte *in_buf, slim_int in_len, slim_byte *in_key)
{
	return THTTPAuthCache_Deserialize(&TBrowser_HTTPStreamClass(self)->fAuthCache,
		in_buf, in_len, in_key);
}

SLIM_API void
TBrowser_ClearAuthCache(TBrowser *self)
{
	HTTPStream_ClearAuthCache(TBrowser_HTTPStreamClass(self));
}

SLIM_API slim_int
TBrowser_RegisterSSLSessionDB(TBrowser *self, TSSLSessionDB *in_db, TSSLSessionDB *out_old)
{
	return HTTPStream_RegisterSSLSessionDB(TBrowser_HTTPStreamClass(self), in_db, out_old);
}

SLIM_API void
TBrowser_ClearSSLSessionCache(TBrowser *self)
{
	HTTPStream_ClearSSLSessionCache(TBrowser_HTTPStreamClass(self));
}

SLIM_API void
TBrowser_ClearDNSCache(TBrowser *self)
{
	HTTPStream_ClearDNSCache(TBrowser_HTTPStreamClass(self));
}

SLIM_API void
TBrowser_ClearL1Cache(TBrowser *self)
{
	THTTPContentCache_ClearL1(TBrowser_Cache(self), slim_false /* clear unsticked entries */);
}

SLIM_API void
TBrowser_ClearL2Cache(TBrowser *self)
{
	THTTPContentCache_ClearL2(TBrowser_Cache(self), slim_false /* clear unsticked entries */);
}

SLIM_API slim_int
TBrowser_ChangeL2CacheDir(TBrowser *self, slim_char *in_name, slim_int in_len)
{
	return THTTPContentCache_ChangeL2CacheDir(TBrowser_Cache(self), in_name, in_len);
}


#ifdef SLIM_CONFIG_USE_HTTP
/* server cert */

static slim_bool
Browser_ServerCertConfirmCallback(TSSL in_ssl, slim_int in_verify_result, TCertList in_list, slim_opaque in_aux)
{
	return TBrowser_PostServerCertConfirmDialog((TBrowser *)in_aux, in_ssl, in_verify_result, in_list);
}

/* client cert */

static slim_bool
Browser_ClientCertSelectCallback(TSSL in_ssl, TClientCertList in_list, slim_opaque in_aux)
{
	return TBrowser_PostClientCertSelectDialog((TBrowser *)in_aux, in_ssl, in_list);
}

/* notify stream status */
static slim_bool
Browser_NotifyHTTPStreamStateCallback(THTTPStream in_stream, TURLString in_url, slim_int in_state, slim_opaque in_aux)
{
	TBrowser *browser;
	browser = (TBrowser *)in_aux;
	if (browser->fPref.fNotifyStreamState & 1 << in_state)
		return TBrowser_PostStreamState(browser, 1 << in_state, in_url);
	return slim_true;
}
#endif /* SLIM_CONFIG_USE_HTTP */

/* API */
static slim_int
Browser_HandleMultipartContent(TContentHandler_Callback *self, TContent in_content, TBrowserPane *in_pane)
{
	slim_int err, poll;
	TMIMEMPContent mpcont;
	TContent root_part;

	SLIM_UNINITIALIZE(root_part = slim_nil);

	if (!TContent_CheckDone(in_content)) {
		return SLIM_E_WOULDBLOCK;
	}
	mpcont = MIMEMPContent_New(&TBrowserPane_Browser(in_pane)->fMIMEMPContentClass, in_content);
	if(!mpcont)
		return SLIM_E_NOMEM;

	SLIM_LOG_FUNCENTER(TMIMEMPContent, Progress, mpcont, (""));
	poll = TMIMEMPContent_Progress(mpcont);
	SLIM_LOG_FUNCEXIT(("ret=%d", slimGetPollName(poll)));

	if(TContent_ContentType(in_content) != SLIM_MIME_MULTIPART_RELATED){
		err = TMIMEMPContent_Open1stPartAsRootContent(mpcont, in_content, &root_part);
	}else{
		TString header;
		slim_offlen val;
		slim_split_ss ss[4];
		slim_bool ok;

		header = TContent_HTTPHeader(in_content);
		SLIM_ASSERT(header);
		ok = TContent_FindHTTPHeaderByID(in_content, SLIM_TKID_HPHDR_Content_Type_, &val);
		SLIM_ASSERT(ok);
		SLIM_SPLIT_SS_SET(ss[0], TString_Lock(header) + val.off, val.len);
		ok = slim_inet_split_multipart_x(ss);
		SLIM_ASSERT(ok);

		if(ss[2].len > 0){
			TURLString uri;
			uri = URLString_NewCIDSS(ss[2].s, ss[2].len);
			if(!uri){
				err = SLIM_E_NOMEM;
			}else{
				err = TMIMEMPContent_OpenRootContentByURL(mpcont, in_content, uri, &root_part);
				if (err != SLIM_E_OK) {
					TContentRequest req;
					err = TContentRequest_I18NInitializeUS(&req, TContent_Class(in_content), TContent_By(in_content),
										   SLIM_CONTENT_METHOD_GET, slim_nil, uri, SLIM_CHARSET_US_ASCII, slim_nil);
					if (err == SLIM_E_OK) {
						err = TMultiContent_OpenContent((TMultiContent)mpcont, &req, &root_part);
						TContentRequest_Finalize(&req);
					}
				}
				TURLString_Delete(uri);
			}
		}else if(ss[1].len > 0){
			slim_int type;
			type = MIMEInfo_IDFindSS(TContent_MIMEInfoClass(in_content), ss[1].s, ss[1].len);
			if(type < 0){
				TContentSpec_SetErrorCode(TContent_ContentSpec(in_content), SLIM_CONTENT_E_BADMIMETYPE);
				err = SLIM_E_GENERIC;
			}else{
				err = TMIMEMPContent_OpenRootContentByMIMEType(mpcont, in_content, type, &root_part);
			}
		}else{
			/* When type parameter is missing, display the first part as root content */
			err = TMIMEMPContent_Open1stPartAsRootContent(mpcont, in_content, &root_part);
		}
		TString_Unlock(header);
	}

	TMultiContent_Close((TMultiContent)mpcont);
	if(err != SLIM_E_OK){
		return err;
	}

	TBrowserPane_ReplaceNextContent(in_pane, root_part, slim_false);
	return SLIM_E_WOULDBLOCK; /* to open real next content */
}

static slim_bool
ContentHandler_RegisterStandardHandlers(TBrowser *in_browser)
{
	slim_pix pix;

#ifdef SLIM_CONFIG_USE_TINYHTML
	pix = ContentHandler_NewInternalHandler(
		&in_browser->fContentHandlerClass, (TContentParserClass *)&in_browser->fHybridHTMLParserClass,
		&in_browser->fNetDocProcessorClass);
	if(!pix) return slim_false;
#else
	pix = ContentHandler_NewInternalHandler(
		&in_browser->fContentHandlerClass, (TContentParserClass *)&in_browser->fTextHTMLParserClass,
		&in_browser->fNetDocProcessorClass);
	if(!pix) return slim_false;
#endif
	if(!ContentHandler_SetHandler(&in_browser->fContentHandlerClass, SLIM_MIME_TEXT_HTML, pix, slim_nil))
		return slim_false;
	if(!ContentHandler_SetHandler(&in_browser->fContentHandlerClass, SLIM_MIME_APPLICATION_XHTML, pix, slim_nil))
		return slim_false;
	/* for XHTML Mobile Profile */
	if(!ContentHandler_SetHandler(&in_browser->fContentHandlerClass, SLIM_MIME_APPLICATION_VND_WAP_XHTML_XML, pix, slim_nil))
		return slim_false;

	pix = ContentHandler_NewInternalHandler(
		&in_browser->fContentHandlerClass, (TContentParserClass *)&in_browser->fPlasticTextParserClass,
		&in_browser->fNetDocProcessorClass);
	if(!pix) return slim_false;

	if(!ContentHandler_SetHandler(&in_browser->fContentHandlerClass, SLIM_MIME_TEXT_PLAIN, pix, slim_nil))
		return slim_false;

	pix = ContentHandler_NewInternalHandler(
		&in_browser->fContentHandlerClass, (TContentParserClass *)&in_browser->fViewerContentParserClass,
		&in_browser->fViewerContentProcessorClass);
	if(!pix) return slim_false;
	if(!ContentHandler_SetHandler(&in_browser->fContentHandlerClass, SLIM_MIME_APPLICATION_X_VIEWER_ROOT, pix, slim_nil))
		return slim_false;

	pix = ContentHandler_NewInternalHandler(
		&in_browser->fContentHandlerClass, (TContentParserClass *)&in_browser->fObjectAnyParserClass,
		&in_browser->fNetDocProcessorClass);
	if(!pix) return slim_false;

#ifdef SLIM_CONFIG_USE_GFX_IMAGE_GIF_DECODER
	if(!ContentHandler_SetHandler(&in_browser->fContentHandlerClass, SLIM_MIME_IMAGE_GIF, pix, slim_nil))
		return slim_false;
#endif 
#ifdef SLIM_CONFIG_USE_GFX_IMAGE_JPEG_DECODER
	if(!ContentHandler_SetHandler(&in_browser->fContentHandlerClass, SLIM_MIME_IMAGE_JPEG, pix, slim_nil))
		return slim_false;
#endif
#ifdef SLIM_CONFIG_USE_GFX_IMAGE_PNG_DECODER
	if(!ContentHandler_SetHandler(&in_browser->fContentHandlerClass, SLIM_MIME_IMAGE_PNG, pix, slim_nil))
		return slim_false;
#endif

#ifdef SLIM_CONFIG_USE_GIF
	if(!ContentHandler_SetHandler(&in_browser->fContentHandlerClass, SLIM_MIME_IMAGE_GIF, pix, slim_nil))
		return slim_false;
#endif
#ifdef SLIM_CONFIG_USE_JPEG
	if(!ContentHandler_SetHandler(&in_browser->fContentHandlerClass, SLIM_MIME_IMAGE_JPEG, pix, slim_nil))
		return slim_false;
#endif
#ifdef SLIM_CONFIG_USE_PNG
	if(!ContentHandler_SetHandler(&in_browser->fContentHandlerClass, SLIM_MIME_IMAGE_PNG, pix, slim_nil))
		return slim_false;
#endif
#ifdef SLIM_CONFIG_USE_MNG
	if(!ContentHandler_SetHandler(&in_browser->fContentHandlerClass, SLIM_MIME_VIDEO_X_MNG, pix, slim_nil))
		return slim_false;
#endif
#ifdef SLIM_CONFIG_USE_WBMP
	if(!ContentHandler_SetHandler(&in_browser->fContentHandlerClass, SLIM_MIME_IMAGE_WBMP, pix, slim_nil))
		return slim_false;
#endif
#ifdef SLIM_CONFIG_USE_BMP
	if(!ContentHandler_SetHandler(&in_browser->fContentHandlerClass, SLIM_MIME_IMAGE_BMP, pix, slim_nil))
		return slim_false;
#endif
#ifdef SLIM_CONFIG_USE_ICO
	if(!ContentHandler_SetHandler(&in_browser->fContentHandlerClass, SLIM_MIME_IMAGE_X_ICON, pix, slim_nil))
		return slim_false;
#endif

	/* for multipart */
	pix = ContentHandler_NewCallbackHandler(
		&in_browser->fContentHandlerClass, Browser_HandleMultipartContent, slim_nil, slim_nil);
	if(!pix) return slim_false;
	if(!ContentHandler_SetHandler(&in_browser->fContentHandlerClass, SLIM_MIME_MULTIPART_MIXED, pix, slim_nil))
		return slim_false;
	if(!ContentHandler_SetHandler(&in_browser->fContentHandlerClass, SLIM_MIME_MULTIPART_RELATED, pix, slim_nil))
		return slim_false;
	if(!ContentHandler_SetHandler(&in_browser->fContentHandlerClass, SLIM_MIME_MULTIPART_ALTERNATIVE, pix, slim_nil))
		return slim_false;
	if(!ContentHandler_SetHandler(&in_browser->fContentHandlerClass, SLIM_MIME_MESSAGE_RFC822, pix, slim_nil))
		return slim_false;

	return slim_true;
}


static slim_bool
TBrowser_InitSchemaStore(TBrowser *self)
{
	TxxMLSchema schema, *p;

	TxxMLSchemaStore_Initialize(&self->fSchemaStore);
	
	/* HTML */
	THTMLSchema_Initialize(&schema, SLIM_xxMLSCHEMA_HTML);
	p = TxxMLSchemaStore_RegisterSchema(&self->fSchemaStore, &schema);
	if (p == slim_nil)
		return slim_false;
	HTMLInfo_Register(&self->fSchemaStore, p);
	/* XHTML */
	TXHTMLSchema_Initialize(&schema, SLIM_xxMLSCHEMA_XHTML);
	p = TxxMLSchemaStore_RegisterSchema(&self->fSchemaStore, &schema);
	if (p == slim_nil)
		return slim_false;
	XHTMLInfo_Register(&self->fSchemaStore, p);
	/* xml: */
	TXMLSpecialAttrsSchema_Initialize(&schema, SLIM_xxMLSCHEMA_XML_SPECIAL_ATTRS);
	p = TxxMLSchemaStore_RegisterSchema(&self->fSchemaStore, &schema);
	if (p == slim_nil)
		return slim_false;
	XMLSpecialAttrsInfo_Register(&self->fSchemaStore, p);
	/* xmlns: */
	TXMLNSSchema_Initialize(&schema, SLIM_xxMLSCHEMA_XMLNS);
	p = TxxMLSchemaStore_RegisterSchema(&self->fSchemaStore, &schema);
	if (p == slim_nil)
		return slim_false;
	XMLNSInfo_Register(&self->fSchemaStore, p);

#ifdef SLIM_CONFIG_USE_FEED
	MetaInfo_Register(&self->fSchemaStore);
#endif
#ifdef SLIM_CONFIG_USE_RDF
	TRDFSchema_Initialize(&schema, SLIM_xxMLSCHEMA_RDF);
	p = TxxMLSchemaStore_RegisterSchema(&self->fSchemaStore, &schema);
	if (p == slim_nil)
		return slim_false;
	RDFInfo_Register(&self->fSchemaStore, p);
#endif
#ifdef SLIM_CONFIG_USE_RSS
	TRSSRDFSchema_Initialize(&schema, SLIM_xxMLSCHEMA_RSS_RDF);
	p = TxxMLSchemaStore_RegisterSchema(&self->fSchemaStore, &schema);
	if (p == slim_nil)
		return slim_false;
	RSSInfo_Register(&self->fSchemaStore, p);
	TRSSNonRDFSchema_Initialize(&schema, SLIM_xxMLSCHEMA_RSS_NONRDF);
	p = TxxMLSchemaStore_RegisterSchema(&self->fSchemaStore, &schema);
	if (p == slim_nil)
		return slim_false;
	RSSInfo_Register(&self->fSchemaStore, p);
	TDCSchema_Initialize(&schema, SLIM_xxMLSCHEMA_DUBLIN_CORE);
	p = TxxMLSchemaStore_RegisterSchema(&self->fSchemaStore, &schema);
	if (p == slim_nil)
		return slim_false;
	DCInfo_Register(&self->fSchemaStore, p);
	TSynSchema_Initialize(&schema, SLIM_xxMLSCHEMA_SYNDICATION);
	p = TxxMLSchemaStore_RegisterSchema(&self->fSchemaStore, &schema);
	if (p == slim_nil)
		return slim_false;
	SynInfo_Register(&self->fSchemaStore, p);
	TContSchema_Initialize(&schema, SLIM_xxMLSCHEMA_CONTENT);
	p = TxxMLSchemaStore_RegisterSchema(&self->fSchemaStore, &schema);
	if (p == slim_nil)
		return slim_false;
	ContInfo_Register(&self->fSchemaStore, p);
#endif
#ifdef SLIM_CONFIG_USE_ATOM
	TAtomSchema_Initialize(&schema, SLIM_xxMLSCHEMA_ATOM);
	p = TxxMLSchemaStore_RegisterSchema(&self->fSchemaStore, &schema);
	if (p == slim_nil)
		return slim_false;
	AtomInfo_Register(&self->fSchemaStore, p);
#endif
#ifdef SLIM_CONFIG_USE_SMIL
	TSMILSchema_Initialize(&schema, SLIM_xxMLSCHEMA_SMIL);
	p = TxxMLSchemaStore_RegisterSchema(&self->fSchemaStore, &schema);
	if (p == slim_nil)
		return slim_false;
	SMILInfo_Register(&self->fSchemaStore, p);
#endif	
#ifdef SLIM_CONFIG_USE_TINYHTML
	TTinyHTMLSchema_Initialize(&schema, SLIM_xxMLSCHEMA_TINYHTML);
	p = TxxMLSchemaStore_RegisterSchema(&self->fSchemaStore, &schema);
	if (p == slim_nil)
		return slim_false;
	TTinyXHTMLSchema_Initialize(&schema, SLIM_xxMLSCHEMA_TINYXHTML);
	p = TxxMLSchemaStore_RegisterSchema(&self->fSchemaStore, &schema);
	if (p == slim_nil)
		return slim_false;
#endif
	return slim_true;
}

static slim_int
TPageDepot_Default_OpenInclusion(TPageDepot *self, TContentRequest *in_req, slim_int in_incl_type, slim_int in_mimetype, slim_pix in_pix, TContent *out_content)
{
	slim_bool post_command;
	slim_int mask;
	TPageInclusion *incl;

	mask = TBrowserPane_QueryRequestInclMask(self->fPane);
	switch (in_incl_type) {
	case SLIM_PAGEINCL_TYPE_IMAGE:
		post_command = mask & SLIM_BRWIN_QUERY_REQINCL_IMAGE;
		break;
	case SLIM_PAGEINCL_TYPE_NSP_STREAM:
		post_command = mask & SLIM_BRWIN_QUERY_REQINCL_NSP_STREAM;
		break;
	case SLIM_PAGEINCL_TYPE_STYLESHEET:
		post_command = mask & SLIM_BRWIN_QUERY_REQINCL_EXT_CSS;
		break;
	case SLIM_PAGEINCL_TYPE_SCRIPT:
		post_command = mask & SLIM_BRWIN_QUERY_REQINCL_EXT_SCRIPT;
		break;
	case SLIM_PAGEINCL_TYPE_OBJECT:
		post_command = mask & SLIM_BRWIN_QUERY_REQINCL_OBJECT;
		break;
	default:
		post_command = slim_false;
		break;
	}
	if (!post_command)
		return Content_Open(self->fPane->fClass->fContentClass, in_req, out_content);
	*out_content = slim_nil;
	if (!TBrowser_PostRequestInclusion(self->fPane->fBrowserWindow->fApp,
		self->fPane, in_req, in_pix, in_incl_type, in_mimetype,
		&self->fInvokerInfo))
		return SLIM_E_NOMEM;

	incl = TPageDepot_LocateItem(self, in_pix);
	incl->fInclFlag |= SLIM_PAGEINCL_FLAG_WAIT_OPEN;
	TPageDepot_UnlocateItem(self, in_pix);
	return SLIM_E_OK;
}

static void
TBrowser_InitializeViewerMode(TBrowser *self)
{
	ViewerContentParser_Initialize(&self->fViewerContentParserClass,
		&self->fURLSchemeInfoClass, &self->fCDATAFormatterClass, &self->fContentDeterminerClass,
		&self->fSchemaStore, &self->fPref.fContentParserMaxStayTime);
	ViewerContentProcessor_Initialize(&self->fViewerContentProcessorClass);
	ViewerContentPageMaker_Initialize(&self->fViewerContentPageMakerClass);
	
	ViewerContentParser_RegisterParserClass(&self->fViewerContentParserClass, SLIM_MIME_TEXT_HTML, &self->fTextHTMLParserClass.fBase, sizeof(TTextHTMLParser), slim_nil);
	ViewerContentParser_RegisterParserClass(&self->fViewerContentParserClass, SLIM_MIME_TEXT_PLAIN, &self->fPlasticTextParserClass.fBase, sizeof(TPlasticTextParser), slim_nil);
	
}

static void
TBrowser_SetConnectCallback(TBrowser *self, TBrowser_ConnectCallback in_cb, slim_opaque in_aux)
{
	self->fConnectCallback = in_cb;
	self->fConnectCallbackAux = in_aux;
}

/* life and death */
SLIM_API slim_bool
TBrowser_StandardInitialize(TBrowser *self)
{
	slim_int random_seed;
	TNetDocClass *netdoc = &self->fNetDocClass;
	
#ifdef SLIM_CONFIG_USE_DRAWATONCE 
	self->fSyncCommandhandler = slim_nil; 
	self->fApp = slim_nil;
#endif
#ifdef SLIM_CONFIG_USE_JAVASCRIPT_EXT
	self->fStartJsExthandler = slim_nil;
#endif

	self->fBrowserFlag = SLIM_FLAG_NONE;
	self->fPaneHandleNextContent = slim_nil;

	TBrowser_InitPref(self);


	/* memory crysis type */
	self->fMemoryCrisisType = SLIM_BROWSER_MEMORYCRISIS_GENERIC;

	/* data arena */
	if (!TDataArena_Initialize(&self->fDataArena))
		return slim_false;

	/* local param */
	self->fLocalParamRoot = TBrowser_NewLocalParamRoot(self);
	if(!self->fLocalParamRoot)
		return slim_false;

	/* Event param */
	self->fEventParamList = TDataArena_NewItem(&self->fDataArena, 1);
	if (self->fEventParamList == slim_pix_nil)
		return slim_false;

	/* I18N */
	I18NConverter_Initialize(&self->fI18NConverterClass, SLIM_I18N_LANGSET_JAPANESE);

	/* MIMEInfo */
	if (!MIMEInfo_Initialize(&self->fMIMEInfoClass, &self->fDataArena))
		return slim_false;
	if (!URLSchemeInfo_Initialize(&self->fURLSchemeInfoClass, &self->fDataArena))
		return slim_false;

	if(!ContentHandler_Initialize(&self->fContentHandlerClass, &self->fDataArena, &self->fMIMEInfoClass, self))
		return slim_false;
	ContentDeterminer_Initialize(&self->fContentDeterminerClass, &self->fI18NConverterClass, &self->fMIMEInfoClass);
	self->fContentDeterminerClass.fGuessText = TContentDeterminer_Standard_GuessText;
	self->fContentDeterminerClass.fDetectCharSet = TContentDeterminer_Standard_DetectCharSet;

	ContentDeterminer_SetDefaultCharSetGuessParam(&self->fContentDeterminerClass, SLIM_CHARSET_UNKNOWN, SLIM_I18N_LANGSET_JAPANESE);

	/* SSL */
	random_seed = slimGetTickCountPeer();
	if (!SSL_Initialize(&self->fSSLClass, random_seed))
		return slim_false;

	/* contents, channels */
	if (!Content_Initialize(&self->fContentClass, Browser_ContentNotifyCallback, (slim_opaque)self,
			&self->fMIMEInfoClass, &self->fURLSchemeInfoClass))
		return slim_false;
	Content_SetDeterminerClass(&self->fContentClass, &self->fContentDeterminerClass);

	if (!HTTPChannel_Initialize(&self->fHTTPChannelClass, &self->fMIMEInfoClass, &self->fURLSchemeInfoClass))
		return slim_false;
	HTTPChannel_SetContentClass(&self->fHTTPChannelClass, &self->fContentClass);
	if (!FilepChannel_Initialize(&self->fFilepChannelClass, &self->fMIMEInfoClass, &self->fURLSchemeInfoClass))
		return slim_false;
	if(!AboutChannel_Initialize(&self->fAboutChannelClass, &self->fMIMEInfoClass, &self->fURLSchemeInfoClass))
		return slim_false;

#ifdef SLIM_CONFIG_USE_PICTP	
	if (!PictpChannel_Initialize(&self->fPictpChannelClass, slim_nil, slim_nil, &self->fMIMEInfoClass, &self->fURLSchemeInfoClass))
		return slim_false;
#endif
#ifdef SLIM_CONFIG_USE_DATAP	
	if (!DatapChannel_Initialize(&self->fDatapChannelClass, &self->fMIMEInfoClass, &self->fURLSchemeInfoClass))
		return slim_false;
#endif
#ifdef SLIM_CONFIG_USE_DVB_SCHEME
	if (!DVBChannel_Initialize(&self->fDVBChannelClass, &self->fMIMEInfoClass, &self->fURLSchemeInfoClass))
		return slim_false;
#endif

	HTTPChannel_SetRedirectCallback(TBrowser_HTTPChannelClass(self), Browser_RedirectCallback, (slim_opaque)self);
	HTTPChannel_SetAuthCallback(TBrowser_HTTPChannelClass(self), Browser_AuthCallback, (slim_opaque)self);
	HTTPChannel_SetOnDeleteCallback(TBrowser_HTTPChannelClass(self), Browser_OnDeleteHTTPChannelCallback, (slim_opaque)self); 

	/* concrete MultiContent classes */
	MultiContentChannel_Initialize(&self->fMultiContentChannelClass, &self->fMIMEInfoClass, &self->fURLSchemeInfoClass);
	MIMEMPContent_Initialize(&self->fMIMEMPContentClass, &self->fContentClass, &self->fDataArena, &self->fMultiContentChannelClass);
	UserContent_Initialize(&self->fUserContentClass, &self->fContentClass, &self->fDataArena, &self->fMultiContentChannelClass);

#ifdef SLIM_CONFIG_USE_PAGESAVE
	BrowserPageSaveInfo_Initialize(&self->fPageSaveInfoClass, &self->fDataArena, &self->fURLSchemeInfoClass, &self->fMIMEInfoClass);
	PageSaveContent_Initialize(&self->fPageSaveContentClass, &self->fPageSaveInfoClass, &self->fContentClass, &self->fDataArena, &self->fMultiContentChannelClass);
	self->fSavedPageDataFeeder = slim_nil;
#endif /* SLIM_CONFIG_USE_PAGESAVE */

#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
	/* virus check */
	self->fVirusCheckerFactory = slim_nil;
#endif /* SLIM_CONFIG_USE_VIRUSCHECKER */

#ifdef SLIM_CONFIG_USE_HTTP
	/* HTTP stream */
	HTTPStream_RegisterSSLClass(TBrowser_HTTPStreamClass(self), &self->fSSLClass);
	HTTPStream_SetNotifyStateProc(TBrowser_HTTPStreamClass(self), Browser_NotifyHTTPStreamStateCallback, (slim_opaque)self);
	HTTPStream_SetWakeUpCallback(TBrowser_HTTPStreamClass(self), (HTTPStreamWakeUpCallbackProc)TBrowser_WakeUpApplication, (slim_opaque)self);
	HTTPStream_SetSSLDeleteCallback(TBrowser_HTTPStreamClass(self), Browser_SSLDeleteCallback, (slim_opaque)self);
#endif /* SLIM_CONFIG_USE_HTTP */

#ifdef SLIM_CONFIG_USE_XML
	/* xml reader */
	XMLTokenizer_Initialize(&self->fXMLTokenizerClass);
	TextXMLReader_Initialize(&self->fTextXMLReaderClass, &self->fXMLTokenizerClass);
	WBXMLTokenizer_Initialize(&self->fWBXMLTokenizerClass);
	BinaryXMLReader_Initialize(&self->fBinaryXMLReaderClass, &self->fWBXMLTokenizerClass);
#endif /* SLIM_CONFIG_USE_XML */

	TBrowser_InitSchemaStore(self);

	/* outline, NetDoc, parsers, processors */
	PageOutline_Initialize(&self->fPageOutlineClass, &self->fSchemaStore);
	NetDoc_Initialize(netdoc, &self->fNetDoc[0], SLIM_ARRAYSIZE(self->fNetDoc),
		self, &self->fPageOutlineClass, &self->fContentClass, &self->fContentDeterminerClass);
	NetDocChain_Initialize(&self->fNetDocChainClass, netdoc);

	CDATAFormatter_Initialize(&self->fCDATAFormatterClass, &self->fI18NConverterClass);

	HTMLTokenizer_Initialize(&self->fHTMLTokenizerClass);
	TextHTMLParser_Initialize(&self->fTextHTMLParserClass, &self->fURLSchemeInfoClass,
		&self->fCDATAFormatterClass, &self->fContentDeterminerClass, &self->fSchemaStore,
		&self->fPref.fContentParserMaxStayTime, &self->fHTMLTokenizerClass);
	self->fTextHTMLParserClass.fFlag |= SLIM_HTML_PARSER_CLASS_FLAG_ALLOW_XHTML;
	self->fTextHTMLParserClass.fFlag |= SLIM_HTML_PARSER_CLASS_FLAG_USE_NAMESPACE;

	/* text/plain */
	if(!PlasticTextParser_Initialize(&self->fPlasticTextParserClass,
		&self->fURLSchemeInfoClass, &self->fCDATAFormatterClass, &self->fContentDeterminerClass,
		&self->fSchemaStore, &self->fPref.fContentParserMaxStayTime))
		return slim_false;
		
	ObjectAnyParser_Initialize(&self->fObjectAnyParserClass, &self->fURLSchemeInfoClass,
		&self->fCDATAFormatterClass, &self->fContentDeterminerClass, &self->fSchemaStore,
		&self->fPref.fContentParserMaxStayTime, &self->fHTMLTokenizerClass);
	self->fNetDocProcessorClass.fStartProc = HTMLPageMaker_NotifyStart;
	self->fNetDocProcessorClass.fItemSizeProc = HTMLPageMaker_ItemSize;

	TBrowser_InitializeViewerMode(self);

#ifdef SLIM_CONFIG_USE_TINYHTML
	self->fBrowsingMode = SLIM_BROWSER_FULL_BROWSING_MODE;
	TinyHTMLParser_Initialize(&self->fTinyHTMLParserClass, &self->fURLSchemeInfoClass,
		&self->fCDATAFormatterClass, &self->fContentDeterminerClass, &self->fSchemaStore,
		&self->fPref.fContentParserMaxStayTime, &self->fHTMLTokenizerClass);
	self->fTinyHTMLParserClass.fBase.fFlag |= SLIM_HTML_PARSER_CLASS_FLAG_ALLOW_XHTML;
	self->fTinyHTMLParserClass.fBase.fFlag |= SLIM_HTML_PARSER_CLASS_FLAG_USE_NAMESPACE;
	HybridHTMLParser_Initialize(&self->fHybridHTMLParserClass, &self->fURLSchemeInfoClass,
		&self->fCDATAFormatterClass, &self->fContentDeterminerClass, &self->fSchemaStore,
		&self->fPref.fContentParserMaxStayTime, &self->fTextHTMLParserClass, &self->fTinyHTMLParserClass);
#endif

	if(!ContentHandler_RegisterStandardHandlers(self))
		return slim_false;

	self->fPageDepotClass.fOpenInclusion = TPageDepot_Default_OpenInclusion;

	/* CSS, page */
	HTMLPageMaker_Initialize(&self->fHTMLPageMakerClass, slim_nil);
	PageDepot_Initialize(&self->fPageDepotClass, &self->fI18NConverterClass, TCSSParser_ParseProperty);
	PageDepot_EnableImageDefaultAlt(&self->fPageDepotClass, self->fPref.fEnableImageDefaultAlt);
	PageEditor_Initialize(&self->fPageEditorClass);
	PageLayout_Initialize(&self->fPageLayoutClass);
	self->fPageEditorClass.fNSPlugin = &self->fNSPlugin;

#ifdef SLIM_CONFIG_DOM
	{
		PageDepotScriptEngine_SetJavaScriptEngine(&self->fJavaScriptClass, self);
		PageDepot_RegisterScriptEngine(&self->fPageDepotClass, &self->fJavaScriptClass, &self->fNSPlugin);
		self->fHTMLPageMakerClass.fBase.fNotifyChangeContentProc = DOMBind_PageMakerNotifyChangeContent;
	}
#endif	

	/* image decoders */
#ifdef SLIM_CONFIG_USE_GIF
	GIFDecoder_Initialize(&self->fGIFDecoderClass);
	if (!PageDepot_RegisterDecoder(&self->fPageDepotClass, SLIM_MIME_IMAGE_GIF, &self->fGIFDecoderClass.fBase))
		return slim_false;
#endif
#ifdef SLIM_CONFIG_USE_GFX_IMAGE_GIF_DECODER
	GFXGIFDecoder_Initialize(&self->fGFXGIFDecoderClass);
	if (!PageDepot_RegisterDecoder(&self->fPageDepotClass, SLIM_MIME_IMAGE_GIF, &self->fGFXGIFDecoderClass.fBase))
		return slim_false;
#endif /* SLIM_CONFIG_USE_GFX_IMAGE_GIF_DECODER */
#ifdef SLIM_CONFIG_USE_JPEG
	IJGJPEGDecoder_Initialize(&self->fIJGJPEGDecoderClass);
	if (!PageDepot_RegisterDecoder(&self->fPageDepotClass, SLIM_MIME_IMAGE_JPEG, &self->fIJGJPEGDecoderClass.fBase))
		return slim_false;
#endif
#ifdef SLIM_CONFIG_USE_GFX_IMAGE_JPEG_DECODER
	GFXJPEGDecoder_Initialize(&self->fGFXJPEGDecoderClass);
	if (!PageDepot_RegisterDecoder(&self->fPageDepotClass, SLIM_MIME_IMAGE_JPEG, &self->fGFXJPEGDecoderClass.fBase))
		return slim_false;
#endif /* SLIM_CONFIG_USE_GFX_IMAGE_JPEG_DECODER */
#ifdef SLIM_CONFIG_USE_PNG
		LIBPNGDecoder_Initialize(&self->fLIBPNGDecoderClass);
		if (!PageDepot_RegisterDecoder(&self->fPageDepotClass, SLIM_MIME_IMAGE_PNG, &self->fLIBPNGDecoderClass.fBase))
		return slim_false;
#endif
#ifdef SLIM_CONFIG_USE_GFX_IMAGE_PNG_DECODER
		GFXPNGDecoder_Initialize(&self->fGFXPNGDecoderClass);
		if (!PageDepot_RegisterDecoder(&self->fPageDepotClass, SLIM_MIME_IMAGE_PNG, &self->fGFXPNGDecoderClass.fBase))
			return slim_false;
#endif /* SLIM_CONFIG_USE_GFX_IMAGE_PNG_DECODER */
#ifdef SLIM_CONFIG_USE_MNG
		MNGDecoder_Initialize(&self->fMNGDecoderClass, &self->fLIBPNGDecoderClass, &self->fIJGJPEGDecoderClass);
		if (!PageDepot_RegisterDecoder(&self->fPageDepotClass, SLIM_MIME_VIDEO_X_MNG, &self->fMNGDecoderClass.fBase))
		return slim_false;
#endif

#ifdef SLIM_CONFIG_USE_WBMP
	WBMPDecoder_Initialize(&self->fWBMPDecoderClass);
	if (!PageDepot_RegisterDecoder(&self->fPageDepotClass, SLIM_MIME_IMAGE_WBMP, &self->fWBMPDecoderClass.fBase))
		return slim_false;
#endif
#ifdef SLIM_CONFIG_USE_BMP
	BMPDecoder_Initialize(&self->fBMPDecoderClass);
	if (!PageDepot_RegisterDecoder(&self->fPageDepotClass, SLIM_MIME_IMAGE_BMP, &self->fBMPDecoderClass.fBase))
		return slim_false;
#endif
#ifdef SLIM_CONFIG_USE_ICO
	ICODecoder_Initialize(&self->fICODecoderClass);
	if (!PageDepot_RegisterDecoder(&self->fPageDepotClass, SLIM_MIME_IMAGE_X_ICON, &self->fICODecoderClass.fBase))
		return slim_false;
#endif

	/* browser */
	BrowserPane_Initialize(&self->fBrowserPaneClass, self, &self->fBrowserPane[0],
							 &self->fContentClass, &self->fNetDocChainClass, &self->fPageLayoutClass,
							 &self->fPageEditorClass);
	self->fBrowserPaneClass.fPageDepotClass = &self->fPageDepotClass;

	BrowserHistory_Initialize(&self->fBrowserHistoryClass, slim_nil);
	BrowserVisit_Initialize(&self->fBrowserVisitClass);
	if (!BrowserWindow_Initialize(&self->fBrowserWindowClass, &self->fBrowserPaneClass,
									&self->fBrowserHistoryClass, &self->fBrowserVisitClass))
		return slim_false;
	self->fPanes = 0;

	/* ViewerWindow */
	if (!ViewerWindow_Initialize(&self->fViewerWindowClass, &self->fBrowserPaneClass,
									&self->fBrowserHistoryClass, &self->fBrowserVisitClass))
		return slim_false;
	ViewerContent_Initialize(&self->fViewerContentClass, &self->fContentClass, &self->fDataArena, &self->fMultiContentChannelClass);

	/* plugin */
	if (!NSPlugin_Initialize(&self->fNSPlugin, self))
		return slim_false;

	/* helper application */
	if (!THelperApp_Initialize(&self->fHelperApp, self))
		return slim_false;

	/* expired content string */
	self->fExpiredContentString = String_NewCS(SLIM_BROWSER_EXPIRED_CONTENT_STRING);
	if (self->fExpiredContentString == slim_nil)
		return slim_false;

	/* command queue */
	if(!TBrowserCommandQueue_Initialize(&self->fCommandQueue, self))
		return slim_false;

#ifdef SLIM_CONFIG_USE_FEED
	MetaPageMaker_InitNetDocProcessor(&self->fMetaProcessorClass);
	MetaPageMaker_Initialize(&self->fMetaPageMakerClass);
#endif
#ifdef SLIM_CONFIG_USE_RSS
	{
		slim_pix pix;

		RSSTransformer_InitNetDocProcessor(&self->fRSSProcessorClass);
		RSSTransformer_Initialize(&self->fRSSTransformerClass, &self->fURLSchemeInfoClass,
			&self->fCDATAFormatterClass, &self->fContentDeterminerClass, &self->fSchemaStore,
			&self->fPref.fContentParserMaxStayTime);
		self->fRSSTransformationEvaluator.fContentParserClass = &self->fRSSTransformerClass.fBase;
		self->fRSSTransformationEvaluator.fNetDocProcessorClass = &self->fMetaProcessorClass;

#ifdef SLIM_CONFIG_USE_RDF
		RDFParser_Initialize(&self->fRDFParserClass, &self->fURLSchemeInfoClass,
			&self->fCDATAFormatterClass, &self->fContentDeterminerClass, &self->fSchemaStore,
			&self->fPref.fContentParserMaxStayTime, &self->fTextXMLReaderClass);
		pix = ContentHandler_NewInternalHandler(
			&self->fContentHandlerClass, (TContentParserClass *)&self->fRDFParserClass,
			&self->fRSSProcessorClass);
		if (pix == slim_pix_nil)
			return slim_false;
		if (!ContentHandler_SetHandler(&self->fContentHandlerClass, SLIM_MIME_APPLICATION_RDF, pix, slim_nil))
			return slim_false;
#endif
		RSSParser_Initialize(&self->fRSSParserClass, &self->fURLSchemeInfoClass,
			&self->fCDATAFormatterClass, &self->fContentDeterminerClass, &self->fSchemaStore,
			&self->fPref.fContentParserMaxStayTime, &self->fTextXMLReaderClass);
		pix = ContentHandler_NewInternalHandler(
			&self->fContentHandlerClass, (TContentParserClass *)&self->fRSSParserClass,
			&self->fRSSProcessorClass);
		if (pix == slim_pix_nil)
			return slim_false;
		if (!ContentHandler_SetHandler(&self->fContentHandlerClass, SLIM_MIME_APPLICATION_RSS, pix, slim_nil))
			return slim_false;
	}
#endif
#ifdef SLIM_CONFIG_USE_ATOM
	{
		slim_pix pix;

		AtomTransformer_InitNetDocProcessor(&self->fAtomProcessorClass);
		AtomTransformer_Initialize(&self->fAtomTransformerClass, &self->fURLSchemeInfoClass,
			&self->fCDATAFormatterClass, &self->fContentDeterminerClass, &self->fSchemaStore,
			&self->fPref.fContentParserMaxStayTime);
		self->fAtomTransformationEvaluator.fContentParserClass = &self->fAtomTransformerClass.fBase;
		self->fAtomTransformationEvaluator.fNetDocProcessorClass = &self->fMetaProcessorClass;

		AtomParser_Initialize(&self->fAtomParserClass, &self->fURLSchemeInfoClass,
			&self->fCDATAFormatterClass, &self->fContentDeterminerClass, &self->fSchemaStore,
			&self->fPref.fContentParserMaxStayTime, &self->fTextXMLReaderClass);
		pix = ContentHandler_NewInternalHandler(
			&self->fContentHandlerClass, (TContentParserClass *)&self->fAtomParserClass,
			&self->fAtomProcessorClass);
		if (pix == slim_pix_nil)
			return slim_false;
		if (!ContentHandler_SetHandler(&self->fContentHandlerClass, SLIM_MIME_APPLICATION_ATOM, pix, slim_nil))
			return slim_false;
	}
#endif

#ifdef SLIM_CONFIG_USE_SMIL
	{
		slim_pix pix;
		self->fBrowserStop = slim_false;
		SMILParser_Initialize(&self->fSMILParserClass, &self->fURLSchemeInfoClass,
			&self->fCDATAFormatterClass, &self->fContentDeterminerClass, &self->fSchemaStore,
			&self->fPref.fContentParserMaxStayTime, &self->fTextXMLReaderClass);
		SMILPageMaker_InitNetDocProcessor( &self->fSMILProcessorClass );
		SMILPageMaker_Initialize(&self->fSMILPageMakerClass);
		pix = ContentHandler_NewInternalHandler(
			&self->fContentHandlerClass, (TContentParserClass *)&self->fSMILParserClass,
			&self->fSMILProcessorClass);
		if(!pix) return slim_false;
		if(!ContentHandler_SetHandler(&self->fContentHandlerClass, SLIM_MIME_TEXT_SMIL, pix, slim_nil))
			return slim_false;
	}
#endif

	/* aws */
	TBrowser_NullBrowserInit(self);

#ifdef SLIM_CONFIG_USE_PAGESAVE_CACHE
	if(!TPageSaveCache_Initialize(&self->fPageSaveCache, &self->fPageSaveInfoClass, &self->fContentClass))
		return slim_false;
	TPageSaveCache_SetHTTPChannelClass(&self->fPageSaveCache, &self->fHTTPChannelClass);
	TPageSaveCache_InitContentSpecFactory(&self->fPageSaveCache, &self->fContentClass, &self->fPgSvCchSpecFactory);
	Content_SetContentSpecFactory(&self->fContentClass, &self->fPgSvCchSpecFactory);
#endif

#ifdef SLIM_CONFIG_USE_USERSCRIPT
	/* UserScript */
	TUserScriptManager_Initialize(&self->fUserScriptManager, self);
#endif
	/* progress */
	self->fWakeUpCallback = slim_nil;
	self->fWakeUpCallbackAux = slim_nil;
#ifdef SLIM_CONFIG_DEBUG
	self->fDebugProgressMaxStayTime = 0;
	self->fDebugPaintMaxStayTime = 0;
	self->fDebugProgressFrequency = 0;
#endif

	/* memory crisis */
	SLIM_FROM_PUSH(SLIM_BROWSER_FROM_BROWSER);
	self->fMemoryCrisisReserve = slim_handle_alloc(SLIM_CONFIG_BROWSER_MEMORY_CRISIS_RESERVE);
	SLIM_FROM_POP();
	if (self->fMemoryCrisisReserve == slim_nil)
		return slim_false;

	TBrowser_SetDefaultPref(self);

	/* memory callback */
#ifdef SLIM_CONFIG_DOM
#ifdef SLIM_CONFIG_RECOVER_MEMORYCRISIS_FROMJSGC
	slim_memory_set_new_handler(self->fJavaScriptClass.fRecoverMemoryCrisis, (slim_opaque)&self->fJavaScriptClass);
#endif
#endif
#if (!defined MEMORY_CRISIS_STB_PATCHES) || (!defined WIN32)
#ifdef STB_CONFIG_USE_ALT_MEMORY_CUSTOM_HANDLER
	slim_memory_set_new_handler(slimMemoryAltMemoryCrisisHandler, (slim_opaque)self);
#else
	slim_memory_set_new_handler(Browser_MemoryCrisis, (slim_opaque)self);
#endif /*STB_CONFIG_USE_ALT_MEMORY_CUSTOM_HANDLER*/
#endif

	self->fLastAllProgressTick = SLIM_INT_MIN;
	TBrowser_SetConnectCallback(self, slim_nil, slim_nil);
	self->fCurrentProcessingWindow = slim_nil;

	/* progress log */
#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
	if (!Log_Initialize()) {
		return slim_false;
	}
#endif

	return slim_true;
}

static void
ContentHub_Finalize(TBrowser *in_browser)
{
	ContentDeterminer_Finalize(&in_browser->fContentDeterminerClass);
	ContentHandler_Finalize(&in_browser->fContentHandlerClass);
}

SLIM_API void
TBrowser_StandardFinalize(TBrowser *self)
{
	PageDepot_NotifyFinalize(&self->fPageDepotClass);

	/* finalize in reverse order */

	/* progress log */
#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
	Log_Finalize();
#endif

	/* memory callback */
#ifdef SLIM_CONFIG_DOM
#ifdef SLIM_CONFIG_RECOVER_MEMORYCRISIS_FROMJSGC
	slim_memory_clear_new_handler(self->fJavaScriptClass.fRecoverMemoryCrisis, (slim_opaque)&self->fJavaScriptClass);
#endif
#endif
#ifndef MEMORY_CRISIS_STB_PATCHES
#ifdef STB_CONFIG_USE_ALT_MEMORY_CUSTOM_HANDLER
	slim_memory_clear_new_handler(slimMemoryAltMemoryCrisisHandler, (slim_opaque)self);
#else
	slim_memory_clear_new_handler(Browser_MemoryCrisis, (slim_opaque)self);
#endif	
#endif


	
	/* memory crisis */
	if (self->fMemoryCrisisReserve)
		slim_handle_free(self->fMemoryCrisisReserve);

	/* expired content string */
	if (self->fExpiredContentString != slim_nil)
		TString_Delete(self->fExpiredContentString);

#ifdef SLIM_CONFIG_USE_USERSCRIPT
	/* UserScript */
	TUserScriptManager_Finalize(&self->fUserScriptManager);
#endif
	/* aws */
	TBrowser_NullBrowserFin(self);
	
	/* command queue */
	TBrowserCommandQueue_Finalize(&self->fCommandQueue);

	/* helper application */
	THelperApp_Finalize(&self->fHelperApp);

	/* plugin */
	NSPlugin_Finalize(&self->fNSPlugin);

	/* viewer */
	ViewerWindow_Finalize(&self->fViewerWindowClass);
	ViewerContent_Finalize(&self->fViewerContentClass);

	/* browser */
	BrowserWindow_Finalize(&self->fBrowserWindowClass);
	BrowserVisit_Finalize(&self->fBrowserVisitClass);
	BrowserHistory_Finalize(&self->fBrowserHistoryClass);
	BrowserPane_Finalize(&self->fBrowserPaneClass);

	/* image decoders */
#ifdef SLIM_CONFIG_USE_GIF
	GIFDecoder_Finalize(&self->fGIFDecoderClass);
#endif
#ifdef SLIM_CONFIG_USE_GFX_IMAGE_GIF_DECODER
	GFXGIFDecoder_Finalize(&self->fGFXGIFDecoderClass);
#endif /* SLIM_CONFIG_USE_GFX_IMAGE_GIF_DECODER */
#ifdef SLIM_CONFIG_USE_JPEG
	IJGJPEGDecoder_Finalize(&self->fIJGJPEGDecoderClass);
#endif
#ifdef SLIM_CONFIG_USE_GFX_IMAGE_JPEG_DECODER
	GFXJPEGDecoder_Finalize(&self->fGFXJPEGDecoderClass);
#endif /* SLIM_CONFIG_USE_GFX_IMAGE_JPEG_DECODER */
#ifdef SLIM_CONFIG_USE_PNG
	LIBPNGDecoder_Finalize(&self->fLIBPNGDecoderClass);
#endif
#ifdef SLIM_CONFIG_USE_GFX_IMAGE_PNG_DECODER
	GFXPNGDecoder_Finalize(&self->fGFXPNGDecoderClass);
#endif /* SLIM_CONFIG_USE_GFX_IMAGE_PNG_DECODER */
#ifdef SLIM_CONFIG_USE_MNG
	MNGDecoder_Finalize(&self->fMNGDecoderClass);
#endif
#ifdef SLIM_CONFIG_USE_WBMP
	WBMPDecoder_Finalize(&self->fWBMPDecoderClass);
#endif
#ifdef SLIM_CONFIG_USE_BMP
	BMPDecoder_Finalize(&self->fBMPDecoderClass);
#endif
#ifdef SLIM_CONFIG_USE_ICO
	ICODecoder_Finalize(&self->fICODecoderClass);
#endif

#ifdef SLIM_CONFIG_USE_TINYHTML
	HybridHTMLParser_Finalize(&self->fHybridHTMLParserClass);
	TinyHTMLParser_Finalize(&self->fTinyHTMLParserClass);
#endif

	/* page */
	PageLayout_Finalize(&self->fPageLayoutClass);
	PageDepot_Finalize(&self->fPageDepotClass);
	HTMLPageMaker_Finalize(&self->fHTMLPageMakerClass);
#ifdef SLIM_CONFIG_USE_FEED
	MetaPageMaker_Finalize(&self->fMetaPageMakerClass);
#endif
	ViewerContentPageMaker_Finalize(&self->fViewerContentPageMakerClass);

	/* outline, NetDoc, parsers, processors */
	ObjectAnyParser_Finalize(&self->fObjectAnyParserClass);
	TextHTMLParser_Finalize(&self->fTextHTMLParserClass);
	PlasticTextParser_Finalize(&self->fPlasticTextParserClass);
#ifdef SLIM_CONFIG_USE_RSS
#ifdef SLIM_CONFIG_USE_RDF
	RDFParser_Finalize(&self->fRDFParserClass);
#endif
	RSSParser_Finalize(&self->fRSSParserClass);
#endif
#ifdef SLIM_CONFIG_USE_ATOM
	AtomTransformer_Finalize(&self->fAtomTransformerClass);
	AtomParser_Finalize(&self->fAtomParserClass);
#endif
	ViewerContentParser_Finalize(&self->fViewerContentParserClass);
#ifdef SLIM_CONFIG_USE_SMIL
	SMILParser_Finalize(&self->fSMILParserClass);
#endif
	I18NConverter_Finalize(&self->fI18NConverterClass);

	NetDocChain_Finalize(&self->fNetDocChainClass);
	NetDoc_Finalize(&self->fNetDocClass);
	PageOutline_Finalize(&self->fPageOutlineClass);

#ifdef SLIM_CONFIG_USE_XML
	BinaryXMLReader_Finalize(&self->fBinaryXMLReaderClass);
	WBXMLTokenizer_Finalize(&self->fWBXMLTokenizerClass);
	TextXMLReader_Finalize(&self->fTextXMLReaderClass);
	XMLTokenizer_Finalize(&self->fXMLTokenizerClass);
#endif /* SLIM_CONFIG_USE_XML */

	/* MultiContent implementers */
	MIMEMPContent_Finalize(&self->fMIMEMPContentClass);
	UserContent_Finalize(&self->fUserContentClass);

#ifdef SLIM_CONFIG_USE_PAGESAVE
	PageSaveContent_Finalize(&self->fPageSaveContentClass);
	BrowserPageSaveInfo_Finalize(&self->fPageSaveInfoClass);
#endif /* SLIM_CONFIG_USE_PAGESAVE */
#ifdef SLIM_CONFIG_USE_PAGESAVE_CACHE
	TPageSaveCache_Finalize(&self->fPageSaveCache);
	Content_SetContentSpecFactory(&self->fContentClass, slim_nil);
#endif
	MultiContentChannel_Finalize(&self->fMultiContentChannelClass);

	/* contents, channels */
	AboutChannel_Finalize(&self->fAboutChannelClass);
	FilepChannel_Finalize(&self->fFilepChannelClass);
	HTTPChannel_Finalize(&self->fHTTPChannelClass);
	Content_Finalize(&self->fContentClass);

#ifdef SLIM_CONFIG_USE_DVB_SCHEME
	DVBChannel_Finalize(&self->fDVBChannelClass);
#endif

	/* SSL */
	SSL_Finalize(&self->fSSLClass);

	ContentHub_Finalize(self);

	/* MIMEInfo */
	URLSchemeInfo_Finalize(&self->fURLSchemeInfoClass);
	MIMEInfo_Finalize(&self->fMIMEInfoClass);

	/* local param */
	TBrowser_ClearLocalParams(self);
	TBrowser_DeleteLocalParamRoot(self, self->fLocalParamRoot);

	/* data arena */
	TDataArena_Finalize(&self->fDataArena);

	TBrowser_FinPref(self);
}

SLIM_API slim_bool
TBrowser_ExtSSL_StandardInitialize(TBrowser *self, TSSLClass *in_extern_ssl_class)
{
	if (!TBrowser_StandardInitialize(self))
		return slim_false;

#ifdef SLIM_CONFIG_USE_HTTP
	HTTPStream_RegisterSSLClass(TBrowser_HTTPStreamClass(self), in_extern_ssl_class);
	HTTPStream_SetSSLDeleteCallback(TBrowser_HTTPStreamClass(self), Browser_SSLDeleteCallback, (slim_opaque)self);
#endif /* SLIM_CONFIG_USE_HTTP */
	return slim_true;
}

SLIM_API void
TBrowser_ExtSSL_StandardFinalize(TBrowser *self)
{
#ifdef SLIM_CONFIG_USE_SSL
	TSSLClass *ssl_class;

	ssl_class = TBrowser_SSLClass(self);

	SSL_SetServerCertConfirmProc(ssl_class, slim_nil, (slim_opaque)slim_nil);
	SSL_SetClientCertSelectProc(ssl_class, slim_nil, (slim_opaque)slim_nil);
	SSL_SetPrivateKeyEncryptProc(ssl_class, slim_nil, (slim_opaque)slim_nil);
	SSL_SetDeleteCallback(ssl_class, slim_nil, (slim_opaque)slim_nil);
#endif

	TBrowser_StandardFinalize(self);
}


SLIM_API slim_bool
TBrowser_SP_Initialize(TBrowser *self, THTMLPageMakerStylePref *in_pref)
{
	return slim_true;
}

SLIM_API void
TBrowser_SP_Finalize(TBrowser *self)
{
}

#ifdef SLIM_CONFIG_USE_HTTP
SLIM_API void
TBrowser_RegisterTCPInterface(TBrowser *self, TTCPSocketClass *in_tcp_class)
{
	HTTPStream_RegisterTCPInterface(TBrowser_HTTPStreamClass(self), in_tcp_class);
}

SLIM_API void
TBrowser_RegisterSSLInterface(TBrowser *self, TSSLSocketClass *in_ssl_class)
{
	HTTPStream_RegisterSSLInterface(TBrowser_HTTPStreamClass(self), in_ssl_class);
}
#endif

/* browser configration */
SLIM_API slim_bool
TBrowser_RegisterChannel(TBrowser *self, slim_int in_scheme_id, TContentChannelClass *in_channel)
{
	if (in_scheme_id == SLIM_URL_SCHEME_UNKNOWN || !in_channel)
		return slim_false;
	return Content_RegisterChannel(&self->fContentClass, in_scheme_id, in_channel);
}

SLIM_API void
TBrowser_UnregisterChannel(TBrowser *self, slim_int in_scheme_id)
{
	Content_UnregisterChannel(&self->fContentClass, in_scheme_id);
}

SLIM_API void
TBrowser_SetAWSInterfaceX(TBrowser *self, slim_int in_dev, TAWSInterface *in_aws, TAWSEmbedInterface *in_embed)
{
	self->fAWSInterface[in_dev] = in_aws;
	self->fAWSEmbedInterface[in_dev] = in_embed;
}

SLIM_API void
TBrowser_SetAWSInterface(TBrowser *self, TAWSInterface *in_aws, TAWSEmbedInterface *in_embed)
{
	TBrowser_SetAWSInterfaceX(self, SLIM_AWS_DEVICE_DISPLAY, in_aws, in_embed);
}


slim_bool
TBrowser_SetUserAgentName(TBrowser *self, slim_char *in_user_agent)
{
	TFixedString ua;

	NSPlugin_SetUserAgent(&self->fNSPlugin, in_user_agent);

	ua = FixedString_NewCS(in_user_agent);
	if (ua) {
		HTTPStream_SetUserAgent(TBrowser_HTTPStreamClass(self), ua);
#ifdef SLIM_CONFIG_DOM
		PageDepot_SetNavigatorAttr(&self->fPageDepotClass, SLIM_DOM0_NAVIGATOR_USER_AGENT, (slim_opaque)ua);
#endif
		TFixedString_Delete(ua);
		return slim_true;
	}
	return slim_false;
}

#ifdef SLIM_CONFIG_DOM
slim_bool
TBrowser_SetNavigatorAttr(TBrowser *self, slim_int in_attr, slim_char *in_value)
{
	TString val;

	SLIM_ASSERT(in_attr != SLIM_DOM0_NAVIGATOR_USER_AGENT);
	if (in_value) {
		val = String_NewCS(in_value);
		if (val) {
			PageDepot_SetNavigatorAttr(&self->fPageDepotClass, in_attr, (slim_opaque)val);
			TString_Delete(val);
			return slim_true;
		}
	} else {
		PageDepot_SetNavigatorAttr(&self->fPageDepotClass, in_attr, slim_nil);
		return slim_true;
	}
	return slim_false;
}
#endif

#ifdef SLIM_CONFIG_USE_DOM_CRYPTO
SLIM_API void
TBrowser_SetDOMCryptoInterface(TBrowser *self, TDOMBindCryptoInterface *in_crypto_if)
{
	DOMBind_SetCryptoInterface(&self->fJavaScriptClass.fDOMBindClass, in_crypto_if);
}
#endif

#ifdef SLIM_CONFIG_USE_DOM_EXTERNAL
SLIM_API void
TBrowser_SetDOMExternalInterface(TBrowser *self, TDOMBindExternalInterface *in_external_if)
{
	DOMBind_SetExternalInterface(&self->fJavaScriptClass.fDOMBindClass, in_external_if);
}
#endif

SLIM_API void
TBrowser_SetNativePixelMapType(TBrowser *self, slim_int in_org_type, slim_int in_native_type)
{
	WWWImage_SetNativePixelMapType(&self->fPageDepotClass.fWWWImageClass, in_org_type, in_native_type);
}

SLIM_API void
TBrowser_StandardSetNativePixelMapType(TBrowser *self, slim_int in_type, slim_int in_type_alpha)
{
	TBrowser_SetNativePixelMapType(self, SLIM_WWWPIXMAP_RGB32, in_type);
	TBrowser_SetNativePixelMapType(self, SLIM_WWWPIXMAP_ARGB32, in_type_alpha);
#ifdef SLIM_CONFIG_USE_JPEG
	switch (in_type) {
	case SLIM_WWWPIXMAP_RGB16:
	case SLIM_WWWPIXMAP_ARGB16:
		TBrowser_SetNativePixelMapType(self, in_type, in_type);
		IJGJPEGDecoder_SetDecodePixmapType(&self->fIJGJPEGDecoderClass, in_type);
		break;
	default:
		break;
	}
#endif

#if defined SLIM_CONFIG_USE_GFX_IMAGE_JPEG_DECODER || defined SLIM_CONFIG_USE_GFX_IMAGE_GIF_DECODER || defined SLIM_CONFIG_USE_GFX_IMAGE_PNG_DECODER
	switch (in_type) { 	
	case SLIM_WWWPIXMAP_ARGB12:
	case SLIM_WWWPIXMAP_ARGB32:
		TBrowser_SetNativePixelMapType(self, in_type, in_type);
#ifdef SLIM_CONFIG_USE_GFX_IMAGE_JPEG_DECODER
		GFXJPEGDecoder_SetDecodePixmapType(&self->fGFXJPEGDecoderClass, in_type);
#endif
#ifdef SLIM_CONFIG_USE_GFX_IMAGE_GIF_DECODER
		GFXGIFDecoder_SetDecodePixmapType(&self->fGFXGIFDecoderClass, in_type);
#endif
#ifdef SLIM_CONFIG_USE_GFX_IMAGE_PNG_DECODER
		GFXPNGDecoder_SetDecodePixmapType(&self->fGFXPNGDecoderClass, in_type);
#endif
		break;
	default:
		break;
	}
#endif /* defined SLIM_CONFIG_USE_GFX_IMAGE_JPEG_DECODER || SLIM_CONFIG_USE_GFX_IMAGE_GIF_DECODER || SLIM_CONFIG_USE_GFX_IMAGE_PNG_DECODER */

}

SLIM_API slim_bool
TBrowser_SetDefaultImage(TBrowser *self)
{
	slim_bool result;
	result =
		TBrowser_SetImage(self, SLIM_BUILTINIMAGE_LOADING, SLIM_MIME_IMAGE_GIF,
							(slim_byte*)cSlim_DefaultLoadingGIF, sizeof(cSlim_DefaultLoadingGIF));
	result = result &&
		TBrowser_SetImage(self, SLIM_BUILTINIMAGE_CORRUPT, SLIM_MIME_IMAGE_GIF,
							(slim_byte*)cSlim_DefaultCorruptGIF, sizeof(cSlim_DefaultCorruptGIF));
	return result;
}

SLIM_API slim_bool
TBrowser_SetImage(TBrowser *self, slim_int in_type, slim_int in_image_type, slim_byte *in_buf, slim_int in_len)
{
	slim_bool result;
	TPageDepotClass *depot_class;
	TImageDecoder decoder;
	TPageImageDecoder *page_image_decoder;
	TImageDecoderClass *decoder_class;
	TWWWImage image;
	slim_int poll;

	result = slim_false;
	decoder = slim_nil;
	image = slim_nil;

	depot_class = &self->fPageDepotClass;
	if ((in_type < 0) || (in_type >= SLIM_BUILTINIMAGES))
		return slim_false;
	
	page_image_decoder = PageDepot_FindImageDecoder(depot_class, in_image_type);
	if (page_image_decoder == slim_nil)
		return slim_false;
	
	decoder_class = page_image_decoder->fImageDecoderClass;
	decoder = (*decoder_class->fNewProc)(decoder_class);
	if (decoder == slim_nil)
		goto error_exit;

	image = WWWImage_New(&depot_class->fWWWImageClass);
	if (image == slim_nil)
		goto error_exit;

	/* decode */
	poll = 0;
	while (!(poll & SLIM_POLL_DONEBIT)) {
		poll = (*decoder_class->fProgressProc)(decoder, image, in_buf, in_len, in_len, -1, -1);
	}
	if (!TWWWImage_Optimize(image)) {
		TWWWImage_Delete(image);
		goto error_exit;
	}

	if (depot_class->fBuiltinImage[in_type])
		TWWWImage_Delete(depot_class->fBuiltinImage[in_type]);
	depot_class->fBuiltinImage[in_type] = image;
	result = slim_true;
	
 error_exit:
	if (decoder)
		(*decoder_class->fDeleteProc)(decoder);
	return result;
}

SLIM_API void
TBrowser_SetContentSizeLimit(TBrowser *self, slim_int in_mime_type, slim_int in_size)
{
	Content_RegisterSizeLimit(&self->fContentClass, in_mime_type, in_size);
}

/* domain name database */

SLIM_API slim_int
TBrowser_AddPublicDomain(TBrowser *self, slim_char *in_domain, slim_int in_len, slim_int in_type)
{
	return TDomainNameDB_AddPublicDomain(&TBrowser_HTTPStreamClass(self)->fDomainNameDB, in_domain, in_len, in_type);
}

/* cookie */

SLIM_API TString
TBrowser_SaveCookieEntries(TBrowser *self, slim_int *out_len)
{
	return THTTPCookies_SaveEntries(&TBrowser_HTTPStreamClass(self)->fCookie, out_len);
}

SLIM_API slim_bool
TBrowser_LoadCookieEntries(TBrowser *self, slim_char *in_s, slim_int in_len)
{
	return THTTPCookies_LoadEntries(&TBrowser_HTTPStreamClass(self)->fCookie, in_s, in_len);
}

SLIM_API void
TBrowser_ClearCookieEntries(TBrowser *self)
{
	THTTPCookies_MakeEmpty(&TBrowser_HTTPStreamClass(self)->fCookie);
}

/* redirection */
SLIM_API void
TBrowser_EnableRedirectDialog(TBrowser *self)
{
	HTTPChannel_SetEnableRedirectCallback(TBrowser_HTTPChannelClass(self), slim_true);
}

SLIM_API void
TBrowser_EnableRedirectDialogSimplified(TBrowser *self)
{
	HTTPChannel_SetEnableRedirectCallback(TBrowser_HTTPChannelClass(self), slim_true);
	self->fBrowserFlag |= SLIM_BROWSER_FLAG_REDIRECT_SIMPLIFIED;
}

SLIM_API void
TBrowser_DisableRedirectDialog(TBrowser *self)
{
	HTTPChannel_SetEnableRedirectCallback(TBrowser_HTTPChannelClass(self), slim_false);
}

/* connect/post */
SLIM_API void
TBrowser_EnableConnectDialog(TBrowser *self, TBrowser_ConnectCallback in_cb, slim_opaque in_aux)
{
	TBrowser_SetConnectCallback(self, in_cb, in_aux);
	HTTPChannel_SetConnectCallback(TBrowser_HTTPChannelClass(self), Browser_ConnectCallback, (slim_opaque)self);
}

SLIM_API void
TBrowser_EnablePostDialog(TBrowser *self)
{
	HTTPChannel_SetConnectCallback(TBrowser_HTTPChannelClass(self), Browser_PostCallback, (slim_opaque)self);
}

SLIM_API void
TBrowser_DisableConnectDialog(TBrowser *self)
{
	TBrowser_SetConnectCallback(self, slim_nil, slim_nil);
	HTTPChannel_SetConnectCallback(TBrowser_HTTPChannelClass(self), slim_nil, (slim_opaque)self);
}

/* authentication */
SLIM_API void
TBrowser_EnableAuthDialog(TBrowser *self)
{
	HTTPChannel_SetEnableAuthCallback(TBrowser_HTTPChannelClass(self), slim_true);
}

SLIM_API void
TBrowser_DisableAuthDialog(TBrowser *self)
{
	HTTPChannel_SetEnableAuthCallback(TBrowser_HTTPChannelClass(self), slim_false);
}

/* certificate */
SLIM_API void
TBrowser_EnableServerCertConfirmDialog(TBrowser *self)
{
	HTTPStream_SetSSLServerCertConfirmProc(TBrowser_HTTPStreamClass(self), Browser_ServerCertConfirmCallback, (slim_opaque)self);
}

SLIM_API void
TBrowser_DisableServerCertConfirmDialog(TBrowser *self)
{
	HTTPStream_SetSSLServerCertConfirmProc(TBrowser_HTTPStreamClass(self), slim_nil, (slim_opaque)self);
}

SLIM_API void
TBrowser_EnableClientCertSelectDialog(TBrowser *self)
{
	HTTPStream_SetSSLClientCertSelectProc(TBrowser_HTTPStreamClass(self), Browser_ClientCertSelectCallback, (slim_opaque)self);
}

SLIM_API void
TBrowser_DisableClientCertSelectDialog(TBrowser *self)
{
	HTTPStream_SetSSLClientCertSelectProc(TBrowser_HTTPStreamClass(self), slim_nil, (slim_opaque)self);
}

SLIM_API slim_bool
TBrowser_IsRootDocSecure(TBrowser *self, TBrowserWindow *in_window)
{
	return (in_window && TBrowser_IsPaneDocSecure(self, TBrowserWindow_RootPane(in_window)));
}

SLIM_API slim_bool
TBrowser_IsPaneDocSecure(TBrowser *self, TBrowserPane *in_pane)
{
	return (in_pane && in_pane->fContent && TContent_IsSecure(in_pane->fContent));
}

static slim_int
TBrowserPane_CheckContentWithoutNotify(TBrowserPane *self)
{
	/* This is copied from "slim_browser_pane.c:TBrowserPane_CheckContent()" */
	if(self->fNextContent){
		if (TContent_CheckDone(self->fNextContent)
			|| (TContent_SpecFlag(self->fNextContent) & (SLIM_CONTENT_CONTENTAVAIL|SLIM_CONTENT_TYPEAVAIL))
			== (SLIM_CONTENT_CONTENTAVAIL|SLIM_CONTENT_TYPEAVAIL)){
			/* see TBrowserPane_ChangeContent */
			switch (self->fPaneFlag & (SLIM_PANE_UNLOAD_DONE|SLIM_PANE_UNLOAD_FIRED)) {
			case SLIM_PANE_UNLOAD_FIRED:
				return SLIM_POLL_CONTINUE;
			default:
				break;
			}
			/* handle next content */
			return SLIM_POLL_BREAK;
		}
	}
	
	return SLIM_POLL_CONTINUE;
}

static slim_int
TBrowserWindow_IsWaitingChangeContent(TBrowserWindow *self)
{
	TBrowserPane *root, *pane;
	TBrowserPaneTraverse trav;
	slim_int dir;

	root = pane = TBrowserWindow_RootPane(self);
	if (root) {
		TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
		TBrowserPaneTraverse_NextX(&trav, &pane, &dir, slim_false);
		while (!TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP)) {
			if (dir == SLIM_DOWN) {
				if (TBrowserPane_CheckContentWithoutNotify(pane) == SLIM_POLL_BREAK) {
					return slim_true;
				}
			}
			TBrowserPaneTraverse_NextX(&trav, &pane, &dir, slim_false);
		}
	}
	return slim_false;
}

static slim_bool
TBrowser_WindowProgressPartial(TBrowser *self, TBrowserWindowClass *in_class)
{
	TBrowserWindow *window, *start;
	slim_int sleep, min_sleep, max_progress_count, current_tick, tick_diff, n;

	min_sleep = SLIM_INT_MAX;
	tick_diff = -1;
	max_progress_count = self->fPref.fWindowProgressUnit;
	if (max_progress_count < 0)
		max_progress_count = SLIM_INT_MAX;
	if (in_class->fNextProgressWindow != slim_nil && max_progress_count != SLIM_INT_MAX)
		window = start = in_class->fNextProgressWindow;
	else
		window = start = in_class->fBrowserWindow;
	n = 0;
	if (window){
		do {
			/**
			 * For safety, current implementation calls TBrowser_WindowProgress() regardless of a
			 * value of TBrowserWindow_ProgressSleepTime() - tick_diff.
			 *
			 * @todo  It may be possible to skip to call TBrowser_WindowProgress()
			 *        if TBrowserWindow_ProgressSleepTime() - tick_diff is greater than zero.
			 */
			if (n < max_progress_count && !TBrowserWindow_IsSuspended(window)) {
				SLIM_LOG_FUNCENTER(TBrowser, WindowProgress, window, ("Browser/Viewer window=%d", window));
				sleep = TBrowser_WindowProgress(self, window);
				SLIM_LOG_FUNCEXIT(("ret=%d", sleep));
#ifdef SLIM_CONFIG_USE_PLATE
				if (TBrowserWindow_IsPlateMode(window)) {
					TPWSContext_NotifyUpdate(window->fPlateWindowContext);
				}
#endif
				n++;
				in_class->fNextProgressWindow = window->fNext;
			} else {
				if (tick_diff == -1) {
					current_tick = slimGetTickCountPeer();
					tick_diff = current_tick - self->fLastAllProgressTick;
					if (tick_diff < 0) {
						tick_diff = SLIM_INT_MAX;
					}
					self->fLastAllProgressTick = current_tick;
				}

				/* Update previous sleep time */
				sleep = TBrowserWindow_ProgressSleepTime(window);
				if (sleep == 0) {
					/* do nothing */
				} else {
					SLIM_ASSERT(sleep > 0);
					if (TBrowserWindow_IsWaitingChangeContent(window)) {
						/* set sleep zero in order to change the content quickly */
						sleep = 0;
					} else {
						sleep = sleep - tick_diff;
						if (sleep < 0) {
							sleep = 0;
						}
					}
					TBrowserWindow_SetProgressSleepTime(window, sleep);
				}

				if (TBrowserWindow_IsSuspended(window)) {
					sleep = SLIM_INT_MAX;
					/* don't call TBrowserWindow_SetProgressSleepTime() */
				}
			}
			min_sleep = SLIM_MIN(min_sleep, sleep);
			window = window->fNext;
		} while (window != start);
	}
	return min_sleep;
}

SLIM_API void
TBrowser_WindowSuspend(TBrowser *self, TBrowserWindow *in_window)
{
	/* TODO: resolve problem of related command */
	if (in_window == slim_nil) {
		SLIM_ASSERT(slim_false);
		return;
	}

	in_window->fWindowFlag |= SLIM_BRWIN_FLAG_SUSPENDED;
}

SLIM_API void
TBrowser_WindowResume(TBrowser *self, TBrowserWindow *in_window)
{
	/* TODO: resolve problem of related command */
	if (in_window == slim_nil) {
		SLIM_ASSERT(slim_false);
		return;
	}

	in_window->fWindowFlag &= ~SLIM_BRWIN_FLAG_SUSPENDED;

	if (self->fWakeUpCallback != slim_nil) {
		(*self->fWakeUpCallback)(self->fWakeUpCallbackAux);
	}
}

SLIM_API slim_bool
TBrowser_WindowIsSuspended(TBrowser *self, TBrowserWindow *in_window)
{
	if (in_window == slim_nil) {
		SLIM_ASSERT(slim_false);
		return slim_false;
	}

	if (TBrowserWindow_IsSuspended(in_window)) {
		return slim_true;
	}

	return slim_false;
}

/* progress */

#define TBrowser_EnterAllProgress(self) ((self)->fBrowserFlag |= SLIM_BROWSER_IN_PROGRESS)
#define TBrowser_LeaveAllProgress(self) ((self)->fBrowserFlag &= ~SLIM_BROWSER_IN_PROGRESS)

SLIM_API slim_int
TBrowser_AllProgress(TBrowser *self)
{
	TBrowserWindowClass *classe;
#ifdef SLIM_CONFIG_USE_HBBTV
	TBrowserWindow *window, *start;
#endif
	slim_int sleep, min_sleep, count;
#ifdef SLIM_CONFIG_DEBUG
	slim_int t;
	t = slimGetTickCount();
#endif

#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
	Log_StartAll();
#endif
		
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
	TBrowser_SetIsYielded(self, slim_false);
#endif

#ifdef SLIM_CONFIG_USE_SMIL
	if(TBrowser_IsStop(self))
		return SLIM_INT_MAX;
#endif

	SLIM_LOG_FUNCENTER(TBrowser, AllProgress, self, (""));
	TBrowser_EnterAllProgress(self);

	min_sleep = SLIM_INT_MAX;

	SLIM_LOG_FUNCENTER(TBrowser, ContentProgress, self, (""));
	sleep = TBrowser_ContentProgress(self, &count);
	SLIM_LOG_FUNCEXIT(("ret=%d count=%d", sleep, count));
	min_sleep = SLIM_MIN(min_sleep, sleep);

	SLIM_LOG_FUNCENTER(TNSPlugin, Progress, &self->fNSPlugin, (""));
	sleep = TNSPlugin_Progress(&self->fNSPlugin);
	SLIM_LOG_FUNCEXIT(("ret=%d", sleep));
	min_sleep = SLIM_MIN(min_sleep, sleep);

	SLIM_LOG_FUNCENTER(THelperApp, Progress, &self->fHelperApp, (""));
	sleep = THelperApp_Progress(&self->fHelperApp);
	SLIM_LOG_FUNCEXIT(("ret=%d", sleep));
	min_sleep = SLIM_MIN(min_sleep, sleep);

	SLIM_LOG_FUNCENTER(PageDepot, PreProgress, &self->fPageDepotClass, (""));
	sleep = PageDepot_PreProgress(&self->fPageDepotClass);
	SLIM_LOG_FUNCEXIT(("ret=%d", sleep));
	min_sleep = SLIM_MIN(min_sleep, sleep);

	/* browser window */
	classe = &self->fBrowserWindowClass;
#ifndef SLIM_CONFIG_USE_HBBTV
	SLIM_LOG_FUNCENTER(TBrowser, WindowProgressPartial, self, (""));
	sleep = TBrowser_WindowProgressPartial(self, classe);
#else
	window = start = classe->fBrowserWindow;
	if (window){
		do {
			SLIM_LOG_FUNCENTER(TBrowser, WindowProgress, self, ("Browser window=%d", window));
			sleep = TBrowser_WindowProgress(self, window);
#endif /* SLIM_CONFIG_USE_HBBTV */
			SLIM_LOG_FUNCEXIT(("ret=%d", sleep));
#ifdef SLIM_CONFIG_USE_PLATE
#ifdef SLIM_CONFIG_USE_HBBTV
			if (TBrowserWindow_IsPlateMode(window))
#endif
			{
#ifdef REDUCE_DRAW_FOR_APPENDCHILD
					if (!TBrowserWindow_SkipNotifyUpdate(window)) {
				TPWSContext_NotifyUpdate(window->fPlateWindowContext);
			}
#else /* REDUCE_DRAW_FOR_APPENDCHILD */
#ifdef SLIM_CONFIG_USE_HBBTV
					TPWSContext_NotifyUpdate(window->fPlateWindowContext);
#endif
#endif /* REDUCE_DRAW_FOR_APPENDCHILD */
			}
#endif
			min_sleep = SLIM_MIN(min_sleep, sleep);
#ifdef SLIM_CONFIG_USE_HBBTV
			window = window->fNext;
		} while (window != start);
	}
#endif
	/* viewer window */
	classe = &self->fViewerWindowClass.fBase;
#ifndef SLIM_CONFIG_USE_HBBTV	
	SLIM_LOG_FUNCENTER(TBrowser, WindowProgressPartial, self, (""));
	sleep = TBrowser_WindowProgressPartial(self, classe);
	SLIM_LOG_FUNCEXIT(("ret=%d", sleep));
	min_sleep = SLIM_MIN(min_sleep, sleep);
#else

	window = start = classe->fBrowserWindow;
	if (window){
		do {
			SLIM_LOG_FUNCENTER(TBrowser, WindowProgressPartial, self, (""));
			sleep = TBrowser_WindowProgressPartial(self, classe);
			SLIM_LOG_FUNCEXIT(("ret=%d", sleep));
#ifdef SLIM_CONFIG_USE_PLATE
			if (TBrowserWindow_IsPlateMode(window)) {
#ifdef REDUCE_DRAW_FOR_APPENDCHILD
				if (!TBrowserWindow_SkipNotifyUpdate(window)) {
					TPWSContext_NotifyUpdate(window->fPlateWindowContext);
				}
#else /* REDUCE_DRAW_FOR_APPENDCHILD */
				TPWSContext_NotifyUpdate(window->fPlateWindowContext);
#endif /* REDUCE_DRAW_FOR_APPENDCHILD */
			}
#endif
			min_sleep = SLIM_MIN(min_sleep, sleep);
			window = window->fNext;
		} while (window != start);
	}
#endif /* SLIM_CONFIG_USE_HBBTV */

	SLIM_LOG_FUNCENTER(PageDepot, PostProgress, &self->fPageDepotClass, (""));
	sleep = PageDepot_PostProgress(&self->fPageDepotClass);
	SLIM_LOG_FUNCEXIT(("ret=%d", sleep));
	min_sleep = SLIM_MIN(min_sleep, sleep);

	sleep = TNSPlugin_CalcSleepTime(&self->fNSPlugin);
    SLIM_LOG_MSG(("TNSPlugin:CalcSleepTime=%d", sleep));
	min_sleep = SLIM_MIN(min_sleep, sleep);

#ifdef SLIM_CONFIG_DEBUG
	t = slimGetTickCount() - t;
	if (self->fDebugProgressMaxStayTime < t){
		self->fDebugProgressMaxStayTime = t;
/*		SLIM_DP(("MaxStayTime [ App=%d ]", t));	*/
	}
	self->fDebugProgressFrequency++;
#endif

	if (TBrowser_CommandNum(self) > 0) {
		SLIM_LOG_MSG(("CommandNum > 0"));
		min_sleep = 0;
	}
	if (self->fBrowserFlag & SLIM_BROWSER_REQUEST_ONEMORE_PROGRESS) {
		self->fBrowserFlag &= ~SLIM_BROWSER_REQUEST_ONEMORE_PROGRESS;
		SLIM_LOG_MSG(("SLIM_BROWSER_REQUEST_ONEMORE_PROGRESS"));
		min_sleep = 0;
	}

	/* avoid busy loop when networking
	 * Ugh! this is for HTTP-Task
	 */
	if ((count > 0) &&
		(self->fPref.fMinSleepTimeInNetworking > 0) &&
		(min_sleep < self->fPref.fMinSleepTimeInNetworking)) {
		SLIM_LOG_MSG(("count=%d min_sleep=%d MinSleepTimeInNet=%d", count, min_sleep, self->fPref.fMinSleepTimeInNetworking));
		min_sleep = self->fPref.fMinSleepTimeInNetworking;
	}

	TBrowser_LeaveAllProgress(self);
	SLIM_LOG_FUNCEXIT(("ret=%d", min_sleep));

#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
	TBrowser_SetIsYielded(self, slim_false);
#endif
#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
	Log_EndAll(min_sleep);
#endif
	return min_sleep;
}

SLIM_API slim_int
TBrowser_AllSafeProgress(TBrowser *self)
{
	TBrowserWindowClass *classe;
	TBrowserWindow *window, *start;
	slim_int sleep, min_sleep;
	
	min_sleep = SLIM_INT_MAX;
	classe = &self->fBrowserWindowClass;
	window = start = classe->fBrowserWindow;
	if (!window)
		return min_sleep;

	SLIM_LOG_FUNCENTER(TBrowser, AllSafeProgress, self, (""));
	TBrowser_EnterAllProgress(self);
#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
	Log_StartAll();
#endif

#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
	TBrowser_SetIsYielded(self, slim_false);
#endif
	do {
		/* Ugh!: should handle sleep time */
		TBrowserPane *root, *pane;
		TBrowserPaneTraverse trav;
		slim_int dir;

		/* Ugh!: should return sleep time */
		root = pane = TBrowserWindow_RootPane(window);
		if (root) {
			TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
			dir = SLIM_DOWN;
			while (!TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP)) {
				if (dir == SLIM_DOWN) {
					TBrowserPane_LockUpdate(pane);
					pane->fPaneFlag |= SLIM_PANE_IN_PROGRESS;
					SLIM_LOG_FUNCENTER(TPageDepot, Progress, &pane->fPageDepot, ("pane=%d", pane));
					sleep = TPageDepot_Progress(&pane->fPageDepot, slim_true /* only SAFE */);
					SLIM_LOG_FUNCEXIT(("ret=%d", sleep));
					pane->fPaneFlag &= ~SLIM_PANE_IN_PROGRESS;
					TBrowserPane_UnlockUpdate(pane);
					TBrowserPane_AWSUpdatePane(pane);
					if (min_sleep > sleep)
						min_sleep = sleep;
				}
				TBrowserPaneTraverse_Next(&trav, &pane, &dir);
			}
		}
#ifdef SLIM_CONFIG_USE_PLATE
		if (TBrowserWindow_IsPlateMode(window)) {
#ifdef REDUCE_DRAW_FOR_APPENDCHILD
			if (!TBrowserWindow_SkipNotifyUpdate(window)) {
			TPWSContext_NotifyUpdate(window->fPlateWindowContext);
		}
#else /* REDUCE_DRAW_FOR_APPENDCHILD */
			TPWSContext_NotifyUpdate(window->fPlateWindowContext);
#endif /* REDUCE_DRAW_FOR_APPENDCHILD */
		}
#endif
		window = window->fNext;
	} while (window != start);

#ifdef SLIM_CONFIG_DEBUG
	self->fDebugProgressFrequency++;
#endif
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
	TBrowser_SetIsYielded(self, slim_false);
#endif
#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
	Log_EndAll(min_sleep);
#endif
	TBrowser_LeaveAllProgress(self);
	SLIM_LOG_FUNCEXIT(("ret=%d", min_sleep));
	return min_sleep;
}

SLIM_API slim_int
TBrowser_ContentProgress(TBrowser *self, slim_int *out_count)
{
	slim_int min_sleep, sleep;

#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
	Log_StartOne();
#endif
	SLIM_LOG_FUNCENTER(Content, Progress, &self->fContentClass, (""));
	min_sleep = Content_Progress(&self->fContentClass, out_count);
	SLIM_LOG_FUNCEXIT(("ret=%d count=%d", min_sleep, *out_count));
	sleep = HTTPStream_KeepAliveTimeout(TBrowser_HTTPStreamClass(self));
	SLIM_LOG_MSG(("HTTPStream:KeepAliveTimeout=%d", sleep));
	if (min_sleep > sleep)
		min_sleep = sleep;
	sleep = SSL_Timeout(TBrowser_SSLClass(self));
	SLIM_LOG_MSG(("SSL:Timeout=%d", sleep));
	if (min_sleep > sleep)
		min_sleep = sleep;
#ifdef SLIM_CONFIG_LOGGING_PROGRESS_TIME
	Log_EndOne(SLIM_LOGGING_CONTENT, min_sleep);
#endif
	return min_sleep;
}

static slim_bool
TBrowser_PaneHandleContentError(TBrowser *self, TBrowserPane *in_pane)
{
	void *p;
	slim_int error_code, len, size;
	slim_bool close_content;
	TContent content;
	TContentSpec spec;

	if (in_pane == slim_nil)
		return slim_false;

	content = in_pane->fNextContent;
	SLIM_ASSERT(content != slim_nil);
	spec = TContent_ContentSpec(content);
	SLIM_ASSERT(spec != slim_nil);

	close_content = slim_false;
	error_code = TContent_ErrorCode(content);
	switch (error_code) {
	case SLIM_HTTP_E_CACHE_EXPIRE:
	case SLIM_HTTP_E_CACHE_NONE:
		if ((TContent_By(content) & SLIM_CONTENT_BY_HISTORY) != 0) {
			if (TContent_Content(content) == slim_nil) {
				if (self->fExpiredContentString != slim_nil)
					len = TString_Length(self->fExpiredContentString);
				else
					len = 0;
				SLIM_ASSERT(!TContentSpec_IsWriteOpen(spec));
				TContentSpec_WriteOpen(spec, len);
				p = TContentSpec_WriteStart(spec, len, &size);
				if (p != slim_nil) {
					if (len > 0 && size >= len) {
						slim_memcpy(p, TString_Locate(self->fExpiredContentString), len);
						TString_Unlocate(self->fExpiredContentString);
					}
				} else {
					TContentSpec_SetErrorCode(spec, SLIM_E_NOMEM);
				}
				TContentSpec_WriteEnd(spec, len);
				if (TContentSpec_ErrorCode(spec) != SLIM_E_NOMEM) {
					TContentSpec_WriteClose(spec);
					TContentSpec_SetContentType(spec, SLIM_MIME_TEXT_HTML);
					TContentSpec_SetFlag(spec, SLIM_CONTENT_TYPEAVAIL, slim_true);
				}
				TContentSpec_SetHistoryOnly(spec, slim_true);
			}
		} else if (error_code == SLIM_HTTP_E_CACHE_EXPIRE) {
			TContentSpec_SetErrorCode(spec, SLIM_E_OK);
			close_content = slim_true;
		}
		break;
	default:
		break;
	}

	return close_content;
}

slim_int
TBrowser_Default_PaneHandleNextContent(TBrowser *self, TBrowserPane *in_pane)
{
	slim_int mimetype;
	slim_bool close_content;
	TContent content;

	content = in_pane->fNextContent;
	SLIM_ASSERT(content != slim_nil);

	close_content = TBrowser_PaneHandleContentError(self, in_pane);

	if (TContent_CheckDone(content) && !TContent_Content(content))
		close_content = slim_true;

	if (close_content)
		return SLIM_E_GENERIC;

	mimetype = TContent_ContentType(content);
	return ContentHandler_FindHandlerAndHandleContent(&self->fContentHandlerClass, mimetype, content, in_pane);
}

slim_int
TBrowser_PaneHandleNextContent(TBrowser *self, TBrowserPane *in_pane)
{
	slim_int err;
	if(self->fPaneHandleNextContent)
		err = (*self->fPaneHandleNextContent)(self, in_pane);
	else
		err = TBrowser_Default_PaneHandleNextContent(self, in_pane);

	switch(err){
	case SLIM_E_OK:
		SLIM_ASSERT(in_pane->fNextContent == slim_nil);
		break;
	case SLIM_E_WOULDBLOCK:
	case SLIM_E_NOTFOUND:
		break;
	default:
		TBrowserPane_CloseNextContent(in_pane, SLIM_PANE_CLOSENEXT_HANDLE_ERROR);
		break;
	}
	return err;
}

SLIM_API slim_int
TBrowser_NumOfProgressingWindows(TBrowser *self)
{
	TBrowserWindow *win, *first_win;
	slim_int count = 0;

	win = first_win = self->fBrowserWindowClass.fBrowserWindow;
	if (win){
		do {
			count += (TBrowserWindow_IsInProgress(win) ? 1 : 0);
			win = win->fNext;
		} while (win != first_win);
	}
	return count;
}

#define TBrowserWindow_EnterProgress(self) ((self)->fWindowFlag |= SLIM_BRWIN_FLAG_IN_PROGRESS)
#define TBrowserWindow_LeaveProgress(self) ((self)->fWindowFlag &= ~SLIM_BRWIN_FLAG_IN_PROGRESS)

SLIM_API slim_int
TBrowser_Default_WindowProgress(TBrowser *self, TBrowserWindow *in_window)
{
	TBrowserPane *root, *pane;
	TBrowserPaneTraverse trav;
	slim_int dir, poll, sleep, min_sleep;

	min_sleep = SLIM_INT_MAX;
	if (!in_window)
		return SLIM_INT_MAX; /* idle */

	TBrowserWindow_EnterProgress(in_window);

	if (TBrowserWindow_IsInProgress(in_window)) {
		if(!(*in_window->fClass->fCheckTotalSize)(in_window)){
			min_sleep = 0;
			goto exit;
		}
	}

#ifdef SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL_USING_REWINDFLAG
	in_window->fWindowFlag &= ~SLIM_BRWIN_FLAG_REWIND;
#endif

#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
	if (TBrowserWindow_CanChangeBrowsingMode(in_window))
		TBrowserWindow_ChangeBrowsingMode(in_window);
#endif

	root = pane = TBrowserWindow_RootPane(in_window);
	if (root) {
		TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
		TBrowserPaneTraverse_NextX(&trav, &pane, &dir, slim_false);
		while (!TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP)) {
			if (dir == SLIM_DOWN) {
				SLIM_LOG_FUNCENTER(TBrowserPane, ProgressOne, pane, (""));
				poll = TBrowserPane_ProgressOne(pane, &sleep);
				SLIM_LOG_FUNCEXIT(("ret=%s sleep=%d", slimGetPollName(poll), sleep));
				min_sleep = SLIM_MIN(min_sleep, sleep);
				if (poll == SLIM_POLL_BREAK)
					TBrowser_PaneHandleNextContent(self, pane);
			}
			TBrowserPaneTraverse_NextX(&trav, &pane, &dir, slim_false);
		}
	}

#ifdef SLIM_CONFIG_USE_WMLSCRIPT
	/*
	 * Call WMLScript_Progress here.
	 * Do not call WMLScript_Progress from TWMLPageMaker_Progress.
	 */
	if (!WMLScript_IsKilled()) {
		if (WMLScriptUtil_IsWMLBrowserWindow(in_window)) {
			slim_int wml_sleep = SLIM_INT_MAX;
			SLIM_LOG_FUNCENTER(WMLScript, Progress, in_window, (""));
			WMLScript_Progress(in_window, &wml_sleep);
			SLIM_LOG_FUNCEXIT(("ret=%d", wml_sleep));
			min_sleep = SLIM_MIN(min_sleep, wml_sleep);
		}
	}
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */

#ifdef SLIM_CONFIG_USE_RAPID_RENDERING
	if (TBrowserWindow_BrowsingMode(in_window) == SLIM_BROWSER_RAPID_BROWSING_MODE)
		TBrowserWindow_CheckChangeBrowsingMode(in_window);
#endif

exit:

#ifdef SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL_USING_REWINDFLAG
	if (in_window->fWindowFlag & SLIM_BRWIN_FLAG_REWIND) {
		min_sleep = 0;
	}
#endif
	in_window->fProgressSleepTime = min_sleep;
	TBrowserWindow_LeaveProgress(in_window);
	return min_sleep;
}

SLIM_API slim_int
TBrowser_WindowProgress(TBrowser *self, TBrowserWindow *in_window)
{
	slim_int result;
	
	self->fCurrentProcessingWindow = in_window;
	if (in_window->fClass->fProgressProc == slim_nil) {
		result = TBrowser_Default_WindowProgress(self, in_window);
	} else {
		result = (*in_window->fClass->fProgressProc)(self, in_window);
	}
	self->fCurrentProcessingWindow = slim_nil;
	
	return result;
}

SLIM_API slim_bool
TBrowser_WindowClear(TBrowser *self, TBrowserWindow *in_window)
{
	TBrowserHistory *history = &in_window->fHistory;
	TBrowserPane *pane;
	slim_int sleep;

	if (!in_window) {
		return slim_false;
	}
	pane = in_window->fRootPane;

	/* if there is reserved memoy, free it and stop processing the page */
	if (self->fMemoryCrisisReserve) {
		slim_handle_free(self->fMemoryCrisisReserve);
		self->fMemoryCrisisReserve = slim_nil;
		/* following process needs
		   6 handles 					= max 1 page
		   1 TString (empty_content) 	= max 1 page
		   1 iTContent 					= sizeof (iTContent)
		   1 iTContentSpec				= sizeof (iTContentSpec)
		   1 TURLString (pretended URL) = (just increment reference counter)
		   1 ObjectList element 		= max 1 page
		   1 vhandle (for document)		= max 1 page
		*/
	} else {
		/* self->fMemoryCrisisReserve should be reserved */
		return slim_false;
	}

	/* if no content nor no url , we cannot know what URL should be pretend */
	if (!pane->fContent || !TContent_URL(pane->fContent)) {
		return slim_false;
	}

	/* create empty content */
	TBrowserHistory_ForgetFormValue(history);

	/* TBrowserHistory_Add() should be executed later so that all the related child panes 
	   can be removed. To execute TBrowserHistory_Add() later, the flag must not be a "reload". */
	if (!TBrowserPane_OpenBlankPage(pane, TContent_URL(pane->fContent), TContent_By(pane->fContent)&~SLIM_CONTENT_BY_RELOAD)) {
		return slim_false;
	}
	if (TBrowserPane_IsStarted(pane)) {
		/* request to replace current history node */
		TBrowserHistory_PaneNeedsToBeReplaced(history, pane);
		/* tidy NetDoc, PageMaker, PageLayout and PageDepot */
		TBrowserPane_Tidy(pane, SLIM_PANE_TIDY_CHANGECONTENT);
		/* avoid calling TBrowserPane_Tidy() twice */
		pane->fNextFlag |= SLIM_PANE_WINDOW_OPENED;
	}
	pane->fNextFlag |= SLIM_PANE_SCRIPT_STOPPED;

	/* avoid unload event */
	pane->fPaneFlag |= SLIM_PANE_UNLOAD_DONE;

	/* finish page making */
	do {
		SLIM_LOG_FUNCENTER(TBrowser, WindowProgress, self, ("window=%d", in_window));
		sleep = TBrowser_WindowProgress(self, in_window);
		SLIM_LOG_FUNCEXIT(("ret=%d", sleep));
	} while (sleep == 0);

	return slim_true;
}

SLIM_API void
TBrowser_SetWakeUpCallback(TBrowser *self, void(*in_proc)(slim_opaque in_arg), slim_opaque in_aux)
{
	self->fWakeUpCallback = in_proc;
	self->fWakeUpCallbackAux = in_aux;
}

SLIM_API void
TBrowser_WakeUpApplication(TBrowser *self)
{
	TBrowserWindowClass *classe;
	TBrowserWindow *window, *start;
	
	if(self->fWakeUpCallback) {
		(*self->fWakeUpCallback)(self->fWakeUpCallbackAux);
		classe = &self->fBrowserWindowClass;
		window = start = classe->fBrowserWindow;
		if (window){
			do {
				TBrowserWindow_SetProgressSleepTime(window, 0);
				window = window->fNext;
			} while (window != start);
		}
		classe = &self->fViewerWindowClass.fBase;
		window = start = classe->fBrowserWindow;
		if (window){
			do {
				TBrowserWindow_SetProgressSleepTime(window, 0);
				window = window->fNext;
			} while (window != start);
		}
	}
}


/* window manipulation */
SLIM_API TBrowserWindow*
TBrowser_WindowNew(TBrowser *self, TAWSWindow in_window, TAWSSplitter in_splitter, TAWSPane in_pane)
{
	if (!in_window || !in_splitter || !in_pane)
		return slim_nil;
	return BrowserWindow_New(&self->fBrowserWindowClass, self, in_window, in_splitter, in_pane,
			slim_nil, SLIM_AWS_DEVICE_DISPLAY);
}

SLIM_API TBrowserWindow*
TBrowser_WindowNewWithInherit(TBrowser *self, TAWSWindow in_window, TAWSSplitter in_splitter, TAWSPane in_pane,
							  TBrowserWindow *in_parent_window)
{
	if (!in_window || !in_splitter || !in_pane)
		return slim_nil;
	return BrowserWindow_New(&self->fBrowserWindowClass, self, in_window, in_splitter, in_pane,
			in_parent_window, SLIM_AWS_DEVICE_DISPLAY);
}

SLIM_API void
TBrowser_WindowDelete(TBrowser *self, TBrowserWindow *in_window)
{
	TBrowserWindowClass *classe;
	if (!in_window)
		return;
	classe = in_window->fClass;
	TBrowserWindow_Abort(in_window, SLIM_PANE_ABORT_ALL);
	if (classe->fNextProgressWindow == in_window) {
		if (in_window->fNext == in_window)
			classe->fNextProgressWindow = slim_nil;
		else
			classe->fNextProgressWindow = in_window->fNext;
	}
	TBrowserWindow_Delete(in_window);
}

SLIM_API void
TBrowser_WindowDeleteWithEvent(TBrowser *self, TBrowserWindow *in_window, slim_int in_by)
{
	SLIM_ASSERT(in_window && in_window->fAWSWindow);
	TBrowser_PostCloseWindow(self, slim_nil, in_window, in_by, slim_nil);
}

SLIM_API void
TBrowser_WindowResize(TBrowser *self, TBrowserWindow *in_window)
{
	if (!in_window)
		return;
	TBrowserPane_Resize(TBrowserWindow_RootPane(in_window));
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_WindowSetProgressiveDisplayMode(TBrowser *self, TBrowserWindow *in_window, slim_bool in_progressive)
{
	if (in_progressive)
		in_window->fWindowFlag &= ~SLIM_BRWIN_FLAG_FORMAT_ONCE;
	else
		in_window->fWindowFlag |= SLIM_BRWIN_FLAG_FORMAT_ONCE;
}

SLIM_API slim_int
TBrowser_PaneMakeURLReadableString(TBrowser *self, TBrowserPane *in_pane,
								   slim_int in_to_charset, slim_int in_mode, TString *out_str)
{
	if (in_pane == slim_nil || in_pane->fContent == slim_nil) {
		*out_str = slim_nil;
		return SLIM_E_GENERIC;
	}
	return TContent_MakeURLReadableString(in_pane->fContent, in_to_charset, in_mode, out_str);
}

SLIM_API slim_int
TBrowser_WindowGetPaneSource(TBrowser *self, TBrowserWindow *in_window, TBrowserPane *in_pane, slim_char *out_buf)
{
	TBrowserPane *pane;
	slim_vhandle h;
	slim_int len;

	if(!in_window)
		return -1;
	if(!in_pane)
		pane = in_window->fRootPane;
	else
		pane = in_pane;
	if(!pane)
		return -1;
	if (!pane->fContent || !TContent_CheckDone(pane->fContent))
		return -1;
	if(!MIMEInfo_IDIsText(&self->fMIMEInfoClass, TContent_ContentType(pane->fContent)))
		return -1;
	h = (slim_vhandle)TContent_Content(pane->fContent);
	if (!h)
		return -1;
	len = TContent_ContentLength(pane->fContent);
	len = SLIM_MAX(len, 0);
	if(out_buf){
		slim_memcpy(out_buf, slim_vhandle_locate(h), len);
		slim_vhandle_unlocate(h);
	}
	return len;
}

SLIM_API TString
TBrowser_WindowMakeRootPaneTitle(TBrowser *self, TBrowserWindow *in_window)
{
	TBrowserPane *pane;

	if (!in_window)
		return slim_nil;
	pane = in_window->fRootPane;
	if (!pane || !pane->fTitle)
		return slim_nil;
	return String_NewTS(pane->fTitle);
}

SLIM_API void
TBrowser_PaneResize(TBrowser *self, TBrowserPane *in_pane)
{
	if (!in_pane)
		return;
	TBrowserPane_Resize(in_pane);
	TBrowser_WakeUpApplication(self);
}

#ifdef SLIM_CONFIG_USE_PLATE
SLIM_API void
TBrowser_PanePaint(TBrowser *self, TBrowserPane *in_pane, TAWSDrawContext in_dc, TRect *in_rect)
{
	TRect rect;
	
	if (!in_pane || !in_dc || !in_rect)
		return;

	TRect_SetRect(&rect, in_rect);
	
#ifdef SLIM_CONFIG_USE_DRAWATONCE 
	if (self->fEnableDrawAtOnce)
	{
		if (in_pane->fBrowserWindow->fWinState == SLIM_BROWSER_WINSTATE_DOCDONE)
#endif

	if (in_pane == in_pane->fBrowserWindow->fRootPane) {
		TPWSContext_CalcDrawDemagRect(in_pane->fBrowserWindow->fPlateWindowContext, &rect);
		PWSSetRootPaneClipRect(in_pane->fAWSPane, in_dc, &rect);
	}

	TBrowserPane_OnPaint(in_pane, in_dc, &rect);

	/* If the "in_dc" is not release by the fReleaseDrawContexProc, the RootPaneClipRect is not cleared. */
	TPWSContext_ClearRootPaneClipRect(in_pane->fBrowserWindow->fPlateWindowContext);

	
#ifdef SLIM_CONFIG_USE_DRAWATONCE
	}else{

	
		if (in_pane == in_pane->fBrowserWindow->fRootPane) {
			TPWSContext_CalcDrawDemagRect(in_pane->fBrowserWindow->fPlateWindowContext, &rect);
			PWSSetRootPaneClipRect(in_pane->fAWSPane, in_dc, &rect);
		}

		TBrowserPane_OnPaint(in_pane, in_dc, &rect);
		TPWSContext_ClearRootPaneClipRect(in_pane->fBrowserWindow->fPlateWindowContext);
	}
#endif
}
#else
SLIM_API void
TBrowser_PanePaint(TBrowser *self, TBrowserPane *in_pane, TAWSDrawContext in_dc, TRect *in_rect)
{
	if (!in_pane || !in_dc || !in_rect)
		return;

	TBrowserPane_OnPaint(in_pane, in_dc, in_rect);
}
#endif

SLIM_API void
TBrowser_PanePaintByOriginalCoordinate(TBrowser *self, TBrowserPane *in_pane, TAWSDrawContext in_dc, TRect *in_rect)
{
	if (!in_pane || !in_dc || !in_rect)
		return;
	TBrowserPane_OnPaint(in_pane, in_dc, in_rect);
#ifdef SLIM_CONFIG_USE_PLATE
	/* If the "in_dc" is not release by the fReleaseDrawContexProc, the RootPaneClipRect is not cleared. */
	TPWSContext_ClearRootPaneClipRect(in_pane->fBrowserWindow->fPlateWindowContext);
#endif
}

SLIM_API void
TBrowser_WindowSetQueryRequestInclMask(TBrowser *self, TBrowserWindow *in_window, slim_int in_mask)
{
	TBrowserWindow_SetQueryRequestInclMask(in_window, in_mask);
}

SLIM_API slim_bool
TBrowser_WindowParentFrame(TBrowser *self, TBrowserWindow *in_window)
{
	return TBrowserWindow_ParentFrame(in_window);
}

SLIM_API slim_bool
TBrowser_WindowHasNextFrame(TBrowser *self, TBrowserWindow *in_window)
{
	return TBrowserWindow_HasNextFrame(in_window);
}

SLIM_API void
TBrowser_WindowNextFrame(TBrowser *self, TBrowserWindow *in_window)
{
	TBrowserWindow_NextFrame(in_window);
}

SLIM_API void
TBrowser_WindowPrevFrame(TBrowser *self, TBrowserWindow *in_window)
{
	TBrowserWindow_PrevFrame(in_window);
}

SLIM_API slim_bool
TBrowser_WindowHasNextSplitFrame(TBrowser *self, TBrowserWindow *in_window)
{
	return TBrowserWindow_HasNextSplitFrame(in_window);
}

SLIM_API void
TBrowser_WindowNextSplitFrame(TBrowser *self, TBrowserWindow *in_window)
{
	TBrowserWindow_NextSplitFrame(in_window);
}

SLIM_API void
TBrowser_WindowPrevSplitFrame(TBrowser *self, TBrowserWindow *in_window)
{
	TBrowserWindow_PrevSplitFrame(in_window);
}

SLIM_API TBrowserPane *
TBrowser_WindowSearchParentFrame(TBrowser *self, TBrowserWindow *in_window, TBrowserPane *in_pane)
{
	return TBrowserWindow_SearchParentFrame(in_window, in_pane);
}

SLIM_API TBrowserPane *
TBrowser_WindowSearchNextFrame(TBrowser *self, TBrowserWindow *in_window, TBrowserPane *in_pane)
{
	return TBrowserWindow_SearchNextFrame(in_window, in_pane, slim_false);
}

SLIM_API TBrowserPane *
TBrowser_WindowSearchNextSplitFrame(TBrowser *self, TBrowserWindow *in_window, TBrowserPane *in_pane)
{
	return TBrowserWindow_SearchNextFrame(in_window, in_pane, slim_true);
}

SLIM_API TBrowserPane *
TBrowser_WindowSearchPrevFrame(TBrowser *self, TBrowserWindow *in_window, TBrowserPane *in_pane)
{
	return TBrowserWindow_SearchPrevFrame(in_window, in_pane, slim_false);
}

SLIM_API TBrowserPane *
TBrowser_WindowSearchPrevSplitFrame(TBrowser *self, TBrowserWindow *in_window, TBrowserPane *in_pane)
{
	return TBrowserWindow_SearchPrevFrame(in_window, in_pane, slim_true);
}

/* user action */
#define TBrowser_WindowSetLocation(self,window,url,by) (TBrowser_WindowSetLocationX((self),(window),(url),slim_nil,(by),SLIM_CHARSET_UNKNOWN))
#define TBrowser_WindowSetLocationWithReferer(self,window,url,referer,by) (TBrowser_WindowSetLocationX((self),(window),(url),(referer),(by),SLIM_CHARSET_UNKNOWN))

/* action */
SLIM_API slim_bool
TBrowser_WindowSetLocationX(TBrowser *self, TBrowserWindow *in_window, slim_char *in_url,
							TURLString in_referer, slim_int in_by, slim_int in_charset)
{
	/* this API assumes in_url is not escaped */
	TBrowserPane *pane;
	TContentRequest req;
	slim_bool result;
	slim_int err, charset, url_charset;
	TURLString url;

	if (!in_window)
		return slim_false;
	pane = TBrowserWindow_RootPane(in_window);
	if (!pane)
		return slim_false;

	if (in_charset == SLIM_CHARSET_UNKNOWN) {
		/* Ugh! needs charset. */
		charset = LangSetInfo_GetArchCharSet(self->fI18NConverterClass.fArchLangSet);
	} else {
		charset = in_charset;
	}

	url_charset = charset;
	if(CharSetInfo_GetLangSet(charset) == SLIM_I18N_LANGSET_UNIVERSAL){
		url_charset = SLIM_CHARSET_UTF_8;
	}
	/* in_url may be not escaped, so escape it (nocdata) */
	/* If in_url has already been escaped, url will be equal to in_url */
	err = URLString_MakeEscapedAbsURL(slim_nil, in_url, slim_strlen(in_url), charset, url_charset,
		&self->fURLSchemeInfoClass, &url, &url_charset);
	if (err != SLIM_E_OK)
		return slim_false;

	err = TContentRequest_I18NInitializeUS(&req, &self->fContentClass, in_by, SLIM_CONTENT_METHOD_GET,
		in_referer, url, url_charset, slim_nil);
	if ((err != SLIM_E_OK) || (req.fSchemeID == SLIM_URL_SCHEME_UNKNOWN)){
		if ((err == SLIM_E_INVAL) || (req.fSchemeID == SLIM_URL_SCHEME_UNKNOWN)) {
			TBrowser_PostError(self, SLIM_BROWSER_ERROR_TYPE_WINDOW, in_window, SLIM_BROWSER_ERROR_BADURL, url, 0);
		}
		if (err == SLIM_E_OK)
			TContentRequest_Finalize(&req);
		TURLString_Delete(url);
		return slim_false; /* SLIM_E_NOMEM, SLIM_E_INVAL, SCHEME_UNKNOWN */
	}
	TURLString_Delete(url);
	result = TBrowserPane_SetLocation(pane, slim_nil, &req);
	TContentRequest_Finalize(&req);
	return result;
}

SLIM_API slim_bool
TBrowser_PaneReload(TBrowser *self, TBrowserPane *in_pane, slim_int in_mode)
{
	slim_int flag, err;

	if (!in_pane) {
		return slim_false;
	}
	switch (in_mode) {
	case SLIM_RELOAD_MODE_FORCE_ALL:
		flag = SLIM_CONTENT_CACHE_NOCACHE;
		break;
	case SLIM_RELOAD_MODE_NORMAL_ALL:
		flag = SLIM_CONTENT_CACHE_REVALIDATE;
		break;
	case SLIM_RELOAD_MODE_WEAK_ALL:
		flag = SLIM_CONTENT_CACHE_NETFIRST;
		break;
	default:
		return slim_false;
	}
	err = TBrowserPane_Reload(in_pane, slim_nil, flag, slim_nil /* invoker info */, slim_false /* not frame */);
	if (err != SLIM_E_OK) {
		return slim_false;
	}
	return slim_true;
}

SLIM_API slim_bool
TBrowser_WindowReload(TBrowser *self, TBrowserWindow *in_window, slim_int in_mode)
{
	if (!in_window)
		return slim_false;
	return TBrowser_PaneReload(self, TBrowserWindow_RootPane(in_window), in_mode);
}

SLIM_API void
TBrowser_PaneSetAutoReload(TBrowser *self, TBrowserPane *in_pane, slim_int in_mode, slim_int in_interval)
{
	in_pane->fAutoReloadMode = in_mode;
	in_pane->fAutoReloadTime = in_interval;
	if (in_interval >= 0) {
		if (in_pane->fAutoReloadFlag & SLIM_PANE_AUTORELOAD_RELOADABLE) {
			in_pane->fAutoReloadFlag |= SLIM_PANE_AUTORELOAD_START;
			in_pane->fAutoReloadStart = slimGetTickCount();
		}
		TBrowser_WakeUpApplication(self);
	} else {
		in_pane->fAutoReloadFlag &= ~SLIM_PANE_AUTORELOAD_START;
	}
}

SLIM_API void
TBrowser_WindowAbort(TBrowser *self, TBrowserWindow *in_window)
{
	if (!in_window)
		return;
	TBrowserWindow_Abort(in_window, SLIM_PANE_ABORT_CONTENT);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_WindowAbortScript(TBrowser *self, TBrowserWindow *in_window)
{
	if (!in_window)
		return;
	TBrowserPane_AbortScript(TBrowserWindow_RootPane(in_window));
#ifdef SLIM_CONFIG_USE_WMLSCRIPT
	/*
	 * Abort WMLScript
	 */
	if (!WMLScript_IsKilled()) {
		if (WMLScriptUtil_IsWMLBrowserWindow(in_window))
			WMLScript_Abort();
	}
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_PaneResetForm(TBrowser *self, TBrowserPane *in_pane)
{
	TPageDepot *depot;
	slim_pix pix;

	if (!in_pane || !in_pane->fContent)
		return;

	depot = &in_pane->fPageDepot;
	pix = TPageDepot_FirstChild(depot, depot->fPageFormList);
	/* the first item is not valid form (for missing parent form items) */
	if (pix)
		pix = TPageDepot_NextItem(depot, pix);
	while (pix) {
		TPageDepot_ResetForm(depot, pix);
		pix = TPageDepot_NextItem(depot, pix);
	}
	TBrowser_WakeUpApplication(self);
}

SLIM_API slim_bool
TBrowser_WindowIsFormChanged(TBrowser *self, TBrowserWindow *in_window)
{
	TBrowserPane *root;
	TBrowserPane *pane;
	TBrowserPaneTraverse trav;
	TPageDepot *depot;
	TPageEventTarget *event_target;
	TPageEditor *editor;
	TEditorItem_Element *element;
	TEditorItem_Inline *inline_item;
	TEditorItem_Input *input_item;
	slim_int dir;
	slim_pix pix, input_pix;

	if (!in_window)
		return slim_false;

	if (in_window->fFocusedPane) {
		pane = in_window->fFocusedPane; 
		depot = TBrowserPane_PageDepot(pane);
		editor = TBrowserPane_PageEditor(pane);
		pix = pane->fFocusedEventTarget;
		if (pix && pane->fContent && !MIMEInfo_IDIsWML(&self->fMIMEInfoClass, TContent_ContentType(pane->fContent))){
			input_pix = slim_pix_nil;
			event_target = TPageDepot_LockItem(depot, pix);
			if (event_target->fEventTargetFlag & SLIM_PAGEEVENT_TARGET_CONTROL) {
				element = TPageEditor_LocateItem(editor, event_target->fEditorElement);
				if (element->fBox) {
					inline_item = TPageEditor_LocateItem(editor, element->fBox);
					input_item = TPageEditor_LocateItem(editor, inline_item->fParagraphItem);
					if (input_item->fType->fID == SLIM_EDITOR_TYPEID_INPUT)
						input_pix = input_item->fPageInput;
					TPageEditor_UnlocateItem(editor, inline_item->fParagraphItem);
					TPageEditor_UnlocateItem(editor, element->fBox);
				}
				TPageEditor_UnlocateItem(editor, event_target->fEditorElement);
			}
			if (input_pix) {
				if(TPageDepot_CheckChangeInputValue(depot, input_pix)) {
					TPageDepot_UnlockItem(depot, pix);
					return slim_true;
				}
			}
			TPageDepot_UnlockItem(depot, pix);
		}
	}
	
	root = TBrowserWindow_RootPane(in_window);
	if (!root)
		return slim_false;
	TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
	for (;;) {
		if (TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP))
			break;
		TBrowserPaneTraverse_Next(&trav, &pane, &dir);
		if ((dir == SLIM_DOWN) && !TBrowserPane_IsFrameSet(pane)) {
			if (pane->fContent) {
				if (pane->fPageDepot.fFlag & SLIM_DEPOT_FORMCHANGED)
					return slim_true;
			}
		}
	}
	return slim_false;
}

SLIM_API void
TBrowser_PaneScrollTo(TBrowser *self, TBrowserPane *in_pane, slim_int in_x, slim_int in_y)
{
	if (!in_pane)
		return;
	TBrowserPane_ScrollTo(in_pane, in_x, in_y);
	TBrowser_WakeUpApplication(self); /* for on demand image decoding */
}

SLIM_API void
TBrowser_PaneScrollBy(TBrowser *self, TBrowserPane *in_pane, slim_int in_dx, slim_int in_dy)
{
	if (!in_pane)
		return;
	TBrowserPane_ScrollBy(in_pane, in_dx, in_dy);
	TBrowser_WakeUpApplication(self); /* for on demand image decoding */
}

/*
 * UI Event handling
 */

/* obsolete */
SLIM_API void
TBrowser_EnableAutomaticMouseClick(TBrowser *self, slim_bool in_enable)
{
	if (in_enable)
		self->fPageDepotClass.fFlag |= SLIM_DEPOT_ENABLE_AUTOMATIC_MOUSECLICK;
	else
		self->fPageDepotClass.fFlag &= ~SLIM_DEPOT_ENABLE_AUTOMATIC_MOUSECLICK;
}

SLIM_API slim_bool
TBrowser_WindowNotifyAccessKey(TBrowser *self, TBrowserWindow *in_wnd, slim_int in_access_key)
{
	slim_bool processed;
	if (!in_wnd || !in_wnd->fFocusedPane)
		return slim_false;
	processed = TPageEditor_NotifyAccessKey(TBrowserPane_PageEditor(in_wnd->fFocusedPane), in_access_key);
	TBrowser_WakeUpApplication(self);
	return processed;
}

static void
TBrowser_WindowNotifyKeyEvent(TBrowser *self, TBrowserWindow *in_wnd, slim_int in_type, slim_int in_code, slim_int in_char, slim_int in_modifier, slim_pix in_param_pix)
{
	TAWSEvent event;
	if (!in_wnd)
		return;
	TAWSEvent_InitKeyEventWithParam(&event, in_type, in_code, in_char, in_modifier, in_param_pix);
	TBrowserWindow_NotifyActionEvent(in_wnd, &event);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_WindowNotifyKeyPressWithParam(TBrowser *self, TBrowserWindow *in_wnd, slim_int in_code, slim_int in_char, slim_int in_modifier, slim_pix in_param_pix)
{
	TBrowser_WindowNotifyKeyEvent(self, in_wnd, SLIM_EVENT_KEYPRESS, in_code, in_char, in_modifier, in_param_pix);
}

SLIM_API void
TBrowser_WindowNotifyKeyReleaseWithParam(TBrowser *self, TBrowserWindow *in_wnd, slim_int in_code, slim_int in_char, slim_int in_modifier, slim_pix in_param_pix)
{
	TBrowser_WindowNotifyKeyEvent(self, in_wnd, SLIM_EVENT_KEYRELEASE, in_code, in_char, in_modifier, in_param_pix);
}

/* Pane */

static void
TBrowser_PaneNotifyMouseEvent(TBrowser *self, TBrowserPane *in_pane, slim_int in_type, slim_int in_x, slim_int in_y,
							  slim_int in_button, slim_int in_modifier, slim_int in_wheel_delta, slim_int in_detail, slim_pix in_param_pix)
{
	TAWSEvent event;

	if (!in_pane)
		return;
	TAWSEvent_InitMouseEventWithParam2(&event, in_type, in_x, in_y, in_modifier, in_button, in_wheel_delta, in_detail, in_param_pix);
	TBrowserPane_NotifyUIEvent(in_pane, &event);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_PaneNotifyMouseMoveWithParam(TBrowser *self, TBrowserPane *in_pane, slim_int in_x, slim_int in_y, slim_int in_modifier, slim_pix in_param_pix)
{
	TBrowser_PaneNotifyMouseEvent(self, in_pane, SLIM_EVENT_MOUSEMOVE, in_x, in_y, SLIM_MOUSEBUTTON_NONE, in_modifier, 0, 0, in_param_pix);
}

SLIM_API void
TBrowser_PaneNotifyMouseDragWithParam(TBrowser *self, TBrowserPane *in_pane, slim_int in_x, slim_int in_y, slim_int in_modifier, slim_pix in_param_pix)
{
	TBrowser_PaneNotifyMouseEvent(self, in_pane, SLIM_EVENT_MOUSEMOVE, in_x, in_y, SLIM_MOUSEBUTTON_NONE, in_modifier | SLIM_MOUSE_LEFT_MASK /* Ugh!: */, 0, 0, in_param_pix);
}

SLIM_API void
TBrowser_PaneNotifyMouseDownWithParam(TBrowser *self, TBrowserPane *in_pane, slim_int in_x, slim_int in_y,
							 slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_pix)
{
	TBrowser_PaneNotifyMouseEvent(self, in_pane, SLIM_EVENT_MOUSEDOWN, in_x, in_y, in_button, in_modifier, 0, in_detail, in_param_pix);
}

SLIM_API void
TBrowser_PaneNotifyMouseUpWithParam(TBrowser *self, TBrowserPane *in_pane, slim_int in_x, slim_int in_y,
						   slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_pix)
{
	TBrowser_PaneNotifyMouseEvent(self, in_pane, SLIM_EVENT_MOUSEUP, in_x, in_y, in_button, in_modifier, 0, in_detail, in_param_pix);
}

SLIM_API void
TBrowser_PaneNotifyMouseWheelWithParam(TBrowser *self, TBrowserPane *in_pane, slim_int in_x, slim_int in_y,
							  slim_int in_modifier, slim_int in_wheel_delta, slim_int in_detail, slim_pix in_param_pix)
{
	TBrowser_PaneNotifyMouseEvent(self, in_pane, SLIM_EVENT_MOUSEWHEEL, in_x, in_y, SLIM_MOUSEBUTTON_NONE, in_modifier, in_wheel_delta, in_detail, in_param_pix);
}

SLIM_API void
TBrowser_PaneNotifyClickWithParam(TBrowser *self, TBrowserPane *in_pane, slim_int in_x, slim_int in_y,
						   slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_pix)
{
	TBrowser_PaneNotifyMouseEvent(self, in_pane, SLIM_EVENT_CLICK, in_x, in_y, in_button, in_modifier, 0, in_detail, in_param_pix);
}

SLIM_API void
TBrowser_PaneNotifyDblClickWithParam(TBrowser *self, TBrowserPane *in_pane, slim_int in_x, slim_int in_y,
							slim_int in_button, slim_int in_modifier, slim_pix in_param_pix)
{
	TBrowser_PaneNotifyMouseEvent(self, in_pane, SLIM_EVENT_DBLCLICK, in_x, in_y, in_button, in_modifier, 0, 2, in_param_pix);
}

SLIM_API void
TBrowser_PaneNotifyContextMenuWithParam(TBrowser *self, TBrowserPane *in_pane, slim_int in_x, slim_int in_y,
							   slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_pix)
{
	TBrowser_PaneNotifyMouseEvent(self, in_pane, SLIM_EVENT_CONTEXTMENU, in_x, in_y, in_button, in_modifier, 0, in_detail, in_param_pix);
}

/* PageInput */

static void
TBrowser_PageInputNotifyKeyEvent(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
								 slim_int in_event_type, slim_int in_option_index, slim_opaque in_awsoptgroup,
								 slim_int in_code, slim_int in_char, slim_int in_modifier, slim_pix in_param_pix)
{
	TAWSEvent event;

	if (in_pix == slim_pix_nil || in_pane == slim_nil)
		return;
	TAWSEvent_InitKeyEventWithParam(&event, in_event_type, in_code, in_char, in_modifier, in_param_pix);
	event.fPageInputPix = in_pix;
	event.fOptionIndex = in_option_index;
	event.fAWSOptGroup = in_awsoptgroup;
	TBrowserPane_NotifyUIEvent(in_pane, &event);
	TBrowser_WakeUpApplication(self);
}

static void
TBrowser_PageInputNotifyMouseEvent(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_event_type,
								   slim_int in_option_index, slim_opaque in_awsoptgroup,
								   slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier,
								   slim_int in_wheel_delta, slim_int in_detail, slim_pix in_param_pix)
{
	TAWSEvent event;

	if (in_pix == slim_pix_nil || in_pane == slim_nil)
		return;
	TAWSEvent_InitMouseEventWithParam2(&event, in_event_type, in_x, in_y, in_modifier, in_button, in_wheel_delta, in_detail, in_param_pix);
	event.fPageInputPix = in_pix;
	event.fOptionIndex = in_option_index;
	event.fAWSOptGroup = in_awsoptgroup;
	TBrowserPane_NotifyUIEvent(in_pane, &event);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_PageInputNotifyKeyPressWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
								 slim_int in_code, slim_int in_char, slim_int in_modifier, slim_pix in_param_pix)
{
	TBrowser_PageInputNotifyKeyEvent(self, in_pane, in_pix, SLIM_EVENT_KEYPRESS,
									 -1, slim_nil, in_code, in_char, in_modifier, in_param_pix);
}

SLIM_API void
TBrowser_PageInputNotifyKeyReleaseWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
								   slim_int in_code, slim_int in_char, slim_int in_modifier, slim_pix in_param_pix)
{
	TBrowser_PageInputNotifyKeyEvent(self, in_pane, in_pix, SLIM_EVENT_KEYRELEASE,
									 -1, slim_nil, in_code, in_char, in_modifier, in_param_pix);
}

SLIM_API void
TBrowser_PageInputNotifyMouseDownWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
								  slim_int in_x, slim_int in_y, slim_int in_button,
								  slim_int in_modifier, slim_int in_detail, slim_pix in_param_pix)
{
	TBrowser_PageInputNotifyMouseEvent(self, in_pane, in_pix, SLIM_EVENT_MOUSEDOWN,
									   -1, slim_nil, in_x, in_y, in_button, in_modifier, 0, in_detail, in_param_pix);
}

SLIM_API void
TBrowser_PageInputNotifyMouseUpWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
								slim_int in_x, slim_int in_y, slim_int in_button,
								slim_int in_modifier, slim_int in_detail, slim_pix in_param_pix)
{
	TBrowser_PageInputNotifyMouseEvent(self, in_pane, in_pix, SLIM_EVENT_MOUSEUP,
									   -1, slim_nil, in_x, in_y, in_button, in_modifier, 0, in_detail, in_param_pix);
}

SLIM_API void
TBrowser_PageInputNotifyMouseMoveWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
								  slim_int in_x, slim_int in_y, slim_int in_modifier, slim_pix in_param_pix)
{
	TBrowser_PageInputNotifyMouseEvent(self, in_pane, in_pix, SLIM_EVENT_MOUSEMOVE,
									   -1, slim_nil, in_x, in_y, SLIM_MOUSEBUTTON_NONE, in_modifier, 0, 0, in_param_pix);
}

SLIM_API void
TBrowser_PageInputNotifyMouseWheelWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
								   slim_int in_x, slim_int in_y, slim_int in_modifier,
								   slim_int in_wheel_delta, slim_int in_detail, slim_pix in_param_pix)
{
	TBrowser_PageInputNotifyMouseEvent(self, in_pane, in_pix, SLIM_EVENT_MOUSEWHEEL,
									   -1, slim_nil, in_x, in_y, SLIM_MOUSEBUTTON_NONE, in_modifier,
									   in_wheel_delta, in_detail, in_param_pix);
}

SLIM_API void
TBrowser_PageInputNotifyClickWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
	slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_pix)
{
	TBrowser_PageInputNotifyMouseEvent(self, in_pane, in_pix, SLIM_EVENT_CLICK,
		-1, slim_nil, in_x, in_y, in_button, in_modifier, 0, in_detail, in_param_pix);
}

SLIM_API void
TBrowser_PageInputNotifyDblClickWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
	slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_pix in_param_pix)
{
	TBrowser_PageInputNotifyMouseEvent(self, in_pane, in_pix, SLIM_EVENT_DBLCLICK,
		-1, slim_nil, in_x, in_y, in_button, in_modifier, 0, 2, in_param_pix);
}

SLIM_API void
TBrowser_PageInputNotifyContextMenuWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
	slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_pix)
{
	TBrowser_PageInputNotifyMouseEvent(self, in_pane, in_pix, SLIM_EVENT_CONTEXTMENU,
		-1, slim_nil, in_x, in_y, in_button, in_modifier, 0, in_detail, in_param_pix);
}

SLIM_API void
TBrowser_PageInputNotifyPick(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix)
{
	TAWSEvent event;

	if (in_pix == slim_pix_nil || in_pane == slim_nil)
		return;
	slim_memset(&event, 0, sizeof(TAWSEvent));
	event.fType = SLIM_EVENT_PICK;
	event.fPageInputPix = in_pix;
	TBrowserPane_NotifyUIEvent(in_pane, &event);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_OptionNotifyKeyPressWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
							  slim_int in_option_index, slim_int in_code, slim_int in_char,
							  slim_int in_modifier, slim_pix in_param_pix)
{
	TBrowser_PageInputNotifyKeyEvent(self, in_pane, in_pix, SLIM_EVENT_KEYPRESS,
									 in_option_index, slim_nil, in_code, in_char, in_modifier, in_param_pix);
}

SLIM_API void
TBrowser_OptionNotifyKeyReleaseWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
								slim_int in_option_index, slim_int in_code, slim_int in_char,
								slim_int in_modifier, slim_pix in_param_pix)
{
	TBrowser_PageInputNotifyKeyEvent(self, in_pane, in_pix, SLIM_EVENT_KEYRELEASE,
									 in_option_index, slim_nil, in_code, in_char, in_modifier, in_param_pix);
}

SLIM_API void
TBrowser_OptionNotifyMouseDownWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
							   slim_int in_option_index, slim_int in_x, slim_int in_y,
							   slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_pix)
{
	TBrowser_PageInputNotifyMouseEvent(self, in_pane, in_pix, SLIM_EVENT_MOUSEDOWN,
									   in_option_index, slim_nil, in_x, in_y, in_button, in_modifier, 0, in_detail, in_param_pix);
}

SLIM_API void
TBrowser_OptionNotifyMouseUpWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
							 slim_int in_option_index, slim_int in_x, slim_int in_y,
							 slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_pix)
{
	TBrowser_PageInputNotifyMouseEvent(self, in_pane, in_pix, SLIM_EVENT_MOUSEUP,
									   in_option_index, slim_nil, in_x, in_y, in_button, in_modifier, 0, in_detail, in_param_pix);
}

SLIM_API void
TBrowser_OptionNotifyMouseMoveWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
							   slim_int in_option_index, slim_int in_x, slim_int in_y,
							   slim_int in_modifier, slim_pix in_param_pix)
{
	TBrowser_PageInputNotifyMouseEvent(self, in_pane, in_pix, SLIM_EVENT_MOUSEMOVE,
									   in_option_index, slim_nil, in_x, in_y,
									   SLIM_MOUSEBUTTON_NONE, in_modifier, 0, 0, in_param_pix);
}

SLIM_API void
TBrowser_OptionNotifyMouseWheelWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
								slim_int in_option_index, slim_int in_x, slim_int in_y,
								slim_int in_modifier, slim_int in_wheel_delta, slim_int in_detail, slim_pix in_param_pix)
{
	TBrowser_PageInputNotifyMouseEvent(self, in_pane, in_pix, SLIM_EVENT_MOUSEWHEEL,
									   in_option_index, slim_nil, in_x, in_y,
									   SLIM_MOUSEBUTTON_NONE, in_modifier, in_wheel_delta, in_detail, in_param_pix);
}

SLIM_API void
TBrowser_OptionNotifyClickWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_option_index,
	slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_pix)
{
	TBrowser_PageInputNotifyMouseEvent(self, in_pane, in_pix, SLIM_EVENT_CLICK, in_option_index, slim_nil,
		in_x, in_y, in_button, in_modifier, 0, in_detail, in_param_pix);
}

SLIM_API void
TBrowser_OptionNotifyDblClickWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_option_index,
	slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_pix in_param_pix)
{
	TBrowser_PageInputNotifyMouseEvent(self, in_pane, in_pix, SLIM_EVENT_DBLCLICK, in_option_index, slim_nil,
		in_x, in_y, in_button, in_modifier, 0, 2, in_param_pix);
}

SLIM_API void
TBrowser_OptionNotifyContextMenuWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_option_index,
	slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_pix)
{
	TBrowser_PageInputNotifyMouseEvent(self, in_pane, in_pix, SLIM_EVENT_CONTEXTMENU, in_option_index, slim_nil,
		in_x, in_y, in_button, in_modifier, 0, in_detail, in_param_pix);
}

SLIM_API void
TBrowser_OptGroupNotifyKeyPressWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
								slim_opaque in_awsoptgroup, slim_int in_code, slim_int in_char,
								slim_int in_modifier, slim_pix in_param_pix)
{
	TBrowser_PageInputNotifyKeyEvent(self, in_pane, in_pix, SLIM_EVENT_KEYPRESS,
									 -1, in_awsoptgroup, in_code, in_char, in_modifier, in_param_pix);
}

SLIM_API void
TBrowser_OptGroupNotifyKeyReleaseWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
								  slim_opaque in_awsoptgroup, slim_int in_code, slim_int in_char,
								  slim_int in_modifier, slim_pix in_param_pix)
{
	TBrowser_PageInputNotifyKeyEvent(self, in_pane, in_pix, SLIM_EVENT_KEYRELEASE,
									 -1, in_awsoptgroup, in_code, in_char, in_modifier, in_param_pix);
}

SLIM_API void
TBrowser_OptGroupNotifyMouseDownWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
								 slim_opaque in_awsoptgroup, slim_int in_x, slim_int in_y,
								 slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_pix)
{
	TBrowser_PageInputNotifyMouseEvent(self, in_pane, in_pix, SLIM_EVENT_MOUSEDOWN,
									   -1, in_awsoptgroup, in_x, in_y, in_button, in_modifier, 0, in_detail, in_param_pix);
}

SLIM_API void
TBrowser_OptGroupNotifyMouseUpWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
							   slim_opaque in_awsoptgroup, slim_int in_x, slim_int in_y,
							   slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_pix)
{
	TBrowser_PageInputNotifyMouseEvent(self, in_pane, in_pix, SLIM_EVENT_MOUSEUP,
									   -1, in_awsoptgroup, in_x, in_y, in_button, in_modifier, 0, in_detail, in_param_pix);
}

SLIM_API void
TBrowser_OptGroupNotifyMouseMoveWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
								 slim_opaque in_awsoptgroup, slim_int in_x, slim_int in_y,
								 slim_int in_modifier, slim_pix in_param_pix)
{
	TBrowser_PageInputNotifyMouseEvent(self, in_pane, in_pix, SLIM_EVENT_MOUSEMOVE,
									   -1, in_awsoptgroup, in_x, in_y,
									   SLIM_MOUSEBUTTON_NONE, in_modifier, 0, 0, in_param_pix);
}

SLIM_API void
TBrowser_OptGroupNotifyMouseWheelWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
								  slim_opaque in_awsoptgroup, slim_int in_x, slim_int in_y,
								  slim_int in_modifier, slim_int in_wheel_delta, slim_int in_detail, slim_pix in_param_pix)
{
	TBrowser_PageInputNotifyMouseEvent(self, in_pane, in_pix, SLIM_EVENT_MOUSEWHEEL,
									   -1, in_awsoptgroup, in_x, in_y,
									   SLIM_MOUSEBUTTON_NONE, in_modifier, in_wheel_delta, in_detail, in_param_pix);
}

SLIM_API void
TBrowser_OptGroupNotifyClickWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_opaque in_awsoptgroup,
	slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_pix)
{
	TBrowser_PageInputNotifyMouseEvent(self, in_pane, in_pix, SLIM_EVENT_CLICK, -1, in_awsoptgroup,
		in_x, in_y, in_button, in_modifier, 0, in_detail, in_param_pix);
}

SLIM_API void
TBrowser_OptGroupNotifyDblClickWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_opaque in_awsoptgroup,
	slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_pix in_param_pix)
{
	TBrowser_PageInputNotifyMouseEvent(self, in_pane, in_pix, SLIM_EVENT_DBLCLICK, -1, in_awsoptgroup,
		in_x, in_y, in_button, in_modifier, 0, 2, in_param_pix);
}

SLIM_API void
TBrowser_OptGroupNotifyContextMenuWithParam(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_opaque in_awsoptgroup,
	slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail, slim_pix in_param_pix)
{
	TBrowser_PageInputNotifyMouseEvent(self, in_pane, in_pix, SLIM_EVENT_CONTEXTMENU, -1, in_awsoptgroup,
		in_x, in_y, in_button, in_modifier, 0, in_detail, in_param_pix);
}

#ifdef SLIM_CONFIG_USE_WML
SLIM_API void
TBrowser_PageInputNotifyWMLAction(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix)
{
	TAWSEvent event;
	if (!in_pix || !in_pane)
		return;
	event.fType = SLIM_EVENT_WML_ACTION;
	event.fTargetPane = in_pane;
	event.fPageInputPix = in_pix;
	TBrowserPane_NotifyUIEvent(in_pane, &event);
	TBrowser_WakeUpApplication(self);
}
#endif /* SLIM_CONFIG_USE_WML */

SLIM_API void
TBrowser_PageInputSetCursorContextShape(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
										slim_int in_context_shape, slim_opaque in_userdata)
{
	if (!in_pix || !in_pane)
		return;
	TPageEditor_SetCursorContextShape(TBrowserPane_PageEditor(in_pane),
		in_pix, slim_pix_nil, in_context_shape, in_userdata);
}

/* embed uievent */

static void
TBrowser_EmbedNotifyMouseEvent(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
	slim_int in_type, slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier,
	slim_int in_wheel_delta, slim_int in_detail)
{
	TAWSEvent event;
	if (!in_pane || !in_pix)
		return;
	TAWSEvent_InitMouseEvent2(&event, in_type, in_x, in_y, in_modifier, in_button, in_wheel_delta, in_detail);
	TNSPlugin_HandleEvent(TPageEditor_NSPlugin(TBrowserPane_PageEditor(in_pane)), in_pix, &event);
	TBrowser_WakeUpApplication(self);
}

static void
TBrowser_EmbedNotifyKeyEvent(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
	slim_int in_type, slim_int in_code, slim_int in_char, slim_int in_modifier)
{
	TAWSEvent event;
	if (!in_pane || !in_pix)
		return;
	TAWSEvent_InitKeyEvent(&event, in_type, in_code, in_char, in_modifier);
	TNSPlugin_HandleEvent(TPageEditor_NSPlugin(TBrowserPane_PageEditor(in_pane)), in_pix, &event);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_EmbedNotifyPaint(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, TRect *in_r, TAWSDrawContext in_dc)
{
	TAWSEvent event;
	if (!in_pane || !in_pix)
		return;
	event.fType = SLIM_EVENT_PAINT;
	event.fRect = *in_r;
	event.fAWSDC = in_dc;
	TNSPlugin_HandleEvent(TPageEditor_NSPlugin(TBrowserPane_PageEditor(in_pane)), in_pix, &event);

#ifdef SLIM_CONFIG_USE_PLATE
	/* If the "in_dc" is not release by the fReleaseDrawContexProc, the RootPaneClipRect is not cleared. */
	TPWSContext_ClearRootPaneClipRect(in_pane->fBrowserWindow->fPlateWindowContext);
#endif
}

SLIM_API void
TBrowser_EmbedNotifyMouseDown(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
							  slim_int in_x, slim_int in_y, slim_int in_button,
							  slim_int in_modifier, slim_int in_detail)
{
	TBrowser_EmbedNotifyMouseEvent(self, in_pane, in_pix, SLIM_EVENT_MOUSEDOWN,
		in_x, in_y, in_button, in_modifier, 0, in_detail);
}

SLIM_API void
TBrowser_EmbedNotifyMouseUp(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
							  slim_int in_x, slim_int in_y, slim_int in_button,
							  slim_int in_modifier, slim_int in_detail)
{
	TBrowser_EmbedNotifyMouseEvent(self, in_pane, in_pix, SLIM_EVENT_MOUSEUP,
		in_x, in_y, in_button, in_modifier, 0, in_detail);
}

SLIM_API void
TBrowser_EmbedNotifyMouseMove(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
							  slim_int in_x, slim_int in_y, slim_int in_modifier)
{
	TBrowser_EmbedNotifyMouseEvent(self, in_pane, in_pix, SLIM_EVENT_MOUSEMOVE,
		in_x, in_y, SLIM_MOUSEBUTTON_NONE, in_modifier, 0, 0);
}

SLIM_API void
TBrowser_EmbedNotifyMouseWheel(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
							   slim_int in_x, slim_int in_y, slim_int in_modifier,
							   slim_int in_wheel_delta, slim_int in_detail)
{
	TBrowser_EmbedNotifyMouseEvent(self, in_pane, in_pix, SLIM_EVENT_MOUSEWHEEL,
		in_x, in_y, SLIM_MOUSEBUTTON_NONE, in_modifier, in_wheel_delta, in_detail);
}

SLIM_API void
TBrowser_EmbedNotifyClick(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
	slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail)
{
	TBrowser_EmbedNotifyMouseEvent(self, in_pane, in_pix, SLIM_EVENT_CLICK,
		in_x, in_y, in_button, in_modifier, 0, in_detail);
}

SLIM_API void
TBrowser_EmbedNotifyDblClick(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
	slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier)
{
	TBrowser_EmbedNotifyMouseEvent(self, in_pane, in_pix, SLIM_EVENT_DBLCLICK,
		in_x, in_y, in_button, in_modifier, 0, 2);
}

SLIM_API void
TBrowser_EmbedNotifyContextMenu(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
	slim_int in_x, slim_int in_y, slim_int in_button, slim_int in_modifier, slim_int in_detail)
{
	TBrowser_EmbedNotifyMouseEvent(self, in_pane, in_pix, SLIM_EVENT_CONTEXTMENU,
		in_x, in_y, in_button, in_modifier, 0, in_detail);
}

SLIM_API void
TBrowser_EmbedNotifyKeyPress(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_code, slim_int in_char, slim_int in_modifier)
{
	TBrowser_EmbedNotifyKeyEvent(self, in_pane, in_pix, SLIM_EVENT_KEYPRESS, in_code, in_char, in_modifier);
}

SLIM_API void
TBrowser_EmbedNotifyKeyRelease(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, slim_int in_code, slim_int in_char, slim_int in_modifier)
{
	TBrowser_EmbedNotifyKeyEvent(self, in_pane, in_pix, SLIM_EVENT_KEYRELEASE, in_code, in_char, in_modifier);
}

SLIM_API void
TBrowser_EmbedSetCursorContextShape(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
									slim_int in_context_shape, slim_opaque in_userdata)
{
	if (!in_pix || !in_pane)
		return;
	TPageEditor_SetCursorContextShape(TBrowserPane_PageEditor(in_pane),
		slim_pix_nil, in_pix, in_context_shape, in_userdata);
}

/* accessor */
SLIM_API slim_int
TBrowser_PaneOriginalCharset(TBrowser *self, TBrowserPane *in_pane)
{
	return TBrowserPane_CharSetX(in_pane, SLIM_PANE_CHARSET_ORIGINAL);
}

SLIM_API slim_int
TBrowser_PaneInternalCharset(TBrowser *self, TBrowserPane *in_pane)
{
	return TBrowserPane_CharSetX(in_pane, SLIM_PANE_CHARSET_INTERNAL);
}

SLIM_API TContent
TBrowser_PaneContent(TBrowser *self, TBrowserPane *in_pane)
{
	if (!in_pane)
		return slim_nil;
	return in_pane->fContent;
}

struct TCountImageArg_ {
	TPageDepot *fDepot;
	slim_int fCount;
};
typedef struct TCountImageArg_ TCountImageArg;

static slim_int
PageInclusionList_Foreach_CountValidImage(slim_pix in_pix, TPageInclusion *in_inclusion, slim_opaque in_arg)
{
	TCountImageArg *arg = (TCountImageArg *)in_arg;
	
	if(TPageDepot_IsValidImage(arg->fDepot, in_pix))
		arg->fCount++;
	return SLIM_FOREACH_E_CONTINUE;
}

SLIM_API slim_int
TBrowser_PaneImages(TBrowser *self, TBrowserPane *in_pane)
{
	TCountImageArg arg;
	arg.fDepot = &in_pane->fPageDepot;
	arg.fCount = 0;
	TPageDepot_InclusionList_Foreach(&in_pane->fPageDepot, slim_pix_nil, PageInclusionList_Foreach_CountValidImage, (slim_opaque)&arg);
	return arg.fCount;
}

SLIM_API slim_bool
TBrowser_PanePageElementInfo(TBrowser *self, TBrowserPane *in_pane, slim_int in_x, slim_int in_y,
						 TPageElementInfo *out_info)
{
	if (!in_pane)
		return slim_false;
	TPageEditor_PageElementInfoByXY(TBrowserPane_PageEditor(in_pane), in_x, in_y, out_info);
	return slim_true;
}

SLIM_API slim_bool
TBrowser_PanePageElementInfoByEventTarget(TBrowser *self, TBrowserPane *in_pane, slim_pix in_event_target,
										  TPageElementInfo *out_info)
{
	if (!in_pane)
		return slim_false;
	TPageEditor_PageElementInfoByEventTarget(TBrowserPane_PageEditor(in_pane), in_event_target, out_info);
	return slim_true;
}

SLIM_API TCertList
TBrowser_PaneCertList(TBrowser *self, TBrowserPane *in_pane)
{
	if (in_pane && in_pane->fContent)
		return TContent_CertList(in_pane->fContent);
	else
		return slim_nil;
}

SLIM_API slim_int
TBrowser_OpenCertDB(TBrowser *self, TCertList *out_list)
{
#ifdef SLIM_CONFIG_USE_SSL
	SLIM_ASSERT(out_list != slim_nil);
	SLIM_ASSERT(TBrowser_SSLClass(self) != slim_nil);
	if (out_list == slim_nil)
		return SLIM_E_GENERIC;

	return SSL_OpenCertDB(TBrowser_SSLClass(self), out_list);
#else
	return SLIM_E_GENERIC;
#endif
}

SLIM_API void
TBrowser_CloseCertDB(TBrowser *self, TCertList in_list)
{
#ifdef SLIM_CONFIG_USE_SSL
	SLIM_ASSERT(TBrowser_SSLClass(self) != slim_nil);
	SSL_CloseCertDB(TBrowser_SSLClass(self), in_list);
#endif
}

SLIM_API slim_int
TBrowser_RegisterCertStore(TBrowser *self, TCertStore *in_store)
{
#ifdef SLIM_CONFIG_USE_SSL
	SLIM_ASSERT(TBrowser_SSLClass(self) != slim_nil);
	return SSL_RegisterCertStore(TBrowser_SSLClass(self), in_store);
#else
	return SLIM_E_GENERIC;
#endif
}

SLIM_API void
TBrowser_CloseAllKeepAlive(TBrowser *self)
{
	HTTPStream_CloseAllKeepAlive(TBrowser_HTTPStreamClass(self));
}

/* http auth info */
/*
	in_url != slim_nil
*/
SLIM_API slim_bool
TBrowser_MakeHTTPAuthInfo(TBrowser *self, slim_char *in_url, slim_char *in_realm, 
						  TString *out_user, TString *out_pass, TString *out_realm)
{
#ifdef SLIM_CONFIG_USE_HTTP
	slim_split_ss realm_ss;
	slim_bool result;
	TURLString url = slim_nil;
	THTTPAuthInfo info;

	if (in_url == slim_nil)
		return slim_false;

	url = URLString_NewCS(in_url);
	if (url == slim_nil)
		return slim_false;

	if (in_realm) {
		realm_ss.s = in_realm;
		realm_ss.len = slim_strlen(in_realm);
	}

	THTTPAuthInfo_Tidy(&info, slim_true);

	result = HTTPStream_MakeAuthInfo(
				TBrowser_HTTPStreamClass(self),
				SLIM_HTTP_AUTH_TARGET_PAGE, url, slim_nil, 0, (in_realm ? &realm_ss : slim_nil), &info);

	if (result) {
		if (out_user) {
			THTTPAuthInfo_TransferUser(&info, out_user);
			SLIM_ASSERT(*out_user);
			SLIM_ASSERT(THTTPAuthInfo_User(&info) == slim_nil);
		}
		if (out_pass) {
			THTTPAuthInfo_TransferPass(&info, out_pass);
			SLIM_ASSERT(*out_pass);
			SLIM_ASSERT(THTTPAuthInfo_Pass(&info) == slim_nil);
		}
		if (out_realm) {
			THTTPAuthInfo_TransferRealm(&info, out_realm);
			SLIM_ASSERT(*out_realm);
			SLIM_ASSERT(THTTPAuthInfo_Realm(&info) == slim_nil);
		}
	}

	TURLString_Delete(url);
	THTTPAuthInfo_Tidy(&info, slim_false);	/* delete rest date */

	return result;
#else
	return slim_false;
#endif
}

/* history */
SLIM_API void
TBrowser_WindowHistoryBackForw(TBrowser *self, TBrowserWindow *in_window, slim_int in_n)
{
	if (!in_window)
		return;
	TBrowserHistory_QueryBackForw(&in_window->fHistory, in_n, SLIM_BRWCMD_HISTORY_BACKFORW_BY_USER);
	TBrowser_WakeUpApplication(self);
}

SLIM_API slim_bool
TBrowser_WindowHistoryCanGo(TBrowser *self, TBrowserWindow *in_window, slim_int in_n)
{
	if (!in_window)
		return slim_false;
	return TBrowserHistory_CanBackForw(&in_window->fHistory, in_n);
}

SLIM_API slim_bool
TBrowser_MakeHistoryEntryURL(TBrowser *self, TBrowserWindow *in_window, slim_int in_n,
							 slim_int in_charset, slim_int in_mode, TString *out_url_str)
{
	TURLString url;
	TFixedString fragment;
	slim_char *s;
	slim_int url_chset, frag_chset, len, err;
	slim_bool ok;

	*out_url_str = slim_nil;
	if (!in_window)
		return slim_false;
	ok = TBrowserHistory_MakeURLTitle(&in_window->fHistory, in_n,
		&url, &url_chset, &fragment, &frag_chset, slim_nil, slim_nil);
	if (!ok)
		return slim_false;

	if (fragment == slim_nil) {
		s = slim_nil;
		len = 0;
	} else {
		s = TFixedString_Lock(fragment);
		len = TFixedString_Length(fragment);
	}
	err = URLSchemeInfo_ConvertURLReadableX(TBrowser_URLSchemeInfoClass(self),
		url, url_chset, s, len, frag_chset, in_charset, in_mode, out_url_str);
	TURLString_Delete(url);
	if (fragment) {
		TFixedString_Unlock(fragment);
		TFixedString_Delete(fragment);
	}
	if (err != SLIM_E_OK)
		return slim_false;
	return slim_true;
}

SLIM_API slim_bool
TBrowser_MakeHistoryEntryTitle(TBrowser *self, TBrowserWindow *in_window, slim_int in_n,
							   slim_int in_charset, TString *out_title_str)
{
	TString title, conv_title;
	TStringFormatCookie cookie;
	slim_int charset;
	slim_bool ok;

	*out_title_str = slim_nil;
	if (!in_window)
		return slim_false;
	ok = TBrowserHistory_MakeURLTitle(&in_window->fHistory, in_n,
		slim_nil, slim_nil, slim_nil, slim_nil, &title, &charset);
	if (!ok)
		return slim_false;
	if (charset == in_charset) {
		*out_title_str = title;
	} else if (title) {
		conv_title = String_NewSS(slim_nil, 0);
		if (conv_title) {
			TString_ContinueFormat(conv_title, &cookie, 0);
			ok = TString_FormatConvertedSS(conv_title, &cookie,
				TString_Lock(title), TString_Length(title),
				in_charset, charset, slim_nil);
			TString_Unlock(title);
			TString_EndFormat(conv_title, &cookie);
			if (ok)
				*out_title_str = conv_title;
			else
				TString_Delete(conv_title);
		} else {
			ok = slim_false;
		}
		TString_Delete(title);
	}
	return ok;
}

SLIM_API void
TBrowser_WindowHistoryClear(TBrowser *self, TBrowserWindow *in_window, slim_bool in_back, slim_bool in_forw)
{
	if (!in_window)
		return;
	TBrowserHistory_Clear(&in_window->fHistory, in_back, in_forw);
}

SLIM_API slim_int
TBrowser_WindowSerializeHistory(TBrowser *self, TBrowserWindow *in_win, void *out_buf, slim_int in_buf_len)
{
	TSerializable obj;

	TBrowserHistory_RememberFormValue(&in_win->fHistory);
	TBrowserHistory_GetSerializable(&in_win->fHistory, &obj);
	return TBrowser_SimpleSerialize(self, &obj, out_buf, in_buf_len);
}

SLIM_API slim_int
TBrowser_WindowDeserializeHistory(TBrowser *self, TBrowserWindow *in_win, void *in_buf, slim_int in_buf_len)
{
	TDeserializable obj;

	TBrowserHistory_MakeEmpty(&in_win->fHistory);
	TBrowserHistory_GetDeserializable(&in_win->fHistory, &obj);
	return TBrowser_SimpleDeserialize(self, &obj, in_buf, in_buf_len);
}

/* command queue management */
SLIM_API slim_int
TBrowser_CommandNum(TBrowser *self)
{
	return TBrowserCommandQueue_Length(&self->fCommandQueue);
}

slim_bool
TBrowser_CommandPost(TBrowser *self, TBrowserCommand *in_command)
{

#ifdef SLIM_CONFIG_USE_DRAWATONCE 
	if (self->fSyncCommandhandler)
	{
		(*self->fSyncCommandhandler)(self,in_command);
	}
#endif

	if(TBrowserCommandQueue_Push(&self->fCommandQueue, in_command)){
		if (!TBrowser_IsProgressActive(self))
			TBrowser_WakeUpApplication(self);
		return slim_true;
	} else
		return slim_false;
}

#ifdef SLIM_CONFIG_USE_DRAWATONCE 
void TBrowserSyncCommandHandler_Initialize(TBrowser* self, SyncCommandHandler in_proc)
{
	self->fSyncCommandhandler = in_proc;
}
#endif

SLIM_API TBrowserCommand *
TBrowser_CommandLock(TBrowser *self, slim_int in_n)
{
	slim_pix pix;
	pix = TBrowserCommandQueue_Nth(&self->fCommandQueue, in_n);
	if(!pix)
		return slim_nil;
	return TBrowserCommandQueue_Lock(&self->fCommandQueue, pix);
}

SLIM_API void
TBrowser_CommandUnlock(TBrowser *self, slim_int in_n)
{
	slim_pix pix;
	pix = TBrowserCommandQueue_Nth(&self->fCommandQueue, in_n);
	if(pix)
		TBrowserCommandQueue_Unlock(&self->fCommandQueue, pix);
}

SLIM_API TBrowserCommand *
TBrowser_CommandFetch(TBrowser *self, slim_int in_n)
{
	slim_pix pix;
	pix = TBrowserCommandQueue_Nth(&self->fCommandQueue, in_n);
	if(!pix)
		return slim_nil;
	return TBrowserCommandQueue_Fetch(&self->fCommandQueue, pix);
}

TBrowserCommand *
TBrowser_CommandFetchMatched(TBrowser *self, TBRCmdMatchParam *in_param)
{
	slim_pix pix;
	pix = TBrowserCommandQueue_Find(&self->fCommandQueue, in_param);
	if(!pix)
		return slim_nil;
	return TBrowserCommandQueue_Fetch(&self->fCommandQueue, pix);
}

SLIM_API slim_bool
TBrowser_CommandRemand(TBrowser *self, TBrowserCommand *in_cmd)
{
	slim_pix pix;

	pix = TBrowserCommandQueue_Remand(&self->fCommandQueue, in_cmd);
	if (!TBrowser_IsProgressActive(self))
		TBrowser_WakeUpApplication(self);
	return (pix != slim_pix_nil) ? slim_true : slim_false;
}

SLIM_API slim_bool
TBrowser_CommandPeek(TBrowser *self, slim_int in_n, TBrowserCommand *out_command)
{
	TBrowserCommand *cmd;

	cmd = TBrowser_CommandLock(self, in_n);
	if(!cmd)
		return slim_false;

	*out_command = *cmd;
	TBrowser_CommandUnlock(self, in_n);
	return slim_true;
}

/* Ugh! deprecated; DO NOT use */
slim_bool
TBrowser_CommandGet(TBrowser *self, slim_int in_n, TBrowserCommand *out_command)
{
	slim_pix pix;
	TBrowserCommand *cmd;
	if(TBrowserCommandQueue_IsLocked(&self->fCommandQueue))
		return slim_false;
	pix = TBrowserCommandQueue_Nth(&self->fCommandQueue, in_n);
	if(!pix)
		return slim_false;
	cmd = TBrowserCommandQueue_Lock(&self->fCommandQueue, pix);
	*out_command = *cmd;
	TBrowserCommandQueue_Unlock(&self->fCommandQueue, pix);
	TBrowserCommandQueue_RemoveWithoutTidy(&self->fCommandQueue, pix);
	return slim_true;
}


/* focus, activate */
slim_bool
TFocusMoveInfo_NextTargetVector(TFocusMoveInfo *self, slim_int in_dir, slim_int *out_x, slim_int *out_y)
{
	TPageLayout *layout;
	slim_int dx, dy;
	TRect *r;
	if(!TFocusMoveInfo_FocusedPane(self) || !TFocusMoveInfo_FocusTarget(self, in_dir)){
		*out_x = *out_y = 0;
		return slim_false;
	}
	layout = &TFocusMoveInfo_FocusedPane(self)->fPageLayout;

	r = TFocusMoveInfo_TargetRect(self, in_dir);
	dx = r->fX - layout->fDisplayLeft;
	dy = r->fY - layout->fDisplayTop;
	if(dx > 0){
		*out_x = SLIM_MAX(0, dx - TPageLayout_ContentWidth(layout));
	}else{
		*out_x = SLIM_MIN(0, dx + r->fWidth);
	}
	if(dy > 0){
		*out_y = SLIM_MAX(0, dy - TPageLayout_ContentHeight(layout));
	}else{
		*out_y = SLIM_MIN(0, dy + r->fHeight);
	}
	return slim_true;
}

slim_bool
TFocusMoveInfo_IsTabIndexEnabled(TFocusMoveInfo *self)
{
	if(!TFocusMoveInfo_FocusedPane(self))
		return slim_false;
	return TBrowserPane_IsTabIndexEnabled(TFocusMoveInfo_FocusedPane(self));
}

SLIM_API void
TBrowser_FocusMoveInfo(TBrowser *self, TBrowserWindow *in_window, TFocusMoveInfo *out_info,
					   slim_int in_dx, slim_int in_dy)
{
	if (!in_window)
		return;
	TBrowserWindow_FocusMoveInfo(in_window, out_info, slim_pix_nil, in_dx, in_dy);
}

SLIM_API void
TBrowser_FocusMoveInfoByTarget(TBrowser *self, TBrowserWindow *in_window, TFocusMoveInfo *out_info,
							   slim_pix in_target_pix, slim_int in_dx, slim_int in_dy)
{
	if (!in_window)
		return;
	TBrowserWindow_FocusMoveInfo(in_window, out_info, in_target_pix, in_dx, in_dy);
}

SLIM_API void
TBrowser_FocusMoveInfoByLastFocusedTarget(TBrowser *self, TBrowserWindow *in_window,
										  TFocusMoveInfo *out_info, slim_int in_dx, slim_int in_dy)
{
	slim_pix pix;
	TPageDepot *depot;
	TPageLayout *layout;
	TPageEventTarget *evt;
	TRect dr, r;
	slim_bool viewable;

	if (!in_window)
		return;
	if (!in_window->fFocusedPane)
		pix = slim_pix_nil;
	else if (in_window->fFocusedPane->fFocusedEventTarget)
		pix = in_window->fFocusedPane->fFocusedEventTarget;
	else
		pix = in_window->fFocusedPane->fLastFocusedEventTarget;
	TBrowserWindow_FocusMoveInfo(in_window, out_info, pix, in_dx, in_dy);
	if (pix || !in_window->fFocusedPane ||
		!(self->fPref.fTabOrder & SLIM_PREF_TABORDER_USE_DOCTREE) ||
		!TBrowserPane_IsTabIndexEnabled(in_window->fFocusedPane) ||
		TPageEditor_IsSelectImageMode(TBrowserPane_PageEditor(in_window->fFocusedPane)))
		return;

	depot = &in_window->fFocusedPane->fPageDepot;
	layout = &in_window->fFocusedPane->fPageLayout;
	TRect_SetXYWH(&dr, 0, 0, layout->fDocumentWidth, layout->fDocumentHeight);
	pix = TPageDepot_FindNeighborEventTargetX(depot, slim_pix_nil, SLIM_EVT_PREV, in_dx, in_dy, &dr, &viewable, &r);
	if (pix) {
		evt = TPageDepot_LocateItem(depot, pix);
		if (evt->fTabIndex > 0) {
			out_info->fEventTarget[SLIM_EVT_PREV] = pix;
			out_info->fTargetViewable[SLIM_EVT_PREV] = viewable;
			out_info->fTargetRect[SLIM_EVT_PREV] = r;
		}
		TPageDepot_UnlocateItem(depot, pix);
	}
	pix = TPageDepot_FindNeighborEventTargetX(depot, slim_pix_nil, SLIM_EVT_NEXT, in_dx, in_dy, &dr, &viewable, &r);
	if (pix) {
		evt = TPageDepot_LocateItem(depot, pix);
		if (evt->fTabIndex > 0) {
			out_info->fEventTarget[SLIM_EVT_NEXT] = pix;
			out_info->fTargetViewable[SLIM_EVT_NEXT] = viewable;
			out_info->fTargetRect[SLIM_EVT_NEXT] = r;
		}
		TPageDepot_UnlocateItem(depot, pix);
	}
}

SLIM_API void
TBrowser_SetFocus(TBrowser *self, TBrowserWindow *in_window, TBrowserPane *in_pane, slim_pix in_pix,
				  slim_int in_dx, slim_int in_dy)
{
	if (!in_window)
		return;
	TBrowserWindow_SetFocusScrollBy(in_window, in_pane, in_pix, in_dx, in_dy);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_SetFocusAndScrollIn(TBrowser *self, TBrowserWindow *in_window, TBrowserPane *in_pane, slim_pix in_pix)
{
	if (!in_window)
		return;
	TBrowserWindow_SetFocusX(in_window, in_pane, in_pix, 0, 0, SLIM_WINDOW_SETFOCUS_FLAG_SCROLLIN);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_ScrollFrameIntoView(TBrowser *self, TBrowserWindow *in_window, TBrowserPane *in_pane,
							 slim_pix in_pix, slim_bool in_scroll_target_pane)
{
	TBrowserPane *sel_pane, *view_pane;

	if (!in_window)
		return;
	view_pane = TBrowserWindow_RootPane(in_window);
	sel_pane = TBrowserWindow_SelectedPane(in_window);
	if (TBrowserPane_IsDescendantPane(in_pane, sel_pane))
		view_pane = sel_pane;

	TBrowserWindow_ScrollFrameIntoView(in_window, view_pane, in_pane, in_pix, in_scroll_target_pane);
	TBrowser_WakeUpApplication(self);
}

SLIM_API slim_bool
TBrowser_WindowSelectPane(TBrowser *self, TBrowserWindow *in_window, TBrowserPane *in_pane)
{
	if (!in_window)
		return slim_false;
	if (!TBrowserWindow_SelectPane(in_window, in_pane))
		return slim_false;
	TBrowser_WakeUpApplication(self);
	return slim_true;
}

SLIM_API slim_bool
TBrowser_PaneElementAttrValToStringX(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix,
	slim_char *in_name, slim_int in_len, slim_int in_case, TString *out_value, slim_int in_which)
{
	slim_pix outline_pix;
	if(!in_pane || !in_pix || !in_name || in_len < 1 || !out_value)
		return slim_false;

	switch(in_which){
	case SLIM_PANENODETOSTR_TYPE_FOCUSTARGET:
		outline_pix = TPageDepot_FocusTargetOutlinePix(TBrowserPane_PageDepot(in_pane), in_pix);
		if(!outline_pix)
			return slim_false;
		break;
	case SLIM_PANENODETOSTR_TYPE_OUTLINE:
		outline_pix = in_pix;
		break;
	default:
		return slim_false;
	}

	return TBrowserPane_ElementAttrValToString(in_pane, outline_pix, in_name, in_len, in_case, out_value);
}

SLIM_API slim_bool
TBrowser_PaneElementContentToStringX(TBrowser *self, TBrowserPane *in_pane, slim_pix in_pix, TString *out_content, slim_int in_type)
{
	slim_pix outline_pix;
	if(!in_pane || !in_pix || !out_content)
		return slim_false;

	switch(in_type){
	case SLIM_PANENODETOSTR_TYPE_FOCUSTARGET:
		outline_pix = TPageDepot_FocusTargetOutlinePix(TBrowserPane_PageDepot(in_pane), in_pix);
		if(!outline_pix)
			return slim_false;
		break;
	case SLIM_PANENODETOSTR_TYPE_OUTLINE:
		outline_pix = in_pix;
		break;
	default:
		return slim_false;
	}

	return TBrowserPane_ElementContentToString(in_pane, outline_pix, out_content);
}

SLIM_API slim_pix
TBrowser_PaneGetElementByID(TBrowser *self, TBrowserPane *in_pane, slim_char *in_id, slim_int in_len, TString *out_elem_name)
{
	if(!in_pane || !in_id || in_len < 1)
		return slim_pix_nil;
	return TBrowserPane_GetElementByID(in_pane, in_id, in_len, out_elem_name);
}

SLIM_API TOutlineNodeList *
TBrowser_PaneGetElementsByTagName(TBrowser *self, TBrowserPane *in_pane, slim_char *in_tagname, slim_int in_len)
{
	if(!in_pane || !in_tagname || in_len < 1)
		return slim_nil;
	return TBrowserPane_GetElementsByTagName(in_pane, in_tagname, in_len);
}

/* Ugh! ignore query and method */
SLIM_API slim_bool
TBrowser_IsURLAlreadyRequestedX(TBrowser *self, TBrowserWindow *in_window, TBrowserPane *in_pane, TURLString in_url, TAlreadyRequestedURLDetail *out_detail)
{
	TURLString url;
	slim_pix pix;

	if(!in_window || !in_pane || !in_url)
		return slim_false;

	if(in_pane->fNextContent)
		url = TContent_URL(in_pane->fNextContent);
	else
		url = slim_nil;

	if(url && TURLString_EqualUS(url, in_url)){
		if(out_detail){
			out_detail->fType = SLIM_ALREADYREQURL_TYPE_NEXTCONTENT;
			out_detail->u.NextContent.fPane = in_pane;
		}
		return slim_true;
	}

	pix = THelperApp_FindStreamByURL(&self->fHelperApp, in_url);
	if(pix){
		if(out_detail){
			out_detail->fType = SLIM_ALREADYREQURL_TYPE_HELPERSTREAM;
			out_detail->u.HelperStream.fPix = pix;
		}
		return slim_true;
	}

	return slim_false;
}

/* image */

SLIM_API void
TBrowser_PaneLoadImage(TBrowser *self, TBrowserPane *in_pane, slim_int in_x, slim_int in_y, slim_int in_flag)
{
	TPageDepot *depot;
	TPageEditor *editor;
	TEditorItem *item;
	slim_pix box_pix, page_image_pix;

	if (!in_pane)
		return;
	depot = TBrowserPane_PageDepot(in_pane);
	if (!TPageDepot_CheckFlag(depot, SLIM_DEPOT_STARTED))
		return;
	editor = TBrowserPane_PageEditor(in_pane);
	box_pix = TPageEditor_FindItemAtXY(editor, in_x, in_y, slim_nil);
	if (box_pix == slim_pix_nil)
		return;
	page_image_pix = slim_pix_nil;
retry:
	item = TPageEditor_LocateItem(editor, box_pix);
	switch (item->uObject.fType->fID) {
	case SLIM_EDITOR_TYPEID_IMAGE:
		if (!(in_flag & SLIM_BROWSER_LOADIMAGE_SKIP_NORMAL))
			page_image_pix = item->uImage.fPageImage;
		break;
	case SLIM_EDITOR_TYPEID_MARKER:
		if (!(in_flag & SLIM_BROWSER_LOADIMAGE_SKIP_MARKER))
			page_image_pix = item->uMarker.fPageImage;
		break;
	case SLIM_EDITOR_TYPEID_INLINE:
		if (!(in_flag & SLIM_BROWSER_LOADIMAGE_SKIP_BACKGROUND)) {
			TEditorStyle_InlineDisplayEx *disp_style_ex;
			disp_style_ex = TPageEditor_LockInlineDisplayStyleEx(editor, box_pix);
			if (disp_style_ex->fVisibility == SLIM_STYLE_ENUM_VISIBLE)
				page_image_pix = disp_style_ex->fBackgroundImage;
			TPageEditor_UnlockInlineDisplayStyleEx(editor, box_pix);
		}
		break;
	case SLIM_EDITOR_TYPEID_BLOCK:
		if (!(in_flag & SLIM_BROWSER_LOADIMAGE_SKIP_BACKGROUND)) {
			TEditorStyle_BlockDisplayEx *disp_style_ex;
			disp_style_ex = TPageEditor_LockBlockDisplayStyleEx(editor, box_pix);
			if (disp_style_ex->fVisibility == SLIM_STYLE_ENUM_VISIBLE)
				page_image_pix = disp_style_ex->fBackgroundImage;
			TPageEditor_UnlockBlockDisplayStyleEx(editor, box_pix);
		}
		break;
	case SLIM_EDITOR_TYPEID_TABLE:
		if (!(in_flag & SLIM_BROWSER_LOADIMAGE_SKIP_BACKGROUND)) {
			if (item->uTable.fDisplayStyle.fVisibility == SLIM_STYLE_ENUM_VISIBLE)
				page_image_pix = item->uTable.fDisplayStyle.fBackgroundImage;
		}
		break;
	case SLIM_EDITOR_TYPEID_TCELL:
		if (!(in_flag & SLIM_BROWSER_LOADIMAGE_SKIP_BACKGROUND)) {
			TEditorStyle_TCellDisplayEx *disp_style_ex;
			disp_style_ex = TPageEditor_LockTCellDisplayStyleEx(editor, box_pix);
			if (disp_style_ex->fVisibility == SLIM_STYLE_ENUM_VISIBLE)
				page_image_pix = disp_style_ex->fBackgroundImage;
			TPageEditor_UnlockTCellDisplayStyleEx(editor, box_pix);
		}
		break;
	case SLIM_EDITOR_TYPEID_TCAPTION:
		if (!(in_flag & SLIM_BROWSER_LOADIMAGE_SKIP_BACKGROUND)) {
			if (item->uTCaption.fDisplayStyle.fVisibility == SLIM_STYLE_ENUM_VISIBLE)
				page_image_pix = item->uTCaption.fDisplayStyle.fBackgroundImage;
		}
		break;
	}
	TPageEditor_UnlocateItem(editor, box_pix);
	if (page_image_pix == slim_pix_nil) {
		box_pix = TPageEditor_ParentItem(editor, box_pix);
		if (box_pix != slim_pix_nil)
			goto retry;
		if (!(in_flag & SLIM_BROWSER_LOADIMAGE_SKIP_BACKGROUND)
			&& editor->fPageLayout->fCanvasStyle.fBackgroundImage != slim_pix_nil)
			page_image_pix = in_pane->fPageLayout.fCanvasStyle.fBackgroundImage;
		else
			return;
	}
	TPageDepot_LoadImage(depot, page_image_pix, (in_flag & SLIM_BROWSER_LOADIMAGE_SHARE));
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_PaneLoadSelectedImage(TBrowser *self, TBrowserPane *in_pane, slim_int in_flag)
{
	TPageDepot *depot;
	TPageImage *page_image;
	slim_pix page_image_pix;
	slim_bool skip_load;

	if (in_pane == slim_nil)
		return;
	depot = TBrowserPane_PageDepot(in_pane);
	if (!TPageDepot_CheckFlag(depot, SLIM_DEPOT_STARTED))
		return;
	page_image_pix = slim_pix_nil;
	if (depot->fSelectedImageEntry != slim_pix_nil)
		page_image_pix = TPageDepot_ImageEntryPageImagePix(depot, depot->fSelectedImageEntry);
	if (page_image_pix == slim_pix_nil)
		return;

	page_image = TPageDepot_LocateItem(depot, page_image_pix);
	switch (page_image->fPageImageType) {
	case SLIM_PAGEIMAGE_NORMAL:
		skip_load = (in_flag & SLIM_BROWSER_LOADIMAGE_SKIP_NORMAL);
		break;
	case SLIM_PAGEIMAGE_LISTITEM:
		skip_load = (in_flag & SLIM_BROWSER_LOADIMAGE_SKIP_MARKER);
		break;
	case SLIM_PAGEIMAGE_BACKGROUND:
		skip_load = (in_flag & SLIM_BROWSER_LOADIMAGE_SKIP_BACKGROUND);
		break;
	default:
		SLIM_ASSERT(slim_false);
		skip_load = slim_true;
		break;
	}
	TPageDepot_UnlocateItem(depot, page_image_pix);
	if (skip_load)
		return;

	TPageDepot_LoadImage(depot, page_image_pix, (in_flag & SLIM_BROWSER_LOADIMAGE_SHARE));
	TBrowser_WakeUpApplication(self);
}

SLIM_API TContent
TBrowser_PaneSelectedImageData(TBrowser *self, TBrowserPane *in_pane)
{
	TPageDepot *depot;
	slim_pix incl_pix, page_image_pix, page_embed_pix;
	TPageFocusTarget *entry;
	TPageInclusion *inclusion;
	TPageEmbed *page_embed;
	TContent content = slim_nil;

	if (!in_pane || !(TPageEditor_IsSelectImageMode(TBrowserPane_PageEditor(in_pane))))
		return slim_nil;
	depot = &in_pane->fPageDepot;
	incl_pix = slim_pix_nil;
	if (depot->fSelectedImageEntry) {
		entry = TPageDepot_LocateItem(depot, depot->fSelectedImageEntry);
		switch (entry->uCommon.fType) {
		case SLIM_PAGEFOCUSTARGET_TYPE_IMAGEENTRY:
			page_image_pix = entry->uImageEntry.fPageImage;
			if (page_image_pix)
				incl_pix = TPageDepot_ParentItem(depot, page_image_pix);
			break;
		case SLIM_PAGEFOCUSTARGET_TYPE_NPSTREAMENTRY:
			page_embed_pix = entry->uNPStreamEntry.fPageEmbed;
			if (page_embed_pix) {
				page_embed = TPageDepot_LocateItem(depot, page_embed_pix);
				incl_pix = page_embed->fNPStreamInclusionPix;
				TPageDepot_UnlocateItem(depot, page_embed_pix);
			}
			break;
		default:
			break;
		}
		TPageDepot_UnlocateItem(depot, depot->fSelectedImageEntry);
	}
	if (incl_pix) {
		inclusion = TPageDepot_LocateItem(depot, incl_pix);
		switch (inclusion->fInclusionType) {
		case SLIM_PAGEINCL_TYPE_IMAGE:
		case SLIM_PAGEINCL_TYPE_NSP_STREAM:
			if (TPageDepot_IsValidImage(depot, incl_pix)) {
				content = inclusion->fContent;
			}
			break;
		default:
			break;
		}
		TPageDepot_UnlocateItem(depot, incl_pix);
	}

	return content;
}

SLIM_API void
TBrowser_PaneSetImageSelectMode(TBrowser *self, TBrowserPane *in_pane, slim_bool in_image_select)
{
	TPageEditor *editor;
	slim_pix pix;
	TFocusMoveInfo info;

	if (!TBrowserPane_IsStarted(in_pane))
		return;

	editor = TBrowserPane_PageEditor(in_pane);

	if((TPageEditor_IsSelectImageMode(editor) && in_image_select) ||
	   (!TPageEditor_IsSelectImageMode(editor) && !in_image_select)){
		return;
	}

	/* blur current target */
	TBrowserWindow_SetFocus(in_pane->fBrowserWindow, in_pane, slim_pix_nil);

	if(in_image_select)
		editor->fEditorFlag |= SLIM_EDITOR_FLAG_MODE_IMAGESELECT;
	else
		editor->fEditorFlag &= ~SLIM_EDITOR_FLAG_MODE_IMAGESELECT;

	TBrowserWindow_FocusMoveInfo(in_pane->fBrowserWindow, &info, slim_pix_nil, 0, 0);

	pix = TFocusMoveInfo_NextFocusTarget(&info);
	if(pix && TFocusMoveInfo_IsNextTargetViewable(&info)){
		TBrowserWindow_SetFocus(in_pane->fBrowserWindow, in_pane, pix);
	}
}

SLIM_API void
TBrowser_PaneResetAnimation(TBrowser *self, TBrowserPane *in_pane)
{
	if (!in_pane)
		return;
	TBrowserPane_ResetAnimation(in_pane);
	TBrowser_WakeUpApplication(self);
}

SLIM_API slim_bool
TBrowser_HelperAppRegisterCommandTypeAvail(TBrowser *self, slim_int in_mimetype, slim_char *in_suffix)
{
	return THelperApp_RegisterCommand(&self->fHelperApp, in_mimetype, in_suffix, slim_true, self);
}

SLIM_API slim_bool
TBrowser_HelperAppRegisterCommand(TBrowser *self, slim_int in_mimetype, slim_char *in_suffix)
{
	return THelperApp_RegisterCommand(&self->fHelperApp, in_mimetype, in_suffix, slim_false, self);
}

SLIM_API slim_int
TBrowser_HelperAppStreamNum(TBrowser *self)
{
	return THelperApp_StreamNum(&self->fHelperApp);
}

SLIM_API void
TBrowser_WindowSelectAllText(TBrowser *self, TBrowserWindow *in_window)
{
	TPageEditor *e;

	if (in_window == slim_nil || in_window->fTextSelectionPane == slim_nil)
		return;
	e = TBrowserPane_PageEditor(in_window->fTextSelectionPane);
	TPageEditor_SelectAll(e, slim_true);
}

SLIM_API void
TBrowser_WindowSelectTextByRect(TBrowser *self, TBrowserWindow *in_window, TRect *in_rect, slim_bool in_immed_reflect)
{
	TPageEditor *e;

	if (in_window == slim_nil || in_window->fTextSelectionPane == slim_nil)
		return;
	e = TBrowserPane_PageEditor(in_window->fTextSelectionPane);
	TPageEditor_SelectByRect(e, in_rect, in_immed_reflect);
}

SLIM_API void
TBrowser_PaneSelectTextByRect(TBrowser *self, TBrowserPane *in_pane, TRect *in_rect, slim_bool in_immed_reflect)
{
	TPageEditor *e;

	if (in_pane == slim_nil)
		return;
	e = TBrowserPane_PageEditor(in_pane);
	TPageEditor_SelectByRect(e, in_rect, in_immed_reflect);
}

SLIM_API slim_bool
TBrowser_WindowIsTextSelected(TBrowser *self, TBrowserWindow *in_window)
{
	TPageEditor *e;

	if (in_window == slim_nil || in_window->fTextSelectionPane == slim_nil)
		return slim_false;
	e = TBrowserPane_PageEditor(in_window->fTextSelectionPane);
	return !TEditorSelection_IsEmpty(&e->fCurrentSelection);
}

SLIM_API void
TBrowser_WindowClearTextSelection(TBrowser *self, TBrowserWindow *in_window)
{
	TPageEditor *e;

	if (in_window == slim_nil || in_window->fTextSelectionPane == slim_nil)
		return;
	e = TBrowserPane_PageEditor(in_window->fTextSelectionPane);
	TPageEditor_ClearTextSelection(e);
}

SLIM_API TString
TBrowser_WindowMakeSelectedTextString(TBrowser *self, TBrowserWindow *in_window, slim_char *in_ln)
{
	if (in_window == slim_nil || in_window->fTextSelectionPane == slim_nil)
		return slim_nil;
	return TPageEditor_MakeSelectedString(TBrowserPane_PageEditor(in_window->fTextSelectionPane), in_ln, -1 /* no limit */);
}

SLIM_API TString
TBrowser_WindowMakeSelectedTextStringWithLimit(TBrowser *self, TBrowserWindow *in_window, slim_char *in_ln, slim_int in_len)
{
	if (in_window == slim_nil || in_window->fTextSelectionPane == slim_nil)
		return slim_nil;
	return TPageEditor_MakeSelectedString(TBrowserPane_PageEditor(in_window->fTextSelectionPane), in_ln, in_len /* with limit */);
}

SLIM_API slim_bool
TBrowser_WindowSearchText(TBrowser *self, TBrowserWindow *in_window,
	slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_flag)
{
	if (in_window == slim_nil || in_window->fTextSelectionPane == slim_nil ||
		!TBrowserPane_IsStarted(in_window->fTextSelectionPane))
		return slim_false;
	return TPageEditor_SearchText(TBrowserPane_PageEditor(in_window->fTextSelectionPane),
		in_s, in_len, in_charset, in_flag);
}

SLIM_API slim_bool
TBrowser_PaneSearchText(TBrowser *self, TBrowserPane *in_pane,
	slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_flag)
{
	TBrowserWindow *window;

	if (in_pane == slim_nil || !TBrowserPane_IsStarted(in_pane)) {
		return slim_false;
	}

	window = TBrowserPane_BrowserWindow(in_pane);
	SLIM_ASSERT(window != slim_nil);

	/*
	 * We don't call TBrowserWindow_StartTextSelection(window, in_pane) in order
	 * to memorize information about text selection of the previous pane.
	 */
	window->fTextSelectionPane = in_pane;

	return TPageEditor_SearchText(
		TBrowserPane_PageEditor(in_pane), in_s, in_len, in_charset, in_flag);
}

SLIM_API slim_int
TBrowser_PaneSelectStyleGroup(TBrowser *self, TBrowserPane *in_pane, slim_int in_mode,
                              slim_char *in_group_title, slim_int in_group_title_len)
{
	TFixedString title;

	if (in_pane == slim_nil || in_group_title_len < 0)
		return SLIM_E_GENERIC;
	if (in_group_title == slim_nil) {
		title = slim_nil;
	} else {
		title = FixedString_NewSS(in_group_title, in_group_title_len);
		if (title == slim_nil)
			return SLIM_E_NOMEM;
	}

	if (in_pane->fSelectedStyleGroup != slim_nil)
		TFixedString_Delete(in_pane->fSelectedStyleGroup);
	in_pane->fSelectedStyleGroup = title;
	in_pane->fStyleGroupFlag = in_mode;

	return SLIM_E_OK;
}

SLIM_API void
TBrowser_WindowProgressInfo(TBrowser *self, TBrowserWindow *in_window, TBrowserWindowProgressInfo *out_info)
{
	TBrowserWindowProgressInfo_Initialize(out_info);
	if(!in_window)
		return;
	(*self->fBrowserWindowClass.fCalcProgressInfo)(in_window, out_info);
}

void
TBrowser_L1Info(TBrowser *self,
	slim_int *out_entries, slim_int *out_max_entries,
	slim_int *out_total_size, slim_int *out_max_total_size,
	slim_int *out_content_size)
{
#ifdef SLIM_CONFIG_USE_HTTP
	THTTPL1Cache *cache;
	cache = &TBrowser_Cache(self)->fL1CacheInfo;
	if (out_entries)
		*out_entries = TSpecList_Length(&cache->fBase.fList);
	if (out_max_entries)
		*out_max_entries = cache->fBase.fLimitEntries;
	if (out_total_size)
		*out_total_size = THTTPL1Cache_GetTotalSize(cache, slim_false /*content*/, slim_false);
	if (out_max_total_size)
		*out_max_total_size = cache->fBase.fLimitTotalSize;
	if (out_content_size)
		*out_content_size = THTTPL1Cache_GetTotalSize(cache, slim_true /*content*/, slim_false);
#else
	if (out_entries)
		*out_entries = 0;
	if (out_max_entries)
		*out_max_entries = 0;
	if (out_total_size)
		*out_total_size = 0;
	if (out_max_total_size)
		*out_max_total_size = 0;
	if (out_content_size)
		*out_content_size = 0;
#endif
}

void
TBrowser_L2Info(TBrowser *self,
	slim_int *out_entries, slim_int *out_max_entries,
	slim_int *out_total_size, slim_int *out_max_total_size,
	slim_int *out_content_size)
{
#ifdef SLIM_CONFIG_USE_L2CACHE
	THTTPL2Cache *cache;
	cache = &TBrowser_Cache(self)->fL2CacheInfo;
	if (out_entries)
		*out_entries = TSpecList_Length(&cache->fBase.fList);
	if (out_max_entries)
		*out_max_entries = cache->fBase.fLimitEntries;
	if (out_total_size)
		*out_total_size = THTTPL2Cache_GetTotalSize(cache, slim_false /*content*/, slim_false);
	if (out_max_total_size)
		*out_max_total_size = cache->fBase.fLimitTotalSize;
	if (out_content_size)
		*out_content_size = THTTPL2Cache_GetTotalSize(cache, slim_true /*content*/, slim_false);
#else
	if (out_entries)
		*out_entries = 0;
	if (out_max_entries)
		*out_max_entries = 0;
	if (out_total_size)
		*out_total_size = 0;
	if (out_max_total_size)
		*out_max_total_size = 0;
	if (out_content_size)
		*out_content_size = 0;	
#endif
}

SLIM_API void
TBrowser_SetPluginHandler(TBrowser *self, slim_int in_mimetype, slim_int in_mode)
{
	slim_bool enable, anyparser;

	enable = (in_mode & SLIM_BROWSER_NSPLUGIN_MIMETYPE_DISABLED) ? slim_false : slim_true;
	anyparser = (in_mode & SLIM_BROWSER_NSPLUGIN_MIMETYPE_USE_ANYPARSER) ? slim_true : slim_false;
	TNSPlugin_EnableMIMEType(&self->fNSPlugin, in_mimetype, enable, anyparser);
}

SLIM_API void
TBrowser_SetPluginHandlerByClassID(TBrowser *self, slim_char *in_classid, slim_int in_classid_len, slim_int in_mode)
{
	slim_bool enable;

	enable = (in_mode & SLIM_BROWSER_NSPLUGIN_CLASSID_DISABLED) ? slim_false : slim_true;
	TNSPlugin_EnableClassID(&self->fNSPlugin, in_classid, in_classid_len, enable);
}

SLIM_API void
TBrowser_WindowChangeCurrentI18NConvParam(TBrowser *self, TBrowserWindow *in_window,
	slim_int in_req_charset, slim_int in_autodetect_langset)
{
	TRenovateInfo info;

	if (!in_window || !in_window->fRootPane || !in_window->fRootPane->fContent)
		return;

	info.fReason = SLIM_BROWSER_RENOVATE_I18NPARAM_CHANGED;
	info.fFlag = SLIM_FLAG_NONE;
	info.fRequestCharset = in_req_charset;
	info.fAutoDetectLangset = in_autodetect_langset;

	TBrowserHistory_ForgetFormValue(&in_window->fHistory);
	TBrowser_PostRequestRenovate(self, TBrowserWindow_RootPane(in_window), &info);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_WindowRenovate(TBrowser *self, TBrowserWindow *in_window, slim_int in_reason, slim_int in_flag)
{
	TRenovateInfo info;

	if (!in_window || !in_window->fRootPane || !in_window->fRootPane->fContent)
		return;

	if (in_reason == SLIM_BROWSER_RENOVATE_CHANGE_BROWSING_MODE)
		in_window->fWindowFlag &= ~SLIM_BRWIN_FLAG_CHANGE_BROWSING_MODE;

	info.fReason = in_reason;
	info.fFlag = in_flag;
	info.fRequestCharset = SLIM_CHARSET_UNKNOWN;
	info.fAutoDetectLangset = SLIM_I18N_LANGSET_ANON;

	TBrowserHistory_RememberFormValue(&in_window->fHistory);
	TBrowser_PostRequestRenovate(self, TBrowserWindow_RootPane(in_window), &info);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_SetNotifyRePageMakeStateProc(TBrowser *self, BrowserPane_NotifyRePageMakeStateProc in_proc)
{
	self->fBrowserPaneClass.fNotifyRePageMakeStateProc = in_proc;
}

/*
 * <ReturnValue>
 * SLIM_E_OK : succeeded (includes the case some panes don't support RePageMake)
 * SLIM_E_NOTSUPPORTED : no pane offers RePageMake feature (type mismatch, etc)
 * SLIM_E_NOMEM : failed in RequestRePageMake (Memory Error)
 * SLIM_E_GENERIC : invalid status, etc
 *
 * <Remarks>
 * SMIL/RSS/ATOM content do not support RePageMake. (NF3.x)
 * text/plain may not support RePageMake : it depends on browser settings and profiles.
 */
SLIM_API slim_int
TBrowser_WindowRePageMake(TBrowser *self, TBrowserWindow *in_window)
{
	TBrowserPaneTraverse trav;
	TBrowserPane *root, *pane;
	slim_int flag, dir, ret;
	slim_bool unsupported, ready;

	if (!in_window || !in_window->fRootPane || !in_window->fRootPane->fContent)
		return SLIM_E_GENERIC;
	if (TBrowserWindow_SelectedPane(in_window))
		return SLIM_E_NOTSUPPORTED;
	root = pane = TBrowserWindow_RootPane(in_window);
	SLIM_ASSERT(root != slim_nil); /* already it's checked above */
	ret = SLIM_E_OK;
	flag = SLIM_REPAGEMAKE_FLAG_INITPANEPREF|SLIM_REPAGEMAKE_FLAG_RESTARTCSS;
	TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
	unsupported = slim_true;
	ready = slim_false;
	dir = SLIM_DOWN;
	while (!TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP)) {
		if (dir == SLIM_DOWN && TBrowserPane_IsStarted(pane)) {
			ready = slim_true;
			ret = TPageMaker_RequestRePagemake(TBrowserPane_PageMaker(pane), slim_pix_nil, flag);
			if (ret == SLIM_E_NOMEM)
				break;
			/*
			 * forgive other error code:
			 * SLIM_E_GENERIC: it means 'not supported'
			 */
			if (ret == SLIM_E_OK)
				unsupported = slim_false;
			ret = SLIM_E_OK; /* to distinguish 'succeeded' or 'failed' */
		}
		TBrowserPaneTraverse_Next(&trav, &pane, &dir);
	}
	if (ret == SLIM_E_OK) {
		if (!ready) {
			ret = SLIM_E_GENERIC;
		} else if (unsupported) {
			ret = SLIM_E_NOTSUPPORTED;
		} else {
			TBrowserWindow_ReadyRePageMake(in_window);
			TBrowser_WakeUpApplication(TBrowserWindow_Browser(in_window));
		}
	}
	return ret;
}

SLIM_API void
TBrowser_WindowSetMag(TBrowser *self, TBrowserWindow *in_window, slim_int in_numer, slim_int in_denom)
{
	TBrowserWindow_SetMag(in_window, in_numer, in_denom);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_WindowSetTextMag(TBrowser *self, TBrowserWindow *in_window, slim_int in_numer, slim_int in_denom)
{
	TBrowserWindow_SetTextMag(in_window, in_numer, in_denom);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_WindowSetImageMag(TBrowser *self, TBrowserWindow *in_window, slim_int in_numer, slim_int in_denom)
{
	TBrowserWindow_SetImageMag(in_window, in_numer, in_denom);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_WindowSetDrawMag(TBrowser *self, TBrowserWindow *in_window, slim_int in_numer, slim_int in_denom)
{
#ifdef SLIM_CONFIG_USE_VIRTUALPOINTER
	slim_int x, y;

	TBrowser_PlateVP_GetPointerDrawMagPoint(self, in_window, &x, &y);
	TBrowserWindow_SetDrawMag(in_window, in_numer, in_denom);
	TBrowser_PlateVP_SetPointerDrawMagPoint(self, in_window, x, y);
#else
	TBrowserWindow_SetDrawMag(in_window, in_numer, in_denom);
#endif
	TBrowser_WindowResize(self, in_window);
}

SLIM_API void
TBrowser_WindowSetFitIntoPane(TBrowser *self, TBrowserWindow *in_window, slim_bool in_fit)
{
	TBrowserWindow_SetFitIntoPane(in_window, in_fit);
	TBrowserWindow_SetRestrictTextIndent(in_window, in_fit);
	TBrowserWindow_SetClipCanvasWidth(in_window,
		in_fit && (TBrowserWindow_TableLayout(in_window) == SLIM_PREF_TABLELAYOUT_SPLITBIGTABLE));
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_WindowSetBlockHeightPolicy(TBrowser *self, TBrowserWindow *in_window, slim_int in_policy)
{
	TBrowserWindow_SetBlockHeightPolicy(in_window, in_policy);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_WindowSetLineHeightPolicy(TBrowser *self, TBrowserWindow *in_window, slim_int in_policy)
{
	TBrowserWindow_SetLineHeightPolicy(in_window, in_policy);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_WindowSetDisplayTable(TBrowser *self, TBrowserWindow *in_window, slim_bool in_display)
{
	TBrowserWindow_SetDisplayTable(in_window, in_display);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_WindowSetEnableEmbed(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable)
{
	TBrowserWindow_SetEnableEmbed(in_window, in_enable);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_WindowSetEnableFrameSet(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable)
{
	TBrowserWindow_SetEnableFrameSet(in_window, in_enable);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_WindowSetEnableIFrame(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable)
{
	TBrowserWindow_SetEnableIFrame(in_window, in_enable);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_WindowSetWordWrap(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable)
{
	TBrowserWindow_SetWordWrap(in_window, in_enable);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_WindowSetKinsoku(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable)
{
	TBrowserWindow_SetKinsoku(in_window, in_enable);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_WindowSetSendCookie(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable)
{
	TBrowserWindow_SetSendCookie(in_window, in_enable);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_WindowSetSendReferer(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable)
{
	TBrowserWindow_SetSendReferer(in_window, in_enable);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_WindowSetImageDisables(TBrowser *self, TBrowserWindow *in_window, slim_int in_disables)
{
	TBrowserWindow_SetImageDisables(in_window, in_disables);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_WindowSetAnimateImage(TBrowser *self, TBrowserWindow *in_window, slim_bool in_animate)
{
	TBrowserWindow_SetAnimateImage(in_window, in_animate);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_WindowSetImageRectAlt(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable)
{
	TBrowserWindow_SetImageRectAlt(in_window, in_enable);
	TBrowser_WakeUpApplication(self);
}

#ifdef STB_PATCHES_118
SLIM_API void
TBrowser_WindowSetImageRectFrame(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable)
{
                TBrowserWindow_SetImageRectFrame(in_window, in_enable);
                TBrowser_WakeUpApplication(self);
}
 
SLIM_API void
TBrowser_WindowSetImageDisplayLoadingIcon(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable)
{
                TBrowserWindow_SetImageDisplayLoadingIcon(in_window, in_enable);
                TBrowser_WakeUpApplication(self);
}

#endif

SLIM_API void
TBrowser_WindowSetEnableBlink(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable)
{
	TBrowserWindow_SetEnableBlink(in_window, in_enable);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_WindowSetEnableMarquee(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable)
{
	TBrowserWindow_SetEnableMarquee(in_window, in_enable);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_WindowSetCSSDisables(TBrowser *self, TBrowserWindow *in_window, slim_int in_disables)
{
	TBrowserWindow_SetCSSDisables(in_window, in_disables);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_WindowSetCSSMediaTypes(TBrowser *self, TBrowserWindow *in_window, slim_int in_media_types)
{
	TBrowserWindow_SetCSSMediaTypes(in_window, in_media_types);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_WindowSetScriptDisables(TBrowser *self, TBrowserWindow *in_window, slim_int in_disables)
{
	TBrowserWindow_SetScriptDisables(in_window, in_disables);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_WindowSetMobileLinkDiscovery(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable)
{
	TBrowserWindow_SetMobileLinkDiscovery(in_window, in_enable);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_WindowSetAutoSetFocus(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable)
{
	TBrowserWindow_SetAutoSetFocus(in_window, in_enable);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_WindowSetAutoLoadImageBound(TBrowser *self, TBrowserWindow *in_window, slim_int in_bound)
{
	TBrowserWindow_SetAutoLoadImageBound(in_window, in_bound);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_WindowSetTableLayout(TBrowser *self, TBrowserWindow *in_window, slim_int in_layout)
{
	TBrowserWindow_SetTableLayout(in_window, in_layout);
	TBrowserWindow_SetRevisePosition(in_window, in_layout == SLIM_PREF_TABLELAYOUT_SPLITBIGTABLE);
	TBrowserWindow_SetReviseVisibility(in_window, in_layout == SLIM_PREF_TABLELAYOUT_SPLITBIGTABLE);
	TBrowserWindow_SetClipCanvasWidth(in_window,
		(in_layout == SLIM_PREF_TABLELAYOUT_SPLITBIGTABLE) && TBrowserWindow_FitIntoPane(in_window));

	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_WindowSetDocTypeMode(TBrowser *self, TBrowserWindow *in_window, slim_int in_mode)
{
	TBrowserWindow_SetDocTypeMode(in_window, in_mode);
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_WindowDeleteDispensableImage(TBrowser *self, TBrowserWindow *in_window, slim_int in_margin)
{
	TBrowserPane *pane;
	TBrowserPaneTraverse trav;
	slim_int dir;
	slim_bool force;

	if (!in_window)
		return;
	if (TBrowserWindow_DeleteImageBound(in_window) == SLIM_INT_MIN
		&& in_margin < 0 && in_margin != SLIM_INT_MIN) {
		force = slim_true;
	} else {
		force = slim_false;
	}
	in_window->fWindowPref.fDeleteImageBound = in_margin;
	if (!in_window->fRootPane || !in_window->fRootPane->fContent)
		return;

	TBrowserPaneTraverse_Initialize(&trav, TBrowserWindow_RootPane(in_window), SLIM_DOWN);
	for (;;) {
		if (TBrowserPaneTraverse_Visited(&trav, TBrowserWindow_RootPane(in_window), SLIM_UP))
			break;
		TBrowserPaneTraverse_Next(&trav, &pane, &dir);
		if (dir == SLIM_UP && !TBrowserPane_IsFrameSet(pane) && pane->fContent) {
			TBrowserPane_DeleteDispensableImage(pane,
				slim_pix_nil /* check all image inclusions */, force);
		}
	}
	TBrowser_WakeUpApplication(self);
}

SLIM_API void
TBrowser_WindowSetWaitDecodeImage(TBrowser *self, TBrowserWindow *in_window, slim_int in_mode)
{
	TBrowserWindow_SetWaitDecodeImage(in_window, in_mode);
}

slim_int
TBrowser_SetMemoryCrisisType(TBrowser *self, slim_int in_type)
{
	slim_int old_type = self->fMemoryCrisisType;
	self->fMemoryCrisisType = in_type;
	return old_type;
}

/*
 * BrowserTimerImpl
 */
SLIM_API slim_bool
TBrowserTimerImpl_Initialize(TBrowserTimerImpl *self, BrowserTimerImpl_SetTimerProc in_settimer, BrowserTimerImpl_KillTimerProc in_killtimer, slim_opaque in_userdata)
{
	SLIM_ASSERT(in_settimer != slim_nil);
	SLIM_ASSERT(in_killtimer != slim_nil);
	if(!in_settimer || !in_killtimer)
		return slim_false;
	self->fSetTimer = in_settimer;
	self->fKillTimer = in_killtimer;
	self->fUserData = in_userdata;
	return slim_true;
}

SLIM_API void
TBrowserTimerImpl_Finalize(TBrowserTimerImpl *self)
{
}

#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
/* Virus Check */
SLIM_API TVirusCheckerFactory *
TBrowser_SetVirusCheckerFactory(TBrowser *self, TVirusCheckerFactory *in_factory)
{
	TVirusCheckerFactory *prev;

	prev = self->fVirusCheckerFactory;
	self->fVirusCheckerFactory = in_factory;
	return prev;
}

slim_int
TBrowser_CheckContentVirus(TBrowser *self, slim_byte *in_data, slim_int in_len, slim_int in_mimetype, slim_int in_charset, TVirusCheckLog **out_log, slim_int *out_safelen)
{
	TContentVirusChecker chk;
	slim_int safelen;
	slim_int err, lv;
	
	if(!self->fVirusCheckerFactory){
		return SLIM_E_OK;
	}

	err = TVirusCheckerFactory_InitContentChecker(self->fVirusCheckerFactory, &chk);
	if(err != SLIM_E_OK)
		goto err_exit;

	TContentVirusChecker_SetMIMEType(&chk, in_mimetype);
	TContentVirusChecker_SetCharSet(&chk, in_charset);
	lv = TContentVirusChecker_Analyze(&chk, in_data, in_len, slim_true, &safelen);
	if(lv > 0 && out_log){
		err = TVirusChecker_NewLog(&chk.fBase, out_log);
	}
	TVirusChecker_Tidy(&chk.fBase);

	if(lv < 0)
		err = lv;
	if(err != SLIM_E_OK)
		goto err_exit;

	if(out_safelen)
		*out_safelen = safelen;
	return lv;

err_exit:
	TBrowser_PostVirusCheckError(self, SLIM_VIRUSCHK_TYPE_CONTENT, slim_nil, slim_nil, slim_nil, err);
	return err;
}

slim_int
TBrowser_CheckURLVirus(TBrowser *self, slim_char *in_url, slim_int in_len, slim_int in_charset, TVirusCheckLog **out_log)
{
	TURLVirusChecker chk;
	slim_int err, lv;
	TURLString url;
	
	if(!self->fVirusCheckerFactory){
		return SLIM_E_OK;
	}

	err = TVirusCheckerFactory_InitURLChecker(self->fVirusCheckerFactory, &chk);
	if(err != SLIM_E_OK){
		goto err_exit;
	}

	lv = TURLVirusChecker_Analyze(&chk, in_url, in_len, in_charset);
	if(lv > 0 && out_log){
		err = TVirusChecker_NewLog(&chk.fBase, out_log);
	}
	TVirusChecker_Tidy(&chk.fBase);

	if(lv < 0)
		err = lv;
	if(err != SLIM_E_OK)
		goto err_exit;
	return lv;
err_exit:
	url = URLString_NewSS(in_url, in_len);
	TBrowser_PostVirusCheckError(self, SLIM_VIRUSCHK_TYPE_URL, slim_nil, slim_nil, url, err);
	if(url)
		TURLString_Delete(url);
	return err;
}
#endif

/*
 * UserContent
 */

SLIM_API slim_bool
TBrowser_WindowReadUserContent(TBrowser *self, TBrowserWindow *in_win, TUserContent in_content)
{
	slim_int err;
	TContent cont;

	if(!in_win || !in_content)
		return slim_false;
	if(TUserContent_ListLength(in_content) == 0)
		return slim_false;

	err = TMultiContent_OpenRootContent((TMultiContent)in_content, &cont);
	if(err != SLIM_E_OK)
		return slim_false;

	/* start page */
	TBrowserPane_OpenNextContent(in_win->fRootPane, cont);
	TBrowser_WakeUpApplication(self);
	return slim_true;
}

/*
 * common Serialize/Deserialize 
 */

static slim_int
Browser_WriteSerializedData(slim_opaque in_ctx, slim_byte *in_buf, slim_int in_buf_len, slim_int *out_written_len)
{
	slim_split_ss *buf = (slim_split_ss *)in_ctx;

	if(buf->s == slim_nil){
		*out_written_len = in_buf_len;
		return SLIM_E_OK;
	}
	
	if(buf->len == 0)
		return SLIM_E_NOMEM;
	*out_written_len = SLIM_MIN(buf->len, in_buf_len);
	slim_memcpy(buf->s, in_buf, *out_written_len);

	SLIM_SS_FORWARD(buf->s, buf->len, *out_written_len);
	return SLIM_E_OK;
}

slim_int
TBrowser_SimpleSerialize(TBrowser *self, TSerializable *in_obj, void *out_buf, slim_int in_buf_len)
{
	slim_int err, written_len;
	slim_split_ss buf;
	TSerializeOutput output;
	TSerializer serializer;
	TPackedDataWriter writer;

	SLIM_SPLIT_SS_SET(buf, out_buf, in_buf_len);
	if(!TPackedDataWriter_Initialize(&writer, Browser_WriteSerializedData, (slim_opaque)&buf))
		return 0;
	TPackedDataWriter_GetSerializeOutput(&writer, &output);

	if(!TSerializer_Initialize(&serializer, in_obj, &output)){
		TPackedDataWriter_Finalize(&writer);
		return 0;
	}

	SLIM_LOG_FUNCENTER(TSerializer, Progress, &serializer, ("-1"));
	err = TSerializer_Progress(&serializer, -1);
	SLIM_LOG_FUNCEXIT(("ret=%d", err));
	written_len = TPackedDataWriter_TotalLength(&writer);

	TSerializer_Finalize(&serializer);
	TPackedDataWriter_Finalize(&writer);

	if(err != SLIM_E_OK)
		return 0;
	return written_len;
}

static slim_int
Browser_ReadSerializedData(slim_opaque in_ctx, slim_byte *out_buf, slim_int in_buf_len, slim_int *out_read_len)
{
	slim_split_ss *buf = (slim_split_ss *)in_ctx;

	if(buf->len == 0)
		return SLIM_E_EOF;
	*out_read_len = SLIM_MIN(buf->len, in_buf_len);
	slim_memcpy(out_buf, buf->s, *out_read_len);

	SLIM_SS_FORWARD(buf->s, buf->len, *out_read_len);
	return SLIM_E_OK;
}

slim_int
TBrowser_SimpleDeserialize(TBrowser *self, TDeserializable *in_obj, void *in_buf, slim_int in_buf_len)
{
	slim_int err, read_len;
	slim_split_ss buf;
	TDeserializeInput input;
	TDeserializer deserializer;
	TPackedDataReader reader;

	SLIM_ASSERT(PackedDataReader_IsPackedData(in_buf, in_buf_len));

	SLIM_SPLIT_SS_SET(buf, in_buf, in_buf_len);
	if(!TPackedDataReader_Initialize(&reader, Browser_ReadSerializedData, (slim_opaque)&buf))
		return 0;
	TPackedDataReader_GetDeserializeInput(&reader, &input);

	if(!TDeserializer_Initialize(&deserializer, in_obj, &input)){
		TPackedDataReader_Finalize(&reader);
		return 0;
	}

	SLIM_LOG_FUNCENTER(TDeserializer, Progress, &deserializer, ("-1"));
	err = TDeserializer_Progress(&deserializer, -1);
	SLIM_LOG_FUNCEXIT(("ret=%d", err));
	read_len = TPackedDataReader_TotalLength(&reader);

	TDeserializer_Finalize(&deserializer);
	TPackedDataReader_Finalize(&reader);

	if(err != SLIM_E_OK)
		return 0;
	return read_len;
}

/*
 * VisitList
 */

SLIM_API void
TBrowser_VisitClearExpiredEntries(TBrowser *self)
{
	TBrowserVisit_Expire(TBrowser_VisitList(self));
}

SLIM_API void
TBrowser_VisitClearAll(TBrowser *self)
{
	TBrowserVisit_MakeEmpty(TBrowser_VisitList(self));
}

SLIM_API slim_int
TBrowser_VisitSerialize(TBrowser *self, void *out_buf, slim_int in_buf_len)
{
	TSerializable obj;

	TBrowserVisit_GetSerializable(TBrowser_VisitList(self), &obj);
	return TBrowser_SimpleSerialize(self, &obj, out_buf, in_buf_len);
}

SLIM_API slim_int
TBrowser_VisitDeserialize(TBrowser *self, void *in_buf, slim_int in_buf_len)
{
	TDeserializable obj;

	TBrowserVisit_MakeEmpty(TBrowser_VisitList(self));

	if(!PackedDataReader_IsPackedData(in_buf, in_buf_len))
		return TBrowserVisit_ObsoleteDeserialize(TBrowser_VisitList(self), in_buf, in_buf_len);

	TBrowserVisit_GetDeserializable(TBrowser_VisitList(self), &obj);
	return TBrowser_SimpleDeserialize(self, &obj, in_buf, in_buf_len);
}

#ifdef SLIM_CONFIG_USE_PREFETCH_INCLUSION
SLIM_API void
TBrowser_EnablePrefetchInclusion(TBrowser *self, slim_bool in_enable)
{
	if (in_enable) {
		self->fBrowserFlag |= SLIM_BROWSER_FLAG_PREFETCH_INCLUSION;
	} else {
		self->fBrowserFlag &= ~SLIM_BROWSER_FLAG_PREFETCH_INCLUSION;
	}
}

SLIM_API slim_bool
TBrowser_IsPrefetchInclusionEnabled(TBrowser *self)
{
	return (self->fBrowserFlag & SLIM_BROWSER_FLAG_PREFETCH_INCLUSION);
}
#endif /* end SLIM_CONFIG_USE_PREFETCH_INCLUSION */

#ifdef MEMORY_CRISIS_STB_PATCHES
#ifdef STB_CONFIG_USE_ALT_MEMORY_CUSTOM_HANDLER
SLIM_API void 
TBrowser_EnableMemCustomerHandler(TBrowser *self, slim_bool in_enable)
{
	self->fAltMemCustomHandler = in_enable;
	if (in_enable){
		slim_memory_clear_new_handler(Browser_MemoryCrisis, (slim_opaque)self);
		slim_memory_clear_new_handler(slimMemoryAltMemoryCrisisHandler, (slim_opaque)self);
		slim_memory_set_new_handler(slimMemoryAltMemoryCrisisHandler, (slim_opaque)self);
/*		
		slim_memory_clear_new_handler(slimMemoryAltMemoryCrisisHandler, (slim_opaque)self);
*/
	}
	else{
		slim_memory_clear_new_handler(slimMemoryAltMemoryCrisisHandler, (slim_opaque)self);
		slim_memory_clear_new_handler(Browser_MemoryCrisis, (slim_opaque)self);
		slim_memory_set_new_handler(Browser_MemoryCrisis, (slim_opaque)self);
	}
}

slim_bool TBrowser_IsEnabledMemCustomerHandler(TBrowser *self)
{
	return self->fAltMemCustomHandler;
}
#endif
#endif

/*
 * BRLocalParam
 */

void
TBrowser_DeleteLocalParam(TBrowser *self, slim_pix in_pix)
{
	TBRLocalParam *param;

	param = TDataArena_LockItem(&self->fDataArena, in_pix);
	TBRLocalParam_Tidy(param);
	TDataArena_UnlockItem(&self->fDataArena, in_pix);
	TDataArena_RemoveItem(&self->fDataArena, in_pix);
}

slim_pix
TBrowser_FindLocalParamX(TBrowser *self, slim_int in_id, slim_pix in_root_pix)
{
	TBRLocalParam *param;
	TDataArenaVisit visit;
	slim_pix found;

	found = slim_pix_nil;
	
	TDataArena_BeginVisit(&self->fDataArena, in_root_pix, &visit);
	param = TDataArena_VisitFirstChild(&self->fDataArena, &visit);
	while(param){
		if(TBRLocalParam_ID(param) == in_id){
			found = visit.fIndex;
			break;
		}
		param = TDataArena_VisitNext(&self->fDataArena, &visit);
	}
	TDataArena_EndVisit(&self->fDataArena, &visit);

	return found;
}

slim_pix
TBrowser_AppendLocalParamX(TBrowser *self, TBRLocalParam *in_param, slim_int in_size, slim_pix in_root_pix)
{
	slim_pix pix;
	TBRLocalParam *new_param;

	pix = TBrowser_FindLocalParamX(self, TBRLocalParam_ID(in_param), in_root_pix);
	if(pix){
		/* replace */
		TBrowser_DeleteLocalParam(self, pix);
	}
	pix = TDataArena_NewItem(&self->fDataArena, in_size);
	if(!pix)
		return slim_pix_nil;

	new_param = TBrowser_LocateLocalParam(self, pix);
	slim_memcpy(new_param, in_param, in_size);
	TBrowser_UnlocateLocalParam(self, pix);

	TDataArena_ChainChildLast(&self->fDataArena, in_root_pix, pix);
	return pix;
}

void
TBrowser_ClearLocalParamsX(TBrowser *self, slim_pix in_root_pix)
{
	slim_pix cur, next;

	cur = TDataArena_FirstChild(&self->fDataArena, in_root_pix);
	while(cur){
		next = TDataArena_NextItem(&self->fDataArena, cur);
		TBrowser_DeleteLocalParam(self, cur);
		cur = next;
	}
}

/*
 * InvokerInfo
 */

void
TInvokerInfo_SetInvoker(TInvokerInfo *self, slim_int in_invoker, slim_int in_invoker_ex_info, slim_opaque in_requester)
{
	self->fInvoker = (slim_short)in_invoker;
	self->fInvokerExInfo = in_invoker_ex_info;
	self->fRequester = in_requester;
	if (self->fOriginalInvoker == SLIM_INVOKER_NOT_SCRIPT) {
		self->fOriginalInvoker = (slim_short)in_invoker;
		self->fOriginalInvokerExInfo = in_invoker_ex_info;
	}
}

void
TInvokerInfo_Initialize(TInvokerInfo *self)
{
	self->fInvoker = self->fOriginalInvoker = SLIM_INVOKER_NOT_SCRIPT;
	self->fInvokerExInfo = self->fOriginalInvokerExInfo = 0;
	self->fRequester = slim_nil;
	self->fInvokerCount = 0;
}

void
TInvokerInfo_Duplicate(TInvokerInfo *self, TInvokerInfo *in_src_info)
{
	if (in_src_info) {
		slim_memcpy(self, in_src_info, sizeof(TInvokerInfo));
	} else {
		TInvokerInfo_Initialize(self);
	}
}


/*
 * Event Param
 */

slim_pix
TBrowser_NewEventParamHolder(TBrowser *self)
{
	TBrowserEventParamHolder *holder;
	slim_pix pix;
	pix = TDataArena_NewItem(&self->fDataArena, sizeof(TBrowserEventParamHolder));
	if(pix == slim_pix_nil)
		return slim_pix_nil;
	holder = TDataArena_LocateItem(&self->fDataArena, pix);
	holder->fRefCount = 0;
	TDataArena_UnlocateItem(&self->fDataArena, pix);
	TDataArena_ChainChildLast(&self->fDataArena, self->fEventParamList, pix);
	return pix;
}

slim_pix
TBrowser_AppendEventParam(TBrowser *self, slim_pix in_holder, slim_char *in_name, slim_int in_name_len, slim_opaque in_value, TBrowserEventParam_TidyValueProc in_tidy_proc, slim_opaque in_aux)
{
	TFixedString name;
	TBrowserEventParam *param;
	slim_pix pix;

	/* TODO duplicate check ? */
	name = FixedString_NewSS(in_name, in_name_len);
	if(name == slim_nil)
		return slim_pix_nil;
	pix = TDataArena_NewItem(&self->fDataArena, sizeof(TBrowserEventParam));
	if(pix == slim_pix_nil){
		TFixedString_Delete(name);
		return slim_pix_nil;
	}
	param = TDataArena_LocateItem(&self->fDataArena, pix);
	param->fName = name;
	param->fValue = in_value;
	param->fTidyProc = in_tidy_proc;
	param->fAuxParam = in_aux;
	TDataArena_UnlocateItem(&self->fDataArena, pix);

	TDataArena_ChainChildLast(&self->fDataArena, in_holder, pix);
	return pix;
}

slim_pix
TBrowser_FindEventParam(TBrowser *self, slim_pix in_holder_pix, slim_char *in_name, slim_int in_name_len)
{
	TBrowserEventParam *param;
	slim_pix pix;
	TFixedString name;

	pix = TDataArena_FirstChild(&self->fDataArena, in_holder_pix);
	while(pix){
		param = TDataArena_LocateItem(&self->fDataArena, pix);
		name = param->fName;
		TDataArena_UnlocateItem(&self->fDataArena, pix);
		if(TFixedString_EqualSS(name, in_name, in_name_len))
			break;
		pix = TDataArena_NextItem(&self->fDataArena, pix);
	}
	return pix;
}

slim_opaque
TBrowser_EventParamValue(TBrowser *self, slim_pix in_pix)
{
	TBrowserEventParam *param;
	slim_opaque value;

	param = TDataArena_LocateItem(&self->fDataArena, in_pix);
	value = param->fValue;
	TDataArena_UnlocateItem(&self->fDataArena, in_pix);

	return value;
}

void
TBrowser_DeleteEventParam(TBrowser *self, slim_pix in_holder_pix, slim_char *in_name, slim_int in_name_len)
{
	slim_pix pix;
	pix = TBrowser_FindEventParam(self, in_holder_pix, in_name, in_name_len);
	if(pix == slim_pix_nil)
		return;

	TDataArena_RemoveItem(&self->fDataArena, pix);
}

/* Don't call this API explicitly */
static void
TBrowser_TidyEventParam(TBrowser *self, slim_pix in_pix)
{
	slim_opaque value, aux;
	TFixedString name;
	TBrowserEventParam_TidyValueProc tidy_proc;
	TBrowserEventParam *param;

	param = TDataArena_LocateItem(&self->fDataArena, in_pix);
	name = param->fName;
	value = param->fValue;
	tidy_proc = param->fTidyProc;
	aux = param->fAuxParam;
	TDataArena_UnlocateItem(&self->fDataArena, in_pix);

	TFixedString_Delete(name);
	if(tidy_proc != slim_nil)
		(*tidy_proc)(self, value, aux);
}

void
TBrowser_EventParamHolder_AddRef(TBrowser *self, slim_pix in_holder_pix)
{
	TBrowserEventParamHolder *holder;

	holder = TDataArena_LocateItem(&self->fDataArena, in_holder_pix);
	holder->fRefCount ++;
	TDataArena_UnlocateItem(&self->fDataArena, in_holder_pix);
}

void
TBrowser_EventParamHolder_DelRef(TBrowser *self, slim_pix in_holder_pix)
{
	TBrowserEventParamHolder *holder;
	slim_int ref_count;
	slim_pix pix, next_pix;

	holder = TDataArena_LocateItem(&self->fDataArena, in_holder_pix);
	ref_count = --holder->fRefCount;
	TDataArena_UnlocateItem(&self->fDataArena, in_holder_pix);
	if(ref_count == 0){
		pix = TDataArena_FirstChild(&self->fDataArena, in_holder_pix);
		while(pix){
			next_pix = TDataArena_NextItem(&self->fDataArena, pix);
			TBrowser_TidyEventParam(self, pix);
			TDataArena_RemoveItem(&self->fDataArena, pix);
			pix = next_pix;
		}
		TDataArena_RemoveItem(&self->fDataArena, in_holder_pix);
	}
}
