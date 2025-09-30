/*
	wave_skin_choice.c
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

/* variable */
struct TChoiceCompoSkinContext_ {
	TWndClass fChoiceClass;
	TWndClassHandle fChoiceClassHandle;
};
typedef struct TChoiceCompoSkinContext_	TChoiceCompoSkinContext;

/* function */
#define TWave_ChoiceCompoSkinContext(self)	((TChoiceCompoSkinContext*)TWave_ClassContext((self), WAVE_CLASSCONTEXT_SKIN_CHOICE))
#define TWave_SetChoiceCompoSkinContext(self, ctx)	TWave_SetClassContext((self), WAVE_CLASSCONTEXT_SKIN_CHOICE, (slim_opaque)(ctx))

/* class's window behavior function */
SLIM_PRIVATE slim_bool
TChoiceCompo_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TChoiceCompoSkinContext *ctx;
	TChoiceCompoSkin *skin;
	TChoiceCompoStyle *style;
	TRect r;
	slim_int index, cindex;
	slim_bool focused;
	slim_int id, skin_size, style_size;

	SLIM_ENTER(TChoiceCompo_HandlePaint);

	ctx = TWave_ChoiceCompoSkinContext(TWnd_Wave(self));
	id = TWnd_SkinID(self);
	if (!skin_find(TWnd_Wave(self), id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&style, &style_size))
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fChoiceClass, self, in_event);
	if (skin) {
		if (skin_size != sizeof(TChoiceCompoSkin))
			return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fChoiceClass, self, in_event);
	}
	if (skin == slim_nil)
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fChoiceClass, self, in_event);

	TWnd_ContentRect(self, &r);
	focused = (TWave_FocusWnd(TWnd_Wave(self)) == self);

	index = TChoiceCompo_CurrentSelectedItemIndex(self);
	if (focused)
		skin_draw_part(in_g, &r, &skin->fFocusedItemBackground);
	else
		skin_draw_part(in_g, &r, &skin->fItemBackground);

	if (TWnd_IsEnabled(self)) {
		if (focused)
			cindex = 1;
		else
			cindex = 0;
	} else
		cindex = 2;

	/* selected item */
	if (index >= 0) {
		slim_char *s;
		TString text;
#ifdef WAVE_CONFIG_USE_RTL
		TString bidi_text;
		slim_int bidi_flag;
		slim_int len;
#endif

		text = TChoiceCompo_ItemText(self, index);
		if (text != slim_nil) {
			s = TString_Lock(text);
#ifdef WAVE_CONFIG_USE_RTL
			len = slim_strlen(s);
			bidi_flag = (TWnd_Flag(self) & WAVE_WNDFLAG_DIR_RTL) ? SLIM_BIDI_FLAG_RTL : SLIM_BIDI_FLAG_LTR;
			if (TWnd_Flag(self) & WAVE_WNDFLAG_DIR_OVERRIDE) {
				bidi_flag |= SLIM_BIDI_FLAG_OVERRIDE;
			}
			slim_bidi_make_display_text(s, len, TWnd_Charset(self), bidi_flag, &bidi_text);
			if (bidi_text) {
				s = TString_Lock(bidi_text);
				len = slim_strlen(s);
			}
#endif
			TGraphics_SetColor(in_g, style->fTextColor[cindex]);
#ifdef WAVE_CONFIG_USE_RTL
			if (TWnd_Flag(self) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT) {
				slim_int x;
				slim_int text_width;

				text_width = TGraphics_CharsWidth(in_g, TGraphics_Font(in_g), s, 0, len);
				TRect_InsetEdgesA(&r, style->fTextMargin);
				x = r.fX + r.fWidth - text_width;
				TGraphics_DrawChars(in_g, s, 0, len,
						x, style->fTextMargin[SLIM_EDGE_TOP]);
			} else {
				TGraphics_DrawChars(in_g, s, 0, len,
						style->fTextMargin[SLIM_EDGE_LEFT], style->fTextMargin[SLIM_EDGE_TOP]);
#else
			TGraphics_DrawChars(in_g, s, 0, slim_strlen(s),
					style->fTextMargin[SLIM_EDGE_LEFT], style->fTextMargin[SLIM_EDGE_TOP]);
#endif
#ifdef WAVE_CONFIG_USE_RTL
			}
			if (bidi_text) {
				TString_Unlock(bidi_text);
				TString_Delete(bidi_text);
			}
#endif
			TString_Unlock(text);
		}
	}
	return slim_true;
}

SLIM_PRIVATE slim_bool
TChoiceCompo_HandleFramePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TChoiceCompoSkinContext *ctx;
	TChoiceCompoSkin *skin;
	TChoiceCompoStyle *style;
	TRect r;
	TRect fr;
	slim_int part, state, button_width;
	slim_int id, skin_size, style_size;

	SLIM_ENTER(TChoiceCompo_HandleFramePaint);

	ctx = TWave_ChoiceCompoSkinContext(TWnd_Wave(self));
	id = TWnd_SkinID(self);
	if (!skin_find(TWnd_Wave(self), id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&style, &style_size))
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fChoiceClass, self, in_event);
	if (skin) {
		if (skin_size != sizeof(TChoiceCompoSkin))
			return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fChoiceClass, self, in_event);
	}
	if (skin == slim_nil)
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fChoiceClass, self, in_event);

	/* content background (even items background) */
	button_width = style->fButtonWidth;
	if (button_width == 0)
		button_width = TWnd_Style(self)->fScroll.fScrollSize;
	TWnd_FrameRectX(self, &fr, self);
	TRect_SetRect(&r, &fr);
	TRect_Offset0(&r);
	part = SKIN_PART_NORMAL;
	if (!TWnd_IsEnabled(self))
		part = SKIN_PART_DISABLED;
	else {
		state = TChoiceCompo_State(self);
		if (state & WAVE_CHOICECOMPO_HIGHLIGHT)
			part = SKIN_PART_HIT;
		else if (state & WAVE_CHOICECOMPO_FOCUSED)
			part = SKIN_PART_FOCUSED;
	}

#ifdef WAVE_CONFIG_USE_RTL
	if (TWnd_Flag(self) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT) {
		r.fX += button_width;
	}
#endif
	r.fWidth -= button_width;
	skin_draw_part(in_g, &r, &skin->fBackground[part]);

	/* dropdown button (the style is the same as scrollbar.) */
	TRect_SetRect(&r, &fr);
	TRect_Offset0(&r);
	if (button_width > 0) {
#ifdef WAVE_CONFIG_USE_RTL
		if (!(TWnd_Flag(self) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT))
#endif
		r.fX = r.fX + r.fWidth - button_width;
		r.fWidth = button_width;

		skin_draw_part(in_g, &r, &skin->fDropDown[part]);
	}
	return slim_true;

}

SLIM_PRIVATE slim_bool
TChoiceCompo_HandleSkinChanged(TWnd self, TEvent *in_event)
{
	slim_int id, skin_size, style_size;
	TChoiceCompoSkin *skin;
	TChoiceCompoStyle *style;
	SLIM_ENTER(TChoiceCompo_HandleSkinChanged);

	id = TWnd_SkinID(self);
	TWnd_SetSkinID(TChoiceCompo_DropDownList(self), id);
	TWnd_AndFlag(self, ~WAVE_WNDFLAG_TRANSPARENT);
	if (skin_find(TWnd_Wave(self), id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&style, &style_size)) {
		if (skin) {
			if (skin_size != sizeof(TChoiceCompoSkin))
				return slim_true;
			if (skin_part_check_transparent(skin->fBackground, SKIN_PARTS))
				TWnd_OrFlag(self, WAVE_WNDFLAG_TRANSPARENT);
		}
		if (style && style_size == sizeof(TChoiceCompoStyle))
			TChoiceCompo_SetStyle(self, style);
	} else
		TChoiceCompo_SetStyle(self, TWave_ChoiceCompo_ClassDefaultStyle(TWnd_Wave(self)));

	return slim_true;
}

SLIM_PRIVATE slim_bool
TChoiceCompo_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TChoiceCompo_WndBehaviorProc);

	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TChoiceCompo_HandlePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEPAINT, in_event, TChoiceCompo_HandleFramePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SKIN_CHANGED, in_event, TChoiceCompo_HandleSkinChanged);
	default:
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &TWave_ChoiceCompoSkinContext(TWnd_Wave(self))->fChoiceClass, self, in_event);
	}
}

/* API */
TWndClass *
SkinChoiceCompo_RegisterClass(TWave *in_wave)
{
	TChoiceCompoSkinContext *ctx;
	TWndClassHandle base, self;
	TChoiceCompoStyle *style;
	TChoiceCompoMode *mode;

	SLIM_ENTER(SkinChoiceCompo_RegisterClass);

	ctx = slim_memory_alloc(sizeof(TChoiceCompoSkinContext));
	if (!ctx){
		return slim_nil;
	}

	base = TWave_ChoiceCompo_ClassHandle(in_wave);
	style = TWave_ChoiceCompo_ClassStyle(in_wave);
	mode = TWave_ChoiceCompo_ClassMode(in_wave);
	self = TWave_WndClass_RegisterOverride(in_wave, &ctx->fChoiceClass, base, TChoiceCompo_WndBehaviorProc);
	ctx->fChoiceClass.fClassStyle = skin_load_style(in_wave, WAVE_SKIN_CHOICE, sizeof(TChoiceCompoStyle), (slim_opaque)style);
	ctx->fChoiceClass.fClassMode = (slim_opaque)mode;
	TWave_WndClass_SetClassName(in_wave, self, SLIM_T("SkinChoice"));

	ctx->fChoiceClassHandle = self;
	TWave_SetChoiceCompoSkinContext(in_wave, ctx);

	return &ctx->fChoiceClass;
}

void
SkinChoiceCompo_UnregisterClass(TWave *in_wave)
{
	TChoiceCompoSkinContext *ctx;

	ctx = TWave_ChoiceCompoSkinContext(in_wave);
	if (ctx){
		TWave_WndClass_UnregisterOverride(in_wave, &ctx->fChoiceClass);
		slim_memory_free(ctx);
		TWave_SetChoiceCompoSkinContext(in_wave, slim_nil);
	}
}

void
SkinChoiceCompo_UpdateClassSkin(TWave *in_wave)
{
	TChoiceCompoSkinContext *ctx;
	TChoiceCompoStyle *style;

	ctx = TWave_ChoiceCompoSkinContext(in_wave);
	style = TWave_ChoiceCompo_ClassStyle(in_wave);
	ctx->fChoiceClass.fClassStyle = skin_load_style(in_wave, WAVE_SKIN_CHOICE, sizeof(TChoiceCompoStyle), (slim_opaque)style);
}


