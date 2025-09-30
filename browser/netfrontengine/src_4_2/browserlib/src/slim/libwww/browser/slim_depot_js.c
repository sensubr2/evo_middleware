/*
	slim_depot_js.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/domevent.h>
#include <slim/private/www/domevent.h>
#include <slim/private/www/dombind.h>
#include <slim/private/token/domc.h>
#include <slim/private/token/domev.h>

#ifdef SLIM_CONFIG_LOOM
#include <jsb/jsbinding.h>
#include <slim/www/loom_dom.h>
#else /* start !SLIM_CONFIG_LOOM */
#include <slim/js/js.h>
#include <slim/www/dom.h>
#endif /* end !SLIM_CONFIG_LOOM */

#ifdef SLIM_CONFIG_DOM

#define TPageDepotScriptEngineClass_DOMBindClass(classe) (&(classe)->fDOMBindClass)
#define TPageDepotScriptEngineClass_JSClass(classe) (&(classe)->fBrowser->fJavaScriptCoreClass)
#define TPageDepotScriptEngine_DOMBind(engine) (&(engine)->fDOMBind)

slim_bool
JSBind_Initialize(TPageDepotScriptEngineClass* in_class, TNSPlugin *in_plugin)
{
	TDOMBindClass *bind_class = TPageDepotScriptEngineClass_DOMBindClass(in_class);
	TJSClass *core_class = TPageDepotScriptEngineClass_JSClass(in_class);
	slim_bool result;
	TDOMModules modules;
	slim_int i = 0;


	modules.fModules = SLIM_CONFIG_DOM_MAX_MODULES;

	TDOMModuleEntry_DOM0_Init(&modules.fEntry[i]);
	TDOMModuleEntry_DOM1_Init(&modules.fEntry[++i]);
	TDOMModuleEntry_DOM2_Init(&modules.fEntry[++i]);

#ifdef SLIM_CONFIG_USE_HBBTV
	TDOMModuleEntry_DOM822_Init(&modules.fEntry[++i]);
#endif
#ifdef SLIM_CONFIG_USE_WEBGL
	TDOMModuleEntry_DOM712_Init(&modules.fEntry[++i]);
#endif /*SLIM_CONFIG_USE_WEBGL*/
	in_class->fType = SLIM_MIME_TEXT_JAVASCRIPT;
	result = JS_Initialize(core_class, &in_class->fBrowser->fI18NConverterClass);
	if (result) {
		core_class->fPostTimeoutDialogProc = TBrowser_PostJSTimeoutDialog;
		core_class->fZapTimeoutRelatedCommandsProc = TBrowser_ZapJSTimeoutRelatedCommands;
		core_class->fMaxStayTime = in_class->fMaxStayTime;
		JS_SetUserData(core_class, (slim_opaque)bind_class);
		result = DOMBind_Initialize(bind_class, in_class->fBrowser, &modules,
									in_plugin, slim_nil, core_class);
	}
	return result;
}

slim_bool
JSBind_SetNavigatorAttr(TPageDepotScriptEngineClass* in_class, slim_int in_attr, slim_opaque in_value)
{
	TDOMBindClass *bind_class = TPageDepotScriptEngineClass_DOMBindClass(in_class);
	return DOMBind_SetNavigatorAttr(bind_class, in_attr, in_value);
}

void
JSBind_NotifyFinalize(TPageDepotScriptEngineClass* in_class)
{
}

void
JSBind_Finalize(TPageDepotScriptEngineClass* in_class)
{
	TDOMBindClass *bind_class = TPageDepotScriptEngineClass_DOMBindClass(in_class);
	TJSClass *core_class = TPageDepotScriptEngineClass_JSClass(in_class);
	JS_Finalize(core_class);
	DOMBind_Finalize(bind_class);
}

void
JSBind_NotifyDeletePane(TPageDepotScriptEngineClass* in_class, TBrowserPane *in_pane, slim_bool in_delete)
{
	TDOMBindClass *bind_class = TPageDepotScriptEngineClass_DOMBindClass(in_class);
	DOMBind_NotifyDeletePane(bind_class, in_pane, in_delete);
}

void
JSBind_QueryDeleteNode(TPageDepotScriptEngineClass *in_class, TNetDoc *in_netdoc, slim_pix in_pix, slim_bool *out_can_delete)
{
	TDOMBindClass *bind_class = TPageDepotScriptEngineClass_DOMBindClass(in_class);
	DOMBind_QueryDeleteNode(bind_class, in_netdoc, in_pix, out_can_delete);
}

void
JSBind_NotifyMutation(TPageDepotScriptEngineClass *in_class, TNetDoc *in_netdoc, slim_int in_ntfy_type, slim_pix in_node_pix, slim_pix in_node2_pix, slim_pix in_node3_pix)
{
	TDOMBindClass *bind_class = TPageDepotScriptEngineClass_DOMBindClass(in_class);
	DOMBind_NotifyMutation(bind_class, in_netdoc, in_ntfy_type, in_node_pix, in_node2_pix, in_node3_pix);
}

slim_int
JSBind_PreProgress(TPageDepotScriptEngineClass *in_class)
{
	TDOMBindClass *bind_class = TPageDepotScriptEngineClass_DOMBindClass(in_class);
	SLIM_LOG_FUNCENTER(DOMBind, PreProgress, bind_class, (""));
	DOMBind_PreProgress(bind_class);
	SLIM_LOG_FUNCEXIT((""));
	return SLIM_INT_MAX;
}

slim_int
JSBind_PostProgress(TPageDepotScriptEngineClass *in_class)
{
	TDOMBindClass *bind_class = TPageDepotScriptEngineClass_DOMBindClass(in_class);
	TJSClass *core_class = TPageDepotScriptEngineClass_JSClass(in_class);
#ifdef SLIM_CONFIG_LOOM
	slim_int min_sleep;
	slim_bool gc;

	SLIM_LOG_FUNCENTER(DOMBind, PostProgress, bind_class, (""));
	min_sleep = DOMBind_PostProgress(bind_class);
	SLIM_LOG_FUNCEXIT(("ret=%d", min_sleep));

	if (core_class->fFlag & JSCLASS_FLAG_CONTEXT_DELETED) {
		core_class->fFlag &= ~(JSCLASS_FLAG_CONTEXT_DELETED|JSCLASS_FLAG_REQUEST_GC);
		/* Some contexts are in use. */
		gc = JSGC_CollectAll(core_class);
		/* CAUTION: This function is not interested in a result of GC. */
		SLIM_ASSERT(gc || (!gc));
	} else if (core_class->fFlag & JSCLASS_FLAG_REQUEST_GC) {
		if (JSGC_ExceedGCHeadroom(core_class)) {
			gc = JSGC_CollectAll(core_class);
			/* CAUTION: This function is not interested in a result of GC. */
			SLIM_ASSERT(gc || (!gc));
		}
		core_class->fFlag &= ~JSCLASS_FLAG_REQUEST_GC;
	}

	return min_sleep;
#else /* end SLIM_CONFIG_LOOM */
	slim_int min_sleep, sleep;

	SLIM_LOG_FUNCENTER(DOMBind, PostProgress, bind_class, (""));
	min_sleep = DOMBind_PostProgress(bind_class);
	SLIM_LOG_FUNCEXIT(("ret=%d", min_sleep));
	if (core_class->fFlag & JSCLASS_FLAG_CONTEXT_DELETED) {
		core_class->fFlag &= ~(JSCLASS_FLAG_CONTEXT_DELETED|JSCLASS_FLAG_REQUEST_GC);
		if (core_class->fUsedContext <= 0) {
			/* No context is in use. */
			JS_MakeEmpty(core_class);
		}
#ifdef SLIM_CONFIG_DELAY_COLLECT_ALL_JSGC
		else if (!(core_class->fFlag & JSCLASS_FLAG_GC_ON_DOC_PROG) && core_class->fUsedContext > 0) {
			/* Some contexts are in use. */
			JSGC_CollectAll(core_class);
		}
#else
		else {
			/* Some contexts are in use. */
			JSGC_CollectAll(core_class);
		}
#endif
	} else if (core_class->fFlag & JSCLASS_FLAG_REQUEST_GC) {
		slim_bool col;
		if (core_class->fFlag & JSCLASS_FLAG_GC_ON_DOC_PROG) {
			col = core_class->fItems > core_class->fRemain + JS_OBJECT_GCSTART_CONSTANT; /* proper? */
		} else {
			col = slim_true;
		}
		sleep = core_class->fRequestGCTime - slimGetTickCount();
		
		if (sleep <= 0 && col) {
			JSGC_CollectYoung(core_class);
		} else if (sleep > 0) {
			min_sleep = SLIM_MIN(min_sleep, sleep);
		}
	}
#ifdef SLIM_CONFIG_DELAY_COLLECT_ALL_JSGC
	else if (core_class->fFlag & JSCLASS_FLAG_REQUEST_COLLECT_ALL_GC) {
		if (core_class->fUsedContext > 0) {
			/* Some contexts are in use. */
			JSGC_CollectAll(core_class);
		}
		core_class->fFlag &= ~JSCLASS_FLAG_REQUEST_COLLECT_ALL_GC;
	}
#endif
	return min_sleep;
#endif /* end !SLIM_CONFIG_LOOM */
}

#ifdef SLIM_CONFIG_RECOVER_MEMORYCRISIS_FROMJSGC
slim_bool
JSBind_RecoverMemoryCrisis(slim_opaque in_arg, slim_int in_size)
{
	TPageDepotScriptEngineClass* self = (TPageDepotScriptEngineClass*)in_arg;
	TJSClass *core_class = TPageDepotScriptEngineClass_JSClass(self);
	slim_int old;
#ifdef SLIM_CONFIG_LOOM
	slim_bool gc;
#endif
	if (core_class->fBindContext != slim_nil && core_class->fItems > core_class->fRemain) {
		core_class->fFlag |= JSCLASS_FLAG_GC_RECOVER_MEMORY_CRISIS;
		old = core_class->fGCSweepMaxTime;
		core_class->fGCSweepMaxTime = JS_DEFAULT_MEMORY_CRISIS_GC_SWEEP_MAX_TIME;
#ifdef SLIM_CONFIG_LOOM
		gc = JSGC_CollectAll(core_class);
#else
		JSGC_CollectAll(core_class);
#endif
		core_class->fGCSweepMaxTime = old;
		core_class->fFlag &= ~ JSCLASS_FLAG_GC_RECOVER_MEMORY_CRISIS;
#ifdef SLIM_CONFIG_LOOM
		return gc;
#else
		return slim_true;
#endif
	}
	return slim_false;
}
#endif

#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_USE_GEOLOCATION
slim_int
JSBind_NotifyGeolocationPosition(TPageDepotScriptEngineClass *in_class, TGeolocationAsyncInfo in_async_info, TBrowserPane *in_pane,
									 slim_int in_result_type, slim_opaque in_result_data)
{
	TDOMBindClass *bind_class = TPageDepotScriptEngineClass_DOMBindClass(in_class);
	return DOMBind_NotifyGeolocationPosition(bind_class, in_async_info, in_pane, in_result_type, in_result_data);
}
#endif /* SLIM_CONFIG_USE_GEOLOCATION */
#endif /* SLIM_CONFIG_LOOM */

/* instance */
slim_bool
JSBind_NewContext(TPageDepotScriptEngine *self, TPageOutline *in_page, TContentParserStore *in_parser, TBrowserPane *in_pane)
{
	TDOMBind *bind = TPageDepotScriptEngine_DOMBind(self);
	TDOMBindClass *bind_class = TPageDepotScriptEngineClass_DOMBindClass(self->fClass);
	TJSClass *core_class = TPageDepotScriptEngineClass_JSClass(self->fClass);
	TJSContext ctx;
	TJSThread thread;
	TJSObject gobj;
	slim_int charset;
	TDOMValue v;
#ifndef SLIM_CONFIG_LOOM
	iTJSObject *iobj;
#else	
	sii_bool ok;
#endif

	charset = TPageOutline_ContentStringCharSet(in_page);
#ifdef SLIM_CONFIG_LOOM
	if (charset == SLIM_CHARSET_UNKNOWN) {
		charset = JS_GetArchCharSet(core_class);
	}
#endif
	ctx = JSContext_New(core_class, charset);
	if (!ctx)
		return slim_false;
	if (!TDOMBind_Initialize(bind, bind_class, core_class, ctx, in_parser, self)) {
		TJSContext_Delete(ctx);
		return slim_false;
	}
	TJSContext_SetUserData(ctx, (slim_opaque)bind);
	thread = JSThread_New(ctx);
	if (!thread) {
		TDOMBind_Finalize(bind);
		TJSContext_Delete(ctx);
		return slim_false;
	}
#ifdef SLIM_CONFIG_LOOM_DEBUG
		
		if(thread)
		{
			thread->fPageDepotScriptEngine = (slim_opaque)self;
		}
	#endif

#ifdef SLIM_CONFIG_LOOM
	ctx->fJSPrototype[JS_CONTEXT_PROTO_PROGRESSIVE_FX] = (slim_opaque)jsFState_NewCellFunctionProgressiveFXProto(sii_reint_cast(jsbFThread *, thread->fThread));
	if (ctx->fJSPrototype[JS_CONTEXT_PROTO_PROGRESSIVE_FX] == slim_nil) {
		goto memory_error;
	}
	TJSCell_GCLock(ctx->fClass, sii_reint_cast(jsFCell *, ctx->fJSPrototype[JS_CONTEXT_PROTO_PROGRESSIVE_FX]));
	ok = jsFCellFunctionProgressiveFXProto_PrepareStdProps(sii_reint_cast(jsFCellObject *, ctx->fJSPrototype[JS_CONTEXT_PROTO_PROGRESSIVE_FX]), sii_reint_cast(jsbFThread *, thread->fThread));
	if (!ok) {
		TJSCell_GCUnlock(ctx->fClass, sii_reint_cast(jsFCell *, ctx->fJSPrototype[JS_CONTEXT_PROTO_PROGRESSIVE_FX]));
		goto memory_error;
	}

	gobj = (TJSObject)((jsbFHostContext*)ctx->fHostContext)->fDefaultState->fGlobalObject;
#else
	/* make global object */
	gobj = JSGlobalObject_New(ctx, thread);
	if (!gobj)
		goto memory_error;
	/* To mark 'gray' to this global object in gc. */
	iobj = TJSObject_Locate(core_class, gobj);
	if (iobj->fYoung > SLIM_JSGC_GEN_TEMPORARY)
		iobj->fYoung = SLIM_JSGC_GEN_TEMPORARY;
	TJSObject_Unlocate(core_class, gobj);
#endif

	/* DOM binding, bind window object */
	if (!TDOMBind_CreateWindowObj(bind, thread, gobj, slim_nil, in_pane, slim_true  /* the first self window object */))
		goto memory_error;

	/* In IE way, set 'window.event' to null (Loom todo: can't handle it properly yet...) */
	TDOMValue_SetNull(&v);
	if (!TJSObject_InvokePutSS(thread, gobj, SLIM_T("event"), 5, &v))
		goto memory_error;

	TJSThread_Delete(thread);
	self->fContext = (slim_opaque)ctx;
	return slim_true;

memory_error:
	/* DOM bind finalize will free binding object and bound object in Script Engine */
	TJSThread_Delete(thread);
	TDOMBind_Finalize(bind);
	TJSContext_Delete(ctx);
	return slim_false;
}

slim_opaque
JSBind_StartThread(TPageDepotScriptEngine *self, slim_char *in_script, slim_int in_len, TPageScriptInfo *in_info)
{
	slim_int ctx_charset, charset;
	TDOMBind *bind = TPageDepotScriptEngine_DOMBind(self);
	TPageOutline *outline;
	TJSContext ctx;
#ifdef SLIM_CONFIG_LOOM_DEBUG
	slim_char* url_address;
#endif
	TJSThread thrd;
#ifdef SLIM_CONFIG_USE_BINARY_JAVASCRIPT
	slim_bool bin;
#endif
#ifdef SLIM_CONFIG_LOOM_DEBUG
	url_address = slim_nil;
#endif

	ctx = (TJSContext)self->fContext;

	/* for safety */
	ctx_charset = TJSContext_CharSet(ctx);
	if (ctx_charset < 0) {
		outline = TBrowserPane_PageOutline(bind->fSelfPane);
		ctx_charset = TPageOutline_ContentStringCharSet(outline);
		SLIM_ASSERT(ctx_charset >= 0);
		TJSContext_SetCharSet(ctx, ctx_charset);
	}

	if (in_info->fCharset > SLIM_CHARSET_UNKNOWN) {
		charset = in_info->fCharset;
	} else {
		charset = ctx_charset;
	}
#ifdef SLIM_CONFIG_USE_BINARY_JAVASCRIPT
	bin = in_info->fURL && in_info->fContentType == SLIM_MIME_APPLICATION_X_BINARY_JAVASCRIPT;
	if (bin) 
	{
		if(thread)
		{
			thread->fPageDepotScriptEngine = (slim_opaque)self;
			thread->fScriptPix = in_info->fScriptPix;
#ifdef SII_CONFIG_JS_DEBUG
			((jsbFProgram*)thread->fParsingProgram)->fThreadScriptPix = (sii_pix)in_info->fScriptPix;
#endif
		}

		return (slim_opaque)JSThread_NewSS(ctx, in_script, in_len, 1,
			JS_CODETYPE_GLOBAL, JS_FUNCTION_FLAG_BINARY, slim_nil);
	}
	
#endif
#ifdef SLIM_CONFIG_LOOM_DEBUG
	if (in_info->fURL)
		url_address = TURLString_Locate(in_info->fURL);
#endif
	thrd = JSThread_NewAndStartProgressiveParse(ctx, in_script, in_len, in_info->fLineNumber,
		JS_CODETYPE_GLOBAL, JS_FUNCTION_FLAG_INHIBIT_RETURN, charset);
	if (thrd && in_info->fURL) {
		thrd->fURL = URLString_NewUS(in_info->fURL);
		thrd->fPageDepotScriptEngine = (slim_opaque)self;
#ifdef SII_CONFIG_JS_DEBUG		
		thrd->fScriptPix = in_info->fScriptPix;
		((jsbFProgram*)thrd->fParsingProgram)->fThreadScriptPix = (sii_pix)in_info->fScriptPix;
#endif
	}
	return (slim_opaque)thrd;
}

slim_int
JSBind_ParseUserScript(TPageDepotScriptEngine *self, slim_char *in_script, slim_int in_len, TPageScriptInfo *in_info, slim_opaque *out_thread)
{
#ifdef SLIM_CONFIG_LOOM
	slim_opaque thread;

	if (in_info->fContentType == SLIM_MIME_APPLICATION_X_BINARY_JAVASCRIPT) {
		return SLIM_E_NOTSUPPORTED; /* Loom does not support Binary JS */
	} else {
		thread = (slim_opaque)JSThread_NewSSConverted((TJSContext)self->fContext, in_script, in_len, in_info->fLineNumber, -1, in_info->fCharset, SLIM_FLAG_NONE);
	}
	if (!thread)
		return SLIM_E_INVAL; /* syntax error or no memory */
	*out_thread = thread;
	return SLIM_E_OK;
#else
	slim_opaque thread;
	if (in_info->fContentType == SLIM_MIME_APPLICATION_X_BINARY_JAVASCRIPT) {
		thread = (slim_opaque)JSThread_NewSS((TJSContext)self->fContext, in_script, in_len, 1,
			JS_CODETYPE_GLOBAL, JS_FUNCTION_FLAG_BINARY, slim_nil);
	} else {
		thread = (slim_opaque)JSThread_NewSS((TJSContext)self->fContext, in_script, in_len, in_info->fLineNumber,
			JS_CODETYPE_GLOBAL, JS_FUNCTION_FLAG_INHIBIT_RETURN|JS_FUNCTION_FLAG_HIDE_SOURCE, slim_nil);
	}
	if (!thread)
		return SLIM_E_INVAL; /* syntax error or no memory */
	*out_thread = thread;
	return SLIM_E_OK;
#endif
}

slim_int
JSBind_Progress(TPageDepotScriptEngine *self, slim_bool in_pagemake)
{
	slim_int min_sleep;
	TDOMBind *bind = TPageDepotScriptEngine_DOMBind(self);

	if (!self->fContext)
		return SLIM_INT_MAX;
	if (bind->fSelfPane && (bind->fSelfPane->fPaneFlag & SLIM_PANE_SCRIPT_STOPPED))
		return SLIM_INT_MAX;

	SLIM_LOG_FUNCENTER(TDOMBind, Progress, bind, ("stay=%d", self->fClass->fMaxStayTime));
	min_sleep = TDOMBind_Progress(bind, self->fClass->fMaxStayTime);
	SLIM_LOG_FUNCEXIT(("ret=%d", min_sleep));
	return min_sleep;
}

slim_int
JSBind_ThreadProgress(TPageDepotScriptEngine *self, slim_opaque in_thread)
{
	slim_int err;
	TDOMBind *bind = TPageDepotScriptEngine_DOMBind(self);
	TBrowserPane *pane = bind->fSelfPane;
	TJSThread thread = (TJSThread)in_thread;

	if (pane && (pane->fPaneFlag & SLIM_PANE_SCRIPT_STOPPED))
		return SLIM_INT_MAX;

	if (!TJSThread_IsProgress(thread) || TJSThread_CheckMemoryError(thread))
		return SLIM_INT_MAX;

#if defined(SLIM_CONFIG_DEBUG) && defined(SLIM_CONFIG_JS_DEBUG)
	{
		TURLString url;
		slim_char *str;
		if (pane && pane->fContent)
			url = TContent_URL(pane->fContent);
		else 
			url = slim_nil;
		if (url) {
			str = TURLString_Locate(url);
			SLIM_JS_DP(TScriptEngine_Class(thread), ("TJSThread_Progress %08x: pane = %08x, freq = %8d, tick = %8d, url = %s",
				thread, pane, TBrowserPane_Browser(pane)->fDebugProgressFrequency, slimGetTickCount(), str));
			TURLString_Unlocate(url);
		}
	}
#endif
	err = TJSThread_Progress(thread, self->fClass->fMaxStayTime);
	return (err == SLIM_E_WOULDBLOCK) ? 0 /* busy */ : SLIM_INT_MAX /* idle or iosleep */;
}

void
JSBind_StopThread(TPageDepotScriptEngine *self, slim_opaque in_thread)
{
	TJSThread thread = (TJSThread)in_thread;
	TJSClass *core_class = TPageDepotScriptEngineClass_JSClass(self->fClass);
	if (thread) {
		TJSThread_End(thread);
		TJSThread_Delete(thread);
#ifdef SLIM_CONFIG_LOOM
		core_class->fFlag |= JSCLASS_FLAG_REQUEST_GC;
#else
		if (!(core_class->fFlag & JSCLASS_FLAG_REQUEST_GC) && core_class->fGCDelayPeriod >= 0) {
			core_class->fFlag |= JSCLASS_FLAG_REQUEST_GC;
			core_class->fRequestGCTime = slimGetTickCount() + core_class->fGCDelayPeriod;
		}
#endif
	}
}

void
JSBind_DeleteContext(TPageDepotScriptEngine *self)
{
	TDOMBind *bind = TPageDepotScriptEngine_DOMBind(self);
	TJSContext ctx = (TJSContext)self->fContext;

	/* unregister timer entry */
	DOMBind_UnregisterBind(bind->fClass, bind);
	TDOMBind_DeleteAllProgressEntry(bind, SLIM_E_GENERIC);
	/* zap command */
	TDOMBind_ZapCommands(bind);
	TDOMBind_Finalize(bind);
	if (ctx) {
#ifdef SLIM_CONFIG_LOOM
	    TJSObject gobj = (TJSObject)((jsbFHostContext*)ctx->fHostContext)->fDefaultState->fGlobalObject;
        TDOMBind_DeleteTDOMObjFromGlobalObject(bind, gobj);
		SLIM_ASSERT(ctx->fJSPrototype[JS_CONTEXT_PROTO_PROGRESSIVE_FX] != slim_nil);
		TJSCell_GCUnlock(ctx->fClass, sii_reint_cast(jsFCell *, ctx->fJSPrototype[JS_CONTEXT_PROTO_PROGRESSIVE_FX]));
#endif
		TJSContext_Delete(ctx);
	}
}

static slim_pix
JSBind_ElementToOutline(TPageDepotScriptEngine *self, slim_pix in_element_pix)
{
	TPageOutline *outline;
	TOutlineItem *item;
	slim_pix pix;
	TPageOutlineTraverse trav;
	slim_int dir;
	TDOMBind *bind = TPageDepotScriptEngine_DOMBind(self);

	if (in_element_pix == slim_pix_nil)
		return slim_pix_nil;

	outline = TBrowserPane_PageOutline(bind->fSelfPane);

	TPageOutlineTraverse_Initialize(&trav, TPageOutline_Root(outline), SLIM_DOWN);
	for (;;) {
		if (TPageOutlineTraverse_Visited(&trav, TPageOutline_Root(outline), SLIM_UP))
			break;
		TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
		if (dir == SLIM_DOWN) {
			item = TPageOutline_LocateItem(outline, pix);
			if (item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT) {
				if (item->uElement.fEditorElement == in_element_pix) {
					TPageOutline_UnlocateItem(outline, pix);
					return pix;
				}
			}
			TPageOutline_UnlocateItem(outline, pix);
		}
	}
	return slim_pix_nil;
}

slim_opaque
JSBind_NewEventObj(TPageDepotScriptEngine *self, TPageEvent *in_event)
{
	TJSClass *classe;
	TJSThread thread;
	TDOMObj obj, global_obj, view_obj, target_obj, related_target_obj, from_target_obj, to_target_obj;
	slim_pix window_pix, outline_pix, related_outline_pix, body_pix;
	slim_int module;
	TDOMBind *bind = TPageDepotScriptEngine_DOMBind(self);
	TPageOutline *outline;

	if (!self->fContext)
		return slim_nil;
	thread = JSThread_New((TJSContext)self->fContext);
	if (!thread)
		return slim_nil;



	if(thread)
	{
		thread->fPageDepotScriptEngine = (slim_opaque)self;

	}


	module = PageEventTypeID_Module(in_event->u.Object.fEventType->fID);

	obj = TScriptEngine_NewDOMEventObj(thread, module, bind);
	if (!obj) {
		TJSThread_Delete(thread);
		return slim_nil;
	}

	classe = TJSContext_JSClass((TJSContext)self->fContext);
	global_obj = TJSContext_GObj((TJSContext)self->fContext);
	target_obj = related_target_obj = to_target_obj = from_target_obj = slim_nil;
	view_obj = slim_nil;
	window_pix = TDOMObj_GetWindowPix(classe, global_obj);
	outline_pix = JSBind_ElementToOutline(self, in_event->u.Object.fTarget);
	if (outline_pix) {
		outline = TBrowserPane_PageOutline(bind->fSelfPane);
		if (TPageOutline_IsDOMUnreadableNode(outline, outline_pix)) {
			outline_pix = slim_pix_nil;
			SLIM_TRACE();
		}
	}
	if (outline_pix) {
		target_obj = DOMBind_CreateNodeObj(bind->fClass, thread, window_pix, outline_pix,
			SLIM_DOM_READWRITE, -1, slim_nil);
	}
	switch(module) {
	case SLIM_DOMEVENT_MODULE_UIEVENTS:
		view_obj = global_obj;
		TScriptEngine_DOMEventObjInitUIEvent(thread, obj, in_event,
			target_obj,	/* target */
			view_obj	/* view */
			);
		break;
	case SLIM_DOMEVENT_MODULE_MOUSEEVENTS:
		if (in_event->u.Object.fEventType->fID == SLIM_PAGEEVENT_TYPEID_MOUSEOVER ||
			in_event->u.Object.fEventType->fID == SLIM_PAGEEVENT_TYPEID_MOUSEOUT) {
			related_outline_pix = JSBind_ElementToOutline(self, in_event->u.Mouse.fRelatedTarget);
			if (related_outline_pix) {
				outline = TBrowserPane_PageOutline(bind->fSelfPane);
				if (TPageOutline_IsDOMUnreadableNode(outline, related_outline_pix)) {
					related_outline_pix = slim_pix_nil;
					SLIM_TRACE();
				}
			}
			if (related_outline_pix) {
				window_pix = TDOMObj_GetWindowPix(classe, global_obj);
				related_target_obj = DOMBind_CreateNodeObj(bind->fClass, thread, window_pix,
					related_outline_pix, SLIM_DOM_READWRITE, -1, slim_nil);
			}
			if (in_event->u.Object.fEventType->fID == SLIM_PAGEEVENT_TYPEID_MOUSEOVER) {
				from_target_obj = related_target_obj;
				to_target_obj = target_obj;
			} else {
				from_target_obj = target_obj;
				to_target_obj = related_target_obj;
			}
		}
		view_obj = global_obj;
#ifdef SLIM_CONFIG_LOOM
		if (!TScriptEngine_DOMEventObjInitMouseEvent(thread, obj, in_event,
			target_obj,	/* target */
			view_obj,	/* view */
			related_target_obj	/* relatedTarget */,
			from_target_obj /* fromElement */,
			to_target_obj /* toElement */)) {
			return slim_nil;
		}
#else
		TScriptEngine_DOMEventObjInitMouseEvent(thread, obj, in_event,
			target_obj,	/* target */
			view_obj,	/* view */
			related_target_obj	/* relatedTarget */,
			from_target_obj /* fromElement */,
			to_target_obj /* toElement */);
#endif
		break;
	case SLIM_DOMEVENT_MODULE_KEYEVENTS:
		view_obj = global_obj;
		TScriptEngine_DOMEventObjInitKeyEvent(thread, obj, in_event,
			target_obj,	/* target */
			view_obj	/* view */);
		break;
#ifdef SLIM_CONFIG_USE_HBBTV
	case SLIM_DOMEVENT_MODULE_STREAMEVENTS:
		TScriptEngine_DOMEventObjInitStreamEvent(thread, obj, in_event, target_obj);
		break;
#endif
#ifdef SLIM_CONFIG_USE_WEBSTORAGE
	/* if undef USE_WEBSTORAGE, it acts as MODULE_EVENTS */
	case SLIM_DOMEVENT_MODULE_STORAGEEVENTS:
		TScriptEngine_DOMEventObjInitStorageEvent(thread, obj, in_event, global_obj);
		ScriptEngine_DOMEventObjSetFlag(classe, obj, SLIM_DOMEVENT_FLAG_TARGET_WINDOW);
		break;
#endif /* SLIM_CONFIG_USE_WEBSTORAGE */
#ifdef SLIM_CONFIG_USE_XDM
	case SLIM_DOMEVENT_MODULE_MESSAGEEVENTS:
		TScriptEngine_DOMEventObjInitMessageEvent(thread, obj, in_event,
			target_obj /* target */);
		break;
#endif /* SLIM_CONFIG_USE_XDM */
#ifdef SLIM_CONFIG_USE_SESSIONHISTORY
	case SLIM_DOMEVENT_MODULE_POPSTATEEVENTS:
		if (outline_pix == slim_pix_nil) {
			target_obj = global_obj;
			if (TScriptEngine_CheckSupportESMP(thread)) {
				outline = TBrowserPane_PageOutline(bind->fSelfPane);
				body_pix = TPageOutline_FindHTMLBodyElement(outline);
				if (body_pix != slim_pix_nil) {
					target_obj = DOMBind_CreateNodeObj(bind->fClass, thread, window_pix,
													   body_pix, SLIM_DOM_READWRITE, -1, slim_nil);
				}
			}
			ScriptEngine_DOMEventObjSetFlag(classe, obj, SLIM_DOMEVENT_FLAG_TARGET_WINDOW);
		}
		view_obj = global_obj;
		TScriptEngine_DOMEventObjInitPopStateEvent(thread, obj, in_event,
			target_obj,	/* target */
			view_obj	/* view */);
		break;
#endif /* SLIM_CONFIG_USE_SESSIONHISTORY */
	case SLIM_DOMEVENT_MODULE_EVENTS:
	case SLIM_DOMEVENT_MODULE_HTMLEVENTS:
	default:
		if (in_event->u.Object.fEventType->fID == SLIM_PAGEEVENT_TYPEID_LOAD ||
			in_event->u.Object.fEventType->fID == SLIM_PAGEEVENT_TYPEID_UNLOAD) {
			if (outline_pix == slim_pix_nil) {
				target_obj = global_obj;
				if (TScriptEngine_CheckSupportESMP(thread)) {
					outline = TBrowserPane_PageOutline(bind->fSelfPane);
					body_pix = TPageOutline_FindHTMLBodyElement(outline);
					if (body_pix != slim_pix_nil) {
						target_obj = DOMBind_CreateNodeObj(bind->fClass, thread, window_pix,
							body_pix, SLIM_DOM_READWRITE, -1, slim_nil);
					}
				}
				ScriptEngine_DOMEventObjSetFlag(classe, obj, SLIM_DOMEVENT_FLAG_TARGET_WINDOW);
			}
		} else if (in_event->u.Object.fEventType->fID == SLIM_PAGEEVENT_TYPEID_DOMCONTENTLOADED) {
			target_obj = DOMBind_CreateNodeObj(bind->fClass, thread, window_pix,
								TPageOutline_Root(TBrowserPane_PageOutline(bind->fSelfPane)),
								SLIM_DOM_READONLY, SLIM_DOM1_IF_HTMLDocument, slim_nil);
		}
		TScriptEngine_DOMEventObjInitEvent(thread, obj, in_event,
			target_obj	/* target */);
		break;
	}
	TJSThread_Delete(thread);
	SLIM_JS_DP(classe, ("new event obj: [%x] %s", obj, DOMEventInfo_GetItemName(in_event->u.Object.fEventType->fID)));
	return (slim_opaque)obj;
}

void
JSBind_DeleteEventObj(TPageDepotScriptEngine *self, slim_opaque in_event_obj)
{
	TJSClass *classe;
	if (!self->fContext)
		return;
	classe = TJSContext_JSClass((TJSContext)self->fContext);

	TJSObject_ResetClass(classe, (TJSObject)in_event_obj, slim_true);
	TJSObject_GCUnlock(classe, (TJSObject)in_event_obj);
	SLIM_JS_DP(classe, ("del event obj: [%x]", in_event_obj));
}

slim_pix PageDepotScriptEngine_OutlinePixForElement(TPageDepotScriptEngine *self, slim_pix in_element_pix)
{
	return JSBind_ElementToOutline(self,in_element_pix);
}

slim_opaque
JSBind_StartEventThread(TPageDepotScriptEngine *self, slim_char *in_str, slim_int in_len,
	TPageScriptInfo *in_info, slim_opaque in_function, TPageThread_Event *in_page_thread)
{
	/*
		in_page_thread->fEventObject
		in_page_thread->fEventPhase
		in_page_thread->fCurrentNode	outline_pix
	*/
	TJSThread thread;
	TJSObject this_obj, func_obj, global_obj;
	TJSClass *classe;
	TPageOutline *outline;
	slim_pix window_pix, node_pix, root_pix, body_pix;
	TDOMBind *bind = TPageDepotScriptEngine_DOMBind(self);
	slim_int charset;
	TJSContext ctx;
	TDOMValue v;
#ifndef SLIM_CONFIG_LOOM
	TJSRegArray *reg;
#endif
#if defined SLIM_CONFIG_USE_HBBTV && defined SLIM_CONFIG_LOOM
	jsFValue vHbbtvParams;
#else
	TJSValue vHbbtvParams;
#endif
#ifdef SLIM_CONFIG_USE_HBBTV
	slim_bool passHbbtvEventObjectAsParams = slim_false;
	TFixedString sHbbtvParams;
	TPageEventListener_Script *listener;
	slim_int listener_type;
	TPageDepot *depot = TBrowserPane_PageDepot(bind->fSelfPane);
	slim_int event_type = SLIM_PAGEEVENT_TYPEID_NONE;
#endif

	slim_int nargs = 0;

	SLIM_ASSERT(in_str || in_function);

	if (!self->fContext)
		return slim_nil;

	ctx = (TJSContext)self->fContext;
	classe = TJSContext_JSClass(ctx);
	global_obj = TJSContext_GObj(ctx);
	outline = TBrowserPane_PageOutline(bind->fSelfPane);

	charset = TJSContext_CharSet(ctx);
	if (charset < 0) {
		charset = TPageOutline_ContentStringCharSet(outline);
		SLIM_ASSERT(charset >= 0);
		TJSContext_SetCharSet(ctx, charset);
	}

	JSTHREAD_PUSH_USAGE(classe, SLIM_T("Event"));
	thread = JSThread_New(ctx);
	JSTHREAD_POP_USAGE(classe);
	if (!thread)
		return slim_nil;



	if(thread)
	{
		thread->fPageDepotScriptEngine = (slim_opaque)self;
	}



	window_pix = TDOMObj_GetWindowPix(classe, global_obj);
	node_pix = in_page_thread->fCurrentNode;
	root_pix = TPageOutline_Root(outline);
	if (node_pix != root_pix) {
		this_obj = DOMBind_CreateNodeObj(bind->fClass, thread, window_pix, node_pix,
			SLIM_DOM_READWRITE, -1, slim_nil);
	} else if (ScriptEngine_DOMEventObjFlag(classe, (TJSObject)in_page_thread->fEventObject) & SLIM_DOMEVENT_FLAG_TARGET_WINDOW) {
		this_obj = global_obj;
		if (TScriptEngine_CheckSupportESMP(thread)) {
			body_pix = TPageOutline_FindHTMLBodyElement(outline);
			if (body_pix) {
				node_pix = body_pix;
				this_obj = DOMBind_CreateNodeObj(bind->fClass, thread, window_pix,
					node_pix, SLIM_DOM_READWRITE, -1, slim_nil);
			}
		}
	} else {
		this_obj = DOMBind_CreateNodeObj(bind->fClass, thread, window_pix, node_pix,
			SLIM_DOM_READONLY, SLIM_TOKEN_DOM0A_document->fAttrIFType, slim_nil);
	}
	if (!this_obj)
		goto memory_error1;
	SLIM_DOM_DP(bind, ("this_obj = %x, outline_pix = %x", this_obj, node_pix));

	if (in_str) {
		func_obj = DOMBind_CreateEventListenerObj(bind->fClass, thread, (this_obj == global_obj), global_obj,
			window_pix, node_pix, in_str, in_len, in_info->fLineNumber);
		if (!func_obj)
			goto memory_error1;
	}else{
		func_obj = (TJSObject)in_function;
#ifdef SLIM_CONFIG_LOOM
		if (!TJSObject_GCLock(classe, func_obj))
			goto memory_error1;
#else
		TJSObject_GCLock(classe, func_obj);
#endif
	}

	if (!TJSThread_Begin(thread))
		goto memory_error2;

#ifdef SLIM_CONFIG_USE_HBBTV 
	
	sHbbtvParams = FixedString_NewSS(SLIM_TKNAM_DOMEA_type, SLIM_TKLEN_DOMEA_type);
#ifdef SLIM_CONFIG_LOOM
	slim_memset(&vHbbtvParams,0,sizeof(jsFValue));
#else
	slim_memset(&vHbbtvParams,0,sizeof(TJSObject));
#endif
	if(sHbbtvParams) {
		if(TJSObject_Get(thread, (TDOMObj)in_page_thread->fEventObject , sHbbtvParams, JS_OBJECTGET_FLAG_NONE, &vHbbtvParams)
#ifdef SLIM_CONFIG_LOOM
		&& jsFValue_IsString(vHbbtvParams)
#endif
		) {	
			
#ifdef SLIM_CONFIG_LOOM
			slim_int len;
			sii_wchar* event_name;
			jsFCellString* value = jsFValue_GetString(vHbbtvParams);
			if (value && (event_name = jsFCellString_GetBuffer(value)))
			{
				len = jsFCellString_Length(value);
				event_type = DOM1EventInfo_GetEventId(event_name, len);
			}
#else /*SLIM_CONFIG_LOOM*/
			TJSString js_str;
			slim_char *str;
			slim_int len;
			if( slim_nil != (js_str = TJSValue_ToString(&vHbbtvParams)))
			{
				str = TJSString_Lock(js_str);
				len = TJSString_Length(js_str);		
				event_type = DOMUtil_FindEventType(&str, &len, slim_false);
				TJSString_Unlock(js_str);
				TJSString_Delete(js_str);
			}
			
#endif /*SLIM_CONFIG_LOOM*/
			

			if(SLIM_PAGEEVENT_IS_HBBTV_EVENT(event_type)) 
			{
					listener = TPageDepot_LocateItem(depot, in_page_thread->fCurrentListener);
					listener_type = listener->fEventListenerType;
					TPageDepot_UnlocateItem(depot, in_page_thread->fCurrentListener);
					passHbbtvEventObjectAsParams = (listener_type == SLIM_PAGEEVENT_LISTENER_TYPE_SCRIPT);
			} else {
					event_type = SLIM_PAGEEVENT_TYPEID_NONE;
				}
			
		}
		TFixedString_Delete(sHbbtvParams);
	}
#endif

	/* Set currentTarget and eventPhase */
	if (in_page_thread->fEventObject) {
#ifdef SLIM_CONFIG_LOOM
		if (!TScriptEngine_DOMEventObjPrepareDispatch(thread, (TDOMObj)in_page_thread->fEventObject, this_obj, in_page_thread->fEventPhase))
			goto memory_error3;
#else /* end !SLIM_CONFIG_LOOM */
		TScriptEngine_DOMEventObjPrepareDispatch(thread, (TDOMObj)in_page_thread->fEventObject, this_obj, in_page_thread->fEventPhase);
#endif /* end !SLIM_CONFIG_LOOM */
		TDOMValue_SetObj(&v, classe, (TDOMObj)in_page_thread->fEventObject);
	} else {
		/* for safety */
		TDOMValue_SetNull(&v);
	}

	/* In IE way, set 'window.event' to an event object */
	if (!TJSObject_InvokePutSS(thread, global_obj, SLIM_T("event"), 5, &v))
		goto memory_error3;

#ifdef SLIM_CONFIG_LOOM
	{
		jsFState *js_state;

		js_state = sii_reint_cast(jsFState *, thread->fThread);

		jsFState_PushObject(js_state, sii_reint_cast(jsFCellObject *, func_obj));
		jsFState_PushObject(js_state, sii_reint_cast(jsFCellObject *, this_obj));

#ifdef SLIM_CONFIG_USE_HBBTV
	if(SLIM_PAGEEVENT_IS_HBBTV_EVENT(event_type) && passHbbtvEventObjectAsParams) {
		int i = 0;
		int nHbbtvParams = HBBTVEvent_GetNumberOfParameters(event_type);

		while(i < nHbbtvParams) {
			SLIM_ROM HBBTVParamsInfo *paramInfo = HBBTVEvent_GetParametersInfo(event_type, i);
			TFixedString sParamName = FixedString_NewSS(paramInfo->attr, paramInfo->attrlen);
			if(sParamName) {
				if(TJSObject_Get(thread, (TDOMObj)in_page_thread->fEventObject, sParamName, JS_OBJECTGET_FLAG_NONE, &vHbbtvParams)) {
					TFixedString_Delete(sParamName);
					jsFState_PushValue(js_state, vHbbtvParams);
					nargs++;
				} else {
					TFixedString_Delete(sParamName);
					/* If a parameter is not found, it may have been omited (OnPlayStateChange) and thus it will be undefined */
					jsFState_PushNull(js_state);
					nargs++;
					break;
				}
			}
			i++;
		}
	
	} else {
#endif /*SLIM_CONFIG_USE_HBBTV*/
		if (in_page_thread->fEventObject) {
	/* In Netscape way, pass as an arguments (access by 'event' or 'arguments[0]') */
			jsFState_PushObject(js_state, sii_reint_cast(jsFCellObject *, in_page_thread->fEventObject));
			nargs++;
		} else {
			jsFState_PushNull(js_state);
			nargs++;
		}
#ifdef SLIM_CONFIG_USE_HBBTV
	}
#endif
		if (in_str) {
			if (!jsFState_DoCall(js_state, nargs)) {
				goto memory_error3;
			}
		} else {
			if (!jsFState_DoCall(js_state, nargs)) {
				goto memory_error3;
			}
		}
	}
#else
	/* In Netscape way, pass as an arguments (access by 'event' or 'arguments[0]') */
	reg = TJSThread_LockReg(thread);
#ifdef SLIM_CONFIG_USE_HBBTV
	if(SLIM_PAGEEVENT_IS_HBBTV_EVENT(event_type) && passHbbtvEventObjectAsParams) {
		int i = 0;
		int nHbbtvParams = HBBTVEvent_GetNumberOfParameters(event_type);

		while(i < nHbbtvParams) {
			SLIM_ROM HBBTVParamsInfo *paramInfo = HBBTVEvent_GetParametersInfo(event_type, i);
			TFixedString sParamName = FixedString_NewSS(paramInfo->attr, paramInfo->attrlen);
			if(sParamName) {
				if(TJSObject_Get(thread, (TDOMObj)in_page_thread->fEventObject, sParamName, JS_OBJECTGET_FLAG_NONE, &vHbbtvParams)) {
					TFixedString_Delete(sParamName);
					if (TJSRegArray_Append(reg, &vHbbtvParams) < 0) {
						TJSThread_UnlockReg(thread);
						goto memory_error3;
					}
				} else {
					TFixedString_Delete(sParamName);
					/* If a parameter is not found, it may have been omited (OnPlayStateChange) and thus it will be undefined */
					break;
				}
			}
			i++;
		}
		TJSRegArray_SetArgc(reg, i);
	} else {
#else
	if(1) {
#endif /* SLIM_CONFIG_USE_HBBTV */
	if (TJSRegArray_Append(reg, &v) < 0) {
		TJSThread_UnlockReg(thread);
		goto memory_error3;
	}
	TJSRegArray_SetArgc(reg, 1);
	TJSThread_UnlockReg(thread);

	SLIM_ASSERT(0); /* should use DoCall */
	/* call event handler */
	if (!TJSThread_InvokeCall(thread, this_obj, func_obj)) {
		goto memory_error3;
	}
#endif /* end !SLIM_CONFIG_LOOM */
	TJSObject_GCUnlock(classe, func_obj);

#ifdef SLIM_CONFIG_LOOM
	thread->fThreadFlag |= JSTHREAD_FLAG_STARTEDBYEVENT;
#endif

	return (slim_opaque)thread;

memory_error3:
	TJSThread_End(thread);
memory_error2:
	TJSObject_GCUnlock(classe, func_obj);
memory_error1:
	TJSThread_Delete(thread);
	return slim_nil;
}

void
JSBind_StopEventThread(TPageDepotScriptEngine *self, slim_opaque in_thread, TPageEvent *inout_event)
{
	TJSThread thread;
	TDOMValue v;
	TJSObject global_obj;
	TJSClass *core_class = TPageDepotScriptEngineClass_JSClass(self->fClass);
	slim_pix listener_pix;
	TPageEventListener_Script *listener;
	slim_int listener_type;
	TDOMBind *bind = TPageDepotScriptEngine_DOMBind(self);
	TPageDepot *depot = TBrowserPane_PageDepot(bind->fSelfPane);

	thread = (TJSThread)in_thread;
	TJSThread_End(thread);
	if (inout_event != slim_nil) {
		listener_pix = inout_event->u.Object.fCurrentListener;
		listener = TPageDepot_LocateItem(depot, listener_pix);
		listener_type = listener->fEventListenerType;
		TPageDepot_UnlocateItem(depot, listener_pix);
		SLIM_ASSERT(listener_type == SLIM_PAGEEVENT_LISTENER_TYPE_SCRIPT ||
			listener_type == SLIM_PAGEEVENT_LISTENER_TYPE_DOM);
		if (listener_type == SLIM_PAGEEVENT_LISTENER_TYPE_SCRIPT) {
			if (TJSThread_CType(thread) == JS_C_RETURN) {
				TJSThread_CValue(thread, &v);
				if (inout_event->u.Object.fEventType->fID == SLIM_PAGEEVENT_TYPEID_MOUSEOVER) {
#if 1
					if (TDOMValue_IsBool(&v) && TDOMValue_IsTrue(&v))	/* Mozilla compatible */
#else
					if (!(TDOMValue_IsUndefined(&v) || (TDOMValue_IsBool(&v) && TDOMValue_IsFalse(&v))))	/* IE compatible */
#endif
						inout_event->u.Object.fCurrentFlag |= SLIM_PAGEEVENT_FLAG_CANCELED;
				} else {
					if (TDOMValue_IsBool(&v) && TDOMValue_IsFalse(&v))
						inout_event->u.Object.fCurrentFlag |= SLIM_PAGEEVENT_FLAG_CANCELED;
				}
			}
		}
	}

	/* In IE way, set 'window.event' to null */
	global_obj = TJSContext_GObj((TJSContext)self->fContext);
	TDOMValue_SetNull(&v);
	TJSObject_InvokePutSS(thread, global_obj, SLIM_T("event"), 5, &v);

	TJSThread_Delete(thread);
#ifdef SLIM_CONFIG_LOOM
	core_class->fFlag |= JSCLASS_FLAG_REQUEST_GC;
#else
	if (!(core_class->fFlag & JSCLASS_FLAG_REQUEST_GC) && core_class->fGCDelayPeriod >= 0) {
		core_class->fFlag |= JSCLASS_FLAG_REQUEST_GC;
		core_class->fRequestGCTime = slimGetTickCount() + core_class->fGCDelayPeriod;
	}
#endif
}

slim_bool
JSBind_IsThreadRunning(TPageDepotScriptEngine *self, slim_opaque in_thread)
{
	TDOMBind *bind = TPageDepotScriptEngine_DOMBind(self);
	if (bind->fSelfPane && (bind->fSelfPane->fPaneFlag & SLIM_PANE_SCRIPT_STOPPED))
		return slim_false;

	return TJSThread_IsProgress((TJSThread)in_thread) &&
		!TJSThread_CheckMemoryError((TJSThread)in_thread);
}

void
JSBind_DeleteFuncObj(TPageDepotScriptEngine *self, slim_opaque in_func_obj)
{
	TJSClass *classe;
	if (!self->fContext)
		return;
	classe = TJSContext_JSClass((TJSContext)self->fContext);
	TJSObject_GCUnlock(classe, (TJSObject)in_func_obj);
}

void
JSBind_Abort(TPageDepotScriptEngine *self)
{
	TDOMBind *bind = TPageDepotScriptEngine_DOMBind(self);
	if (!self->fContext)
		return;
	/* abort timer */
	DOMBind_UnregisterBind(bind->fClass, bind);
	TDOMBind_DeleteAllProgressEntry(bind, SLIM_E_GENERIC);
	/* zap command */
	TDOMBind_ZapCommands(bind);
}
	
/* API */

void
PageDepotScriptEngine_SetJavaScriptEngine(TPageDepotScriptEngineClass *self, TBrowser *in_browser)
{
	self->fBrowser = in_browser;
	self->fMaxStayTime = 200;	/* msec */ /* Ugh!: pref */
	/* class */
	self->fInitialize = JSBind_Initialize;
	self->fSetNavigatorAttr = JSBind_SetNavigatorAttr;
	self->fNotifyFinalize = JSBind_NotifyFinalize;
	self->fFinalize = JSBind_Finalize;
	self->fNotifyDeletePane = JSBind_NotifyDeletePane;
	self->fQueryDeleteNode = JSBind_QueryDeleteNode;
	self->fNotifyMutation = JSBind_NotifyMutation;
	self->fPreProgress = JSBind_PreProgress;
	self->fPostProgress = JSBind_PostProgress;
#ifdef SLIM_CONFIG_RECOVER_MEMORYCRISIS_FROMJSGC
	self->fRecoverMemoryCrisis = JSBind_RecoverMemoryCrisis;
#endif
#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_USE_GEOLOCATION
	self->fNotifyGeolocationPosition = JSBind_NotifyGeolocationPosition;
#endif /* SLIM_CONFIG_USE_GEOLOCATION */
#endif /* SLIM_CONFIG_LOOM */
	/* instance */
	self->fNewContext = JSBind_NewContext;
	self->fStartThread = JSBind_StartThread;
	self->fParseUserScript = JSBind_ParseUserScript;
	self->fProgress = JSBind_Progress;
	self->fThreadProgress = JSBind_ThreadProgress;
	self->fStopThread = JSBind_StopThread;
	self->fDeleteContext = JSBind_DeleteContext;
	self->fNewEventObj = JSBind_NewEventObj;
	self->fDeleteEventObj = JSBind_DeleteEventObj;
	self->fStartEventThread = JSBind_StartEventThread;
	self->fStopEventThread = JSBind_StopEventThread;
	self->fIsThreadRunning = JSBind_IsThreadRunning;
	self->fDeleteFuncObj = JSBind_DeleteFuncObj;
	self->fAbort = JSBind_Abort;
#ifdef SLIM_CONFIG_DOM_DEBUG
	self->fDOMBindClass.fPrintfProc = slim_nil;
	self->fDOMBindClass.fNotifyProc = slim_nil;
#endif
}

#endif /* SLIM_CONFIG_DOM */

