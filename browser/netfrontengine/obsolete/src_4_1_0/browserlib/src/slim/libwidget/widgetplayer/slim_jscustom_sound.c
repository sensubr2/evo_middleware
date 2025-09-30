/*
	slim_jscustom_sound.c
	Copyright(c) 2008-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_SOUND
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>

#define SLIM_JSCUSTOM_SOUND_ATTRIBUTES	2

#define SLIM_WIDGET_FEATURE_SOUND SLIM_T("http://access-company.com/nfw/api/1.0/sound");
#define SLIM_WIDGET_FEATURE_SOUND_MUTED SLIM_T("http://access-company.com/nfw/api/1.0/sound.muted");
#define SLIM_WIDGET_FEATURE_SOUND_VOLUME SLIM_T("http://access-company.com/nfw/api/1.0/sound.volume");

static slim_int
JSCustom_Sound_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
				   slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	*out_object = (slim_opaque)0;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Sound_New",
		"InstanceID (%08X), JavaScript Object (%08X)", in_instance_id, in_js_object);

	return SLIM_E_OK;
}

static void
JSCustom_Sound_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_Sound_Delete", "Custom Object (%08X)", in_object);
}

static slim_int
JSCustom_Sound_muted_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	slim_bool muted;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Sound_muted_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	muted = slimJSCustomSoundObjectMutedPeer(in_user_data, in_instance_id);
	TJSCustomValue_SetBoolean(out_value, muted);

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_Sound_muted_Getter", "Muted (%d)", muted);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Sound_volume_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	slim_bool available;
	slim_int volume;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Sound_volume_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	available = slimJSCustomSoundObjectVolumePeer(in_user_data, in_instance_id, &volume);
	if (available) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_Sound_volume_Getter", "Volume (%d)", volume);
		TJSCustomValue_SetInteger(out_value, volume);
	} else {
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("JSCustom_Sound_volume_Getter", "Not available");
		TJSCustomValue_SetUndefined(out_value);
	}

	return SLIM_E_OK;
}

slim_bool
JSCustom_Sound_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	slim_int result;
	TJSCustomObjectInfo object_info;
	TJSCustomAttributeInfo attr_list[SLIM_JSCUSTOM_SOUND_ATTRIBUTES];

	slim_memset(attr_list, 0, sizeof(TJSCustomAttributeInfo) * SLIM_JSCUSTOM_SOUND_ATTRIBUTES);
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

	attr_list[0].fName = SLIM_T("muted");
	attr_list[0].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[0].fValueType = SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN;
	attr_list[0].fGetterProc = JSCustom_Sound_muted_Getter;
	attr_list[0].fSetterProc = slim_nil;
	attr_list[0].fFeature = SLIM_WIDGET_FEATURE_SOUND_MUTED;

	attr_list[1].fName = SLIM_T("volume");
	attr_list[1].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[1].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[1].fGetterProc = JSCustom_Sound_volume_Getter;
	attr_list[1].fSetterProc = slim_nil;
	attr_list[1].fFeature = SLIM_WIDGET_FEATURE_SOUND_VOLUME;

	object_info.fName = SLIM_T("Sound");
	object_info.fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	object_info.fReferableFromGlobal = slim_true;
	object_info.fNewProc = JSCustom_Sound_New;
	object_info.fDeleteProc = JSCustom_Sound_Delete;
	object_info.fMethods = 0;
	object_info.fMethodList = slim_nil;
	object_info.fAttributes = SLIM_JSCUSTOM_SOUND_ATTRIBUTES;
	object_info.fAttributeList = attr_list;
	object_info.fUserData = in_user_data;
	object_info.fFeature = SLIM_WIDGET_FEATURE_SOUND;

	result =  TJSCustomManager_RegisterProperty(in_manager, SLIM_T("widget.system.sound"), &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Sound_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("JSCustom_Sound_Register", "widget.system.sound is registered");
	return slim_true;
}

#endif /* SLIM_CONFIG_USE_JS_CUSTOM_SOUND */
