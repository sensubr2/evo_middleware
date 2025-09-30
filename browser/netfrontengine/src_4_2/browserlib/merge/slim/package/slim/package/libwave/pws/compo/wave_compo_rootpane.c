/*
	wave_compo_pane.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/package/wave/wavepws.h>
#include <slim/private/package/wave/focuspol.h>

#ifndef SLIM_CONFIG_USE_PLATE
#error If you don't use PLATE, you mustn't compile this file.
#endif

/* define */
#define WAVE_PANECOMPO_BORDER_WIDTH		1
#define WAVE_PANECOMPO_BORDER_FOCUSCOLOR	SLIM_COLOR_BLUE
#define WAVE_PANECOMPO_BORDER_COLOR	SLIM_COLOR_WHITE
#ifndef WAVE_PANECOMPO_X_MIN_FRAME_SIZE
#define WAVE_PANECOMPO_X_MIN_FRAME_SIZE	20
#endif
#ifndef WAVE_PANECOMPO_Y_MIN_FRAME_SIZE
#define WAVE_PANECOMPO_Y_MIN_FRAME_SIZE	20
#endif

#define	WAVE_PANECOMPO_FLAG_NONE		0
#define WAVE_PANECOMPO_FLAG_SCROLLED	0x001

#define WAVE_PANECOMPO_TOOLTIP_DEFAULT_X	2

#define WAVE_PANECOMPO_CLICK_THRESHOLD	5

/* type */
typedef struct TPaneCompoContext_ TPaneCompoContext;

typedef struct TPaneCompoAuxData_ {
	TWnd fWindowCompo;
	TBrowserPane *fPane;
	slim_int fTitleCharset;
	slim_bool fDragging;
	TString fTitle;
	slim_bool fImageSelectMode;
	TWnd	fVBorder;
	TWnd	fHBorder;
	TPaneCompoStyle *fStyle;
	TPaneCompoMode *fMode;
#ifdef SLIM_CONFIG_USE_WML
	TWMLSupport fWMLSupport;
#endif
	slim_int fFlag;
	TWnd fToolTip;
	TRect fSelectPaneRect;
	slim_int fMouseDownX;
	slim_int fMouseDownY;
	slim_int fMouseDownButton;

	slim_int fVirtualWidth;		/* Width size of Pane when VirtualDesktop is used */
	slim_int fVirtualHeight;	/* Height size of Pane when VirtualDesktop is used */

	slim_int fCustomBorderWidth;
	TColor fCustomBorderColor;
	TColor (*fCustomBorderPenProc)(slim_opaque, slim_int, slim_int, slim_int);
	slim_opaque fCustomBorderPenContext;
} TPaneCompoAuxData;

struct TPaneCompoContext_ {
	TWndClass fPaneClass;
	TWndClassHandle fPaneClassHandle;
	TPaneCompoStyle	fPaneStyle;
	TPaneCompoMode fPaneMode;
	void (*fEmergencyPaint)(TWnd self, TGraphics *in_g, slim_bool in_nocontent);
	slim_bool (*fKeyPress)(TBrowser *self, TBrowserPane *in_pane, slim_int in_keycode, slim_int in_keychar, slim_int in_modifier);
	slim_bool (*fKeyRelease)(TBrowser *self, TBrowserPane *in_pane, slim_int in_keycode, slim_int in_keychar, slim_int in_modifier);
#ifdef SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE
	slim_bool (*fUpdateGuidance)(TBrowser *self, TBrowserPane *in_pane, slim_int *inout_mask, slim_int *inout_flag);
#endif
	void (*fNotifyGotFocusProc)(TWnd self, slim_opaque in_arg);
	slim_opaque fNotifyGotFocusArg;
};


/* macro */

#define TPaneCompo_LockAuxData(self, ctx)		((TPaneCompoAuxData *)(TWnd_LockAuxData((self), &ctx->fPaneClass)))
#define TPaneCompo_UnlockAuxData(self, ctx)	(TWnd_UnlockAuxData((self)))
#define TPaneCompo_LocateAuxData(self, ctx)	((TPaneCompoAuxData *)(TWnd_LocateAuxData((self), &ctx->fPaneClass)))
#define TPaneCompo_UnlocateAuxData(self, ctx)	(TWnd_UnlocateAuxData((self)))
#define	TPaneCompo_ClassPointer(self, ctx)	((TPaneCompoClass*)TWave_WndClass_ClassPointer(TWnd_Wave((self)), TWnd_ClassHandle((self))))
#define	TPaneCompo_ClassContext(self)	((TPaneCompoContext*)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_ROOTPANE))


static slim_bool TPaneCompo_GetFocusedRect(TWnd self, slim_pix in_target_pix, TRect *out_rect);
static slim_pix TPaneCompo_GetFocusedPix(TWnd self,TWnd in_target);


SLIM_PRIVATE slim_bool
TPaneCompo_IsDragging(TWnd self)
{
	TPaneCompoContext *ctx = TPaneCompo_ClassContext(self);
	slim_bool ret;

	ret = TPaneCompo_LocateAuxData(self, ctx)->fDragging;
	TPaneCompo_UnlocateAuxData(self, ctx);

	return ret;
}

SLIM_PRIVATE void
TPaneCompo_SetDragging(TWnd self, slim_bool in_flag)
{
	TPaneCompoContext *ctx = TPaneCompo_ClassContext(self);
	TWave *wave;

	wave = TWnd_Wave(self);
	if (in_flag){
		TWnd_SetCapture(self);
	}else{
		if (TWave_CaptureWnd(wave) == self){
			TWave_ReleaseCapture(wave);
		}
	}
	TPaneCompo_LocateAuxData(self, ctx)->fDragging = in_flag;
	TPaneCompo_UnlocateAuxData(self, ctx);
}


SLIM_PRIVATE void
TPaneCompo_Tidy(TWnd self, slim_bool in_new)
{
	TPaneCompoContext *ctx;
	TPaneCompoAuxData *auxdata;

	ctx = TPaneCompo_ClassContext(self);
	auxdata = TPaneCompo_LockAuxData(self, ctx);
	if (!in_new){
		if (auxdata->fTitle)
			TString_Delete(auxdata->fTitle);
		if (auxdata->fVBorder)
			TWnd_Delete(auxdata->fVBorder);
		if (auxdata->fHBorder)
			TWnd_Delete(auxdata->fHBorder);
		if(auxdata->fToolTip){
			TWnd_Delete(auxdata->fToolTip);
		}
	}
	auxdata->fWindowCompo = slim_nil;
	auxdata->fPane = slim_nil;
	auxdata->fTitle = slim_nil;
	auxdata->fTitleCharset = SLIM_CHARSET_UNCERTAIN;
	auxdata->fDragging = slim_false;
	auxdata->fImageSelectMode = slim_false;
	auxdata->fVBorder = slim_nil;
	auxdata->fHBorder = slim_nil;
	auxdata->fFlag = WAVE_PANECOMPO_FLAG_NONE;
	auxdata->fToolTip = slim_nil;
	auxdata->fMouseDownX = 0;
	auxdata->fMouseDownY = 0;
	auxdata->fMouseDownButton = SLIM_MOUSEBUTTON_NONE;
	auxdata->fVirtualWidth = 0;
	auxdata->fVirtualHeight = 0;
	auxdata->fCustomBorderWidth = 0;
	auxdata->fCustomBorderColor = SLIM_COLOR_WHITE;
	auxdata->fCustomBorderPenProc = slim_nil;
	auxdata->fCustomBorderPenContext = slim_nil;
	TPaneCompo_UnlockAuxData(self, ctx);
}

SLIM_PRIVATE void
TPaneCompo_DrawFrameFocus(TWnd self, TGraphics *in_g)
{
	TRect r;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	TWave *wave;
#endif
	TPaneCompoStyle *style;

#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	wave = TWnd_Wave(self);
#endif
	style = TPaneCompo_Style(self);

	if (style->fBorder){
		TGraphics_SetColor(in_g, style->fFocusBorderColor);
		TGraphics_Lock(in_g, WAVE_LOCK_SCREEN_UPDATE);
		TWnd_FrameRectX(self, &r, self);
		TRect_Offset0(&r);
		TGraphics_FrameRect(in_g, &r, style->fBorder);
		TGraphics_Unlock(in_g, WAVE_LOCK_SCREEN_UPDATE);
	}
}

SLIM_PRIVATE slim_bool
TPaneCompo_HandleInitialize(TWnd self, slim_opaque in_arg, TEvent *in_event)
{
	TPaneCompoContext *ctx = TPaneCompo_ClassContext(self);
	TPaneCompoAuxData *auxdata;

	TPaneCompo_Tidy(self, slim_true);
	auxdata = TPaneCompo_LocateAuxData(self, ctx);
	auxdata->fStyle = TWave_PaneCompo_ClassStyle(TWnd_Wave(self));
	auxdata->fMode = TWave_PaneCompo_ClassMode(TWnd_Wave(self));
	TPaneCompo_UnlocateAuxData(self, ctx);
	if (ctx->fPaneMode.fDisableScrollBar)
		TWnd_OrFlag(self, WAVE_WNDFLAG_NOHSCROLL | WAVE_WNDFLAG_NOVSCROLL);
	return slim_true;
}

SLIM_PRIVATE slim_bool
TPaneCompo_HandleFinalize(TWnd self, TEvent *in_event)
{
	TPaneCompo_Tidy(self, slim_false);
	return slim_true;
}

SLIM_PRIVATE slim_bool
TPaneCompo_HandleCalcContentRect(TWnd self, TRect *in_frame, TRect *out_content, TEvent *in_event)
{
	TPaneCompoContext *ctx;
	TPaneCompoAuxData *auxdata;
	TPaneCompoStyle *style;

	TRect_SetRect(out_content, in_frame);
	ctx = TPaneCompo_ClassContext(self);
	auxdata = TPaneCompo_LocateAuxData(self, ctx);
	style = auxdata->fStyle;
	TRect_Inset(out_content, style->fBorder, style->fBorder);
	TPaneCompo_UnlocateAuxData(self, ctx);

	return slim_true;
}

SLIM_PRIVATE slim_bool
TPaneCompo_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TPaneCompoContext *ctx = TPaneCompo_ClassContext(self);
	TPaneCompoAuxData *auxdata;
	TRegion update = TWnd_UpdateRegion(self);
	TRegionVisit visit;
	TBrowser *browser;
	TBrowserPane *pane;
	TRect r, cr;
	TRect *rp;

	pane = TPaneCompo_BrowserPane(self);
	if (pane == slim_nil) {
		return slim_true;
	}

	if (ctx->fEmergencyPaint){
		TPageLayout *layout;
		TContent content;
		slim_bool abort, err;

		layout = slim_nil;
		content = slim_nil;
		abort = slim_true;
		err = slim_true;
		layout = TBrowserPane_PageEditor(pane)->fPageLayout;
		content = pane->fContent;
		if (content){
			abort = TContent_IsAbort(content);
			err = TContent_IsError(content);
		}
		if (layout && layout->fDocumentHeight == 0 && (abort || err)) {
			(*ctx->fEmergencyPaint)(self, in_g, (content == slim_nil));
			return slim_true;
		}
	}

	browser = TPaneCompo_Browser(self);
	if (TRegion_BeginVisit(update, &visit)) {
		rp = TRegion_VisitFirst(update, &visit);
		while (rp != slim_nil) {
			TRect_SetRect(&r, rp);
			TWnd_TransRect(TWnd_DesktopWnd(self), &r, self);
			TRect_SetRect(&in_g->fClipRect, &r);
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE 
            if (browser->fEnableDrawAtOnce)
            { 
			     if (pane->fBrowserWindow->fWinState == SLIM_BROWSER_WINSTATE_DOCDONE)
#endif
					 TBrowser_PanePaint(browser, pane, (TAWSDrawContext)in_g, &r);
#ifdef ASE_SLIM_CONFIG_USE_DRAWATONCE
			}else{
			TBrowser_PanePaint(browser, pane, (TAWSDrawContext)in_g, &r);
            }
#endif
			rp = TRegion_VisitNext(update, &visit);
		}
		TRegion_EndVisit(update, &visit);
	}

	/* draw custom border */
	auxdata = TPaneCompo_LockAuxData(self, ctx);
	if (auxdata->fCustomBorderWidth > 0) {
		if (auxdata->fCustomBorderPenProc) {
			TGraphics_SetPenProc(in_g, auxdata->fCustomBorderPenProc, auxdata->fCustomBorderPenContext);
			TGraphics_FrameRect(in_g, &cr, auxdata->fCustomBorderWidth);
			TGraphics_SetPenProc(in_g, slim_nil, slim_nil);
		} else {
			TGraphics_SetColor(in_g, auxdata->fCustomBorderColor);
			TGraphics_FrameRect(in_g, &cr, auxdata->fCustomBorderWidth);
		}
	}
	TPaneCompo_UnlockAuxData(self, ctx);

	return slim_true;
}

SLIM_PRIVATE slim_bool
TPaneCompo_HandleFramePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TPaneCompo_DrawFrameFocus(self, in_g);
	return WAVE_BASE_WBP(self, &TPaneCompo_ClassContext(self)->fPaneClass, in_event);
}

SLIM_PRIVATE void
TPaneCompo_HandleScrollUpDown(TWnd self, slim_bool in_horizontal, slim_int in_percent)
{
	TRect r;
	slim_int dx, dy;
	TBrowser *browser;
	TBrowserPane *pane;
	TScreen *screen;

	screen = TWnd_Screen(self);
	browser = TPaneCompo_Browser(self);
	pane = TPaneCompo_BrowserPane(self);
	TWnd_ContentRect(self, &r);
	if (in_horizontal) {
		dx = r.fWidth * in_percent / 100;
		dy = 0;
	} else {
		dx = 0;
		dy = r.fHeight * in_percent / 100;
	}
	TScreen_Lock(screen, WAVE_LOCK_SCREEN_UPDATE);
	TBrowser_PaneScrollBy(browser, pane, dx, dy);
	TScreen_Unlock(screen, WAVE_LOCK_SCREEN_UPDATE);
}

SLIM_PRIVATE slim_bool
TPaneCompo_HandleScrollLineUp(TWnd self, slim_bool in_horizontal, TEvent *in_event)
{
	SLIM_ENTER(TPaneCompo_HandleScrollLineUp);
	TPaneCompo_HandleScrollUpDown(self, in_horizontal, -10);
	return slim_true;
}

SLIM_PRIVATE slim_bool
TPaneCompo_HandleScrollLineDown(TWnd self, slim_bool in_horizontal, TEvent *in_event)
{
	SLIM_ENTER(TPaneCompo_HandleScrollLineDown);
	TPaneCompo_HandleScrollUpDown(self, in_horizontal, 10);
	return slim_true;
}

SLIM_PRIVATE slim_bool
TPaneCompo_HandleScrollPageUp(TWnd self, slim_bool in_horizontal, TEvent *in_event)
{
	SLIM_ENTER(TPaneCompo_HandleScrollPageUp);

	TPaneCompo_HandleScrollUpDown(self, in_horizontal, -90);
	return slim_true;
}

SLIM_PRIVATE slim_bool
TPaneCompo_HandleScrollPageDown(TWnd self, slim_bool in_horizontal, TEvent *in_event)
{
	SLIM_ENTER(TPaneCompo_HandleScrollPageDown);

	TPaneCompo_HandleScrollUpDown(self, in_horizontal, 90);
	return slim_true;
}

SLIM_PRIVATE slim_bool
TPaneCompo_HandleScrollAbsolute(TWnd self, slim_bool in_horizontal, slim_int in_pos, TEvent *in_event)
{
	TBrowser *browser = TPaneCompo_Browser(self);
	TBrowserPane *browser_pane = TPaneCompo_BrowserPane(self);
	TPageLayout *page_layout;
	slim_int x, y;
	TScreen *screen;

	SLIM_ENTER(TPaneCompo_HandleScrollAbsolute);

	if (browser_pane == slim_nil || browser == slim_nil)
		return slim_true;
	screen = TWnd_Screen(self);
	page_layout = &browser_pane->fPageLayout; /* Ugh!: */
	if (in_horizontal) {
		x = Wnd_ScrollRatioX(page_layout->fDocumentWidth, in_pos, TWnd_ScrollHRes(wnd), slim_false);
		y = page_layout->fDisplayTop;
	} else {
		x = page_layout->fDisplayLeft;
		y = Wnd_ScrollRatioX(page_layout->fDocumentHeight, in_pos, TWnd_ScrollVRes(wnd), slim_false);
	}
	TScreen_Lock(screen, WAVE_LOCK_SCREEN_UPDATE);
	TBrowser_PaneScrollTo(browser, browser_pane, x, y);
	TScreen_Unlock(screen, WAVE_LOCK_SCREEN_UPDATE);

	return slim_true;
}

SLIM_PRIVATE slim_bool
TPaneCompo_HandleMouseDown(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	TPaneCompoContext *ctx;
	TPaneCompoAuxData *auxdata;
	TAWSEventListener listener;
#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
	TUIEventHandler *handler;
#endif

	ctx = TPaneCompo_ClassContext(self);
	auxdata = TPaneCompo_LockAuxData(self, ctx);
	auxdata->fMouseDownX = in_x;
	auxdata->fMouseDownY = in_y;
	auxdata->fMouseDownButton = in_event->fKeyCode;
#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
	handler = TWindowCompo_UIEventHandler(auxdata->fWindowCompo);
#endif
	TPaneCompo_UnlockAuxData(self, ctx);

	if (TPWSPaneEventListener_Initialize(&listener, TPaneCompo_BrowserPane(self))) {
#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
		if (handler) {
			TUIEventHandler_EmitMouseDownEvent(handler, &listener, in_x, in_y, in_event->fKeyCode, in_event->fModifiers, 1);
		} else {
			TPWSEventListener_OnMouseDown(&listener, in_x, in_y, in_event->fKeyCode, in_event->fModifiers, 1);
		}
#else
		TPWSEventListener_OnMouseDown(&listener, in_x, in_y, in_event->fKeyCode, in_event->fModifiers, 1);
#endif
		TPWSEventListener_Finalize(&listener);
	}
	TPaneCompo_SetDragging(self, slim_true);
	return slim_true;
}


SLIM_PRIVATE slim_bool
TPaneCompo_HandleMouseUp(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	TPaneCompoContext *ctx;
	TPaneCompoAuxData *auxdata;
	slim_int down_x;
	slim_int down_y;
	slim_int dist;
	TAWSEventListener listener;
#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
	TUIEventHandler *handler;
#endif

	if (TPaneCompo_IsDragging(self)){
		ctx = TPaneCompo_ClassContext(self);
		auxdata = TPaneCompo_LockAuxData(self, ctx);
		down_x = auxdata->fMouseDownX;
		down_y = auxdata->fMouseDownY;
		auxdata->fMouseDownX = 0;
		auxdata->fMouseDownY = 0;
		auxdata->fMouseDownButton = SLIM_MOUSEBUTTON_NONE;
#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
		handler = TWindowCompo_UIEventHandler(auxdata->fWindowCompo);
#endif
		TPaneCompo_UnlockAuxData(self, ctx);

		if (TPWSPaneEventListener_Initialize(&listener, TPaneCompo_BrowserPane(self))) {
#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
			if (handler) {
				TUIEventHandler_EmitMouseUpEvent(handler, &listener, in_x, in_y, in_event->fKeyCode, in_event->fModifiers, 1);
			} else {
				TPWSEventListener_OnMouseUp(&listener, in_x, in_y, in_event->fKeyCode, in_event->fModifiers, 1);
			}
#else
			TPWSEventListener_OnMouseUp(&listener, in_x, in_y, in_event->fKeyCode, in_event->fModifiers, 1);
#endif
			dist = (in_x - down_x) * (in_x - down_x) + (in_y - down_y) * (in_y - down_y);
			if (dist < WAVE_PANECOMPO_CLICK_THRESHOLD * WAVE_PANECOMPO_CLICK_THRESHOLD) {
#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
				if (handler) {
					TUIEventHandler_EmitClickEvent(handler, &listener, in_x, in_y, in_event->fKeyCode, in_event->fModifiers, 1);
				} else {
					TPWSEventListener_OnClick(&listener, in_x, in_y, in_event->fKeyCode, in_event->fModifiers, 1);
				}
#else
				TPWSEventListener_OnClick(&listener, in_x, in_y, in_event->fKeyCode, in_event->fModifiers, 1);
#endif
			}
			TPWSEventListener_Finalize(&listener);
		}
		TPaneCompo_SetDragging(self, slim_false);
	}
	return slim_true;
}

SLIM_PRIVATE slim_bool
TPaneCompo_HandleMouseMove(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	TWave *wave;
	TAWSEventListener listener;
#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
	TPaneCompoContext *ctx;
	TPaneCompoAuxData *auxdata;
	TUIEventHandler *handler;
#endif

	wave = TWnd_Wave(self);
	if (TWnd_DesktopWnd(self) != TWave_ActiveDesktopWnd(wave)){
		return slim_true;
	}  
	if (TWnd_ParentFrame(self) != TWave_ActiveWnd(wave)){
		return slim_true;
	}
	
	switch (in_event->fID) {
	case SLIM_EVENT_MOUSEEXIT:
		TWave_Cursor_SetShape(wave, 0);
		return slim_true;
	case SLIM_EVENT_MOUSEENTER:
	case SLIM_EVENT_MOUSEMOVE:
		if (TPWSPaneEventListener_Initialize(&listener, TPaneCompo_BrowserPane(self))) {
#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
			ctx = TPaneCompo_ClassContext(self);
			auxdata = TPaneCompo_LockAuxData(self, ctx);
			handler = TWindowCompo_UIEventHandler(auxdata->fWindowCompo);
			TPaneCompo_UnlockAuxData(self, ctx);
			if (handler) {
				TUIEventHandler_EmitMouseMoveEvent(handler, &listener, in_x, in_y, in_event->fModifiers);
			} else {
				TPWSEventListener_OnMouseMove(&listener, in_x, in_y, in_event->fModifiers);
			}
#else
			TPWSEventListener_OnMouseMove(&listener, in_x, in_y, in_event->fModifiers);
#endif
			TPWSEventListener_Finalize(&listener);
		}
		return slim_true;
	default:
		break;
	}
	return slim_true;
}

SLIM_PRIVATE slim_bool
TPaneCompo_HandleFrameMouseDown(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	TPaneCompoContext *ctx;
	ctx = TPaneCompo_ClassContext(self);
	TBrowser_SetFocus(TPaneCompo_Browser(self), TWindowCompo_BrowserWindow(TPaneCompo_WindowCompo(self)), TPaneCompo_BrowserPane(self), slim_pix_nil, 0, 0);
	WAVE_BASE_WBP(self, &ctx->fPaneClass, in_event);
	return slim_true;
}

SLIM_PRIVATE slim_bool
TPaneCompo_HandleFrameMouseUp(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	TPaneCompoContext *ctx;
	TPaneCompoAuxData *auxdata;
	slim_int down_x;
	slim_int down_y;
	slim_int dist;
	TAWSEventListener listener;
#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
	TUIEventHandler *handler;
#endif

	if (TPaneCompo_IsDragging(self)){
		ctx = TPaneCompo_ClassContext(self);
		auxdata = TPaneCompo_LockAuxData(self, ctx);
		down_x = auxdata->fMouseDownX;
		down_y = auxdata->fMouseDownY;
		auxdata->fMouseDownX = 0;
		auxdata->fMouseDownY = 0;
		auxdata->fMouseDownButton = SLIM_MOUSEBUTTON_NONE;
#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
		handler = TWindowCompo_UIEventHandler(auxdata->fWindowCompo);
#endif
		TPaneCompo_UnlockAuxData(self, ctx);

		if (TPWSPaneEventListener_Initialize(&listener, TPaneCompo_BrowserPane(self))) {
#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
			if (handler) {
				TUIEventHandler_EmitMouseUpEvent(handler, &listener, in_x, in_y, in_event->fKeyCode, in_event->fModifiers, 1);
			} else {
				TPWSEventListener_OnMouseUp(&listener, in_x, in_y, in_event->fKeyCode, in_event->fModifiers, 1);
			}
#else
			TPWSEventListener_OnMouseUp(&listener, in_x, in_y, in_event->fKeyCode, in_event->fModifiers, 1);
#endif
			dist = (in_x - down_x) * (in_x - down_x) + (in_y - down_y) * (in_y - down_y);
			if (dist < WAVE_PANECOMPO_CLICK_THRESHOLD * WAVE_PANECOMPO_CLICK_THRESHOLD) {
#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
				if (handler) {
					TUIEventHandler_EmitClickEvent(handler, &listener, in_x, in_y, in_event->fKeyCode, in_event->fModifiers, 1);
				} else {
					TPWSEventListener_OnClick(&listener, in_x, in_y, in_event->fKeyCode, in_event->fModifiers, 1);
				}
#else
				TPWSEventListener_OnClick(&listener, in_x, in_y, in_event->fKeyCode, in_event->fModifiers, 1);
#endif
			}
			TPWSEventListener_Finalize(&listener);
		}
		TPaneCompo_SetDragging(self, slim_false);
	} else {
		TPaneCompoContext *ctx;
		ctx = TPaneCompo_ClassContext(self);
		WAVE_BASE_WBP(self, &ctx->fPaneClass, in_event);
	}
	return slim_true;
}

SLIM_PRIVATE slim_bool
TPaneCompo_HandleFrameMouseMove(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	TPaneCompoContext *ctx;
	TAWSEventListener listener;
#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
	TPaneCompoAuxData *auxdata;
	TUIEventHandler *handler;
#endif

	ctx = TPaneCompo_ClassContext(self);
	if (TPaneCompo_IsDragging(self)) {
		if (TPWSPaneEventListener_Initialize(&listener, TPaneCompo_BrowserPane(self))) {
#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
			auxdata = TPaneCompo_LockAuxData(self, ctx);
			handler = TWindowCompo_UIEventHandler(auxdata->fWindowCompo);
			TPaneCompo_UnlockAuxData(self, ctx);
			if (handler) {
				TUIEventHandler_EmitMouseMoveEvent(handler, &listener, in_x, in_y, in_event->fModifiers);
			} else {
				TPWSEventListener_OnMouseMove(&listener, in_x, in_y, in_event->fModifiers);
			}
#else
			TPWSEventListener_OnMouseMove(&listener, in_x, in_y, in_event->fModifiers);
#endif
			TPWSEventListener_Finalize(&listener);
		}
	} else {
		WAVE_BASE_WBP(self, &ctx->fPaneClass, in_event);
	}
	return slim_true;
}

static slim_bool
TPaneCompo_HandleMouseWheel(TWnd self, slim_int in_x, slim_int in_y, slim_int in_delta, TEvent *in_event)
{
	TPaneCompo_HandleScrollUpDown(self, slim_false, (in_delta < 0) ? 10 : -10);	/* Ugh!: Always vertical scroll! */
	return slim_true;
}

SLIM_PRIVATE slim_bool
TPaneCompo_HandleKeyPress(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifier, TEvent *in_event)
{
	TPaneCompoContext *ctx = TPaneCompo_ClassContext(self);
	TBrowser *browser;
	TBrowserPane *pane;

	pane = TPaneCompo_BrowserPane(self);
	browser = TPaneCompo_Browser(self);

	if (ctx->fKeyPress)
		return (*ctx->fKeyPress)(browser, pane, in_keycode, in_keychar, in_modifier);
	else
		return slim_false;
}

SLIM_PRIVATE slim_bool
TPaneCompo_HandleKeyRelease(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifier, TEvent *in_event)
{
	TPaneCompoContext *ctx = TPaneCompo_ClassContext(self);
	TBrowser *browser;
	TBrowserPane *pane;

	pane = TPaneCompo_BrowserPane(self);
	browser = TPaneCompo_Browser(self);

	if (ctx->fKeyRelease)
		return (*ctx->fKeyRelease)(browser, pane, in_keycode, in_keychar, in_modifier);
	else
		return slim_false;
}


SLIM_PRIVATE slim_int
TPaneCompo_ToolTip_YPos(TWnd self, TRect *in_target_rect, TRect *in_content_rect, slim_int in_tip_width, slim_int in_tip_height)
{

	TToolTipCompoStyle * style;

	slim_int target_bottom, target_top, content_bottom;

	style = TToolTipCompo_Style(self);

	target_bottom = in_target_rect->fY + in_target_rect->fHeight;
	target_top = in_target_rect->fY;
	content_bottom = in_content_rect->fY + in_content_rect->fHeight;

	if( target_bottom + in_tip_height + style->fSpacing <= content_bottom && target_bottom >= 0){
		return target_bottom + style->fSpacing;
	}
	if( target_top >= style->fSpacing + in_tip_height && target_top <= content_bottom ){
		return target_top - (in_tip_height + style->fSpacing);
	}
	return content_bottom - (in_tip_height + style->fSpacing);
}


SLIM_PRIVATE slim_int
TPaneCompo_ToolTip_XPos(TWnd self, TRect *in_target_rect, TRect *in_content_rect, slim_int in_tip_width, slim_int in_tip_height)
{
	if(in_tip_width > in_content_rect->fWidth)
		return WAVE_PANECOMPO_TOOLTIP_DEFAULT_X;

	if(in_target_rect->fX + in_tip_width < in_content_rect->fX + in_content_rect->fWidth)
		return in_target_rect->fX; /* left align */

	if(in_target_rect->fX + in_target_rect->fWidth - in_tip_width >= in_content_rect->fX)
		return in_target_rect->fX + in_target_rect->fWidth - in_tip_width; /* right align */
	return WAVE_PANECOMPO_TOOLTIP_DEFAULT_X;
}


SLIM_PRIVATE void
TPaneCompo_ToolTip_CalcPos(TWnd self, TWnd in_pane, TRect *in_rect, TRect *out_rect, slim_int in_width, slim_int in_height )
{
	TBrowserPane *pane;
	TAWSWindow wnd;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	/*TToolTipCompoStyle * style;*/
#else
	TToolTipCompoStyle * style;
#endif
	TRect r;
	slim_int x, y;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	TToolTipCompo_Style(self);
#else
	style = TToolTipCompo_Style(self);
#endif

	pane = TPaneCompo_BrowserPane(in_pane);
	wnd = TBrowserPane_AWSWindow(pane);

	TWnd_ContentRect(wnd, &r);
	x = TPaneCompo_ToolTip_XPos(self, in_rect, &r, in_width, in_height);
	y = TPaneCompo_ToolTip_YPos(self, in_rect, &r, in_width, in_height);
	TRect_SetXYWH(out_rect, x, y, in_width, in_height);
	TWnd_TransRect(wnd, out_rect, TWnd_DesktopWnd(self));

}


SLIM_PRIVATE void
TPaneCompo_ToolTip_CalcRect(TWnd self, TWnd in_pane, TRect *in_rect, TRect *out_rect)
{
	slim_int width,height;

	TToolTipCompo_CalcSize(self, &width, &height);
	TPaneCompo_ToolTip_CalcPos(self,in_pane,in_rect,out_rect,width,height);
}

SLIM_PRIVATE  void
TPaneCompo_TransViewport(TBrowserPane *self, TRect *inout_r)
{
	TPageLayout *layout;

	layout = &self->fPageLayout;
	inout_r->fX -= layout->fDisplayLeft;
	inout_r->fY -= layout->fDisplayTop;
}

SLIM_PRIVATE TString
TPaneCompo_MakeFocusedAltText(TWnd self, slim_pix in_target_pix)
{
	TPageElementInfo info;
	TBrowserPane *pane;
	TString target_text = slim_nil, work;

	pane =TPaneCompo_BrowserPane(self);	

	if (!MIMEInfo_IDIsHTML(TContent_Class(pane->fContent)->fMIMEInfoClass, TContent_ContentType(pane->fContent))) 
		return slim_nil;

	if (TBrowser_PanePageElementInfoByEventTarget(TPaneCompo_Browser(self), pane, in_target_pix, &info)){
		if (TPageElementInfo_Type(&info) == SLIM_PAGEELEMINFO_TYPE_IMAGE){
			work = TPageElementInfo_ImageAltText(&info);
			if (work){
				target_text = String_NewTS(work);
			}
		}
		TPageElementInfo_Tidy(&info);
	}

	return target_text;
}


#ifdef SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE
SLIM_PRIVATE slim_bool
TPaneCompo_HandleUpdateGuidance(TWnd self, TEvent *inout_event)
{
	TPaneCompoContext *ctx;
	TWnd tooltip = slim_nil;
	TRect target_r,tooltip_r;
	TString target_text = slim_nil;

	ctx = TPaneCompo_ClassContext(self);

	/* for tool tip */
	tooltip = TPaneCompo_ToolTip(self);
	if (tooltip != slim_nil){
		slim_pix target_pix;
		target_pix = TPaneCompo_GetFocusedPix(self, inout_event->fTarget);

		if(target_pix != slim_pix_nil){
			target_text = TPaneCompo_MakeFocusedAltText(self, target_pix);

			if(target_text != slim_nil){
				if (TString_Length(target_text) > 0) {
					if (TPaneCompo_GetFocusedRect(self, target_pix, &target_r)) {
						TToolTipCompo_SetLabel(tooltip, TString_Lock(target_text),TString_Length(target_text));
						TString_Unlock(target_text);

						TPaneCompo_ToolTip_CalcRect(tooltip, self, &target_r, &tooltip_r);
						TToolTipCompo_PopUp(tooltip, &tooltip_r);
					}
				}
				TString_Delete(target_text);
			}
		}

		if(target_pix == slim_pix_nil || target_text == slim_nil){
			TPaneCompo_CancelToolTip(self);
		}
	}

	if (ctx->fUpdateGuidance) {
		return (*ctx->fUpdateGuidance)(TPaneCompo_Browser(self), TPaneCompo_BrowserPane(self), &inout_event->fKeyChar, &inout_event->fKeyCode);
	} else {
		return slim_false;
	}
}
#endif

SLIM_PRIVATE slim_bool
TPaneCompo_HandleAction(TWnd self, slim_int in_action, slim_int in_type, slim_opaque in_arg, TEvent *in_event)
{
	return slim_true;
}

SLIM_PRIVATE slim_bool
TPaneCompo_HandleGotFocus(TWnd self, TWnd in_lost, TEvent *in_event)
{
	TWnd target;

	SLIM_ENTER(TPaneCompo_HandleGotFocus);

	target = in_event->fTarget;

	if (target == self) {
		TPaneCompoContext *ctx = TPaneCompo_ClassContext(self);
		
		if (ctx->fNotifyGotFocusProc) {
			(*ctx->fNotifyGotFocusProc)(self, ctx->fNotifyGotFocusArg);
		}
	}
	return slim_true;
}

SLIM_PRIVATE slim_bool
TPaneCompo_HandleLostFocus(TWnd self, TWnd in_gotfocus, TEvent *in_event)
{
	TPaneCompoContext *ctx;
	TPaneCompoAuxData *auxdata;
	slim_int x, y;
	slim_int button, modifiers;
	TWave *wave;
	TWnd tooltip;
	TAWSEventListener listener;
#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
	TUIEventHandler *handler;
#endif

	tooltip = TPaneCompo_ToolTip(self);
	if (tooltip)
		TPaneCompo_CancelToolTip(self);

	wave = TWnd_Wave(self);
	if (TPaneCompo_IsDragging(self)){
		TWave_Event_GetMousePos(wave, &x, &y);
		ctx = TPaneCompo_ClassContext(self);
		auxdata = TPaneCompo_LockAuxData(self, ctx);
		button = auxdata->fMouseDownButton;
		auxdata->fMouseDownX = 0;
		auxdata->fMouseDownY = 0;
		auxdata->fMouseDownButton = SLIM_MOUSEBUTTON_NONE;
#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
		handler = TWindowCompo_UIEventHandler(auxdata->fWindowCompo);
#endif
		TPaneCompo_UnlockAuxData(self, ctx);
		modifiers = 0;	/* Ugh! */

		if (TPWSPaneEventListener_Initialize(&listener, TPaneCompo_BrowserPane(self))) {
#ifdef SLIM_CONFIG_USE_UIEVENTHANDLER
			if (handler) {
				TUIEventHandler_EmitMouseUpEvent(handler, &listener, x, y, button, modifiers, 1);
			} else {
				TPWSEventListener_OnMouseUp(&listener, x, y, button, modifiers, 1);
			}
#else
			TPWSEventListener_OnMouseUp(&listener, x, y, button, modifiers, 1);
#endif
			TPWSEventListener_Finalize(&listener);
		}
		if (TWave_CaptureWnd(wave) == self) {
			TPaneCompo_SetDragging(self, slim_false);
		}
	}
	return WAVE_BASE_WBP(self, &TPaneCompo_ClassContext(self)->fPaneClass, in_event);
}

SLIM_PRIVATE slim_bool
TPaneCompo_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_INITIALIZE, in_event, TPaneCompo_HandleInitialize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FINALIZE, in_event, TPaneCompo_HandleFinalize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_CALCCONTENTRECT, in_event, TPaneCompo_HandleCalcContentRect);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TPaneCompo_HandlePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEPAINT, in_event, TPaneCompo_HandleFramePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SCROLLLINEUP, in_event, TPaneCompo_HandleScrollLineUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SCROLLLINEDOWN, in_event, TPaneCompo_HandleScrollLineDown);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SCROLLPAGEUP, in_event, TPaneCompo_HandleScrollPageUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SCROLLPAGEDOWN, in_event, TPaneCompo_HandleScrollPageDown);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SCROLLABSOLUTE, in_event, TPaneCompo_HandleScrollAbsolute);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEDOWN, in_event, TPaneCompo_HandleMouseDown);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEUP, in_event, TPaneCompo_HandleMouseUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEMOVE, in_event, TPaneCompo_HandleMouseMove);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEMOUSEDOWN, in_event, TPaneCompo_HandleFrameMouseDown);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEMOUSEUP, in_event, TPaneCompo_HandleFrameMouseUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEMOUSEMOVE, in_event, TPaneCompo_HandleFrameMouseMove);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEENTER, in_event, TPaneCompo_HandleMouseMove);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEEXIT, in_event, TPaneCompo_HandleMouseMove);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEWHEEL, in_event, TPaneCompo_HandleMouseWheel);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYPRESS, in_event, TPaneCompo_HandleKeyPress);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYRELEASE, in_event, TPaneCompo_HandleKeyRelease);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_ACTION, in_event, TPaneCompo_HandleAction);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_GOTFOCUS, in_event, TPaneCompo_HandleGotFocus);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_LOSTFOCUS, in_event, TPaneCompo_HandleLostFocus);
#ifdef SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_UPDATEGUIDANCE, in_event, TPaneCompo_HandleUpdateGuidance);
#endif
	default:
		return WAVE_BASE_WBP(self, &TPaneCompo_ClassContext(self)->fPaneClass, in_event);
	}
}

TWndClass *
TWave_PaneCompo_RegisterClass(TWave *in_wave)
{
	TPaneCompoStyle *style;
	TPaneCompoMode *mode;
	TPaneCompoContext *ctx;
	SLIM_ENTER(TWave_PaneCompo_RegisterClass);

	ctx = slim_memory_zeroalloc(sizeof(TPaneCompoContext));
	if (ctx){
		ctx->fNotifyGotFocusProc = slim_nil;
		ctx->fNotifyGotFocusArg = slim_nil;
		style = &ctx->fPaneStyle;
		style->fBorder = WAVE_PANECOMPO_BORDER_WIDTH;
		style->fBorderColor = WAVE_PANECOMPO_BORDER_COLOR;
		style->fFocusBorderColor = WAVE_PANECOMPO_BORDER_FOCUSCOLOR;
		style->fXMinFrameSize = WAVE_PANECOMPO_X_MIN_FRAME_SIZE;
		style->fYMinFrameSize = WAVE_PANECOMPO_Y_MIN_FRAME_SIZE;
		mode = &ctx->fPaneMode;
		mode->fDisableScrollBar = slim_false;
		mode->fNoHideHScrollBar = slim_false;
		mode->fNoHideVScrollBar = slim_false;
		ctx->fPaneClassHandle = TWave_WndClass_Register(in_wave, &ctx->fPaneClass, -1,
											sizeof(TPaneCompoAuxData), TPaneCompo_WndBehaviorProc);
		if (ctx->fPaneClassHandle != -1){
			ctx->fPaneClass.fClassStyle = (slim_opaque)style;
			ctx->fPaneClass.fClassMode = (slim_opaque)mode;
			TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_ROOTPANE, (slim_opaque)ctx);
			TWave_WndClass_SetClassName(in_wave, ctx->fPaneClassHandle, SLIM_T("RootPane"));
			return &ctx->fPaneClass;
		}
		slim_memory_free(ctx);
	}
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_ROOTPANE, (slim_opaque)slim_nil);
	return slim_nil;
}

void
TWave_PaneCompo_UnregisterClass(TWave *in_wave)
{
	TPaneCompoContext *ctx = (TPaneCompoContext*)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_ROOTPANE);
	if (ctx){
		slim_memory_free(ctx);
		TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_ROOTPANE, (slim_opaque)slim_nil);
	}
}

TWndClassHandle
TWave_PaneCompo_ClassHandle(TWave *in_wave)
{
	TPaneCompoContext *ctx = (TPaneCompoContext*)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_ROOTPANE);

	SLIM_ASSERT(ctx);

	return ctx->fPaneClassHandle;
}

TPaneCompoStyle *
TWave_PaneCompo_ClassStyle(TWave *in_wave)
{
	TPaneCompoContext *ctx;

	ctx = (TPaneCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_ROOTPANE);

	return (TPaneCompoStyle *)TWave_WndClass_ClassStyle(in_wave, ctx->fPaneClassHandle);
}

TPaneCompoStyle *
TWave_PaneCompo_ClassDefaultStyle(TWave *in_wave)
{
	TPaneCompoContext *ctx = (TPaneCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_ROOTPANE);
	SLIM_ENTER(TWave_PaneCompo_ClassDefaultStyle);

	return (TPaneCompoStyle *)&ctx->fPaneStyle;
}
void
TWave_PaneCompo_SetClassStyle(TWave *in_wave, TPaneCompoStyle *in_style)
{
	TPaneCompoContext *ctx;

	ctx = (TPaneCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_ROOTPANE);

	ctx->fPaneClass.fClassStyle = (slim_opaque)in_style;
}

TPaneCompoMode *
TWave_PaneCompo_ClassMode(TWave *in_wave)
{
	TPaneCompoContext *ctx = (TPaneCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_ROOTPANE);
	SLIM_ENTER(TWave_PaneCompo_ClassMode);

	return (TPaneCompoMode *)TWave_WndClass_ClassMode(in_wave, ctx->fPaneClassHandle);
}

TWnd
TWave_PaneCompo_New(TWave *in_wave, TWnd in_parent, TRect *in_bounds)
{
	TWnd wnd,tooltip;
	TPaneCompoAuxData *auxdata;
	TPaneCompoContext *ctx = (TPaneCompoContext*)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_ROOTPANE);

	wnd = TWave_Wnd_New(in_wave, in_parent, &ctx->fPaneClass, slim_nil, 0, WAVE_WNDFLAG_CHILD |
		WAVE_WNDFLAG_CLIPSIBLINGS | WAVE_WNDFLAG_CLIPCHILDREN | WAVE_WNDFLAG_VISIBLE, in_bounds, slim_nil);

	if (!wnd){
		goto error_exit_new;
	}

	tooltip = TWave_ToolTipCompo_New(in_wave, in_parent, in_bounds);
	if (!tooltip){
		goto error_exit_tooltip;
	}

	auxdata = TPaneCompo_LockAuxData(wnd, ctx);
	auxdata->fToolTip = tooltip;
	auxdata->fVirtualWidth = in_bounds->fWidth;
	auxdata->fVirtualHeight = in_bounds->fHeight;
	TPaneCompo_UnlockAuxData(wnd, ctx);
	return wnd;

error_exit_tooltip:
	TWnd_Delete(wnd);
error_exit_new:
	return slim_nil;
}

TBrowserPane *
TPaneCompo_BrowserPane(TWnd self)
{
	TPaneCompoContext	*ctx;
	TBrowserPane		*ret;
	TWave				*wave;

	wave = TWnd_Wave(self);
	ctx = (TPaneCompoContext*)TWave_ClassContext(wave, WAVE_CLASSCONTEXT_ROOTPANE);

	/*ctx = TPaneCompo_ClassContext(self);*/

	ret = TPaneCompo_LocateAuxData(self, ctx)->fPane;
	TPaneCompo_UnlocateAuxData(self, ctx);

	SLIM_ASSERT(ret); /* not ready browser pane! */

	return ret;
}

void
TPaneCompo_SetBrowserPane(TWnd self, TBrowserPane *in_bp)
{
	TPaneCompoContext *ctx = TPaneCompo_ClassContext(self);
	TPaneCompoAuxData *auxdata;

	auxdata = TPaneCompo_LocateAuxData(self, ctx);
	auxdata->fPane = in_bp;
	TPaneCompo_UnlocateAuxData(self, ctx);
}

TWnd
TPaneCompo_WindowCompo(TWnd self)
{
	TPaneCompoContext *ctx = TPaneCompo_ClassContext(self);
	TWnd wnd;

	wnd = TPaneCompo_LocateAuxData(self, ctx)->fWindowCompo;
	TPaneCompo_UnlocateAuxData(self, ctx);

	SLIM_ASSERT(wnd); /* not ready browser window! */

	return wnd;
}

void
TPaneCompo_SetWindowCompo(TWnd self, TWnd in_windowcompo)
{
	TPaneCompoContext *ctx = TPaneCompo_ClassContext(self);
	TPaneCompo_LocateAuxData(self, ctx)->fWindowCompo = in_windowcompo;
	TPaneCompo_UnlocateAuxData(self, ctx);
}

TBrowser *
TPaneCompo_Browser(TWnd self)
{
	TPaneCompoContext *ctx = TPaneCompo_ClassContext(self);
	TPaneCompoAuxData *auxdata;
	TBrowser *ret;
	TWnd wnd;

	auxdata = TPaneCompo_LocateAuxData(self, ctx);
	wnd = auxdata->fWindowCompo;
	SLIM_ASSERT(wnd);  /* not ready browser window! */
	ret = TWindowCompo_Browser(wnd);
	TPaneCompo_UnlocateAuxData(self, ctx);

	SLIM_ASSERT(ret);  /* not ready browser! */

	return ret;
}

TString
TPaneCompo_Title(TWnd self, slim_int *out_charset)
{
	TString ret;
	TPaneCompoContext *ctx = TPaneCompo_ClassContext(self);
	TPaneCompoAuxData *auxdata;

	auxdata = TPaneCompo_LocateAuxData(self, ctx);
	ret = auxdata->fTitle;
	if (out_charset)
		*out_charset = auxdata->fTitleCharset;
	TPaneCompo_UnlocateAuxData(self, ctx);

	return ret;
}

void
TPaneCompo_SetTitle(TWnd self, TString in_title, slim_int in_charset)
{
	TPaneCompoContext *ctx = TPaneCompo_ClassContext(self);
	TPaneCompoAuxData *auxdata = TPaneCompo_LockAuxData(self, ctx);
	TString newString;
	newString = String_NewTS(in_title);
	if(newString)
	{
	if (auxdata->fTitle!=slim_nil)
		TString_Delete(auxdata->fTitle);
		auxdata->fTitle =newString;
	auxdata->fTitleCharset = in_charset;
	TWnd_ReplaceTitle(TWnd_Parent(self), TString_Lock(auxdata->fTitle), TString_Length(auxdata->fTitle));
	TWnd_SetCharset(TWnd_Parent(self), in_charset);
	TWnd_SetCharset(self, in_charset);
	TWnd_SetCharset(auxdata->fToolTip, in_charset);
	if (TWnd_IsInstanceOf(TWnd_Parent(TWnd_Parent(self)), TWave_TabCompo_ClassHandle(TWnd_Wave(self)))) {
		TWnd tab = TWnd_Parent(TWnd_Parent(self));
		TRect frame[4], parent, child;
		slim_int n, i;

		TWnd_ContentRectX(TWnd_Parent(self), &child, tab);
		TWnd_ContentRect(tab, &parent);
		n = TRect_SubRect(&parent, &child, frame);
		for (i = 0; i < n; i++) {
			TWnd_InvalRect(tab, &frame[i]);
			}
		}
	}
	TString_Unlock(auxdata->fTitle);
	TPaneCompo_UnlockAuxData(self, ctx);
}

void
PaneCompo_SetEmergencyPaintHandler(TWave *in_wave, void(*in_proc)(TWnd self, TGraphics *in_g, slim_bool in_nocontent))
{
	TPaneCompoContext *ctx = (TPaneCompoContext*)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_ROOTPANE);
	/* SLIM_DP(("Set Emergency Paint Proc %x", in_proc)); */
	ctx->fEmergencyPaint = in_proc;
}

void
PaneCompo_SetKeyHandler(TWave *in_wave, slim_bool(*in_keypress)(TBrowser *self, TBrowserPane *in_pane, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers),
							 slim_bool(*in_keyrelease)(TBrowser *self, TBrowserPane *in_pane, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers))
{
	TPaneCompoContext *ctx = (TPaneCompoContext*)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_ROOTPANE);
	ctx->fKeyPress = in_keypress;
	ctx->fKeyRelease = in_keyrelease;
}

#ifdef SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE
void
PaneCompo_SetUpdateGuidanceProc(TWave *in_wave, slim_bool(*in_updateguidance)(TBrowser *self, TBrowserPane *in_pane, slim_int *inout_mask, slim_int *inout_flag))
{
	((TPaneCompoContext*)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_ROOTPANE))->fUpdateGuidance = in_updateguidance;
}
#endif

void 
TWave_PaneCompo_SetNotifyGotFocusProc(TWave *in_wave, void (*in_proc)(TWnd self, slim_opaque in_arg), slim_opaque in_arg)
{
	TPaneCompoContext *ctx = (TPaneCompoContext*)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_ROOTPANE);

	ctx->fNotifyGotFocusProc = in_proc;
	ctx->fNotifyGotFocusArg = in_arg;
}

slim_bool
TPaneCompo_ImageSelectMode(TWnd self)
{
	TPaneCompoContext *ctx = TPaneCompo_ClassContext(self);
	slim_bool ret;

	ret = TPaneCompo_LocateAuxData(self, ctx)->fImageSelectMode;
	TPaneCompo_UnlocateAuxData(self, ctx);

	return ret;
}

slim_bool
TPaneCompo_SetImageSelectMode(TWnd self, slim_bool in_image_select)
{
	TBrowser *browser;
	TBrowserPane *pane;
	slim_bool ret = slim_true;

	pane = TPaneCompo_BrowserPane(self);
	browser = TPaneCompo_Browser(self);
	if (in_image_select && TBrowser_PaneImages(browser, pane) == 0) {
		ret = slim_false;
	}
	if (ret) {
		TPaneCompoContext *ctx;

		ctx = TPaneCompo_ClassContext(self);
		TPaneCompo_LocateAuxData(self, ctx)->fImageSelectMode = in_image_select;
		TPaneCompo_UnlocateAuxData(self, ctx);
		TBrowser_PaneSetImageSelectMode(browser, pane, in_image_select);
	}

	return ret;
}

TPaneCompoStyle *
TPaneCompo_Style(TWnd self)
{
	TPaneCompoContext *ctx = TPaneCompo_ClassContext(self);
	TPaneCompoStyle *style;
	TPaneCompoAuxData *auxdata;

	auxdata = TPaneCompo_LocateAuxData(self, ctx);
	style = auxdata->fStyle;
	TPaneCompo_UnlocateAuxData(self, ctx);
	return style;
}

TPaneCompoStyle *
TPaneCompo_SetStyle(TWnd self, TPaneCompoStyle *in_style)
{
	TPaneCompoContext *ctx = TPaneCompo_ClassContext(self);
	TPaneCompoStyle *style;
	TPaneCompoAuxData *auxdata;

	auxdata = TPaneCompo_LocateAuxData(self, ctx);
	style = auxdata->fStyle;
	auxdata->fStyle = in_style;
	TPaneCompo_UnlocateAuxData(self, ctx);
	return style;
}

TPaneCompoMode *
TPaneCompo_Mode(TWnd self)
{
	TPaneCompoMode *mode;
	TPaneCompoContext *ctx = TPaneCompo_ClassContext(self);
	
	SLIM_ENTER(TPaneCompo_Mode);
	mode = TPaneCompo_LocateAuxData(self, ctx)->fMode;
	TPaneCompo_UnlocateAuxData(self, ctx);
	return mode;
}

TPaneCompoMode *
TPaneCompo_SetMode(TWnd self, TPaneCompoMode *in_mode)
{
	TPaneCompoMode *mode;
	TPaneCompoAuxData *auxdata;
	TPaneCompoContext *ctx = TPaneCompo_ClassContext(self);

	SLIM_ENTER(TPaneCompo_SetMode);

	auxdata = TPaneCompo_LocateAuxData(self, ctx);
	mode = auxdata->fMode;
	auxdata->fMode = in_mode;
	TPaneCompo_UnlocateAuxData(self, ctx);
	/* update scrollbar mode */
	if (in_mode->fDisableScrollBar) {
		TWnd_OrFlag(self, WAVE_WNDFLAG_NOHSCROLL | WAVE_WNDFLAG_NOVSCROLL);
	} else {
		TWnd_AndFlag(self, ~(WAVE_WNDFLAG_NOHSCROLL | WAVE_WNDFLAG_NOVSCROLL));
	}
	return mode;
}

#ifdef SLIM_CONFIG_USE_WML
void
TPaneCompo_SetWMLSupport(TWnd self, TWMLSupport in_support)
{
	TPaneCompoContext *ctx;

	ctx = TPaneCompo_ClassContext(self);
	TPaneCompo_LocateAuxData(self, ctx)->fWMLSupport= in_support;
	TPaneCompo_UnlocateAuxData(self, ctx);
}

TWMLSupport 
TPaneCompo_WMLSupport(TWnd self)
{
	TWMLSupport support;
	TPaneCompoContext *ctx;

	ctx = TPaneCompo_ClassContext(self);
	support = TPaneCompo_LocateAuxData(self, ctx)->fWMLSupport;
	TPaneCompo_UnlocateAuxData(self, ctx);
	return support;
}
#endif /* SLIM_CONFIG_USE_WML */

void
TPaneCompo_PWSInvalRect(TWnd self, TRect *in_r)
{
	TPaneCompoContext *ctx;
	TPaneCompoAuxData *auxdata;
	slim_bool stop_inval;

	ctx = TPaneCompo_ClassContext(self);
	auxdata = TPaneCompo_LocateAuxData(self, ctx);
	stop_inval = auxdata->fFlag & WAVE_PANECOMPO_FLAG_SCROLLED;
	auxdata->fFlag &= ~WAVE_PANECOMPO_FLAG_SCROLLED;
	TPaneCompo_UnlocateAuxData(self, ctx);

	if (!stop_inval){
		TWnd_InvalRect(self, in_r);
	}
}

slim_bool
TPaneCompo_PWSScroll(TWnd self, slim_int in_dx, slim_int in_dy, TGraphics *in_g)
{
	TPaneCompoContext *ctx;

	ctx = TPaneCompo_ClassContext(self);
	TPaneCompo_LocateAuxData(self, ctx)->fFlag |= WAVE_PANECOMPO_FLAG_SCROLLED;
	TPaneCompo_UnlocateAuxData(self, ctx);

	if(!TWnd_IsShowing(self))
		return slim_true;

	return TWnd_Scroll(self, in_dx, in_dy, in_g);
}

/* ToolTip Method */

TWnd
TPaneCompo_ToolTip(TWnd self)
{
	TPaneCompoContext *ctx = TPaneCompo_ClassContext(self);
	TWnd wnd;

	wnd = TPaneCompo_LocateAuxData(self, ctx)->fToolTip;
	TPaneCompo_UnlocateAuxData(self, ctx);

	return wnd;
}

static slim_pix
TPaneCompo_GetFocusedPix(TWnd self,TWnd in_target)
{
	TBrowserWindow *bw;
	TBrowser *browser;
	TWnd window;

	window = TPaneCompo_WindowCompo(self);
	browser = TPaneCompo_Browser(self);
	bw = TWindowCompo_BrowserWindow(window);

	/* for tool tip */
	if (TWnd_IsInstanceOf(in_target, TWave_PaneCompo_ClassHandle(TWnd_Wave(self)))) {
			TFocusMoveInfo info;
			slim_pix focused;
			TBrowser_FocusMoveInfo(browser, bw, &info, 0, 0);
			if (TFocusMoveInfo_FocusedPane(&info) == TPaneCompo_BrowserPane(self)){
				focused = TFocusMoveInfo_FocusedTarget(&info);
				return focused;
			}
	}
	return slim_nil;
}

static slim_bool
TPaneCompo_GetFocusedRect(TWnd self, slim_pix in_target_pix, TRect *out_rect)
{
	TPageDepot *depot;

	TPageFocusTarget *target;
	TBrowserPane *pane;
	slim_pix image_box_pix;
	TPageEditor *editor;
	TEditorItem_Image *image;
	TRect r;
	slim_bool ret;

	pane = TPaneCompo_BrowserPane(self);
	depot = TBrowserPane_PageDepot(pane);
	target = TPageDepot_LockItem(depot, in_target_pix);
	if (target->uCommon.fType == SLIM_PAGEFOCUSTARGET_TYPE_IMAGEENTRY){
		image_box_pix = TPageDepot_PageImageBoxPix(depot, target->uImageEntry.fPageImage);
		editor = TPageDepot_PageEditor(depot);
		image = TPageEditor_LocateItem(editor, image_box_pix);
		r = image->fRect;
		TPageEditor_UnlocateItem(editor, image_box_pix);
		TPageEditor_TransCoordToDoc(editor, TPageEditor_ParentItem(editor, image_box_pix), &r.fX, &r.fY);
		TRect_SetRect(out_rect, &r);
		TPaneCompo_TransViewport(pane, out_rect);
		ret = slim_true;
	} else if (target->uCommon.fType == SLIM_PAGEFOCUSTARGET_TYPE_EVENTTARGET) {
		TRect_SetRect(out_rect, &target->uEventTarget.fBoundRect);
		TPaneCompo_TransViewport(pane, out_rect);
		ret = slim_true;
	} else {
		/* Ugh!: support other type... */
		ret = slim_false;
	}
	TPageDepot_UnlockItem(depot, in_target_pix);

	return ret;
}

slim_bool
TPaneCompo_CancelToolTip(TWnd self)
{
	TPaneCompoAuxData *auxdata;
	TPaneCompoContext *ctx;
	TWnd tooltip;

	ctx = TPaneCompo_ClassContext(self);
	auxdata = TPaneCompo_LocateAuxData(self, ctx);
	tooltip = auxdata->fToolTip;
	TPaneCompo_UnlocateAuxData(self, ctx);
	if(tooltip){
		TToolTipCompo_Cancel(tooltip);
	}
	return slim_true;
}

void
TPaneCompo_SetVirtualGeometry(TWnd self, slim_int in_width, slim_int in_height)
{
	TPaneCompoAuxData *auxdata;
	TPaneCompoContext *ctx;

	ctx = TPaneCompo_ClassContext(self);
	auxdata = TPaneCompo_LocateAuxData(self, ctx);
	auxdata->fVirtualWidth = in_width;
	auxdata->fVirtualHeight = in_height;
	TPaneCompo_UnlocateAuxData(self, ctx);
}

void
TPaneCompo_VirtualGeometry(TWnd self, slim_int *out_width, slim_int *out_height)
{
	TPaneCompoAuxData *auxdata;
	TPaneCompoContext *ctx;
	TBrowserPane *browser_pane;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	TBrowserWindow *bw;
#endif
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	/*TWnd window;*/
#else
	TWnd window;
#endif

	browser_pane = TPaneCompo_BrowserPane(self);
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	bw = TBrowserPane_BrowserWindow(browser_pane);
#else
	TBrowserPane_BrowserWindow(browser_pane);
#endif
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNUSED_VALUE
	TPaneCompo_WindowCompo(self);
#else
	window = TPaneCompo_WindowCompo(self);
#endif

	ctx = TPaneCompo_ClassContext(self);
	ctx = TPaneCompo_ClassContext(self);
	auxdata = TPaneCompo_LocateAuxData(self, ctx);
	*out_width = auxdata->fVirtualWidth;
	*out_height = auxdata->fVirtualHeight;
	TPaneCompo_UnlocateAuxData(self, ctx);
}

void
TPaneCompo_SetCustomBorderWithColor(TWnd self, slim_int in_width, TColor in_color)
{
	TPaneCompoAuxData *auxdata;
	TPaneCompoContext *ctx;

	SLIM_ASSERT(in_width >= 0);
	ctx = TPaneCompo_ClassContext(self);
	auxdata = TPaneCompo_LocateAuxData(self, ctx);
	auxdata->fCustomBorderWidth = in_width;
	auxdata->fCustomBorderColor = in_color;
	TPaneCompo_UnlocateAuxData(self, ctx);
}

void
TPaneCompo_SetCustomBorderWithPenProc(TWnd self, slim_int in_width, TColor (*in_pen_proc)(slim_opaque, slim_int, slim_int, slim_int), slim_opaque in_ctx)
{
	TPaneCompoAuxData *auxdata;
	TPaneCompoContext *ctx;

	SLIM_ASSERT(in_width >= 0);
	ctx = TPaneCompo_ClassContext(self);
	auxdata = TPaneCompo_LocateAuxData(self, ctx);
	auxdata->fCustomBorderWidth = in_width;
	auxdata->fCustomBorderPenProc = in_pen_proc;
	auxdata->fCustomBorderPenContext = in_ctx;
	TPaneCompo_UnlocateAuxData(self, ctx);
}
