/*
	wave_compo_window.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/package/wave/wavepws.h>
#include <slim/nf/browser/brwfocus.h>

#ifndef SLIM_CONFIG_USE_PLATE
#error If you don't use PLATE, you mustn't compile this file.
#endif

#include <slim/package/wave/wave_compo_window.h>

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

SLIM_PRIVATE void
TWindowCompo_GuessFileNameFromFullPath(TWnd self, slim_char *in_fullpath, slim_int in_len, slim_char **out_name, slim_int *out_name_len)
{
	slim_split_ss ss[2];
	slim_bool ret;

	/* splits fullpath with "/" or "\\" */
	SLIM_SPLIT_SS_SET(ss[0], in_fullpath, in_len);
	ret = slim_rsplboth_char(ss, SLIM_C('/'));
	if (ret) {
		*out_name_len = ss[1].len;
		*out_name = ss[1].s;
		return;
	}
	SLIM_SPLIT_SS_SET(ss[0], in_fullpath, in_len);
	ret = slim_rsplboth_char(ss, SLIM_C('\\'));
	if (ret) {
		*out_name_len = ss[1].len;
		*out_name = ss[1].s;
		return;
	}
	/* delimitor '/' and '\\' is not found */
	*out_name_len = ss[0].len;
	*out_name = ss[0].s;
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
	TRect_SetXYWH(&auxdata->fFocusedPaneRect, 0, 0, 0, 0);
	auxdata->fMagNumer = 100;
	auxdata->fMagDenom = 100;
	auxdata->fFlag = 0;
	auxdata->fFileControlBrowseProc = slim_nil;
	auxdata->fFileControlBrowseArg = slim_nil;
	auxdata->fFileControlAbortProc = slim_nil;
	auxdata->fFileControlAbortArg = slim_nil;
	auxdata->fFileControlQueryDisplayNameProc = slim_nil;
	auxdata->fFileControlQueryDisplayNameArg = slim_nil;
	auxdata->fHandleKeyPressProc = slim_nil;
	auxdata->fHandleKeyReleaseProc = slim_nil;
	auxdata->fHandleKeyArg = slim_nil;
#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
	auxdata->fUIEventHandler = slim_nil;
#endif
	auxdata->fRootPane = slim_nil;
	auxdata->fNextWindow = slim_nil;
	auxdata->fPrevWindow = slim_nil;
	auxdata->fRefreshCount = 0;
	auxdata->fVirtualWidth = WAVE_WINDOWCOMPO_VIRTUALDESKTOP_OFF;
	auxdata->fVirtualHeight = WAVE_WINDOWCOMPO_VIRTUALDESKTOP_OFF;
	auxdata->fPWSContext = slim_nil;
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
	TWavePWSContext *pwsctx;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	/*TBrowserWindow *bw;*/
#else
	TBrowserWindow *bw;
#endif
	TRect r;
	TWnd wnd;
	slim_int width, height;
	slim_int scroll_size;
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	TWindowCompo_BrowserWindow(self);
#else
	bw = TWindowCompo_BrowserWindow(self);
#endif
	wnd = TWindowCompo_RootPane(self);
	pwsctx = TWindowCompo_WavePWSContext(self);
	if (wnd) {
		r = *in_newframe;
		if (pwsctx && TWavePWSContext_IsEnabledFramedFocus(pwsctx)){
			if (pwsctx->fFramedFocusWidth < 0){
				TRect_Inset(&r, -pwsctx->fFramedFocusWidth, -pwsctx->fFramedFocusWidth);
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
	TUIEventHandler_EmitKeyDownEvent(handler, &listener, in_keycode, in_modifiers);
	TUIEventHandler_EmitKeyCharEvent(handler, &listener, in_keychar, in_modifiers);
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
		if (pane && TPageEditor_IsSelectImageMode(TBrowserPane_PageEditor(pane))){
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
#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
	TUIEventHandler *handler;
	TBrowserWindow *bw;
	TAWSEventListener listener;
#endif

	ctx = TWindowCompo_ClassContext(self);

	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	release_proc = auxdata->fHandleKeyReleaseProc;
#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
	bw = auxdata->fBrowserWindow;
	handler = auxdata->fUIEventHandler;
#endif
	TWindowCompo_UnlocateAuxData(self, ctx);

	if (release_proc) {
		slim_bool ret;

		auxdata = TWindowCompo_LockAuxData(self, ctx);
		ret = (*release_proc)(auxdata->fBrowser, auxdata->fBrowserWindow, in_keycode, in_keychar, in_modifiers, auxdata->fHandleKeyArg);
		TWindowCompo_UnlockAuxData(self, ctx);
		return ret;
	}
#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER

	if(handler)
	{
		TAWSWindowEventListener_Initialize(&listener, bw);
		TUIEventHandler_EmitKeyUpEvent(handler, &listener, in_keycode, in_modifiers);
		TAWSEventListener_Finalize(&listener);
	}

	return slim_true;
#else
	return WAVE_BASE_WBP(self, &ctx->fWindowCompoClass, in_event);
#endif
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
		SLIM_ASSERT(in_auxdata->fPWSContext);
		TWnd_SetForegroundColor(in_auxdata->fFrameTop, in_auxdata->fPWSContext->fFramedFocusColor);
		TWnd_SetForegroundColor(in_auxdata->fFrameBottom, in_auxdata->fPWSContext->fFramedFocusColor);
		TWnd_SetForegroundColor(in_auxdata->fFrameLeft, in_auxdata->fPWSContext->fFramedFocusColor);
		TWnd_SetForegroundColor(in_auxdata->fFrameRight, in_auxdata->fPWSContext->fFramedFocusColor);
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
			TWave_WndClass_SetClassName(in_wave, ctx->fWindowCompoClassHandle, SLIM_T("Window"));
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
	TWavePWSContext *context;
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
		scroll_amount = SLIM_CONFIG_WAVE_PWS_FONTDB_SIZE_NORMAL;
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
		context = auxdata->fPWSContext;
		TWindowCompo_UnlocateAuxData(in_inherit, ctx);
	}

	auxdata = TWindowCompo_LockAuxData(self, ctx);
	auxdata->fBrowser = in_browser;
	auxdata->fMagNumer = mag_num;
	auxdata->fMagDenom = mag_denom;
	auxdata->fFlag = flag;
	auxdata->fPWSContext = context;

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
TWindowCompo_RootPane(TWnd self)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;
	TWnd ret;

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LockAuxData(self, ctx);
	ret = auxdata->fRootPane;
	TWindowCompo_UnlockAuxData(self, ctx);

	return ret;
}

void
TWindowCompo_SetRootPane(TWnd self, TWnd in_rootpane)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;
	TWavePWSContext *pwsctx;

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LockAuxData(self, ctx);
	auxdata->fRootPane = in_rootpane;
	pwsctx = auxdata->fPWSContext;
	if (in_rootpane) {
		TFocusLayerCompo_ChangeParent(auxdata->fFocusLayer, in_rootpane);
	} else {
		TFocusLayerCompo_ChangeParent(auxdata->fFocusLayer, self);
	}
	if (pwsctx && TWavePWSContext_IsEnabledPolygonalFocus(pwsctx)) {
		TFocusLayerCompo_SetColors(auxdata->fFocusLayer, pwsctx->fPolygonalFocusWidth, pwsctx->fPolygonalFocusColors);
		TWnd_SetForegroundColor(auxdata->fFocusLayer, TWavePWSContext_PolygonalFocusColor(pwsctx));
	}
	TWindowCompo_UnlockAuxData(self, ctx);
}

void
TWindowCompo_SetFocusFrameRect(TWnd self)
{
	TWavePWSContext *pwsctx;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	TWnd root_pane;
#endif
	TRect pane_r, r;
	TBrowserWindow *bw;
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;
	slim_bool inc_x = slim_false, inc_y = slim_false;
	slim_bool inside_focus;
	slim_int width;

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LockAuxData(self, ctx);
	pwsctx = auxdata->fPWSContext;
	if (!pwsctx){
		goto error_exit;
	}
	if (!TWavePWSContext_IsEnabledFramedFocus(pwsctx)){
		goto error_exit;
	}
	bw = auxdata->fBrowserWindow;
	if (bw == slim_nil){
		goto error_exit;
	}
	inside_focus = (pwsctx->fFramedFocusWidth > 0);
	width = SLIM_ABS(pwsctx->fFramedFocusWidth);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	root_pane = auxdata->fRootPane;
#endif
	TRect_SetRect(&pane_r, &auxdata->fFocusedPaneRect);
	if (TRect_IsEmpty(&pane_r)) {
		TWindowCompo_HideBorder(self, auxdata);
	} else {
		/* We have to display frame even for pane with no area */
		if (pane_r.fWidth == 0) {
			pane_r.fWidth++;
			inc_x = slim_true;
		}
		if (pane_r.fHeight == 0) {
			pane_r.fHeight++;
			inc_y = slim_true;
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
TWindowCompo_SetFocusedPaneRect(TWnd self, TRect *in_rect)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LockAuxData(self, ctx);
	if (!TRect_IsEqual(&auxdata->fFocusedPaneRect, in_rect)) {
		TRect_SetRect(&auxdata->fFocusedPaneRect, in_rect);
		TWindowCompo_SetFocusFrameRect(self);
	}
	TWindowCompo_UnlockAuxData(self, ctx);
}

void
TWindowCompo_FocusedPaneRect(TWnd self, TRect *out_rect)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LockAuxData(self, ctx);
	TRect_SetRect(out_rect, &auxdata->fFocusedPaneRect);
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
TWindowCompo_SetFocusRegion(TWnd self, TRegion in_region)
{
    TWindowCompoContext *ctx;
    TWindowCompoAuxData *auxdata;
	TWavePWSContext *pwsctx;
	TWnd focus_layer;

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	focus_layer = auxdata->fFocusLayer;
	pwsctx = auxdata->fPWSContext;
    TWindowCompo_UnlocateAuxData(self, ctx);

	if (focus_layer == slim_nil) {
		return;
	}
	if (pwsctx != slim_nil && TWavePWSContext_IsEnabledPolygonalFocus(pwsctx)) {
		TFocusLayerCompo_SetFocusRegion(focus_layer, in_region);
	} else {
		if (in_region) {
			TRegion_Delete(in_region);
		}
	}
}

void
TWindowCompo_SetVirtualDesktopMode(TWnd self, slim_int in_width, slim_int in_height)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;
	TRect r;
	TWnd root_pane;

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	auxdata->fVirtualWidth = in_width;
	auxdata->fVirtualHeight = in_height;
	root_pane = auxdata->fRootPane;
	TWindowCompo_UnlocateAuxData(self, ctx);

	if(in_width == WAVE_WINDOWCOMPO_VIRTUALDESKTOP_OFF){
		TWnd_ContentRect(root_pane, &r);
		TPaneCompo_SetVirtualGeometry(root_pane, r.fWidth, r.fHeight);
	}else{
		TPaneCompo_SetVirtualGeometry(root_pane, in_width, in_height);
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

slim_bool
WindowCompo_FileSelectControl_EnterProc(TAWSControl in_filectrl, slim_opaque in_arg)
{
	TBrowserPane *pane;
	TBrowserWindow *brw_window;
	TWnd wc;
	
	SLIM_ASSERT(in_arg == slim_nil);
	
	pane = TPWSControl_GetBrowserPane(in_filectrl);
	brw_window = TBrowserPane_BrowserWindow(pane);
	wc = (TWnd)TBrowserWindow_AWSWindow(brw_window);
	SLIM_ASSERT(wc != slim_nil);
	SLIM_ASSERT(TWnd_IsInstanceOf(wc, TWave_WindowCompo_ClassHandle(TWnd_Wave(wc))));
	
	return TWindowCompo_FileControlBrowse(wc, in_filectrl);
}

slim_bool
WindowCompo_FileSelectControl_LeaveProc(TAWSControl in_filectrl, slim_opaque in_arg)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;
	TBrowserPane *pane;
	TBrowserWindow *brw_window;
	TWnd wc;
	WindowCompo_FileControlAbortProc abort_proc;
	slim_opaque abort_arg;

	SLIM_ASSERT(in_arg == slim_nil);

	pane = TPWSControl_GetBrowserPane(in_filectrl);
	brw_window = TBrowserPane_BrowserWindow(pane);
	wc = (TWnd)TBrowserWindow_AWSWindow(brw_window);
	SLIM_ASSERT(wc != slim_nil);
	SLIM_ASSERT(TWnd_IsInstanceOf(wc, TWave_WindowCompo_ClassHandle(TWnd_Wave(wc))));

	ctx = TWindowCompo_ClassContext(wc);
	auxdata = TWindowCompo_LocateAuxData(wc, ctx);
	abort_proc = auxdata->fFileControlAbortProc;
	abort_arg = auxdata->fFileControlAbortArg;
	TWindowCompo_UnlocateAuxData(wc, ctx);

	if (abort_proc) {
		(*abort_proc)(wc, in_filectrl, abort_arg);
	}

	return slim_true;
}

TString
WindowCompo_FileSelectControl_QueryDisplayNameProc(TAWSControl in_ctrl, TString in_path, slim_opaque in_arg)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;
	TBrowserPane *pane;
	TBrowserWindow *brw_window;
	TWnd wc;
	WindowCompo_FileControlQueryDisplayNameProc proc;
	slim_opaque arg;
	slim_char *path;
	slim_int path_len;
	slim_char *name = slim_nil;
	slim_int name_len = 0;
	TString display_name;
	
	SLIM_ASSERT(in_arg == slim_nil);

	pane = TPWSControl_GetBrowserPane(in_ctrl);
#ifdef ASE_SLIM_CONFIG_USE_BROWSERLIB_PATCH1	
	if (!pane) return slim_nil;
#endif
	brw_window = TBrowserPane_BrowserWindow(pane);
	wc = (TWnd)TBrowserWindow_AWSWindow(brw_window);
	ctx = TWindowCompo_ClassContext(wc);
	
	auxdata = TWindowCompo_LockAuxData(wc, ctx);
	proc = auxdata->fFileControlQueryDisplayNameProc;
	arg = auxdata->fFileControlQueryDisplayNameArg;
	TWindowCompo_UnlockAuxData(wc, ctx);

	path = TString_Lock(in_path);
	path_len = slim_strlen(path);

	if (proc) {
		(*proc)(wc, in_ctrl, path, path_len, &name, &name_len, arg);
		if (name == slim_nil) {
			name = path;
			name_len = path_len;
		}
	} else {
		TWindowCompo_GuessFileNameFromFullPath(wc, path, path_len, &name, &name_len);
	}
	TString_Unlock(in_path);

	display_name = String_NewSS(name, name_len);
	return display_name;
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

void
TWindowCompo_SetFileControlAbortProc(TWnd self, WindowCompo_FileControlAbortProc in_proc, slim_opaque in_arg)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	auxdata->fFileControlAbortProc = in_proc;
	auxdata->fFileControlAbortArg = in_arg;
	TWindowCompo_UnlocateAuxData(self, ctx);
}

void
TWindowCompo_SetFileControlQueryDisplayNameProc(TWnd self, WindowCompo_FileControlQueryDisplayNameProc in_proc, slim_opaque in_arg)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	auxdata->fFileControlQueryDisplayNameProc = in_proc;
	auxdata->fFileControlQueryDisplayNameArg = in_arg;
	TWindowCompo_UnlocateAuxData(self, ctx);
}

slim_bool
TWindowCompo_SetFileControlFileName(TWnd self, TAWSControl in_filectrl, slim_char *in_name, slim_int in_name_len, slim_char *in_file, slim_int in_file_len, slim_char *in_mimetype, slim_int in_mimetype_len)
{
	/* ToDo: rewrite this function if PLATE add API to set 3 strings at the same time. */
	/* Ugh!: This API leave in_name and in_name_len for compatibirity between AWS compo and PWS compo */
	TString tmp;
	TString fullpath = slim_nil;
	TString mimetype = slim_nil;
	TString old_fullpath = slim_nil;
	TString old_mimetype = slim_nil;
	slim_bool ret;

	TPWSControl_SetEditing(in_filectrl, slim_false);
	/* cancel file select ? */
	if (in_file == slim_nil) {	
		return slim_true;
	}

	/* set FullPath */
	tmp = TPWSFileSelectControl_GetFullPath(in_filectrl);
	if (tmp) {
		/* copy original string because PLFileSelect deletes it on TPWSFileSelectControl_SetXxx() */
		old_fullpath = String_NewTS(tmp);
	} else {
		old_fullpath = String_NewCS(SLIM_T(""));
	}
	if (old_fullpath == slim_nil) {
		goto exit_setfullpath;
	}
	fullpath = String_NewSS(in_file, in_file_len);
	if (fullpath == slim_nil) {
		goto exit_setfullpath;
	}
	ret = TPWSFileSelectControl_SetFullPath(in_filectrl, fullpath);
	TString_Delete(fullpath);
	if (!ret) {
		goto exit_setfullpath;
	}

	/* set MIMEType */
	tmp = TPWSFileSelectControl_GetMIMEType(in_filectrl);
	if (tmp) {
		old_mimetype = String_NewTS(tmp);
	} else {
		old_mimetype = String_NewCS(SLIM_T(""));
	}
	if (old_mimetype == slim_nil) {
		goto exit_setmime;
	}
	mimetype = String_NewSS(in_mimetype, in_mimetype_len);
	if (mimetype == slim_nil) {
		goto exit_setmime;
	}
	ret = TPWSFileSelectControl_SetMIMEType(in_filectrl, mimetype);
	TString_Delete(mimetype);
	if (!ret) {
		goto exit_setmime;
	}

	TString_Delete(old_fullpath);
	TString_Delete(old_mimetype);
	return slim_true;


exit_setmime:
	if (old_mimetype) {
		TString_Delete(old_mimetype);
	}
	ret = TPWSFileSelectControl_SetFullPath(in_filectrl, old_fullpath);
	SLIM_ASSERT(ret);
exit_setfullpath:
	if (old_fullpath) {
		TString_Delete(old_fullpath);
	}

	return slim_false;
}

slim_bool
TWindowCompo_FileControlBrowse(TWnd self, TAWSControl in_filectrl)
{
	WindowCompo_FileControlBrowseProc browse_proc;
	slim_opaque browse_arg;
	WindowCompo_FileControlQueryDisplayNameProc query_proc;
	slim_opaque query_arg;
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;
	TString fullpath;
	TString accept;
	slim_char *p_name;
	slim_char *p_fullpath;
	slim_char *p_accept;
	slim_int name_len;
	slim_int fullpath_len;
	slim_int accept_len;
	slim_bool ret = slim_false;
	TAWSControlInfo info;
	
	p_name = p_fullpath = p_accept = SLIM_T("");
	name_len = fullpath_len = accept_len = 0;

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	browse_proc = auxdata->fFileControlBrowseProc;
	browse_arg = auxdata->fFileControlBrowseArg;
	query_proc = auxdata->fFileControlQueryDisplayNameProc;
	query_arg = auxdata->fFileControlQueryDisplayNameArg;
	TWindowCompo_UnlocateAuxData(self, ctx);

	if (browse_proc){
		fullpath = TPWSFileSelectControl_GetFullPath(in_filectrl);
		if (fullpath) {
			fullpath = String_NewTS(fullpath); /* copy TString because FullPath were deleted in fFileControlBrowseProc */
			p_fullpath = TString_Lock(fullpath);
			fullpath_len = TString_Length(fullpath);
		}
		slim_memset(&info, 0, sizeof(TAWSControlInfo));
		TPWSControl_GetControlInfo(in_filectrl, &info);
		accept = info.fAccept;
		if (accept) {
			p_accept = TString_Lock(accept);
			accept_len = TString_Length(accept);
		}
		if (query_proc) {
			(*query_proc)(self, in_filectrl, p_fullpath, fullpath_len, &p_name, &name_len, query_arg);
		} else {
			TWindowCompo_GuessFileNameFromFullPath(self, p_fullpath, fullpath_len, &p_name, &name_len);
		}
		ret = (*browse_proc)(self, in_filectrl, p_name, name_len, p_fullpath, fullpath_len, p_accept, accept_len, browse_arg);
		
		if (fullpath) {
			TString_Unlock(fullpath);
			TString_Delete(fullpath);
		}
		if (accept) {
			TString_Unlock(accept);
			TString_Delete(accept);
		}
	}
	return ret;
}

void
TWindowCompo_SetFocusHandler(TWnd self, TFocusHandler *in_handler)
{
	TWindowCompoContext *ctx;
	TWindowCompoAuxData *auxdata;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	TFocusHandler *handler;
#endif

	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LocateAuxData(self, ctx);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	handler = auxdata->fHandler;
#endif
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
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	slim_int flag, dir = -1, accesskey;
#else
	slim_int dir = -1, accesskey;
#endif
	TWnd wnd;


	wnd = (TWnd)in_bw->fAWSWindow;

	ctx = TWindowCompo_ClassContext(wnd);
	auxdata = TWindowCompo_LocateAuxData(wnd, ctx);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	flag = auxdata->fFlag;
#endif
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
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_DEADCODE
		default:
			SLIM_ASSERT(slim_false);
			break;
#endif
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
		if (pane && TPageEditor_IsSelectImageMode(TBrowserPane_PageEditor(pane))){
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

TWavePWSContext *
TWindowCompo_WavePWSContext(TWnd self)
{
	TWindowCompoAuxData *auxdata;
	TWindowCompoContext *ctx;
	TWavePWSContext *pwsctx;
	
	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	pwsctx = auxdata->fPWSContext;
	TWindowCompo_UnlocateAuxData(self, ctx);

	return pwsctx;
}

void
TWindowCompo_SetWavePWSContext(TWnd self, TWavePWSContext *in_context)
{
	TWindowCompoAuxData *auxdata;
	TWindowCompoContext *ctx;
	
	ctx = TWindowCompo_ClassContext(self);
	auxdata = TWindowCompo_LocateAuxData(self, ctx);
	auxdata->fPWSContext = in_context;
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

	pane = TWindowCompo_RootPane(self);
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
