/*
	jil_camera_core.h
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/** 
 * @file  jil_camera_core.h
 * @brief JIL NFPlugin Camera Header
 */

#include <slim/www/npglue.h>

#ifndef JIL_CAMERA_CORE_H_PRIVATE
#define JIL_CAMERA_CORE_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_JIL_CAMERA

typedef struct iTCameraInstance_ iTCameraInstance;
typedef iTCameraInstance **TCameraInstance;

slim_int TBrowserWindow_JilCameraBindNPP(TBrowserWindow *self, NPP in_npp, TCameraInstance *out_instance);
slim_int TBrowserWindow_JilCameraUnbindNPP(TBrowserWindow *self, NPP in_npp, slim_bool in_continue);

TColor TCameraInstance_TransmissionColor(TCameraInstance self);

#endif /* SLIM_CONFIG_USE_JIL_CAMERA */

SLIM_END_C_LINKAGE

#endif /* JIL_CAMERA_CORE_H_PRIVATE */
