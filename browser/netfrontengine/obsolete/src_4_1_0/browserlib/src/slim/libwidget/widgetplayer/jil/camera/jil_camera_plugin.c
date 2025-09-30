/*
	jil_camera_plugin.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file   jil_camera_plugin.c
 * @brief  Implementation of JIL Widget
 */

#include <slim/slim.h>
#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_JIL_CAMERA
#include <slim/www/nsplugin.h>
#include <slim/www/npglue.h>
#include <slim/private/widget/widgetplayer/jil/camera/jil_camera_core.h>
#include <slim/private/widget/widgetplayer/jil/camera/jil_npp_camera.h>
#include <slim/private/widget/widgetplayer/jil/camera/jil_camera_plugin.h>

SLIM_PRIVATE SLIM_ROM slim_char* SLIM_ROM cSlim_CameraPlugin_MIME = SLIM_T("application/x-widget-camera");

slim_char*
CameraPlugin_GetMIMEType()
{
	return (slim_char *)cSlim_CameraPlugin_MIME;
}

slim_int
TCameraPlugin_BindCameraView(NPP instance)
{
	TBrowserPane *pane;
	TBrowserWindow *window;
	TCameraInstance camera_instance;
	TCameraPData *pdata;
	TRect rect;
	slim_int result;

	pane = APA_BrowserPane(instance);
	window = TBrowserPane_BrowserWindow(pane);

	camera_instance = slim_nil;
	result = TBrowserWindow_JilCameraBindNPP(window, instance, &camera_instance);

	if (result == SLIM_E_OK) {
		pdata = (TCameraPData *)instance->pdata;
		pdata->fCamera = camera_instance;
		pdata->fVisible = slim_true;
		if (pdata->fNPWindow != slim_nil) {
			/* repaint */
			TRect_SetXYWH(&rect, 0, 0, pdata->fNPWindow->width, pdata->fNPWindow->height);
			APA_InvalRect(instance, pdata->fNPWindow->window, &rect);
			APA_UpdateWindow(instance, pdata->fNPWindow->window);
		}
	}

	return result;
}

slim_int
TCameraPlugin_UnbindCameraView(NPP instance, slim_bool in_continue)
{
	TBrowserPane *pane;
	TBrowserWindow *window;
	TCameraInstance camera_instance;
	TCameraPData *pdata;
	TRect rect;

	pane = APA_BrowserPane(instance);
	window = TBrowserPane_BrowserWindow(pane);

	TBrowserWindow_JilCameraUnbindNPP(window, instance, in_continue);

	pdata = (TCameraPData *)instance->pdata;
	camera_instance = pdata->fCamera;

	if (camera_instance != slim_nil) {
		pdata->fCamera = slim_nil;
		if (pdata->fNPWindow != slim_nil) {
			/* repaint */
			TRect_SetXYWH(&rect, 0, 0, pdata->fNPWindow->width, pdata->fNPWindow->height);
			APA_InvalRect(instance, pdata->fNPWindow->window, &rect);
			APA_UpdateWindow(instance, pdata->fNPWindow->window);
		}
	}

	return SLIM_E_OK;
}

slim_int
TCameraPlugin_GetViewPosition(NPP instance, TRect *out_view_rect)
{
	TAWSEmbedWindow window;
	TCameraPData *pdata;
	TRect view_rect;

	pdata = instance->pdata;

	if (pdata->fNPWindow == slim_nil) {
		return SLIM_E_GENERIC;
	}

	window = pdata->fNPWindow->window;

	TPWSPane_GetContentRect((TAWSPane)window, out_view_rect);
	TPWSPane_GetViewRect((TAWSPane)window, &view_rect);

	if (TRect_IsEmpty(&view_rect)) {
		TRect_SetXYWH(out_view_rect, -(out_view_rect->fWidth + 1), -(out_view_rect->fHeight + 1), out_view_rect->fWidth, out_view_rect->fHeight);
	}
	return SLIM_E_OK;
}

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_JIL_CAMERA */
