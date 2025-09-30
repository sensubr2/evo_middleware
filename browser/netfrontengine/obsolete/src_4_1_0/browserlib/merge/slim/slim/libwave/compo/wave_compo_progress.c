/*
	wave_compo_progress.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwave.h>

/* macro */
#define WAVE_PROGRESSCOMPO_MARGIN	1

/* type */

struct TProgressCompoAuxData_ {
	slim_int fMinRange;
	slim_int fMaxRange;
	slim_int fPos;
	TProgressCompoStyle *fStyle;
};
typedef struct TProgressCompoAuxData_ TProgressCompoAuxData;

struct TProgressCompoContext_ {
	TWndClassHandle fProgressCompoClassHandle;
	TWndClass fProgressCompoClass;
	TProgressCompoStyle fProgressCompoClassStyle;
};
typedef struct TProgressCompoContext_ TProgressCompoContext;

/* variable */

/* function */

#define TProgressCompo_LockAuxData(self, ctx)		((TProgressCompoAuxData *)(TWnd_LockAuxData((self), &ctx->fProgressCompoClass)))
#define TProgressCompo_UnlockAuxData(self, ctx)		(TWnd_UnlockAuxData((self)))
#define TProgressCompo_LocateAuxData(self, ctx)		((TProgressCompoAuxData *)(TWnd_LocateAuxData((self), &ctx->fProgressCompoClass)))
#define TProgressCompo_UnlocateAuxData(self, ctx)	(TWnd_UnlocateAuxData((self)))

static void
TProgressCompo_InvalContent(TWnd self)
{
	TRect r;

	SLIM_ENTER(TProgressCompo_InvalContent);

	/* area of all */
	if (TWnd_IsShowing(self)) {
		TWnd_ContentRect(self, &r);
		TWnd_InvalRect(self, &r);
	}
}

/* class's event handler function */
static slim_bool
TProgressCompo_HandleInitialize(TWnd self, slim_opaque in_auxarg, TEvent *in_event)
{
	TProgressCompoAuxData *auxdata;
	TProgressCompoContext *ctx = (TProgressCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_PROGRESS);

	SLIM_ENTER(TProgressCompo_HandleInitialize);

	auxdata = TProgressCompo_LockAuxData(self, ctx);
	auxdata->fMinRange = 0;
	auxdata->fMaxRange = 100;
	auxdata->fPos = 0;
	auxdata->fStyle = TWave_ProgressCompo_ClassStyle(TWnd_Wave(self));
	TProgressCompo_UnlockAuxData(self, ctx);
	return WAVE_BASE_WBP(self, &ctx->fProgressCompoClass, in_event);
}

static slim_bool
TProgressCompo_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TProgressCompoAuxData *auxdata;
	slim_int len, x, y, left_width;
	TRect r, clip;
	TFont font;
	TFontMetrics met;
	TString title;
	slim_char *s;
	TProgressCompoStyle *compostyle;
	TColor background, bar, onbackground_text, onbar_text;
	TProgressCompoContext *ctx = (TProgressCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_PROGRESS);

	SLIM_ENTER(TProgressCompo_HandlePaint);

	TWnd_ContentRect(self, &r);

	title = TWnd_Title(self);
	if (title != slim_nil) {
		s = TString_Lock(title);
		len = slim_strlen(s);
		font = TGraphics_Font(in_g);
		TGraphics_FontMetrics(in_g, font, &met);
		x = (r.fWidth - TGraphics_CharsWidth(in_g, font, s, 0, len)) / 2;
		y = (r.fHeight - met.fHeight) / 2;
	}

	auxdata = TProgressCompo_LocateAuxData(self, ctx);
	if (auxdata->fMinRange >= auxdata->fPos) {
		left_width = 0;
	} else if (auxdata->fMaxRange <= auxdata->fPos) {
		left_width = r.fWidth;
	} else {
		left_width = ((auxdata->fPos - auxdata->fMinRange) * r.fWidth) / (auxdata->fMaxRange - auxdata->fMinRange);
	}
	compostyle = auxdata->fStyle;
	background = compostyle->fBarColor[0];
	bar = compostyle->fBarColor[1];
	onbackground_text = compostyle->fTextColor[0];
	onbar_text = compostyle->fTextColor[1];
	TProgressCompo_UnlocateAuxData(self, ctx);

	TRect_SetXYWH(&clip, r.fX, r.fY, left_width, r.fHeight);
	TGraphics_SetClipRect(in_g, &clip);
	TGraphics_SetColor(in_g, bar);
	TGraphics_FillRect(in_g, &r);
	if (title != slim_nil) {
		TGraphics_SetColor(in_g, onbar_text);
		TGraphics_DrawChars(in_g, s, 0, len, x, y);
	}
	TRect_SetXYWH(&clip, r.fX + left_width, r.fY, r.fWidth - left_width, r.fHeight);
	TGraphics_SetClipRect(in_g, &clip);
	TGraphics_SetColor(in_g, background);
	TGraphics_FillRect(in_g, &r);
	if (title != slim_nil) {
		TGraphics_SetColor(in_g, onbackground_text);
		TGraphics_DrawChars(in_g, s, 0, len, x, y);
	}

	if (title != slim_nil) {
		TString_Unlock(title);
	}
	return slim_true;
}

static slim_bool
TProgressCompo_HandleFramePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TRect r;
	TColor bgcolor;
	SLIM_ENTER(TProgressCompo_HandleFramePaint);

	bgcolor = TWnd_BackgroundColor(self);
	TWnd_FrameRectX(self, &r, self);
	TRect_Offset0(&r);
	TGraphics_SetColor(in_g, bgcolor);
	TGraphics_FillRect(in_g, &r);

	return slim_true;
}

static slim_bool
TProgressCompo_HandleCalcContentRect(TWnd self, TRect *in_frame, TRect *out_content, TEvent *in_event)
{
	slim_int *margin;
	TProgressCompoContext *ctx = (TProgressCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_PROGRESS);
	SLIM_ENTER(TProgressCompo_HandleCalcContentRect);

	TRect_SetRect(out_content, in_frame);
	margin = TProgressCompo_LocateAuxData(self, ctx)->fStyle->fMargin;
	TProgressCompo_UnlocateAuxData(self, ctx);
	TRect_InsetEdgesA(out_content, margin);
	return slim_true;
}

static slim_bool
TProgressCompo_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TProgressCompo_WndBehaviorProc);

	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_INITIALIZE, in_event, TProgressCompo_HandleInitialize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TProgressCompo_HandlePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEPAINT, in_event, TProgressCompo_HandleFramePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_CALCCONTENTRECT, in_event, TProgressCompo_HandleCalcContentRect);
	default:
		{
			TProgressCompoContext *ctx = (TProgressCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_PROGRESS);
			return WAVE_BASE_WBP(self, &ctx->fProgressCompoClass, in_event);
		}
	}
}

/* API */

TWndClass *
TWave_ProgressCompo_RegisterClass(TWave *in_wave)
{
	TProgressCompoStyle *compostyle;
	TProgressCompoContext *ctx;

	SLIM_ENTER(TWave_ProgressCompo_RegisterClass);

	ctx = (TProgressCompoContext *)slim_memory_alloc(sizeof(TProgressCompoContext));
	if (ctx == slim_nil)
		return slim_nil;
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_PROGRESS, (slim_opaque)ctx);

	/* class style initialize */
	compostyle = &ctx->fProgressCompoClassStyle;
	compostyle->fBarColor[0] = SLIM_COLOR_WHITE;
	compostyle->fBarColor[1] = SLIM_COLOR_BLUE;
	compostyle->fTextColor[0] = SLIM_COLOR_BLUE;
	compostyle->fTextColor[1] = SLIM_COLOR_WHITE;
	compostyle->fMargin[SLIM_EDGE_LEFT] = WAVE_PROGRESSCOMPO_MARGIN;;
	compostyle->fMargin[SLIM_EDGE_TOP] = WAVE_PROGRESSCOMPO_MARGIN;;
	compostyle->fMargin[SLIM_EDGE_RIGHT] = WAVE_PROGRESSCOMPO_MARGIN;;
	compostyle->fMargin[SLIM_EDGE_BOTTOM] = WAVE_PROGRESSCOMPO_MARGIN;;

	ctx->fProgressCompoClassHandle = TWave_WndClass_Register(in_wave, &ctx->fProgressCompoClass, -1,
										sizeof(TProgressCompoAuxData), TProgressCompo_WndBehaviorProc);
	ctx->fProgressCompoClass.fClassStyle = (slim_opaque)&ctx->fProgressCompoClassStyle;
	TWave_WndClass_SetClassName(in_wave, ctx->fProgressCompoClassHandle, SLIM_T("Progress"));
	return &ctx->fProgressCompoClass;
}

void
TWave_ProgressCompo_UnregisterClass(TWave *in_wave)
{
	TProgressCompoContext *ctx = (TProgressCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_PROGRESS);
	if (ctx)
		slim_memory_free(ctx);
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_PROGRESS, slim_nil);
}

TProgressCompoStyle *
TWave_ProgressCompo_ClassStyle(TWave *in_wave)
{
	TProgressCompoContext *ctx = (TProgressCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_PROGRESS);
	SLIM_ENTER(TWave_ProgressCompo_ClassStyle);

	return (TProgressCompoStyle *)TWave_WndClass_ClassStyle(in_wave, ctx->fProgressCompoClassHandle);
}

TProgressCompoStyle *
TWave_ProgressCompo_ClassDefaultStyle(TWave *in_wave)
{
	TProgressCompoContext *ctx = (TProgressCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_PROGRESS);
	SLIM_ENTER(TWave_ProgressCompo_ClassDefaultStyle);

	return (TProgressCompoStyle *)&ctx->fProgressCompoClassStyle;
}

TWnd
TWave_ProgressCompo_New(TWave *in_wave, TWnd in_parent, TRect *in_bounds, slim_char *in_title, slim_int in_titlelen)
{
	SLIM_ENTER(TWave_ProgressCompo_New);
	return TWave_ProgressCompo_NewWithFlag(in_wave, in_parent, in_bounds, in_title, in_titlelen, 0, 0);
}

TWnd
TWave_ProgressCompo_NewWithFlag(TWave *in_wave, TWnd in_parent, TRect *in_bounds, slim_char *in_title, slim_int in_titlelen, slim_int in_wndflag_mask, slim_int in_wndflag)
{
	TProgressCompoContext *ctx = (TProgressCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_PROGRESS);
	TWnd ret;
	slim_int default_flag = WAVE_WNDFLAG_VISIBLE | WAVE_WNDFLAG_CHILD | WAVE_WNDFLAG_DISABLED;
	slim_int flag;

	SLIM_ENTER(TWave_ProgressCompo_NewWithFlag);

	flag = (default_flag & (~in_wndflag_mask)) | (in_wndflag_mask & in_wndflag);
	ret =TWave_Wnd_New(in_wave, in_parent, &ctx->fProgressCompoClass, in_title, in_titlelen,
			flag, in_bounds, slim_nil);
	if (ret)
		TWnd_SetSkinID(ret, WAVE_SKIN_PROGRESS);
	return ret;
}

TProgressCompoStyle *
TProgressCompo_Style(TWnd self)
{
	TProgressCompoAuxData *auxdata;
	TProgressCompoStyle *compostyle;
	TProgressCompoContext *ctx = (TProgressCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_PROGRESS);

	SLIM_ENTER(TProgressCompo_Style);

	auxdata = TProgressCompo_LocateAuxData(self, ctx);
	compostyle = auxdata->fStyle;
	TProgressCompo_UnlocateAuxData(self, ctx);
	return compostyle;
}

TProgressCompoStyle *
TProgressCompo_SetStyle(TWnd self, TProgressCompoStyle *in_style)
{
	TProgressCompoAuxData *auxdata;
	TProgressCompoStyle *compostyle;
	TProgressCompoContext *ctx = (TProgressCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_PROGRESS);

	SLIM_ENTER(TProgressCompo_SetStyle);

	auxdata = TProgressCompo_LocateAuxData(self, ctx);
	compostyle = auxdata->fStyle;
	auxdata->fStyle = in_style;
	TProgressCompo_UnlocateAuxData(self, ctx);
	return compostyle;
}

void
TProgressCompo_SetRange(TWnd self, slim_int in_min, slim_int in_max)
{
	TProgressCompoAuxData *auxdata;
	slim_int min, max;
	TProgressCompoContext *ctx = (TProgressCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_PROGRESS);

	SLIM_ENTER(TProgressCompo_SetRange);

	SLIM_ASSERT(in_min <= in_max);
	auxdata = TProgressCompo_LocateAuxData(self, ctx);
	min = auxdata->fMinRange;
	auxdata->fMinRange = in_min;
	max = auxdata->fMaxRange;
	auxdata->fMaxRange = in_max;
	TProgressCompo_UnlocateAuxData(self, ctx);
	if (in_min != min || in_max != max) {
		TProgressCompo_InvalContent(self);
	}
}

void
TProgressCompo_SetPos(TWnd self, slim_int in_pos)
{
	TProgressCompoAuxData *auxdata;
	slim_int pos;
	TProgressCompoContext *ctx = (TProgressCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_PROGRESS);

	SLIM_ENTER(TProgressCompo_SetPos);

	auxdata = TProgressCompo_LocateAuxData(self, ctx);
	pos = auxdata->fPos;
	auxdata->fPos = in_pos;
	TProgressCompo_UnlocateAuxData(self, ctx);
	if (in_pos != pos) {
		TProgressCompo_InvalContent(self);
	}
}

void
TProgressCompo_RangePos(TWnd self, slim_int *out_min, slim_int *out_max, slim_int *out_pos)
{
	TProgressCompoAuxData *auxdata;
	TProgressCompoContext *ctx = (TProgressCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_PROGRESS);

	SLIM_ENTER(TProgressCompo_RangePos);

	auxdata = TProgressCompo_LocateAuxData(self, ctx);
	if (out_min != slim_nil) {
		*out_min = auxdata->fMinRange;
	}
	if (out_max != slim_nil) {
		*out_max = auxdata->fMaxRange;
	}
	if (out_pos != slim_nil) {
		*out_pos = auxdata->fPos;
	}
	TProgressCompo_UnlocateAuxData(self, ctx);
}

TWndClassHandle
TWave_ProgressCompo_ClassHandle(TWave *in_wave)
{
	TProgressCompoContext *ctx = (TProgressCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_PROGRESS);
	return ctx->fProgressCompoClassHandle;
}
