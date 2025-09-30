/*
	slim_bondi_applauncher.c
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_BONDI_APPLAUNCHER
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/bondi/bondi.h>

#define SLIM_BONDI_APPLAUNCHER_METHODS 3
#define SLIM_BONDI_APPLAUNCHER_ATTRIBUTES 0

#define SLIM_BONDI_APPLAUNCHER SLIM_T("bondi.applauncher")
#define SLIM_BONDI_FEATURE_APPLAUNCHER SLIM_T("http://bondi.omtp.org/api/applauncher")
#define SLIM_BONDI_FEATURE_APPLAUNCHER_LAUNCH SLIM_T("http://bondi.omtp.org/api/applauncher.launch")
#define SLIM_BONDI_DEVICECAP_APPLAUNCHER_NUMS 1
#define SLIM_BONDI_DEVICECAP_APPLAUNCHER0 SLIM_T("applauncher.launch")

struct iTBondiAppLauncherObject_ {
	slim_int fWatchID;
	slim_opaque fAppHandle;
	slim_opaque fInstanceId;
	slim_opaque fJSObject;
	TBrowserPane *fPane;
};
typedef struct iTBondiAppLauncherObject_ iTBondiAppLauncherObject;
typedef struct iTBondiAppLauncherObject_ **TBondiAppLauncherObject;


struct TBondiAppLauncherStringArray_ {
	slim_char **fCStringArray;
	TJSCustomValue *fJSCustomArray;
	slim_int fLength;
};
typedef struct TBondiAppLauncherStringArray_ TBondiAppLauncherStringArray;

#define TBondiAppLauncherObject_Lock(self)		((iTBondiAppLauncherObject *)slim_handle_lock((slim_handle)(self)))
#define TBondiAppLauncherObject_Unlock(self)		(slim_handle_unlock((slim_handle)(self)))
#define TBondiAppLauncherObject_Locate(self)		((iTBondiAppLauncherObject *)slim_handle_locate((slim_handle)(self)))
#define TBondiAppLauncherObject_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

#define TBondiAppLauncherObject_JSObject(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiAppLauncherObject, fJSObject)))

enum {
	SLIM_BONDI_APPLAUNCHER_ASYNC_TYPE_LAUNCH_APPLICATION = 0,
	SLIM_BONDI_APPLAUNCHER_ASYNC_TYPE_GET_INSTALLED_APPLICATIONS,
	SLIM_BONDI_APPLAUNCHER_ASYNC_TYPES
};

#define SLIM_BONDI_APPLAUNCHER_CONSATTRIBUTES 0

static slim_int
TBondiAppLauncherObject_NotifySuccessLaunchApplication(TBondiAppLauncherObject self, slim_opaque in_fobj)
{
	iTBondiAppLauncherObject *iself;
	TBrowserPane *pane;
	slim_int ret;

	if (in_fobj == js_obj_nil) {
		return SLIM_E_NOTFOUND;
	}
	iself = TBondiAppLauncherObject_Lock(self);

	pane = iself->fPane;
	JSCUSTOM_ASSERT(pane != slim_nil);

	/* A argument is not clear. So this is temporaly implementation. */
	ret = TBrowserPane_InvokeCallback(pane, in_fobj, slim_nil, 0);

	TBondiAppLauncherObject_Unlock(self);

	return ret;
}


static slim_int
Bondi_AppLauncher_CreateStringArrayObject(TBrowserPane *in_pane, TBondiAppLauncherInstalledApplications *in_success_callback, slim_opaque *out_array_obj)
{
	slim_opaque array_obj;
	slim_opaque thread;
	TJSCustomValue value;
	slim_int i, ret;

	thread = JSCustom_NewJSThread(in_pane);
	if (thread == slim_nil) {
		return SLIM_E_NOMEM;
	}

	array_obj = JSCustom_ArrayObject_New(thread);
	if (array_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_AppLauncher_CreateStringArrayObject", "Insufficient memory");
		JSCustom_DeleteJSThread(thread);
		return SLIM_E_NOMEM;
	}
	for (i = 0; i < in_success_callback->fInstalledApps; i++) {
		TJSCustomValue_Initialize(&value);
		JSCUSTOM_ASSERT(in_success_callback->fInstalledAppList[i] != slim_nil);
		/* for safety */
		ret = SLIM_E_OK;
		if (in_success_callback->fInstalledAppList[i] != slim_nil) {
			TJSCustomValue_SetString(&value, in_success_callback->fInstalledAppList[i]);
			ret = JSCustom_ArrayObject_Append(array_obj, (slim_opaque)thread, &value, slim_nil);
		}
		TJSCustomValue_Finalize(&value);
		if (ret != SLIM_E_OK) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_AppLauncher_CreateStringArrayObject", "Insufficient memory");
			break;
		}
	}

	JSCustom_JSObjectGCUnlock(thread, array_obj);
	JSCustom_DeleteJSThread(thread);

	if (i == in_success_callback->fInstalledApps) {
		*out_array_obj = array_obj;
		return SLIM_E_OK;
	}
	return SLIM_E_GENERIC;
}

static slim_int
TBondiAppLauncherObject_NotifySuccessGetInstalledApplications(TBondiAppLauncherObject self, slim_opaque in_fobj, TBondiAppLauncherInstalledApplications *in_success_callback)
{
	iTBondiAppLauncherObject *iself;
	TBrowserPane *pane;
	slim_opaque string_array;
	TJSCustomValue value;
	slim_int ret;

	if (in_fobj == js_obj_nil) {
		return SLIM_E_NOTFOUND;
	}

	JSCUSTOM_ASSERT(in_success_callback != slim_nil);
	iself = TBondiAppLauncherObject_Lock(self);

	pane = iself->fPane;
	JSCUSTOM_ASSERT(pane != slim_nil);
	ret = Bondi_AppLauncher_CreateStringArrayObject(pane, in_success_callback, &string_array);

	if (ret == SLIM_E_OK) {
		TJSCustomValue_Initialize(&value);
		TJSCustomValue_SetObject(&value, string_array);
		ret = TBrowserPane_InvokeCallback(pane, in_fobj, &value, 1);
		TJSCustomValue_Finalize(&value);
	}

	TBondiAppLauncherObject_Unlock(self);

	return ret;
}

static slim_int
TBondiAppLauncherObject_NotifyError(TBondiAppLauncherObject self, slim_opaque in_fobj, slim_int in_async_type, slim_int in_error_code)
{
	iTBondiAppLauncherObject *iself;
	TBrowserPane *pane;
	slim_int ret, error;
	slim_char *message;

	if (in_fobj == js_obj_nil) {
		return SLIM_E_NOTFOUND;
	}

	iself = TBondiAppLauncherObject_Lock(self);

	pane = iself->fPane;
	JSCUSTOM_ASSERT(pane != slim_nil);

	ret = SLIM_E_OK;

	switch (in_error_code) {
	case SLIM_BONDI_APPLAUNCHERERROR_NOTFOUND:
		error = JS_BONDI_DEVICEAPIERROR_NOT_FOUND_ERROR;
		message = SLIM_T("NOT_FOUND_ERROR");
		break;
	case SLIM_BONDI_APPLAUNCHERERROR_INVALID_ARGUMENT_ERROR:
		error = JS_BONDI_DEVICEAPIERROR_INVALID_ARGUMENT_ERROR;
		message = SLIM_T("INVALID_ARGUMENT_ERROR");
		break;
	default:
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("TBrowser_AppLauncherObjectNotifyError", "Unknown Error Code");
		/* for safety */
		error = JS_BONDI_DEVICEAPIERROR_UNKNOWN_ERROR;
		message = SLIM_T("UNKNOWN_ERROR");
		break;
	}

	ret = TBrowserPane_InvokeErrorCallback(pane, in_fobj,
		SLIM_T("Error"), message, error);

	TBondiAppLauncherObject_Unlock(self);

	return ret;
}

static slim_int
Bondi_AppLauncher_NotifyCallback(slim_opaque in_obj, TJSCustomAsyncInfo in_info, slim_int in_notify_type,
				slim_opaque in_result_data, JSCustomNotifyAsyncResultData_DeleteProc in_proc)
{
	slim_handle func_list;
	slim_opaque *func_obj;
	slim_int type, ret;

	func_list = TJSCustomAsyncInfo_FuncObjList(in_info);
	JSCUSTOM_ASSERT(func_list != slim_nil);
	type = TJSCustomAsyncInfo_AsyncMethodType(in_info);

	func_obj = (slim_opaque *)slim_handle_lock(func_list);

	if (in_notify_type == SLIM_JSCUSTOM_NOTIFY_TYPE_SUCCESS) {
		switch (type) {
		case SLIM_BONDI_APPLAUNCHER_ASYNC_TYPE_LAUNCH_APPLICATION:
			ret = TBondiAppLauncherObject_NotifySuccessLaunchApplication((TBondiAppLauncherObject)in_obj, func_obj[0]);
			break;
		case SLIM_BONDI_APPLAUNCHER_ASYNC_TYPE_GET_INSTALLED_APPLICATIONS:
			ret = TBondiAppLauncherObject_NotifySuccessGetInstalledApplications((TBondiAppLauncherObject)in_obj, func_obj[0],
					(TBondiAppLauncherInstalledApplications *)in_result_data);
			break;
		default:
			ret = SLIM_E_GENERIC;
			JSCUSTOM_ASSERT(slim_false);
		}
	} else if (in_notify_type == SLIM_JSCUSTOM_NOTIFY_TYPE_ERROR) {
		ret = TBondiAppLauncherObject_NotifyError((TBondiAppLauncherObject)in_obj, func_obj[1], type, (slim_int)in_result_data);
	} else {
		JSCUSTOM_ASSERT(slim_false);
		ret = SLIM_E_OK;
	}

	slim_handle_unlock(func_list);

	return ret;
}

static slim_int Bondi_AppLauncher_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
	slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	slim_handle obj;
	iTBondiAppLauncherObject *iobj;
	TBrowserPane *pane;
	slim_opaque app_handle;
	slim_int result;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_AppLauncher_New",
		"InstanceID (%08X), Object (%08X)", in_instance_id, in_custom_data);

	obj = slim_nil;

	obj = slim_handle_alloc(sizeof(iTBondiAppLauncherObject));
	if (obj == slim_nil) {
		result = SLIM_E_NOMEM;
		goto error;
	}

	pane = JSCustom_GetBrowserPane(in_thread);

	result = slimBondiAppLauncherObjectNewPeer(in_user_data, in_instance_id, &app_handle);
	if (result != SLIM_E_OK) {
		goto error;
	}

	iobj = TBondiAppLauncherObject_Lock(obj);
	iobj->fAppHandle = app_handle;
	iobj->fInstanceId = in_instance_id;
	iobj->fJSObject = in_js_object;
	iobj->fPane = pane;
	TBondiAppLauncherObject_Unlock(obj);

	*out_object = (slim_opaque)obj;

	return SLIM_E_OK;
error:
	if (obj != slim_nil) {
		slim_handle_free(obj);
	}

#ifdef SLIM_CONFIG_DEBUG_WIDGET
	if (result == SLIM_E_NOMEM) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_AppLauncher_New", "Insufficient memory");
	} else {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_AppLauncher_New", "Failed");
	}
#endif /* SLIM_CONFIG_DEBUG_WIDGET */

	return result;
}

static void
Bondi_AppLauncher_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	iTBondiAppLauncherObject *iapplauncher;
	slim_opaque app_handle;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Bondi_AppLauncher_Delete", "Custom Object (%08X)", in_object);

	iapplauncher = TBondiAppLauncherObject_Locate((slim_handle)in_object);
	app_handle = iapplauncher->fAppHandle;
	TBondiAppLauncherObject_Unlocate((slim_handle)in_object);

	slimBondiAppLauncherObjectDeletePeer(in_user_data, app_handle);

	slim_handle_free((slim_handle)in_object);
}

static slim_int
Bondi_AppLauncher_Cancel(slim_opaque in_obj, TJSCustomAsyncInfo in_info, slim_opaque in_thread,
					 TJSCustomValue *out_result)
{
	return SLIM_E_OK;
}

#define TBondiAppLauncherStringArray_CStringAray(self)  ((self)->fCStringArray)
#define TBondiAppLauncherStringArray_Length(self)  ((self)->fLength)

void
TBondiAppLauncherStringArray_Initialize(TBondiAppLauncherStringArray *self)
{
	self->fCStringArray = slim_nil;
	self->fJSCustomArray = slim_nil;
	self->fLength = 0;
}

void
TBondiAppLauncherStringArray_Finalize(TBondiAppLauncherStringArray *self)
{
	slim_int i;
	TJSCustomValue *jscustom_ary;
	jscustom_ary = self->fJSCustomArray;

	if (self->fLength == 0) {
		JSCUSTOM_ASSERT(self->fCStringArray == slim_nil);
		JSCUSTOM_ASSERT(self->fJSCustomArray == slim_nil);
		return;
	}
	JSCUSTOM_ASSERT(self->fCStringArray != slim_nil);
	JSCUSTOM_ASSERT(self->fJSCustomArray != slim_nil);

	for(i = 0; i < self->fLength; i++) {
		JSCUSTOM_ASSERT(TJSCustomValue_Type(jscustom_ary) == SLIM_JSCUSTOMVALUE_TYPE_STRING);
		TJSCustomValue_Finalize(jscustom_ary);
		jscustom_ary++;
	}
	slim_memory_free(self->fJSCustomArray);
	slim_memory_free(self->fCStringArray);

	self->fCStringArray = slim_nil;
	self->fJSCustomArray = slim_nil;
	self->fLength = 0;
}

static slim_int
TBondiAppLauncherStringArray_ConvertFromJSObject(TBondiAppLauncherStringArray *self, slim_opaque in_thread, slim_opaque in_ary_obj)
{
	slim_int ret, i;
	slim_char **cstring_ary;
	TJSCustomValue *jscustom_ary;

	JSCUSTOM_ASSERT(self->fCStringArray == slim_nil);
	JSCUSTOM_ASSERT(self->fJSCustomArray == slim_nil);
	JSCUSTOM_ASSERT(self->fLength == 0);

	self->fLength = JSCustom_ArrayObject_GetLength(in_ary_obj, in_thread);
	if (self->fLength <= 0) {
		return SLIM_E_OK;
	}
	self->fCStringArray = (slim_char **)slim_memory_alloc(self->fLength * sizeof(slim_char *));
	if (self->fCStringArray == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto error;
	}
	self->fJSCustomArray = (TJSCustomValue *)slim_memory_alloc(self->fLength * sizeof(TJSCustomValue));
	if (self->fJSCustomArray == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto error;
	}

	cstring_ary = self->fCStringArray;
	jscustom_ary = self->fJSCustomArray;
	for (i = 0; i < self->fLength; i++) {
		TJSCustomValue_Initialize(jscustom_ary);
		ret = JSCustom_ArrayObject_GetCustomValue(in_ary_obj, in_thread, i, SLIM_JSCUSTOMVALUE_TYPE_STRING, jscustom_ary);
		if (ret != SLIM_E_OK) {
			goto error2;
		}
		if (TJSCustomValue_Type(jscustom_ary) != SLIM_JSCUSTOMVALUE_TYPE_STRING) {
			TJSCustomValue_Finalize(jscustom_ary);
			goto error2;
		}
		*cstring_ary = TJSCustomValue_String(jscustom_ary);
		jscustom_ary++;
		cstring_ary++;
	}
	return SLIM_E_OK;

error2:
	jscustom_ary--;
	for (i = i - 1; i >= 0; i--) {
		TJSCustomValue_Finalize(jscustom_ary);
		jscustom_ary--;
	}
error:
	slim_memory_free(self->fCStringArray);
	slim_memory_free(self->fJSCustomArray);
	self->fCStringArray = slim_nil;
	self->fJSCustomArray = slim_nil;
	self->fLength = 0;
	return SLIM_E_NOMEM;
}

static slim_int
Bondi_AppLauncher_launchApplication(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	iTBondiAppLauncherObject *iapplauncher;
	slim_opaque app_handle, cancel_obj, success_callback, error_callback;
	slim_char *uri_str, **param_ary_cstr;
	slim_opaque obj_list[2];
	TJSCustomAsyncParam param;
	slim_int type, index, ret, param_ary_len;
	slim_pix pix;
	TBondiAppLauncherStringArray param_ary;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi AppLauncher_launchApplaication",
		"InstanceID(%08X), Custom Object (%08X)", in_instance_id, in_object);

	JSCUSTOM_ASSERT(in_argc == 4);

	iapplauncher = TBondiAppLauncherObject_Locate((slim_handle)in_object);
	app_handle = iapplauncher->fAppHandle;
	TBondiAppLauncherObject_Unlocate((slim_handle)in_object);

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
		success_callback = TJSCustomValue_Object(&in_argv[0]);
	} else {
		success_callback = js_obj_nil;
	}

	type = TJSCustomValue_Type(&in_argv[1]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
		error_callback = TJSCustomValue_Object(&in_argv[1]);
	} else {
		error_callback = js_obj_nil;
	}

	type = TJSCustomValue_Type(&in_argv[2]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_STRING) {
		uri_str = TJSCustomValue_String(&in_argv[2]);
	} else {
		uri_str = slim_nil;
	}

	TBondiAppLauncherStringArray_Initialize(&param_ary);
	type = TJSCustomValue_Type(&in_argv[3]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
		ret = TBondiAppLauncherStringArray_ConvertFromJSObject(&param_ary, in_thread, TJSCustomValue_Object(&in_argv[3]));
		if (ret != SLIM_E_OK) {
			goto error;
		}
	}

	obj_list[0] = success_callback;
	obj_list[1] = error_callback;

	slim_memset(&param, 0, sizeof(TJSCustomAsyncParam));
	param.fAsyncMethodType = SLIM_BONDI_APPLAUNCHER_ASYNC_TYPE_LAUNCH_APPLICATION;
	param.fCustomObject = in_object;
	param.fCustomJSObject = TBondiAppLauncherObject_JSObject((TBondiAppLauncherObject)in_object);
	param.fFuncObjs = 2;
	param.fFuncObj = obj_list;
	param.fNotifyProc = Bondi_AppLauncher_NotifyCallback;
	param.fPendingProc = Bondi_AppLauncher_Cancel;

	pix = JSCustom_NewAsyncInfo(in_thread, &param, &index);
	if (pix == slim_pix_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_AppLauncher_LaunchApplication", "Insufficient memory");
		ret = SLIM_E_NOMEM;
		goto error;
	}

	cancel_obj = JSCustom_NewAsyncPendingObject(in_thread, (slim_opaque)index);
	if (cancel_obj == slim_nil) {
		JSCustom_DeleteAsyncInfo(in_thread, pix);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_AppLauncher_LaunchApplication", "Insufficient memory");
		ret = SLIM_E_NOMEM;
		goto error;
	}

	param_ary_cstr = TBondiAppLauncherStringArray_CStringAray(&param_ary);
	param_ary_len = TBondiAppLauncherStringArray_Length(&param_ary);
	ret = slimBondiAppLauncherObjectLaunchApplicationPeer(in_user_data, in_instance_id, app_handle, uri_str,
						param_ary_cstr, param_ary_len, (slim_opaque)index);
	if (ret != SLIM_E_OK) {
		JSCustom_JSObjectGCUnlock(in_thread, cancel_obj);
		JSCustom_DeleteAsyncInfo(in_thread, pix);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_AppLauncher_LaunchApplication", "Failed");
		goto error;
	}

	TJSCustomValue_SetObject(out_result, (slim_opaque)cancel_obj);
	JSCustom_JSObjectGCUnlock(in_thread, cancel_obj);

	TBondiAppLauncherStringArray_Finalize(&param_ary);

	return ret;

error:
	TBondiAppLauncherStringArray_Finalize(&param_ary);
	return ret;
}

static slim_int
Bondi_AppLauncher_getInstalledApplications(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	iTBondiAppLauncherObject *iapplauncher;
	slim_opaque success_callback, error_callback, cancel_obj;
	slim_opaque obj_list[2];
	TJSCustomAsyncParam param;
	slim_int type, ret, index;
	slim_pix pix;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi AppLauncher_getInstalledApplications",
		"InstanceID(%08X), Custom Object (%08X)", in_instance_id, in_object);

	JSCUSTOM_ASSERT(in_argc == 2);

	iapplauncher = TBondiAppLauncherObject_Locate((slim_handle)in_object);
	TBondiAppLauncherObject_Unlocate((slim_handle)in_object);

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
		success_callback = TJSCustomValue_Object(&in_argv[0]);
	} else {
		success_callback = js_obj_nil;
	}

	type = TJSCustomValue_Type(&in_argv[1]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
		error_callback = TJSCustomValue_Object(&in_argv[1]);
	} else {
		error_callback = js_obj_nil;
	}

	obj_list[0] = success_callback;
	obj_list[1] = error_callback;

	slim_memset(&param, 0, sizeof(TJSCustomAsyncParam));
	param.fAsyncMethodType = SLIM_BONDI_APPLAUNCHER_ASYNC_TYPE_GET_INSTALLED_APPLICATIONS;
	param.fCustomObject = in_object;
	param.fCustomJSObject = TBondiAppLauncherObject_JSObject((TBondiAppLauncherObject)in_object);
	param.fFuncObjs = 2;
	param.fFuncObj = obj_list;
	param.fNotifyProc = Bondi_AppLauncher_NotifyCallback;
	param.fPendingProc = slim_nil;

	pix = JSCustom_NewAsyncInfo(in_thread, &param, &index);
	if (pix == slim_pix_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_AppLauncher_getInstalledApplications", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	cancel_obj = JSCustom_NewAsyncPendingObject(in_thread, (slim_opaque)index);
	if (cancel_obj == slim_nil) {
		JSCustom_DeleteAsyncInfo(in_thread, pix);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_AppLauncher_getInstalledApplications", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	ret = slimBondiAppLauncherObjectGetInstalledApplicationsPeer(in_user_data, in_instance_id, in_object, (slim_opaque)index);
	if (ret != SLIM_E_OK) {
		JSCustom_JSObjectGCUnlock(in_thread, cancel_obj);
		JSCustom_DeleteAsyncInfo(in_thread, pix);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_AppLauncher_getInstalledApplications", "Failed");
		return ret;
	}
	JSCustom_JSObjectGCUnlock(in_thread, cancel_obj);
	return SLIM_E_OK;
}

static slim_int
Bondi_AppLauncher_getDefaultApplication(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	iTBondiAppLauncherObject *iapplauncher;
	slim_char *mime_str;
	slim_int type, ret, len;
	slim_char *path;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi AppLauncher_getDefauleApplcation",
		"InstanceID(%08X), Custom Object (%08X)", in_instance_id, in_object);

	JSCUSTOM_ASSERT(in_argc == 1);

	iapplauncher = TBondiAppLauncherObject_Locate((slim_handle)in_object);
	TBondiAppLauncherObject_Unlocate((slim_handle)in_object);

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_STRING) {
		mime_str = TJSCustomValue_String(&in_argv[0]);
	} else {
		mime_str = slim_nil;
	}

	len = 0;
	ret = slimBondiAppLauncherObjectGetDefaultApplicationPeer(in_user_data, in_instance_id, in_object,
		mime_str, slim_nil, &len);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_AppLauncher_getDefaultApplication", "Failed");
		return ret;
	}

	path = slim_memory_alloc(len);
	if (path == slim_nil) {
		return SLIM_E_NOMEM;
	}

	ret = slimBondiAppLauncherObjectGetDefaultApplicationPeer(in_user_data, in_instance_id, in_object,
						mime_str, path, &len);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_AppLauncher_getDefaultApplication", "Failed");
		return ret;
	}

	TJSCustomValue_SetString(out_result, path);

	slim_memory_free(path);

	return SLIM_E_OK;
}

slim_bool
Bondi_AppLauncher_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	slim_int result;
	TJSCustomObjectInfo object_info;
	TJSCustomMethodInfo method_list[SLIM_BONDI_APPLAUNCHER_METHODS];

	slim_memset(method_list, 0, sizeof(TJSCustomMethodInfo) * SLIM_BONDI_APPLAUNCHER_METHODS);
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

	method_list[0].fName = SLIM_T("launchApplication");
	method_list[0].fArgs = 4;
	method_list[0].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[0].fArgType[1] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[0].fArgType[2] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[0].fArgType[3] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[0].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[0].fInvokeProc = Bondi_AppLauncher_launchApplication;
	method_list[0].fFeature = SLIM_BONDI_FEATURE_APPLAUNCHER_LAUNCH;

	method_list[1].fName = SLIM_T("getInstalledApplications");
	method_list[1].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[1].fArgs = 2;
	method_list[1].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[1].fArgType[1] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[1].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[1].fInvokeProc = Bondi_AppLauncher_getInstalledApplications;
	method_list[1].fFeature = slim_nil;

	method_list[2].fName = SLIM_T("getDefaultApplication");
	method_list[2].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[2].fArgs = 1;
	method_list[2].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[2].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[2].fInvokeProc = Bondi_AppLauncher_getDefaultApplication;
	method_list[2].fFeature = slim_nil;

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	method_list[0].fDeviceCaps = SLIM_BONDI_DEVICECAP_APPLAUNCHER_NUMS;
	method_list[0].fDeviceCap[0] = SLIM_BONDI_DEVICECAP_APPLAUNCHER0;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	/* no attribute */

	object_info.fName = SLIM_T("AppLauncher");
	object_info.fReferableFromGlobal = slim_true;
	object_info.fNewProc = Bondi_AppLauncher_New;
	object_info.fDeleteProc = Bondi_AppLauncher_Delete;
	object_info.fMethods = SLIM_BONDI_APPLAUNCHER_METHODS;
	object_info.fMethodList = method_list;
	object_info.fAttributes = SLIM_BONDI_APPLAUNCHER_ATTRIBUTES;
	object_info.fAttributeList = slim_nil;
	object_info.fUserData = in_user_data;
	object_info.fFeature = SLIM_BONDI_FEATURE_APPLAUNCHER;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_BONDI_APPLAUNCHER, &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_AppLauncher_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("Bondi_AppLauncher_Register", "bondi.applauncher is registered");
	return slim_true;
}

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_BONDI_GEOLOCATION */
