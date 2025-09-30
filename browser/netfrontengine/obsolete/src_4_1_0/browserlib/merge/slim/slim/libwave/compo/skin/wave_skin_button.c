/*
	wave_skin_button.c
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
struct TButtonCompoSkinContext_ {
	TWndClass	fPushClass;
	TWndClassHandle fPushClassHandle;
	TWndClass	fCheckboxClass;
	TWndClassHandle fCheckboxClassHandle;
	TWndClass	fRadioClass;
	TWndClassHandle fRadioClassHandle;
};
typedef struct TButtonCompoSkinContext_	TButtonCompoSkinContext;

/* variable */

/* function */
#define TWave_ButtonCompoSkinContext(self)	((TButtonCompoSkinContext*)TWave_ClassContext((self), WAVE_CLASSCONTEXT_SKIN_BUTTON))
#define TWave_SetButtonCompoSkinContext(self, ctx)	TWave_SetClassContext((self), WAVE_CLASSCONTEXT_SKIN_BUTTON, (slim_opaque)(ctx))


/* class's window behavior function */
SLIM_PRIVATE slim_bool
TPush_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	slim_int id, skin_size, style_size;
	TPushSkin *skin;
	TButtonCompoStyle *style;
	TRect r;
	TString title;
	slim_int part;
	TButtonCompoSkinContext *ctx;

	SLIM_ENTER(TPush_HandlePaint);


	ctx = TWave_ButtonCompoSkinContext(TWnd_Wave(self));
	id = TWnd_SkinID(self);
	if (!skin_find(TWnd_Wave(self), id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&style, &style_size))
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fPushClass, self, in_event);
	if (skin) {
		if (skin_size != sizeof(TPushSkin))
			return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fPushClass, self, in_event);
	}
	if (skin == slim_nil)
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fPushClass, self, in_event);

	TWnd_ContentRectX(self, &r, self);

	part = SKIN_PART_NORMAL;
	if (TWnd_IsEnabled(self)) {
		slim_int state = TButtonCompo_State(self);
		if (state & WAVE_BUTTONCOMPO_STATE_HIGHLIGHT)
			part = SKIN_PART_HIT;
		else if (state & WAVE_BUTTONCOMPO_STATE_FOCUSED)
			part = SKIN_PART_FOCUSED;
	} else
		part = SKIN_PART_DISABLED;

	skin_draw_part(in_g, &r, &skin->fPush[part]);

	/* content (window title, enabed condition and highlight condition) */
	TRect_InsetEdgesA(&r, style->fTextMargin);
	title = TWnd_Title(self);
	if (title != slim_nil) {
		slim_char *s;
		slim_int len, width, x, y, color;
		TFontMetrics met;
#ifdef WAVE_CONFIG_USE_RTL
		TString bidi_text;
		slim_int bidi_flag;
#endif

		TGraphics_SetClipRect(in_g, &r);
		s = TString_Lock(title);
		len = slim_strlen(s);
#ifdef WAVE_CONFIG_USE_RTL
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
		width = TGraphics_CharsWidth(in_g, TGraphics_Font(in_g), s, 0, len);
		TGraphics_FontMetrics(in_g, TGraphics_Font(in_g), &met);
		x = (r.fWidth - width) / 2 + r.fX;
		y = (r.fHeight - met.fHeight) / 2 + r.fY;
		if (TWnd_IsEnabled(self)) {
			if (TWave_FocusWnd(TWnd_Wave(self)) == self)
				color = style->fTextColor[1];
			else
				color = style->fTextColor[0];
		} else {
			TGraphics_SetColor(in_g, style->fDisabledTextColor[0]);
			TGraphics_DrawChars(in_g, s, 0, len, x + 1, y + 1);
			color = style->fDisabledTextColor[1];
		}
		TGraphics_SetColor(in_g, color);
		TGraphics_DrawChars(in_g, s, 0, len, x, y);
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
TPush_HandleSkinChanged(TWnd self, TEvent *in_event)
{
	slim_int id, skin_size, style_size;
	TPushSkin *skin;
	TButtonCompoStyle *style;
	SLIM_ENTER(TPush_HandleSkinChanged);

	id = TWnd_SkinID(self);
	TWnd_AndFlag(self, ~WAVE_WNDFLAG_TRANSPARENT);
	if (skin_find(TWnd_Wave(self), id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&style, &style_size)) {
		if (skin) {
			if (skin_size != sizeof(TPushSkin))
				return slim_true;
			if (skin_part_check_transparent(skin->fPush, SKIN_PARTS))
				TWnd_OrFlag(self, WAVE_WNDFLAG_TRANSPARENT);
		}
		if (style && style_size == sizeof(TButtonCompoStyle))
			TButtonCompo_SetStyle(self, style);
	} else
		TButtonCompo_SetStyle(self, TWave_ButtonCompo_ClassDefaultStyle(TWnd_Wave(self), WAVE_BUTTONCOMPO_TYPE_PUSH));

	return slim_true;
}

SLIM_PRIVATE slim_bool
TPush_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TPush_WndBehaviorProc);

	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TPush_HandlePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SKIN_CHANGED, in_event, TPush_HandleSkinChanged);
	default:
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &TWave_ButtonCompoSkinContext(TWnd_Wave(self))->fPushClass, self, in_event);
	}
}

SLIM_PRIVATE slim_bool
TCheckbox_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	slim_int id, skin_size, style_size;
	TCheckboxSkin *skin;
	TButtonCompoStyle *style;
	TRect r;
	TString title;
	slim_int part;
	TFontMetrics met;
	TSkinPart *surface;
	TButtonCompoSkinContext *ctx;
	TWWWPixelMap *pixmap;
	slim_int check_width;
	slim_int check_height;

	SLIM_ENTER(TCheckbox_HandlePaint);

	ctx = TWave_ButtonCompoSkinContext(TWnd_Wave(self));
	id = TWnd_SkinID(self);
	if (!skin_find(TWnd_Wave(self), id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&style, &style_size))
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fCheckboxClass, self, in_event);
	if (skin) {
		if (skin_size != sizeof(TCheckboxSkin))
			return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fCheckboxClass, self, in_event);
	}
	if (skin == slim_nil)
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fCheckboxClass, self, in_event);

	TGraphics_FontMetrics(in_g, TGraphics_Font(in_g), &met);
	part = SKIN_PART_NORMAL;
	if (TWnd_IsEnabled(self)) {
		slim_int state = TButtonCompo_State(self);
		if (state & WAVE_BUTTONCOMPO_STATE_HIGHLIGHT)
			part = SKIN_PART_HIT;
		else if (state & WAVE_BUTTONCOMPO_STATE_FOCUSED)
			part = SKIN_PART_FOCUSED;
	} else
		part = SKIN_PART_DISABLED;

	TWnd_ContentRectX(self, &r, self);
	skin_draw_part(in_g, &r, &skin->fBackground[part]);

	TRect_InsetEdgesA(&r, style->fMargin);
	surface = &skin->fSurface[part];

	if (surface->fX0 == 0 && surface->fX1 == 0 && surface->fY0 == 0 && surface->fY1 == 0) {
		pixmap = (TWWWPixelMap *)slim_handle_locate(surface->fPixelMap);
		check_width = pixmap->fWidth;
		check_height = pixmap->fHeight;
		slim_handle_unlocate(surface->fPixelMap);
	} else {
		check_width = check_height = met.fHeight;
	}

#ifdef WAVE_CONFIG_USE_RTL
	if (TWnd_Flag(self) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT) {
		/* right side */
		r.fX += r.fWidth - check_width;
	}
#endif
	if (surface->fX0 == 0 && surface->fX1 == 0 &&
		surface->fY0 == 0 && surface->fY1 == 0){
		/* no streatch blt. adjust centering */
		r.fWidth = check_width;
	}else{
		r.fY += (r.fHeight - check_height) / 2;
		r.fWidth = r.fHeight = check_width;
	}
	skin_draw_part(in_g, &r, surface);
	if (TButtonCompo_State(self) & WAVE_BUTTONCOMPO_STATE_CHECKED)
		skin_draw_part(in_g, &r, &skin->fCheck[part]);

	/* content (window title, enabed condition and highlight condition) */
	TWnd_ContentRectX(self, &r, self);
	TRect_InsetEdgesA(&r, style->fMargin);
#ifdef WAVE_CONFIG_USE_RTL
	if (!(TWnd_Flag(self) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT))
#endif
	r.fX += check_width;
	r.fWidth -= check_width;
	TRect_InsetEdgesA(&r, style->fTextMargin);
	title = TWnd_Title(self);
	if (title != slim_nil) {
		slim_char *s;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
#ifdef WAVE_CONFIG_USE_RTL
		slim_int len, width, x, y, color;
#else
		slim_int len, x, y, color;
#endif
#else
		slim_int len, width, x, y, color;
#endif

#ifdef WAVE_CONFIG_USE_RTL
		TString bidi_text;
		slim_int bidi_flag;
#endif

		TGraphics_SetClipRect(in_g, &r);
		s = TString_Lock(title);
		len = slim_strlen(s);
#ifdef WAVE_CONFIG_USE_RTL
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

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
#ifdef WAVE_CONFIG_USE_RTL
		width = TGraphics_CharsWidth(in_g, TGraphics_Font(in_g), s, 0, len);
#else
		TGraphics_CharsWidth(in_g, TGraphics_Font(in_g), s, 0, len);
#endif
#else
		width = TGraphics_CharsWidth(in_g, TGraphics_Font(in_g), s, 0, len);
#endif

#ifdef WAVE_CONFIG_USE_RTL
		if (TWnd_Flag(self) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT) {
			x = r.fX + r.fWidth - width;
		} else
#endif
		x = r.fX;
		y = (r.fHeight - met.fHeight) / 2 + r.fY;
		if (TWnd_IsEnabled(self)) {
			if (TWave_FocusWnd(TWnd_Wave(self)) == self)
				color = style->fTextColor[1];
			else
				color = style->fTextColor[0];
		} else {
			TGraphics_SetColor(in_g, style->fDisabledTextColor[0]);
			TGraphics_DrawChars(in_g, s, 0, len, x + 1, y + 1);
			color = style->fDisabledTextColor[1];
		}
		TGraphics_SetColor(in_g, color);
		TGraphics_DrawChars(in_g, s, 0, len, x, y);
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
TCheckbox_HandleSkinChanged(TWnd self, TEvent *in_event)
{
	slim_int id, skin_size, style_size;
	TCheckboxSkin *skin;
	TButtonCompoStyle *style;
	SLIM_ENTER(TCheckbox_HandleSkinChanged);

	id = TWnd_SkinID(self);
	if (skin_find(TWnd_Wave(self), id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&style, &style_size)) {
		if (skin) {
			if (skin_size != sizeof(TCheckboxSkin))
				return slim_true;
			if (skin_part_check_transparent(skin->fBackground, SKIN_PARTS))
				TWnd_OrFlag(self, WAVE_WNDFLAG_TRANSPARENT);
		}
		if (style && style_size == sizeof(TButtonCompoStyle))
			TButtonCompo_SetStyle(self, style);
	} else
		TButtonCompo_SetStyle(self, TWave_ButtonCompo_ClassDefaultStyle(TWnd_Wave(self), WAVE_BUTTONCOMPO_TYPE_CHECKBOX));

	return slim_true;
}

SLIM_PRIVATE slim_bool
TCheckbox_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TCheckbox_WndBehaviorProc);

	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TCheckbox_HandlePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SKIN_CHANGED, in_event, TCheckbox_HandleSkinChanged);
	default:
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &TWave_ButtonCompoSkinContext(TWnd_Wave(self))->fCheckboxClass, self, in_event);
	}
}

SLIM_PRIVATE slim_bool
TRadio_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	slim_int id, skin_size, style_size;
	TRadioSkin *skin;
	TButtonCompoStyle *style;
	TRect r;
	TString title;
	slim_int part;
	TFontMetrics met;
	TSkinPart *surface;
	TButtonCompoSkinContext *ctx;
	TWWWPixelMap *pixmap;
	slim_int radio_width;
	slim_int radio_height;

	SLIM_ENTER(TRadio_HandlePaint);

	ctx = TWave_ButtonCompoSkinContext(TWnd_Wave(self));
	id = TWnd_SkinID(self);
	if (!skin_find(TWnd_Wave(self), id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&style, &style_size))
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fRadioClass, self, in_event);
	if (skin) {
		if (skin_size != sizeof(TRadioSkin))
			return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fRadioClass, self, in_event);
	}
	if (skin == slim_nil)
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fRadioClass, self, in_event);

	TGraphics_FontMetrics(in_g, TGraphics_Font(in_g), &met);

	part = SKIN_PART_NORMAL;
	if (TWnd_IsEnabled(self)) {
		slim_int state = TButtonCompo_State(self);
		if (state & WAVE_BUTTONCOMPO_STATE_HIGHLIGHT)
			part = SKIN_PART_HIT;
		else if (state & WAVE_BUTTONCOMPO_STATE_FOCUSED)
			part = SKIN_PART_FOCUSED;
	} else
		part = SKIN_PART_DISABLED;

	TWnd_ContentRectX(self, &r, self);
	skin_draw_part(in_g, &r, &skin->fBackground[part]);

	TRect_InsetEdgesA(&r, style->fMargin);
	surface = &skin->fSurface[part];
	if (surface->fX0 == 0 && surface->fX1 == 0 && surface->fY0 == 0 && surface->fY1 == 0) {
		pixmap = (TWWWPixelMap *)slim_handle_locate(surface->fPixelMap);
		radio_width = pixmap->fWidth;
		radio_height = pixmap->fHeight;
		slim_handle_unlocate(surface->fPixelMap);
	} else {
		radio_width = radio_height = met.fHeight;
	}

#ifdef WAVE_CONFIG_USE_RTL
	if (TWnd_Flag(self) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT) {
		/* right side */
		r.fX += r.fWidth - radio_width;
	}
#endif
	if (surface->fX0 == 0 && surface->fX1 == 0 &&
		surface->fY0 == 0 && surface->fY1 == 0){
		/* no streatch blt. adjust centering */
		r.fWidth = radio_width;
	}else{
		r.fY += (r.fHeight - radio_height) / 2;
		r.fWidth = r.fHeight = radio_width;
	}
	skin_draw_part(in_g, &r, surface);
	if (TButtonCompo_State(self) & WAVE_BUTTONCOMPO_STATE_CHECKED)
		skin_draw_part(in_g, &r, &skin->fCheck[part]);

	/* content (window title, enabed condition and highlight condition) */
	TWnd_ContentRectX(self, &r, self);
	TRect_InsetEdgesA(&r, style->fMargin);
#ifdef WAVE_CONFIG_USE_RTL
	if (!(TWnd_Flag(self) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT))
#endif
	r.fX += radio_width;
	r.fWidth -= radio_width;
	TRect_InsetEdgesA(&r, style->fTextMargin);
	title = TWnd_Title(self);
	if (title != slim_nil) {
		slim_char *s;
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
#ifdef WAVE_CONFIG_USE_RTL
		slim_int len, width, x, y, color;
#else
		slim_int len, x, y, color;
#endif
#else
		slim_int len, width, x, y, color;
#endif

#ifdef WAVE_CONFIG_USE_RTL
		TString bidi_text;
		slim_int bidi_flag;
#endif

		TGraphics_SetClipRect(in_g, &r);
		s = TString_Lock(title);
		len = slim_strlen(s);
#ifdef WAVE_CONFIG_USE_RTL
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

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
#ifdef WAVE_CONFIG_USE_RTL
		width = TGraphics_CharsWidth(in_g, TGraphics_Font(in_g), s, 0, len);
#else
		TGraphics_CharsWidth(in_g, TGraphics_Font(in_g), s, 0, len);
#endif
#else
		width = TGraphics_CharsWidth(in_g, TGraphics_Font(in_g), s, 0, len);
#endif

#ifdef WAVE_CONFIG_USE_RTL
		if (TWnd_Flag(self) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT) {
			x = r.fX + r.fWidth - width;
		} else
#endif
		x = r.fX;
		y = (r.fHeight - met.fHeight) / 2 + r.fY;
		if (TWnd_IsEnabled(self)) {
			if (TWave_FocusWnd(TWnd_Wave(self)) == self)
				color = style->fTextColor[1];
			else
				color = style->fTextColor[0];
		} else {
			TGraphics_SetColor(in_g, style->fDisabledTextColor[0]);
			TGraphics_DrawChars(in_g, s, 0, len, x + 1, y + 1);
			color = style->fDisabledTextColor[1];
		}
		TGraphics_SetColor(in_g, color);
		TGraphics_DrawChars(in_g, s, 0, len, x, y);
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
TRadio_HandleSkinChanged(TWnd self, TEvent *in_event)
{
	slim_int id, skin_size, style_size;
	TRadioSkin *skin;
	TButtonCompoStyle *style;
	SLIM_ENTER(TRadio_HandleSkinChanged);

	id = TWnd_SkinID(self);
	if (skin_find(TWnd_Wave(self), id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&style, &style_size)) {
		if (skin) {
			if (skin_size != sizeof(TRadioSkin))
				return slim_true;
			if (skin_part_check_transparent(skin->fBackground, SKIN_PARTS))
				TWnd_OrFlag(self, WAVE_WNDFLAG_TRANSPARENT);
		}
		if (style && style_size == sizeof(TButtonCompoStyle))
			TButtonCompo_SetStyle(self, style);
	} else
		TButtonCompo_SetStyle(self, TWave_ButtonCompo_ClassDefaultStyle(TWnd_Wave(self), WAVE_BUTTONCOMPO_TYPE_RADIO));

	return slim_true;
}

SLIM_PRIVATE slim_bool
TRadio_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TRadio_WndBehaviorProc);

	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TRadio_HandlePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SKIN_CHANGED, in_event, TRadio_HandleSkinChanged);
	default:
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &TWave_ButtonCompoSkinContext(TWnd_Wave(self))->fRadioClass, self, in_event);
	}
}


/* API */
TWndClass *
SkinButtonCompo_RegisterClass(TWave *in_wave)
{
	TWndClassHandle base, self;
	TButtonCompoStyle *style;
	TButtonCompoSkinContext *ctx;

	SLIM_ENTER(SkinButtonCompo_RegisterClass);

	ctx = (TButtonCompoSkinContext*)slim_memory_alloc(sizeof(TButtonCompoSkinContext));
	if (!ctx){
		return slim_nil;
	}

	base = TWave_ButtonCompo_ClassHandle(in_wave, WAVE_BUTTONCOMPO_TYPE_PUSH);
	style = TWave_ButtonCompo_ClassStyle(in_wave, WAVE_BUTTONCOMPO_TYPE_PUSH);
	self = TWave_WndClass_RegisterOverride(in_wave, &ctx->fPushClass, base, TPush_WndBehaviorProc);
	TWave_WndClass_SetClassName(in_wave, self, SLIM_T("SkinPush"));
	ctx->fPushClass.fClassStyle = skin_load_style(in_wave, WAVE_SKIN_PUSH, sizeof(TButtonCompoStyle), (slim_opaque)style);
	ctx->fPushClassHandle = self;
	
	base = TWave_ButtonCompo_ClassHandle(in_wave, WAVE_BUTTONCOMPO_TYPE_CHECKBOX);
	style = TWave_ButtonCompo_ClassStyle(in_wave, WAVE_BUTTONCOMPO_TYPE_CHECKBOX);
	self = TWave_WndClass_RegisterOverride(in_wave, &ctx->fCheckboxClass, base, TCheckbox_WndBehaviorProc);
	TWave_WndClass_SetClassName(in_wave, self, SLIM_T("SkinCheckbox"));
	ctx->fCheckboxClass.fClassStyle = skin_load_style(in_wave, WAVE_SKIN_CHECKBOX, sizeof(TButtonCompoStyle), (slim_opaque)style);
	ctx->fCheckboxClassHandle = self;
	
	base = TWave_ButtonCompo_ClassHandle(in_wave, WAVE_BUTTONCOMPO_TYPE_RADIO);
	style = TWave_ButtonCompo_ClassStyle(in_wave, WAVE_BUTTONCOMPO_TYPE_RADIO);
	self = TWave_WndClass_RegisterOverride(in_wave, &ctx->fRadioClass, base, TRadio_WndBehaviorProc);
	TWave_WndClass_SetClassName(in_wave, self, SLIM_T("SkinRadio"));
	ctx->fRadioClass.fClassStyle = skin_load_style(in_wave, WAVE_SKIN_RADIO, sizeof(TButtonCompoStyle), (slim_opaque)style);
	ctx->fRadioClassHandle = self;

	TWave_SetButtonCompoSkinContext(in_wave, ctx);

	return &ctx->fPushClass;
}

void
SkinButtonCompo_UnregisterClass(TWave *in_wave)
{
	TButtonCompoSkinContext *ctx;

	ctx = TWave_ButtonCompoSkinContext(in_wave);
	if (ctx){
		TWave_WndClass_UnregisterOverride(in_wave, &ctx->fRadioClass);
		TWave_WndClass_UnregisterOverride(in_wave, &ctx->fCheckboxClass);
		TWave_WndClass_UnregisterOverride(in_wave, &ctx->fPushClass);
		slim_memory_free(ctx);
		TWave_SetButtonCompoSkinContext(in_wave, slim_nil);
	}
}

void
SkinButtonCompo_UpdateClassSkin(TWave *in_wave)
{
	TButtonCompoStyle *style;
	TButtonCompoSkinContext *ctx;

	ctx = TWave_ButtonCompoSkinContext(in_wave);
	style = TWave_ButtonCompo_ClassStyle(in_wave, WAVE_BUTTONCOMPO_TYPE_PUSH);
	ctx->fPushClass.fClassStyle = skin_load_style(in_wave, WAVE_SKIN_PUSH, sizeof(TButtonCompoStyle), (slim_opaque)style);
	style = TWave_ButtonCompo_ClassStyle(in_wave, WAVE_BUTTONCOMPO_TYPE_CHECKBOX);
	ctx->fCheckboxClass.fClassStyle = skin_load_style(in_wave, WAVE_SKIN_CHECKBOX, sizeof(TButtonCompoStyle), (slim_opaque)style);
	style = TWave_ButtonCompo_ClassStyle(in_wave, WAVE_BUTTONCOMPO_TYPE_RADIO);
	ctx->fRadioClass.fClassStyle = skin_load_style(in_wave, WAVE_SKIN_RADIO, sizeof(TButtonCompoStyle), (slim_opaque)style);
}

