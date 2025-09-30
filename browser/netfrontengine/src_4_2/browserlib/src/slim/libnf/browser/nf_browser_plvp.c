/*
	nf_browser_plvp.c
	Copyright(c) 2006-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
/** 
 * @file  nf_browser_plvp.c
 * @brief plate + VirtualPointer support.
 */
#include <slim/libwww.h>
#include <slim/libnf.h>

#include <slim/libplate.h>
#include <slim/private/libplate.h>

#define TBrowserWindow_LockLocalParam(self, pix) (TBrowser_LockLocalParam(TBrowserWindow_Browser(self), (pix)))
#define TBrowserWindow_UnlockLocalParam(self, pix) (TBrowser_UnlockLocalParam(TBrowserWindow_Browser(self), (pix)))
#define TBrowserWindow_LocateLocalParam(self, pix) (TBrowser_LocateLocalParam(TBrowserWindow_Browser(self), (pix)))
#define TBrowserWindow_UnlocateLocalParam(self, pix) (TBrowser_UnlocateLocalParam(TBrowserWindow_Browser(self), (pix)))

/*******************************************************************************************/

/*
 * TBrowser_PlateVP API
 */

#ifdef SLIM_CONFIG_USE_PLATE
#ifdef SLIM_CONFIG_USE_VIRTUALPOINTER

/* Ugh! TODO register VP specific cursor shape to plate and remove this trick */
static slim_int
slim_plate_vp_shape_to_plate_shape(slim_int in_vp_shape)
{
	slim_int plate_shape;

	switch(in_vp_shape){
	case SLIM_CURSOR_SHAPE_VP_CONTEXT_MENU:
		plate_shape = SLIM_CURSOR_SHAPE_ZOOM_IN;
		break;
	case SLIM_CURSOR_SHAPE_VP_DRAG:
		plate_shape = SLIM_CURSOR_SHAPE_GRAB;
		break;
	case SLIM_CURSOR_SHAPE_VP_DRAGGING_DEFAULT:
		plate_shape = SLIM_CURSOR_SHAPE_GRABBING;
		break;
	case SLIM_CURSOR_SHAPE_VP_DRAG_TEXT:
		plate_shape = SLIM_CURSOR_SHAPE_TEXT;
		break;
	case SLIM_CURSOR_SHAPE_VP_DRAGGING_TEXT:
		plate_shape = SLIM_CURSOR_SHAPE_TEXT;
		break;
	case SLIM_CURSOR_SHAPE_VP_DRAGGING_VERTICAL_TEXT:
		plate_shape = SLIM_CURSOR_SHAPE_VERTICAL_TEXT;
		break;
	case SLIM_CURSOR_SHAPE_VP_LOADING:
		plate_shape = SLIM_CURSOR_SHAPE_WAIT;
		break;
	case SLIM_CURSOR_SHAPE_VP_TEXTBOX:
		plate_shape = SLIM_CURSOR_SHAPE_TEXT;
		break;
	default:
		plate_shape = in_vp_shape;
		break;
	}
	return plate_shape;
}

extern SLIM_ROM slim_byte cSlim_BrowserPlateVP_LCPRM_BROWSER;
extern SLIM_ROM slim_byte cSlim_BrowserPlateVP_LCPRM_WINDOW;

#define SLIM_BRLCPRM_BROWSER_PLATE_VP (SLIM_BRLCPRM_USER_start + (slim_int)&(cSlim_BrowserPlateVP_LCPRM_BROWSER))
#define SLIM_BRLCPRM_WINDOW_PLATE_VP (SLIM_BRLCPRM_USER_start + (slim_int)&(cSlim_BrowserPlateVP_LCPRM_WINDOW))


SLIM_ROM slim_byte cSlim_BrowserPlateVP_LCPRM_BROWSER = 0;
SLIM_ROM slim_byte cSlim_BrowserPlateVP_LCPRM_WINDOW = 0;

static BrowserWindow_InitProc TBrowser_PlateVP_BackUpWindowInitProc(TBrowser *self);
static BrowserWindow_InitProc TBrowser_PlateVP_BackUpViewerWindowInitProc(TBrowser *self);
static void Browser_PlateVP_AWSSetCursor(TAWSWindow in_window, TAWSPane in_pane, TAWSCursorInfo *in_info);
static void Browser_PlateVP_PWSNotifyEnterControl(TAWSPane in_pane, TAWSControl in_control, slim_opaque in_arg);
static slim_bool Browser_PlateVP_AWSApplyFrameSetSchema(TAWSWindow in_window, TAWSSplitter in_base_splitter, TAWSPane in_base_pane, TFrameSetSchema *in_schema, TAWSSplitter *in_splitter, TAWSPane *in_pane);
static void Browser_PlateVP_AWSCancelFrameSetSchema(TAWSWindow in_window, TAWSSplitter in_base_splitter, TAWSPane in_base_pane);
static slim_bool Browser_PlateVP_AWSSelectPane(TAWSWindow in_window, TAWSSplitter in_root_splitter, TAWSPane in_root_pane, TAWSPane in_parent_pane, TAWSSplitter in_splitter, TAWSPane in_pane, slim_bool in_select);

static void TBrowser_PlateVP_WindowUpdatePointerStates(TBrowser *self, TBrowserWindow *in_window);
static void TBrowser_PlateVP_WindowNotifyTextSelected(TBrowser *self, TBrowserWindow *in_window);

static slim_int TBrowser_PlateVP_WindowQueryCursorShape(TBrowser *self, TBrowserWindow *in_window);

struct TWindowLocalParam_PlateVP_ {
	TBRLocalParam fBase;
	slim_bool fEnable;
	slim_bool fShow;
	slim_bool fActive;
	slim_int fPointerState;
	slim_int fAppState;
	slim_int fCursorShape;
	slim_int fPointerShape;
};
typedef struct TWindowLocalParam_PlateVP_ TWindowLocalParam_PlateVP;

static void
TWindowLocalParam_PlateVP_Tidy(TBRLocalParam *self)
{
}

static slim_bool
TWindowLocalParam_PlateVP_Init(TWindowLocalParam_PlateVP *self, TBrowser *in_browser)
{
	if(!TBRLocalParam_Init(&self->fBase, SLIM_BRLCPRM_WINDOW_PLATE_VP, TWindowLocalParam_PlateVP_Tidy))
		goto error_init;

	self->fEnable = slim_false;
	self->fShow = slim_true;
	self->fActive = slim_true;
	self->fPointerState = SLIM_POINTER_HANDLER_STATE_NORMAL;
	self->fAppState = SLIM_BROWSER_PLATE_VP_APP_STATE_NONE;
	self->fCursorShape = SLIM_CURSOR_SHAPE_DEFAULT;
	self->fPointerShape = SLIM_CURSOR_SHAPE_DEFAULT;
	return slim_true;

 error_init:
	return slim_false;
}

static slim_bool
TBrowserWindow_PlateVP_InitProc(TBrowserWindow *self, TBrowserWindowClass *in_class, TBrowser *in_browser, TAWSWindow in_aws_mainframe, TAWSSplitter in_aws_splitter, TAWSPane in_aws_pane, TBrowserWindow *in_parent_window, slim_int in_device_type)
{
	TWindowLocalParam_PlateVP lcprm;
	slim_pix lcprm_pix;
	BrowserWindow_InitProc next_proc;
	slim_bool enable_vp, use_softcursor;

	if(!TWindowLocalParam_PlateVP_Init(&lcprm, in_browser))
		goto error_lcprm;
	lcprm_pix = TBrowserWindow_AppendLocalParam(self, &lcprm.fBase, sizeof(lcprm));
	if(slim_pix_nil == lcprm_pix)
		goto error_append_param;

	if (in_parent_window != slim_nil) {
		enable_vp = TBrowser_PlateVP_WindowIsEnable(in_browser, in_parent_window);
		use_softcursor = TBrowser_PlateVP_UseSoftCursor(in_browser);
		if (use_softcursor) {
			/**
			 * Limitation <artf25516> SoftCursor is not displayed when window is generated at the time of SoftCursor use.
			 * The cursor of plate will be drawn by window in in process of creation,
			 * if UseSoftCursor is true when window is created by WithInherit. 
			 * It is Guard to turn OFF SetUseSoftCursor temporarily.
			 */
			TBrowser_PlateVP_SetUseSoftCursor(in_browser, slim_false);
			TBrowser_PlateVP_WindowSetEnable(in_browser, self, enable_vp);
			TBrowser_PlateVP_SetUseSoftCursor(in_browser, slim_true);
		} else {
			TBrowser_PlateVP_WindowSetEnable(in_browser, self, enable_vp);
		}
	}

	next_proc = TBrowser_PlateVP_BackUpWindowInitProc(in_browser);

	if(next_proc){
		return (*next_proc)(self, in_class, in_browser, in_aws_mainframe, in_aws_splitter, in_aws_pane, in_parent_window, in_device_type);
	}

	return slim_true;
   
 error_append_param:
	TWindowLocalParam_PlateVP_Tidy(&lcprm.fBase);
 error_lcprm:
	return slim_false;
}

static slim_bool
ViewerWindow_PlateVP_InitProc(TBrowserWindow *self, TBrowserWindowClass *in_class, TBrowser *in_browser, TAWSWindow in_aws_mainframe, TAWSSplitter in_aws_splitter, TAWSPane in_aws_pane, TBrowserWindow *in_parent_window, slim_int in_device_type)
{
	TWindowLocalParam_PlateVP lcprm;
	slim_pix lcprm_pix;
	BrowserWindow_InitProc next_proc;
	slim_bool enable_vp, use_softcursor;

	if(!TWindowLocalParam_PlateVP_Init(&lcprm, in_browser))
		goto error_lcprm;
	lcprm_pix = TBrowserWindow_AppendLocalParam(self, &lcprm.fBase, sizeof(lcprm));
	if(slim_pix_nil == lcprm_pix)
		goto error_append_param;

	if (in_parent_window != slim_nil) {
		enable_vp = TBrowser_PlateVP_WindowIsEnable(in_browser, in_parent_window);
		use_softcursor = TBrowser_PlateVP_UseSoftCursor(in_browser);
		if (use_softcursor) {
			/**
			 * Limitation <artf25516> SoftCursor is not displayed when window is generated at the time of SoftCursor use.
			 * The cursor of plate will be drawn by window in in process of creation,
			 * if UseSoftCursor is true when window is created by WithInherit. 
			 * It is Guard to turn OFF SetUseSoftCursor temporarily.
			 */
			TBrowser_PlateVP_SetUseSoftCursor(in_browser, slim_false);
			TBrowser_PlateVP_WindowSetEnable(in_browser, self, enable_vp);
			TBrowser_PlateVP_SetUseSoftCursor(in_browser, slim_true);
		} else {
			TBrowser_PlateVP_WindowSetEnable(in_browser, self, enable_vp);
		}
	}

	next_proc = TBrowser_PlateVP_BackUpViewerWindowInitProc(in_browser);

	if(next_proc){
		return (*next_proc)(self, in_class, in_browser, in_aws_mainframe, in_aws_splitter, in_aws_pane, in_parent_window, in_device_type);
	}

	return slim_true;
   
 error_append_param:
	TWindowLocalParam_PlateVP_Tidy(&lcprm.fBase);
 error_lcprm:
	return slim_false;
}

void
TBrowser_PlateVP_WindowSetCursorShape(TBrowser *self, TBrowserWindow *in_window, slim_int in_shape)
{
	TWindowLocalParam_PlateVP *param;
	slim_pix pix;

	pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_PLATE_VP);
	SLIM_ASSERT(slim_pix_nil != pix);
	if(slim_pix_nil == pix)
		return;
	param = (TWindowLocalParam_PlateVP*)TBrowserWindow_LocateLocalParam(in_window, pix);
	param->fCursorShape = in_shape;
	TBrowserWindow_UnlocateLocalParam(in_window, pix);
}

SLIM_API slim_int
TBrowser_PlateVP_WindowCursorShape(TBrowser *self, TBrowserWindow *in_window)
{
	TWindowLocalParam_PlateVP *param;
	slim_pix pix;
	slim_int shape;

	pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_PLATE_VP);
	SLIM_ASSERT(slim_pix_nil != pix);
	if(slim_pix_nil == pix)
		return slim_false;
	param = (TWindowLocalParam_PlateVP*)TBrowserWindow_LocateLocalParam(in_window, pix);
	shape = param->fCursorShape;
	TBrowserWindow_UnlocateLocalParam(in_window, pix);
	return shape;
}

slim_int
TBrowser_PlateVP_WindowPointerShape(TBrowser *self, TBrowserWindow *in_window)
{
	TWindowLocalParam_PlateVP *param;
	slim_pix pix;
	slim_int shape;

	pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_PLATE_VP);
	SLIM_ASSERT(slim_pix_nil != pix);
	if(slim_pix_nil == pix)
		return slim_false;
	param = (TWindowLocalParam_PlateVP*)TBrowserWindow_LocateLocalParam(in_window, pix);
	shape = param->fPointerShape;
	TBrowserWindow_UnlocateLocalParam(in_window, pix);
	return shape;
}

SLIM_API void
TBrowser_PlateVP_WindowSetEnable(TBrowser *self, TBrowserWindow *in_window, slim_bool in_enable)
{
	TWindowLocalParam_PlateVP *param;
	slim_pix pix;

	pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_PLATE_VP);
	SLIM_ASSERT(slim_pix_nil != pix);
	if(slim_pix_nil == pix)
		return;
	param = (TWindowLocalParam_PlateVP*)TBrowserWindow_LocateLocalParam(in_window, pix);
	param->fEnable = in_enable;
	TBrowserWindow_UnlocateLocalParam(in_window, pix);

	if(!in_enable)
		TPointerHandler_WindowClearState(TBrowser_PlateVP_PointerHandler(self), in_window);

	TBrowser_PlateVP_WindowUpdatePointerStates(self, in_window);
}

SLIM_API slim_bool
TBrowser_PlateVP_WindowIsEnable(TBrowser *self, TBrowserWindow *in_window)
{
	TWindowLocalParam_PlateVP *param;
	slim_pix pix;
	slim_bool ret;

	pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_PLATE_VP);
	SLIM_ASSERT(slim_pix_nil != pix);
	if(slim_pix_nil == pix)
		return slim_false;
	param = (TWindowLocalParam_PlateVP*)TBrowserWindow_LocateLocalParam(in_window, pix);
	ret = param->fEnable;
	TBrowserWindow_UnlocateLocalParam(in_window, pix);
	return ret;
}

SLIM_API void
TBrowser_PlateVP_WindowSetShow(TBrowser *self, TBrowserWindow *in_window, slim_bool in_show)
{
	TWindowLocalParam_PlateVP *param;
	slim_pix pix;

	pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_PLATE_VP);
	SLIM_ASSERT(slim_pix_nil != pix);
	if(slim_pix_nil == pix)
		return;
	param = (TWindowLocalParam_PlateVP*)TBrowserWindow_LocateLocalParam(in_window, pix);
	param->fShow = in_show;
	TBrowserWindow_UnlocateLocalParam(in_window, pix);

	TBrowser_PlateVP_WindowUpdatePointerStates(self, in_window);
}

SLIM_API slim_bool
TBrowser_PlateVP_WindowIsShowing(TBrowser *self, TBrowserWindow *in_window)
{
	TWindowLocalParam_PlateVP *param;
	slim_pix pix;
	slim_bool ret;

	pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_PLATE_VP);
	SLIM_ASSERT(slim_pix_nil != pix);
	if(slim_pix_nil == pix)
		return slim_false;
	param = (TWindowLocalParam_PlateVP*)TBrowserWindow_LocateLocalParam(in_window, pix);
	ret = param->fShow;
	TBrowserWindow_UnlocateLocalParam(in_window, pix);
	return ret;
}

void
TBrowser_PlateVP_WindowSetActive(TBrowser *self, TBrowserWindow *in_window, slim_bool in_active)
{
	TWindowLocalParam_PlateVP *param;
	slim_pix pix;

	pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_PLATE_VP);
	SLIM_ASSERT(slim_pix_nil != pix);
	if(slim_pix_nil == pix)
		return;
	param = (TWindowLocalParam_PlateVP*)TBrowserWindow_LocateLocalParam(in_window, pix);
	param->fActive = in_active;
	TBrowserWindow_UnlocateLocalParam(in_window, pix);

	TBrowser_PlateVP_WindowUpdatePointerStates(self, in_window);
}

slim_bool
TBrowser_PlateVP_WindowIsActive(TBrowser *self, TBrowserWindow *in_window)
{
	TWindowLocalParam_PlateVP *param;
	slim_pix pix;
	slim_bool ret;

	pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_PLATE_VP);
	SLIM_ASSERT(slim_pix_nil != pix);
	if(slim_pix_nil == pix)
		return slim_false;
	param = (TWindowLocalParam_PlateVP*)TBrowserWindow_LocateLocalParam(in_window, pix);
	ret = param->fActive;
	TBrowserWindow_UnlocateLocalParam(in_window, pix);
	return ret;
}

SLIM_API void
TBrowser_PlateVP_WindowSetAppState(TBrowser *self, TBrowserWindow *in_window, slim_int in_state)
{
	TWindowLocalParam_PlateVP *param;
	slim_int old_state;
	slim_pix pix;

	pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_PLATE_VP);
	SLIM_ASSERT(slim_pix_nil != pix);
	if(slim_pix_nil == pix)
		return;
	param = (TWindowLocalParam_PlateVP*)TBrowserWindow_LocateLocalParam(in_window, pix);
	old_state = param->fAppState;
	param->fAppState = in_state;
	TBrowserWindow_UnlocateLocalParam(in_window, pix);

	if(old_state != in_state){
		TBrowser_PlateVP_WindowUpdatePointerStates(self, in_window);
	}
}

slim_int
TBrowser_PlateVP_WindowAppState(TBrowser *self, TBrowserWindow *in_window)
{
	TWindowLocalParam_PlateVP *param;
	slim_int state;
	slim_pix pix;

	pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_PLATE_VP);
	SLIM_ASSERT(slim_pix_nil != pix);
	if(slim_pix_nil == pix)
		return SLIM_BROWSER_PLATE_VP_APP_STATE_NONE; /* Ugh! */
	param = (TWindowLocalParam_PlateVP*)TBrowserWindow_LocateLocalParam(in_window, pix);
	state = param->fAppState;
	TBrowserWindow_UnlocateLocalParam(in_window, pix);

	return state;
}

struct TBRLocalParam_PlateVP_ {
	TBRLocalParam fBase;
	TUIEventHandler *fUIEventHandler;
	BrowserWindow_InitProc fBackUpWindowInitProc;
	BrowserWindow_InitProc fBackUpViewerWindowInitProc;
	void (*fBackUpSetCursorProc)(TAWSWindow in_window, TAWSPane in_pane, TAWSCursorInfo *in_info);
	TPLGlobalContext_NotifyEnterControlProc fBackUpNotifyEnterControlProc;
	slim_opaque fBackUpNotifyEnterControlArg;
	slim_bool (*fBackUpApplyFrameSetSchemaProc)(TAWSWindow in_window, TAWSSplitter in_base_splitter, TAWSPane in_base_pane, TFrameSetSchema *in_schema, TAWSSplitter *in_splitter, TAWSPane *in_pane);
	void (*fBackUpCancelFrameSetSchemaProc)(TAWSWindow in_window, TAWSSplitter in_base_splitter, TAWSPane in_base_pane);
	slim_bool (*fBackUpSelectPaneProc)(TAWSWindow in_window, TAWSSplitter in_root_splitter, TAWSPane in_root_pane, TAWSPane in_parent_pane, TAWSSplitter in_splitter, TAWSPane in_pane, slim_bool in_select);
	UIEventHandler_FilterProc fDOMBackupEventFilterProc[SLIM_NF_BRUIEV_EVENTS];
	UIEventHandler_FilterProc fAppBackupEventFilterProc[SLIM_NF_BRUIEV_EVENTS];
	UIEventHandler_HandleProc fAppBackupEventHandleProc[SLIM_NF_BRUIEV_EVENTS];
	slim_bool fUseSoftCursor;
	TBrowserPlateVPNotifyPointerStatesProc fNotifyPointerStatesProc;
	TBrowserPlateVPNotifyTextSelectedProc fNotifyTextSelectedProc;
	PlateVP_BackUpFocusColorProc fBackUpFocusColorProc;
};
typedef struct TBRLocalParam_PlateVP_ TBRLocalParam_PlateVP;

static void
TBRLocalParam_PlateVP_Tidy(TBRLocalParam *self)
{
	TBRLocalParam_PlateVP *param;
	TBrowser *browser;
#ifdef SLIM_CONFIG_DEBUG
	TPLGlobalContext_NotifyEnterControlProc proc;
	slim_opaque arg;
#endif
	
	param = (TBRLocalParam_PlateVP*)self;
	browser = param->fUIEventHandler->fBrowser; /* Ugh! */
	
	SLIM_ASSERT(Browser_PlateVP_AWSSetCursor == ((browser->fAWSInterface[SLIM_AWS_DEVICE_DISPLAY])->fSetCursorProc)); /* TODO use macro */
	(browser->fAWSInterface[SLIM_AWS_DEVICE_DISPLAY])->fSetCursorProc = param->fBackUpSetCursorProc; /* TODO use macro */
#ifdef SLIM_CONFIG_DEBUG
	TPWSGlobalContext_GetNotifyControlProc(TBrowser_PWSGlobalContext(browser), &proc, &arg);
	SLIM_ASSERT(Browser_PlateVP_PWSNotifyEnterControl == proc);
#endif
	TPWSGlobalContext_SetNotifyControlProc(TBrowser_PWSGlobalContext(browser), param->fBackUpNotifyEnterControlProc, param->fBackUpNotifyEnterControlArg);
	SLIM_ASSERT(Browser_PlateVP_AWSApplyFrameSetSchema == ((browser->fAWSInterface[SLIM_AWS_DEVICE_DISPLAY])->fApplyFrameSetSchemaProc)); /* TODO use macro */
	(browser->fAWSInterface[SLIM_AWS_DEVICE_DISPLAY])->fApplyFrameSetSchemaProc = param->fBackUpApplyFrameSetSchemaProc; /* TODO use macro */
	SLIM_ASSERT(Browser_PlateVP_AWSCancelFrameSetSchema == ((browser->fAWSInterface[SLIM_AWS_DEVICE_DISPLAY])->fCancelFrameSetSchemaProc)); /* TODO use macro */
	(browser->fAWSInterface[SLIM_AWS_DEVICE_DISPLAY])->fCancelFrameSetSchemaProc = param->fBackUpCancelFrameSetSchemaProc; /* TODO use macro */
	SLIM_ASSERT(Browser_PlateVP_AWSSelectPane == ((browser->fAWSInterface[SLIM_AWS_DEVICE_DISPLAY])->fSelectPaneProc)); /* TODO use macro */
	(browser->fAWSInterface[SLIM_AWS_DEVICE_DISPLAY])->fSelectPaneProc = param->fBackUpSelectPaneProc; /* TODO use macro */
	SLIM_ASSERT(ViewerWindow_PlateVP_InitProc == browser->fViewerWindowClass.fBase.fInitProc); /* TODO use macro */
	browser->fViewerWindowClass.fBase.fInitProc = param->fBackUpViewerWindowInitProc;
	SLIM_ASSERT(TBrowserWindow_PlateVP_InitProc == browser->fBrowserWindowClass.fInitProc);
	browser->fBrowserWindowClass.fInitProc = param->fBackUpWindowInitProc;
}

static slim_bool
TBRLocalParam_PlateVP_Init(TBRLocalParam_PlateVP *self, TBrowser *in_browser, TUIEventHandler *in_uievent_handler)
{
	slim_int i;

	slim_memset(self, 0, sizeof(TBRLocalParam_PlateVP));
	if(!TBRLocalParam_Init(&self->fBase, SLIM_BRLCPRM_BROWSER_PLATE_VP, TBRLocalParam_PlateVP_Tidy))
		goto error_init;

	self->fBackUpWindowInitProc = in_browser->fBrowserWindowClass.fInitProc;
	in_browser->fBrowserWindowClass.fInitProc = TBrowserWindow_PlateVP_InitProc;
	self->fBackUpViewerWindowInitProc = in_browser->fViewerWindowClass.fBase.fInitProc;
	in_browser->fViewerWindowClass.fBase.fInitProc = ViewerWindow_PlateVP_InitProc;

	self->fBackUpSetCursorProc = (in_browser->fAWSInterface[SLIM_AWS_DEVICE_DISPLAY])->fSetCursorProc; /* TODO use macro */
	(in_browser->fAWSInterface[SLIM_AWS_DEVICE_DISPLAY])->fSetCursorProc = Browser_PlateVP_AWSSetCursor; /* TODO use macro */
	TPWSGlobalContext_GetNotifyControlProc(TBrowser_PWSGlobalContext(in_browser), &self->fBackUpNotifyEnterControlProc, &self->fBackUpNotifyEnterControlArg);
	TPWSGlobalContext_SetNotifyControlProc(TBrowser_PWSGlobalContext(in_browser), Browser_PlateVP_PWSNotifyEnterControl, slim_nil); /* TODO use macro */
	self->fBackUpApplyFrameSetSchemaProc = (in_browser->fAWSInterface[SLIM_AWS_DEVICE_DISPLAY])->fApplyFrameSetSchemaProc; /* TODO use macro */
	(in_browser->fAWSInterface[SLIM_AWS_DEVICE_DISPLAY])->fApplyFrameSetSchemaProc = Browser_PlateVP_AWSApplyFrameSetSchema; /* TODO use macro */
	self->fBackUpCancelFrameSetSchemaProc = (in_browser->fAWSInterface[SLIM_AWS_DEVICE_DISPLAY])->fCancelFrameSetSchemaProc; /* TODO use macro */
	(in_browser->fAWSInterface[SLIM_AWS_DEVICE_DISPLAY])->fCancelFrameSetSchemaProc = Browser_PlateVP_AWSCancelFrameSetSchema; /* TODO use macro */
	self->fBackUpSelectPaneProc = (in_browser->fAWSInterface[SLIM_AWS_DEVICE_DISPLAY])->fSelectPaneProc; /* TODO use macro */
	(in_browser->fAWSInterface[SLIM_AWS_DEVICE_DISPLAY])->fSelectPaneProc = Browser_PlateVP_AWSSelectPane; /* TODO use macro */

	self->fUIEventHandler = in_uievent_handler;
	self->fUseSoftCursor = slim_false;
	self->fNotifyPointerStatesProc = slim_nil;
	self->fNotifyTextSelectedProc = slim_nil;
	self->fBackUpFocusColorProc = slim_nil;

	/* Backup */
	for(i = 0; i < SLIM_NF_BRUIEV_EVENTS; i++){
		self->fDOMBackupEventFilterProc[i] = in_uievent_handler->fDOMDefaultEventFilterProc[i];
		self->fAppBackupEventFilterProc[i] = in_uievent_handler->fAppDefaultEventFilterProc[i];
		self->fAppBackupEventHandleProc[i] = in_uievent_handler->fAppDefaultEventHandleProc[i];
	}
	return slim_true;

 error_init:
	return slim_false;
}

SLIM_API TPointerHandler *
TBrowser_PlateVP_PointerHandler(TBrowser *self)
{
	return TBrowser_VirtualPointer_PointerHandler(self);
}


SLIM_API TUIEventHandler *
TBrowser_PlateVP_UIEventHandler(TBrowser *self)
{
	TUIEventHandler *result;
	TBRLocalParam_PlateVP *param;
	slim_pix pix;

	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_BROWSER_PLATE_VP);
	if(slim_pix_nil == pix)
		return slim_nil;

	param = (TBRLocalParam_PlateVP*)TBrowser_LocateLocalParam(self, pix);
	result = param->fUIEventHandler;
	TBrowser_UnlocateLocalParam(self, pix);
	return result;
}

slim_bool
TBrowser_PlateVP_UseSoftCursor(TBrowser *self)
{
	slim_bool result;
	TBRLocalParam_PlateVP *param;
	slim_pix pix;

	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_BROWSER_PLATE_VP);
	SLIM_ASSERT(slim_pix_nil != pix);
	if(slim_pix_nil == pix)
		return slim_false; 

	param = (TBRLocalParam_PlateVP*)TBrowser_LocateLocalParam(self, pix);
	result = param->fUseSoftCursor;
	TBrowser_UnlocateLocalParam(self, pix);
	return result;
}

static BrowserWindow_InitProc
TBrowser_PlateVP_BackUpWindowInitProc(TBrowser *self)
{
	TBRLocalParam_PlateVP *param;
	slim_pix pix;
	BrowserWindow_InitProc proc;

	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_BROWSER_PLATE_VP);
	SLIM_ASSERT(slim_pix_nil != pix);
	if(slim_pix_nil == pix)
		return slim_nil;
	param = (TBRLocalParam_PlateVP*)TBrowser_LocateLocalParam(self, pix);
	proc = param->fBackUpWindowInitProc;
	TBrowser_UnlocateLocalParam(self, pix);
	return proc;
}

static BrowserWindow_InitProc
TBrowser_PlateVP_BackUpViewerWindowInitProc(TBrowser *self)
{
	TBRLocalParam_PlateVP *param;
	slim_pix pix;
	BrowserWindow_InitProc proc;

	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_BROWSER_PLATE_VP);
	SLIM_ASSERT(slim_pix_nil != pix);
	if(slim_pix_nil == pix)
		return slim_nil;
	param = (TBRLocalParam_PlateVP*)TBrowser_LocateLocalParam(self, pix);
	proc = param->fBackUpViewerWindowInitProc;
	TBrowser_UnlocateLocalParam(self, pix);
	return proc;
}

static UIEventHandler_FilterProc
TBrowser_PlateVP_BackupDOMFilterProc(TBrowser *self, slim_int in_event_type)
{
	UIEventHandler_FilterProc proc;
	TBRLocalParam_PlateVP *param;
	slim_pix pix;

	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_BROWSER_PLATE_VP);
	if(slim_pix_nil == pix)
		return slim_nil;
	param = (TBRLocalParam_PlateVP*)TBrowser_LocateLocalParam(self, pix);
	proc = param->fDOMBackupEventFilterProc[in_event_type];
	TBrowser_UnlocateLocalParam(self, pix);
	return proc;
}

static UIEventHandler_FilterProc
TBrowser_PlateVP_BackupAppFilterProc(TBrowser *self, slim_int in_event_type)
{
	UIEventHandler_FilterProc proc;
	TBRLocalParam_PlateVP *param;
	slim_pix pix;

	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_BROWSER_PLATE_VP);
	if(slim_pix_nil == pix)
		return slim_nil;
	param = (TBRLocalParam_PlateVP*)TBrowser_LocateLocalParam(self, pix);
	proc = param->fAppBackupEventFilterProc[in_event_type];
	TBrowser_UnlocateLocalParam(self, pix);
	return proc;
}

static UIEventHandler_HandleProc
TBrowser_PlateVP_BackupAppHandleProc(TBrowser *self, slim_int in_event_type)
{
	UIEventHandler_HandleProc proc;
	TBRLocalParam_PlateVP *param;
	slim_pix pix;

	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_BROWSER_PLATE_VP);
	if(slim_pix_nil == pix)
		return slim_nil;
	param = (TBRLocalParam_PlateVP*)TBrowser_LocateLocalParam(self, pix);
	proc = param->fAppBackupEventHandleProc[in_event_type];
	TBrowser_UnlocateLocalParam(self, pix);
	return proc;
}

static void
TBrowser_PlateVP_SetBackUpFocusColor(TBrowser *self)
{
	TBRLocalParam_PlateVP *param;
	slim_pix pix;

	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_BROWSER_PLATE_VP);
	if(slim_pix_nil == pix){
		SLIM_ASSERT(slim_pix_nil != pix);
		return;
	}
	param = (TBRLocalParam_PlateVP*)TBrowser_LocateLocalParam(self, pix);
	param->fBackUpFocusColorProc = self->fPageEditorClass.fGetFocusColor;
	TBrowser_UnlocateLocalParam(self, pix);
}

static PlateVP_BackUpFocusColorProc
TBrowser_PlateVP_BackUpFocusColor(TBrowser *self)
{
	TBRLocalParam_PlateVP *param;
	PlateVP_BackUpFocusColorProc proc;
	slim_pix pix;

	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_BROWSER_PLATE_VP);
	if(slim_pix_nil == pix){
		SLIM_ASSERT(slim_pix_nil != pix);
		return slim_nil;
	}
	param = (TBRLocalParam_PlateVP*)TBrowser_LocateLocalParam(self, pix);
	proc = param->fBackUpFocusColorProc;
	TBrowser_UnlocateLocalParam(self, pix);

	return proc;
}

static slim_bool
Browser_PlateVP_KeyUIEventDOMFilter(TUIEventHandler *in_handler, TUIEvent *in_event)
{
	UIEventHandler_FilterProc next_proc;

	if (TBrowser_PlateVP_WindowIsEnable(TUIEvent_Browser(in_event), TUIEvent_BrowserWindow(in_event))) {
		switch (TUIEvent_EventType(in_event)) {
		case SLIM_NF_BRUIEV_KEYCHAR:
			if (TUIEvent_KeyChar(in_event) == SLIM_C('\r') || TUIEvent_KeyChar(in_event) == SLIM_C('\n')) {
				return slim_false;
			}
			break;
		case SLIM_NF_BRUIEV_KEYUP:
		case SLIM_NF_BRUIEV_KEYDOWN:
			switch (TUIEvent_KeyCode(in_event)) {
			case SLIM_VK_UP:
			case SLIM_VK_DOWN:
			case SLIM_VK_LEFT:
			case SLIM_VK_RIGHT:
			case SLIM_VK_ENTER:
				return slim_false;
			default:
				break;
			}
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}

	next_proc = TBrowser_PlateVP_BackupDOMFilterProc(TUIEvent_Browser(in_event), TUIEvent_EventType(in_event));
	if (slim_nil != next_proc) {
		return (*next_proc)(in_handler, in_event);
	} else {
		return UIEventFilter_DOMAccept(in_handler, in_event);
	}
}

static slim_bool
Browser_PlateVP_KeyUIEventAppFilter(TUIEventHandler *in_handler, TUIEvent *in_event)
{
	UIEventHandler_FilterProc next_proc;

	next_proc = TBrowser_PlateVP_BackupAppFilterProc(TUIEvent_Browser(in_event), TUIEvent_EventType(in_event));
	if(slim_nil != next_proc){
		return (*next_proc)(in_handler, in_event);
	}else{
		return UIEventFilter_AppDefault(in_handler, in_event);
	}
}

static slim_bool
Browser_PlateVP_KeyUIEventHandler(TUIEventHandler *in_handler, TUIEvent *in_event)
{
	TBrowser *browser;
	TBrowserWindow *window;
#ifndef SLIM_POINTER_HANDLER_CONFIG_NO_UIEVENT_HANDLER
	TPointerHandler *pointer_handler;
#endif  /*SLIM_POINTER_HANDLER_CONFIG_NO_UIEVENT_HANDLER*/
	UIEventHandler_HandleProc next_proc;
	slim_bool call_next;
#ifdef BROWSERLIB_NETTV_BILD
	TBrowserPane *rootpane;
	TURLString url;
	slim_char* s;
#endif
	browser = TUIEvent_Browser(in_event);
	window = TUIEvent_BrowserWindow(in_event);
#ifdef BROWSERLIB_NETTV_BILD
	rootpane = TBrowserWindow_RootPane(window);
	if (rootpane)		
	{
		url =  TBrowserPane_URL(rootpane);
		if (url){
			s = TURLString_Lock(url);
			TURLString_Unlock(url);
			if (s)
			{
				if (browser->fPref.fCustomHttp)
				{
					slim_char* s_ini = TURLString_Lock(browser->fPref.fCustomHttp);
					TURLString_Unlock(browser->fPref.fCustomHttp);
					if (s_ini)
					{
						if (slim_strncmp_nocase(s, s_ini, slim_strlen(s_ini))== 0)
						{
							return slim_false;
						}
					}
				}
			}
		}
		
	}
#endif
	if(TBrowser_PlateVP_WindowIsEnable(browser, window) && TBrowser_PlateVP_WindowIsActive(browser, window)){
#ifndef SLIM_POINTER_HANDLER_CONFIG_NO_UIEVENT_HANDLER		
		pointer_handler = TBrowser_PlateVP_PointerHandler(browser);
		call_next = TPointerHandler_HandleUIEvent(pointer_handler, in_event);
#endif  /*SLIM_POINTER_HANDLER_CONFIG_NO_UIEVENT_HANDLER*/
	}else{
		call_next = slim_true;
	}

	next_proc = TBrowser_PlateVP_BackupAppHandleProc(TUIEvent_Browser(in_event), TUIEvent_EventType(in_event));
	if(call_next && slim_nil != next_proc){
		return (*next_proc)(in_handler, in_event);
	}else{
		return slim_false;
	}
}

static slim_int
TBrowser_PlateVP_PointerNormalShape(TBrowser *self, TBrowserWindow *in_window)
{
	slim_int shape, pointer_shape, cursor_shape;

	pointer_shape = TBrowser_PlateVP_WindowPointerShape(self, in_window);
	cursor_shape = TBrowser_PlateVP_WindowCursorShape(self, in_window);

	switch (pointer_shape) {
	case SLIM_CURSOR_SHAPE_POINTER:
		shape = SLIM_CURSOR_SHAPE_POINTER;
		break;
	case SLIM_CURSOR_SHAPE_DEFAULT:
		shape = SLIM_CURSOR_SHAPE_DEFAULT;
		break;
	case SLIM_CURSOR_SHAPE_VP_TEXTBOX:
		shape = SLIM_CURSOR_SHAPE_VP_TEXTBOX;
		break;
	default:
		switch (cursor_shape) {
		case SLIM_CURSOR_SHAPE_TEXT:
		case SLIM_CURSOR_SHAPE_VERTICAL_TEXT:
			shape = SLIM_CURSOR_SHAPE_DEFAULT;
			break;
		case SLIM_CURSOR_SHAPE_HAND:
			shape = SLIM_CURSOR_SHAPE_POINTER;
			break;
		default:
			shape = cursor_shape;
			break;
		}
	}
	return shape;
}

static slim_int
TBrowser_PlateVP_PointerDragShape(TBrowser *self, TBrowserWindow *in_window)
{
	slim_int shape, pointer_shape, cursor_shape, drag_type;

	TPointerHandler_GetPointerDragType(TBrowser_VirtualPointer_PointerHandler(self), in_window, &drag_type);
	switch (drag_type) {
	case SLIM_POINTER_HANDLER_DRAGTYPE_DEFAULT:
		cursor_shape = TBrowser_PlateVP_WindowCursorShape(self, in_window);
		shape = SLIM_CURSOR_SHAPE_VP_DRAG;
		switch (cursor_shape) {
		case SLIM_CURSOR_SHAPE_TEXT:
		case SLIM_CURSOR_SHAPE_VERTICAL_TEXT:
			shape = SLIM_CURSOR_SHAPE_VP_DRAG_TEXT;
			break;
		case SLIM_CURSOR_SHAPE_POINTER:
			pointer_shape = TBrowser_PlateVP_WindowPointerShape(self, in_window);
			if (pointer_shape == SLIM_CURSOR_SHAPE_TEXT) {
				shape = SLIM_CURSOR_SHAPE_VP_DRAG_TEXT;
			}
			break;
		default:
			break;
		}
		break;
	case SLIM_POINTER_HANDLER_DRAGTYPE_DRAG:
		shape = SLIM_CURSOR_SHAPE_VP_DRAG;
		break;
	case SLIM_POINTER_HANDLER_DRAGTYPE_TEXTSELECT:
		shape = SLIM_CURSOR_SHAPE_VP_DRAG_TEXT;
		break;
	default:
		SLIM_ASSERT(slim_false);
		shape = SLIM_CURSOR_SHAPE_VP_DRAG;
		break;
	}
	return shape;
}

static slim_int
TBrowser_PlateVP_PointerDraggingShape(TBrowser *self, TBrowserWindow *in_window)
{
	slim_int shape, pointer_shape, cursor_shape, drag_type;

	TPointerHandler_GetPointerDragType(TBrowser_VirtualPointer_PointerHandler(self), in_window, &drag_type);
	switch (drag_type) {
	case SLIM_POINTER_HANDLER_DRAGTYPE_DEFAULT:
		if (TBrowser_WindowIsTextSelected(self, in_window)) {
			shape = SLIM_CURSOR_SHAPE_VP_DRAGGING_TEXT;
		} else {
			cursor_shape = TBrowser_PlateVP_WindowCursorShape(self, in_window);
			shape = SLIM_CURSOR_SHAPE_VP_DRAGGING_DEFAULT;

			switch (cursor_shape) {
			case SLIM_CURSOR_SHAPE_TEXT:
			case SLIM_CURSOR_SHAPE_VERTICAL_TEXT:
				shape = SLIM_CURSOR_SHAPE_VP_DRAGGING_TEXT;
				break;
			case SLIM_CURSOR_SHAPE_POINTER:
				pointer_shape = TBrowser_PlateVP_WindowPointerShape(self, in_window);
				if (pointer_shape == SLIM_CURSOR_SHAPE_TEXT) {
					shape = SLIM_CURSOR_SHAPE_VP_DRAGGING_TEXT;
				}
				break;
			default:
				break;
			}
		}
		break;
	case SLIM_POINTER_HANDLER_DRAGTYPE_DRAG:
		shape = SLIM_CURSOR_SHAPE_VP_DRAGGING_DEFAULT;
		break;
	case SLIM_POINTER_HANDLER_DRAGTYPE_TEXTSELECT:
		shape = SLIM_CURSOR_SHAPE_VP_DRAGGING_TEXT;
		break;
	default:
		SLIM_ASSERT(slim_false);
		shape = SLIM_CURSOR_SHAPE_VP_DRAGGING_DEFAULT;
		break;
	}
	return shape;
}

static slim_int
TBrowser_PlateVP_WindowQueryCursorShape(TBrowser *self, TBrowserWindow *in_window)
{
	slim_int app_state, shape, pointer_state;

	app_state = TBrowser_PlateVP_WindowAppState(self, in_window);
	switch(app_state){
	case SLIM_BROWSER_PLATE_VP_APP_STATE_LODING:
		shape =  SLIM_CURSOR_SHAPE_WAIT; /* TODO change vender specific shape */
		goto exit;
	default:
		break;
	}

	TPointerHandler_GetPointerStates(TBrowser_VirtualPointer_PointerHandler(self), in_window, slim_nil, slim_nil, slim_nil, &pointer_state);
	switch (pointer_state) {
	case SLIM_POINTER_HANDLER_STATE_NORMAL:
		shape = TBrowser_PlateVP_PointerNormalShape(self, in_window);
		break;
	case SLIM_POINTER_HANDLER_STATE_CONTEXT_MENU:
		shape = SLIM_CURSOR_SHAPE_VP_CONTEXT_MENU;
		break;
	case SLIM_POINTER_HANDLER_STATE_DRAG_WAIT:
		shape = TBrowser_PlateVP_PointerDragShape(self, in_window);
		break;
	case SLIM_POINTER_HANDLER_STATE_DRAGGING:
		shape = TBrowser_PlateVP_PointerDraggingShape(self, in_window);
		break;
	default:
		SLIM_ASSERT(slim_false);
		shape = TBrowser_PlateVP_PointerNormalShape(self, in_window);
		break;
	}
 exit:
	return shape;
}

static void
Browser_PlateVP_WindowNotifyPointerStatesProc(TPointerHandler *self, TBrowserWindow *in_window, slim_int in_x, slim_int in_y, slim_int in_modifire, slim_int in_shape, slim_int in_state)
{
	TBrowser *browser;
	TWindowLocalParam_PlateVP *win_param;
	slim_pix pix;
	slim_int old_state;

	browser = TPointerHandler_Browser(self);

	pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_PLATE_VP);
	SLIM_ASSERT(slim_pix_nil != pix);
	if (slim_pix_nil == pix)
		return;
	win_param = (TWindowLocalParam_PlateVP*)TBrowserWindow_LocateLocalParam(in_window, pix);
	old_state = win_param->fPointerState;
	win_param->fPointerState = in_state;
	win_param->fPointerShape = in_shape;
	TBrowserWindow_UnlocateLocalParam(in_window, pix);
	/* TODO in_shape processing of in_shape */

	if (SLIM_POINTER_HANDLER_STATE_DRAGGING == old_state && SLIM_POINTER_HANDLER_STATE_NORMAL == in_state) {
		TBrowser_PlateVP_WindowNotifyTextSelected(browser, in_window);		
	}

	TBrowser_PlateVP_WindowUpdatePointerStates(browser, in_window);
}

static void
Browser_PlateVP_GetPaneGeometoryProc(TPointerHandler *self, TBrowserPane *in_pane, TRect *out_rect)
{
	TPLPlate plpane;

	SLIM_ASSERT(slim_nil != out_rect);

	plpane = (TPLPlate)in_pane->fAWSPane;
	TPLPlate_GetContentRect(plpane, out_rect);
#if 0 /* TODO content rect is not implemented yet in libplate */
	{
		TPageLayout *layout;
		layout = TPageEditor_PageLayout(TBrowserPane_PageEditor(in_pane));
		out_rect->fWidth = TPageLayout_ViewPortWidth(layout);
		out_rect->fHeight = TPageLayout_ViewPortHeight(layout);
	}
#endif
}

static slim_bool
Browser_PlateVP_IsPaneViewableProc(TPointerHandler *self, TBrowserPane *in_pane)
{
	TPLPlate plpane;

	plpane = (TPLPlate)in_pane->fAWSPane;
	return TPLPlate_IsShow(plpane);
}

static void
TBrowser_PlateVP_WindowUpdatePointerStates(TBrowser *self, TBrowserWindow *in_window)
{
	TBRLocalParam_PlateVP *param;
	TWindowLocalParam_PlateVP *win_param;
	slim_pix pix;
	TBrowserPlateVPNotifyPointerStatesProc proc;
	slim_bool enable, show, active;
	slim_int x, y, shape;

	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_BROWSER_PLATE_VP);
	SLIM_ASSERT(slim_pix_nil != pix);
	if(slim_pix_nil == pix)
		return;
	param = (TBRLocalParam_PlateVP*)TBrowser_LocateLocalParam(self, pix);
	proc = param->fNotifyPointerStatesProc;
	TBrowser_UnlocateLocalParam(self, pix);

	if(slim_nil == proc && !TBrowser_PlateVP_UseSoftCursor(self))
		return;

	pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_PLATE_VP);
	SLIM_ASSERT(slim_pix_nil != pix);
	if(slim_pix_nil == pix)
		return;
	win_param = (TWindowLocalParam_PlateVP*)TBrowserWindow_LocateLocalParam(in_window, pix);
	shape = win_param->fCursorShape;
	enable = win_param->fEnable;
	show = win_param->fShow;
	active = win_param->fActive;
	TBrowserWindow_UnlocateLocalParam(in_window, pix);
	TPointerHandler_GetPointerStates(TBrowser_VirtualPointer_PointerHandler(self), in_window, &x, &y, slim_nil, slim_nil);

	/* overwrite curosr shape by pointer state */
	shape = TBrowser_PlateVP_WindowQueryCursorShape(self, in_window);

	if(TBrowser_PlateVP_UseSoftCursor(self)){
		TPWSContext_ShowCursor(TBrowserWindow_GetPWSContext(in_window), (enable & show & active));
		shape = slim_plate_vp_shape_to_plate_shape(shape); /* Ugh! */
		TPWSContext_SwitchCursor(TBrowserWindow_GetPWSContext(in_window), shape);
		TPWSContext_MoveCursorTo(TBrowserWindow_GetPWSContext(in_window), x, y);
	}
	if(slim_nil != proc) {
		TPWSContext_CalcDrawMagPoint(TBrowserWindow_GetPWSContext(in_window), &x, &y);
		(*proc)(self, in_window, x, y, shape, (enable & show & active));
	}
}

static void
TBrowser_PlateVP_WindowNotifyTextSelected(TBrowser *self, TBrowserWindow *in_window)
{
	TBRLocalParam_PlateVP *param;
	slim_pix pix;
	TBrowserPlateVPNotifyTextSelectedProc proc;

	if(!TBrowser_WindowIsTextSelected(self, in_window))
		return;

	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_BROWSER_PLATE_VP);
	SLIM_ASSERT(slim_pix_nil != pix);
	if(slim_pix_nil == pix)
		return;
	param = (TBRLocalParam_PlateVP*)TBrowser_LocateLocalParam(self, pix);
	proc = param->fNotifyTextSelectedProc;
	TBrowser_UnlocateLocalParam(self, pix);

	if(slim_nil == proc)
		return;

	(*proc)(self, in_window);
}


static void
Browser_PlateVP_AWSSetCursor(TAWSWindow in_window, TAWSPane in_pane, TAWSCursorInfo *in_info)
{
	slim_int shape;
	TPLPlate pane;
	TBrowserPane *brpane;
	TBrowserWindow *brwin;
	TBrowser *browser;
	TBRLocalParam_PlateVP *param;
	slim_pix pix;
	void (*backup_proc)(TAWSWindow in_window, TAWSPane in_pane, TAWSCursorInfo *in_info);

	pane = (TPLPlate)in_pane;
	if (slim_nil == pane) {
		return;
	}
	brpane = TPLPane_GetBrowserPane(pane);
	if (slim_nil == brpane) {
		return;
	}
	brwin = TBrowserPane_BrowserWindow(brpane);
	browser = TBrowserWindow_Browser(brwin);
	shape = TAWSCursorInfo_StyleShape(in_info);
	if (shape == SLIM_CURSOR_SHAPE_AUTO) {
		shape = TAWSCursorInfo_ContextShape(in_info);
	}
	if (shape == SLIM_CURSOR_SHAPE_UNCERTAIN) {
		shape = SLIM_CURSOR_SHAPE_DEFAULT;
	}

	if (TBrowser_PlateVP_WindowIsEnable(browser, brwin)) {
		TBrowser_PlateVP_WindowSetCursorShape(browser, brwin, shape);
		TBrowser_PlateVP_WindowUpdatePointerStates(browser, brwin);
		if (TBrowser_PlateVP_UseSoftCursor(browser)) {
			/* override cursor shape by pointer state */
			shape = TBrowser_PlateVP_WindowQueryCursorShape(browser, brwin);
			shape = slim_plate_vp_shape_to_plate_shape(shape); /* Ugh! */
			in_info->fStyleShape = shape; /* ugh! TODO override cursor shape by pointer state */
		}
	}

	pix = TBrowser_FindLocalParam(browser, SLIM_BRLCPRM_BROWSER_PLATE_VP);
	SLIM_ASSERT(slim_pix_nil != pix);
	if(slim_pix_nil == pix)
		return;
	param = (TBRLocalParam_PlateVP*)TBrowser_LocateLocalParam(browser, pix);
	backup_proc = param->fBackUpSetCursorProc;
	TBrowser_UnlocateLocalParam(browser, pix);

	if(slim_nil != backup_proc){
		(*backup_proc)(in_window, in_pane, in_info);
	}
}

static void
Browser_PlateVP_PWSNotifyEnterControl(TAWSPane in_pane, TAWSControl in_control, slim_opaque in_arg)
{
	TPLPlate pane, control;
	TBrowserWindow *brwin;
	TBrowser *browser;
	TBRLocalParam_PlateVP *param;
	slim_pix pix;
	slim_opaque backup_arg;
	TPLGlobalContext_NotifyEnterControlProc backup_proc;

	pane = (TPLPlate)in_pane;
	control = (TPLPlate)in_control;
	brwin = TBrowserPane_BrowserWindow(TPLPane_GetBrowserPane(pane));
	browser = TBrowserWindow_Browser(brwin);

	pix = TBrowser_FindLocalParam(browser, SLIM_BRLCPRM_BROWSER_PLATE_VP);
	SLIM_ASSERT(slim_pix_nil != pix);
	if(slim_pix_nil == pix)
		return;
	param = (TBRLocalParam_PlateVP*)TBrowser_LocateLocalParam(browser, pix);
	backup_proc = param->fBackUpNotifyEnterControlProc;
	backup_arg = param->fBackUpNotifyEnterControlArg;
	TBrowser_UnlocateLocalParam(browser, pix);

	if(slim_nil != backup_proc){
 		(*backup_proc)(in_pane, in_control, backup_arg);
	}

	if(slim_nil != in_control){
		if (TPWSControl_IsEditing(control)){
			TPointerHandler_WindowClearState(TBrowser_PlateVP_PointerHandler(browser), brwin);
			TBrowser_PlateVP_WindowSetActive(browser, brwin, slim_false);
		}else{
			TBrowser_PlateVP_WindowSetActive(browser, brwin, slim_true);
		}
	}else{
		TBrowser_PlateVP_WindowSetActive(browser, brwin, slim_true);
	}
}

static slim_bool
Browser_PlateVP_AWSApplyFrameSetSchema(TAWSWindow in_window, TAWSSplitter in_base_splitter, TAWSPane in_base_pane, TFrameSetSchema *in_schema, TAWSSplitter *in_splitter, TAWSPane *in_pane)
{
	TPLPlate pane;
	TBrowserWindow *brwin;
	TBrowserPane *brpane;
	TBrowser *browser;
	TBRLocalParam_PlateVP *param;
	TPointerHandler *pointer_handler;
	slim_pix pix;
	slim_int frameset_mode;
	slim_bool (*backup_proc)(TAWSWindow in_window, TAWSSplitter in_base_splitter, TAWSPane in_base_pane, TFrameSetSchema *in_schema, TAWSSplitter *in_splitter, TAWSPane *in_pane), use_softcursor;

	pane = (TPLPlate)in_base_pane;
	brpane = TPLPane_GetBrowserPane(pane);
	brwin = TBrowserPane_BrowserWindow(brpane);
	browser = TBrowserWindow_Browser(brwin);
	pointer_handler = TBrowser_PlateVP_PointerHandler(browser);

	if(TBrowserWindow_RootPane(brwin) == brpane){
		frameset_mode = TPointerHandler_GetFrameSetOperationMode(pointer_handler);
		switch (frameset_mode) {
		case SLIM_POINTER_HANDLER_FRAMESET_MODE_SELECT_FOCUS:
		case SLIM_POINTER_HANDLER_FRAMESET_MODE_AUTO_FOCUS:
			use_softcursor = TBrowser_PlateVP_UseSoftCursor(browser);
			if (use_softcursor) {
				/**
				 * The cursor of plate will be drawn by window in in process of creation,
				 * if UseSoftCursor is true when window is created by WithInherit. 
				 * It is Guard to turn OFF SetUseSoftCursor temporarily.
				 */
				TBrowser_PlateVP_SetUseSoftCursor(browser, slim_false);
				TPointerHandler_WindowClearState(pointer_handler, brwin); 
				TBrowser_PlateVP_SetUseSoftCursor(browser, slim_true);
			} else {
				TPointerHandler_WindowClearState(pointer_handler, brwin); 
			}
			break;
		case SLIM_POINTER_HANDLER_FRAMESET_MODE_SFO:
			TBrowser_PlateVP_WindowSetActive(browser, brwin, slim_false);
			TPointerHandler_WindowClearState(pointer_handler, brwin); /* Can't call this method before SetActive. Because it go into infinite loop in pane update. Why? */
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
	}

	pix = TBrowser_FindLocalParam(browser, SLIM_BRLCPRM_BROWSER_PLATE_VP);
	SLIM_ASSERT(slim_pix_nil != pix);
	if(slim_pix_nil == pix)
		return slim_false;
	param = (TBRLocalParam_PlateVP*)TBrowser_LocateLocalParam(browser, pix);
	backup_proc = param->fBackUpApplyFrameSetSchemaProc;
	TBrowser_UnlocateLocalParam(browser, pix);

	if(slim_nil != backup_proc){
		return (*backup_proc)(in_window, in_base_splitter, in_base_pane, in_schema, in_splitter, in_pane);
	}
	return slim_false;
}

static void
Browser_PlateVP_AWSCancelFrameSetSchema(TAWSWindow in_window, TAWSSplitter in_base_splitter, TAWSPane in_base_pane)
{
	TPLPlate pane;
	TBrowserWindow *brwin;
	TBrowserPane *brpane;
	TBrowser *browser;
	TBRLocalParam_PlateVP *param;
	slim_pix pix;
	void (*backup_proc)(TAWSWindow in_window, TAWSSplitter in_base_splitter, TAWSPane in_base_pane);

	pane = (TPLPlate)in_base_pane;
	brpane = TPLPane_GetBrowserPane(pane);
	brwin = TBrowserPane_BrowserWindow(brpane);
	browser = TBrowserWindow_Browser(brwin);

	if(TBrowserWindow_RootPane(brwin) == brpane){
		TBrowser_PlateVP_WindowSetActive(browser, brwin, slim_true);
	}

	pix = TBrowser_FindLocalParam(browser, SLIM_BRLCPRM_BROWSER_PLATE_VP);
	SLIM_ASSERT(slim_pix_nil != pix);
	if(slim_pix_nil == pix)
		return;
	param = (TBRLocalParam_PlateVP*)TBrowser_LocateLocalParam(browser, pix);
	backup_proc = param->fBackUpCancelFrameSetSchemaProc;
	TBrowser_UnlocateLocalParam(browser, pix);

	if(slim_nil != backup_proc){
		(*backup_proc)(in_window, in_base_splitter, in_base_pane);
	}
}

static slim_bool
Browser_PlateVP_AWSSelectPane(TAWSWindow in_window, TAWSSplitter in_root_splitter, TAWSPane in_root_pane, TAWSPane in_parent_pane, TAWSSplitter in_splitter, TAWSPane in_pane, slim_bool in_select)
{
	TPLPlate pane;
	TBrowserWindow *brwin;
	TBrowserPane *brpane;
	TBrowserPane *root_pane;
	TBrowser *browser;
	TBRLocalParam_PlateVP *param;
	slim_pix pix;
	slim_bool (*backup_proc)(TAWSWindow in_window, TAWSSplitter in_root_splitter, TAWSPane in_root_pane, TAWSPane in_parent_pane, TAWSSplitter in_splitter, TAWSPane in_pane, slim_bool in_select);

	pane = (TPLPlate)in_root_pane;
	brpane = TPLPane_GetBrowserPane(pane);
	brwin = TBrowserPane_BrowserWindow(brpane);
	browser = TBrowserWindow_Browser(brwin);

	if(in_select){
		TBrowser_PlateVP_WindowSetActive(browser, brwin, slim_true); /* Always activate */
	}else{
		root_pane = TBrowserWindow_RootPane(brwin);
		if (root_pane->fPaneFlag & SLIM_PANE_FRAMESETSCHEMA_APPLIED) {/* TODO: It's OK? */
			TPointerHandler_WindowClearState(TBrowser_PlateVP_PointerHandler(browser), brwin);
			TBrowser_PlateVP_WindowSetActive(browser, brwin, slim_false);
		}
	}
	pix = TBrowser_FindLocalParam(browser, SLIM_BRLCPRM_BROWSER_PLATE_VP);
	SLIM_ASSERT(slim_pix_nil != pix);
	if(slim_pix_nil == pix)
		return slim_false;
	param = (TBRLocalParam_PlateVP*)TBrowser_LocateLocalParam(browser, pix);
	backup_proc = param->fBackUpSelectPaneProc;
	TBrowser_UnlocateLocalParam(browser, pix);

	if(slim_nil != backup_proc){
		return (*backup_proc)(in_window, in_root_splitter, in_root_pane, in_parent_pane, in_splitter, in_pane, in_select);
	}
	return slim_false;
}

SLIM_API slim_bool
TBrowser_PlateVP_Initialize(TBrowser *self, TUIEventHandler *in_uievent_handler)
{
	TBRLocalParam_PlateVP lcprm;
	slim_pix lcprm_pix;
	TPointerHandler *pointer_handler;

	if (!TBRLocalParam_PlateVP_Init(&lcprm, self, in_uievent_handler)) {
		goto error_lcprm;
	}
	lcprm_pix = TBrowser_AppendLocalParam(self, &lcprm.fBase, sizeof(lcprm));
	if (slim_pix_nil == lcprm_pix) {
		goto error_append_param;
	}
	
	if (!TBrowser_VirtualPointer_Initialize(self)) {
		goto error_virtual_pointer;
	}

	SLIM_ASSERT(in_uievent_handler == TBrowser_PlateVP_UIEventHandler(self));

	TUIEventHandler_RegisterDefaultDOMFilter(in_uievent_handler, SLIM_NF_BRUIEV_KEYDOWN, Browser_PlateVP_KeyUIEventDOMFilter);
	TUIEventHandler_RegisterDefaultAppHandler(in_uievent_handler, SLIM_NF_BRUIEV_KEYDOWN, Browser_PlateVP_KeyUIEventAppFilter, Browser_PlateVP_KeyUIEventHandler);
	TUIEventHandler_RegisterDefaultDOMFilter(in_uievent_handler, SLIM_NF_BRUIEV_KEYUP, Browser_PlateVP_KeyUIEventDOMFilter);
	TUIEventHandler_RegisterDefaultAppHandler(in_uievent_handler, SLIM_NF_BRUIEV_KEYUP, Browser_PlateVP_KeyUIEventAppFilter, Browser_PlateVP_KeyUIEventHandler);
	TUIEventHandler_RegisterDefaultDOMFilter(in_uievent_handler, SLIM_NF_BRUIEV_KEYCHAR, Browser_PlateVP_KeyUIEventDOMFilter);

	pointer_handler = TBrowser_PlateVP_PointerHandler(self);
#ifndef SLIM_POINTER_HANDLER_CONFIG_NO_UIEVENT_HANDLER
	TPointerHandler_SetUIEventHandler(pointer_handler, in_uievent_handler);
#endif  /*SLIM_POINTER_HANDLER_CONFIG_NO_UIEVENT_HANDLER*/
	TPointerHandler_SetWindowNotifyPointerStatesProc(pointer_handler, Browser_PlateVP_WindowNotifyPointerStatesProc);
	TPointerHandler_SetGetPaneGeometoryProc(pointer_handler, Browser_PlateVP_GetPaneGeometoryProc);
	TPointerHandler_SetIsPaneViewableProc(pointer_handler, Browser_PlateVP_IsPaneViewableProc);

	return slim_true;

 error_append_param:
	TBRLocalParam_PlateVP_Tidy(&lcprm.fBase);
 error_lcprm:
	TBrowser_VirtualPointer_Finalize(self);
 error_virtual_pointer:
	return slim_false;

}

SLIM_API void
TBrowser_PlateVP_Finalize(TBrowser *self)
{
	slim_pix pix;

	TBrowser_VirtualPointer_Finalize(self);

	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_BROWSER_PLATE_VP);
	if(slim_pix_nil != pix){
		TBrowser_DeleteLocalParam(self, pix);
	}
}

SLIM_API void
TBrowser_PlateVP_SetUseSoftCursor(TBrowser *self, slim_bool in_use)
{
	TBRLocalParam_PlateVP *param;
	slim_pix pix;

	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_BROWSER_PLATE_VP);
	if(slim_pix_nil == pix){
		SLIM_ASSERT(slim_pix_nil != pix);
		return;
	}
	param = (TBRLocalParam_PlateVP*)TBrowser_LocateLocalParam(self, pix);
	param->fUseSoftCursor = in_use;
	TBrowser_UnlocateLocalParam(self, pix);
}

SLIM_API void
TBrowser_PlateVP_SetNotifyPointerStatesProc(TBrowser *self, TBrowserPlateVPNotifyPointerStatesProc in_proc)
{
	TBRLocalParam_PlateVP *param;
	slim_pix pix;

	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_BROWSER_PLATE_VP);
	if(slim_pix_nil == pix){
		SLIM_ASSERT(slim_pix_nil != pix);
		return;
	}
	param = (TBRLocalParam_PlateVP*)TBrowser_LocateLocalParam(self, pix);
	param->fNotifyPointerStatesProc = in_proc;
	TBrowser_UnlocateLocalParam(self, pix);
}

SLIM_API void
TBrowser_PlateVP_SetNotifyTextSelectedProc(TBrowser *self, TBrowserPlateVPNotifyTextSelectedProc in_proc)
{
	TBRLocalParam_PlateVP *param;
	slim_pix pix;

	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_BROWSER_PLATE_VP);
	if(slim_pix_nil == pix){
		SLIM_ASSERT(slim_pix_nil != pix);
		return;
	}
	param = (TBRLocalParam_PlateVP*)TBrowser_LocateLocalParam(self, pix);
	param->fNotifyTextSelectedProc = in_proc;
	TBrowser_UnlocateLocalParam(self, pix);
}

static void
TPageEditor_VirtualPointer_FocusColorProc(TPageEditor *self, slim_pix in_inline_pix, TColor *out_text_color, TColor *out_bg_color)
{
	TEditorItem_Inline *inline_item;

	*out_bg_color = SLIM_COLOR_TRANSPARENT;
	inline_item = TPageEditor_LocateItem(self, in_inline_pix);
	*out_text_color = TPageEditor_GetTextColor(self, &inline_item->fDisplayStyle, inline_item->fDisplayStyle.fColor, *out_bg_color);
	TPageEditor_UnlocateItem(self, in_inline_pix);
}

SLIM_API void
TBrowser_PlateVP_UseFocusColor(TBrowser *self, slim_bool in_use)
{
	PlateVP_BackUpFocusColorProc backup_proc;

	if (in_use) {
		backup_proc = TBrowser_PlateVP_BackUpFocusColor(self);
		self->fPageEditorClass.fGetFocusColor = backup_proc;
	} else {
		TBrowser_PlateVP_SetBackUpFocusColor(self);
		self->fPageEditorClass.fGetFocusColor = TPageEditor_VirtualPointer_FocusColorProc;
	}
}

/* DrawMag API */
slim_bool
TBrowser_PlateVP_SetPointerDrawMagPoint(TBrowser *self, TBrowserWindow *in_window, slim_int in_x, slim_int in_y)
{
	TPointerHandler *pointer_handler;

	pointer_handler = TBrowser_PlateVP_PointerHandler(self);
 	TPWSContext_CalcDrawDemagPoint(TBrowserWindow_PWSContext(in_window), &in_x, &in_y);
	return TPointerHandler_SetPointerXY(pointer_handler, in_window, in_x, in_y);
}

slim_bool
TBrowser_PlateVP_GetPointerDrawMagPoint(TBrowser *self, TBrowserWindow *in_window, slim_int *out_x, slim_int *out_y)
{
	TPointerHandler *pointer_handler;
	slim_bool ret;

	ret = slim_false;
	pointer_handler = TBrowser_PlateVP_PointerHandler(self);
	if (TPointerHandler_GetPointerStates(pointer_handler, in_window, out_x, out_y, slim_nil, slim_nil)) {
	 	TPWSContext_CalcDrawMagPoint(TBrowserWindow_PWSContext(in_window), out_x, out_y);
		ret = slim_true;
	}

	return ret;
}

slim_int
TBrowserWindow_PlateVP_GetDrawMagNumer(TBrowserWindow *self)
{
	return TPWSContext_GetDrawMagNumer(TBrowserWindow_PWSContext(self));
}

slim_int
TBrowserWindow_PlateVP_GetDrawMagDenom(TBrowserWindow *self)
{
	return TPWSContext_GetDrawMagDenom(TBrowserWindow_PWSContext(self));
}

#endif /* SLIM_CONFIG_USE_VIRTUALPOINTER */
#endif /* SLIM_CONFIG_USE_PLATE */
