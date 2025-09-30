/*
	wave_skin_label.c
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
struct TLabelCompoSkinContext_ {
	TWndClass fLabelClass;
	TWndClassHandle fLabelClassHandle;
};
typedef struct TLabelCompoSkinContext_	TLabelCompoSkinContext;

/* variable */

/* function */
#define TWave_LabelCompoSkinContext(self)	((TLabelCompoSkinContext*)TWave_ClassContext((self), WAVE_CLASSCONTEXT_SKIN_LABEL))
#define TWave_SetLabelCompoSkinContext(self, ctx)	TWave_SetClassContext((self), WAVE_CLASSCONTEXT_SKIN_LABEL, (slim_opaque)(ctx))

/* class's window behavior function */
static slim_bool
TLabelCompo_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TLabelCompoSkinContext *ctx;
	slim_int x, y, width;
	TRect r;
	TFont font;
	TFontMetrics met;
	TString title;
	slim_split_ss ss[2];
	TLabelCompoSkin *skin;
	TLabelCompoStyle *style;
	TLabelCompoMode *mode;
	slim_int id, skin_size, style_size;

	SLIM_ENTER(TLabelCompo_HandlePaint);


	ctx = TWave_LabelCompoSkinContext(TWnd_Wave(self));
	id = TWnd_SkinID(self);
	if (!skin_find(TWnd_Wave(self), id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&style, &style_size))
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fLabelClass, self, in_event);
	if (skin) {
		if (skin_size != sizeof(TLabelCompoSkin))
			return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fLabelClass, self, in_event);
	}
	if (skin == slim_nil)
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fLabelClass, self, in_event);

	mode = TLabelCompo_Mode(self);
	style = TLabelCompo_Style(self);
	TWnd_ContentRect(self, &r);

	skin_draw_part(in_g, &r, &skin->fBackground);

	TRect_InsetEdgesA(&r, style->fTextMargin);
	font = TGraphics_Font(in_g);

	title = TWnd_Title(self);
	if (title != slim_nil) {
#ifdef WAVE_CONFIG_USE_RTL
		TString bidi_text;
		slim_int bidi_flag;
		slim_int charset;

		bidi_flag = (TWnd_Flag(self) & WAVE_WNDFLAG_DIR_RTL) ? SLIM_BIDI_FLAG_RTL : SLIM_BIDI_FLAG_LTR;
		if (TWnd_Flag(self) & WAVE_WNDFLAG_DIR_OVERRIDE) {
			bidi_flag |= SLIM_BIDI_FLAG_OVERRIDE;
		}
		charset = TWnd_Charset(self);
#endif

		TGraphics_FontMetrics(in_g, font, &met);
		ss[0].s = TString_Lock(title);
		ss[0].len = slim_strlen(ss[0].s);

		y = r.fY;
		if (mode->fVAlign == WAVE_LABELCOMPO_VALIGN_MIDDLE
			|| mode->fVAlign == WAVE_LABELCOMPO_VALIGN_BOTTOM) {
			/* adjust vertical align */
			slim_char *save;
			slim_int lines, savelen;

			save = ss[0].s;
			savelen = ss[0].len;
			lines = 0;
			while (slim_splboth_char(ss, SLIM_C('\n')))
				lines++;
			if (ss[1].len)
				lines++;

			if (mode->fVAlign == WAVE_LABELCOMPO_VALIGN_MIDDLE)
				y += (r.fHeight - met.fHeight * lines) / 2;
			else if (mode->fVAlign == WAVE_LABELCOMPO_VALIGN_BOTTOM)
				y += r.fHeight - met.fHeight * lines;
			SLIM_SPLIT_SS_SET(ss[0], save, savelen);
		}
		while (ss[0].len != 0) {
			slim_splboth_char(ss, SLIM_C('\n'));
			/* adjust horizontal align */
#ifdef WAVE_CONFIG_USE_RTL
			slim_bidi_make_display_text(ss[1].s, ss[1].len, charset, bidi_flag, &bidi_text);
			if (bidi_text) {
				ss[1].s = TString_Lock(bidi_text);
				ss[1].len = slim_strlen(ss[1].s);
			}
#endif
			width = TGraphics_CharsWidth(in_g, font, ss[1].s, 0, ss[1].len);
			x = r.fX;
#ifdef WAVE_CONFIG_USE_RTL
			if (TWnd_Flag(self) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT) {
				x += r.fWidth - width;
			} else {
#endif
				switch (mode->fHAlign) {
				case WAVE_LABELCOMPO_HALIGN_LEFT:
					break;
				case WAVE_LABELCOMPO_HALIGN_CENTER:
					x += (r.fWidth - width) / 2;
					break;
				case WAVE_LABELCOMPO_HALIGN_RIGHT:
					x += r.fWidth - width;
					break;
				default:
					SLIM_ASSERT(slim_false);
					break;
				}
#ifdef WAVE_CONFIG_USE_RTL
			}
#endif
			/* draw title string */
			TGraphics_SetColor(in_g, style->fTextColor);
			TGraphics_DrawChars(in_g, ss[1].s, 0, ss[1].len, x, y);
			y += met.fHeight;
#ifdef WAVE_CONFIG_USE_RTL
			if (bidi_text) {
				TString_Unlock(bidi_text);
				TString_Delete(bidi_text);
			}
#endif
		}
		TString_Unlock(title);
	}
	return slim_true;
}


SLIM_PRIVATE slim_bool
TLabelCompo_HandleSkinChanged(TWnd self, TEvent *in_event)
{
	slim_int id, skin_size, style_size;
	TLabelCompoSkin *skin;
	TLabelCompoStyle *style;
	SLIM_ENTER(TLabelCompo_HandleSkinChanged);

	id = TWnd_SkinID(self);
	if (skin_find(TWnd_Wave(self), id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&style, &style_size)) {
		if (skin) {
			if (skin_size != sizeof(TLabelCompoSkin))
				return slim_true;
			if (skin_part_check_transparent(&skin->fBackground, 0)){
				TWnd_OrFlag(self, WAVE_WNDFLAG_TRANSPARENT);
			}else{
				TWnd_AndFlag(self, ~WAVE_WNDFLAG_TRANSPARENT);
			}
		}else{
			TWnd_OrFlag(self, WAVE_WNDFLAG_TRANSPARENT);
		}
		if (style && style_size == sizeof(TLabelCompoStyle))
			TLabelCompo_SetStyle(self, style);
	} else
		TLabelCompo_SetStyle(self, TWave_LabelCompo_ClassDefaultStyle(TWnd_Wave(self)));

	return slim_true;
}

SLIM_PRIVATE slim_bool
TLabelCompo_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TLabelCompo_WndBehaviorProc);

	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TLabelCompo_HandlePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SKIN_CHANGED, in_event, TLabelCompo_HandleSkinChanged);
	default:
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &TWave_LabelCompoSkinContext(TWnd_Wave(self))->fLabelClass, self, in_event);
	}
}

/* API */
TWndClass *
SkinLabelCompo_RegisterClass(TWave *in_wave)
{
	TLabelCompoSkinContext *ctx;
	TWndClassHandle base, self;
	TLabelCompoStyle *style;
	TLabelCompoMode *mode;

	SLIM_ENTER(SkinLabelCompo_RegisterClass);

	ctx = slim_memory_alloc(sizeof(TLabelCompoSkinContext));
	if (!ctx){
		return slim_nil;
	}
	base = TWave_LabelCompo_ClassHandle(in_wave);
	style = TWave_LabelCompo_ClassStyle(in_wave);
	mode = TWave_LabelCompo_ClassMode(in_wave);
	self = TWave_WndClass_RegisterOverride(in_wave, &ctx->fLabelClass, base, TLabelCompo_WndBehaviorProc);
	ctx->fLabelClass.fClassStyle = skin_load_style(in_wave, WAVE_SKIN_LABEL, sizeof(TLabelCompoStyle), (slim_opaque)style);
	ctx->fLabelClass.fClassMode = (slim_opaque)mode;
	TWave_WndClass_SetClassName(in_wave, self, SLIM_T("SkinLabel"));
	ctx->fLabelClassHandle = self;

	TWave_SetLabelCompoSkinContext(in_wave, ctx);
	return &ctx->fLabelClass;
}

void
SkinLabelCompo_UnregisterClass(TWave *in_wave)
{
	TLabelCompoSkinContext *ctx;

	ctx = TWave_LabelCompoSkinContext(in_wave);
	if (ctx){
		TWave_WndClass_UnregisterOverride(in_wave, &ctx->fLabelClass);
		slim_memory_free(ctx);
		TWave_SetLabelCompoSkinContext(in_wave, slim_nil);
	}
}

void
SkinLabelCompo_ApplyStyle(TWave *in_wave, TStyleResource in_styleid)
{
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	TWndClassHandle base;
#endif
	slim_int sz;
	TLabelCompoStyle *style, *ostyle;

	SLIM_ENTER(SkinLabelCompo_RegisterClass);

#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	base = TWave_LabelCompo_ClassHandle(in_wave);
#else
	TWave_LabelCompo_ClassHandle(in_wave);
#endif
	ostyle = TWave_LabelCompo_ClassStyle(in_wave);

	style = (TLabelCompoStyle *)GetStyle(in_styleid, &sz);
	if (style) {
		slim_memcpy(ostyle, style, sizeof(*style));
		DeleteStyle((slim_opaque)style);
	}
	return;
}

void
SkinLabelCompo_UpdateClassSkin(TWave *in_wave)
{
	TLabelCompoSkinContext *ctx;
	TLabelCompoStyle *style;

	ctx = TWave_LabelCompoSkinContext(in_wave);
	style = TWave_LabelCompo_ClassStyle(in_wave);
	ctx->fLabelClass.fClassStyle = skin_load_style(in_wave, WAVE_SKIN_LABEL, sizeof(TLabelCompoStyle), (slim_opaque)style);
}

