/*
	slim_jscustom_proxy.c
	Copyright(c) 2008-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifndef SLIM_CONFIG_LOOM

#ifdef SLIM_CONFIG_USE_JS_CUSTOM
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>
#include <slim/widget/widgetplayer/widget/widget.h>
#include <slim/private/widget/widgetplayer/widget/widget.h>

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
#include <slim/private/widget/widgetplayer/bondi/bondi.h>
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

TJSObject
TJSProxyObjectClass_PutBaseObject(TJSProxyObjectClass *in_proxy_class, TJSThread in_thread,
					TJSObject in_global_object, slim_char *in_name, slim_pix in_object_pix)
{
	slim_bool ok;
	TJSClass *js_class;
	TJSContext context;
	TJSObject prototype_object, object;
	iTJSObject *iobject;
	TJSGlueValue value, js_value;

	js_class = TJSThread_JSClass(in_thread);
	context = TJSThread_Context(in_thread);

	/**
	 * @todo  We must confirm whether the following assumption is true or false.
	 *
	 *          TJSThread_ContextObject(in_thread) == "context object in which in_object is created"
	 */
	prototype_object = TJSContext_Prototype(context, JS_CONTEXT_OBJECT_PROTOTYPE);

	object = JSObject_New(in_thread, SLIM_JSGC_GEN_PERMANENT);
	if (object == js_obj_nil) {
		return slim_false;
	}

	TJSObject_SetClass(js_class, object, (TJSObjectClass *)in_proxy_class);
	TJSObject_SetPrototype(js_class, object, prototype_object);

	iobject = TJSObject_Locate(js_class, object);

	/* It is to be called TJSClass::fGCMark.
	   It's kind of dirty hack. Fix me! */
	iobject->fYoung = SLIM_JSGC_GEN_TEMPORARY;

	TJSObject_Unlocate(js_class, object);

	value.uUserData.fType = SLIM_JSPROXYOBJECT_TYPE_PROPERTY;
	value.uUserData.fUserData = slim_nil;
	value.uUserData.fUserData2 = (slim_opaque)in_object_pix;
	TJSObject_SetValue(js_class, object, &value);

	TJSGlueValue_SetObj(&js_value, js_class, object);
	ok = JSCustom_JSObject_PutSS(in_thread, in_global_object, in_name, slim_strlen(in_name), &js_value, JS_A_READONLY | JS_A_DONTDELETE);
	TJSObject_GCUnlock(js_class, object);

	if (!ok) {
		return slim_nil;
	}

	return object;
}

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

/*
 * TJSProxyInterface::fCreateStringProc
 */
static slim_char *
JSProxy_CreateString(slim_char *in_string)
{
	slim_int len;
	slim_char *str;

	SLIM_ASSERT(in_string != slim_nil);

	if (in_string == slim_nil) {
		return slim_nil;
	}

	len = slim_strlen(in_string);
	str = slim_memory_alloc(sizeof(slim_char) * (len + 1));
	if (str == slim_nil) {
		return slim_nil;
	}

	slim_memcpy(str, in_string, len);
	str[len] = SLIM_C('\0');

	return str;
}

/*
 * TJSProxyInterface::fReleaseStringProc
 */
static void
JSProxy_ReleaseString(slim_char *in_string)
{
	slim_memory_free(in_string);
}

/*
 * TJSProxyInterface::fCreateObjectProc
 */
static slim_bool
JSProxy_CreateObject(slim_opaque in_thread, slim_opaque *out_object)
{
	TJSThread thread;
	TJSClass *js_class;
	TJSContext context;
	TJSObject object;

	SLIM_ASSERT(out_object != slim_nil);

	thread = (TJSThread)in_thread;
	SLIM_ASSERT(thread != slim_nil);

	js_class = TJSThread_JSClass(thread);
	context = TJSThread_Context(thread);

	/*
	 * Dirty hack...
	 * We call JSObject_NewY() to Avoid TJSThread_SetMemoryError().
	 */
	object = JSObject_NewY(js_class, context, SLIM_JSGC_GEN_TEMPORARY);
	if (object == js_obj_nil) {
		return slim_false;
	}

	*out_object = (slim_opaque)object;

	return slim_true;
}

/*
 * TJSProxyInterface::fReleaseObjectProc
 */
static void
JSProxy_ReleaseObject(slim_opaque in_thread, slim_opaque in_object)
{
	TJSThread thread;
	TJSObject object;
	TJSClass *js_class;

	thread = (TJSThread)in_thread;
	SLIM_ASSERT(thread != slim_nil);

	object = (TJSObject)in_object;
	SLIM_ASSERT(object != js_obj_nil);

	js_class = TJSThread_JSClass(thread);

	TJSObject_GCUnlock(js_class, object);
}

/* Proxy Object */

/*
 * Implementation of TJSObjectClass::fNameProc
 */
slim_char *
TJSProxyObject_NameProc(TJSClass *in_class, TJSObject self)
{
	return SLIM_T("Object");	/* to hide internal implementation information */
}

/*
 * See also JSDelayObject_New() in jsobjobj.c
 */
slim_bool
TJSProxyObject_InvokeNewProxyObject(TJSThread in_thread, TJSObject in_object,
	TJSProxyObjectClass *in_object_class,  slim_pix in_object_pix,
	TJSCustomProperty_Object *in_property, TJSGlueValue *out_value)
{
	slim_bool ok;
	slim_int result;
	slim_opaque custom_object;
	TJSClass *js_class;
	TJSContext context;
	TJSObject prototype_object, object;
	iTJSObject *iobject;
	TJSValue value;
	TWidget widget;

	js_class = TJSThread_JSClass(in_thread);
	context = TJSThread_Context(in_thread);

	/**
	 * @todo  We must confirm whether the following assumption is true or false.
	 *
	 *          TJSThread_ContextObject(in_thread) == "context object in which in_object is created"
	 */
	prototype_object = TJSContext_Prototype(context, JS_CONTEXT_OBJECT_PROTOTYPE);

	TJSGlueValue_SetUndefined(out_value);

	object = JSObject_New(in_thread, SLIM_JSGC_GEN_PERMANENT);
	if (object == js_obj_nil) {
		return slim_false;
	}

	TJSObject_SetClass(js_class, object, (TJSObjectClass *)in_object_class);
	TJSObject_SetPrototype(js_class, object, prototype_object);

	iobject = TJSObject_Locate(js_class, object);

	/* It is to be called TJSClass::fGCMark.
	   It's kind of dirty hack. Fix me! */
	iobject->fYoung = SLIM_JSGC_GEN_TEMPORARY;

	TJSObject_Unlocate(js_class, object);

	value.uUserData.fType = SLIM_JSPROXYOBJECT_TYPE_PROPERTY;
	value.uUserData.fUserData2 = (slim_opaque)in_object_pix;
	TJSObject_SetValue(js_class, object, &value);

	widget = WidgetJS_Widget(in_thread);
	SLIM_ASSERT(widget != slim_nil);

	custom_object = slim_nil;
	if (in_property->fNewProc != slim_nil) {
		result = (*in_property->fNewProc)(in_property->fUserData, TWidget_InstanceID(widget), (slim_opaque)object,
											slim_nil, (slim_opaque)in_thread, &custom_object);
		if (result != SLIM_E_OK) {
			value.uUserData.fType = SLIM_JSPROXYOBJECT_TYPE_NONE;
			TJSObject_SetValue(js_class, object, &value);
			TJSObject_GCUnlock(js_class, object);
			TJSThread_SetFatalError(in_thread);
			return slim_false;
		}
	}

	value.uUserData.fType = SLIM_JSPROXYOBJECT_TYPE_PROPERTY;
	value.uUserData.fUserData = custom_object;
	value.uUserData.fUserData2 = (slim_opaque)in_object_pix;
	TJSObject_SetValue(js_class, object, &value);

	TJSGlueValue_SetObj(out_value, js_class, object);
	ok = TJSObject_Put(in_thread, in_object, in_property->fName, out_value, JS_A_READONLY | JS_A_DONTDELETE);
	TJSObject_GCUnlock(js_class, object);

	if (!ok) {
		TJSGlueValue_SetUndefined(out_value);
		return slim_false;
	}

	return slim_true;
}

static slim_bool
TJSProxyObject_InvokeNewCCodeObject(TJSThread in_thread, TJSObject in_object,
	TJSProxyObjectClass *in_object_class, slim_pix in_method_pix,
	TJSCustomProperty_Method *in_property, TJSGlueValue *out_value)
{
	return JSCustom_NewCCodeObject(in_thread, in_object, in_method_pix, (TJSCustomProperty *)in_property,
							&in_object_class->fMethodCCodeInfo, out_value);
}

static slim_bool
TJSProxyObject_InvokeGetter(TJSThread in_thread, TJSObject in_object,
	TJSProxyObjectClass *in_object_class, slim_opaque in_custom_object, slim_pix in_object_pix,
	TJSCustomProperty_Attribute *in_property, TJSGlueValue *out_value)
{
	slim_int result;
	slim_opaque user_data;
	TJSCustomValue value;
	TWidget widget;

	SLIM_ASSERT(in_object_pix != slim_pix_nil);

	TJSGlueValue_SetUndefined(out_value);

	user_data = TJSCustomManager_ObjectUserData(in_object_class->fCustomManager, in_object_pix);

	TJSCustomValue_Initialize(&value);

	widget = WidgetJS_Widget(in_thread);
	SLIM_ASSERT(widget != slim_nil);

	result = (*in_property->fGetterProc)(user_data, TWidget_InstanceID(widget),in_custom_object,
										 (slim_opaque)in_thread, &value);
	switch (result) {
	case SLIM_E_OK:
		if (TJSCustomValue_Type(&value) == SLIM_JSCUSTOMVALUE_TYPE_EXCEPTION) {
			TJSThread_SetUserErrorObject(in_thread, (TJSObject)value.u.Object);
			break;
		}
		result = JSCustom_CustomValueToJSGlueValue(in_property->fValueType, &value, in_thread,
			slim_true /* getter */, out_value);
		if (result == SLIM_E_INVAL) {
			TJSThread_SetFatalError(in_thread);
			break;
		}
		if (result == SLIM_E_NOMEM) {
			TJSThread_SetMemoryError(in_thread);
			break;
		}
		break;
	case SLIM_E_WOULDBLOCK:
		TJSThread_WouldBlock(in_thread);
		break;
	case SLIM_E_NOMEM:
		TJSThread_SetMemoryError(in_thread);
		break;
	default:
		TJSThread_SetFatalError(in_thread);
		break;
	}

	TJSCustomValue_Finalize(&value);

	return slim_true;
}

static slim_bool
TJSProxyObject_InvokeSetter(TJSThread in_thread, TJSObject in_object,
	TJSProxyObjectClass *in_object_class, slim_opaque in_custom_object, slim_pix in_object_pix,
	TJSCustomProperty_Attribute *in_property, TJSGlueValue *in_value)
{
	slim_bool result;
	slim_int setter_result;
	slim_opaque user_data;
	TJSCustomValue value, orig_value;
	TWidget widget;

	SLIM_ASSERT(in_object_pix != slim_pix_nil);

	TJSCustomValue_Initialize(&value);
	if (!JSCustom_JSGlueValueToCustomValue(in_thread, in_property->fValueType, in_value, &value)) {
		TJSCustomValue_Finalize(&value);
		return slim_false;
	}

	SLIM_ASSERT(TJSCustomValue_Type(&value) != SLIM_JSCUSTOMVALUE_TYPE_EXCEPTION);
	orig_value = value;

	widget = WidgetJS_Widget(in_thread);
	SLIM_ASSERT(widget != slim_nil);

	user_data = TJSCustomManager_ObjectUserData(in_object_class->fCustomManager, in_object_pix);
	setter_result = (*in_property->fSetterProc)(user_data, TWidget_InstanceID(widget), in_custom_object,
												(slim_opaque)in_thread, &value);

	TJSCustomValue_Finalize(&orig_value);

	switch (setter_result) {
	case SLIM_E_OK:
		if (TJSCustomValue_Type(&value) == SLIM_JSCUSTOMVALUE_TYPE_EXCEPTION) {
			TJSThread_SetUserErrorObject(in_thread, (TJSObject)value.u.Object);
		}
		result = slim_true;
		break;
	case SLIM_E_WOULDBLOCK:
		TJSThread_WouldBlock(in_thread);
		result = slim_false;
		break;
	case SLIM_E_NOMEM:
		TJSThread_SetMemoryError(in_thread);
		result = slim_false;
		break;
	default:
		TJSThread_SetFatalError(in_thread);
		result = slim_false;
		break;
	}

	return result;
}

/*
 * Implementation TJSObjectClass::fGet
 */
slim_bool
TJSProxyObject_Get(TJSThread in_thread, TJSObject in_object, TFixedString in_name, slim_int in_flag, TJSGlueValue *out_value)
{
	slim_bool found, result;
	slim_pix object_pix, pix;
	slim_opaque custom_object;
	TJSClass *js_class;
	TJSProxyObjectClass *object_class;
	TJSCustomProperty property;
	slim_int permission;

	found = TJSObject_Get(in_thread, in_object, in_name, in_flag, out_value);
	if (found) {
		return slim_true;
	}

	js_class = TJSThread_JSClass(in_thread);
	object_class = TJSProxyObject_Class(js_class, in_object);
	if (!TJSProxyObject_UserData(js_class, in_object, &custom_object, &object_pix)) {
		TJSThread_SetFatalError(in_thread);
		return slim_true;
	}

	pix = TJSCustomManager_FindPropertyCS(object_class->fCustomManager, object_pix, TFixedString_Lock(in_name));
	TFixedString_Unlock(in_name);
	if (pix == slim_pix_nil) {
		return slim_false;
	}

	if (out_value == slim_nil) {
		return slim_true;
	}

	TJSCustomManager_GetProperty(object_class->fCustomManager, pix, &property);

	result = TJSCustomManager_CheckPermission(object_class->fCustomManager,
					WidgetJS_Widget(in_thread), &property, pix, in_name, &permission);
	if (permission != SLIM_WIDGET_SECURITYPOLICY_PERMISSION_ALLOW || !result) {
		JSCustom_ThrowSecurityException(in_thread, object_class->fCustomManager, object_pix);
		return slim_false;
	}

	switch (property.uCommon.fType) {
	case SLIM_JSCUSTOMPROPERTY_TYPE_OBJECT:
		if (property.uObject.fFlag & SLIM_JSCUTOMPROPERTY_FLAG_CONSTRUCTOR) {
			/* for constructor */
			SLIM_ASSERT(!property.uObject.fReferableFromGlobal);
			JSCustom_NewCCodeObject(in_thread, in_object, pix, &property, slim_nil/* todo */, out_value);
			break;
		}
		if (!property.uObject.fReferableFromGlobal) {
			return slim_false;
		}
		TJSProxyObject_InvokeNewProxyObject(in_thread, in_object, object_class, pix,
			&property.uObject, out_value);
		break;
	case SLIM_JSCUSTOMPROPERTY_TYPE_METHOD:
		TJSProxyObject_InvokeNewCCodeObject(in_thread, in_object, object_class, pix,
			&property.uMethod, out_value);
		break;
	case SLIM_JSCUSTOMPROPERTY_TYPE_ATTRIBUTE:
		TJSProxyObject_InvokeGetter(in_thread, in_object, object_class, custom_object,
			object_pix, &property.uAttribute, out_value);
		break;
	default:
		SLIM_ASSERT(slim_false);
		TJSThread_SetFatalError(in_thread);
		break;
	}

	return slim_true;
}

/*
 * Implementation of TJSObjectClass::fPut
 */
slim_bool
TJSProxyObject_Put(TJSThread in_thread, TJSObject in_object, TFixedString in_name,
	TJSGlueValue *in_value, slim_int in_attr)
{
	slim_bool result;
	slim_pix object_pix, pix;
	slim_opaque custom_object;
	slim_int permission;
	TJSClass *js_class;
	TJSProxyObjectClass *object_class;
	TJSCustomProperty property;

	js_class = TJSThread_JSClass(in_thread);
	object_class = TJSProxyObject_Class(js_class, in_object);
	if (!TJSProxyObject_UserData(js_class, in_object, &custom_object, &object_pix)) {
		TJSThread_SetFatalError(in_thread);
		return slim_false;
	}

	pix = TJSCustomManager_FindProperty(object_class->fCustomManager, object_pix, in_name);
	if (pix == slim_pix_nil) {
		return TJSObject_Put(in_thread, in_object, in_name, in_value, in_attr);
	}

	TJSCustomManager_GetProperty(object_class->fCustomManager, pix, &property);

	result = TJSCustomManager_CheckPermission(object_class->fCustomManager,
		WidgetJS_Widget(in_thread), &property, pix, in_name, &permission);
	if (permission != SLIM_WIDGET_SECURITYPOLICY_PERMISSION_ALLOW || !result) {
		JSCustom_ThrowSecurityException(in_thread, object_class->fCustomManager, object_pix);
		return slim_false;
	}

	switch (property.uCommon.fType) {
	case SLIM_JSCUSTOMPROPERTY_TYPE_ATTRIBUTE:
		result = TJSProxyObject_InvokeSetter(in_thread, in_object, object_class, custom_object,
			object_pix, &property.uAttribute, in_value);
		break;
	case SLIM_JSCUSTOMPROPERTY_TYPE_OBJECT:
	case SLIM_JSCUSTOMPROPERTY_TYPE_METHOD:
	default:
		SLIM_ASSERT(slim_false);
		TJSThread_SetFatalError(in_thread);
		result = slim_false;
		break;
	}

	return result;
}

/*
 * Implementation of TJSObjectClass::fCanPut
 */
slim_int
TJSProxyObject_CanPut(TJSThread in_thread, TJSObject in_object, TFixedString in_name,
	TJSCanPutInfo *out_canput)
{
	slim_pix object_pix, pix;
	slim_opaque custom_object;
	TJSClass *js_class;
	TJSProxyObjectClass *object_class;
	TJSCustomProperty property;
	slim_int permission;
	slim_bool ok;

	js_class = TJSThread_JSClass(in_thread);
	object_class = TJSProxyObject_Class(js_class, in_object);
	if (!TJSProxyObject_UserData(js_class, in_object, &custom_object, &object_pix)) {
		TJSThread_SetFatalError(in_thread);
		return SLIM_E_NOTFOUND;
	}

	pix = TJSCustomManager_FindPropertyCS(object_class->fCustomManager, object_pix, TFixedString_Lock(in_name));
	TFixedString_Unlock(in_name);
	if (pix == slim_pix_nil) {
		return TJSObject_CanPut(in_thread, in_object, in_name, out_canput);
	}

	TJSCustomManager_GetProperty(object_class->fCustomManager, pix, &property);

	ok = TJSCustomManager_CheckPermission(object_class->fCustomManager,
		WidgetJS_Widget(in_thread), &property, pix, in_name, &permission);
	if (permission != SLIM_WIDGET_SECURITYPOLICY_PERMISSION_ALLOW || !ok) {
		JSCustom_ThrowSecurityException(in_thread, object_class->fCustomManager, object_pix);
		return SLIM_E_NOTFOUND;
	}
	switch (property.uCommon.fType) {
	case SLIM_JSCUSTOMPROPERTY_TYPE_OBJECT:
	case SLIM_JSCUSTOMPROPERTY_TYPE_METHOD:
		out_canput->fAttrFlag = JS_A_READONLY;
		break;
	case SLIM_JSCUSTOMPROPERTY_TYPE_ATTRIBUTE:
		if (property.uAttribute.fSetterProc == slim_nil) {
			out_canput->fAttrFlag = JS_A_READONLY;
		} else {
			switch (property.uAttribute.fValueType) {
			case SLIM_JSCUSTOMVALUE_TYPE_INTEGER:
			case SLIM_JSCUSTOMVALUE_TYPE_DOUBLE:
				out_canput->fAttrFlag = JS_A_TONUMBER;
				break;
			case SLIM_JSCUSTOMVALUE_TYPE_STRING:
				out_canput->fAttrFlag = JS_A_TOSTRING;
				break;
			default:
				out_canput->fAttrFlag = JS_A_NORMAL;
				break;
			}
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		TJSThread_SetFatalError(in_thread);
		return SLIM_E_NOTFOUND;
	}

	return SLIM_E_OK;
}

/*
 * Implementation of TJSObjectClass::fHasProperty
 */
slim_bool
TJSProxyObject_HasProperty(TJSThread in_thread, TJSObject in_obj, TFixedString in_prop, slim_int in_attr)
{
	TJSGlueValue jsvalue;

	/* jsvalue is a dummy variable.
	   TJSProxyObject_Get returns that specified property exists or not. */
	return TJSProxyObject_Get(in_thread, in_obj, in_prop, JS_OBJECTGET_FLAG_NONE, &jsvalue);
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
}

/*
 * Implementation of TJSCCodeInfo::fCCodeProc for invoking custom method
 */

enum {
	SLIM_JSPROXYOBJECT_INVOKESTATE_INIT = JS_FRAME_USERSTATE_INIT,
	SLIM_JSPROXYOBJECT_INVOKESTATE_CONVERTING_ARGV,
	SLIM_JSPROXYOBJECT_INVOKESTATE_INVOKING,
	SLIM_JSPROXYOBJECT_INVOKESTATES
};

static void
TJSProxyObject_BeginArgv(TJSThread in_thread, TJSGlueRegArray *in_reg, slim_int in_argc,
	slim_byte *in_type, TJSCustomValue *out_argv)
{
	slim_int n, i;
	slim_bool boolean, ok;
	slim_int integer;
	slim_double dbl;
	slim_char *string;
	slim_time time;
	TJSContext context;
	TJSString str;
	TJSGlueValue value;

	context = TJSThread_Context(in_thread);

	if (in_argc > TJSGlueRegArray_Length(in_reg)) {
		n = TJSGlueRegArray_Length(in_reg);
	} else {
		n = in_argc;
	}

	for (i = 0; i < n; i++) {
		TJSCustomValue_Initialize(&out_argv[i]);
		TJSGlueRegArray_GetItem(in_reg, i, &value);
		if (TJSGlueValue_IsNull(&value)) {
			TJSCustomValue_SetNull(&out_argv[i]);
			continue;
		} else if (TJSGlueValue_IsUndefined(&value)) {
			TJSCustomValue_SetUndefined(&out_argv[i]);
			continue;
		}
		switch (in_type[i]) {
		case SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN:
			boolean = TJSGlueRegArray_ToBoolean(in_thread, in_reg, i);
			TJSCustomValue_SetBoolean(&out_argv[i], boolean);
			break;
		case SLIM_JSCUSTOMVALUE_TYPE_INTEGER:
			ok = TJSGlueRegArray_ToNumber(in_thread, in_reg, i, &value);	/* never fail */
			SLIM_ASSERT(ok);
			if (TJSGlueValue_IsNaN(&value)) {
				TJSCustomValue_SetNaN(&out_argv[i]);
			} else if (TJSGlueValue_IsPositiveInfinity(&value)) {
				TJSCustomValue_SetPositiveInfinity(&out_argv[i]);
			} else if (TJSGlueValue_IsNegativeInfinity(&value)) {
				TJSCustomValue_SetNegativeInfinity(&out_argv[i]);
			} else {
				integer = TJSGlueValue_ToInt32(&value, context);
				TJSCustomValue_SetInteger(&out_argv[i], integer);
			}
			break;
		case SLIM_JSCUSTOMVALUE_TYPE_DOUBLE:
			TJSGlueRegArray_ToNumber(in_thread, in_reg, i, &value);	/* never fail */
			if (TJSGlueValue_IsNaN(&value)) {
				TJSCustomValue_SetNaN(&out_argv[i]);
			} else if (TJSGlueValue_IsPositiveInfinity(&value)) {
				TJSCustomValue_SetPositiveInfinity(&out_argv[i]);
			} else if (TJSGlueValue_IsNegativeInfinity(&value)) {
				TJSCustomValue_SetNegativeInfinity(&out_argv[i]);
			} else {
				dbl = TJSGlueValue_ToDouble(&value);
				TJSCustomValue_SetDouble(&out_argv[i], dbl);
			}
			break;
		case SLIM_JSCUSTOMVALUE_TYPE_STRING:
			str = TJSGlueRegArray_ToString(in_thread, in_reg, i);
			SLIM_ASSERT(str != slim_nil);	/* never fail */
			string = TJSString_Lock(str);
			TJSCustomValue_SetConstString(&out_argv[i], string);
			break;
		case SLIM_JSCUSTOMVALUE_TYPE_TIME:
			TJSGlueRegArray_GetItem(in_reg, i, &value);
			if (!TJSGlueValue_IsObj(&value)) {
				if (TJSGlueValue_IsNull(&value)) {
					TJSCustomValue_SetNull(&out_argv[i]);
				} else {
					TJSCustomValue_SetUndefined(&out_argv[i]);
				}
				break;
			}
			ok = TJSGlueValue_GetDate(in_thread, &value, &time);
			if (!ok) {
				TJSCustomValue_SetUndefined(&out_argv[i]);
				break;
			}
			TJSCustomValue_SetTime(&out_argv[i], &time);
			break;
		case SLIM_JSCUSTOMVALUE_TYPE_OBJECT:
			TJSGlueRegArray_GetItem(in_reg, i, &value);
			if (!TJSGlueValue_IsObj(&value)) {
				if (TJSGlueValue_IsNull(&value)) {
					TJSCustomValue_SetNull(&out_argv[i]);
				} else {
					TJSCustomValue_SetUndefined(&out_argv[i]);
				}
				break;
			}
			TJSCustomValue_SetObject(&out_argv[i], (slim_opaque)TJSGlueValue_Obj(&value));
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}

	/* Fill the rest of in_argv with undefined */
	for (; i < in_argc; i++) {
		TJSCustomValue_Initialize(&out_argv[i]);
		TJSCustomValue_SetDefault(&out_argv[i]);
	}
}

static void
TJSProxyObject_EndArgv(TJSThread in_thread, TJSGlueRegArray *in_reg, slim_int in_argc,
	slim_byte *in_type, TJSCustomValue *out_argv)
{
	slim_int i, n;
	TJSString str;
	TJSGlueValue value;

	if (in_argc > TJSGlueRegArray_Length(in_reg)) {
		n = TJSGlueRegArray_Length(in_reg);
	} else {
		n = in_argc;
	}

	for (i = 0; i < n; i++) {
		if (in_type[i] == SLIM_JSCUSTOMVALUE_TYPE_STRING) {
			TJSGlueRegArray_GetItem(in_reg, i, &value);
			if (!TJSGlueValue_IsNull(&value) && !TJSGlueValue_IsUndefined(&value)) {
				str = TJSGlueRegArray_ToString(in_thread, in_reg, i);
				SLIM_ASSERT(str != slim_nil);
				TJSString_Unlock(str);
			}
		}
		TJSCustomValue_Finalize(&out_argv[i]);
	}

	for (; i < in_argc; i++) {
		TJSCustomValue_Finalize(&out_argv[i]);
	}
}

static void
TJSProxyObject_ReturnSet(TJSThread in_thread, TJSObject in_this, TJSObject in_function,
	TJSGlueRegArray *in_reg, slim_int in_return_type, TJSCustomValue *in_return_value)
{
	slim_char *str;
	slim_int len, result;
	TJSGlueValue value;

	if (in_return_type == SLIM_JSCUSTOMVALUE_TYPE_EVAL) {
		if (TJSCustomValue_Type(in_return_value) != SLIM_JSCUSTOMVALUE_TYPE_EVAL) {
			TJSThread_ReturnSetUndefined(in_thread);
			return;
		}

		TJSGlueRegArray_MakeEmpty(in_reg);

		/* append the first argument for eval() */
		str = TJSCustomValue_String(in_return_value);
		len = slim_strlen(str);
		result = TJSGlueRegArray_PutSS(in_reg, str, len);
		if (result < 0) {
			TJSThread_SetMemoryError(in_thread);
			return;
		}

		TJSGlobalObject_eval(in_thread, in_this, in_function, in_reg);
		return;
	}

	if (TJSCustomValue_Type(in_return_value) == SLIM_JSCUSTOMVALUE_TYPE_EXCEPTION) {
		SLIM_ASSERT(in_return_value->u.Object != slim_nil);
		TJSThread_SetUserErrorObject(in_thread, (TJSObject)in_return_value->u.Object);
		return;
	}

	result = JSCustom_CustomValueToJSGlueValue(in_return_type, in_return_value, in_thread,
		slim_false /* not getter */, &value);
	if (result == SLIM_E_INVAL) {
		TJSThread_SetFatalError(in_thread);
		return;
	}
	if (result == SLIM_E_NOMEM) {
		TJSThread_SetMemoryError(in_thread);
		return;
	}

	SLIM_ASSERT(result == SLIM_E_OK);
	TJSThread_ReturnSet(in_thread, &value);
}

/*
 * Initializes the user data in the current stack frame
 */
static slim_bool
TJSProxyObject_InvokeCustomMethod_Init(TJSThread in_thread, TJSObject in_this,
	TJSObject in_function, TJSGlueRegArray *in_reg)
{
	TJSThread_SetFrameUserState(in_thread, SLIM_JSPROXYOBJECT_INVOKESTATE_CONVERTING_ARGV);
	TJSThread_SetFrameUserData(in_thread, 1, (slim_opaque)0);

	return slim_true;
}

/*
 * Converts each arguments to a reqired type, progressively
 *
 * It is necessary to convert progressively because TJSGlueRegArray_ToNumber() and
 * TJSGlueRegArray_ToString() require to execute JavaScript function which are set to Object.toString
 * and Object.valueOf.
 */
static slim_bool
TJSProxyObject_InvokeCustomMethod_ConvertArgv(TJSThread in_thread, TJSObject in_this,
	TJSObject in_function, TJSGlueRegArray *in_reg)
{
	slim_bool converted;
	slim_int i, argc;
	slim_pix method_pix;
	TJSClass *js_class;
	TJSProxyObjectClass *object_class;
	TJSCustomProperty_Method *method;
	TJSGlueValue value;

	js_class = TJSThread_JSClass(in_thread);
	object_class = TJSProxyObject_Class(js_class, in_this);

	i = (slim_int)TJSThread_FrameUserData(in_thread, 1);

	method_pix = (slim_pix)TJSCCodeObject_PreCheckData(js_class, in_function);
	SLIM_ASSERT(method_pix != slim_pix_nil);

	/* Converting arguments progressively */
	method = TJSCustomManager_LockItem(object_class->fCustomManager, method_pix);
	SLIM_ASSERT(method->fType == SLIM_JSCUSTOMPROPERTY_TYPE_METHOD);

	argc = method->fArgs;
	if (argc > TJSGlueRegArray_Length(in_reg)) {
		argc = TJSGlueRegArray_Length(in_reg);
	}

	for (; i < argc; i++) {
		TJSGlueRegArray_GetItem(in_reg, i, &value);
		if (TJSGlueValue_IsNull(&value) || TJSGlueValue_IsUndefined(&value)) {
			TJSThread_SetFrameUserData(in_thread, 1, (slim_opaque)i);
			continue;
		}
		switch (method->fArgType[i]) {
		case SLIM_JSCUSTOMVALUE_TYPE_INTEGER:
		case SLIM_JSCUSTOMVALUE_TYPE_DOUBLE:
			converted = TJSGlueRegArray_ToNumber(in_thread, in_reg, i, slim_nil);
			break;
		case SLIM_JSCUSTOMVALUE_TYPE_STRING:
			if (TJSGlueRegArray_ToString(in_thread, in_reg, i) != slim_nil) {
				converted = slim_true;
			} else {
				converted = slim_false;
			}
			break;
		default:
			converted = slim_true;
			break;
		}

		if (!converted) {
			break;
		}

		/*
		 * TJSThread_SetFrameUserData() must be called before converting next argument, in order to
		 * save the current index to the current stack frame. Because TJSGlueRegArray_ToNumber() and
		 * TJSGlueRegArray_ToString() may create and push a new stack frame, therefore, the current
		 * index may be saved the new stack frame if you save the current index outside the "for"
		 * statement.
		 */
		TJSThread_SetFrameUserData(in_thread, 1, (slim_opaque)i);
	}

	TJSCustomManager_UnlockItem(object_class->fCustomManager, method_pix);

	if (i < argc) {
		return slim_false;
	}

	SLIM_ASSERT(i == argc);
	TJSThread_SetFrameUserState(in_thread, SLIM_JSPROXYOBJECT_INVOKESTATE_INVOKING);

	return slim_true;
}

/*
 * Invokes a native C function
 */
static void
TJSProxyObject_InvokeCustomMethod_Invoke(TJSThread in_thread, TJSObject in_this,
	TJSObject in_function, TJSGlueRegArray *in_reg)
{
	slim_int argc, result;
	slim_pix object_pix, method_pix;
	slim_opaque custom_object, user_data;
	TJSClass *js_class;
	TJSProxyObjectClass *object_class;
	TJSCustomValue *argv, return_value;
	TJSCustomProperty_Method *method;
	TURLString feature;
	TWidget widget;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	slim_int policy;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	slim_bool ignore_featuretag, ignore_policy;

	js_class = TJSThread_JSClass(in_thread);
	object_class = TJSProxyObject_Class(js_class, in_this);

	if (!TJSProxyObject_UserData(js_class, in_this, &custom_object, &object_pix)) {
		TJSThread_SetFatalError(in_thread);
		return;
	}
	SLIM_ASSERT(object_pix != slim_pix_nil);

	user_data = TJSCustomManager_ObjectUserData(object_class->fCustomManager, object_pix);

	method_pix = (slim_pix)TJSCCodeObject_PreCheckData(js_class, in_function);
	SLIM_ASSERT(method_pix != slim_pix_nil);

	method = TJSCustomManager_LocateItem(object_class->fCustomManager, method_pix);
	argc = method->fArgs;
	feature = method->fFeature;
	ignore_featuretag = method->fFlag & SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	ignore_policy = method->fFlag & SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY;
	TJSCustomManager_UnlocateItem(object_class->fCustomManager, method_pix);

	if (argc > 0) {
		argv = slim_memory_alloc(sizeof(TJSCustomValue) * argc);
		if (argv == slim_nil) {
			TJSThread_SetMemoryError(in_thread);
			return;
		}
	} else {
		argv = slim_nil;
	}

	TJSCustomValue_Initialize(&return_value);

	if (!ignore_featuretag) {
		result = JSCustom_InvokeCustomMethod_CheckFeature(in_thread, object_class->fCustomManager, object_pix, method_pix);
		if (result != SLIM_E_OK) {
			JSCustom_ThrowSecurityException(in_thread, object_class->fCustomManager, object_pix);
			if (argv != slim_nil) {
				slim_memory_free(argv);
			}
			goto exit;
		}
	}

	method = TJSCustomManager_LockItem(object_class->fCustomManager, method_pix);
	SLIM_ASSERT(method->fType == SLIM_JSCUSTOMPROPERTY_TYPE_METHOD);

	widget = WidgetJS_Widget(in_thread);
	SLIM_ASSERT(widget != slim_nil);

	if (argv != slim_nil) {
		TJSProxyObject_BeginArgv(in_thread, in_reg, argc, method->fArgType, argv);
	}
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	if (!ignore_policy) {
		result = JSCustom_InvokeCustomMethod_CheckBONDI(in_thread, object_class->fCustomManager, object_pix, method_pix, argv, argc, &policy);

		if (result != SLIM_E_OK) {
			goto exit_1;
		} else if (policy != SLIM_WIDGET_SECURITYPOLICY_PERMISSION_ALLOW) {
			if (argv != slim_nil) {
				TJSProxyObject_EndArgv(in_thread, in_reg, argc, method->fArgType, argv);
				slim_memory_free(argv);
			}
			goto exit_0;
		}
	}

#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	result = (*method->fInvokeProc)(user_data, TWidget_InstanceID(widget), custom_object, (slim_opaque)in_thread, 
					argc, argv, &return_value);

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
exit_1:
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	if (argv != slim_nil) {
		TJSProxyObject_EndArgv(in_thread, in_reg, argc, method->fArgType, argv);
		slim_memory_free(argv);
	}

	switch (result) {
	case SLIM_E_OK:
		TJSProxyObject_ReturnSet(in_thread, in_this, in_function, in_reg, method->fReturnType,
			&return_value);
		break;
	case SLIM_E_WOULDBLOCK:
		TJSThread_WouldBlock(in_thread);
		break;
	case SLIM_E_INVAL:
		TJSThread_ReturnSetUndefined(in_thread);
		break;
	case SLIM_E_NOMEM:
		TJSThread_SetMemoryError(in_thread);
		break;
	default:
#ifdef SLIM_CONFIG_JS_DEBUG
		JSDebug_NotifyErrorMessage_NoMessage(in_thread, SLIM_JSERRMES_TYPEERROR);
#endif /* SLIM_CONFIG_JS_DEBUG */
		TJSThread_SetFatalError(in_thread);
		break;
	}

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
exit_0:
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	TJSCustomManager_UnlockItem(object_class->fCustomManager, method_pix);
exit:
	TJSCustomValue_Finalize(&return_value);
}

static slim_bool
TJSProxyObject_Instanceof(TJSThread in_thread, TJSObject in_obj)
{
	TJSClass *js_class;
	TJSObjectClass *object_class;

	js_class = TJSThread_JSClass(in_thread);
	SLIM_ASSERT(js_class != slim_nil);

	object_class = TJSObject_Class(js_class, in_obj);

	return (object_class->fID == SLIM_JSCUSTOM_OBJCLASS_JS_PROXY);
}

/*
 * Invokes a custom method
 *
 * We implement it as a state machine by using JavaScript stack frame user data mechanism.
 */
void
TJSProxyObject_InvokeCustomMethod(TJSThread in_thread, TJSObject in_this, TJSObject in_function,
	TJSGlueRegArray *in_reg)
{
	slim_int state;

	if (!TJSProxyObject_Instanceof(in_thread, in_this)) {
		TJSThread_SetTypeError(in_thread);
		return;
	}

	state = TJSThread_FrameUserState(in_thread);
	switch (state) {
	case SLIM_JSPROXYOBJECT_INVOKESTATE_INIT:
		if (!TJSProxyObject_InvokeCustomMethod_Init(in_thread, in_this, in_function, in_reg)) {
			break;
		}
		/* fall through */
	case SLIM_JSPROXYOBJECT_INVOKESTATE_CONVERTING_ARGV:
		if (!TJSProxyObject_InvokeCustomMethod_ConvertArgv(in_thread, in_this, in_function, in_reg)) {
			break;
		}
		/* fall through */
	case SLIM_JSPROXYOBJECT_INVOKESTATE_INVOKING:
		TJSProxyObject_InvokeCustomMethod_Invoke(in_thread, in_this, in_function, in_reg);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

/*
 * Invokes a pending operation
 *
 * We implement it as a state machine by using JavaScript stack frame user data mechanism.
 */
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
		TJSProxyObject_ReturnSet(in_thread, in_this, in_function, in_reg, TJSCustomValue_Type(&value),
			&value);
		break;
	case SLIM_E_WOULDBLOCK:
		TJSThread_WouldBlock(in_thread);
		break;
	case SLIM_E_INVAL:
		TJSThread_ReturnSetUndefined(in_thread);
		break;
	case SLIM_E_NOMEM:
		TJSThread_SetMemoryError(in_thread);
		break;
	default:
		TJSThread_SetFatalError(in_thread);
		break;
	}

	TJSCustomValue_Finalize(&value);
}

void
JSProxyObject_Initialize(TJSProxyObjectClass *in_class, TBrowser *in_browser, TJSCustomManager *in_manager)
{
	/* for safety */
	slim_memset(in_class, 0, sizeof(TJSProxyObjectClass));

	in_class->fBase.fID = SLIM_JSCUSTOM_OBJCLASS_JS_PROXY;
	in_class->fBase.fNameProc = TJSProxyObject_NameProc;
	in_class->fBase.fTypeofProc = TJSObject_TypeofProc;
	in_class->fBase.fGet = TJSProxyObject_Get;
	in_class->fBase.fPut = TJSProxyObject_Put;
	in_class->fBase.fCanPut = TJSProxyObject_CanPut;
	in_class->fBase.fHasProperty = TJSProxyObject_HasProperty;
	in_class->fBase.fDelete = TJSObject_Delete;
	in_class->fBase.fDefaultValue = TJSObject_DefaultValue;
	/* in_class->fBase.fFirstEnumObject = slim_nil; */
	in_class->fBase.fEnumerate = TJSObject_Enumerate;
	in_class->fBase.fFinalize = TJSProxyObject_Finalize;
	/* in_class->fBase.fConstruct = slim_nil; */
	/* in_class->fBase.fCall = slim_nil; */
	/* in_class->fBase.fHasInstance = slim_nil; */
	/* in_class->fBase.fGCCount = slim_nil; */
	/* in_class->fBase.fGCMark = slim_nil; */
	/* in_class->fBase.fApplyOperator = slim_nil; */
	/* in_class->fBase.fPeekDirectAccessor = slim_nil; */
	/* in_class->fBase.fIsUndetectable = slim_nil; */
	/* in_class->fBase.fParentClass = slim_nil; */

	in_class->fMethodCCodeInfo.fFuncName = SLIM_T("");	/* dummy */
	in_class->fMethodCCodeInfo.fCCodeProc = TJSProxyObject_InvokeCustomMethod;
	in_class->fMethodCCodeInfo.fArgc = 0;	/**< @todo length */
	in_class->fMethodCCodeInfo.fPreCheckProc = slim_nil;

	in_class->fAsyncPendingCCodeInfo.fFuncName = SLIM_T("");	/* dummy */
	in_class->fAsyncPendingCCodeInfo.fCCodeProc = TJSProxyObject_InvokeAsyncPending;
	in_class->fAsyncPendingCCodeInfo.fArgc = 0;	/**< @todo length */
	in_class->fAsyncPendingCCodeInfo.fPreCheckProc = slim_nil;

	in_class->fInterface.fSize = sizeof(TJSProxyInterface);
	in_class->fInterface.fVersion = 1;	/**< @todo */
	in_class->fInterface.fCreateStringProc = JSProxy_CreateString;
	in_class->fInterface.fReleaseStringProc = JSProxy_ReleaseString;
	in_class->fInterface.fCreateObjectProc = JSProxy_CreateObject;
	in_class->fInterface.fReleaseObjectProc = JSProxy_ReleaseObject;

	in_class->fCustomManager = in_manager;
}

void
JSProxyObject_Finalize(TJSProxyObjectClass *in_class)
{
}

slim_opaque
TJSProxyObject_CustomObject(TJSClass *in_class, TJSObject in_object)
{
	TJSGlueValue value;

	TJSObject_Value(in_class, in_object, &value);

	return value.uUserData.fUserData;
}

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_JS_CUSTOM */

#else
typedef slim_int avoid_compile_error2;
#endif /* !SLIM_CONFIG_LOOM */
