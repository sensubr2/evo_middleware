/*
	wave_compo_paneborder.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/package/wave/waveaws.h>

#ifdef SLIM_CONFIG_USE_PLATE
#error If you use PLATE, you mustn't compile this file.
#endif

typedef struct TPaneBorderCompoAuxData_ TPaneBorderCompoAuxData;
typedef struct TPaneBorderCompoContext_	TPaneBorderCompoContext;

struct TPaneBorderCompoAuxData_ {
	slim_bool fVertical;
	slim_int fIndex;
	slim_int fLastX;
	slim_int fLastY;
	slim_bool fFrameBorder;
	TColor fColor;
	slim_bool fNoResize;
	slim_bool fDragging;
	TWnd fOwnerPane;
};

struct TPaneBorderCompoContext_ {
	TWndClass	fPaneBorderCompoClass;
	TWndClassHandle fPaneBorderCompoClassHandle;
};

#define TPaneBorderCompo_LockAuxData(self, ctx)		((TPaneBorderCompoAuxData *)(TWnd_LockAuxData((self), &ctx->fPaneBorderCompoClass)))
#define TPaneBorderCompo_UnlockAuxData(self, ctx)	(TWnd_UnlockAuxData((self)))
#define TPaneBorderCompo_LocateAuxData(self, ctx)	((TPaneBorderCompoAuxData *)(TWnd_LocateAuxData((self), &ctx->fPaneBorderCompoClass)))
#define TPaneBorderCompo_UnlocateAuxData(self, ctx)	(TWnd_UnlocateAuxData((self)))
#define	TPaneBorderCompo_ClassContext(self)	(TPaneBorderCompoContext*)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_PANEBORDER)

SLIM_PRIVATE void
TPaneBorderCompo_Tidy(TWnd self, slim_bool in_new)
{
	TPaneBorderCompoAuxData *auxdata;
	TPaneBorderCompoContext *ctx;
	TWave *wave;

	wave = TWnd_Wave(self);
	ctx = TPaneBorderCompo_ClassContext(self);
	auxdata = TPaneBorderCompo_LockAuxData(self, ctx);
	if (!in_new){
		if (auxdata->fDragging)
			TWave_ReleaseCapture(wave);
	}
	auxdata->fVertical = slim_false;
	auxdata->fIndex = slim_false;
	auxdata->fLastX = 0;
	auxdata->fLastY = 0;
	auxdata->fFrameBorder = slim_true;
	auxdata->fColor = slim_false;
	auxdata->fNoResize = slim_true;
	auxdata->fDragging = slim_false;
	TPaneBorderCompo_UnlockAuxData(self, ctx);
}

SLIM_PRIVATE slim_bool
TPaneBorderCompo_HandleInitialize(TWnd self, slim_opaque in_arg, TEvent *in_event)
{
	TPaneBorderCompo_Tidy(self, slim_true);
	return slim_true;
}

SLIM_PRIVATE slim_bool
TPaneBorderCompo_HandleFinalize(TWnd self, TEvent *in_event)
{
	TPaneBorderCompo_Tidy(self, slim_false);
	return slim_true;
}

SLIM_PRIVATE slim_bool
TPaneBorderCompo_HandleCalcContentRect(TWnd self, TRect *in_frame, TRect *out_content, TEvent *in_event)
{
	TRect_SetRect(out_content, in_frame);
	return slim_true;
}

SLIM_PRIVATE slim_bool
TPaneBorderCompo_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TPaneBorderCompoAuxData *auxdata;
	TPaneBorderCompoContext *ctx;
	TColor color;
	TRect r, rr;
	slim_bool frameborder, vertical;

	ctx = TPaneBorderCompo_ClassContext(self);
	auxdata = TPaneBorderCompo_LocateAuxData(self, ctx);
	color = auxdata->fColor;
	frameborder = auxdata->fFrameBorder;
	vertical = auxdata->fVertical;
	TPaneBorderCompo_UnlocateAuxData(self, ctx);

	TWnd_ContentRect(self, &r);
	TGraphics_SetColor(in_g, color);
	TGraphics_FillRect(in_g, &r);
	if (frameborder){
		if (vertical){
			rr = r; rr.fWidth = 1;
			TGraphics_SetColor(in_g, SLIM_COLOR_RGB(0xC0, 0xC0, 0xC0));
			TGraphics_FillRect(in_g, &rr);
			rr = r; rr.fX += 1; rr.fWidth = 1;
			TGraphics_SetColor(in_g, SLIM_COLOR_RGB(0xFF, 0xFF, 0xFF));
			TGraphics_FillRect(in_g, &rr);
			rr = r; rr.fX += (rr.fWidth - 2); rr.fWidth = 1;
			TGraphics_SetColor(in_g, SLIM_COLOR_RGB(0x80, 0x80, 0x80));
			TGraphics_FillRect(in_g, &rr);
			rr = r; rr.fX += rr.fWidth - 1; rr.fWidth = 1;
			TGraphics_SetColor(in_g, SLIM_COLOR_RGB(0x00, 0x00, 0x00));
			TGraphics_FillRect(in_g, &rr);
		}else{
			rr = r; rr.fHeight = 1;
			TGraphics_SetColor(in_g, SLIM_COLOR_RGB(0xC0, 0xC0, 0xC0));
			TGraphics_FillRect(in_g, &rr);
			rr = r; rr.fY += 1; rr.fHeight = 1;
			TGraphics_SetColor(in_g, SLIM_COLOR_RGB(0xFF, 0xFF, 0xFF));
			TGraphics_FillRect(in_g, &rr);
			rr = r; rr.fY += (rr.fHeight - 2); rr.fHeight = 1;
			TGraphics_SetColor(in_g, SLIM_COLOR_RGB(0x80, 0x80, 0x80));
			TGraphics_FillRect(in_g, &rr);
			rr = r; rr.fY += (rr.fHeight - 1); rr.fHeight = 1;
			TGraphics_SetColor(in_g, SLIM_COLOR_RGB(0x00, 0x00, 0x00));
			TGraphics_FillRect(in_g, &rr);
		}
	}
	return slim_true;
}

SLIM_PRIVATE slim_bool
TPaneBorderCompo_HandleMouseDown(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	TPaneBorderCompoContext *ctx;
	TPaneBorderCompoAuxData *auxdata;

	ctx = TPaneBorderCompo_ClassContext(self);
	auxdata = TPaneBorderCompo_LockAuxData(self, ctx);
	if (!auxdata->fNoResize){
		TWnd pane;
		TWnd_SetCapture(self);
		auxdata->fLastX = in_x;
		auxdata->fLastY = in_y;
		pane = auxdata->fOwnerPane;
		TPaneCompo_SchemaSetUsePixelSize(pane, slim_true);
		auxdata->fDragging = slim_true;
	}
	TPaneBorderCompo_UnlockAuxData(self, ctx);
	return slim_true;
}

SLIM_PRIVATE slim_bool
TPaneBorderCompo_HandleMouseUp(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	TPaneBorderCompoContext *ctx;
	TPaneBorderCompoAuxData *auxdata;

	ctx = TPaneBorderCompo_ClassContext(self);
	auxdata = TPaneBorderCompo_LockAuxData(self, ctx);
	if (auxdata->fDragging){
		TWnd pane;
		TWave *wave;

		wave = TWnd_Wave(self);
		if (TWave_CaptureWnd(wave) == self){
			TWave_ReleaseCapture(wave);
		}

		pane = auxdata->fOwnerPane;
		TPaneCompo_SchemaSetUsePixelSize(pane, slim_false);
		TPaneCompo_SchemaToAbstractSize(pane, auxdata->fVertical);
		auxdata->fDragging = slim_false;
	}
	TPaneBorderCompo_UnlockAuxData(self, ctx);
	return slim_true;
}

SLIM_PRIVATE slim_bool
TPaneBorderCompo_HandleMouseMove(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	TPaneBorderCompoContext *ctx;
	TPaneBorderCompoAuxData *auxdata;
	int dx, dy;
	slim_bool dragging;
	TWnd pane;

	ctx = TPaneBorderCompo_ClassContext(self);
	auxdata = TPaneBorderCompo_LocateAuxData(self, ctx);
	dragging = auxdata->fDragging;
	pane = auxdata->fOwnerPane;
	dx = in_x - auxdata->fLastX;
	dy = in_y - auxdata->fLastY;
	TPaneBorderCompo_UnlocateAuxData(self, ctx);

	if (dragging){
		TPaneCompo_FrameResize(pane, auxdata->fVertical, auxdata->fIndex, dx, dy);		
	}
	return slim_true;
}

SLIM_PRIVATE slim_bool
TPaneBorderCompo_HandleKeyPress(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifier, TEvent *in_event)
{
	return slim_false;
}

SLIM_PRIVATE slim_bool
TPaneBorderCompo_HandleKeyRelease(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifier, TEvent *in_event)
{
	return slim_false;
}

SLIM_PRIVATE slim_bool
TPaneBorderCompo_HandleAction(TWnd self, slim_int in_action, slim_int in_type, slim_opaque in_arg, TEvent *in_event)
{
	return slim_true;
}

SLIM_PRIVATE slim_bool
TPaneBorderCompo_HandleGotFocus(TWnd self, TWnd in_lost, TEvent *in_event)
{
	return slim_true;
}

SLIM_PRIVATE slim_bool
TPaneBorderCompo_HandleLostFocus(TWnd self, TWnd in_got, TEvent *in_event)
{
	TPaneBorderCompoContext *ctx;
	TWave *wave;

	ctx = TPaneBorderCompo_ClassContext(self);
	wave = TWnd_Wave(self);
	if (TWave_CaptureWnd(wave) == self){
		TWave_ReleaseCapture(wave);
	}
	return WAVE_BASE_WBP(self, &ctx->fPaneBorderCompoClass, in_event);
}

SLIM_PRIVATE slim_bool
TPaneBorderCompo_HandleReshape(TWnd self, TRect *in_oldframe, TRect *in_newframe, TEvent *in_event)
{
	return slim_true;
}

SLIM_PRIVATE slim_bool
TPaneBorderCompo_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_INITIALIZE, in_event, TPaneBorderCompo_HandleInitialize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FINALIZE, in_event, TPaneBorderCompo_HandleFinalize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_CALCCONTENTRECT, in_event, TPaneBorderCompo_HandleCalcContentRect);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TPaneBorderCompo_HandlePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEDOWN, in_event, TPaneBorderCompo_HandleMouseDown);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEUP, in_event, TPaneBorderCompo_HandleMouseUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEMOVE, in_event, TPaneBorderCompo_HandleMouseMove);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEMOUSEUP, in_event, TPaneBorderCompo_HandleMouseUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEMOUSEMOVE, in_event, TPaneBorderCompo_HandleMouseMove);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEENTER, in_event, TPaneBorderCompo_HandleMouseMove);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEEXIT, in_event, TPaneBorderCompo_HandleMouseMove);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYPRESS, in_event, TPaneBorderCompo_HandleKeyPress);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYRELEASE, in_event, TPaneBorderCompo_HandleKeyRelease);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_ACTION, in_event, TPaneBorderCompo_HandleAction);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_GOTFOCUS, in_event, TPaneBorderCompo_HandleGotFocus);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_LOSTFOCUS, in_event, TPaneBorderCompo_HandleLostFocus);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_RESHAPE, in_event, TPaneBorderCompo_HandleReshape);
	default:
		{
			TPaneBorderCompoContext *ctx;
			ctx = TPaneBorderCompo_ClassContext(self);
			return WAVE_BASE_WBP(self, &ctx->fPaneBorderCompoClass, in_event);
		}
	}
}

TWndClass *
TWave_PaneBorderCompo_RegisterClass(TWave *in_wave)
{
	TPaneBorderCompoContext *ctx;
	SLIM_ENTER(TWave_PaneBorderCompo_RegisterClass);

	ctx = slim_memory_zeroalloc(sizeof(TPaneBorderCompoContext));
	if (ctx){
		ctx->fPaneBorderCompoClass.fClassStyle = slim_nil;
		ctx->fPaneBorderCompoClassHandle = TWave_WndClass_Register(in_wave, &ctx->fPaneBorderCompoClass, -1,
											sizeof(TPaneBorderCompoAuxData), TPaneBorderCompo_WndBehaviorProc);
		if (ctx->fPaneBorderCompoClassHandle != -1){
			TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_PANEBORDER, (slim_opaque)ctx);
			TWave_WndClass_SetClassName(in_wave, ctx->fPaneBorderCompoClassHandle, SLIM_T("PaneBorder"));
			return &ctx->fPaneBorderCompoClass;
		}
		slim_memory_free(ctx);
	}
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_PANEBORDER, (slim_opaque)slim_nil);
	return slim_nil;
}

void
TWave_PaneBorderCompo_UnregisterClass(TWave *in_wave)
{
	TPaneBorderCompoContext *ctx;
	ctx = (TPaneBorderCompoContext*)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_PANEBORDER);
	if (ctx){
		slim_memory_free(ctx);
		TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_PANEBORDER, slim_nil);
	}
}

TWndClassHandle
TWave_PaneBorderCompo_ClassHandle(TWave *in_wave)
{
	TPaneBorderCompoContext *ctx;
	ctx = (TPaneBorderCompoContext*)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_PANEBORDER);

	SLIM_ASSERT(ctx);

	return ctx->fPaneBorderCompoClassHandle;
}

TWnd
TWave_PaneBorderCompo_New(TWave *in_wave, TWnd in_parent, TWnd in_owner_pane, TRect *in_bounds,
						  slim_int in_index, slim_bool in_vertical, TColor in_color, slim_bool in_frameborder, slim_bool in_noresize)
{
	TPaneBorderCompoContext *ctx;
	TWnd pane;

	ctx = (TPaneBorderCompoContext*)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_PANEBORDER);
	pane = TWave_Wnd_New(in_wave, in_parent, &ctx->fPaneBorderCompoClass, slim_nil, 0, WAVE_WNDFLAG_CHILD |
			WAVE_WNDFLAG_CLIPSIBLINGS | WAVE_WNDFLAG_VISIBLE, in_bounds, slim_nil);

	if (pane != slim_nil){
		TPaneBorderCompoAuxData *auxdata;
		auxdata = TPaneBorderCompo_LocateAuxData(pane, ctx);
		auxdata->fOwnerPane = in_owner_pane;
		auxdata->fFrameBorder = in_frameborder;
		if (in_frameborder){
			auxdata->fColor = in_color;
		}else{
			auxdata->fColor = SLIM_COLOR_WHITE;
		}
		auxdata->fIndex = in_index;
		auxdata->fNoResize = in_noresize;
		auxdata->fVertical = in_vertical;
		TPaneBorderCompo_UnlocateAuxData(pane, ctx);
	}
	return pane;
}

