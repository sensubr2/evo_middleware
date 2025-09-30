/*
	jil_camera_core.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file   jil_camera_core.c
 * @brief  Implementation of JIL Widget
 */

#include <slim/slim.h>
#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_JIL_CAMERA
#include <slim/widget/widgetplayer/widget/widget.h>
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/jil/camera/jil_camera_core.h>
#include <slim/private/widget/widgetplayer/jil/camera/jil_npp_camera.h>
#include <slim/private/widget/widgetplayer/jil/camera/jil_camera_plugin.h>


enum {
	SLIM_BRLCPRM_CAMERA = SLIM_BRLCPRM_USER_start + 50000 /* todo */,
	SLIM_BRLCPRM_CAMERAWINDOW
};

enum {
	SLIM_CAMERA_VIEW_STATE_ON,
	SLIM_CAMERA_VIEW_STATE_OFF
};

#define SLIM_CAMERA_FLAG_USERDATA_SET		0x00000001
#define SLIM_CAMERA_FLAG_INSTANCEID_SET		0x00000002
#define SLIM_CAMERA_FLAG_VIEW_ON			0x00000004
#define SLIM_CAMERA_FLAG_SET_JSDATA			(SLIM_CAMERA_FLAG_USERDATA_SET | SLIM_CAMERA_FLAG_INSTANCEID_SET)

struct TBRLocalParam_Camera_ {
	TBRLocalParam fBase;
	BrowserWindow_InitProc fOriginalWindowInitProc;
	BrowserWindow_TidyProc fOriginalWindowTidyProc;
	HTMLBoxHandlers_HandleProc fOriginalPrepareOpenElement;
};
typedef struct TBRLocalParam_Camera_ TBRLocalParam_Camera;

struct TBRLocalParam_CameraWindow_ {
	TBRLocalParam fBase;
	TCameraInstance fCameraInstance;
	slim_bool fAllowed;
};
typedef struct TBRLocalParam_CameraWindow_ TBRLocalParam_CameraWindow;

struct iTCameraInstance_ {
	NPP fNPP;
	slim_int fFlag;
	TColor fTransmissionColor;
	slim_opaque fUserData;
	slim_opaque fInstanceID;
};

#define TCameraInstance_Locate(self) ((iTCameraInstance *)slim_handle_locate((slim_handle)(self)))
#define TCameraInstance_Unlocate(self) (slim_handle_unlocate((slim_handle)(self)))
#define TCameraInstance_Lock(self) ((iTCameraInstance *)slim_handle_lock((slim_handle)(self)))
#define TCameraInstance_Unlock(self) (slim_handle_unlock((slim_handle)(self)))

/* ------------------------------------------------------*/

static TCameraInstance
CameraInstance_New()
{
	TCameraInstance self;
	iTCameraInstance *iself;

	self = (TCameraInstance)slim_handle_zeroalloc(sizeof(iTCameraInstance));
	if (self == slim_nil) {
		return self;
	}

	iself = TCameraInstance_Locate(self);
	iself->fNPP = slim_nil;
	iself->fFlag = 0;
	iself->fTransmissionColor = 0;
	iself->fUserData = slim_nil;
	iself->fInstanceID = slim_nil;
	TCameraInstance_Unlocate(self);

	return self;
}

static void
TCameraInstance_Delete(TCameraInstance self)
{
	slim_handle_free((slim_handle)self);
}

static slim_bool
TCameraInstance_IsReady(TCameraInstance self)
{
	iTCameraInstance *iself;
	slim_bool flag;

	iself = TCameraInstance_Locate(self);
	flag = iself->fFlag & SLIM_CAMERA_FLAG_SET_JSDATA;
	TCameraInstance_Unlocate(self);

	return flag;
}

static NPP
TCameraInstance_NPP(TCameraInstance self)
{
	iTCameraInstance *iself;
	NPP npp = slim_nil;

	iself = TCameraInstance_Locate(self);
	npp = iself->fNPP;
	TCameraInstance_Unlocate(self);

	return npp;
}

static void
TCameraInstance_SetNPP(TCameraInstance self, NPP in_npp)
{
	iTCameraInstance *iself;

	iself = TCameraInstance_Locate(self);
	iself->fNPP = in_npp;
	TCameraInstance_Unlocate(self);
}

TColor
TCameraInstance_TransmissionColor(TCameraInstance self)
{
	iTCameraInstance *iself;
	TColor color;

	iself = TCameraInstance_Locate(self);
	color = iself->fTransmissionColor;
	TCameraInstance_Unlocate(self);

	return color;
}

static void
TCameraInstance_SetTransmissionColor(TCameraInstance self, TColor in_color)
{
	iTCameraInstance *iself;

	iself = TCameraInstance_Locate(self);
	iself->fTransmissionColor = in_color;
	TCameraInstance_Unlocate(self);
}

static slim_int
TCameraInstance_ViewState(TCameraInstance self)
{
	iTCameraInstance *iself;
	slim_bool flag;

	iself = TCameraInstance_Locate(self);
	flag = (iself->fFlag & SLIM_CAMERA_FLAG_VIEW_ON);
	TCameraInstance_Unlocate(self);

	return flag ? SLIM_CAMERA_VIEW_STATE_ON : SLIM_CAMERA_VIEW_STATE_OFF;
}

static void
TCameraInstance_SetViewState(TCameraInstance self, slim_int in_state)
{
	iTCameraInstance *iself;

	iself = TCameraInstance_Locate(self);

	if (in_state == SLIM_CAMERA_VIEW_STATE_ON) {
		iself->fFlag |= SLIM_CAMERA_FLAG_VIEW_ON;
	} else {
		iself->fFlag &= ~SLIM_CAMERA_FLAG_VIEW_ON;
	}

	TCameraInstance_Unlocate(self);
}

static slim_opaque
TCameraInstance_UserData(TCameraInstance self)
{
	iTCameraInstance *iself;
	slim_opaque user_data;

	iself = TCameraInstance_Locate(self);
	user_data = iself->fUserData;
	TCameraInstance_Unlocate(self);

	return user_data;
}

static void
TCameraInstance_SetUserData(TCameraInstance self, slim_opaque in_user_data)
{
	iTCameraInstance *iself;

	iself = TCameraInstance_Locate(self);
	iself->fUserData = in_user_data;
	iself->fFlag |= SLIM_CAMERA_FLAG_USERDATA_SET;
	TCameraInstance_Unlocate(self);
}

static slim_opaque
TCameraInstance_InstanceID(TCameraInstance self)
{
	iTCameraInstance *iself;
	slim_opaque instance_id;

	iself = TCameraInstance_Locate(self);
	instance_id = iself->fInstanceID;
	TCameraInstance_Unlocate(self);

	return instance_id;
}

static void
TCameraInstance_SetInstanceID(TCameraInstance self, slim_opaque in_instance_id)
{
	iTCameraInstance *iself;

	iself = TCameraInstance_Locate(self);
	iself->fInstanceID = in_instance_id;
	iself->fFlag |= SLIM_CAMERA_FLAG_INSTANCEID_SET;
	TCameraInstance_Unlocate(self);
}

/* ------------------------------------------------------*/

static slim_int
TCameraInstance_StartCameraDevice(TCameraInstance self)
{
	slim_opaque user_data, instance_id;
	TColor color;
	slim_int result;

	user_data = TCameraInstance_UserData(self);
	instance_id = TCameraInstance_InstanceID(self);

	result = slimJilCameraObjectStartPeer(user_data, instance_id);
	slimJilCameraObjectGetTransmissionColorPeer(user_data, instance_id, &color);
	TCameraInstance_SetTransmissionColor(self, color);

	return result;
}

static slim_int
TCameraInstance_StopCameraDevice(TCameraInstance self)
{
	slim_opaque user_data, instance_id;
	slim_int result;

	user_data = TCameraInstance_UserData(self);
	instance_id = TCameraInstance_InstanceID(self);

	result = slimJilCameraObjectStopPeer(user_data, instance_id);
	return result;
}

static slim_int
TCameraInstance_CaptureImage(TCameraInstance self, slim_bool in_low_res, TJSCustomString *out_file_path)
{
	slim_opaque user_data, instance_id;
	slim_int result;

	user_data = TCameraInstance_UserData(self);
	instance_id = TCameraInstance_InstanceID(self);

	result = slimJilCameraObjectCaptureImagePeer(user_data, instance_id, in_low_res, out_file_path);
	return result;
}

static slim_int
TCameraInstance_StartVideoCapture(TCameraInstance self, slim_bool in_low_res, slim_int in_time, TJSCustomString *out_file_path)
{
	slim_opaque user_data, instance_id;
	slim_int result;

	user_data = TCameraInstance_UserData(self);
	instance_id = TCameraInstance_InstanceID(self);

	result = slimJilCameraObjectVideoStartPeer(user_data, instance_id, in_low_res, in_time, out_file_path);
	return result;
}

static void
TCameraInstance_StopVideoCapture(TCameraInstance self)
{
	slim_opaque user_data, instance_id;

	user_data = TCameraInstance_UserData(self);
	instance_id = TCameraInstance_InstanceID(self);

	slimJilCameraObjectVideoStopPeer(user_data, instance_id);
}

static slim_int
TCameraInstance_GetViewPosition(TCameraInstance self, TRect *out_view_rect)
{
	NPP npp;
	slim_int result;

	npp = TCameraInstance_NPP(self);
	if (npp == slim_nil) {
		return SLIM_E_GENERIC;
	}
	result = TCameraPlugin_GetViewPosition(npp, out_view_rect);

	return result;
}

/* ------------------------------------------------------*/

static TCameraInstance
TBrowserWindow_JilCameraInstance(TBrowserWindow *self)
{
	TBrowser *browser;
	TBRLocalParam_CameraWindow *param_camera_window;
	slim_pix param_camera_window_pix;
	TCameraInstance instance;

	instance = slim_nil;
	param_camera_window_pix = TBrowserWindow_FindLocalParam(self, SLIM_BRLCPRM_CAMERAWINDOW);
	if (param_camera_window_pix == slim_pix_nil) {
		goto exit;
	}

	browser = TBrowserWindow_Browser(self);
	param_camera_window = TBrowser_LocateLocalParam(browser, param_camera_window_pix);
	instance = param_camera_window->fCameraInstance;
	TBrowser_UnlocateLocalParam(browser, param_camera_window_pix);

exit:
	return instance;
}

static slim_int
TBrowserWindow_JilCameraSetInstance(TBrowserWindow *self, TCameraInstance in_instance)
{
	TBrowser *browser;
	TBRLocalParam_CameraWindow *param_camera_window;
	slim_pix param_camera_window_pix;

	param_camera_window_pix = TBrowserWindow_FindLocalParam(self, SLIM_BRLCPRM_CAMERAWINDOW);
	if (param_camera_window_pix == slim_pix_nil) {
		return SLIM_E_GENERIC;
	}

	browser = TBrowserWindow_Browser(self);
	param_camera_window = TBrowser_LocateLocalParam(browser, param_camera_window_pix);
	param_camera_window->fCameraInstance = in_instance;
	TBrowser_UnlocateLocalParam(browser, param_camera_window_pix);

	return SLIM_E_OK;
}

static slim_bool
TBrowserWindow_JilCameraAllow(TBrowserWindow *self)
{
	TBrowser *browser;
	TBRLocalParam_CameraWindow *param_camera_window;
	slim_pix param_camera_window_pix;
	slim_bool allow;

	allow = slim_false;
	param_camera_window_pix = TBrowserWindow_FindLocalParam(self, SLIM_BRLCPRM_CAMERAWINDOW);
	if (param_camera_window_pix == slim_pix_nil) {
		goto exit;
	}

	browser = TBrowserWindow_Browser(self);
	param_camera_window = TBrowser_LocateLocalParam(browser, param_camera_window_pix);
	allow = param_camera_window->fAllowed;
	TBrowser_UnlocateLocalParam(browser, param_camera_window_pix);

exit:
	return allow;
}

static slim_bool
TBrowserWindow_JilCameraIsCameraPlugin(TBrowserWindow *self, slim_pix in_plugin_pix)
{
	TBrowser *browser;
	TNSPlugin_Instance *instance;
	slim_split_ss ss;
	slim_char *mime;
	slim_pix class_pix, instance_pix;
	slim_bool ok;

	if (in_plugin_pix == slim_pix_nil) {
		return slim_false;
	}

	browser = TBrowserWindow_Browser(self);
	instance = TNSPlugin_LocateItem(&browser->fNSPlugin, in_plugin_pix);
	ok = (instance->fBrowserPane->fBrowserWindow == self);
	TNSPlugin_UnlocateItem(&browser->fNSPlugin, in_plugin_pix);

	if (!ok) {
		return slim_false;
	}

	mime = CameraPlugin_GetMIMEType();
	SLIM_SPLIT_SS_SET(ss, mime, slim_strlen(mime));

	class_pix = TNSPlugin_FindClass(&browser->fNSPlugin, &ss, slim_nil, slim_nil, slim_nil);
	if (class_pix == slim_pix_nil) {
		return slim_false;
	}

	instance_pix = TNSPlugin_FirstChild(&browser->fNSPlugin, class_pix);
	while (instance_pix != slim_pix_nil) {
		if (instance_pix == in_plugin_pix) {
			return slim_true;
		}
		instance_pix = TNSPlugin_NextItem(&browser->fNSPlugin, instance_pix);
	}

	return slim_false;
}

/* ------------------------------------------------------*/

static void
TBRLocalParam_CameraWindowTidy(TBRLocalParam *self)
{
	return;
}

static void
TBRLocalParam_CameraWindowInit(TBRLocalParam_CameraWindow *self)
{
	TBRLocalParam_Init(&self->fBase, SLIM_BRLCPRM_CAMERAWINDOW, TBRLocalParam_CameraWindowTidy);

	self->fCameraInstance = slim_nil;
	self->fAllowed = slim_false;
}

static slim_bool
TBrowserWindow_JilCameraInit(TBrowserWindow *self, TBrowserWindowClass *in_class, TBrowser *in_browser,
	TAWSWindow in_aws_window, TAWSSplitter in_aws_splitter, TAWSPane in_aws_pane,
	TBrowserWindow *in_parent_window, slim_int in_device_type)
{
	TBRLocalParam_Camera *param_camera;
	TBRLocalParam_CameraWindow param_camera_window;
	TCameraInstance instance;
	slim_bool ok = slim_true;
	slim_pix param_camera_pix;
	slim_pix param_camera_window_pix;
	slim_int result;

	param_camera_pix = TBrowser_FindLocalParam(in_browser, SLIM_BRLCPRM_CAMERA);
	if (param_camera_pix == slim_pix_nil) {
		return slim_false;
	}

	param_camera = TBrowser_LockLocalParam(in_browser, param_camera_pix);
	if (param_camera->fOriginalWindowInitProc != slim_nil) {
		ok = (*param_camera->fOriginalWindowInitProc)(self, in_class, in_browser, in_aws_window,
			in_aws_splitter, in_aws_pane, in_parent_window, in_device_type);
	}
	TBrowser_UnlockLocalParam(in_browser, param_camera_pix);

	if (!ok) {
		return slim_false;
	}

	TBRLocalParam_CameraWindowInit(&param_camera_window);
	param_camera_window_pix = TBrowserWindow_AppendLocalParam(self, &param_camera_window.fBase, sizeof(TBRLocalParam_CameraWindow));
	if (param_camera_window_pix == slim_pix_nil) {
		TBRLocalParam_CameraWindowTidy(&param_camera_window.fBase);
		param_camera = TBrowser_LockLocalParam(in_browser, param_camera_pix);
		if (param_camera->fOriginalWindowTidyProc != slim_nil) {
			(*param_camera->fOriginalWindowTidyProc)(self);
		}
		TBrowser_UnlockLocalParam(in_browser, param_camera_pix);
		return slim_false;
	}

	instance = CameraInstance_New();
	if (instance == slim_nil) {
		TBrowser_DeleteLocalParam(in_browser, param_camera_window_pix);
		param_camera = TBrowser_LockLocalParam(in_browser, param_camera_pix);
		if (param_camera->fOriginalWindowTidyProc != slim_nil) {
			(*param_camera->fOriginalWindowTidyProc)(self);
		}
		TBrowser_UnlockLocalParam(in_browser, param_camera_pix);
		return slim_false;
	}

	result = TBrowserWindow_JilCameraSetInstance(self, instance);
	if (result != SLIM_E_OK) {
		TBrowser_DeleteLocalParam(in_browser, param_camera_window_pix);
		param_camera = TBrowser_LockLocalParam(in_browser, param_camera_pix);
		if (param_camera->fOriginalWindowTidyProc != slim_nil) {
			(*param_camera->fOriginalWindowTidyProc)(self);
		}
		TBrowser_UnlockLocalParam(in_browser, param_camera_pix);
		TCameraInstance_Delete(instance);
		return slim_false;
	}

	return slim_true;
}

static void
TBrowserWindow_JilCameraTidy(TBrowserWindow *self)
{
	TBrowser *browser;
	TBRLocalParam_Camera *param_camera;
	TCameraInstance instance;
	slim_pix param_camera_pix;

	instance = TBrowserWindow_JilCameraInstance(self);
	if (instance != slim_nil) {
		TCameraInstance_Delete(instance);
	}

	browser = TBrowserWindow_Browser(self);

	param_camera_pix = TBrowser_FindLocalParam(browser, SLIM_BRLCPRM_CAMERA);
	if (param_camera_pix == slim_pix_nil) {
		return;
	}

	param_camera = TBrowser_LockLocalParam(browser, param_camera_pix);
	if (param_camera->fOriginalWindowTidyProc != slim_nil) {
		(*param_camera->fOriginalWindowTidyProc)(self);
	}
	TBrowser_UnlockLocalParam(browser, param_camera_pix);
}

static slim_int
THTMLPageMaker_JilCameraPrepareOpenObject(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	TPageOutline *outline;
	TxxMLInfo *info;
	TPageDepot *depot;
	TOutlineNameID nameid;
	slim_offlen offlen;
	slim_bool ok;
	slim_char *mime;

	/* classid */
	ok = THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_classid, &offlen.off, &offlen.len);
	if (ok) {
		return SLIM_E_OK;
	}

	/* data */
	ok = THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_data, &offlen.off, &offlen.len);
	if (ok) {
		return SLIM_E_OK;
	}

	/* codetype */
	ok = THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_codetype, &offlen.off, &offlen.len);
	if (ok) {
		return SLIM_E_OK;
	}

	/* type */
	ok = THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_type, &offlen.off, &offlen.len);
	if (ok) {
		return SLIM_E_OK;
	}

	/* append type */
	outline = TPageMaker_PageOutline(self);
	info = in_box->uElement.fBase.fNameID.fxxMLInfo;
	mime = CameraPlugin_GetMIMEType();
	TOutlineNameID_TK_Init(&nameid, info, (TToken *)SLIM_TOKEN_HTAT_type);
	ok = TPageOutline_AppendAttributeNS(outline, in_pix, (&in_box->uElement)->fBase.fAttrPix,
					slim_nil, slim_nil, &nameid, mime, slim_strlen(mime), SLIM_FLAG_NONE);

	if (!ok) {
		return SLIM_E_NOMEM;
	}

	depot = THTMLPageMaker_PageDepot(self);
	in_box->uObjectElement.u.fPageEmbed = TPageDepot_NewPageEmbed(depot, in_pix);
	if (in_box->uObjectElement.u.fPageEmbed == slim_pix_nil) {
		return SLIM_E_NOMEM;
	}
	in_box->uObjectElement.fObjectType = SLIM_TKID_HTEL_embed;
	self->fCurrentState->fStateFlag |= SLIM_HTMLMAKER_PREPARE_INOBJECT;

	return SLIM_E_OK;
}


static slim_int
THTMLPageMaker_JilCameraPrepareOpenEmbed(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	TPageOutline *outline;
	TxxMLInfo *info;
	TOutlineNameID nameid;
	slim_offlen offlen;
	slim_bool ok;
	slim_char *mime;

	/* src */
	ok = THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_src, &offlen.off, &offlen.len);
	if (ok) {
		return SLIM_E_OK;
	}

	/* type */
	ok = THTMLPageMaker_FindAttribute(self, &in_box->uElement, SLIM_TKID_HTAT_type, &offlen.off, &offlen.len);
	if (ok) {
		return SLIM_E_OK;
	}

	/* append type */
	outline = TPageMaker_PageOutline(self);
	info = in_box->uElement.fBase.fNameID.fxxMLInfo;
	mime = CameraPlugin_GetMIMEType();
	TOutlineNameID_TK_Init(&nameid, info, (TToken *)SLIM_TOKEN_HTAT_type);
	ok = TPageOutline_AppendAttributeNS(outline, in_pix, (&in_box->uElement)->fBase.fAttrPix,
					slim_nil, slim_nil, &nameid, mime, slim_strlen(mime), SLIM_FLAG_NONE);

	if (!ok) {
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

static slim_int
THTMLPageMaker_JilCameraPrepareOpenElement(THTMLPageMaker *self, slim_pix in_pix, THTMLBox *in_box)
{
	TBrowser *browser;
	THTMLElementInfo *info;
	TBRLocalParam_Camera *param_camera;
	slim_pix param_camera_pix;
	slim_int result;
	TBrowserPane *pane;

	pane = TPageMaker_Pane(self);
	browser = TPageMaker_Browser(self);

	result = SLIM_E_OK;
	if (TBrowserWindow_WindowType(pane->fBrowserWindow) == SLIM_BRWIN_TYPE_WIDGET) {
		info = TOutlineItem_GetHTMLElementInfo((TOutlineItem *)in_box);
		switch (info->fBase.fID) {
		case SLIM_TKID_HTEL_object:
			result = THTMLPageMaker_JilCameraPrepareOpenObject(self, in_pix, in_box);
			break;
		case SLIM_TKID_HTEL_embed:
			result = THTMLPageMaker_JilCameraPrepareOpenEmbed(self, in_pix, in_box);
			break;
		default:
			break;
		}
	}
	if (result != SLIM_E_OK) {
		return result;
	}

	param_camera_pix = TBrowser_FindLocalParam(browser, SLIM_BRLCPRM_CAMERA);
	SLIM_ASSERT(param_camera_pix != slim_pix_nil);
	if (param_camera_pix == slim_pix_nil) {
		/* for safety */
		return SLIM_E_GENERIC;
	}

	param_camera = TBrowser_LockLocalParam(browser, param_camera_pix);
	if (param_camera->fOriginalPrepareOpenElement != slim_nil) {
		result = (*param_camera->fOriginalPrepareOpenElement)(self, in_pix, in_box);
	} else {
		result = THTMLPageMaker_PrepareOpenElement(self, in_pix, in_box);
	}
	TBrowser_UnlockLocalParam(browser, param_camera_pix);

	return result;
}

static void
TBrowser_CameraOverrideMethods(TBrowser *self, slim_pix in_pix)
{
	TBRLocalParam_Camera *param_camera;

	param_camera = TBrowser_LocateLocalParam(self, in_pix);
	param_camera->fOriginalWindowInitProc = self->fBrowserWindowClass.fInitProc;
	self->fBrowserWindowClass.fInitProc = TBrowserWindow_JilCameraInit;
	param_camera->fOriginalWindowTidyProc = self->fBrowserWindowClass.fTidyProc;
	self->fBrowserWindowClass.fTidyProc = TBrowserWindow_JilCameraTidy;
	param_camera->fOriginalPrepareOpenElement= self->fHTMLPageMakerClass.fPrepareHandlers.fElement.fOpen;
	self->fHTMLPageMakerClass.fPrepareHandlers.fElement.fOpen = THTMLPageMaker_JilCameraPrepareOpenElement;
	TBrowser_UnlocateLocalParam(self, in_pix);
}

static void
TBRLocalParam_CameraTidy(TBRLocalParam *self)
{
}

static void
TBRLocalParam_CameraInit(TBRLocalParam_Camera *self)
{
	TBRLocalParam_Init(&self->fBase, SLIM_BRLCPRM_CAMERA, TBRLocalParam_CameraTidy);

	self->fOriginalWindowInitProc = slim_nil;
	self->fOriginalWindowTidyProc = slim_nil;
	self->fOriginalPrepareOpenElement = slim_nil;
}

static slim_bool
TBrowser_CameraOverrideBRLocalParam(TBrowser *self)
{
	TBRLocalParam_Camera param_camera;
	slim_pix pix;

	/* initialize */
	TBRLocalParam_CameraInit(&param_camera);

	/* append */
	pix = TBrowser_AppendLocalParam(self, &param_camera.fBase, sizeof(TBRLocalParam_Camera));
	if (pix == slim_pix_nil) {
		TBRLocalParam_CameraTidy(&param_camera.fBase);
		return slim_false;
	}

	/* override */
	TBrowser_CameraOverrideMethods(self, pix);

	return slim_true;
}

/* ------------------------------------------------------*/

slim_int
TBrowserWindow_JilCameraBindNPP(TBrowserWindow *self, NPP in_npp, TCameraInstance *out_instance)
{
	TCameraInstance instance;
	NPP npp;
	slim_int state, result;

	SLIM_ASSERT(out_instance != slim_nil);

	instance = TBrowserWindow_JilCameraInstance(self);
	if (instance == slim_nil) {
		return SLIM_E_GENERIC;
	}

	if (!TCameraInstance_IsReady(instance)) {
		return SLIM_E_GENERIC;
	}

	if (!TBrowserWindow_JilCameraAllow(self)) {
		*out_instance = slim_nil;
		return SLIM_PEER_E_DENY;
	}

	npp = TCameraInstance_NPP(instance);

	if (npp != slim_nil) {
		return SLIM_E_GENERIC;
	}

	TCameraInstance_SetNPP(instance, in_npp);
	state = TCameraInstance_ViewState(instance);

	if (state == SLIM_CAMERA_VIEW_STATE_OFF) {
		TCameraInstance_SetViewState(instance, SLIM_CAMERA_VIEW_STATE_ON);
		result = TCameraInstance_StartCameraDevice(instance);

		if (result != SLIM_E_OK) {
			TCameraInstance_SetViewState(instance, SLIM_CAMERA_VIEW_STATE_OFF);
			TCameraInstance_SetNPP(instance, slim_nil);
			*out_instance = slim_nil;
			return result;
		}
	}

	*out_instance =  instance;
	return SLIM_E_OK;
}

slim_int
TBrowserWindow_JilCameraUnbindNPP(TBrowserWindow *self, NPP in_npp, slim_bool in_continue)
{
	TCameraInstance instance;
	NPP npp;
	slim_int result;

	instance = TBrowserWindow_JilCameraInstance(self);
	if (instance == slim_nil) {
		return SLIM_E_GENERIC;
	}
	npp = TCameraInstance_NPP(instance);
	result = SLIM_E_OK;

	if (npp == in_npp) {
		TCameraInstance_SetNPP(instance, slim_nil);
		if (!in_continue) {
			result = TCameraInstance_StopCameraDevice(instance);
			TCameraInstance_SetViewState(instance, SLIM_CAMERA_VIEW_STATE_OFF);
		}
	}
	return result;
}

/* ------------------------------------------------------*/


slim_bool
TBrowser_JilCameraInitialize(TBrowser *self)
{
	if (!TBrowser_CameraOverrideBRLocalParam(self)) {
		return slim_false;
	}

	if (!TNSPlugin_RegistCameraClass(&self->fNSPlugin)) {
		return slim_false;
	}
	return slim_true;
}

void
TBrowser_JilCameraFinalize(TBrowser *self)
{
	slim_pix param_camera_pix;
	TBRLocalParam_Camera *param_camera;

	param_camera_pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_CAMERA);
	SLIM_ASSERT(param_camera_pix != slim_pix_nil);
	if (param_camera_pix == slim_pix_nil) {
		return;
	}

	param_camera = TBrowser_LocateLocalParam(self, param_camera_pix);
	self->fBrowserWindowClass.fInitProc = param_camera->fOriginalWindowInitProc;
	self->fBrowserWindowClass.fTidyProc = param_camera->fOriginalWindowTidyProc;
	self->fHTMLPageMakerClass.fPrepareHandlers.fElement.fOpen = param_camera->fOriginalPrepareOpenElement;
	TBrowser_UnlocateLocalParam(self, param_camera_pix);
}

slim_int
TBrowsrWindow_JilCameraSetAllowed(TBrowserWindow *self, slim_bool in_allow)
{
	TBrowser *browser;
	TBRLocalParam_CameraWindow *param_camera_window;
	TCameraInstance instance;
	NPP npp;
	slim_pix param_camera_window_pix;
	slim_bool deny;
	slim_int result;

	deny = slim_false;
	param_camera_window_pix = TBrowserWindow_FindLocalParam(self, SLIM_BRLCPRM_CAMERAWINDOW);
	if (param_camera_window_pix == slim_pix_nil) {
		return SLIM_E_GENERIC;
	}

	browser = TBrowserWindow_Browser(self);
	param_camera_window = TBrowser_LocateLocalParam(browser, param_camera_window_pix);
	if (param_camera_window->fAllowed) {
		if (!in_allow) {
			param_camera_window->fAllowed = slim_false;
			deny = slim_true;
		}
	} else {
		if (in_allow) {
			param_camera_window->fAllowed = slim_true;
		}
	}
	TBrowser_UnlocateLocalParam(browser, param_camera_window_pix);

	if (deny) {
		instance = TBrowserWindow_JilCameraInstance(self);
		if (instance == slim_nil) {
			return SLIM_E_GENERIC;
		}
		npp = TCameraInstance_NPP(instance);
		if (npp != slim_nil) {
			result = TCameraPlugin_UnbindCameraView(npp, slim_false);
			if (result != SLIM_E_OK) {
				return result;
			}
		}
	}

	return SLIM_E_OK;
}

slim_int
TBrowserWindow_JilCameraSetJSData(TBrowserWindow *self, slim_opaque in_user_data, slim_opaque in_instance_id)
{
	TCameraInstance instance;

	instance = TBrowserWindow_JilCameraInstance(self);
	if (instance == slim_nil) {
		return SLIM_E_GENERIC;
	}
	TCameraInstance_SetUserData(instance, in_user_data);
	TCameraInstance_SetInstanceID(instance, in_instance_id);
	return SLIM_E_OK;
}

slim_int
TBrowserWindow_JilCameraSetWindow(TBrowserWindow *self, TScriptEngineClass *in_engine, TDOMObj in_dom)
{
	TBrowser *browser;
	TNetDoc *net_doc;
	TPageOutline *outline;
	THTMLBox *item;
	THTMLElementInfo *info;
	TPageEmbed *page_embed;
	TBrowserPane *pane;
	TDOMBind *bind;
	TDOMBindEntry *entry;
	TNSPlugin_Instance *plugin_instance;
	NPP new_npp, old_npp;
	TCameraInstance instance;
	slim_split_ss name_ss;
	slim_pix entry_pix, pix, plugin_pix, page_embed_pix;
	slim_int item_type, tkid, result;
	slim_bool hidden, ok;

	ok = TDOMObj_GetNetDoc(in_engine, in_dom, &net_doc);
	if (!ok) {
		return SLIM_E_GENERIC;
	}

	TDOMObj_GetBindAndBindPix(in_engine, in_dom, &bind, &entry_pix);
	if (entry_pix == slim_pix_nil) {
		return SLIM_E_GENERIC;
	}

	entry = TDOMBind_LocateEntry(bind, entry_pix);
	pix = entry->fNode.fTreePix;
	TDOMBind_UnlocateEntry(bind, entry_pix);

	outline = TNetDoc_PageOutline(net_doc);

	item_type = TPageOutline_ItemTypeID(outline, pix);
	if (item_type != SLIM_OUTLINE_TYPEID_ELEMENT) {
		return SLIM_E_OK;
	}

	item = TPageOutline_LockItem(outline, pix);
	info = TOutlineItem_GetHTMLElementInfoX((TOutlineItem *)item, &name_ss);

	if (info == SLIM_TOKEN_HTEL_UNKNOWN) {
		TPageOutline_UnlockItem(outline, pix);
		return SLIM_E_GENERIC;
	}

	tkid = info->fBase.fID;

	if (tkid == SLIM_TKID_HTEL_embed) {
		page_embed_pix = item->uEmbedElement.fPageEmbed;
	} else if (tkid == SLIM_TKID_HTEL_object && item->uObjectElement.fObjectType == SLIM_TKID_HTEL_embed) {
		page_embed_pix = item->uObjectElement.u.fPageEmbed;
	} else {
		TPageOutline_UnlockItem(outline, pix);
		return SLIM_E_OK;
	}

	if (page_embed_pix == slim_pix_nil) {
		TPageOutline_UnlockItem(outline, pix);
		return SLIM_E_OK;
	}

	browser = TBrowserWindow_Browser(self);
	pane = TNetDoc_BrowserPane(net_doc);

	page_embed = TPageDepot_LocateItem(&pane->fPageDepot, page_embed_pix);
	plugin_pix = page_embed->fPluginPix;
	TPageDepot_UnlocateItem(&pane->fPageDepot, item->uEmbedElement.fPageEmbed);

	if (TBrowserWindow_JilCameraIsCameraPlugin(self, plugin_pix)) {
		plugin_instance = TNSPlugin_LocateItem(&browser->fNSPlugin, plugin_pix);
		new_npp = plugin_instance->fNPInstance;
		hidden = plugin_instance->fHidden;
		TNSPlugin_UnlocateItem(&browser->fNSPlugin, plugin_pix);

		if (hidden) {
			TPageOutline_UnlockItem(outline, pix);
			return SLIM_E_OK;
		}

		instance = TBrowserWindow_JilCameraInstance(self);
		if (instance == slim_nil) {
			TPageOutline_UnlockItem(outline, pix);
			return SLIM_E_GENERIC;
		}
		old_npp = TCameraInstance_NPP(instance);
		if (old_npp != slim_nil) {
			result = TCameraPlugin_UnbindCameraView(old_npp, slim_true);
			if (result != SLIM_E_OK) {
				TPageOutline_UnlockItem(outline, pix);
				return result;
			}
		}
		result = TCameraPlugin_BindCameraView(new_npp);
		if (result != SLIM_E_OK) {
			TPageOutline_UnlockItem(outline, pix);
			return result;
		}
	}
	TPageOutline_UnlockItem(outline, pix);

	return SLIM_E_OK;
}

slim_int
TBrowserWindow_JilCameraCaptureImage(TBrowserWindow *self, slim_bool in_low_res, TJSCustomString *out_file_path)
{
	TCameraInstance instance;
	slim_int state, result;

	if (!TBrowserWindow_JilCameraAllow(self)) {
		return SLIM_PEER_E_DENY;
	}

	instance = TBrowserWindow_JilCameraInstance(self);
	if (instance == slim_nil) {
		return SLIM_E_GENERIC;
	}

	state = TCameraInstance_ViewState(instance);
	if (state == SLIM_CAMERA_VIEW_STATE_OFF) {
		return SLIM_PEER_E_BUSY;
	}

	result = TCameraInstance_CaptureImage(instance, in_low_res, out_file_path);
	return result;
}

slim_int
TBrowserWindow_JilCameraStartVideoCapture(TBrowserWindow *self, slim_bool in_low_res, slim_int in_time, TJSCustomString *out_file_path)
{
	TCameraInstance instance;
	slim_int state, result;

	if (!TBrowserWindow_JilCameraAllow(self)) {
		return SLIM_PEER_E_DENY;
	}

	instance = TBrowserWindow_JilCameraInstance(self);
	if (instance == slim_nil) {
		return SLIM_E_GENERIC;
	}

	state = TCameraInstance_ViewState(instance);
	if (state == SLIM_CAMERA_VIEW_STATE_OFF) {
		return SLIM_PEER_E_BUSY;
	}

	result = TCameraInstance_StartVideoCapture(instance, in_low_res, in_time, out_file_path);
	return result;
}

slim_int
TBrowserWindow_JilCameraStopVideoCapture(TBrowserWindow *self)
{
	TCameraInstance instance;
	slim_int state;

	if (!TBrowserWindow_JilCameraAllow(self)) {
		return SLIM_PEER_E_DENY;
	}

	instance = TBrowserWindow_JilCameraInstance(self);
	if (instance == slim_nil) {
		return SLIM_E_GENERIC;
	}

	state = TCameraInstance_ViewState(instance);
	if (state == SLIM_CAMERA_VIEW_STATE_OFF) {
		return SLIM_PEER_E_BUSY;
	}

	TCameraInstance_StopVideoCapture(instance);
	return SLIM_E_OK;
}

slim_int
TBrowserWindow_JilCameraGetViewPosition(TBrowserWindow *self, TRect *out_view_rect)
{
	TCameraInstance instance;
	slim_int state, result;

	if (!TBrowserWindow_JilCameraAllow(self)) {
		return SLIM_E_GENERIC;
	}

	if (out_view_rect == slim_nil) {
		return SLIM_E_INVAL;
	}

	instance = TBrowserWindow_JilCameraInstance(self);
	if (instance == slim_nil) {
		return SLIM_E_GENERIC;
	}

	state = TCameraInstance_ViewState(instance);
	if (state == SLIM_CAMERA_VIEW_STATE_OFF) {
		return SLIM_E_GENERIC;
	}

	result = TCameraInstance_GetViewPosition(instance, out_view_rect);
	return result;
}

slim_int
TBrowserWindow_JilCameraNotifyStop(TBrowserWindow *self)
{
	TCameraInstance instance;
	NPP npp;
	slim_int result;

	instance = TBrowserWindow_JilCameraInstance(self);
	if (instance == slim_nil) {
		return SLIM_E_GENERIC;
	}

	npp = TCameraInstance_NPP(instance);
	if (npp == slim_nil) {
		return SLIM_E_GENERIC;
	}
	result = TCameraPlugin_UnbindCameraView(npp, slim_false);
	return result;
}

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_JIL_CAMERA */
