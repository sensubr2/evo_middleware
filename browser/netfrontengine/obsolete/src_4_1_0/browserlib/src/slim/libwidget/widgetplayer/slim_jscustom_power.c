/*
	slim_jscustom_power.c
	Copyright(c) 2008-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_POWER
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>

#define SLIM_JSCUSTOM_POWER_ATTRIBUTES	2

#define SLIM_WIDGET_FEATURE_POWER SLIM_T("http://access-company.com/nfw/api/1.0/power");
#define SLIM_WIDGET_FEATURE_POWER_CHARGING SLIM_T("http://access-company.com/nfw/api/1.0/power.charging");
#define SLIM_WIDGET_FEATURE_POWER_REMAINING SLIM_T("http://access-company.com/nfw/api/1.0/power.remaining");

static slim_int
JSCustom_Power_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
				   slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	*out_object = (slim_opaque)0;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Power_New",
		"InstanceID (%08X), JavaScript Object (%08X)", in_instance_id, in_js_object);

	return SLIM_E_OK;
}

static void
JSCustom_Power_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_Power_Delete", "Custom Object (%08X)", in_object);
}

static slim_int
JSCustom_Power_charging_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	slim_bool charging;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Power_charging_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	charging = slimJSCustomPowerObjectChargingPeer(in_user_data, in_instance_id);
	TJSCustomValue_SetBoolean(out_value, charging);

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_Power_charging_Getter",
		"Charging (%d)", charging);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Power_remaining_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	slim_bool has_battery;
	slim_int remaining;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Power_remaining_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	has_battery = slimJSCustomPowerObjectRemainingPeer(in_user_data, in_instance_id, &remaining);
	if (has_battery) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_Power_remaining_Getter", "Remaining (%d)",
			remaining);
		TJSCustomValue_SetInteger(out_value, remaining);
	} else {
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("JSCustom_Power_remaining_Getter", "No Battery");
		TJSCustomValue_SetUndefined(out_value);
	}

	return SLIM_E_OK;
}

slim_bool
JSCustom_Power_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	slim_int result;
	TJSCustomObjectInfo object_info;
	TJSCustomAttributeInfo attr_list[SLIM_JSCUSTOM_POWER_ATTRIBUTES];

	slim_memset(attr_list, 0, sizeof(TJSCustomAttributeInfo) * SLIM_JSCUSTOM_POWER_ATTRIBUTES);
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

	attr_list[0].fName = SLIM_T("charging");
	attr_list[0].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[0].fValueType = SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN;
	attr_list[0].fGetterProc = JSCustom_Power_charging_Getter;
	attr_list[0].fSetterProc = slim_nil;
	attr_list[0].fFeature = SLIM_WIDGET_FEATURE_POWER_CHARGING;

	attr_list[1].fName = SLIM_T("remaining");
	attr_list[1].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[1].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[1].fGetterProc = JSCustom_Power_remaining_Getter;
	attr_list[1].fSetterProc = slim_nil;
	attr_list[1].fFeature = SLIM_WIDGET_FEATURE_POWER_REMAINING;

	object_info.fName = SLIM_T("Power");
	object_info.fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	object_info.fReferableFromGlobal = slim_true;
	object_info.fNewProc = JSCustom_Power_New;
	object_info.fDeleteProc = JSCustom_Power_Delete;
	object_info.fMethods = 0;
	object_info.fMethodList = slim_nil;
	object_info.fAttributes = SLIM_JSCUSTOM_POWER_ATTRIBUTES;
	object_info.fAttributeList = attr_list;
	object_info.fUserData = in_user_data;
	object_info.fFeature = SLIM_WIDGET_FEATURE_POWER;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_T("widget.system.power"), &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Power_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("JSCustom_Power_Register", "widget.system.power is registered");
	return slim_true;
}

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_JS_CUSTOM_POWER */
