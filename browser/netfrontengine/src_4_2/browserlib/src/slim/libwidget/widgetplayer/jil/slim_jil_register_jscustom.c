/*
	slim_jil_register_jscustom.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_JS_CUSTOM
#ifdef SLIM_CONFIG_USE_JIL_SILVER
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>
#include <slim/widget/widgetplayer/widget/widget.h>
#include <slim/private/widget/widgetplayer/jil/jil.h>

slim_bool
Jil_RegisterBuiltinJSCustomProperties(TWidgetClass *in_class, slim_opaque in_user_data)
{
	if (!JSCustom_Jil_Register(&in_class->fJSCustomClass.fJSCustomManager, in_user_data)) {
		return slim_false;
	}

#ifdef SLIM_CONFIG_USE_JIL_DEVICE
	if (!Jil_Device_Register(&in_class->fJSCustomClass.fJSCustomManager, in_user_data)) {
		return slim_false;
	}
#ifdef SLIM_CONFIG_USE_JIL_FILE
	if (!Jil_File_Register(&in_class->fJSCustomClass.fJSCustomManager, in_user_data)) {
		return slim_false;
	}
#endif /* SLIM_CONFIG_USE_JIL_FILE */
#endif /* SLIM_CONFIG_USE_JIL_DEVICE */

#ifdef SLIM_CONFIG_USE_JIL_DEVICEINFO
	if (!Jil_DeviceInfo_Register(&in_class->fJSCustomClass.fJSCustomManager, in_user_data)) {
		return slim_false;
	}
#endif /* SLIM_CONFIG_USE_JIL_DEVICEINFO */

#ifdef SLIM_CONFIG_USE_JIL_ACCOUNTINFO
	if (!Jil_AccountInfo_Register(&in_class->fJSCustomClass.fJSCustomManager, in_user_data)) {
		return slim_false;
	}
#endif /* SLIM_CONFIG_USE_JIL_ACCOUNTINFO */

#ifdef SLIM_CONFIG_USE_JIL_DATANETWORKINFO
	if (!Jil_DataNetworkInfo_Register(&in_class->fJSCustomClass.fJSCustomManager, in_user_data)) {
		return slim_false;
	}
#endif /* SLIM_CONFIG_USE_JIL_DATANETWORKINFO */

#ifdef SLIM_CONFIG_USE_JIL_RADIOINFO
	if (!Jil_RadioInfo_Register(&in_class->fJSCustomClass.fJSCustomManager, in_user_data)) {
		return slim_false;
	}
#endif /* SLIM_CONFIG_USE_JIL_RADIOINFO */

#ifdef SLIM_CONFIG_USE_JIL_DEVICESTATEINFO
	if (!Jil_DeviceStateInfo_Register(&in_class->fJSCustomClass.fJSCustomManager, in_user_data)) {
		return slim_false;
	}
#endif /* SLIM_CONFIG_USE_JIL_DEVICESTATEINFO */

#ifdef SLIM_CONFIG_USE_JIL_ACCELEROMETERINFO
	if (!Jil_AccelerometerInfo_Register(&in_class->fJSCustomClass.fJSCustomManager, in_user_data)) {
		return slim_false;
	}
#endif /* SLIM_CONFIG_USE_JIL_ACCELEROMETERINFO */

#ifdef SLIM_CONFIG_USE_JIL_MULTIMEDIA
	if (!Jil_Multimedia_Register(&in_class->fJSCustomClass.fJSCustomManager, in_user_data)) {
		return slim_false;
	}
#endif /* SLIM_CONFIG_USE_JIL_MULTIMEDIA */

#ifdef SLIM_CONFIG_USE_JIL_AUDIOPLAYER
	if (!Jil_AudioPlayer_Register(&in_class->fJSCustomClass.fJSCustomManager, in_user_data)) {
		return slim_false;
	}
#endif /* SLIM_CONFIG_USE_JIL_AUDIOPLAYER */

#ifdef SLIM_CONFIG_USE_JIL_MESSAGING
	if (!Jil_Messaging_Register(&in_class->fJSCustomClass.fJSCustomManager, in_user_data)) {
		return slim_false;
	}
	if (!Jil_Message_Register(&in_class->fJSCustomClass.fJSCustomManager, in_user_data)) {
		return slim_false;
	}
#endif /* SLIM_CONFIG_USE_JIL_MESSAGING */

#ifdef SLIM_CONFIG_USE_JIL_PIM
	if (!Jil_PIM_Register(&in_class->fJSCustomClass.fJSCustomManager, in_user_data)) {
		return slim_false;
	}
#endif /* SLIM_CONFIG_USE_JIL_PIM */

#ifdef SLIM_CONFIG_USE_JIL_ADDRESSBOOKITEM
	if (!Jil_AddressbookItem_Register(&in_class->fJSCustomClass.fJSCustomManager, in_user_data)) {
		return slim_false;
	}
#endif /* SLIM_CONFIG_USE_JIL_ADDRESSBOOKITEM */

#ifdef SLIM_CONFIG_USE_JIL_CAMERA
	if (!Jil_Camera_Register(&in_class->fJSCustomClass.fJSCustomManager, in_user_data)) {
		return slim_false;
	}
#endif /* SLIM_CONFIG_USE_JIL_CAMERA */

	return slim_true;
}

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_JIL_SILVER */
#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_JS_CUSTOM */
