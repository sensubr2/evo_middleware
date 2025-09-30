/*
	jsnum.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>
#ifndef SLIM_CONFIG_LOOM

#define JS_MAX_TOFIXED	(1e21)

/* Number Class */

slim_char *
TJSNumberObject_NameProc(TJSClass *in_class, TJSObject self)
{
	return SLIM_TKNAM_JSTOKEN_Number;
}

/* Number.prototype */

void
TJSNumberPrototype_toString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSValue v;
	TJSString str;
	slim_int r, l, i;
	slim_char buf[64];
	slim_double dbl;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	if (!JSNumberConstructor_Instanceof(classe, in_this)) {
		TJSThread_SetTypeError_NonGenericMethod(in_thrd, in_this);
		return;
	}

	TJSValue_SetInt(&v, 10);
	if (!TJSRegArray_ToNumberUndefined(in_thrd, in_reg, 0, &v))
		return;
	if (!TJSValue_ClipInt32(&v, &r))
		r = 0;

	TJSObject_Value(classe, in_this, &v);
	SLIM_ASSERT(TJSValue_IsNumber(&v));
	if (r < 2 || r > 36) {
		TJSThread_SetRangeError_Radix(in_thrd, r);
		return;
	}
	switch(TJSValue_Type(&v)) {
	case JS_PRM_INT:
	case JS_PRM_MINUSZERO:
		i = TJSValue_Int(&v);
		l = slim_format_int_radix_lower(buf, i, r);
		TJSThread_ReturnPutSS(in_thrd, buf, l);
		break;
	case JS_PRM_DOUBLE:
		dbl = TJSValue_Double(&v);
		l = js_double_tostring(dbl, r, buf);
		TJSThread_ReturnPutSS(in_thrd, buf, l);
		break;
	default:
		str = TJSValue_ToString(&v);
		if (str) {
			TJSThread_ReturnSetTS(in_thrd, str);
		} else {
			TJSThread_SetMemoryError(in_thrd);
		}
		break;
	}
}

void
TJSNumberPrototype_valueOf(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSValue v;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	if (!JSNumberConstructor_Instanceof(classe, in_this)) {
		TJSThread_SetTypeError_NonGenericMethod(in_thrd, in_this);
		return;
	}
	TJSObject_Value(classe, in_this, &v);
	SLIM_ASSERT(TJSValue_IsNumber(&v));
	TJSThread_ReturnSet(in_thrd, &v);
}

void
TJSNumberPrototype_toLocaleString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	if (TJSThread_CheckSupportESMP(in_thrd)) {
		TJSValue value;
		TJSRegArray_MakeEmpty(in_reg);
		TJSValue_SetInt(&value, 2);
		if (TJSRegArray_Append(in_reg, &value) < 0) {
			TJSThread_SetMemoryError(in_thrd);
			return;
		}
		TJSNumberPrototype_toFixed(in_thrd, in_this, in_function, in_reg);
		return;
	}
	TJSNumberPrototype_toString(in_thrd, in_this, in_function, in_reg);
}

void
TJSNumberPrototype_toFixed(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	slim_int l, f;
	slim_char buf[64];
	TJSValue v;
	TJSString str;
	slim_double dbl;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	if (!JSNumberConstructor_Instanceof(classe, in_this)) {
		TJSThread_SetTypeError_NonGenericMethod(in_thrd, in_this);
		return;
	}
	/*	When reg[0] is NaN, mozilla throw RangeError.
		But, ecma3 regards it as 0. 
	*/
	if (!TJSRegArray_ToNumber(in_thrd, in_reg, 0, &v))
		return;
	TJSValue_ClipInt32(&v, &f);
	if (f < 0 || f > 20) {
		TJSThread_SetRangeError_Precision(in_thrd, f);
		return;
	}

	TJSObject_Value(classe, in_this, &v);
	SLIM_ASSERT(TJSValue_IsNumber(&v));
	if (TJSValue_IsFinite(&v)) {
		dbl = TJSValue_ToDouble(&v);
		if (js_fabs(dbl) < JS_MAX_TOFIXED) {
			l = js_double_tofixed(dbl, f, buf);
		} else {
			l = js_double_tostring(dbl, 10, buf);
		}
		SLIM_ASSERT(l <= 63);
		TJSThread_ReturnPutSS(in_thrd, buf, l);
	} else {
		str = TJSValue_ToString(&v);
		if (str) {
			TJSThread_ReturnSetTS(in_thrd, str);
		} else {
			TJSThread_SetMemoryError(in_thrd);
		}
	}
}

void
TJSNumberPrototype_toExponential(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSValue v, *vp;
	TJSString str;
	slim_int l, f;
	slim_char buf[29];
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	if (!JSNumberConstructor_Instanceof(classe, in_this)) {
		TJSThread_SetTypeError_NonGenericMethod(in_thrd, in_this);
		return;
	}
	if (TJSRegArray_Length(in_reg) == 0) {
		f = -1;
	} else {
		vp = TJSRegArray_LocateItemX(in_reg, 0);
		f = 0;
		if (TJSValue_IsUndefined(vp))
			f = -1;
		TJSRegArray_UnlocateItemX(in_reg, 0);
		if (f != -1) {
			if (!TJSRegArray_ToNumber(in_thrd, in_reg, 0, &v))
				return;
			TJSValue_ClipInt32(&v, &f);
			if (f < 0 || f > 20) {
				TJSThread_SetRangeError_Precision(in_thrd, f);
				return;
			}
		}
	}
	TJSObject_Value(classe, in_this, &v);
	SLIM_ASSERT(TJSValue_IsNumber(&v));
	if (!TJSValue_IsFinite(&v)) {
		str = TJSValue_ToString(&v);
		if (str) {
			TJSThread_ReturnSetTS(in_thrd, str);
		} else {
			TJSThread_SetMemoryError(in_thrd);
		}
		return;
	}
	l = js_double_toexponential(TJSValue_ToDouble(&v), f, buf);
	SLIM_ASSERT(l <= 28);
	TJSThread_ReturnPutSS(in_thrd, buf, l);
}

void
TJSNumberPrototype_toPrecision(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	slim_char buf[30];
	TJSValue v;
	TJSString str;
	slim_int l, p;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	if (!JSNumberConstructor_Instanceof(classe, in_this)) {
		TJSThread_SetTypeError_NonGenericMethod(in_thrd, in_this);
		return;
	}
	TJSRegArray_GetItem(in_reg, 0, &v);
	if (TJSValue_IsUndefined(&v)) {
		TJSObject_Value(classe, in_this, &v);
		SLIM_ASSERT(TJSValue_IsNumber(&v));
		str = TJSValue_ToString(&v);
		if (str) {
			TJSThread_ReturnSetTS(in_thrd, str);
		} else {
			TJSThread_SetMemoryError(in_thrd);
		}
		return;
	}

	if (!TJSRegArray_ToNumber(in_thrd, in_reg, 0, &v))
		return;
	TJSValue_ClipInt32(&v, &p);
	if (p < 1 || p > 21) {
		TJSThread_SetRangeError_Precision(in_thrd, p);
		return;
	}
	TJSObject_Value(classe, in_this, &v);
	SLIM_ASSERT(TJSValue_IsNumber(&v));
	if (!TJSValue_IsFinite(&v)) {
		str = TJSValue_ToString(&v);
		if (str) {
			TJSThread_ReturnSetTS(in_thrd, str);
		} else {
			TJSThread_SetMemoryError(in_thrd);
		}
		return;
	}
	l = js_double_toprecision(TJSValue_ToDouble(&v), p, buf);
	SLIM_ASSERT(l <= 29);
	TJSThread_ReturnPutSS(in_thrd, buf, l);
}

/*
	Because prototype.constructor is defined in JSCCodeObject_New(),
	you haven't to define the constructor property. 
 */

TJSObject
JSNumberPrototype_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state)
{
	TJSValue v;
	TJSObject proto, object_prototype;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	object_prototype = TJSContextObject_ObjectPrototype(classe, in_context_object);
	proto = JSObject_New(in_thrd, in_state);
	if (!proto)
		return proto;
	TJSObject_SetClass(classe, proto, classe->fJSNumberObjectClass);
	TJSValue_SetInt(&v, 0);
	TJSObject_SetValue(classe, proto, &v);
	TJSObject_SetPrototype(classe, proto, object_prototype);

	if (!TJSObject_PutDelayCCodeObj(in_thrd, proto, in_context_object, classe->fJSNumberPrototype_BindMethod,
		classe->fJSNumberPrototype_Size_BindMethod)) {
		TJSObject_GCUnlock(classe, proto);
		return js_obj_nil;
	}
	return proto;
}

/* Number() */

/* call or new Number() */

void
TJSGlobalObject_Number(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					   TJSRegArray *in_reg)
{
	TJSValue v, v2;
	TJSObject context_object, number_prototype;
	TJSClass *classe;

	TJSValue_SetInt(&v, 0);
	if (!TJSRegArray_ToNumberDefault(in_thrd, in_reg, 0, &v))
		return;

	if (TJSThread_IsInvokedByCall(in_thrd)) {
		TJSThread_ReturnSet(in_thrd, &v);
	} else {
		/* invoked by construct */
		classe = TJSThread_JSClass(in_thrd);
		context_object = TJSCCodeObject_ContextObject(classe, in_function);
		number_prototype = JSNumberConstructor_GetPrototype(in_thrd, context_object);
		SLIM_ASSERT(!TJSValue_IsObj(&v));
		TJSObject_SetClass(classe, in_this, classe->fJSNumberObjectClass);
		TJSObject_SetPrototype(classe, in_this, number_prototype);
		TJSValue_ToNumber(&v, TJSThread_Context(in_thrd), &v2);
		TJSObject_SetValue(classe, in_this, &v2);
		TJSThread_ReturnSetObj(in_thrd, in_this);
	}
}

/* Number()'s properties  */

slim_bool
TJSNumberConstructor_Initialize(TJSThread in_thrd, TJSObject self, TJSObject in_context_object)
{
	TJSValue v;
	TJSContext cnt;
	cnt = TJSThread_Context(in_thrd);

	if (TJSContext_CheckUseDouble(cnt)) {
		TJSValue_SetDouble(&v, JS_DBL_MAX);
	} else {
		TJSValue_SetInt(&v, JS_INT_MAX);
	}
	if (!TJSObject_PutSS(in_thrd, self, SLIM_TKNAM_JSTOKEN_MAX_VALUE, SLIM_TKLEN_JSTOKEN_MAX_VALUE, &v,
		JS_A_DONTENUM | JS_A_DONTDELETE | JS_A_READONLY))
		return slim_false;

	if (TJSContext_CheckUseDouble(cnt)) {
		TJSValue_SetDouble(&v, JS_DBL_MIN_VALUE);
	} else {
		TJSValue_SetInt(&v, JS_INT_MIN_VALUE);
	}
	if (!TJSObject_PutSS(in_thrd, self, SLIM_TKNAM_JSTOKEN_MIN_VALUE, SLIM_TKLEN_JSTOKEN_MIN_VALUE, &v,
		JS_A_DONTENUM | JS_A_DONTDELETE | JS_A_READONLY))
		return slim_false;

	TJSValue_SetNaN(&v);
	if (!TJSObject_PutSS(in_thrd, self, SLIM_TKNAM_JSTOKEN_NaN, SLIM_TKLEN_JSTOKEN_NaN, &v,
		JS_A_DONTENUM | JS_A_DONTDELETE | JS_A_READONLY))
		return slim_false;

	if (TJSContext_CheckUseDouble(cnt)) {
		TJSValue_SetNegativeInfinity(&v);
		if (!TJSObject_PutSS(in_thrd, self, SLIM_TKNAM_JSTOKEN_NEGATIVE_INFINITY, SLIM_TKLEN_JSTOKEN_NEGATIVE_INFINITY, &v,
			JS_A_DONTENUM | JS_A_DONTDELETE | JS_A_READONLY))
			return slim_false;

		TJSValue_SetPositiveInfinity(&v);
		if (!TJSObject_PutSS(in_thrd, self, SLIM_TKNAM_JSTOKEN_POSITIVE_INFINITY, SLIM_TKLEN_JSTOKEN_POSITIVE_INFINITY, &v,
			JS_A_DONTENUM | JS_A_DONTDELETE | JS_A_READONLY))
			return slim_false;
	}

	return slim_true;
}

/* API */

slim_bool
JSNumberConstructor_Register(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object)
{
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	return TJSObject_PutDelayCConsObj(in_thrd, in_obj, in_context_object, classe->fJSDelayCConsObject_Number);
}

slim_bool
JSNumberConstructor_Instanceof(TJSClass *in_class, TJSObject in_obj)
{
	return (TJSObject_Class(in_class, in_obj) == in_class->fJSNumberObjectClass);
}

TJSObject
JSNumberConstructor_GetPrototype(TJSThread in_thrd, TJSObject in_context_object)
{
	return TJSContextObject_GetPrototype(in_thrd, in_context_object, SLIM_TKNAM_JSTOKEN_Number, SLIM_TKLEN_JSTOKEN_Number,
		JS_CONTEXT_NUMBER_PROTOTYPE);
}

TJSObject
JSNumberObject_NewVal(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state, TJSValue *in_v)
{
	TJSObject self, number_prototype;
	TJSValue value;
	TJSClass *classe;

	number_prototype = JSNumberConstructor_GetPrototype(in_thrd, in_context_object);

	self = JSObject_New(in_thrd, in_state);
	if (self == js_obj_nil)
		return js_obj_nil;
	SLIM_ASSERT(!TJSValue_IsObj(in_v));
	classe = TJSThread_JSClass(in_thrd);
	TJSObject_SetClass(classe, self, classe->fJSNumberObjectClass);
	TJSObject_SetPrototype(classe, self, number_prototype);
	TJSValue_ToNumber(in_v, TJSThread_Context(in_thrd), &value);
	TJSObject_SetValue(classe, self, &value);
	return self;
}
#endif /* end !SLIM_CONFIG_LOOM */
