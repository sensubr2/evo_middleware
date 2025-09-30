/*
	jil_npp_camera.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file   jil_npp_camera.c
 * @brief  Implementation of JIL Widget
 */

#include <slim/slim.h>
#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_JIL_CAMERA
#include <slim/www/nsplugin.h>
#include <slim/www/npglue.h>
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/jil/camera/jil_camera_core.h>
#include <slim/private/widget/widgetplayer/jil/camera/jil_npp_camera.h>
#include <slim/private/widget/widgetplayer/jil/camera/jil_camera_plugin.h>

static slim_bool
TNSPlugin_InitializeCameraClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	return slim_true;
}

static void
TNSPlugin_FinalizeCameraClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
}

NPError
cameraNPP_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[], char* argv[], NPSavedData* saved)
{
	TCameraPData *pdata;

	instance->pdata = NPN_MemAlloc(sizeof(TCameraPData));
	if (instance->pdata == slim_nil) {
		return NPERR_OUT_OF_MEMORY_ERROR;
	}

	pdata = (TCameraPData *)instance->pdata;
	pdata->fNPWindow = slim_nil;
	pdata->fCamera = slim_nil;
	pdata->fVisible = slim_false;

	return NPERR_NO_ERROR;
}

static NPError
cameraNPP_Destroy(NPP instance, NPSavedData** save)
{
	TCameraPData *pdata;

	TCameraPlugin_UnbindCameraView(instance, slim_false);
	pdata = instance->pdata;
	NPN_MemFree(pdata);
	return NPERR_NO_ERROR;
}

static NPError
cameraNPP_SetWindow(NPP instance, NPWindow* window)
{
	TCameraPData *pdata;

	pdata = instance->pdata;
	pdata->fNPWindow = window;

	return NPERR_NO_ERROR;
}

static NPError
cameraNPP_NewStream(NPP instance, NPMIMEType in_type, NPStream* npstream, NPBool in_bool, uint16* stype)
{
	return NPERR_NO_ERROR;
}

static NPError
cameraNPP_DestroyStream(NPP instance, NPStream *stream, NPReason reason)
{
	return NPERR_NO_ERROR;
}

static void
cameraNPP_StreamAsFile(NPP instance, NPStream *stream, const char *in_fname)
{
}

static int32
cameraNPP_WriteReady(NPP instance, NPStream* stream)
{
	return -1;
}

static int32
cameraNPP_Write(NPP instance, NPStream *stream, int32 dummy, int32 len, void* buffer)
{
	return len;
}

static void
cameraNPP_OnPaint(NPP instance, TAWSDrawContext in_dc, TRect *in_r)
{
	TAWSEmbedWindow window;
	TCameraPData *pdata;
	TColor color;

	pdata = instance->pdata;

	if (pdata->fNPWindow == slim_nil) {
		return;
	}
	window = pdata->fNPWindow->window;

	if (pdata->fVisible) {
		if (pdata->fCamera != slim_nil) {
			color = TCameraInstance_TransmissionColor(pdata->fCamera);
		} else {
			color = SLIM_COLOR_WHITE;
		}
		APA_FillRect(instance, window, in_dc, in_r, color);
	}
}

static int16
cameraNPP_HandleEvent(NPP instance, void* event)
{
	TAWSEvent *aws_event;

	aws_event = (TAWSEvent*)event;

	switch(aws_event->fType) {
	case SLIM_EVENT_PAINT:
		cameraNPP_OnPaint(instance, aws_event->fAWSDC, &aws_event->fRect);
		break;
	default:
		break;
	}
	return slim_true;
}

SLIM_API slim_bool
TNSPlugin_RegistCameraClass(TNSPlugin *self)
{
	TNSPlugin_Class plugin_class;

	slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
	plugin_class.fSize = sizeof(TNSPlugin_Class);
	plugin_class.fClassInitProc = TNSPlugin_InitializeCameraClass;
	plugin_class.fClassFinProc = TNSPlugin_FinalizeCameraClass;
	plugin_class.fNPPFuncs.size = sizeof(NPPluginFuncs);
	plugin_class.fNPPFuncs.version = 0;
	plugin_class.fNPPFuncs.newp = cameraNPP_New;
	plugin_class.fNPPFuncs.destroy = cameraNPP_Destroy;
	plugin_class.fNPPFuncs.setwindow = cameraNPP_SetWindow;
	plugin_class.fNPPFuncs.newstream = cameraNPP_NewStream;
	plugin_class.fNPPFuncs.destroystream = cameraNPP_DestroyStream;
	plugin_class.fNPPFuncs.asfile = cameraNPP_StreamAsFile;
	plugin_class.fNPPFuncs.writeready = cameraNPP_WriteReady;
	plugin_class.fNPPFuncs.write = cameraNPP_Write;
	plugin_class.fNPPFuncs.event = cameraNPP_HandleEvent;

	plugin_class.fName = String_NewCS(SLIM_T("Camera for Widget"));
	plugin_class.fDescription = String_NewCS(SLIM_T("Camera plugin desctiption"));
	plugin_class.fMIMEType = String_NewCS(CameraPlugin_GetMIMEType());
	plugin_class.fSuffixes = String_NewCS(SLIM_T("xxx"));
	plugin_class.fFileOpenName = String_NewCS(SLIM_T("Camera dummy file (*.xxx)"));

	if (plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
		&& plugin_class.fSuffixes && plugin_class.fFileOpenName) {
		if (TNSPlugin_RegisterClass(self, &plugin_class))
			return slim_true;
	}
	if (plugin_class.fName)
		TString_Delete(plugin_class.fName);
	if (plugin_class.fDescription)
		TString_Delete(plugin_class.fDescription);
	if (plugin_class.fMIMEType)
		TString_Delete(plugin_class.fMIMEType);
	if (plugin_class.fSuffixes)
		TString_Delete(plugin_class.fSuffixes);
	if (plugin_class.fFileOpenName)
		TString_Delete(plugin_class.fFileOpenName);

	return slim_false;
}

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_JIL_CAMERA */
