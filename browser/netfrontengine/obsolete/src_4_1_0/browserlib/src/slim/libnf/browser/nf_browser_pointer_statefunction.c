/*
	nf_browser_pointer_statefunc.c
	Copyright(c) 2006-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
/** 
 * @file  nf_browser_pointer_statefunc.c
 * @brief VirtualPointer support.
 */
#include <slim/libnf.h>

#ifdef SLIM_CONFIG_USE_VIRTUALPOINTER

#define TBrowserWindow_LockLocalParam(self, pix) (TBrowser_LockLocalParam(TBrowserWindow_Browser(self), (pix)))
#define TBrowserWindow_UnlockLocalParam(self, pix) (TBrowser_UnlockLocalParam(TBrowserWindow_Browser(self), (pix)))
#define TBrowserWindow_LocateLocalParam(self, pix) (TBrowser_LocateLocalParam(TBrowserWindow_Browser(self), (pix)))
#define TBrowserWindow_UnlocateLocalParam(self, pix) (TBrowser_UnlocateLocalParam(TBrowserWindow_Browser(self), (pix)))

extern SLIM_ROM slim_byte cSlim_VPState_LCPRM_BROWSER;
extern SLIM_ROM slim_byte cSlim_VPState_LCPRM_WINDOW;

#define SLIM_BRLCPRM_BROWSER_VP_STATE (SLIM_BRLCPRM_USER_start + (slim_int)&(cSlim_VPState_LCPRM_BROWSER))
#define SLIM_BRLCPRM_WINDOW_VP_STATE (SLIM_BRLCPRM_USER_start + (slim_int)&(cSlim_VPState_LCPRM_WINDOW))

SLIM_ROM slim_byte cSlim_VPState_LCPRM_BROWSER = 0;
SLIM_ROM slim_byte cSlim_VPState_LCPRM_WINDOW = 0;
/*******************************************************************************************/
struct TWindowLocalParam_VPState_ {
	TBRLocalParam fBase;

	/* vp status */
	slim_int fNowState;
};
typedef struct TWindowLocalParam_VPState_ TWindowLocalParam_VPState;

struct TBRLocalParam_VPState_ {
	TBRLocalParam fBase;
	TBrowser *fBrowser;
	BrowserWindow_InitProc fBackUpWindowInitProc;
	BrowserWindow_InitProc fBackUpViewerWindowInitProc;
};
typedef struct TBRLocalParam_VPState_ TBRLocalParam_VPState;

static void
TWindowLocalParam_VPState_Tidy(TBRLocalParam *self)
{
}

static slim_bool
TWindowLocalParam_VPState_Init(TWindowLocalParam_VPState *self, TBrowser *in_browser)
{
	if(!TBRLocalParam_Init(&self->fBase, SLIM_BRLCPRM_WINDOW_VP_STATE, TWindowLocalParam_VPState_Tidy))
		goto error_init;

	/* vp status */
	self->fNowState = VP_STATE_STOP;
	return slim_true;
 error_init:
	return slim_false;
}

static BrowserWindow_InitProc
TBrowser_VPState_BackUpWindowInitProc(TBrowser *self)
{
	TBRLocalParam_VPState *param;
	slim_pix pix;
	BrowserWindow_InitProc proc;

	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_BROWSER_VP_STATE);
	SLIM_ASSERT(slim_pix_nil != pix);
	if (slim_pix_nil == pix) {
		return slim_nil;
	}
	param = (TBRLocalParam_VPState*)TBrowser_LocateLocalParam(self, pix);
	proc = param->fBackUpWindowInitProc;
	TBrowser_UnlocateLocalParam(self, pix);
	return proc;
}

static BrowserWindow_InitProc
TBrowser_VPState_BackUpViewerWindowInitProc(TBrowser *self)
{
	TBRLocalParam_VPState *param;
	slim_pix pix;
	BrowserWindow_InitProc proc;

	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_BROWSER_VP_STATE);
	SLIM_ASSERT(slim_pix_nil != pix);
	if (slim_pix_nil == pix) {
		return slim_nil;
	}
	param = (TBRLocalParam_VPState*)TBrowser_LocateLocalParam(self, pix);
	proc = param->fBackUpViewerWindowInitProc;
	TBrowser_UnlocateLocalParam(self, pix);
	return proc;
}

static slim_bool
TBrowserWindow_VPState_InitProc(TBrowserWindow *self, TBrowserWindowClass *in_class, TBrowser *in_browser, TAWSWindow in_aws_mainframe, TAWSSplitter in_aws_splitter, TAWSPane in_aws_pane, TBrowserWindow *in_parent_window, slim_int in_device_type)
{
	TWindowLocalParam_VPState lcprm;
	BrowserWindow_InitProc next_proc;
	slim_pix lcprm_pix;

	if (!TWindowLocalParam_VPState_Init(&lcprm, in_browser)) {
		goto error_lcprm;
	}
	lcprm_pix = TBrowserWindow_AppendLocalParam(self, &lcprm.fBase, sizeof(lcprm));
	if (slim_pix_nil == lcprm_pix) {
		goto error_append_param;
	}

	next_proc = TBrowser_VPState_BackUpWindowInitProc(in_browser);
	if (slim_nil != next_proc) {
		return (*next_proc)(self, in_class, in_browser, in_aws_mainframe, in_aws_splitter, in_aws_pane, in_parent_window, in_device_type);
	}

	return slim_true;
 error_append_param:
	TWindowLocalParam_VPState_Tidy(&lcprm.fBase);
 error_lcprm:
	return slim_false;
}

static slim_bool
ViewerWindow_VPState_InitProc(TBrowserWindow *self, TBrowserWindowClass *in_class, TBrowser *in_browser, TAWSWindow in_aws_mainframe, TAWSSplitter in_aws_splitter, TAWSPane in_aws_pane, TBrowserWindow *in_parent_window, slim_int in_device_type)
{
	TWindowLocalParam_VPState lcprm;
	BrowserWindow_InitProc next_proc;
	slim_pix lcprm_pix;

	if (!TWindowLocalParam_VPState_Init(&lcprm, in_browser)) {
		goto error_lcprm;
	}
	lcprm_pix = TBrowserWindow_AppendLocalParam(self, &lcprm.fBase, sizeof(lcprm));
	if (slim_pix_nil == lcprm_pix) {
		goto error_append_param;
	}

	next_proc = TBrowser_VPState_BackUpViewerWindowInitProc(in_browser);
	if (slim_nil != next_proc) {
		return (*next_proc)(self, in_class, in_browser, in_aws_mainframe, in_aws_splitter, in_aws_pane, in_parent_window, in_device_type);
	}

	return slim_true;
 error_append_param:
	TWindowLocalParam_VPState_Tidy(&lcprm.fBase);
 error_lcprm:
	return slim_false;
}

static void
TBRLocalParam_VPState_Tidy(TBRLocalParam *self)
{
	TBRLocalParam_VPState *param;
	TBrowser *browser;

	param = (TBRLocalParam_VPState*)self;
	browser = param->fBrowser;
	SLIM_ASSERT(TBrowserWindow_VPState_InitProc == browser->fBrowserWindowClass.fInitProc);
	browser->fBrowserWindowClass.fInitProc = param->fBackUpWindowInitProc;
	SLIM_ASSERT(ViewerWindow_VPState_InitProc == browser->fViewerWindowClass.fBase.fInitProc);
	browser->fViewerWindowClass.fBase.fInitProc = param->fBackUpViewerWindowInitProc;
}

static slim_bool
TBRLocalParam_VPState_Init(TBRLocalParam_VPState *self, TBrowser *in_browser)
{
	slim_memset(self, 0, sizeof(TBRLocalParam_VPState));
	if (!TBRLocalParam_Init(&self->fBase, SLIM_BRLCPRM_BROWSER_VP_STATE, TBRLocalParam_VPState_Tidy)) {
		goto error_init;
	}

	self->fBackUpWindowInitProc = in_browser->fBrowserWindowClass.fInitProc;
	in_browser->fBrowserWindowClass.fInitProc = TBrowserWindow_VPState_InitProc;
	self->fBackUpViewerWindowInitProc = in_browser->fViewerWindowClass.fBase.fInitProc;
	in_browser->fViewerWindowClass.fBase.fInitProc = ViewerWindow_VPState_InitProc;
	
	self->fBrowser = in_browser;

	return slim_true;
 error_init:
	return slim_false;
}

slim_bool
TBrowser_VPState_Initialize(TBrowser *self)
{
	TBRLocalParam_VPState lcprm;
	slim_pix lcprm_pix;

	if (!TBRLocalParam_VPState_Init(&lcprm, self)) {
		goto error_lcprm;
	}
	lcprm_pix = TBrowser_AppendLocalParam(self, &lcprm.fBase, sizeof(lcprm));
	if (slim_pix_nil == lcprm_pix) {
		goto error_append_param;
	}

	return slim_true;

 error_append_param:
	TBRLocalParam_VPState_Tidy(&lcprm.fBase);
 error_lcprm:
	return slim_false;
}

void
TBrowser_VPState_Finalize(TBrowser *self)
{
	slim_pix pix;

	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_BROWSER_VP_STATE);
	if (slim_pix_nil != pix) {
		TBrowser_DeleteLocalParam(self, pix);
	}
}

static void
TPointerHandler_GetWindowVPState(TPointerHandler *self, TBrowserWindow *in_window, slim_int *out_state)
{
	slim_pix param_pix;
	TWindowLocalParam_VPState *param;

	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VP_STATE);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return;
	}
	param = (TWindowLocalParam_VPState*)TBrowserWindow_LocateLocalParam(in_window, param_pix);
	*out_state = param->fNowState;
	TBrowserWindow_UnlocateLocalParam(in_window, param_pix);
}

static void
TPointerHandler_SetWindowVPState(TPointerHandler *self, TBrowserWindow *in_window, slim_int in_state)
{
	slim_pix param_pix;
	TWindowLocalParam_VPState *param;

	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VP_STATE);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return;
	}
	param = (TWindowLocalParam_VPState*)TBrowserWindow_LocateLocalParam(in_window, param_pix);
	param->fNowState = in_state;
	TBrowserWindow_UnlocateLocalParam(in_window, param_pix);
}

typedef TVPState (*TVPStateTable)[19];

static void
TPointerHandler_GetStateTable(TPointerHandler *self, TVPState (**out_state_table)[19])
{
	TPointerHandlerPref *pref;

	pref = TPointerHandler_Pref(self);

	if (pref->fBehaviorVersion == SLIM_POINTER_HANDLER_BEHAVIOR_VER_1_0 ) {
 		*out_state_table = (TVPStateTable)&cSlim_PointerHandler_StateTable_ver_1_0[0];
	} else if (pref->fBehaviorVersion == SLIM_POINTER_HANDLER_BEHAVIOR_VER_1_1)	{
 		*out_state_table = (TVPStateTable)&cSlim_PointerHandler_StateTable_ver_1_1[0];
	} else {
		SLIM_ASSERT(slim_false);
	}
}

static void
TPointerHandler_WindowDoAction(TPointerHandler *self, TBrowserWindow *in_window, slim_int in_state, slim_int in_keyevent, slim_int *out_state, TPointerHandlerWindowDoActionProc *out_proc)
{
	slim_int next_state;
	TVPState (*state_table)[19];

	TPointerHandler_GetStateTable(self, &state_table);
	next_state = state_table[in_state][in_keyevent].fNextState;
	if (next_state == VP_STATE_CONTINUING) {
		next_state = in_state;
	}
	*out_state = next_state;
	*out_proc = state_table[in_state][in_keyevent].fDoProc;
}

void
TPointerHandler_GetPointerActionProcAtKeyEvent(TPointerHandler *self, TBrowserWindow *in_window, slim_int in_keyevent, TPointerHandlerWindowDoActionProc *out_proc)
{
	slim_int now_state, next_state;

	TPointerHandler_GetWindowVPState(self, in_window, &now_state);
	TPointerHandler_WindowDoAction(self, in_window, now_state, in_keyevent, &next_state, out_proc);
	TPointerHandler_SetWindowVPState(self, in_window, next_state);
}

void
TPointerHandler_WindowClearVPState(TPointerHandler *self, TBrowserWindow *in_window)
{
	slim_pix param_pix;
	TWindowLocalParam_VPState *param;

	param_pix = TBrowserWindow_FindLocalParam(in_window, SLIM_BRLCPRM_WINDOW_VP_STATE);
	SLIM_ASSERT(slim_pix_nil != param_pix);
	if (slim_pix_nil == param_pix) {
		return;
	}
	param = (TWindowLocalParam_VPState*)TBrowserWindow_LocateLocalParam(in_window, param_pix);
	param->fNowState = VP_STATE_STOP;
	TBrowserWindow_UnlocateLocalParam(in_window, param_pix);
}

void
TPointerHandler_GetStatePointerMode(TPointerHandler *self, TBrowserWindow *in_window, slim_int *out_state)
{
	slim_int now_state;

	TPointerHandler_GetWindowVPState(self, in_window, &now_state);
	switch (now_state) {
	case VP_STATE_STOP:
	case VP_STATE_MOVE_UP_COUNT1:
	case VP_STATE_MOVE_UP_COUNT2:
	case VP_STATE_MOVE_UP_COUNT3:
	case VP_STATE_MOVE_DOWN_COUNT1:
	case VP_STATE_MOVE_DOWN_COUNT2:
	case VP_STATE_MOVE_DOWN_COUNT3:
	case VP_STATE_MOVE_RIGHT_COUNT1:
	case VP_STATE_MOVE_RIGHT_COUNT2:
	case VP_STATE_MOVE_RIGHT_COUNT3:
	case VP_STATE_MOVE_LEFT_COUNT1:
	case VP_STATE_MOVE_LEFT_COUNT2:
	case VP_STATE_MOVE_LEFT_COUNT3:
	case VP_STATE_MOVE_UPPERRIGHT_COUNT1:
	case VP_STATE_MOVE_UPPERRIGHT_COUNT2:
	case VP_STATE_MOVE_UPPERRIGHT_COUNT3:
	case VP_STATE_MOVE_UPPERLEFT_COUNT1:
	case VP_STATE_MOVE_UPPERLEFT_COUNT2:
	case VP_STATE_MOVE_UPPERLEFT_COUNT3:
	case VP_STATE_MOVE_LOWERRIGHT_COUNT1:
	case VP_STATE_MOVE_LOWERRIGHT_COUNT2:
	case VP_STATE_MOVE_LOWERRIGHT_COUNT3:
	case VP_STATE_MOVE_LOWERLEFT_COUNT1:
	case VP_STATE_MOVE_LOWERLEFT_COUNT2:
	case VP_STATE_MOVE_LOWERLEFT_COUNT3:
	case VP_STATE_NORMAL_KEYDOWN_COUNT1:
	case VP_STATE_NORMAL_KEYDOWN_COUNT2:
	case VP_STATE_NORMAL_KEYDOWN_COUNT3:
	case VP_STATE_NORMAL_KEYUP_COUNT1:
	case VP_STATE_NORMAL_KEYUP_COUNT2:
	case VP_STATE_NORMAL_KEYUP_COUNT3:
		*out_state = SLIM_VP_MODE_NORMAL;
		break;
	case VP_STATE_CONTEXT_KEYDOWN_COUNT1:
	case VP_STATE_CONTEXT_KEYDOWN_COUNT2:
	case VP_STATE_CONTEXT_KEYDOWN_COUNT3:
	case VP_STATE_CONTEXT_KEYUP_COUNT1:
	case VP_STATE_CONTEXT_KEYUP_COUNT2:
	case VP_STATE_CONTEXT_KEYUP_COUNT3:
	case VP_STATE_CONTEXT_WAITTING:
	case VP_STATE_CONTEXT_OPNE_MENU:
		*out_state = SLIM_VP_MODE_CONTEXTMENU;
		break;
	case VP_STATE_DRAG_KEYDOWN_DRAG:
	case VP_STATE_DRAG_KD_DRAG_UP:
	case VP_STATE_DRAG_KD_DRAG_DOWN:
	case VP_STATE_DRAG_KD_DRAG_RIGHT:
	case VP_STATE_DRAG_KD_DRAG_LEFT:
	case VP_STATE_DRAG_KD_DRAG_UPR:
	case VP_STATE_DRAG_KD_DRAG_UPL:
	case VP_STATE_DRAG_KD_DRAG_LOWR:
	case VP_STATE_DRAG_KD_DRAG_LOWL:
	case VP_STATE_DRAG_KEYUP_DRAG:
	case VP_STATE_DRAG_KU_DRAG_UP:
	case VP_STATE_DRAG_KU_DRAG_DOWN:
	case VP_STATE_DRAG_KU_DRAG_RIGHT:
	case VP_STATE_DRAG_KU_DRAG_LEFT:
	case VP_STATE_DRAG_KU_DRAG_UPR:
	case VP_STATE_DRAG_KU_DRAG_UPL:
	case VP_STATE_DRAG_KU_DRAG_LOWR:
	case VP_STATE_DRAG_KU_DRAG_LOWL:
	case VP_STATE_DRAG_KEYDOWN_DRAGGING:
	case VP_STATE_DRAG_KD_DRAGGING_UP:
	case VP_STATE_DRAG_KD_DRAGGING_DOWN:
	case VP_STATE_DRAG_KD_DRAGGING_RIGHT:
	case VP_STATE_DRAG_KD_DRAGGING_LEFT:
	case VP_STATE_DRAG_KD_DRAGGING_UPR:
	case VP_STATE_DRAG_KD_DRAGGING_UPL:
	case VP_STATE_DRAG_KD_DRAGGING_LOWR:
	case VP_STATE_DRAG_KD_DRAGGING_LOWL:
		*out_state = SLIM_VP_MODE_DRAG;
		break;
	case VP_STATE_DRAG_KEYUP_DRAGGING:
	case VP_STATE_DRAG_KU_DRAGGING_UP:
	case VP_STATE_DRAG_KU_DRAGGING_DOWN:
	case VP_STATE_DRAG_KU_DRAGGING_RIGHT:
	case VP_STATE_DRAG_KU_DRAGGING_LEFT:
	case VP_STATE_DRAG_KU_DRAGGING_UPR:
	case VP_STATE_DRAG_KU_DRAGGING_UPL:
	case VP_STATE_DRAG_KU_DRAGGING_LOWR:
	case VP_STATE_DRAG_KU_DRAGGING_LOWL:
	case VP_STATE_DRAG_KEYDOWN_DRAGEND:
	case VP_STATE_DRAG_KD_DRAGEND_UP:
	case VP_STATE_DRAG_KD_DRAGEND_DOWN:
	case VP_STATE_DRAG_KD_DRAGEND_RIGHT:
	case VP_STATE_DRAG_KD_DRAGEND_LEFT:
	case VP_STATE_DRAG_KD_DRAGEND_UPR:
	case VP_STATE_DRAG_KD_DRAGEND_UPL:
	case VP_STATE_DRAG_KD_DRAGEND_LOWR:
	case VP_STATE_DRAG_KD_DRAGEND_LOWL:
		*out_state = SLIM_VP_MODE_DRAGGING;
		break;
	case VP_STATE_DRAG_KEYUP_DRAGEND:
	case VP_STATE_DRAG_KU_DRAGEND_UP:
	case VP_STATE_DRAG_KU_DRAGEND_DOWN:
	case VP_STATE_DRAG_KU_DRAGEND_RIGHT:
	case VP_STATE_DRAG_KU_DRAGEND_LEFT:
	case VP_STATE_DRAG_KU_DRAGEND_UPR:
	case VP_STATE_DRAG_KU_DRAGEND_UPL:
	case VP_STATE_DRAG_KU_DRAGEND_LOWR:
	case VP_STATE_DRAG_KU_DRAGEND_LOWL:
		*out_state = SLIM_VP_MODE_DRAGEND;
		break;
	default:
		SLIM_ASSERT(slim_false);
		*out_state = SLIM_VP_MODE_NORMAL;
		break;
	}
}

void
TPointerHandler_SetFlag4WayKeyPress(TPointerHandler *self, TBrowserWindow *in_window)
{
	slim_int state, keyflag = SLIM_FLAG_NONE;

	TPointerHandler_GetWindowVPState(self, in_window, &state);

	switch (state) {
	case VP_STATE_MOVE_UP_COUNT1:
	case VP_STATE_MOVE_UP_COUNT2:
	case VP_STATE_MOVE_UP_COUNT3:
	case VP_STATE_DRAG_KD_DRAG_UP:
	case VP_STATE_DRAG_KD_DRAGGING_UP:
	case VP_STATE_DRAG_KD_DRAGEND_UP:
	case VP_STATE_DRAG_KU_DRAG_UP:
	case VP_STATE_DRAG_KU_DRAGGING_UP:
	case VP_STATE_DRAG_KU_DRAGEND_UP:
		keyflag = SLIM_VP_VK_FLAG_UP;
		break;
	case VP_STATE_MOVE_DOWN_COUNT1:
	case VP_STATE_MOVE_DOWN_COUNT2:
	case VP_STATE_MOVE_DOWN_COUNT3:
	case VP_STATE_DRAG_KD_DRAG_DOWN:
	case VP_STATE_DRAG_KD_DRAGEND_DOWN:
	case VP_STATE_DRAG_KD_DRAGGING_DOWN:
	case VP_STATE_DRAG_KU_DRAGGING_DOWN:
	case VP_STATE_DRAG_KU_DRAG_DOWN:
	case VP_STATE_DRAG_KU_DRAGEND_DOWN:
		keyflag = SLIM_VP_VK_FLAG_DOWN;
		break;
	case VP_STATE_MOVE_RIGHT_COUNT1:
	case VP_STATE_MOVE_RIGHT_COUNT2:
	case VP_STATE_MOVE_RIGHT_COUNT3:
	case VP_STATE_DRAG_KD_DRAG_RIGHT:
	case VP_STATE_DRAG_KD_DRAGGING_RIGHT:
	case VP_STATE_DRAG_KD_DRAGEND_RIGHT:
	case VP_STATE_DRAG_KU_DRAG_RIGHT:
	case VP_STATE_DRAG_KU_DRAGGING_RIGHT:
	case VP_STATE_DRAG_KU_DRAGEND_RIGHT:
		keyflag = SLIM_VP_VK_FLAG_RIGHT;
		break;
	case VP_STATE_MOVE_LEFT_COUNT1:
	case VP_STATE_MOVE_LEFT_COUNT2:
	case VP_STATE_MOVE_LEFT_COUNT3:
	case VP_STATE_DRAG_KD_DRAG_LEFT:
	case VP_STATE_DRAG_KD_DRAGEND_LEFT:
	case VP_STATE_DRAG_KD_DRAGGING_LEFT:
	case VP_STATE_DRAG_KU_DRAGGING_LEFT:
	case VP_STATE_DRAG_KU_DRAG_LEFT:
	case VP_STATE_DRAG_KU_DRAGEND_LEFT:
		keyflag = SLIM_VP_VK_FLAG_LEFT;
		break;
	case VP_STATE_MOVE_UPPERRIGHT_COUNT1:
	case VP_STATE_MOVE_UPPERRIGHT_COUNT2:
	case VP_STATE_MOVE_UPPERRIGHT_COUNT3:
	case VP_STATE_DRAG_KD_DRAG_UPR:
	case VP_STATE_DRAG_KD_DRAGGING_UPR:
	case VP_STATE_DRAG_KD_DRAGEND_UPR:
	case VP_STATE_DRAG_KU_DRAG_UPR:
	case VP_STATE_DRAG_KU_DRAGGING_UPR:
	case VP_STATE_DRAG_KU_DRAGEND_UPR:
		keyflag |= SLIM_VP_VK_FLAG_UP;
		keyflag |= SLIM_VP_VK_FLAG_RIGHT;
		keyflag &= ~SLIM_VP_VK_FLAG_DOWN;
		keyflag &= ~SLIM_VP_VK_FLAG_LEFT;
		break;
	case VP_STATE_MOVE_UPPERLEFT_COUNT1:
	case VP_STATE_MOVE_UPPERLEFT_COUNT2:
	case VP_STATE_MOVE_UPPERLEFT_COUNT3:
	case VP_STATE_DRAG_KD_DRAG_UPL:
	case VP_STATE_DRAG_KD_DRAGEND_UPL:
	case VP_STATE_DRAG_KD_DRAGGING_UPL:
	case VP_STATE_DRAG_KU_DRAGGING_UPL:
	case VP_STATE_DRAG_KU_DRAG_UPL:
	case VP_STATE_DRAG_KU_DRAGEND_UPL:
		keyflag |= SLIM_VP_VK_FLAG_UP;
		keyflag |= SLIM_VP_VK_FLAG_LEFT;
		keyflag &= ~SLIM_VP_VK_FLAG_DOWN;
		keyflag &= ~SLIM_VP_VK_FLAG_RIGHT;
		break;
	case VP_STATE_MOVE_LOWERRIGHT_COUNT1:
	case VP_STATE_MOVE_LOWERRIGHT_COUNT2:
	case VP_STATE_MOVE_LOWERRIGHT_COUNT3:
	case VP_STATE_DRAG_KD_DRAG_LOWR:
	case VP_STATE_DRAG_KD_DRAGEND_LOWR:
	case VP_STATE_DRAG_KD_DRAGGING_LOWR:
	case VP_STATE_DRAG_KU_DRAG_LOWR:
	case VP_STATE_DRAG_KU_DRAGGING_LOWR:
	case VP_STATE_DRAG_KU_DRAGEND_LOWR:
		keyflag |= SLIM_VP_VK_FLAG_DOWN;
		keyflag |= SLIM_VP_VK_FLAG_RIGHT;
		keyflag &= ~SLIM_VP_VK_FLAG_UP;
		keyflag &= ~SLIM_VP_VK_FLAG_LEFT;
		break;
	case VP_STATE_MOVE_LOWERLEFT_COUNT1:
	case VP_STATE_MOVE_LOWERLEFT_COUNT2:
	case VP_STATE_MOVE_LOWERLEFT_COUNT3:
	case VP_STATE_DRAG_KD_DRAG_LOWL:
	case VP_STATE_DRAG_KD_DRAGEND_LOWL:
	case VP_STATE_DRAG_KD_DRAGGING_LOWL:
	case VP_STATE_DRAG_KU_DRAGGING_LOWL:
	case VP_STATE_DRAG_KU_DRAG_LOWL:
	case VP_STATE_DRAG_KU_DRAGEND_LOWL:
		keyflag |= SLIM_VP_VK_FLAG_DOWN;
		keyflag |= SLIM_VP_VK_FLAG_LEFT;
		keyflag &= ~SLIM_VP_VK_FLAG_UP;
		keyflag &= ~SLIM_VP_VK_FLAG_RIGHT;
		break;
	default:
		SLIM_ASSERT(slim_false);
		keyflag = SLIM_FLAG_NONE;
		break;
	}
	TPointerHandler_Set4WayKeyflag(self, in_window, keyflag);
}

void
TPointerHandler_WindowSetStateDragMode(TPointerHandler *self, TBrowserWindow *in_window)
{
	TPointerHandler_SetWindowVPState(self, in_window, VP_STATE_DRAG_KEYUP_DRAG);
}

void
TPointerHandler_WindowSetStateNormalMode(TPointerHandler *self, TBrowserWindow *in_window)
{
	TPointerHandler_SetWindowVPState(self, in_window, VP_STATE_STOP);
}

void
TPointerHandler_WindowPointerMoveProc(TPointerHandler *self, TBrowserWindow *in_window)
{
	TPointerHandlerPref *pref;
	slim_int keyflag;

	pref = TPointerHandler_Pref(self);
	keyflag = TPointerHandler_Get4WayKeyflag(self, in_window);
	if (SLIM_FLAG_NONE == keyflag) {
		TPointerHandler_SetFirstKeyDownTime(self, in_window);
	}
	TPointerHandler_SetFlag4WayKeyPress(self, in_window);
	TPointerHandler_PointerMoveEvent(self, in_window);
	TPointerHandler_WindowSetTimer(self, in_window, pref->fOneClickTimer);
}

void
TPointerHandler_WindowMouseMoveTimerProc(TPointerHandler *self, TBrowserWindow *in_window)
{
	TPointerHandlerPref *pref;
	slim_int x, y, timer_arg;
	slim_bool long_press_flag;

	pref = TPointerHandler_Pref(self);
	long_press_flag = TPointerHandler_GetLongPressFlag(self, in_window);
	if (long_press_flag) {
		TPointerHandler_PointerMoveEvent(self, in_window);
		timer_arg = pref->fSecondSetTimer;
	} else {
		TPointerHandler_SetLongPressFlag(self, in_window, slim_true);
		timer_arg = pref->fFirstSetTimer;
	}
	TPointerHandler_GetPointerStates(self, in_window, &x, &y, slim_nil, slim_nil);
	TPointerHandler_WindowMoveCursorTo(self, in_window, x, y);
	TPointerHandler_UpdateElapsedTime(self, in_window);
	TPointerHandler_WindowSetTimer(self, in_window, timer_arg);
}

void
TPointerHandler_WindowSetTimerPressAndHoldProc(TPointerHandler *self, TBrowserWindow *in_window)
{
	TPointerHandlerPref *pref;
	slim_int type;

	TPointerHandler_GetPointerPressAndHoldType(self, in_window, &type);
	if (SLIM_POINTER_HANDLER_DRAGTYPE_NONE == type) {
		return;
	} else {
		pref = TPointerHandler_Pref(self);
		TPointerHandler_WindowSetTimer(self, in_window, pref->fPressAndHoldTime);
	}
}

void
TPointerHandler_WindowPointerStopProc(TPointerHandler *self, TBrowserWindow *in_window)
{
	slim_bool enable_contextmenu;

	TPointerHandler_KeyReleaseEvent(self, in_window);

	enable_contextmenu = TPointerHandler_CanSetContextmenuMode(self, in_window);
	if (enable_contextmenu) {
		TPointerHandler_SetContextmenuTimer(self, in_window);
	}
}

void
TPointerHandler_WindowMouseDownAndUpProc(TPointerHandler *self, TBrowserWindow *in_window)
{
	slim_bool enable_contextmenu;

	TPointerHandler_WindowMouseDown(self, in_window);
	TPointerHandler_WindowMouseUp(self, in_window);

	enable_contextmenu = TPointerHandler_CanSetContextmenuMode(self, in_window);
	if (enable_contextmenu) {
		TPointerHandler_SetContextmenuTimer(self, in_window);
	}
}

void
TPointerHandler_WindowMouseClickProc(TPointerHandler *self, TBrowserWindow *in_window)
{
	slim_bool enable_contextmenu;

	TPointerHandler_WindowMouseClick(self, in_window);

	enable_contextmenu = TPointerHandler_CanSetContextmenuMode(self, in_window);
	if (enable_contextmenu) {
		TPointerHandler_SetContextmenuTimer(self, in_window);
	}
}

void
TPointerHandler_WindowMouseDblClickProc(TPointerHandler *self, TBrowserWindow *in_window)
{
	slim_bool enable_contextmenu;

	TPointerHandler_WindowMouseDblClick(self, in_window);

	enable_contextmenu = TPointerHandler_CanSetContextmenuMode(self, in_window);
	if (enable_contextmenu) {
		TPointerHandler_SetContextmenuTimer(self, in_window);
	}
}

void
TPointerHandler_WindowMouseTriClickProc(TPointerHandler *self, TBrowserWindow *in_window)
{
	slim_bool enable_contextmenu;

	TPointerHandler_WindowMouseTriClick(self, in_window);

	enable_contextmenu = TPointerHandler_CanSetContextmenuMode(self, in_window);
	if (enable_contextmenu) {
		TPointerHandler_SetContextmenuTimer(self, in_window);
	}
}

void
TPointerHandler_WindowContextModeFirstDblClickProc(TPointerHandler *self, TBrowserWindow *in_window)
{
	TPointerHandler_WindowMouseClick(self, in_window);
	TPointerHandler_WindowMouseDblClick(self, in_window);
}

void
TPointerHandler_WindowContextModeSecndDblClickProc(TPointerHandler *self, TBrowserWindow *in_window)
{
	TPointerHandler_WindowMouseDblClick(self, in_window);
}

void
TPointerHandler_WindowContextModeTriClickProc(TPointerHandler *self, TBrowserWindow *in_window)
{
	TPointerHandler_WindowMouseTriClick(self, in_window);
}

void
TPointerHandler_SetContextmenuModeProc(TPointerHandler *self, TBrowserWindow *in_window)
{
	slim_int x, y, shape;

	TPointerHandler_GetPointerStates(self, in_window, &x, &y, slim_nil, slim_nil);
	shape = TPointerHandler_WindowQueryPointerShape(self, in_window);
	TPointerHandler_WindowNotifyPointerStates(self, in_window, x, y, SLIM_FLAG_NONE, shape, SLIM_POINTER_HANDLER_STATE_CONTEXT_MENU);
}

void
TPointerHandler_WindowOpenContextmenuProc(TPointerHandler *self, TBrowserWindow *in_window)
{
	TPointerHandler_WindowOpenContextmenu(self, in_window);
}

void
TPointerHandler_WindowOpenContextmenuTimerProc(TPointerHandler *self, TBrowserWindow *in_window)
{
	TPointerHandlerPref *pref;

	pref = TPointerHandler_Pref(self);
	TPointerHandler_WindowSetTimer(self, in_window, (pref->fDblClickTimeout));
}

void
TPointerHandler_WindowMouseDownProc(TPointerHandler *self, TBrowserWindow *in_window)
{
	slim_int x, y, shape, drag_type;

	TPointerHandler_GetPointerStates(self, in_window, &x, &y, slim_nil, slim_nil);
	TPointerHandler_GetPointerDragType(self, in_window, &drag_type);
	switch (drag_type) {
	case SLIM_POINTER_HANDLER_DRAGTYPE_DEFAULT:
	case SLIM_POINTER_HANDLER_DRAGTYPE_DRAG:
		TPointerHandler_WindowMouseDown(self, in_window);
		break;
	case SLIM_POINTER_HANDLER_DRAGTYPE_TEXTSELECT:
		TPointerHandler_WindowStartTextSelection(self, in_window);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	shape = TPointerHandler_WindowQueryPointerShape(self, in_window);
	TPointerHandler_WindowNotifyPointerStates(self, in_window, x, y, SLIM_MOUSE_LEFT_MASK, shape, SLIM_POINTER_HANDLER_STATE_DRAGGING);
}

void
TPointerHandler_WindowMouseUpForInheriteModeProc(TPointerHandler *self, TBrowserWindow *in_window)
{
	slim_int x, y, shape, drag_type;

	TPointerHandler_GetPointerStates(self, in_window, &x, &y, slim_nil, slim_nil);
	TPointerHandler_GetPointerDragType(self, in_window, &drag_type);
	switch (drag_type) {
	case SLIM_POINTER_HANDLER_DRAGTYPE_DEFAULT:
	case SLIM_POINTER_HANDLER_DRAGTYPE_DRAG:
		TPointerHandler_WindowMouseUp(self, in_window);
		break;
	case SLIM_POINTER_HANDLER_DRAGTYPE_TEXTSELECT:
		TPointerHandler_WindowFinishTextSelection(self, in_window);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	shape = TPointerHandler_WindowQueryPointerShape(self, in_window);
	TPointerHandler_WindowNotifyPointerStates(self, in_window, x, y, SLIM_FLAG_NONE, shape, SLIM_POINTER_HANDLER_STATE_DRAG_WAIT);
}

void
TPointerHandler_WindowMouseUpToNormalModeProc(TPointerHandler *self, TBrowserWindow *in_window)
{
	slim_int x, y, shape, drag_type;
	slim_bool enable_contextmenu;

	TPointerHandler_GetPointerStates(self, in_window, &x, &y, slim_nil, slim_nil);
	TPointerHandler_GetPointerDragType(self, in_window, &drag_type);
	switch (drag_type) {
	case SLIM_POINTER_HANDLER_DRAGTYPE_DEFAULT:
	case SLIM_POINTER_HANDLER_DRAGTYPE_DRAG:
		TPointerHandler_WindowMouseUp(self, in_window);
		break;
	case SLIM_POINTER_HANDLER_DRAGTYPE_TEXTSELECT:
		TPointerHandler_WindowFinishTextSelection(self, in_window);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TPointerHandler_SetMouseDragMode(self, in_window, slim_false);
	shape = TPointerHandler_WindowQueryPointerShape(self, in_window);
	TPointerHandler_WindowNotifyPointerStates(self, in_window, x, y, SLIM_FLAG_NONE, shape, SLIM_POINTER_HANDLER_STATE_NORMAL);

	enable_contextmenu = TPointerHandler_CanSetContextmenuMode(self, in_window);
	if (enable_contextmenu) {
		TPointerHandler_SetContextmenuTimer(self, in_window);
	}
}

void
TPointerHandler_SetModeNormalToDragProc(TPointerHandler *self, TBrowserWindow *in_window)
{
	slim_int x, y, shape, drag_type;

	TPointerHandler_GetPointerPressAndHoldType(self, in_window, &drag_type);
	switch (drag_type) {
	case SLIM_POINTER_HANDLER_DRAGTYPE_DRAG:
		TPointerHandler_BackUpWindowDefaultAction(self, in_window);
		break;
	case SLIM_POINTER_HANDLER_DRAGTYPE_DEFAULT:
	case SLIM_POINTER_HANDLER_DRAGTYPE_TEXTSELECT:
		/* nothing to do */
		break;
	case SLIM_POINTER_HANDLER_DRAGTYPE_NONE:
	default:
		SLIM_ASSERT(slim_false);
		return;
	}
	TPointerHandler_SetPointerDragType(self, in_window, drag_type);
	TPointerHandler_GetPointerStates(self, in_window, &x, &y, slim_nil, slim_nil);
	shape = TPointerHandler_WindowQueryPointerShape(self, in_window);
	TPointerHandler_WindowNotifyPointerStates(self, in_window, x, y, SLIM_FLAG_NONE, shape, SLIM_POINTER_HANDLER_STATE_DRAG_WAIT);
}

void
TPointerHandler_SetModeDragToNormalProc(TPointerHandler *self, TBrowserWindow *in_window)
{
	slim_int x, y, shape, press_type, drag_type;

	TPointerHandler_GetPointerPressAndHoldType(self, in_window, &press_type);
	SLIM_ASSERT(SLIM_POINTER_HANDLER_DRAGTYPE_NONE != press_type);
	if (SLIM_POINTER_HANDLER_DRAGTYPE_NONE == press_type) {
		return;
	}

	TPointerHandler_GetPointerDragType(self, in_window, &drag_type);
	switch (drag_type) {
	case SLIM_POINTER_HANDLER_DRAGTYPE_DRAG:
		TPointerHandler_SetWindowDefaultAction(self, in_window);
		break;
	case SLIM_POINTER_HANDLER_DRAGTYPE_DEFAULT:
	case SLIM_POINTER_HANDLER_DRAGTYPE_TEXTSELECT:
		/* nothing to do */
		break;
	case SLIM_POINTER_HANDLER_DRAGTYPE_NONE:
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TPointerHandler_GetPointerStates(self, in_window, &x, &y, slim_nil, slim_nil);
	shape = TPointerHandler_WindowQueryPointerShape(self, in_window);
	TPointerHandler_WindowNotifyPointerStates(self, in_window, x, y, SLIM_FLAG_NONE, shape, SLIM_POINTER_HANDLER_STATE_NORMAL);
}

#endif /* SLIM_CONFIG_USE_VIRTUALPOINTER */
