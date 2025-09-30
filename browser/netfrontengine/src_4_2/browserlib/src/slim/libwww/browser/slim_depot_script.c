/*
	slim_depot_script.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

#ifdef STB_PATCHES_ALT_MEMORY_ALLOCATED_TYPE
extern slim_int gMemAlt_MemAllocatedType;
#endif

static slim_opaque
TPageDepot_InvokeThread_Event(TPageDepot *self, TPageThread_Event *in_page_thread,
							  TString in_src, slim_opaque in_function)
{
	/*
		in_page_thread->fEventObject
		in_page_thread->fEventPhase
		in_page_thread->fCurrentNode	outline_pix
	*/
	slim_char *s;
	slim_int len;
	slim_opaque thread;
	TPageScriptInfo info;

	if (in_src) {
		s = TString_Lock(in_src);
		len = slim_strlen(s);
#ifdef SLIM_CONFIG_DEBUG
		SLIM_DP(("EVENT: script invoked: %.*s", SLIM_MIN(len, 40), s));
#endif
	} else {
		s = slim_nil;
		len = 0;
	}
	info.fLineNumber = 1;
	info.fContentType = SLIM_MIME_UNKNOWN;
	info.fURL = slim_nil;
	thread = TPageDepotScriptEngine_StartEventThread(in_page_thread->fEngine, s, len, &info, in_function, in_page_thread);
#ifdef SLIM_CONFIG_USE_HBBTV
	SLIM_DP(("EVENT: script invoked: %.*s %08X", SLIM_MIN(len, 40), s, thread));
#endif
	if (in_src)
		TString_Unlock(in_src);
	return thread;
}

slim_bool
TPageDepot_NewPageThread_Event(TPageDepot *self, TPageEventTarget *in_target, slim_pix in_listener_pix,
								TPageEventListener *in_listener, slim_pix in_event_pix, TPageEvent *in_event)
{
	slim_pix pix;
	TPageThread_Event *page_thread;
	slim_opaque event_obj;
	TPageDepotScriptEngine *engine;
	slim_int err;

	SLIM_ASSERT(in_listener->uObject.fEventListenerType == SLIM_PAGEEVENT_LISTENER_TYPE_SCRIPT ||
		in_listener->uObject.fEventListenerType == SLIM_PAGEEVENT_LISTENER_TYPE_DOM);

	if (!(self->fFlag & SLIM_DEPOT_STARTED))
		return slim_false;

	{
		TNetDoc *netdoc = TPageDepot_NetDoc(self);
		TPageOutline *outline = TNetDoc_PageOutline(netdoc);
		if (TPageOutline_IsDOMUnreadableNode(outline, in_target->fCommon.fOutlinePix)) {
			/* ignore event */
			SLIM_TRACE();
			return slim_true;
		}
	}

	err = TPageDepot_QueryStartScript(self);
	if (err != SLIM_E_OK) {
		if (err == SLIM_E_WOULDBLOCK)
			in_listener->uObject.fListenerFlag |= SLIM_PAGELISTENER_FLAG_WOULDBLOCK;
		else if (err == SLIM_E_NOMEM)
			return slim_false;
		return slim_true;
	}

	/* Ugh!: engine type? */
	engine = TPageDepot_FindScriptEngine(self, SLIM_MIME_TEXT_JAVASCRIPT, slim_true);
	if (!engine)
		return slim_false;

	pix = TPageDepot_FirstChild(self, in_event_pix);
	if (!pix) {
		pix = TPageDepot_NewItem(self, sizeof(TPageThread_Event));
		if (pix == slim_pix_nil)
			return slim_false;
		TPageDepot_ChainChildLast(self, in_event_pix, pix);
		event_obj = TPageDepotScriptEngine_NewEventObj(engine, in_event);
		if (!event_obj) {
			TPageDepot_RemoveItem(self, pix);
			return slim_false;
		}
	} else {
		page_thread = TPageDepot_LocateItem(self, pix);
		event_obj = page_thread->fEventObject;
		TPageDepot_UnlocateItem(self, pix);
	}
	page_thread = TPageDepot_LockItem(self, pix);
	page_thread->fType = SLIM_PAGETHREAD_EVENT;
	page_thread->fThreadFlag = SLIM_FLAG_NONE;
	page_thread->fThreadState = SLIM_PAGETHREAD_STATE_EXECUTE_SCRIPT;
	page_thread->fCurrentNode = in_target->fCommon.fOutlinePix;
	page_thread->fCurrentListener = in_listener_pix;
	page_thread->fEventPhase = in_event->u.Object.fEventPhase;
	page_thread->fEventObject = event_obj;
	page_thread->fEngine = engine;
	if (!(in_listener->uObject.fListenerFlag & SLIM_PAGELISTENER_FLAG_SCRIPT_FUNCTION))
		page_thread->fThread = TPageDepot_InvokeThread_Event(self, page_thread, in_listener->uScript.fScript, slim_nil);
	else if (in_listener->uScript.fFunction)
		page_thread->fThread = TPageDepot_InvokeThread_Event(self, page_thread, slim_nil, in_listener->uScript.fFunction);
	else
		page_thread->fThread = slim_nil;
	if (page_thread->fThread != slim_nil)
		in_listener->uObject.fListenerFlag |= SLIM_PAGELISTENER_FLAG_SCRIPTFIRED;
	TPageDepot_UnlockItem(self, pix);
	return slim_true;
}

static void
TPageDepot_NotifyScriptEvent(TPageDepot *self, slim_pix in_page_script_pix, slim_int in_event_id)
{
	TPageScript *script;
	TNetDoc *netdoc = TPageDepot_NetDoc(self);
	TPageEditor *editor = TPageDepot_PageEditor(self);
	TEditorItem_Element *elem;
	slim_pix element_pix, outline_pix, eventtarget_pix;
	TPageEvent event;
	TPageOutline *outline = TNetDoc_PageOutline(netdoc);
	TOutlineItem *item;
	SLIM_ROM TPageEventType *eventtype = slim_nil;

	SLIM_ASSERT((in_event_id == SLIM_PAGEEVENT_TYPEID_ERROR) || (in_event_id == SLIM_PAGEEVENT_TYPEID_LOAD));
	switch (in_event_id) {
	case SLIM_PAGEEVENT_TYPEID_LOAD:
		eventtype = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_LOAD];
		break;
	case SLIM_PAGEEVENT_TYPEID_ERROR:
		/* todo */
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	if (eventtype == slim_nil) 
		return;

	script = TPageDepot_LocateItem(self, in_page_script_pix);
	if (script->fScriptFlag & SLIM_PAGESCRIPT_FLAG_ELEMENT_DELETED) {
		TPageDepot_UnlocateItem(self, in_page_script_pix);
		return;
	}
	outline_pix = script->fOutlinePix;
	TPageDepot_UnlocateItem(self, in_page_script_pix);
	item = TPageOutline_LocateItem(outline, outline_pix);
	SLIM_ASSERT(TOutlineItem_GetHTMLElementInfo(item)->fBase.fID == SLIM_TKID_HTEL_script);
	element_pix = item->uElement.fEditorElement;
	TPageOutline_UnlocateItem(outline, outline_pix);
	if (element_pix == slim_pix_nil) {
		return;
	}
	elem = TPageEditor_LocateItem(editor, element_pix);
	eventtarget_pix = elem->fEventTarget;
	TPageEditor_UnlocateItem(editor, element_pix);
	if (eventtarget_pix == slim_pix_nil) {
		return;
	}

	slim_memset(&event, 0, sizeof(TPageEvent));
	event.u.Object.fEventType = eventtype;
	event.u.Object.fCurrentFlag = eventtype->fFlag;
	TPageEditor_FireEventAtElement(editor, element_pix, &event);
}

static void
TPageDepot_AbortThread(TPageDepot *self, slim_pix in_page_thread_pix, TPageThread *in_page_thread)
{
	switch(in_page_thread->uScheme.fType) {
	case SLIM_PAGETHREAD_EVENT:
		in_page_thread->uEvent.fThreadState = SLIM_PAGETHREAD_STATE_DORMANT;
		if (in_page_thread->uEvent.fThread) {
			TPageDepotScriptEngine_StopEventThread(in_page_thread->uEvent.fEngine, in_page_thread->uEvent.fThread, slim_nil);
			in_page_thread->uEvent.fThread = slim_nil;
		}
		break;
	case SLIM_PAGETHREAD_SCHEME:
		in_page_thread->uScheme.fThreadState = SLIM_PAGETHREAD_STATE_DORMANT;
		if (in_page_thread->uScheme.fExecuteURL) {
			TURLString_Delete(in_page_thread->uScheme.fExecuteURL);
			in_page_thread->uScheme.fExecuteURL = slim_nil;
		}
		if (in_page_thread->uScheme.fThread) {
			TPageDepotScriptEngine_StopThread(in_page_thread->uScheme.fEngine, in_page_thread->uScheme.fThread);
			in_page_thread->uScheme.fThread = slim_nil;
		}
		break;
	case SLIM_PAGETHREAD_TIMER:
		in_page_thread->uTimer.fThreadState = SLIM_PAGETHREAD_STATE_DORMANT;
		if (in_page_thread->uTimer.fThread) {
			if (in_page_thread->uTimer.fNotifyTimerDoneProc)
				(*in_page_thread->uTimer.fNotifyTimerDoneProc)(in_page_thread->uTimer.fEngine, in_page_thread->uTimer.fThread, in_page_thread->uTimer.fUserData, in_page_thread_pix, SLIM_E_GENERIC);
			TPageDepotScriptEngine_StopThread(in_page_thread->uTimer.fEngine, in_page_thread->uTimer.fThread);
			in_page_thread->uTimer.fThread = slim_nil;
		}
		break;
	case SLIM_PAGETHREAD_ELEMENT:
		in_page_thread->uElement.fThreadState = SLIM_PAGETHREAD_STATE_DORMANT;
		if (in_page_thread->uElement.fThread) {
			TPageDepotScriptEngine_StopThread(in_page_thread->uElement.fEngine, in_page_thread->uElement.fThread);
			/* @todo support onerror of HTMLScriptElement */
			in_page_thread->uElement.fThread = slim_nil;
		}
		if (in_page_thread->uElement.fPageScript != slim_pix_nil) {
			TPageDepot_DeletePageScript(self, in_page_thread->uElement.fPageScript, SLIM_PAGESCRIPT_FLAG_EXECUTE_DONE);
			in_page_thread->uElement.fPageScript = slim_pix_nil;
		}
		break;
	case SLIM_PAGETHREAD_USERSCRIPT:
		in_page_thread->uExecute.fThreadState = SLIM_PAGETHREAD_STATE_DORMANT;
		if (in_page_thread->uExecute.fThread) {
			TPageDepotScriptEngine_StopThread(in_page_thread->uExecute.fEngine, in_page_thread->uExecute.fThread);
			in_page_thread->uExecute.fThread = slim_nil;
		}
		if (TPageDepot_NextItem(self, in_page_thread_pix) == slim_pix_nil) {
			/* last TPageThread */
			self->fDepotFlag2 |= SLIM_DEPOT_FLAG2_USERSCRIPT_DONE;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

void
TPageDepot_AbortPageThreadPix(TPageDepot *self, slim_pix in_page_thread_pix)
{
	TPageDepot_AbortThread(self, in_page_thread_pix, TPageDepot_LockItem(self, in_page_thread_pix));
	TPageDepot_UnlockItem(self, in_page_thread_pix);
}

void
TPageDepot_TidyThread(TPageDepot *self, slim_pix in_page_thread_pix, TPageThread *in_page_thread)
{
	TPageDepot_AbortThread(self, in_page_thread_pix, in_page_thread);
	switch(in_page_thread->uScheme.fType) {
	case SLIM_PAGETHREAD_EVENT:
		if (in_page_thread->uEvent.fEventObject) {
			TPageDepotScriptEngine_DeleteEventObj(in_page_thread->uEvent.fEngine, in_page_thread->uEvent.fEventObject);
			in_page_thread->uEvent.fEventObject = slim_nil;
		}
		break;
	}
}

/* javascript: */

TString
TPageDepot_MakeScriptSource_Scheme(TPageDepot *self, slim_char *in_s, slim_int in_len)
{
	TString str;
	slim_char *pct_buf, *chset_buf;
	slim_int len, charset;
	slim_split_ss ss;

	/* percent decode */
	len = slim_format_rfc3986_pct_decode(slim_nil, in_s, in_len);
	pct_buf = slim_memory_alloc(len);
	if (pct_buf == slim_nil)
		return slim_nil;
	len = slim_format_rfc3986_pct_decode(pct_buf, in_s, in_len);
	SLIM_SPLIT_SS_SET(ss, pct_buf, len);

	/* convert charset from UTF-8 to internal charset */
	charset = TBrowserPane_InternalCharSet(self->fPane);
	len = CharSet_Convert(slim_nil, &ss, charset, SLIM_CHARSET_UTF_8);
	chset_buf = slim_memory_alloc(len);
	if (chset_buf != slim_nil)
		len = CharSet_Convert(chset_buf, &ss, charset, SLIM_CHARSET_UTF_8);
	slim_memory_free(pct_buf);
	if (chset_buf == slim_nil)
		return slim_nil;
	str = String_NewSS(chset_buf, len);
	slim_memory_free(chset_buf);
	return str;
}

void
TPageScriptInfo_Initialize(TPageScriptInfo *self, slim_int in_line)
{
	self->fLineNumber = in_line;
	self->fContentType = SLIM_MIME_UNKNOWN;
	self->fURL = slim_nil;
	self->fCharset = SLIM_CHARSET_UNCERTAIN;
}

static slim_pix
TPageDepot_RegisterScriptScheme(TPageDepot *self, TInvokerInfo *in_invoker_info)
{
	slim_pix event_pix;
	TPageEventHolder *holder;
	TPageEvent *event;

	event_pix = TPageDepot_NewItem(self, sizeof(TPageEventHolder_Common));
	if (!event_pix)
		return slim_pix_nil;
	TPageDepot_ChainChildLast(self, self->fEventList, event_pix);

	holder = TPageDepot_LocateItem(self, event_pix);
	holder->uCommon.fHolderFlag |= SLIM_EVENTHOLDER_FLAG_PREPARED;
	event = &holder->uCommon.fPageEvent;
	event->u.Object.fEventType = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_SCRIPT_SCHEME];
	event->u.Object.fCurrentFlag = event->u.Object.fEventType->fFlag;
	if (in_invoker_info)
		event->u.Object.fCurrentFlag |= SLIM_PAGEEVENT_FLAG_HAS_INVOKER_INFO;
	TInvokerInfo_Duplicate(&event->u.Object.fInvokerInfo, in_invoker_info);
	TPageDepot_UnlocateItem(self, event_pix);
	return event_pix;
}

slim_int
TPageDepot_NewPageThread_Scheme(TPageDepot *self, TURLString in_url,
								 slim_int in_request_flag, TInvokerInfo *in_invoker_info)
{
	TPageThread_Scheme *page_thread;
	slim_pix event_pix, page_thread_pix;
	slim_int err;
	TURLString url;

	if (!(self->fFlag & SLIM_DEPOT_STARTED))
		return SLIM_E_GENERIC;

	err = TPageDepot_QueryStartScript(self);
	if (err != SLIM_E_OK && err != SLIM_E_WOULDBLOCK) {
		SLIM_ASSERT(err == SLIM_E_INVAL || err == SLIM_E_NOMEM);
		return err;
	}
	event_pix = TPageDepot_RegisterScriptScheme(self, in_invoker_info);
	if (!event_pix)
		return SLIM_E_NOMEM;
	page_thread_pix = TPageDepot_NewItem(self, sizeof(TPageThread_Scheme));
	if (!page_thread_pix) {
		TPageDepot_RemoveItem(self, event_pix);
		return SLIM_E_NOMEM;
	}
	TPageDepot_ChainChildLast(self, event_pix, page_thread_pix);
	url = URLString_NewUS(in_url);
	if (url == slim_nil) {
		TPageDepot_RemoveItem(self, page_thread_pix);
		TPageDepot_RemoveItem(self, event_pix);
		return SLIM_E_NOMEM;
	}
	page_thread = TPageDepot_LocateItem(self, page_thread_pix);
	page_thread->fType = SLIM_PAGETHREAD_SCHEME;
	page_thread->fThreadFlag = SLIM_FLAG_NONE;
	page_thread->fThreadState = SLIM_PAGETHREAD_STATE_QUERY_START_SCRIPT;
	page_thread->fExecuteURL = url;
	page_thread->fRequestFlag = in_request_flag;
	TPageDepot_UnlocateItem(self, page_thread_pix);
	return SLIM_E_OK;
}

slim_int
TPageDepot_PageThreadProgress(TPageDepot *self, slim_pix in_page_thread_pix, TPageThread *in_page_thread,
	TPageEvent *in_event, slim_int *out_sleep)
{
	TBrowser *browser;
	TNetDoc *netdoc;
	TPageDepotScriptEngine *engine;
	TString decoded_string;
	slim_char *str;
	slim_int err, len;
	slim_opaque thread;
	TPageScriptInfo script_info;

	SLIM_ASSERT(in_page_thread->uExecute.fType == SLIM_PAGETHREAD_SCHEME ||
		in_page_thread->uExecute.fType == SLIM_PAGETHREAD_TIMER ||
		in_page_thread->uExecute.fType == SLIM_PAGETHREAD_EVENT ||
		in_page_thread->uExecute.fType == SLIM_PAGETHREAD_ELEMENT ||
		in_page_thread->uExecute.fType == SLIM_PAGETHREAD_USERSCRIPT);

	switch(in_page_thread->uExecute.fThreadState) {
	case SLIM_PAGETHREAD_STATE_QUERY_START_SCRIPT:
#ifdef STB_PATCHES_ALT_MEMORY_ALLOCATED_TYPE
		gMemAlt_MemAllocatedType = eJSMemory;
#endif
		err = TPageDepot_QueryStartScript(self);
		if (err == SLIM_E_WOULDBLOCK) {
			*out_sleep = 0;
#ifdef STB_PATCHES_ALT_MEMORY_ALLOCATED_TYPE
			gMemAlt_MemAllocatedType = eMISCMemory;
#endif
			return SLIM_POLL_CONTINUE;
		} else if (err != SLIM_E_OK) {
			in_page_thread->uExecute.fThreadState = SLIM_PAGETHREAD_STATE_DORMANT;
#ifdef STB_PATCHES_ALT_MEMORY_ALLOCATED_TYPE
			gMemAlt_MemAllocatedType = eMISCMemory;
#endif
			break;
		}
		switch (in_page_thread->uExecute.fType) {
		case SLIM_PAGETHREAD_SCHEME:
			engine = TPageDepot_FindScriptEngine(self, SLIM_MIME_TEXT_JAVASCRIPT, slim_true);
			if (!engine) {
				in_page_thread->uScheme.fThreadState = SLIM_PAGETHREAD_STATE_DORMANT;
				goto exit;
			}
			in_page_thread->uScheme.fEngine = engine;
			str = TURLString_Lock(in_page_thread->uScheme.fExecuteURL);
			len = TURLString_Length(in_page_thread->uScheme.fExecuteURL);
			if (slim_ss_iprefix_ss(str, len, SLIM_T("javascript:"), 11)) {
				SLIM_SS_FORWARD(str, len, 11);
			} else {
				SLIM_ASSERT(slim_false);
			}
			decoded_string = TPageDepot_MakeScriptSource_Scheme(self, str, len);
			TURLString_Unlock(in_page_thread->uScheme.fExecuteURL);
			if (decoded_string == slim_nil) {
				in_page_thread->uScheme.fThreadState = SLIM_PAGETHREAD_STATE_DORMANT;
				goto exit;
			}
			str = TString_Lock(decoded_string);
			len = slim_strlen(str);
			TPageScriptInfo_Initialize(&script_info, 1);
			thread = TPageDepotScriptEngine_StartThread(engine, str, len, &script_info);
			TString_Unlock(decoded_string);
			TString_Delete(decoded_string);
			if (!thread) {
				in_page_thread->uScheme.fThreadState = SLIM_PAGETHREAD_STATE_DORMANT;
				goto exit;
			}
			in_page_thread->uScheme.fThread = thread;
#ifdef STB_PATCHES_ALT_MEMORY_ALLOCATED_TYPE
			gMemAlt_MemAllocatedType = eMISCMemory;
#endif
			break;
		case SLIM_PAGETHREAD_ELEMENT:
			netdoc = TPageDepot_NetDoc(self);
			err = TContentParser_ParseScript(&netdoc->fContentParserStore.uContentParser, in_page_thread->uElement.fPageScript, &engine, &thread);
			if (err == SLIM_E_IOSLEEP || err == SLIM_E_WOULDBLOCK) {
				*out_sleep = 0;
				return SLIM_POLL_CONTINUE;
			} else if (err != SLIM_E_OK) {
				in_page_thread->uScheme.fThreadState = SLIM_PAGETHREAD_STATE_DORMANT;
				goto exit;
			}
			in_page_thread->uScheme.fEngine = engine;
			in_page_thread->uScheme.fThread = thread;
			break;
		case SLIM_PAGETHREAD_USERSCRIPT:
			err = (*in_page_thread->uUserScript.fNewThreadProc)(self, in_page_thread_pix, &engine, &thread);
			if (err == SLIM_E_IOSLEEP || err == SLIM_E_WOULDBLOCK) {
				*out_sleep = 0;
				return SLIM_POLL_CONTINUE;
			} else if (err != SLIM_E_OK) {
				in_page_thread->uScheme.fThreadState = SLIM_PAGETHREAD_STATE_DORMANT;
				goto exit;
			}
			in_page_thread->uScheme.fEngine = engine;
			in_page_thread->uScheme.fThread = thread;
			break;
		}
		SLIM_ASSERT(in_page_thread->uExecute.fEngine != slim_nil);
		SLIM_ASSERT(in_page_thread->uExecute.fThread != slim_nil);
		in_page_thread->uExecute.fThreadState = SLIM_PAGETHREAD_STATE_EXECUTE_SCRIPT;
		/* through */
	case SLIM_PAGETHREAD_STATE_EXECUTE_SCRIPT:
		if (!in_page_thread->uExecute.fThread) {
			break;
		}
#ifdef STB_PATCHES_ALT_MEMORY_ALLOCATED_TYPE
		gMemAlt_MemAllocatedType = eJSMemory;
#endif
		browser = TBrowserPane_Browser(self->fPane);
		if (!(browser->fBrowserFlag & SLIM_BROWSER_IN_SCRIPTPROGRESS)) {
			browser->fBrowserFlag |= SLIM_BROWSER_IN_SCRIPTPROGRESS;
			SLIM_LOG_FUNCENTER(TPageDepotScriptEngine, ThreadProgress, in_page_thread->uExecute.fEngine, (""));
			*out_sleep = TPageDepotScriptEngine_ThreadProgress(in_page_thread->uExecute.fEngine, in_page_thread->uExecute.fThread);
			SLIM_LOG_FUNCEXIT(("ret=%d", *out_sleep));
			browser->fBrowserFlag &= ~SLIM_BROWSER_IN_SCRIPTPROGRESS;
		} else {
			*out_sleep = SLIM_INT_MAX;
		}

		if (TPageDepotScriptEngine_IsThreadRunning(in_page_thread->uExecute.fEngine, in_page_thread->uExecute.fThread))
		{
#ifdef STB_PATCHES_ALT_MEMORY_ALLOCATED_TYPE
			gMemAlt_MemAllocatedType = eMISCMemory;
#endif
			return SLIM_POLL_CONTINUE;
		}
		/* delete thread */
		switch(in_page_thread->uExecute.fType) {
		case SLIM_PAGETHREAD_EVENT:
			TPageDepotScriptEngine_StopEventThread(in_page_thread->uEvent.fEngine, in_page_thread->uEvent.fThread, in_event);
			break;
		case SLIM_PAGETHREAD_SCHEME:
			TPageDepotScriptEngine_StopThread(in_page_thread->uExecute.fEngine, in_page_thread->uExecute.fThread);
			break;
		case SLIM_PAGETHREAD_TIMER:
			if (in_page_thread->uTimer.fNotifyTimerDoneProc)
				(*in_page_thread->uTimer.fNotifyTimerDoneProc)(in_page_thread->uTimer.fEngine, in_page_thread->uTimer.fThread, in_page_thread->uTimer.fUserData, in_page_thread_pix, SLIM_E_OK);
			TPageDepotScriptEngine_StopThread(in_page_thread->uTimer.fEngine, in_page_thread->uTimer.fThread);
			break;
		case SLIM_PAGETHREAD_ELEMENT:
			TPageDepotScriptEngine_StopThread(in_page_thread->uElement.fEngine, in_page_thread->uElement.fThread);
			TPageDepot_NotifyScriptEvent(self, in_page_thread->uElement.fPageScript, SLIM_PAGEEVENT_TYPEID_LOAD);
			TPageDepot_DeletePageScript(self, in_page_thread->uElement.fPageScript, SLIM_PAGESCRIPT_FLAG_EXECUTE_DONE);
			in_page_thread->uElement.fPageScript = slim_pix_nil;
			break;
		case SLIM_PAGETHREAD_USERSCRIPT:
			TPageDepotScriptEngine_StopThread(in_page_thread->uExecute.fEngine, in_page_thread->uExecute.fThread);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		in_page_thread->uExecute.fThread = slim_nil;
		in_page_thread->uExecute.fThreadState = SLIM_PAGETHREAD_STATE_DORMANT;
#ifdef STB_PATCHES_ALT_MEMORY_ALLOCATED_TYPE
		gMemAlt_MemAllocatedType = eMISCMemory;
#endif
		return SLIM_POLL_DONE;
	default:
		break;
	}
exit:
	*out_sleep = SLIM_INT_MAX;
#ifdef STB_PATCHES_ALT_MEMORY_ALLOCATED_TYPE
	gMemAlt_MemAllocatedType = eMISCMemory;
#endif
	return SLIM_POLL_DONE;
}

slim_int
TPageDepot_NewPageThread_Timer(TPageDepot *self, TPageDepotScriptEngine *in_engine, slim_opaque in_thread, slim_opaque in_userdata,
	PageDepot_NotifyTimerDoneProc in_notify_timer_done_proc, TInvokerInfo *in_invoker_info, slim_pix *out_page_thread_pix)
{
	slim_pix event_pix, page_thread_pix;
	TPageThread_Timer *page_thread;

	if (!(self->fFlag & SLIM_DEPOT_STARTED))
		return SLIM_E_GENERIC;

	event_pix = TPageDepot_RegisterScriptScheme(self, in_invoker_info);
	if (!event_pix)
		return SLIM_E_NOMEM;
	page_thread_pix = TPageDepot_NewItem(self, sizeof(TPageThread_Timer));
	if (!page_thread_pix) {
		TPageDepot_RemoveItem(self, event_pix);
		return SLIM_E_NOMEM;
	}
	TPageDepot_ChainChildLast(self, event_pix, page_thread_pix);
	page_thread = TPageDepot_LocateItem(self, page_thread_pix);
	page_thread->fType = SLIM_PAGETHREAD_TIMER;
	page_thread->fThreadFlag = SLIM_FLAG_NONE;
	page_thread->fThreadState = SLIM_PAGETHREAD_STATE_QUERY_START_SCRIPT;
	page_thread->fThread = in_thread;
	page_thread->fEngine = in_engine;
	page_thread->fUserData = in_userdata;
	page_thread->fNotifyTimerDoneProc = in_notify_timer_done_proc;
	TPageDepot_UnlocateItem(self, page_thread_pix);
	*out_page_thread_pix = page_thread_pix;
	return SLIM_E_OK;
}

slim_int
TPageDepot_PageTimerThreadProgress(TPageDepot *self, slim_pix in_page_thread_pix, slim_int *out_sleep)
{
	slim_pix page_event_pix;
	TPageThread *page_thread;
	TPageEvent *page_event;
	slim_int poll, sleep;

	page_event_pix = TPageDepot_ParentItem(self, in_page_thread_pix);
	if (page_event_pix != TPageDepot_FirstChild(self, self->fEventList)) {
		*out_sleep = 0;
		return SLIM_E_IOSLEEP;
	}
	page_event = TPageDepot_LockItem(self, page_event_pix);
	page_thread = TPageDepot_LockItem(self, in_page_thread_pix);
	poll = TPageDepot_PageThreadProgress(self, in_page_thread_pix, page_thread, page_event, &sleep);
	if (*out_sleep > sleep)
		*out_sleep = sleep;
	TPageDepot_UnlockItem(self, in_page_thread_pix);
	TPageDepot_UnlockItem(self, page_event_pix);
	if (poll == SLIM_POLL_CONTINUE) {
		*out_sleep = 0;
		return SLIM_E_WOULDBLOCK;
	}
	page_thread = TPageDepot_LockItem(self, in_page_thread_pix);
	TPageDepot_TidyThread(self, in_page_thread_pix, page_thread);
	TPageDepot_UnlockItem(self, in_page_thread_pix);
	TPageDepot_RemoveItem(self, in_page_thread_pix);
	/* if there is NOT child, remove it , or else, leave it */
	if (TPageDepot_FirstChild(self, page_event_pix) == slim_pix_nil) {
		TPageDepot_RemoveItem(self, page_event_pix);
	}
	*out_sleep = SLIM_INT_MAX;
	return SLIM_E_OK;
}

slim_int
TPageDepot_NewPageThread_Element(TPageDepot *self, slim_int in_flag, slim_pix in_page_script_pix, slim_pix in_before_this, slim_pix *out_page_thread_pix)
{
	slim_pix event_pix, page_thread_pix;
	TPageThread_Element *page_thread;
	TPageScript *page_script;
	slim_int page_script_flag;
	
	if (!(self->fFlag & SLIM_DEPOT_STARTED))
		return SLIM_E_GENERIC;
	if (in_page_script_pix == slim_pix_nil)
		return SLIM_E_INVAL;
	page_script = TPageDepot_LocateItem(self, in_page_script_pix);
	page_script->fScriptFlag |= SLIM_PAGESCRIPT_FLAG_EXECUTE_STARTED;
	page_script_flag = page_script->fScriptFlag;
	TPageDepot_UnlocateItem(self, in_page_script_pix);
	if ((page_script_flag & (SLIM_PAGESCRIPT_FLAG_EMBEDDED|SLIM_PAGESCRIPT_FLAG_EXTERNAL)) == SLIM_FLAG_NONE)
		return SLIM_E_INVAL;
	if (page_script_flag & SLIM_PAGESCRIPT_FLAG_ELEMENT_DELETED)
		return SLIM_E_INVAL;
	if (in_before_this == slim_pix_nil) {
		event_pix = TPageDepot_RegisterScriptScheme(self, slim_nil);
		if (!event_pix)
			return SLIM_E_NOMEM;
	} else {
		event_pix = TPageDepot_ParentItem(self, in_before_this);
	}
	page_thread_pix = TPageDepot_NewItem(self, sizeof(TPageThread_Element));
	if (!page_thread_pix) {
		if (in_before_this == slim_pix_nil) {
			TPageDepot_RemoveItem(self, event_pix);
		}
		return SLIM_E_NOMEM;
	}
	TPageDepot_ChainChildBefore(self, event_pix, in_before_this, page_thread_pix);
	page_thread = TPageDepot_LocateItem(self, page_thread_pix);
	page_thread->fType = SLIM_PAGETHREAD_ELEMENT;
	page_thread->fThreadFlag = in_flag;
	page_thread->fThreadState = SLIM_PAGETHREAD_STATE_QUERY_START_SCRIPT;
	page_thread->fThread = slim_nil;
	page_thread->fEngine = slim_nil;
	page_thread->fPageScript = in_page_script_pix;
	TPageDepot_UnlocateItem(self, page_thread_pix);
	TPageDepot_AddRefPageScript(self, in_page_script_pix);
	if (out_page_thread_pix) {
		*out_page_thread_pix = page_thread_pix;
	}
	return SLIM_E_OK;
}

slim_int
TPageDepot_PageElementThreadProgress(TPageDepot *self, slim_pix in_page_thread_pix, slim_int *out_sleep)
{
	TPageThread *page_thread;
	slim_int poll, sleep;
	slim_pix page_event_pix;

	*out_sleep = SLIM_INT_MAX;

	page_event_pix = TPageDepot_ParentItem(self, in_page_thread_pix);
	if (TPageDepot_PrevItem(self, page_event_pix) != slim_pix_nil) {
		*out_sleep = 0;
		return SLIM_E_IOSLEEP;
	}
	if (TPageDepot_PrevItem(self, in_page_thread_pix) != slim_pix_nil) {
		*out_sleep = 0;
		return SLIM_E_IOSLEEP;
	}
	page_thread = TPageDepot_LockItem(self, in_page_thread_pix);
	SLIM_ASSERT(page_thread->uExecute.fType == SLIM_PAGETHREAD_ELEMENT);
	poll = TPageDepot_PageThreadProgress(self, in_page_thread_pix, page_thread, slim_nil, &sleep);
	TPageDepot_UnlockItem(self, in_page_thread_pix);
	if (*out_sleep > sleep)
		*out_sleep = sleep;
	if (poll == SLIM_POLL_CONTINUE) {
		*out_sleep = 0;
		return SLIM_E_WOULDBLOCK;
	}
	
	return SLIM_E_OK;
}

slim_bool
TPageDepot_PageElementThreadCheckDone(TPageDepot *self, slim_pix in_page_thread_pix)
{
	TPageThread *page_thread;
	slim_bool done;

	page_thread = TPageDepot_LocateItem(self, in_page_thread_pix);
	SLIM_ASSERT(page_thread->uExecute.fType == SLIM_PAGETHREAD_ELEMENT);
	done = (page_thread->uExecute.fThreadState == SLIM_PAGETHREAD_STATE_DORMANT);
	TPageDepot_UnlocateItem(self, in_page_thread_pix);
	return done;
}

void
TPageDepot_DeletePageElementThread(TPageDepot *self, slim_pix in_page_thread_pix)
{
	TPageThread *page_thread;
	slim_pix page_event_pix;

	page_event_pix = TPageDepot_ParentItem(self, in_page_thread_pix);
	page_thread = TPageDepot_LockItem(self, in_page_thread_pix);
	SLIM_ASSERT(page_thread->uExecute.fType == SLIM_PAGETHREAD_ELEMENT);
	TPageDepot_AbortThread(self, in_page_thread_pix, page_thread);
	TPageDepot_UnlockItem(self, in_page_thread_pix);
	TPageDepot_RemoveItem(self, in_page_thread_pix);
	if (TPageDepot_FirstChild(self, page_event_pix) == slim_pix_nil) {
		TPageDepot_RemoveItem(self, page_event_pix);
	}
}

slim_int
#ifdef SLIM_CONFIG_LOOM_DEBUG
TPageDepot_ParseScript(TPageDepot *self,slim_pix in_script_pix, slim_char *in_script, slim_int in_script_len, slim_int in_line,
					   slim_int in_charset, slim_int in_type, slim_char *in_laguage, slim_int in_language_len, TURLString in_url, TPageDepotScriptEngine **out_engine, slim_opaque *out_thread)
#else
TPageDepot_ParseScript(TPageDepot *self, slim_char *in_script, slim_int in_script_len, slim_int in_line,
	slim_int in_charset, slim_int in_type, slim_char *in_laguage, slim_int in_language_len, TURLString in_url, TPageDepotScriptEngine **out_engine, slim_opaque *out_thread)
#endif
	
{
	TPageDepotScriptEngine *engine;
	TPageScriptInfo info;
	slim_opaque thread;

	engine = TPageDepot_FindScriptEngine(self, in_type, slim_true);
	if (engine == slim_nil)
		return SLIM_E_INVAL;	/* script is disable or no memory */
	info.fLineNumber = in_line;
	info.fContentType = in_type;

#ifdef SLIM_CONFIG_LOOM_DEBUG
	info.fScriptPix = in_script_pix;
#endif

	if (in_script != slim_nil);
	info.fURL = in_url;
	info.fCharset = in_charset;
	thread = TPageDepotScriptEngine_StartThread(engine, in_script, in_script_len, &info);
	/* Ugh!: why does not the function return result? */
	if (!thread) {
		return SLIM_E_INVAL;	/* syntax error or no memory */
	}
	*out_engine = engine;
	*out_thread = thread;
	return SLIM_E_OK;
}

slim_int
TPageDepot_ParseUserScript(TPageDepot *self, slim_char *in_script, slim_int in_script_len, slim_int in_line,
	slim_int in_charset, slim_int in_type, slim_char *in_laguage, slim_int in_language_len, TURLString in_url, TPageDepotScriptEngine **out_engine, slim_opaque *out_thread)
{
	TPageDepotScriptEngine *engine;
	TPageScriptInfo info;
	slim_opaque thread;
	slim_int err;

	engine = TPageDepot_FindScriptEngine(self, in_type, slim_true);
	if (engine == slim_nil)
		return SLIM_E_INVAL;	/* script is disable or no memory */
	TPageScriptInfo_Initialize(&info, in_line);
	info.fContentType = in_type;
	info.fURL = in_url;
	info.fCharset = in_charset;
	err = TPageDepotScriptEngine_ParseUserScript(engine, in_script, in_script_len, &info, &thread);
	/* Ugh!: why does not the function return result? */
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err == SLIM_E_INVAL || err == SLIM_E_NOMEM || err == SLIM_E_NOTSUPPORTED);
		return err;
	}
	*out_engine = engine;
	*out_thread = thread;
	return SLIM_E_OK;
}

slim_pix
TPageDepot_NewPageScript(TPageDepot *self, slim_pix in_outline_pix)
{
	slim_pix pix;
	TPageScript *page_script;

	pix = TPageDepot_NewItem(self, sizeof(TPageScript));
	if (pix == slim_pix_nil) {
		return slim_pix_nil;
	}
	page_script = TPageDepot_LocateItem(self, pix);
	page_script->fScriptFlag = SLIM_FLAG_NONE;
	page_script->fOutlinePix = in_outline_pix;
	page_script->fInclusionPix = slim_pix_nil;
	page_script->fLineNumber = 1;
	page_script->fUseCount = 1;
	page_script->fCharset = SLIM_CHARSET_UNCERTAIN;
	TPageDepot_UnlocateItem(self, pix);
	TPageDepot_ChainChildLast(self, self->fScriptList, pix);
	return pix;
}

void
TPageDepot_SetPageScriptLineNumber(TPageDepot *self, slim_pix in_page_script_pix, slim_int in_line_number)
{
	TPageScript *page_script;

	page_script = TPageDepot_LocateItem(self, in_page_script_pix);
	page_script->fLineNumber = in_line_number;
	TPageDepot_UnlocateItem(self, in_page_script_pix);
}

void
TPageDepot_SetPageScriptCharset(TPageDepot *self, slim_pix in_page_script_pix, slim_int in_charset)
{
	TPageScript *page_script;

	page_script = TPageDepot_LocateItem(self, in_page_script_pix);
	page_script->fCharset = in_charset;
	TPageDepot_UnlocateItem(self, in_page_script_pix);
}

void
TPageDepot_SetPageScriptContent(TPageDepot *self, slim_pix in_page_script_pix, slim_int in_page_script_flag, slim_pix in_inclusion_pix)
{
	TPageScript *page_script;

	page_script = TPageDepot_LockItem(self, in_page_script_pix);
	page_script->fScriptFlag &= ~(SLIM_PAGESCRIPT_FLAG_EMBEDDED|SLIM_PAGESCRIPT_FLAG_EXTERNAL|
		SLIM_PAGESCRIPT_FLAG_EXECUTE_STARTED|SLIM_PAGESCRIPT_FLAG_EXECUTE_DONE);
	page_script->fScriptFlag |= in_page_script_flag & (SLIM_PAGESCRIPT_FLAG_EMBEDDED|SLIM_PAGESCRIPT_FLAG_EXTERNAL);
	if (page_script->fInclusionPix != slim_pix_nil) {
		TPageDepot_ScriptInclusionUnref(self, page_script->fInclusionPix);
	}
	page_script->fInclusionPix = in_inclusion_pix;
	if (in_inclusion_pix != slim_pix_nil) {
		TPageDepot_ScriptInclusionRef(self, in_inclusion_pix);
	}
	TPageDepot_UnlockItem(self, in_page_script_pix);
}

void
TPageDepot_StartDeferedScript(TPageDepot *self)
{
	TPageScript *page_script;
	slim_pix pix, next_pix;
	slim_bool start;

	pix = TPageDepot_FirstChild(self, self->fScriptList);
	while (pix != slim_pix_nil) {
		next_pix = TPageDepot_NextItem(self, pix);
		page_script = TPageDepot_LocateItem(self, pix);
		if ((page_script->fScriptFlag & (SLIM_PAGESCRIPT_FLAG_DEFER|SLIM_PAGESCRIPT_FLAG_DEFER_STARTED)) == SLIM_PAGESCRIPT_FLAG_DEFER) {
			page_script->fScriptFlag |= SLIM_PAGESCRIPT_FLAG_DEFER_STARTED;
			start = slim_true;
		} else {
			start = slim_false;
		}
		TPageDepot_UnlocateItem(self, pix);
		if (start) {
			if (TPageDepot_NewPageThread_Element(self, SLIM_FLAG_NONE, pix, slim_pix_nil, slim_nil) == SLIM_E_NOMEM) {
				return;
			}
		}
		pix = next_pix;
	}
}

static void
TPageDepot_AbortPageScript(TPageDepot *self, slim_pix in_page_script_pix)
{
	TPageScript *page_script;

	page_script = TPageDepot_LocateItem(self, in_page_script_pix);
	if (page_script->fScriptFlag & SLIM_PAGESCRIPT_FLAG_DEFER) {
		page_script->fScriptFlag |= SLIM_PAGESCRIPT_FLAG_DEFER_STARTED;
	}
	TPageDepot_UnlocateItem(self, in_page_script_pix);
}

static void
TPageDepot_TidyScript(TPageDepot *self, slim_pix in_script_pix, TPageScript *in_script)
{
}

void
TPageDepot_TidyScriptList(TPageDepot *self)
{
	slim_pix script_pix;
	TPageScript *script;

	#ifdef SLIM_CONFIG_LOOM_DEBUG
		if(self->fClass->fTidyScriptsList)
			self->fClass->fTidyScriptsList(self->fClass->fTidyScriptsListArg,self);
	#endif

	script_pix = TPageDepot_FirstChild(self, self->fScriptList);
	while(script_pix) {
		script = TPageDepot_LockItem(self, script_pix);
		TPageDepot_TidyScript(self, script_pix, script);
		TPageDepot_UnlockItem(self, script_pix);
		script_pix = TPageDepot_NextItem(self, script_pix);
	}
}

void
TPageDepot_AddRefPageScript(TPageDepot *self, slim_pix in_page_script_pix)
{
	TPageScript *page_script;

	page_script = TPageDepot_LocateItem(self, in_page_script_pix);
	page_script->fUseCount++;
	TPageDepot_UnlocateItem(self, in_page_script_pix);
}

void
TPageDepot_DeletePageScript(TPageDepot *self, slim_pix in_page_script_pix, slim_int in_flag)
{
	TPageScript *page_script;
	slim_bool remove;
	slim_pix incl_pix;

	page_script = TPageDepot_LocateItem(self, in_page_script_pix);
	page_script->fScriptFlag |= (in_flag & (SLIM_PAGESCRIPT_FLAG_ELEMENT_DELETED|SLIM_PAGESCRIPT_FLAG_EXECUTE_DONE));
	page_script->fUseCount--;
	SLIM_ASSERT(page_script->fUseCount >= 0);
	remove = (page_script->fUseCount <= 0);
	incl_pix = page_script->fInclusionPix;
	TPageDepot_UnlocateItem(self, in_page_script_pix);
	if (remove) {
		if (incl_pix != slim_pix_nil) {
			TPageDepot_ScriptInclusionUnref(self, incl_pix);
		}
		TPageDepot_RemoveItem(self, in_page_script_pix);
	}
}

slim_bool
TPageDepot_IsEventThreadRunning(TPageDepot *self, slim_opaque in_thread,
								slim_int *out_event_type, slim_pix *out_page_thread_pix)
{
	TPageEvent *event;
	TPageThread *page_thread;
	slim_pix pix, page_thread_pix;
	slim_int event_type;
	slim_bool match;

	pix = TPageDepot_FirstChild(self, self->fEventList);
	while (pix != slim_pix_nil) {
		page_thread_pix = TPageDepot_FirstChild(self, pix);
		while (page_thread_pix != slim_pix_nil) {
			page_thread = TPageDepot_LocateItem(self, page_thread_pix);
			switch (page_thread->uEvent.fType) {
			case SLIM_PAGETHREAD_EVENT:
				match = (page_thread->uEvent.fThread == in_thread);
				break;
			case SLIM_PAGETHREAD_SCHEME:
				match = (page_thread->uScheme.fThread == in_thread);
				break;
			case SLIM_PAGETHREAD_TIMER:
				match = (page_thread->uTimer.fThread == in_thread);
				break;
			case SLIM_PAGETHREAD_ELEMENT:
				match = (page_thread->uElement.fThread == in_thread);
				break;
			case SLIM_PAGETHREAD_USERSCRIPT:
				match = (page_thread->uUserScript.fThread == in_thread);
				break;
			default:
				SLIM_ASSERT(slim_false);
				match = slim_false;
				break;
			}
			TPageDepot_UnlocateItem(self, page_thread_pix);
			if (match) {
				if (out_page_thread_pix)
					*out_page_thread_pix = page_thread_pix;
				if (out_event_type) {
					event = TPageDepot_LocateItem(self, pix);
					event_type = event->u.Object.fEventType->fID;
					TPageDepot_UnlocateItem(self, pix);
					*out_event_type = event_type;
				}
				return slim_true;
			}
			page_thread_pix = TPageDepot_NextItem(self, page_thread_pix);
		}
		pix = TPageDepot_NextItem(self, pix);
	}
	return slim_false;
}

slim_bool
TPageDepot_DetectRecursiveScript(TPageDepot *self, slim_opaque in_thread)
{
	TPageEvent *event;
	slim_pix element_pix, pix, page_thread_pix;
	slim_int event_type;

	if (!TPageDepot_IsEventThreadRunning(self, in_thread, &event_type, &page_thread_pix))
		return slim_false;
	/* element_pix is a element of event listener of thread's origin */
	pix = TPageDepot_ParentItem(self, page_thread_pix);
	SLIM_ASSERT(pix != slim_pix_nil);
	event = TPageDepot_LocateItem(self, pix);
	element_pix = event->u.Object.fTarget;
	TPageDepot_UnlocateItem(self, pix);

	/* check suspended events, i.e. which has TPageThread */
	pix = TPageDepot_NextItem(self, pix);
	while (pix != slim_pix_nil) {
		if (TPageDepot_FirstChild(self, pix) != slim_pix_nil) {
			/* there is a thread running on this event */
			event = TPageDepot_LocateItem(self, pix);
			if (element_pix == event->u.Object.fTarget &&
				event_type == event->u.Object.fEventType->fID) {
				TPageDepot_UnlocateItem(self, pix);
				return slim_true;
			}
			TPageDepot_UnlocateItem(self, pix);
		}
		pix = TPageDepot_NextItem(self, pix);
	}
	return slim_false;
}

void
TPageDepot_AbortScriptList(TPageDepot *self)
{
	slim_pix event_pix, page_thread_pix, script_pix;

	if (!(self->fFlag & SLIM_DEPOT_STARTED))
		return;

	event_pix = TPageDepot_FirstChild(self, self->fEventList);
	if (event_pix) {
		page_thread_pix = TPageDepot_FirstChild(self, event_pix);
		while (page_thread_pix != slim_pix_nil) {
			TPageDepot_AbortThread(self, page_thread_pix, TPageDepot_LockItem(self, page_thread_pix));
			TPageDepot_UnlockItem(self, page_thread_pix);
			page_thread_pix = TPageDepot_NextItem(self, page_thread_pix);
		}
	}
	script_pix = TPageDepot_FirstChild(self, self->fScriptList);
	while(script_pix) {
		TPageDepot_AbortPageScript(self, script_pix);
		script_pix = TPageDepot_NextItem(self, script_pix);
	}
}

slim_int
TPageDepot_QueryStartScript(TPageDepot *self)
{
	TBrowserPane *pane = self->fPane;

	if (!TBrowserPane_BrowserPref(pane)->fRunJavaScript ||
		(TBrowserPane_ScriptDisables(pane) & SLIM_DEPOT_DISABLE_SCRIPT_EXECUTE))
		return SLIM_E_INVAL;
	if (!TBrowserPane_QueryStartScript(pane))
		return SLIM_E_OK;

	if (TPageDepot_CheckInhibitScript(self))
		return SLIM_E_INVAL;
	else if (TPageDepot_CheckPermitScript(self))
		return SLIM_E_OK;
	if (!TPageDepot_CheckQueryStartScript(self)) {
		TPageDepot_SetQueryStartScript(self);
		if (!TBrowser_PostStartScript(TBrowserPane_Browser(pane), pane)) {
			TPageDepot_SetInhibitScript(self);
			return SLIM_E_NOMEM;
		}
	}
	return SLIM_E_WOULDBLOCK;
}

slim_int
TPageDepot_CheckStartScript(TPageDepot *self)
{
	TBrowserPane *pane = self->fPane;

	if (!TBrowserPane_BrowserPref(pane)->fRunJavaScript ||
		(TBrowserPane_ScriptDisables(pane) & SLIM_DEPOT_DISABLE_SCRIPT_EXECUTE))
		return SLIM_E_INVAL;
	if (!TBrowserPane_QueryStartScript(pane))
		return SLIM_E_OK;

	if (TPageDepot_CheckInhibitScript(self))
		return SLIM_E_INVAL;
	else if (TPageDepot_CheckPermitScript(self))
		return SLIM_E_OK;
	SLIM_ASSERT(slim_false);
	return SLIM_E_INVAL;
}

slim_int
TPageDepot_NotifyStartDocument(TPageDepot *self)
{
	PageDepot_NotifyStartDocumentProc proc;
	slim_int err;

	if (self->fDepotFlag2 & SLIM_DEPOT_FLAG2_NOTIFY_START_DOCUMENT)
		return SLIM_E_OK;
	self->fDepotFlag2 |= SLIM_DEPOT_FLAG2_NOTIFY_START_DOCUMENT;
	proc = self->fClass->fNotifyStartDocumentProc;
	if (proc != slim_nil) {
		err = (*proc)(self);
	} else {
		err = SLIM_E_GENERIC;
	}
	if (err != SLIM_E_OK)
		self->fDepotFlag2 |= SLIM_DEPOT_FLAG2_USERSCRIPT_DONE;
	return err;
}

slim_int
TPageDepot_NewPageThread_UserScript(TPageDepot *self, slim_opaque in_userdata, TPageThread_UserScript_NewThreadProc in_new_thread_proc, TInvokerInfo *in_invoker_info,
	slim_pix in_after_this, slim_pix *out_page_thread_pix)
{
	slim_pix event_pix, page_thread_pix;
	TPageThread_UserScript *page_thread;

	if (!(self->fFlag & SLIM_DEPOT_STARTED))
		return SLIM_E_GENERIC;

	if (in_after_this == slim_pix_nil) {
		event_pix = TPageDepot_RegisterScriptScheme(self, in_invoker_info);
		if (!event_pix)
			return SLIM_E_NOMEM;
	} else {
		event_pix = TPageDepot_ParentItem(self, in_after_this);
	}
	page_thread_pix = TPageDepot_NewItem(self, sizeof(TPageThread_UserScript));
	if (page_thread_pix == slim_pix_nil) {
		if (in_after_this == slim_pix_nil) {
			TPageDepot_RemoveItem(self, event_pix);
		}
		return SLIM_E_NOMEM;
	}
	TPageDepot_ChainChildAfter(self, event_pix, in_after_this, page_thread_pix);
	page_thread = TPageDepot_LocateItem(self, page_thread_pix);
	page_thread->fType = SLIM_PAGETHREAD_USERSCRIPT;
	page_thread->fThreadFlag = SLIM_FLAG_NONE;
	page_thread->fThreadState = SLIM_PAGETHREAD_STATE_QUERY_START_SCRIPT;
	page_thread->fUserData = in_userdata;
	page_thread->fNewThreadProc = in_new_thread_proc;
	TPageDepot_UnlocateItem(self, page_thread_pix);
	if (out_page_thread_pix) {
		*out_page_thread_pix = page_thread_pix;
	}
	return SLIM_E_OK;
}

void
TPageDepot_ScriptInclusionRef(TPageDepot *self, slim_pix in_scipt_incl_pix)
{
	TPageInclusion_Script *script_incl;
	
	SLIM_ASSERT(slim_pix_nil != in_scipt_incl_pix);
	script_incl = TPageDepot_LocateItem(self, in_scipt_incl_pix);
	SLIM_ASSERT(script_incl->fBase.fInclusionType == SLIM_PAGEINCL_TYPE_SCRIPT);
	script_incl->fRefCount++;
	TPageDepot_UnlocateItem(self, in_scipt_incl_pix);
}

void
TPageDepot_ScriptInclusionUnref(TPageDepot *self, slim_pix in_scipt_incl_pix)
{
	TPageInclusion_Script *script_incl;
	slim_bool remove;
	
	SLIM_ASSERT(slim_pix_nil != in_scipt_incl_pix);
	script_incl = TPageDepot_LocateItem(self, in_scipt_incl_pix);
	SLIM_ASSERT(script_incl->fBase.fInclusionType == SLIM_PAGEINCL_TYPE_SCRIPT);
	script_incl->fRefCount--;
	SLIM_ASSERT(script_incl->fRefCount >= 0);
	remove = (script_incl->fRefCount <= 0);
	TPageDepot_UnlocateItem(self, in_scipt_incl_pix);
	if (remove) {
		TPageDepot_TidyInclusionPix(self, in_scipt_incl_pix);
		TPageDepot_RemoveItem(self, in_scipt_incl_pix);
	}
}

#ifdef SLIM_CONFIG_LOOM_DEBUG

SLIM_API void TPageDepot_SetAddScriptFileProc
(TPageDepotClass* self, TPageDepot_AddScriptProc in_proc, slim_handle in_arg)
{
	self->fAddFile = in_proc;
	self->fAddFileArg = in_arg;
}

SLIM_API void TPageDepot_SetOnTidyScriptsListProc
(TPageDepotClass* self,TPageDepot_OnTidyScriptsProc in_proc, slim_handle in_arg)
{
	self->fTidyScriptsList = in_proc;
	self->fTidyScriptsListArg = in_arg;
	
}
SLIM_API void TPageDepot_SetAppendScriptSourceProc
(TPageDepotClass* self,TPageDepot_AppendScriptSourceProc in_proc, slim_handle in_arg)
{
	self->fAppendSourceFile = in_proc;
	self->fAppendSourceFileArg = in_arg;
}
#endif
