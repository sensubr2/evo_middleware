/*
	jserr.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>
#ifndef SLIM_CONFIG_LOOM

static slim_int
JSNativeErrorObject_Name(slim_int in_type, slim_char **out_s)
{
	slim_int l;

	switch(in_type) {
	case JS_ERR_ERROR:
		*out_s = SLIM_TKNAM_JSTOKEN_Error;	l = SLIM_TKLEN_JSTOKEN_Error;
		break;
	case JS_ERR_EVALERROR:
		*out_s = SLIM_TKNAM_JSTOKEN_EvalError;	l = SLIM_TKLEN_JSTOKEN_EvalError;
		break;
	case JS_ERR_RANGEERROR:
		*out_s = SLIM_TKNAM_JSTOKEN_RangeError;	l = SLIM_TKLEN_JSTOKEN_RangeError;
		break;
	case JS_ERR_REFERENCEERROR:
		*out_s = SLIM_TKNAM_JSTOKEN_ReferenceError;	l = SLIM_TKLEN_JSTOKEN_ReferenceError;
		break;
	case JS_ERR_SYNTAXERROR:
		*out_s = SLIM_TKNAM_JSTOKEN_SyntaxError;	l = SLIM_TKLEN_JSTOKEN_SyntaxError;
		break;
	case JS_ERR_TYPEERROR:
		*out_s = SLIM_TKNAM_JSTOKEN_TypeError;	l = SLIM_TKLEN_JSTOKEN_TypeError;
		break;
	case JS_ERR_URIERROR:
		*out_s = SLIM_TKNAM_JSTOKEN_URIError;	l = SLIM_TKLEN_JSTOKEN_URIError;
		break;
	default:
		SLIM_ASSERT(slim_false);
		*out_s = slim_nil; l = 0;
	}
	return l;
}

static void
JSNativeErrorObject_Code(slim_int in_type, TJSValue *out_code)
{
	switch(in_type) {
	case JS_ERR_RANGEERROR:
		TJSValue_SetInt(out_code, 101);
		break;
	case JS_ERR_REFERENCEERROR:
		TJSValue_SetInt(out_code, 102);
		break;
	case JS_ERR_SYNTAXERROR:
		TJSValue_SetInt(out_code, 103);
		break;
	case JS_ERR_TYPEERROR:
		TJSValue_SetInt(out_code, 104);
		break;
	case JS_ERR_URIERROR:
		TJSValue_SetInt(out_code, 105);
		break;
	case JS_ERR_EVALERROR:
		TJSValue_SetInt(out_code, 106);
		break;
	default:
		TJSValue_SetNaN(out_code);
		break;
	}
}

slim_char *
TJSErrorObject_NameProc(TJSClass *in_class, TJSObject self)
{
	return SLIM_TKNAM_JSTOKEN_Error;
}

static TJSObject
JSNativeErrorConstructor_GetPrototype(TJSThread self, TJSObject in_context_object, slim_int in_type)
{
	slim_char *s;
	slim_int l;

	l = JSNativeErrorObject_Name(in_type, &s);
	return TJSContextObject_GetPrototype(self, in_context_object, s, l, JS_CONTEXT_NOSTORE);
}

/* Error.prototype.toString */

void
TJSErrorPrototype_toString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSString ts;

	ts = TJSErrorObject_MakeString(in_thrd, in_this);
	if (!ts)
		return;
	TJSThread_ReturnSetTS(in_thrd, ts);
}

/* prototype method table */

static TJSObject
JSNativeErrorPrototype_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state, slim_int in_type)
{
	TJSObject proto, p;
	slim_int l;
	slim_char *s;
	TJSClass *classe;
	TJSValue code;
	classe = TJSThread_JSClass(in_thrd);

	if (in_type == JS_ERR_ERROR) {
		p = TJSContextObject_ObjectPrototype(classe, in_context_object);
	} else {
		p = JSErrorConstructor_GetPrototype(in_thrd, in_context_object);
	}
	proto = JSObject_New(in_thrd, in_state);
	if (!proto)
		return proto;

	TJSObject_SetClass(classe, proto, classe->fJSErrorObjectClass);
	TJSObject_SetPrototype(classe, proto, p);
	l = JSNativeErrorObject_Name(in_type, &s);
	if (!TJSObject_PutSS_SS(in_thrd, proto, SLIM_TKNAM_JSTOKEN_name, SLIM_TKLEN_JSTOKEN_name, s, l, JS_A_DONTENUM) ||
		!TJSObject_PutSS_SS(in_thrd, proto, SLIM_TKNAM_JSTOKEN_message, SLIM_TKLEN_JSTOKEN_message, slim_nil, 0, JS_A_DONTENUM))
		goto memory_error;
	if (TJSThread_CheckSupportESMP(in_thrd)) {
		JSNativeErrorObject_Code(in_type, &code);
		if (!TJSObject_PutSS(in_thrd, proto, SLIM_T("code"), 4, &code, JS_A_NORMAL))
			goto memory_error;
	}
	if (in_type == JS_ERR_ERROR &&
		!TJSObject_PutDelayCCodeObj(in_thrd, proto, in_context_object, classe->fJSErrorPrototype_BindDelayCCodeObj,
			classe->fJSErrorPrototype_Size_BindDelayCCodeObj))
		goto memory_error;
	return proto;

memory_error:
	TJSObject_GCUnlock(classe, proto);
	return js_obj_nil;
}

/* NativeError(message) */

static void
TJSGlobalObject_NativeError(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					   TJSRegArray *in_reg, slim_int in_type)
{
	TJSString ts;
	TJSObject obj, context_object;
	TJSValue v;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	ts = TJSRegArray_ToStringUndefinedSS(in_thrd, in_reg, 0, slim_nil, 0);
	if (!ts)
		return;

	context_object = TJSCCodeObject_ContextObject(classe, in_function);
	obj = JSErrorObject_New(in_thrd, context_object, JS_OBJ_GCLOCK, in_type);
	if (!obj)
		return;

	TJSValue_SetJS(&v, ts);
	if (TJSObject_PutSS(in_thrd, obj, SLIM_TKNAM_JSTOKEN_message, SLIM_TKLEN_JSTOKEN_message, &v, JS_A_DONTDELETE)) {
		TJSThread_ReturnSetObj(in_thrd, obj);
	}
	TJSObject_GCUnlock(classe, obj);
}

/* Error(message) */

void
TJSGlobalObject_Error(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					   TJSRegArray *in_reg)
{
	TJSGlobalObject_NativeError(in_thrd, in_this, in_function, in_reg, JS_ERR_ERROR);
}

/* Error.prototype */

TJSObject
JSErrorPrototype_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state)
{
	return JSNativeErrorPrototype_New(in_thrd, in_context_object, in_state, JS_ERR_ERROR);
}

slim_bool
JSErrorConstructor_Register(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object)
{
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	return TJSObject_PutDelayCConsObj(in_thrd, in_obj, in_context_object, classe->fJSDelayCConsObject_Error);
}

/* EvalError(message) */

void
TJSGlobalObject_EvalError(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					   TJSRegArray *in_reg)
{
	TJSGlobalObject_NativeError(in_thrd, in_this, in_function, in_reg, JS_ERR_EVALERROR);
}

/* EvalError.prototype */

TJSObject
JSEvalErrorPrototype_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state)
{
	return JSNativeErrorPrototype_New(in_thrd, in_context_object, in_state, JS_ERR_EVALERROR);
}

slim_bool
JSEvalErrorConstructor_Register(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object)
{
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	return TJSObject_PutDelayCConsObj(in_thrd, in_obj, in_context_object, classe->fJSDelayCConsObject_EvalError);
}

/* RangeError(message) */

void
TJSGlobalObject_RangeError(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					   TJSRegArray *in_reg)
{
	TJSGlobalObject_NativeError(in_thrd, in_this, in_function, in_reg, JS_ERR_RANGEERROR);
}

/* RangeError.prototype */

TJSObject
JSRangeErrorPrototype_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state)
{
	return JSNativeErrorPrototype_New(in_thrd, in_context_object, in_state, JS_ERR_RANGEERROR);
}

slim_bool
JSRangeErrorConstructor_Register(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object)
{
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	return TJSObject_PutDelayCConsObj(in_thrd, in_obj, in_context_object, classe->fJSDelayCConsObject_RangeError);
}

/* ReferenceError(message) */

void
TJSGlobalObject_ReferenceError(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					   TJSRegArray *in_reg)
{
	TJSGlobalObject_NativeError(in_thrd, in_this, in_function, in_reg, JS_ERR_REFERENCEERROR);
}

/* ReferenceError.prototype */

TJSObject
JSReferenceErrorPrototype_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state)
{
	return JSNativeErrorPrototype_New(in_thrd, in_context_object, in_state, JS_ERR_REFERENCEERROR);
}

slim_bool
JSReferenceErrorConstructor_Register(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object)
{
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	return TJSObject_PutDelayCConsObj(in_thrd, in_obj, in_context_object, classe->fJSDelayCConsObject_ReferenceError);
}

/* SyntaxError(message) */

void
TJSGlobalObject_SyntaxError(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					   TJSRegArray *in_reg)
{
	TJSGlobalObject_NativeError(in_thrd, in_this, in_function, in_reg, JS_ERR_SYNTAXERROR);
}

/* SyntaxError.prototype */

TJSObject
JSSyntaxErrorPrototype_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state)
{
	return JSNativeErrorPrototype_New(in_thrd, in_context_object, in_state, JS_ERR_SYNTAXERROR);
}

slim_bool
JSSyntaxErrorConstructor_Register(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object)
{
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	return TJSObject_PutDelayCConsObj(in_thrd, in_obj, in_context_object, classe->fJSDelayCConsObject_SyntaxError);
}

/* TypeError(message) */

void
TJSGlobalObject_TypeError(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					   TJSRegArray *in_reg)
{
	TJSGlobalObject_NativeError(in_thrd, in_this, in_function, in_reg, JS_ERR_TYPEERROR);
}

/* TypeError.prototype */

TJSObject
JSTypeErrorPrototype_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state)
{
	return JSNativeErrorPrototype_New(in_thrd, in_context_object, in_state, JS_ERR_TYPEERROR);
}

slim_bool
JSTypeErrorConstructor_Register(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object)
{
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	return TJSObject_PutDelayCConsObj(in_thrd, in_obj, in_context_object, classe->fJSDelayCConsObject_TypeError);
}

/* URIError(message) */

void
TJSGlobalObject_URIError(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					   TJSRegArray *in_reg)
{
	TJSGlobalObject_NativeError(in_thrd, in_this, in_function, in_reg, JS_ERR_URIERROR);
}

/* URIError.prototype */

TJSObject
JSURIErrorPrototype_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state)
{
	return JSNativeErrorPrototype_New(in_thrd, in_context_object, in_state, JS_ERR_URIERROR);
}

slim_bool
JSURIErrorConstructor_Register(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object)
{
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	return TJSObject_PutDelayCConsObj(in_thrd, in_obj, in_context_object, classe->fJSDelayCConsObject_URIError);
}

/* API */

TJSObject
JSErrorConstructor_GetPrototype(TJSThread self, TJSObject in_context_object)
{
	return JSNativeErrorConstructor_GetPrototype(self, in_context_object, JS_ERR_ERROR);
}

slim_bool
JSErrorConstructor_Instanceof(TJSClass *in_class, TJSObject in_obj)
{
	return (TJSObject_Class(in_class, in_obj) == in_class->fJSErrorObjectClass);
}

/* instance new */

TJSObject
JSErrorObject_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state, slim_int in_type)
{
	TJSObject self, proto;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	proto = JSNativeErrorConstructor_GetPrototype(in_thrd, in_context_object, in_type);
	self = JSObject_New(in_thrd, in_state);
	if (self) {
		TJSObject_SetClass(classe, self, classe->fJSErrorObjectClass);
		TJSObject_SetPrototype(classe, self, proto);
	}
	return self;
}

TJSString
TJSErrorObject_MakeString(TJSThread in_thrd, TJSObject in_err)
{
	TJSString ts;
	TJSStringFormatCookie cookie;
	TJSValue v;

	ts = JSString_NewSS(slim_nil, 0);
	if (!ts)
		goto memory_error2;
	TJSString_StartFormat(ts, &cookie);
	TJSObject_InvokeGetSS(in_thrd, in_err, SLIM_TKNAM_JSTOKEN_name, SLIM_TKLEN_JSTOKEN_name, &v);
	if (!TJSString_FormatTJSValue(ts, &cookie, &v))
		goto memory_error;
	TJSValue_DeleteNTS(&v);

	TJSObject_InvokeGetSS(in_thrd, in_err, SLIM_TKNAM_JSTOKEN_message, SLIM_TKLEN_JSTOKEN_message, &v);
	if (!TJSString_FormatSS(ts, &cookie, SLIM_T(": "), 2) ||
		!TJSString_FormatTJSValue(ts, &cookie, &v))
		goto memory_error;
	TJSValue_DeleteNTS(&v);
	TJSString_EndFormat(ts, &cookie);
	return ts;

memory_error:
	TJSValue_DeleteNTS(&v);
	TJSString_EndFormat(ts, &cookie);
	TJSString_Delete(ts);
memory_error2:
	TJSThread_SetMemoryError(in_thrd);
	return slim_nil;
}
#endif /* end !SLIM_CONFIG_LOOM */
