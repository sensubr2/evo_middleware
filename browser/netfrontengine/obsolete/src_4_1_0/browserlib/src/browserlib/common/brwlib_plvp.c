/*
	brwlib_plvp.c
	Copyright(c) 2006-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
/** 
 * @file  brwlib_plvp.c
 * @brief plate + VirtualPointer support for BrowserLib.
 */
#include <slim/libwww.h>
#include <slim/libnf.h>
#include <slim/package/libbrow/brwlib.h>
#include <slim/private/package/libbrow/brwlibpv.h>

#define TBrowserWindow_LockLocalParam(self, pix) (TBrowser_LockLocalParam(TBrowserWindow_Browser(self), (pix)))
#define TBrowserWindow_UnlockLocalParam(self, pix) (TBrowser_UnlockLocalParam(TBrowserWindow_Browser(self), (pix)))
#define TBrowserWindow_LocateLocalParam(self, pix) (TBrowser_LocateLocalParam(TBrowserWindow_Browser(self), (pix)))
#define TBrowserWindow_UnlocateLocalParam(self, pix) (TBrowser_UnlocateLocalParam(TBrowserWindow_Browser(self), (pix)))

/*******************************************************************************************/

/*
 * TBrowserLib API
 */

#ifdef BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER

extern SLIM_ROM slim_byte cSlim_BrowserLibPlateVP_LCPRM_BROWSER;
extern SLIM_ROM slim_byte cSlim_BrowserLibPlateVP_LCPRM_WINDOW;

#define SLIM_BRLCPRM_BROWSER_BRWLIB_VP (SLIM_BRLCPRM_USER_start + (slim_int)&(cSlim_BrowserLibPlateVP_LCPRM_BROWSER))
#define SLIM_BRLCPRM_WINDOW_BRWLIB_VP (SLIM_BRLCPRM_USER_start + (slim_int)&(cSlim_BrowserLibPlateVP_LCPRM_WINDOW))

static BrowserWindow_InitProc TBrowser_BrowserLibVP_BackUpWindowInitProc(TBrowser *self);

struct TWindowLocalParam_BrowserLibVP_ {
	TBRLocalParam fBase;
	TBrowserTimer fBrowserTimer;
};
typedef struct TWindowLocalParam_BrowserLibVP_ TWindowLocalParam_BrowserLibVP;

SLIM_ROM slim_byte cSlim_BrowserLibPlateVP_LCPRM_BROWSER = 0;
SLIM_ROM slim_byte cSlim_BrowserLibPlateVP_LCPRM_WINDOW = 0;

static void
TWindowLocalParam_BrowserLibVP_Tidy(TBRLocalParam *self)
{
	TWindowLocalParam_BrowserLibVP *param;
	param = (TWindowLocalParam_BrowserLibVP*)self;
}

static slim_bool
TWindowLocalParam_BrowserLibVP_Init(TWindowLocalParam_BrowserLibVP *self, TBrowser *in_browser)
{
	if(!TBRLocalParam_Init(&self->fBase, SLIM_BRLCPRM_WINDOW_BRWLIB_VP, TWindowLocalParam_BrowserLibVP_Tidy))
		goto error_init;

	self->fBrowserTimer = slim_nil;
	return slim_true;

 error_init:
	return slim_false;
}

static TBrowserTimer
TBrowserWindow_BrowserLibVP_BrowserTimer(TBrowserWindow *self)
{
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	TBrowser *browser;
#endif
	TWindowLocalParam_BrowserLibVP *param;
	slim_pix pix;
	TBrowserTimer result;

#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	browser = TBrowserWindow_Browser(self);
#else
	TBrowserWindow_Browser(self);
#endif
	pix = TBrowserWindow_FindLocalParam(self, SLIM_BRLCPRM_WINDOW_BRWLIB_VP);
	SLIM_ASSERT(slim_pix_nil != pix);
	if (slim_pix_nil == pix) {
		return slim_nil;
	}
	param = (TWindowLocalParam_BrowserLibVP*)TBrowserWindow_LocateLocalParam(self, pix);
	result = param->fBrowserTimer;
	TBrowserWindow_UnlocateLocalParam(self, pix);
	return result;
}

static void
TBrowserWindow_BrowserLibVP_SetBrowserTimer(TBrowserWindow *self, TBrowserTimer in_timer)
{
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	TBrowser *browser;
#endif
	TWindowLocalParam_BrowserLibVP *param;
	slim_pix pix;

#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	browser = TBrowserWindow_Browser(self);
#else
	TBrowserWindow_Browser(self);
#endif
	pix = TBrowserWindow_FindLocalParam(self, SLIM_BRLCPRM_WINDOW_BRWLIB_VP);
	SLIM_ASSERT(slim_pix_nil != pix);
	if (slim_pix_nil == pix) {
		return;
	}
	param = (TWindowLocalParam_BrowserLibVP*)TBrowserWindow_LocateLocalParam(self, pix);
	param->fBrowserTimer = in_timer;
	TBrowserWindow_UnlocateLocalParam(self, pix);
}

static slim_bool
TBrowserWindow_BrowserLibVP_InitProc(TBrowserWindow *self, TBrowserWindowClass *in_class, TBrowser *in_browser, TAWSWindow in_aws_mainframe, TAWSSplitter in_aws_splitter, TAWSPane in_aws_pane, TBrowserWindow *in_parent_window, slim_int in_device_type)
{
	TWindowLocalParam_BrowserLibVP lcprm;
	slim_pix lcprm_pix;
	BrowserWindow_InitProc next_proc;

	if(!TWindowLocalParam_BrowserLibVP_Init(&lcprm, in_browser))
		goto error_lcprm;
	lcprm_pix = TBrowserWindow_AppendLocalParam(self, &lcprm.fBase, sizeof(lcprm));
	if(slim_pix_nil == lcprm_pix)
		goto error_append_param;

	next_proc = TBrowser_BrowserLibVP_BackUpWindowInitProc(in_browser);

	if(next_proc){
		return (*next_proc)(self, in_class, in_browser, in_aws_mainframe, in_aws_splitter, in_aws_pane, in_parent_window, in_device_type);
	}

	return slim_true;
   
 error_append_param:
	TWindowLocalParam_BrowserLibVP_Tidy(&lcprm.fBase);
 error_lcprm:
	return slim_false;
}

struct TBRLocalParam_BrowserLibVP_ {
	TBRLocalParam fBase;
	TBrowserLib *fBrowserLib;
	BrowserWindow_InitProc fBackUpWindowInitProc;
	BrowserWindow_InitProc fBackUpViewerWindowInitProc;
	TBrowserLib_PlateVPNotifyPointerStatesProc fNotifyPointerStatesProc;
	TBrowserLib_NotifyVPTextSelectedProc fNotifyVPTextSelectedProc;

	/* VirtualPointer speed param */
	slim_int fDistance;
	slim_int fDisplayLengthForMaxSpeed;
	slim_int fMaxSpeedRatio;
};
typedef struct TBRLocalParam_BrowserLibVP_ TBRLocalParam_BrowserLibVP;

static void
TBRLocalParam_BrowserLibVP_Tidy(TBRLocalParam *self)
{
	TBRLocalParam_BrowserLibVP *param;
	TBrowser *browser;

	param = (TBRLocalParam_BrowserLibVP*)self;
	browser = TBrowserLib_Browser(param->fBrowserLib);
	SLIM_ASSERT(TBrowserWindow_BrowserLibVP_InitProc == browser->fBrowserWindowClass.fInitProc);
	browser->fBrowserWindowClass.fInitProc = param->fBackUpWindowInitProc;
	SLIM_ASSERT(TBrowserWindow_BrowserLibVP_InitProc == browser->fViewerWindowClass.fBase.fInitProc);
	browser->fViewerWindowClass.fBase.fInitProc = param->fBackUpViewerWindowInitProc;
}

static slim_bool
TBRLocalParam_BrowserLibVP_Init(TBRLocalParam_BrowserLibVP *self, TBrowserLib *in_brwlib)
{
	TBrowser *browser;

	browser = TBrowserLib_Browser(in_brwlib);
	slim_memset(self, 0, sizeof(TBRLocalParam_BrowserLibVP));
	if(!TBRLocalParam_Init(&self->fBase, SLIM_BRLCPRM_BROWSER_BRWLIB_VP, TBRLocalParam_BrowserLibVP_Tidy))
		goto error_init;

	self->fBrowserLib = in_brwlib;
	self->fBackUpWindowInitProc = browser->fBrowserWindowClass.fInitProc;
	browser->fBrowserWindowClass.fInitProc = TBrowserWindow_BrowserLibVP_InitProc;
	self->fBackUpViewerWindowInitProc = browser->fViewerWindowClass.fBase.fInitProc;
	browser->fViewerWindowClass.fBase.fInitProc = TBrowserWindow_BrowserLibVP_InitProc;
	self->fNotifyPointerStatesProc = slim_nil;
	self->fNotifyVPTextSelectedProc = slim_nil;

	self->fDistance = SLIM_VP_DISTANCE;
	self->fDisplayLengthForMaxSpeed = SLIM_VP_BASE_LENGTH_FOR_MAX_SPEED;
	self->fMaxSpeedRatio = SLIM_VP_MAX_SPEED_RATIO;
	return slim_true;

 error_init:
	return slim_false;
}


static BrowserWindow_InitProc
TBrowser_BrowserLibVP_BackUpWindowInitProc(TBrowser *self)
{
	TBRLocalParam_BrowserLibVP *param;
	slim_pix pix;
	BrowserWindow_InitProc proc;

	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_BROWSER_BRWLIB_VP);
	SLIM_ASSERT(slim_nil != pix);
	if(slim_pix_nil == pix)
		return slim_nil;
	param = (TBRLocalParam_BrowserLibVP*)TBrowser_LocateLocalParam(self, pix);
	proc = param->fBackUpWindowInitProc;
	TBrowser_UnlocateLocalParam(self, pix);
	return proc;
}

/* TODO move to common library */
static TBrowserLib *
TBrowser_BrowserLibVP_BrowserLib(TBrowser *self)
{
	TBRLocalParam_BrowserLibVP *param;
	slim_pix pix;
	TBrowserLib *brwlib;

	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_BROWSER_BRWLIB_VP);
	SLIM_ASSERT(slim_nil != pix);
	if(slim_pix_nil == pix)
		return slim_nil;
	param = (TBRLocalParam_BrowserLibVP*)TBrowser_LocateLocalParam(self, pix);
	brwlib = param->fBrowserLib;
	TBrowser_UnlocateLocalParam(self, pix);
	return brwlib;
}

static void
BrowserLib_PlateVP_WindowOnTimer(slim_opaque in_arg)
{
	TBrowserWindow *window = (TBrowserWindow*)in_arg;
	TBrowser *browser;
	TPointerHandler *pointer_handler;
	TBrowserTimerImpl impl;
	
	browser = TBrowserWindow_Browser(window);
	slim_memset(&impl, 0, sizeof(TBrowserTimerImpl)); /* Ugh! */
	impl.fUserData = (slim_opaque)TBrowser_BrowserLibVP_BrowserLib(browser);
	BrowserLib_KillTimer(&impl, TBrowserWindow_BrowserLibVP_BrowserTimer(window));
	TBrowserWindow_BrowserLibVP_SetBrowserTimer(window, slim_nil);
	pointer_handler = TBrowser_PlateVP_PointerHandler(browser);
	TPointerHandler_WindowOnTimer(pointer_handler, window);
}

static slim_bool
BrowserLib_PlateVP_WindowSetTimer(TPointerHandler *in_pointerhandler, TBrowserWindow *in_window, slim_int in_timeout, slim_opaque in_arg)
{
	TBrowserLib *brwlib = (TBrowserLib*)in_arg;
	TBrowserTimerImpl impl;
	TBrowserTimer timer;

	slim_memset(&impl, 0, sizeof(TBrowserTimerImpl)); /* Ugh! */
	impl.fUserData = (slim_opaque)brwlib;

	timer = TBrowserWindow_BrowserLibVP_BrowserTimer(in_window);
	if (slim_nil != timer) {
		BrowserLib_KillTimer(&impl, timer);
		TBrowserWindow_BrowserLibVP_SetBrowserTimer(in_window, slim_nil);
	}
	if (in_timeout < SLIM_INT_MAX) {
		timer = BrowserLib_SetTimer(&impl, in_timeout, BrowserLib_PlateVP_WindowOnTimer, (slim_opaque)in_window);
		if (slim_nil == timer) {
			return slim_false;
		}
		TBrowserWindow_BrowserLibVP_SetBrowserTimer(in_window, timer);
		TBrowser_WakeUpApplication(in_pointerhandler->fBrowser);
	}
	return slim_true;
}

static void
BrowserLib_PlateVP_NotifyPointerStatesProc(TBrowser *in_browser, TBrowserWindow *in_window, slim_int in_x, slim_int in_y, slim_int in_shape, slim_bool in_show)
{
	TBRLocalParam_BrowserLibVP *param;
	slim_pix pix;
	TBrowserLib *brwlib;
	TBrowserLib_PlateVPNotifyPointerStatesProc proc;

	pix = TBrowser_FindLocalParam(in_browser, SLIM_BRLCPRM_BROWSER_BRWLIB_VP);
	SLIM_ASSERT(slim_nil != pix);
	if (slim_pix_nil == pix) {
		return;
	}
	param = (TBRLocalParam_BrowserLibVP*)TBrowser_LocateLocalParam(in_browser, pix);
	proc = param->fNotifyPointerStatesProc;
	brwlib = param->fBrowserLib;
	TBrowser_UnlocateLocalParam(in_browser, pix);

	if (slim_nil != proc) {
		(*proc)(brwlib, in_window, in_x, in_y, in_shape, in_show);
	}
}

static void
BrowserLib_PlateVP_NotifyTextSelectedProc(TBrowser *in_borwser, TBrowserWindow *in_window)
{
	TBRLocalParam_BrowserLibVP *param;
	slim_pix pix;
	TBrowserLib *brwlib;
	TBrowserLib_NotifyVPTextSelectedProc proc;

	pix = TBrowser_FindLocalParam(in_borwser, SLIM_BRLCPRM_BROWSER_BRWLIB_VP);
	SLIM_ASSERT(slim_nil != pix);
	if (slim_pix_nil == pix) {
		return;
	}
	param = (TBRLocalParam_BrowserLibVP*)TBrowser_LocateLocalParam(in_borwser, pix);
	proc = param->fNotifyVPTextSelectedProc;
	brwlib = param->fBrowserLib;
	TBrowser_UnlocateLocalParam(in_borwser, pix);

	if (slim_nil != proc) {
		(*proc)(brwlib, in_window);
	}
}

SLIM_API slim_bool
TBrowserLib_InitializePlateVP(TBrowserLib *self)
{
	TBrowser *browser;
	TPointerHandler *pointer_handler;
	TBRLocalParam_BrowserLibVP lcprm;
	slim_pix lcprm_pix;

	browser = TBrowserLib_Browser(self);

#ifdef BROWSERLIB_CONFIG_USE_UIEVENT_HANDLER
	if(!TBrowser_PlateVP_Initialize(browser, self->fUIEventHandler))
		goto error_init;
#else
	if(!TBrowser_PlateVP_Initialize(browser, slim_nil))
		goto error_init;
#endif

	if(!TBRLocalParam_BrowserLibVP_Init(&lcprm, self))
		goto error_lcprm;
	lcprm_pix = TBrowser_AppendLocalParam(browser, &lcprm.fBase, sizeof(lcprm));
	if(slim_pix_nil == lcprm_pix)
		goto error_append_param;

	pointer_handler = TBrowser_PlateVP_PointerHandler(browser);
	TPointerHandler_SetWindowSetTimerProc(pointer_handler, BrowserLib_PlateVP_WindowSetTimer, (slim_opaque)self);

	TBrowser_PlateVP_SetNotifyPointerStatesProc(browser, BrowserLib_PlateVP_NotifyPointerStatesProc);
	TBrowser_PlateVP_SetNotifyTextSelectedProc(browser, BrowserLib_PlateVP_NotifyTextSelectedProc);

	TBrowserLib_SetProperty(self, BROWSERLIB_PROPERTY_VP_FRAMESET_OPERATION_MODE, (slim_opaque)SLIM_POINTER_HANDLER_FRAMESET_MODE_SELECT_FOCUS);
	return slim_true;
	
 error_append_param:
	TBRLocalParam_BrowserLibVP_Tidy(&lcprm.fBase);
 error_lcprm:
	TBrowser_PlateVP_Finalize(browser);
 error_init:
	return slim_false;
}


SLIM_API void
TBrowserLib_FinalizePlateVP(TBrowserLib *self)
{
	TBrowser *browser;
	slim_pix pix;

	browser = TBrowserLib_Browser(self);
	pix = TBrowser_FindLocalParam(browser, SLIM_BRLCPRM_BROWSER_BRWLIB_VP);
	SLIM_ASSERT(slim_nil != pix);
	TBrowser_DeleteLocalParam(browser, pix);

	TBrowser_PlateVP_Finalize(browser);
}


SLIM_API void
TBrowserLib_PlateVP_WindowShowVP(TBrowserLib *self, TBrowserWindow *in_window, slim_bool in_show)
{
	TBrowser_PlateVP_WindowSetShow(TBrowserLib_Browser(self), in_window, in_show);
}

SLIM_API void
TBrowserLib_PlateVP_WindowSetVPOption(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_option)
{
	/* TODO */
}

SLIM_API void
TBrowserLib_PlateVP_WindowGetVPStatus(TBrowserLib *self, TBrowserWindow *in_window, slim_int *out_x, slim_int *out_y, slim_int *out_style)
{
	TPointerHandler *pointer_handler;
	TBrowser *browser = TBrowserLib_Browser(self);
	slim_int mode;
	pointer_handler = TBrowser_PlateVP_PointerHandler(browser);

	TPointerHandler_GetPointerStates(pointer_handler, in_window, out_x, out_y, &mode, out_style);
	/* TODO adjust parameter */
}

SLIM_API void
TBrowserLib_PlateVP_WindowSetVPMode(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_mode)
{
	TPointerHandler *pointer_handler;
	TBrowser *browser = TBrowserLib_Browser(self);
	pointer_handler = TBrowser_PlateVP_PointerHandler(browser);

	switch(in_mode){
	case BROWSERLIB_PLATEVP_MODE_NORMAL:
		TPointerHandler_SetMouseDragMode(pointer_handler, in_window, slim_false);
		break;
	case BROWSERLIB_PLATEVP_MODE_DRAG:
		TPointerHandler_SetMouseDragMode(pointer_handler, in_window, slim_true);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

SLIM_API void
TBrowserLib_PlateVP_SetUseSoftCursor(TBrowserLib *self, slim_bool in_use)
{
	TBrowser *browser;

	browser = TBrowserLib_Browser(self);
	TBrowser_PlateVP_SetUseSoftCursor(browser, in_use);
}

SLIM_API void
TBrowserLib_PlateVP_WindowEnableVP(TBrowserLib *self, TBrowserWindow *in_window, slim_bool in_enable)
{
	TBrowser_PlateVP_WindowSetEnable(TBrowserLib_Browser(self), in_window, in_enable);
}

SLIM_API slim_bool
TBrowserLib_PlateVP_WindowIsEnableVP(TBrowserLib *self, TBrowserWindow *in_window)
{
	return TBrowser_PlateVP_WindowIsEnable(TBrowserLib_Browser(self), in_window);
}

SLIM_API void
TBrowserLib_PlateVP_WindowClearVPState(TBrowserLib *self, TBrowserWindow *in_window)
{
	TPointerHandler_WindowClearState(TBrowser_PlateVP_PointerHandler(TBrowserLib_Browser(self)), in_window);
}

void
TBrowserLib_PlateVP_GetVPPref(TBrowserLib *self, TPointerHandlerPref *out_pref)
{
	TPointerHandler_GetPref(TBrowser_PlateVP_PointerHandler(TBrowserLib_Browser(self)), out_pref);
}

void
TBrowserLib_PlateVP_SetVPPref(TBrowserLib *self, TPointerHandlerPref *in_pref)
{
	TPointerHandler_SetPref(TBrowser_PlateVP_PointerHandler(TBrowserLib_Browser(self)), in_pref);
}

SLIM_API void
TBrowserLib_PlateVP_SetNotifyPointerStatesProc(TBrowserLib *self, TBrowserLib_PlateVPNotifyPointerStatesProc in_proc)
{
	TBRLocalParam_BrowserLibVP *param;
	TBrowser *browser;
	slim_pix pix;

	browser = TBrowserLib_Browser(self);
	pix = TBrowser_FindLocalParam(browser, SLIM_BRLCPRM_BROWSER_BRWLIB_VP);
	SLIM_ASSERT(slim_nil != pix);
	if(slim_pix_nil == pix) {
		return;
	}
	param = (TBRLocalParam_BrowserLibVP*)TBrowser_LocateLocalParam(browser, pix);
	param->fNotifyPointerStatesProc= in_proc;
	TBrowser_UnlocateLocalParam(browser, pix);
}

SLIM_API void
TBrowserLib_PlateVP_SetNotifyVPTextSelectedProc(TBrowserLib *self, TBrowserLib_NotifyVPTextSelectedProc in_proc)
{
	TBRLocalParam_BrowserLibVP *param;
	TBrowser *browser;
	slim_pix pix;

	browser = TBrowserLib_Browser(self);
	pix = TBrowser_FindLocalParam(browser, SLIM_BRLCPRM_BROWSER_BRWLIB_VP);
	SLIM_ASSERT(slim_nil != pix);
	if(slim_pix_nil == pix)
		return;
	param = (TBRLocalParam_BrowserLibVP*)TBrowser_LocateLocalParam(browser, pix);
	param->fNotifyVPTextSelectedProc = in_proc;
	TBrowser_UnlocateLocalParam(browser, pix);
}

SLIM_API void
TBrowserLib_PlateVP_WindowMoveCursorTo(TBrowserLib *self, TBrowserWindow *in_window, slim_int in_x, slim_int in_y)
{
	TPointerHandler *pointer_handler;
	TBrowser *browser = TBrowserLib_Browser(self);
	pointer_handler = TBrowser_PlateVP_PointerHandler(browser);

	TPointerHandler_WindowMoveCursorTo(pointer_handler, in_window, in_x, in_y);
}

void
TBrowserLib_PlateVP_PropertySetVPDistance(TBrowserLib *self, slim_int in_set)
{
	TPointerHandler *pointer;
	TPointerHandlerPref pref;
	TBrowser *browser;
	TBRLocalParam_BrowserLibVP *param;
	slim_pix pix;
	slim_int length, ratio;

	browser = TBrowserLib_Browser(self);
	pix = TBrowser_FindLocalParam(browser, SLIM_BRLCPRM_BROWSER_BRWLIB_VP);
	SLIM_ASSERT(slim_nil != pix);
	if (slim_pix_nil == pix) {
		return;
	}
	param = (TBRLocalParam_BrowserLibVP*)TBrowser_LocateLocalParam(browser, pix);
	param->fDistance = in_set;
	length = param->fDisplayLengthForMaxSpeed;
	ratio = param->fMaxSpeedRatio;
	TBrowser_UnlocateLocalParam(browser, pix);

	pointer = TBrowser_VirtualPointer_PointerHandler(TBrowserLib_Browser(self));
	TPointerHandler_GetPref(pointer, &pref);
	TPointerHandlerPref_SetCursorAcceleration(&pref, in_set, length, ratio);
	TPointerHandler_SetPref(pointer, &pref);
}

void
TBrowserLib_PlateVP_PropertySetVPMaxSpeedRatio(TBrowserLib *self, slim_int in_set)
{
	TPointerHandler *pointer;
	TPointerHandlerPref pref;
	TBrowser *browser;
	TBRLocalParam_BrowserLibVP *param;
	slim_pix pix;
	slim_int dist, length;

	browser = TBrowserLib_Browser(self);
	pix = TBrowser_FindLocalParam(browser, SLIM_BRLCPRM_BROWSER_BRWLIB_VP);
	SLIM_ASSERT(slim_nil != pix);
	if (slim_pix_nil == pix) {
		return;
	}
	param = (TBRLocalParam_BrowserLibVP*)TBrowser_LocateLocalParam(browser, pix);
	dist = param->fDistance;
	length = param->fDisplayLengthForMaxSpeed;
	param->fMaxSpeedRatio = in_set;
	TBrowser_UnlocateLocalParam(browser, pix);

	pointer = TBrowser_VirtualPointer_PointerHandler(TBrowserLib_Browser(self));
	TPointerHandler_GetPref(pointer, &pref);
	TPointerHandlerPref_SetCursorAcceleration(&pref, dist, length, in_set);
	TPointerHandler_SetPref(pointer, &pref);
}

void
TBrowserLib_PlateVP_PropertySetVPDisplayLength(TBrowserLib *self, slim_int in_set)
{
	TPointerHandler *pointer;
	TPointerHandlerPref pref;
	TBrowser *browser;
	TBRLocalParam_BrowserLibVP *param;
	slim_pix pix;
	slim_int dist, ratio;

	browser = TBrowserLib_Browser(self);
	pix = TBrowser_FindLocalParam(browser, SLIM_BRLCPRM_BROWSER_BRWLIB_VP);
	SLIM_ASSERT(slim_nil != pix);
	if (slim_pix_nil == pix) {
		return;
	}
	param = (TBRLocalParam_BrowserLibVP*)TBrowser_LocateLocalParam(browser, pix);
	dist = param->fDistance;
	param->fDisplayLengthForMaxSpeed = in_set;
	ratio = param->fMaxSpeedRatio;
	TBrowser_UnlocateLocalParam(browser, pix);

	pointer = TBrowser_VirtualPointer_PointerHandler(TBrowserLib_Browser(self));
	TPointerHandler_GetPref(pointer, &pref);
	TPointerHandlerPref_SetCursorAcceleration(&pref, dist, in_set, ratio);
	TPointerHandler_SetPref(pointer, &pref);
}

SLIM_API slim_bool
TBrowserLib_PlateVP_WindowFindNearlyTarget(TBrowserLib *self, TBrowserWindow *in_window, TBrowserPane **out_pane, slim_pix *out_pix)
{
	TPointerHandler *pointer_handler;
	TBrowser *browser = TBrowserLib_Browser(self);

	pointer_handler = TBrowser_PlateVP_PointerHandler(browser);
	return TPointerHandler_WindowFindNearlyTarget(pointer_handler, in_window, out_pane, out_pix);
}

SLIM_API slim_bool
TBrowserLib_PlateVP_WindowSetFocusToNearlyTarget(TBrowserLib *self, TBrowserWindow *in_window)
{
	TPointerHandler *pointer_handler;
	TBrowser *browser = TBrowserLib_Browser(self);

	pointer_handler = TBrowser_PlateVP_PointerHandler(browser);
	return TPointerHandler_WindowSetFocusToNearlyTarget(pointer_handler, in_window);
}

SLIM_API slim_bool
TBrowserLib_PlateVP_WindowMoveCursorToNearlyFocusedTarget(TBrowserLib *self, TBrowserWindow *in_window)
{
	TPointerHandler *pointer_handler;
	TBrowser *browser = TBrowserLib_Browser(self);

	pointer_handler = TBrowser_PlateVP_PointerHandler(browser);
	return TPointerHandler_WindowMoveCursorToNearlyFocusedTarget(pointer_handler, in_window);
}

void
TBrowserLib_PlateVP_PropertySetVPFocusRange(TBrowserLib *self, slim_int in_set)
{
	TPointerHandler *pointer;
	TPointerHandlerPref pref;

	pointer = TBrowser_VirtualPointer_PointerHandler(TBrowserLib_Browser(self));
	TPointerHandler_GetPref(pointer, &pref);
	pref.fFocusedAreaLength = in_set;
	TPointerHandler_SetPref(pointer, &pref);
}

void
TBrowserLib_PlateVP_PropertySetVPFramesetOperationMode(TBrowserLib *self, slim_int in_set)
{
	TPointerHandler *pointer;
	TPointerHandlerPref pref;

	/* Smart Frame Operation is unsupported */
	SLIM_ASSERT(in_set != SLIM_POINTER_HANDLER_FRAMESET_MODE_SFO);
	if (in_set == SLIM_POINTER_HANDLER_FRAMESET_MODE_SFO) {
		in_set = SLIM_POINTER_HANDLER_FRAMESET_MODE_SELECT_FOCUS;
	}

	pointer = TBrowser_VirtualPointer_PointerHandler(TBrowserLib_Browser(self));
	TPointerHandler_GetPref(pointer, &pref);
	pref.fFrameSetMode = in_set;
	TPointerHandler_SetPref(pointer, &pref);

}
void
TBrowserLib_PlateVP_PropertySetVPBehaviorVersion(TBrowserLib *self, slim_int in_set)
{
	TPointerHandler *pointer;
	TPointerHandlerPref pref;

	pointer = TBrowser_VirtualPointer_PointerHandler(TBrowserLib_Browser(self));
	TPointerHandler_GetPref(pointer, &pref);
	pref.fBehaviorVersion = in_set;
	TPointerHandler_SetPref(pointer, &pref);
}

#endif /* BROWSERLIB_CONFIG_USE_VIRTUAL_POINTER */
