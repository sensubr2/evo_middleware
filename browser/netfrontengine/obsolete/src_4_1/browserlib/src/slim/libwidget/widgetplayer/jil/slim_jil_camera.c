/*
	slim_jil_camera.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_JIL_CAMERA
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/jil/camera/jil_camera_core.h>

#define SLIM_JIL_CAMERA_METHODS 4
#define SLIM_JIL_CAMERA_ATTRIBUTES 0

#define SLIM_JIL_CAMERA_PROPERTY_PATH SLIM_T("Widget.Multimedia.Camera")
#define SLIM_JIL_CAMERA_OBJECT_NAME SLIM_T("JILCamera")

#define SLIM_JIL_FEATURE_CAMERA SLIM_T("http://jil.org/jil/api/1.1.2/camera")
#define SLIM_JIL_FEATURE_CAMERA_CAPTUREIMAGE SLIM_T("http://jil.org/jil/api/1.1.2/camera.captureImage")
#define SLIM_JIL_FEATURE_CAMERA_SETWINDOW SLIM_T("http://jil.org/jil/api/1.1.2/camera.setWindow")
#define SLIM_JIL_FEATURE_CAMERA_STARTVIDEOCAPTURE SLIM_T("http://jil.org/jil/api/1.1.2/camera.startVideoCapture")
#define SLIM_JIL_FEATURE_CAMERA_STOPVIDEOCAPTURE SLIM_T("http://jil.org/jil/api/1.1.2/camera.stopVideoCapture")

static slim_char*
PlatformCharset_ToJSCharset(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_thread,
							slim_char *in_platform_string, slim_int *out_len)
{
	slim_char *to_char;
	slim_int from_charset, to_charset;
	slim_int to_len;

	SLIM_ASSERT(in_platform_string != slim_nil);

	from_charset = slimJSCustomPlatformCharSetPeer(in_user_data, in_instance_id);
	to_charset = TJSThread_CharSet((TJSThread)in_thread);

	to_char = JSCustom_CharSet_Convert(in_platform_string, slim_strlen(in_platform_string), to_charset, from_charset, &to_len);
	if (out_len != slim_nil) {
		*out_len = to_len;
	}

	return to_char;
}

static slim_int
Jil_Camera_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object, 
	slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	TBrowserWindow *window;
	slim_int ret;

	*out_object = slim_nil;

	window = WidgetJS_BrowserWindow((TJSThread)in_thread);
	ret = TBrowserWindow_JilCameraSetJSData(window, in_user_data, in_instance_id);

	return ret;
}

static void
Jil_Camera_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
}

static slim_int
Jil_Camera_captureImage(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_bool low_res;
	slim_char *conv_name;
	slim_int arg_type, ret;
	TJSCustomString file_name;
	TBrowserWindow *brw;

	SLIM_ASSERT(in_argc == 2);

	TJSCustomValue_SetNull(out_result);

	/* The 1st argument is disregarded. */

	arg_type = TJSCustomValue_Type(&in_argv[1]);
	if (arg_type != SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Camera_captureImage", "in_argv[1] must be BOOLEAN");
		return SLIM_E_OK;
	}
	low_res = TJSCustomValue_Boolean(&in_argv[1]);

	TJSCustomString_Initialize(&file_name);

	brw = WidgetJS_BrowserWindow((TJSThread)in_thread);
	ret = TBrowserWindow_JilCameraCaptureImage(brw, low_res, &file_name);
	if (ret != SLIM_E_OK) {
		if (ret == SLIM_PEER_E_BUSY || ret == SLIM_PEER_E_DENY) {
			ret = SLIM_E_OK;
		}
		TJSCustomString_Finalize(&file_name);
		return ret;
	}

	conv_name = PlatformCharset_ToJSCharset(in_user_data, in_instance_id, in_thread, TJSCustomString_String(&file_name), slim_nil);

	if (conv_name == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Camera_captureImage", "Insufficient memory");
		TJSCustomString_Finalize(&file_name);
		return SLIM_E_NOMEM;
	}

	TJSCustomValue_SetAllocString(out_result, conv_name);
	TJSCustomString_Finalize(&file_name);
	return SLIM_E_OK;
}

static slim_int
Jil_Camera_setWindow(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_int arg_type, ret;
	TJSObject object;
	TScriptEngineClass *engine_class;
	TBrowserWindow *brw;

	SLIM_ASSERT(in_argc == 1);

	TJSCustomValue_SetUndefined(out_result);

	arg_type = TJSCustomValue_Type(&in_argv[0]);
	if (arg_type != SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Camera_setWindow", "in_argv[0] must be OBJECT");
		return SLIM_E_OK;
	}
	object = (TJSObject)TJSCustomValue_Object(&in_argv[0]);
	engine_class = TJSThread_JSClass((TJSThread)in_thread);
	brw = WidgetJS_BrowserWindow((TJSThread)in_thread);

	ret = TBrowserWindow_JilCameraSetWindow(brw, engine_class, (TDOMObj)object);
	if (ret == SLIM_PEER_E_BUSY || ret == SLIM_PEER_E_DENY) {
		ret = SLIM_E_OK;
	}

	return ret;
}

static slim_int
Jil_Camera_startVideoCapture(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_bool low_res;
	slim_int arg_type, ret, max_time;
	slim_char *conv_name;
	TJSCustomString file_name;
	TBrowserWindow *brw;

	SLIM_ASSERT(in_argc == 4);

	TJSCustomValue_SetNull(out_result);

	/* The 1st & 4th argument is disregarded. */

	arg_type = TJSCustomValue_Type(&in_argv[1]);
	if (arg_type != SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Camera_startVideoCapture", "in_argv[1] must be BOOLEAN");
		return SLIM_E_OK;
	}
	low_res = TJSCustomValue_Boolean(&in_argv[1]);

	arg_type = TJSCustomValue_Type(&in_argv[2]);
	if (arg_type == SLIM_JSCUSTOMVALUE_TYPE_INTEGER) {
		max_time = TJSCustomValue_Integer(&in_argv[2]);
	} else {
		max_time = 0;
	}

	TJSCustomString_Initialize(&file_name);

	brw = WidgetJS_BrowserWindow((TJSThread)in_thread);
	ret = TBrowserWindow_JilCameraStartVideoCapture(brw, low_res, max_time, &file_name);
	if (ret != SLIM_E_OK) {
		if (ret == SLIM_PEER_E_BUSY || ret == SLIM_PEER_E_DENY) {
			ret = SLIM_E_OK;
		}
		TJSCustomString_Finalize(&file_name);
		return ret;
	}

	conv_name = PlatformCharset_ToJSCharset(in_user_data, in_instance_id, in_thread, TJSCustomString_String(&file_name), slim_nil);

	if (conv_name == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Camera_captureImage", "Insufficient memory");
		TJSCustomString_Finalize(&file_name);
		return SLIM_E_NOMEM;
	}

	TJSCustomValue_SetAllocString(out_result, conv_name);
	TJSCustomString_Finalize(&file_name);
	return SLIM_E_OK;
}

static slim_int
Jil_Camera_stopVideoCapture(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TBrowserWindow *brw;
	slim_int ret;

	SLIM_ASSERT(in_argc == 0);

	TJSCustomValue_SetUndefined(out_result);

	brw = WidgetJS_BrowserWindow((TJSThread)in_thread);
	ret = TBrowserWindow_JilCameraStopVideoCapture(brw);
	if (ret == SLIM_E_GENERIC || ret == SLIM_E_NOMEM) {
		return ret;
	}

	return SLIM_E_OK;
}

slim_bool
Jil_Camera_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	slim_int ret;
	TJSCustomObjectInfo object_info;
	TJSCustomMethodInfo method_list[SLIM_JIL_CAMERA_METHODS];

	slim_memset(method_list, 0, sizeof(TJSCustomMethodInfo) * SLIM_JIL_CAMERA_METHODS);
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

	method_list[0].fName = SLIM_T("captureImage");
#ifdef SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE
	method_list[0].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
#endif /* SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE */
	method_list[0].fArgs = 2;
	method_list[0].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[0].fArgType[1] = SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN;
	method_list[0].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[0].fInvokeProc = Jil_Camera_captureImage;
	method_list[0].fFeature = SLIM_JIL_FEATURE_CAMERA_CAPTUREIMAGE;

	method_list[1].fName = SLIM_T("setWindow");
#ifdef SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE
	method_list[1].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
#endif /* SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE */
	method_list[1].fArgs = 1;
	method_list[1].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[1].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[1].fInvokeProc = Jil_Camera_setWindow;
	method_list[1].fFeature = SLIM_JIL_FEATURE_CAMERA_SETWINDOW;

	method_list[2].fName = SLIM_T("startVideoCapture");
#ifdef SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE
	method_list[2].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
#endif /* SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE */
	method_list[2].fArgs = 4;
	method_list[2].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[2].fArgType[1] = SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN;
	method_list[2].fArgType[2] = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	method_list[2].fArgType[3] = SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN;
	method_list[2].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[2].fInvokeProc = Jil_Camera_startVideoCapture;
	method_list[2].fFeature = SLIM_JIL_FEATURE_CAMERA_STARTVIDEOCAPTURE;

	method_list[3].fName = SLIM_T("stopVideoCapture");
	method_list[3].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[3].fArgs = 0;
	method_list[3].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[3].fInvokeProc = Jil_Camera_stopVideoCapture;
	method_list[3].fFeature = SLIM_JIL_FEATURE_CAMERA_STOPVIDEOCAPTURE;

#ifdef SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE
	object_info.fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
#endif /* SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE */
	object_info.fName = SLIM_JIL_CAMERA_OBJECT_NAME;
	object_info.fReferableFromGlobal = slim_true;
	object_info.fNewProc = Jil_Camera_New;
	object_info.fDeleteProc = Jil_Camera_Delete;
	object_info.fMethods = SLIM_JIL_CAMERA_METHODS;
	object_info.fMethodList = method_list;
	object_info.fAttributes = SLIM_JIL_CAMERA_ATTRIBUTES;
	object_info.fAttributeList = slim_nil;
	object_info.fUserData = in_user_data;
	object_info.fFeature = SLIM_JIL_FEATURE_CAMERA;

	ret = TJSCustomManager_RegisterProperty(in_manager, SLIM_JIL_CAMERA_PROPERTY_PATH, &object_info);
	if (ret != SLIM_E_OK) {
		return slim_false;
	}
	return slim_true;
}

SLIM_API slim_int
TBrowser_JILCameraObjectGetViewPosition(TBrowser *self, TBrowserWindow *in_window, TRect *out_view_rect)
{
	slim_int ret;

	ret = TBrowserWindow_JilCameraGetViewPosition(in_window, out_view_rect);
	return ret;
}

SLIM_API slim_int
TBrowser_JILCameraObjectNotifyCaptureResult(TBrowser *self, TBrowserWindow *in_window, slim_char *in_file_name)
{
	TJSCustomValue value;
	TBrowserPane *root_pane;
	slim_opaque thread, user_data, instance_id;
	slim_char *conv_name;
	slim_int ret;

	root_pane = TBrowserWindow_RootPane(in_window);

	thread = JSCustom_NewJSThread(root_pane);
	if (thread == slim_nil) {
		return SLIM_E_NOMEM;
	}

	instance_id = TWidget_InstanceID(WidgetJS_Widget((TJSThread)thread));
	user_data = JSCustomObject_UserDataByPathCS(thread, slim_pix_nil, SLIM_JIL_CAMERA_PROPERTY_PATH);

	TJSCustomValue_Initialize(&value);
	if (in_file_name == slim_nil) {
		TJSCustomValue_SetNull(&value);
	} else {
		conv_name = PlatformCharset_ToJSCharset(user_data, instance_id, thread, in_file_name, slim_nil);
		if (conv_name == slim_nil) {
			TJSCustomValue_Finalize(&value);
			JSCustom_DeleteJSThread(thread);
			return SLIM_E_NOMEM;
		}
		TJSCustomValue_SetAllocString(&value, conv_name);
	}

	ret = JSCustom_InvokeCallbackCS(thread, SLIM_JIL_CAMERA_PROPERTY_PATH, SLIM_T("onCameraCaptured"), &value, 1);
	if (ret != SLIM_E_OK) {
		JSCustom_DeleteJSThread(thread);
		TJSCustomValue_Finalize(&value);
		return ret;
	}

	TJSCustomValue_Finalize(&value);
	return SLIM_E_OK;
}

SLIM_API void
TBrowser_JILCameraObjectNotifyStop(TBrowser *self, TBrowserWindow *in_window)
{
	TBrowserWindow_JilCameraNotifyStop(in_window);
}

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_JIL_CAMERA */
