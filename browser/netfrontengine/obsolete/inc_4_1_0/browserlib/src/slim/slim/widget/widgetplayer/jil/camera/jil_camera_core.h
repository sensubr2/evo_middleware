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
#ifndef JIL_CAMERA_CORE_H
#define JIL_CAMERA_CORE_H

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_JIL_CAMERA

slim_bool TBrowser_JilCameraInitialize(TBrowser *self);
void TBrowser_JilCameraFinalize(TBrowser *self);
slim_int TBrowsrWindow_JilCameraSetAllowed(TBrowserWindow *self, slim_bool in_allow);

slim_int TBrowserWindow_JilCameraSetJSData(TBrowserWindow *self, slim_opaque in_user_data, slim_opaque in_instance_id);
slim_int TBrowserWindow_JilCameraSetWindow(TBrowserWindow *self, TScriptEngineClass *in_engine, TDOMObj in_dom);
slim_int TBrowserWindow_JilCameraCaptureImage(TBrowserWindow *self, slim_bool in_low_res, TJSCustomString *out_file_path);
slim_int TBrowserWindow_JilCameraStartVideoCapture(TBrowserWindow *self, slim_bool in_low_res, slim_int in_time, TJSCustomString *out_file_path);
slim_int TBrowserWindow_JilCameraStopVideoCapture(TBrowserWindow *self);
slim_int TBrowserWindow_JilCameraGetViewPosition(TBrowserWindow *self, TRect *out_view_rect);
slim_int TBrowserWindow_JilCameraNotifyStop(TBrowserWindow *self);

#endif /* SLIM_CONFIG_USE_JIL_CAMERA */

SLIM_END_C_LINKAGE

#endif /* JIL_CAMERA_CORE_H */
