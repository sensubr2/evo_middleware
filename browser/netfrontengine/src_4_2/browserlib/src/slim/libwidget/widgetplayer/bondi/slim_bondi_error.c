/*
	slim_bondi_error.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file  slim_bondi_error.c
 */

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_BONDI

#include <slim/widget/widgetplayer/widget/widget.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/widget.h>
#include <slim/private/widget/widgetplayer/bondi/bondi.h>

static slim_int
BondiJSNativeErrorObject_Name(slim_int in_type, slim_char **out_s)
{
	slim_int l;

	switch(in_type) {
	case JS_BONDI_ERR_GENERICERROR:
		*out_s = SLIM_T("GenericError");	l = 12;
		break;
	case JS_BONDI_ERR_DEVICEAPIERROR:
		*out_s = SLIM_T("DeviceAPIError");	l = 14;
		break;
	case JS_BONDI_ERR_SECURITYERROR:
		*out_s = SLIM_T("SecurityError");	l = 13;
		break;
#ifdef SLIM_CONFIG_USE_JS_CUSTOM
#ifdef SLIM_CONFIG_USE_BONDI_GALLERY
	case JS_BONDI_ERR_GALLERYERROR:
		*out_s = SLIM_T("GalleryError");	l = 12;
		break;
#endif /* SLIM_CONFIG_USE_BONDI_GALLERY */
#ifdef SLIM_CONFIG_USE_BONDI_GEOLOCATION
	case JS_BONDI_ERR_POSITIONERROR:
		*out_s = SLIM_T("PositinoError");	l = 13;
		break;
#endif /* SLIM_CONFIG_USE_BONDI_GEOLOCATION */
#endif /* SLIM_CONFIG_USE_JS_CUSTOM */
	default:
		SLIM_ASSERT(slim_false);
		*out_s = slim_nil; l = 0;
	}
	return l;
}

static TJSObject
BondiJSNativeError_GetPrototype(TJSThread in_thread, TJSObject in_obj, TJSObject in_context_object,
										 slim_int in_type)
{
	TJSClass *js_class;
	TJSObject proto, p;
	TJSGlueValue v;
	slim_bool ok;
	slim_int l;
	slim_char *s;

	js_class = TJSThread_JSClass(in_thread);

	l = BondiJSNativeErrorObject_Name(in_type, &s);
	SLIM_ASSERT(l > 0);

	ok = TJSObject_InvokeGetSS(in_thread, in_obj, s, l, &v);
	if (!ok) {
		goto new_proto;
	}

	if (!TJSGlueValue_IsObj(&v)) {
		SLIM_ASSERT(slim_false);
		return js_obj_nil;
	}

	/* TJSGlueValue_Obj(&v) is CCodeObject */
	ok = TJSObject_InvokeGetSS(in_thread, TJSGlueValue_Obj(&v), SLIM_T("prototype"), 9, &v);
	if (!ok) {
		return js_obj_nil;
	}

	if (!TJSGlueValue_IsObj(&v)) {
		TJSGlueValue_DeleteNTS(&v);
		SLIM_ASSERT(slim_false);
		return js_obj_nil;
	}
	proto = TJSGlueValue_Obj(&v);

	if (proto != js_obj_nil) {
		TJSObject_GCLock(js_class, proto);
		return proto;
	}
new_proto:
	p = js_obj_nil;
	if (in_type != JS_BONDI_ERR_GENERICERROR) {
		ok = TJSObject_InvokeGetSS(in_thread, in_obj, SLIM_T("GenericError"), 12, &v);
		if (!ok) {
			return js_obj_nil;
		}
		if (!TJSGlueValue_IsObj(&v)) {
			SLIM_ASSERT(slim_false);
			return js_obj_nil;
		}
		
		/* TJSGlueValue_Obj(&v) is CCodeObject */
		ok = TJSObject_InvokeGetSS(in_thread, TJSGlueValue_Obj(&v), SLIM_T("prototype"), 9, &v);
		if (!ok) {
			return js_obj_nil;
		}

		if (!TJSGlueValue_IsObj(&v)) {
			TJSGlueValue_DeleteNTS(&v);
			SLIM_ASSERT(slim_false);
			return js_obj_nil;
		}
		p = TJSGlueValue_Obj(&v);
	}

	proto = JSObjectObject_New(in_thread, in_context_object, SLIM_JSGC_GEN_TEMPORARY);
	if (proto == js_obj_nil) {
		return js_obj_nil;
	}
	if (in_type != JS_BONDI_ERR_GENERICERROR) {
		TJSObject_SetPrototype(js_class, proto, p);
	}

	if (!JSCustom_JSObject_PutSS_SS(in_thread, proto, SLIM_T("name"), 4, s, l, JS_A_DONTENUM) ||
		!JSCustom_JSObject_PutSS_SS(in_thread, proto, SLIM_T("message"), 7, slim_nil, 0, JS_A_DONTENUM)) {
		TJSObject_GCUnlock(js_class, proto);
		return js_obj_nil;
	}

	switch(in_type) {
	case JS_BONDI_ERR_GENERICERROR:
		break;
	case JS_BONDI_ERR_DEVICEAPIERROR:
		TJSGlueValue_SetInt(in_thread, &v, JS_BONDI_DEVICEAPIERROR_UNKNOWN_ERROR);
		if (!JSCustom_JSObject_PutSS(in_thread, proto, SLIM_T("UNKNOWN_ERROR"), 13, &v, JS_A_NORMAL))
			goto memory_error;
		TJSGlueValue_SetInt(in_thread, &v, JS_BONDI_DEVICEAPIERROR_INVALID_ARGUMENT_ERROR);
		if (!JSCustom_JSObject_PutSS(in_thread, proto, SLIM_T("INVALID_ARGUMENT_ERROR"), 22, &v, JS_A_NORMAL))
			goto memory_error;
		TJSGlueValue_SetInt(in_thread, &v, JS_BONDI_DEVICEAPIERROR_NOT_FOUND_ERROR);
		if (!JSCustom_JSObject_PutSS(in_thread, proto, SLIM_T("NOT_FOUND_ERROR"), 15, &v, JS_A_NORMAL))
			goto memory_error;
		TJSGlueValue_SetInt(in_thread, &v, JS_BONDI_DEVICEAPIERROR_PENDING_OPERATION_ERROR);
		if (!JSCustom_JSObject_PutSS(in_thread, proto, SLIM_T("PENDING_OPERATION_ERROR"), 23, &v, JS_A_NORMAL))
			goto memory_error;
		TJSGlueValue_SetInt(in_thread, &v, JS_BONDI_DEVICEAPIERROR_UNKNOWN_IO_ERROR);
		if (!JSCustom_JSObject_PutSS(in_thread, proto, SLIM_T("IO_ERROR"), 8, &v, JS_A_NORMAL))
			goto memory_error;
		TJSGlueValue_SetInt(in_thread, &v, JS_BONDI_DEVICEAPIERROR_NOT_SUPPORTED_ERROR);
		if (!JSCustom_JSObject_PutSS(in_thread, proto, SLIM_T("NOT_SUPPORTED_ERROR"), 19, &v, JS_A_NORMAL))
			goto memory_error;
		break;
	case JS_BONDI_ERR_SECURITYERROR:
		TJSGlueValue_SetInt(in_thread, &v, JS_BONDI_SECURITYERROR_PERMISSION_DENIED_ERROR);
		if (!JSCustom_JSObject_PutSS(in_thread, proto, SLIM_T("PERMISSION_DENIED_ERROR"), 23, &v, JS_A_NORMAL))
			goto memory_error;
		break;
#ifdef SLIM_CONFIG_USE_JS_CUSTOM
#ifdef SLIM_CONFIG_USE_BONDI_GALLERY
	case JS_BONDI_ERR_GALLERYERROR:
		TJSGlueValue_SetInt(in_thread, &v, JS_BONDI_GALLERYERROR_OPEN_ERROR);
		if (!JSCustom_JSObject_PutSS(in_thread, proto, SLIM_T("GALLERY_OPEN_ERROR"), 18, &v, JS_A_NORMAL))
			goto memory_error;
		TJSGlueValue_SetInt(in_thread, &v, JS_BONDI_GALLERYERROR_NOT_OPEN_ERROR);
		if (!JSCustom_JSObject_PutSS(in_thread, proto, SLIM_T("GALLERY_NOT_OPEN_ERROR"), 22, &v, JS_A_NORMAL))
			goto memory_error;
		break;
#endif /* SLIM_CONFIG_USE_BONDI_GALLERY */
#ifdef SLIM_CONFIG_USE_BONDI_GEOLOCATION
	case JS_BONDI_ERR_POSITIONERROR:
		TJSGlueValue_SetInt(in_thread, &v, JS_BONDI_GEOLOCATIONERROR_UNKNOWN_ERROR);
		if (!JSCustom_JSObject_PutSS(in_thread, proto, SLIM_T("UNKNOWN_ERROR"), 13, &v, JS_A_NORMAL))
			goto memory_error;
		TJSGlueValue_SetInt(in_thread, &v, JS_BONDI_GEOLOCATIONERROR_POSITION_UNAVAILABLE_ERROR);
		if (!JSCustom_JSObject_PutSS(in_thread, proto, SLIM_T("POSITION_UNAVAILABLE_ERROR"), 26, &v, JS_A_NORMAL))
			goto memory_error;
		TJSGlueValue_SetInt(in_thread, &v, JS_BONDI_GEOLOCATIONERROR_TIMEOUT_ERROR);
		if (!JSCustom_JSObject_PutSS(in_thread, proto, SLIM_T("TIMEOUT_ERROR"), 13, &v, JS_A_NORMAL))
			goto memory_error;
		break;
#endif /* SLIM_CONFIG_USE_BONDI_GEOLOCATION */
#endif /* SLIM_CONFIG_USE_JS_CUSTOM */

	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return proto;

memory_error:
	TJSObject_GCUnlock(js_class, proto);
	return js_obj_nil;
}

static slim_bool
BondiJSNativeErrorConstructor_Register(TJSThread in_thread, TJSObject in_obj, TJSObject in_context_object,
										 TJSCCodeInfo *in_ccode_info, slim_int in_type)
{
	TJSClass *js_class;
	TJSObject proto, object;
	TJSGlueValue v;
	slim_bool ok;

	js_class = TJSThread_JSClass(in_thread);

	proto = BondiJSNativeError_GetPrototype(in_thread, in_obj, in_context_object, in_type);
	if (proto == js_obj_nil) {
		return slim_false;
	}

	object = JSCCodeObject_New(in_thread, in_context_object, JS_OBJ_PERMANENT, proto,
						slim_nil, in_ccode_info, slim_nil);
	TJSObject_GCUnlock(js_class, proto);
	if (object == js_obj_nil) {
		return slim_false;
	}

	TJSGlueValue_SetObj(&v, js_class, object);
#ifdef SLIM_CONFIG_LOOM
	ok = TJSObject_PutSSW(in_thread, in_obj, in_ccode_info->fFuncName, sii_uc_strlen(in_ccode_info->fFuncName),
		&v, JS_A_READONLY | JS_A_DONTENUM);
#else /* SLIM_CONFIG_LOOM */
	ok = TJSObject_PutSS(in_thread, in_obj, in_ccode_info->fFuncName, slim_strlen(in_ccode_info->fFuncName),
						 &v, JS_A_READONLY | JS_A_DONTENUM);
#endif /* SLIM_CONFIG_LOOM */
	TJSObject_GCUnlock(js_class, object);

	return ok;
}

slim_bool
BondiJSGenericErrorConstructor_Register(TJSThread in_thread, TJSObject in_obj, TJSObject in_context_object,
										 TJSCCodeInfo *in_ccode_info)
{
	return BondiJSNativeErrorConstructor_Register(in_thread, in_obj, in_context_object, in_ccode_info, JS_BONDI_ERR_GENERICERROR);
}

slim_bool
BondiJSDeviceErrorConstructor_Register(TJSThread in_thread, TJSObject in_obj, TJSObject in_context_object,
										 TJSCCodeInfo *in_ccode_info)
{
	return BondiJSNativeErrorConstructor_Register(in_thread, in_obj, in_context_object, in_ccode_info, JS_BONDI_ERR_DEVICEAPIERROR);
}

slim_bool
BondiJSSecurityErrorConstructor_Register(TJSThread in_thread, TJSObject in_obj, TJSObject in_context_object,
										 TJSCCodeInfo *in_ccode_info)
{
	return BondiJSNativeErrorConstructor_Register(in_thread, in_obj, in_context_object, in_ccode_info, JS_BONDI_ERR_SECURITYERROR);
}

slim_bool
BondiJSErrorConstructors_Register(TJSThread in_thread, TJSObject in_obj, TJSObject in_context_object)
{
	TWidgetClass *widget_class;
	TWidgetJSBondiClass *bondi_class;
	slim_bool ok;

	widget_class = WidgetJS_WidgetClass(in_thread);
	bondi_class = &widget_class->fJSBondiClass;

	ok = BondiJSGenericErrorConstructor_Register(in_thread, in_obj, in_context_object, (TJSCCodeInfo *)bondi_class->fJSCCodeInfo_GenericError);
	ok = ok && BondiJSDeviceErrorConstructor_Register(in_thread, in_obj, in_context_object, (TJSCCodeInfo *)bondi_class->fJSCCodeInfo_DeviceAPIError);
	ok = ok && BondiJSSecurityErrorConstructor_Register(in_thread, in_obj, in_context_object, (TJSCCodeInfo *)bondi_class->fJSCCodeInfo_SecurityError);
#ifdef SLIM_CONFIG_USE_BONDI_GALLERY
	ok = ok && BondiJSGalleryErrorConstructor_Register(in_thread, in_obj, in_context_object, (TJSCCodeInfo *)bondi_class->fJSCCodeInfo_GalleryError);
#endif /* SLIM_CONFIG_USE_BONDI_GALLERY */
#ifdef SLIM_CONFIG_USE_BONDI_GEOLOCATION
	ok = ok && BondiJSPositionErrorConstructor_Register(in_thread, in_obj, in_context_object, (TJSCCodeInfo *)bondi_class->fJSCCodeInfo_PositionError);
#endif /* SLIM_CONFIG_USE_BONDI_GEOLOCATION */

	return ok;
}

static TJSObject
TJSGlobalObject_BondiNativeError(TJSThread in_thread, TJSObject in_this, TJSObject in_function, TJSGlueRegArray *in_arg, slim_int in_code)
{
	TJSObject self, proto;
	TJSClass *classe;
	TJSGlueValue v;
	slim_bool ok;

	classe = TJSThread_JSClass(in_thread);

	/* in_function is CCodeObject */
	ok = TJSObject_InvokeGetSS(in_thread, in_function, SLIM_T("prototype"), 9, &v);
	if (!ok) {
		return js_obj_nil;
	}

	if (!TJSGlueValue_IsObj(&v)) {
		TJSGlueValue_DeleteNTS(&v);
		SLIM_ASSERT(slim_false);
		return js_obj_nil;
	}
	proto = TJSGlueValue_Obj(&v);

	self = JSObjectObject_New(in_thread, TJSThread_ContextObject(in_thread), JS_OBJ_GCLOCK);
	if (self == js_obj_nil) {
		return js_obj_nil;
	}

	TJSObject_SetPrototype(classe, self, proto);

	if (in_code >= 0) {
		TJSGlueValue_SetInt(in_thread, &v, in_code);
		if (!JSCustom_JSObject_PutSS(in_thread, self, SLIM_T("code"), 4, &v, JS_A_NORMAL)) {
			TJSObject_GCUnlock(classe, self);
			return js_obj_nil;
		}
	}

	TJSObject_GCUnlock(classe, self);

	return self;
}

void
TJSGlobalObject_GenericError(TJSThread in_thread, TJSObject in_this, TJSObject in_function, TJSGlueRegArray *in_arg)
{
	TJSObject obj;

	obj = TJSGlobalObject_BondiNativeError(in_thread, in_this, in_function, in_arg, -1);
	if (obj == js_obj_nil) {
		TJSThread_SetMemoryError(in_thread);
		return;
	}
	TJSThread_ReturnSetObj(in_thread, obj);
}

void
TJSGlobalObject_DeviceAPIError(TJSThread in_thread, TJSObject in_this, TJSObject in_function, TJSGlueRegArray *in_arg)
{
	TJSObject obj;

	obj = TJSGlobalObject_BondiNativeError(in_thread, in_this, in_function, in_arg, -1);
	if (obj == js_obj_nil) {
		TJSThread_SetMemoryError(in_thread);
		return;
	}
	TJSThread_ReturnSetObj(in_thread, obj);
}

void
TJSGlobalObject_SecurityError(TJSThread in_thread, TJSObject in_this, TJSObject in_function, TJSGlueRegArray *in_arg)
{
	TJSObject obj;

	obj = TJSGlobalObject_BondiNativeError(in_thread, in_this, in_function, in_arg, -1);
	if (obj == js_obj_nil) {
		TJSThread_SetMemoryError(in_thread);
		return;
	}
	TJSThread_ReturnSetObj(in_thread, obj);
}

#ifdef SLIM_CONFIG_USE_BONDI_GALLERY

slim_bool
BondiJSGalleryErrorConstructor_Register(TJSThread in_thread, TJSObject in_obj, TJSObject in_context_object,
										 TJSCCodeInfo *in_ccode_info)
{
	return BondiJSNativeErrorConstructor_Register(in_thread, in_obj, in_context_object, in_ccode_info, JS_BONDI_ERR_GALLERYERROR);
}

void
TJSGlobalObject_GalleryError(TJSThread in_thread, TJSObject in_this, TJSObject in_function, TJSGlueRegArray *in_arg)
{
	TJSObject obj;

	obj = TJSGlobalObject_BondiNativeError(in_thread, in_this, in_function, in_arg, -1);
	if (obj == js_obj_nil) {
		TJSThread_SetMemoryError(in_thread);
		return;
	}
	TJSThread_ReturnSetObj(in_thread, obj);
}

#endif /* SLIM_CONFIG_USE_BONDI_GALLERY */


#ifdef SLIM_CONFIG_USE_BONDI_GEOLOCATION

slim_bool
BondiJSPositionErrorConstructor_Register(TJSThread in_thread, TJSObject in_obj, TJSObject in_context_object,
										  TJSCCodeInfo *in_ccode_info)
{
	return BondiJSNativeErrorConstructor_Register(in_thread, in_obj, in_context_object, in_ccode_info, JS_BONDI_ERR_GALLERYERROR);
}

void
TJSGlobalObject_PositionError(TJSThread in_thread, TJSObject in_this, TJSObject in_function, TJSGlueRegArray *in_arg)
{
	TJSObject obj;
	
	obj = TJSGlobalObject_BondiNativeError(in_thread, in_this, in_function, in_arg, -1);
	if (obj == js_obj_nil) {
		TJSThread_SetMemoryError(in_thread);
		return;
	}
	TJSThread_ReturnSetObj(in_thread, obj);
}

#endif /* SLIM_CONFIG_USE_BONDI_GEOLOCATION */

void
BondiJSErrorObject_ThrowException(TJSThread in_thrd, slim_int in_type, slim_int in_code)
{
	TJSObject obj;
	TJSClass *classe;

	classe = TJSThread_JSClass(in_thrd);
	obj = (TJSObject)BondiJSErrorObject_New((slim_opaque)in_thrd, in_type, in_code);
	if (obj != js_obj_nil) {
		JSCustom_JSObject_PutSS_SS(in_thrd, obj, SLIM_T("message"), 7, SLIM_T("operation is inhibited"),
					22, JS_A_NORMAL);
		TJSThread_SetUserErrorObject(in_thrd, obj);
		TJSObject_GCUnlock(classe, obj);
	}
}

slim_opaque
BondiJSErrorObject_New(slim_opaque in_thrd, slim_int in_type, slim_int in_code)
{
	TJSThread thread;
	TJSClass *classe;
	TJSContext context;
	TJSObject gobj, proto, self;
	
	TJSGlueValue code;

	thread = (TJSThread)in_thrd;
	classe = TJSThread_JSClass(thread);
	context = TJSThread_Context((TJSThread)in_thrd);

	gobj = TJSContext_GObj(context);
	proto = BondiJSNativeError_GetPrototype(thread, gobj, TJSContext_ContextObject(context), in_type);
	self = JSObjectObject_New(thread, TJSContext_ContextObject(context), JS_OBJ_GCLOCK);
	if (self == js_obj_nil) {
		return slim_nil;
	}

	TJSObject_SetPrototype(classe, self, proto);
	TJSObject_GCUnlock(classe, proto);

	if (in_code >= 0) {
		TJSGlueValue_SetInt(thread, &code, in_code);
		if (!JSCustom_JSObject_PutSS(thread, self, SLIM_T("code"), 4, &code, JS_A_READONLY)) {
			TJSObject_GCUnlock(classe, self);
			return slim_nil;
		}
	}

	return (slim_opaque)self;
}

#else /* SLIM_CONFIG_USE_BONDI */
typedef slim_int slim_widget_avoid_compile_error;
#endif /* SLIM_CONFIG_USE_BONDI */
