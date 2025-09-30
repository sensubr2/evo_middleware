/*
	wave_compo_pane.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/package/wave/waveaws.h>
#include <slim/private/package/wave/focuspol.h>

#ifdef SLIM_CONFIG_USE_PLATE
#error If you use PLATE, you mustn't compile this file.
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
typedef slim_handle	TFrameSetSchemaHandle;
typedef struct TPaneCompoContext_ TPaneCompoContext;

typedef struct TPaneCompoAuxData_ {
	TWnd fWindowCompo;
	TBrowserPane *fPane;
	slim_int fTitleCharset;
	slim_bool fDragging;
	TString fTitle;
	TWnd fFocusedControl;
	slim_bool fIsFocused;
	slim_bool fImageSelectMode;
	TFrameSetSchemaHandle fFrameSetSchema;
	TWnd	fVBorder;
	TWnd	fHBorder;
	TPaneCompoStyle *fStyle;
	TPaneCompoMode *fMode;
	slim_bool fIsFrameSet;
	slim_bool fInDeleting;
#ifdef SLIM_CONFIG_USE_WML
	TWMLSupport fWMLSupport;
#endif
	slim_int fFlag;
	TWnd fToolTip;
	TWnd fSelectPaneParent;
	TRect fSelectPaneRect;
	slim_int fMouseDownX;
	slim_int fMouseDownY;

	TWnd fParent;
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
#define	TPaneCompo_ClassContext(self)	((TPaneCompoContext*)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_PANE))


static slim_bool TPaneCompo_GetFocusedRect(TWnd self, slim_pix in_target_pix, TRect *out_rect);
static slim_pix TPaneCompo_GetFocusedPix(TWnd self,TWnd in_target);
/* FrameSetSchemaHandle API  */


#define	TFrameSetSchemaHandle_Locate(self)	((TFrameSetSchema*)slim_handle_locate(self))
#define	TFrameSetSchemaHandle_Unlocate(self)	slim_handle_unlocate(self)
#define	TFrameSetSchemaHandle_Lock(self)	((TFrameSetSchema*)slim_handle_lock(self))
#define	TFrameSetSchemaHandle_Unlock(self)	slim_handle_unlock(self)
#define	TFrameSetSchemaHandle_Delete(self)	slim_handle_free(self)

SLIM_PRIVATE TFrameSetSchemaHandle
TFrameSetSchemaHandle_New(TFrameSetSchema *in_src, TWnd *in_panes)
{
	TFrameSetSchemaHandle handle;
	TFrameSetSchema *schema;
	slim_int size, len, index;
	TWnd *p;

	size = TFrameSetSchema_StructSize(in_src);
	len =  in_src->fCols * in_src->fRows;
	handle = slim_handle_alloc(size + sizeof(TWnd) * len);
	if (handle){
		schema = TFrameSetSchemaHandle_Locate(handle);
		slim_memcpy(schema, in_src, size);

		p = (TWnd*)(((slim_byte*)schema) + size);
		for (index = 0; index < len; index++){
			p[index] = in_panes[index];
		}
		TFrameSetSchemaHandle_Unlocate(handle);
	}
	return handle;
}

slim_int
TFrameSetSchemaHandle_PaneListLength(TFrameSetSchemaHandle self)
{
	TFrameSetSchema *schema;
	slim_int len;

	schema = TFrameSetSchemaHandle_Locate(self);
	len = schema->fCols * schema->fRows;
	TFrameSetSchemaHandle_Unlocate(self);
	return len;
}

TWnd *
TFrameSetSchemaHandle_LockPaneList(TFrameSetSchemaHandle self)
{
	TFrameSetSchema *schema;

	schema = TFrameSetSchemaHandle_Lock(self);

	return (TWnd*)(((slim_byte*)schema) + TFrameSetSchema_StructSize(schema));
}

void
TFrameSetSchemaHandle_UnlockPaneList(TFrameSetSchemaHandle self)
{
	TFrameSetSchemaHandle_Unlock(self);
}


/* end FrameSetSchemaHandle */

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
		if (auxdata->fFrameSetSchema)
			TFrameSetSchemaHandle_Delete(auxdata->fFrameSetSchema);
		if(auxdata->fToolTip){
			TWnd_Delete(auxdata->fToolTip);
		}
	}
	auxdata->fWindowCompo = slim_nil;
	auxdata->fPane = slim_nil;
	auxdata->fTitle = slim_nil;
	auxdata->fTitleCharset = SLIM_CHARSET_UNCERTAIN;
	auxdata->fDragging = slim_false;
	auxdata->fFocusedControl = slim_nil;
	auxdata->fIsFocused = slim_false;
	auxdata->fImageSelectMode = slim_false;
	auxdata->fFrameSetSchema = slim_nil;
	auxdata->fVBorder = slim_nil;
	auxdata->fHBorder = slim_nil;
	auxdata->fIsFrameSet = slim_false;
	auxdata->fInDeleting = slim_false;
	auxdata->fFlag = WAVE_PANECOMPO_FLAG_NONE;
	auxdata->fToolTip = slim_nil;
	auxdata->fMouseDownX = 0;
	auxdata->fMouseDownY = 0;
	auxdata->fParent = slim_nil;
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
	TPaneCompoContext *ctx = TPaneCompo_ClassContext(self);
	TRect r;
	slim_bool is_focused;
	TWave *wave;
	TPaneCompoStyle *style;

	wave = TWnd_Wave(self);
	style = TPaneCompo_Style(self);
	is_focused = TPaneCompo_LocateAuxData(self, ctx)->fIsFocused;
	TPaneCompo_UnlocateAuxData(self, ctx);

	if (style->fBorder){
		if (is_focused) {
			TGraphics_SetColor(in_g, style->fFocusBorderColor);
		} else {
			TGraphics_SetColor(in_g, style->fBorderColor);
		}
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
	TPaneCompoContext *ctx = TPaneCompo_ClassContext(self);
	TPaneCompoAuxData *auxdata;
	TFrameSetSchemaHandle schema;
	TWnd parent;

	parent = TPaneCompo_Parent(self);
	if (parent){
		TWnd_ShowNoActivate(parent);
	}
	if (parent && TWnd_IsInstanceOf(parent, TWnd_ClassHandle(self))){
		auxdata = TPaneCompo_LocateAuxData(parent, ctx);
		schema = auxdata->fFrameSetSchema;
		auxdata->fFrameSetSchema = slim_nil;
		TPaneCompo_UnlocateAuxData(parent, ctx);

		if (schema){
			SLIM_ASSERT(slim_false);
			TFrameSetSchemaHandle_Delete(schema);
		}
	}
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
	if (!auxdata->fIsFrameSet) {
		TRect_Inset(out_content, style->fBorder, style->fBorder);
	}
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
	TWave *wave;
	slim_bool normal;

	wave = TWnd_Wave(self);
	browser = TPaneCompo_Browser(self);
	pane = TPaneCompo_BrowserPane(self);
	normal = slim_true;

	if (ctx->fEmergencyPaint){
		TPageLayout *layout;
		TContent content;
		slim_bool abort, err;
		abort = slim_true; err = slim_true;
		layout = slim_nil;
		content = slim_nil;
		if (pane){
			layout = TBrowserPane_PageEditor(pane)->fPageLayout;
			content = pane->fContent;
			if (content){
				abort = TContent_IsAbort(content);
				err = TContent_IsError(content);
			}
		}
		if (layout && layout->fDocumentHeight == 0 && (abort || err)){
			(*ctx->fEmergencyPaint)(self, in_g, (content == slim_nil));
			normal = slim_false;
		}
	}

	if (normal){
		TRect r, cr;
		TRegion org;
		TGraphics g;
		
		TWnd_ContentRect(self, &cr);
		TRect_SetRect(&r, &cr);
		TRect_SetXYWH(&in_g->fClipRect, 0,0,0,0);
		/* move control only */
		TBrowser_PanePaint(browser, pane, (TAWSDrawContext)in_g, &r);

		TWnd_CreateGraphics(self, &g);
		org = in_g->fVisibleRegion;
		in_g->fVisibleRegion = g.fVisibleRegion;
		/* normal browser paint */
		if (TRegion_BeginVisit(update, &visit)) {
			TRect *rp = TRegion_VisitFirst(update, &visit);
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

		in_g->fVisibleRegion = org;
		TWnd_DisposeGraphics(self, &g);
	}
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
	TBrowser_PaneScrollBy (browser, pane, dx, dy);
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
	TBrowser_PaneScrollTo (browser, browser_pane, x, y);
	TScreen_Unlock(screen, WAVE_LOCK_SCREEN_UPDATE);

	return slim_true;
}

SLIM_PRIVATE slim_bool
TPaneCompo_HandleReshape(TWnd self, TRect *in_oldframe, TRect *in_newframe, TEvent *in_event)
{
	if (self == in_event->fTarget) {
		TBrowser *browser = TPaneCompo_Browser(self);
		TBrowserPane *pane = TPaneCompo_BrowserPane(self);
		if (pane){
			TBrowser_PaneResize(browser, pane);
		}
	}
	return slim_true;
}

SLIM_PRIVATE slim_bool
TPaneCompo_HandleMouseDown(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	TPaneCompoContext *ctx;
	TPaneCompoAuxData *auxdata;

	ctx = TPaneCompo_ClassContext(self);
	auxdata = TPaneCompo_LocateAuxData(self, ctx);
	auxdata->fMouseDownX = in_x;
	auxdata->fMouseDownY = in_y;
	TPaneCompo_UnlocateAuxData(self, ctx);

	TBrowser_PaneNotifyMouseDown(TPaneCompo_Browser(self), TPaneCompo_BrowserPane(self), in_x, in_y, in_event->fKeyCode, in_event->fModifiers, 1);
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

	if (TPaneCompo_IsDragging(self)){
		ctx = TPaneCompo_ClassContext(self);
		auxdata = TPaneCompo_LocateAuxData(self, ctx);
		down_x = auxdata->fMouseDownX;
		down_y = auxdata->fMouseDownY;
		auxdata->fMouseDownX = 0;
		auxdata->fMouseDownY = 0;
		TPaneCompo_UnlocateAuxData(self, ctx);

		TBrowser_PaneNotifyMouseUp(TPaneCompo_Browser(self), TPaneCompo_BrowserPane(self), in_x, in_y, in_event->fKeyCode, in_event->fModifiers, 1);
		dist = (in_x - down_x) * (in_x - down_x) + (in_y - down_y) * (in_y - down_y);
		if (dist < WAVE_PANECOMPO_CLICK_THRESHOLD * WAVE_PANECOMPO_CLICK_THRESHOLD) {
			TBrowser_PaneNotifyClick(TPaneCompo_Browser(self), TPaneCompo_BrowserPane(self), in_x, in_y, in_event->fKeyCode, in_event->fModifiers, 1);
		}
		TPaneCompo_SetDragging(self, slim_false);
	}
	return slim_true;
}

SLIM_PRIVATE slim_bool
TPaneCompo_HandleMouseMove(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	TWave *wave;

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
		TBrowser_PaneNotifyMouseMove(TPaneCompo_Browser(self), TPaneCompo_BrowserPane(self), in_x, in_y, in_event->fModifiers);
		return slim_true;
	case SLIM_EVENT_MOUSEMOVE:
		if (TPaneCompo_IsDragging(self)) {
			TBrowser_PaneNotifyMouseDrag(TPaneCompo_Browser(self), TPaneCompo_BrowserPane(self), in_x, in_y, in_event->fModifiers);
		} else {
			TBrowser_PaneNotifyMouseMove(TPaneCompo_Browser(self), TPaneCompo_BrowserPane(self), in_x, in_y, in_event->fModifiers);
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

	if (TPaneCompo_IsDragging(self)){
		ctx = TPaneCompo_ClassContext(self);
		auxdata = TPaneCompo_LocateAuxData(self, ctx);
		down_x = auxdata->fMouseDownX;
		down_y = auxdata->fMouseDownY;
		auxdata->fMouseDownX = 0;
		auxdata->fMouseDownY = 0;
		TPaneCompo_UnlocateAuxData(self, ctx);

		TBrowser_PaneNotifyMouseUp(TPaneCompo_Browser(self), TPaneCompo_BrowserPane(self), in_x, in_y, in_event->fKeyCode, in_event->fModifiers, 1);
		dist = (in_x - down_x) * (in_x - down_x) + (in_y - down_y) * (in_y - down_y);
		if (dist < WAVE_PANECOMPO_CLICK_THRESHOLD * WAVE_PANECOMPO_CLICK_THRESHOLD) {
			TBrowser_PaneNotifyClick(TPaneCompo_Browser(self), TPaneCompo_BrowserPane(self), in_x, in_y, in_event->fKeyCode, in_event->fModifiers, 1);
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
	if (TPaneCompo_IsDragging(self)) {
		TBrowser_PaneNotifyMouseDrag(TPaneCompo_Browser(self), TPaneCompo_BrowserPane(self), in_x, in_y, in_event->fModifiers);
	} else {
		TPaneCompoContext *ctx;
		ctx = TPaneCompo_ClassContext(self);
		WAVE_BASE_WBP(self, &ctx->fPaneClass, in_event);
	}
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

	TToolTipCompoStyle * style;
	TRect r;
	slim_int x, y;

	style = TToolTipCompo_Style(self);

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

slim_bool
TPaneCompo_IsInDeleting(TWnd self)
{
	TPaneCompoContext *ctx;
	slim_bool deleting;

	ctx = TPaneCompo_ClassContext(self);
	deleting = TPaneCompo_LocateAuxData(self, ctx)->fInDeleting;
	TPaneCompo_UnlocateAuxData(self, ctx);
	return deleting;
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
	TPaneCompoAuxData *auxdata;
	TPaneCompoContext *ctx;
	TWnd tooltip = slim_nil;
	TRect target_r,tooltip_r;
	slim_bool deleting, frameset;
	TString target_text = slim_nil;


	ctx = TPaneCompo_ClassContext(self);
	deleting = TPaneCompo_IsInDeleting(self);
	if (deleting) {
		return slim_false;
	}
	auxdata = TPaneCompo_LocateAuxData(self, ctx);
	frameset = auxdata->fIsFrameSet;
	TPaneCompo_UnlocateAuxData(self, ctx);
	if (frameset){
		return slim_false;
	}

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

static void
TBrowser_PageInputSetFocusX(TBrowser *self, TBrowserWindow *in_window, TBrowserPane *in_pane, slim_pix in_pix, slim_bool in_scroll_in)
{
	TPageOutline *outline;
	TPageEditor *editor;
	TPageInput *page_input;
	slim_pix outline_pix, element_pix, event_target_pix;
	TOutlineItem_Element *item;
	TEditorItem_Element *element;
	TPageDepot *depot = TBrowserPane_PageDepot(in_pane);

	if (!TBrowserPane_IsStarted(in_pane))
		return;
	page_input = TPageDepot_LocateItem(depot, in_pix);
	outline_pix = (((page_input->uCommon.fInputFlag & SLIM_PAGEINPUT_FLAG_DISABLED) == SLIM_PAGEINPUT_FLAG_DISABLED) ? slim_pix_nil: page_input->uCommon.fOutlinePix);
	TPageDepot_UnlocateItem(depot, in_pix);

	element_pix = slim_pix_nil;
	if (outline_pix) {
		outline = TBrowserPane_PageOutline(in_pane);
		if (outline) {
			item = TPageOutline_LocateItem(outline, outline_pix);
			element_pix = item->fEditorElement;
			TPageOutline_UnlocateItem(outline, outline_pix);
		}
	}
	if (element_pix != slim_pix_nil){
		editor = TBrowserPane_PageEditor(in_pane);
		element = TPageEditor_LocateItem(editor, element_pix);
		event_target_pix = element->fEventTarget;
		TPageEditor_UnlocateItem(editor, element_pix);
		if (in_scroll_in) {
			TBrowser_SetFocusAndScrollIn(self, in_window, in_pane, event_target_pix);
		} else {
			TBrowser_SetFocus(self, in_window, in_pane, event_target_pix, 0, 0);
		}
	}
}

static void
TBrowser_PageInputSetFocus(TBrowser *self, TBrowserWindow *in_window, TBrowserPane *in_pane, slim_pix in_pix)
{
	TBrowser_PageInputSetFocusX(self, in_window, in_pane, in_pix, slim_false);
}

SLIM_PRIVATE slim_bool
TPaneCompo_HandleGotFocus(TWnd self, TWnd in_lost, TEvent *in_event)
{
	TWnd target;

	SLIM_ENTER(TPaneCompo_HandleGotFocus);

	target = in_event->fTarget;

	if (TWnd_IsInstanceOf(target, TWave_ButtonCompo_ClassHandle(TWnd_Wave(self), WAVE_BUTTONCOMPO_TYPE_PUSH)) ||
		TWnd_IsInstanceOf(target, TWave_ButtonCompo_ClassHandle(TWnd_Wave(self), WAVE_BUTTONCOMPO_TYPE_RADIO)) ||
		TWnd_IsInstanceOf(target, TWave_ButtonCompo_ClassHandle(TWnd_Wave(self), WAVE_BUTTONCOMPO_TYPE_CHECKBOX)) ||
		TWnd_IsInstanceOf(target, TWave_ChoiceCompo_ClassHandle(TWnd_Wave(self))) ||
		TWnd_IsInstanceOf(target, TWave_ListCompo_ClassHandle(TWnd_Wave(self))) ||
		TWnd_IsInstanceOf(target, TWave_TextBoxCompo_ClassHandle(TWnd_Wave(self)))
		){
		/* All EventTargets are AWS control. */
		TBrowserPane *pane;
		slim_pix pix;
		TWnd window;

		window = TPaneCompo_WindowCompo(self);
		pane = TPaneCompo_BrowserPane(self);
		pix = TAWSXXXCompo_PageInputPix(target);

		if (pix == slim_pix_nil) {
			return WAVE_BASE_WBP(self, &TPaneCompo_ClassContext(self)->fPaneClass, in_event);
		}

		if (TPaneCompo_ImageSelectMode(self)){
			TBrowserWindow *bw;
			TBrowser *browser;

			browser = TPaneCompo_Browser(self);
			bw = TWindowCompo_BrowserWindow(window);
			TBrowser_SetFocus(browser, bw, pane, slim_pix_nil, 0, 0);
			TWnd_SetFocus(self);
		} else {
			TBrowser_PageInputSetFocus(TPaneCompo_Browser(self), TWindowCompo_BrowserWindow(window), pane, pix);
		}
	} else {
		TPaneCompoContext *ctx = TPaneCompo_ClassContext(self);
		
		if (ctx->fNotifyGotFocusProc) 				
			(*ctx->fNotifyGotFocusProc)(self, ctx->fNotifyGotFocusArg);
	}
	return slim_true;
}

SLIM_PRIVATE slim_bool
TPaneCompo_HandleLostFocus(TWnd self, TWnd in_gotfocus, TEvent *in_event)
{
	slim_int x, y;
	TWave *wave;
	TWnd tooltip;

	tooltip = TPaneCompo_ToolTip(self);
	if (tooltip)
		TPaneCompo_CancelToolTip(self);

	wave = TWnd_Wave(self);
	if (TPaneCompo_IsDragging(self)){
		TWave_Event_GetMousePos(wave, &x, &y);
		TBrowser_PaneNotifyMouseUp(TPaneCompo_Browser(self), TPaneCompo_BrowserPane(self), x, y, SLIM_MOUSEBUTTON_LEFT/* Ugh!*/, 0/* Ugh!*/, 1);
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
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_RESHAPE, in_event, TPaneCompo_HandleReshape);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEDOWN, in_event, TPaneCompo_HandleMouseDown);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEUP, in_event, TPaneCompo_HandleMouseUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEMOVE, in_event, TPaneCompo_HandleMouseMove);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEMOUSEDOWN, in_event, TPaneCompo_HandleFrameMouseDown);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEMOUSEUP, in_event, TPaneCompo_HandleFrameMouseUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEMOUSEMOVE, in_event, TPaneCompo_HandleFrameMouseMove);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEENTER, in_event, TPaneCompo_HandleMouseMove);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEEXIT, in_event, TPaneCompo_HandleMouseMove);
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
			TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_PANE, (slim_opaque)ctx);
			TWave_WndClass_SetClassName(in_wave, ctx->fPaneClassHandle, SLIM_T("Pane"));
			return &ctx->fPaneClass;
		}
		slim_memory_free(ctx);
	}
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_PANE, (slim_opaque)slim_nil);
	return slim_nil;
}

void
TWave_PaneCompo_UnregisterClass(TWave *in_wave)
{
	TPaneCompoContext *ctx = (TPaneCompoContext*)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_PANE);
	if (ctx){
		slim_memory_free(ctx);
		TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_PANE, (slim_opaque)slim_nil);
	}
}

TWndClassHandle
TWave_PaneCompo_ClassHandle(TWave *in_wave)
{
	TPaneCompoContext *ctx = (TPaneCompoContext*)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_PANE);

	SLIM_ASSERT(ctx);

	return ctx->fPaneClassHandle;
}

TPaneCompoStyle *
TWave_PaneCompo_ClassStyle(TWave *in_wave)
{
	TPaneCompoContext *ctx;

	ctx = (TPaneCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_PANE);

	return (TPaneCompoStyle *)TWave_WndClass_ClassStyle(in_wave, ctx->fPaneClassHandle);
}

TPaneCompoStyle *
TWave_PaneCompo_ClassDefaultStyle(TWave *in_wave)
{
	TPaneCompoContext *ctx = (TPaneCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_PANE);
	SLIM_ENTER(TWave_PaneCompo_ClassDefaultStyle);

	return (TPaneCompoStyle *)&ctx->fPaneStyle;
}
void
TWave_PaneCompo_SetClassStyle(TWave *in_wave, TPaneCompoStyle *in_style)
{
	TPaneCompoContext *ctx;

	ctx = (TPaneCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_PANE);

	ctx->fPaneClass.fClassStyle = (slim_opaque)in_style;
}

TPaneCompoMode *
TWave_PaneCompo_ClassMode(TWave *in_wave)
{
	TPaneCompoContext *ctx = (TPaneCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_PANE);
	SLIM_ENTER(TWave_PaneCompo_ClassMode);

	return (TPaneCompoMode *)TWave_WndClass_ClassMode(in_wave, ctx->fPaneClassHandle);
}

TWnd
TWave_PaneCompo_New(TWave *in_wave, TWnd in_parent, TRect *in_bounds)
{
	TWnd wnd,tooltip;
	TPaneCompoAuxData *auxdata;
	TPaneCompoContext *ctx = (TPaneCompoContext*)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_PANE);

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
	auxdata->fParent = in_parent;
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
	TPaneCompoContext *ctx = TPaneCompo_ClassContext(self);
	TBrowserPane *ret;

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

	if (auxdata->fTitle!=slim_nil)
		TString_Delete(auxdata->fTitle);
	auxdata->fTitle = String_NewTS(in_title);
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
	TString_Unlock(auxdata->fTitle);
	TPaneCompo_UnlockAuxData(self, ctx);
}

void
TPaneCompo_SetFocusedControl(TWnd self, TWnd in_control)
{
	TPaneCompoContext *ctx = TPaneCompo_ClassContext(self);

	TPaneCompo_LocateAuxData(self, ctx)->fFocusedControl = in_control;
	TPaneCompo_UnlocateAuxData(self, ctx);
}

TWnd
TPaneCompo_FocusedControl(TWnd self)
{
	TPaneCompoContext *ctx = TPaneCompo_ClassContext(self);
	TWnd ret;

	ret = TPaneCompo_LocateAuxData(self, ctx)->fFocusedControl;
	TPaneCompo_UnlocateAuxData(self, ctx);

	return ret;
}

void
PaneCompo_SetEmergencyPaintHandler(TWave *in_wave, void(*in_proc)(TWnd self, TGraphics *in_g, slim_bool in_nocontent))
{
	TPaneCompoContext *ctx = (TPaneCompoContext*)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_PANE);
	/* SLIM_DP(("Set Emergency Paint Proc %x", in_proc)); */
	ctx->fEmergencyPaint = in_proc;
}

void
PaneCompo_SetKeyHandler(TWave *in_wave, slim_bool(*in_keypress)(TBrowser *self, TBrowserPane *in_pane, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers),
							 slim_bool(*in_keyrelease)(TBrowser *self, TBrowserPane *in_pane, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers))
{
	TPaneCompoContext *ctx = (TPaneCompoContext*)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_PANE);
	ctx->fKeyPress = in_keypress;
	ctx->fKeyRelease = in_keyrelease;
}

#ifdef SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE
void
PaneCompo_SetUpdateGuidanceProc(TWave *in_wave, slim_bool(*in_updateguidance)(TBrowser *self, TBrowserPane *in_pane, slim_int *inout_mask, slim_int *inout_flag))

{
	((TPaneCompoContext*)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_PANE))->fUpdateGuidance = in_updateguidance;
}
#endif

void 
TWave_PaneCompo_SetNotifyGotFocusProc(TWave *in_wave, void (*in_proc)(TWnd self, slim_opaque in_arg), slim_opaque in_arg)
{
	TPaneCompoContext *ctx = (TPaneCompoContext*)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_PANE);

	ctx->fNotifyGotFocusProc = in_proc;
	ctx->fNotifyGotFocusArg = in_arg;
}

slim_bool
TPaneCompo_FrameFocus(TWnd self)
{
	TPaneCompoContext *ctx = TPaneCompo_ClassContext(self);
	slim_bool ret;

	ret = TPaneCompo_LocateAuxData(self, ctx)->fIsFocused;
	TPaneCompo_UnlocateAuxData(self, ctx);

	return ret;
}

void
TPaneCompo_SetFrameFocus(TWnd self, slim_bool in_focus)
{
	TPaneCompoContext *ctx;
	TPaneCompoAuxData *auxdata;
	slim_bool change;
	slim_int border, sub, custom_border;
	TRect r, sr, ir[4];

	ctx = TPaneCompo_ClassContext(self);
	auxdata = TPaneCompo_LocateAuxData(self, ctx);
	border = auxdata->fStyle->fBorder;
	custom_border = auxdata->fCustomBorderWidth;
	change = ((auxdata->fIsFocused && !in_focus) || (!auxdata->fIsFocused && in_focus));
	auxdata->fIsFocused = in_focus;
	TPaneCompo_UnlocateAuxData(self, ctx);

	if (change) {
		if (border){
			TWnd_FrameRectX(self, &r, self);
			TRect_SetRect(&sr, &r);
			TRect_Inset(&sr, border, border);
			sub = TRect_SubRect(&r, &sr, ir);
			while (sub){
				sub--;
				TWnd_InvalRect(self, &ir[sub]);
			}
		}
		if (custom_border > 0) {
			TWnd_InvalContentRect(self);
		}
	}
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

slim_bool
TPaneCompo_SetFrameSetSchema(TWnd self, TFrameSetSchema *in_schema, TWnd *in_pane)
{
	TPaneCompoContext *ctx = TPaneCompo_ClassContext(self);
	TFrameSetSchemaHandle schema;
	TPaneCompoAuxData *auxdata;
	slim_int len, index;

	auxdata = TPaneCompo_LockAuxData(self, ctx);
	if (auxdata->fFrameSetSchema){
		TFrameSetSchemaHandle_Delete(auxdata->fFrameSetSchema);
	}
	schema = TFrameSetSchemaHandle_New(in_schema, in_pane);
	auxdata->fFrameSetSchema = schema;
	TPaneCompo_UnlockAuxData(self, ctx);

	if (!schema){
		return slim_false;
	}

	TPaneCompo_SetIsFrameSet(self, slim_true);

	len = TFrameSetSchemaHandle_PaneListLength(schema);
	for (index = 0; index < len; index++){
		auxdata = TPaneCompo_LocateAuxData(in_pane[index], ctx);
		auxdata->fParent = self;
		TPaneCompo_UnlocateAuxData(in_pane[index], ctx);
		TPaneCompo_SetIsFrameSet(in_pane[index], slim_true);
	}

	return slim_true;
}

slim_bool
TPaneCompo_SetBorder(TWnd self, TWnd in_parent, slim_bool in_vertical, slim_int in_index, TFrameSchema *in_frame, TRect *in_r)
{
	TPaneCompoContext *ctx = TPaneCompo_ClassContext(self);
	TPaneCompoAuxData *auxdata;
	TRect r;
	TWnd border, parent;

	auxdata = TPaneCompo_LocateAuxData(self, ctx);
	if (in_vertical){
		border = auxdata->fVBorder;
	}else{
		border = auxdata->fHBorder;
	}
	TPaneCompo_UnlocateAuxData(self, ctx);

	parent = TPaneCompo_Parent(self);	/* cliped by virtual parent frame pane. */
	TWnd_FrameRectX(parent, &r, in_parent);
	if (!TRect_IntersectRect(&r, in_r, &r)){
		if (border){
			TWnd_Hide(border);
		}
		return slim_true;
	}

	if (border == slim_nil){
		slim_int noresize, frame_border_style;
	
		noresize = in_frame->fNoResize || (in_frame + 1)->fNoResize;
		frame_border_style = in_frame->fFrameBorderStyle || (in_frame + 1)->fFrameBorderStyle;
		
		border = TWave_PaneBorderCompo_New(TWnd_Wave(self),	in_parent, TPaneCompo_Parent(self), &r, in_index, in_vertical,
			in_frame->fBorderColor, frame_border_style, noresize);
		if (border == slim_nil)
			return slim_false;

		auxdata = TPaneCompo_LocateAuxData(self, ctx);
		if (in_vertical){
			auxdata->fVBorder = border;
		}else{
			auxdata->fHBorder = border;
		}
		TPaneCompo_UnlocateAuxData(self, ctx);
	}else{
		TWnd_Reshape(border, &r);
	}
	TWnd_Show(border);
	return slim_true;
}

void
TPaneCompo_Revalidate(TWnd self, slim_int in_w, slim_int in_h)
{
	TPaneCompoContext *ctx = TPaneCompo_ClassContext(self);
	TPaneCompoAuxData *auxdata;
	slim_int ix, iy, x, y, index;
	TFrameSetSchemaHandle handle;
	TFrameSetSchema *schema;
	TFrameSchema *frame_x, *frame_y;
	TWnd child, *pane_list;
	TRect r, cr;
	TPaneCompoStyle *style;
	slim_int out_width, out_height;

	auxdata = TPaneCompo_LocateAuxData(self, ctx);
	handle = auxdata->fFrameSetSchema;
	TPaneCompo_UnlocateAuxData(self, ctx);
	if (handle == slim_nil) {
		/* self is actual child frame. */
		TWnd_Show(self);
		return;
	}

	schema = TFrameSetSchemaHandle_Lock(handle);
	pane_list = TFrameSetSchemaHandle_LockPaneList(handle);
	if (TPaneCompo_BrowserPane(self)->fBrowserWindow->fAWSInterface->fGetPaneVirtualGeometryProc) {
		TBrowserPane_AWSGetPaneVirtualGeometry(TPaneCompo_BrowserPane(self), &out_width, &out_height);
		TFrameSetSchema_ToPixelSizeOnVirtualGeometry(schema, in_w, in_h, out_width, out_height);
		TPaneCompo_SetVirtualGeometry(self, out_width, out_height);
	} else {
		TFrameSetSchema_ToPixelSizeOnVirtualGeometry(schema, in_w, in_h, in_w, in_h);
	}
	style = &ctx->fPaneStyle;
	TPaneCompo_AdjustXYPixelSize(style, schema);

	TWnd_ContentRectX(self, &cr, TWnd_Parent(self));
	y = cr.fY;
	index = 0;
	for (iy = 0; iy < schema->fRows; iy++) {
		frame_y = &schema->fFrameSchema[schema->fCols + iy];
		x = cr.fX;
		for (ix = 0; ix < schema->fCols; ix++) {
			child = pane_list[index];
			SLIM_ASSERT(child != slim_nil);
			SLIM_ASSERT(TWnd_IsInstanceOf(child, TWnd_ClassHandle(self)));

			frame_x = &schema->fFrameSchema[ix];
			TRect_SetXYWH(&r, x, y, frame_x->fPixelSize, frame_y->fPixelSize);
			TPaneCompo_SetVirtualGeometry(child, frame_x->fVirtualPixelSize, frame_y->fVirtualPixelSize);
			TWnd_Reshape(child, &r);
			if (schema->fBorderSize > 0){
				TRect_SetXYWH(&r, x + frame_x->fPixelSize, y, schema->fBorderSize, frame_y->fPixelSize + schema->fBorderSize);
				TPaneCompo_SetBorder(child, TWnd_Parent(child), slim_true, ix, frame_x, &r);
				TRect_SetXYWH(&r, x, y + frame_y->fPixelSize, frame_x->fPixelSize, schema->fBorderSize);
				TPaneCompo_SetBorder(child, TWnd_Parent(child), slim_false, iy, frame_y, &r);
			}

			TPaneCompo_Revalidate(child, frame_x->fPixelSize, frame_y->fPixelSize);
			x += frame_x->fPixelSize + schema->fBorderSize;
			index++;
		}
		y += frame_y->fPixelSize + schema->fBorderSize;
	}
	TFrameSetSchemaHandle_UnlockPaneList(handle);
	TFrameSetSchemaHandle_Unlock(handle);
}

void
TPaneCompo_CancelFrameSetSchema(TWnd self)
{
	TPaneCompoContext *ctx = TPaneCompo_ClassContext(self);
	TPaneCompoAuxData *auxdata;
	TFrameSetSchemaHandle handle;
	slim_int index, len;
	TWnd child, *pane_list;
	TWnd window;
	TBrowserWindow *bw;

	auxdata = TPaneCompo_LocateAuxData(self, ctx);
	handle = auxdata->fFrameSetSchema;
	auxdata->fFrameSetSchema = slim_nil;
	TPaneCompo_UnlocateAuxData(self, ctx);
	if (handle == slim_nil)
		return;

	window = TPaneCompo_WindowCompo(self);
	bw = TWindowCompo_BrowserWindow(window);
	TWindowCompo_SetPaneFocus(window, self);

	len = TFrameSetSchemaHandle_PaneListLength(handle);
	pane_list = TFrameSetSchemaHandle_LockPaneList(handle);
	for (index = 0; index < len; index++){
		child = pane_list[index];
		if (TWnd_IsInstanceOf(child, TWnd_ClassHandle(self))){
			auxdata = TPaneCompo_LockAuxData(child, ctx);
			if (auxdata->fHBorder){
				TWnd_Delete(auxdata->fHBorder);
				auxdata->fHBorder = slim_nil;
			}
			if (auxdata->fVBorder){
				TWnd_Delete(auxdata->fVBorder);
				auxdata->fVBorder = slim_nil;
			}
			TPaneCompo_UnlockAuxData(child, ctx);
		}
		TWnd_Hide(child);
		TPaneCompo_SetIsFrameSet(child, slim_false);
	}
	TFrameSetSchemaHandle_UnlockPaneList(handle);
	TFrameSetSchemaHandle_Delete(handle);

	/* if self is inside of frame(ex. frame in frame), */
	/* pane(of self)'fIsFrameSet is not unset. */
	if(!TBrowser_WindowSearchPrevSplitFrame(TPaneCompo_Browser(self), bw, TPaneCompo_BrowserPane(self))){
		TPaneCompo_SetIsFrameSet(self, slim_false);
	}
}

void
TPaneCompo_SchemaSetUsePixelSize(TWnd self, slim_bool in_use_pixel)
{
	TPaneCompoContext *ctx = TPaneCompo_ClassContext(self);
	TPaneCompoAuxData *auxdata;
	TFrameSetSchemaHandle handle;
	TFrameSetSchema *schema;

	auxdata = TPaneCompo_LocateAuxData(self, ctx);
	handle = auxdata->fFrameSetSchema;
	TPaneCompo_UnlocateAuxData(self, ctx);
	SLIM_ASSERT(handle);

	schema = TFrameSetSchemaHandle_Locate(handle);
	schema->fUsePixelSize = in_use_pixel;
	TFrameSetSchemaHandle_Unlocate(handle);
}

void
TPaneCompo_SchemaToAbstractSize(TWnd self, slim_bool in_vertical)
{
	TPaneCompoContext *ctx = TPaneCompo_ClassContext(self);
	TPaneCompoAuxData *auxdata;
	TFrameSetSchemaHandle handle;
	TFrameSetSchema *schema;
	TRect r;
	slim_int sz;

	auxdata = TPaneCompo_LocateAuxData(self, ctx);
	handle = auxdata->fFrameSetSchema;
	TPaneCompo_UnlocateAuxData(self, ctx);
	
	SLIM_ASSERT(handle);

	TWnd_ContentRect(self, &r);
	if (in_vertical){
		sz = r.fWidth;
	}else{
		sz = r.fHeight;
	}
	schema = TFrameSetSchemaHandle_Lock(handle);
	TFrameSetSchema_ToAbstractSize(schema, sz, in_vertical);
	TFrameSetSchemaHandle_Unlock(handle);
}

void
TPaneCompo_FrameResize(TWnd self, slim_bool in_vertical, slim_int in_idx, slim_int in_dx, slim_int in_dy)
{
	TPaneCompoContext *ctx = TPaneCompo_ClassContext(self);
	TPaneCompoAuxData *auxdata;
	TFrameSetSchemaHandle handle;
	TFrameSetSchema *schema;
	TRect r;
	TFrameSchema *former, *latter;
	TWnd window;
	slim_int d;

	auxdata = TPaneCompo_LocateAuxData(self, ctx);
	handle = auxdata->fFrameSetSchema;
	window = auxdata->fWindowCompo;
	TPaneCompo_UnlocateAuxData(self, ctx);

	schema = TFrameSetSchemaHandle_Lock(handle);
	TWnd_ContentRect(self, &r);
	if (in_vertical){
		former = &schema->fFrameSchema[in_idx];
		latter = &schema->fFrameSchema[in_idx + 1];
		d = in_dx;
	}else{
		former = &schema->fFrameSchema[schema->fCols + in_idx];
		latter = &schema->fFrameSchema[schema->fCols + in_idx + 1];
		d = in_dy;
	}
	if (former->fPixelSize + d > 0 && latter->fPixelSize - d > 0){
		former->fPixelSize += d;
		latter->fPixelSize -= d;
		TPaneCompo_Revalidate(self, r.fWidth, r.fHeight);
	}
	TFrameSetSchemaHandle_Unlock(handle);

	TWindowCompo_SetFocusFrameRect(window);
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

void
TPaneCompo_SetIsFrameSet(TWnd self, slim_bool in_is_frameset)
{
	TPaneCompoContext *ctx;
	TPaneCompoAuxData *auxdata;
	slim_bool is_frameset_old;

	ctx = TPaneCompo_ClassContext(self);
	auxdata = TPaneCompo_LocateAuxData(self, ctx);
	is_frameset_old = auxdata->fIsFrameSet;
	auxdata->fIsFrameSet = in_is_frameset;
	TPaneCompo_UnlocateAuxData(self, ctx);
	if (is_frameset_old != in_is_frameset) {
		TWnd_CalcContentRect(self);
	}
}

slim_bool
TPaneCompo_IsFrameSet(TWnd self)
{
	TPaneCompoContext *ctx;
	TPaneCompoAuxData *auxdata;
	slim_bool frameset;

	ctx = TPaneCompo_ClassContext(self);
	auxdata = TPaneCompo_LocateAuxData(self, ctx);
	frameset = auxdata->fIsFrameSet;
	TPaneCompo_UnlocateAuxData(self, ctx);
	return frameset;
}

void
TPaneCompo_SetInDeleting(TWnd self, slim_bool in_deleting)
{
	TPaneCompoContext *ctx;

	ctx = TPaneCompo_ClassContext(self);
	TPaneCompo_LocateAuxData(self, ctx)->fInDeleting = in_deleting;
	TPaneCompo_UnlocateAuxData(self, ctx);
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
TPaneCompo_AWSInvalRect(TWnd self, TRect *in_r)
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
TPaneCompo_AWSScroll(TWnd self, slim_int in_dx, slim_int in_dy, TGraphics *in_g)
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
	if (TWnd_IsInstanceOf(in_target, TWave_PaneCompo_ClassHandle(TWnd_Wave(self))) &&
			!TPaneCompo_IsInDeleting(in_target)) {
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

static void
TPaneCompo_RecoverFocusAfterSelectPane(TWnd self)
{
	TWnd ctrl;
	TBrowser *browser;
	TBrowserPane *bp;
	TBrowserWindow *bw;
	slim_pix input_pix;

	ctrl = TPaneCompo_FocusedControl(self);
	if (ctrl) {
		input_pix = TAWSXXXCompo_PageInputPix(ctrl);
		if (input_pix) {
			bp = TPaneCompo_BrowserPane(self);
			bw = TBrowserPane_BrowserWindow(bp);
			browser = TBrowserPane_Browser(bp);

			TBrowser_SetFocusAndScrollIn(browser, bw , bp, slim_pix_nil);
			TBrowser_PageInputSetFocusX(browser, bw , bp, input_pix, slim_true);
		}
	}
}

void
TPaneCompo_AWSSelectPane(TWnd self, TWnd in_splitter)
{
	TPaneCompoAuxData *auxdata;
	TPaneCompoContext *ctx;
	TRect r;

	TWnd_FrameRectX(self, &r, TWnd_Parent(self));

	ctx = TPaneCompo_ClassContext(self);
	auxdata = TPaneCompo_LocateAuxData(self, ctx);
	auxdata->fSelectPaneParent = TWnd_Parent(self);
	TRect_SetRect(&auxdata->fSelectPaneRect, &r);
	TPaneCompo_UnlocateAuxData(self, ctx);

	TWnd_AddChild(in_splitter, self, -1);
	if(TWnd_IsShowing(in_splitter) != TWnd_IsShowing(self)){
		TWnd_Show(self);
	}
	TWnd_ContentRect(in_splitter, &r);
	TRect_Offset0(&r);
	TWnd_Reshape(self, &r);
	TPaneCompo_Revalidate(self, r.fWidth, r.fHeight);

	TWindowCompo_SetFocusFrameRect(TPaneCompo_WindowCompo(self));
	TPaneCompo_RecoverFocusAfterSelectPane(self);
}

void
TPaneCompo_AWSDeselectPane(TWnd self, TWnd in_root_splitter)
{
	TPaneCompoAuxData *auxdata;
	TPaneCompoContext *ctx;
	TRect r;
	TWnd parent;

	ctx = TPaneCompo_ClassContext(self);
	auxdata = TPaneCompo_LocateAuxData(self, ctx);
	parent = auxdata->fSelectPaneParent;
	auxdata->fSelectPaneParent = slim_nil;
	TRect_SetRect(&r, &auxdata->fSelectPaneRect);
	TPaneCompo_UnlocateAuxData(self, ctx);

	TWnd_AddChild(parent, self, -1);
	if(TWnd_IsShowing(parent) != TWnd_IsShowing(self)){
		TWnd_Hide(self);
	}
	TWnd_Reshape(self, &r);
	TWnd_ContentRect(in_root_splitter, &r);
	TWnd_InvalRectX(in_root_splitter, &r);
	TPaneCompo_Revalidate(self, r.fWidth, r.fHeight);

	TWindowCompo_SetFocusFrameRect(TPaneCompo_WindowCompo(self));
	TPaneCompo_RecoverFocusAfterSelectPane(self);
}

TWnd
TPaneCompo_Parent(TWnd self)
{
	TPaneCompoAuxData *auxdata;
	TPaneCompoContext *ctx;
	TWnd parent;

	ctx = TPaneCompo_ClassContext(self);
	auxdata = TPaneCompo_LocateAuxData(self, ctx);
	parent = auxdata->fParent;
	TPaneCompo_UnlocateAuxData(self, ctx);
	return parent;
}

slim_int
TFrameSetSchema_FindMaxWidthSchema_Cols(TFrameSetSchema *in_schema)
{
	slim_int ret, max, i;
	TFrameSchema *bschema;

	ret = max = 0;

	for(i = 0; i < in_schema->fCols; ++i){
		bschema = &in_schema->fFrameSchema[i];

		if(bschema->fPixelSize > max){
			ret = i;
			max = bschema->fPixelSize;
		}
	}
	return ret;
}

slim_int
TFrameSetSchema_FindMaxHeightSchema_Rows(TFrameSetSchema *in_schema)
{
	slim_int ret, max, i;
	TFrameSchema *bschema;

	ret = max = 0;

	for(i = in_schema->fCols; i < (in_schema->fCols + in_schema->fRows); ++i){
		bschema = &in_schema->fFrameSchema[i];

		if(bschema->fPixelSize > max){
			ret = i;
			max = bschema->fPixelSize;
		}
	}
	return ret;
}

void
TPaneCompo_AdjustXYPixelSize(TPaneCompoStyle *in_style, TFrameSetSchema *in_schema)
{
	slim_int i, dsize;
	TFrameSchema *bschema, *maxpane;

	/* X */
	for (i = 0; i < in_schema->fCols; i++){
		bschema = &in_schema->fFrameSchema[i];

		if(bschema->fPixelSize < in_style->fXMinFrameSize){

			/* Calculate difference */
			dsize = in_style->fXMinFrameSize - bschema->fPixelSize;

			/* Find the largest pane */
			maxpane = &in_schema->fFrameSchema[TFrameSetSchema_FindMaxWidthSchema_Cols(in_schema)];

			/* Check if the pixsize of the largest pane is enough to be decreased */
			if((maxpane->fPixelSize - dsize) >= in_style->fXMinFrameSize){
				bschema->fPixelSize += dsize;
				maxpane->fPixelSize -= dsize;
			}else{
				/* In case the largest pane is not enough to be decreased, Do nothing */
			}
		}
	}
	/* Y */   /* rows sell start in_schema->fColsfCols (Implementation dependence) */
	for (i = in_schema->fCols; i < in_schema->fCols + in_schema->fRows; i++) {
		bschema = &in_schema->fFrameSchema[i];

		if(bschema->fPixelSize < in_style->fYMinFrameSize){

			/* Calculate difference */
			dsize = in_style->fYMinFrameSize - bschema->fPixelSize;

			/* Find the largest pane */
			maxpane = &in_schema->fFrameSchema[TFrameSetSchema_FindMaxHeightSchema_Rows(in_schema)];

			/* Check if the pixsize of the largest pane is enough to be decreased */
			if((maxpane->fPixelSize - dsize) >= in_style->fYMinFrameSize){
				bschema->fPixelSize += dsize;
				maxpane->fPixelSize -= dsize;
			}else{
				/* In case the largest pane is not enough to be decreased, Do nothing */
			}
		}
	}

}

void
TPaneCompo_AWSDeleteControl(TWnd self, TAWSControl in_control, slim_int in_type)
{
	TPaneCompoAuxData *auxdata;
	TPaneCompoContext *ctx;

	ctx = TPaneCompo_ClassContext(self);
	auxdata = TPaneCompo_LocateAuxData(self, ctx);
	if (auxdata->fFocusedControl == in_control){
		auxdata->fFocusedControl = slim_nil;
	}
	TPaneCompo_UnlocateAuxData(self, ctx);

	TPaneCompo_SetInDeleting(self, slim_true);
	TWnd_Delete((TWnd)in_control);
	TPaneCompo_SetInDeleting(self, slim_false);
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

slim_bool
TPaneCompo_IsSelectedPane(TWnd self)
{
	TPaneCompoAuxData *auxdata;
	TPaneCompoContext *ctx;
	TWnd parent;
	
	ctx = TPaneCompo_ClassContext(self);
	auxdata = TPaneCompo_LocateAuxData(self, ctx);
	parent = auxdata->fSelectPaneParent;
	TPaneCompo_UnlocateAuxData(self, ctx);

	return (parent != slim_nil);
}

void
TPaneCompo_VirtualGeometry(TWnd self, slim_int *out_width, slim_int *out_height)
{
	TPaneCompoAuxData *auxdata;
	TPaneCompoContext *ctx;
	TBrowserPane *browser_pane;
	TBrowserWindow *bw;
	TWnd window;

	browser_pane = TPaneCompo_BrowserPane(self);
	bw = TBrowserPane_BrowserWindow(browser_pane);
	window = TPaneCompo_WindowCompo(self);

	ctx = TPaneCompo_ClassContext(self);
	if(TPaneCompo_IsSelectedPane(self)){
		if(TWindowCompo_FocusedPane(window) == self){
			self = TBrowserWindow_RootPane(bw)->fAWSPane;
		}
	}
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
