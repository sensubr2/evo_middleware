/*
	wave_compo_tooltip.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/package/wave/wavepws.h>

#ifndef SLIM_CONFIG_USE_PLATE
#error If you don't use PLATE, you mustn't compile this file.
#endif

/* define */
#define WAVE_TOOLTIPCOMPO_BORDER 2
#define WAVE_TOOLTIPCOMPO_MARGIN 2
#define WAVE_TOOLTIPCOMPO_SPACING 2
#define WAVE_TOOLTIPCOMPO_TIMEOUT 2000
#define WAVE_TOOLTIPCOMPO_STARTTIME 500

#define WAVE_TOOLTIPCOMPO_BORDER_COLOR	SLIM_COLOR_BLACK
#define WAVE_TOOLTIPCOMPO_TEXT_COLOR	SLIM_COLOR_BLACK
#define WAVE_TOOLTIPCOMPO_BG_COLOR	SLIM_COLOR_WHITE


/* type */
struct TToolTipCompoAuxData_ {
	TToolTipCompoStyle *fStyle;
	TToolTipCompoMode *fMode;
};
typedef struct TToolTipCompoAuxData_ TToolTipCompoAuxData;

struct TToolTipCompoContext_ {
	TToolTipCompoStyle fToolTipStyle;
	TToolTipCompoMode fToolTipMode;
	TWndClass fToolTipClass;
	TWndClassHandle fToolTipClassHandle;

};
typedef struct TToolTipCompoContext_ TToolTipCompoContext;

#define TToolTipCompo_LockAuxData(self, ctx)		((TToolTipCompoAuxData *)(TWnd_LockAuxData((self), &ctx->fToolTipClass)))
#define TToolTipCompo_UnlockAuxData(self, ctx)	(TWnd_UnlockAuxData((self)))
#define TToolTipCompo_LocateAuxData(self, ctx)	((TToolTipCompoAuxData *)(TWnd_LocateAuxData((self), &ctx->fToolTipClass)))
#define TToolTipCompo_UnlocateAuxData(self, ctx)	(TWnd_UnlocateAuxData((self)))
#define TToolTipCompo_ClassContext(self)		((TToolTipCompoContext *)TWave_ClassContext(TWnd_Wave(self),WAVE_CLASSCONTEXT_TOOLTIP))

/* method */
TToolTipCompoStyle * TWave_ToolTipCompo_ClassStyle(TWave *in_wave);
TToolTipCompoMode * TWave_ToolTipCompo_ClassMode(TWave *in_wave);


SLIM_PRIVATE void
TToolTipCompo_DeleteTimerProc(TWnd self, slim_opaque in_arg)
{
	TWnd_KillTimer(self, TToolTipCompo_DeleteTimerProc);
	TWnd_ReplaceTitle(self, slim_nil, (0));
	TWnd_Hide(self);
}

SLIM_PRIVATE void
TToolTipCompo_StartTimerProc(TWnd self, slim_opaque in_arg)
{
	TToolTipCompoContext *ctx;
	TToolTipCompoAuxData *auxdata;
	TToolTipCompoMode *mode;

	ctx = TToolTipCompo_ClassContext(self);
	auxdata = TToolTipCompo_LocateAuxData(self, ctx);
	mode = auxdata->fMode;
	TToolTipCompo_UnlocateAuxData(self, ctx);

	TWnd_KillTimer(self,TToolTipCompo_StartTimerProc);
	TWnd_SetTimer(self, mode->fTimeOut, TToolTipCompo_DeleteTimerProc, (slim_opaque)0);
	TWnd_ShowNoActivate(self);
}

SLIM_PRIVATE void
TToolTipCompo_Tidy(TWnd self)
{
	TToolTipCompoContext *ctx;
	TToolTipCompoAuxData *auxdata;

	ctx = TToolTipCompo_ClassContext(self);
	auxdata = TToolTipCompo_LockAuxData(self, ctx);
	auxdata->fMode = slim_nil;
	auxdata->fStyle = slim_nil;
	TToolTipCompo_UnlockAuxData(self, ctx);
}


SLIM_PRIVATE slim_bool
TToolTipCompo_HandleInitialize(TWnd self, slim_opaque in_arg, TEvent *event)
{

	TToolTipCompoContext *ctx = TToolTipCompo_ClassContext(self);
	TToolTipCompoAuxData *auxdata;

	auxdata = TToolTipCompo_LockAuxData(self, ctx);
	auxdata->fStyle = TWave_ToolTipCompo_ClassStyle(TWnd_Wave(self));
	auxdata->fMode = TWave_ToolTipCompo_ClassMode(TWnd_Wave(self));
	TToolTipCompo_UnlockAuxData(self, ctx);

	return slim_true;
}

SLIM_PRIVATE slim_bool
TToolTipCompo_HandleFinalize(TWnd self, TEvent *event)
{
	TToolTipCompo_Tidy(self);
	TWnd_KillTimer(self, TToolTipCompo_StartTimerProc);
	TWnd_KillTimer(self, TToolTipCompo_DeleteTimerProc);
	return slim_true;
}


SLIM_PRIVATE slim_bool
TToolTipCompo_HandlePaint(TWnd in_wnd, TGraphics *in_g, TEvent *in_event)
{
	TToolTipCompoContext *ctx;
	TToolTipCompoAuxData *auxdata;
	TString title;
	TRect r;
	TToolTipCompoStyle *style;

	ctx = TToolTipCompo_ClassContext(in_wnd);
	auxdata = TToolTipCompo_LockAuxData(in_wnd, ctx);
	style = auxdata->fStyle;
	TToolTipCompo_UnlockAuxData(in_wnd, ctx);

	title = TWnd_Title(in_wnd);

	if(title){

		TWnd_ContentRect(in_wnd,&r);

		TGraphics_SetColor(in_g, style->fBGColor);
		TGraphics_FillRect(in_g, &r);
		TGraphics_SetColor(in_g, style->fBorderColor);
		TGraphics_FrameRect(in_g, &r, style->fBorder);
		TGraphics_SetColor(in_g, style->fTextColor);
		TGraphics_DrawChars(in_g, TString_Lock(title), 0, TString_Length(title),
			 style->fMargin[SLIM_EDGE_LEFT], style->fMargin[SLIM_EDGE_TOP]);
		TString_Unlock(title);
	}
	return slim_true;
}


SLIM_PRIVATE slim_bool
TToolTipCompo_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TToolTipCompo_WndBehaviorProc);

	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_INITIALIZE, in_event, TToolTipCompo_HandleInitialize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FINALIZE, in_event, TToolTipCompo_HandleFinalize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TToolTipCompo_HandlePaint);
	default:
		{
			TToolTipCompoContext *ctx = (TToolTipCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TOOLTIP);
			return WAVE_BASE_WBP(self, &ctx->fToolTipClass, in_event);
		}
	}
}


/* API */

TWndClass *
TWave_ToolTipCompo_RegisterClass(TWave *in_wave)
{
	slim_int i;
	TToolTipCompoStyle *style;
	TToolTipCompoMode *mode;
	TToolTipCompoContext *ctx;
	SLIM_ENTER(TWave_ToolTipCompo_RegisterClass);

	ctx = slim_memory_zeroalloc(sizeof(TToolTipCompoContext));
	if(ctx){
		style = &ctx->fToolTipStyle;
		style->fBorder = WAVE_TOOLTIPCOMPO_BORDER;
		for(i=0;i<SLIM_EDGES;i++)
		{
			style->fMargin[i] = WAVE_TOOLTIPCOMPO_MARGIN;
		}
		style->fSpacing = WAVE_TOOLTIPCOMPO_SPACING;
		style->fBorderColor = WAVE_TOOLTIPCOMPO_BORDER_COLOR;
		style->fTextColor = WAVE_TOOLTIPCOMPO_TEXT_COLOR;
		style->fBGColor = WAVE_TOOLTIPCOMPO_BG_COLOR;
		mode = &ctx->fToolTipMode;
		mode->fTimeOut = WAVE_TOOLTIPCOMPO_TIMEOUT;
		mode->fStartTime = WAVE_TOOLTIPCOMPO_STARTTIME;
		ctx->fToolTipClassHandle = TWave_WndClass_Register(in_wave, &ctx->fToolTipClass,
			-1, sizeof(TToolTipCompoAuxData), TToolTipCompo_WndBehaviorProc);
		if(ctx->fToolTipClassHandle != -1){
			ctx->fToolTipClass.fClassStyle = (slim_opaque)style;
			ctx->fToolTipClass.fClassMode = (slim_opaque)mode;
			TWave_SetClassContext(in_wave,WAVE_CLASSCONTEXT_TOOLTIP,(slim_opaque)ctx);
			TWave_WndClass_SetClassName(in_wave, ctx->fToolTipClassHandle, SLIM_T("ToolTip"));
			return &ctx->fToolTipClass;
		}
		slim_memory_free(ctx);
	}
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_TOOLTIP,(slim_opaque)slim_nil);
	return slim_nil;
}


void
TWave_ToolTipCompo_UnregisterClass(TWave *in_wave)
{
	TToolTipCompoContext *ctx = (TToolTipCompoContext*)TWave_ClassContext(in_wave,WAVE_CLASSCONTEXT_TOOLTIP);
	if (ctx){
		slim_memory_free(ctx);
		TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_TOOLTIP, (slim_opaque)slim_nil);
	}
}


TWnd
TWave_ToolTipCompo_New(TWave *in_wave, TWnd in_parent, TRect *in_bounds)
{
	TToolTipCompoContext *ctx = (TToolTipCompoContext*)TWave_ClassContext(in_wave,WAVE_CLASSCONTEXT_TOOLTIP);

	return TWave_Wnd_New(in_wave, TWnd_DesktopWnd(in_parent),&ctx->fToolTipClass, slim_nil, 0, WAVE_WNDFLAG_FLOATING | WAVE_WNDFLAG_CLIPSIBLINGS, in_bounds, slim_nil);
}

void
TToolTipCompo_SetLabel(TWnd self, slim_char *in_title, slim_int in_len)
{
	TWnd_ReplaceTitle(self, in_title, in_len);
}

void
TToolTipCompo_ClearLabel(TWnd self)
{
	TWnd_ReplaceTitle(self, slim_nil, 0);
}

void
TToolTipCompo_CalcSize(TWnd self, slim_int *out_width, slim_int *out_height)
{
	TToolTipCompoAuxData *auxdata;
	TToolTipCompoStyle * style;
	TString title;
	TFont font;
	TGraphics g;
	TFontMetrics met;
	slim_int width;
	slim_char *text;
	
	TToolTipCompoContext *ctx = TToolTipCompo_ClassContext(self);
	
	auxdata = TToolTipCompo_LockAuxData(self, ctx);
	style = auxdata->fStyle;
	TToolTipCompo_UnlockAuxData(self, ctx);
	
	title = TWnd_Title(self);

	if(title){
		TWnd_CreateTemporaryGraphics(self, &g);
		font = TWnd_Font(self);
		text = TString_Lock(title);
		width = TGraphics_CharsWidth(&g, font, text, 0, slim_strlen(text));
		TString_Unlock(title);

		TGraphics_FontMetrics(&g, font, &met);
		*out_width = width + 2*(style->fBorder);
		*out_height = met.fHeight + 2*(style->fBorder);
	}else{
		*out_width = 0;
		*out_height = 0;
	}

}

/* when start tooltip by PoPup, please end by Cancel */

void
TToolTipCompo_PopUp(TWnd self, TRect *in_target)
{
	TToolTipCompoMode *mode;

	mode = TToolTipCompo_Mode(self);

	/* calc rect */
	TWnd_Reshape(self,in_target);

	/* set timer */
	if(TWnd_IsShowing(self)){
		TWnd_KillTimer(self, TToolTipCompo_DeleteTimerProc);
		TWnd_KillTimer(self, TToolTipCompo_StartTimerProc);
		TWnd_Hide(self);
	}
	TWnd_SetTimer(self, mode->fStartTime, TToolTipCompo_StartTimerProc, (slim_opaque)0);

}

void
TToolTipCompo_Cancel(TWnd self){
	TWnd_KillTimer(self, TToolTipCompo_DeleteTimerProc);
	TWnd_KillTimer(self, TToolTipCompo_StartTimerProc);
	TWnd_Hide(self);
}

/* when start tooltip by Show, please end by Hide */

void
TToolTipCompo_Show(TWnd self, TRect *in_target)
{
	/* calc rect */
	TWnd_Reshape(self,in_target);
	/* show */
	TWnd_ShowNoActivate(self);
}

void
TToolTipCompo_Hide(TWnd self)
{
	TWnd_Hide(self);
}

TWndClassHandle
TWave_ToolTipCompo_ClassHandle(TWave *in_wave)
{
	TToolTipCompoContext *ctx = (TToolTipCompoContext*)TWave_ClassContext(in_wave,WAVE_CLASSCONTEXT_TOOLTIP);
	SLIM_ASSERT(ctx);
	return ctx->fToolTipClassHandle;
}


TToolTipCompoStyle *
TWave_ToolTipCompo_ClassDefaultStyle(TWave *in_wave)
{
	TToolTipCompoContext *ctx;
	ctx = (TToolTipCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_TOOLTIP);
	return (TToolTipCompoStyle *)&ctx->fToolTipStyle;
}


void
TWave_ToolTipCompo_SetClassStyle(TWave *in_wave, TToolTipCompoStyle *in_style)
{
	TToolTipCompoContext * ctx;
	ctx = (TToolTipCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_TOOLTIP);
	ctx->fToolTipClass.fClassStyle = (slim_opaque)in_style;
}


TToolTipCompoMode *
TWave_ToolTipCompo_ClassMode(TWave *in_wave)
{
	TToolTipCompoContext *ctx;
	ctx = (TToolTipCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_TOOLTIP);
	return (TToolTipCompoMode *)TWave_WndClass_ClassMode(in_wave, ctx->fToolTipClassHandle);
}


TToolTipCompoStyle *
TWave_ToolTipCompo_ClassStyle(TWave *in_wave)
{
	TToolTipCompoContext *ctx;
	ctx = (TToolTipCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_TOOLTIP);
	return (TToolTipCompoStyle *)TWave_WndClass_ClassStyle(in_wave, ctx->fToolTipClassHandle);
}

TToolTipCompoStyle *
TToolTipCompo_Style(TWnd self)
{
	TToolTipCompoContext *ctx = TToolTipCompo_ClassContext(self);
	TToolTipCompoStyle *style;
	TToolTipCompoAuxData *auxdata;

	auxdata = TToolTipCompo_LocateAuxData(self, ctx);
	style = auxdata->fStyle;
	TToolTipCompo_UnlocateAuxData(self, ctx);
	return style;
}

TToolTipCompoMode *
TToolTipCompo_Mode(TWnd self)
{
	TToolTipCompoContext *ctx = TToolTipCompo_ClassContext(self);
	TToolTipCompoMode *mode;
	TToolTipCompoAuxData *auxdata;

	auxdata = TToolTipCompo_LocateAuxData(self, ctx);
	mode = auxdata->fMode;
	TToolTipCompo_UnlocateAuxData(self, ctx);
	return mode;
}
