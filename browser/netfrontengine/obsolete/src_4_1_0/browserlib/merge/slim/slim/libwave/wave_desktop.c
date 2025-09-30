/*
	wave_desktop.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwave.h>

/* macro */

/* type */

struct TDesktopWndContext_ {
	TWndClassHandle fDesktopWndClassHandle;
	TWndClass fDesktopWndClass;
	DesktopWndUpdateGuindanceProc fUpdateGuidanceProc;
	slim_opaque fUpdateGuidanceArg;
};
typedef struct TDesktopWndContext_ TDesktopWndContext;

/* variable */

/* class's event handler function */

static slim_bool
TDesktopWnd_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TRect r;

	SLIM_ENTER(TDesktopWnd_HandlePaint);

	TWnd_ContentRect(self, &r);
	TGraphics_SetColor(in_g, TWnd_Style(self)->fDesktopColor);
	TGraphics_FillRect(in_g, &r);
	return slim_true;
}

static slim_bool
TDesktopWnd_HandleUpdateGuidance(TWnd self, TEvent *inout_event)
{
	TDesktopWndContext *ctx = (TDesktopWndContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_DESKTOP);

	if (ctx->fUpdateGuidanceProc) {
		return (*ctx->fUpdateGuidanceProc)(self, inout_event, ctx->fUpdateGuidanceArg);
	} else {
#if defined(SLIM_CONFIG_DEBUG) && defined(SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE)
		slim_char up, left, down, right, enter, cancel;

		if (inout_event->fKeyChar != 0) {
			up = left = down = right = enter = cancel = SLIM_C('-');
			if (inout_event->fKeyChar & SLIM_GUIDANCE_UP)
				up = (slim_char)((inout_event->fKeyCode & SLIM_GUIDANCE_UP) ? SLIM_C('1') : SLIM_C('0'));
			if (inout_event->fKeyChar & SLIM_GUIDANCE_LEFT)
				left = (slim_char)((inout_event->fKeyCode & SLIM_GUIDANCE_LEFT) ? SLIM_C('1') : SLIM_C('0'));
			if (inout_event->fKeyChar & SLIM_GUIDANCE_DOWN)
				down = (slim_char)((inout_event->fKeyCode & SLIM_GUIDANCE_DOWN) ? SLIM_C('1') : SLIM_C('0'));
			if (inout_event->fKeyChar & SLIM_GUIDANCE_RIGHT)
				right = (slim_char)((inout_event->fKeyCode & SLIM_GUIDANCE_RIGHT) ? SLIM_C('1') : SLIM_C('0'));
			if (inout_event->fKeyChar & SLIM_GUIDANCE_ENTER)
				enter = (slim_char)((inout_event->fKeyCode & SLIM_GUIDANCE_ENTER) ? SLIM_C('1') : SLIM_C('0'));
			if (inout_event->fKeyChar & SLIM_GUIDANCE_CANCEL)
				cancel = (slim_char)((inout_event->fKeyCode & SLIM_GUIDANCE_CANCEL) ? SLIM_C('1') : SLIM_C('0'));
			SLIM_DP(("[UI Guidance set] ULDRLC = %c%c%c%c%c%c", up, left, down, right, enter, cancel));
		}
#endif
		return slim_true;
	}
}

/* class's window behavior function */

static slim_bool
TDesktopWnd_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	TWave *wave;
	SLIM_ENTER(TDesktopWnd_WndBehaviorProc);

	wave = TWnd_Wave(self);
	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TDesktopWnd_HandlePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_UPDATEGUIDANCE, in_event, TDesktopWnd_HandleUpdateGuidance);
	default:
		{
			TDesktopWndContext *ctx = (TDesktopWndContext *)TWave_ClassContext(wave, WAVE_CLASSCONTEXT_DESKTOP);
			return WAVE_BASE_WBP(self, &ctx->fDesktopWndClass, in_event);
		}
	}
}

/* API */

TWndClass *
TWave_DesktopWnd_RegisterClass(TWave *in_wave)
{
	TDesktopWndContext *ctx;

	SLIM_ENTER(TWave_DesktopWnd_RegisterClass);

	ctx = slim_memory_alloc(sizeof(TDesktopWndContext));
	if (ctx == slim_nil) {
		return slim_nil;
	}

	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_DESKTOP, (slim_opaque)ctx);
	ctx->fUpdateGuidanceProc = slim_nil;
	ctx->fUpdateGuidanceArg = slim_nil;
	ctx->fDesktopWndClassHandle = TWave_WndClass_Register(in_wave, &ctx->fDesktopWndClass, -1, 0, TDesktopWnd_WndBehaviorProc);
	TWave_WndClass_SetClassName(in_wave, ctx->fDesktopWndClassHandle, SLIM_T("Desktop"));
	return &ctx->fDesktopWndClass;
}

void
TWave_DesktopWnd_UnregisterClass(TWave *in_wave)
{
	TDesktopWndContext *ctx = (TDesktopWndContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_DESKTOP);
	if (ctx)
		slim_memory_free(ctx);
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_DESKTOP, slim_nil);
}

TWnd
TWave_DesktopWnd_New(TWave *in_wave, TScreen *in_screen)
{
	TDesktopWndContext *ctx = (TDesktopWndContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_DESKTOP);
	TRect r;
	TWnd wnd;
	TScreen *s;

	SLIM_ENTER(TWave_DesktopWnd_New);

	wnd = TScreen_DesktopWnd(in_screen);
	if (wnd) {
		SLIM_ASSERT_MSG(slim_false, "TWave_DesktopWnd_New(): Already attached another desktop.");
		return wnd;
	}
	/* backup previous primary screen */
	s = in_wave->fPrimaryScreen;
	/* set the screen to primary screen for initialize desktop */
	in_wave->fPrimaryScreen = in_screen;

	TScreen_Geometry(in_screen, &r);
	TRect_Offset0(&r);
	wnd = TWave_Wnd_New(in_wave, slim_nil, &ctx->fDesktopWndClass, slim_nil, 0, WAVE_WNDFLAG_DESKTOP, &r, 0);
	if (wnd) {
		TScreen_SetDesktopWnd(in_screen, wnd);
		TWnd_SetScreen(wnd, in_screen);
		TWave_DesktopWnd_Add(in_wave, wnd);
		TWnd_Show(wnd);
	}
	/* restore previous primary screen */
	in_wave->fPrimaryScreen = s;
	return wnd;
}

void
TWave_DesktopWnd_SetUpdateGuindanceProc(TWave *in_wave, DesktopWndUpdateGuindanceProc in_proc, slim_opaque in_arg)
{
	TDesktopWndContext *ctx = (TDesktopWndContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_DESKTOP);

	ctx->fUpdateGuidanceProc = in_proc;
	ctx->fUpdateGuidanceArg = in_arg;
}

void
TWave_DesktopWnd_UpdateGuindanceProc(TWave *in_wave, DesktopWndUpdateGuindanceProc *out_proc, slim_opaque *out_arg)
{
	TDesktopWndContext *ctx = (TDesktopWndContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_DESKTOP);

	if (out_proc) {
		*out_proc = ctx->fUpdateGuidanceProc;
	}
	if (out_arg) {
		*out_arg = ctx->fUpdateGuidanceArg;
	}
}
