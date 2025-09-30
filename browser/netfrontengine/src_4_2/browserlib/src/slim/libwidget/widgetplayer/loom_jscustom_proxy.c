/*
	loom_jscustom_proxy.c
	Copyright(c) 2010-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file  loom_jscustom_proxy.c
 */

#include <slim/slim.h>

#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_USE_JS_CUSTOM
#include <slim/widget/widgetplayer/widget/widget.h>
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/widget.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>

#include <jsb/jsbinding.h>
#include <slim/private/widget/widgetplayer/widget/loom_jscustom.h>

#ifdef SLIM_CONFIG_DEBUG
TJSProxyObjectClass *
TJSProxyObject_Class(TJSClass *in_class, TJSObject in_object)
{
	TJSProxyObjectClass *object_class;

	object_class = (TJSProxyObjectClass *)TJSObject_Class(in_class, in_object);
	SLIM_ASSERT(object_class->fBase.fID == SLIM_JSCUSTOM_OBJCLASS_JS_PROXY);

	return object_class;
}
#else
#define TJSProxyObject_Class(in_class, in_object)	((TJSProxyObjectClass *)TJSObject_Class((in_class), (in_object)))
#endif

slim_bool
TJSProxyObject_UserData(TJSClass *in_class, TJSObject in_object, slim_opaque *out_custom_object,
						slim_pix *out_object_pix)
{
	TJSValue value;

	TJSObject_Value(in_class, in_object, &value);

	if (value.uUserData.fType != SLIM_JSPROXYOBJECT_TYPE_PROPERTY) {
		return slim_false;
	}

	if (out_custom_object != slim_nil) {
		*out_custom_object = value.uUserData.fUserData;
	}

	if (out_object_pix != slim_nil) {
		*out_object_pix = (slim_pix)value.uUserData.fUserData2;
	}

	return slim_true;
}

static sii_bool
TJSProxyObject_GetJSCustomPropertyX(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, TJSThread *out_thread,
									TJSCustomManager **out_manager, TJSCustomProperty *out_property, slim_pix *out_this_pix,
									slim_opaque *out_user_data, slim_opaque *out_custom_object, slim_pix *out_property_pix)
{
	TJSObject jsobject;
	TJSClass *js_class;
	TJSProxyObjectClass *object_class;
	slim_pix object_pix;
	jsFExecContext *ctx;
	slim_pix property_pix;
	TJSCustomProperty property;
	slim_opaque user_data, custom_object;
	TJSThread thread;

	ctx = jsFState_CurrentContext(in_js);
	property_pix = (slim_pix)jsFCellFunctionProgressiveFX_UserData(ctx->fFunction);
	SLIM_ASSERT(property_pix != slim_pix_nil);

	thread = (TJSThread)jsbFThread_PeekUserData(in_js);
	SII_ASSERT(jsFValue_IsObject(*in_this));
	jsobject = (TJSObject)jsFValue_GetObject(*in_this);

	js_class = TJSThread_JSClass(thread);
	object_class = TJSProxyObject_Class(js_class, jsobject);

	if (!TJSProxyObject_UserData(js_class, jsobject, &custom_object, &object_pix)) {
		return slim_false;
	}
	user_data = TJSCustomManager_ObjectUserData(object_class->fCustomManager, object_pix);
	TJSCustomManager_GetProperty(object_class->fCustomManager, property_pix, &property);

	if (out_thread != slim_nil) {
		*out_thread = thread;
	}
	if (out_manager != slim_nil) {
		*out_manager = object_class->fCustomManager;
	}
	if (out_property != slim_nil) {
		slim_memcpy(out_property, &property, sizeof(TJSCustomProperty));
	}
	if (out_this_pix != slim_nil) {
		*out_this_pix = object_pix;
	}
	if (out_user_data != slim_nil) {
		*out_user_data = user_data;
	}
	if (out_custom_object != slim_nil) {
		*out_custom_object = custom_object;
	}
	if (out_property_pix != slim_nil) {
		*out_property_pix = property_pix;
	}
	return slim_true;
}

static sii_bool
TJSProxyObject_GetJSCustomProperty(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, TJSCustomProperty *out_property)
{
	return TJSProxyObject_GetJSCustomPropertyX(in_js, in_this, in_nargs, slim_nil, slim_nil, out_property,
		slim_nil, slim_nil, slim_nil, slim_nil);
}

/* Proxy Object Prototype */

struct jsFCellProxyObjectProto_ {
	jsFCellObject b;
};
typedef struct jsFCellProxyObjectProto_ jsFCellProxyObjectProto;

#define jsFCellProxyObjectProto__ValueVTable jsFCellObject__ValueVTable
#define jsFCellProxyObjectProto__Tidy jsFCellObject__Tidy
#define jsFCellProxyObjectProto__CountChildCells jsFCellObject__CountChildCells
#define jsFCellProxyObjectProto__GetNthField jsFCellObject__GetNthField
#define jsFCellProxyObjectProto__GetOwnRef jsFCellObject__GetOwnRef
#define jsFCellProxyObjectProto__GetOwnRefK jsFCellObject__GetOwnRefK
#define jsFCellProxyObjectProto__DefaultValue jsFCellObject__DefaultValue
#define jsFCellProxyObjectProto__Construct jsFCellObject__Construct
#define jsFCellProxyObjectProto__Call jsFCellObject__Call
#define jsFCellProxyObjectProto__ExecProgress jsFCellObject__ExecProgress
#define jsFCellProxyObjectProto__InitialPrototype jsFCellObject__InitialPrototype
#define jsFCellProxyObjectProto__EnumeratePropertyName jsFCellObject__EnumeratePropertyName
#define jsFCellProxyObjectProto__HasInstance jsFCellObject__HasInstance
#define jsFCellProxyObjectProto__GetEqValue jsFCellObject__GetEqValue
#define jsFCellProxyObjectProto__InitialPrototypeProperty jsFCellObject__InitialPrototype

SII_ROM jsFObjectClass jsFCellProxyObjectProto_gClass = {
	&jsFCellObject_gClass,
	SII_VCNAM_JSID_Object,
};

SII_PRIVATE SII_ROM jsFCellObject_vtbl jsFCellProxyObjectProto_gVTable = {
	{ jsFCellProxyObjectProto__ValueVTable, jsFCellProxyObjectProto__Tidy, jsFCellProxyObjectProto__CountChildCells, jsFCellProxyObjectProto__GetNthField, sii_nil, },
	jsFCellProxyObjectProto__GetOwnRef,
	jsFCellProxyObjectProto__GetOwnRefK,
	jsFCellProxyObjectProto__DefaultValue,
	jsFCellProxyObjectProto__Construct,
	jsFCellProxyObjectProto__Call,
	jsFCellProxyObjectProto__ExecProgress,
	jsFCellProxyObjectProto__InitialPrototype,
	jsFCellProxyObjectProto__EnumeratePropertyName,
	jsFCellProxyObjectProto__HasInstance,
	jsFCellProxyObjectProto__GetEqValue,
	&jsFCellProxyObjectProto_gClass,
};

#define jsFCellProxyObjectProto_Initialize(self, in_js) jsFCellObject_Initialize(&self->b, in_js)

static jsFCellObject *
jsFState_NewCellProxyObjectProto(jsFState *self)
{
	jsFCellProxyObjectProto *o;

	SLIM_FROM_PUSH(SLIM_LOOM_FROM_CELLFUNCTION);
	o = jsFState_NewCell(self, sii_sizeof(*o));
	if (!o) {
		SLIM_FROM_POP();
		return sii_nil;
	}
	jsFCell_SetVTable(&o->b.b, &jsFCellProxyObjectProto_gVTable.b); /* Ugh!: [loom] */
	if (!jsFCellProxyObjectProto_Initialize(o, self)) {
		SLIM_FROM_POP();
		return sii_nil;
	}
	SLIM_FROM_POP();
	return &o->b;
}

static sii_bool
jsFCellProxyObjectProto_Method_toString(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TJSCustomProperty property;
	slim_char *objname;
	jsFCellString *str;
	sii_int str_len;
	TJSClass *js_class;
	TJSObject jsobject;
	slim_pix object_pix;
	TJSThread thread;
	TJSProxyObjectClass *object_class;

	thread = (TJSThread)jsbFThread_PeekUserData(in_js);
	jsobject = (TJSObject)jsFValue_GetObject(*in_this);

	js_class = TJSThread_JSClass(thread);
	object_class = TJSProxyObject_Class(js_class, jsobject);
	object_pix = (slim_pix)jsobject->fValue.uUserData.fUserData2;

	TJSCustomManager_GetProperty(object_class->fCustomManager, object_pix, &property);

	if (property.uCommon.fType != SLIM_JSCUSTOMPROPERTY_TYPE_OBJECT) {
		/* Methods and properties can return theirs name by themselves */
		/* for safety */
		SII_ASSERT(sii_false);
		return sii_false;
	}
	str_len = (sii_int)TFixedString_Length(property.uObject.fObjectName);
	/* "[object " + "]" : 9 characters. See sii_js_object_object.c:jsFCellObjectProto_Method_toString() */
	str_len += SII_VCLEN_JSID_Object_toString_MsgPrefix + SII_VCLEN_JSID_Object_toString_MsgSuffix;
	str = jsFState_NewCellString(in_js, str_len); /* just size, so not need TrimToLength */
	if (str == sii_nil) {
		return sii_false;
	}

	/* "[object " */
	SII_VERIFY(jsFCellString_AppendFCS(str, in_js, jsFState_StockIdent(in_js, SII_VCID_JSID_Object_toString_MsgPrefix)));

	objname = TFixedString_Lock(property.uObject.fObjectName);
	SII_VERIFY(jsFCellString_AppendCSA(str, in_js, objname));
	TFixedString_Unlock(property.uObject.fObjectName);

	/* "]" */
	SII_VERIFY(jsFCellString_AppendFCS(str, in_js, jsFState_StockIdent(in_js, SII_VCID_JSID_Object_toString_MsgSuffix)));

	return jsFState_DoReturn(in_js, jsFValue_ValueOfString(str));
}

static sii_bool
jsFCellProxyObjectProto_PrepareStdProps(jsFCellObject *self, jsFState *in_js)
{
	SII_JS_TRY_ADD_METHOD_NATIVE(self, in_js, toString, jsFCellProxyObjectProto_Method_toString, 0);
	return sii_true;
}

/* Proxy Object */

static slim_bool
TJSProxyObjectClass_NewObject(TJSProxyObjectClass *in_proxy_class, TJSThread in_thread, slim_opaque in_custom_object, slim_pix in_object_pix, TJSObject *out_object, jsbFValue *out_jsb_value)
{
	TJSValue jsvalue;
	jsFCellObject_vtbl *vtbl;
	TJSContext context;
	TJSObject context_object;

	context_object = TJSThread_ContextObject(in_thread);
	context = TJSContextObject_Context(TJSThread_JSClass(in_thread), context_object);

	if (context->fJSPrototype[JS_CONTEXT_PROTO_JSCUSTOM] == slim_nil) {
		context->fJSPrototype[JS_CONTEXT_PROTO_JSCUSTOM] = (slim_opaque)jsFState_NewCellProxyObjectProto(sii_reint_cast(jsFState *, in_thread->fThread));
		if (context->fJSPrototype[JS_CONTEXT_PROTO_JSCUSTOM] == slim_nil) {
			return slim_false;
		}
		jsFCellProxyObjectProto_PrepareStdProps(sii_reint_cast(jsFCellObject *, context->fJSPrototype[JS_CONTEXT_PROTO_JSCUSTOM]), sii_reint_cast(jsFState *, in_thread->fThread));
	}

	*out_object = JSObjectObject_New(in_thread, context_object, SLIM_JSGC_GEN_TEMPORARY);
	if (*out_object == slim_nil) {
		return slim_false;
	}

	TJSObject_SetClass(TJSThread_JSClass(in_thread), *out_object, (TJSObjectClass *)in_proxy_class);
	TJSObject_SetPrototype(TJSThread_JSClass(in_thread), *out_object, (TJSObject)context->fJSPrototype[JS_CONTEXT_PROTO_JSCUSTOM]);
	vtbl = in_proxy_class->fVTable;
	SLIM_ASSERT(vtbl != slim_nil);

	jsFCell_SetVTable(&iTJSObject_CellObject(*out_object)->b, &vtbl->b);

	slim_memset(&jsvalue, 0, sizeof(TJSValue));
	jsvalue.uUserData.fType = SLIM_JSPROXYOBJECT_TYPE_PROPERTY;
	jsvalue.uUserData.fUserData = in_custom_object;
	jsvalue.uUserData.fUserData2 = (slim_opaque)in_object_pix;

	TJSObject_SetValue(TJSThread_JSClass(in_thread), *out_object, &jsvalue);
	*out_jsb_value = jsFValue_ValueOfCell(*out_object);

	return slim_true;
}

TJSObject
TJSProxyObjectClass_PutBaseObject(TJSProxyObjectClass *in_proxy_class, TJSThread in_thread, TJSObject in_global_object, slim_char *in_name, slim_pix in_object_pix)
{
	TJSObject object;
	jsbFValue jsb_value;
	slim_bool ok;

	ok = TJSProxyObjectClass_NewObject(in_proxy_class, in_thread, slim_nil, in_object_pix, &object, &jsb_value);
	ok = ok && JSCustom_JSObject_PutSS(in_thread, in_global_object, in_name, slim_strlen(in_name), &jsb_value, JS_A_READONLY);
	TJSObject_GCUnlock(in_proxy_class->fBase.fJSClass, object);
	if (!ok) {
		return slim_nil;
	}

	return object;
}

static slim_bool
TJSProxyObject_ReturnSet(TJSThread in_thread, slim_int in_return_type, slim_bool in_getter, TJSCustomValue *in_return_value)
{
	jsFState *js_state;
	slim_char *str;
	slim_int len, result;
	jsFCellString *js_string;
	jsFValue js_val;
	TJSObject err_obj;

	js_state = sii_reint_cast(jsFState *, in_thread->fThread);

	if (in_return_type == SLIM_JSCUSTOMVALUE_TYPE_EVAL) {
		if (TJSCustomValue_Type(in_return_value) != SLIM_JSCUSTOMVALUE_TYPE_EVAL) {
			return jsFState_DoReturn(js_state, jsFValue_ValueOfUndefined());
		}

		str = TJSCustomValue_String(in_return_value);
		len = slim_strlen(str);
		js_string = JSUtil_NewStringFromArchCharSetSS(in_thread, str, len);
		if (!js_string) {
			jsFState_SetLastError(js_state, jsFState_E_FATAL);
			return slim_false;
		}
		js_val = jsFValue_ValueOfString(js_string);
		jsFState_PushObject(js_state, jsFState_HostStock(js_state)->fEvalFunc);
		jsFState_PushNull(js_state); /* this */
		jsFState_PushValue(js_state, js_val);
		if (!jsFState_DoCall(js_state, 1)) {
			jsFState_SetLastError(js_state, jsFState_E_FATAL);
			return slim_false;
		}
		return slim_true;
	}

	if (TJSCustomValue_Type(in_return_value) == SLIM_JSCUSTOMVALUE_TYPE_EXCEPTION) {
		SLIM_ASSERT(in_return_value->u.Object != slim_nil);
		err_obj = (TJSObject)in_return_value->u.Object;
		jsFState_PushObject(js_state, &err_obj->u.CellObject);
		jsFState_SetLastError(js_state, jsFState_E_EXCEPTION);
		return slim_false;
	}

	result = JSCustom_CustomValueToJSGlueValue(in_return_type, in_return_value, in_thread, in_getter, &js_val);
	if (result == SLIM_E_INVAL || result == SLIM_E_NOMEM) {
		jsFState_SetLastError(js_state, jsFState_E_FATAL);
		return slim_false;
	}

	SLIM_ASSERT(result == SLIM_E_OK);

	jsFState_DoReturn(js_state, js_val);

	return slim_true;
}

static sii_bool
JSProxyObject_InvokeConstructorProc_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TJSThread thread;
	TJSClass *js_class;
	jsFExecContext *ctx;
	slim_pix obj_pix;
	TWidgetClass *widget_class;
	TJSCustomManager *manager;
	TJSProxyObjectClass *object_class;
	TJSCustomProperty property;
	TJSObject object;
	slim_opaque user_data, custom_object, instance_id;
	jsFValue v;
	TJSValue value;
	sii_bool ok;
	slim_int result;

	thread = (TJSThread)jsbFThread_PeekUserData(in_js);
	js_class = TJSThread_JSClass(thread);

	ctx = jsFState_CurrentContext(in_js);
	obj_pix = (slim_pix)jsFCellFunctionProgressiveFX_UserData(ctx->fFunction);
	SLIM_ASSERT(obj_pix != slim_pix_nil);

	widget_class = WidgetJS_WidgetClass(thread);
	SLIM_ASSERT(widget_class != slim_nil);

	manager = &widget_class->fJSCustomClass.fJSCustomManager;
	object_class = &widget_class->fJSCustomClass.fJSProxyObjectClass;

	TJSCustomManager_GetProperty(manager, obj_pix, &property);

	user_data = property.uObject.fUserData;

	ok = TJSProxyObjectClass_NewObject(object_class, thread, slim_nil, obj_pix, &object, &v);
	if (!ok) {
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		return slim_false;
	}

	/* TODO instance_id */
	instance_id = TWidget_InstanceID(WidgetJS_Widget(thread));

	custom_object = slim_nil;
	if (property.uObject.fNewProc != slim_nil) {
		result = (*property.uObject.fNewProc)(user_data, instance_id, (slim_opaque)object,
										  slim_nil, (slim_opaque)thread, &custom_object);
		if (result != SLIM_E_OK) {
			value.uUserData.fType = SLIM_JSPROXYOBJECT_TYPE_NONE;
			TJSObject_SetValue(js_class, object, &value);
			TJSObject_GCUnlock(js_class, object);
			jsFState_SetLastError(in_js, jsFState_E_FATAL);
			return slim_false;
		}
	}

	value.uUserData.fType = SLIM_JSPROXYOBJECT_TYPE_PROPERTY;
	value.uUserData.fUserData = custom_object;
	value.uUserData.fUserData2 = (slim_opaque)obj_pix;
	TJSObject_SetValue(js_class, object, &value);
	TJSObject_GCUnlock(js_class, object);

	jsFState_DoReturn(in_js, v);

	return slim_true;
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc JSProxyObject_InvokeConstructorProc[] = {
	JSProxyObject_InvokeConstructorProc_00
};

static jsFPropertyRef_EError
TJSProxyObject_InvokeNewProxyObjectX(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, TJSProxyObjectClass *in_object_class,
							 slim_pix in_object_pix, TJSCustomProperty_Object *in_property, jsFOwnPropertyRef *out_ownpropref)
{
	TJSThread thread;
	TJSClass *js_class;
	TJSContext context;
	jsFCellObject *func;
	sii_bool ok;
	slim_int result;
	slim_opaque custom_object, instance_id;
	TJSObject object;
	TJSValue value;
	jsbFValue jsb_value;
	jsFCellString *propname;

	thread = (TJSThread)jsbFThread_PeekUserData(in_js);
	js_class = TJSThread_JSClass(thread);
	context = TJSThread_Context(thread);

	propname = jsFValue_GetString(in_propname);
	if (!jsFCellString_IsFixedString(propname)) {
		propname = jsFState_NewCellFixedStringFCS(in_js, propname);
		if (!propname) {
			return jsFPropertyRef_E_FATAL;
		}
	}

	if (in_property->fFlag & SLIM_JSCUTOMPROPERTY_FLAG_CONSTRUCTOR) {
		/* for constructor */
		SII_ASSERT(!in_property->fReferableFromGlobal);
		func = jsFState_NewCellFunctionProgressiveFX(in_js, jsFCellString_GetBuffer(propname), jsFCellString_Length(propname), JSProxyObject_InvokeConstructorProc, sii_nil, 0, (sii_opaque)in_object_pix);
		if (!func) {
			return jsFPropertyRef_E_FATAL;
		}
		func->fPrototype = sii_reint_cast(jsFCellObject *, context->fJSPrototype[JS_CONTEXT_PROTO_PROGRESSIVE_FX]);
		ok = jsFCellObject_AddProperty(self, in_js, propname, JS_A_READONLY | JS_A_DONTDELETE, jsFValue_ValueOfCell(func));
		if (!ok) {
			return jsFPropertyRef_E_FATAL;
		}
		return jsFCellObject_GetOwnRef(self, in_js, in_propname, out_ownpropref);
	}

	if (!in_property->fReferableFromGlobal) {
		out_ownpropref->fPropertyFlag = SII_FLAG_NONE;
		out_ownpropref->v = in_object_class->fPropRefVTableNotFound;
		return jsFPropertyRef_E_NOTFOUND;
	}

	ok = TJSProxyObjectClass_NewObject(in_object_class, thread, slim_nil, in_object_pix, &object, &jsb_value);
	if (!ok) {
		return jsFPropertyRef_E_FATAL;
	}

	/* TODO instance_id */
	instance_id = TWidget_InstanceID(WidgetJS_Widget(thread));

	custom_object = slim_nil;
	if (in_property->fNewProc != slim_nil) {
		result = (*in_property->fNewProc)(in_property->fUserData, instance_id, (slim_opaque)object,
										  slim_nil, (slim_opaque)thread, &custom_object);
		if (result != SLIM_E_OK) {
			value.uUserData.fType = SLIM_JSPROXYOBJECT_TYPE_NONE;
			TJSObject_SetValue(js_class, object, &value);
			TJSObject_GCUnlock(js_class, object);
			return jsFPropertyRef_E_FATAL;
		}
	}

	value.uUserData.fType = SLIM_JSPROXYOBJECT_TYPE_PROPERTY;
	value.uUserData.fUserData = custom_object;
	value.uUserData.fUserData2 = (slim_opaque)in_object_pix;
	TJSObject_SetValue(js_class, object, &value);

	ok = jsFCellObject_AddProperty(self, in_js, propname, JS_A_READONLY | JS_A_DONTDELETE, jsb_value);
	TJSObject_GCUnlock(js_class, object);

	if (!ok) {
		return jsFPropertyRef_E_FATAL;
	}

	return jsFCellObject_GetOwnRef(self, in_js, in_propname, out_ownpropref);
}

static sii_bool
JSProxyObject_InvokeGetProc_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	slim_opaque user_data, custom_object, instance_id;
	TJSThread thread;
	slim_int result;
	TJSCustomProperty property;
	TJSObject err_obj;
	TJSCustomValue value;
	sii_bool ok;

	ok = TJSProxyObject_GetJSCustomPropertyX(in_js, in_this, in_nargs, &thread, slim_nil, &property,
											 slim_nil, &user_data, &custom_object, slim_nil);
	if (!ok) {
		return slim_false;
	}

	/* TODO instance_id */
	instance_id = TWidget_InstanceID(WidgetJS_Widget(thread));

	TJSCustomValue_Initialize(&value);

	result = (*property.uAttribute.fGetterProc)(user_data, instance_id, custom_object,
										 (slim_opaque)thread, &value);

	switch (result) {
	case SLIM_E_OK:
		if (TJSCustomValue_Type(&value) == SLIM_JSCUSTOMVALUE_TYPE_EXCEPTION) {
			err_obj = (TJSObject)value.u.Object;
			jsFState_PushObject(in_js, &err_obj->u.CellObject);
			jsFState_SetLastError(in_js, jsFState_E_EXCEPTION);
			ok = slim_false;
			break;
		}
		ok = TJSProxyObject_ReturnSet(thread, property.uAttribute.fValueType, slim_true, &value);
		break;
	case SLIM_E_WOULDBLOCK:
		/* WOULDBLOCK */
		jsFState_DoJumpRel(in_js, 0);
		ok = sii_true;
		break;
	case SLIM_E_NOMEM:
	default:
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		ok = sii_false;
		break;
	}

	TJSCustomValue_Finalize(&value);
	return ok;
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc TJSProxyObject_InvokeGetProc[] = {
	JSProxyObject_InvokeGetProc_00
};

static sii_bool
TJSProxyObject_InvokeSetProc_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TJSCustomProperty property;
	sii_bool ok;
	jsFValue v;

	ok = TJSProxyObject_GetJSCustomPropertyX(in_js, in_this, in_nargs, slim_nil, slim_nil, &property,
											 slim_nil, slim_nil, slim_nil, slim_nil);
	if (!ok) {
		return slim_false;
	}

	if (property.uAttribute.fSetterProc == slim_nil) {
		return slim_false; /* exception ? */
	}

	v = jsFState_GetArgument(in_js, 0);

	switch (property.uAttribute.fValueType) {
	case SLIM_JSCUSTOMVALUE_TYPE_INTEGER:
	case SLIM_JSCUSTOMVALUE_TYPE_DOUBLE:
		jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToNumber);
		jsFState_PushValue(in_js, v);
		return jsFState_DoCall(in_js, 0);
	case SLIM_JSCUSTOMVALUE_TYPE_STRING:
		jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
		jsFState_PushValue(in_js, v);
		return jsFState_DoCall(in_js, 0);
	default:
		/* Just Push */
		jsFState_PushValue(in_js, jsFState_GetArgument(in_js, 0));
		return slim_true;
	}

}

static sii_bool
TJSProxyObject_InvokeSetProc_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	slim_opaque user_data, custom_object, instance_id;
	TJSThread thread;
	TJSCustomProperty property;
	TJSCustomValue value;
	TJSObject err_obj;
	sii_bool ok;
	slim_int setter_result;
	jsFValue v;

	ok = TJSProxyObject_GetJSCustomPropertyX(in_js, in_this, in_nargs, &thread, slim_nil, &property,
											 slim_nil, &user_data, &custom_object, slim_nil);
	if (!ok) {
		return slim_false;
	}

	v = jsFState_StackPop(in_js);

	TJSCustomValue_Initialize(&value);
	if (!JSCustom_JSGlueValueToCustomValue(thread, property.uAttribute.fValueType, &v, &value)) {
		TJSCustomValue_Finalize(&value);
		return slim_false;
	}

	/* TODO instance_id */
	instance_id = TWidget_InstanceID(WidgetJS_Widget(thread));

	setter_result = (*property.uAttribute.fSetterProc)(user_data, instance_id, custom_object,
		(slim_opaque)thread, &value);

	TJSCustomValue_Finalize(&value);

	switch (setter_result) {
	case SLIM_E_OK:
		if (TJSCustomValue_Type(&value) == SLIM_JSCUSTOMVALUE_TYPE_EXCEPTION) {
			err_obj = (TJSObject)value.u.Object;
			jsFState_PushObject(in_js, &err_obj->u.CellObject);
			jsFState_SetLastError(in_js, jsFState_E_EXCEPTION);
			ok = slim_false;
			break;
		}
		ok = jsFState_DoReturn(in_js, jsFValue_ValueOfVoid());
		break;
	case SLIM_E_WOULDBLOCK:
		/* WOULDBLOCK */
		jsFState_DoJumpRel(in_js, 0);
		ok = sii_true;
		break;
	case SLIM_E_NOMEM:
	default:
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		ok = sii_false;
		break;
	}

	return ok;
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc TJSProxyObject_InvokeSetProc[] = {
	TJSProxyObject_InvokeSetProc_00,
	TJSProxyObject_InvokeSetProc_01
};

static jsFPropertyRef_EError
TJSProxyObject_InvokeGetterX(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, TJSProxyObjectClass *in_object_class,
			slim_pix in_property_pix, TJSCustomProperty_Attribute *in_property, jsFOwnPropertyRef *out_ownpropref)
{
	slim_int flag;

	SLIM_ASSERT(in_property_pix != slim_pix_nil);

	flag = jsFProperty_FLAG_DONTDELETE;
	if (in_property->fSetterProc == slim_nil) {
		flag |= jsFProperty_FLAG_READONLY;
	}

	if (!jsbFObject_AddNativeProgressivePropertyFX(self, sii_reint_cast(jsbFThread *, in_js), jsFValue_GetString(in_propname), TJSProxyObject_InvokeGetProc, TJSProxyObject_InvokeSetProc, flag, (sii_opaque)in_property_pix)) {
		return jsFPropertyRef_E_FATAL;
	}
	return jsFCellObject_GetOwnRef(self, in_js, in_propname, out_ownpropref);
}

static sii_bool
TJSProxyObject_InvokeMethodProc_00(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	sii_int i, argc, n;
	slim_bool ok;
	TJSCustomProperty property;

	ok = TJSProxyObject_GetJSCustomProperty(in_js, in_this, in_nargs, &property);
	if (!ok) {
		return sii_false;
	}

	n = argc = property.uMethod.fArgs;
	if (argc == 0) {
		/* goto invoke */
		return jsFState_DoJumpRel(in_js, 3);
	}

	if (n > in_nargs) {
		n = in_nargs;
	}

	for (i = argc - 1; i >= n; --i) {
		/* Pushes undefiend arguments to stack */
		jsFState_PushNumberInteger(in_js, i);
		jsFState_PushNumberInteger(in_js, property.uMethod.fArgType[i]);
		jsFState_PushValue(in_js, jsFValue_ValueOfUndefined());
	}

	for (i = n - 1; i >= 0; --i) {
		/* Pushes all arguments to stack */
		jsFState_PushNumberInteger(in_js, i);
		jsFState_PushNumberInteger(in_js, property.uMethod.fArgType[i]);
		jsFState_PushValue(in_js, jsFState_GetArgument(in_js, i));
	}

	/* Stack Image */
	/* ... */
	/* arg 2 index:	Stack(-6) */
	/* arg 2 type:	Stack(-5) */
	/* arg 2:		Stack(-4) */
	/* arg 1 index:	Stack(-3) */
	/* arg 1 type:	Stack(-2) */
	/* arg 1:		Stack(-1) */

	return sii_true;
}

static sii_bool
TJSProxyObject_InvokeMethodProc_01(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	slim_int arg_type, arg_index;
	jsFValue v, v1;

	/* Stack Image */
	/* ... */
	/* arg 2 index:	Stack(-6) */
	/* arg 2 type:	Stack(-5) */
	/* arg 2:		Stack(-4) */
	/* arg 1 index:	Stack(-3) */
	/* arg 1 type:	Stack(-2) */
	/* arg 1:		Stack(-1) */

	SII_ASSERT(!jsFState_IsStackEmpty(in_js));

	v = jsFState_StackPop(in_js);
	v1 = jsFState_StackPop(in_js);
	arg_type = jsFValue_NumberToUInt32(v1);
	v1 = jsFState_StackPop(in_js);
	arg_index = jsFValue_NumberToUInt32(v1);

	if (jsFValue_IsPrimitive(v)) {
		goto next;
	}

	switch (arg_type) {
	case SLIM_JSCUSTOMVALUE_TYPE_INTEGER:
	case SLIM_JSCUSTOMVALUE_TYPE_DOUBLE:
		jsFState_PushNumberInteger(in_js, arg_index);
		jsFState_PushNumberInteger(in_js, arg_type);
		jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToNumber);
		jsFState_PushValue(in_js, v);
		return jsFState_DoCall(in_js, 0);
	case SLIM_JSCUSTOMVALUE_TYPE_STRING:
		jsFState_PushNumberInteger(in_js, arg_index);
		jsFState_PushNumberInteger(in_js, arg_type);
		jsFState_PushObject(in_js, jsFState_GlobalStock(in_js)->fToString);
		jsFState_PushValue(in_js, v);
		return jsFState_DoCall(in_js, 0);
	default:
		goto next;
	}

	/* Stack Image */
	/* ... */
	/* arg 2 index:	Stack(-7) */
	/* arg 2 type:	Stack(-6) */
	/* arg 2:		Stack(-5) */
	/* arg 1 index:	Stack(-4) */
	/* arg 1 type:	Stack(-3) */
	/* ToXXX func:	Stack(-2)
	/* arg 1:		Stack(-1) */

	/* never execute here */
	SLIM_ASSERT(slim_false);

next:
	jsFState_PushNumberInteger(in_js, arg_index);
	jsFState_PushNumberInteger(in_js, arg_type);
	jsFState_PushValue(in_js, v);
	return sii_true;
}


static sii_bool
TJSProxyObject_InvokeMethodProc_02(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	jsFValue v, v1;
	slim_int arg_type, arg_index;

	/* Stack Image */
	/* ... */
	/* arg 2 index:	Stack(-6) */
	/* arg 2 type:	Stack(-5) */
	/* arg 2:		Stack(-4) */
	/* arg 1 index:	Stack(-3) */
	/* arg 1 type:	Stack(-2) */
	/* arg 1:		Stack(-1) <== It must be primitive */

	v = jsFState_StackPop(in_js);
	v1 = jsFState_StackPop(in_js);
	arg_type = (slim_int)jsFValue_NumberToUInt32(v1);
	v1 = jsFState_StackPop(in_js);
	arg_index = (slim_int)jsFValue_NumberToUInt32(v1);

	if (jsFValue_IsUndefined(v) || jsFValue_IsNull(v)) {
		goto exit;
	}

	switch (arg_type) {
	case SLIM_JSCUSTOMVALUE_TYPE_INTEGER:
	case SLIM_JSCUSTOMVALUE_TYPE_DOUBLE:
		SII_ASSERT(jsFValue_IsPrimitive(v));
		if (!jsFValue_IsNumber(v)) {
			v = jsFValue_PrimitiveToNumber(v, in_js);
			if (jsFValue_Failed(v)) {
				return sii_false;
			}
		}
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_STRING:
		SII_ASSERT(jsFValue_IsPrimitive(v));
		if (!jsFValue_IsString(v)) {
			v = jsFValue_PrimitiveToString(v, in_js);
			if (jsFValue_Failed(v)) {
				return sii_false;
			}
		}
		break;
	default:
		/* TODO: Handles other types? or not? */
		break;
	}

exit:
	jsFState_SetArgument(in_js, arg_index, v);

	/* Stack Image */
	/* ... */
	/* arg 2 index:	Stack(-3) */
	/* arg 2 type:	Stack(-2) */
	/* arg 2:		Stack(-1) */

	if (jsFState_IsStackEmpty(in_js)) {
		return sii_true;
	}
	return jsFState_DoJumpRel(in_js, -1);
}

static sii_bool
TJSProxyObject_InvokeMethodProc_03(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	TJSCustomManager *manager;
	slim_opaque user_data, custom_object, instance_id;
	TJSThread thread;
	slim_pix this_pix, method_pix;
	jsFValue v;
	slim_int result, argc, arg_index, policy;
	TJSCustomProperty property;
	TJSCustomValue value, *argv;
	sii_bool ok, ignore_featuretag, ignore_policy;

	SII_ASSERT(jsFState_IsStackEmpty(in_js));

	ok = TJSProxyObject_GetJSCustomPropertyX(in_js, in_this, in_nargs, &thread, &manager, &property,
											 &this_pix, &user_data, &custom_object, &method_pix);
	if (!ok) {
		return slim_false;
	}

	ignore_featuretag = property.uMethod.fFlag & SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	ignore_policy = property.uMethod.fFlag & SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY;

	if (!ignore_featuretag) {
		result = JSCustom_InvokeCustomMethod_CheckFeature(thread, manager, this_pix, method_pix);
		if (result != SLIM_E_OK) {
			SLIM_ASSERT(result == SLIM_E_NOTFOUND);
			JSCustom_ThrowSecurityException(thread, manager, this_pix);
			return slim_false;
		}
	}

	arg_index = -1;
	argc = property.uMethod.fArgs;

	if (argc > 0) {
		argv = slim_memory_zeroalloc(argc * sizeof(TJSCustomValue));
		for (arg_index = 0; arg_index < argc; arg_index++) {
			v = jsFState_GetArgument(in_js, arg_index);
			TJSCustomValue_Initialize(&argv[arg_index]);
			if (!JSCustom_JSGlueValueToCustomValue(thread, property.uMethod.fArgType[arg_index], &v, &argv[arg_index])) {
				goto err;
			}
		}
	} else {
		argv = slim_nil;
	}

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	if (!ignore_policy) {
		result = JSCustom_InvokeCustomMethod_CheckBONDI(thread, manager, this_pix, method_pix, argv, argc, &policy);
		if (result != SLIM_E_OK) {
			goto exit;
		} else if (policy != SLIM_WIDGET_SECURITYPOLICY_PERMISSION_ALLOW) {
			/* for return slim_false */
			goto err;
		}
	}

#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	/* TODO instance_id */
	instance_id = TWidget_InstanceID(WidgetJS_Widget(thread));

	TJSCustomValue_Initialize(&value);

	result = (*property.uMethod.fInvokeProc)(user_data, instance_id, custom_object,
		(slim_opaque)thread, argc, argv, &value);

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
exit:
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	if (argv != slim_nil) {
		for (arg_index = 0; arg_index < argc; arg_index++) {
			TJSCustomValue_Finalize(&argv[arg_index]);
		}
		slim_memory_free(argv);
	}

	switch (result) {
	case SLIM_E_OK:
		ok = TJSProxyObject_ReturnSet(thread, property.uMethod.fReturnType, slim_false, &value);
		break;
	case SLIM_E_WOULDBLOCK:
		/* WOULDBLOCK */
		jsFState_DoJumpRel(in_js, 0);
		ok = sii_true;
		break;
	case SLIM_E_NOMEM:
	default:
		jsFState_SetLastError(in_js, jsFState_E_FATAL);
		ok = sii_false;
		break;
	}

	TJSCustomValue_Finalize(&value);
	return ok;

err:
	if (argv != slim_nil) {
		for (;arg_index >= 0; arg_index--) {
			TJSCustomValue_Finalize(&argv[arg_index]);
		}
		slim_memory_free(argv);
	}

	return sii_false;
}

static sii_bool
TJSProxyObject_InvokeMethodProc_04(jsFState *in_js, jsFValue *in_this, sii_int in_nargs)
{
	jsFValue v;

	if (jsFState_IsStackEmpty(in_js)) {
		SLIM_ASSERT(slim_false);
		return sii_true;
	}
	/* called eval func */
	v = jsFState_StackGetAt(in_js, -1);

	return jsFState_DoReturn(in_js, v);
}

SII_PRIVATE SII_ROM jsFNativeFunctionProc TJSProxyObject_InvokeMethodProc[] = {
	TJSProxyObject_InvokeMethodProc_00,
	TJSProxyObject_InvokeMethodProc_01,
	TJSProxyObject_InvokeMethodProc_02,
	TJSProxyObject_InvokeMethodProc_03,
	TJSProxyObject_InvokeMethodProc_04 /* for eval */
};

static jsFPropertyRef_EError
TJSProxyObject_InvokeMethodX(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, TJSProxyObjectClass *in_object_class,
							 slim_pix in_property_pix, jsFOwnPropertyRef *out_ownpropref)
{
	TJSThread thread;
	TJSContext context;
    jsFCellObject *func;
	jsFCellString *propname;
	sii_bool ok;

	SLIM_ASSERT(in_property_pix != slim_pix_nil);

	thread = (TJSThread)jsbFThread_PeekUserData(in_js);
	context = TJSThread_Context(thread);

	propname = jsFValue_GetString(in_propname);
	func = jsFState_NewCellFunctionProgressiveFX(in_js, jsFCellString_GetBuffer(propname), jsFCellString_Length(propname), TJSProxyObject_InvokeMethodProc, sii_nil, 0, (sii_opaque)in_property_pix);
	if (!func) {
		SLIM_FROM_POP();
		return sii_false;
	}
	func->fPrototype = sii_reint_cast(jsFCellObject *, context->fJSPrototype[JS_CONTEXT_PROTO_PROGRESSIVE_FX]);
	ok = jsFCellObject_AddPropertyObject(self, in_js, jsFValue_GetString(in_propname), jsFProperty_FLAG_DONTENUM | jsFProperty_FLAG_DONTDELETE, func); /* TODO: DONTENUM?? */

	if (!ok) {
		return jsFPropertyRef_E_FATAL;
	}

	return jsFCellObject_GetOwnRef(self, in_js, in_propname, out_ownpropref);
}

static jsFPropertyRef_EError
TJSProxyObject__GetJSCustomRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
	slim_pix object_pix, pix;
	slim_opaque custom_object;
	TJSClass *js_class;
	TJSProxyObjectClass *object_class;
	TJSCustomProperty property;
	slim_int len, permission;
	TJSThread thread;
	TJSObject jsobject;
	sii_wchar *propname;
	jsFPropertyRef_EError error;
	jsFValue js_propname;
	slim_bool ok;

	SLIM_ASSERT(out_ownpropref != slim_nil);

	thread = (TJSThread)jsbFThread_PeekUserData(in_js);
	SLIM_ASSERT(thread != slim_nil);

	if (thread == slim_nil) {
		/* for safety */
		return jsFCellObject__GetOwnRef(self, in_js, in_propname, out_ownpropref);
	}

	jsobject = sii_down_cast(TJSObject, self);

	js_class = TJSThread_JSClass(thread);
	object_class = TJSProxyObject_Class(js_class, jsobject);
	if (!TJSProxyObject_UserData(js_class, jsobject, &custom_object, &object_pix)) {
		return jsFPropertyRef_E_FATAL;
	}

	js_propname = in_propname;
	if (!jsFValue_IsString(in_propname)) {
		SLIM_ASSERT(jsFValue_IsPrimitive(in_propname));
		js_propname = jsFValue_PrimitiveToString(in_propname, in_js);
		if (jsFValue_Failed(js_propname)) {
			return jsFPropertyRef_E_FATAL;
		}
	}
	SLIM_ASSERT(jsFValue_IsString(js_propname));
	propname = jsbFString_GetBuffer(jsFValue_GetString(js_propname));
	len = jsbFString_Length(jsFValue_GetString(js_propname));

	pix = TJSCustomManager_FindPropertyWSS(object_class->fCustomManager, object_pix, propname, len);
	if (pix == slim_pix_nil) {
		out_ownpropref->fPropertyFlag = SII_FLAG_NONE;
		out_ownpropref->v = object_class->fPropRefVTableNotFound;
		return jsFPropertyRef_E_NOTFOUND;
	}

	TJSCustomManager_GetProperty(object_class->fCustomManager, pix, &property);

	ok = TJSCustomManager_CheckPermission(object_class->fCustomManager, WidgetJS_Widget(thread)/* TODO */, &property,
								pix, property.uCommon.fName, &permission);
	if (permission != SLIM_WIDGET_SECURITYPOLICY_PERMISSION_ALLOW || !ok) {
		jsFState_SwitchToStackModeForException(in_js);
		JSCustom_ThrowSecurityException(thread, object_class->fCustomManager, pix);
		return jsFPropertyRef_E_FATAL;
	}

	switch (property.uCommon.fType) {
	case SLIM_JSCUSTOMPROPERTY_TYPE_OBJECT:
		error = TJSProxyObject_InvokeNewProxyObjectX(self, in_js, js_propname, object_class, pix,
			&property.uObject, out_ownpropref);
		break;
	case SLIM_JSCUSTOMPROPERTY_TYPE_METHOD:
		error = TJSProxyObject_InvokeMethodX(self, in_js, js_propname, object_class, pix, out_ownpropref);
		break;
	case SLIM_JSCUSTOMPROPERTY_TYPE_ATTRIBUTE:
		error = TJSProxyObject_InvokeGetterX(self, in_js, js_propname, object_class, pix,
			&property.uAttribute, out_ownpropref);
		break;
	default:
		SLIM_ASSERT(slim_false);
		error = jsFPropertyRef_E_FATAL;
		break;
	}

	SLIM_ASSERT(error != jsFPropertyRef_E_NOTFOUND);

	return error;
}

jsFPropertyRef_EError
TJSProxyObject__GetOwnRef(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
	jsFPropertyRef_EError error;

	error = JSObjectObject__GetOwnRef(self, in_js, in_propname, out_ownpropref);
	if (error != jsFPropertyRef_E_NOTFOUND) {
		return error;
	}

	return TJSProxyObject__GetJSCustomRef(self, in_js, in_propname, out_ownpropref);
}

jsFPropertyRef_EError
TJSProxyObject__GetOwnRefK(jsFCellObject *self, jsFState *in_js, jsFValue in_propname, jsFOwnPropertyRef *out_ownpropref)
{
	jsFPropertyRef_EError error;

	error = JSObjectObject__GetOwnRefK(self, in_js, in_propname, out_ownpropref);
	if (error != jsFPropertyRef_E_NOTFOUND) {
		return error;
	}

	return TJSProxyObject__GetJSCustomRef(self, in_js, in_propname, out_ownpropref);
}

jsFValue
TJSProxyObject_OwnPropertyRef__Found(jsFOwnPropertyRef *self, jsFState *in_js, jsFCellObject *in_query_target)
{
	return self->uHolder.Value;
}

/*
 * Implementation of TJSObjectClass::fNameProc
 */
slim_char *
TJSProxyObject_NameProc(TJSClass *in_class, TJSObject self)
{
	return SLIM_T("Object");	/* to hide internal implementation information */
}

/*
 * Implementation of TJSObjectClass::fFinalize
 */
void
TJSProxyObject_Finalize(TJSClass *in_class, TJSObject in_object)
{
	slim_pix object_pix;
	slim_opaque custom_object;
	TJSProxyObjectClass *object_class;
	TJSCustomProperty_Object *property;

	object_class = TJSProxyObject_Class(in_class, in_object);
	if (!TJSProxyObject_UserData(in_class, in_object, &custom_object, &object_pix)) {
		return;
	}

	property = TJSCustomManager_LockItem(object_class->fCustomManager, object_pix);
	if (property->fDeleteProc != slim_nil) {
		(*property->fDeleteProc)(property->fUserData, custom_object);
	}
	TJSCustomManager_UnlockItem(object_class->fCustomManager, object_pix);

	TJSObjectObject_Finalize(in_class, in_object);
}

static void
TJSProxyObject_InvokeAsyncPending(TJSThread in_thread, TJSObject in_this, TJSObject in_function,
	TJSGlueRegArray *in_reg)
{
	TJSClass *js_class;
	TWidgetClass *widget_class;
	TJSCustomManager *manager;
	TJSCustomAsyncInfo info;
	JSCustomAsyncPendingProc proc;
	TJSCustomValue value;
	slim_pix pix;
	slim_int index, result;
	slim_opaque custom_obj;
	slim_bool ok;

	TJSCustomValue_Initialize(&value);

	js_class = TJSThread_JSClass(in_thread);
	index = (slim_int)TJSCCodeObject_PreCheckData(js_class, in_function);

	widget_class = WidgetJS_WidgetClass(in_thread);
	SLIM_ASSERT(widget_class != slim_nil);
	manager = &widget_class->fJSCustomClass.fJSCustomManager;
	SLIM_ASSERT(manager != slim_nil);

	pix = TJSCustomManager_FindAsyncInfo(manager, index);
	if (pix == slim_pix_nil) {
		result = SLIM_E_OK;
		TJSCustomValue_SetBoolean(&value, slim_false);
		goto exit;
	}

	info = JSCustom_GetAsyncInfo((slim_opaque)in_thread, pix);
	SLIM_ASSERT(info != slim_nil);

	proc = TJSCustomAsyncInfo_PendingProc(info);
	SLIM_ASSERT(proc != slim_nil);
	custom_obj = TJSCustomAsyncInfo_CustomObject(info);

	result = (*proc)(custom_obj, info, (slim_opaque)in_thread, &value);
	TJSCustomManager_RemoveAsyncInfo(manager, pix);

exit:
	switch (result) {
	case SLIM_E_OK:
		ok = TJSProxyObject_ReturnSet(in_thread, TJSCustomValue_Type(&value), slim_false, &value);
		break;
	case SLIM_E_WOULDBLOCK:
		/* WOULDBLOCK */
		jsFState_DoJumpRel(sii_reint_cast(jsbFThread *, in_thread->fThread), 0);
		ok = sii_true;
		break;
	case SLIM_E_NOMEM:
	default:
		jsFState_SetLastError(sii_reint_cast(jsbFThread *, in_thread->fThread), jsFState_E_FATAL);
		ok = sii_false;
		break;
	}

	TJSCustomValue_Finalize(&value);
}

void
JSProxyObject_Initialize(TJSProxyObjectClass *in_proxy_class, TBrowser *in_browser, TJSCustomManager *in_jscustom_manager)
{
	/* for safety */
	slim_memset(in_proxy_class, 0, sizeof(TJSProxyObjectClass));

	/* SilkWorm vtable */
	TJSProxyObjectClass_SetClassTable(in_proxy_class);

	in_proxy_class->fBase.fID = SLIM_JSCUSTOM_OBJCLASS_JS_PROXY;
	in_proxy_class->fBase.fNameProc = TJSProxyObject_NameProc;
	in_proxy_class->fBase.fFinalize = TJSProxyObject_Finalize;

	in_proxy_class->fCustomManager = in_jscustom_manager;

	in_proxy_class->fBase.fJSClass = &in_browser->fJavaScriptCoreClass;

	/* Async Pending */
	in_proxy_class->fAsyncPendingCCodeInfo.fFuncName = slim_nil;	/* dummy */
	in_proxy_class->fAsyncPendingCCodeInfo.fCCodeProc = TJSProxyObject_InvokeAsyncPending;
	in_proxy_class->fAsyncPendingCCodeInfo.fArgc = 0;	/* length */
	in_proxy_class->fAsyncPendingCCodeInfo.fPreCheckProc = slim_nil;
	in_proxy_class->fAsyncPendingCCodeInfo.fCallProcArray = nivFJSCustomCCode__construct__ProcArray;

	/* TODO fInterface */
}

void 
JSProxyObject_Finalize(TJSProxyObjectClass *in_proxy_class)
{
	/* Loom need to finalize all proxy objects before TJSCustomManager_Finalize() */
	JSGC_CollectAll(in_proxy_class->fBase.fJSClass);
}

#else
typedef slim_int slim_avoid_compile_error;
#endif /* SLIM_CONFIG_USE_JS_CUSTOM */
#else
typedef slim_int slim_avoid_compile_error;
#endif /* SLIM_CONFIG_LOOM */
