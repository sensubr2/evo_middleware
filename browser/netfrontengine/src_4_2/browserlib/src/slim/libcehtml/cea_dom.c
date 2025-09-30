/*
	cea_dom.c
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libcore.h>
#include <slim/libwww.h>
#include <slim/private/www/dombind.h>

#include <slim/cehtml/cehtml.h>
#include <slim/cehtml/ceadom.h>
#include <slim/private/token/cehtvkcode.h>
#ifdef SLIM_CONFIG_SUPPORT_FULL_CEA
#include <slim/private/token/ceadom.h>

/* constants */
#define CEA_DOM_CEHTML_VERSION SLIM_T("CE-HTML")
#define CEA_DOM_CEHTML_SUBVERSION SLIM_T("1.0")

/* prototype */
static void CEADOM_Method_openURL(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
static void CEADOM_Method_reload(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
static void CEADOM_Method_replace(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
static void CEADOM_Method_requestFocus(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
static void CEADOM_Method_setTimer(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
static void CEADOM_Method_clearTimer(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
static void CEADOM_Method_subscribeToNotifications(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);

/* Method Info */
static SLIM_ROM TDOMMethodProcInfo cCEADOMMethodProcInfo[] = {
	/* Ugh! : index must be same as SLIM_TKID_CEADOM_xxx (method only) */
#ifndef STB_PATCHES_ST20
	{SLIM_TKNAM_CEADOM_openURL, CEADOM_Method_openURL, 1, slim_nil},
	{SLIM_TKNAM_CEADOM_reload, CEADOM_Method_reload, 0, slim_nil},
	{SLIM_TKNAM_CEADOM_replace, CEADOM_Method_replace, 1, slim_nil},
	{SLIM_TKNAM_CEADOM_requestFocus, CEADOM_Method_requestFocus, 0, slim_nil},
	{SLIM_TKNAM_CEADOM_setTimer, CEADOM_Method_setTimer, 2, slim_nil},
	{SLIM_TKNAM_CEADOM_clearTimer, CEADOM_Method_clearTimer, 1, slim_nil},
	{SLIM_TKNAM_CEADOM_subscribeToNotifications, CEADOM_Method_subscribeToNotifications, 4, slim_nil},
#else
	{(sii_wchar *) SLIM_TKNAM_CEADOM_openURL, (js_ccode) CEADOM_Method_openURL, 1, (slim_jsccode_precheck_proc) slim_nil},
	{(sii_wchar *) SLIM_TKNAM_CEADOM_reload, (js_ccode) CEADOM_Method_reload, 0, (slim_jsccode_precheck_proc) slim_nil},
	{(sii_wchar *) SLIM_TKNAM_CEADOM_replace, (js_ccode) CEADOM_Method_replace, 1, (slim_jsccode_precheck_proc) slim_nil},
	{(sii_wchar *) SLIM_TKNAM_CEADOM_requestFocus, (js_ccode) CEADOM_Method_requestFocus, 0, (slim_jsccode_precheck_proc) slim_nil},
	{(sii_wchar *) SLIM_TKNAM_CEADOM_setTimer, (js_ccode) CEADOM_Method_setTimer, 2, (slim_jsccode_precheck_proc) slim_nil},
	{(sii_wchar *) SLIM_TKNAM_CEADOM_clearTimer, (js_ccode) CEADOM_Method_clearTimer, 1, (slim_jsccode_precheck_proc) slim_nil},
	{(sii_wchar *) SLIM_TKNAM_CEADOM_subscribeToNotifications, (js_ccode) CEADOM_Method_subscribeToNotifications, 4, (slim_jsccode_precheck_proc) slim_nil},
#endif
};

static slim_int
CEADOM_CreateDocumentObj(TScriptEngine in_engine, TDOMBind *in_bind, TBrowserPane *in_target, TDOMValue *out_val)
{
	TDOMValue new_window;
	slim_int ret;

	SLIM_ENTER(CEADOM_CreateDocumentObj);

	if (!TDOMBind_CreateWindowObj(in_bind, in_engine, TDOMObj_Nil, &new_window, in_target,
				slim_false /* not the first self window object */)) {
		TScriptEngine_SetMemoryError(in_engine);
		return SLIM_E_NOMEM;
	}
	ret = DOMBind_CreateDocumentObj(in_bind->fClass, in_engine, TDOMValue_GetObj(&new_window), slim_false, SLIM_DOM1_IF_HTMLDocument, out_val); 
	if (ret == SLIM_E_NOMEM) {
		/* Ugh!: need to delete window obj? */
		TScriptEngine_SetMemoryError(in_engine);
	}
	return ret;
}

/* Method Func */
static void
CEADOM_Method_openURL(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMBind *bind;
	TScriptEngineClass *engine_class;
	TDOMValue new_doc;
	TBrowserPane *src, *target;
	slim_int argc, ret, err, chset, req_flag;
	TContentRequest req;
	TDOMString url;
	TURLString url_str;

	/* openURL(String url) : Document */
	SLIM_ENTER(CEADOM_Method_openURL);

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	bind = TDOMObj_GetBind(engine_class, in_obj);

	if (TDOMBind_IsBlockingByDialog(bind, (slim_opaque)in_engine)) {
		TScriptEngine_WouldBlock(in_engine);
		return;
	}

	if (TDOMBind_IsReturnFromNewWindow(bind)) {
		target = (TBrowserPane *)TDOMBind_GetSetDialogUserData(bind, slim_nil);
		if (target) {
			ret = CEADOM_CreateDocumentObj(in_engine, bind, target, &new_doc);
			if (ret == SLIM_E_OK) {
				TScriptEngine_SetReturn_value(in_engine, &new_doc);
			} else if (ret == SLIM_E_NOMEM) {
				(*target->fBrowserWindow->fAWSInterface->fDeleteWindowProc)(target->fBrowserWindow->fAWSWindow);
			} else if (ret == SLIM_E_WOULDBLOCK) {
				return;
			} else {
				TScriptEngine_SetReturn_null(in_engine);
			}
		} else {
			TScriptEngine_SetReturn_null(in_engine);
		}
		TDOMBind_ClearReturnFromDialog(bind);
		return;
	}

	argc = TDOMArgs_Length(in_argv);
	if (argc < 1) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj,
				"window.openURL()");
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	if (!TDOMObj_GetPane(engine_class, in_obj, &src)) {
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}

	url = TDOMArgs_ToString(in_engine, in_argv, 0);
	if (url == slim_nil || TDOMString_Length(url) == 0) {
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}

	chset = TBrowserPane_InternalCharSet(src);
	err = slim_www_make_html_url_nocdata(TContent_URL(src->fContent),
			TDOMString_Lock(url), TDOMString_Length(url),
			chset, TBrowserPane_OriginalCharSet(src),
			&src->fClass->fBrowser->fURLSchemeInfoClass,
			&url_str, &chset);
	TDOMString_Unlock(url);
	if (err == SLIM_E_OK) {
		req_flag = (SLIM_CONTENT_CACHE_USEDEFAULT | SLIM_CONTENT_BY_SCRIPT);
		err = TContentRequest_I18NInitializeUS(&req,
				&src->fClass->fBrowser->fContentClass, req_flag, SLIM_CONTENT_METHOD_GET,
				TBrowserPane_URL(bind->fSelfPane), url_str, chset, slim_nil);
		TURLString_Delete(url_str);
	}
	if (err == SLIM_E_OK) {
		TScriptEngine_OpenWindow(in_engine, in_obj, bind, src, slim_nil, slim_nil, &req);
		TContentRequest_Finalize(&req);
	} else if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
	} else {
		TScriptEngine_SetReturn_null(in_engine);
	}
}

static void
CEADOM_Method_reload(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_int err;

	/* reload() */
	SLIM_ENTER(CEADOM_Method_reload);

	err = TScriptEngine_Reload(in_engine, in_obj, in_argv);
    if (err == SLIM_E_NOMEM) {
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_INVAL);

	/* reload does not set return value */
	TScriptEngine_SetReturn_void(in_engine);
}

static void
CEADOM_Method_replace(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	/* replace(string URL) */
	SLIM_ENTER(CEADOM_Method_replace);

    if (TDOMArgs_Length(in_argv) >= 1) {
		slim_int err;
		err = TScriptEngine_Replace(in_engine, in_obj, in_argv, slim_false /* DO NOT treat as blank */);
		if (err == SLIM_E_NOMEM || err == SLIM_E_WOULDBLOCK) {
			return;
		}
		SLIM_ASSERT(err == SLIM_E_OK);
	} else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj,
				"window.replace()");
	}

	/* replace does not set return value */
	TScriptEngine_SetReturn_void(in_engine);
}

static void
CEADOM_Method_requestFocus(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TBrowserPane *pane;
	TBrowserWindow *window;
	TScriptEngineClass *engine_class;
	slim_bool result = slim_false;

	/* requestFocus() : Boolean */
	SLIM_ENTER(CEADOM_Method_requestFocus);

	engine_class = TScriptEngine_Class(in_engine);

	if (TDOMObj_GetPane(engine_class, in_obj, &pane)) {
		window = pane->fBrowserWindow;

		TBrowserWindow_SetFocusX(window, pane, slim_pix_nil, 0, 0,
				SLIM_WINDOW_SETFOCUS_FLAG_SCROLLIN|SLIM_WINDOW_SETFOCUS_FLAG_VIEWSCROLL);
		result = (TBrowserWindow_FocusedPane(window) == pane);
	}
    TScriptEngine_SetReturn_boolean(in_engine, result);
}

static void
CEADOM_Method_setTimer(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMValue value;
	slim_int delay;
	
	/* setTimer(String function, Number delayInSeconds) : Number */
	SLIM_ENTER(CEADOM_Method_setTimer);
	
    if (TDOMArgs_Length(in_argv) >= 2) {
		TDOMArgs_GetItem(in_argv, 1, &value);
		if (TDOMValue_IsInt(&value)) {
			delay = TDOMValue_GetInt(&value);
			delay = (delay > SLIM_INT_MAX / 1000) ? SLIM_INT_MAX : delay * 1000; /* [sec] to [msec] */
			TDOMValue_SetInt(in_engine, &value, delay);
		//	TDOMArgs_SetItem(in_argv, 1, &value);
		}
		
		TScriptEngine_SetTimer(in_engine, in_obj, in_argv, slim_false /* one shot */);
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj,
			"window.setTimer()");
		TScriptEngine_SetReturn_void(in_engine);
	}
}

static void
CEADOM_Method_clearTimer(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	/* clearTimer(Number timerID) */
	SLIM_ENTER(CEADOM_Method_clearTimer);

	TScriptEngine_ClearTimer(in_engine, in_obj, in_argv);
}

static slim_bool
CEABrowserCommand_3PN_Subscription_Reply(TBrowser *in_browser, TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	TBrowserCommand_3PN_Subscription *cmd;

	cmd = (TBrowserCommand_3PN_Subscription *)in_cmd->u.User.fUserData;

	TDOMBind_GetSetDialogUserData(cmd->fBind, (slim_opaque *)&cmd->fResult);
	TDOMBind_ClearWaitForDialog(cmd->fBind);
	TDOMBind_SetReturnFromDialog(cmd->fBind);

	return slim_true;
}

static void
CEABrowserCommand_3PN_Subscription_Tidy(TBrowserCommand *in_cmd)
{
	TBrowserCommand_3PN_Subscription *cmd;

	cmd = (TBrowserCommand_3PN_Subscription *)in_cmd->u.User.fUserData;

	TURLString_Delete(cmd->fURL);
	TString_Delete(cmd->fName);
	TString_Delete(cmd->fType);

	slim_memory_free(cmd);

	in_cmd->u.User.fUserData = (slim_opaque)slim_nil;
}

static void
CEABrowserCommand_3PN_Subscription_Abort(TBrowserCommand *in_cmd)
{
	TBrowserCommand_3PN_Subscription *cmd;

	cmd = (TBrowserCommand_3PN_Subscription *)in_cmd->u.User.fUserData;

	TDOMBind_ClearWaitForDialog(cmd->fBind);
	TDOMBind_SetReturnFromDialog(cmd->fBind);
}


static slim_int
CEA_Post3PNCommand(TBrowser *in_browser, TScriptEngine in_engine, TDOMBind *in_bind, TBrowserPane *in_pane, TDOMString in_url, TDOMString in_name, slim_int in_period, TDOMString in_type)
{
	slim_int chset;
	slim_int err;
	TURLString src_url, url_str = slim_nil;
	TString type_str = slim_nil, name_str = slim_nil;
	slim_char *type_cs, *name_cs;
	TBrowserCommand_3PN_Subscription *cmd = slim_nil;

	/* url */
	chset = TBrowserPane_InternalCharSet(in_pane);
	src_url = TContent_URL(in_pane->fContent);
	err = slim_www_make_html_url_nocdata(src_url,
			TDOMString_Lock(in_url), TDOMString_Length(in_url),
			chset, TBrowserPane_OriginalCharSet(in_pane),
			&in_pane->fClass->fBrowser->fURLSchemeInfoClass,
			&url_str, &chset);
	TDOMString_Unlock(in_url);
	if (err != SLIM_E_OK) {
		return err;
	}
	if (!TURLString_IsHTTPS(url_str) || !TURLString_CompareUS(url_str, src_url, SLIM_URLSS_CMP_HOST)) {
		err = SLIM_E_INVAL;
		goto error_exit;
	}

	/* name */
	if (in_name == slim_nil) {
		name_str = String_NewCS(SLIM_T(""));
	} else {
		name_cs = TDOMString_Lock(in_name);
		name_str = String_NewCS(name_cs);
		TDOMString_Unlock(in_name);
	}
	if (name_str == slim_nil) {
		err = SLIM_E_NOMEM;
		goto error_exit;
	}

	/* type */
	if (in_type == slim_nil) {
		type_str = String_NewCS(SLIM_T(""));
	} else {
		type_cs = TDOMString_Lock(in_type);
		type_str = String_NewCS(type_cs);
		TDOMString_Unlock(in_type);
	}
	if (type_str == slim_nil) {
		err = SLIM_E_NOMEM;
		goto error_exit;
	}

	/* cmd */
	cmd = (TBrowserCommand_3PN_Subscription *)slim_memory_alloc(sizeof(TBrowserCommand_3PN_Subscription));
	if (cmd == slim_nil) {
		err = SLIM_E_NOMEM;
		goto error_exit;
	}

	cmd->fURL = url_str;
	cmd->fName = name_str;
	cmd->fType = type_str;
	cmd->fPeriod = in_period;
	cmd->fResult = slim_false;
	cmd->fEngine = in_engine;
	cmd->fBind  = in_bind;

	if (TBrowser_PostUserCommand(in_browser, SLIM_BRCOMMAND_3PN_QUERY_SUBSCRIPTION, 0, 
				CEABrowserCommand_3PN_Subscription_Abort, CEABrowserCommand_3PN_Subscription_Reply, 
				CEABrowserCommand_3PN_Subscription_Tidy, slim_nil, (slim_opaque)cmd)) {
		return SLIM_E_OK;
	}
	
	/* fail post command */
	err = SLIM_E_NOMEM;

error_exit:
	if (url_str != slim_nil) {
		TURLString_Delete(url_str);
	}
	if (name_str != slim_nil) {
		TString_Delete(name_str);
	}
	if (type_str != slim_nil) {
		TString_Delete(type_str);
	}
	if (cmd != slim_nil) {
		slim_memory_free(cmd);
	}

	return err;
}

static void
CEADOM_Method_subscribeToNotifications(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMBind *bind;
	TScriptEngineClass *engine_class;
	TBrowserPane *pane;
	TDOMString url, name, type;
	slim_int period;
	slim_bool result;

	/* subscribeToNotifications(String url, String name, Number period) : Boolean  [Req. 5.4.2.a] */
	/* subscribeToNotifications(String url, String name, Number period, String type) : Boolean [Req. 5.6.2.a]*/

	SLIM_ENTER(CEADOM_Method_subscribeToNotifications);

	engine_class = TScriptEngine_Class(in_engine);
	bind = TDOMObj_GetBind(engine_class, in_obj);

	/* blocking */
	if (TDOMBind_IsBlockingByDialog(bind, (slim_opaque)in_engine)) {
		TScriptEngine_WouldBlock(in_engine);
		return;
	}

	/* set result from 3PN */
	if (TDOMBind_IsReturnFrom3PN(bind)) {
		result = (slim_bool)TDOMBind_GetSetDialogUserData(bind, slim_nil);
		TScriptEngine_SetReturn_boolean(in_engine, result);
		TDOMBind_ClearReturnFromDialog(bind);
		return;
	}

	/* get pane */
	if (!TDOMObj_GetPane(engine_class, in_obj, &pane)) {
		TScriptEngine_SetReturn_boolean(in_engine, slim_false);
		return;
	}

	/* check&get args */
	if (TDOMArgs_Length(in_argv) < 3) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj,
				"window.subscribeToNotifications()");

		TScriptEngine_SetReturn_boolean(in_engine, slim_false);
		return;
	}

	url = TDOMArgs_ToString(in_engine, in_argv, 0);
	if (url == slim_nil || TDOMString_Length(url) == 0) {
		TScriptEngine_SetReturn_boolean(in_engine, slim_false);
		return;
	}

	name = TDOMArgs_ToString(in_engine, in_argv, 1);

	if (!TDOMArgs_ToNumber(in_engine, in_argv, 2, &period)) {
		TScriptEngine_SetReturn_boolean(in_engine, slim_false);
		return;
	}

	type = TDOMArgs_ToString(in_engine, in_argv, 3);

	switch (CEA_Post3PNCommand(TBrowserPane_Browser(pane), in_engine, bind, pane, url, name, period, type)) {
	case SLIM_E_OK:
		TDOMBind_SetWaitFor3PN(bind, (slim_opaque)in_engine);
		TScriptEngine_WouldBlock(in_engine);
		break;
	case SLIM_E_NOMEM:
		TScriptEngine_SetMemoryError(in_engine);
		break;
	case SLIM_E_INVAL:
	default:
		TScriptEngine_SetReturn_boolean(in_engine, slim_false);
		break;
	}
}
#endif /* SLIM_CONFIG_SUPPORT_FULL_CEA */

static slim_int
#ifdef SLIM_CONFIG_LOOM
CEADOM_GetKeyValue(TScriptEngine in_engine, TFixedString in_prop, TDOMValue *out_val)
#else
CEADOM_GetKeyValue(TFixedString in_prop, TDOMValue *out_val)
#endif
{
	TCEHTMLVKCode *code;
	slim_char *s;
	slim_int len;
	slim_int ret = SLIM_E_NOTFOUND;

	SLIM_ENTER(CEADOM_GetKeyValue);

	s = TFixedString_Lock(in_prop);
	len = TFixedString_Length(in_prop);
	code = CEHTMLVKCode_CaseFindSS(s, len);
	TFixedString_Unlock(in_prop);

	if (code != slim_nil) {
		if (out_val != slim_nil) {
#ifdef SLIM_CONFIG_LOOM
			if (!TDOMValue_SetInt(in_engine, out_val, code->fJSValue)) {
				return SLIM_E_NOMEM;
			}
#else /* SLIM_CONFIG_LOOM */
			TDOMValue_SetInt(out_val, code->fJSValue);
#endif /* SLIM_CONFIG_LOOM */
		}
		ret = SLIM_E_OK;
	}

	return ret;
}

#ifdef SLIM_CONFIG_SUPPORT_FULL_CEA
static slim_int
CEADOM_CalcPropValue(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, TCEADOMInfo *in_info, TBrowserPane *in_pane, TDOMValue *out_val)
{
	slim_int ret;

	SLIM_ENTER(CEADOM_CalcPropValue);
	SLIM_ASSERT(in_info->fType == CEA_DOM_TYPE_PROP);
	SLIM_ASSERT(out_val != slim_nil);

	switch(in_info->fBase.fID) {
	case SLIM_TKID_CEADOM_width:
	case SLIM_TKID_CEADOM_maxWidth:
		{
			/* readonly Number width
			 * readonly Number maxWidth */
			slim_int width;

			if (in_pane != slim_nil) {
				width = TPageLayout_ContentWidth(&in_pane->fPageLayout);
				TDOMValue_SetInt(in_engine, out_val, width);
			} else {
				*out_val = jsFValue_ValueOfNumberNaN();
			}
			ret = SLIM_E_OK;
		}
		break;
	case SLIM_TKID_CEADOM_height:
	case SLIM_TKID_CEADOM_maxHeight:
		{
			/* readonly Number height 
			 * readonly Number maxHeight */
			slim_int height;

			if (in_pane != slim_nil) {
				height = TPageLayout_ContentHeight(&in_pane->fPageLayout);
				TDOMValue_SetInt(in_engine, out_val, height);
			} else {
				*out_val = jsFValue_ValueOfNumberNaN();
			}
			ret = SLIM_E_OK;
		}
		break;
	case SLIM_TKID_CEADOM_version:
	case SLIM_TKID_CEADOM_subversionNr:
		{
			/* readonly String version
			 * readonly String subVersionNr */
			TDOMString str;
			
			if (in_info->fBase.fID == SLIM_TKID_CEADOM_version) {
				str = DOMString_NewCS(CEA_DOM_CEHTML_VERSION);
			} else {
				str = DOMString_NewCS(CEA_DOM_CEHTML_SUBVERSION);
			}
			if (str != slim_nil) {
				TDOMValue_SetNewDOMString(in_engine, out_val, str);
				ret = SLIM_E_OK;
			} else {
				TScriptEngine_SetMemoryError(in_engine);
				ret = SLIM_E_NOMEM;
			}
		}
		break;
	case SLIM_TKID_CEADOM_topmost:
		/* readonly window topmost */
		if (in_pane != slim_nil) {
			if (TDOMBind_CreateWindowObj(in_bind, in_engine, in_obj, out_val, 
						in_pane->fBrowserWindow->fRootPane, slim_false)) {
				ret = SLIM_E_OK;
			} else {
				ret = SLIM_E_NOMEM;
			}
		} else {
			TDOMValue_SetNull(out_val);
			ret = SLIM_E_OK;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		ret = SLIM_E_NOTFOUND;
		break;
	}

	return ret;
}
#endif /* SLIM_CONFIG_SUPPORT_FULL_CEA */

slim_int
CEADOM_SpecialProc(TScriptEngine self, TDOMObj in_obj, TFixedString in_prop, TDOMValue *out_val)
{
	TDOMBind *engine_bind;
	TBrowserPane *self_pane;
	slim_bool is_cehtml = slim_false;
	slim_bool is_operated = slim_false;
	slim_int ret = SLIM_E_NOTFOUND;
#ifdef SLIM_CONFIG_SUPPORT_FULL_CEA
	TBrowserPane *pane;
	TDOMBind *bind;
	TScriptEngineClass *engine_class;
	TCEADOMInfo *info;
	slim_char *str;
	slim_int len;
	slim_int iftype;
	TDOMObj obj = slim_nil;
	slim_pix window_pix;
#endif

	engine_bind = TScriptEngine_GetBind(self);
	self_pane = engine_bind->fSelfPane;
	if (self_pane->fContent != slim_nil) {
		is_cehtml = CEHTMLUtil_IsCEHTMLContent(self_pane->fContent, TBrowserPane_PageOutline(self_pane));
	}
	if (!is_cehtml) {
		return SLIM_E_NOTFOUND;
	}

#ifdef SLIM_CONFIG_SUPPORT_FULL_CEA
	engine_class = TScriptEngine_Class(self);
	bind = TDOMObj_GetBind(engine_class, in_obj);
	iftype = TDOMObj_GetInterface(engine_class, in_obj);

	if (iftype == SLIM_DOM0_IF_Window) {
		str = TFixedString_Lock(in_prop);
		len = TFixedString_Length(in_prop);
		info = CEADOMInfo_CaseFindSS(str, len);
		TFixedString_Unlock(in_prop);
		if (info != slim_nil) {
			switch (info->fType) {
			case CEA_DOM_TYPE_METHOD:
#ifndef STB_PATCHES_ST20
				SLIM_ASSERT(slim_cs_streq_cs(CEADOMInfo_GetItemName(info->fBase.fID), 
							cCEADOMMethodProcInfo[info->fBase.fID].fFuncName));
				SLIM_DP(("%s",cCEADOMMethodProcInfo[info->fBase.fID].fFuncName ));
#else
				SLIM_ASSERT(slim_cs_streq_cs((slim_char *)CEADOMInfo_GetItemName(info->fBase.fID), 
							(slim_char *)cCEADOMMethodProcInfo[info->fBase.fID].fFuncName));
				SLIM_DP(("%s", (slim_char *)cCEADOMMethodProcInfo[info->fBase.fID].fFuncName ));
#endif

				window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
				obj = DOMBind_NewMethodBind(self, bind->fClass, window_pix, iftype, TDOMObj_Nil, 
						(TDOMMethodProcInfo*)&cCEADOMMethodProcInfo[info->fBase.fID], (slim_opaque)slim_nil);
				if (out_val != slim_nil) {
					TDOMValue_SetObj(out_val, engine_class, obj);
				}
				if (obj == slim_nil) {
					TScriptEngine_SetMemoryError(self);
					ret = SLIM_E_NOMEM;
				} else {
					ret= SLIM_E_OK;
				}
				break;
			case CEA_DOM_TYPE_PROP:
				if (out_val != slim_nil) {
					TDOMObj_GetPane(engine_class, in_obj, &pane);
					ret = CEADOM_CalcPropValue(self, bind, in_obj, info, pane, out_val);
				} else {
					ret = SLIM_E_OK;
				}
				break;
			default:
				SLIM_ASSERT(slim_false);
				ret = SLIM_E_NOTFOUND;
				break;
			}
			is_operated = slim_true;
		}
	}
#endif /* SLIM_CONFIG_SUPPORT_FULL_CEA */

	if (!is_operated) {
#ifdef SLIM_CONFIG_LOOM
		ret = CEADOM_GetKeyValue(self, in_prop, out_val);
#else /* SLIM_CONFIG_LOOM */
		ret = CEADOM_GetKeyValue(in_prop, out_val);
#endif /* SLIM_CONFIG_LOOM */
	}

	return ret;
}

