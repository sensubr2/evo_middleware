/*
	jil_npp_camera.h
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/** 
 * @file  jil_npp_camera.h
 * @brief JIL NFPlugin Camera Header
 */
#ifndef JIL_NPP_CAMERA_H_PRIVATE
#define JIL_NPP_CAMERA_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_JIL_CAMERA

struct TCameraPData_ {
	NPWindow *fNPWindow;
	TCameraInstance fCamera;
	slim_bool fVisible;
};
typedef struct TCameraPData_ TCameraPData;

/* Register Class */
slim_bool TNSPlugin_RegistCameraClass(TNSPlugin *self);

#endif /* SLIM_CONFIG_USE_JIL_CAMERA */

SLIM_END_C_LINKAGE

#endif /* JIL_NPP_CAMERA_H_PRIVATE */
