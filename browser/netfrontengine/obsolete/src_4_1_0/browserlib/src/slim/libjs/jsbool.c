/*
	jsbool.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>
#ifndef SLIM_CONFIG_LOOM

/* Boolean Class */

slim_char *
TJSBooleanObject_NameProc(TJSClass *in_class, TJSObject self)
{
	return SLIM_TKNAM_JSTOKEN_Boolean;
}

/* Boolean() */

void
JSBooleanObject_Boolean(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					   TJSRegArray *in_reg)
{
	TJSValue v;
	slim_bool b;
	TJSClass *classe;
	TJSObject context_object, boolean_prototype;
	classe = TJSThread_JSClass(in_thrd);

	b = TJSRegArray_ToBoolean(in_reg, 0);
	TJSValue_SetBool(&v, b);
	if (TJSThread_IsInvokedByConstruct(in_thrd)) {
		context_object = TJSCCodeObject_ContextObject(classe, in_function);
		boolean_prototype = JSBooleanConstructor_GetPrototype(in_thrd, context_object);
		TJSObject_SetClass(classe, in_this, classe->fJSBooleanObjectClass);
		TJSObject_SetPrototype(classe, in_this, boolean_prototype);
		TJSObject_SetValue(classe, in_this, &v);
		TJSValue_SetObj(&v, classe, in_this);
	}
	TJSThread_ReturnSet(in_thrd, &v);
}

/* Boolean.prototype */

/* non generic function */

void
TJSBooleanPrototype_toString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSValue v;
	TJSString str;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	if (!JSBooleanConstructor_Instanceof(classe, in_this)) {
		TJSThread_SetTypeError_NonGenericMethod(in_thrd, in_this);
		return;
	}
	TJSObject_Value(classe, in_this, &v);
	SLIM_ASSERT(TJSValue_IsBool(&v));
	str = TJSValue_ToString(&v);
	if (str) {
		TJSThread_ReturnSetTS(in_thrd, str);
	} else {
		TJSThread_SetMemoryError(in_thrd);
	}
}

/* non generic function */

void
TJSBooleanPrototype_valueOf(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
							TJSRegArray *in_reg)
{
	TJSValue v;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	if (!JSBooleanConstructor_Instanceof(classe, in_this)) {
		TJSThread_SetTypeError_NonGenericMethod(in_thrd, in_this);
		return;
	}
	TJSObject_Value(classe, in_this, &v);
	SLIM_ASSERT(TJSValue_IsBool(&v));
	TJSThread_ReturnSet(in_thrd, &v);
}

TJSObject
JSBooleanPrototype_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state)
{
	TJSObject obj, object_prototype;
	TJSValue v;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	object_prototype = TJSContextObject_ObjectPrototype(classe, in_context_object);
	obj = JSObject_New(in_thrd, in_state);
	if (!obj)
		return obj;
	TJSObject_SetClass(classe, obj, classe->fJSBooleanObjectClass);	
	TJSObject_SetPrototype(classe, obj, object_prototype);
	TJSValue_SetFalse(&v);
	TJSObject_SetValue(classe, obj, &v);

	if (!TJSObject_PutDelayCCodeObj(in_thrd, obj, in_context_object, classe->fJSBooleanPrototype_MethodTable,
		classe->fJSBooleanPrototype_Size_MethodTable)) {
		TJSObject_GCUnlock(classe, obj);
		return js_obj_nil;
	}
	return obj;
}

/* API */

slim_bool
JSBooleanConstructor_Register(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object)
{
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	return TJSObject_PutDelayCConsObj(in_thrd, in_obj, in_context_object, classe->fJSDelayCConsObject_Boolean);
}

slim_bool
JSBooleanConstructor_Instanceof(TJSClass *in_class, TJSObject in_obj)
{
	return (TJSObject_Class(in_class, in_obj) == in_class->fJSBooleanObjectClass);
}

TJSObject
JSBooleanConstructor_GetPrototype(TJSThread self, TJSObject in_context_object)
{
	return TJSContextObject_GetPrototype(self, in_context_object, SLIM_TKNAM_JSTOKEN_Boolean, SLIM_TKLEN_JSTOKEN_Boolean,
		JS_CONTEXT_BOOLEAN_PROTOTYPE);
}

/* Boolean object */

TJSObject
JSBooleanObject_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state, slim_bool in_b)
{
	TJSObject self, boolean_prototype;
	TJSValue v;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	boolean_prototype = JSBooleanConstructor_GetPrototype(in_thrd, in_context_object);
	self = JSObject_New(in_thrd, in_state);
	if (!self)
		return js_obj_nil;
	TJSObject_SetClass(classe, self, classe->fJSBooleanObjectClass);
	TJSObject_SetPrototype(classe, self, boolean_prototype);
	TJSValue_SetBool(&v, in_b);
	TJSObject_SetValue(classe, self, &v);
	return self;
}
#endif /* end !SLIM_CONFIG_LOOM */
