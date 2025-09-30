/*
	slim_wml.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_WML

slim_int
THTTPChannel_WP_DetermineRetriever(TContentChannelClass *in_class,
								TURLString in_url, slim_int in_method, TPostData in_post_data,
								slim_int in_cache_mode, slim_int in_flag, slim_int *out_cache_type)
{
	slim_int retriever;

	retriever = THTTPChannel_DetermineRetriever(in_class, in_url, in_method, in_post_data, in_cache_mode, in_flag, out_cache_type);

	if (in_cache_mode != SLIM_CONTENT_CACHE_CACHEONLY && retriever == SLIM_CONTENT_RETRIEVER_CACHE) {
		THTTPChannelClass *classe;
		THTTPCacheKey key;
		TContentCoreSpecInfo info;
		slim_opaque item_id;
		slim_int type;
		slim_bool found;
		
		slim_memset(&info, 0, sizeof(TContentCoreSpecInfo));
		classe = (THTTPChannelClass *)in_class;
		key.fURL = in_url;
		key.fMethod = in_method;
		key.fPostData = in_post_data;
		type = SLIM_CONTENT_CACHE_TYPE_HTTPCACHE;
		found = (*classe->fFindCacheProc)(classe, &key, (in_flag & SLIM_RETRIEVER_FLAG_RESOLVE_REDIRECT_URL), &type, &item_id);
		SLIM_ASSERT(found);
		if (!(*classe->fGetCoreSpecInfoProc)(classe, type, item_id, &info))
			return SLIM_E_NOMEM;

		/* WAP-120-UACACH-20010413_a, User Agent Caching Model 4.1.1 */
		if (MIMEInfo_IDIsWML(in_class->fMIMEInfoClass, TContentCoreSpecInfo_ContentType(&info)) &&
			TContentCoreSpecInfo_ExpireType(&info) == SLIM_CONTENT_EXPIRE_MUST_REVALIDATE) {
			retriever = SLIM_CONTENT_RETRIEVER_VALIDATOR;			
			if (in_method == SLIM_CONTENT_METHOD_POST) {
				retriever = SLIM_CONTENT_RETRIEVER_CHANNEL;
				if (out_cache_type)
					*out_cache_type = SLIM_CONTENT_CACHE_TYPE_NONE;
			}	
		}
		
		(*classe->fTidyCoreSpecInfoProc)(classe, type, item_id, &info);
	}
	return retriever;
}

void
TBrowserPane_WP_CloseNextContent(TBrowserPane *self, slim_int in_case)
{
	slim_bool need_renovate = slim_false;
	TPageMaker *pmaker = slim_nil;
	
	if(!self->fNextContent)
		return;

	pmaker = TBrowserPane_PageMaker(self);

	if (pmaker->fClass && pmaker->fClass->fPageMakerType == SLIM_PAGEMAKER_WML) {
		TWMLPageMaker *pwmlmaker = (TWMLPageMaker *)pmaker;	
		switch(in_case) {
		case SLIM_PANE_CLOSENEXT_ABORT:
		case SLIM_PANE_CLOSENEXT_UNKNOWN_CONT:
		case SLIM_PANE_CLOSENEXT_NO_CONT:
		case SLIM_PANE_CLOSENEXT_HANDLE_ERROR:
			/* aborted by onenterevent */
			if (pwmlmaker->fSelectedCardInfo.fLastExitTriggerType == SLIM_WMLTRANSIT_TRIGGER_FORWARD || 
				pwmlmaker->fSelectedCardInfo.fLastExitTriggerType == SLIM_WMLTRANSIT_TRIGGER_BACKWARD) {
				need_renovate = slim_true;
				self->fPaneFlag &= ~SLIM_PANE_ABORT_CONTENT;
			}
			TWMLPageMaker_SetExitTriggerType(pwmlmaker, SLIM_WMLTRANSIT_TRIGGER_UNKNOWN);
			pwmlmaker->fFlag &= ~SLIM_WMLMAKER_NEED_EXITCARD;	
			break;
		default:
			break;
		}
	}

	TBrowserPane_Default_CloseNextContent(self, in_case);

	if (need_renovate) {
		TRenovateInfo info;

		info.fReason = SLIM_BROWSER_RENOVATE_ABORT_WML;
		info.fFlag = SLIM_FLAG_NONE;
		info.fRequestCharset = SLIM_CHARSET_UNKNOWN;
		info.fAutoDetectLangset = SLIM_I18N_LANGSET_ANON;

		TBrowserPane_Renovate(self, &info);
		return;
	}
}

slim_int
TBrowser_WP_PaneHandleNextContent(TBrowser *self, TBrowserPane *in_pane)
{
	slim_int mime_type;
	TWMLContext *ctx;
	TContent content;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_REVERSE_INULL
	if(!in_pane){
		return SLIM_E_GENERIC;	/* Ugh!: SLIM_E_NOMEM? */
	}
#endif
	ctx = TBrowserWindow_WMLContext(TBrowserPane_BrowserWindow(in_pane));
	if (!ctx)
		return SLIM_E_GENERIC;	/* Ugh!: SLIM_E_NOMEM? */
	if(in_pane){
		content = in_pane->fNextContent;
		mime_type = TContent_ContentType(content);
		if(!MIMEInfo_IDIsWML(TContent_MIMEInfoClass(content), mime_type)){
			TWMLContext_NextContentIsNotWML(ctx);
		}else if(in_pane->fBrowserWindow->fRootPane != in_pane){
			/* WML is unable to be displayed in sub pane */
			TBrowser_PostError(self, SLIM_BROWSER_ERROR_TYPE_PANE, in_pane, SLIM_BROWSER_ERROR_BADMIMETYPE, TContent_URL(content), 0);
#ifdef SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS
			TBrowser_PostContentError(self, in_pane, SLIM_CONTENT_E_BADMIMETYPE, -1, TContent_URL(content), TContent_By(content), slim_false, slim_true,slim_nil);
#else /* SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS */
			TBrowser_PostContentError(self, in_pane, SLIM_CONTENT_E_BADMIMETYPE, -1, TContent_URL(content), TContent_By(content), slim_false, slim_true);
#endif /* SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS */
			if (in_pane->fPaneFlag & SLIM_PANE_NEWFRAME) {
				if (!TBrowserPane_OpenBlankPage(in_pane, slim_nil, SLIM_CONTENT_BY_FRAME)) {
					return SLIM_E_NOMEM;
				}
				in_pane->fNextFlag |= SLIM_PANE_WINDOW_OPENED;
			} else {
				TBrowserPane_CloseNextContent(in_pane, SLIM_PANE_CLOSENEXT_UNKNOWN_CONT);
			}
			return SLIM_E_WOULDBLOCK;
		}
	}

	return TBrowser_Default_PaneHandleNextContent(self, in_pane);
}

static slim_bool
TBrowser_WP_InitSchemaStore(TBrowser *self)
{
	TxxMLSchema schema, *p;

	/* WML */
	TWMLSchema_Initialize(&schema, SLIM_xxMLSCHEMA_WML);
	p = TxxMLSchemaStore_RegisterSchema(&self->fSchemaStore, &schema);
	if (p == slim_nil)
		return slim_false;
	WMLInfo_Register(&self->fSchemaStore, p);

	/* WML Loose */
	TWMLSchema_Initialize(&schema, SLIM_xxMLSCHEMA_WML_LOOSE);
	p = TxxMLSchemaStore_RegisterSchema(&self->fSchemaStore, &schema);
	if (p == slim_nil)
		return slim_false;
	
	return slim_true;
}

#ifdef SLIM_CONFIG_USE_WMLSCRIPT
slim_int
TContentDeterminer_WMLScript_AdoptMIMEType(TContentDeterminer *self, slim_bool in_first_time, slim_bool in_final)
{
	slim_int header_mimetype, mimetype;

	mimetype = TContentDeterminer_Default_AdoptMIMEType(self, in_first_time, in_final);
	/*
	 * To determine MIMEType for WMLScript, customize TContentDeterminer_WP_AdoptMIMEType.
	 * If TContent_HeaderMIMEType returns SLIM_MIME_TEXT_WMLSCRIPT or SLIM_MIME_APPLICATION_WMLSC, 
	 * Just determine it and return.
	 */
	if (!WMLScript_IsKilled()) {
		header_mimetype = TContent_HeaderMIMEType(self->fContent);
		if (header_mimetype == SLIM_MIME_TEXT_WMLSCRIPT || header_mimetype == SLIM_MIME_APPLICATION_WMLSC || header_mimetype == SLIM_MIME_APPLICATION_WMLSCRIPTC) {
			return header_mimetype;
		}
	}

	return mimetype;
}
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */

SLIM_API slim_bool
TBrowser_WP_Initialize(TBrowser *self, THTMLPageMakerStylePref *in_pref)
{
	slim_pix pix;
	TString new_header;
	
	self->fPaneHandleNextContent = TBrowser_WP_PaneHandleNextContent;
	self->fBrowserPaneClass.fCloseNextContentProc = TBrowserPane_WP_CloseNextContent;
	self->fHTTPChannelClass.fBase.fDetermineRetrieverProc = THTTPChannel_WP_DetermineRetriever;
	
	if (in_pref)
		slim_memcpy(&self->fHTMLPageMakerClass.fStylePref, in_pref, sizeof(THTMLPageMakerStylePref));

	WMLContext_Initialize(&self->fWMLContextClass);

	WMLTokenResolver_Initialize(&self->fWMLTokenResolverClass);
	WMLParser_Initialize(&self->fWMLParserClass, &self->fURLSchemeInfoClass, &self->fCDATAFormatterClass,
		&self->fContentDeterminerClass, &self->fSchemaStore, &self->fPref.fContentParserMaxStayTime,
		&self->fTextXMLReaderClass, &self->fBinaryXMLReaderClass, &self->fWMLTokenResolverClass);
	WMLPageMaker_InitNetDocProcessor( &self->fWMLProcessorClass );
	WMLPageMaker_Initialize(&self->fWMLPageMakerClass);
#ifdef SLIM_CONFIG_USE_WMLSCRIPT
	if (!WMLScript_IsKilled()) {
		WMLScript_Initialize();
	}
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */

#ifdef SLIM_CONFIG_USE_WMLSCRIPT
	new_header = String_NewCS(SLIM_T("Accept: multipart/mixed, application/vnd.wap.xhtml+xml, application/xhtml+xml; profile=\"http://www.wapforum.org/xhtml\", text/vnd.wap.wml, image/vnd.wap.wbmp, text/vnd.wap.wmlscript, application/vnd.wap.wmlscriptc, */*\015\012"));
#else /* !SLIM_CONFIG_USE_WMLSCRIPT */
	new_header = String_NewCS(SLIM_T("Accept: multipart/mixed, application/vnd.wap.xhtml+xml, application/xhtml+xml; profile=\"http://www.wapforum.org/xhtml\", text/vnd.wap.wml, image/vnd.wap.wbmp, */*\015\012"));
#endif /* !SLIM_CONFIG_USE_WMLSCRIPT */
	if (new_header == slim_nil)
		return slim_false;
	if (!HTTPStream_SetDefaultHeaders(TBrowser_HTTPStreamClass(self), new_header)) {
		TString_Delete(new_header);
		return slim_false;
	}
	TString_Delete(new_header);

#ifdef SLIM_CONFIG_USE_WMLSCRIPT
	/* for WMLScript */
	self->fContentDeterminerClass.fAdoptMIMEType = TContentDeterminer_WMLScript_AdoptMIMEType;
#endif

	/* for WCSS */
	self->fPageDepotClass.fFlag |= SLIM_DEPOT_MARQUEE_WCSS_MODE;

	/* for WML */
	pix = ContentHandler_NewInternalHandler(
		&self->fContentHandlerClass, (TContentParserClass *)&self->fWMLParserClass,
		&self->fWMLProcessorClass);
	if(!pix) return slim_false;
	if(!ContentHandler_SetHandler(&self->fContentHandlerClass, SLIM_MIME_TEXT_WML, pix, slim_nil))
		return slim_false;
	if(!ContentHandler_SetHandler(&self->fContentHandlerClass, SLIM_MIME_APPLICATION_WMLC, pix, slim_nil))
		return slim_false;


#ifdef SLIM_CONFIG_USE_WMLSCRIPT
	if (!WMLScript_IsKilled()) {
		/* for WMLScript (textual form). */
		pix = ContentHandler_NewCallbackHandler(&self->fContentHandlerClass, WMLScript_HandleContent, slim_nil, (slim_opaque)SLIM_MIME_TEXT_WMLSCRIPT /* fUserData */);
		if(!pix) return slim_false;
		if(!ContentHandler_SetHandler(&self->fContentHandlerClass, SLIM_MIME_TEXT_WMLSCRIPT, pix, slim_nil)) {
			return slim_false;
		}
		/* for WMLScript (binary form) */
		pix = ContentHandler_NewCallbackHandler(&self->fContentHandlerClass, WMLScript_HandleContent, slim_nil, (slim_opaque)SLIM_MIME_APPLICATION_WMLSC /* fUserData */);
		if(!pix) return slim_false;
		if(!ContentHandler_SetHandler(&self->fContentHandlerClass, SLIM_MIME_APPLICATION_WMLSC, pix, slim_nil)) {
			return slim_false;
		}
		if(!ContentHandler_SetHandler(&self->fContentHandlerClass, SLIM_MIME_APPLICATION_WMLSCRIPTC, pix, slim_nil)) {
			return slim_false;
		}
	}
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */

	TBrowser_WP_InitSchemaStore(self);

#ifdef SLIM_CONFIG_DOM
	/* for ESMP */
	if (!(self->fJavaScriptCoreClass.fFlag & JSCLASS_FLAG_SUPPORT_ESMP)) {
		JS_SetESMPMode(&self->fJavaScriptCoreClass);
		JS_SetESMPStrictReadOnlyMode(&self->fJavaScriptCoreClass);
	}
#endif
	return slim_true;
}

SLIM_API void
TBrowser_WP_Finalize(TBrowser *self)
{
#ifdef SLIM_CONFIG_USE_WMLSCRIPT
	if (!WMLScript_IsKilled()) {
		WMLScript_Finalize();
	}
	/*
	 * WMLScript TODO: Do I need finalizing of content handler?
	 */
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */
	WMLPageMaker_Finalize(&self->fWMLPageMakerClass);
	WMLParser_Finalize(&self->fWMLParserClass);
	WMLTokenResolver_Finalize(&self->fWMLTokenResolverClass);
}

#endif /* SLIM_CONFIG_USE_WML */
