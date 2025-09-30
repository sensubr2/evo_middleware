/*
	nf_browser_popup.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

SLIM_API slim_bool
TBrowser_DetermineUnwantedPopup(TBrowser *self, TBrowserCommand *in_command)
{
	slim_int invoker, ex_info, orig_invoker, orig_ex_info;

	if (in_command->fCommandID != SLIM_BRCOMMAND_QUERY_OPEN_WINDOW) {
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
	if (in_command->u.OpenWindow.fBy == SLIM_BRWCMD_OPEN_WINDOW_BY_PLUGIN)
		return slim_false;	/* Ugh!: plugin */

	invoker = in_command->u.OpenWindow.fInvokerInfo.fInvoker;
	ex_info = in_command->u.OpenWindow.fInvokerInfo.fInvokerExInfo;
	orig_invoker = in_command->u.OpenWindow.fInvokerInfo.fOriginalInvoker;
	orig_ex_info = in_command->u.OpenWindow.fInvokerInfo.fOriginalInvokerExInfo;

	switch (invoker) {
	case SLIM_INVOKER_NOT_SCRIPT:
		return slim_false;
	case SLIM_INVOKER_SCRIPT_URL_SCHEME:
		if (ex_info & (SLIM_CONTENT_BY_USER|SLIM_CONTENT_BY_EMBED))
			return slim_false;
		if (ex_info & (SLIM_CONTENT_BY_INCLUSION|SLIM_CONTENT_BY_FRAME))
			return slim_true;
		if (ex_info & SLIM_CONTENT_BY_SCRIPT)
			break;	/* determine by original invoker info; ex. location.href="javascript:window.open();" */
		return slim_true;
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
			break;	/* determine by original invoker info; ex. click() -> onClick="window.open();" */
		default:
			return slim_true;
		}
		break;
	case SLIM_INVOKER_SCRIPT_ELEMENT:
	case SLIM_INVOKER_SCRIPT_DEFER:
	case SLIM_INVOKER_SCRIPT_TIMER:
		return slim_true;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	switch (orig_invoker) {
	case SLIM_INVOKER_NOT_SCRIPT:
		return slim_false;
	case SLIM_INVOKER_SCRIPT_URL_SCHEME:
		if (orig_ex_info & (SLIM_CONTENT_BY_USER|SLIM_CONTENT_BY_EMBED))
			return slim_false;
		return slim_true;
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
			return slim_false;
		default:
			return slim_true;
		}
	case SLIM_INVOKER_SCRIPT_ELEMENT:
	case SLIM_INVOKER_SCRIPT_DEFER:
	case SLIM_INVOKER_SCRIPT_TIMER:
		return slim_true;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
}
