/*
	slim_jil_radioinfo.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_JIL_RADIOINFO
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>
#include <slim/widget/widgetplayer/jil/jil.h>
#include <slim/private/widget/widgetplayer/jil/jil.h>

#define SLIM_JIL_RADIOINFO_METHODS 0
#define SLIM_JIL_RADIOINFO_ATTRIBUTES 2

#define SLIM_JIL_RADIOINFO_OBJECT_PROPERTY_PATH SLIM_T("Widget.Device.RadioInfo")
#define SLIM_JIL_RADIOINFO_OBJECT_NAME SLIM_T("JILRadioInfo")

#define SLIM_JIL_RADIOINFO_ATTRIBUTE_ISRADIOENABLED SLIM_T("isRadioEnabled")
#define SLIM_JIL_RADIOINFO_ATTRIBUTE_ISROAMING SLIM_T("isRoaming")

#define SLIM_JIL_FEATURE_RADIOINFO SLIM_T("http://jil.org/jil/api/1.1.1/radioinfo")
#define SLIM_JIL_FEATURE_RADIOINFO_ISRADIOENABLED SLIM_T("http://jil.org/jil/api/1.1.1/radioinfo.isRadioEnabled")
#define SLIM_JIL_FEATURE_RADIOINFO_ISROAMING SLIM_T("http://jil.org/jil/api/1.1.1/radioinfo.isRoaming")

static slim_int
Jil_RadioInfo_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
	slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	*out_object = slim_nil;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_RadioInfo_New",
		"InstanceID (%08X), JavaScript Object (%08X)", in_instance_id, in_js_object);

	return SLIM_E_OK;
}

static void
Jil_RadioInfo_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Jil_RadioInfo_Delete", "Custom Object (%08X)", in_object);
}

static slim_int
Jil_RadioInfo_IsRadioEnabled_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object, slim_opaque in_thread, TJSCustomValue *out_value)
{
	slim_bool is_radio_enabled;
	slim_int result;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_RadioInfo_isRadioEnabled_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	result = slimJilRadioInfoObjectIsRadioEnabledPeer(in_user_data, in_instance_id, &is_radio_enabled);
	if (result != SLIM_E_OK) {
		SLIM_ASSERT(result == SLIM_E_GENERIC);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilRadioInfoObjectIsRadioEnabledPeer", "Failed");
		return SLIM_E_GENERIC;
	}

	TJSCustomValue_SetBoolean(out_value, is_radio_enabled);
	return SLIM_E_OK;
}

static slim_int
Jil_RadioInfo_IsRoaming_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object, slim_opaque in_thread, TJSCustomValue *out_value)
{
	slim_bool is_roaming;
	slim_int result;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_RadioInfo_isRoaming_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	result = slimJilRadioInfoObjectIsRoamingPeer(in_user_data, in_instance_id, &is_roaming);
	if (result != SLIM_E_OK) {
		SLIM_ASSERT(result == SLIM_E_GENERIC);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilRadioInfoObjectIsRoamingPeer", "Failed");
		return SLIM_E_GENERIC;
	}

	TJSCustomValue_SetBoolean(out_value, is_roaming);
	return SLIM_E_OK;

}

slim_bool
Jil_RadioInfo_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	slim_int result;
	TJSCustomObjectInfo object_info;
	TJSCustomAttributeInfo attr_list[SLIM_JIL_RADIOINFO_ATTRIBUTES];
	
	slim_memset(attr_list, 0, sizeof(TJSCustomAttributeInfo) * SLIM_JIL_RADIOINFO_ATTRIBUTES);
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));
	
	attr_list[0].fName = SLIM_JIL_RADIOINFO_ATTRIBUTE_ISRADIOENABLED;
	attr_list[0].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[0].fValueType = SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN;
	attr_list[0].fGetterProc = Jil_RadioInfo_IsRadioEnabled_Getter;
	attr_list[0].fSetterProc = slim_nil;
	attr_list[0].fFeature = SLIM_JIL_FEATURE_RADIOINFO_ISRADIOENABLED;

	attr_list[1].fName = SLIM_JIL_RADIOINFO_ATTRIBUTE_ISROAMING;
	attr_list[1].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[1].fValueType = SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN;
	attr_list[1].fGetterProc = Jil_RadioInfo_IsRoaming_Getter;
	attr_list[1].fSetterProc = slim_nil;
	attr_list[1].fFeature = SLIM_JIL_FEATURE_RADIOINFO_ISROAMING;

#ifdef SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE
	object_info.fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
#endif /* SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE */
	object_info.fName = SLIM_JIL_RADIOINFO_OBJECT_NAME;
	object_info.fReferableFromGlobal = slim_true;
	object_info.fNewProc = Jil_RadioInfo_New;
	object_info.fDeleteProc = Jil_RadioInfo_Delete;
	object_info.fMethods = SLIM_JIL_RADIOINFO_METHODS;
	object_info.fMethodList = slim_nil;
	object_info.fAttributes = SLIM_JIL_RADIOINFO_ATTRIBUTES;
	object_info.fAttributeList = attr_list;
	object_info.fUserData = in_user_data;
	object_info.fFeature = SLIM_JIL_FEATURE_RADIOINFO;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_JIL_RADIOINFO_OBJECT_PROPERTY_PATH, &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_RadioInfo_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("Jil_RadioInfo_Register", "Widget.Device.RadioInfo is registered");
	return slim_true;
}

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_JIL_RADIOINFO */

