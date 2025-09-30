/*
	slim_jil_exception.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_JS_CUSTOM
#ifdef SLIM_CONFIG_USE_JIL_SILVER
#include <slim/widget/widgetplayer/widget/widget.h>
#include <slim/private/widget/widgetplayer/widget/widget.h>
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/jil/jil.h>

#define SLIM_JIL_EXCEPTIONTYPES_NAME (SLIM_T("ExceptionTypes"))
#define SLIM_JIL_EXCEPTIONTYPES_NAME_LEN 14

#define SLIM_JIL_EXCEPTIONTYPES_CONSATTRIBUTES (SLIM_ARRAYSIZE(cSlimConstAttributeInfo_JilExceptionTypes))
SLIM_PRIVATE SLIM_ROM TJSCustomConstAttributeInfo cSlimConstAttributeInfo_JilExceptionTypes[] = {
	{SLIM_JIL_EXCEPTIONTYPES_INVALID_PARAMETER, SLIM_JIL_EXCEPTIONTYPES_INVALID_PARAMETER_LEN, SLIM_JSCUSTOMVALUE_TYPE_STRING, (slim_opaque)SLIM_JIL_EXCEPTIONTYPES_INVALID_PARAMETER},
	{SLIM_JIL_EXCEPTIONTYPES_SECURITY, SLIM_JIL_EXCEPTIONTYPES_SECURITY_LEN, SLIM_JSCUSTOMVALUE_TYPE_STRING, (slim_opaque)SLIM_JIL_EXCEPTIONTYPES_SECURITY},
	{SLIM_JIL_EXCEPTIONTYPES_UNKNOWN, SLIM_JIL_EXCEPTIONTYPES_UNKNOWN_LEN, SLIM_JSCUSTOMVALUE_TYPE_STRING, (slim_opaque)SLIM_JIL_EXCEPTIONTYPES_UNKNOWN},
	{SLIM_JIL_EXCEPTIONTYPES_UNSUPPORTED, SLIM_JIL_EXCEPTIONTYPES_UNSUPPORTED_LEN, SLIM_JSCUSTOMVALUE_TYPE_STRING, (slim_opaque)SLIM_JIL_EXCEPTIONTYPES_UNSUPPORTED}
};

static slim_int
TJSJilWidgetObject_PutExceptionTypesObject(TJSThread in_thread, TJSObject in_object)
{
	TJSClass *classe;
	TJSObject obj;
	TJSGlueValue value;
	slim_int i, ret;
	slim_bool ok;

	classe = TJSThread_JSClass(in_thread);

	obj = JSObjectObject_New(in_thread, TJSThread_ContextObject((TJSThread)in_thread), JS_OBJ_PERMANENT);
	if (obj == js_obj_nil) {
		return SLIM_E_NOMEM;
	}

	for (i = 0; i < SLIM_JIL_EXCEPTIONTYPES_CONSATTRIBUTES; i++) {
		ret = JSCustom_SetConstAttribute((slim_opaque)obj, (slim_opaque)in_thread,
						(TJSCustomConstAttributeInfo *)&cSlimConstAttributeInfo_JilExceptionTypes[i]);
		if (ret != SLIM_E_OK) {
			goto exit;
		}
	}

	TJSGlueValue_SetObj(&value, classe, obj);

	ok = JSCustom_JSObject_PutSS(in_thread, in_object, SLIM_JIL_EXCEPTIONTYPES_NAME, SLIM_JIL_EXCEPTIONTYPES_NAME_LEN,
						&value, JS_A_READONLY);

	ret = ok ? SLIM_E_OK : SLIM_E_NOMEM;

exit:
	TJSObject_GCUnlock(classe, obj);

	return ret;
}

static TJSObject
JSJilExceptionrConstructor_GetPrototype(TJSThread in_thread, TJSObject in_obj)
{
	TJSClass *classe;
	TJSObject proto;
	TJSGlueValue value, value2;
	slim_bool ok;

	classe = TJSThread_JSClass(in_thread);

	/* get Exception object */
	ok = TJSObject_InvokeGetSS(in_thread, in_obj, SLIM_JIL_EXCEPTION_OBJECT_NAME,
						SLIM_JIL_EXCEPTION_OBJECT_NAME_LEN, &value);
	if (!ok) {
		goto new_proto;
	}
	if (!TJSGlueValue_IsObj(&value)) {
		SLIM_ASSERT(slim_false);
		return js_obj_nil;
	}

	/* TJSGlueValue_Obj(&value) is CCodeObject */
	ok = TJSObject_InvokeGetSS(in_thread, TJSGlueValue_Obj(&value), SLIM_T("prototype"), 9, &value2);
	TJSGlueValue_DeleteNTS(&value);
	if (!ok) {
		SLIM_ASSERT(slim_false);
		return js_obj_nil;
	}
	if (!TJSGlueValue_IsObj(&value2)) {
		TJSGlueValue_DeleteNTS(&value2);
		SLIM_ASSERT(slim_false);
		return js_obj_nil;
	}
	proto = TJSGlueValue_Obj(&value2);
	TJSGlueValue_DeleteNTS(&value2);

	if (proto != js_obj_nil) {
		TJSObject_GCLock(classe, proto);
		return proto;
	}

new_proto:
	proto = JSObjectObject_New(in_thread, TJSThread_ContextObject(in_thread), SLIM_JSGC_GEN_TEMPORARY);
	if (proto == js_obj_nil) {
		return js_obj_nil;
	}

	return proto;
}

static TJSObject
JSJilExceptionObject_New(TJSThread in_thread)
{
	TJSClass *classe;
	TJSContext ctx;
	TJSObject gobj, widget_obj, self, proto;
	TJSGlueValue value;
	slim_bool ok;
	slim_int ret;

	classe = TJSThread_JSClass(in_thread);
	ctx = TJSThread_Context(in_thread);
	gobj = TJSContext_GObj(ctx);

	ok = TJSObject_InvokeGetSS(in_thread, gobj, SLIM_T("Widget"), 6, &value);
	if (!ok) {
		SLIM_ASSERT(slim_false);
		return js_obj_nil;
	}

	if (!TJSGlueValue_IsObj(&value)) {
		TJSGlueValue_DeleteNTS(&value);
		SLIM_ASSERT(slim_false);
		return js_obj_nil;
	}
	widget_obj = TJSGlueValue_Obj(&value);
	SLIM_ASSERT(widget_obj != js_obj_nil);
	TJSGlueValue_DeleteNTS(&value);

	self = JSObjectObject_New(in_thread, TJSThread_ContextObject((TJSThread)in_thread), JS_OBJ_GCLOCK);
	if (self == js_obj_nil) {
		return js_obj_nil;
	}

	proto = JSJilExceptionrConstructor_GetPrototype(in_thread, widget_obj);
	if  (proto == js_obj_nil) {
		TJSObject_GCUnlock(classe, self);
		return js_obj_nil;
	}
	TJSObject_SetPrototype(classe, self, proto);
	TJSObject_GCUnlock(classe, proto);

	ret = TJSJilWidgetObject_PutExceptionTypesObject(in_thread, self);
	if (ret != SLIM_E_OK) {
		TJSObject_GCUnlock(classe, self);
		return js_obj_nil;
	}

	return self;
}

void
TJSJilObject_Exception(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_arg)
{
	TJSClass *classe;
	TJSObject obj;

	classe = TJSThread_JSClass(in_thrd);

	obj = JSJilExceptionObject_New(in_thrd);
	if (obj == js_obj_nil) {
		return;
	}

	if (!JSCustom_JSObject_PutSS_SS(in_thrd, obj, SLIM_T("type"), 4, slim_nil, 0, JS_A_DONTDELETE) ||
		!JSCustom_JSObject_PutSS_SS(in_thrd, obj, SLIM_T("message"), 7, slim_nil, 0, JS_A_DONTDELETE)) {
		TJSObject_GCUnlock(classe, obj);
		return;
	}

	TJSThread_ReturnSetObj(in_thrd, obj);
	TJSObject_GCUnlock(classe, obj);
}

slim_bool
JSJilExceptionConstructor_Register(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object)
{
	TJSClass *js_class;
	TWidgetClass *widget_class;
	TJSObject proto, obj;
	TJSCCodeInfo *ccode_info;
	TJSGlueValue v;
	slim_bool ok;

	js_class = TJSThread_JSClass(in_thrd);
	widget_class = WidgetJS_WidgetClass(in_thrd);

	proto = JSJilExceptionrConstructor_GetPrototype(in_thrd, in_obj);
	if (proto == js_obj_nil) {
		return slim_false;
	}

	ccode_info = widget_class->fJSJilClass.fJSCCodeInfo_Exception;
	obj = JSCCodeObject_New(in_thrd, in_context_object, JS_OBJ_PERMANENT, proto,
						slim_nil, ccode_info, slim_nil);
	TJSObject_GCUnlock(js_class, proto);
	if (obj == js_obj_nil) {
		return slim_false;
	}

	TJSGlueValue_SetObj(&v, js_class, obj);
#ifdef SLIM_CONFIG_LOOM
	ok = TJSObject_PutSSW(in_thrd, in_obj, ccode_info->fFuncName, sii_uc_strlen(ccode_info->fFuncName),
		&v, JS_A_READONLY | JS_A_DONTENUM);
#else /* SLIM_CONFIG_LOOM */
	ok = TJSObject_PutSS(in_thrd, in_obj, ccode_info->fFuncName, slim_strlen(ccode_info->fFuncName),
						 &v, JS_A_READONLY | JS_A_DONTENUM);
#endif /* SLIM_CONFIG_LOOM */

	TJSObject_GCUnlock(js_class, obj);

	return ok;
}

slim_opaque
JilJSErrorObject_New(slim_opaque in_thrd, slim_char *in_type, slim_char *in_message)
{
	TJSThread thread;
	TJSClass *classe;
	TJSObject self;
	slim_bool ok;

	thread = (TJSThread)in_thrd;
	classe = TJSThread_JSClass(thread);

	self = JSJilExceptionObject_New(thread);
	if (self == js_obj_nil) {
		return slim_nil;
	}

	ok = JSCustom_JSObject_PutSS_SS(thread, self, SLIM_T("type"), 4, in_type, slim_strlen(in_type), JS_A_NORMAL);
	ok = ok && JSCustom_JSObject_PutSS_SS(thread, self, SLIM_T("message"), 7, in_message, slim_strlen(in_message), JS_A_NORMAL);
	if (!ok) {
		TJSObject_GCUnlock(classe, self);
		return slim_nil;
	}

	return (slim_opaque)self;
}

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_JIL_SILVER */
#else
typedef slim_int avoid_compile_error2;
#endif /* SLIM_CONFIG_USE_JS_CUSTOM */
