/*
	wave_skin_progress.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwave.h>
#include <slim/wave/wvrsc.h>
#include <slim/wave/skin.h>

/* macro */

/* type */
struct TProgressCompoSkinContext_ {
	TWndClass fProgressClass;
	TWndClassHandle fProgressClassHandle;
};
typedef struct TProgressCompoSkinContext_	TProgressCompoSkinContext;

/* variable */

/* function */
#define TWave_ProgressCompoSkinContext(self)	((TProgressCompoSkinContext*)TWave_ClassContext((self), WAVE_CLASSCONTEXT_SKIN_PROGRESS))
#define TWave_SetProgressCompoSkinContext(self, ctx)	TWave_SetClassContext((self), WAVE_CLASSCONTEXT_SKIN_PROGRESS, (slim_opaque)(ctx))


/* class's window behavior function */
SLIM_PRIVATE slim_bool
TProgressCompo_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TProgressCompoSkinContext *ctx;
	TProgressCompoSkin *skin;
	TProgressCompoStyle *style;
	slim_int id, skin_size, style_size;
	slim_int len, x, y, left_width, min, max, pos;
	TRect r, clip;
	TFont font;
	TFontMetrics met;
	TString title;
	slim_char *s;
	TColor onbackground_text, onbar_text;

	SLIM_ENTER(TProgressCompo_HandlePaint);

	ctx = TWave_ProgressCompoSkinContext(TWnd_Wave(self));
	id = TWnd_SkinID(self);
	if (!skin_find(TWnd_Wave(self), id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&style, &style_size))
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fProgressClass, self, in_event);
	if (skin) {
		if (skin_size != sizeof(TProgressCompoSkin))
			return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fProgressClass, self, in_event);
	}
	if (skin == slim_nil)
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fProgressClass, self, in_event);

	TWnd_ContentRectX(self, &r, self);

	title = TWnd_Title(self);
	if (title != slim_nil) {
		s = TString_Lock(title);
		len = slim_strlen(s);
		font = TGraphics_Font(in_g);
		TGraphics_FontMetrics(in_g, font, &met);
		x = (r.fWidth - TGraphics_CharsWidth(in_g, font, s, 0, len)) / 2;
		y = (r.fHeight - met.fHeight) / 2;
	}

	TProgressCompo_RangePos(self, &min, &max, &pos);

	if (min >= pos) {
		left_width = 0;
	} else if (max <= pos) {
		left_width = r.fWidth;
	} else {
		left_width = ((pos - min) * r.fWidth) / (max - min);
	}
	onbackground_text = style->fTextColor[0];
	onbar_text = style->fTextColor[1];

	TRect_SetXYWH(&clip, r.fX, r.fY, left_width, r.fHeight);
	TGraphics_SetClipRect(in_g, &clip);
	skin_draw_part(in_g, &clip, &skin->fBar);
	if (title != slim_nil) {
		TGraphics_SetColor(in_g, onbar_text);
		TGraphics_DrawChars(in_g, s, 0, len, x, y);
	}

	TRect_SetXYWH(&clip, r.fX + left_width, r.fY, r.fWidth - left_width, r.fHeight);
	TGraphics_SetClipRect(in_g, &clip);
	skin_draw_part(in_g, &clip, &skin->fBarBackground);
	if (title != slim_nil) {
		TGraphics_SetColor(in_g, onbackground_text);
		TGraphics_DrawChars(in_g, s, 0, len, x, y);
		TString_Unlock(title);
	}
	return slim_true;
}

SLIM_PRIVATE slim_bool
TProgressCompo_HandleFramePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TProgressCompoSkinContext *ctx;
	TRect r;
	TProgressCompoSkin *skin;
	TProgressCompoStyle *style;
	slim_int id, skin_size, style_size;

	SLIM_ENTER(TProgressCompo_HandleFramePaint);

	ctx = TWave_ProgressCompoSkinContext(TWnd_Wave(self));
	id = TWnd_SkinID(self);
	if (!skin_find(TWnd_Wave(self), id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&style, &style_size))
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fProgressClass, self, in_event);
	if (skin) {
		if (skin_size != sizeof(TProgressCompoSkin))
			return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fProgressClass, self, in_event);
	}
	if (skin == slim_nil)
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fProgressClass, self, in_event);

	/* content background (even items background) */
	TWnd_FrameRectX(self, &r, self);
	TRect_Offset0(&r);
	skin_draw_part(in_g, &r, &skin->fBackground);

	return slim_true;
}

SLIM_PRIVATE slim_bool
TProgressCompo_HandleSkinChanged(TWnd self, TEvent *in_event)
{
	slim_int id, skin_size, style_size;
	TProgressCompoSkin *skin;
	TProgressCompoStyle *style;
	SLIM_ENTER(TProgressCompo_HandleSkinChanged);

	id = TWnd_SkinID(self);
	TWnd_AndFlag(self, ~WAVE_WNDFLAG_TRANSPARENT);
	if (skin_find(TWnd_Wave(self), id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&style, &style_size)) {
		if (skin) {
			if (skin_size != sizeof(TProgressCompoSkin))
				return slim_true;
			if (skin_part_check_transparent(&skin->fBackground, 1))
				TWnd_OrFlag(self, WAVE_WNDFLAG_TRANSPARENT);
		}
		if (style && style_size == sizeof(TProgressCompoStyle))
			TProgressCompo_SetStyle(self, style);
	} else
		TProgressCompo_SetStyle(self, TWave_ProgressCompo_ClassDefaultStyle(TWnd_Wave(self)));

	return slim_true;
}

SLIM_PRIVATE slim_bool
TProgressCompo_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TProgressCompo_WndBehaviorProc);

	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEPAINT, in_event, TProgressCompo_HandleFramePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TProgressCompo_HandlePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SKIN_CHANGED, in_event, TProgressCompo_HandleSkinChanged);
	default:
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &TWave_ProgressCompoSkinContext(TWnd_Wave(self))->fProgressClass, self, in_event);
	}
}

/* API */
TWndClass *
SkinProgressCompo_RegisterClass(TWave *in_wave)
{
	TProgressCompoSkinContext *ctx;
	TWndClassHandle base, self;
	TProgressCompoStyle *style;

	SLIM_ENTER(SkinProgressCompo_RegisterClass);

	ctx = slim_memory_alloc(sizeof(TProgressCompoSkinContext));
	if (!ctx){
		return slim_nil;
	}
	base = TWave_ProgressCompo_ClassHandle(in_wave);
	style = TWave_ProgressCompo_ClassStyle(in_wave);
	self = TWave_WndClass_RegisterOverride(in_wave, &ctx->fProgressClass, base, TProgressCompo_WndBehaviorProc);
	ctx->fProgressClass.fClassStyle = skin_load_style(in_wave, WAVE_SKIN_PROGRESS, sizeof(TProgressCompoStyle), (slim_opaque)style);
	TWave_WndClass_SetClassName(in_wave, self, SLIM_T("SkinProgress"));
	ctx->fProgressClassHandle = self;

	TWave_SetProgressCompoSkinContext(in_wave, ctx);
	return &ctx->fProgressClass;
}

void
SkinProgressCompo_UnregisterClass(TWave *in_wave)
{
	TProgressCompoSkinContext *ctx;

	ctx = TWave_ProgressCompoSkinContext(in_wave);
	if (ctx){
		TWave_WndClass_UnregisterOverride(in_wave, &ctx->fProgressClass);
		slim_memory_free(ctx);
		TWave_SetProgressCompoSkinContext(in_wave, slim_nil);
	}
}

void
SkinProgressCompo_UpdateClassSkin(TWave *in_wave)
{
	TProgressCompoStyle *style;
	TProgressCompoSkinContext *ctx;

	ctx = TWave_ProgressCompoSkinContext(in_wave);
	style = TWave_ProgressCompo_ClassStyle(in_wave);
	ctx->fProgressClass.fClassStyle = skin_load_style(in_wave, WAVE_SKIN_PROGRESS, sizeof(TProgressCompoStyle), (slim_opaque)style);
}

