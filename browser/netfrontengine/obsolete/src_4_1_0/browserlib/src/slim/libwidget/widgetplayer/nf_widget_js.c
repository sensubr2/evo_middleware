/*
	nf_widget_js.c
	Copyright(c) 2007-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file  nf_widget_js.c
 */

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_WIDGET
#include <slim/widget/widgetplayer/widget/widget.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/widget.h>

#ifdef SLIM_CONFIG_LOOM
#include <slim/private/widget/widgetplayer/widget/loom_vocab_widgetobjid.h>
#endif /* SLIM_CONFIG_LOOM */

#define WIDGET_PREFERENCE_RETURN_SIZE 128

TBrowserPane *
WidgetJS_BrowserPane(TJSThread in_thread)
{
	TJSContext context;
	TDOMBind *dom_bind;

	context = TJSThread_Context(in_thread);
	SLIM_ASSERT(context != slim_nil);

	dom_bind = (TDOMBind *)TJSContext_UserData(context);
	SLIM_ASSERT(dom_bind != slim_nil);

	return dom_bind->fSelfPane;
}

TBrowser *
WidgetJS_Browser(TJSThread in_thread)
{
	TBrowserPane *pane;

	pane = WidgetJS_BrowserPane(in_thread);
	SLIM_ASSERT(pane != slim_nil);

	return TBrowserPane_Browser(pane);
}

TBrowserWindow *
WidgetJS_BrowserWindow(TJSThread in_thread)
{
	TBrowserPane *pane;

	pane = WidgetJS_BrowserPane(in_thread);
	SLIM_ASSERT(pane != slim_nil);

	return TBrowserPane_BrowserWindow(pane);
}

TWidget
WidgetJS_Widget(TJSThread in_thread)
{
	slim_pix pix;
	TBrowser *browser;
	TBRLocalParam_WidgetWindow *param_window;
	TWidget widget;

	SLIM_ASSERT(in_thread != slim_nil);

	browser = WidgetJS_Browser(in_thread);
	SLIM_ASSERT(browser != slim_nil);

	pix = TBrowserWindow_FindLocalParam(WidgetJS_BrowserWindow(in_thread), SLIM_BRLCPRM_WIDGETWINDOW);
	SLIM_ASSERT(pix != slim_pix_nil);

	param_window = TBrowser_LocateLocalParam(browser, pix);
	widget = param_window->fWidget;
	TBrowser_UnlocateLocalParam(browser, pix);
	return widget;
}

TWidgetClass *
WidgetJS_WidgetClass(TJSThread in_thread)
{
	TWidget widget;

	widget = WidgetJS_Widget(in_thread);
	SLIM_ASSERT(widget != slim_nil);

	return TWidget_Class(widget);
}

TJSObject
WidgetJS_GetObjectSS(TJSThread in_thread, slim_char *in_path, slim_int in_len)
{
	TJSContext context;
	TJSObject global_object, parent_obj, child_obj;
	slim_split_ss path[2];
	slim_bool loop, ok;
	TJSGlueValue value;

	/* getting global object */
	context = TJSThread_Context(in_thread);
	SLIM_ASSERT(context != slim_nil);
	global_object = TJSContext_GObj(context);
	SLIM_ASSERT(global_object != slim_nil);

	/* search property */
	if (in_path == slim_nil) {
		return slim_nil;
	}

	parent_obj = global_object;

	SLIM_SPLIT_SS_SET(path[0], in_path, in_len);
	SLIM_SPLIT_SS_SET(path[1], slim_nil, 0);

	do {
		loop = slim_splboth_char(path, SLIM_C('.'));
		if (path[1].s == slim_nil || path[1].len <= 0) {
			return slim_nil;
		}
		ok = TJSObject_InvokeGetSS(in_thread, parent_obj, path[1].s, path[1].len, &value);
		if (!ok) {
			return slim_nil;
		}
		if (TJSGlueValue_IsNull(&value)) {
			return slim_nil;
		}

		child_obj = TJSGlueValue_Obj(&value);
		TJSGlueValue_DeleteNTS(&value);
		if (child_obj == js_obj_nil) {
			return slim_nil;
		}
		parent_obj = child_obj;
	} while (loop);

	return parent_obj;
}

/*
 * widget.openURL
 */
void
TJSWidgetObject_openURL(TJSThread in_thread, TJSObject in_this, TJSObject in_function,
	TJSGlueRegArray *in_reg)
{
	slim_char *str;
	slim_int len, charset;
	TJSString url;
	TBrowser *browser;
	TBrowserWindow *window;
	TWidgetClass *widget_class;
	TJSGlueValue v;

	SLIM_ASSERT(in_thread != slim_nil);
	SLIM_ASSERT(in_reg != slim_nil);

	SLIM_WIDGET_DEBUG_PLAYER_INFO1("TJSWidgetObject_openURL", "JavaScript Object (%08X)", in_this);

	if (TJSGlueRegArray_Length(in_reg) < 1) {
		SLIM_WIDGET_DEBUG_PLAYER_WARN0("TJSWidgetObject_openURL", "No arguments");
		goto error;
	}

	TJSGlueRegArray_GetItem(in_reg, 0, &v);
	if (!TJSGlueValue_IsNull(&v) && !TJSGlueValue_IsUndefined(&v)) {
		url = TJSGlueRegArray_ToString(in_thread, in_reg, 0);
		if (url == slim_nil) {
			return;
		}
	} else {
		if (TJSGlueValue_IsNull(&v)) {
			url = JSString_NewSS(SLIM_T("null"), 4);
			if (url == slim_nil) {
				SLIM_WIDGET_DEBUG_PLAYER_ERROR0("TJSWidgetObject_openURL", "Insufficient memory");
				TJSThread_SetMemoryError(in_thread);
				return;
			}
		} else {
			url = JSString_NewSS(SLIM_T("undefined"), 9);
			if (url == slim_nil) {
				SLIM_WIDGET_DEBUG_PLAYER_ERROR0("TJSWidgetObject_openURL", "Insufficient memory");
				TJSThread_SetMemoryError(in_thread);
				return;
			}
		}
	}

	browser = WidgetJS_Browser(in_thread);
	SLIM_ASSERT(browser != slim_nil);

	window = WidgetJS_BrowserWindow(in_thread);
	SLIM_ASSERT(window != slim_nil);

	widget_class = WidgetJS_WidgetClass(in_thread);
	SLIM_ASSERT(widget_class != slim_nil);

	len = TJSString_Length(url);
	str = TJSString_Lock(url);
	charset = TJSThread_CharSet(in_thread);
	SLIM_WIDGET_DEBUG_PLAYER_INFO2("TJSWidgetObject_openURL",
		"Call OpenURLProc with URI (%s), CharSet (%d)", str, charset);
	(void)(*widget_class->fInitInfo.fOpenURLProc)(browser, window, str, len, charset,
		widget_class->fInitInfo.fUserData);
	TJSString_Unlock(url);

#ifdef SLIM_CONFIG_LOOM
	TJSString_Delete(url);
#endif /* SLIM_CONFIG_LOOM */

	TJSThread_ReturnSetUndefined(in_thread);
	return;

error:
	TJSThread_SetFatalError(in_thread);
	return;
}

/*
 * widget.preferenceForKey
 */
void
TJSWidgetObject_preferenceForKey(TJSThread in_thread, TJSObject in_this, TJSObject in_function,
	TJSGlueRegArray *in_reg)
{
	slim_bool ok;
	slim_char *key_str, *value_str;
	slim_int key_len, value_len;
	TJSString key, value;
	TWidget widget;
	TJSGlueValue v;

	SLIM_ASSERT(in_thread != slim_nil);
	SLIM_ASSERT(in_reg != slim_nil);

	SLIM_WIDGET_DEBUG_PLAYER_INFO1("TJSWidgetObject_preferenceForKey", "JavaScript Object (%08X)",
		in_this);

	if (TJSGlueRegArray_Length(in_reg) < 1) {
		SLIM_WIDGET_DEBUG_PLAYER_WARN0("TJSWidgetObject_preferenceForKey", "No arguments");
		TJSThread_ReturnSetUndefined(in_thread);
		return;
	}

	TJSGlueRegArray_GetItem(in_reg, 0, &v);
	if (!TJSGlueValue_IsNull(&v) && !TJSGlueValue_IsUndefined(&v)) {
		key = TJSGlueRegArray_ToString(in_thread, in_reg, 0);
		if (key == slim_nil) {
			return;
		}
	} else {
		if (TJSGlueValue_IsNull(&v)) {
			key = JSString_NewSS(SLIM_T("null"), 4);
			if (key == slim_nil) {
				SLIM_WIDGET_DEBUG_PLAYER_ERROR0("TJSWidgetObject_preferenceForKey", "Insufficient memory");
				TJSThread_SetMemoryError(in_thread);
				return;
			}
		} else {
			key = JSString_NewSS(SLIM_T("undefined"), 9);
			if (key == slim_nil) {
				SLIM_WIDGET_DEBUG_PLAYER_ERROR0("TJSWidgetObject_preferenceForKey", "Insufficient memory");
				TJSThread_SetMemoryError(in_thread);
				return;
			}
		}
	}

	/* return undefined if key is an empty string */
	key_len = TJSString_Length(key);
	if (key_len <= 0) {
		SLIM_WIDGET_DEBUG_PLAYER_WARN0("TJSWidgetObject_preferenceForKey", "Empty key string");
#ifdef SLIM_CONFIG_LOOM
		TJSString_Delete(key);
#endif /* SLIM_CONFIG_LOOM */
		TJSThread_ReturnSetUndefined(in_thread);
		return;
	}

	widget = WidgetJS_Widget(in_thread);
	SLIM_ASSERT(widget != slim_nil);

	key_str = TJSString_Lock(key);
	ok = TWidget_GetPref(widget, key_str, key_len, &value_str, &value_len);
#ifdef SLIM_CONFIG_DEBUG_WIDGET
	if (ok) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO3("TJSWidgetObject_preferenceForKey", "Found (%s => %.*s)",
			key_str, value_len, value_str);
	} else {
		SLIM_WIDGET_DEBUG_PLAYER_INFO1("TJSWidgetObject_preferenceForKey", "Not found (%s)", key_str);
	}
#endif
	TJSString_Unlock(key);

#ifdef SLIM_CONFIG_LOOM
	TJSString_Delete(key);
#endif /* SLIM_CONFIG_LOOM */

	if (!ok) {
		TJSThread_ReturnSetUndefined(in_thread);
		return;
	}

	value = JSString_NewSS(value_str, value_len);
	if (value == slim_nil) {
		SLIM_WIDGET_DEBUG_PLAYER_ERROR0("TJSWidgetObject_preferenceForKey", "Insufficient memory");
		TJSThread_SetMemoryError(in_thread);
		return;
	}

	TJSThread_ReturnSetTS(in_thread, value);
}

static void
TJSWidgetObject_setPreferenceForKey_RemoveValue(TJSThread in_thread, TJSObject in_this,
	TJSObject in_function, TJSGlueRegArray *in_reg)
{
	slim_bool ok;
	slim_char *key_str;
	slim_int key_len;
	TJSString key;
	TWidget widget;

	key = TJSGlueRegArray_ToString(in_thread, in_reg, 1);
	if (key == slim_nil) {
		return;
	}

	widget = WidgetJS_Widget(in_thread);
	SLIM_ASSERT(widget != slim_nil);

	key_str = TJSString_Lock(key);
	key_len = TJSString_Length(key);
	ok = TWidget_RemovePref(widget, key_str, key_len);
#ifdef SLIM_CONFIG_DEBUG_WIDGET
	if (ok) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO1("TJSWidgetObject_setPreferenceForKey_RemoveValue",
			"Removed (%s)", key_str);
	} else {
		SLIM_WIDGET_DEBUG_PLAYER_WARN1("TJSWidgetObject_setPreferenceForKey_RemoveValue",
			"Not found (%s)", key_str);
	}
#endif
	TJSString_Unlock(key);

#ifdef SLIM_CONFIG_LOOM
	TJSString_Delete(key);
#endif /* SLIM_CONFIG_LOOM */

	TJSThread_ReturnSetBool(in_thread, ok);
}

static void
TJSWidgetObject_setPreferenceForKey_SetValue(TJSThread in_thread, TJSObject in_this,
	TJSObject in_function, TJSGlueRegArray *in_reg)
{
	slim_bool ok;
	slim_char *value_str, *key_str;
	slim_int value_len, key_len;
	TJSString value, key;
	TWidget widget;

	value = TJSGlueRegArray_ToString(in_thread, in_reg, 0);
	if (value == slim_nil) {
		return;
	}

	key = TJSGlueRegArray_ToString(in_thread, in_reg, 1);
	if (key == slim_nil) {
#ifdef SLIM_CONFIG_LOOM
		TJSString_Delete(value);
#endif /* SLIM_CONFIG_LOOM */
		return;
	}

	widget = WidgetJS_Widget(in_thread);
	SLIM_ASSERT(widget != slim_nil);

	value_str = TJSString_Lock(value);
	value_len = TJSString_Length(value);
	key_str = TJSString_Lock(key);
	key_len = TJSString_Length(key);
	ok = TWidget_SetPref(widget, key_str, key_len, value_str, value_len);
#ifdef SLIM_CONFIG_DEBUG_WIDGET
	if (ok) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO2("TJSWidgetObject_setPreferenceForKey_SetValue",
			"Set (%s => %s)", key_str, value_str);
	} else {
		SLIM_WIDGET_DEBUG_PLAYER_ERROR2("TJSWidgetObject_setPreferenceForKey_SetValue",
			"Failed (%s => %s)", key_str, value_str);
	}
#endif
	TJSString_Unlock(key);
	TJSString_Unlock(value);

#ifdef SLIM_CONFIG_LOOM
	TJSString_Delete(key);
	TJSString_Delete(value);
#endif /* SLIM_CONFIG_LOOM */

	TJSThread_ReturnSetBool(in_thread, ok);
}

/*
 * widget.setPreferenceForKey
 */
void
TJSWidgetObject_setPreferenceForKey(TJSThread in_thread, TJSObject in_this, TJSObject in_function,
	TJSGlueRegArray *in_reg)
{
	TJSGlueValue v;
	TJSString key;

	SLIM_ASSERT(in_thread != slim_nil);
	SLIM_ASSERT(in_reg != slim_nil);

	SLIM_WIDGET_DEBUG_PLAYER_INFO1("TJSWidgetObject_setPreferenceForKey",
		"JavaScript Object (%08X)", in_this);

	if (TJSGlueRegArray_Length(in_reg) < 2) {
		SLIM_WIDGET_DEBUG_PLAYER_WARN0("TJSWidgetObject_setPreferenceForKey",
			"value and key strings are required");
		TJSThread_ReturnSetBool(in_thread, slim_false);
		return;
	}

	TJSGlueRegArray_GetItem(in_reg, 1, &v);
	if (TJSGlueValue_IsNull(&v) || TJSGlueValue_IsUndefined(&v)) {
		SLIM_WIDGET_DEBUG_PLAYER_WARN0("TJSWidgetObject_setPreferenceForKey", "Invalid key");
		TJSThread_ReturnSetBool(in_thread, slim_false);
		return;
	}

	key = TJSGlueRegArray_ToString(in_thread, in_reg, 1);
	if (key == slim_nil) {
		return;
	}

	/* return false if key is an empty string */
	if (TJSString_Length(key) <= 0) {
		SLIM_WIDGET_DEBUG_PLAYER_WARN0("TJSWidgetObject_setPreferenceForKey", "Empty key string");
#ifdef SLIM_CONFIG_LOOM
		TJSString_Delete(key);
#endif /* SLIM_CONFIG_LOOM */
		TJSThread_ReturnSetBool(in_thread, slim_false);
		return;
	}

#ifdef SLIM_CONFIG_LOOM
	TJSString_Delete(key);
#endif /* SLIM_CONFIG_LOOM */

	TJSGlueRegArray_GetItem(in_reg, 0, &v);
	if (TJSGlueValue_IsNull(&v) || TJSGlueValue_IsUndefined(&v)) {
		SLIM_WIDGET_DEBUG_PLAYER_INFO0("TJSWidgetObject_setPreferenceForKey", "Try to remove");
		TJSWidgetObject_setPreferenceForKey_RemoveValue(in_thread, in_this, in_function, in_reg);
		return;
	}

	SLIM_WIDGET_DEBUG_PLAYER_INFO0("TJSWidgetObject_setPreferenceForKey", "Try to set");
	TJSWidgetObject_setPreferenceForKey_SetValue(in_thread, in_this, in_function, in_reg);
}

/*
 * TJSObjectClass::savePreferences
 */
void
TJSWidgetObject_savePreferences(TJSThread in_thread, TJSObject in_this, TJSObject in_function,
	TJSGlueRegArray *in_reg)
{
	slim_int result;
	TWidget widget;

	SLIM_ASSERT(in_thread != slim_nil);

	SLIM_WIDGET_DEBUG_PLAYER_INFO1("TJSWidgetObject_savePreferences", "JavaScript Object (%08X)",
		in_this);

	widget = WidgetJS_Widget(in_thread);
	SLIM_ASSERT(widget != slim_nil);

	/** @todo blocking... */
	result = TWidget_SavePref(widget);
	if (result != SLIM_E_OK) {
		if (result != SLIM_E_WOULDBLOCK) {
			SLIM_WIDGET_DEBUG_PLAYER_ERROR0("TJSWidgetObject_savePreferences", "Failed");
			TJSThread_SetFatalError(in_thread);
		}
		/* WOULDBLOCK when locking preference */
		return;
	}

	TJSThread_ReturnSetUndefined(in_thread);
}

/*
 * widget.maximize
 */
void
TJSWidgetObject_maximize(TJSThread in_thread, TJSObject in_this, TJSObject in_function, TJSGlueRegArray *in_reg)
{
	TBrowser *browser;
	TBrowserWindow *window;

	SLIM_ASSERT(in_thread);

	SLIM_WIDGET_DEBUG_PLAYER_INFO1("TJSWidgetObject_maximize", "JavaScript Object (%08X)", in_this);

	browser = WidgetJS_Browser(in_thread);
	SLIM_ASSERT(browser);

	window = WidgetJS_BrowserWindow(in_thread);
	SLIM_ASSERT(window);

	if (!TBrowser_PostWidgetChangeDisplayState(browser, window, SLIM_WIDGET_INVOKE_FLAG_MAXIMIZED)) {
		SLIM_WIDGET_DEBUG_PLAYER_ERROR0("TJSWidgetObject_maximize", "Fail to post command");
		TJSThread_SetMemoryError(in_thread);
		return;
	}

	TJSThread_ReturnSetUndefined(in_thread);
}

/*
 * widget.restore
 */
void
TJSWidgetObject_restore(TJSThread in_thread, TJSObject in_this, TJSObject in_function, TJSGlueRegArray *in_reg)
{
	TBrowser *browser;
	TBrowserWindow *window;

	SLIM_ASSERT(in_thread);

	SLIM_WIDGET_DEBUG_PLAYER_INFO1("TJSWidgetObject_restore", "JavaScript Object (%08X)", in_this);

	browser = WidgetJS_Browser(in_thread);
	SLIM_ASSERT(browser);

	window = WidgetJS_BrowserWindow(in_thread);
	SLIM_ASSERT(window);

	if (!TBrowser_PostWidgetChangeDisplayState(browser, window, SLIM_WIDGET_INVOKE_FLAG_NORMAL)) {
		SLIM_WIDGET_DEBUG_PLAYER_ERROR0("TJSWidgetObject_restore", "Fail to post command");
		TJSThread_SetMemoryError(in_thread);
		return;
	}

	TJSThread_ReturnSetUndefined(in_thread);
}

/*
 * widget.dock
 */
void
TJSWidgetObject_dock(TJSThread in_thread, TJSObject in_this, TJSObject in_function, TJSGlueRegArray *in_reg)
{
	TBrowser *browser;
	TBrowserWindow *window;

	SLIM_ASSERT(in_thread);

	SLIM_WIDGET_DEBUG_PLAYER_INFO1("TJSWidgetObject_dock", "JavaScript Object (%08X)", in_this);

	browser = WidgetJS_Browser(in_thread);
	SLIM_ASSERT(browser);

	window = WidgetJS_BrowserWindow(in_thread);
	SLIM_ASSERT(window);

	if (!TBrowser_PostWidgetChangeDisplayState(browser, window, SLIM_WIDGET_INVOKE_FLAG_DOCKED)) {
		SLIM_WIDGET_DEBUG_PLAYER_ERROR0("TJSWidgetObject_dock", "Fail to post command");
		TJSThread_SetMemoryError(in_thread);
		return;
	}

	TJSThread_ReturnSetUndefined(in_thread);
}

/* TWidgetJSClass */

void
WidgetJSWidget_Initialize(TWidgetJSClass *in_class)
{
	WidgetJSWidget_InitializeClassTables(in_class);
}

void
WidgetJSWidget_Finalize(TWidgetJSClass *in_class)
{
	WidgetJSWidget_FinalizeClassTables(in_class);
}

static slim_opaque
JSSecurityErrorObject_New(slim_opaque in_thrd)
{
	TJSThread thread;
	TJSClass *classe;
	TJSObject obj;

	classe = TJSThread_JSClass((TJSThread)in_thrd);

	thread = (TJSThread)in_thrd;
	obj = JSUserErrorObject_New(thread, TJSThread_ContextObject(thread), JS_OBJ_GCLOCK);
	if (obj != js_obj_nil) {
		JSCustom_JSObject_PutSS_SS(thread, obj, SLIM_T("name"), 4, SLIM_T("SecurityError"), 5, JS_A_NORMAL);
		JSCustom_JSObject_PutSS_SS(thread, obj, SLIM_T("message"), 7, SLIM_T("operation is inhibited"),
			22, JS_A_NORMAL);
		TJSObject_GCUnlock(classe, obj);
	}

	return (slim_opaque)obj;
}

#ifdef SLIM_CONFIG_USE_JS_CUSTOM
static slim_int
JSCustom_Widget_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
					slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	TJSThread thread;
	TJSObject context_object, widget_obj;
	TWidgetClass *widget_class;
	TJSGlueValue value;
	slim_bool ok;

	*out_object = (slim_opaque)0;
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Widget_New",
		"InstanceID (%08X), JavaScript Object (%08X)", in_instance_id, in_js_object);

	thread = (TJSThread)in_thread;
	context_object = TJSThread_ContextObject(thread);
	widget_obj = (TJSObject)in_js_object;
	widget_class = WidgetJS_WidgetClass(thread);

	ok = TJSObject_PutDelayCCodeObj(thread, widget_obj, context_object,
		widget_class->fJSWidgetClass.fJSWidgetObject_BindFunction, widget_class->fJSWidgetClass.fJSWidgetObject_Size_BindFunction);
	if (!ok) {
		goto memory_error;
	}
	/* widget.identifier */
	SLIM_ASSERT(sizeof(slim_int) == sizeof(slim_opaque));
	/* If makes difference between a size of slim_int and slim_opaque,
		please modify following lines. */
	ok = TJSGlueValue_SetInt(thread, &value, (slim_int)in_instance_id);
	if (!ok) {
		goto memory_error;
	}
	ok = JSCustom_JSObject_PutSS(thread, widget_obj, SLIM_T("identifier"), 10, &value,
							JS_A_DONTDELETE | JS_A_READONLY);
	if (!ok) {
		goto memory_error;
	}

	return SLIM_E_OK;

memory_error:
	SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Widget_New", "Insufficient memory");
	return SLIM_E_NOMEM;
}

slim_bool
JSCustom_Widget_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	slim_int result;
	TJSCustomObjectInfo obj_info;

	slim_memset(&obj_info, 0, sizeof(TJSCustomObjectInfo));

	obj_info.fReferableFromGlobal = slim_true;
	obj_info.fNewProc = JSCustom_Widget_New;
	obj_info.fDeleteProc = slim_nil;
	obj_info.fMethods = 0;
	obj_info.fMethodList = slim_nil;
	obj_info.fAttributes = 0;
	obj_info.fAttributeList = slim_nil;
	obj_info.fUserData = slim_nil;
	obj_info.fFeature = slim_nil;

	obj_info.fName = SLIM_T("widget");

	result = TJSCustomManager_AddCustomObject(in_manager, in_manager->fCustomObjRoot, SLIM_T("widget"), 6,
								&obj_info, SLIM_WIDGET_JSOBJECT_TYPE_WIDGET);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Widget_Register", "Failed");
		return slim_false;
	}

	result = TJSCustomManager_AddExceptionItem(in_manager, SLIM_WIDGET_JSOBJECT_TYPE_WIDGET, &JSSecurityErrorObject_New);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Widget_Register", "Failed");
		return slim_false;
	}

	return slim_true;
}
#endif /* SLIM_CONFIG_USE_JS_CUSTOM */
#else
typedef slim_int slim_widget_avoid_compile_error;
#endif /* SLIM_CONFIG_USE_WIDGET */
