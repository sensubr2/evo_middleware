/*
	slim_jscustom_system.c
	Copyright(c) 2008-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_SYSTEM
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>

#define SLIM_JSCUSTOM_SYSTEM_METHODS	2

#define SLIM_WIDGET_FEATURE_SYSTEM SLIM_T("http://access-company.com/nfw/api/1.0/system");
#define SLIM_WIDGET_FEATURE_SYSTEM_GETPROPERTY SLIM_T("http://access-company.com/nfw/api/1.0/system.getProperty");
#define SLIM_WIDGET_FEATURE_SYSTEM_SETPROPERTY SLIM_T("http://access-company.com/nfw/api/1.0/system.setProperty");

static slim_int
JSCustom_System_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
					slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	*out_object = (slim_opaque)0;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_System_New",
		"InstanceID (%08X), JavaScript Object (%08X)", in_instance_id, in_js_object);

	return SLIM_E_OK;
}

static void
JSCustom_System_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_System_Delete", "Custom Object (%08X)", in_object);
}

static slim_int
JSCustom_System_getProperty(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_char *name, *value;
	slim_int type, result, len, len2;

	SLIM_ASSERT(in_argc == 1);

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_System_getProperty",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_STRING) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("JSCustom_System_getProperty",
			"in_argv[0] must be STRING");
		TJSCustomValue_SetUndefined(out_result);
		return SLIM_E_OK;
	}

	name = TJSCustomValue_String(&in_argv[0]);
	SLIM_ASSERT(name != slim_nil);

	result = slimJSCustomSystemObjectGetPropertyPeer(in_user_data, in_instance_id, name, slim_nil, &len);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("JSCustom_System_getProperty",
			"slimJSCustomSystemObjectGetPropertyPeer() failed");
		TJSCustomValue_SetUndefined(out_result);
		return SLIM_E_OK;
	}

	value = slim_memory_alloc(sizeof(slim_char) * (len + 1));
	if (value == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_System_getProperty",
			"Insufficient memory");
		return SLIM_E_NOMEM;
	}

	result = slimJSCustomSystemObjectGetPropertyPeer(in_user_data, in_instance_id, name, value, &len2);
	if (result == SLIM_E_OK) {
		value[len] = SLIM_C('\0');
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_System_getProperty", "%s => %s", name, value);
		TJSCustomValue_SetAllocString(out_result, value);
	} else {
		slim_memory_free(value);
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_System_getProperty", "Not found (%s)", name);
		TJSCustomValue_SetUndefined(out_result);
	}

	return SLIM_E_OK;
}

static slim_int
JSCustom_System_setProperty(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_char *name, *value;
	slim_int type, result, len;

	SLIM_ASSERT(in_argc == 2);

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_System_setProperty",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_STRING) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("JSCustom_System_setProperty",
			"in_argv[0] must be STRING");
		TJSCustomValue_SetBoolean(out_result, slim_false);
		return SLIM_E_OK;
	}

	type = TJSCustomValue_Type(&in_argv[1]);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_STRING) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("JSCustom_System_setProperty",
			"in_argv[1] must be STRING");
		TJSCustomValue_SetBoolean(out_result, slim_false);
		return SLIM_E_OK;
	}

	name = TJSCustomValue_String(&in_argv[0]);
	SLIM_ASSERT(name != slim_nil);

	value = TJSCustomValue_String(&in_argv[1]);
	SLIM_ASSERT(value != slim_nil);

	len = slim_strlen(value);

	result = slimJSCustomSystemObjectSetPropertyPeer(in_user_data, in_instance_id, name, value, len);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN2("JSCustom_System_setProperty",
			"slimJSCustomSystemObjectSetPropertyPeer() failed, %s => %s", name, value);
		TJSCustomValue_SetBoolean(out_result, slim_false);
		return SLIM_E_OK;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_System_setProperty", "%s => %s", name, value);
	TJSCustomValue_SetBoolean(out_result, slim_true);
	return SLIM_E_OK;
}

slim_bool
JSCustom_System_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	slim_int result;
	TJSCustomObjectInfo object_info;
	TJSCustomMethodInfo method_list[SLIM_JSCUSTOM_SYSTEM_METHODS];

	slim_memset(method_list, 0, sizeof(TJSCustomMethodInfo) * SLIM_JSCUSTOM_SYSTEM_METHODS);
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

	method_list[0].fName = SLIM_T("getProperty");
	method_list[0].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[0].fArgs = 1;
	method_list[0].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[0].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[0].fInvokeProc = JSCustom_System_getProperty;
	method_list[0].fFeature = SLIM_WIDGET_FEATURE_SYSTEM_GETPROPERTY;

	method_list[1].fName = SLIM_T("setProperty");
	method_list[1].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[1].fArgs = 2;
	method_list[1].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[1].fArgType[1] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[1].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN;
	method_list[1].fInvokeProc = JSCustom_System_setProperty;
	method_list[1].fFeature = SLIM_WIDGET_FEATURE_SYSTEM_SETPROPERTY;

	object_info.fName = SLIM_T("System");
	object_info.fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	object_info.fReferableFromGlobal = slim_true;
	object_info.fNewProc = JSCustom_System_New;
	object_info.fDeleteProc = JSCustom_System_Delete;
	object_info.fMethods = SLIM_JSCUSTOM_SYSTEM_METHODS;
	object_info.fMethodList = method_list;
	object_info.fAttributes = 0;
	object_info.fAttributeList = slim_nil;
	object_info.fUserData = in_user_data;
	object_info.fFeature = SLIM_WIDGET_FEATURE_SYSTEM;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_T("widget.system"), &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_System_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("JSCustom_System_Register", "widget.system is registered");
	return slim_true;
}

#endif /* SLIM_CONFIG_USE_JS_CUSTOM_SYSTEM */
