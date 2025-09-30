/*
	wave_skin_dialog.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwave.h>
#include <slim/wave/wvrsc.h>
#include <slim/wave/skin.h>
#ifdef WAVE_CONFIG_USE_RTL
#include <slim/basis/bidi.h>
#endif

/* macro */

/* type */
struct TDialogCompoSkinContext_ {
	TWndClass fDialogClass;
	TWndClassHandle fDialogClassHandle;
};
typedef struct TDialogCompoSkinContext_	TDialogCompoSkinContext;

/* variable */

/* function */
#define TWave_DialogCompoSkinContext(self)	((TDialogCompoSkinContext*)TWave_ClassContext((self), WAVE_CLASSCONTEXT_SKIN_DIALOG))
#define TWave_SetDialogCompoSkinContext(self, ctx)	TWave_SetClassContext((self), WAVE_CLASSCONTEXT_SKIN_DIALOG, (slim_opaque)(ctx))

/* class's window behavior function */
SLIM_PRIVATE slim_bool
TDialogCompo_HandleFramePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TDialogCompoSkinContext *ctx;
	TRect r;
	slim_int part;
	TString title;
	TDialogCompoSkin *skin;
	TDialogCompoStyle *style;
	slim_int id, skin_size, style_size;

	SLIM_ENTER(TDialogCompo_HandleFramePaint);

	ctx = TWave_DialogCompoSkinContext(TWnd_Wave(self));
	id = TWnd_SkinID(self);
	if (!skin_find(TWnd_Wave(self), id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&style, &style_size))
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fDialogClass, self, in_event);
	if (skin) {
		if (skin_size != sizeof(TDialogCompoSkin))
			return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fDialogClass, self, in_event);
	}
	if (skin == slim_nil)
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fDialogClass, self, in_event);

	part = SKIN_PART_NORMAL;
	if (TWave_FocusWnd(TWnd_Wave(self)) == self)
		part = SKIN_PART_FOCUSED;

	/* content background (even items background) */
	TWnd_FrameRectX(self, &r, self);
	TRect_Offset0(&r);
	skin_draw_part(in_g, &r, &skin->fBackground[part]);

	title = TWnd_Title(self);
	if (title) {
		TFontMetrics met;
		slim_char *s;
		slim_int slen, width, x, y;
#ifdef WAVE_CONFIG_USE_RTL
		TString bidi_text;
		slim_int bidi_flag;
#endif

		TGraphics_FontMetrics(in_g, TGraphics_Font(in_g), &met);
		TRect_Inset(&r, style->fBorder, style->fBorder);
		r.fHeight = met.fHeight + style->fTitleBorder * 2 + WAVE_EDGE_HEIGHT(style->fTextMargin);
		skin_draw_part(in_g, &r, &skin->fTitleBackground[part]);

		/* title */
		TRect_InsetEdgesA(&r, style->fTextMargin);
		if (TWave_ActiveWnd(TWnd_Wave(self)) == self)
			TGraphics_SetColor(in_g, style->fTitleTextColor[1]);
		else
			TGraphics_SetColor(in_g, style->fTitleTextColor[0]);
		s = TString_Lock(title);
		slen = slim_strlen(s);
#ifdef WAVE_CONFIG_USE_RTL
		bidi_flag = (TWnd_Flag(self) & WAVE_WNDFLAG_DIR_RTL) ? SLIM_BIDI_FLAG_RTL : SLIM_BIDI_FLAG_LTR;
		if (TWnd_Flag(self) & WAVE_WNDFLAG_DIR_OVERRIDE) {
			bidi_flag |= SLIM_BIDI_FLAG_OVERRIDE;
		}
		slim_bidi_make_display_text(s, slen, TWnd_Charset(self), bidi_flag, &bidi_text);
		if (bidi_text) {
			s = TString_Lock(bidi_text);
			slen = slim_strlen(s);
		}
#endif
		width = TGraphics_CharsWidth(in_g, TGraphics_Font(in_g), s, 0, slen);
		x = r.fWidth / 2 - width / 2 + r.fX;
		y = r.fHeight / 2 - met.fHeight / 2 + r.fY;
		TGraphics_SetClipRect(in_g, &r);
		TGraphics_DrawChars(in_g, s, 0, slen, x, y);
#ifdef WAVE_CONFIG_USE_RTL
		if (bidi_text) {
			TString_Unlock(bidi_text);
			TString_Delete(bidi_text);
		}
#endif
		TString_Unlock(title);
	}

	return slim_true;
}

SLIM_PRIVATE slim_bool
TDialogCompo_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TDialogCompoSkinContext *ctx;
	TRect r;
	slim_int part;
	TDialogCompoSkin *skin;
	TDialogCompoStyle *style;
	slim_int id, skin_size, style_size;

	SLIM_ENTER(TDialogCompo_HandlePaint);

	ctx = TWave_DialogCompoSkinContext(TWnd_Wave(self));
	id = TWnd_SkinID(self);
	if (!skin_find(TWnd_Wave(self), id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&style, &style_size))
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fDialogClass, self, in_event);
	if (skin) {
		if (skin_size != sizeof(TDialogCompoSkin))
			return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fDialogClass, self, in_event);
	}
	if (skin == slim_nil)
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fDialogClass, self, in_event);

	part = SKIN_PART_NORMAL;
	if (TWave_FocusWnd(TWnd_Wave(self)) == self)
		part = SKIN_PART_FOCUSED;

	/* content background (even items background) */
	TWnd_FrameRectX(self, &r, self);
	skin_draw_part(in_g, &r, &skin->fBackground[part]);

	return slim_true;
}

SLIM_PRIVATE slim_bool
TDialogCompo_HandleSkinChanged(TWnd self, TEvent *in_event)
{
	slim_int id, skin_size, style_size;
	TDialogCompoSkin *skin;
	TDialogCompoStyle *style;
	SLIM_ENTER(TDialogCompo_HandleSkinChanged);

	id = TWnd_SkinID(self);
	TWnd_AndFlag(self, ~WAVE_WNDFLAG_TRANSPARENT);
	if (skin_find(TWnd_Wave(self), id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&style, &style_size)) {
		if (skin) {
			if (skin_size != sizeof(TDialogCompoSkin))
				return slim_true;
			if (skin_part_check_transparent(skin->fBackground, 2) || skin_part_check_transparent(skin->fTitleBackground, 2))
				TWnd_OrFlag(self, WAVE_WNDFLAG_TRANSPARENT);
		}
		if (style && style_size == sizeof(TDialogCompoStyle))
			TDialogCompo_SetStyle(self, style);
	} else
		TDialogCompo_SetStyle(self, TWave_DialogCompo_ClassDefaultStyle(TWnd_Wave(self)));

	return slim_true;
}

SLIM_PRIVATE slim_bool
TDialogCompo_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TDialogCompo_WndBehaviorProc);

	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEPAINT, in_event, TDialogCompo_HandleFramePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TDialogCompo_HandlePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SKIN_CHANGED, in_event, TDialogCompo_HandleSkinChanged);
	default:
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &TWave_DialogCompoSkinContext(TWnd_Wave(self))->fDialogClass, self, in_event);
	}
}

/* API */
TWndClass *
SkinDialogCompo_RegisterClass(TWave *in_wave)
{
	TDialogCompoSkinContext *ctx;
	TWndClassHandle base, self;
	TDialogCompoStyle *style;

	SLIM_ENTER(SkinDialogCompo_RegisterClass);

	ctx = slim_memory_alloc(sizeof(TDialogCompoSkinContext));
	if (!ctx){
		return slim_nil;
	}
	base = TWave_DialogCompo_ClassHandle(in_wave);
	style = TWave_DialogCompo_ClassStyle(in_wave);
	self = TWave_WndClass_RegisterOverride(in_wave, &ctx->fDialogClass, base, TDialogCompo_WndBehaviorProc);
	ctx->fDialogClass.fClassStyle = skin_load_style(in_wave, WAVE_SKIN_DIALOG, sizeof(TDialogCompoStyle), (slim_opaque)style);
	TWave_WndClass_SetClassName(in_wave, self, SLIM_T("SkinDialog"));

	ctx->fDialogClassHandle = self;
	TWave_SetDialogCompoSkinContext(in_wave, ctx);

	return &ctx->fDialogClass;
}

void
SkinDialogCompo_UnregisterClass(TWave *in_wave)
{
	TDialogCompoSkinContext *ctx;

	ctx = TWave_DialogCompoSkinContext(in_wave);
	if (ctx){
		TWave_WndClass_UnregisterOverride(in_wave, &ctx->fDialogClass);
		slim_memory_free(ctx);
		TWave_SetDialogCompoSkinContext(in_wave, slim_nil);
	}
}

void
SkinDialogCompo_UpdateClassSkin(TWave *in_wave)
{
	TDialogCompoStyle *style;
	TDialogCompoSkinContext *ctx;

	ctx = TWave_DialogCompoSkinContext(in_wave);
	style = TWave_DialogCompo_ClassStyle(in_wave);
	ctx->fDialogClass.fClassStyle = skin_load_style(in_wave, WAVE_SKIN_DIALOG, sizeof(TDialogCompoStyle), (slim_opaque)style);
}

