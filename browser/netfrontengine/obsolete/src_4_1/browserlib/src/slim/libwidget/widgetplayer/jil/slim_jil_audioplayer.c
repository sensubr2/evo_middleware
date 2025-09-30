/*
	slim_jil_audioplayer.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_JIL_AUDIOPLAYER
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/jil/jil.h>

#define JIL_AUDIOPLAYER_METHODS 5
#define JIL_AUDIOPLAYER_ATTRIBUTES 0

#define JIL_AUDIOPLAYER_OBJECT_PROPERTY_PATH SLIM_T("Widget.Multimedia.AudioPlayer")
#define JIL_AUDIOPLAYER_OBJECT_NAME SLIM_T("JILAudioPlayer")

#define SLIM_JIL_AUDIOPLAYER_STATE_OPENED      SLIM_T("opened")
#define SLIM_JIL_AUDIOPLAYER_STATE_PLAYING     SLIM_T("playing")
#define SLIM_JIL_AUDIOPLAYER_STATE_STOPPED     SLIM_T("stopped")
#define SLIM_JIL_AUDIOPLAYER_STATE_PAUSED      SLIM_T("paused")
#define SLIM_JIL_AUDIOPLAYER_STATE_COMPLETED   SLIM_T("completed")

#define SLIM_JIL_FEATURE_AUDIOPLAYER SLIM_T("http://jil.org/jil/api/1.1/audioplayer")
#define SLIM_JIL_FEATURE_AUDIOPLAYER_OPEN SLIM_T("http://jil.org/jil/api/1.1/audioplayer.open")
#define SLIM_JIL_FEATURE_AUDIOPLAYER_PLAY SLIM_T("http://jil.org/jil/api/1.1/audioplayer.play")
#define SLIM_JIL_FEATURE_AUDIOPLAYER_PAUSE SLIM_T("http://jil.org/jil/api/1.1/audioplayer.pause")
#define SLIM_JIL_FEATURE_AUDIOPLAYER_RESUME SLIM_T("http://jil.org/jil/api/1.1/audioplayer.resume")
#define SLIM_JIL_FEATURE_AUDIOPLAYER_STOP SLIM_T("http://jil.org/jil/api/1.1/audioplayer.stop")

static slim_int
Jil_AudioPlayer_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object, 
	slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	*out_object = slim_nil;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_AudioPlayer_New",
			"InstanceID (%08X), JavaScript Object (%08X)", in_instance_id, in_js_object);

	return SLIM_E_OK;
}

static void
Jil_AudioPlayer_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Jil_AudioPlayer_Delete", "Custom Object (%08X)", in_object);
}

static slim_int
Jil_AudioPlayer_open(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_int type, result, repeattimes, len;
	slim_char *url;
	slim_char *convert_url;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_AudioPlayer_open", "InstanceID (%08X), Custom Object (%08X)", 
			in_instance_id, in_object);

	SLIM_ASSERT(in_argc == 1);

	TJSCustomValue_SetUndefined(out_result);

	repeattimes = 0;
	type = TJSCustomValue_Type(&in_argv[0]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_STRING) {
		url = TJSCustomValue_String(&in_argv[0]);
	} else if ((type == SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED) || (type == SLIM_JSCUSTOMVALUE_TYPE_NULL)){
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("Jil_AudioPlayer_open", "null or undefined");
		url = slim_nil;
	} else {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_AudioPlayer_open", "in_argv[0] must be STRING");
		return SLIM_E_OK;
	}

	if (url != slim_nil) {
		convert_url = JSCustom_ConvertToPlatformChar(in_user_data, in_instance_id,
						in_thread, url, slim_strlen(url), &len);
		if (convert_url == slim_nil) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_AudioPlayer_open", "Failed");
			return SLIM_E_NOMEM;
		}
	} else {
		convert_url = slim_nil;
	}

	result = slimJilAudioPlayerObjectRequestPeer(in_user_data, in_instance_id,
				SLIM_JIL_AUDIOPLAYER_REQUEST_OPEN, convert_url, repeattimes);
	if (convert_url != slim_nil) {
		slim_memory_free(convert_url);
	}
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_AudioPlayer_open", "Failed");
		return result;
	}

	return SLIM_E_OK;
}

static slim_int
Jil_AudioPlayer_play(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_int type, result, repeattimes;
	slim_char *url;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_AudioPlayer_play", "InstanceID (%08X), Custom Object (%08X)", 
			in_instance_id, in_object);

	SLIM_ASSERT(in_argc == 1);

	TJSCustomValue_SetUndefined(out_result);

	repeattimes = 0;
	url = slim_nil;

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_INTEGER) {
		repeattimes = TJSCustomValue_Integer(&in_argv[0]);
		if (repeattimes <= 0) {
			repeattimes = 1;
		}
	} else {
		repeattimes = 1;
	}

	result = slimJilAudioPlayerObjectRequestPeer(in_user_data, in_instance_id, 
				SLIM_JIL_AUDIOPLAYER_REQUEST_PLAY, url, repeattimes );
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_AudioPlayer_play", "Failed");
		return result;
	}

	return SLIM_E_OK;
}

static slim_int
Jil_AudioPlayer_pause(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_int result, repeattimes;
	slim_char *url;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_AudioPlayer_pause", "InstanceID (%08X), Custom Object (%08X)", 
			in_instance_id, in_object);

	SLIM_ASSERT(in_argc == 0);

	TJSCustomValue_SetUndefined(out_result);

	repeattimes = 0;
	url = slim_nil;

	result = slimJilAudioPlayerObjectRequestPeer(in_user_data, in_instance_id,
		SLIM_JIL_AUDIOPLAYER_REQUEST_PAUSE, url, repeattimes);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_AudioPlayer_pause", "Failed");
		return result;
	}

	return SLIM_E_OK;
}

static slim_int
Jil_AudioPlayer_resume(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_int result, repeattimes;
	slim_char *url;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_AudioPlayer_resume", "InstanceID (%08X), Custom Object (%08X)", 
			in_instance_id, in_object);

	SLIM_ASSERT(in_argc == 0);

	TJSCustomValue_SetUndefined(out_result);

	repeattimes = 0;
	url = slim_nil;

	result = slimJilAudioPlayerObjectRequestPeer(in_user_data, in_instance_id,
		SLIM_JIL_AUDIOPLAYER_REQUEST_RESUME, url, repeattimes);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_AudioPlayer_resume", "Failed");
		return result;
	}

	return SLIM_E_OK;
}

static slim_int
Jil_AudioPlayer_stop(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_int result, repeattimes;
	slim_char *url;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_AudioPlayer_stop", "InstanceID (%08X), Custom Object (%08X)", 
			in_instance_id, in_object);

	SLIM_ASSERT(in_argc == 0);

	TJSCustomValue_SetUndefined(out_result);

	repeattimes = 0;
	url = slim_nil;

	result = slimJilAudioPlayerObjectRequestPeer(in_user_data, in_instance_id,
		SLIM_JIL_AUDIOPLAYER_REQUEST_STOP, url, repeattimes);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_AudioPlayer_stop", "Failed");
		return result;
	}

	return SLIM_E_OK;
}

slim_bool
Jil_AudioPlayer_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	slim_int result;
	TJSCustomObjectInfo object_info;
	TJSCustomMethodInfo method_list[JIL_AUDIOPLAYER_METHODS];

	slim_memset(method_list, 0, sizeof(TJSCustomMethodInfo) * JIL_AUDIOPLAYER_METHODS);
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

	method_list[0].fName = SLIM_T("open");
	method_list[0].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[0].fArgs = 1;
	method_list[0].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[0].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[0].fInvokeProc = Jil_AudioPlayer_open;
	method_list[0].fFeature = SLIM_JIL_FEATURE_AUDIOPLAYER_OPEN;

	method_list[1].fName = SLIM_T("play");
	method_list[1].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[1].fArgs = 1;
	method_list[1].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	method_list[1].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[1].fInvokeProc = Jil_AudioPlayer_play;
	method_list[1].fFeature = SLIM_JIL_FEATURE_AUDIOPLAYER_PLAY;

	method_list[2].fName = SLIM_T("pause");
	method_list[2].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[2].fArgs = 0;
	method_list[2].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[2].fInvokeProc = Jil_AudioPlayer_pause;
	method_list[2].fFeature = SLIM_JIL_FEATURE_AUDIOPLAYER_PAUSE;

	method_list[3].fName = SLIM_T("resume");
	method_list[3].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[3].fArgs = 0;
	method_list[3].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[3].fInvokeProc = Jil_AudioPlayer_resume;
	method_list[3].fFeature = SLIM_JIL_FEATURE_AUDIOPLAYER_RESUME;

	method_list[4].fName = SLIM_T("stop");
	method_list[4].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[4].fArgs = 0;
	method_list[4].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[4].fInvokeProc = Jil_AudioPlayer_stop;
	method_list[4].fFeature = SLIM_JIL_FEATURE_AUDIOPLAYER_STOP;

#ifdef SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE
	object_info.fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
#endif /* SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE */
	object_info.fName = JIL_AUDIOPLAYER_OBJECT_NAME;
	object_info.fReferableFromGlobal = slim_true;
	object_info.fNewProc = Jil_AudioPlayer_New;
	object_info.fDeleteProc = Jil_AudioPlayer_Delete;
	object_info.fMethods = JIL_AUDIOPLAYER_METHODS;
	object_info.fMethodList = method_list;
	object_info.fAttributes = 0;
	object_info.fAttributeList = slim_nil;
	object_info.fUserData = in_user_data;
	object_info.fFeature = SLIM_JIL_FEATURE_AUDIOPLAYER;

	result = TJSCustomManager_RegisterProperty(in_manager, JIL_AUDIOPLAYER_OBJECT_PROPERTY_PATH, &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_AudioPlayer_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("Jil_AudioPlayer_Register", "Widget.Multimedia.AudioPlayer is registered");
	return slim_true;
}

static slim_int
TBrowserPane_AudioPlayerObjectNotifyStatusChange(TBrowserPane *self, TJSCustomValue *in_value)
{
	slim_int result;
	slim_opaque thread;

	thread = JSCustom_NewJSThread(self);
	if (thread == slim_nil) {
		return SLIM_E_NOMEM;
	}	
	result = JSCustom_InvokeCallbackCS(thread, JIL_AUDIOPLAYER_OBJECT_PROPERTY_PATH, SLIM_T("onStateChange"), in_value, 1);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("TBrowserPane_AudioPlayerObjectNotifyStatusChange","Failed");
		JSCustom_DeleteJSThread(thread);
		return result;
	}

	return SLIM_E_OK;
}

SLIM_API slim_int
TBrowser_JIL_AudioPlayerObjectNotifyStatusChange(TBrowser *self, TBrowserWindow *in_window, slim_int in_status)
{
	slim_int result;
	TJSCustomValue value;
	TBrowserPane *root;

	TJSCustomValue_Initialize(&value);
	switch (in_status) {
	case SLIM_JIL_AUDIOPLAYER_STATUS_OPENED:
	 	TJSCustomValue_SetConstString(&value, SLIM_JIL_AUDIOPLAYER_STATE_OPENED);
		break;
	case SLIM_JIL_AUDIOPLAYER_STATUS_PLAYING:
		TJSCustomValue_SetConstString(&value, SLIM_JIL_AUDIOPLAYER_STATE_PLAYING);
		break;
	case SLIM_JIL_AUDIOPLAYER_STATUS_STOPPED:
		TJSCustomValue_SetConstString(&value, SLIM_JIL_AUDIOPLAYER_STATE_STOPPED);
		break;
	case SLIM_JIL_AUDIOPLAYER_STATUS_PAUSED:
		TJSCustomValue_SetConstString(&value, SLIM_JIL_AUDIOPLAYER_STATE_PAUSED);
		break;
	case SLIM_JIL_AUDIOPLAYER_STATUS_COMPLETED:
		TJSCustomValue_SetConstString(&value, SLIM_JIL_AUDIOPLAYER_STATE_COMPLETED);
		break;
	default:
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("TBrowser_JIL_AudioPlayerObjectNotifyStatusChange", "in_status must be INTEGER");
		TJSCustomValue_Finalize(&value);
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}

	root = TBrowserWindow_RootPane(in_window);
	SLIM_ASSERT(root != slim_nil);
	result = TBrowserPane_AudioPlayerObjectNotifyStatusChange(root, &value);
	TJSCustomValue_Finalize(&value);

	return result;
}

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_JIL_AUDIOPLAYER */
