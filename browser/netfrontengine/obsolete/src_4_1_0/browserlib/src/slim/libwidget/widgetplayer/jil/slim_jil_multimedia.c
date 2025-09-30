/*
	slim_jil_multimedia.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_JIL_MULTIMEDIA
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/jil/jil.h>

#define JIL_MULTIMEDIA_METHODS 2
#define JIL_MULTIMEDIA_ATTRIBUTES 1

#define JIL_MULTIMEDIA_OBJECT_PROPERTY_PATH SLIM_T("Widget.Multimedia")
#define JIL_MULTIMEDIA_OBJECT_NAME SLIM_T("JILMultimedia")

#define SLIM_JIL_FEATURE_MULTIMEDIA SLIM_T("http://jil.org/jil/api/1.1/multimedia")
#define SLIM_JIL_FEATURE_MULTIMEDIA_GETVOLUME SLIM_T("http://jil.org/jil/api/1.1/multimedia.getVolume")
#define SLIM_JIL_FEATURE_MULTIMEDIA_STOPALL SLIM_T("http://jil.org/jil/api/1.1/multimedia.stopAll")
#define SLIM_JIL_FEATURE_MULTIMEDIA_ISAUDIOPLAYING SLIM_T("http://jil.org/jil/api/1.1/multimedia.isAudioPlaying")

static slim_int
Jil_Multimedia_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object, 
	slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	*out_object = slim_nil;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_Multimedia_New", "InstanceID (%08X), JavaScript Object (%08X)", 
		in_instance_id, in_js_object);

	return SLIM_E_OK;
}

static void
Jil_Multimedia_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Jil_Multimedia_Delete", "Custom Object (%08X)", in_object);
}

static slim_int
Jil_Multimedia_getVolume(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_int volume, result;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_Multimedia_getVolume", "InstanceID (%08X), Custom Object (%08X)", 
		in_instance_id, in_object);

	TJSCustomValue_SetUndefined(out_result);

	result = slimJilMultimediaObjectGetVolumePeer(in_user_data, in_instance_id, &volume);
	if (result != SLIM_E_OK) {
		if (result == SLIM_PEER_E_DENY) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Multimedia_getVolume", "Result SLIM_PEER_E_DENY");
			return SLIM_E_OK;
		}
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilMultimediaObjectGetVolumePeer", "Failed");
		return result;
	}

	TJSCustomValue_SetInteger(out_result, volume);

	return SLIM_E_OK;
}

static slim_int
Jil_Multimedia_stopAll(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_Multimedia_stopAll", "InstanceID (%08X), Custom Object (%08X)", 
		in_instance_id, in_object);

	TJSCustomValue_SetUndefined(out_result);

	slimJilMultimediaObjectStopAllPeer(in_user_data, in_instance_id);

	return SLIM_E_OK;
}

static slim_int
Jil_Multimedia_isAudioPlaying_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object, 
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	slim_int result;
	slim_bool isplaying;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_Multimedia_isAudioPlaying_Getter", "InstanceID (%08X), Custom Object (%08X)", 
		in_instance_id, in_object);

	TJSCustomValue_SetUndefined(out_value);

	result = slimJilMultimediaObjectIsAudioPlayingPeer(in_user_data, in_instance_id, &isplaying);
	if (result != SLIM_E_OK) {
		if (result == SLIM_PEER_E_DENY) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("slimJilMultimediaObjectIsAudioPlayingPeer", "Result SLIM_PEER_E_DENY");
			return SLIM_E_OK;
		}
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilMultimediaObjectIsAudioPlayingPeer", "Failed");
		return result;
	}

	TJSCustomValue_SetBoolean(out_value, isplaying);

	return SLIM_E_OK;
}

slim_bool
Jil_Multimedia_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	slim_int result;
	TJSCustomObjectInfo object_info;
	TJSCustomMethodInfo method_list[JIL_MULTIMEDIA_METHODS];
	TJSCustomAttributeInfo attr_list[JIL_MULTIMEDIA_ATTRIBUTES];

	slim_memset(method_list, 0, sizeof(TJSCustomMethodInfo) * JIL_MULTIMEDIA_METHODS);
	slim_memset(attr_list, 0, sizeof(TJSCustomAttributeInfo) * JIL_MULTIMEDIA_ATTRIBUTES);
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

	method_list[0].fName = SLIM_T("getVolume");
	method_list[0].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[0].fArgs = 0;
	method_list[0].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	method_list[0].fInvokeProc = Jil_Multimedia_getVolume;
	method_list[0].fFeature = SLIM_JIL_FEATURE_MULTIMEDIA_GETVOLUME;

	method_list[1].fName = SLIM_T("stopAll");
	method_list[1].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[1].fArgs = 0;
	method_list[1].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[1].fInvokeProc = Jil_Multimedia_stopAll;
	method_list[1].fFeature = SLIM_JIL_FEATURE_MULTIMEDIA_STOPALL;

	attr_list[0].fName = SLIM_T("isAudioPlaying");
	attr_list[0].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[0].fValueType = SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN;
	attr_list[0].fGetterProc = Jil_Multimedia_isAudioPlaying_Getter;
	attr_list[0].fSetterProc = slim_nil;
	attr_list[0].fFeature = SLIM_JIL_FEATURE_MULTIMEDIA_ISAUDIOPLAYING;

#ifdef SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE
	object_info.fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
#endif /* SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE */
	object_info.fName = JIL_MULTIMEDIA_OBJECT_NAME;
	object_info.fReferableFromGlobal = slim_true;
	object_info.fNewProc = Jil_Multimedia_New;
	object_info.fDeleteProc = Jil_Multimedia_Delete;
	object_info.fMethods = JIL_MULTIMEDIA_METHODS;
	object_info.fMethodList = method_list;
	object_info.fAttributes = JIL_MULTIMEDIA_ATTRIBUTES;
	object_info.fAttributeList = attr_list;
	object_info.fUserData = in_user_data;
	object_info.fFeature = SLIM_JIL_FEATURE_MULTIMEDIA;

	result = TJSCustomManager_RegisterProperty(in_manager, JIL_MULTIMEDIA_OBJECT_PROPERTY_PATH, &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Multimedia_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("Jil_Multimedia_Register", "Widget.Multimedia.Multimedia is registered");
	return slim_true;
}

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_JIL_MULTIMEDIA */

