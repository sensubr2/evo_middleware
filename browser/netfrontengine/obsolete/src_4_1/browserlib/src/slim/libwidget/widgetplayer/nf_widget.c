/*
	nf_widget.c
	Copyright(c) 2007-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file  nf_widget.c
 */

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_WIDGET
#include <slim/widget/widgetplayer/widget/widget.h>
#include <slim/private/widget/widgetplayer/widget/widget.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>

#ifdef SLIM_CONFIG_USE_WIDGET_LOG
#ifdef SLIM_CONFIG_USE_APPLOG
#include <slim/widget/widgetplayer/widget/widgetlog.h>
#endif /* SLIM_CONFIG_USE_APPLOG */
#endif /* SLIM_CONFIG_USE_WIDGET_LOG */

#ifdef SLIM_CONFIG_USE_BONDI
#include <slim/private/widget/widgetplayer/bondi/bondi.h>
#endif /* SLIM_CONFIG_USE_BONDI */
#ifdef SLIM_CONFIG_USE_JIL_SILVER
#include <slim/private/widget/widgetplayer/jil/jil.h>
#endif /* SLIM_CONFIG_USE_JIL_SILVER */
#include <slim/libnf.h>

#define TWidget_Lock(self)		((iTWidget *)slim_handle_lock((slim_handle)(self)))
#define TWidget_Unlock(self)	(slim_handle_unlock((slim_handle)(self)))
#define TWidget_Locate(self)	((iTWidget *)slim_handle_locate((slim_handle)(self)))
#define TWidget_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

#define SLIM_WIDGET_FILE_INDEX (SLIM_T("index.html"))
#define SLIM_WIDGET_FILE_INDEX_LEN (10)
#define SLIM_WIDGET_FILE_LANDSCAPE (SLIM_T("landscape.html"))
#define SLIM_WIDGET_FILE_LANDSCAPE_LEN (14)

static slim_int TBrowser_WidgetWindowProgress(TBrowser *self, TBrowserWindow *in_window);
static slim_int BrowserCommandHandler_WidgetHandleCommand(TBrowserCommandHandler *in_handler,
														  TBrowserCommand *in_cmd, TBrowserReply *in_reply);
static slim_bool Browser_WidgetIsRelatedCommand(TBrowserCommand *in_cmd, slim_opaque in_aux);

TWidgetClass *
TBrowser_WidgetClass(TBrowser *self)
{
	slim_pix pix;
	TBRLocalParam_Widget *param_widget;
	TWidgetClass *widget_class;

	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_WIDGET);
	SLIM_ASSERT(pix != slim_pix_nil);
	if (pix == slim_pix_nil) {
		/* for safety */
		SLIM_WIDGET_DEBUG_PLAYER_ERROR0("TBrowser_WidgetClass", "TBrowser_WidgetInitialize() must be called");
		return slim_nil;
	}

	param_widget = TBrowser_LocateLocalParam(self, pix);
	widget_class = param_widget->fWidgetClass;
	TBrowser_UnlocateLocalParam(self, pix);
	SLIM_ASSERT(widget_class != slim_nil);

	return widget_class;
}

TJSContext
TBrowserPane_JSContext(TBrowserPane *in_pane)
{
	TPageDepot *depot;
	TPageDepotScriptEngine *script_engine;

	depot = TBrowserPane_PageDepot(in_pane);
	if (depot == slim_nil) {
		return slim_nil;
	}

	script_engine = TPageDepot_FindScriptEngine(depot, SLIM_MIME_TEXT_JAVASCRIPT, slim_false);
	if (script_engine == slim_nil) {
		return slim_nil;
	}

	return (TJSContext)script_engine->fContext;
}

#ifdef SLIM_CONFIG_USE_WIDGET_UPDATE
static TWidgetUpdateChecker *
TBrowser_WidgetUpdate_GetUpdateChecker(TBrowser *self)
{
	slim_pix pix;
	TBRLocalParam_Widget *param_widget;
	TWidgetUpdateChecker *checker;

	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_WIDGET);
	SLIM_ASSERT(pix != slim_pix_nil);
	if (pix == slim_pix_nil) {
		/* for safety */
		return slim_nil;
	}

	param_widget = TBrowser_LocateLocalParam(self, pix);
	checker = param_widget->fUpdateChecker;
	TBrowser_UnlocateLocalParam(self, pix);
	SLIM_ASSERT(checker != slim_nil);

	return checker;
}
#endif /* SLIM_CONFIG_USE_WIDGET_UPDATE */

TWidget
TBrowserWindow_Widget(TBrowserWindow *self)
{
	slim_pix widget_pix;
	TBRLocalParam_WidgetWindow *param_widgetwindow;
	TWidget widget;

	widget_pix = TBrowserWindow_FindLocalParam(self, SLIM_BRLCPRM_WIDGETWINDOW);
	if (widget_pix == slim_pix_nil) {
		SLIM_WIDGET_DEBUG_PLAYER_ERROR0("TBrowserWindow_Widget", "TBrowser_WidgetInitialize() must be called");
		return slim_nil;
	}
	param_widgetwindow = TBrowser_LocateLocalParam(self->fApp, widget_pix);
	widget = param_widgetwindow->fWidget;
	TBrowser_UnlocateLocalParam(self->fApp, widget_pix);
	return widget;
}

static slim_int
TWidget_EngineVersion(TWidget self)
{
	slim_int version;
	iTWidgetContent *iwidget_content;
	iwidget_content = TWidgetContent_Lock(TWidget_WidgetContent(self));
	version = iwidget_content->fConfigXMLInfo.fEngineVersion;
	TWidgetContent_Unlock(TWidget_WidgetContent(self));
	return version;
}

SLIM_API slim_int
TBrowser_WidgetWindowEngineVersion(TBrowser *self, TBrowserWindow *in_window, slim_int *out_engine_version)
{
	TWidget widget;
	widget = TBrowserWindow_Widget(in_window);
	if (widget == slim_nil) {
		return SLIM_E_GENERIC;
	}
	*out_engine_version = TWidget_EngineVersion(widget);
	return SLIM_E_OK;
}

static slim_bool
JSBind_Widget_NewContext(TPageDepotScriptEngine *self, TPageOutline *in_outline,
	TContentParserStore *in_parser_store, TBrowserPane *in_pane)
{
	slim_bool ok;
	TBrowser *browser;
	TBrowserWindow *window;
	TWidgetClass *widget_class;
	TWidget widget;
	TURLString url;

	browser = self->fClass->fBrowser;
	window = TBrowserPane_BrowserWindow(in_pane);

	widget_class = TBrowser_WidgetClass(browser);
	SLIM_ASSERT(widget_class != slim_nil);
	if (widget_class == slim_nil) {
		/* for safety */
		SLIM_WIDGET_DEBUG_PLAYER_ERROR0("JSBind_Widget_NewContext", "TBrowser_WidgetInitialize() must be called");
		return slim_false;
	}

	ok = (*widget_class->fOriginalNewContextProc)(self, in_outline, in_parser_store, in_pane);
	if (!ok) {
		SLIM_WIDGET_DEBUG_PLAYER_ERROR0("JSBind_Widget_NewContext", "fail to create a JS context");
		return slim_false;
	}
	if (TBrowserWindow_WindowType(window) != SLIM_BRWIN_TYPE_WIDGET) {
		return slim_true;
	}

	widget = TBrowserWindow_Widget(window);
	if (widget == slim_nil) {
		/*
		 * "widget == slim_nil" means that no widget content has been loaded to the browser window.
		 * In this case, DOM Widget object must not be added to the DOM Window object.
		 */
		SLIM_WIDGET_DEBUG_PLAYER_WARN0("JSBind_Widget_NewContext", "An external content is loaded into the browser window");
		return slim_true;
	}

	url = TBrowserPane_URL(in_pane);
	if (!TWidget_IsWidgetURL(widget, url)) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("JSBind_Widget_NewContext", "An external content is loaded into the browser pane");
		return slim_true;
	}

#ifdef SLIM_CONFIG_USE_JS_CUSTOM
	if (!TJSCustomClass_NewContext(&widget_class->fJSCustomClass, self)) {
		SLIM_WIDGET_DEBUG_PLAYER_ERROR0("JSBind_Widget_NewContext", "fail to create a JSCustom context object");
		return slim_false;
	}
#endif /* SLIM_CONFIG_USE_JS_CUSTOM */

	SLIM_WIDGET_DEBUG_PLAYER_INFO0("JSBind_Widget_NewContext", "A JS context is created with a JS widget object");

	return slim_true;
}

static void
JSBind_Widget_DeleteContext(TPageDepotScriptEngine *self)
{
	TBrowser *browser;
	TWidgetClass *widget_class;
	TWidget widget;
	TBrowserWindow *window;

	browser = self->fClass->fBrowser;

	widget_class = TBrowser_WidgetClass(browser);
	SLIM_ASSERT(widget_class != slim_nil);
	if (widget_class == slim_nil) {
		/* for safety */
		return;
	}
	window = self->fDOMBind.fSelfPane->fBrowserWindow;
	if (TBrowserWindow_WindowType(window) != SLIM_BRWIN_TYPE_WIDGET) {
		goto end;
	}

	widget = TBrowserWindow_Widget(window);
	if (widget == slim_nil) {
		/*
		 * "widget == slim_nil" means that no widget content has been loaded to the browser window.
		 * In this case, DOM Widget object must not be added to the DOM Window object.
		 */
		SLIM_WIDGET_DEBUG_PLAYER_WARN0("JSBind_Widget_DeleteContext", "An external content is loaded into the browser window");
		goto end;
	}

	SLIM_ASSERT(TBrowserPane_URL(self->fDOMBind.fSelfPane) != slim_nil);
	if (!TWidget_IsWidgetURL(widget, TBrowserPane_URL(self->fDOMBind.fSelfPane))) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("JSBind_Widget_DeleteContext", "An external content is loaded into the browser pane");
		goto end;
	}
	 
#ifdef SLIM_CONFIG_USE_JS_CUSTOM
	TJSCustomClass_DeleteContext(&widget_class->fJSCustomClass, self);
#endif /* SLIM_CONFIG_USE_JS_CUSTOM */
end:
	(*widget_class->fOriginalDeleteContextProc)(self);
}


/* network access control */

enum {
	SLIM_WIDGET_HANDLE_URL_IGNORE,
	SLIM_WIDGET_HANDLE_URL_ALLOW,
	SLIM_WIDGET_HANDLE_URL_CONFIRM,
	SLIM_WIDGET_HANDLE_URL_OPENURL
};

static slim_int
TBrowser_WidgetHandleWidgetURL(TBrowser *self, TBrowserPane *in_pane, TContentRequest *in_req)
{
	TBrowserWindow *window;
	TWidget widget;
	TURLString url;

	window = TBrowserPane_BrowserWindow(in_pane);
	widget = TBrowserWindow_Widget(window);
	url = TContentRequest_URL(in_req);

	if (!TWidget_IsWidgetURL(widget, url)) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetHandleWidgetURL", "IGNORE: URI is not the widget URI");
		return SLIM_WIDGET_HANDLE_URL_IGNORE;
	}

	/* client pull is not allow */
	if (TContentRequest_By(in_req) & SLIM_CONTENT_BY_REFRESH) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetHandleWidgetURL", "IGNORE: Client Pull");
		return SLIM_WIDGET_HANDLE_URL_IGNORE;
	}

	/* fragment jump */
	if (TContentRequest_IsFragmentJump(in_req)) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetHandleWidgetURL", "ALLOW: Fragment Jump");
		return SLIM_WIDGET_HANDLE_URL_ALLOW;
	}

	/* form submit */
	if (TContentRequest_IsFormSubmit(in_req)) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetHandleWidgetURL", "IGNORE: Submitting form");
		return SLIM_WIDGET_HANDLE_URL_IGNORE;
	}

	/* anchor click, location.href, HTMLIFrameElement.src or HTMLFrameElement.src */
	SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetHandleWidgetURL", "ALLOW");
	return SLIM_WIDGET_HANDLE_URL_ALLOW;
}

static slim_int
TBrowser_WidgetHandleHTTPURL(TBrowser *self, TBrowserPane *in_pane, TContentRequest *in_req)
{
	slim_bool target_is_root;
	TBrowserWindow *window;
	TURLString url;

	window = TBrowserPane_BrowserWindow(in_pane);
	url = TContentRequest_URL(in_req);

	target_is_root = (in_pane == TBrowserWindow_RootPane(window));

	/* client pull is not allow */
	if (TContentRequest_By(in_req) & SLIM_CONTENT_BY_REFRESH) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetHandleHTTPURL", "IGNORE: Client Pull");
		return SLIM_WIDGET_HANDLE_URL_IGNORE;
	}

	/* fragment jump */
	if (TContentRequest_IsFragmentJump(in_req)) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetHandleHTTPURL", "ALLOW: Fragment Jump");
		return SLIM_WIDGET_HANDLE_URL_ALLOW;
	}

	/* form submit */
	if (TContentRequest_IsFormSubmit(in_req)) {
		if (target_is_root) {
			SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetHandleHTTPURL", "IGNORE: Submitting form on the root pane");
			return SLIM_WIDGET_HANDLE_URL_IGNORE;
		}
		if (TBrowser_WidgetAccessibleURL(self, window, url)) {
			SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetHandleHTTPURL", "CONFIRM: Submitting form");
			return SLIM_WIDGET_HANDLE_URL_CONFIRM;
		}
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetHandleHTTPURL", "IGNORE: Submitting form to unaccessible URIs");
		return SLIM_WIDGET_HANDLE_URL_IGNORE;
	}

	/* anchor click, location.href, HTMLIFrameElement.src or HTMLFrameElement.src */
	if (target_is_root) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetHandleHTTPURL", "OPENURL");
		return SLIM_WIDGET_HANDLE_URL_OPENURL;
	}
	if (TBrowser_WidgetAccessibleURL(self, window, url)) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetHandleHTTPURL", "CONFIRM: Page transition");
		return SLIM_WIDGET_HANDLE_URL_CONFIRM;
	}
	SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetHandleHTTPURL", "IGNORE: Page transition to unaccessible URIs");
	return SLIM_WIDGET_HANDLE_URL_IGNORE;
}

static slim_int
TBrowser_WidgetHandleFileURL(TBrowser *self, TBrowserPane *in_pane, TContentRequest *in_req)
{
	slim_int permission;
	TBrowserWindow *window;
	TWidget widget;

	window = TBrowserPane_BrowserWindow(in_pane);
	widget = TBrowserWindow_Widget(window);

	/* client pull is not allow */
	if (TContentRequest_By(in_req) & SLIM_CONTENT_BY_REFRESH) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetHandleFileURL", "IGNORE: Client Pull");
		return SLIM_WIDGET_HANDLE_URL_IGNORE;
	}

	if (TContentRequest_IsFragmentJump(in_req)) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetHandleFileURL", "ALLOW: Fragment Jump");
		return SLIM_WIDGET_HANDLE_URL_ALLOW;
	}

	if (TBrowserWindow_RootPane(window) == in_pane) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetHandleFileURL", "IGNORE: Page transition on the root pane");
		return SLIM_WIDGET_HANDLE_URL_IGNORE;
	}

	permission = TWidget_CheckSchemePermission(widget);
	if (permission == SLIM_WIDGET_SECURITYPOLICY_PERMISSION_ALLOW) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetHandleFileURL", "ALLOW");
		return SLIM_WIDGET_HANDLE_URL_ALLOW;
	}

	SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetHandleFileURL", "IGNORE: File access is not allow");
	return SLIM_WIDGET_HANDLE_URL_IGNORE;
}

static slim_int
TBrowser_WidgetHandleJavaScriptURL(TBrowser *self, TBrowserPane *in_pane, TContentRequest *in_req)
{
	/* client pull is not allow */
	if (TContentRequest_By(in_req) & SLIM_CONTENT_BY_REFRESH) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetHandleJavaScriptURL", "IGNORE: Client Pull");
		return SLIM_WIDGET_HANDLE_URL_IGNORE;
	}

	SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetHandleJavaScriptURL", "ALLOW");
	return SLIM_WIDGET_HANDLE_URL_ALLOW;
}

static slim_int
TBrowser_WidgetHandlePictURL(TBrowser *self, TBrowserPane *in_pane, TContentRequest *in_req)
{
	TBrowserWindow *window;

	window = TBrowserPane_BrowserWindow(in_pane);

	/* client pull is not allow */
	if (TContentRequest_By(in_req) & SLIM_CONTENT_BY_REFRESH) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetHandlePictURL", "IGNORE: Client Pull");
		return SLIM_WIDGET_HANDLE_URL_IGNORE;
	}

	if (TBrowserWindow_RootPane(window) == in_pane) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetHandlePictURL", "Page transition on the root pane");
		return SLIM_WIDGET_HANDLE_URL_IGNORE;
	}

	SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetHandlePictURL", "ALLOW");
	return SLIM_WIDGET_HANDLE_URL_ALLOW;
}

static slim_int
TBrowser_WidgetHandleDataURL(TBrowser *self, TBrowserPane *in_pane, TContentRequest *in_req)
{
	TBrowserWindow *window;

	window = TBrowserPane_BrowserWindow(in_pane);

	/* client pull is not allow */
	if (TContentRequest_By(in_req) & SLIM_CONTENT_BY_REFRESH) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetHandleDataURL", "IGNORE: Client Pull");
		return SLIM_WIDGET_HANDLE_URL_IGNORE;
	}

	if (TBrowserWindow_RootPane(window) == in_pane) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetHandleDataURL", "IGNORE: Page transition on the root pane");
		return SLIM_WIDGET_HANDLE_URL_IGNORE;
	}

	SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetHandleDataURL", "ALLOW");
	return SLIM_WIDGET_HANDLE_URL_ALLOW;
}

static slim_int
TBrowser_WidgetHandleUnknownURL(TBrowser *self, TBrowserPane *in_pane, TContentRequest *in_req)
{
	slim_bool target_is_root;
	TBrowserWindow *window;

	if (TContentRequest_By(in_req) & SLIM_CONTENT_BY_REFRESH || TContentRequest_IsFormSubmit(in_req)) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetHandleUnknownURL", "IGNORE: Client Pull or Submitting form");
		return SLIM_WIDGET_HANDLE_URL_IGNORE;
	}

	window = TBrowserPane_BrowserWindow(in_pane);
	target_is_root = (in_pane == TBrowserWindow_RootPane(window));
	if (!target_is_root) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetHandleUnknownURL", "IGNORE: Page transition on the child pane");
		return SLIM_WIDGET_HANDLE_URL_IGNORE;
	}

	SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetHandleUnknownURL", "OPENURL");
	return SLIM_WIDGET_HANDLE_URL_OPENURL;
}

static slim_bool
TBrowser_WidgetOpenURL(TBrowser *self, TBrowserWindow *in_window, TContentRequest *in_req)
{
	slim_char *url_str;
	slim_int url_len, url_charset, mode, result;
	TString url;
	TWidgetClass *widget_class;

	widget_class = TBrowser_WidgetClass(self);
	SLIM_ASSERT(widget_class != slim_nil);

	url_charset = TContentRequest_URLCharSet(in_req);
	if (self->fURLSchemeInfoClass.fFlag & SLIM_URLSCHEMEINFO_FLAG_USE_IDN) {
		mode = SLIM_URL_READABLE_DEFAULT_IDN;
	} else {
		mode = SLIM_URL_READABLE_DEFAULT_NOIDN;
	}
	result = TContentRequest_MakeURLReadableString(in_req, url_charset, mode, &url);
	if (result != SLIM_E_OK) {
		return slim_false;
	}
	url_str = TString_Lock(url);
	url_len = TString_Length(url);
	(*widget_class->fInitInfo.fOpenURLProc)(self, in_window, url_str, url_len, url_charset,
		widget_class->fInitInfo.fUserData);
	TString_Unlock(url);
	TString_Delete(url);

	return slim_true;
}

SLIM_API slim_int
TBrowser_WidgetHandleSetLocation(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	slim_bool do_reply, ok;
	slim_int url_scheme_id;
	slim_int result;
	TContentRequest *req;
	TBrowserPane *pane;
	TBrowserWindow *window;
	TURLString url;
	TWidget widget;
	TWidgetClass *widget_class;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	slim_int policy;
	slim_bool is_widget_scheme;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	req = &in_cmd->u.SetLocation.fContentRequest;
	url = TContentRequest_URL(req);

	pane = in_cmd->u.SetLocation.fBrowserPane;
	window = TBrowserPane_BrowserWindow(pane);

	widget = TBrowserWindow_Widget(window);
	widget_class = TBrowser_WidgetClass(self);

	if (widget == slim_nil || widget_class == slim_nil) {
		SLIM_WIDGET_DEBUG_PLAYER_WARN0("TBrowser_WidgetHandleSetLocation", "It is not a widget window");
		return SLIM_E_GENERIC;
	}

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	is_widget_scheme = slim_false;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	url_scheme_id = URLSchemeInfo_URLSchemeID(&self->fURLSchemeInfoClass, url);
	switch (url_scheme_id) {
	case SLIM_URL_SCHEME_WIDGET:
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
		is_widget_scheme = slim_true;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
		result = TBrowser_WidgetHandleWidgetURL(self, pane, req);
		break;
	case SLIM_URL_SCHEME_HTTP:
	case SLIM_URL_SCHEME_HTTPS:
		result = TBrowser_WidgetHandleHTTPURL(self, pane, req);
		break;
	case SLIM_URL_SCHEME_FILEP:
		result = TBrowser_WidgetHandleFileURL(self, pane, req);
		break;
	case SLIM_URL_SCHEME_JAVASCRIPT:
		result = TBrowser_WidgetHandleJavaScriptURL(self, pane, req);
		break;
	case SLIM_URL_SCHEME_PICTP:
		result = TBrowser_WidgetHandlePictURL(self, pane, req);
		break;
	case SLIM_URL_SCHEME_DATAP:
		result = TBrowser_WidgetHandleDataURL(self, pane, req);
		break;
	default:
		result = TBrowser_WidgetHandleUnknownURL(self, pane, req);
		break;
	}

	ok = slim_true;
	switch (result) {
	case SLIM_WIDGET_HANDLE_URL_IGNORE:
		in_reply->uSetLocation.fDoRequestContent = slim_false;
		do_reply = slim_true;
		break;
	case SLIM_WIDGET_HANDLE_URL_ALLOW:
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
		if (is_widget_scheme) {
			policy = SLIM_BONDI_SECURITYPOLICY_PERMIT;
		} else {
			result = TWidget_CheckSecurityPolicyByNetaccess(widget, url, SLIM_CONTENT_METHOD_GET, slim_nil, &policy);
			if (result != SLIM_E_OK) {
				return result;
			}
		}
		if (policy != SLIM_BONDI_SECURITYPOLICY_PERMIT) {
			in_reply->uSetLocation.fDoRequestContent = slim_false;
			do_reply = slim_true;
			break;
		}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
		in_reply->uSetLocation.fDoRequestContent = slim_true;
		do_reply = slim_true;
		break;
	case SLIM_WIDGET_HANDLE_URL_CONFIRM:
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
		if (is_widget_scheme) {
			policy = SLIM_BONDI_SECURITYPOLICY_PERMIT;
		} else {
			result = TWidget_CheckSecurityPolicyByNetaccess(widget, url, SLIM_CONTENT_METHOD_GET, slim_nil, &policy);
			if (result != SLIM_E_OK) {
				return result;
			}
		}
		if (policy != SLIM_BONDI_SECURITYPOLICY_PERMIT) {
			in_reply->uSetLocation.fDoRequestContent = slim_false;
			do_reply = slim_true;
			break;
		}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
		do_reply = slim_false;
		break;
	case SLIM_WIDGET_HANDLE_URL_OPENURL:
		ok = TBrowser_WidgetOpenURL(self, window, req);
		in_reply->uSetLocation.fDoRequestContent = slim_false;
		do_reply = slim_true;
		break;
	default:
		SLIM_ASSERT(slim_false);
		do_reply = slim_false;
		break;
	}

	if (do_reply) {
		SLIM_WIDGET_DEBUG_PLAYER_WARN0("TBrowser_WidgetHandleSetLocation", "Reply to command");
		TBrowser_ReplyToCommand(self, in_cmd, in_reply);
	}

	if (ok) {
		return SLIM_E_OK;
	} else {
		return SLIM_E_GENERIC;
	}
}

SLIM_API slim_int
TBrowser_WidgetHandleOpenWindow(TBrowser *self, TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
	TBrowserWindow *window;
	TWidget widget;
	slim_bool ok = slim_true;

	window = TBrowserPane_BrowserWindow(in_cmd->u.OpenWindow.fSrcPane);
	widget = TBrowserWindow_Widget(window);

	if (in_cmd->u.OpenWindow.fBy == SLIM_BRWCMD_OPEN_WINDOW_BY_ANCHOR &&
		in_cmd->u.OpenWindow.fSrcPane != slim_nil && in_cmd->u.OpenWindow.fWithRequest &&
		!TWidget_IsWidgetURL(widget, TContentRequest_URL(&in_cmd->u.OpenWindow.fContentRequest))) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetHandleOpenWindow", "OpenURL");
		ok = TBrowser_WidgetOpenURL(self, window, &in_cmd->u.OpenWindow.fContentRequest);
	}

	SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetHandleOpenWindow", "Reply to command: Cancel");
	in_reply->uOpenWindow.fDoRequestContent = slim_false;
	TBrowser_ReplyToCommand(self, in_cmd, in_reply);
	if (ok) {
		return SLIM_E_OK;
	} else {
		return SLIM_E_NOMEM;
	}
}

static slim_int
TBrowser_WidgetCheckInclusionURL(TBrowser *self, TBrowserPane *in_pane, TURLString in_url,
	slim_int in_incl_type)
{
	slim_int result;
	slim_int url_scheme_id;
	slim_int permission;
	TBrowserWindow *window;
	TWidgetClass *widget_class;
	TWidget widget;

	window = TBrowserPane_BrowserWindow(in_pane);
	widget_class = TBrowser_WidgetClass(self);
	widget = TBrowserWindow_Widget(window);

	if (widget_class == slim_nil || widget == slim_nil) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetCheckInclusionURL", "CONFIRM: normal browser window");
		return SLIM_WIDGET_HANDLE_URL_CONFIRM;
	}

	url_scheme_id = URLSchemeInfo_URLSchemeID(&self->fURLSchemeInfoClass, in_url);
	switch (url_scheme_id) {
	case SLIM_URL_SCHEME_WIDGET:
		if (TWidget_IsWidgetURL(widget, in_url)) {
			SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetCheckInclusionURL", "ALLOW: valid widget URI");
			result = SLIM_WIDGET_HANDLE_URL_ALLOW;
		} else {
			SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetCheckInclusionURL", "IGNORE: invalid widget URI");
			result = SLIM_WIDGET_HANDLE_URL_IGNORE;
		}
		break;
	case SLIM_URL_SCHEME_HTTP:
	case SLIM_URL_SCHEME_HTTPS:
		if (TBrowser_WidgetAccessibleURL(self, window, in_url)) {
			SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetCheckInclusionURL", "CONFIRM: Accessible http/https URI");
			result = SLIM_WIDGET_HANDLE_URL_CONFIRM;
		} else {
			SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetCheckInclusionURL", "IGNORE: Not accessible http/https URI");
			result = SLIM_WIDGET_HANDLE_URL_IGNORE;
		}
		break;
	case SLIM_URL_SCHEME_FILEP:
		permission = TWidget_CheckSchemePermission(widget);
		if (permission == SLIM_WIDGET_SECURITYPOLICY_PERMISSION_ALLOW) {
			SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetCheckInclusionURL", "ALLOW: file URI");
			result = SLIM_WIDGET_HANDLE_URL_ALLOW;
		} else {
			SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetCheckInclusionURL", "IGNORE: file URI");
			result = SLIM_WIDGET_HANDLE_URL_IGNORE;
		}
		break;
	case SLIM_URL_SCHEME_PICTP:
	case SLIM_URL_SCHEME_DATAP:
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetCheckInclusionURL", "ALLOW: pict/data URI");
		result = SLIM_WIDGET_HANDLE_URL_ALLOW;
		break;
	default:
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetCheckInclusionURL", "IGNORE: unknown URI");
		result = SLIM_WIDGET_HANDLE_URL_IGNORE;
		break;
	}

	return result;
}

static slim_int
TBrowser_WidgetOpenInclusion(TBrowser *self, TPageDepot *in_depot, TContentRequest *in_req,
	slim_int in_incl_type, slim_int in_mimetype, slim_pix in_pix, TContent *out_content)
{
	TWidgetClass *widget_class;

	widget_class = TBrowser_WidgetClass(self);
	if (widget_class == slim_nil) {
		SLIM_WIDGET_DEBUG_PLAYER_WARN0("TBrowser_WidgetOpenInclusion", "NOTFOUND: TBrowser_WidgetInitialize() must be called");
		return SLIM_E_NOTFOUND;
	}

	if (widget_class->fOriginalOpenInclusion != slim_nil) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetOpenInclusion", "Call original callback function");
		return (*widget_class->fOriginalOpenInclusion)(in_depot, in_req, in_incl_type, in_mimetype,
			in_pix, out_content);
	}

	SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetOpenInclusion", "Call Content_Open()");
	return Content_Open(&self->fContentClass, in_req, out_content);
}

static slim_int
TBrowser_WidgetPrepareOpenElement(TBrowser *self, THTMLPageMaker *in_pmaker, slim_pix in_pix,
	THTMLBox *in_box)
{
	TWidgetClass *widget_class;

	widget_class = TBrowser_WidgetClass(self);
	if (widget_class == slim_nil) {
		SLIM_ASSERT(slim_false);
		return SLIM_E_OK;
	}

	if (widget_class->fOriginalPrepareOpenElement != slim_nil) {
		return (*widget_class->fOriginalPrepareOpenElement)(in_pmaker, in_pix, in_box);
	}

	return THTMLPageMaker_PrepareOpenElement(in_pmaker, in_pix, in_box);
}

static slim_int
TPageDepot_WidgetOpenInclusion(TPageDepot *self, TContentRequest *in_req, slim_int in_incl_type,
	slim_int in_mimetype, slim_pix in_pix, TContent *out_content)
{
	slim_int result;
	TBrowser *browser;
	TBrowserPane *pane;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	TWidget widget;
	slim_int policy;
	slim_int url_scheme_id;
	slim_bool is_widget_scheme;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	TWidgetClass *widget_class;

	browser = TPageDepot_Browser(self);
	pane = TPageDepot_Pane(self);

	widget_class = TBrowser_WidgetClass(browser);
	if (widget_class == slim_nil) {
		SLIM_WIDGET_DEBUG_PLAYER_WARN0("TPageDepot_WidgetOpenInclusion", "NOTFOUND: TBrowser_WidgetInitialize() must be called");
		return SLIM_E_NOTFOUND;
	}

	if (TBrowserWindow_WindowType(pane->fBrowserWindow) != SLIM_BRWIN_TYPE_WIDGET) {
		return TBrowser_WidgetOpenInclusion(browser, self, in_req, in_incl_type, in_mimetype, in_pix, out_content);
	}
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	widget = TBrowserWindow_Widget(pane->fBrowserWindow);
	url_scheme_id = URLSchemeInfo_URLSchemeID(&browser->fURLSchemeInfoClass, TContentRequest_URL(in_req));
	if (url_scheme_id == SLIM_URL_SCHEME_WIDGET) {
		is_widget_scheme = slim_true;
	} else {
		is_widget_scheme = slim_false;
	}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	result = TBrowser_WidgetCheckInclusionURL(browser, pane, TContentRequest_URL(in_req),
		in_incl_type);
	switch (result) {
	case SLIM_WIDGET_HANDLE_URL_IGNORE:
		result = SLIM_E_NOTFOUND;
		break;
	case SLIM_WIDGET_HANDLE_URL_ALLOW:
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
		if (is_widget_scheme) {
			policy = SLIM_BONDI_SECURITYPOLICY_PERMIT;
		} else {
			result = TWidget_CheckSecurityPolicyByNetaccess(widget, TContentRequest_URL(in_req), SLIM_CONTENT_METHOD_GET, slim_nil, &policy);
			if (result != SLIM_E_OK) {
				break;
			}
		}
		if (policy != SLIM_BONDI_SECURITYPOLICY_PERMIT) {
			result = SLIM_E_NOTFOUND;
			break;
		}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
		result = Content_Open(&browser->fContentClass, in_req, out_content);
		break;
	case SLIM_WIDGET_HANDLE_URL_CONFIRM:
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
		if (is_widget_scheme) {
			policy = SLIM_BONDI_SECURITYPOLICY_PERMIT;
		} else {
			result = TWidget_CheckSecurityPolicyByNetaccess(widget, TContentRequest_URL(in_req), SLIM_CONTENT_METHOD_GET, slim_nil, &policy);
			if (result != SLIM_E_OK) {
				break;
			}
		}
		if (policy != SLIM_BONDI_SECURITYPOLICY_PERMIT) {
			result = SLIM_E_NOTFOUND;
			break;
		}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
		result = TBrowser_WidgetOpenInclusion(browser, self, in_req, in_incl_type, in_mimetype,
			in_pix, out_content);
		break;
	default:
		SLIM_ASSERT(slim_false);
		result = SLIM_E_NOTFOUND;
		break;
	}

	return result;
}

static slim_int
THTMLPageMaker_WidgetPrepareOpenElement(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	slim_int result, chset;
	TURLString url;
	slim_char *str;
	slim_offlen data;
	TBrowser *browser;
	TBrowserPane *pane;
	THTMLElementInfo *info;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	TWidget widget;
	slim_int policy;
	slim_int url_scheme_id;
	slim_bool is_widget_scheme;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	TWidgetClass *widget_class;

	browser = TPageMaker_Browser(self);
	pane = TPageMaker_Pane(self);
	info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);

	widget_class = TBrowser_WidgetClass(browser);
	if (widget_class == slim_nil) {
		SLIM_ASSERT(slim_false);
		return SLIM_E_OK;
	}
	if (TBrowserWindow_WindowType(pane->fBrowserWindow) != SLIM_BRWIN_TYPE_WIDGET) {
		return TBrowser_WidgetPrepareOpenElement(browser, self, in_pix, in_box);
	}
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	widget = TBrowserWindow_Widget(pane->fBrowserWindow);
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	if (info->fBase.fID != SLIM_TKID_HTEL_object) {
		return TBrowser_WidgetPrepareOpenElement(browser, self, in_pix, in_box);
	}

	if (!THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_data, &data.off, &data.len) || data.off < 0) {
		return TBrowser_WidgetPrepareOpenElement(browser, self, in_pix, in_box);
	}

	chset = TPageOutline_ContentStringCharSet(TPageMaker_PageOutline(self));
	str = TPageOutline_LockContentString(TPageMaker_PageOutline(self), data.off);
	result = slim_www_make_html_url(TNetDoc_BaseURL(TPageMaker_NetDoc(self)), str, data.len, chset,
		&browser->fURLSchemeInfoClass, pane, &url, &chset);
	TPageOutline_UnlockContentString(TPageMaker_PageOutline(self));
	if (result != SLIM_E_OK) {
		return result == SLIM_E_NOMEM ? SLIM_E_NOMEM : SLIM_E_OK;
	}

	result = TBrowser_WidgetCheckInclusionURL(browser, pane, url, SLIM_PAGEINCL_TYPE_BASE);
	switch (result) {
	case SLIM_WIDGET_HANDLE_URL_IGNORE:
		result = SLIM_E_OK;
		break;
	case SLIM_WIDGET_HANDLE_URL_ALLOW:
	case SLIM_WIDGET_HANDLE_URL_CONFIRM:
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
		url_scheme_id = URLSchemeInfo_URLSchemeID(&browser->fURLSchemeInfoClass, url);
		if (url_scheme_id == SLIM_URL_SCHEME_WIDGET) {
			is_widget_scheme = slim_true;
		} else {
			is_widget_scheme = slim_false;
		}

		if (is_widget_scheme == slim_false) {
			result = TWidget_CheckSecurityPolicyByNetaccess(widget, url, SLIM_CONTENT_METHOD_GET, slim_nil, &policy);
			if (result != SLIM_E_OK || policy != SLIM_BONDI_SECURITYPOLICY_PERMIT) {
				break;
			}
		}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
		result = TBrowser_WidgetPrepareOpenElement(browser, self, in_pix, in_box);
		break;
	default:
		SLIM_ASSERT(slim_false);
		result = SLIM_E_OK;
		break;
	}

	TURLString_Delete(url);

	return result;
}

/* TWidgetClass */

static slim_bool
Widget_Initialize(TWidgetClass *in_class, TBrowser *in_browser, TWidgetInitInfo *in_init_info)
{
	slim_bool ok;

	in_class->fFlag = SLIM_FLAG_NONE;

	ok = TDataArena_Initialize(&in_class->fDataArena);
	if (!ok) {
		return slim_false;
	}

	WidgetJSWidget_Initialize(&in_class->fJSWidgetClass);

#ifdef SLIM_CONFIG_USE_JS_CUSTOM
	TJSCustomClass_Initialize(&in_class->fJSCustomClass, in_browser);
#ifdef SLIM_CONFIG_USE_BONDI
	WidgetJSBondi_Initialize(&in_class->fJSBondiClass);
#endif /* SLIM_CONFIG_USE_BONDI */
#ifdef SLIM_CONFIG_USE_JIL_SILVER
	WidgetJSJil_Initialize(&in_class->fJSJilClass);
#endif /* SLIM_CONFIG_USE_JIL_SILVER */
#endif /* SLIM_CONFIG_USE_JS_CUSTOM */

	slim_memcpy(&in_class->fInitInfo, in_init_info, sizeof(TWidgetInitInfo));
	
	WidgetContentChannel_Initialize(&in_class->fWidgetContentChannelClass,
		&in_browser->fMIMEInfoClass, &in_browser->fURLSchemeInfoClass);
	WidgetContent_Initialize(&in_class->fWidgetContentClass, &in_browser->fContentClass,
		&in_class->fDataArena, &in_class->fWidgetContentChannelClass,
		&in_browser->fURLSchemeInfoClass);

	in_class->fOriginalProgressProc = in_browser->fBrowserWindowClass.fProgressProc;
	in_browser->fBrowserWindowClass.fProgressProc = TBrowser_WidgetWindowProgress;

	in_class->fOriginalNewContextProc = in_browser->fJavaScriptClass.fNewContext;
	in_browser->fJavaScriptClass.fNewContext = JSBind_Widget_NewContext;
	in_class->fOriginalDeleteContextProc = in_browser->fJavaScriptClass.fDeleteContext;
	in_browser->fJavaScriptClass.fDeleteContext = JSBind_Widget_DeleteContext;

	in_class->fOriginalCheckXHRPolicyProc = in_browser->fJavaScriptClass.fDOMBindClass.fCheckXHRPolicyProc;
	in_browser->fJavaScriptClass.fDOMBindClass.fCheckXHRPolicyProc = TScriptEngine_CheckWidgetXHRPolicy;

	in_class->fOriginalOpenInclusion = in_browser->fPageDepotClass.fOpenInclusion;
	in_browser->fPageDepotClass.fOpenInclusion = TPageDepot_WidgetOpenInclusion;
	in_class->fOriginalPrepareOpenElement= in_browser->fHTMLPageMakerClass.fPrepareHandlers.fElement.fOpen;
	in_browser->fHTMLPageMakerClass.fPrepareHandlers.fElement.fOpen = THTMLPageMaker_WidgetPrepareOpenElement;

	in_class->fInstanceSize = sizeof(iTWidget);
	in_class->fInitializeInstanceProc = slim_nil;
	in_class->fFinalizeInstanceProc = slim_nil;

#ifdef SLIM_CONFIG_USE_WIDGET_LOG
	ok = Widget_AppLog_Initialize(in_class, in_browser);
	if (!ok) {
		WidgetContent_Finalize(&in_class->fWidgetContentClass);
		WidgetContentChannel_Finalize(&in_class->fWidgetContentChannelClass);
#ifdef SLIM_CONFIG_USE_JS_CUSTOM
		TJSCustomClass_Finalize(&in_class->fJSCustomClass);
#ifdef SLIM_CONFIG_USE_JIL_SILVER
		WidgetJSJil_Finalize(&in_class->fJSJilClass);
#endif /* SLIM_CONFIG_USE_JIL_SILVER */
#ifdef SLIM_CONFIG_USE_BONDI
		WidgetJSBondi_Finalize(&in_class->fJSBondiClass);
#endif /* SLIM_CONFIG_USE_BONDI */
#endif /* SLIM_CONFIG_USE_JS_CUSTOM */
		WidgetJSWidget_Finalize(&in_class->fJSWidgetClass);
		TDataArena_Finalize(&in_class->fDataArena);
		return slim_false;
	}
#endif /* SLIM_CONFIG_USE_WIDGET_LOG */
	return slim_true;
}

static void
Widget_Finalize(TWidgetClass *in_class)
{
#ifdef SLIM_CONFIG_USE_WIDGET_LOG
	Widget_AppLog_Finalize(in_class);
#endif
	WidgetContent_Finalize(&in_class->fWidgetContentClass);
	WidgetContentChannel_Finalize(&in_class->fWidgetContentChannelClass);
#ifdef SLIM_CONFIG_USE_JS_CUSTOM
#ifdef SLIM_CONFIG_USE_JIL_SILVER
	WidgetJSJil_Finalize(&in_class->fJSJilClass);
#endif /* SLIM_CONFIG_USE_JIL_SILVER */
#ifdef SLIM_CONFIG_USE_BONDI
	WidgetJSBondi_Finalize(&in_class->fJSBondiClass);
#endif  /* SLIM_CONFIG_USE_BONDI */
	TJSCustomClass_Finalize(&in_class->fJSCustomClass);
#endif /* SLIM_CONFIG_USE_JS_CUSTOM */

	WidgetJSWidget_Finalize(&in_class->fJSWidgetClass);
	TDataArena_Finalize(&in_class->fDataArena);
}

/* TWidget */

static slim_int
TWidget_ProtectionDomainID(TWidget self, slim_int in_sig_type)
{
	slim_bool trusted;
	slim_int domain_id, result;
	iTWidget *iself;

	SLIM_ASSERT(self);
	SLIM_ASSERT(0 <= in_sig_type);
	SLIM_ASSERT(in_sig_type < SLIM_WIDGET_SIGNATURE_TYPES);

	iself = TWidget_Lock(self);
	result = slimWidgetContentProtectionDomainPeer(iself->fClass->fInitInfo.fStorage,
		iself->fWidgetHandle, in_sig_type, &domain_id, &trusted);
	TWidget_Unlock(self);

	if (result != SLIM_E_OK) {
		return -1;
	}

	return domain_id;
}

slim_int
TWidget_CheckSchemePermission(TWidget self)
{
	slim_int ret;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	slim_opaque execution;
	slim_int policy;

	execution = TWidget_SecurityExecution(self);
	SLIM_ASSERT(execution != slim_nil);
	ret = slimWidgetCheckSecurityPolicyBySchemePeer(execution, &policy);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_PLAYER_ERROR0("TWidget_CheckSchemePermission", "PROHIBIT: Failed in the peer layer");
		return SLIM_WIDGET_SECURITYPOLICY_PERMISSION_PROHIBIT;
	}

	ret = SLIM_WIDGET_SECURITYPOLICY_PERMISSION_PROHIBIT;
	if (policy == SLIM_BONDI_SECURITYPOLICY_PERMIT) {
		ret = SLIM_WIDGET_SECURITYPOLICY_PERMISSION_ALLOW;
	}
#else /* SLIM_CONFIG_USE_BONDI_SECURITY */
	ret = SLIM_WIDGET_SECURITYPOLICY_PERMISSION_ALLOW;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	SLIM_WIDGET_DEBUG_PLAYER_INFO1("TWidget_CheckSchemePermission", "Permission (%d)", ret);
	return ret;
}

slim_bool
TWidget_IsWidgetURL(TWidget self, TURLString in_url)
{
	slim_char *base, *url;
	slim_bool ok;

	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_url != slim_nil);
	if (in_url == slim_nil) {
		return slim_false;
	}

	base = TURLString_Locate(TWidget_BaseURI(self));
	url = TURLString_Locate(in_url);

	ok = slim_ss_prefix_ss(url, TURLString_Length(in_url), base, TURLString_Length(TWidget_BaseURI(self)));

	TURLString_Unlocate(in_url);
	TURLString_Unlocate(TWidget_BaseURI(self));

	return ok;
}

/*
 * DFA Table
 *
 * state | 0 |1-9|"-"|
 * ------+---+---+---+
 * 0     | 1 | 2 | - |
 * 1     | - | - | 3 |
 * 2     | 2 | 2 | 3 |
 * 3     | 4 | 5 | - |
 * 4     | - | - | - |
 * 5     | 5 | 5 | - |
 * ------+---+---+---+
 */
static slim_int
Widget_ParsePort(slim_char *in_str, slim_int in_len, slim_int *out_port_min, slim_int *out_port_max)
{
	slim_char c;
	slim_int state, n;

	*out_port_min = 0;
	*out_port_max = 0;

	state = 0;
	n = 0;

	while (in_len > 0) {
		c = *in_str;

		switch (state) {
		case 0:
			if (slim_isdigit(c)) {
				n = slim_ctoi(c);
				if (n == 0) {
					state = 1;
				} else if (n > 0) {
					state = 2;
				} else {
					goto error_exit;
				}
			} else {
				goto error_exit;
			}
			break;
		case 1:
			if (c == SLIM_C('-')) {
				state = 3;
			} else {
				goto error_exit;
			}
			break;
		case 2:
			if (c == SLIM_C('-')) {
				*out_port_min = n;
				n = 0;
				state = 3;
			} else if (slim_isdigit(c)) {
				n = n * 10 + slim_ctoi(c);
				if (n < 0) {
					goto error_exit;
				}
			} else {
				goto error_exit;
			}
			break;
		case 3:
			if (slim_isdigit(c)) {
				n = slim_ctoi(c);
				if (n == 0) {
					state = 4;
				} else if (n > 0) {
					state = 5;
				} else {
					goto error_exit;
				}
			} else {
				goto error_exit;
			}
			break;
		case 4:
			goto error_exit;
		case 5:
			if (slim_isdigit(c)) {
				n = n * 10 + slim_ctoi(c);
				if (n < 0) {
					goto error_exit;
				}
			} else {
				goto error_exit;
			}
			break;
		default:
			goto error_exit;
		}
		
		SLIM_SS_INC(in_str, in_len);
	}

	if (state == 1 || state == 2) {
		*out_port_min = n;
		return 1;
	}

	if (state == 4 || state == 5) {
		*out_port_max = n;
		return 2;
	}

error_exit:
	return 0;
}

static slim_bool
Widget_IsAccessiblePort(TString in_port, slim_int in_target_port)
{
	slim_bool accessible, parse_next;
	slim_int port_num, port_min, port_max;
	slim_split_ss ss[2];

	SLIM_ASSERT(in_port != slim_nil);
	if (in_port == slim_nil) {
		return slim_false;
	}

	accessible = slim_false;
	ss[0].s = TString_Lock(in_port);
	ss[0].len = slim_strlen(ss[0].s);

	for (;;) {
		parse_next = slim_splboth_char(&ss[0], SLIM_C(','));
		slim_ss_zapwhite(&ss[1].s, &ss[1].len);
		if (ss[1].len > 0) {
			port_num = Widget_ParsePort(ss[1].s, ss[1].len, &port_min, &port_max);
			switch (port_num) {
			case 1:
				if (in_target_port == port_min) {
					accessible = slim_true;
					parse_next = slim_false;
				}
				break;
			case 2:
				if (in_target_port >= port_min && in_target_port <= port_max) {
					accessible = slim_true;
					parse_next = slim_false;
				}
				break;
			default:
				parse_next = slim_false;
				break;
			}
		}
		if (!parse_next) {
			break;
		}
	}

	TString_Unlock(in_port);

	return accessible;
}

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
static void
TWidget_SetSpecialNetworkAccess(TWidget self, slim_int in_type)
{
	iTWidget *iself;
	iself = TWidget_Locate(self);
	iself->fSpecialNetworkAccess = in_type;
	TWidget_Unlocate(self);
}

static slim_bool
TWidget_BONDIPromptNetworkAccess(TWidget self, slim_char *in_url, TWidgetConfigXMLInfo *in_configxml_info)
{
	slim_int ret;
	slim_bool allow;
	TWidgetInitInfo *initinfo;
	TBONDISecurityPromptInfo prompt_info;

	if (TWidget_SpecialNetworkAccess(self) != SLIM_WIDGET_SPECAILNETWORKACCESS_UNINSPECTED) {
		allow = (TWidget_SpecialNetworkAccess(self) == SLIM_WIDGET_SPECAILNETWORKACCESS_ALLOW);
		return allow;
	}
	prompt_info.fPromptType = SLIM_BONDIPOLICY_PROMPT_TYPE_NETWORKACCESS;
	prompt_info.fFeature = in_url;
	prompt_info.fDeviceCaps = 0;
	prompt_info.fDeviceCapList = slim_nil;
	prompt_info.fWidgetId = in_configxml_info->fID;
	prompt_info.fWidgetName = in_configxml_info->fTitle;

	initinfo = &(TWidget_Class(self)->fInitInfo);
	slimWidgetShowBONDIPromptPeer(initinfo->fSecurityManager, TWidget_SecurityExecution(self), &prompt_info);
	ret = slimWidgetGetPromptResultPeer(TWidget_SecurityExecution(self));
	allow = (ret == SLIM_BONDIPOLICY_PROMPT_RESULT_ALLOW);
	if (allow) {
		TWidget_SetSpecialNetworkAccess(self, SLIM_WIDGET_SPECAILNETWORKACCESS_ALLOW);
	} else {
		TWidget_SetSpecialNetworkAccess(self, SLIM_WIDGET_SPECAILNETWORKACCESS_DISALLOW);
	}
	slimWidgetSetPromptResultPeer(TWidget_SecurityExecution(self), SLIM_BONDIPOLICY_PROMPT_RESULT_DISALLOW);
	return allow;
}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

static slim_bool
TWidget_CheckAccessibleURLForNFW(TWidget self, slim_char *in_url, slim_int in_len, slim_int in_default_port)
{
	slim_int i, target_port;
	slim_bool ok, allow;
	TWidgetConfigNetAccessXMLInfo netaccess;
	iTWidgetContent *iwidget_content;
	TWidgetConfigXMLInfo *configxml_info;
	slim_split_ss ss[SLIM_SPLITURL_SPLITS];

	slim_split_url_ss(in_url, in_len, ss);

	SLIM_ASSERT(TWidget_WidgetContent(self) != slim_nil);
	iwidget_content = TWidgetContent_Lock(TWidget_WidgetContent(self));
	configxml_info = &iwidget_content->fConfigXMLInfo;

#ifdef SLIM_CONFIG_WIDGET_SUPPORT_OLD_W3C_EXPERIMENTAL
	/* ignore <access> element because of compatibilities for other widget specifications */
#else
	if (!(configxml_info->fAccess.fPermissionFlag & SLIM_WIDGET_ACCESS_ENABLED_FLAG_NETWORK)) {
		allow = slim_false;
		goto exit;
	}
#endif
	if (configxml_info->fXWidget.fNetAccesses <= 0) {
		SLIM_ASSERT(configxml_info->fXWidget.fNetAccesses == 0);
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
		TWidgetContent_Unlock(TWidget_WidgetContent(self));
		allow = TWidget_BONDIPromptNetworkAccess(self, in_url, configxml_info);
		return allow;
#else
		allow = slim_true;
		goto exit;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	}

	if (ss[SLIM_SPLITURL_PORT].len != 0) {
		target_port = slim_ss_atoi(ss[SLIM_SPLITURL_PORT].s, ss[SLIM_SPLITURL_PORT].len, slim_nil, slim_nil);
	} else {
		target_port = in_default_port;
	}

	allow = slim_false;
	for (i = 0; i < configxml_info->fXWidget.fNetAccesses; i++) {
		if (TWidgetConfigXMLInfo_GetNetAccessXMLInfo(configxml_info, i, &netaccess) != SLIM_E_OK) {
			continue;
		}
		ok = TString_IEqualSS(netaccess.fHost, ss[SLIM_SPLITURL_HOST].s, ss[SLIM_SPLITURL_HOST].len);
		if (!ok) {
			continue;
		}
		ok = Widget_IsAccessiblePort(netaccess.fPort, target_port);
		if (ok) {
			allow = slim_true;
			goto exit;
		}
	}

exit:
	TWidgetContent_Unlock(TWidget_WidgetContent(self));
	return allow;
}

#ifdef SLIM_CONFIG_USE_BONDI
static slim_bool
Widget_BONDICompareScheme(slim_split_ss in_target_url_ss[SLIM_SPLITURL_SPLITS], slim_split_ss in_networkaccess_url_ss[SLIM_SPLITURL_SPLITS])
{
	slim_int ret;
	ret = slim_ss_strcmp_nocase_ss(in_target_url_ss[SLIM_SPLITURL_SCHEME].s, in_target_url_ss[SLIM_SPLITURL_SCHEME].len,
				  in_networkaccess_url_ss[SLIM_SPLITURL_SCHEME].s, in_networkaccess_url_ss[SLIM_SPLITURL_SCHEME].len);

	return (ret == 0);
}

static slim_bool
Widget_BONDIComparePort(TBrowser *in_browser, slim_split_ss in_target_url_ss[SLIM_SPLITURL_SPLITS], slim_int in_target_port,
								slim_split_ss in_networkaccess_url_ss[SLIM_SPLITURL_SPLITS], slim_int in_networkaccess_port)
{
	slim_int ret;

	if (in_target_url_ss[SLIM_SPLITURL_PORT].len == 0 && in_networkaccess_url_ss[SLIM_SPLITURL_PORT].len == 0) {
		return slim_true;
	}
		
	if (in_target_url_ss[SLIM_SPLITURL_PORT].len != 0 && in_networkaccess_url_ss[SLIM_SPLITURL_PORT].len != 0) {
		ret = slim_ss_strcmp_ss(in_networkaccess_url_ss[SLIM_SPLITURL_PORT].s, in_networkaccess_url_ss[SLIM_SPLITURL_PORT].len,
					in_target_url_ss[SLIM_SPLITURL_PORT].s, in_networkaccess_url_ss[SLIM_SPLITURL_PORT].len);
		return (ret == 0);
	}

	if (in_target_port == in_networkaccess_port) {
		return slim_true;
	}
	return slim_false;
}

slim_bool
Widget_BONDIComparePath(slim_split_ss in_url_ss[SLIM_SPLITURL_SPLITS], slim_split_ss in_networkaccess_url_ss[SLIM_SPLITURL_SPLITS])
{
	slim_int ret;

	/* compare as begin with. So if target length is shorter, not adaptable*/
	if (in_networkaccess_url_ss[SLIM_SPLITURL_PATH].len > in_url_ss[SLIM_SPLITURL_PATH].len) {
		return slim_false;
	}

	/* This function is called when accessing to http/https only */
	ret = slim_ss_strcmp_nocase_ss(in_networkaccess_url_ss[SLIM_SPLITURL_PATH].s, in_networkaccess_url_ss[SLIM_SPLITURL_PATH].len,
				in_url_ss[SLIM_SPLITURL_PATH].s, in_networkaccess_url_ss[SLIM_SPLITURL_PATH].len);

	return (ret == 0);
}

static slim_bool
slim_is_number_ss(slim_char *in_str, slim_int in_len) {
	slim_char *p;
	p = in_str;
	while (slim_isdigit(*p)) {
		if ((p - in_str) >= in_len) {
			break;
		}
		p++;
	}
	if ((p - in_str) != in_len) {
		return slim_false;
	}
	return slim_true;
}

static slim_bool
Widget_BONDISubDomainExists(slim_split_ss *in_url_ss)
{
	slim_split_ss ss[2];
	slim_bool ok;

	SLIM_SPLIT_SS_SET(ss[0], in_url_ss->s, in_url_ss->len); /* aaa.bbb.ccc */
	SLIM_SPLIT_SS_SET(ss[1], slim_nil, 0);

	ok = slim_splboth_char(ss, SLIM_C('.')); /* bbb.ccc */
	ok = ok && slim_splboth_char(ss, SLIM_C('.')); /* ccc */

	return ok;
}

static slim_bool
Widget_BONDIIsIPAddr(slim_split_ss *in_url_ss)
{
	slim_split_ss ss[2];
	slim_bool ok;
	
	SLIM_SPLIT_SS_SET(ss[0], in_url_ss->s, in_url_ss->len); /* 111.222.333.444 */
	SLIM_SPLIT_SS_SET(ss[1], slim_nil, 0);

	ok = slim_splboth_char(ss, SLIM_C('.')); /* 111.222.333.444 */
	ok = ok && slim_is_number_ss(ss[1].s, ss[1].len);

	ok = ok && slim_splboth_char(ss, SLIM_C('.')); /* 222.333.444 */
	ok = ok && slim_is_number_ss(ss[1].s, ss[1].len);

	ok = ok && slim_splboth_char(ss, SLIM_C('.')); /* 333.444 */
	ok = ok && slim_is_number_ss(ss[1].s, ss[1].len);

	ok = ok && slim_is_number_ss(ss[0].s, ss[0].len); /* 444 */

	return ok;
}

static slim_bool
Widget_BONDICompareHost(slim_split_ss in_url_ss[SLIM_SPLITURL_SPLITS], slim_split_ss in_networkaccess_url_ss[SLIM_SPLITURL_SPLITS], slim_bool in_subdomain, slim_bool in_target_has_subdomain)
{
	slim_int ret;
	slim_bool ok;
	slim_split_ss ss[2];

	if (in_url_ss[SLIM_SPLITURL_HOST].len == 0 || in_networkaccess_url_ss[SLIM_SPLITURL_HOST].len == 0) {
		/* for safety */
		return slim_false;
	}

	/* HOST (1st try) exactly same */
	ret = slim_ss_strcmp_nocase_ss(in_url_ss[SLIM_SPLITURL_HOST].s, in_url_ss[SLIM_SPLITURL_HOST].len,
				in_networkaccess_url_ss[SLIM_SPLITURL_HOST].s, in_networkaccess_url_ss[SLIM_SPLITURL_HOST].len);
	if (ret == 0) {
		return slim_true;
	}

	if (!in_subdomain) {
		return slim_false;
	}

	if (!in_target_has_subdomain) {
		return slim_false;
	}
	

	/* HOST (2nd try) subdomain */

	if (Widget_BONDIIsIPAddr(&in_networkaccess_url_ss[SLIM_SPLITURL_HOST])) {
		return slim_false;
	}

	SLIM_SPLIT_SS_SET(ss[0], in_url_ss[SLIM_SPLITURL_HOST].s, in_url_ss[SLIM_SPLITURL_HOST].len);
	SLIM_SPLIT_SS_SET(ss[1], slim_nil, 0);

	while (slim_true) {
		/* split by "." */
		ok = slim_splboth_char(ss, SLIM_C('.'));
		if (!ok) {
			return slim_false;
		}
		if (ss[0].len < in_networkaccess_url_ss[SLIM_SPLITURL_HOST].len) {
			return slim_false;
		}
		if (ss[0].len != in_networkaccess_url_ss[SLIM_SPLITURL_HOST].len) {
			continue;
		}

		ret = slim_ss_strcmp_nocase_ss(ss[0].s, ss[0].len,
					in_networkaccess_url_ss[SLIM_SPLITURL_HOST].s, in_networkaccess_url_ss[SLIM_SPLITURL_HOST].len);
		if (ret == 0) {
			return slim_true;
		}
	}

	return slim_false;
}

static slim_bool
TWidget_CheckAccessibleURLForBONDI(TWidget self, TBrowser *in_browser, slim_char *in_url, slim_int in_len, slim_int in_default_port)
{
	slim_int i, id, ret, target_port, networkaccess_port;
	TURLSchemeInfo *scheme_info;
	slim_bool ok, allow, target_has_subdomain;
	TWidgetConfigBONDINetworkAccessXMLInfo networkaccess;
	slim_char *networkaccess_url;
	slim_split_ss networkaccess_url_ss[SLIM_SPLITURL_SPLITS];
	iTWidgetContent *iwidget_content;
	slim_split_ss target_url_ss[SLIM_SPLITURL_SPLITS];
	TString *ascii_url;

	slim_split_url_ss(in_url, in_len, target_url_ss);

	SLIM_ASSERT(TWidget_WidgetContent(self) != slim_nil);
	iwidget_content = TWidgetContent_Lock(TWidget_WidgetContent(self));

	if (iwidget_content->fNetworkAccesses <= 0) {
		SLIM_ASSERT(iwidget_content->fNetworkAccesses == 0);
		allow = slim_false;
		goto exit;
	}

	target_has_subdomain = Widget_BONDISubDomainExists(&target_url_ss[SLIM_SPLITURL_HOST]);
	if (target_has_subdomain) {
		target_has_subdomain = !Widget_BONDIIsIPAddr(&target_url_ss[SLIM_SPLITURL_HOST]);
	}

	if (target_url_ss[SLIM_SPLITURL_PORT].len != 0) {
		target_port = slim_ss_atoi(target_url_ss[SLIM_SPLITURL_PORT].s, target_url_ss[SLIM_SPLITURL_PORT].len, slim_nil, slim_nil);
	} else {
		target_port = in_default_port;
	}

	allow = slim_false;
	ascii_url = slim_handle_lock(iwidget_content->fAsciiNetworkAccessList);
	for (i = 0; i < iwidget_content->fNetworkAccesses; i++) {
		networkaccess_url = TString_Locate(*ascii_url);
		slim_split_url_ss(networkaccess_url, TString_Length(*ascii_url), networkaccess_url_ss);
		/* SCHEME */
		ok = Widget_BONDICompareScheme(target_url_ss, networkaccess_url_ss);
		if (!ok) {
			goto next;
		}

		id = URLSchemeInfo_IDFindSS(TBrowser_URLSchemeInfoClass(in_browser), networkaccess_url_ss[SLIM_SPLITURL_SCHEME].s,
									networkaccess_url_ss[SLIM_SPLITURL_SCHEME].len);
		scheme_info = URLSchemeInfo_GetItem(id);

		if (networkaccess_url_ss[SLIM_SPLITURL_PORT].len != 0) {
			networkaccess_port = slim_ss_atoi(networkaccess_url_ss[SLIM_SPLITURL_PORT].s, networkaccess_url_ss[SLIM_SPLITURL_PORT].len, slim_nil, slim_nil);
		} else {
			networkaccess_port = scheme_info->fDefaultPort;
		}

		/* PORT */
		ok = ok && Widget_BONDIComparePort(in_browser, target_url_ss, target_port, networkaccess_url_ss, networkaccess_port);
		/* PATH */
		ok = ok && Widget_BONDIComparePath(target_url_ss, networkaccess_url_ss);
		if (!ok) {
			goto next;
		}

		/* HOST */
		ret = TWidgetConfigBONDIXMLInfo_GetNetworkAccessXMLInfo(&iwidget_content->fConfigXMLInfo.fBondiInfo, i, &networkaccess);
		SLIM_ASSERT(ret == SLIM_E_OK);
		if (ret != SLIM_E_OK) {
			/* for safety */
			goto next;
		}

		ok = Widget_BONDICompareHost(target_url_ss, networkaccess_url_ss, networkaccess.fSubdomains, target_has_subdomain);
		if (ok) {
			/* Allow! */
			TString_Unlocate(*ascii_url);
			allow = slim_true;
			break;
		}
next:
		TString_Unlocate(*ascii_url);
		ascii_url++;
	}
	slim_handle_unlock(iwidget_content->fAsciiNetworkAccessList);

exit:
	TWidgetContent_Unlock(TWidget_WidgetContent(self));
	return allow;
}
#endif /* SLIM_CONFIG_USE_BONDI */


slim_bool
TBrowser_WidgetAccessibleURL(TBrowser *self, TBrowserWindow *in_window, TURLString in_url)
{
	slim_int id, len, default_port, version;
	slim_char *url;
	slim_bool allow;
	TURLSchemeInfo *scheme_info;
	TWidget widget;
	TWidgetClass *widget_class;

	SLIM_ASSERT(in_url != slim_nil);

	widget = TBrowserWindow_Widget(in_window);
	SLIM_ASSERT(widget != slim_nil);

	widget_class = TBrowser_WidgetClass(self);
	SLIM_ASSERT(widget_class != slim_nil);

	id = URLSchemeInfo_URLSchemeID(&self->fURLSchemeInfoClass, in_url);
	if (id != SLIM_URL_SCHEME_HTTP && id != SLIM_URL_SCHEME_HTTPS) {
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
	scheme_info = URLSchemeInfo_GetItem(id);
	default_port = scheme_info->fDefaultPort;

	version = TWidget_EngineVersion(widget);

	if (widget_class->fFlag & SLIM_WIDGET_CLASS_FLAG_UNCONDITIONAL_NETWORK_ACCESS) {
		return slim_true;
	}


	len = TURLString_Length(in_url);
	url = TURLString_Lock(in_url);

	switch (version) {
	case SLIM_WIDGET_CONTENT_ENGINE_VERSION_NFW30:
		allow = slim_false;
#ifdef SLIM_CONFIG_USE_BONDI
		/* BONDI 1.0 (NFW 3.0) spec */
		allow = TWidget_CheckAccessibleURLForBONDI(widget, self, url, len, default_port);
#endif /* SLIM_CONFIG_USE_BONDI */
		break;
	case SLIM_WIDGET_CONTENT_ENGINE_VERSION_NFW2X:
		/* NFW 2.x spec */
		allow = TWidget_CheckAccessibleURLForNFW(widget, url, len, default_port);
		break;
	default:
		SLIM_ASSERT(slim_false);
		allow = slim_false; /* for safety */
	}

	TURLString_Unlock(in_url);
	return allow;
}

static TWidget
Widget_New(TWidgetClass *in_class, slim_opaque in_content_id, slim_opaque in_instance_id, TURLString in_base_uri, slim_int *out_err)
{
	slim_int result;
	slim_handle obj;
	iTWidget *iobj;
	slim_opaque widget_handle;
	TURLString base_uri;
	TWidgetContent widget_content;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	slim_opaque security_execution;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	SLIM_ASSERT(in_class->fInstanceSize >= sizeof(iTWidget));
	SLIM_ASSERT(out_err != slim_nil);

	base_uri = slim_nil;
	widget_content = slim_nil;

	obj = slim_handle_zeroalloc(in_class->fInstanceSize);
	if (obj == slim_nil) {
		*out_err = SLIM_E_NOMEM;
		return slim_nil;
	}

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	security_execution = slimWidgetCreateSecurityExecutionPeer((slim_opaque)in_class->fInitInfo.fSecurityManager, (slim_opaque)obj);
	if (security_execution == slim_nil) {
		goto error_exit;
	}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	widget_content = WidgetContent_New(&in_class->fWidgetContentClass, in_class->fInitInfo.fStorage,
		in_content_id);
	if (widget_content == slim_nil) {
		*out_err = SLIM_E_NOMEM;
		goto error_exit;
	}

	base_uri = URLString_NewUS(in_base_uri);
	if (base_uri == slim_nil) {
		*out_err = SLIM_E_NOMEM;
		goto error_exit;
	}

	result = slimWidgetContentOpenPeer(in_class->fInitInfo.fStorage, in_content_id, &widget_handle);
	if (result != SLIM_E_OK) {
		*out_err = result;
		goto error_exit;
	}

	iobj = (iTWidget *)slim_handle_locate(obj);
	iobj->fClass = in_class;
	iobj->fInstanceID = in_instance_id;
	iobj->fBaseURI = base_uri;
	iobj->fWidgetHandle = widget_handle;
	iobj->fWidgetContent = widget_content;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	iobj->fSecurityExecution = security_execution;
	iobj->fSpecialNetworkAccess = SLIM_WIDGET_SPECAILNETWORKACCESS_UNINSPECTED;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	slim_handle_unlocate(obj);

	TWidgetContent_SetWidget(widget_content, (TWidget)obj);

	if (in_class->fInitializeInstanceProc != slim_nil) {
		result = (*in_class->fInitializeInstanceProc)((TWidget)obj);
		if (result != SLIM_E_OK) {
			slimWidgetContentClosePeer(in_class->fInitInfo.fStorage, widget_handle);
			*out_err = result;
			goto error_exit;
		}
	}

	*out_err = SLIM_E_OK;

	return (TWidget)obj;

error_exit:
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	if (security_execution != slim_nil) {
		slimWidgetDeleteSecurityExecutionPeer(security_execution);
	}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	if (base_uri != slim_nil) {
		TURLString_Delete(base_uri);
	}
	if (widget_content != slim_nil) {
		TWidgetContent_Close(widget_content);
	}
	slim_handle_free(obj);

	return slim_nil;
}

static void
TWidget_Delete(TWidget self)
{
	iTWidget *iself;
	TWidgetFinalizeInstanceProc proc;

	iself = TWidget_Locate(self);
	proc = iself->fClass->fFinalizeInstanceProc;
	TWidget_Unlocate(self);
	if (proc != slim_nil) {
		(*proc)(self);
	}

	iself = TWidget_Lock(self);
	TWidgetContent_Close(iself->fWidgetContent);
	TURLString_Delete(iself->fBaseURI);
	slimWidgetContentClosePeer(iself->fClass->fInitInfo.fStorage, iself->fWidgetHandle);
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	slimWidgetDeleteSecurityExecutionPeer(iself->fSecurityExecution);
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	TWidget_Unlock(self);

	slim_handle_free((slim_handle)self);
}

static TContent
TWidget_OpenContent(TWidget self)
{
	iTWidget *iself;
	TContentClass *content_class;
	TWidgetContent widget_content;
	TContent content;
	TContentSpec spec;

	iself = TWidget_Locate(self);
	content_class = iself->fClass->fWidgetContentClass.fBase.fContentClass;
	widget_content = TWidgetContent_Copy(iself->fWidgetContent);
	SLIM_ASSERT(widget_content != slim_nil);	/* never fail */
	TWidget_Unlocate(self);

	/* creating null content */
	content = Content_New(content_class, slim_nil);
	if (content == slim_nil) {
		goto error_exit;
	}

	spec = Content_NewNullContentSpec(content_class, slim_nil);
	if (spec == slim_nil) {
		goto error_exit;
	}

	TContent_SetContentSpec(content, spec);
	TContent_SetMultiContent(content, (TMultiContent)widget_content);

	return content;

error_exit:
	if (content != slim_nil) {
		TContent_Close(content);
	}

	TWidgetContent_Close(widget_content);

	return slim_nil;
}

static slim_bool
TWidget_CloneConfigXMLInfo(TWidget self, TWidgetConfigXMLInfo *out_info)
{
	slim_bool ok;
	iTWidget *iself;

	SLIM_ASSERT(out_info != slim_nil);

	iself = TWidget_Lock(self);
	ok = TWidgetContent_CloneConfigXMLInfo(iself->fWidgetContent, out_info);
	TWidget_Unlock(self);

	return ok;
}

static slim_int
TWidget_ContentID(TWidget self, slim_opaque *out_content_id)
{
	slim_int result;
	iTWidget *iself;

	SLIM_ASSERT(out_content_id != slim_nil);

	iself = TWidget_Lock(self);
	if (iself->fWidgetContent != slim_nil) {
		*out_content_id = TWidgetContent_ContentID(iself->fWidgetContent);
		result = SLIM_E_OK;
	} else {
		result = SLIM_E_NOTFOUND;
	}
	TWidget_Unlock(self);

	return result;
}

slim_bool
TWidget_GetPref(TWidget self, slim_char *in_key, slim_int in_key_len, slim_char **out_value,
	slim_int *out_value_len)
{
	slim_int result;
	iTWidget *iself;

	SLIM_ASSERT(in_key != slim_nil);
	SLIM_ASSERT(in_key_len >= 0);

	iself = TWidget_Lock(self);
	result = TWidgetContent_GetPref(iself->fWidgetContent, in_key, in_key_len, out_value,
		out_value_len);
	TWidget_Unlock(self);

	return (result == SLIM_E_OK ? slim_true : slim_false);
}

slim_bool
TWidget_SetPref(TWidget self, slim_char *in_key, slim_int in_key_len, slim_char *in_value,
	slim_int in_value_len)
{
	slim_int result;
	iTWidget *iself;

	SLIM_ASSERT(in_key != slim_nil);
	SLIM_ASSERT(in_key_len >= 0);
	SLIM_ASSERT(in_value != slim_nil);
	SLIM_ASSERT(in_value_len >= 0);

	iself = TWidget_Lock(self);
	result = TWidgetContent_SetPref(iself->fWidgetContent, in_key, in_key_len, in_value,
		in_value_len);
	TWidget_Unlock(self);

	return (result == SLIM_E_OK ? slim_true : slim_false);
}

slim_int
Widget_StartPrefReadWrite(TWidgetClass *self)
{
	slim_int ret;
	ret = SLIM_E_GENERIC;

	if (self->fLockPref) {
		ret = SLIM_E_WOULDBLOCK;
	} else {
		self->fLockPref = slim_true;
		ret = SLIM_E_OK;
	}

	return ret;
}

void
Widget_EndPrefReadWrite(TWidgetClass *self)
{
	SLIM_ASSERT(self->fLockPref == slim_true);
	self->fLockPref = slim_false;
}

slim_bool
TWidget_RemovePref(TWidget self, slim_char *in_key, slim_int in_key_len)
{
	slim_int result;
	iTWidget *iself;

	SLIM_ASSERT(in_key != slim_nil);
	SLIM_ASSERT(in_key_len >= 0);

	iself = TWidget_Lock(self);
	result = TWidgetContent_RemovePref(iself->fWidgetContent, in_key, in_key_len);
	TWidget_Unlock(self);

	return (result == SLIM_E_OK ? slim_true : slim_false);
}

slim_int
TWidget_SavePref(TWidget self)
{
	slim_int result;
	iTWidget *iself;

	iself = TWidget_Lock(self);
	result = TWidgetContent_SavePref(iself->fWidgetContent);
	TWidget_Unlock(self);

	return result;
}

static slim_bool
TWidget_IsPreferenceChanged(TWidget self)
{
	slim_bool changed;
	iTWidget *iself;

	iself = TWidget_Lock(self);
	changed = TWidgetContent_IsPrefChanged(iself->fWidgetContent);
	TWidget_Unlock(self);

	return changed;
}

static slim_int
TWidget_SerializedPreferenceSize(TWidget self)
{
	slim_int size;
	iTWidget *iself;

	iself = TWidget_Lock(self);
	size = TWidgetContent_PrefSize(iself->fWidgetContent);
	TWidget_Unlock(self);

	return size;
}

static slim_int
TWidget_SerializePreference(TWidget self, slim_byte *out_buf, slim_int in_len, slim_int *out_len)
{
	slim_int result;
	iTWidget *iself;

	iself = TWidget_Lock(self);
	result = TWidgetContent_SerializePref(iself->fWidgetContent, out_buf, in_len, out_len);
	TWidget_Unlock(self);

	return result;
}

/* TBRLocalParam_Widget */

static void
TBRLocalParam_Widget_Tidy(TBRLocalParam *self)
{
	TBRLocalParam_Widget *param_widget;

	param_widget = (TBRLocalParam_Widget *)self;
#ifdef SLIM_CONFIG_USE_WIDGET_UPDATE
	TWidgetUpdateChecker_Delete(param_widget->fUpdateChecker);
#endif
}

static slim_bool
TBRLocalParam_Widget_Init(TBRLocalParam_Widget *self, TBrowser *in_browser,
	TWidgetClass *in_widget_class)
{
	TBRLocalParam_Init(&self->fBase, SLIM_BRLCPRM_WIDGET, TBRLocalParam_Widget_Tidy);

	self->fNotifyDisplayDoneTimeout = SLIM_WIDGET_DEFAULT_DISPLAY_DONE_TIMEOUT;
	self->fWidgetClass = in_widget_class;
	self->fNotifyDisplayDoneProc = slim_nil;
	self->fChangeDisplayStateProc = slim_nil;
#ifdef SLIM_CONFIG_USE_WIDGET_LOG
	self->fNotifyLogInfoCallback = slim_nil;
	self->fNotifyLogInfoCallbackAux = slim_nil;
#endif
#ifdef SLIM_CONFIG_USE_WIDGET_UPDATE
	self->fUpdateChecker = WidgetUpdateChecker_New(in_browser, in_widget_class->fInitInfo.fStorage,
												in_widget_class->fInitInfo.fUserData);
	if (self->fUpdateChecker == slim_nil) {
		return slim_false;
	}
	self->fNotifyWidgetContentUpdateCheckStateProc = slim_nil;
	self->fNotifyWidgetPlayerUpdateCheckStateProc = slim_nil;
#endif
	return slim_true;
}

/* TBRLocalParam_WidgetWindow */

static void
TBRLocalParam_WidgetWindow_Tidy(TBRLocalParam *self)
{
	TBRLocalParam_WidgetWindow *param_window;

	param_window = (TBRLocalParam_WidgetWindow *)self;

#ifdef SLIM_CONFIG_DEBUG_WIDGET
	{
		slim_int elapsed_time;
		iTWidget *iwidget;
		iTWidgetContent *iwidgetcontent;
		slim_char *id;
		elapsed_time = slimGetTickCount() - param_window->fBaseTick;
		if (param_window->fWidget != slim_nil) {
			iwidget = TWidget_Lock(param_window->fWidget);
			iwidgetcontent = TWidgetContent_Lock(iwidget->fWidgetContent);
			if (iwidgetcontent->fConfigXMLInfo.fID != slim_nil) {
				id = TString_Lock(iwidgetcontent->fConfigXMLInfo.fID);
				SLIM_WIDGET_DEBUG_PLAYER_LOG2("TBrowser_WindowTidyWidget", "UnloadingTime=%dms (id=%s)",
					elapsed_time, id);
				TString_Unlock(iwidgetcontent->fConfigXMLInfo.fID);
			} else {
				SLIM_WIDGET_DEBUG_PLAYER_LOG1("TBrowser_WindowTidyWidget", "UnloadingTime=%dms (id=??)",
					elapsed_time);
			}
			TWidgetContent_Unlock(iwidget->fWidgetContent);
			TWidget_Unlock(param_window->fWidget);
		}
	}
#endif

	if (param_window->fWidget != slim_nil) {
		TWidget_Delete(param_window->fWidget);
		param_window->fWidget = slim_nil;
	}
}

static void
TBRLocalParam_WidgetWindow_Init(TBRLocalParam_WidgetWindow *self, TBrowserWindow *in_window)
{
	TBRLocalParam_Init(&self->fBase, SLIM_BRLCPRM_WIDGETWINDOW, TBRLocalParam_WidgetWindow_Tidy);

	self->fWidget = slim_nil;
	self->fFlag = SLIM_FLAG_NONE;
	self->fUnloadState = SLIM_WIDGET_WINDOW_UNLOADSTATE_NONE;
	self->fBaseTick = 0;
	self->fDisplayDoneTimeLimit = 0;
#ifdef SLIM_CONFIG_USE_WIDGET_LOG
	self->fOnLoadLogRegistered = slim_false;
	self->fKeepAliveLogTick = 0;
#endif
}

static void
TBrowserCommand_WidgetNotifyDisplayDone_Tidy(TBrowserCommand *self)
{
	if (self->u.User.fUserData != slim_nil) {
		slim_memory_free(self->u.User.fUserData);
		self->u.User.fUserData = slim_nil;
	}
}

static slim_bool
TBrowserCommand_WidgetNotifyDisplayDone_IsMatched(TBrowserCommand *in_cmd, TBRCmdMatchParam *in_param)
{
	TBrowserCommand_WidgetNotifyDisplayDone *cmd;
	slim_bool match;
	
	cmd = (TBrowserCommand_WidgetNotifyDisplayDone *)in_cmd->u.User.fUserData;
	switch (TBRCmdMatchParam_Type(in_param)) {
	case SLIM_BRCMD_MATCH_WINDOW:
	case SLIM_BRCMD_MATCH_ZAP_WINDOW:
		match = (cmd->fWindow == in_param->u.Window);
		break;
	default:
		match = slim_false;
		break;
	}
	return match;
}

static void
TBrowserCommand_WidgetChangeDisplayState_Tidy(TBrowserCommand *self)
{
	if (self->u.User.fUserData != slim_nil) {
		slim_memory_free(self->u.User.fUserData);
		self->u.User.fUserData = slim_nil;
	}
}

static slim_bool
TBrowserCommand_WidgetChangeDisplayState_IsMatched(TBrowserCommand *self, TBRCmdMatchParam *in_param)
{
	TBrowserCommand_WidgetChangeDisplayState *cmd;
	slim_bool match;
	
	cmd = (TBrowserCommand_WidgetChangeDisplayState *)self->u.User.fUserData;
	switch (TBRCmdMatchParam_Type(in_param)) {
	case SLIM_BRCMD_MATCH_WINDOW:
	case SLIM_BRCMD_MATCH_ZAP_WINDOW:
		match = (cmd->fWindow == in_param->u.Window);
		break;
	default:
		match = slim_false;
		break;
	}
	return match;
}

#ifdef SLIM_CONFIG_USE_WIDGET_UPDATE
static void
TBrowserCommand_WidgetContentUpdateCheckState_Tidy(TBrowserCommand *self)
{
	if (self->u.User.fUserData != slim_nil) {
		slim_memory_free(self->u.User.fUserData);
		self->u.User.fUserData = slim_nil;
	}
}

static void
TBrowserCommand_WidgetPlayerUpdateCheckState_Tidy(TBrowserCommand *self)
{
	if (self->u.User.fUserData != slim_nil) {
		slim_memory_free(self->u.User.fUserData);
		self->u.User.fUserData = slim_nil;
	}
}
#endif

static slim_bool
TBrowserWindow_IsFormatDone(TBrowserWindow *in_window)
{
	slim_int dir;
	TBrowserPane *root, *pane;
	TBrowserPaneTraverse trav;

	if (in_window->fDocumentProgressCount > 0)
		return slim_false;
	root = pane = TBrowserWindow_RootPane(in_window);
	if (root) {
		TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
		TBrowserPaneTraverse_NextX(&trav, &pane, &dir, slim_false);
		while (!TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP)) {
			if (dir == SLIM_DOWN) {
				if (TPageLayout_IsEditorFormatBusy(&pane->fPageLayout))
					return slim_false;
			}
			TBrowserPaneTraverse_NextX(&trav, &pane, &dir, slim_false);
		}
	}
	return slim_true;
}

#ifdef SLIM_CONFIG_USE_WIDGET_LOG
static slim_int
TBrowser_WidgetWindowProgress_AppLog(TBrowser *self, TBrowserWindow *in_window)
{
	slim_pix window_pix;
	TBRLocalParam_WidgetWindow *param_window;
	slim_int tick_diff, current_tick;
	iTWidget *iwidget;
	iTWidgetContent *iwidgetcontent;
	slim_bool configxml_available;

	window_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WIDGETWINDOW);
	SLIM_ASSERT(window_pix != slim_pix_nil);
	if (window_pix == slim_pix_nil) {
		return SLIM_E_INVAL;
	}

	param_window = TBrowser_LockLocalParam(self, window_pix);

	if (param_window->fWidget == slim_nil){
		TBrowser_UnlockLocalParam(self, window_pix);
		return SLIM_E_OK;
	}
	iwidget = TWidget_Locate(param_window->fWidget);
	iwidgetcontent = TWidgetContent_Locate(iwidget->fWidgetContent);
	if (iwidgetcontent->fState >= SLIM_WIDGET_CONTENT_STATE_AVAILABLE) {
		configxml_available = slim_true;
	} else {
		configxml_available = slim_false;
	}
	TWidgetContent_Unlocate(iwidget->fWidgetContent);
	TWidget_Unlocate(param_window->fWidget);
	

	if (param_window->fOnLoadLogRegistered) {
		/*register KEEPALIVE log*/
		current_tick = slimGetTickCount();
		tick_diff = current_tick - param_window->fKeepAliveLogTick;
		if (SLIM_WIDGET_LOG_KEEPALIVE_INTERVAL_MS <= tick_diff) {
			TBrowser_WidgetRegisterEventLogPrivate(self, in_window, SLIM_WIDGET_LOG_EVENT_KEEPALIVE);
			param_window->fKeepAliveLogTick = current_tick;
		}
	} else if (configxml_available) {
		/*
		  register LOAD log.
		  It is impossible to register it in TBrowser_WindowLoadWidget(),
		  because TWidgetContent::fConfigXMLInfo.fID is not available in the function.
		*/
		param_window->fOnLoadLogRegistered = slim_true;
		TBrowser_WidgetRegisterEventLogPrivate(self, in_window, SLIM_WIDGET_LOG_EVENT_LOAD);
	}

	TBrowser_UnlockLocalParam(self, window_pix);
	return SLIM_E_OK;
}
#endif /*SLIM_CONFIG_USE_WIDGET_LOG*/

static slim_int
TBrowser_WidgetWindowProgress(TBrowser *self, TBrowserWindow *in_window)
{
	slim_int sleep, base_tick, time_limit, timeout_remain, elapsed_time;
	slim_bool display_done, waiting_maximize, ret;
	slim_pix window_pix;
	TBRLocalParam_WidgetWindow *param_window;
	TBrowserCommand_WidgetNotifyDisplayDone *cmd;
	TWidgetClass *widget_class;

	widget_class = TBrowser_WidgetClass(self);
	if (widget_class != slim_nil && widget_class->fOriginalProgressProc != slim_nil) {
		sleep = (*widget_class->fOriginalProgressProc)(self, in_window);
	} else {
		sleep = TBrowser_Default_WindowProgress(self, in_window);
	}

	window_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WIDGETWINDOW);
	if (window_pix == slim_pix_nil) {
		return sleep;
	}

	param_window = TBrowser_LocateLocalParam(self, window_pix);
	waiting_maximize = param_window->fFlag & SLIM_WIDGET_FLAG_MAXIMIZE;
	display_done = param_window->fFlag & SLIM_WIDGET_FLAG_DISPLAY_DONE;
	base_tick = param_window->fBaseTick;
	time_limit = param_window->fDisplayDoneTimeLimit;
	TBrowser_UnlocateLocalParam(self, window_pix);
	
	if (in_window->fDocumentProgressCount == 0 && waiting_maximize) {
		TBrowser_WindowMaximizeWidget(self, in_window);
		param_window = TBrowser_LocateLocalParam(self, window_pix);
		param_window->fFlag &= ~SLIM_WIDGET_FLAG_MAXIMIZE;
		TBrowser_UnlocateLocalParam(self, window_pix);
		goto end;
	}

	if (display_done)
		goto end;
	/*
	This timeout check is for emergency method when TBrowserWindow_IsFormatDone
	never return slim_true.
	*/
	elapsed_time = slimGetTickCount() - base_tick;
	timeout_remain = time_limit - elapsed_time;
	if (timeout_remain < 0)
		timeout_remain = 0;
	if (TBrowserWindow_IsFormatDone(in_window) || timeout_remain == 0) {
		param_window = TBrowser_LocateLocalParam(self, window_pix);
		param_window->fFlag |= SLIM_WIDGET_FLAG_DISPLAY_DONE;
		TBrowser_UnlocateLocalParam(self, window_pix);
		cmd = slim_memory_alloc(sizeof(TBrowserCommand_WidgetNotifyDisplayDone));
		if (cmd == slim_nil)
			goto end;
		cmd->fWindow = in_window;
		ret = TBrowser_PostUserCommand(self, SLIM_BRCOMMAND_WIDGET_NOTIFY_DISPLAY_DONE, 0, slim_nil,
									   slim_nil, TBrowserCommand_WidgetNotifyDisplayDone_Tidy,
									   TBrowserCommand_WidgetNotifyDisplayDone_IsMatched, (slim_opaque)cmd);

#ifdef SLIM_CONFIG_DEBUG_WIDGET
		{
			iTWidget *iwidget;
			iTWidgetContent *iwidgetcontent;
			slim_char *id;
			param_window = TBrowser_LockLocalParam(self, window_pix);
			if (param_window->fWidget != slim_nil) {
				iwidget = TWidget_Lock(param_window->fWidget);
				iwidgetcontent = TWidgetContent_Lock(iwidget->fWidgetContent);

				if (iwidgetcontent->fConfigXMLInfo.fID != slim_nil) {
					id = TString_Lock(iwidgetcontent->fConfigXMLInfo.fID);
					SLIM_WIDGET_DEBUG_PLAYER_LOG2("TBrowser_WidgetWindowProgress", "LoadingTime=%dms (id=%s)",
						elapsed_time, id);
					TString_Unlock(iwidgetcontent->fConfigXMLInfo.fID);
				} else {
					SLIM_WIDGET_DEBUG_PLAYER_LOG1("TBrowser_WidgetWindowProgress", "LoadingTime=%dms (id=??)",
						elapsed_time);
				}

				TWidgetContent_Unlock(iwidget->fWidgetContent);
				TWidget_Unlock(param_window->fWidget);
			}
			TBrowser_UnlockLocalParam(self, window_pix);
		}
#endif

	if (!ret)
		slim_memory_free(cmd);
	} else {
		sleep = SLIM_MIN(sleep, timeout_remain);
	}
end:
#ifdef SLIM_CONFIG_USE_WIDGET_LOG
	TBrowser_WidgetWindowProgress_AppLog(self, in_window);
#endif
	return sleep;
}

SLIM_API void
TBrowser_SetWidgetDisplayDoneTimeout(TBrowser *self, slim_int in_timeout)
{
	slim_pix widget_pix;
	TBRLocalParam_Widget *param_widget;

	widget_pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_WIDGET);
	SLIM_ASSERT(widget_pix != slim_pix_nil);
	if (widget_pix == slim_pix_nil)
		return;
	param_widget = TBrowser_LocateLocalParam(self, widget_pix);
	param_widget->fNotifyDisplayDoneTimeout = in_timeout;
	TBrowser_UnlocateLocalParam(self, widget_pix);
}

static void
TBrowser_WindowSetDisplayDoneTimeoutTimer(TBrowser *self, TBRLocalParam_WidgetWindow *in_param)
{
	slim_pix widget_pix;
	slim_int timeout;
	TBRLocalParam_Widget *param_widget;

	widget_pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_WIDGET);
	SLIM_ASSERT(widget_pix != slim_pix_nil);
	if (widget_pix == slim_pix_nil) {
		timeout = SLIM_WIDGET_DEFAULT_DISPLAY_DONE_TIMEOUT;
	} else {
		param_widget = TBrowser_LocateLocalParam(self, widget_pix);
		timeout = param_widget->fNotifyDisplayDoneTimeout;
		TBrowser_UnlocateLocalParam(self, widget_pix);
	}
	
	in_param->fFlag &= ~SLIM_WIDGET_FLAG_DISPLAY_DONE;
	in_param->fBaseTick = slimGetTickCount();
	in_param->fDisplayDoneTimeLimit = timeout;
}


slim_int
TBrowser_WidgetInvokeCallbackSS(TBrowser *self, TBrowserWindow *in_window, slim_char *in_path, slim_int in_path_len,
								slim_char *in_method, slim_int in_method_len, PageDepot_NotifyTimerDoneProc in_timer_done_proc)
{
	TPageDepot *pagedepot;
	TPageDepotScriptEngine *script_engine;
	TJSContext context;
	TJSObject obj, fobj;
	TJSGlueValue value;
	TJSThread thread;
	slim_bool ok;
	slim_int err, ret;
	slim_pix page_thread_pix;
	err = SLIM_E_GENERIC;
	
	SLIM_ASSERT(in_path != slim_nil);
	SLIM_ASSERT(in_method != slim_nil);
	
	pagedepot = TBrowserPane_PageDepot(TBrowserWindow_RootPane(in_window));
	script_engine = TPageDepot_FindScriptEngine(pagedepot, SLIM_MIME_TEXT_JAVASCRIPT, slim_true);
	SLIM_ASSERT(script_engine != slim_nil);
	if (script_engine == slim_nil) {
		return SLIM_E_GENERIC;
	}
	
	context = (TJSContext)script_engine->fContext;
	thread = JSThread_New(context);
	if (thread == slim_nil) {
		return SLIM_E_NOMEM;
	}
	
	/* getting object */
	obj = WidgetJS_GetObjectSS(thread, in_path, in_path_len);
	SLIM_ASSERT(obj != slim_nil);
	if (obj == slim_nil) {
		err = SLIM_E_NOTFOUND;
		goto error;
	}
	
	/* getting function object */
	ok = TJSObject_InvokeGetSS(thread, obj, in_method, in_method_len, &value);
	if (!ok) {
		err = SLIM_E_NOTFOUND;
		goto error;
	}
	
	fobj = TJSGlueValue_FObj(&value);
	if (fobj == js_obj_nil) {
		err = SLIM_E_NOTFOUND;
		goto error;
	}
	
	/* call function object. */
	ok = TJSThread_Begin(thread);
	if (!ok) {
		err = SLIM_E_NOMEM;
		goto error;
	}
	ok = TJSThread_DoCall(thread, obj, fobj, slim_nil, 0);
	if (!ok) {
		TJSThread_End(thread);
		err = SLIM_E_GENERIC;
		goto error;
	}
	
	ret = TPageDepot_NewPageThread_Timer(pagedepot, script_engine, (slim_opaque)thread, slim_nil,
		in_timer_done_proc, slim_nil, &page_thread_pix);
	if (ret != SLIM_E_OK) {
		TJSThread_End(thread);
		err = ret;
		goto error;
	}
	
	return SLIM_E_OK;
	
error:
	TJSThread_Delete(thread);
	return err;
}

slim_int
TBrowser_WidgetInvokeCallbackCS(TBrowser *self, TBrowserWindow *in_window, slim_char *in_path,
	slim_char *in_method, PageDepot_NotifyTimerDoneProc in_timer_done_proc)
{
	return TBrowser_WidgetInvokeCallbackSS(self, in_window, in_path, slim_strlen(in_path),
		in_method, slim_strlen(in_method), in_timer_done_proc);
}

static void
TBrowser_WidgetSetUnloadState(TBrowser *self, TBrowserWindow *in_window, slim_int in_state)
{
	slim_pix widget_pix;
	TBRLocalParam_WidgetWindow *param_widgetwindow;

	widget_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WIDGETWINDOW);
	SLIM_ASSERT(widget_pix != slim_pix_nil);
	if (widget_pix == slim_pix_nil) {
		return;
	}
	param_widgetwindow = TBrowser_LocateLocalParam(self, widget_pix);
	param_widgetwindow->fUnloadState = in_state;
	TBrowser_UnlocateLocalParam(self, widget_pix);
}

static slim_int
TBrowser_WidgetUnloadState(TBrowser *self, TBrowserWindow *in_window)
{
	TBRLocalParam_WidgetWindow *param_widgetwindow;
	slim_pix widget_pix;
	slim_int unload_state;

	widget_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WIDGETWINDOW);
	SLIM_ASSERT(widget_pix != slim_pix_nil);
	if (widget_pix == slim_pix_nil) {
		return SLIM_E_GENERIC;
	}
	param_widgetwindow = TBrowser_LocateLocalParam(self, widget_pix);
	unload_state = param_widgetwindow->fUnloadState;
	TBrowser_UnlocateLocalParam(self, widget_pix);

	return unload_state;
}

static void
TBrowser_WidgetFinishedOnRemove(TPageDepotScriptEngine *self, slim_opaque in_thread, slim_opaque in_userdata,
								slim_pix in_page_script_pix, slim_int in_err)
{
	TBrowser *browser;
	TBrowserWindow *window;

	browser = self->fClass->fBrowser;
	window = TBrowserPane_BrowserWindow(self->fDOMBind.fSelfPane);

	TBrowser_WidgetSetUnloadState(browser, window, SLIM_WIDGET_WINDOW_UNLOADSTATE_REMOVED);

	TBrowser_PostDeleteWindow(browser, window);
}

static slim_int
TBrowser_WidgetInvokeRemove(TBrowser *self, TBrowserWindow *in_window)
{
	slim_int ret;

	ret = TBrowser_WidgetInvokeCallbackSS(self, in_window, SLIM_T("widget"), 6, SLIM_T("onremove"), 8, TBrowser_WidgetFinishedOnRemove);
	if (ret != SLIM_E_OK) {
		TBrowser_WidgetSetUnloadState(self, in_window, SLIM_WIDGET_WINDOW_UNLOADSTATE_REMOVED);
		TBrowser_PostDeleteWindow(self, in_window);
	}
	return ret;
}

#define SLIM_WIDGET_JSPTYPE_FLAG_NONE		0x00000000
#define SLIM_WIDGET_JSPTYPE_FLAG_FUNCTION	0x00000001

static slim_bool
TBrowser_WindowCheckJSWidgetPropertyX(TBrowser *self, TBrowserWindow *in_window, slim_char *in_path, slim_int in_type)
{
	TPageDepot *pagedepot;
	TPageDepotScriptEngine *script_engine;
	TJSContext context;
	TJSObject global_object, object;
	TJSThread thread;
	TJSGlueValue value;
	slim_split_ss path[2];
	slim_bool ok, result;

	path[0].s = in_path;
	path[0].len = slim_strlen(in_path);
	path[1].s = slim_nil;
	path[1].len = 0;

	pagedepot = TBrowserPane_PageDepot(TBrowserWindow_RootPane(in_window));
	script_engine = TPageDepot_FindScriptEngine(pagedepot, SLIM_MIME_TEXT_JAVASCRIPT, slim_false);
	if (script_engine == slim_nil || script_engine->fContext == slim_nil) {
		return slim_false;
	}

	/* getting global object */
	context = (TJSContext)script_engine->fContext;
	global_object = TJSContext_GObj(context);
	SLIM_ASSERT(global_object != slim_nil);

	thread = JSThread_New(context);
	if (thread == slim_nil) {
		return slim_false;
	}

	object = global_object;
	while (slim_splboth_char(path, SLIM_C('.'))) {
		if (slim_ss_streq_ss(path[1].s, path[1].len, SLIM_T("window"), 6)) {
			continue;
		}
		ok = TJSObject_InvokeGetSS(thread, object, path[1].s, path[1].len, &value);
		if (!ok) {
			result = slim_false;
			goto exit;
		}

		SLIM_ASSERT(!TJSGlueValue_IsNull(&value));
		object = TJSGlueValue_Obj(&value);
		TJSGlueValue_DeleteNTS(&value);
	}

	ok = TJSObject_InvokeGetSS(thread, object, path[1].s, path[1].len, &value);
	if (!ok) {
		result = slim_false;
		goto exit;
	}

	result = slim_true;

	/* check type */
	if (in_type & SLIM_WIDGET_JSPTYPE_FLAG_FUNCTION) {
		object = TJSGlueValue_FObj(&value);
		if (object == js_obj_nil) {
			result = slim_false;
		}
	}

	TJSGlueValue_DeleteNTS(&value);

exit:
	TJSThread_Delete(thread);
	return result;
}

SLIM_API slim_bool
TBrowser_WidgetInitialize(TBrowser *self, TWidgetClass *in_widget_class,
	TWidgetInitInfo *in_init_info)
{
	slim_bool ok;
	slim_pix pix;
	TBRLocalParam_Widget param_widget;

	SLIM_ASSERT(in_init_info != slim_nil);
	if (in_init_info == slim_nil) {
		SLIM_WIDGET_DEBUG_PLAYER_ERROR0("TBrowser_WidgetInitialize", "in_init_info is required");
		return slim_false;
	}

	ok = Widget_Initialize(in_widget_class, self, in_init_info);
	if (!ok) {
		SLIM_WIDGET_DEBUG_PLAYER_ERROR0("TBrowser_WidgetInitialize", "Fail to initialize a widget class instance");
		return slim_false;
	}

	ok = TBRLocalParam_Widget_Init(&param_widget, self, in_widget_class);
	if (!ok) {
		goto err;
	}

	pix = TBrowser_AppendLocalParam(self, &param_widget.fBase, sizeof(TBRLocalParam_Widget));
	if (pix == slim_pix_nil) {
		SLIM_WIDGET_DEBUG_PLAYER_ERROR0("TBrowser_WidgetInitialize", "Fail to add a widget class parameter");
		TBRLocalParam_Widget_Tidy(&param_widget.fBase);
		goto err;
	}

#ifdef SLIM_CONFIG_USE_DATAP
	TBrowser_RegisterChannel(self, SLIM_URL_SCHEME_DATAP,
		(TContentChannelClass *)&self->fDatapChannelClass);
#endif

	SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetInitialize", "Initialized");

#ifdef SLIM_CONFIG_USE_WIDGET_LOG
	TBrowser_WidgetRegisterEventLogPrivate(self, slim_nil, SLIM_WIDGET_LOG_EVENT_APP_START);
#endif

#ifdef SLIM_CONFIG_USE_JIL_CAMERA
	ok = TBrowser_JilCameraInitialize(self);
	if (!ok) {
		SLIM_WIDGET_DEBUG_PLAYER_ERROR0("TBrowser_WidgetInitialize", "Fail to initialize JIL Camera");
		TBRLocalParam_Widget_Tidy(&param_widget.fBase);
		goto err;
	}
#endif /* SLIM_CONFIG_USE_JIL_CAMERA */

	return slim_true;
err:
	Widget_Finalize(in_widget_class);
	return slim_false;
}

SLIM_API void
TBrowser_WidgetFinalize(TBrowser *self, TWidgetClass *in_widget_class)
{
#ifdef SLIM_CONFIG_USE_JIL_CAMERA
	TBrowser_JilCameraFinalize(self);
#endif /* SLIM_CONFIG_USE_JIL_CAMERA */
/*
#ifdef SLIM_CONFIG_USE_WIDGET_LOG
	TBrowser_WidgetRegisterEventLogPrivate(self, slim_nil, SLIM_WIDGET_LOG_EVENT_APP_END);
#endif
*/
	self->fJavaScriptClass.fNewContext = in_widget_class->fOriginalNewContextProc;
	self->fJavaScriptClass.fDeleteContext = in_widget_class->fOriginalDeleteContextProc;
	self->fJavaScriptClass.fDOMBindClass.fCheckXHRPolicyProc = in_widget_class->fOriginalCheckXHRPolicyProc;
	self->fPageDepotClass.fOpenInclusion = in_widget_class->fOriginalOpenInclusion;
	self->fHTMLPageMakerClass.fPrepareHandlers.fElement.fOpen = in_widget_class->fOriginalPrepareOpenElement;
	self->fBrowserWindowClass.fProgressProc = in_widget_class->fOriginalProgressProc;

	Widget_Finalize(in_widget_class);

	SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WidgetFinalize", "Finalized");
}

SLIM_API slim_int
TBrowserMain_WidgetInitialize(TBrowserMain *self, TBrowser *in_browser)
{
	slim_bool ok;
	TWidgetClass *widget_class;
	TBRCmdMatchParam param;

	widget_class = TBrowser_WidgetClass(in_browser);
	SLIM_ASSERT(widget_class != slim_nil);
	if (widget_class == slim_nil) {
		return SLIM_E_GENERIC;
	}

	ok = TBrowserCommandHandler_Initialize(&widget_class->fBrowserCommandHandler, in_browser,
		BrowserCommandHandler_WidgetHandleCommand, (slim_opaque)in_browser);
	if (!ok) {
		return SLIM_E_GENERIC;
	}

	TBRCmdMatchParam_InitCallback(&param, Browser_WidgetIsRelatedCommand, 0);

	ok = TBrowserMain_AddCommandHandler(self, &widget_class->fBrowserCommandHandler, &param,
		slim_nil);
	if (!ok) {
		TBrowserCommandHandler_Finalize(&widget_class->fBrowserCommandHandler);
		return SLIM_E_GENERIC;
	}

	return SLIM_E_OK;
}

SLIM_API void
TBrowserMain_WidgetFinalize(TBrowserMain *self, TBrowser *in_browser)
{
	TWidgetClass *widget_class;

	widget_class = TBrowser_WidgetClass(self->fBrowser);
	SLIM_ASSERT(widget_class != slim_nil);
	if (widget_class != slim_nil) {	/* for safety */
		TBrowserMain_RemoveCommandHandler(self, &widget_class->fBrowserCommandHandler);
		TBrowserCommandHandler_Finalize(&widget_class->fBrowserCommandHandler);
	}
}

SLIM_API void
TBrowser_WidgetSetDefaultPWSPref(TBrowser *self)
{
	TPWSPrefSet set;

	TPWSPrefSet_Initialize(&set);

	/* disable to draw focus outline around a focused frame/iframe pane */
	TPWSPrefSet_SetFocusPaneOutline(&set, 0, SLIM_COLOR_RED /* dummy */, SLIM_STYLE_ENUM_SOLID /* dummy */);

	TPWSGlobalContext_SetPref(self->fPlateGlobalContext, &set);

	TPWSPrefSet_Finalize(&set);
}

static TURLString
Widget_MakeURL(slim_opaque in_content_id, slim_opaque in_instance_id)
{
	return URLString_NewCS(SLIM_T("widget://localhost/"));
}

SLIM_API slim_int
TBrowser_WindowLoadWidget(TBrowser *self, TBrowserWindow *in_window, slim_int in_flag,
	slim_opaque in_content_id, slim_opaque in_instance_id, slim_char *in_base_uri)
{
	slim_int result, scheme_id;
	slim_pix widget_pix, window_pix;
	TBRLocalParam_Widget *param_widget;
	TBRLocalParam_WidgetWindow param_window;
	TWidgetClass *widget_class;
	TWidget widget;
	TURLString url, base_uri;
	TContent content;
	TContentRequest req;
	TInvokerInfo invoker_info;
	TBrowserWindow *cur_window;

	SLIM_ASSERT(in_window != slim_nil);

	widget_pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_WIDGET);
	SLIM_ASSERT(widget_pix != slim_pix_nil);
	if (widget_pix == slim_pix_nil) {
		SLIM_WIDGET_DEBUG_PLAYER_WARN0("TBrowser_WindowLoadWidget", "TBrowser_WidgetInitialize() must be called");
		return SLIM_E_GENERIC;
	}

	window_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WIDGETWINDOW);
	if (window_pix != slim_pix_nil) {
		SLIM_WIDGET_DEBUG_PLAYER_WARN0("TBrowser_WindowLoadWidget", "Need to unload before loading other widget content");
		return SLIM_E_GENERIC;
	}

	param_widget = TBrowser_LocateLocalParam(self, widget_pix);
	widget_class = param_widget->fWidgetClass;
	TBrowser_UnlocateLocalParam(self, widget_pix);

	cur_window = self->fCurrentProcessingWindow;
	self->fCurrentProcessingWindow = in_window;

	base_uri = Widget_MakeURL(in_content_id, in_instance_id);
	if (base_uri == slim_nil) {
		SLIM_WIDGET_DEBUG_PLAYER_ERROR0("TBrowser_WindowLoadWidget", "Fail to make widget base URI");
		self->fCurrentProcessingWindow = cur_window;
		return SLIM_E_NOMEM;
	}
	widget = Widget_New(widget_class, in_content_id, in_instance_id, base_uri, &result);
	TURLString_Delete(base_uri);
	if (widget == slim_nil) {
		SLIM_WIDGET_DEBUG_PLAYER_ERROR0("TBrowser_WindowLoadWidget", "Fail to create widget object");
		self->fCurrentProcessingWindow = cur_window;
		return SLIM_E_NOMEM;
	}

	content = TWidget_OpenContent(widget);
	if (content == slim_nil) {
		SLIM_WIDGET_DEBUG_PLAYER_ERROR0("TBrowser_WindowLoadWidget", "Fail to open widget content");
		result = SLIM_E_NOMEM;
		goto error_exit;
	}

	/* Create TContentRequest */
	
	if (in_flag & SLIM_WIDGET_FLAG_LANDSCAPE) {	
		result = URLSchemeInfo_MakeResolvedURL(&self->fURLSchemeInfoClass, TWidget_BaseURI(widget), 
					SLIM_WIDGET_FILE_LANDSCAPE, SLIM_WIDGET_FILE_LANDSCAPE_LEN,
					SLIM_CHARSET_US_ASCII, SLIM_CHARSET_US_ASCII, SLIM_URL_NORMALIZE_DEFAULT_IDN, &url, &scheme_id);
	} else {
		result = URLSchemeInfo_MakeResolvedURL(&self->fURLSchemeInfoClass, TWidget_BaseURI(widget), 
					SLIM_WIDGET_FILE_INDEX, SLIM_WIDGET_FILE_INDEX_LEN,
					SLIM_CHARSET_US_ASCII, SLIM_CHARSET_US_ASCII, SLIM_URL_NORMALIZE_DEFAULT_IDN, &url, &scheme_id);
	}

	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_PLAYER_ERROR0("TBrowser_WindowLoadWidget", "Fail to make widget URI");
		goto error_request;
	}

	result = TContentRequest_I18NInitializeUS(&req, &self->fContentClass,
		SLIM_CONTENT_CACHE_USEDEFAULT, SLIM_CONTENT_METHOD_GET, slim_nil, url,
		SLIM_CHARSET_US_ASCII, content);
	TURLString_Delete(url);
	TContent_Close(content);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_PLAYER_ERROR0("TBrowser_WindowLoadWidget", "Fail to initialize a request");
		goto error_exit;
	}

	TInvokerInfo_Initialize(&invoker_info);
	result = TBrowserPane_RequestContent(TBrowserWindow_RootPane(in_window), &req, &invoker_info,
		slim_pix_nil, slim_nil);
	TContentRequest_Finalize(&req);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_PLAYER_ERROR0("TBrowser_WindowLoadWidget", "Fail to request widget content");
		goto error_exit;
	}

#ifdef SLIM_CONFIG_USE_JIL_CAMERA
	TBrowsrWindow_JilCameraSetAllowed(in_window, slim_true);
#endif /* SLIM_CONFIG_USE_JIL_CAMERA */

	self->fCurrentProcessingWindow = cur_window;

	TBRLocalParam_WidgetWindow_Init(&param_window, in_window);
	if (in_flag & SLIM_WIDGET_FLAG_NORMAL) {
		param_window.fFlag |= SLIM_WIDGET_FLAG_NORMAL;
	} else {
		param_window.fFlag &= ~SLIM_WIDGET_FLAG_NORMAL;
	}
	if (in_flag & SLIM_WIDGET_FLAG_MAXIMIZE) {
		param_window.fFlag |= SLIM_WIDGET_FLAG_MAXIMIZE;
	} else {
		param_window.fFlag &= ~SLIM_WIDGET_FLAG_MAXIMIZE;
	}
	TBrowser_WindowSetDisplayDoneTimeoutTimer(self, &param_window);

	param_window.fWidget = widget;

	window_pix = TBrowserWindow_AppendLocalParam(in_window, &param_window.fBase, sizeof(TBRLocalParam_WidgetWindow));
	if (window_pix == slim_pix_nil) {
		SLIM_WIDGET_DEBUG_PLAYER_ERROR0("TBrowser_WindowLoadWidget", "Fail to append LocalParam to TBrowserWindow");
		result = SLIM_E_NOMEM;
		goto error_exit;
	}

	TBrowser_WindowSetFitIntoPane(self, in_window, slim_false);
	TBrowserWindow_SetTransparentRootPane(in_window, widget_class->fInitInfo.fTransparent);

	TPLPane_SetScrollBarWidth(in_window->fRootPane->fAWSPane, 0);

	TBrowserWindow_SetCanvasMarginHeight(in_window, 0);
	TBrowserWindow_SetCanvasMarginWidth(in_window, 0);

	SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WindowLoadWidget", "Request to load widget content");

	return SLIM_E_OK;

error_request:
	TContent_Close(content);
error_exit:
	TWidget_Delete(widget);

	self->fCurrentProcessingWindow = cur_window;

	return result;
}

SLIM_API slim_bool
TBrowser_WindowCheckJSWidgetProperty(TBrowser *self, TBrowserWindow *in_window, slim_char *in_path)
{
	slim_bool found;
	TBrowserWindow *cur_window;

	cur_window = self->fCurrentProcessingWindow;
	self->fCurrentProcessingWindow = in_window;
	found = TBrowser_WindowCheckJSWidgetPropertyX(self, in_window, in_path,
		SLIM_WIDGET_JSPTYPE_FLAG_NONE);
	self->fCurrentProcessingWindow = cur_window;

#ifdef SLIM_CONFIG_DEBUG_WIDGET
	if (found) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO1("TBrowser_WindowCheckJSWidgetProperty", "%s is found", in_path);
	} else {
		SLIM_WIDGET_DEBUG_PLAYER_INFO1("TBrowser_WindowCheckJSWidgetProperty", "%s is not found", in_path);
	}
#endif

	return found;
}

SLIM_API slim_bool
TBrowser_WindowCheckJSWidgetEventHandler(TBrowser *self, TBrowserWindow *in_window, slim_char *in_path)
{
	slim_bool found;
	TBrowserWindow *cur_window;

	cur_window = self->fCurrentProcessingWindow;
	self->fCurrentProcessingWindow = in_window;
	found = TBrowser_WindowCheckJSWidgetPropertyX(self, in_window, in_path,
		SLIM_WIDGET_JSPTYPE_FLAG_FUNCTION);
	self->fCurrentProcessingWindow = cur_window;

#ifdef SLIM_CONFIG_DEBUG_WIDGET
	if (found) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO1("TBrowser_WindowCheckJSWidgetEventHandler", "%s is found", in_path);
	} else {
		SLIM_WIDGET_DEBUG_PLAYER_INFO1("TBrowser_WindowCheckJSWidgetEventHandler", "%s is not found", in_path);
	}
#endif

	return found;
}

SLIM_API slim_int
TBrowser_WindowMaximizeWidget(TBrowser *self, TBrowserWindow *in_window)
{
	slim_int ret;
	slim_bool ok;
	slim_pix widget_pix;
	TBrowserWindow *cur_window;
	TBRLocalParam_WidgetWindow *param_widgetwindow;

	cur_window = self->fCurrentProcessingWindow;
	self->fCurrentProcessingWindow = in_window;
	ok = slim_false;

	/* for NFW widget */
	ret = TBrowser_WidgetInvokeCallbackSS(self, in_window, SLIM_T("widget"), 6, SLIM_T("onmaximize"), 10, slim_nil);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WindowMaximizeWidget", "Fail to invoke widget.onmaximize");
	} else {
		ok = slim_true;
	}

#ifdef SLIM_CONFIG_USE_JIL_SILVER
	/* for JIL widget */
	ret = TBrowser_WidgetInvokeCallbackSS(self, in_window, SLIM_T("Widget"), 6, SLIM_T("onMaximize"), 10, slim_nil);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WindowMaximizeWidget", "Fail to invoke Widget.onMaximize");
	} else {
		ok = slim_true;
	}
#endif /* SLIM_CONFIG_USE_JIL_SILVER */

	self->fCurrentProcessingWindow = cur_window;
	if (!ok) {
		return ret;
	}

	widget_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WIDGETWINDOW);
	SLIM_ASSERT(widget_pix != slim_pix_nil);
	if (widget_pix == slim_pix_nil) {
		SLIM_WIDGET_DEBUG_PLAYER_WARN0("TBrowser_WindowMaximizeWidget", "It is not a widget window");
		return SLIM_E_OK;
	}

	param_widgetwindow = TBrowser_LockLocalParam(self, widget_pix);
	TBrowser_WindowSetDisplayDoneTimeoutTimer(self, param_widgetwindow);
	TBrowser_UnlockLocalParam(self, widget_pix);

	SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WindowMaximizeWidget", "Invoke widget.onmaximize");

#ifdef SLIM_CONFIG_DEBUG_WIDGET
	{
		iTWidget *iwidget;
		iTWidgetContent *iwidgetcontent;
		slim_char *id;
		param_widgetwindow = TBrowser_LockLocalParam(self, widget_pix);
		if (param_widgetwindow->fWidget != slim_nil) {
			iwidget = TWidget_Lock(param_widgetwindow->fWidget);
			iwidgetcontent = TWidgetContent_Lock(iwidget->fWidgetContent);

			if (iwidgetcontent->fConfigXMLInfo.fID != slim_nil) {
				id = TString_Lock(iwidgetcontent->fConfigXMLInfo.fID);
				SLIM_WIDGET_DEBUG_PLAYER_LOG1("TBrowser_WindowMaximizeWidget", "Request to maximize window (id=%s)", id);
				TString_Unlock(iwidgetcontent->fConfigXMLInfo.fID);
			} else {
				SLIM_WIDGET_DEBUG_PLAYER_LOG0("TBrowser_WindowMaximizeWidget", "Request to maximize window (id=??)");
			}

			TWidgetContent_Unlock(iwidget->fWidgetContent);
			TWidget_Unlock(param_widgetwindow->fWidget);
		}
		TBrowser_UnlockLocalParam(self, widget_pix);
	}
#endif
#ifdef SLIM_CONFIG_USE_WIDGET_LOG
	TBrowser_WidgetRegisterEventLogPrivate(self, in_window, SLIM_WIDGET_LOG_EVENT_MAXIMIZE);
#endif
	return ret;
}

SLIM_API slim_int
TBrowser_WindowRestoreWidget(TBrowser *self, TBrowserWindow *in_window)
{
	slim_int ret;
	slim_bool ok;
	slim_pix widget_pix;
	TBrowserWindow *cur_window;
	TBRLocalParam_WidgetWindow *param_widgetwindow;

	cur_window = self->fCurrentProcessingWindow;
	self->fCurrentProcessingWindow = in_window;
	ok = slim_false;
	
	/* for NFW widget */
	ret = TBrowser_WidgetInvokeCallbackSS(self, in_window, SLIM_T("widget"), 6, SLIM_T("onrestore"), 9, slim_nil);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WindowMaximizeWidget", "Fail to invoke widget.onmaximize");
	} else {
		ok = slim_true;
	}

#ifdef SLIM_CONFIG_USE_JIL_SILVER
	/* for JIL widget */
	ret = TBrowser_WidgetInvokeCallbackSS(self, in_window, SLIM_T("Widget"), 6, SLIM_T("onRestore"), 9, slim_nil);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WindowMaximizeWidget", "Fail to invoke Widget.onMaximize");
	} else {
		ok = slim_true;
	}
#endif /* SLIM_CONFIG_USE_JIL_SILVER */

	self->fCurrentProcessingWindow = cur_window;
	if (!ok) {
		return ret;
	}

	widget_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WIDGETWINDOW);
	SLIM_ASSERT(widget_pix != slim_pix_nil);
	if (widget_pix == slim_pix_nil) {
		SLIM_WIDGET_DEBUG_PLAYER_WARN0("TBrowser_WindowRestoreWidget", "It is not a widget window");
		return SLIM_E_OK;
	}

	param_widgetwindow = TBrowser_LockLocalParam(self, widget_pix);
	TBrowser_WindowSetDisplayDoneTimeoutTimer(self, param_widgetwindow);
	TBrowser_UnlockLocalParam(self, widget_pix);

	SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WindowRestoreWidget", "Invoke widget.onrestore");

#ifdef SLIM_CONFIG_DEBUG_WIDGET
	{
		iTWidget *iwidget;
		iTWidgetContent *iwidgetcontent;
		slim_char *id;
		param_widgetwindow = TBrowser_LockLocalParam(self, widget_pix);
		if (param_widgetwindow->fWidget != slim_nil) {
			iwidget = TWidget_Lock(param_widgetwindow->fWidget);
			iwidgetcontent = TWidgetContent_Lock(iwidget->fWidgetContent);

			if (iwidgetcontent->fConfigXMLInfo.fID != slim_nil) {
				id = TString_Lock(iwidgetcontent->fConfigXMLInfo.fID);
				SLIM_WIDGET_DEBUG_PLAYER_LOG1("TBrowser_WindowRestoreWidget", "Request to restore window (id=%s)", id);
				TString_Unlock(iwidgetcontent->fConfigXMLInfo.fID);
			} else {
				SLIM_WIDGET_DEBUG_PLAYER_LOG0("TBrowser_WindowRestoreWidget", "Request to restore window (id=??)");
			}

			TWidgetContent_Unlock(iwidget->fWidgetContent);
			TWidget_Unlock(param_widgetwindow->fWidget);
		}
		TBrowser_UnlockLocalParam(self, widget_pix);
	}
#endif
#ifdef SLIM_CONFIG_USE_WIDGET_LOG
	TBrowser_WidgetRegisterEventLogPrivate(self, in_window, SLIM_WIDGET_LOG_EVENT_FLOAT);
#endif
	return ret;
}

SLIM_API slim_int
TBrowser_WindowDockWidget(TBrowser *self, TBrowserWindow *in_window)
{
	slim_int ret;
	slim_pix widget_pix;
	TBrowserWindow *cur_window;
	TBRLocalParam_WidgetWindow *param_widgetwindow;

	cur_window = self->fCurrentProcessingWindow;
	self->fCurrentProcessingWindow = in_window;
	ret = TBrowser_WidgetInvokeCallbackSS(self, in_window, SLIM_T("widget"), 6, SLIM_T("ondock"), 6, slim_nil);
	self->fCurrentProcessingWindow = cur_window;
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_PLAYER_ERROR0("TBrowser_WindowDockWidget", "Fail to invoke widget.ondock");
		return ret;
	}

	widget_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WIDGETWINDOW);
	SLIM_ASSERT(widget_pix != slim_pix_nil);
	if (widget_pix == slim_pix_nil) {
		SLIM_WIDGET_DEBUG_PLAYER_WARN0("TBrowser_WindowDockWidget", "It is not a widget window");
		return SLIM_E_OK;
	}

	param_widgetwindow = TBrowser_LockLocalParam(self, widget_pix);
	TBrowser_WindowSetDisplayDoneTimeoutTimer(self, param_widgetwindow);
	TBrowser_UnlockLocalParam(self, widget_pix);

	SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WindowDockWidget", "Invoke widget.ondock");

#ifdef SLIM_CONFIG_DEBUG_WIDGET
	{
		iTWidget *iwidget;
		iTWidgetContent *iwidgetcontent;
		slim_char *id;
		param_widgetwindow = TBrowser_LockLocalParam(self, widget_pix);
		if (param_widgetwindow->fWidget != slim_nil) {
			iwidget = TWidget_Lock(param_widgetwindow->fWidget);
			iwidgetcontent = TWidgetContent_Lock(iwidget->fWidgetContent);

			if (iwidgetcontent->fConfigXMLInfo.fID != slim_nil) {
				id = TString_Lock(iwidgetcontent->fConfigXMLInfo.fID);
				SLIM_WIDGET_DEBUG_PLAYER_LOG1("TBrowser_WindowDockWidget", "Request to dock window (id=%s)", id);
				TString_Unlock(iwidgetcontent->fConfigXMLInfo.fID);
			} else {
				SLIM_WIDGET_DEBUG_PLAYER_LOG0("TBrowser_WindowDockWidget", "Request to dock window (id=??)");
			}

			TWidgetContent_Unlock(iwidget->fWidgetContent);
			TWidget_Unlock(param_widgetwindow->fWidget);
		}
		TBrowser_UnlockLocalParam(self, widget_pix);
	}
#endif
#ifdef SLIM_CONFIG_USE_WIDGET_LOG
	TBrowser_WidgetRegisterEventLogPrivate(self, in_window, SLIM_WIDGET_LOG_EVENT_DOCK);
#endif
	return SLIM_E_OK;
}

#ifdef SLIM_CONFIG_USE_JIL_SILVER

SLIM_API slim_int
TBrowser_WindowWakeupWidget(TBrowser *self, TBrowserWindow *in_window)
{
	slim_int ret;

	ret = TBrowser_WidgetInvokeCallbackSS(self, in_window, SLIM_T("Widget"), 6, SLIM_T("onWakeup"), 8, slim_nil);
#ifdef SLIM_CONFIG_DEBUG_WIDGET
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_PLAYER_ERROR0("TBrowser_WindowWakeupWidget", "Fail to invoke Widget.onWakeup");
		return ret;
	}
	SLIM_WIDGET_DEBUG_PLAYER_INFO0("TBrowser_WindowWakeupWidget", "Invoke Widget.onWakeup");
#endif /* SLIM_CONFIG_DEBUG_WIDGET */

	return ret;
}

#endif /* SLIM_CONFIG_USE_JIL_SILVER */

SLIM_API slim_int
TBrowser_WindowUnloadWidget(TBrowser *self, TBrowserWindow *in_window)
{
	slim_pix widget_pix;
	TBrowserWindow *cur_window;

	/* Resume the window to execute TBrowser_AllProgress() */
	in_window->fWindowFlag &= ~SLIM_BRWIN_FLAG_SUSPENDED;

	widget_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WIDGETWINDOW);
	SLIM_ASSERT(widget_pix != slim_pix_nil);
	if (widget_pix == slim_pix_nil) {
		SLIM_WIDGET_DEBUG_PLAYER_WARN0("TBrowser_WindowUnloadWidget", "It is not a widget window");
		return SLIM_E_GENERIC;
	}

#ifdef SLIM_CONFIG_DEBUG_WIDGET
	{
		TBRLocalParam_WidgetWindow *param_window;
		param_window = TBrowser_LocateLocalParam(self, widget_pix);
		param_window->fBaseTick = slimGetTickCount();
		TBrowser_UnlocateLocalParam(self, widget_pix);
	}
#endif

	TBrowser_WidgetSetUnloadState(self, in_window, SLIM_WIDGET_WINDOW_UNLOADSTATE_REMOVE);

	/* onunload event occurs */
	cur_window = self->fCurrentProcessingWindow;
	self->fCurrentProcessingWindow = in_window;
	TBrowser_WindowDeleteWithEvent(self, in_window, SLIM_BRWCMD_CLOSE_WINDOW_BY_USER);
	self->fCurrentProcessingWindow = cur_window;

	TBrowser_WakeUpApplication(self);
#ifdef SLIM_CONFIG_USE_WIDGET_LOG
	TBrowser_WidgetRegisterEventLogPrivate(self, in_window, SLIM_WIDGET_LOG_EVENT_UNLOAD);
#endif
	return SLIM_E_OK;
}

SLIM_API slim_int
TBrowser_WindowReloadWidget(TBrowser *self, TBrowserWindow *in_window)
{
	slim_char *url, *buf;
	TWidget widget;
	slim_int result, len;
	slim_opaque instance_id, content_id;
	TURLString base_url;

	widget = TBrowserWindow_Widget(in_window);
	if (widget == slim_nil) {
		SLIM_WIDGET_DEBUG_PLAYER_WARN0("TBrowser_WindowReloadWidget", "No widget content has been loaded");
		return SLIM_E_NOTFOUND;
	}

	result = TWidget_ContentID(widget, &content_id);
	SLIM_ASSERT(result == SLIM_E_OK);
	instance_id = TWidget_InstanceID(widget);
	SLIM_ASSERT(instance_id != slim_nil);
	base_url = TWidget_BaseURI(widget);
	SLIM_ASSERT(base_url != slim_nil);
	len = TURLString_Length(base_url);
	url = slim_memory_zeroalloc(len + 1);
	if (url == slim_nil) {
		return SLIM_E_NOMEM;
	}
	buf = TURLString_Lock(base_url);
	slim_memcpy(url, buf, len);
	TURLString_Unlock(base_url);

	TBrowser_WindowTidyWidget(self, in_window);

	result = TBrowser_WindowLoadWidget(self, in_window, SLIM_FLAG_NONE, content_id, instance_id, url);
	slim_memory_free(url);
	/*
	The load log is not registerd here by TBrowser_WidgetRegisterEventLogPrivate.
	Becasue this API is not public yet. When it is opened, you need to register a log here.
	*/
	return result;
}

/* obsolete */
SLIM_API slim_int
TBrowser_WindowRemoveWidget(TBrowser *self, TBrowserWindow *in_window)
{
	return TBrowser_WindowUnloadWidget(self, in_window);
}

SLIM_API void
TBrowser_WindowTidyWidget(TBrowser *self, TBrowserWindow *in_window)
{
	TBrowserPane *root_pane;
	slim_pix widget_pix;
	slim_bool ok;

	/* Resume the window to execute TBrowser_AllProgress() */
	in_window->fWindowFlag &= ~SLIM_BRWIN_FLAG_SUSPENDED;

	root_pane = TBrowserWindow_RootPane(in_window);
	SLIM_ASSERT(root_pane != slim_nil);

	ok = TBrowser_WindowClear(self, in_window);

	/* If loading content is failed, TBrowser_WindowClear returns slim_false */
	SLIM_ASSERT((TBrowserWindow_RootPane(in_window)->fContent != slim_nil && ok) || 
				(TBrowserWindow_RootPane(in_window)->fContent == slim_nil && !ok));

	/* after TBrowser_WindowClear, only root_pane remains. */
	TBrowser_ZapPaneRelatedCommands(self, root_pane, SLIM_PANE_TIDY_DELETE);
	TBrowser_ZapWindowRelatedCommands(self, in_window);

	widget_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WIDGETWINDOW);
	SLIM_ASSERT(widget_pix != slim_pix_nil);
	if (widget_pix == slim_pix_nil) {
		SLIM_WIDGET_DEBUG_PLAYER_WARN0("TBrowser_WindowTidyWidget", "It is not a widget window");
		return;
	}

	TBrowserWindow_DeleteLocalParam(in_window, widget_pix);

	SLIM_WIDGET_DEBUG_PLAYER_INFO1("TBrowser_WindowTidyWidget", "Widget Window (%08X) has been tidied", in_window);
}

SLIM_API slim_int
TBrowser_WidgetHandleDeleteWindow(TBrowser *self, TBrowserCommand *in_cmd,
	TBrowserReply *in_reply)
{
	slim_pix widget_pix;
	slim_int unload_state;
	TBrowserWindow *window, *cur_window;

	window = in_cmd->u.DeleteWindow.fWindow;
	widget_pix = TBrowserWindow_FindLocalParam(window, SLIM_BRLCPRM_WIDGETWINDOW);
	if (widget_pix == slim_pix_nil) {
		SLIM_WIDGET_DEBUG_PLAYER_WARN0("TBrowser_WidgetHandleDeleteWindow", "It is not a widget window");
		return SLIM_E_OK;
	}

	unload_state = TBrowser_WidgetUnloadState(self, window);
	if (unload_state == SLIM_WIDGET_WINDOW_UNLOADSTATE_REMOVED || 
		unload_state == SLIM_WIDGET_WINDOW_UNLOADSTATE_NONE) {
		return SLIM_E_OK;
	}

	cur_window = self->fCurrentProcessingWindow;
	self->fCurrentProcessingWindow = window;
	TBrowser_WidgetInvokeRemove(self, window);
	self->fCurrentProcessingWindow = cur_window;
	SLIM_WIDGET_DEBUG_PLAYER_INFO1("TBrowser_WidgetHandleDeleteWindow", "Invoke widget.onremove on the widget window (%08X)", window);
	TBrowser_ReplyToCommand(self, in_cmd, in_reply);
	return SLIM_E_OK;
}

SLIM_API slim_int
TBrowser_WindowWidgetConfigXMLInfo(TBrowser *self, TBrowserWindow *in_window,
	TWidgetConfigXMLInfo *out_info)
{
	slim_bool ok;
	TWidget widget;
	TBrowserWindow *cur_window;
	TWidgetContent content;
	iTWidgetContent *icontent;

	SLIM_ASSERT(in_window != slim_nil);
	if (in_window == slim_nil) {
		SLIM_WIDGET_DEBUG_PLAYER_WARN0("TBrowser_WindowWidgetConfigXMLInfo", "in_window is required");
		return SLIM_E_INVAL;
	}

	SLIM_ASSERT(out_info != slim_nil);
	if (out_info == slim_nil) {
		SLIM_WIDGET_DEBUG_PLAYER_WARN0("TBrowser_WindowWidgetConfigXMLInfo", "out_info is required");
		return SLIM_E_INVAL;
	}

	widget = TBrowserWindow_Widget(in_window);
	if (widget == slim_nil) {
		/* no widget content has been loaded */
		SLIM_WIDGET_DEBUG_PLAYER_WARN0("TBrowser_WindowWidgetConfigXMLInfo", "No widget content has been loaded");
		return SLIM_E_GENERIC;
	}

	content = TWidget_WidgetContent(widget);
	icontent = TWidgetContent_Locate(content);
	if (icontent->fState < SLIM_WIDGET_CONTENT_STATE_AVAILABLE) {
		TWidgetContent_Unlocate(content);
		return SLIM_E_GENERIC;
	}
	TWidgetContent_Unlocate(content);

	cur_window = self->fCurrentProcessingWindow;
	self->fCurrentProcessingWindow = in_window;
	ok = TWidget_CloneConfigXMLInfo(widget, out_info);
	self->fCurrentProcessingWindow = cur_window;
	if (!ok) {
		SLIM_WIDGET_DEBUG_PLAYER_ERROR0("TBrowser_WindowWidgetConfigXMLInfo", "Fail to clone config.xml info");
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

slim_bool
TBrowser_PostWidgetChangeDisplayState(TBrowser *self, TBrowserWindow *in_window, slim_int in_disp_state)
{
	TBrowserCommand_WidgetChangeDisplayState *cmd;
	slim_bool ok;

	cmd = slim_memory_alloc(sizeof(TBrowserCommand_WidgetChangeDisplayState));
	if (!cmd)
		return slim_false;
	cmd->fWindow = in_window;
	cmd->fDispState = in_disp_state;

	ok = TBrowser_PostUserCommand(self, SLIM_BRCOMMAND_WIDGET_CHANGE_DISPLAY_STATE, 0, slim_nil,
								  slim_nil, TBrowserCommand_WidgetChangeDisplayState_Tidy,
								  TBrowserCommand_WidgetChangeDisplayState_IsMatched, (slim_opaque)cmd);
	if (!ok)
		slim_memory_free(cmd);

	return ok;
}

#ifdef SLIM_CONFIG_DEBUG_WIDGET_UPDATE_UNITTEST
SLIM_API void
TBrowser_WidgetUpdate_TEST(TBrowser *self, slim_opaque in_node_id, TWidgetContentInfo *in_info)
{
}
#endif

#ifdef SLIM_CONFIG_USE_WIDGET_UPDATE
slim_bool
TBrowser_PostWidgetContentUpdateCheckState(TBrowser *self, slim_int in_state)
{
	TBrowserCommand_WidgetContentUpdateCheckState *cmd;
	slim_bool ok;

	cmd = slim_memory_alloc(sizeof(TBrowserCommand_WidgetContentUpdateCheckState));
	if (!cmd)
		return slim_false;
	cmd->fState = in_state;

	ok = TBrowser_PostUserCommand(self, SLIM_BRCOMMAND_NOTIFY_WIDGETCONTENT_UPDATECHECK_STATE, 0, slim_nil,
								  slim_nil, TBrowserCommand_WidgetContentUpdateCheckState_Tidy,
								  slim_nil, (slim_opaque)cmd);
	if (!ok)
		slim_memory_free(cmd);

	return ok;
}

slim_bool
TBrowser_PostWidgetPlayerUpdateCheckState(TBrowser *self, slim_int in_state)
{
	TBrowserCommand_WidgetPlayerUpdateCheckState *cmd;
	slim_bool ok;

	cmd = slim_memory_alloc(sizeof(TBrowserCommand_WidgetPlayerUpdateCheckState));
	if (!cmd)
		return slim_false;
	cmd->fState = in_state;

	ok = TBrowser_PostUserCommand(self, SLIM_BRCOMMAND_NOTIFY_WIDGETPLAYER_UPDATECHECK_STATE, 0, slim_nil,
								  slim_nil, TBrowserCommand_WidgetPlayerUpdateCheckState_Tidy,
								  slim_nil, (slim_opaque)cmd);
	if (!ok)
		slim_memory_free(cmd);

	return ok;
}
#endif /* SLIM_CONFIG_USE_WIDGET_UPDATE */

slim_bool
TScriptEngine_CheckWidgetXHRPolicy(TScriptEngine self, TURLString in_target_url)
{
	slim_bool allow;
	TDOMBind *thread_bind;
	TBrowserWindow *window;
	TWidget widget;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	slim_int result, policy;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	TWidgetClass *widget_class;
	TBrowser *browser;

	thread_bind = TScriptEngine_GetBind(self);
	window = thread_bind->fSelfPane->fBrowserWindow;
	browser = TBrowserWindow_Browser(window);
	widget_class = TBrowser_WidgetClass(browser);
	SLIM_ASSERT(widget_class != slim_nil);
	if (widget_class->fOriginalCheckXHRPolicyProc != slim_nil) {
		allow = (*widget_class->fOriginalCheckXHRPolicyProc)(self, in_target_url);
	} else {
		allow = TScriptEngine_DefaultCheckSameOriginPlolicyUS(self, in_target_url, slim_true);
	}
	widget = TBrowserWindow_Widget(window);
	if (widget == slim_nil) {
		return allow;
	}
	if (allow) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("TScriptEngine_CheckWidgetXHRPolicy", "allow");
		return slim_true;
	}

	if (!TWidget_IsWidgetURL(widget, TBrowserPane_URL(thread_bind->fSelfPane))) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("TScriptEngine_CheckWidgetXHRPolicy", "inhibit");
		return slim_false;
	}

	allow = TBrowser_WidgetAccessibleURL(browser, window, in_target_url);
	if (allow) {
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
		/* todo: method type get ? post? */
		result = TWidget_CheckSecurityPolicyByNetaccess(widget, in_target_url, SLIM_CONTENT_METHOD_GET, slim_nil, &policy);
		if (result != SLIM_E_OK || policy != SLIM_BONDI_SECURITYPOLICY_PERMIT) {
			SLIM_WIDGET_DEBUG_PLAYER_INFO0("TScriptEngine_CheckWidgetXHRPolicy", "inhibit");
			return slim_false;
		}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("TScriptEngine_CheckWidgetXHRPolicy", "allow");
		return slim_true;
	}

	SLIM_WIDGET_DEBUG_PLAYER_INFO0("TScriptEngine_CheckWidgetXHRPolicy", "inhibit");
	return slim_false;
}

SLIM_API slim_int
TBrowser_WindowWidgetContentID(TBrowser *self, TBrowserWindow *in_window, slim_opaque *out_content_id)
{
	TWidget widget;

	SLIM_ASSERT(in_window != slim_nil);
	if (in_window == slim_nil) {
		SLIM_WIDGET_DEBUG_PLAYER_WARN0("TBrowser_WindowWidgetContentID", "in_window is required");
		return SLIM_E_INVAL;
	}

	widget = TBrowserWindow_Widget(in_window);
	if (widget == slim_nil) {
		SLIM_WIDGET_DEBUG_PLAYER_WARN0("TBrowser_WindowWidgetContentID", "No widget content has been loaded");
		return SLIM_E_NOTFOUND;
	}

	return TWidget_ContentID(widget, out_content_id);
}

SLIM_API slim_bool
TBrowser_WindowIsWidgetPreferenceChanged(TBrowser *self, TBrowserWindow *in_window)
{
	TWidget widget;

	SLIM_ASSERT(in_window != slim_nil);
	if (in_window == slim_nil) {
		SLIM_WIDGET_DEBUG_PLAYER_WARN0("TBrowser_WindowIsWidgetPreferenceChanged", "in_window is required");
		return slim_false;
	}

	widget = TBrowserWindow_Widget(in_window);
	if (widget == slim_nil) {
		SLIM_WIDGET_DEBUG_PLAYER_WARN0("TBrowser_WindowIsWidgetPreferenceChanged", "No widget content has been loaded");
		return slim_false;
	}

	return TWidget_IsPreferenceChanged(widget);
}

SLIM_API slim_int
TBrowser_WindowSerializedWidgetPreferenceSize(TBrowser *self, TBrowserWindow *in_window)
{
	TWidget widget;

	SLIM_ASSERT(in_window != slim_nil);
	if (in_window == slim_nil) {
		SLIM_WIDGET_DEBUG_PLAYER_WARN0("TBrowser_WindowSerializedWidgetPreferenceSize", "in_window is required");
		return 0;
	}

	widget = TBrowserWindow_Widget(in_window);
	if (widget == slim_nil) {
		SLIM_WIDGET_DEBUG_PLAYER_WARN0("TBrowser_WindowSerializedWidgetPreferenceSize", "No widget content has been loaded");
		return 0;
	}

	return TWidget_SerializedPreferenceSize(widget);
}

SLIM_API slim_int
TBrowser_WindowSerializeWidgetPreference(TBrowser *self, TBrowserWindow *in_window,
	slim_byte *out_buf, slim_int in_len, slim_int *out_len)
{
	TWidget widget;

	SLIM_ASSERT(in_window != slim_nil);
	if (in_window == slim_nil) {
		SLIM_WIDGET_DEBUG_PLAYER_WARN0("TBrowser_WindowSerializeWidgetPreference", "in_window is required");
		return SLIM_E_INVAL;
	}

	widget = TBrowserWindow_Widget(in_window);
	if (widget == slim_nil) {
		SLIM_WIDGET_DEBUG_PLAYER_WARN0("TBrowser_WindowSerializeWidgetPreference", "No widget content has been loaded");
		return SLIM_E_INVAL;
	}

	return TWidget_SerializePreference(widget, out_buf, in_len, out_len);
}

SLIM_API slim_int
TBrowserWindow_WidgetInstanceID(TBrowserWindow *self, slim_opaque *out_instance_id)
{
	TWidget widget;

	SLIM_ASSERT(out_instance_id != slim_nil);

	widget = TBrowserWindow_Widget(self);
	SLIM_ASSERT(widget);
	if (widget == slim_nil) {
		SLIM_WIDGET_DEBUG_PLAYER_WARN0("TBrowserWindow_WidgetInstanceID", "No widget content has been loaded");
		return SLIM_E_GENERIC;
	}

	*out_instance_id = TWidget_InstanceID(widget);

	return SLIM_E_OK;
}

slim_int
TBrowserWindow_WidgetProtectionDomainID(TBrowserWindow *self)
{
	TWidget widget;

	widget = TBrowserWindow_Widget(self);
	if (widget == slim_nil) {
		return -1;
	}

	return TWidget_ProtectionDomainID(widget, SLIM_WIDGET_SIGNATURE_TYPE_SIGNATURE);
}

#ifdef SLIM_CONFIG_USE_WIDGET_UPDATE
SLIM_API slim_int
TBrowser_WidgetUpdate_Progress(TBrowser *self)
{
	TWidgetUpdateChecker *update_checker;

	update_checker = TBrowser_WidgetUpdate_GetUpdateChecker(self);
	if (!update_checker) {
		return SLIM_INT_MAX;
	}

	return TWidgetUpdateChecker_Progress(update_checker);
}

SLIM_API slim_bool
TBrowser_WidgetUpdate_IsUpdateRequestURL(TBrowser *self, TURLString in_url)
{
	TWidgetUpdateChecker *update_checker;

	update_checker = TBrowser_WidgetUpdate_GetUpdateChecker(self);
	if (!update_checker) {
		return slim_false;
	}

	return TWidgetUpdateChecker_IsUpdateRequestURL(update_checker, in_url);
}

SLIM_API slim_int
TBrowser_WidgetUpdate_AddWidget(TBrowser *self, slim_opaque in_node_id, TWidgetContentInfo *in_info, slim_int in_method)
{
	TWidgetUpdateChecker *update_checker;

	update_checker = TBrowser_WidgetUpdate_GetUpdateChecker(self);
	if (!update_checker) {
		return SLIM_E_INVAL;
	}
	return TWidgetUpdateChecker_AddWidget(update_checker, in_node_id, in_info, in_method);
}

SLIM_API void
TBrowser_WidgetUpdate_RemoveWidget(TBrowser *self, slim_opaque in_node_id)
{
	TWidgetUpdateChecker *update_checker;

	update_checker = TBrowser_WidgetUpdate_GetUpdateChecker(self);
	if (!update_checker) {
		return;
	}
	TWidgetUpdateChecker_RemoveWidget(update_checker, in_node_id);
}

SLIM_API slim_int
TBrowser_WidgetUpdate_WidgetStartChecking(TBrowser *self)
{
	TWidgetUpdateChecker *update_checker;

	update_checker = TBrowser_WidgetUpdate_GetUpdateChecker(self);
	if (!update_checker) {
		return SLIM_E_INVAL;
	}

	return TWidgetUpdateChecker_WidgetStartChecking(update_checker);
}

SLIM_API void
TBrowser_WidgetUpdate_WidgetAbort(TBrowser *self)
{
	TWidgetUpdateChecker *update_checker;

	update_checker = TBrowser_WidgetUpdate_GetUpdateChecker(self);
	if (update_checker) {
		TWidgetUpdateChecker_WidgetAbort(update_checker);
	}
}

SLIM_API slim_int
TBrowser_WidgetUpdate_GetWidgetUpdateCheckState(TBrowser *self)
{
	TWidgetUpdateChecker *update_checker;

	update_checker = TBrowser_WidgetUpdate_GetUpdateChecker(self);
	SLIM_ASSERT(update_checker);
	if (!update_checker) {
		return SLIM_WIDGETCONTENT_UPDATECHECK_STATE_NONE;
	} else {
		return TWidgetUpdateChecker_GetWidgetUpdateCheckState(update_checker);
	}
}

SLIM_API slim_int
TBrowser_WidgetUpdate_GetWidgetUpdateErrorCode(TBrowser *self)
{
	TWidgetUpdateChecker *update_checker;

	update_checker = TBrowser_WidgetUpdate_GetUpdateChecker(self);
	if (!update_checker) {
		return SLIM_E_INVAL;
	}

	return TWidgetUpdateChecker_GetWidgetUpdateErrorCode(update_checker);
}

SLIM_API slim_bool
TBrowser_WidgetUpdate_GetWidgetUpdateInfo(TBrowser *self, slim_opaque in_node_id, TWidgetContentUpdateInfo *out_info)
{
	TWidgetUpdateChecker *update_checker;

	update_checker = TBrowser_WidgetUpdate_GetUpdateChecker(self);
	if (!update_checker) {
		return slim_false;
	}
	return TWidgetUpdateChecker_GetWidgetUpdateInfo(update_checker, in_node_id, out_info);
}

SLIM_API void
TBrowser_WidgetUpdate_DeleteWidgetUpdateInfo(TBrowser *self)
{
	TWidgetUpdateChecker *update_checker;

	update_checker = TBrowser_WidgetUpdate_GetUpdateChecker(self);
	SLIM_ASSERT(update_checker);

	if (update_checker) {
		TWidgetUpdateChecker_DeleteWidgetUpdateInfo(update_checker);
	}
}

SLIM_API slim_int
TBrowser_WidgetUpdate_PlayerStartChecking(TBrowser *self, TWidgetPlayerInfo *in_info)
{
	TWidgetUpdateChecker *update_checker;

	update_checker = TBrowser_WidgetUpdate_GetUpdateChecker(self);
	if (!update_checker) {
		return SLIM_E_INVAL;
	}

	return TWidgetUpdateChecker_PlayerStartChecking(update_checker, in_info);
}

SLIM_API void
TBrowser_WidgetUpdate_PlayerAbort(TBrowser *self)
{
	TWidgetUpdateChecker *update_checker;

	update_checker = TBrowser_WidgetUpdate_GetUpdateChecker(self);
	if (update_checker) {
		TWidgetUpdateChecker_PlayerAbort(update_checker);
	}
}

SLIM_API slim_int
TBrowser_WidgetUpdate_GetPlayerUpdateCheckState(TBrowser *self)
{
	TWidgetUpdateChecker *update_checker;

	update_checker = TBrowser_WidgetUpdate_GetUpdateChecker(self);
	SLIM_ASSERT(update_checker);
	if (!update_checker) {
		return SLIM_WIDGETPLAYER_UPDATECHECK_STATE_NONE;
	} else {
		return TWidgetUpdateChecker_GetPlayerUpdateCheckState(update_checker);
	}
}

SLIM_API slim_int
TBrowser_WidgetUpdate_GetPlayerUpdateErrorCode(TBrowser *self)
{
	TWidgetUpdateChecker *update_checker;

	update_checker = TBrowser_WidgetUpdate_GetUpdateChecker(self);
	if (!update_checker) {
		return SLIM_E_INVAL;
	}

	return TWidgetUpdateChecker_GetPlayerUpdateErrorCode(update_checker);
}

SLIM_API slim_bool
TBrowser_WidgetUpdate_GetPlayerUpdateInfo(TBrowser *self, TWidgetPlayerUpdateInfo *out_info)
{
	TWidgetUpdateChecker *update_checker;

	update_checker = TBrowser_WidgetUpdate_GetUpdateChecker(self);
	if (!update_checker) {
		return slim_false;
	}
	return TWidgetUpdateChecker_GetPlayerUpdateInfo(update_checker, out_info);
}

SLIM_API void
TBrowser_WidgetUpdate_DeletePlayerUpdateInfo(TBrowser *self)
{
	TWidgetUpdateChecker *update_checker;

	update_checker = TBrowser_WidgetUpdate_GetUpdateChecker(self);
	SLIM_ASSERT(update_checker);

	if (update_checker) {
		TWidgetUpdateChecker_DeletePlayerUpdateInfo(update_checker);
	}
}

#endif /* SLIM_CONFIG_USE_WIDGET_UPDATE */

SLIM_API void
TBrowser_WidgetWindowSuspend(TBrowser *self, TBrowserWindow *in_window)
{
	TBrowser_WindowSuspend(self, in_window);
#ifdef SLIM_CONFIG_USE_WIDGET_LOG
		TBrowser_WidgetRegisterEventLogPrivate(self, in_window, SLIM_WIDGET_LOG_EVENT_SUSPEND);
#endif
}

SLIM_API void
TBrowser_WidgetWindowResume(TBrowser *self, TBrowserWindow *in_window)
{
	TBrowser_WindowResume(self, in_window);
#ifdef SLIM_CONFIG_USE_WIDGET_LOG
		TBrowser_WidgetRegisterEventLogPrivate(self, in_window, SLIM_WIDGET_LOG_EVENT_RESUME);
#endif
}

#ifdef SLIM_CONFIG_USE_WIDGET_LOG
SLIM_API slim_int
TBrowser_WidgetRegisterEventLogPrivate(TBrowser *self, TBrowserWindow *in_window, slim_int in_event_id)
{
	iTWidget *iwidget;
	iTWidgetContent *iwidgetcontent;
	slim_char *id;
	slim_byte *value, *p;
	slim_int id_len, value_len, ret;
	slim_pix widget_pix;
	TBRLocalParam_WidgetWindow *param_widgetwindow;
	TAppLogManager *mgr;

	mgr = TBrowser_AppLogManager(self);
	if (in_window == slim_nil) {
		value_len = 2;
		value = slim_memory_alloc(value_len);
		if (value == slim_nil) {
			return SLIM_E_NOMEM;
		}
		p = value;
		*p++ = SLIM_WIDGET_LOG_TAG_EVENT_ID;
		*p++ = (slim_byte)in_event_id;
		ret = TAppLogManager_PutLog(mgr, WIDGET_LOG_ID, value, value_len);
		slim_memory_free(value);
		return ret;
	}

	widget_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WIDGETWINDOW);
	SLIM_ASSERT(widget_pix != slim_pix_nil);
	if (widget_pix == slim_pix_nil) {
		return SLIM_E_GENERIC;
	}

	param_widgetwindow = TBrowser_LockLocalParam(self, widget_pix);
	iwidget = TWidget_Lock(param_widgetwindow->fWidget);
	iwidgetcontent = TWidgetContent_Lock(iwidget->fWidgetContent);

	value_len = 3;/*SLIM_WIDGET_LOG_TAG_EVENT_ID + id + SLIM_WIDGET_LOG_TAG_CONTENT_ID*/
	if (iwidgetcontent->fConfigXMLInfo.fID != slim_nil) {
		id_len = TString_Length(iwidgetcontent->fConfigXMLInfo.fID) + 1;
		id = TString_Lock(iwidgetcontent->fConfigXMLInfo.fID);
	} else {
		id_len = 1;
		id = SLIM_T("");
	}
	value_len += id_len;
	value = slim_memory_alloc(value_len);
	if (value == slim_nil) {
		if (iwidgetcontent->fConfigXMLInfo.fID != slim_nil) {
			TString_Unlock(iwidgetcontent->fConfigXMLInfo.fID);
		}
		return SLIM_E_NOMEM;
	}
	p = value;
	*p++ = SLIM_WIDGET_LOG_TAG_EVENT_ID;
	*p++ = (slim_byte)in_event_id;
	*p++ = SLIM_WIDGET_LOG_TAG_CONTENT_ID;
	slim_memcpy(p, id, id_len);
	if (iwidgetcontent->fConfigXMLInfo.fID != slim_nil) {
		TString_Unlock(iwidgetcontent->fConfigXMLInfo.fID);
	}
	p += id_len;
	
	ret = TAppLogManager_PutLog(mgr, WIDGET_LOG_ID, value, value_len);
	slim_memory_free(value);
	if (ret == SLIM_E_OK) {
		param_widgetwindow->fKeepAliveLogTick = slimGetTickCount();
	}
	TWidgetContent_Unlock(iwidget->fWidgetContent);
	TWidget_Unlock(param_widgetwindow->fWidget);
	TBrowser_UnlockLocalParam(self, widget_pix);
	return ret;
}
#endif /* SLIM_CONFIG_USE_WIDGET_LOG */

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY

slim_opaque
TWidget_SecurityExecution(TWidget self)
{
	iTWidget *iwidget;
	slim_opaque execution;

	if (self == slim_nil) {
		return slim_nil;	/* for safety */
	}
	iwidget = TWidget_Lock(self);
	execution = iwidget->fSecurityExecution;
	TWidget_Unlock(self);

	return execution;
}

slim_int
TWidget_CheckSecurityPolicyByNetaccess(TWidget self, TURLString in_url, slim_int in_method,
											 slim_char *in_conn, slim_int *out_policy)
{
	slim_opaque execution;

	execution = TWidget_SecurityExecution(self);
	SLIM_ASSERT(execution != slim_nil);
	return slimWidgetCheckSecurityPolicyByNetaccessPeer(execution, in_url, in_method, in_conn, out_policy);
}


static slim_int
TWidget_PromptCacheInfo(TWidget self, TBONDISecurityPromptCacheInfo **out_info, slim_int *out_num)
{
	slim_opaque execution;

	execution = TWidget_SecurityExecution(self);
	SLIM_ASSERT(execution != slim_nil);
	return slimWidgetPromptCacheInfoPeer(execution, out_info, out_num);
}

SLIM_API slim_int
TBrowser_WidgetPromptCacheInfo(TBrowser *self, TBrowserWindow *in_window,
								 TBONDISecurityPromptCacheInfo **out_info, slim_int *out_num)
{
	TWidget widget;

	widget = TBrowserWindow_Widget(in_window);
	return TWidget_PromptCacheInfo(widget, out_info, out_num);
}

void
TWidget_ClearPromptData(TWidget self)
{
	slim_opaque execution;

	execution = TWidget_SecurityExecution(self);
	SLIM_ASSERT(execution != slim_nil);
	slimWidgetClearPromptDataPeer(execution);
}

SLIM_API void
TBrowser_WidgetClearPromptData(TBrowser *self, TBrowserWindow *in_window)
{
	TWidget widget;

	widget = TBrowserWindow_Widget(in_window);
	TWidget_ClearPromptData(widget);
}

slim_int
TWidget_RootCN(TWidget self, TString *out_root_cn, slim_int in_sig_type, slim_bool *out_trusted)
{
	iTWidget *iself;
	slim_int domain_id, result;

	SLIM_ASSERT(self);
	SLIM_ASSERT(*out_root_cn == slim_nil);
	SLIM_ASSERT(0 <= in_sig_type);
	SLIM_ASSERT(in_sig_type < SLIM_WIDGET_SIGNATURE_TYPES);

	domain_id = TWidget_ProtectionDomainID(self, in_sig_type);
	if (0 < domain_id) {
		*out_trusted = slim_true;
		iself = TWidget_Lock(self);
		result = slimWidgetSecurityRootCNPeer(iself->fClass->fInitInfo.fSecurityManager, domain_id,
									out_root_cn);
		if (result != SLIM_E_OK) {
			*out_root_cn = slim_nil;
		}
		TWidget_Unlock(self);
	} else {
		*out_root_cn = slim_nil;
		*out_trusted = slim_false;
		result = SLIM_E_OK;
	}

	return result;
}

#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

slim_int
TWidget_CheckSecurityPolicyByProperty(TWidget self, TURLString in_feature, TJSCustomManager *in_jscustom_manager,
									  slim_pix in_property_pix, TJSCustomValue *in_argv, slim_int in_argc, slim_int *out_policy)
{
	slim_int ret;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	slim_opaque execution;
	slim_char *feature;

	execution = TWidget_SecurityExecution(self);
	SLIM_ASSERT(execution != slim_nil);
	feature = TURLString_Lock(in_feature);
	ret = slimWidgetCheckSecurityPolicyByPropertyPeer(execution, feature, (slim_opaque)in_jscustom_manager,
								in_property_pix, (slim_opaque)in_argv, in_argc, out_policy);
	TURLString_Unlock(in_feature);
#else /* SLIM_CONFIG_USE_BONDI_SECURITY */
	*out_policy = SLIM_WIDGET_SECURITYPOLICY_PERMISSION_ALLOW;
	ret = SLIM_E_OK;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	SLIM_WIDGET_DEBUG_PLAYER_INFO1("TWidget_CheckSecurityPolicyByProperty", "Policy (%d)", *out_policy);
	return ret;
}

static slim_int
TBrowser_WidgetHandleDisplayDone(TBrowser *self, TBrowserCommand *in_cmd,
	TBrowserReply *in_reply)
{
	slim_pix pix;
	TBRLocalParam_Widget *param_widget;
	TBrowser_NotifyDisplayDoneProc proc;
	TBrowserCommand_WidgetNotifyDisplayDone *cmd;
	TBrowserNotifyDisplayDone notify;

	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_WIDGET);
	SLIM_ASSERT(pix != slim_pix_nil);
	if (pix == slim_pix_nil) {
		goto end;
	}

	param_widget = TBrowser_LocateLocalParam(self, pix);
	proc = param_widget->fNotifyDisplayDoneProc;
	TBrowser_UnlocateLocalParam(self, pix);
	if (proc == slim_nil) {
		goto end;
	}

	cmd = (TBrowserCommand_WidgetNotifyDisplayDone *)in_cmd->u.User.fUserData;

	notify.fWindow = cmd->fWindow;
	(*proc)(self, &notify);

end:
	TBrowser_ReplyToCommand(self, in_cmd, in_reply);
	return SLIM_E_OK;
}

static slim_int
TBrowser_WidgetHandleChangeDisplayState(TBrowser *self, TBrowserCommand *in_cmd,
	TBrowserReply *in_reply)
{
	slim_pix pix;
	TBRLocalParam_Widget *param_widget;
	TBrowser_WidgetChangeDisplayStateProc proc;
	TBrowserCommand_WidgetChangeDisplayState *cmd;
	TBrowserWidgetChangeDisplayState notify;

	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_WIDGET);
	SLIM_ASSERT(pix != slim_pix_nil);
	if (pix == slim_pix_nil) {
		goto end;
	}

	param_widget = TBrowser_LocateLocalParam(self, pix);
	proc = param_widget->fChangeDisplayStateProc;
	TBrowser_UnlocateLocalParam(self, pix);
	SLIM_ASSERT(proc != slim_nil);
	if (proc == slim_nil) {
		goto end;
	}

	cmd = (TBrowserCommand_WidgetChangeDisplayState *)in_cmd->u.User.fUserData;

	notify.fWindow = cmd->fWindow;
	switch (cmd->fDispState) {
	case SLIM_WIDGET_INVOKE_FLAG_NORMAL:
		notify.fDispState = SLIM_WIDGET_DISP_STATE_NORMAL;
		break;
	case SLIM_WIDGET_INVOKE_FLAG_MAXIMIZED:
		notify.fDispState = SLIM_WIDGET_DISP_STATE_MAXIMIZED;
		break;
	case SLIM_WIDGET_INVOKE_FLAG_DOCKED:
		notify.fDispState = SLIM_WIDGET_DISP_STATE_DOCKED;
		break;
	default:
		SLIM_ASSERT(slim_false);
		goto end;
	}

	(*proc)(self, &notify);

end:
	TBrowser_ReplyToCommand(self, in_cmd, in_reply);
	return SLIM_E_OK;
}

#ifdef SLIM_CONFIG_USE_WIDGET_UPDATE
static slim_int
TBrowser_WidgetHandleNotifyWidgetContentUpdateCheckState(TBrowser *self, TBrowserCommand *in_cmd,
	TBrowserReply *in_reply)
{
	slim_pix pix;
	TBRLocalParam_Widget *param_widget;
	TBrowser_NotifyWidgetContentUpdateCheckStateProc proc;
	TBrowserCommand_WidgetContentUpdateCheckState *cmd;
	TBrowserWidgetContentUpdateCheckState notify;

	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_WIDGET);
	SLIM_ASSERT(pix != slim_pix_nil);
	if (pix == slim_pix_nil) {
		goto end;
	}

	param_widget = TBrowser_LocateLocalParam(self, pix);
	proc = param_widget->fNotifyWidgetContentUpdateCheckStateProc;
	TBrowser_UnlocateLocalParam(self, pix);
	SLIM_ASSERT(proc != slim_nil);
	if (proc == slim_nil) {
		goto end;
	}

	cmd = (TBrowserCommand_WidgetContentUpdateCheckState *)in_cmd->u.User.fUserData;

	switch (cmd->fState) {
	case SLIM_WIDGETCONTENT_UPDATECHECK_STATE_NONE:
	case SLIM_WIDGETCONTENT_UPDATECHECK_STATE_SETUP:
	case SLIM_WIDGETCONTENT_UPDATECHECK_STATE_RETRIEVING:
	case SLIM_WIDGETCONTENT_UPDATECHECK_STATE_DONE:
		notify.fState = cmd->fState;
		break;
	default:
		SLIM_ASSERT(slim_false);
		goto end;
	}

	(*proc)(self, &notify);

end:
	TBrowser_ReplyToCommand(self, in_cmd, in_reply);
	return SLIM_E_OK;
}

static slim_int
TBrowser_WidgetHandleNotifyWidgetPlayerUpdateCheckState(TBrowser *self, TBrowserCommand *in_cmd,
	TBrowserReply *in_reply)
{
	slim_pix pix;
	TBRLocalParam_Widget *param_widget;
	TBrowser_NotifyWidgetPlayerUpdateCheckStateProc proc;
	TBrowserCommand_WidgetPlayerUpdateCheckState *cmd;
	TBrowserWidgetPlayerUpdateCheckState notify;

	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_WIDGET);
	SLIM_ASSERT(pix != slim_pix_nil);
	if (pix == slim_pix_nil) {
		goto end;
	}

	param_widget = TBrowser_LocateLocalParam(self, pix);
	proc = param_widget->fNotifyWidgetPlayerUpdateCheckStateProc;
	TBrowser_UnlocateLocalParam(self, pix);
	SLIM_ASSERT(proc != slim_nil);
	if (proc == slim_nil) {
		goto end;
	}

	cmd = (TBrowserCommand_WidgetPlayerUpdateCheckState *)in_cmd->u.User.fUserData;

	switch (cmd->fState) {
	case SLIM_WIDGETPLAYER_UPDATECHECK_STATE_NONE:
	case SLIM_WIDGETPLAYER_UPDATECHECK_STATE_SETUP:
	case SLIM_WIDGETPLAYER_UPDATECHECK_STATE_RETRIEVING:
	case SLIM_WIDGETPLAYER_UPDATECHECK_STATE_DONE:
		notify.fState = cmd->fState;
		break;
	default:
		SLIM_ASSERT(slim_false);
		goto end;
	}

	(*proc)(self, &notify);

end:
	TBrowser_ReplyToCommand(self, in_cmd, in_reply);
	return SLIM_E_OK;
}
#endif /* SLIM_CONFIG_USE_WIDGET_UPDATE */

#ifdef SLIM_CONFIG_USE_WIDGET_LOG
slim_int
TBrowser_WidgetHandleAppLogNotifyInfo(TBrowser *self, TBrowserCommand *in_cmd,
	TBrowserReply *in_reply)
{
	TBRLocalParam_Widget *param_widget;
	slim_pix pix;
	TBrowserCommand_WidgetLogNotifyInfo *cmd;

	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_WIDGET);
	if (pix == slim_pix_nil) {
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}
	cmd = (TBrowserCommand_WidgetLogNotifyInfo *)in_cmd->u.User.fUserData;

	param_widget = TBrowser_LockLocalParam(self, pix);
	if (param_widget->fNotifyLogInfoCallback == slim_nil) {
		if (cmd->fNotifyInfo.fType == SLIM_APPLOG_MNGR_QUERY_UPDATE_START) {
			TBrowser_WidgetLogReplyToQueryUpdate(self, slim_true);
		}
	} else {
		(*param_widget->fNotifyLogInfoCallback)(self, &cmd->fNotifyInfo, param_widget->fNotifyLogInfoCallbackAux);
	}
	TBrowser_UnlockLocalParam(self, pix);

	return SLIM_E_OK;
}
#endif /* SLIM_CONFIG_USE_WIDGET_LOG */

static slim_int
BrowserCommandHandler_WidgetHandleCommand(TBrowserCommandHandler *in_handler, TBrowserCommand *in_cmd,
	TBrowserReply *in_reply)
{
	slim_int result;
	TBrowser *browser;

	browser = (TBrowser*)in_handler->fUserData;

	switch (in_cmd->fCommandID) {
	case SLIM_BRCOMMAND_QUERY_SETLOCATION:
		result = TBrowser_WidgetHandleSetLocation(browser, in_cmd, in_reply);
		break;
	case SLIM_BRCOMMAND_QUERY_OPEN_WINDOW:
		result = TBrowser_WidgetHandleOpenWindow(browser, in_cmd, in_reply);
		break;
	case SLIM_BRCOMMAND_NOTIFY_DELETE_WINDOW:
		result = TBrowser_WidgetHandleDeleteWindow(browser, in_cmd, in_reply);
		break;
	case SLIM_BRCOMMAND_WIDGET_NOTIFY_DISPLAY_DONE:
		result = TBrowser_WidgetHandleDisplayDone(browser, in_cmd, in_reply);
		break;
	case SLIM_BRCOMMAND_WIDGET_CHANGE_DISPLAY_STATE:
		result = TBrowser_WidgetHandleChangeDisplayState(browser, in_cmd, in_reply);
		break;
#ifdef SLIM_CONFIG_USE_WIDGET_UPDATE
	case SLIM_BRCOMMAND_NOTIFY_WIDGETCONTENT_UPDATECHECK_STATE:
		result = TBrowser_WidgetHandleNotifyWidgetContentUpdateCheckState(browser, in_cmd, in_reply);
		break;
	case SLIM_BRCOMMAND_NOTIFY_WIDGETPLAYER_UPDATECHECK_STATE:
		result = TBrowser_WidgetHandleNotifyWidgetPlayerUpdateCheckState(browser, in_cmd, in_reply);
		break;
#endif
#ifdef SLIM_CONFIG_USE_WIDGET_LOG
	case SLIM_BRCOMMAND_WIDGET_APPLOG_NOTIFY_INFO:
		result = TBrowser_WidgetHandleAppLogNotifyInfo(browser, in_cmd, in_reply);
		break;
#endif
	default:
		SLIM_ASSERT(slim_false);
		result = SLIM_E_OK;
		break;
	}

	return result;
}

static slim_bool
Browser_WidgetIsRelatedCommand(TBrowserCommand *in_cmd, slim_opaque in_aux)
{
	TBrowserWindow *window;

	switch (in_cmd->fCommandID) {
	case SLIM_BRCOMMAND_QUERY_SETLOCATION:
		window = TBrowserPane_BrowserWindow(in_cmd->u.SetLocation.fBrowserPane);
		break;
	case SLIM_BRCOMMAND_QUERY_OPEN_WINDOW:
		window = TBrowserPane_BrowserWindow(in_cmd->u.OpenWindow.fSrcPane);
		break;
	case SLIM_BRCOMMAND_NOTIFY_DELETE_WINDOW:
		window = in_cmd->u.DeleteWindow.fWindow;
		break;
	case SLIM_BRCOMMAND_WIDGET_NOTIFY_DISPLAY_DONE:
	case SLIM_BRCOMMAND_WIDGET_CHANGE_DISPLAY_STATE:
#ifdef SLIM_CONFIG_USE_WIDGET_UPDATE
	case SLIM_BRCOMMAND_NOTIFY_WIDGETCONTENT_UPDATECHECK_STATE:
	case SLIM_BRCOMMAND_NOTIFY_WIDGETPLAYER_UPDATECHECK_STATE:
#endif
#ifdef SLIM_CONFIG_USE_WIDGET_LOG
	case SLIM_BRCOMMAND_WIDGET_APPLOG_NOTIFY_INFO:
#endif
		return slim_true;
	default:
		return slim_false;
	}
	if (TBrowserWindow_WindowType(window) == SLIM_BRWIN_TYPE_WIDGET) {
		return slim_true;
	} else {
		return slim_false;
	}
}

SLIM_API void
TBrowser_SetNotifyDisplayDoneProc(TBrowser *self, TBrowser_NotifyDisplayDoneProc in_proc)
{
	TBRLocalParam_Widget *param_widget;
	slim_pix pix;
	
	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_WIDGET);
	SLIM_ASSERT(pix != slim_pix_nil);
	if (pix == slim_pix_nil) {
		return;
	}

	param_widget = TBrowser_LocateLocalParam(self, pix);
	param_widget->fNotifyDisplayDoneProc = in_proc;
	TBrowser_UnlocateLocalParam(self, pix);
}

SLIM_API void
TBrowser_SetWidgetChangeDisplayStateProc(TBrowser *self, TBrowser_WidgetChangeDisplayStateProc in_proc)
{
	TBRLocalParam_Widget *param_widget;
	slim_pix pix;
	
	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_WIDGET);
	SLIM_ASSERT(pix != slim_pix_nil);
	if (pix == slim_pix_nil) {
		return;
	}

	param_widget = TBrowser_LocateLocalParam(self, pix);
	param_widget->fChangeDisplayStateProc = in_proc;
	TBrowser_UnlocateLocalParam(self, pix);
}


#ifdef SLIM_CONFIG_USE_WIDGET_UPDATE
SLIM_API void
TBrowser_SetNotifyWidgetContentUpdateCheckStateProc(TBrowser *self, TBrowser_NotifyWidgetContentUpdateCheckStateProc in_proc)
{
	TBRLocalParam_Widget *param;
	slim_pix pix;
	
	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_WIDGET);
	SLIM_ASSERT(pix != slim_pix_nil);
	if (pix == slim_pix_nil) {
		return;
	}

	param = TBrowser_LocateLocalParam(self, pix);
	param->fNotifyWidgetContentUpdateCheckStateProc = in_proc;
	TBrowser_UnlocateLocalParam(self, pix);
}

SLIM_API void
TBrowser_SetNotifyWidgetPlayerUpdateCheckStateProc(TBrowser *self, TBrowser_NotifyWidgetPlayerUpdateCheckStateProc in_proc)
{
	TBRLocalParam_Widget *param;
	slim_pix pix;
	
	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_WIDGET);
	SLIM_ASSERT(pix != slim_pix_nil);
	if (pix == slim_pix_nil) {
		return;
	}

	param = TBrowser_LocateLocalParam(self, pix);
	param->fNotifyWidgetPlayerUpdateCheckStateProc = in_proc;
	TBrowser_UnlocateLocalParam(self, pix);
}
#endif /* SLIM_CONFIG_USE_WIDGET_UPDATE */


#ifdef SLIM_CONFIG_DEBUG_WIDGET_TEST
static void
Widget_TEST_Widget_IsAccessiblePort(void)
{
	slim_bool ok;
	TString port_str;

	port_str = String_NewCS(SLIM_T("100"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 99);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 100);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 101);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T(" 100"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 99);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 100);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 101);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T("100 "));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 99);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 100);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 101);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T(" 100 "));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 99);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 100);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 101);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T("10 0"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 10);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 100);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 0);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T("10a"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 10);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 0);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T("10j"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 10);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 0);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T("010"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 10);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 0);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T("-200"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 99);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T("100-"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 100);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T("2147483647"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 2147483647);
		SLIM_ASSERT(ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T("2147483648"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 0x80000000);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T("100-200"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 99);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 100);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 101);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 199);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 200);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 201);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T(" 100-200"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 99);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 100);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 101);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 199);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 200);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 201);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T("100-200 "));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 99);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 100);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 101);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 199);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 200);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 201);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T("100 -200"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 99);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 100);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 101);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 199);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 200);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 201);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T("100- 200"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 99);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 100);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 101);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 199);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 200);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 201);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T("10 0-200"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 99);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 100);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 101);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 199);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 200);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 201);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T("100-20 0"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 99);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 100);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 101);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 199);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 200);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 201);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T("010-200"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 9);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 10);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 11);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 199);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 200);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 201);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T("10-020"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 9);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 10);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 11);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 19);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 20);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 21);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T("10-20a"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 9);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 10);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 11);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 19);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 20);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 21);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T("10-20j"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 9);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 10);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 11);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 19);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 20);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 21);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T("200-100"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 99);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 100);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 101);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 199);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 200);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 201);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T("100-2147483647"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 99);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 100);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 101);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 2147483646);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 2147483647);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 0x80000000);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T("100-2147483648"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 99);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 100);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 101);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 2147483647);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 0x80000000);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T("100,200"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 99);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 100);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 101);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 199);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 200);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 201);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T("100, 200"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 99);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 100);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 101);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 199);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 200);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 201);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T("100 ,200"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 99);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 100);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 101);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 199);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 200);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 201);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T("100 , 200"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 99);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 100);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 101);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 199);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 200);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 201);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T("010,200"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 9);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 10);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 11);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 199);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 200);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 201);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T("100,020"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 99);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 100);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 101);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 19);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 20);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 21);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T(",100"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 99);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 100);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 101);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T("100,"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 99);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 100);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 101);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T("0,100"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, -1);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 0);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 1);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 99);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 100);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 101);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T("100,0"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, -1);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 0);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 1);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 99);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 100);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 101);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T("100,,200"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, 99);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 100);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 101);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 199);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 200);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 201);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}

	port_str = String_NewCS(SLIM_T("0-100"));
	if (port_str != slim_nil) {
		ok = Widget_IsAccessiblePort(port_str, -1);
		SLIM_ASSERT(!ok);
		ok = Widget_IsAccessiblePort(port_str, 0);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 100);
		SLIM_ASSERT(ok);
		ok = Widget_IsAccessiblePort(port_str, 101);
		SLIM_ASSERT(!ok);
		TString_Delete(port_str);
	}
}

SLIM_API void
Widget_TEST(void)
{
	Widget_TEST_Widget_IsAccessiblePort();
}
#endif /* SLIM_CONFIG_DEBUG_WIDGET_TEST */

#else
typedef slim_int slim_widget_avoid_compile_error;
#endif /* SLIM_CONFIG_USE_WIDGET */
