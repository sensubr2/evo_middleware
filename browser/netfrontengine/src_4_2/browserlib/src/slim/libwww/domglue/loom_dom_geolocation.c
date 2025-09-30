/*
	loom_dom_geolocation.c
	Copyright(c) 2010-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/loom_dom.h>
#include <slim/www/geolocation.h>
#include <slim/private/www/loom_dom.h>
#include <slim/private/www/dombind.h>

#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM
#ifdef SLIM_CONFIG_USE_GEOLOCATION

struct iTGeolocationObject_ {
	slim_opaque fAppHandle;
	TSpecList fAsyncRequestList;
	slim_int fLastWatchId;
};
typedef struct iTGeolocationObject_ iTGeolocationObject;
typedef struct iTGeolocationObject_ **TGeolocationObject;

#define TGeolocationObject_Lock(self)		((iTGeolocationObject *)slim_handle_lock((slim_handle)(self)))
#define TGeolocationObject_Unlock(self)		(slim_handle_unlock((slim_handle)(self)))
#define TGeolocationObject_Locate(self)		((iTGeolocationObject *)slim_handle_locate((slim_handle)(self)))
#define TGeolocationObject_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

struct iTGeolocationAsyncInfo_ {
	slim_int fType;
	TGeolocationObject fGeolocation;
	slim_pix fAsyncRequestPix;
};
typedef struct iTGeolocationAsyncInfo_ iTGeolocationAsyncInfo;

#define TGeolocationAsyncInfo_Lock(self)		((iTGeolocationAsyncInfo *)slim_handle_lock((slim_handle)(self)))
#define TGeolocationAsyncInfo_Unlock(self)		(slim_handle_unlock((slim_handle)(self)))
#define TGeolocationAsyncInfo_Locate(self)		((iTGeolocationAsyncInfo *)slim_handle_locate((slim_handle)(self)))
#define TGeolocationAsyncInfo_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

struct TGeolocationParam_ {
	TDOMObj fSuccessCallback;
	TDOMObj fErrorCallback;
	TGeolocationPositionOptions fPositionOptions;
	slim_int fWatchId;
	TGeolocationAsyncInfo fInfo;
};
typedef struct TGeolocationParam_ TGeolocationParam;

enum {
	SLIM_GEOLOCATION_ASYNC_TYPE_GETCURRENT = 0,
	SLIM_GEOLOCATION_ASYNC_TYPE_WATCH,
	SLIM_GEOLOCATION_ASYNC_TYPES
};

#define SLIM_GEOLOCATION_WATCHID_UNUSED -1

#ifdef SLIM_CONFIG_USE_GEOLOCATION
#ifdef STB_PATCHES_HBBTV_BOX_COMPAT

slim_int
slimGeolocationObjectNewPeer(TBrowserPane *in_pane, slim_opaque *out_object)
{
	return SLIM_E_OK;
}

void
slimGeolocationObjectDeletePeer(TBrowserPane *in_pane, slim_opaque in_object)
{
}

slim_int
slimGeolocationObjectGetCurrentPositionPeer(TBrowserPane *in_pane, slim_opaque in_object,
											TGeolocationPositionOptions *in_options, TGeolocationAsyncInfo in_async_info,
											TURLString in_url)
{
	return SLIM_E_OK;
}

slim_int
slimGeolocationObjectWatchPositionPeer(TBrowserPane *in_pane, slim_opaque in_object,
									   TGeolocationPositionOptions *in_options, TGeolocationAsyncInfo in_async_info, slim_int in_watch_id,
									   TURLString in_url)
{
	return SLIM_E_OK;
}

slim_int
slimGeolocationObjectClearWatchPeer(TBrowserPane *in_pane, slim_opaque in_object, TGeolocationAsyncInfo in_async_info, slim_int in_watch_id)
{
	return SLIM_E_OK;
}
#endif /* STB_PATCHES_HBBTV_BOX_COMPAT */
#endif /* SLIM_CONFIG_USE_GEOLOCATION */



static slim_pix
TGeolocationObject_PostParam(TGeolocationObject self, TGeolocationParam *in_param)
{
	iTGeolocationObject *iself;
	slim_pix pix;

	SLIM_ASSERT(self != slim_nil);
	iself = TGeolocationObject_Lock(self);
	pix = TSpecList_Append(&iself->fAsyncRequestList, in_param);
	TGeolocationObject_Unlock(self);

	return pix;
}

static void
TGeolocationObject_GetParam(TGeolocationObject self, slim_pix in_request_pix, TGeolocationParam *out_param)
{
	iTGeolocationObject *iself;

	SLIM_ASSERT(self != slim_nil);
	iself = TGeolocationObject_Lock(self);
	TSpecList_GetItem(&iself->fAsyncRequestList, in_request_pix, out_param);
	TGeolocationObject_Unlock(self);
}

static slim_bool
TGeolocationObject_RemoveParamByWatchId(TGeolocationObject self, slim_int in_watch_id, TScriptEngineClass *in_engine_class,
										TGeolocationAsyncInfo *out_async_info)
{
	iTGeolocationObject *iself;
	TGeolocationParam param;
	slim_pix pix;

	SLIM_ASSERT(self != slim_nil);
	iself = TGeolocationObject_Lock(self);
	pix = TSpecList_First(&iself->fAsyncRequestList);
	for (;;) {
		if (pix == slim_pix_nil) {
			TGeolocationObject_Unlock(self);
			return slim_false;
		}
		TSpecList_GetItem(&iself->fAsyncRequestList, pix, &param);
		if (param.fWatchId == in_watch_id) {
			*out_async_info = param.fInfo;
			if (param.fSuccessCallback != TDOMObj_Nil) {
				TDOMObj_GCUnlock(in_engine_class, param.fSuccessCallback);
			}
			if (param.fErrorCallback != TDOMObj_Nil) {
				TDOMObj_GCUnlock(in_engine_class, param.fErrorCallback);
			}
			TSpecList_Remove(&iself->fAsyncRequestList, pix);
			break;
		}
		pix = TSpecList_Next(&iself->fAsyncRequestList, pix);
	}
	TGeolocationObject_Unlock(self);

	return slim_true;
}

slim_bool
TGeolocationObject_Initialize(TGeolocationObject self, TScriptEngineClass *in_class, TBrowserPane *in_pane, slim_opaque in_app_handle)
{
	iTGeolocationObject *iself;
	slim_bool ok;

	SLIM_ASSERT(self != slim_nil);
	iself = TGeolocationObject_Lock(self);
	slim_memset(iself, 0, sizeof(iTGeolocationObject));
	iself->fAppHandle = in_app_handle;
	iself->fLastWatchId = 0;
	ok = TSpecList_Initialize(&iself->fAsyncRequestList, sizeof(TGeolocationParam));
	TGeolocationObject_Unlock(self);

	return ok;
}

void
TGeolocationObject_Finalize(TGeolocationObject self, TScriptEngineClass *in_engine_class)
{
	iTGeolocationObject *iself;
	TGeolocationParam param;
	slim_pix pix;

	SLIM_ASSERT(self != slim_nil);
	iself = TGeolocationObject_Lock(self);
	for (;;) {
		pix = TSpecList_First(&iself->fAsyncRequestList);
		if (pix == slim_pix_nil) {
			break;
		}
		TSpecList_GetItem(&iself->fAsyncRequestList, pix, &param);
		SLIM_ASSERT(param.fWatchId != SLIM_GEOLOCATION_WATCHID_UNUSED);
		slim_handle_free((slim_handle)param.fInfo);
		if (param.fSuccessCallback != TDOMObj_Nil) {
			TDOMObj_GCUnlock(in_engine_class, param.fSuccessCallback);
		}
		if (param.fErrorCallback != TDOMObj_Nil) {
			TDOMObj_GCUnlock(in_engine_class, param.fErrorCallback);
		}
		TSpecList_Remove(&iself->fAsyncRequestList, pix);
	}
	TSpecList_Finalize(&iself->fAsyncRequestList);
	TGeolocationObject_Unlock(self);
}

slim_int
TDOMBind_CreateGeolocationObj(TDOMBind *self, TScriptEngine in_engine, TDOMObj in_parent, slim_int in_iftype, TDOMValue *out_val)
{
	TDOMBindEntry entry;
	TDOMObj geolocation_obj;
	TScriptEngineClass *engine_class;
	TBrowserPane *pane;
	slim_int ret;
	slim_opaque app_handle;
	TGeolocationObject obj;

	SLIM_ASSERT(in_iftype == SLIM_DOM0_IF_Geolocation);

	ret = SLIM_E_OK;

	entry.fBase.fType = SLIM_DOM_BIND_TYPE_GEOLOCATION_OBJECT;
	entry.fBase.fFlag = SLIM_DOM_READONLY;
	entry.fBase.fObj = TDOMObj_Nil;
	entry.fGeolocationObj.fParent = in_parent;
	engine_class = TScriptEngine_Class(in_engine);

	geolocation_obj = TDOMBind_FindBind(self, &entry);
	if (geolocation_obj) {
		TDOMValue_SetObj(out_val, engine_class, geolocation_obj);
		return SLIM_E_OK;
	}

	obj = (TGeolocationObject)slim_handle_alloc(sizeof(iTGeolocationObject));
	if (obj == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto exit;
	}
	if (!TDOMObj_GetPane(engine_class, in_parent, &pane)) {
		ret = SLIM_E_INVAL;
		goto exit_handle_free;
	}
	ret = slimGeolocationObjectNewPeer(pane, &app_handle);
	if (ret != SLIM_E_OK) {
		goto exit_handle_free;
	}
	if (!TGeolocationObject_Initialize(obj, engine_class, pane, app_handle)) {
		ret = SLIM_E_NOMEM;
		goto exit_delete_peer;
	}
	entry.fGeolocationObj.fUserData = (slim_opaque)obj;

	geolocation_obj = TDOMBind_CreateBind(self, in_engine, &entry, TDOMObj_GetWindowPix(engine_class, in_parent),
							  sizeof(TDOMBindGeolocationObjEntry), SLIM_DOM0_IF_Geolocation, out_val);
	if (geolocation_obj == TDOMObj_Nil) {
		ret = SLIM_E_NOMEM;
		goto exit_finalize;
	}

	return ret;

exit_finalize:
	TGeolocationObject_Finalize(obj, engine_class);
exit_delete_peer:
	slimGeolocationObjectDeletePeer(pane, app_handle);
exit_handle_free:
	slim_handle_free((slim_handle)obj);
exit:
	return ret;
}

void
TDOMBindGeolocationObjEntry_Delete(TDOMBindGeolocationObjEntry *self, TDOMBind *in_bind)
{
	TGeolocationObject obj;
	iTGeolocationObject *iobj;
	slim_pix window_pix;

	obj = (TGeolocationObject)self->fUserData;
	iobj =  TGeolocationObject_Lock(obj);
	slimGeolocationObjectDeletePeer(in_bind->fSelfPane, iobj->fAppHandle);
	TGeolocationObject_Unlock(obj);
	TGeolocationObject_Finalize(obj, in_bind->fScriptEngineClass);
	slim_handle_free((slim_handle)obj);

	self->fUserData = slim_nil;

	TDOMObj_ResetClass(in_bind->fScriptEngineClass, self->fBase.fObj, slim_false);

	window_pix = TDOMObj_GetWindowPix(TDOMBind_ScriptEngineClass(in_bind), self->fParent);
	if (window_pix != slim_pix_nil)
		DOMBind_DeleteDOMBindWindow(in_bind->fClass, window_pix);
}

static void
TGeolocationPositionOptions_Initialize(TGeolocationPositionOptions *self)
{
	self->fTimeout = SLIM_GEOLOCATION_TIMEOUT_INFINITY;
	self->fMaximumAge = 0;
	self->fEnableHighAccuracy = slim_false;
}

static void
TGeolocationParam_Initialize(TGeolocationParam *self)
{
	self->fSuccessCallback = TDOMObj_Nil;
	self->fErrorCallback = TDOMObj_Nil;
	TGeolocationPositionOptions_Initialize(&self->fPositionOptions);
	self->fWatchId = SLIM_GEOLOCATION_WATCHID_UNUSED;
	self->fInfo = slim_nil;
}

static slim_bool
GeolocationPositionOptions_ToInt32(TDOMValue *inout_value, TScriptEngine in_engine, slim_int *out_int_val)
{
	if (!TDOMValue_ToNumber((jsFValue*)inout_value, in_engine, (jsFValue*)inout_value)) {
		TScriptEngine_SetMemoryError(in_engine);
		return slim_false;
	}

	if (jsFValue_IsNumberPositiveInfinity(*inout_value)) {
		return slim_true;
	}

	if (!TDOMValue_ToInt32(inout_value, in_engine, out_int_val)) {
		TScriptEngine_SetMemoryError(in_engine);
		return slim_false;
	}

	if (*out_int_val < 0) {
		*out_int_val = 0;
	}

	return slim_true;
}

static slim_bool
TGeolocationPositionOptions_SetOptions(TGeolocationPositionOptions *self, TDOMObj in_position_options, TScriptEngine in_engine)
{
	TDOMValue v;
	slim_int int_val;
	slim_bool bool_val;

	bool_val = slim_false;
	if (TJSObject_InvokeGetSS(in_engine, in_position_options, SLIM_T("enableHighAccuracy"), 18, &v)) {
		if (jsFValue_Failed(v)) {
			goto exit;
		}
		bool_val = TDOMValue_ToBoolean(&v);
	}
	self->fEnableHighAccuracy = bool_val;

	int_val = SLIM_GEOLOCATION_TIMEOUT_INFINITY;
	TDOMValue_Delete(&v);
	if (TJSObject_InvokeGetSS(in_engine, in_position_options, SLIM_T("timeout"), 7, &v)) {
		if (jsFValue_Failed(v)) {
			goto exit;
		}
		if (!GeolocationPositionOptions_ToInt32(&v, in_engine, &int_val)) {
			goto exit;
		}
		if (jsFValue_IsNumberPositiveInfinity(v)) {
			int_val = SLIM_GEOLOCATION_TIMEOUT_INFINITY;
		}
	}
	self->fTimeout = int_val;

	int_val = 0;
	TDOMValue_Delete(&v);
	if (TJSObject_InvokeGetSS(in_engine, in_position_options, SLIM_T("maximumAge"), 10, &v)) {
		if (jsFValue_Failed(v)) {
			goto exit;
		}
		if (!GeolocationPositionOptions_ToInt32(&v, in_engine, &int_val)) {
			goto exit;
		}
		if (jsFValue_IsNumberPositiveInfinity(v)) {
			int_val = SLIM_GEOLOCATION_MAXIMUMAGE_INFINITY;
		}
	}
	self->fMaximumAge = int_val;

	return slim_true;

exit:
	TDOMValue_Delete(&v);
	return slim_false;
}

static slim_int
TDOMBindGeolocationObjEntry_GetPositionX(TDOMBindGeolocationObjEntry *self, TDOMBind *in_bind,
								TScriptEngine in_engine, slim_int in_request_type,
								TDOMObj in_success_callback, TDOMObj in_error_callback, TDOMObj in_position_options,
								slim_int *out_watch_id)
{
	slim_int result;
	TGeolocationObject obj;
	iTGeolocationObject *iobj;
	TGeolocationAsyncInfo info;
	iTGeolocationAsyncInfo *iinfo;
	slim_opaque app_handle;
	TBrowserPane *pane;
	TGeolocationParam param;
	slim_int watch_id;
	slim_pix async_request_pix;

	SLIM_ASSERT(self->fBase.fType == SLIM_DOM_BIND_TYPE_GEOLOCATION_OBJECT);
	obj = (TGeolocationObject)self->fUserData;
	iobj = TGeolocationObject_Locate(obj);
	app_handle = iobj->fAppHandle;
	pane = in_bind->fSelfPane;
	if (in_request_type == SLIM_GEOLOCATION_ASYNC_TYPE_WATCH) {
		if (iobj->fLastWatchId == SLIM_INT_MAX) {
			TGeolocationObject_Unlocate(obj);
			return SLIM_E_GENERIC;
		}
		watch_id = ++(iobj->fLastWatchId);
	} else {
		watch_id = SLIM_GEOLOCATION_WATCHID_UNUSED;
	}
	TGeolocationObject_Unlocate(obj);

	TGeolocationParam_Initialize(&param);
	param.fSuccessCallback = in_success_callback;
	param.fErrorCallback = in_error_callback;
	if (in_position_options != TDOMObj_Nil &&
		!TGeolocationPositionOptions_SetOptions(&param.fPositionOptions, in_position_options, in_engine)) {
		return SLIM_E_NOMEM;
	}

	param.fWatchId = watch_id;

	info = (TGeolocationAsyncInfo)slim_handle_alloc(sizeof(iTGeolocationAsyncInfo));
	if (info == slim_nil) {
		return SLIM_E_NOMEM;
	}
	param.fInfo = info;

	async_request_pix = TGeolocationObject_PostParam(obj, &param);
	if (async_request_pix == slim_pix_nil) {
		slim_handle_free((slim_handle)info);
		return SLIM_E_NOMEM;
	}

	iinfo = TGeolocationAsyncInfo_Locate(info);
	iinfo->fType = in_request_type;
	iinfo->fGeolocation = obj;
	iinfo->fAsyncRequestPix = async_request_pix;
	TGeolocationAsyncInfo_Unlocate(info);

	switch (in_request_type) {
	case SLIM_GEOLOCATION_ASYNC_TYPE_GETCURRENT:
		result = slimGeolocationObjectGetCurrentPositionPeer(pane, app_handle, &param.fPositionOptions, info,
															in_bind->fSOPURL);
		break;
	case SLIM_GEOLOCATION_ASYNC_TYPE_WATCH:
		result = slimGeolocationObjectWatchPositionPeer(pane, app_handle, &param.fPositionOptions, info, param.fWatchId,
														in_bind->fSOPURL);
		break;
	default:
		SLIM_ASSERT(slim_false);
		result = SLIM_E_INVAL;
	}

	if (result == SLIM_E_OK) {
		*out_watch_id = watch_id;
	} else {
		*out_watch_id = SLIM_GEOLOCATION_WATCHID_UNUSED;
		iobj = TGeolocationObject_Lock(obj);
		TSpecList_Remove(&iobj->fAsyncRequestList, async_request_pix);
		TGeolocationObject_Unlock(obj);
		slim_handle_free((slim_handle)info);
		info = slim_nil;
	}

	return result;
}

static slim_int
TDOMBindGeolocationObjEntry_GetPosition(TDOMBindGeolocationObjEntry *self, TDOMBind *in_bind,
								TScriptEngine in_engine, slim_int in_request_type,
								TDOMObj in_success_callback, TDOMObj in_error_callback, TDOMObj in_position_options,
								slim_int *out_watch_id)
{
	slim_int result;
	TScriptEngineClass *engine_class;

	engine_class = TScriptEngine_Class(in_engine);

	if (!TDOMObj_GCLock(engine_class, in_success_callback)) {
		return SLIM_E_NOMEM;
	}
	if (in_error_callback != TDOMObj_Nil && !TDOMObj_GCLock(engine_class, in_error_callback)) {
		TDOMObj_GCUnlock(engine_class, in_success_callback);
		return SLIM_E_NOMEM;
	}

	result = TDOMBindGeolocationObjEntry_GetPositionX(self, in_bind, in_engine, in_request_type, in_success_callback, in_error_callback,
														in_position_options, out_watch_id);

	if (result != SLIM_E_OK) {
		if (in_success_callback != TDOMObj_Nil) {
			TDOMObj_GCUnlock(engine_class, in_success_callback);
		}
		if (in_error_callback != TDOMObj_Nil) {
			TDOMObj_GCUnlock(engine_class, in_error_callback);
		}
	}

	return result;
}

slim_int
TDOMBindGeolocationObjEntry_PostGetCurrentPosition(TDOMBindGeolocationObjEntry *self, TDOMBind *in_bind, TScriptEngine in_engine,
											 TDOMObj in_success_callback, TDOMObj in_error_callback, TDOMObj in_position_options)
{
	slim_int unused_watch_id;

	return TDOMBindGeolocationObjEntry_GetPosition(self, in_bind, in_engine, SLIM_GEOLOCATION_ASYNC_TYPE_GETCURRENT,
														in_success_callback, in_error_callback, in_position_options, &unused_watch_id);
}

slim_int
TDOMBindGeolocationObjEntry_PostWatchPosition(TDOMBindGeolocationObjEntry *self, TDOMBind *in_bind, TScriptEngine in_engine,
											 TDOMObj in_success_callback, TDOMObj in_error_callback, TDOMObj in_position_options, slim_int *out_watch_id)
{
	return TDOMBindGeolocationObjEntry_GetPosition(self, in_bind, in_engine, SLIM_GEOLOCATION_ASYNC_TYPE_WATCH,
														in_success_callback, in_error_callback, in_position_options, out_watch_id);
}

slim_int
TDOMBindGeolocationObjEntry_ClearWatch(TDOMBindGeolocationObjEntry *self, TDOMBind *in_bind, TScriptEngine in_engine, slim_int in_watch_id)
{
	TGeolocationObject obj;
	iTGeolocationObject *iobj;
	slim_opaque app_handle;
	TBrowserPane *pane;
	TScriptEngineClass *engine_class;
	TGeolocationAsyncInfo async_info;
	slim_int result;

	obj = (TGeolocationObject)self->fUserData;
	iobj = TGeolocationObject_Locate(obj);
	app_handle = iobj->fAppHandle;
	TGeolocationObject_Unlocate(obj);
	pane = in_bind->fSelfPane;
	engine_class = in_bind->fScriptEngineClass;

	if (TGeolocationObject_RemoveParamByWatchId(obj, in_watch_id, engine_class, &async_info)) {
		result = slimGeolocationObjectClearWatchPeer(pane, app_handle, async_info, in_watch_id);
		slim_handle_free((slim_handle)async_info);
		return result;
	}

	return SLIM_E_NOTFOUND;
}


static slim_bool
TGeolocationPosition_CheckPositionValidation(TGeolocationPosition *in_param)
{
	TGeolocationCoordinates * coords;

	coords = &in_param->fCoords;
	if (coords->fLatitude < -90 || 90 < coords->fLatitude) {
		return slim_false;
	}
	if (coords->fLongitude < -180 || 180 < coords->fLongitude) {
		return slim_false;
	}
	if (coords->fAccuracy < 0) {
		return slim_false;
	}
	if (coords->fFlag & SLIM_GEOLOCATION_SUPPORTED_FLAG_ALTITUDEACCURACY
		&& coords->fAltitudeAccuracy < 0) {
		return slim_false;
	}
	if (coords->fFlag & SLIM_GEOLOCATION_SUPPORTED_FLAG_HEADING
		&& (coords->fHeading < 0 || 360 <= coords->fHeading)) {
		return slim_false;
	}
	if (coords->fFlag & SLIM_GEOLOCATION_SUPPORTED_FLAG_SPEED
		&& coords->fSpeed < 0) {
		return slim_false;
	}

	return slim_true;
}

static slim_bool
TDOMValue_SetNewDateObj(TJSThread in_thread, TDOMValue *self, slim_time *in_time)
{
	TJSObject obj;

	obj = JSDateObject_New(in_thread, in_time->day, in_time->msec);
	if (!obj) {
		return slim_false;
	}

	TDOMValue_SetObj(self, TJSThread_JSClass(in_thread), obj);
	return slim_true;
}

static slim_int
GeolocationParam_PrepareCallback(TBrowserPane *in_pane, TPageDepot **out_depot, TPageDepotScriptEngine **out_script_engine, TJSContext *out_context,
							TJSClass **out_js_class, TJSThread *out_thread)
{
	slim_bool ok;

	*out_depot = TBrowserPane_PageDepot(in_pane);
	*out_script_engine = TPageDepot_FindScriptEngine(*out_depot, SLIM_MIME_TEXT_JAVASCRIPT, slim_false);
	SLIM_ASSERT(*out_script_engine != slim_nil);
	if (*out_script_engine == slim_nil) {
		return SLIM_E_NOTFOUND;
	}

	*out_context = (TJSContext)(*out_script_engine)->fContext;
	if (*out_context == slim_nil) {
		return SLIM_E_NOTFOUND;
	}

	*out_js_class = TJSContext_JSClass(*out_context);
	SLIM_ASSERT(*out_js_class != slim_nil);

	*out_thread = JSThread_New(*out_context);
	if (*out_thread == slim_nil) {
		return SLIM_E_NOMEM;
	}

	ok = TJSThread_Begin(*out_thread);
	if (!ok) {
		TJSThread_Delete(*out_thread);
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

static slim_int
GeolocationParam_CallCallback(TJSObject in_callback_obj, jsFValue *in_value,
					   TJSThread in_thread, TPageDepot *in_depot,
					   TPageDepotScriptEngine *in_script_engine)
{
	slim_int result;
	jsbFThread *jsbfthread;
	jsFState *js_state;
	slim_pix thread_pix;

	jsbfthread = sii_reint_cast(jsbFThread *, in_thread->fThread);
	jsFState_PushObject(jsbfthread, &in_callback_obj->u.CellObject); /* func */
	js_state = sii_reint_cast(jsFState *, jsbfthread);
	jsFState_PushNull(js_state);
	jsFState_PushValue(jsbfthread, *in_value);

	if(!jsFState_DoCall(jsbfthread, 1)) {
		return SLIM_E_NOMEM;
	}

	result = TPageDepot_NewPageThread_Timer(in_depot, in_script_engine, (slim_opaque)in_thread, slim_nil,
		slim_nil, slim_nil, &thread_pix);

	return result;
}

static slim_int
TGeolocationParam_InvokeErrorCallback(TGeolocationParam *self, TBrowserPane *in_pane, slim_int in_result_data)
{
	slim_int result;
	TPageDepot *depot;
	TPageDepotScriptEngine *script_engine;
	TJSContext context;
	TJSClass *js_class;
	TJSThread thread;
	jsFValue value;
	TJSObject position_error, position_error_proto;
	slim_int error_code;
	TDOMString error_message;
	TJSObject gobj;
	TDOMBind *bind;

	if (self->fErrorCallback == TDOMObj_Nil) {
		return SLIM_E_OK;
	}

	result = GeolocationParam_PrepareCallback(in_pane, &depot, &script_engine, &context, &js_class, &thread);
	if (result != SLIM_E_OK) {
		return result;
	}

	gobj = TJSContext_GObj(context);
	bind = TDOMObj_GetBind(js_class, gobj);

	position_error_proto = DOMBind_CreateClassObj(bind->fClass, thread,
											TDOMObj_GetWindowPix(js_class, gobj), SLIM_DOM0_IF_PositionError);
	if (position_error_proto == TDOMObj_Nil) {
		goto exit_thread_end;
	}

	position_error = TScriptEngine_NewNobindingObj(thread, bind, SLIM_DOM0_IF_PositionError, position_error_proto);
	if (position_error == js_obj_nil) {
		goto exit_thread_end;
	}

	error_code = in_result_data;
	if (error_code < 1 || 3 < error_code) {
		error_code = SLIM_GEOLOCATIONERROR_POSITION_UNAVAILABLE;
	}
	if (!TDOMValue_SetInt(thread, &value, error_code)) {
		goto exit_gcunlock;
	}
	if (!TJSObject_InvokePutXSS(thread, position_error, SLIM_T("code"), 4, &value, JS_A_READONLY)) {
		goto exit_domvalue_delete;
	}

	switch (error_code) {
	case SLIM_GEOLOCATIONERROR_PERMISSION_DENIED:
		error_message = DOMString_NewSS(SLIM_T("PERMISSION_DENIED"), 17);
		break;
	default:
		SLIM_ASSERT(slim_false);
	case SLIM_GEOLOCATIONERROR_POSITION_UNAVAILABLE:
		error_message = DOMString_NewSS(SLIM_T("POSITION_UNAVAILABLE"), 20);
		break;
	case SLIM_GEOLOCATIONERROR_TIMEOUT:
		error_message = DOMString_NewSS(SLIM_T("TIMEOUT"), 7);
		break;
	}
	if (error_message == slim_nil) {
		goto exit_domvalue_delete;
	}

	TDOMValue_Delete(&value);
	if (!TDOMValue_SetNewDOMString(thread, &value, error_message)) {
		goto exit_gcunlock;
	}
	if (!TJSObject_InvokePutXSS(thread, position_error, SLIM_T("message"), 7, &value, JS_A_READONLY)) {
		goto exit_domvalue_delete;
	}

	TDOMValue_Delete(&value);
	TDOMValue_SetObj(&value, js_class, position_error);
	result = GeolocationParam_CallCallback(self->fErrorCallback, &value, thread, depot, script_engine);
	TDOMValue_Delete(&value);
	if (result != SLIM_E_OK) {
		goto exit_gcunlock;
	}

	return result;

exit_domvalue_delete:
	TDOMValue_Delete(&value);
exit_gcunlock:
	TJSObject_GCUnlock(js_class, position_error);
exit_thread_end:
	TJSThread_End(thread);
	TJSThread_Delete(thread);
	return SLIM_E_NOMEM;
}

static slim_int
TGeolocationParam_InvokeSuccessCallback(TGeolocationParam *self, TBrowserPane *in_pane, TGeolocationPosition* in_result_data)
{
	slim_int result;
	TPageDepot *depot;
	TPageDepotScriptEngine *script_engine;
	TJSContext context;
	TJSClass *js_class;
	TJSThread thread;
	jsFValue value;
	TJSObject position, coordinates;
	TGeolocationPosition *pos;

	if (self->fSuccessCallback == TDOMObj_Nil) {
		return SLIM_E_OK;
	}

	pos = in_result_data;
	if (!TGeolocationPosition_CheckPositionValidation(pos)) {
		return TGeolocationParam_InvokeErrorCallback(self, in_pane, SLIM_GEOLOCATIONERROR_POSITION_UNAVAILABLE);
	}

	result = GeolocationParam_PrepareCallback(in_pane, &depot, &script_engine, &context, &js_class, &thread);
	if (result != SLIM_E_OK) {
		return result;
	}

	position = JSObjectObject_New(thread, TJSContext_ContextObject(context), JS_OBJ_GCLOCK);
	if (position == js_obj_nil) {
		goto exit_thread_end;
	}

	coordinates = JSObjectObject_New(thread, TJSContext_ContextObject(context), JS_OBJ_GCLOCK);
	if (coordinates == js_obj_nil) {
		goto exit_gcunlock_position;
	}

	if (!TDOMValue_SetDouble(thread, &value, pos->fCoords.fLatitude)) {
		goto exit_gcunlock_coordinates;
	}
	if (!TJSObject_InvokePutXSS(thread, coordinates, SLIM_T("latitude"), 8, &value, JS_A_READONLY)) {
		goto exit_domvalue_delete;
	}

	TDOMValue_Delete(&value);
	if (!TDOMValue_SetDouble(thread, &value, pos->fCoords.fLongitude)) {
		goto exit_gcunlock_coordinates;
	}
	if (!TJSObject_InvokePutXSS(thread, coordinates, SLIM_T("longitude"), 9, &value, JS_A_READONLY)) {
		goto exit_domvalue_delete;
	}

	TDOMValue_Delete(&value);
	if (pos->fCoords.fFlag & SLIM_GEOLOCATION_SUPPORTED_FLAG_ALTITUDE) {
		if (!TDOMValue_SetDouble(thread, &value, pos->fCoords.fAltitude)) {
			goto exit_gcunlock_coordinates;
		}
	} else {
		TDOMValue_SetNull(&value);
	}
	if (!TJSObject_InvokePutXSS(thread, coordinates, SLIM_T("altitude"), 8, &value, JS_A_READONLY)) {
		goto exit_domvalue_delete;
	}

	TDOMValue_Delete(&value);
	if (!TDOMValue_SetDouble(thread, &value, pos->fCoords.fAccuracy)) {
		goto exit_gcunlock_coordinates;
	}
	if (!TJSObject_InvokePutXSS(thread, coordinates, SLIM_T("accuracy"), 8, &value, JS_A_READONLY)) {
		goto exit_domvalue_delete;
	}

	TDOMValue_Delete(&value);
	if (pos->fCoords.fFlag & SLIM_GEOLOCATION_SUPPORTED_FLAG_ALTITUDEACCURACY
		&& pos->fCoords.fFlag & SLIM_GEOLOCATION_SUPPORTED_FLAG_ALTITUDE) {
		if (!TDOMValue_SetDouble(thread, &value, pos->fCoords.fAltitudeAccuracy)) {
			goto exit_gcunlock_coordinates;
		}
	} else {
		TDOMValue_SetNull(&value);
	}
	if (!TJSObject_InvokePutXSS(thread, coordinates, SLIM_T("altitudeAccuracy"), 16, &value, JS_A_READONLY)) {
		goto exit_domvalue_delete;
	}

	TDOMValue_Delete(&value);
	if ((pos->fCoords.fFlag & SLIM_GEOLOCATION_SUPPORTED_FLAG_HEADING
		&& pos->fCoords.fFlag & SLIM_GEOLOCATION_SUPPORTED_FLAG_SPEED
		&& pos->fCoords.fSpeed <= 0.00000000000001)
		||
		(pos->fCoords.fFlag & SLIM_GEOLOCATION_SUPPORTED_FLAG_HEADING
		&& !(pos->fCoords.fFlag & SLIM_GEOLOCATION_SUPPORTED_FLAG_SPEED))) {
		TDOMValue_SetNaN(&value);
	} else if (pos->fCoords.fFlag & SLIM_GEOLOCATION_SUPPORTED_FLAG_HEADING) {
		if (!TDOMValue_SetDouble(thread, &value, pos->fCoords.fHeading)) {
			goto exit_gcunlock_coordinates;
		}
	} else {
		TDOMValue_SetNull(&value);
	}
	if (!TJSObject_InvokePutXSS(thread, coordinates, SLIM_T("heading"), 7, &value, JS_A_READONLY)) {
		goto exit_domvalue_delete;
	}

	TDOMValue_Delete(&value);
	if (pos->fCoords.fFlag & SLIM_GEOLOCATION_SUPPORTED_FLAG_SPEED) {
		if (!TDOMValue_SetDouble(thread, &value, pos->fCoords.fSpeed)) {
			goto exit_gcunlock_coordinates;
		}
	} else {
		TDOMValue_SetNull(&value);
	}
	if (!TJSObject_InvokePutXSS(thread, coordinates, SLIM_T("speed"), 5, &value, JS_A_READONLY)) {
		goto exit_domvalue_delete;
	}

	TDOMValue_Delete(&value);
	TDOMValue_SetObj(&value, js_class, coordinates);
	if (!TJSObject_InvokePutXSS(thread, position, SLIM_T("coords"), 6, &value, JS_A_READONLY)) {
		goto exit_domvalue_delete;
	}

	TDOMValue_Delete(&value);
	if (!TDOMValue_SetDouble(thread, &value, pos->fTimestamp))
	//	TDOMValue_SetNewDateObj(thread, &value, &pos->fTimestamp)) 
	{
		goto exit_gcunlock_coordinates;
	}
	if (!TJSObject_InvokePutXSS(thread, position, SLIM_T("timestamp"), 9, &value, JS_A_READONLY)) {
		goto exit_domvalue_delete;
	}

	TDOMValue_Delete(&value);
	TDOMValue_SetObj(&value, js_class, position);
	result = GeolocationParam_CallCallback(self->fSuccessCallback, &value, thread, depot, script_engine);
	TDOMValue_Delete(&value);
	if (result != SLIM_E_OK) {
		goto exit_gcunlock_coordinates;
	}

	return result;

exit_domvalue_delete:
	TDOMValue_Delete(&value);
exit_gcunlock_coordinates:
	TJSObject_GCUnlock(js_class, coordinates);
exit_gcunlock_position:
	TJSObject_GCUnlock(js_class, position);
exit_thread_end:
	TJSThread_End(thread);
	TJSThread_Delete(thread);
	return SLIM_E_NOMEM;
}

slim_int
DOMBind_NotifyGeolocationPosition(TDOMBindClass *in_class, TGeolocationAsyncInfo in_async_info, TBrowserPane *in_pane, slim_int in_result_type, slim_opaque in_result_data)
{
	slim_int result;
	iTGeolocationAsyncInfo *iinfo;
	TGeolocationObject obj;
	iTGeolocationObject *iobj;
	TGeolocationPosition *position;
	slim_int error_code;
	TGeolocationParam param;
	TScriptEngineClass *engine_class;
	slim_int type;
	TScriptEngineContext context;

	if (!in_async_info || !in_pane || !in_result_data) {
		return SLIM_E_INVAL;
	}
	context = TBrowserPane_JSContext(in_pane);
	if (context == slim_nil) {
		return SLIM_E_INVAL;
	}
	engine_class = TJSContext_JSClass(context);

	iinfo = TGeolocationAsyncInfo_Locate(in_async_info);
	obj = iinfo->fGeolocation;
	type = iinfo->fType;
	TGeolocationObject_GetParam(obj, iinfo->fAsyncRequestPix, &param);
	TGeolocationAsyncInfo_Unlocate(in_async_info);

	switch (in_result_type) {
	case SLIM_GEOLOCATION_NOTIFY_TYPE_SUCCESS:
		position = (TGeolocationPosition*)in_result_data;
		result = TGeolocationParam_InvokeSuccessCallback(&param, in_pane, position);
		break;
	case SLIM_GEOLOCATION_NOTIFY_TYPE_ERROR:
		error_code = (slim_int)in_result_data;
		result = TGeolocationParam_InvokeErrorCallback(&param, in_pane, error_code);
		break;
	default:
		SLIM_ASSERT(slim_false);
		result = SLIM_E_INVAL;
		break;
	}

	iobj = TGeolocationObject_Lock(obj);
	if (type == SLIM_GEOLOCATION_ASYNC_TYPE_GETCURRENT) {
		if (param.fSuccessCallback != TDOMObj_Nil) {
			TDOMObj_GCUnlock(engine_class, param.fSuccessCallback);
		}
		if (param.fErrorCallback != TDOMObj_Nil) {
			TDOMObj_GCUnlock(engine_class, param.fErrorCallback);
		}
		TSpecList_Remove(&iobj->fAsyncRequestList, iinfo->fAsyncRequestPix);
	}
	TGeolocationObject_Unlock(obj);

	if (type == SLIM_GEOLOCATION_ASYNC_TYPE_GETCURRENT) {
		slim_handle_free((slim_handle)in_async_info);
	}

	return result;
}

#endif /* SLIM_CONFIG_USE_GEOLOCATION */
#endif /* SLIM_CONFIG_DOM */
#endif /* SLIM_CONFIG_LOOM */
