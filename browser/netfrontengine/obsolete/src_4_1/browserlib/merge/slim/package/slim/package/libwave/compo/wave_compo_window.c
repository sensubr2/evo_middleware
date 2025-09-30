/*
	wave_compo_window.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/package/wave/waveaws.h>
#include <slim/nf/browser/brwfocus.h>

#ifdef SLIM_CONFIG_USE_PLATE
#error If you use PLATE, you mustn't compile this file.
#endif

#define	WAVE_WINDOWCOMPO_FLAG_NEEDRENOVATE		0x001
#define	WAVE_WINDOWCOMPO_FLAG_VIEWMODE_DESKTOP	0x002

typedef struct TWindowCompoContext_	TWindowCompoContext;
typedef struct TWindowCompoAuxData_ TWindowCompoAuxData;

struct TWindowCompoAuxData_ {
	TBrowser *fBrowser;
	TBrowserWindow *fBrowserWindow;
	TWnd fFocusedPane;
	slim_int fMagNumer;
	slim_int fMagDenom;
	slim_int fFlag;
	TFocusHandler *fHandler;
	TFocusHandler *fDefaultFocusHandler;
	TFocusHandler fScrollHandler;
	WindowCompo_FileControlBrowseProc fFileControlBrowseProc;
	slim_opaque fFileControlBrowseArg;

	WindowCompo_KeyProc fHandleKeyPressProc;
	WindowCompo_KeyProc fHandleKeyReleaseProc;
	slim_opaque fHandleKeyArg;

#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
	TUIEventHandler *fUIEventHandler;
#endif

	TWnd fNextWindow;
	TWnd fPrevWindow;

	slim_int fRefreshCount;
	slim_int fVirtualWidth;	/* Width of VirtualDesktop */
	slim_int fVirtualHeight;/* Height of VirtualDesktop */

	TWaveAWSContext *fAWSContext;
	slim_int fControlCount;
	TWnd fFocusLayer;

	TWnd fFrameTop;
	TWnd fFrameBottom;
	TWnd fFrameRight;
	TWnd fFrameLeft;

	slim_opaque fAppData;
	void (*fDeleteAppDataProc)(slim_opaque in_data);
};

struct TWindowCompoContext_ {
	TWndClass fWindowCompoClass;
	TWndClassHandle fWindowCompoClassHandle;
};

#define TWindowCompo_LockAuxData(self, ctx)		((TWindowCompoAuxData *)(TWnd_LockAuxData((self), &ctx->fWindowCompoClass)))
#define TWindowCompo_UnlockAuxData(self, ctx)	(TWnd_UnlockAuxData((self)))
#define TWindowCompo_LocateAuxData(self, ctx)	((TWindowCompoAuxData *)(TWnd_LocateAuxData((self), &ctx->fWindowCompoClass)))
#define TWindowCompo_UnlocateAuxData(self, ctx)	(TWnd_UnlocateAuxData((self)))
#define TWindowCompo_ClassContext(self)	(TWindowCompoContext*)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_WINDOW)

#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
SLIM_PRIVATE slim_bool WindowCompo_DefaultKeyHandler(TBrowserWindow *in_bw, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers);
#endif
SLIM_PRIVATE slim_bool
TBorderWnd_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TRect r;

	TWnd_ContentRect(self, &r);
	TGraphics_SetColor(in_g, TWnd_ForegroundColor(self));
	TGraphics_FillRect(in_g, &r);

	return slim_true;
}

slim_bool 
TBorderWnd_HandleReshape(TWnd self, TRect *in_oldbound, TRect *in_newbound, 
						 TEvent *in_event)
{
	return slim_true;
}

SLIM_PRIVATE slim_bool
TBorderWnd_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TBorderWnd_HandlePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_RESHAPE, in_event, TBorderWnd_HandleReshape);
	}
	return WAVE_CLASS_WBP(self, in_event);
}

SLIM_PRIVATE TWnd
BorderWnd_New(TWnd in_parent, slim_char *in_title)
{
	TWnd wnd;
	TWave *wave = TWnd_Wave(in_parent);
	TRect r;

	TRect_SetXYWH(&r, 0, 0, 0, 0);
	wnd = TWave_Wnd_New(wave, in_parent, WAVE_WNDCLASS_GENERIC(wave), in_title, slim_strlen(in_title), WAVE_WNDFLAG_CHILD, &r, slim_nil);
	if (wnd) {
		TWnd_SetUserBehaviorProc(wnd, TBorderWnd_WndBehaviorProc);
		TWnd_SetForegroundColor(wnd, TWnd_ForegroundColor(in_parent));
	}
	return wnd;
}

slim_bool
TWindowCompo_CreateBorder(TWnd self)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LockAuxData(self, ctx);

	auxdata->fFrameTop = BorderWnd_New(self, SLIM_T("<Border-TOP>"));
	auxdata->fFrameBottom = BorderWnd_New(self, SLIM_T("<Border-BOTTOM>"));
	auxdata->fFrameLeft = BorderWnd_New(self, SLIM_T("<Border-LEFT>"));
	auxdata->fFrameRight = BorderWnd_New(self, SLIM_T("<Border-RIGHT>"));

	if (auxdata->fFrameTop == slim_nil || auxdata->fFrameBottom == slim_nil || auxdata->fFrameLeft == slim_nil || auxdata->fFrameRight == slim_nil) {
		goto error_exit;
	}
	TWindowCompo_UnlockAuxData(self, ctx);

	return slim_true;
error_exit:
	if (auxdata->fFrameTop) {
		TWnd_Delete(auxdata->fFrameTop);
		auxdata->fFrameTop = slim_nil;
	}
	if (auxdata->fFrameBottom) {
		TWnd_Delete(auxdata->fFrameBottom);
		auxdata->fFrameBottom = slim_nil;
	}
	if (auxdata->fFrameLeft) {
		TWnd_Delete(auxdata->fFrameLeft);
		auxdata->fFrameLeft = slim_nil;
	}
	if (auxdata->fFrameRight) {
		TWnd_Delete(auxdata->fFrameRight);
		auxdata->fFrameRight = slim_nil;
	}
	TWindowCompo_UnlockAuxData(self, ctx);
	return slim_false;
}

SLIM_PRIVATE void
TWindowCompo_Tidy(TWnd self)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;
	TFocusHandler *handler;

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LockAuxData(self, ctx);
	handler = auxdata->fDefaultFocusHandler;
	TFocusHandler_Finalize(&auxdata->fScrollHandler);
	TFocusHandler_Finalize(handler);
	slim_memory_free(handler);
	if (auxdata->fFocusLayer){
		TWnd_Delete(auxdata->fFocusLayer);
	}
	if (auxdata->fFrameTop){
		TWnd_Delete(auxdata->fFrameTop);
	}
	if (auxdata->fFrameLeft){
		TWnd_Delete(auxdata->fFrameLeft);
	}
	if (auxdata->fFrameBottom){
		TWnd_Delete(auxdata->fFrameBottom);
	}
	if (auxdata->fFrameRight){
		TWnd_Delete(auxdata->fFrameRight);
	}
	slim_memset(auxdata, 0, sizeof(TWindowCompoAuxData));
	TWindowCompo_UnlockAuxData(self, ctx);
}

SLIM_PRIVATE slim_bool
TWindowCompo_Init(TWnd self)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;
	TFocusHandler *handler;
	TRect r;

	handler = slim_memory_alloc(sizeof(TFocusHandler));
	if (!handler){
		return slim_false;
	}

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LockAuxData(self, ctx);
	slim_memset(auxdata, 0, sizeof(TWindowCompoAuxData));
	auxdata->fBrowser = slim_nil;
	auxdata->fBrowserWindow = slim_nil;
	auxdata->fFocusedPane = slim_nil;
	auxdata->fMagNumer = 100;
	auxdata->fMagDenom = 100;
	auxdata->fFlag = 0;
	auxdata->fFileControlBrowseProc = slim_nil;
	auxdata->fFileControlBrowseArg = slim_nil;
	auxdata->fHandleKeyPressProc = slim_nil;
	auxdata->fHandleKeyReleaseProc = slim_nil;
	auxdata->fHandleKeyArg = slim_nil;
#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
	auxdata->fUIEventHandler = slim_nil;
#endif
	auxdata->fNextWindow = slim_nil;
	auxdata->fPrevWindow = slim_nil;
	auxdata->fRefreshCount = 0;
	auxdata->fVirtualWidth = WAVE_WINDOWCOMPO_VIRTUALDESKTOP_OFF;
	auxdata->fVirtualHeight = WAVE_WINDOWCOMPO_VIRTUALDESKTOP_OFF;
	auxdata->fAWSContext = slim_nil;
	auxdata->fControlCount = 0;

	auxdata->fDefaultFocusHandler = handler;
	auxdata->fHandler = handler;
	auxdata->fAppData = slim_nil;
	auxdata->fDeleteAppDataProc = slim_nil;

	TWnd_ContentRect(self, &r);
	auxdata->fFocusLayer = TWave_FocusLayerCompo_New(TWnd_Wave(self), self, &r);
	if (auxdata->fFocusLayer == slim_nil){
		goto error_exit_layer;
	}
	if (!TWindowCompo_CreateBorder(self)){
		goto error_exit_border;
	}
	TWindowCompo_UnlockAuxData(self, ctx);
	return slim_true;

error_exit_border:
	TWnd_Delete(auxdata->fFocusLayer);
error_exit_layer:
	slim_memory_free(handler);
	TWindowCompo_UnlockAuxData(self, ctx);
	return slim_false;
}

SLIM_PRIVATE slim_bool
TWindowCompo_HandleInitialize(TWnd self, slim_opaque in_arg, TEvent *in_event)
{
	return TWindowCompo_Init(self);
}

SLIM_PRIVATE slim_bool
TWindowCompo_HandleFinalize(TWnd self, TEvent *in_event)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LockAuxData(self, ctx);
	if (auxdata->fAppData && auxdata->fDeleteAppDataProc) {
		(*auxdata->fDeleteAppDataProc)(auxdata->fAppData);
		auxdata->fAppData = slim_nil;
	}
	/* fFocusLayer is deleted automagically. 
		You must not call TWnd_Delete(auxdata->fFocusLayer). */
	auxdata->fFocusLayer = slim_nil;
	/* fFrameTop/Left/Right/Bottom is deleted automagically. 
		You must not call TWnd_Delete(auxdata->fFrameXxxx). */
	auxdata->fFrameTop = slim_nil;
	auxdata->fFrameLeft = slim_nil;
	auxdata->fFrameBottom = slim_nil;
	auxdata->fFrameRight = slim_nil;
	TWindowCompo_UnlockAuxData(self, ctx);

	TWindowCompo_Tidy(self);
	return slim_true;
}

SLIM_PRIVATE slim_bool
TWindowCompo_HandleReshape(TWnd self, TRect *in_oldframe, TRect *in_newframe, TEvent *in_event)
{
	TWaveAWSContext *awsctx;
	TBrowserWindow *bw;
	TRect r;
	TWnd wnd;
	slim_int width, height;
	slim_int scroll_size;
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;

	bw = TWindowCompo_BrowserWindow(self);
	wnd = TBrowserWindow_RootPane(bw)->fAWSPane;
	awsctx = TWindowCompo_WaveAWSContext(self);
	if (wnd) {
		r = *in_newframe;
		if (awsctx && TWaveAWSContext_IsEnabledFramedFocus(awsctx)){
			if (awsctx->fFramedFocusWidth < 0){
				TRect_Inset(&r, -awsctx->fFramedFocusWidth, -awsctx->fFramedFocusWidth);
			}
		}
		TWnd_Reshape(wnd, &r);

		ctx = TWindowCompo_ClassContext(self);
		auxdata = TWindowCompo_LocateAuxData(self, ctx);
		width = auxdata->fVirtualWidth;
		height = auxdata->fVirtualHeight;
		TWindowCompo_UnlocateAuxData(self, ctx);

		scroll_size = TWave_GUIStyle_SystemStyle(TWnd_Wave(self))->fScroll.fScrollSize;
		if(width == WAVE_WINDOWCOMPO_VIRTUALDESKTOP_OFF){
			TWnd_ContentRect(wnd, &r);
			width = r.fWidth;
			height = r.fHeight;
			if (TWnd_Flag(wnd) & WAVE_WNDFLAG_VSCROLL) {
				width += scroll_size;
			}
			if (TWnd_Flag(wnd) & WAVE_WNDFLAG_HSCROLL) {
				height += scroll_size;
			}
			TPaneCompo_SetVirtualGeometry(wnd, width, height);
		}

		/* Ugh! direct called pane compo method. */
		TPaneCompo_Revalidate(wnd, in_newframe->fWidth, in_newframe->fHeight);
		TWindowCompo_SetFocusFrameRect(self);
		TBrowser_WindowResize(TWindowCompo_Browser(self), TWindowCompo_BrowserWindow(self));
	}
	return slim_true;
}

SLIM_PRIVATE slim_bool
TWindowCompo_HandleKeyPress(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;
	TUIEventHandler *handler;
	TBrowserWindow *bw;
	TAWSEventListener listener;
	WindowCompo_KeyProc press_proc;

	ctx = TWindowCompo_ClassContext(self);

	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	bw = auxdata->fBrowserWindow;
	handler = auxdata->fUIEventHandler;
	press_proc = auxdata->fHandleKeyPressProc;
	TWindowCompo_UnlocateAuxData(self, ctx);

	if (press_proc) {
		slim_bool ret;

		auxdata = TWindowCompo_LockAuxData(self, ctx);
		ret = (*press_proc)(auxdata->fBrowser, auxdata->fBrowserWindow, in_keycode, in_keychar, in_modifiers, auxdata->fHandleKeyArg);
		TWindowCompo_UnlockAuxData(self, ctx);
		return ret;
	}

	if(handler == slim_nil)
		return WindowCompo_DefaultKeyHandler(bw, in_keycode, in_keychar, in_modifiers);
	
	TAWSWindowEventListener_Initialize(&listener, bw);
	TUIEventHandler_EmitKeyCharEvent(handler, &listener, in_keychar, in_modifiers);
	TUIEventHandler_EmitKeyDownEvent(handler, &listener, in_keycode, in_modifiers);
	TAWSEventListener_Finalize(&listener);

	/* all event eat for browser dom */
	return slim_true;
#else
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;
	TBrowserWindow *bw;
	TBrowserPane *pane;
	TBrowser *browser;
	slim_int flag, dir = -1;
	WindowCompo_KeyProc press_proc;

	ctx = TWindowCompo_ClassContext(self);

	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	bw = auxdata->fBrowserWindow;
	flag = auxdata->fFlag;
	browser = auxdata->fBrowser;
	press_proc = auxdata->fHandleKeyPressProc;
	TWindowCompo_UnlocateAuxData(self, ctx);

	if (press_proc) {
		slim_bool ret;

		auxdata = TWindowCompo_LockAuxData(self, ctx);
		ret = (*press_proc)(auxdata->fBrowser, auxdata->fBrowserWindow, in_keycode, in_keychar, in_modifiers, auxdata->fHandleKeyArg);
		TWindowCompo_UnlockAuxData(self, ctx);
		return ret;
	}

	switch (in_keycode){
	case SLIM_VK_LEFT:
	case SLIM_VK_RIGHT:
	case SLIM_VK_UP:
	case SLIM_VK_DOWN:
		switch (in_keycode){
		case SLIM_VK_LEFT:
			dir = SLIM_LEFT;
			break;
		case SLIM_VK_RIGHT:
			dir = SLIM_RIGHT;
			break;
		case SLIM_VK_UP:
			dir = SLIM_UP;
			break;
		case SLIM_VK_DOWN:
			dir = SLIM_DOWN;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		auxdata = TWindowCompo_LockAuxData(self, ctx);
		TBrowser_WindowMoveFocus(browser, bw, auxdata->fHandler, dir, slim_nil);
		TWindowCompo_UnlockAuxData(self, ctx);
		break;
	case SLIM_VK_PAGE_UP:
	case SLIM_VK_PAGE_DOWN:
		if (in_keycode == SLIM_VK_PAGE_UP)
			dir = SLIM_UP;
		else
			dir = SLIM_DOWN;
		auxdata = TWindowCompo_LockAuxData(self, ctx);
		TBrowser_WindowMoveFocus(browser, bw, &auxdata->fScrollHandler, dir, slim_nil);
		TWindowCompo_UnlockAuxData(self, ctx);
		break;
	case SLIM_VK_ENTER:
		pane = TBrowserWindow_FocusedPane(bw);
		if (pane && TPaneCompo_ImageSelectMode(pane->fAWSPane)){
			return slim_false;
		}
		TBrowser_WindowNotifyKeyPress(browser, bw, in_keycode, in_keychar, in_modifiers);
		TBrowser_WindowNotifyKeyRelease(browser, bw, in_keycode, in_keychar, in_modifiers);
		break;
	default:
		return WAVE_BASE_WBP(self, &ctx->fWindowCompoClass, in_event);
	}
	return slim_true;
#endif
}

SLIM_PRIVATE slim_bool
TWindowCompo_HandleKeyRelease(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;
	WindowCompo_KeyProc release_proc;

	ctx = TWindowCompo_ClassContext(self);

	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	release_proc = auxdata->fHandleKeyReleaseProc;
	TWindowCompo_UnlocateAuxData(self, ctx);

	if (release_proc) {
		slim_bool ret;

		auxdata = TWindowCompo_LockAuxData(self, ctx);
		ret = (*release_proc)(auxdata->fBrowser, auxdata->fBrowserWindow, in_keycode, in_keychar, in_modifiers, auxdata->fHandleKeyArg);
		TWindowCompo_UnlockAuxData(self, ctx);
		return ret;
	}

	return WAVE_BASE_WBP(self, &ctx->fWindowCompoClass, in_event);
}

SLIM_PRIVATE slim_bool
TWindowCompo_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TRect r;
	
	TGraphics_SetColor(in_g, TWnd_BackgroundColor(self));
	TWnd_ContentRect(self, &r);
	TRect_Offset0(&r);
	TGraphics_FillRect(in_g, &r);
	return slim_true;
}

SLIM_PRIVATE slim_bool
TWindowCompo_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_INITIALIZE, in_event, TWindowCompo_HandleInitialize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FINALIZE, in_event, TWindowCompo_HandleFinalize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_RESHAPE, in_event, TWindowCompo_HandleReshape);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYPRESS, in_event, TWindowCompo_HandleKeyPress);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYRELEASE, in_event, TWindowCompo_HandleKeyRelease);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TWindowCompo_HandlePaint);
	default:
		{
			TWindowCompoContext *ctx;
			ctx = TWindowCompo_ClassContext(self);
			return WAVE_BASE_WBP(self, &ctx->fWindowCompoClass, in_event);
		}
	}
}

SLIM_PRIVATE void
TWindowCompo_ShowBorder(TWnd self, 
						TWindowCompoAuxData *in_auxdata)
{
	if (in_auxdata->fFrameTop) {
		SLIM_ASSERT(in_auxdata->fAWSContext);
		TWnd_SetForegroundColor(in_auxdata->fFrameTop, in_auxdata->fAWSContext->fFramedFocusColor);
		TWnd_SetForegroundColor(in_auxdata->fFrameBottom, in_auxdata->fAWSContext->fFramedFocusColor);
		TWnd_SetForegroundColor(in_auxdata->fFrameLeft, in_auxdata->fAWSContext->fFramedFocusColor);
		TWnd_SetForegroundColor(in_auxdata->fFrameRight, in_auxdata->fAWSContext->fFramedFocusColor);
		TWnd_AddChild(self, in_auxdata->fFrameTop, -1);
		TWnd_AddChild(self, in_auxdata->fFrameBottom, -1);
		TWnd_AddChild(self, in_auxdata->fFrameLeft, -1);
		TWnd_AddChild(self, in_auxdata->fFrameRight, -1);
		TWnd_Show(in_auxdata->fFrameTop);
		TWnd_Show(in_auxdata->fFrameBottom);
		TWnd_Show(in_auxdata->fFrameLeft);
		TWnd_Show(in_auxdata->fFrameRight);
	}
}

SLIM_PRIVATE void
TWindowCompo_HideBorder(TWnd self, 
						TWindowCompoAuxData *in_auxdata)
{
	if (in_auxdata->fFrameTop) {
		TWnd_Hide(in_auxdata->fFrameTop);
		TWnd_Hide(in_auxdata->fFrameBottom);
		TWnd_Hide(in_auxdata->fFrameLeft);
		TWnd_Hide(in_auxdata->fFrameRight);
	}
}

/* API */

TWndClass *
TWave_WindowCompo_RegisterClassX(TWave *in_wave, slim_bool in_multi)
{
	TWindowCompoContext *ctx;
	TWndClassHandle class_handle;

	SLIM_ENTER(TWave_splitterCompo_RegisterClass);

	if (in_multi) {
		class_handle = TWave_TabChildCompo_ClassHandle(in_wave);
	} else {
		class_handle = -1;
	}

	ctx = slim_memory_zeroalloc(sizeof(TWindowCompoContext));
	if (ctx){
		ctx->fWindowCompoClass.fClassStyle = slim_nil;
		ctx->fWindowCompoClassHandle = TWave_WndClass_Register(in_wave, &ctx->fWindowCompoClass, class_handle,
															   sizeof(TWindowCompoAuxData), TWindowCompo_WndBehaviorProc);
		if (ctx->fWindowCompoClassHandle != -1){
			TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_WINDOW, (slim_opaque)ctx);
			TWave_WndClass_SetClassName(in_wave, ctx->fWindowCompoClassHandle, SLIM_T("window"));
			return &ctx->fWindowCompoClass;
		}
		slim_memory_free(ctx);
	}
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_WINDOW, (slim_opaque)slim_nil);
	return slim_nil;
}

void
TWave_WindowCompo_UnregisterClass(TWave *in_wave)
{
	TWindowCompoContext *ctx;
	ctx = (TWindowCompoContext*)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_WINDOW);
	if (ctx){
		slim_memory_free(ctx);
		TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_WINDOW, slim_nil);
	}
}

TWndClassHandle
TWave_WindowCompo_ClassHandle(TWave *in_wave)
{
	TWindowCompoContext *ctx = (TWindowCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_WINDOW);

	return ctx->fWindowCompoClassHandle;
}

TWnd
TWave_WindowCompo_NewWithInherit(TWave *in_wave, TWnd in_parent, TRect *in_bounds, TBrowser *in_browser, TWnd in_inherit)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;
	slim_int move_type, move_no_hscroll;
	slim_int scroll_type, scroll_no_hscroll;
	slim_int scroll_unit, scroll_amount;
	slim_int mag_num, mag_denom, flag;
	TWaveAWSContext *context;
	TWnd self;

	ctx = (TWindowCompoContext*)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_WINDOW);

	self = TWave_Wnd_New(in_wave, in_parent, &ctx->fWindowCompoClass, slim_nil, 0,
						 WAVE_WNDFLAG_CHILD | WAVE_WNDFLAG_CLIPSIBLINGS | WAVE_WNDFLAG_CLIPCHILDREN | WAVE_WNDFLAG_VISIBLE, in_bounds, slim_nil);
	if (!self){
		return slim_nil;
	}

	if (in_inherit == slim_nil){
		move_type = SLIM_NF_BRFOCUS_TYPE_SEARCH_2WAY;
		move_no_hscroll = slim_true;
		scroll_type = SLIM_NF_BRFOCUS_TYPE_SCROLL;
		scroll_no_hscroll = slim_false;
		scroll_unit   = SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL;
		scroll_amount = SLIM_CONFIG_WAVE_AWS_FONTDB_SIZE_NORMAL;
		mag_num = 100;
		mag_denom = 100;
		flag = 0;
		context = slim_nil;
	}else{
		auxdata = TWindowCompo_LocateAuxData(in_inherit, ctx);
		move_type = TFocusHandler_HandlerType(auxdata->fHandler);
		move_no_hscroll = TFocusHandler_NoHScroll(auxdata->fHandler);
		scroll_amount = TFocusHandler_YBasicScrollAmount(auxdata->fHandler, &scroll_unit);

		scroll_type = TFocusHandler_HandlerType(&auxdata->fScrollHandler);
		scroll_no_hscroll = TFocusHandler_NoHScroll(&auxdata->fScrollHandler);
		mag_num = auxdata->fMagNumer;
		mag_denom = auxdata->fMagDenom;
		flag = auxdata->fFlag;
		context = auxdata->fAWSContext;
		TWindowCompo_UnlocateAuxData(in_inherit, ctx);
	}

	auxdata = TWindowCompo_LockAuxData(self, ctx);
	auxdata->fBrowser = in_browser;
	auxdata->fMagNumer = mag_num;
	auxdata->fMagDenom = mag_denom;
	auxdata->fFlag = flag;
	auxdata->fAWSContext = context;

	TFocusHandler_Initialize(auxdata->fDefaultFocusHandler, in_browser);
	TFocusHandler_SetHandlerType(auxdata->fDefaultFocusHandler, move_type);
	TFocusHandler_SetAutoClear(auxdata->fDefaultFocusHandler, slim_true);
	TFocusHandler_SetNoHScroll(auxdata->fDefaultFocusHandler, move_no_hscroll);
	TFocusHandler_SetYBasicScrollAmount(auxdata->fDefaultFocusHandler, scroll_amount, scroll_unit);

	TFocusHandler_Initialize(&auxdata->fScrollHandler, in_browser);
	TFocusHandler_SetNoHScroll(&auxdata->fScrollHandler, scroll_no_hscroll);
	TFocusHandler_SetHandlerType(&auxdata->fScrollHandler, scroll_type);
	TFocusHandler_SetAutoClear(&auxdata->fScrollHandler, slim_true);

	TWindowCompo_UnlockAuxData(self, ctx);

	return self;
}

TWnd
TWave_WindowCompo_New(TWave *in_wave, TWnd in_parent, TRect *in_bounds)
{
	return TWave_WindowCompo_NewWithInherit(in_wave, in_parent, in_bounds, slim_nil/* Ugh! */, slim_nil);
}

TWnd
TWave_WindowCompo_SubClass(TWave *in_wave, TWnd in_parent, TWnd self)
{
	TWindowCompoContext *ctx;
	TWnd wnd;

	ctx = TWindowCompo_ClassContext(self);	
	TWnd_RemoveChild(in_parent, self);
	wnd = TWnd_SubClassWindow(self, ctx->fWindowCompoClassHandle);
	TWindowCompo_Tidy(wnd);
	TWindowCompo_Init(wnd);

	return wnd;
}

TBrowserWindow *
TWindowCompo_BrowserWindow(TWnd self)
{
	TWindowCompoContext *ctx;
	TBrowserWindow *ret;

	ctx = TWindowCompo_ClassContext(self);
	ret = TWindowCompo_LocateAuxData(self, ctx)->fBrowserWindow;
	TWindowCompo_UnlocateAuxData(self, ctx);

	SLIM_ASSERT(ret);  /* not ready browser window! */
	
	return ret;
}

void
TWindowCompo_SetBrowserWindow(TWnd self, TBrowserWindow *in_bw)
{
	TWindowCompoContext *ctx;
	ctx = TWindowCompo_ClassContext(self);
	TWindowCompo_LocateAuxData(self, ctx)->fBrowserWindow = in_bw;
	TWindowCompo_UnlocateAuxData(self, ctx);
}

TBrowser *
TWindowCompo_Browser(TWnd self)
{
	TWindowCompoContext *ctx;
	TBrowser *ret;
	ctx = TWindowCompo_ClassContext(self);

	ret = TWindowCompo_LocateAuxData(self, ctx)->fBrowser;
	TWindowCompo_UnlocateAuxData(self, ctx);

	SLIM_ASSERT(ret); /* not ready browser! */

	return ret;
}

void
TWindowCompo_SetBrowser(TWnd self, TBrowser *in_browser)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;
	ctx = TWindowCompo_ClassContext(self);

	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	auxdata->fBrowser = in_browser;
	auxdata->fHandler->fBrowser = in_browser;
	auxdata->fScrollHandler.fBrowser = in_browser;
	TWindowCompo_UnlocateAuxData(self, ctx);
}

void
TWindowCompo_Mag(TWnd self, slim_int *out_numer, slim_int *out_denom)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	if (out_numer) {
		*out_numer = auxdata->fMagNumer;
	}
	if (out_denom) {
		*out_denom = auxdata->fMagDenom;
	}
	TWindowCompo_UnlocateAuxData(self, ctx);
}

void
TWindowCompo_SetMag(TWnd self, slim_int in_numer, slim_int in_denom)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	auxdata->fMagNumer = in_numer;
	auxdata->fMagDenom = in_denom;
	TWindowCompo_UnlocateAuxData(self, ctx);
}

TWnd
TWindowCompo_FocusedPane(TWnd self)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;
	TWnd ret = slim_nil;

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LockAuxData(self, ctx);
	ret = auxdata->fFocusedPane;
	TWindowCompo_UnlockAuxData(self, ctx);

	return ret;
}

void
TWindowCompo_SetFocusFrameRect(TWnd self)
{
	TWaveAWSContext *awsctx;
	TWnd pane, root_pane;
	TRect pane_r, r;
	TBrowserWindow *bw;
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;
	slim_bool inc_x = slim_false, inc_y = slim_false;
	slim_bool inside_focus;
	slim_int width;

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LockAuxData(self, ctx);
	awsctx = auxdata->fAWSContext;
	if (!awsctx){
		goto error_exit;
	}
	if (!TWaveAWSContext_IsEnabledFramedFocus(awsctx)){
		goto error_exit;
	}
	bw = auxdata->fBrowserWindow;
	if (bw == slim_nil){
		goto error_exit;
	}
	inside_focus = (awsctx->fFramedFocusWidth > 0);
	width = SLIM_ABS(awsctx->fFramedFocusWidth);
	root_pane = bw->fRootPane->fAWSPane;
	pane = auxdata->fFocusedPane;
	if (pane == slim_nil || pane == root_pane || TPaneCompo_IsSelectedPane(pane)) {
		TWindowCompo_HideBorder(self, auxdata);
	} else {
		TWnd_FrameRectX(pane, &pane_r, self);
		if (inside_focus){
			/* inside frame focus. */
			TWnd_ContentRectX(pane, &pane_r, root_pane);
		}
		/* We have to display frame even for pane with no area */
		if (pane_r.fWidth == 0) {
			pane_r.fWidth++;
			inc_x = slim_true;
		}
		if (pane_r.fHeight == 0) {
			pane_r.fHeight++;
			inc_y = slim_true;
		}
		pane = TWnd_Parent(pane);
		while (pane && pane != self) {
			TWnd_FrameRectX(pane, &r, self);
			TRect_IntersectRect(&pane_r, &r, &pane_r);
			pane = TWnd_Parent(pane);
		}
		if (TRect_IsEmpty(&pane_r)) {
			TWindowCompo_HideBorder(self, auxdata);
		} else {
			if (inc_x) pane_r.fWidth--;
			if (inc_y) pane_r.fHeight--;

			if (inside_focus){
				/* inside focus. */
				r = pane_r;
				r.fHeight = width;
				TWnd_Reshape(auxdata->fFrameTop, &r);

				r.fY = pane_r.fY + pane_r.fHeight - width;
				TWnd_Reshape(auxdata->fFrameBottom, &r);

				r = pane_r;
				r.fWidth = width;
				TWnd_Reshape(auxdata->fFrameLeft, &r);

				r.fX = pane_r.fX + pane_r.fWidth - width;
				TWnd_Reshape(auxdata->fFrameRight, &r);
			}else{
				/* outside focus */
				r = pane_r;

				r.fY -= width;
				r.fHeight = width;
				r.fX -= width;
				r.fWidth += width * 2;
				TWnd_Reshape(auxdata->fFrameTop, &r);

				r.fY = pane_r.fY + pane_r.fHeight;
				TWnd_Reshape(auxdata->fFrameBottom, &r);

				r = pane_r;
				r.fX -= width;
				r.fWidth = width;
				TWnd_Reshape(auxdata->fFrameLeft, &r);

				r.fX = pane_r.fX + pane_r.fWidth;
				TWnd_Reshape(auxdata->fFrameRight, &r);
			}

			TWindowCompo_ShowBorder(self, auxdata);
		}
	}
	TWindowCompo_UnlockAuxData(self, ctx);
	return;

error_exit:
	TWindowCompo_HideBorder(self, auxdata);
	TWindowCompo_UnlockAuxData(self, ctx);
	return;
}

void
TWindowCompo_SetPaneFocus(TWnd self, TWnd in_pane)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;
	TWnd pane;

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LockAuxData(self, ctx);
	pane = auxdata->fFocusedPane;
	if (pane == in_pane) {
		goto exit_func;
	}
	if (pane) {
		TPaneCompo_SetFrameFocus(pane, slim_false);
	}
	if (in_pane) {
		TPaneCompo_SetFrameFocus(in_pane, slim_true);
	}
	auxdata->fFocusedPane = in_pane;
	TWindowCompo_SetFocusFrameRect(self);
	if (auxdata->fFocusLayer) {
		if (in_pane) {
			TFocusLayerCompo_ChangeParent(auxdata->fFocusLayer, in_pane);
		} else {
			TFocusLayerCompo_ChangeParent(auxdata->fFocusLayer, self);
		}
	}
 exit_func:
	TWindowCompo_UnlockAuxData(self, ctx);
}

void
TWindowCompo_NotifyDeletePane(TWnd self, TWnd in_pane)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;
	TWnd parent;

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LockAuxData(self, ctx);
	parent = TPaneCompo_Parent(in_pane);
	if (auxdata->fFocusedPane == in_pane){
		if (TWnd_IsInstanceOf(parent, TWnd_ClassHandle(in_pane))){
			TWindowCompo_SetPaneFocus(self, parent);
			TFocusLayerCompo_ChangeParent(auxdata->fFocusLayer, parent);
		}else{
			TWindowCompo_SetPaneFocus(self, slim_nil);
			TFocusLayerCompo_ChangeParent(auxdata->fFocusLayer, self);
		}
	}
	TWindowCompo_UnlockAuxData(self, ctx);
}

void
TWindowCompo_SetNeedRenovate(TWnd self, slim_bool in_need)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	if (in_need)
		auxdata->fFlag |= WAVE_WINDOWCOMPO_FLAG_NEEDRENOVATE;
	else
		auxdata->fFlag &= ~WAVE_WINDOWCOMPO_FLAG_NEEDRENOVATE;
	TWindowCompo_UnlocateAuxData(self, ctx);
}

slim_bool
TWindowCompo_NeedRenovate(TWnd self)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;
	slim_bool ret;

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	ret = (auxdata->fFlag & WAVE_WINDOWCOMPO_FLAG_NEEDRENOVATE) ? slim_true : slim_false;
	TWindowCompo_UnlocateAuxData(self, ctx);
	return ret;
}

void
TWindowCompo_SetDesktopViewMode(TWnd self, slim_bool in_desktop_mode, slim_int in_handler_type)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;
	TBrowserWindow *bw;
	TBrowser *browser;
	slim_bool changed = slim_false;

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LockAuxData(self, ctx);
	bw = auxdata->fBrowserWindow;
	browser = auxdata->fBrowser;

	if (in_desktop_mode && !(auxdata->fFlag & WAVE_WINDOWCOMPO_FLAG_VIEWMODE_DESKTOP)){
		auxdata->fFlag |= WAVE_WINDOWCOMPO_FLAG_VIEWMODE_DESKTOP;
		TBrowser_WindowSetFitIntoPane(browser, bw, slim_false);
		TBrowser_WindowSetTableLayout(browser, bw, SLIM_PREF_TABLELAYOUT_ORDINARY);
		TFocusHandler_SetNoHScroll(auxdata->fHandler, slim_false);
		changed = slim_true;
	}else if (!in_desktop_mode && (auxdata->fFlag & WAVE_WINDOWCOMPO_FLAG_VIEWMODE_DESKTOP)){
		auxdata->fFlag &= ~WAVE_WINDOWCOMPO_FLAG_VIEWMODE_DESKTOP;
		TBrowser_WindowSetTableLayout(browser, bw, SLIM_PREF_TABLELAYOUT_SPLITBIGTABLE);
		TBrowser_WindowSetFitIntoPane(browser, bw, slim_true);
		TFocusHandler_SetNoHScroll(auxdata->fHandler, slim_true);
		changed = slim_true;
	}
	TFocusHandler_SetHandlerType(auxdata->fHandler, in_handler_type);

	TWindowCompo_UnlockAuxData(self, ctx);

	if (changed){
		TBrowser_WindowRenovate(browser, bw, SLIM_BROWSER_RENOVATE_AWSFONTMETCHANGED, SLIM_FLAG_NONE);
	}
}

slim_bool
TWindowCompo_IsDesktopViewMode(TWnd self)
{
	TWindowCompoContext *ctx;
	slim_bool desktop_mode;

	ctx = TWindowCompo_ClassContext(self);
	desktop_mode = (TWindowCompo_LocateAuxData(self, ctx)->fFlag & WAVE_WINDOWCOMPO_FLAG_VIEWMODE_DESKTOP);
	TWindowCompo_UnlocateAuxData(self, ctx);

	return desktop_mode;
}

/* @param
 * in_region: based on in_pane
 *            callee has in_region's ownership and responsible to delete.
 */
void
TWindowCompo_SetFocusRegion(TWnd self, TWnd in_pane, TRegion in_region)
{
    TWindowCompoContext *ctx;
    TWindowCompoAuxData *auxdata;
	TWaveAWSContext *awsctx;
	TWnd focus_layer;
	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	focus_layer = auxdata->fFocusLayer;
	awsctx = auxdata->fAWSContext;
    TWindowCompo_UnlocateAuxData(self, ctx);

	if (focus_layer == slim_nil) return;

	if (TFocusLayerCompo_ParentPane(focus_layer) == in_pane &&
		awsctx != slim_nil &&
		TWaveAWSContext_IsEnabledPolygonalFocus(awsctx)){

		TFocusLayerCompo_SetColors(focus_layer, awsctx->fPolygonalFocusWidth, awsctx->fPolygonalFocusColors);
		TWnd_SetForegroundColor(focus_layer, TWaveAWSContext_PolygonalFocusColor(awsctx));
		TFocusLayerCompo_SetFocusRegion(focus_layer, in_region);
	} else {
		if (in_region) {
			TRegion_Delete(in_region);
		}
	}
}

void
TWindowCompo_RaizeFocusLayer(TWnd self, TWnd in_pane)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;
	
	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LockAuxData(self, ctx);
	if (auxdata->fFocusLayer && 
		TWnd_Parent(auxdata->fFocusLayer) == in_pane) {
		TFocusLayerCompo_ChangeParent(auxdata->fFocusLayer, in_pane);
	}
	TWindowCompo_UnlockAuxData(self, ctx);
}

void
TWindowCompo_SetVirtualDesktopMode(TWnd self, slim_int in_width, slim_int in_height)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;
	TRect r;
	TWnd pane;
	TBrowserPane *root_pane;
	TBrowserWindow *bw;
	slim_int scroll_size;

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	auxdata->fVirtualWidth = in_width;
	auxdata->fVirtualHeight = in_height;
	TWindowCompo_UnlocateAuxData(self, ctx);

	bw = TWindowCompo_BrowserWindow(self);
	root_pane = TBrowserWindow_RootPane(bw);
	pane = (TWnd)root_pane->fAWSPane;

	scroll_size = TWave_GUIStyle_SystemStyle(TWnd_Wave(self))->fScroll.fScrollSize;
	if(in_width == WAVE_WINDOWCOMPO_VIRTUALDESKTOP_OFF){
		TWnd_ContentRect(pane, &r);
		if (TWnd_Flag(pane) & WAVE_WNDFLAG_VSCROLL) {
			r.fWidth += scroll_size;
		}
		if (TWnd_Flag(pane) & WAVE_WNDFLAG_HSCROLL) {
			r.fHeight += scroll_size;
		}
		TPaneCompo_SetVirtualGeometry(pane, r.fWidth, r.fHeight);
	}else{
		in_width += scroll_size;
		in_height += scroll_size;
		TPaneCompo_SetVirtualGeometry(pane, in_width, in_height);
		TPaneCompo_Revalidate(pane, in_width, in_height);
	}
}

void
TWindowCompo_VirtualDesktopMode(TWnd self, slim_int *out_width, slim_int *out_height)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	*out_width = auxdata->fVirtualWidth;
	*out_height = auxdata->fVirtualHeight;
	TWindowCompo_UnlocateAuxData(self, ctx);
}

void
TWindowCompo_SetFileControlBrowseProc(TWnd self, WindowCompo_FileControlBrowseProc in_proc, slim_opaque in_arg)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	auxdata->fFileControlBrowseProc = in_proc;
	auxdata->fFileControlBrowseArg = in_arg;
	TWindowCompo_UnlocateAuxData(self, ctx);
}

slim_bool
TWindowCompo_SetFileControlFileName(TWnd self, TAWSControl in_filectrl, slim_char *in_name, slim_int in_name_len, slim_char *in_file, slim_int in_file_len, slim_char *in_mimetype, slim_int in_mimetype_len)
{
	slim_bool ret;
	slim_int flag;
	TWnd file;

	file = (TWnd)in_filectrl;
	if (in_file){
		TTextBoxCompo_SetSS(file, in_name, in_name_len);
		ret = TAWSFileCompo_SetFileInfo(in_filectrl, in_file, in_file_len, in_mimetype, in_mimetype_len);
		flag = WAVE_TEXTBOXCOMPO_EXITFLAG_OK;
	}else{
		flag = WAVE_TEXTBOXCOMPO_EXITFLAG_CANCEL;
		ret = slim_true;
	}
	if (TTextBoxCompo_IsEditing(file)){
		TTextBoxCompo_EnterEdit(file, slim_false, flag);
	}
	return ret;
}	

slim_bool
TWindowCompo_FileControlBrowse(TWnd self, TAWSControl in_filectrl)
{
	WindowCompo_FileControlBrowseProc proc;
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;
	slim_opaque arg;
	slim_bool ret;
	TString name;
	slim_char *accept, *fullpath, *mime;
	slim_int accept_len, fullpath_len, mime_len;

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	proc = auxdata->fFileControlBrowseProc;
	arg = auxdata->fFileControlBrowseArg;
	TWindowCompo_UnlocateAuxData(self, ctx);

	if (proc){
		name = TTextBoxCompo_TString((TWnd)in_filectrl);
		if (name){
			TAWSFileCompo_LockInfo(in_filectrl, &accept, &accept_len, &fullpath, &fullpath_len, &mime, &mime_len);

			ret = (*proc)(self, in_filectrl, TString_Lock(name), TString_Length(name), fullpath, fullpath_len, accept, accept_len, arg);
			TString_Unlock(name);
			TString_Delete(name);
			TAWSFileCompo_UnlockInfo(in_filectrl);
			return ret;
		}
	}
	return slim_false;
}

void
TWindowCompo_SetFocusHandler(TWnd self, TFocusHandler *in_handler)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;
	TFocusHandler *handler;

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	handler = auxdata->fHandler;
	if (in_handler == slim_nil){
		auxdata->fHandler = auxdata->fDefaultFocusHandler;
	}else{
		auxdata->fHandler = in_handler;
	}
	TWindowCompo_UnlocateAuxData(self, ctx);
}

TFocusHandler *
TWindowCompo_FocusHandler(TWnd self)
{
	TWindowCompoContext *ctx;
	TFocusHandler *ret;

	ctx = TWindowCompo_ClassContext(self);
	ret = TWindowCompo_LocateAuxData(self, ctx)->fHandler;
	TWindowCompo_UnlocateAuxData(self, ctx);

	return ret;
}

TFocusHandler *
TWindowCompo_DefaultFocusHandler(TWnd self)
{
	TWindowCompoContext *ctx;
	TFocusHandler *ret;

	ctx = TWindowCompo_ClassContext(self);
	ret = TWindowCompo_LocateAuxData(self, ctx)->fDefaultFocusHandler;
	TWindowCompo_UnlocateAuxData(self, ctx);

	return ret;
}

#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
void
TWindowCompo_SetUIEventHandler(TWnd self, TUIEventHandler *in_handler)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	auxdata->fUIEventHandler = in_handler;
	TWindowCompo_UnlocateAuxData(self, ctx);
}

TUIEventHandler*
TWindowCompo_UIEventHandler(TWnd self)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;
	TUIEventHandler *handler;

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	handler = auxdata->fUIEventHandler;
	TWindowCompo_UnlocateAuxData(self, ctx);

	return handler;
}

SLIM_PRIVATE slim_bool
WindowCompo_DefaultKeyHandler(TBrowserWindow *in_bw, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;
	TBrowserPane *pane;
	TBrowser *browser;
	slim_int flag, dir = -1, accesskey;
	TWnd wnd;


	wnd = (TWnd)in_bw->fAWSWindow;

	ctx = TWindowCompo_ClassContext(wnd);
	auxdata = TWindowCompo_LocateAuxData(wnd, ctx);
	flag = auxdata->fFlag;
	browser = auxdata->fBrowser;
	TWindowCompo_UnlocateAuxData(wnd, ctx);

	switch (in_keycode){
	case SLIM_VK_LEFT:
	case SLIM_VK_RIGHT:
	case SLIM_VK_UP:
	case SLIM_VK_DOWN:
		switch (in_keycode){
		case SLIM_VK_LEFT:
			dir = SLIM_LEFT;
			break;
		case SLIM_VK_RIGHT:
			dir = SLIM_RIGHT;
			break;
		case SLIM_VK_UP:
			dir = SLIM_UP;
			break;
		case SLIM_VK_DOWN:
			dir = SLIM_DOWN;
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}
		auxdata = TWindowCompo_LockAuxData(wnd, ctx);
		TBrowser_WindowMoveFocus(browser, in_bw, auxdata->fHandler, dir, slim_nil);
		TWindowCompo_UnlockAuxData(wnd, ctx);
		break;
	case SLIM_VK_PAGE_UP:
	case SLIM_VK_PAGE_DOWN:
		if (in_keycode == SLIM_VK_PAGE_UP)
			dir = SLIM_UP;
		else
			dir = SLIM_DOWN;
		auxdata = TWindowCompo_LockAuxData(wnd, ctx);
		TBrowser_WindowMoveFocus(browser, in_bw, &auxdata->fScrollHandler, dir, slim_nil);
		TWindowCompo_UnlockAuxData(wnd, ctx);
		break;
	case SLIM_VK_ENTER:
		if (TWindowCompo_UIEventHandler(wnd)){
			return slim_false;
		}
		pane = TBrowserWindow_FocusedPane(in_bw);
		if (pane && TPaneCompo_ImageSelectMode(pane->fAWSPane)){
			return slim_false;
		}
		TBrowser_WindowNotifyKeyPress(browser, in_bw, in_keycode, in_keychar, in_modifiers);
		TBrowser_WindowNotifyKeyRelease(browser, in_bw, in_keycode, in_keychar, in_modifiers);
		return slim_true;
		break;
	default:
		/* check : accesskey 0-9,*,# */
		if (in_keycode >= SLIM_VK_0 && in_keycode <= SLIM_VK_9) {
			accesskey = in_keycode - SLIM_VKBASE;
		} else if (in_keycode == SLIM_VK_ASTERISK) {
			accesskey = SLIM_C('*');
		} else if(in_keycode == SLIM_VK_NUMBER_SIGN) {
			accesskey = SLIM_C('#');
		} else {
			return slim_false;
		}
		return TBrowser_WindowNotifyAccessKey(browser, in_bw,accesskey);
	}
	return slim_true;
}

slim_bool
WindowCompo_DefaultUIEventHandler(TUIEventHandler *in_handler, TUIEvent *in_event)
{
	return !WindowCompo_DefaultKeyHandler(TUIEvent_BrowserWindow(in_event), TUIEvent_KeyCode(in_event), TUIEvent_KeyChar(in_event), TUIEvent_Modifier(in_event));
}
#endif

TWnd
TWindowCompo_NextWindow(TWnd self)
{
	TWindowCompoAuxData *auxdata;
	TWindowCompoContext *ctx;
	TWnd next;

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	next = auxdata->fNextWindow;
	TWindowCompo_UnlocateAuxData(self, ctx);
	return next;
}

TWnd
TWindowCompo_PrevWindow(TWnd self)
{
	TWindowCompoAuxData *auxdata;
	TWindowCompoContext *ctx;
	TWnd prev;

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	prev = auxdata->fPrevWindow;
	TWindowCompo_UnlocateAuxData(self, ctx);
	return prev;
}

void
TWindowCompo_SetNextWindow(TWnd self, TWnd in_wnd)
{
	TWindowCompoAuxData *auxdata;
	TWindowCompoContext *ctx;
	
	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	auxdata->fNextWindow = in_wnd;
	TWindowCompo_UnlocateAuxData(self, ctx);
}

void
TWindowCompo_SetPrevWindow(TWnd self, TWnd in_wnd)
{
	TWindowCompoAuxData *auxdata;
	TWindowCompoContext *ctx;
	
	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	auxdata->fPrevWindow = in_wnd;
	TWindowCompo_UnlocateAuxData(self, ctx);
}

void
TWindowCompo_RefreshCountReset(TWnd self)
{
	TWindowCompoAuxData *auxdata;
	TWindowCompoContext *ctx;
	
	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	auxdata->fRefreshCount = 0;
	TWindowCompo_UnlocateAuxData(self, ctx);
}

slim_int
TWindowCompo_RefreshCount(TWnd self)
{
	TWindowCompoAuxData *auxdata;
	TWindowCompoContext *ctx;
	slim_int count;
	
	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	count = auxdata->fRefreshCount;
	TWindowCompo_UnlocateAuxData(self, ctx);
	return count;
}

void
TWindowCompo_RefreshCountInc(TWnd self)
{
	TWindowCompoAuxData *auxdata;
	TWindowCompoContext *ctx;
	
	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	auxdata->fRefreshCount++;
	TWindowCompo_UnlocateAuxData(self, ctx);
}

slim_bool
TWindowCompo_IsFrameSet(TWnd self)
{
	TBrowserWindow *bw;
	TWnd pane;

	bw = TWindowCompo_BrowserWindow(self);
	pane = TBrowserWindow_RootPane(bw)->fAWSPane;
	return TPaneCompo_IsFrameSet(pane);
}

TWaveAWSContext *
TWindowCompo_WaveAWSContext(TWnd self)
{
	TWindowCompoAuxData *auxdata;
	TWindowCompoContext *ctx;
	TWaveAWSContext *awsctx;
	
	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	awsctx = auxdata->fAWSContext;
	TWindowCompo_UnlocateAuxData(self, ctx);

	return awsctx;
}

void
TWindowCompo_SetWaveAWSContext(TWnd self, TWaveAWSContext *in_context)
{
	TWindowCompoAuxData *auxdata;
	TWindowCompoContext *ctx;
	
	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	auxdata->fAWSContext = in_context;
	TWindowCompo_UnlocateAuxData(self, ctx);
}

void
TWindowCompo_IncrDecrControlCount(TWnd self, slim_int in_n)
{
	TWindowCompoAuxData *auxdata;
	TWindowCompoContext *ctx;
	
	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	auxdata->fControlCount += in_n;
	SLIM_ASSERT(auxdata->fControlCount >= 0);
	TWindowCompo_UnlocateAuxData(self, ctx);
}

slim_int
TWindowCompo_ControlCount(TWnd self)
{
	TWindowCompoAuxData *auxdata;
	TWindowCompoContext *ctx;
	slim_int n;
	
	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	n = auxdata->fControlCount;
	TWindowCompo_UnlocateAuxData(self, ctx);
	return n;
}

void
TWindowCompo_Delete(TWnd self)
{
	TBrowserWindow *bw;

	/* browser window delete */
	bw = TWindowCompo_BrowserWindow(self);
	if (bw) {
		TBrowser_WindowDelete(TWindowCompo_Browser(self), bw);
		TWindowCompo_SetBrowserWindow(self, slim_nil);
	}
	/* window delete */
	TWnd_Delete(self);
}

#ifdef SLIM_CONFIG_USE_WML
static TWMLSupport
TWindowCompo_WMLSupport(TWnd self)
{
	TWnd pane;

	pane = TWindowCompo_FocusedPane(self);
	if (pane) {
		SLIM_ASSERT(TWnd_IsInstanceOf(pane, TWave_PaneCompo_ClassHandle(TWnd_Wave(self))));
		return TPaneCompo_WMLSupport(pane);
	}
	return slim_nil;
}

/**
 * @return
 *   SLIM_E_OK success
 *   SLIM_E_INVAL there is no in_nth item
 *   SLIM_E_NOMEM insufficent memory
 *   SLIM_E_GENERIC other error
 */
slim_int
TWindowCompo_WMLButtonData(TWnd self, slim_int in_nth, TWMLButtonData *out_data)
{
	TWMLSupport support;
	slim_pix nth_pix;
	TString label;
	slim_int type;
	slim_bool is_option;
	slim_int len;

	support = TWindowCompo_WMLSupport(self);
	if (support == slim_nil) {
		return SLIM_E_GENERIC;
	}
	nth_pix = TWMLSupport_Nth(support, in_nth);
	if (nth_pix == slim_pix_nil) {
		return SLIM_E_INVAL;
	}

	label = TWMLSupport_GetItem(support, nth_pix, slim_nil, &type, &is_option, slim_nil);
	SLIM_ASSERT(label != slim_nil);
	len = TString_Length(label);
	out_data->fLabel = (slim_char *)slim_memory_alloc(len + 1);
	if (out_data->fLabel == slim_nil) {
		return SLIM_E_NOMEM;
	}

	slim_memcpy(out_data->fLabel, TString_Lock(label), len);
	TString_Unlock(label);
	out_data->fLabel[len] = SLIM_C('\0');
	out_data->fCharset = TWMLSupport_CharSet(support);
	out_data->fType = type;
	out_data->fIsOption = is_option;

	return SLIM_E_OK;
}

void
TWindowCompo_TidyWMLButtonData(TWnd self, TWMLButtonData *in_data)
{
	if (in_data) {
		if (in_data->fLabel) {
			slim_memory_free(in_data->fLabel);
		}
		slim_memset(in_data, 0, sizeof(TWMLButtonData));
	}
}

/**
 * @return
 *   SLIM_E_OK success
 *   SLIM_E_INVAL there is no in_nth item
 *   SLIM_E_GENERIC other error
 */
slim_int
TWindowCompo_NotifyWMLButtonAction(TWnd self, slim_int in_nth)
{
	TWMLSupport support;
	TAWSPane awspane;
	TWnd pane;
	TBrowserPane *bpane;
	slim_pix nth_pix;
	slim_pix pix;

	support = TWindowCompo_WMLSupport(self);
	if (support == slim_nil) {
		return SLIM_E_GENERIC;
	}

	nth_pix = TWMLSupport_Nth(support, in_nth);
	if (nth_pix == slim_pix_nil) {
		return SLIM_E_INVAL;
	}

	TWMLSupport_GetItem(support, nth_pix, &awspane, slim_nil, slim_nil, &pix);
	pane = (TWnd)awspane;
	if (pane == slim_nil) {
		return SLIM_E_GENERIC;
	}

	SLIM_ASSERT(TWnd_IsInstanceOf(pane, TWave_PaneCompo_ClassHandle(TWnd_Wave(pane))));
	bpane = TPaneCompo_BrowserPane(pane);
	TBrowser_PageInputNotifyWMLAction(TWindowCompo_Browser(self), bpane, pix);

	return SLIM_E_OK;
}
#endif /* SLIM_CONFIG_USE_WML */

void
TWindowCompo_SetKeyHandler(TWnd self, WindowCompo_KeyProc in_press_proc, WindowCompo_KeyProc in_release_proc, slim_opaque in_arg)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	auxdata->fHandleKeyPressProc = in_press_proc;
	auxdata->fHandleKeyReleaseProc = in_release_proc;
	auxdata->fHandleKeyArg = in_arg;
	TWindowCompo_UnlocateAuxData(self, ctx);
}

slim_opaque
TWindowCompo_AppData(TWnd self)
{
	TWindowCompoContext *ctx;
	slim_opaque data;

	ctx = TWindowCompo_ClassContext(self);
	data = TWindowCompo_LocateAuxData(self, ctx)->fAppData;
	TWindowCompo_UnlocateAuxData(self, ctx);

	return data;
}

void
TWindowCompo_SetAppData(TWnd self, slim_opaque in_data, void (*in_delete_proc)(slim_opaque in_data))
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	auxdata->fAppData = in_data;
	auxdata->fDeleteAppDataProc = in_delete_proc;
	TWindowCompo_UnlocateAuxData(self, ctx);
}
