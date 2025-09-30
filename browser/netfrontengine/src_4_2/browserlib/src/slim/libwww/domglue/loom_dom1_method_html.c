/*
	loom_dom1_method_html.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/loom_dom.h>
#include <slim/private/www/loom_dom.h>
#include <slim/private/www/dombind.h>

#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM

void OIPFDownloadManagerPrototype_remove(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);

void
DOM1_Method_add(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMObj elem_obj, before_obj, options;
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	TNetDoc *elem_netdoc, *this_netdoc, *before_netdoc;
	slim_pix elem_tree_pix, this_tree_pix, before_tree_pix;
	slim_int iftype, err, nth;
	TInvokerInfo invoker;

    /*
      HTMLSelectElement         retval = void, args = {in HTMLElement element, in HTMLElement before}, exceptions = {}
    */

    SLIM_ENTER(DOM1_Method_add);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method add()"));

	engine_class = TScriptEngine_Class(in_engine);
	err = TDOMArgs_GetDOMObj(in_argv, 0, &elem_obj);
	if (err != SLIM_E_OK || !elem_obj) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	iftype = TDOMObj_GetInterface(engine_class, elem_obj);
	if ((iftype != SLIM_DOM1_IF_HTMLOptionElement) && (iftype != SLIM_DOM1_IF_HTMLOptGroupElement)) {
		/* no effect */
		TScriptEngine_SetReturn_void(in_engine);
		return;	
	}
	err = TDOMArgs_GetDOMObj(in_argv, 1, &before_obj);
	if (err != SLIM_E_OK) {
		if (TDOMArgs_Length(in_argv) <= 1) {
			before_obj = slim_nil;
		} else {
			/* assume that index is specified like IE. */
			if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &nth)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
				/* no effect */
				return;
			}

			if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
				TScriptEngine_SetReturn_void(in_engine);
				return;
			}
			bind_class = TScriptEngineClass_GetBindClass(engine_class);
	
			options = DOMBind_CreateSimpleList(bind_class, in_engine, in_obj, &SLIM_TOKEN_DOM1A_options->fBase, SLIM_TKNAM_HTEL_option, 
				SLIM_DOM_READWRITE, slim_true, SLIM_DOM1_IF_HTMLOptionsCollection, slim_nil);
			if (TDOMObj_IsNil(options)) {
				return;
			}
			err = DOMUtil_SearchNodeList(in_engine, options, SLIM_DOM_SEARCH_MODE_NTH, &nth, slim_nil, &before_obj);
			if (err != SLIM_E_OK) {
				/* no effect */
				return;
			}
		}
	}

	if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &this_netdoc, &this_tree_pix)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	TDOMObj_GetNetDocPix(engine_class, elem_obj, &elem_netdoc, &elem_tree_pix);
	if (before_obj) {
		TDOMObj_GetNetDocPix(engine_class, before_obj, &before_netdoc, &before_tree_pix);
	} else {
		before_netdoc = this_netdoc;
		before_tree_pix = slim_pix_nil;
	}

	if (elem_netdoc != this_netdoc || before_netdoc != this_netdoc) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_WRONG_DOCUMENT_ERR);
		return;
	}

	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
	err = TNetDoc_InsertBeforeNode(this_netdoc, this_tree_pix, before_tree_pix, elem_tree_pix, elem_tree_pix, &invoker);
	if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NOT_FOUND_ERR);
	} else if (err == SLIM_E_WOULDBLOCK) {
		SLIM_DP(("wouldblock (%x).add(%x, %x)", this_tree_pix, elem_tree_pix, before_tree_pix));
		TScriptEngine_WouldBlock(in_engine);
	} else if (err != SLIM_E_OK) {
		TScriptEngine_SetMemoryError(in_engine);
	} else {
		TScriptEngine_SetReturn_void(in_engine);
	}
}


void
DOM1_Method_focus(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	TBrowserPane *pane;
	slim_pix outline_pix, input_pix, event_target_pix, element_pix;
	TPageEditor *editor;
	TPageInput_Common *input;
	TNetDoc *netdoc;
	TPageOutline *outline;
	TPageDepot *depot;
	slim_bool change, enter_control_edit;
	THTMLBox *box;
	TDOMBind *bind;
	THTMLElementInfo *elem_info;
	slim_int err, event_type, iftype;
	TEditorItem_Element *element;
	
    SLIM_ENTER(DOM1_Method_focus);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method focus()"));
    /*
      HTMLElement         retval = void, args = {}, exceptions = {}
    */

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &outline_pix)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	iftype = TDOMObj_GetInterface(engine_class, in_obj);
	switch (iftype) {
	case SLIM_DOM1_IF_HTMLSelectElement:
	case SLIM_DOM1_IF_HTMLInputElement:
	case SLIM_DOM1_IF_HTMLTextAreaElement:
	case SLIM_DOM1_IF_HTMLButtonElement:
	case SLIM_DOM1_IF_HTMLAnchorElement:
	case SLIM_DOM1_IF_HTMLAreaElement:
#ifdef SLIM_CONFIG_USE_HBBTV
	case SLIM_DOM1_IF_AVControl:
	case SLIM_DOM1_IF_VideoBroadcast:
#endif
		bind = TScriptEngine_GetBind(in_engine);
		outline = TNetDoc_PageOutline(netdoc);
		pane = TNetDoc_BrowserPane(netdoc);
		depot = TNetDoc_PageDepot(netdoc);

		err = TDOMObj_GetElementPix2(in_engine, in_obj, &editor, &element_pix);
		if (err != SLIM_E_OK)
			return;

		if ( slim_pix_nil == element_pix ) {
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
		else if ( SLIM_EDITOR_BIND_NONE == TPageEditor_ElementBindType(editor, element_pix) ){
			/* unchained */
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
#ifdef STB_PATCHES_182
		if ( slim_false != TPageEditor_IsDisplayNone(editor, element_pix) ) {
			/* display none */
			element = TPageEditor_LocateItem(editor, element_pix);
			element->fElementFlag |= SLIM_EDITOR_ELEM_FLAG_FOCUS_REQUESTED;
			TPageEditor_UnlocateItem(editor, element_pix);
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
#endif /* STB_PATCHES_182 */

		if ((editor->fClass->fFlag & SLIM_EDITOR_FLAG_RESTRICT_FOCUSBLUR) &&
			TPageDepot_IsEventThreadRunning(TBrowserPane_PageDepot(bind->fSelfPane), (slim_opaque)in_engine,
				&event_type, slim_nil) &&
			((event_type == SLIM_PAGEEVENT_TYPEID_FOCUS) || (event_type == SLIM_PAGEEVENT_TYPEID_BLUR))) {
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
		element = TPageEditor_LocateItem(editor, element_pix);
		event_target_pix = element->fEventTarget;
		TPageEditor_UnlocateItem(editor, element_pix);

		enter_control_edit = slim_false;
		box = TPageOutline_LocateItem(outline, outline_pix);
		SLIM_ASSERT(TOutlineItem_IsHTMLElement((TOutlineItem *)box));

		elem_info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)box);
		if (bind->fClass->fFlag & SLIM_DOMBIND_NOENTERCONTROL_WHEN_FOCUS) {
			/* do not enter control edit when focus() */
			enter_control_edit = slim_false;
		} else if (elem_info == SLIM_TOKEN_HTEL_input) {
			input_pix = box->uInputElement.fPageInput;
			input = TPageDepot_LocateItem(depot, input_pix);
			if ((input->fControlType == SLIM_PAGEINPUT_TEXT) ||(input->fControlType == SLIM_PAGEINPUT_PASSWORD) ||
				(input->fControlType == SLIM_PAGEINPUT_NUMBER) ||(input->fControlType == SLIM_PAGEINPUT_DATETIME) ||
				(input->fControlType == SLIM_PAGEINPUT_DATE) || (input->fControlType == SLIM_PAGEINPUT_MONTH) ||
				(input->fControlType == SLIM_PAGEINPUT_WEEK) ||(input->fControlType == SLIM_PAGEINPUT_TIME) ||
				(input->fControlType == SLIM_PAGEINPUT_DATETIME_LOCAL))
				enter_control_edit = slim_true; /* edit */
			TPageDepot_UnlocateItem(depot, input_pix);
		} else if (elem_info == SLIM_TOKEN_HTEL_textarea) {
			enter_control_edit = slim_true; /* edit */
		}
		TPageOutline_UnlocateItem(outline, outline_pix);

		if (enter_control_edit) {
			change = TBrowserWindow_SetFocusX(pane->fBrowserWindow, pane, event_target_pix, 0, 0,
				SLIM_WINDOW_SETFOCUS_FLAG_SCROLLIN|SLIM_WINDOW_SETFOCUS_FLAG_VIEWSCROLL|SLIM_WINDOW_SETFOCUS_FLAG_ENTEREDIT);
			if (!change) {
				TPageEditor_EnterControlEdit(editor, element_pix, slim_false);
			}
		} else {
			TBrowserWindow_SetFocusX(pane->fBrowserWindow, pane, event_target_pix, 0, 0,
				SLIM_WINDOW_SETFOCUS_FLAG_SCROLLIN|SLIM_WINDOW_SETFOCUS_FLAG_VIEWSCROLL);
		}
		break;
	default:
		/* nothing to do */
		break;
	}
	TScriptEngine_SetReturn_void(in_engine);
}


void
DOM1_Method_blur(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	TDOMBind *bind;
	TBrowserPane *pane;
	slim_pix event_target_pix, element_pix;
	TPageEditor *editor;
	slim_int err, event_type, iftype;
	TEditorItem_Element *element;
	
    SLIM_ENTER(DOM1_Method_blur);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method blur()"));
    /*
      HTMLElement         retval = void, args = {}, exceptions = {}
    */

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	iftype = TDOMObj_GetInterface(engine_class, in_obj);
	switch (iftype) {
	case SLIM_DOM1_IF_HTMLSelectElement:
	case SLIM_DOM1_IF_HTMLInputElement:
	case SLIM_DOM1_IF_HTMLTextAreaElement:
	case SLIM_DOM1_IF_HTMLButtonElement:
	case SLIM_DOM1_IF_HTMLAnchorElement:
	case SLIM_DOM1_IF_HTMLAreaElement:
		err = TDOMObj_GetElementPix2(in_engine, in_obj, &editor, &element_pix);
		if (err != SLIM_E_OK)
			return;
		if (element_pix == slim_pix_nil || !TPageEditor_ElementIsDescendantOfRoot(editor, element_pix)) {
			/* unchained */
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
		bind = TScriptEngine_GetBind(in_engine);
		if ((editor->fClass->fFlag & SLIM_EDITOR_FLAG_RESTRICT_FOCUSBLUR) &&
			TPageDepot_IsEventThreadRunning(TBrowserPane_PageDepot(bind->fSelfPane), (slim_opaque)in_engine,
				&event_type, slim_nil) &&
			((event_type == SLIM_PAGEEVENT_TYPEID_FOCUS) || (event_type == SLIM_PAGEEVENT_TYPEID_BLUR))) {
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
		element = TPageEditor_LocateItem(editor, element_pix);
		event_target_pix = element->fEventTarget;
		TPageEditor_UnlocateItem(editor, element_pix);
		TBrowserWindow_BlurFocus(pane->fBrowserWindow, pane, event_target_pix);
		break;
	default:
		/* nothing to do */
		break;
	}
	TScriptEngine_SetReturn_void(in_engine);
}

void
DOM1_Method_checkValidity(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	SLIM_ENTER(DOM1_Method_checkValidity);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method checkValidity()"));
    /*
      HTMLDocument              retval = boolean, args = {}, exceptions = {}
    */

	TScriptEngine_CheckValidity(in_engine, in_obj);
}

void
DOM1_Method_clear(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	SLIM_ENTER(DOM1_Method_clear);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method clear()"));
    /*
      HTMLDocument              retval = void, args = {}, exceptions = {}
    */

	/* Nothing is done */

    TScriptEngine_SetReturn_void(in_engine);
}

#define SLIM_DOM_FRAME_USERSTATE_WAITEVENT (JS_FRAME_USERSTATE_INIT + 1)

static void
DOM1_Destructor_click(TScriptEngine in_engine, slim_opaque *in_userdata)
{
	TPageDepot *depot = (TPageDepot *)in_userdata[1];
	TPageEventWait event_wait = (TPageEventWait)in_userdata[2];
	if (event_wait != slim_nil) {
		TPageDepot_CancelEventWait(depot, event_wait);
		TPageDepot_DeleteEventWait(depot, event_wait);
	}
}

void
DOM1_Method_click(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TPageDepot *depot_thread, *depot;
	TPageEditor *editor;
	TDOMBind *bind;
	slim_pix pix, page_thread_pix, event_pix, current_target_pix;
	TPageEvent event, *click_event;
	slim_int err, event_type;
	slim_int framestate;
	TPageEventWait event_wait;
	TScriptEngineClass *engine_class;
	TBrowserPane *pane;
	TDOMBind *dom_bind;

    SLIM_ENTER(DOM1_Method_click);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method click()"));
    /*
      HTMLInputElement          retval = void, args = {}, exceptions = {}
      HTMLButtonElement         retval = void, args = {}, exceptions = {}
    */

	err = TDOMObj_GetElementPix2(in_engine, in_obj, &editor, &pix);
	if (err != SLIM_E_OK) {
		return;
	}
	if (pix == slim_pix_nil || !TPageEditor_ElementIsDescendantOfRoot(editor, pix)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	depot = TPageEditor_PageDepot(editor);

	engine_class = TScriptEngine_Class(in_engine);
	dom_bind = TScriptEngine_GetBind(in_engine);
	if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	/* prevent page hijack at onunload. */
	if ((dom_bind->fSelfPane->fPaneFlag & (SLIM_PANE_UNLOAD_DONE|SLIM_PANE_UNLOAD_FIRED)) && dom_bind->fSelfPane == pane) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	framestate = TScriptEngine_FrameUserState(in_engine);
	switch (framestate) {
	case SLIM_DOM_FRAME_USERSTATE_INIT:
		slim_memset(&event, 0, sizeof(TPageEvent));
		event.u.Mouse.fTargetX = 0;
		event.u.Mouse.fTargetY = 0;
		event.u.Mouse.fButton = SLIM_MOUSEBUTTON_LEFT;
		event.u.Mouse.fModifiers = SLIM_FLAG_NONE;
		event.u.Mouse.fRelatedTarget = slim_pix_nil;
		event.u.Mouse.fEventType = &cSlim_PageEventType[SLIM_PAGEEVENT_TYPEID_CLICK];
		event.u.Mouse.fCurrentFlag = (event.u.Mouse.fEventType->fFlag | SLIM_PAGEEVENT_FLAG_HAS_INVOKER_INFO);
		TScriptEngine_DetermineInvoker(in_engine, in_obj, &event.u.Mouse.fInvokerInfo);

		bind = TScriptEngine_GetBind(in_engine);
		depot_thread = TBrowserPane_PageDepot(bind->fSelfPane);
		/* check for recursive event for this script */
		if (TPageDepot_DetectRecursiveScript(depot_thread, (slim_opaque)in_engine)) {
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
		if (TPageDepot_IsEventThreadRunning(depot_thread,
											(slim_opaque)in_engine, &event_type, &page_thread_pix) &&
			(event_type == SLIM_PAGEEVENT_TYPEID_CLICK)) {
			if (depot_thread == depot) {
				event_pix = TPageDepot_ParentItem(depot, page_thread_pix);
				click_event = TPageDepot_LocateItem(depot, event_pix);
				current_target_pix = click_event->u.Object.fCurrentTarget;
				TPageDepot_UnlocateItem(depot, event_pix);
				if (pix == current_target_pix || !TPageEditor_IsAncestorOf(editor, pix, current_target_pix)) {
					event.u.Mouse.fInvokerInfo.fInvokerCount++;
				}
			} else {
				/* panes are different, increment count to detect looping */
				event.u.Mouse.fInvokerInfo.fInvokerCount++;
			}
		}
		if (event.u.Mouse.fInvokerInfo.fInvokerCount > SLIM_DOM_EVENT_MAX_NESTLEVEL) {
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}

		if (depot_thread != depot) {
			/* When dispatching to another pane, we process it
			   asynchronously. */
			TPageEditor_FireEventAtElement(editor, pix, &event);
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}

		/* processing click method synchronously. Creates page event
		   wait and wait until event completes */
		event_wait = TPageDepot_NewEventWait(depot);
		if (event_wait == slim_nil) {
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		TScriptEngine_SetFrameUserData(in_engine, 1, (slim_opaque)depot);
		TScriptEngine_SetFrameUserData(in_engine, 2, (slim_opaque)event_wait);
		TScriptEngine_SetFrameUserDataDeleteProc(in_engine, DOM1_Destructor_click);
		TPageEditor_FireEventAtElementWait(editor, pix, &event, event_wait);
		framestate = SLIM_DOM_FRAME_USERSTATE_WAITEVENT;
		TScriptEngine_SetFrameUserState(in_engine, framestate);
		/* fall through */
	case SLIM_DOM_FRAME_USERSTATE_WAITEVENT:
		event_wait = (TPageEventWait)TScriptEngine_FrameUserData(in_engine, 2);
		err = TPageDepot_WaitEvent(depot, event_wait);
		if (err == SLIM_E_IOSLEEP || err == SLIM_E_WOULDBLOCK) {
			TScriptEngine_WouldBlock(in_engine);
			return;
		}
		SLIM_DP(("DOM1_Method_click: return value is %d", TPageDepot_EventReturnValue(depot, event_wait)));
		TPageDepot_DeleteEventWait(depot, event_wait);
		TScriptEngine_SetFrameUserData(in_engine, 2, (slim_opaque)slim_nil);
		if (err != SLIM_E_OK) {
			TScriptEngine_SetMemoryError(in_engine);
			return;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	TScriptEngine_SetReturn_void(in_engine);
}


void
DOM1_Method_close(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	slim_int state, err;
	TContent content;

    SLIM_ENTER(DOM1_Method_close);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method close()"));
    /*
      HTMLDocument              retval = void, args = {}, exceptions = {}
    */

	state = TJSThread_FrameUserState(in_engine);
	switch(state) {
	case JS_FRAME_USERSTATE_INIT:
		err = TScriptEngine_DocumentClose(in_engine, in_obj, &content);
		if (err != SLIM_E_OK)
			return;
		if (!content)
			break;
		TJSThread_SetFrameUserState(in_engine, (JS_FRAME_USERSTATE_INIT + 1));
		TJSThread_SetFrameUserData(in_engine, 1, (slim_opaque)content);
		/* through */
	default:
		content = (TContent)TJSThread_FrameUserData(in_engine, 1);
		err = TScriptEngine_CheckDocumentCloseDone(in_engine, in_obj, content);
		if (err != SLIM_E_OK)
			return;
		break;
	}
	TScriptEngine_SetReturn_void(in_engine);
}


void
DOM1_Method_createCaption(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_createCaption);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createCaption()"));
    /*
      HTMLTableElement          retval = HTMLElement, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_createCaption->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createCaption()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "createCaption()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM1_Method_createTFoot(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_createTFoot);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createTFoot()"));
    /*
      HTMLTableElement          retval = HTMLElement, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_createTFoot->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createTFoot()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "createTFoot()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM1_Method_createTHead(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_createTHead);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createTHead()"));
    /*
      HTMLTableElement          retval = HTMLElement, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_createTHead->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createTHead()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "createTHead()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM1_Method_deleteCaption(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_deleteCaption);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method deleteCaption()"));
    /*
      HTMLTableElement          retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_deleteCaption->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "deleteCaption()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "deleteCaption()");
    TScriptEngine_SetReturn_void(in_engine);

	TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NOT_SUPPORTED_ERR);
}


void
DOM1_Method_deleteCell(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_deleteCell);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method deleteCell()"));
    /*
      HTMLTableRowElement       retval = void, args = {in long index}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_deleteCell->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "deleteCell()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "deleteCell()");
    TScriptEngine_SetReturn_void(in_engine);

	TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NOT_SUPPORTED_ERR);
}


void
DOM1_Method_deleteRow(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_deleteRow);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method deleteRow()"));
    /*
      HTMLTableElement          retval = void, args = {in long index}, exceptions = {}
      HTMLTableSectionElement   retval = void, args = {in long index}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_deleteRow->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "deleteRow()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "deleteRow()");
    TScriptEngine_SetReturn_void(in_engine);

	/* temporary for todo:2899 */
	TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NOT_SUPPORTED_ERR);
}


void
DOM1_Method_deleteTFoot(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_deleteTFoot);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method deleteTFoot()"));
    /*
      HTMLTableElement          retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_deleteTFoot->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "deleteTFoot()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "deleteTFoot()");
    TScriptEngine_SetReturn_void(in_engine);

	TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NOT_SUPPORTED_ERR);
}


void
DOM1_Method_deleteTHead(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_deleteTHead);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method deleteTHead()"));
    /*
      HTMLTableElement          retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_deleteTHead->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "deleteTHead()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "deleteTHead()");
    TScriptEngine_SetReturn_void(in_engine);

	TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NOT_SUPPORTED_ERR);
}


void
DOM1_Method_getAdjacentText(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_getAdjacentText);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getAdjacentText()"));
    /*
      HTMLElement               retval = DOMString, args = {in DOMString where}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_getAdjacentText->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getAdjacentText()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getAdjacentText()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM1_Method_getBoxObjectFor(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMObj element_obj, box_obj;
	TNetDoc *netdoc;
	slim_pix tree_pix;
	TDOMBind *bind;
	TDOMBindClass *bind_class;
	slim_int iftype, x, y, screen_x, screen_y, width, height, err;
	TRect r;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TPageEditor *editor;
	slim_pix element_pix;

    SLIM_ENTER(DOM1_Method_getBoxObjectFor);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getBoxObjectFor()"));
    /*
      HTMLDocument              retval = Object, args = {in HTMLElement element}, exceptions = {}
    */

	err = TDOMArgs_GetDOMObj(in_argv, 0, &element_obj);
	if (err != SLIM_E_OK || !element_obj) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
	if (!TScriptEngine_CheckSameOriginPolicy(in_engine, element_obj, &SLIM_TOKEN_DOM1M_getBoxObjectFor->fBase, SLIM_DOM_SOP_TYPE_METHOD)) {
		TScriptEngine_ThrowSOPSecurityException(in_engine);
		return;
	}
	if (!TDOMObj_GetNodePix(engine_class, element_obj, &netdoc, &tree_pix, &bind_class, &iftype) ||
		!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Element, iftype)) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
	err = TDOMObj_GetElementPix2(in_engine, element_obj, &editor, &element_pix);
	if (err != SLIM_E_OK)
		return;
	
	if (editor != slim_nil && iftype == SLIM_DOM1_IF_HTMLHtmlElement) {
		SLIM_ASSERT(element_pix == slim_pix_nil);
		element_pix = editor->fElementRoot;
	}

	if (element_pix == slim_pix_nil || TPageEditor_ElementBindType(editor, element_pix) == SLIM_EDITOR_BIND_NONE) {
		x = y = screen_x = screen_y = width = height = 0;
	} else {
		if (!TPageEditor_ElementCheckFormatDone(editor, element_pix)) {
			editor->fPane->fPaneFlag |= SLIM_PANE_FORCE_FORMAT_PROGRESSIVE_ALL;
			TScriptEngine_WouldBlock(in_engine);
			return;
		}
		/* x, y -> padding edge */
		err = TPageEditor_ElementRect(editor, element_pix, SLIM_EDITOR_ELEMRECT_FLAG_DOCCOORD|SLIM_EDITOR_ELEMRECT_FLAG_CLIENT, &r);
		if (err == SLIM_E_WOULDBLOCK) {
			editor->fPane->fPaneFlag |= SLIM_PANE_FORCE_FORMAT_PROGRESSIVE_ALL;
			TScriptEngine_WouldBlock(in_engine);
			return;
		}
		x = r.fX;
		y = r.fY;
		/* screenX, screenY */
		if (TBrowserPane_AWSGetPanePosition(TNetDoc_BrowserPane(netdoc), slim_nil, SLIM_FLAG_NONE, &screen_x, &screen_y)) {
			screen_x += x;
			screen_y += y;
		} else {
			screen_x = x;
			screen_y = y;
		}
		/* width, height -> border edge */
		TPageEditor_ElementRect(editor, element_pix, SLIM_FLAG_NONE, &r);
		width = r.fWidth;
		height = r.fHeight;
	}
	bind = TDOMObj_GetBind(engine_class, in_obj);
	box_obj = TScriptEngine_NewBoxObject(in_engine, bind, x, y, screen_x, screen_y, width, height);
	if (TDOMObj_IsNil(box_obj)) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	TScriptEngine_SetReturn_obj(in_engine, box_obj);
	TDOMObj_GCUnlock(engine_class, box_obj);
}

void
DOM1_Method_getElementById(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_getElementById);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getElementById()"));
    /*
      HTMLDocument              retval = Element, args = {in DOMString elementId}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_getElementById->fArgs) {

		TDOMString str;
		TDOMBindClass *bind_class;
		TDOMObj obj;
		TScriptEngineClass *engine_class;
		slim_char *value_s;
		slim_int value_len, err;

		str = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!str) {
			return;
		}

		engine_class = TScriptEngine_Class(in_engine);
		bind_class = TScriptEngineClass_GetBindClass(engine_class);
		value_s = TDOMString_Lock(str);
		value_len = TDOMString_Length(str);
		err = DOMUtil_getElementById(bind_class, in_engine, in_obj, value_s, value_len, &obj);
		TDOMString_Unlock(str);
		TDOMString_Delete(str);
		switch (err) {
		case SLIM_E_OK:
			TScriptEngine_SetReturn_obj(in_engine, obj);
			break;
		case SLIM_E_NOTFOUND:
			TScriptEngine_SetReturn_null(in_engine);
			break;
		case SLIM_E_NOMEM:
		case SLIM_E_WOULDBLOCK:
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		return;

    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getElementById()");
    }
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM1_Method_getElementsByClassName(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_getElementsByClassName);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getElementsByClassName()"));
    /*
      HTMLDocument              retval = NodeList, args = {in DOMString classNames}, exceptions = {}
      HTMLElement               retval = NodeList, args = {in DOMString classNames}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_getElementsByClassName->fArgs) {

		TDOMString str;
		TDOMObj obj = TDOMObj_Nil;
		slim_char *name;
		TScriptEngineClass *engine_class;
		TDOMBindClass *bind_class;
		engine_class = TScriptEngine_Class(in_engine);
		bind_class = TScriptEngineClass_GetBindClass(engine_class);

		str = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!str) {
			return;
		}
		if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
		/* memory error will be set in lower level */
		name = TDOMString_Lock(str);
		obj = DOMBind_CreateComplexList(bind_class, in_engine, in_obj,
										 &SLIM_TOKEN_DOM1M_getElementsByClassName->fBase,
										 name, SLIM_DOM_READWRITE, slim_false, SLIM_DOM1_IF_NodeList, slim_nil);
		TDOMString_Unlock(str);
		TDOMString_Delete(str);
		if (!TDOMObj_IsNil(obj)) {
			TScriptEngine_SetReturn_obj(in_engine, obj);
			return;
		}

    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getElementsByClassName()");
    }
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM1_Method_getElementsByName(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_getElementsByName);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getElementsByName()"));
    /*      HTMLDocument              retval = NodeList, args = {in DOMString elementName}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_getElementsByName->fArgs) {

		TDOMString str;
		TDOMObj obj = TDOMObj_Nil;
		slim_char *name;
		TScriptEngineClass *engine_class;
		TDOMBindClass *bind_class;
		engine_class = TScriptEngine_Class(in_engine);
		bind_class = TScriptEngineClass_GetBindClass(engine_class);

		str = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!str) {
			return;
		}
		if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
		/* memory error will be set in lower level */
		name = TDOMString_Lock(str);
		obj = DOMBind_CreateComplexList(bind_class, in_engine, in_obj,
										 &SLIM_TOKEN_DOM1M_getElementsByName->fBase,
										 name, SLIM_DOM_READWRITE, slim_false, SLIM_DOM1_IF_NodeList, slim_nil);
		TDOMString_Unlock(str);
		TDOMString_Delete(str);
		if (!TDOMObj_IsNil(obj)) {
			TScriptEngine_SetReturn_obj(in_engine, obj);
			return;
		}

    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getElementsByName()");
    }
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


static slim_bool
DOMUtil_ParseWhereArg(TDOMString in_where, slim_int *out_replace_type)
{
	slim_char *s;
	slim_int len;
	slim_bool valid;

	s = TDOMString_Locate(in_where);
	len = TDOMString_Length(in_where);
	if (slim_ss_istreq_ss(s, len, SLIM_T("beforeBegin"), 11)) {
		*out_replace_type = SLIM_NETDOC_REPLACE_WHERE_BEFOREBEGIN;
		valid = slim_true;
	} else if (slim_ss_istreq_ss(s, len, SLIM_T("afterBegin"), 10)) {
		*out_replace_type = SLIM_NETDOC_REPLACE_WHERE_AFTERBEGIN;
		valid = slim_true;
	} else if (slim_ss_istreq_ss(s, len, SLIM_T("beforeEnd"), 9)) {
		*out_replace_type = SLIM_NETDOC_REPLACE_WHERE_BEFOREEND;
		valid = slim_true;
	} else if (slim_ss_istreq_ss(s, len, SLIM_T("afterEnd"), 8)) {
		*out_replace_type = SLIM_NETDOC_REPLACE_WHERE_AFTEREND;
		valid = slim_true;
	} else {
		valid = slim_false;
	}
	TDOMString_Unlocate(in_where);
	return valid;
}

void
DOM1_Method_insertAdjacentElement(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMString where;
	slim_int replace_type, err, this_iftype, child_iftype;
	TDOMObj node_obj;
	TNetDoc *this_netdoc, *node_netdoc;
	slim_pix this_tree_pix, node_start_pix, node_end_pix;
	TDOMBindClass *this_bind_class;
	TInvokerInfo invoker;

    SLIM_ENTER(DOM1_Method_insertAdjacentElement);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method insertAdjacentElement()"));
    /*
      HTMLElement               retval = Node, args = {in DOMString where,  in Node node}, exceptions = {}
    */

	where = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!where)
		return;

	err = TDOMArgs_GetDOMObj(in_argv, 1, &node_obj);
	if (err != SLIM_E_OK || !node_obj) {
	    TScriptEngine_SetReturn_null(in_engine);
		TDOMString_Delete(where);
		return;
	}
	if (!TDOMObj_GetNodeOrDocumentFragmentPix(engine_class, node_obj, &node_netdoc, &node_start_pix, &node_end_pix, &child_iftype)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
		TDOMString_Delete(where);
		return;
	}
	if (!TDOMObj_GetNodePix(engine_class, in_obj, &this_netdoc, &this_tree_pix, &this_bind_class, &this_iftype)) {
		TScriptEngine_SetTypeError(in_engine);
		TDOMString_Delete(where);
		return;
	}
	if (DOMBind_IsInherit(this_bind_class, SLIM_DOM1_IF_Attr, this_iftype)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NO_MODIFICATION_ALLOWED_ERR);
		TDOMString_Delete(where);
		return;
	}
	if (node_netdoc != this_netdoc) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_WRONG_DOCUMENT_ERR);
		TDOMString_Delete(where);
		return;
	}
	if (!DOMUtil_ParseWhereArg(where, &replace_type)) {
		/* bad argument */
		TScriptEngine_SetTypeError(in_engine);
		TDOMString_Delete(where);
		return;
	}
	TDOMString_Delete(where);
	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
	if (child_iftype == SLIM_DOM1_IF_HTMLScriptElement) {
		SLIM_ASSERT(node_start_pix == node_end_pix);
		TScriptEngine_PrepareInterruptScript(in_engine, this_netdoc, node_start_pix, invoker.fInvoker);
	}
	err = TNetDoc_InsertElement(this_netdoc, this_tree_pix, replace_type, node_start_pix, node_end_pix, &invoker);
	if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
	} else if (err == SLIM_E_WOULDBLOCK) {
		SLIM_DP(("wouldblock (%x).insertAdjacentElement(%x-%x)", this_tree_pix, node_start_pix, node_end_pix));
		TScriptEngine_WouldBlock(in_engine);
	} else if (err != SLIM_E_OK) {
		TScriptEngine_SetMemoryError(in_engine);
	} else {
		TScriptEngine_SetReturn_obj(in_engine, node_obj);
		if (child_iftype == SLIM_DOM1_IF_HTMLScriptElement) {
			if (this_netdoc->fScriptType & SLIM_SCRIPTTYPE_FLAG_SCRIPTELEMENT_INTERRPUTED) {
				in_engine->fThreadFlag |= JSTHREAD_FLAG_RESTARTPROGRESS;
			}
		}
	}
	if (child_iftype == SLIM_DOM1_IF_HTMLScriptElement) {
		TScriptEngine_ClearInterruptScript(in_engine, this_netdoc);
	}
	if (child_iftype == SLIM_DOM1_IF_HTMLOutputElement) {
		DOMUtil_SetOutputUpdated(in_engine, node_obj);
	}
}

void
DOM1_Method_insertAdjacentHTML(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMString where, text;
	slim_int replace_type, err, iftype;
	TNetDoc *netdoc;
	slim_pix tree_pix;
	TDOMBindClass *bind_class;
	TInvokerInfo invoker;

    SLIM_ENTER(DOM1_Method_insertAdjacentHTML);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method insertAdjacentHTML()"));
    /*
      HTMLElement               retval = void, args = {in DOMString where,  in DOMString text}, exceptions = {}
    */

	where = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!where)
		return;
	text = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!text) {
		TDOMString_Delete(where);
		return;
	}

	if (!TDOMObj_GetNodePix(engine_class, in_obj, &netdoc, &tree_pix, &bind_class, &iftype)) {
		TScriptEngine_SetTypeError(in_engine);
		TDOMString_Delete(where);
		TDOMString_Delete(text);
		return;
	}
	if (DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NO_MODIFICATION_ALLOWED_ERR);
		TDOMString_Delete(where);
		TDOMString_Delete(text);
		return;
	}
	if (!DOMUtil_ParseWhereArg(where, &replace_type)) {
		/* bad argument */
		TScriptEngine_SetTypeError(in_engine);
		TDOMString_Delete(where);
		TDOMString_Delete(text);
		return;
	}
	TDOMString_Delete(where);
	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
	err = TNetDoc_ReplaceElement(netdoc, tree_pix, TDOMString_Lock(text), TDOMString_Length(text),
		replace_type, slim_false, (slim_opaque)in_engine, &invoker);
	TDOMString_Unlock(text);
	TDOMString_Delete(text);
	if (err == SLIM_E_WOULDBLOCK) {
		TScriptEngine_WouldBlock(in_engine);
		return;
	} else if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
		return;
	} else if (err != SLIM_E_OK) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	} else {
		if (iftype == SLIM_DOM1_IF_HTMLOutputElement) {
			DOMUtil_SetOutputUpdated(in_engine, in_obj);
		}
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}
}


void
DOM1_Method_insertAdjacentText(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMString where, text;
	slim_int replace_type, err, iftype;
	TNetDoc *netdoc;
	slim_pix tree_pix;
	TDOMBindClass *bind_class;
	TInvokerInfo invoker;

    SLIM_ENTER(DOM1_Method_insertAdjacentText);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method insertAdjacentText()"));
    /*
      HTMLElement               retval = void, args = {in DOMString where,  in DOMString text}, exceptions = {}
    */

	where = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!where)
		return;
	text = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!text) {
		TDOMString_Delete(where);
		return;
	}

	if (!TDOMObj_GetNodePix(engine_class, in_obj, &netdoc, &tree_pix, &bind_class, &iftype)) {
		TScriptEngine_SetTypeError(in_engine);
		TDOMString_Delete(where);
		TDOMString_Delete(text);
		return;
	}
	if (DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NO_MODIFICATION_ALLOWED_ERR);
		TDOMString_Delete(where);
		TDOMString_Delete(text);
		return;
	}
	if (!DOMUtil_ParseWhereArg(where, &replace_type)) {
		/* bad argument */
		TScriptEngine_SetTypeError(in_engine);
		TDOMString_Delete(where);
		TDOMString_Delete(text);
		return;
	}
	TDOMString_Delete(where);
	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
	err = TNetDoc_ReplaceElement(netdoc, tree_pix, TDOMString_Lock(text), TDOMString_Length(text),
		replace_type, slim_true, (slim_opaque)in_engine, &invoker);
	TDOMString_Unlock(text);
	TDOMString_Delete(text);
	if (err == SLIM_E_WOULDBLOCK) {
		TScriptEngine_WouldBlock(in_engine);
		return;
	} else if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
		return;
	} else if (err != SLIM_E_OK) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	} else {
		if (iftype == SLIM_DOM1_IF_HTMLOutputElement) {
			DOMUtil_SetOutputUpdated(in_engine, in_obj);
		}
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}
}


static slim_bool
TPageOutline_FindNthTDTH(TPageOutline *self, slim_pix in_pix, slim_int in_nth, slim_pix *out_pix)
{
	TPageOutlineTraverse trav;
	slim_pix pix;
	slim_int dir, tkid;
	TOutlineItem *item;

	if (in_nth < 0) {
		*out_pix = slim_pix_nil;
		return (in_nth == -1);
	}

	TPageOutlineTraverse_Initialize(&trav, in_pix, SLIM_DOWN);
	for(;;) {
		if (TPageOutlineTraverse_Visited(&trav, in_pix, SLIM_UP))
			break;
		TPageOutlineTraverse_Next(&trav, self, &pix, &dir);
		if (dir == SLIM_DOWN) {
			item = TPageOutline_LocateItem(self, pix);
			tkid = TOutlineItem_GetHTMLElementInfo(item)->fBase.fID;
			TPageOutline_UnlocateItem(self, pix);
			if (tkid == SLIM_TKID_HTEL_td || tkid == SLIM_TKID_HTEL_th) {
				if (in_nth == 0) {
					/* found */
					*out_pix = pix;
					return slim_true;
				}
				TPageOutlineTraverse_SkipDescendants(&trav);
				in_nth--;
			}
		}
	}
	*out_pix = slim_pix_nil;
	return in_nth == 0;
}

static slim_bool
TPageOutline_FindNthTR(TPageOutline *self, slim_pix in_pix, slim_int in_nth, slim_pix *out_pix)
{
	TPageOutlineTraverse trav;
	slim_pix pix;
	slim_int dir, tkid;
	TOutlineItem *item;

	if (in_nth < 0) {
		*out_pix = slim_pix_nil;
		return (in_nth == -1);
	}

	TPageOutlineTraverse_Initialize(&trav, in_pix, SLIM_DOWN);
	for(;;) {
		if (TPageOutlineTraverse_Visited(&trav, in_pix, SLIM_UP))
			break;
		TPageOutlineTraverse_Next(&trav, self, &pix, &dir);
		if (dir == SLIM_DOWN) {
			item = TPageOutline_LocateItem(self, pix);
			tkid = TOutlineItem_GetHTMLElementInfo(item)->fBase.fID;
			TPageOutline_UnlocateItem(self, pix);
			if (tkid == SLIM_TKID_HTEL_tr) {
				if (in_nth == 0) {
					/* found */
					*out_pix = pix;
					return slim_true;
				}
				TPageOutlineTraverse_SkipDescendants(&trav);
				in_nth--;
			}
		}
	}
	*out_pix = slim_pix_nil;
	return in_nth == 0;
}

static void
DOMUtil_Method_insertCellRow(TScriptEngine in_engine, TDOMObj in_obj, slim_bool in_cell, TDOMArgs *in_argv)
{
	slim_int index, err, iftype, elem_len;
	slim_pix before_this, tree_pix, child_pix, parent_pix;
	slim_bool found;
	slim_char *elem_name;
	TPageOutline *outline;
	TNetDoc *netdoc;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	TDOMObj child_obj;
	TScriptEngineClass *engine_class;
	TInvokerInfo invoker;

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &index)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
		TScriptEngine_SetReturn_null(in_engine);
		return; /* do nothing */
	}
	outline = TNetDoc_PageOutline(netdoc);
	if (in_cell)
		found = TPageOutline_FindNthTDTH(outline, tree_pix, index, &before_this);
	else
		found = TPageOutline_FindNthTR(outline, tree_pix, index, &before_this);
	if (!found) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
	if (in_cell) {
		elem_name = SLIM_T("td"); elem_len = 2;
	} else {
		elem_name = SLIM_T("tr"); elem_len = 2;
	}
	err = DOMUtil_CreateElement(bind_class, in_engine, window_pix, elem_name, elem_len, &child_pix, &child_obj);
	if (err != SLIM_E_OK) {
		SLIM_ASSERT(err == SLIM_E_NOMEM);
		return;
	}
	iftype = TDOMObj_GetInterface(engine_class, in_obj);
	if (iftype == SLIM_DOM1_IF_HTMLTableElement) {
		if (before_this != slim_pix_nil)
			parent_pix = TPageOutline_ParentItem(outline, before_this);
		else {
			/* some browsers find tfoot */
			parent_pix = TPageOutline_LastChild(outline, tree_pix);
			if (parent_pix == slim_pix_nil)
				parent_pix = tree_pix;
		}
	} else {
		parent_pix = tree_pix;
	}
	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
	err = TNetDoc_InsertBeforeNode(netdoc, parent_pix, before_this, child_pix, child_pix, &invoker);
	if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
	} else if (err == SLIM_E_WOULDBLOCK) {
		/* Ugh!: very waste */
		SLIM_DP(("wouldblock insertCell or insertRow()"));
		TScriptEngine_WouldBlock(in_engine);
	} else if (err != SLIM_E_OK) {
		TScriptEngine_SetMemoryError(in_engine);
	} else {
		TScriptEngine_SetReturn_obj(in_engine, child_obj);
	}
}

void
DOM1_Method_insertCell(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_insertCell);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method insertCell()"));
    /*
      HTMLTableRowElement       retval = HTMLElement, args = {in long index}, exceptions = {}
    */

	DOMUtil_Method_insertCellRow(in_engine, in_obj, slim_true, in_argv);
}


void
DOM1_Method_insertRow(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_insertRow);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method insertRow()"));
    /*
      HTMLTableElement          retval = HTMLElement, args = {in long index}, exceptions = {}
      HTMLTableSectionElement   retval = HTMLElement, args = {in long index}, exceptions = {}
    */

	DOMUtil_Method_insertCellRow(in_engine, in_obj, slim_false, in_argv);
}


void
DOM1_Method_open(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	slim_int mime_type;
	TDOMString dom_str;
	TMIMEInfoClass *mime_info_class;

    SLIM_ENTER(DOM1_Method_open);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method open()"));
    /*
      HTMLDocument              retval = void, args = {}, exceptions = {}
    */

	engine_class = TScriptEngine_Class(in_engine);
    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_open->fArgs) {
		if (TDOMObj_IsDOMObj(engine_class, in_obj)) {
			mime_type = SLIM_MIME_TEXT_HTML;
			if (TScriptEngine_CheckSupportESMP(in_engine) && TDOMArgs_Length(in_argv) >= 1) {
				mime_info_class = TBrowser_MIMEInfoClass(TBrowserPane_Browser(TDOMObj_GetBind(engine_class, in_obj)->fSelfPane));
				dom_str = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
				if (!dom_str)
					return;
				mime_type = MIMEInfo_IDFindSS(mime_info_class, TDOMString_Lock(dom_str), TDOMString_Length(dom_str));
				TDOMString_Unlock(dom_str);
				TDOMString_Delete(dom_str);
			}
			TScriptEngine_DocumentOpen(in_engine, in_obj, mime_type);
			return;
		}
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj,
				"open()");
    }
    TScriptEngine_SetReturn_void(in_engine);
}

slim_bool
TDOMUtil_processDOMArg_Int(TScriptEngine in_engine, TDOMArgs *in_argv, slim_bool in_mandatory, slim_int in_position, slim_int *out_result);

void
DOM1_Method_remove(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	slim_pix outline_opt_pix;
	slim_int index, err;
	TDOMObj obj, list;
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	TPageOutline *outline;
	TNetDoc *netdoc;
	TInvokerInfo invoker;
	slim_int interfaceType;

    SLIM_ENTER(DOM1_Method_remove);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method remove()"));
    /*
      HTMLSelectElement         retval = void, args = {in long index}, exceptions = {}
      DownloadManager           retval = boolean, args = {in Download download}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_remove->fArgs) {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "select()");
		TScriptEngine_SetReturn_boolean(in_engine, 0);
		return;
    }

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	interfaceType = TDOMObj_GetInterface(engine_class, in_obj);		

	switch (interfaceType) {
#ifdef SLIM_CONFIG_USE_HBBTV
	case SLIM_DOM1_IF_DownloadManager:
		OIPFDownloadManagerPrototype_remove(in_engine, in_obj, in_function, in_argv);
		return;

	case SLIM_DOM1_IF_HTMLSelectElement:
		if (!TDOMUtil_processDOMArg_Int(in_engine, in_argv, slim_false, 0, &index)) {
			return;
		}	
#endif
	/* select element -> convert to options */
	list = DOMBind_CreateSimpleList(bind_class, in_engine, in_obj, &SLIM_TOKEN_DOM1A_options->fBase, SLIM_TKNAM_HTEL_option,
									 SLIM_DOM_READWRITE, slim_true, SLIM_DOM1_IF_HTMLOptionsCollection, slim_nil);
	if (TDOMObj_IsNil(list)) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

	err = DOMUtil_SearchNodeList(in_engine, list, SLIM_DOM_SEARCH_MODE_NTH, &index, slim_nil, &obj);
	if (err != SLIM_E_OK) {
		return;
	}
	if (TDOMObj_IsNil(obj)) {
		/* index is invalid, do nothing */
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	TDOMObj_GetNetDocPix(engine_class, obj, &netdoc, &outline_opt_pix);
	outline = TNetDoc_PageOutline(netdoc);
	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
	err = TNetDoc_RemoveChildNode(netdoc, TPageOutline_ParentItem(outline, outline_opt_pix),
								  outline_opt_pix, outline_opt_pix, &invoker);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
	} else if (err == SLIM_E_WOULDBLOCK) {
		TScriptEngine_WouldBlock(in_engine);
	} else {
		TScriptEngine_SetReturn_void(in_engine);
	}
	}
}


void
DOM1_Method_replaceAdjacentText(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_replaceAdjacentText);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method replaceAdjacentText()"));
    /*
      HTMLElement               retval = DOMString, args = {in DOMString where,  in DOMString text}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_replaceAdjacentText->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "replaceAdjacentText()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "replaceAdjacentText()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM1_Method_select(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMBind *bind;
	TPageDepot *depot;
	TPageEditor *editor;
	TPageEvent *event;
	slim_int event_type, err;
	slim_pix element_pix, page_thread_pix, event_pix;
	slim_bool ok = slim_true;
	
    SLIM_ENTER(DOM1_Method_select);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method select()"));
    /*
      HTMLInputElement          retval = void, args = {}, exceptions = {}
      HTMLTextAreaElement       retval = void, args = {}, exceptions = {}
    */

	err = TDOMObj_GetElementPix2(in_engine, in_obj, &editor, &element_pix);
	if (err != SLIM_E_OK)
		return;
	if (element_pix == slim_pix_nil || !TPageEditor_ElementIsDescendantOfRoot(editor, element_pix)) {
		/* unchained */
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	bind = TScriptEngine_GetBind(in_engine);
	if ((editor->fClass->fFlag & SLIM_EDITOR_FLAG_RESTRICT_FOCUSBLUR) &&
		TPageDepot_IsEventThreadRunning(TBrowserPane_PageDepot(bind->fSelfPane), (slim_opaque)in_engine,
			&event_type, &page_thread_pix) &&
		((event_type == SLIM_PAGEEVENT_TYPEID_FOCUS) || (event_type == SLIM_PAGEEVENT_TYPEID_BLUR))) {
		ok = slim_false;
		if (event_type == SLIM_PAGEEVENT_TYPEID_FOCUS
			&& editor->fPane == bind->fSelfPane) {
			depot = TPageEditor_PageDepot(editor);
			event_pix = TPageDepot_ParentItem(depot, page_thread_pix);
			event = TPageDepot_LocateItem(depot, event_pix);
			if (event->u.Object.fTarget == element_pix)
				ok = slim_true;	/* not restrict in case of onFocus="this.select();" */
			TPageDepot_UnlocateItem(depot, event_pix);
		}
	}

	if (ok) {
		err = DOMUtil_SelectInput(in_engine, in_obj);
		if (err != SLIM_E_OK)
			return;
	}
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM1_Method_submit(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_submit);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method submit()"));
    /*
      HTMLFormElement           retval = void, args = {}, exceptions = {}
    */

	TScriptEngine_SubmitReset(in_engine, in_obj, slim_true /* submit */);
}


void
DOM1_Method_reset(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_reset);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method reset()"));
    /*
      HTMLFormElement           retval = void, args = {}, exceptions = {}
    */

	TScriptEngine_SubmitReset(in_engine, in_obj, slim_false /* reset */);
}


void
DOM1_Method_write(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_write);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method write()"));
    /*
      HTMLDocument              retval = void, args = {in DOMString text}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_write->fArgs) {
		TScriptEngine_DocumentWrite(in_engine, in_obj, in_argv, slim_false);
		return;
		
    } else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "write()");
    }
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM1_Method_writeln(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_writeln);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method writeln()"));
    /*
      HTMLDocument              retval = void, args = {in DOMString text}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_writeln->fArgs) {
		TScriptEngine_DocumentWrite(in_engine, in_obj, in_argv, slim_true);
		return;
		
    } else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "writeln()");
    }
    TScriptEngine_SetReturn_void(in_engine);
}

SII_ROM jsbFNativeFunctionProc DOM1__method__add__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	DOMUtil_JustPushProgressive1,
    jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__checkValidity__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__clear__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__click__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__close__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createCaption__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createTFoot__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createTHead__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__deleteCaption__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__deleteCell__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__deleteRow__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__deleteTFoot__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__deleteTHead__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__blur__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__focus__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__getAdjacentText__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__getBoxObjectFor__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__getElementById__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__getElementsByClassName__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__getElementsByName__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__insertAdjacentElement__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_JustPushProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__insertAdjacentHTML__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__insertAdjacentText__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__insertCell__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__insertRow__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__open__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__remove__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__replaceAdjacentText__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__reset__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__select__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__submit__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__write__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressiveX,
	DOMUtil_Common_DOMMethodRetry,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__writeln__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressiveX,
	DOMUtil_Common_DOMMethodRetry,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

#endif /* SLIM_CONFIG_DOM */
#endif /* SLIM_CONFIG_LOOM */

