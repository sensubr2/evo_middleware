/*
	slim_jil_accelerometerinfo.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_JIL_ACCELEROMETERINFO
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>
#include <slim/widget/widgetplayer/jil/jil.h>
#include <slim/private/widget/widgetplayer/jil/jil.h>

#define SLIM_JIL_ACCELEROMETERINFO_METHODS 0
#define SLIM_JIL_ACCELEROMETERINFO_ATTRIBUTES 3

#define SLIM_JIL_ACCELEROMETERINFO_PROPERTY_PATH SLIM_T("Widget.Device.DeviceStateInfo.AccelerometerInfo")
#define SLIM_JIL_ACCELEROMETERINFO_NAME SLIM_T("AccelerometerInfo")

#define SLIM_JIL_ACCELEROMETERINFO_ATTRIBUTE_XAXIS SLIM_T("xAxis")
#define SLIM_JIL_ACCELEROMETERINFO_ATTRIBUTE_YAXIS SLIM_T("yAxis")
#define SLIM_JIL_ACCELEROMETERINFO_ATTRIBUTE_ZAXIS SLIM_T("zAxis")

#define SLIM_JIL_FEATURE_ACCELEROMETERINFO SLIM_T("http://jil.org/jil/api/1.1/accelerometerinfo")
#define SLIM_JIL_FEATURE_ACCELEROMETERINFO_XAXIS SLIM_T("http://jil.org/jil/api/1.1/accelerometerinfo.xAxis")
#define SLIM_JIL_FEATURE_ACCELEROMETERINFO_YAXIS SLIM_T("http://jil.org/jil/api/1.1/accelerometerinfo.yAxis")
#define SLIM_JIL_FEATURE_ACCELEROMETERINFO_ZAXIS SLIM_T("http://jil.org/jil/api/1.1/accelerometerinfo.zAxis")

static slim_int
Jil_AccelerometerInfo_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
					slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_AccelerometerInfo_New", "InstanceID (%08X), JavaScript Object (%08X)", in_instance_id, in_js_object);
	*out_object = slim_nil;
	return SLIM_E_OK;
}

static void
Jil_AccelerometerInfo_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Jil_AccelerometerInfo_Delete", "Custom Object (%08X)", in_object);
}

static slim_int
Jil_AccelerometerInfo_xAxis_Getter(slim_opaque in_user_data, slim_opaque in_instance_id,
					slim_opaque in_object, slim_opaque in_thread, TJSCustomValue *out_value)
{
	slim_double x_axis;
	slim_int result;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_AccelerometerInfo_xAxis_Getter", "InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	result = slimJilAccelerometerInfoObjectxAxisPeer(in_user_data, in_instance_id, &x_axis);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilAccelerometerInfoObjectxAxisPeer", "Failed");
		return result;
	}

	TJSCustomValue_SetDouble(out_value, x_axis);

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Jil_AccelerometerInfo_xAxis_Getter", "xAxis (%f)", x_axis);

	return SLIM_E_OK;
}

static slim_int
Jil_AccelerometerInfo_yAxis_Getter(slim_opaque in_user_data, slim_opaque in_instance_id,
					slim_opaque in_object, slim_opaque in_thread, TJSCustomValue *out_value)
{
	slim_double y_axis;
	slim_int result;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_AccelerometerInfo_yAxis_Getter", "InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	result = slimJilAccelerometerInfoObjectyAxisPeer(in_user_data, in_instance_id, &y_axis);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilAccelerometerInfoObjectyAxisPeer", "Failed");
		return result;
	}

	TJSCustomValue_SetDouble(out_value, y_axis);

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Jil_AccelerometerInfo_yAxis_Getter", "yAxis (%f)", y_axis);

	return SLIM_E_OK;
}

static slim_int
Jil_AccelerometerInfo_zAxis_Getter(slim_opaque in_user_data, slim_opaque in_instance_id,
					slim_opaque in_object, slim_opaque in_thread, TJSCustomValue *out_value)
{
	slim_double z_axis;
	slim_int result;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_AccelerometerInfo_zAxis_Getter", "InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	result = slimJilAccelerometerInfoObjectzAxisPeer(in_user_data, in_instance_id, &z_axis);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilAccelerometerInfoObjectzAxisPeer", "Failed");
		return result;
	}

	TJSCustomValue_SetDouble(out_value, z_axis);

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Jil_AccelerometerInfo_zAxis_Getter", "zAxis (%f)", z_axis);

	return SLIM_E_OK;
}

slim_bool
Jil_AccelerometerInfo_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	slim_int result;
	TJSCustomObjectInfo object_info;
	TJSCustomAttributeInfo attr_list[SLIM_JIL_ACCELEROMETERINFO_ATTRIBUTES];

	slim_memset(attr_list, 0, sizeof(TJSCustomAttributeInfo) * SLIM_JIL_ACCELEROMETERINFO_ATTRIBUTES);
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

	attr_list[0].fName = SLIM_JIL_ACCELEROMETERINFO_ATTRIBUTE_XAXIS;
	attr_list[0].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[0].fValueType = SLIM_JSCUSTOMVALUE_TYPE_DOUBLE;
	attr_list[0].fGetterProc = Jil_AccelerometerInfo_xAxis_Getter;
	attr_list[0].fSetterProc = slim_nil;
	attr_list[0].fFeature = SLIM_JIL_FEATURE_ACCELEROMETERINFO_XAXIS;

	attr_list[1].fName = SLIM_JIL_ACCELEROMETERINFO_ATTRIBUTE_YAXIS;
	attr_list[1].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[1].fValueType = SLIM_JSCUSTOMVALUE_TYPE_DOUBLE;
	attr_list[1].fGetterProc = Jil_AccelerometerInfo_yAxis_Getter;
	attr_list[1].fSetterProc = slim_nil;
	attr_list[1].fFeature = SLIM_JIL_FEATURE_ACCELEROMETERINFO_YAXIS;

	attr_list[2].fName = SLIM_JIL_ACCELEROMETERINFO_ATTRIBUTE_ZAXIS;
	attr_list[2].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[2].fValueType = SLIM_JSCUSTOMVALUE_TYPE_DOUBLE;
	attr_list[2].fGetterProc = Jil_AccelerometerInfo_zAxis_Getter;
	attr_list[2].fSetterProc = slim_nil;
	attr_list[2].fFeature = SLIM_JIL_FEATURE_ACCELEROMETERINFO_ZAXIS;

#ifdef SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE
	object_info.fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
#endif /* SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE */
	object_info.fName = SLIM_JIL_ACCELEROMETERINFO_NAME;
	object_info.fReferableFromGlobal = slim_true;
	object_info.fNewProc = Jil_AccelerometerInfo_New;
	object_info.fDeleteProc = Jil_AccelerometerInfo_Delete;
	object_info.fMethods = SLIM_JIL_ACCELEROMETERINFO_METHODS;
	object_info.fMethodList = slim_nil;
	object_info.fAttributes = SLIM_JIL_ACCELEROMETERINFO_ATTRIBUTES;
	object_info.fAttributeList = attr_list;
	object_info.fUserData = in_user_data;
	object_info.fFeature = SLIM_JIL_FEATURE_ACCELEROMETERINFO;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_JIL_ACCELEROMETERINFO_PROPERTY_PATH, &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_AccelerometerInfo_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("Jil_AccelerometerInfo_Register", "widget.device.devicestateinfo.accelerometerinfo");
	return slim_true;
}

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_JIL_ACCELEROMETERINFO */
