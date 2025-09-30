/*
	wave_compo_label.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwave.h>
#ifdef WAVE_CONFIG_USE_RTL
#include <slim/basis/bidi.h>
#endif

/* macro */

/* type */

struct TLabelCompoAuxData_ {
	TLabelCompoStyle *fStyle;
	TLabelCompoMode *fMode;
};
typedef struct TLabelCompoAuxData_ TLabelCompoAuxData;

struct TLabelCompoContext_ {
	TWndClassHandle fLabelCompoClassHandle;
	TWndClass fLabelCompoClass;
	TLabelCompoStyle fLabelCompoClassStyle;
	TLabelCompoMode fLabelCompoClassMode;
};
typedef struct TLabelCompoContext_ TLabelCompoContext;

/* variable */

/* function */

#define TLabelCompo_LockAuxData(self, ctx)		((TLabelCompoAuxData *)(TWnd_LockAuxData((self), &ctx->fLabelCompoClass)))
#define TLabelCompo_UnlockAuxData(self, ctx)		(TWnd_UnlockAuxData((self)))
#define TLabelCompo_LocateAuxData(self, ctx)		((TLabelCompoAuxData *)(TWnd_LocateAuxData((self), &ctx->fLabelCompoClass)))
#define TLabelCompo_UnlocateAuxData(self, ctx)	(TWnd_UnlocateAuxData((self)))

/* class's event handler function */
static slim_bool
TLabelCompo_HandleInitialize(TWnd self, slim_opaque in_auxarg, TEvent *in_event)
{
	TLabelCompoContext *ctx = (TLabelCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LABEL);
	TLabelCompoAuxData *auxdata;
	SLIM_ENTER(TLabelCompo_HandleInitialize);

	auxdata = TLabelCompo_LockAuxData(self, ctx);
	auxdata->fStyle = TWave_LabelCompo_ClassStyle(TWnd_Wave(self));
	auxdata->fMode = TWave_LabelCompo_ClassMode(TWnd_Wave(self));
	TLabelCompo_UnlockAuxData(self, ctx);
	return WAVE_BASE_WBP(self, &ctx->fLabelCompoClass, in_event);
}

static slim_bool
TLabelCompo_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TLabelCompoAuxData *auxdata;
	TLabelCompoStyle *compostyle;
	TLabelCompoMode *mode;
	slim_int x, y, width;
	TRect r;
	TFont font;
	TFontMetrics met;
	TString title;
	slim_split_ss ss[2];
	TLabelCompoContext *ctx = (TLabelCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LABEL);

	SLIM_ENTER(TLabelCompo_HandlePaint);

	TWnd_ContentRect(self, &r);
	auxdata = TLabelCompo_LocateAuxData(self, ctx);
	compostyle = auxdata->fStyle;
	mode = auxdata->fMode;
	TLabelCompo_UnlocateAuxData(self, ctx);
	font = TGraphics_Font(in_g);

	TRect_InsetEdgesA(&r, compostyle->fTextMargin);
	title = TWnd_Title(self);
	if (title != slim_nil) {
#ifdef WAVE_CONFIG_USE_RTL
		TString bidi_text = slim_nil;
		slim_int wndflag;
		slim_int bidi_flag;
		slim_int charset;

		wndflag = TWnd_Flag(self);
		bidi_flag = (wndflag & WAVE_WNDFLAG_DIR_RTL) ? SLIM_BIDI_FLAG_RTL : SLIM_BIDI_FLAG_LTR;
		if (TWnd_Flag(self) & WAVE_WNDFLAG_DIR_OVERRIDE) {
			bidi_flag |= SLIM_BIDI_FLAG_OVERRIDE;
		}
		charset = TWnd_Charset(self);
#endif

		TGraphics_FontMetrics(in_g, font, &met);
		SLIM_SPLIT_SS_SET(ss[0], TString_Lock(title), slim_strlen(ss[0].s));

		y = r.fY;
		if (mode->fVAlign == WAVE_LABELCOMPO_VALIGN_MIDDLE
			|| mode->fVAlign == WAVE_LABELCOMPO_VALIGN_BOTTOM) {
			/* adjust vertical align */
			slim_char *save;
			slim_int savelen, lines;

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
			TGraphics_SetColor(in_g, compostyle->fTextColor);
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

static slim_bool
TLabelCompo_HandleCalcContentRect(TWnd self, TRect *in_frame, TRect *out_content, TEvent *in_event)
{
	TLabelCompoAuxData *auxdata;
	TLabelCompoContext *ctx = (TLabelCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LABEL);
	SLIM_ENTER(TLabelCompo_HandleCalcContentRect);

	auxdata = TLabelCompo_LockAuxData(self, ctx);
	TRect_SetRect(out_content, in_frame);
	TRect_InsetEdgesA(out_content, auxdata->fStyle->fMargin);
	TLabelCompo_UnlockAuxData(self, ctx);
	return slim_true;
}

/* class's window behavior function */

static slim_bool
TLabelCompo_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TLabelCompo_WndBehaviorProc);

	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_INITIALIZE, in_event, TLabelCompo_HandleInitialize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TLabelCompo_HandlePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_CALCCONTENTRECT, in_event, TLabelCompo_HandleCalcContentRect);
	default:
		{
			TLabelCompoContext *ctx = (TLabelCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LABEL);
			return WAVE_BASE_WBP(self, &ctx->fLabelCompoClass, in_event);
		}
	}
}

/* API */

TWndClass *
TWave_LabelCompo_RegisterClass(TWave *in_wave)
{
	TLabelCompoStyle *compostyle;
	TLabelCompoMode *mode;
	TLabelCompoContext *ctx;

	SLIM_ENTER(TWave_LabelCompo_RegisterClass);

	ctx = (TLabelCompoContext *)slim_memory_alloc(sizeof(TLabelCompoContext));
	if (ctx == slim_nil)
		return slim_nil;
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_LABEL, (slim_opaque)ctx);

	/* class style initialize */
	compostyle = &ctx->fLabelCompoClassStyle;
	compostyle->fTextColor = SLIM_COLOR_BLACK;
	compostyle->fMargin[SLIM_EDGE_LEFT] = 0;
	compostyle->fMargin[SLIM_EDGE_TOP] = 0;
	compostyle->fMargin[SLIM_EDGE_RIGHT] = 0;
	compostyle->fMargin[SLIM_EDGE_BOTTOM] = 0;
	compostyle->fTextMargin[SLIM_EDGE_LEFT] = 0;
	compostyle->fTextMargin[SLIM_EDGE_TOP] = 0;
	compostyle->fTextMargin[SLIM_EDGE_RIGHT] = 0;
	compostyle->fTextMargin[SLIM_EDGE_BOTTOM] = 0;
	mode = &ctx->fLabelCompoClassMode;
	mode->fHAlign = WAVE_LABELCOMPO_HALIGN_LEFT;
	mode->fVAlign = WAVE_LABELCOMPO_VALIGN_TOP;

	ctx->fLabelCompoClassHandle = TWave_WndClass_Register(in_wave, &ctx->fLabelCompoClass, -1,
									sizeof(TLabelCompoAuxData), TLabelCompo_WndBehaviorProc);
	ctx->fLabelCompoClass.fClassStyle = (slim_opaque)compostyle;
	ctx->fLabelCompoClass.fClassMode = (slim_opaque)mode;
	TWave_WndClass_SetClassName(in_wave, ctx->fLabelCompoClassHandle, SLIM_T("Label"));
	return &ctx->fLabelCompoClass;
}

void
TWave_LabelCompo_UnregisterClass(TWave *in_wave)
{
	TLabelCompoContext *ctx = (TLabelCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_LABEL);
	if (ctx)
		slim_memory_free(ctx);
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_LABEL, slim_nil);
}

TLabelCompoStyle *
TWave_LabelCompo_ClassStyle(TWave *in_wave)
{
	TLabelCompoContext *ctx = (TLabelCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_LABEL);
	SLIM_ENTER(TWave_LabelCompo_ClassStyle);

	return (TLabelCompoStyle *)TWave_WndClass_ClassStyle(in_wave, ctx->fLabelCompoClassHandle);
}

TLabelCompoStyle *
TWave_LabelCompo_ClassDefaultStyle(TWave *in_wave)
{
	TLabelCompoContext *ctx = (TLabelCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_LABEL);
	SLIM_ENTER(TWave_LabelCompo_ClassDefaultStyle);

	return (TLabelCompoStyle *)&ctx->fLabelCompoClassStyle;
}

TLabelCompoMode *
TWave_LabelCompo_ClassMode(TWave *in_wave)
{
	TLabelCompoContext *ctx = (TLabelCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_LABEL);
	SLIM_ENTER(TWave_LabelCompo_ClassMode);

	return (TLabelCompoMode *)TWave_WndClass_ClassMode(in_wave, ctx->fLabelCompoClassHandle);
}

TWnd
TWave_LabelCompo_New(TWave *in_wave, TWnd in_parent, TRect *in_bounds, slim_char *in_title, slim_int in_titlelen)
{
	SLIM_ENTER(TWave_LabelCompo_New);
	return TWave_LabelCompo_NewWithFlag(in_wave, in_parent, in_bounds, in_title, in_titlelen, 0, 0);
}

TWnd
TWave_LabelCompo_NewWithFlag(TWave *in_wave, TWnd in_parent, TRect *in_bounds, slim_char *in_title, slim_int in_titlelen, slim_int in_wndflag_mask, slim_int in_wndflag)
{
	TLabelCompoContext *ctx = (TLabelCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_LABEL);
	TWnd ret;
	slim_int default_flag = WAVE_WNDFLAG_VISIBLE | WAVE_WNDFLAG_CHILD | WAVE_WNDFLAG_DISABLED | WAVE_WNDFLAG_TRANSPARENT;
	slim_int flag;

	SLIM_ENTER(TWave_LabelCompo_NewWithFlag);

	flag = (default_flag & (~in_wndflag_mask)) | (in_wndflag_mask & in_wndflag);
	ret = TWave_Wnd_New(in_wave, in_parent, &ctx->fLabelCompoClass, in_title, in_titlelen,
			flag, in_bounds, slim_nil);
	if (ret)
		TWnd_SetSkinID(ret, WAVE_SKIN_LABEL);
	return ret;
}

TLabelCompoStyle *
TLabelCompo_Style(TWnd self)
{
	TLabelCompoAuxData *auxdata;
	TLabelCompoStyle *compostyle;
	TLabelCompoContext *ctx = (TLabelCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LABEL);

	SLIM_ENTER(TLabelCompo_Style);

	auxdata = TLabelCompo_LocateAuxData(self, ctx);
	compostyle = auxdata->fStyle;
	TLabelCompo_UnlocateAuxData(self, ctx);
	return compostyle;
}

TLabelCompoStyle *
TLabelCompo_SetStyle(TWnd self, TLabelCompoStyle *in_style)
{
	TLabelCompoAuxData *auxdata;
	TLabelCompoStyle *compostyle;
	TLabelCompoContext *ctx = (TLabelCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LABEL);

	SLIM_ENTER(TLabelCompo_SetStyle);

	auxdata = TLabelCompo_LocateAuxData(self, ctx);
	compostyle = auxdata->fStyle;
	auxdata->fStyle = in_style;
	TLabelCompo_UnlocateAuxData(self, ctx);
	return compostyle;
}

TLabelCompoMode *
TLabelCompo_Mode(TWnd self)
{
	TLabelCompoAuxData *auxdata;
	TLabelCompoMode *compomode;
	TLabelCompoContext *ctx = (TLabelCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LABEL);

	SLIM_ENTER(TLabelCompo_Mode);

	auxdata = TLabelCompo_LocateAuxData(self, ctx);
	compomode = auxdata->fMode;
	TLabelCompo_UnlocateAuxData(self, ctx);
	return compomode;
}

TLabelCompoMode *
TLabelCompo_SetMode(TWnd self, TLabelCompoMode *in_mode)
{
	TLabelCompoAuxData *auxdata;
	TLabelCompoMode *compomode;
	TLabelCompoContext *ctx = (TLabelCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_LABEL);

	SLIM_ENTER(TLabelCompo_SetMode);

	auxdata = TLabelCompo_LocateAuxData(self, ctx);
	compomode = auxdata->fMode;
	auxdata->fMode = in_mode;
	TLabelCompo_UnlocateAuxData(self, ctx);
	return compomode;
}

TWndClassHandle
TWave_LabelCompo_ClassHandle(TWave *in_wave)
{
	TLabelCompoContext *ctx = (TLabelCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_LABEL);
	return ctx->fLabelCompoClassHandle;
}
