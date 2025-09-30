/*
	nf_browser_frame.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

slim_bool
TBrowserPane_DetermineToDeselectFrame(TBrowserPane *self, TBrowserPane *in_pane, slim_int in_state, TInvokerInfo *in_invoker_info)
{
	TBrowserPane *pane;
	slim_int invoker, ex_info, orig_invoker, orig_ex_info;

	invoker = in_invoker_info->fInvoker;
	ex_info = in_invoker_info->fInvokerExInfo;
	orig_invoker = in_invoker_info->fOriginalInvoker;
	orig_ex_info = in_invoker_info->fOriginalInvokerExInfo;

	switch (in_state) {
	case SLIM_BROWSER_FRAMESTATE_CONTENT_CHANGED:
		if (in_pane == self)
			return slim_true;
		switch (invoker) {
		case SLIM_INVOKER_NOT_SCRIPT:
			pane = in_pane;
			while (pane != slim_nil && pane->fContent == slim_nil) {
				pane = pane->fParent;
			}
			SLIM_ASSERT(pane != slim_nil && pane->fContent != slim_nil);
			if (pane != slim_nil && pane->fContent != slim_nil) {
				if (TContent_By(pane->fContent) & (SLIM_CONTENT_BY_REFRESH|SLIM_CONTENT_BY_FRAME))
					return slim_false;
			}
			return slim_true;
		case SLIM_INVOKER_SCRIPT_URL_SCHEME:
			if (ex_info & SLIM_CONTENT_BY_USER)
				return slim_true;
			if (ex_info & (SLIM_CONTENT_BY_INCLUSION|SLIM_CONTENT_BY_EMBED|SLIM_CONTENT_BY_FRAME))
				return slim_false;
			if (ex_info & SLIM_CONTENT_BY_SCRIPT)
				break;	/* determine by original invoker info; ex. location.href="javascript:location.href=..." */
			return slim_false;
		case SLIM_INVOKER_SCRIPT_EVENT_HANDLER:
			switch (ex_info) {
			case SLIM_PAGEEVENT_TYPEID_CLICK:
			case SLIM_PAGEEVENT_TYPEID_MOUSEDOWN:
			case SLIM_PAGEEVENT_TYPEID_MOUSEUP:
			case SLIM_PAGEEVENT_TYPEID_KEYDOWN:
			case SLIM_PAGEEVENT_TYPEID_KEYPRESS:
			case SLIM_PAGEEVENT_TYPEID_KEYUP:
			case SLIM_PAGEEVENT_TYPEID_CHANGE:
			case SLIM_PAGEEVENT_TYPEID_SUBMIT:
			case SLIM_PAGEEVENT_TYPEID_RESET:
				break;	/* determine by original invoker info; ex. click() -> onClick="location.href=..." */
			default:
				return slim_false;
			}
			break;
		case SLIM_INVOKER_SCRIPT_ELEMENT:
		case SLIM_INVOKER_SCRIPT_DEFER:
		case SLIM_INVOKER_SCRIPT_TIMER:
		default:
			return slim_false;
		}
		break;
	case SLIM_BROWSER_FRAMESTATE_NEED_SPLIT:
		return (in_pane == self) ? slim_true : slim_false;
	default:
		return slim_false;
	}

	switch (orig_invoker) {
	case SLIM_INVOKER_NOT_SCRIPT:
		SLIM_ASSERT(slim_false);
		pane = in_pane;
		while (pane != slim_nil && pane->fContent == slim_nil) {
			pane = pane->fParent;
		}
		SLIM_ASSERT(pane != slim_nil && pane->fContent != slim_nil);
		if (pane != slim_nil && pane->fContent != slim_nil) {
			if (TContent_By(pane->fContent) & (SLIM_CONTENT_BY_REFRESH|SLIM_CONTENT_BY_FRAME))
				return slim_false;
		}
		return slim_true;
	case SLIM_INVOKER_SCRIPT_URL_SCHEME:
		if (orig_ex_info & SLIM_CONTENT_BY_USER)
			return slim_true;
		return slim_false;
	case SLIM_INVOKER_SCRIPT_EVENT_HANDLER:
		switch (orig_ex_info) {
		case SLIM_PAGEEVENT_TYPEID_CLICK:
		case SLIM_PAGEEVENT_TYPEID_MOUSEDOWN:
		case SLIM_PAGEEVENT_TYPEID_MOUSEUP:
		case SLIM_PAGEEVENT_TYPEID_KEYDOWN:
		case SLIM_PAGEEVENT_TYPEID_KEYPRESS:
		case SLIM_PAGEEVENT_TYPEID_KEYUP:
		case SLIM_PAGEEVENT_TYPEID_CHANGE:
		case SLIM_PAGEEVENT_TYPEID_SUBMIT:
		case SLIM_PAGEEVENT_TYPEID_RESET:
			return slim_true;
		default:
			return slim_false;
		}
	case SLIM_INVOKER_SCRIPT_ELEMENT:
	case SLIM_INVOKER_SCRIPT_DEFER:
	case SLIM_INVOKER_SCRIPT_TIMER:
	default:
		return slim_false;
	}
}

SLIM_API slim_bool
TBrowser_DetermineToDeselectFrame(TBrowser *self, TBrowserCommand *in_command)
{
	TBrowserPane *sel_pane;

	if (in_command->fCommandID != SLIM_BRCOMMAND_NOTIFY_FRAMESET_STATE)
		return slim_false;
	sel_pane = TBrowserWindow_SelectedPane(in_command->u.FrameSetState.fWindow);
	if (sel_pane == slim_nil)
		return slim_false;

	return TBrowserPane_DetermineToDeselectFrame(sel_pane, in_command->u.FrameSetState.fPane,
		in_command->u.FrameSetState.fState, &in_command->u.FrameSetState.fInvokerInfo);
}
