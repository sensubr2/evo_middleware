/*
	jil_camera_plugin.h
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/** 
 * @file  jil_camera_plugin.h
 * @brief JIL NFPlugin Camera Header
 */
#ifndef JIL_CAMERA_PLUGIN_H_PRIVATE
#define JIL_CAMERA_PLUGIN_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_JIL_CAMERA

slim_char* CameraPlugin_GetMIMEType();

slim_int TCameraPlugin_BindCameraView(NPP instance);
slim_int TCameraPlugin_UnbindCameraView(NPP instance, slim_bool in_continue);
slim_int TCameraPlugin_GetViewPosition(NPP instance, TRect *out_view_rect);

#endif /* SLIM_CONFIG_USE_JIL_CAMERA */

SLIM_END_C_LINKAGE

#endif /* JIL_CAMERA_PLUGIN_H_PRIVATE */
