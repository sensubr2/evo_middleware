/*
	slim_bondi_geolocation.c
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_BONDI_GEOLOCATION
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/bondi/bondi.h>

#define SLIM_BONDI_GEOLOCATION_METHODS 3
#define SLIM_BONDI_GEOLOCATION_ATTRIBUTES 0

#define SLIM_BONDI_GEOLOCATION SLIM_T("bondi.geolocation")
#define SLIM_BONDI_FEATURE_GEOLOCATION SLIM_T("http://bondi.omtp.org/api/geolocation")
#define SLIM_BONDI_FEATURE_GEOLOCATION_POSITION SLIM_T("http://bondi.omtp.org/api/geolocation.position")
#define SLIM_BONDI_DEVICECAP_GEOLOCATION_NUMS 1
#define SLIM_BONDI_DEVICECAP_GEOLOCATION0 SLIM_T("location.position")

struct iTBondiGeolocationObject_ {
	slim_int fWatchID;
	slim_opaque fAppHandle;
	slim_opaque fInstanceId;
	slim_opaque fJSObject;
	TBrowserPane *fPane;
};
typedef struct iTBondiGeolocationObject_ iTBondiGeolocationObject;
typedef struct iTBondiGeolocationObject_ **TBondiGeolocationObject;

#define TBondiGeolocationObject_Lock(self)		((iTBondiGeolocationObject *)slim_handle_lock((slim_handle)(self)))
#define TBondiGeolocationObject_Unlock(self)		(slim_handle_unlock((slim_handle)(self)))
#define TBondiGeolocationObject_Locate(self)		((iTBondiGeolocationObject *)slim_handle_locate((slim_handle)(self)))
#define TBondiGeolocationObject_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

#define TBondiGeolocationObject_JSObject(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiGeolocationObject, fJSObject)))

enum {
	SLIM_BONDI_GEOLOCATION_ASYNC_TYPE_GETCURRENT = 0,
	SLIM_BONDI_GEOLOCATION_ASYNC_TYPE_WATCH,
	SLIM_BONDI_GEOLOCATION_ASYNC_TYPES
};

#define SLIM_BONDI_GEOLOCATION_CONSATTRIBUTES 0

static void
TBondiGeolocationPositionOptions_Initialize(TBondiGeolocationPositionOptions *self)
{
	self->fTimeout = -1;
	self->fMaximumAge = 0;
	self->fEnableHighAccuracy = slim_false;
}

static slim_int
Bondi_Geolocation_Position_UserObjectToJSObject(slim_opaque in_thrd, TBondiGeolocationPosition *in_obj, slim_opaque *out_pos_obj)
{

	slim_opaque coords_obj;
	TJSCustomValue js_value;
	TJSGlueValue jsg_value;
	slim_int ret;
	slim_bool ok;

	ret = SLIM_E_OK;
	
	TJSCustomValue_Initialize(&js_value);

	*out_pos_obj = JSCustom_NewJSObject(in_thrd);
	if (*out_pos_obj == js_obj_nil) {
		ret = SLIM_E_NOMEM;
		goto bailout;
	}

	coords_obj = JSCustom_NewJSObject(in_thrd);
	if (coords_obj == js_obj_nil) {
		JSCustom_JSObjectGCUnlock(in_thrd, *out_pos_obj);
		ret = SLIM_E_NOMEM;
		goto bailout;
	}


	TJSCustomValue_SetDouble(&js_value, in_obj->fCoords.fLatitude);
	ret = JSCustom_JSObject_PutCS_CustomValue(coords_obj, in_thrd, SLIM_T("latitude"), &js_value, slim_true);
	if (ret != SLIM_E_OK) {
		goto bailout_gc;
	}

	TJSCustomValue_SetDouble(&js_value, in_obj->fCoords.fLongitude);
	ret = JSCustom_JSObject_PutCS_CustomValue(coords_obj, in_thrd, SLIM_T("longitude"), &js_value, slim_true);
	if (ret != SLIM_E_OK) {
		goto bailout_gc;
	}

	TJSCustomValue_SetDouble(&js_value, in_obj->fCoords.fAltitude);
	ret = JSCustom_JSObject_PutCS_CustomValue(coords_obj, in_thrd, SLIM_T("altitude"), &js_value, slim_true);
	if (ret != SLIM_E_OK) {
		ret = SLIM_E_NOMEM;
		goto bailout_gc;
	}

	TJSCustomValue_SetDouble(&js_value, in_obj->fCoords.fAccuracy);
	ret = JSCustom_JSObject_PutCS_CustomValue(coords_obj, in_thrd, SLIM_T("accuracy"), &js_value, slim_true);
	if (ret != SLIM_E_OK) {
		ret = SLIM_E_NOMEM;
		goto bailout_gc;
	}

	TJSCustomValue_SetDouble(&js_value, in_obj->fCoords.fAltitudeAccuracy);
	ret = JSCustom_JSObject_PutCS_CustomValue(coords_obj, in_thrd, SLIM_T("altitudeAccuracy"),  &js_value, slim_true);
	if (ret != SLIM_E_OK) {
		ret = SLIM_E_NOMEM;
		goto bailout_gc;
	}

	TJSCustomValue_SetDouble(&js_value, in_obj->fCoords.fHeading);
	ret = JSCustom_JSObject_PutCS_CustomValue(coords_obj, in_thrd, SLIM_T("heading"), &js_value, slim_true);
	if (ret != SLIM_E_OK) {
		ret = SLIM_E_NOMEM;
		goto bailout_gc;
	}

	TJSCustomValue_SetDouble(&js_value, in_obj->fCoords.fSpeed);
	ret = JSCustom_JSObject_PutCS_CustomValue(coords_obj, in_thrd, SLIM_T("speed"), &js_value, slim_true);
	if (ret != SLIM_E_OK) {
		ret = SLIM_E_NOMEM;
		goto bailout_gc;
	}

	TJSCustomValue_SetObject(&js_value,  coords_obj);
	ret = JSCustom_JSObject_PutCS_CustomValue(*out_pos_obj, in_thrd, SLIM_T("coords"), &js_value, slim_true);
	if (ret != SLIM_E_OK) {
		ret = SLIM_E_NOMEM;
		goto bailout_gc;
	}

	/* TODO : Use JSCustomValue */
	ok = TJSGlueValue_SetNewDateObj((TJSThread)in_thrd, &jsg_value, &in_obj->fTimestamp);
	ok = ok && JSCustom_JSObject_PutSS((TJSThread)in_thrd, (TJSObject)(*out_pos_obj), SLIM_T("timestamp"), 9, &jsg_value, JS_A_READONLY | JS_A_DONTDELETE);
	if (!ok) {
		ret = SLIM_E_NOMEM;
		goto bailout_gc;
	}

	JSCustom_JSObjectGCUnlock(in_thrd, coords_obj);

bailout_gc:
	if (ret == SLIM_E_NOMEM) {
		/* error */
		JSCustom_JSObjectGCUnlock(in_thrd, *out_pos_obj);
		JSCustom_JSObjectGCUnlock(in_thrd, coords_obj);
	}
bailout:
	TJSCustomValue_Finalize(&js_value);
	return ret;
}

static slim_int
TBondiGeolocationObject_NotifySuccess(TBondiGeolocationObject self, slim_opaque in_fobj, slim_int in_async_type, TBondiGeolocationPosition *in_position)
{
	iTBondiGeolocationObject *iself;
	TBrowserPane *pane;
	TJSCustomValue arg;
	slim_int ret;
	slim_opaque thread;
	slim_opaque pos_obj;

	if (in_fobj == js_obj_nil) {
		return SLIM_E_NOTFOUND;
	}
	iself = TBondiGeolocationObject_Lock(self);

	pane = iself->fPane;
	JSCUSTOM_ASSERT(pane != slim_nil);

	thread = JSCustom_NewJSThread(pane);
	if (thread == slim_nil) {
		TBondiGeolocationObject_Unlock(self);
		return SLIM_E_NOMEM;
	}

	ret = Bondi_Geolocation_Position_UserObjectToJSObject(thread, in_position, &pos_obj);
	if (ret != SLIM_E_OK) {
		TBondiGeolocationObject_Unlock(self);
		return ret;
	}
	
	TJSCustomValue_Initialize(&arg);
	TJSCustomValue_SetObject(&arg, (slim_opaque)pos_obj);
	TJSCustomValue_Finalize(&arg);

	ret = TBrowserPane_InvokeCallback(pane, in_fobj, &arg, 1);

	JSCustom_JSObjectGCUnlock(thread, pos_obj);

	JSCustom_DeleteJSThread(thread);

	TBondiGeolocationObject_Unlock(self);

	return ret;

}

static slim_int
TBondiGeolocationObject_NotifyError(TBondiGeolocationObject self, slim_opaque in_fobj, slim_int in_async_type, slim_int in_error_code)
{
	iTBondiGeolocationObject *iself;
	TBrowserPane *pane;
	slim_char *message;
	slim_int ret;
	slim_opaque thread, error_obj;
	TJSCustomValue arg;

	if (in_fobj == js_obj_nil) {
		return SLIM_E_NOTFOUND;
	}

	iself = TBondiGeolocationObject_Lock(self);

	pane = iself->fPane;
	JSCUSTOM_ASSERT(pane != slim_nil);

	ret = SLIM_E_OK;

	switch (in_error_code) {
	case SLIM_BONDI_GEOLOCATIONERROR_UNKNOWN:
		message = SLIM_T("Unknown Error");
		break;
	case SLIM_BONDI_GEOLOCATIONERROR_POSITION_UNAVAILABLE:
		message = SLIM_T("Cannot provide location information");
		break;
	case SLIM_BONDI_GEOLOCATIONERROR_TIMEOUT:
		message = SLIM_T("Cannot provide location in the given time");
		break;
	default:
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("TBrowser_GeolocationObjectNotifyError", "Unknown Error Code");
		/* for safety */
		message = SLIM_T("Unknown Error");
	}

	thread = JSCustom_NewJSThread(pane);
	if (thread == slim_nil) {
		TBondiGeolocationObject_Unlock(self);
		return SLIM_E_NOMEM;
	}
	error_obj = BondiJSErrorObject_New(thread, JS_BONDI_ERR_POSITIONERROR, in_error_code);
	if (error_obj == slim_nil) {
		JSCustom_DeleteJSThread(thread);
		TBondiGeolocationObject_Unlock(self);
		return SLIM_E_NOMEM;
	}

	TJSCustomValue_Initialize(&arg);
	TJSCustomValue_SetObject(&arg, (slim_opaque)error_obj);
	TJSCustomValue_Finalize(&arg);

	ret = TBrowserPane_InvokeCallback(pane, in_fobj, &arg, 1);

	JSCustom_JSObjectGCUnlock(thread, error_obj);

	JSCustom_DeleteJSThread(thread);
	TBondiGeolocationObject_Unlock(self);

	return ret;
}

static slim_int
Bondi_Geolocation_NotifyCallback(slim_opaque in_obj, TJSCustomAsyncInfo in_info, slim_int in_notify_type,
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
		ret = TBondiGeolocationObject_NotifySuccess((TBondiGeolocationObject)in_obj, func_obj[0], type, (TBondiGeolocationPosition *)in_result_data);
	} else if (in_notify_type == SLIM_JSCUSTOM_NOTIFY_TYPE_ERROR) {
		ret = TBondiGeolocationObject_NotifyError((TBondiGeolocationObject)in_obj, func_obj[1], type, (slim_int)in_result_data);
	} else {
		JSCUSTOM_ASSERT(slim_false);
		ret = SLIM_E_OK;
	}

	slim_handle_unlock(func_list);

	return ret;
}

static slim_int
Bondi_Geolocation_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
	slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	slim_handle obj;
	iTBondiGeolocationObject *iobj;
	TBrowserPane *pane;
	slim_opaque app_handle;
	slim_int result;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Geolocation_New",
		"InstanceID (%08X), Object (%08X)", in_instance_id, in_custom_data);

	obj = slim_nil;

	obj = slim_handle_alloc(sizeof(iTBondiGeolocationObject));
	if (obj == slim_nil) {
		result = SLIM_E_NOMEM;
		goto error;
	}

	pane = JSCustom_GetBrowserPane(in_thread);

	result = slimBondiGeolocationObjectNewPeer(in_user_data, in_instance_id, &app_handle);
	if (result != SLIM_E_OK) {
		goto error;
	}

	iobj = TBondiGeolocationObject_Lock(obj);
	iobj->fAppHandle = app_handle;
	iobj->fInstanceId = in_instance_id;
	iobj->fJSObject = in_js_object;
	iobj->fPane = pane;
	TBondiGeolocationObject_Unlock(obj);

	*out_object = (slim_opaque)obj;

	return SLIM_E_OK;
error:
	if (obj != slim_nil) {
		slim_handle_free(obj);
	}

#ifdef SLIM_CONFIG_DEBUG_WIDGET
	if (result == SLIM_E_NOMEM) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Geolocation_New", "Insufficient memory");
	} else {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Geolocation_New", "Failed");
	}
#endif /* SLIM_CONFIG_DEBUG_WIDGET */


	return result;
}

static void
Bondi_Geolocation_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	iTBondiGeolocationObject *igeolocation;
	slim_opaque app_handle;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Bondi_Geolocation_Delete", "Custom Object (%08X)", in_object);

	igeolocation = TBondiGeolocationObject_Locate((slim_handle)in_object);
	app_handle = igeolocation->fAppHandle;
	TBondiGeolocationObject_Unlocate((slim_handle)in_object);

	slimBondiGeolocationObjectDeletePeer(in_user_data, app_handle);

	slim_handle_free((slim_handle)in_object);
}

static slim_int
Bondi_Geolocation_ThrowInvalidArgumentError(slim_opaque in_thread, TJSCustomValue *out_result)
{
	slim_opaque error_obj;

	error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_DEVICEAPIERROR,
			JS_BONDI_DEVICEAPIERROR_INVALID_ARGUMENT_ERROR);
	if (error_obj == slim_nil) {
		return SLIM_E_NOMEM;
	}
	TJSCustomValue_SetException(out_result, error_obj);
	JSCustom_JSObjectGCUnlock(in_thread, error_obj);
	return SLIM_E_OK;
}

static slim_int
Bondi_Geolocation_GetPositionX_checkArgument(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_thread, slim_opaque in_object, TBondiGeolocationPositionOptions *inout_options)
{
	TJSCustomEnumInfo info;
	TFixedString id;
	TJSCustomValue value;
	slim_int result, type;
	slim_bool ok;

	result = TJSCustomEnumInfo_Initialize(&info, in_thread, in_object);
	if (result != SLIM_E_OK) {
		return result;
	}

	for (;;) {
		TJSCustomValue_Initialize(&value);
		result = TJSCustomEnumInfo_Enumerate(&info, &id, &value);
		if (result == SLIM_E_NOTFOUND) {
			result = SLIM_E_OK;
			goto exit;
		}
		if (result != SLIM_E_OK) {
			goto exit;
		}

		type = TJSCustomValue_Type(&value);
		if (type == SLIM_JSCUSTOMVALUE_TYPE_NULL ||
			type == SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED) {
			continue;
		}

		if (TFixedString_EqualSS(id, SLIM_T("timeout"), 7)) {
			ok = TJSCustomValue_ConvertToInteger(&value, (TJSThread)in_thread);
			if (!ok) {
				result = SLIM_E_NOMEM;
				goto error;
			}
			inout_options->fTimeout = TJSCustomValue_Integer(&value);
			if (inout_options->fTimeout < -1) {
				result = SLIM_E_INVAL;
				goto error;
			}
		} else if (TFixedString_EqualSS(id, SLIM_T("maximumAge"), 10)) {
			ok = TJSCustomValue_ConvertToInteger(&value, (TJSThread)in_thread);
			if (!ok) {
				result = SLIM_E_NOMEM;
				goto error;
			}
			inout_options->fMaximumAge = TJSCustomValue_Integer(&value);
			if (inout_options->fMaximumAge < 0) {
				result = SLIM_E_INVAL;
				goto error;
			}
		} else if (TFixedString_EqualSS(id, SLIM_T("enableHighAccuracy"), 18)) {
			ok = TJSCustomValue_ConvertToBoolean(&value, (TJSThread)in_thread);
			if (!ok) {
				result = SLIM_E_NOMEM;
				goto error;
			}
			inout_options->fEnableHighAccuracy = TJSCustomValue_Boolean(&value);
		}
		TFixedString_Delete(id);
		TJSCustomValue_Finalize(&value);
	}

exit:
	TJSCustomValue_Finalize(&value);
	TJSCustomEnumInfo_Finalize(&info);
	return result;
error:
	TFixedString_Delete(id);
	TJSCustomValue_Finalize(&value);
	TJSCustomEnumInfo_Finalize(&info);
	return result;
}

static slim_int
Bondi_Geolocation_getPositionX(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, slim_int in_async_method_type, TJSCustomValue *out_result)
{
	iTBondiGeolocationObject *igeolocation;
	TBondiGeolocationPositionOptions options;
	slim_opaque app_handle, success_callback, error_callback, opt_obj;
	slim_opaque obj_list[2];
	TJSCustomAsyncParam param;
	slim_int ret, type, index, watch_id;
	slim_pix pix;
	watch_id = 0;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Geolocation_getPositionX",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	JSCUSTOM_ASSERT(in_argc == 3);

	igeolocation = TBondiGeolocationObject_Locate((slim_handle)in_object);
	app_handle = igeolocation->fAppHandle;
	TBondiGeolocationObject_Unlocate((slim_handle)in_object);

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
	if (type == SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
		opt_obj = TJSCustomValue_Object(&in_argv[2]);
	} else {
		opt_obj = js_obj_nil;
	}

	obj_list[0] = success_callback;
	obj_list[1] = error_callback;

	TBondiGeolocationPositionOptions_Initialize(&options);
	if (opt_obj != js_obj_nil) {
		ret = Bondi_Geolocation_GetPositionX_checkArgument(in_user_data, in_instance_id, in_thread, opt_obj, &options);
		if (ret == SLIM_E_NOMEM) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Geolocation_getPositionX", "Insufficient memory");
			return SLIM_E_NOMEM;
		} else if (ret != SLIM_E_OK) {
			return Bondi_Geolocation_ThrowInvalidArgumentError(in_thread, out_result);
		}
	}

	slim_memset(&param, 0, sizeof(TJSCustomAsyncParam));
	param.fAsyncMethodType = in_async_method_type;
	param.fCustomObject = in_object;
	param.fCustomJSObject = TBondiGeolocationObject_JSObject((TBondiGeolocationObject)in_object);
	param.fAppHandle = app_handle;
	param.fFuncObjs = 2;
	param.fFuncObj = obj_list;
	param.fNotifyProc = Bondi_Geolocation_NotifyCallback;
	param.fPendingProc = slim_nil;

	pix = JSCustom_NewAsyncInfo(in_thread, &param, &index);
	if (pix == slim_pix_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Geolocation_getPositionX", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	switch (in_async_method_type){
	case SLIM_BONDI_GEOLOCATION_ASYNC_TYPE_GETCURRENT:
		ret = slimBondiGeolocationObjectGetCurrentPositionPeer(in_user_data, in_instance_id, app_handle, &options, (slim_opaque)index);
		TJSCustomValue_SetUndefined(out_result);
		break;
	case SLIM_BONDI_GEOLOCATION_ASYNC_TYPE_WATCH:
		ret = slimBondiGeolocationObjectWatchPositionPeer(in_user_data, in_instance_id, app_handle, &options, (slim_opaque)index, &watch_id);
		TJSCustomValue_SetInteger(out_result, index); /* TODO: watch id */
		break;
	default:
		ret = SLIM_E_GENERIC;
		JSCUSTOM_ASSERT(slim_false);
	}

	if (ret != SLIM_E_OK) {
		TJSCustomValue_SetUndefined(out_result);
		JSCustom_DeleteAsyncInfo(in_thread, pix);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Geolocation_getPositionX", "Failed");
		return ret;
	}

	igeolocation = TBondiGeolocationObject_Locate((slim_handle)in_object);
	igeolocation->fWatchID = watch_id;
	TBondiGeolocationObject_Unlocate((slim_handle)in_object);

	return SLIM_E_OK;
}

/**
 * \brief Receiving asynchronous single shot position information.
 *
 * Requests the Geolocation API to receive the user's current position with respect to
 * the given (if any) options.
 *
 * \api-feature http://bondi.omtp.org/api/geolocation.position
 *
 * \code
 *	// this function will handle each position updates
 *	function onPositionSuccess(position) {
 *		alert("longitude: " + position.coords.longitude + " latitude: " + position.coords.latitude);
 *	}
 *
 *	// this function will handle each error in position updates
 *	function onPositionError(error) {
 *		alert("could not get position: " + error.code);
 *	}
 *
 *	// options for the position request (e.g. setting timeout to 10s resp. 10,000ms)
 *	var options = {};
 *	options.timeout = 10000;
 *
 *	try {
 *		// asynchronous one-shot position call - register our callbacks
 *		bondi.geolocation.getCurrentPosition(onPositionSuccess, onPositionError, options);
 *	}
 *	catch(error) {
 *		alert("could not request current position: " + error.code);
 *	}
 * \endcode
 *
 * \param successCallback The callback handler for successful location updates.
 * \param errorCallback The callback handler for errors during the request.
 * \param options All options that specify the requirements for the location request.
 *
 * \throw SecurityError PERMISSION_DENIED_ERROR when
 *        access is denied by the security policy.
 * \throw DeviceAPIError INVALID_ARGUMENT_ERROR if PositionSuccessCallback is null.
 * \throw DeviceAPIError INVALID_ARGUMENT_ERROR if  PositionOptions not
 *        null and PositionOptions.timeout &lt; -1 or
 *        PositionOptions.maximumAge &lt; 0.
 */
static slim_int
Bondi_Geolocation_getCurrentPosition(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	return Bondi_Geolocation_getPositionX(in_user_data, in_instance_id, in_object, in_thread,
			in_argc, in_argv, SLIM_BONDI_GEOLOCATION_ASYNC_TYPE_GETCURRENT, out_result);
}

/**
 * \brief Obtaining periodic position updates.
 *
 * Requests the Geolocation API to receive the user's current position and
 * to continuously update the position until this watch request is deleted
 * by using clearWatch. Optional options can be set.
 *
 * \api-feature http://bondi.omtp.org/api/geolocation.position
 *
 * \code
 *	// this function will handle each position update
 *	function onPositionSuccess(position) {
 *		alert(position.longitude);
 *	}
 *
 *	// this function will handle each error in position update
 *	function onPositionError(error) {
 *		alert("could not get position: " + error.code);
 *	}
 *
 *	var options = {};
 *	// the subscription should return a position value within the next 10 seconds
 *	options.timeout = 10000;
 *
 *	try {
 *		// subscribe for position updates
 *		var id = bondi.geolocation.watchPosition(onPositionSuccess, onPositionError, options);
 *	}
 *	catch(error) {
 *		alert("could not request periodic position updates: " + error.code);
 *	}
 * \endcode
 *
 * \param successCallback The callback handler for successful location updates.
 * \param errorCallback The callback handler for errors during the request.
 * \param options All options that specify the requirements for the location request.
 * \return The identifier for the created subscription. You can
 *         delete the subscription with the help of this identifier.
 * \throw SecurityError PERMISSION_DENIED_ERROR when
 *        access is denied by the security policy.
 * \throw DeviceAPIError INVALID_ARGUMENT_ERROR if PositionSuccessCallback is null.
 * \throw DeviceAPIError INVALID_ARGUMENT_ERROR if PositionOptions not
 *        null and PositionOptions.timeout &lt; -1 or
 *        PositionOptions.maximumAge &lt; 0.
 */
static slim_int
Bondi_Geolocation_watchPosition(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	return Bondi_Geolocation_getPositionX(in_user_data, in_instance_id, in_object, in_thread,
			in_argc, in_argv, SLIM_BONDI_GEOLOCATION_ASYNC_TYPE_WATCH, out_result);
}

static slim_int
Bondi_Geolocation_clearWatch(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	iTBondiGeolocationObject *igeolocation;
	slim_int ret, index, type, watch_id;
	slim_opaque app_handle, instance_id;

	JSCUSTOM_ASSERT(in_argc == 1);

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Geolocation_close",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_INTEGER) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Bondi_Geolocation_clearWatch", "in_argv[0] must be INTEGER");
		TJSCustomValue_SetUndefined(out_result);
		return SLIM_E_OK;
	}

	index = TJSCustomValue_Integer(&in_argv[0]);

	igeolocation = TBondiGeolocationObject_Locate((slim_handle)in_object);
	app_handle = igeolocation->fAppHandle;
	instance_id = igeolocation->fInstanceId;
	watch_id = igeolocation->fWatchID;
	TBondiGeolocationObject_Unlocate((slim_handle)in_object);

	ret = slimBondiGeolocationObjectClearWatchPeer(in_user_data, instance_id, app_handle, watch_id);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Geolocation_clearWatch", "Failed");
		return ret;
	}

	/* TODO: hide index value */
	JSCustom_DeleteAsyncInfoByIndex(in_thread, index);

	TJSCustomValue_SetUndefined(out_result);

	return SLIM_E_OK;
}

slim_bool
Bondi_Geolocation_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	slim_int result;
	TJSCustomObjectInfo object_info;
	TJSCustomMethodInfo method_list[SLIM_BONDI_GEOLOCATION_METHODS];

	slim_memset(method_list, 0, sizeof(TJSCustomMethodInfo) * SLIM_BONDI_GEOLOCATION_METHODS);
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

	method_list[0].fName = SLIM_T("getCurrentPosition");
	method_list[0].fArgs = 3;
	method_list[0].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[0].fArgType[1] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[0].fArgType[2] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[0].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[0].fInvokeProc = Bondi_Geolocation_getCurrentPosition;
	method_list[0].fFeature = SLIM_BONDI_FEATURE_GEOLOCATION_POSITION;

	method_list[1].fName = SLIM_T("watchPosition");
	method_list[1].fArgs = 3;
	method_list[1].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[1].fArgType[1] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[1].fArgType[2] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[1].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	method_list[1].fInvokeProc = Bondi_Geolocation_watchPosition;
	method_list[1].fFeature = SLIM_BONDI_FEATURE_GEOLOCATION_POSITION;

	method_list[2].fName = SLIM_T("clearWatch");
	method_list[2].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[2].fArgs = 1;
	method_list[2].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	method_list[2].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[2].fInvokeProc = Bondi_Geolocation_clearWatch;
	method_list[2].fFeature = slim_nil;

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	method_list[0].fDeviceCaps = SLIM_BONDI_DEVICECAP_GEOLOCATION_NUMS;
	method_list[0].fDeviceCap[0] = SLIM_BONDI_DEVICECAP_GEOLOCATION0;

	method_list[1].fDeviceCaps = SLIM_BONDI_DEVICECAP_GEOLOCATION_NUMS;
	method_list[1].fDeviceCap[0] = SLIM_BONDI_DEVICECAP_GEOLOCATION0;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	/* no attribute */

	object_info.fName = SLIM_T("Geolocation");
	object_info.fReferableFromGlobal = slim_true;
	object_info.fNewProc = Bondi_Geolocation_New;
	object_info.fDeleteProc = Bondi_Geolocation_Delete;
	object_info.fMethods = SLIM_BONDI_GEOLOCATION_METHODS;
	object_info.fMethodList = method_list;
	object_info.fAttributes = SLIM_BONDI_GEOLOCATION_ATTRIBUTES;
	object_info.fAttributeList = slim_nil;
	object_info.fUserData = in_user_data;
	object_info.fFeature = SLIM_BONDI_FEATURE_GEOLOCATION;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_BONDI_GEOLOCATION, &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Geolocation_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("Bondi_Geolocation_Register", "bondi.geolocation is registered");
	return slim_true;
}

SLIM_API void
TBondiGeolocationPosition_Initialize(TBondiGeolocationPosition *self)
{
	self->fTimestamp.day = 0;
	self->fTimestamp.msec = 0;

	self->fCoords.fLatitude = 0;
	self->fCoords.fLongitude = 0;
	self->fCoords.fAltitude = 0;
	self->fCoords.fAccuracy = 0;
	self->fCoords.fAltitudeAccuracy = 0;
	self->fCoords.fHeading = 0;
	self->fCoords.fSpeed = 0;
}

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_BONDI_GEOLOCATION */
