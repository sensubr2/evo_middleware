/*
	wave_skin_tab.c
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
struct TTabCompoSkinContext_ {
	TWndClass fTabClass;
	TWndClassHandle fTabClassHandle;
	TWndClass fTabChildClass;
	TWndClassHandle fTabChildClassHandle;
};
typedef struct TTabCompoSkinContext_	TTabCompoSkinContext;

/* variable */

/* function */
#define TWave_TabCompoSkinContext(self)	((TTabCompoSkinContext*)TWave_ClassContext((self), WAVE_CLASSCONTEXT_SKIN_TAB))
#define TWave_SetTabCompoSkinContext(self, ctx)	TWave_SetClassContext((self), WAVE_CLASSCONTEXT_SKIN_TAB, (slim_opaque)(ctx))


/* class's window behavior function */
SLIM_PRIVATE slim_bool
TTabCompo_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TTabCompoSkinContext *ctx;
	slim_int id, skin_size, style_size;
	TTabCompoSkin *skin;
	TTabCompoStyle *style;
	TRect r, tab;
	slim_int flag;

	SLIM_ENTER(TTabCompo_HandlePaint);

	ctx = TWave_TabCompoSkinContext(TWnd_Wave(self));
	id = TWnd_SkinID(self);
	if (!skin_find(TWnd_Wave(self), id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&style, &style_size))
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fTabClass, self, in_event);
	if (skin) {
		if (skin_size != sizeof(TTabCompoSkin))
			return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fTabClass, self, in_event);
	}
	if (skin == slim_nil)
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fTabClass, self, in_event);

	flag = TTabCompo_LayoutFlag(self);

	if (TTabCompo_IsTabShowing(self)) { /* calc tab rect */
		TFontMetrics met;

		TGraphics_FontMetrics(in_g, TGraphics_Font(in_g), &met);
		TWnd_ContentRect(self, &r);
		TRect_Offset0(&r);
		TRect_InsetEdgesA(&r, style->fMargin);
		if (flag & WAVE_TABCOMPO_FLAG_BOTTOM_TAB)
			r.fY += r.fHeight - (met.fHeight + WAVE_EDGE_HEIGHT(style->fTabMargin));
		r.fHeight = met.fHeight + WAVE_EDGE_HEIGHT(style->fTabMargin);
	} else
		TRect_SetXYWH(&r, 0, 0, 0, 0);
	TRect_SetRect(&tab, &r);

	{ /* frame child */
		TRect frame;

		TWnd_ContentRect(self, &frame);
		TRect_Offset0(&frame);
		TRect_InsetEdgesA(&frame, style->fMargin);
		if (!(flag & WAVE_TABCOMPO_FLAG_BOTTOM_TAB))
			frame.fY += r.fHeight;
		frame.fHeight -= r.fHeight;

		skin_draw_part(in_g, &frame, &skin->fBackground);
	}

	{ /* draw */
		slim_int i, width, active, max;
		TRect r2, round;
#ifdef WAVE_CONFIG_USE_RTL
		TString bidi_text;
		slim_int bidi_flag;
		slim_char charset;
#endif

		TRect_SetRect(&in_g->fClipRect, &tab);

		TRect_SetXYWH(&round, 0, 0, 4, 4);
		TGraphics_SetColor(in_g, style->fTabBackgroundColor);
		TGraphics_FillRect(in_g, &r);

		/* draw tabs */
		active = TTabCompo_TabChild_Active(self, slim_nil);
		max = TTabCompo_TabChildren(self);
		r.fX += style->fFirstTabOffset;
#ifdef WAVE_CONFIG_USE_RTL
		bidi_flag = (TWnd_Flag(self) & WAVE_WNDFLAG_DIR_RTL) ? SLIM_BIDI_FLAG_RTL : SLIM_BIDI_FLAG_LTR;
		if (TWnd_Flag(self) & WAVE_WNDFLAG_DIR_OVERRIDE) {
			bidi_flag |= SLIM_BIDI_FLAG_OVERRIDE;
		}
		charset = TWnd_Charset(self);
#endif
		for (i = 0; i < max; i++) {
			TString caption = TWnd_Title(TTabCompo_TabChild_Nth(self, i));
			slim_char *p;
			slim_int len, tabstat, inc;
			TSkinPart *parts;
			TRect oc;

			if (caption) {
				p = TString_Lock(caption);
				len = TString_Length(caption);
			} else {
				p = SLIM_T(" ");
				len = slim_strlen(p);
			}
#ifdef WAVE_CONFIG_USE_RTL
			slim_bidi_make_display_text(p, len, charset, bidi_flag, &bidi_text);
			if (bidi_text) {
				p = TString_Lock(bidi_text);
				len = slim_strlen(p);
			}
#endif
			width = TGraphics_CharsWidth(in_g, TGraphics_Font(in_g), p, 0, len);

			TRect_SetRect(&r2, &r);
			r2.fWidth = style->fTabMargin[SLIM_EDGE_LEFT] + width + style->fTabMargin[SLIM_EDGE_RIGHT];
			if (style->fMinTabWidth > 0
				&& r2.fWidth < style->fMinTabWidth)
				r2.fWidth = style->fMinTabWidth;
			if (style->fMaxTabWidth > 0
				&& r2.fWidth > style->fMaxTabWidth)
				r2.fWidth = style->fMaxTabWidth;
			r2.fHeight += round.fHeight / 2;
			inc = r2.fWidth + style->fTabMargin[4];

			if (flag & WAVE_TABCOMPO_FLAG_BOTTOM_TAB)
				parts = &skin->fLowerTab[0];
			else
				parts = &skin->fUpperTab[0];
			tabstat = 0;
			TRect_SetRect(&in_g->fClipRect, &tab);
			if (i == active) {
				if (TWave_FocusWnd(TWnd_Wave(self)) == self) {
					parts = &parts[2];
					tabstat = 2;
				} else {
					parts = &parts[1];
					tabstat = 1;
				}
			}
			skin_draw_part(in_g, &r2, parts);

			TRect_InsetEdgesA(&r2, style->fTabMargin);
			TGraphics_SetColor(in_g, style->fCaptionColor[tabstat]);
			TGraphics_ClipRect(in_g, &oc);
			TGraphics_SetClipRect(in_g, &r2);
#ifdef WAVE_CONFIG_USE_RTL
			if (TWnd_Flag(self) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT) {
				r2.fX += r2.fWidth - width;
				r2.fWidth = width;
			}
#endif
			TGraphics_DrawChars(in_g, p, 0, len, r2.fX, r2.fY);
			TGraphics_SetClipRect(in_g, &oc);
#ifdef WAVE_CONFIG_USE_RTL
			if (bidi_text) {
				TString_Unlock(bidi_text);
				TString_Delete(bidi_text);
				bidi_text = slim_nil;
			}
#endif
			if (caption)
				TString_Unlock(caption);

			r.fX += inc;
		}
	}

	return slim_true;
}

SLIM_PRIVATE slim_bool
TTabCompo_HandleSkinChanged(TWnd self, TEvent *in_event)
{
	slim_int id, skin_size, style_size;
	TTabCompoSkin *skin;
	TTabCompoStyle *style;
	SLIM_ENTER(TTabCompo_HandleSkinChanged);

	id = TWnd_SkinID(self);
	if (skin_find(TWnd_Wave(self), id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&style, &style_size)) {
		if (skin) {
			if (skin_size != sizeof(TTabCompoSkin))
				return slim_true;
		}
		if (style && style_size == sizeof(TTabCompoStyle))
			TTabCompo_SetStyle(self, style);
	} else
		TTabCompo_SetStyle(self, TWave_TabCompo_ClassDefaultStyle(TWnd_Wave(self)));

	return slim_true;
}

SLIM_PRIVATE slim_bool
TTabCompo_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TTabCompo_WndBehaviorProc);

	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TTabCompo_HandlePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SKIN_CHANGED, in_event, TTabCompo_HandleSkinChanged);
	default:
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &TWave_TabCompoSkinContext(TWnd_Wave(self))->fTabClass, self, in_event);
	}
}

/* class's window behavior function */
SLIM_PRIVATE slim_bool
TTabChildCompo_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TTabCompoSkinContext *ctx;
	slim_int id, skin_size, style_size;
	TTabCompoSkin *skin;
	TTabCompoStyle *style;
	TRect r, tab;
	slim_int flag;
	TWnd parent;
	
	SLIM_ENTER(TTabChildCompo_HandlePaint);

	ctx = TWave_TabCompoSkinContext(TWnd_Wave(self));
	parent = TWnd_Parent(self);
	id = TWnd_SkinID(parent);
	if (!skin_find(TWnd_Wave(self), id, (TSkinPart **)&skin, &skin_size, (slim_opaque *)&style, &style_size))
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fTabChildClass, self, in_event);
	if (skin) {
		if (skin_size != sizeof(TTabCompoSkin))
			return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fTabChildClass, self, in_event);
	}
	if (skin == slim_nil)
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &ctx->fTabChildClass, self, in_event);

	flag = TTabCompo_LayoutFlag(parent);

	if (TTabCompo_IsTabShowing(parent)) { /* calc tab rect */
		TFontMetrics met;

		TGraphics_FontMetrics(in_g, TGraphics_Font(in_g), &met);
		TWnd_ContentRect(parent, &r);
		TRect_Offset0(&r);
		TRect_InsetEdgesA(&r, style->fMargin);
		if (flag & WAVE_TABCOMPO_FLAG_BOTTOM_TAB)
			r.fY += r.fHeight - (met.fHeight + WAVE_EDGE_HEIGHT(style->fTabMargin));
		r.fHeight = met.fHeight + WAVE_EDGE_HEIGHT(style->fTabMargin);
	} else
		TRect_SetXYWH(&r, 0, 0, 0, 0);
	TRect_SetRect(&tab, &r);

	{ /* frame child */
		TRect frame;

		TWnd_ContentRect(parent, &frame);
		TRect_Offset0(&frame);
		TRect_InsetEdgesA(&frame, style->fMargin);
		if (!(flag & WAVE_TABCOMPO_FLAG_BOTTOM_TAB))
			frame.fY += r.fHeight;
		frame.fHeight -= r.fHeight;

		TWnd_TransRect(parent, &frame, self);
		skin_draw_part(in_g, &frame, &skin->fBackground);
	}

	return slim_true;
}

SLIM_PRIVATE slim_bool
TTabChildCompo_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TTabChildCompo_WndBehaviorProc);

	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TTabChildCompo_HandlePaint);
	default:
		return WAVE_OVERRIDED_WBP(TWnd_Wave(self), &TWave_TabCompoSkinContext(TWnd_Wave(self))->fTabChildClass, self, in_event);
	}
}

/* API */
TWndClass *
SkinTabCompo_RegisterClass(TWave *in_wave)
{
	TTabCompoSkinContext *ctx;
	TWndClassHandle base, self;
	TTabCompoStyle *style;

	SLIM_ENTER(SkinTabCompo_RegisterClass);

	ctx = slim_memory_alloc(sizeof(TTabCompoSkinContext));
	if (!ctx){
		return slim_nil;
	}
	base = TWave_TabCompo_ClassHandle(in_wave);
	style = TWave_TabCompo_ClassStyle(in_wave);
	self = TWave_WndClass_RegisterOverride(in_wave, &ctx->fTabClass, base, TTabCompo_WndBehaviorProc);
	ctx->fTabClass.fClassStyle = skin_load_style(in_wave, WAVE_SKIN_TAB, sizeof(TTabCompoStyle), (slim_opaque)style);
	TWave_WndClass_SetClassName(in_wave, self, SLIM_T("SkinTab"));
	ctx->fTabClassHandle = self;

	base = TWave_TabChildCompo_ClassHandle(in_wave);
	self = TWave_WndClass_RegisterOverride(in_wave, &ctx->fTabChildClass, base, TTabChildCompo_WndBehaviorProc);
	TWave_WndClass_SetClassName(in_wave, self, SLIM_T("SkinTabChild"));
	ctx->fTabChildClassHandle = self;

	TWave_SetTabCompoSkinContext(in_wave, ctx);

	return &ctx->fTabClass;
}

void
SkinTabCompo_UnregisterClass(TWave *in_wave)
{
	TTabCompoSkinContext *ctx;

	ctx = TWave_TabCompoSkinContext(in_wave);
	if (ctx){
		TWave_WndClass_UnregisterOverride(in_wave, &ctx->fTabChildClass);
		TWave_WndClass_UnregisterOverride(in_wave, &ctx->fTabClass);
		slim_memory_free(ctx);
		TWave_SetTabCompoSkinContext(in_wave, slim_nil);
	}
}

void
SkinTabCompo_UpdateClassSkin(TWave *in_wave)
{
	TTabCompoStyle *style;
	TTabCompoSkinContext *ctx;

	ctx = TWave_TabCompoSkinContext(in_wave);
	style = TWave_TabCompo_ClassStyle(in_wave);
	ctx->fTabClass.fClassStyle = skin_load_style(in_wave, WAVE_SKIN_TAB, sizeof(TTabCompoStyle), (slim_opaque)style);
}

