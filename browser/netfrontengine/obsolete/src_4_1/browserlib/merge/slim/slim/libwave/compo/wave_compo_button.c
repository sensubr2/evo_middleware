/*
	wave_compo_button.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwave.h>
#ifdef WAVE_CONFIG_USE_RTL
#include <slim/basis/bidi.h>
#endif

/* macro */

	/* button common metrics */
#define WAVE_BUTTONCOMPO_MARGIN				1
#define WAVE_BUTTONCOMPO_TEXTMARGIN				2
	/* push button metrics */
#define WAVE_BUTTONCOMPO_PUSH_BORDER		1
	/* checkbox button metrics */
#define WAVE_BUTTONCOMPO_CHECKBOX_BORDER	2
	/* radio button metrics */
#define WAVE_BUTTONCOMPO_RADIO_BORDER		2
#define WAVE_BUTTONCOMPO_RADIO_PADDING		2
#define WAVE_BUTTONCOMPO_RADIO_CONTENT		8
#define WAVE_BUTTONCOMPO_RADIO_WIDTH \
	(WAVE_BUTTONCOMPO_MARGIN*2+WAVE_BUTTONCOMPO_RADIO_BORDER*2+WAVE_BUTTONCOMPO_RADIO_PADDING*2+WAVE_BUTTONCOMPO_RADIO_CONTENT)
#define WAVE_BUTTONCOMPO_RADIO_HEIGHT \
	(WAVE_BUTTONCOMPO_MARGIN*2+WAVE_BUTTONCOMPO_RADIO_BORDER*2+WAVE_BUTTONCOMPO_RADIO_PADDING*2+WAVE_BUTTONCOMPO_RADIO_CONTENT)

/* type */

struct TButtonCompoAuxData_ {
	slim_int fStateFlag;
	slim_int fType;
	TButtonCompoStyle *fStyle;
};
typedef struct TButtonCompoAuxData_ TButtonCompoAuxData;

struct TButtonCompoContext_ {
	TWndClass fPushClass;
	TWndClass fCheckboxClass;
	TWndClass fRadioClass;
	TWndClassHandle fPushClassHandle;
	TWndClassHandle fCheckboxClassHandle;
	TWndClassHandle fRadioClassHandle;
	TButtonCompoStyle fPushStyle;
	TButtonCompoStyle fCheckboxStyle;
	TButtonCompoStyle fRadioStyle;
};
typedef struct TButtonCompoContext_ TButtonCompoContext;

/* variable */

/* function */

#define TButtonCompo_LockAuxData(self, ctx)		((TButtonCompoAuxData *)(TWnd_LockAuxData((self), &ctx->fPushClass)))
#define TButtonCompo_UnlockAuxData(self, ctx)	(TWnd_UnlockAuxData((self)))
#define TButtonCompo_LocateAuxData(self, ctx)	((TButtonCompoAuxData *)(TWnd_LocateAuxData((self), &ctx->fPushClass)))
#define TButtonCompo_UnlocateAuxData(self, ctx)	(TWnd_UnlocateAuxData((self)))

static void
TButtonCompo_SendActionEvent(TWnd self, slim_int in_type, slim_bool in_checked)
{
	TEvent e;

	SLIM_ENTER(TButtonCompo_SendActionEvent);

	e.fID = SLIM_EVENT_ACTION;
	e.fTarget = self;
	e.fKeyCode = TWnd_ID(self);
	e.fKeyChar = in_type;
	e.fArg = (slim_opaque)in_checked;
	TWnd_SendEvent(self, &e);
}

#define TButtonCompo_InvalSelf(self) TWnd_InvalContentRect(self);

static void
TButtonCompo_SetHighlight(TWnd self, slim_bool in_highlight)
{
	slim_bool highlight;
	TButtonCompoAuxData *auxdata;
	TButtonCompoContext *ctx = (TButtonCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_BUTTON);

	SLIM_ENTER(TButtonCompo_SetHighlight);

	auxdata = TButtonCompo_LockAuxData(self, ctx);
	highlight = ((auxdata->fStateFlag & WAVE_BUTTONCOMPO_STATE_HIGHLIGHT) != 0) ? slim_true : slim_false;
	if (highlight != in_highlight) {
		auxdata->fStateFlag ^= WAVE_BUTTONCOMPO_STATE_HIGHLIGHT;
		TButtonCompo_InvalSelf(self);
	}
	TButtonCompo_UnlockAuxData(self, ctx);
}

static void
TButtonCompo_SetFocused(TWnd self, slim_bool in_focused)
{
	slim_bool focused;
	TButtonCompoAuxData *auxdata;
	TButtonCompoContext *ctx = (TButtonCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_BUTTON);

	SLIM_ENTER(TButtonCompo_SetFocused);

	auxdata = TButtonCompo_LockAuxData(self, ctx);
	focused = ((auxdata->fStateFlag & WAVE_BUTTONCOMPO_STATE_FOCUSED) != 0) ? slim_true : slim_false;
	if (focused != in_focused) {
		auxdata->fStateFlag ^= WAVE_BUTTONCOMPO_STATE_FOCUSED;

		TWnd_InvalFrameRect(self);
	}
	TButtonCompo_UnlockAuxData(self, ctx);
}

static void
TButtonCompo_DrawPush(TWnd self, TGraphics *in_g, TRect *in_content, slim_int in_stateflag,
		TGUIStyle *in_wndstyle, TButtonCompoStyle *in_compostyle)
{
	slim_int thick, len, x, y, width;
	TRect *rp, fr;
	TFont font;
	TFontMetrics met;
	TString title;
	slim_char *s;
	TColor color;
	slim_bool focused, highlight;

	SLIM_ENTER(TButtonCompo_DrawPush);

	rp = in_content;
	TRect_SetRect(&fr, rp);
	focused = ((in_stateflag & WAVE_BUTTONCOMPO_STATE_FOCUSED) != 0) ? slim_true : slim_false;
	highlight = ((in_stateflag & WAVE_BUTTONCOMPO_STATE_HIGHLIGHT) != 0) ? slim_true : slim_false;

	/* margin (focused condition) */
	color = TWnd_BackgroundColor(self);
	TGraphics_SetColor(in_g, color);
	TGraphics_FillRect(in_g, &fr);
	if (focused) {
		thick = in_wndstyle->fFocusFrameThickness;
		color = in_wndstyle->fCompoFocusColor;
	} else {
		thick = in_wndstyle->fFocusFrameThickness - 1;
		if (thick > 0) {
			color = TWnd_BackgroundColor(self);
			TGraphics_SetColor(in_g, color);
			TGraphics_FrameRect(in_g, &fr, thick);
			TRect_Inset(&fr, thick, thick);
		}
		thick = 1;
		color = in_wndstyle->fCompoNonFocusColor;
	}
	TGraphics_SetColor(in_g, color);
	TGraphics_FrameRect(in_g, &fr, thick);

	/* border (highlight condition) */
	TRect_InsetEdgesA(rp, in_compostyle->fMargin);
	thick = in_compostyle->fBorder;

	/* content background */
	if (focused)
		TGraphics_SetColor(in_g, in_compostyle->fSurfaceColor[1]);
	else {
		if (TWnd_IsEnabled(self))
			TGraphics_SetColor(in_g, in_compostyle->fSurfaceColor[0]);
		else
			TGraphics_SetColor(in_g, in_compostyle->fSurfaceColor[2]);
	}
	TGraphics_Frame3DRect(in_g, rp, !highlight, thick);
	TRect_Inset(rp, thick, thick);
	TGraphics_FillRect(in_g, rp);

	/* content (window title, enabed condition and highlight condition) */
	title = TWnd_Title(self);
	if (title != slim_nil) {
#ifdef WAVE_CONFIG_USE_RTL
		TString bidi_text = slim_nil;
		slim_int bidi_flag;
#endif
		TRect_InsetEdgesA(rp, in_compostyle->fTextMargin);
		TGraphics_SetClipRect(in_g, rp);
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
		font = TGraphics_Font(in_g);
		width = TGraphics_CharsWidth(in_g, font, s, 0, len);
		TGraphics_FontMetrics(in_g, font, &met);
		x = (rp->fWidth - width) / 2 + rp->fX;
		y = (rp->fHeight - met.fHeight) / 2 + rp->fY;
		if (highlight) {
			x++;
			y++;
		}
		if (TWnd_IsEnabled(self)) {
			if (focused)
				color = in_compostyle->fTextColor[1];
			else
				color = in_compostyle->fTextColor[0];
		} else {
			TGraphics_SetColor(in_g, in_compostyle->fDisabledTextColor[0]);
			TGraphics_DrawChars(in_g, s, 0, len, x + 1, y + 1);
			color = in_compostyle->fDisabledTextColor[1];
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
}

static void
TButtonCompo_DrawCheckbox(TWnd self, TGraphics *in_g, TRect *in_content, slim_int in_stateflag,
		TGUIStyle *in_wndstyle, TButtonCompoStyle *in_compostyle)
{
	slim_int thick, lt_x, lt_y, rb_x, rb_y;
	TRect r, fr;
	TColor color;
	slim_bool focused, highlight, checked;
	TFontMetrics met;

	SLIM_ENTER(TButtonCompo_DrawCheckbox);

	TRect_SetRect(&r, in_content);
	TRect_SetRect(&fr, in_content);
	focused = ((in_stateflag & WAVE_BUTTONCOMPO_STATE_FOCUSED) != 0) ? slim_true : slim_false;
	highlight = ((in_stateflag & WAVE_BUTTONCOMPO_STATE_HIGHLIGHT) != 0) ? slim_true : slim_false;
	checked = ((in_stateflag & WAVE_BUTTONCOMPO_STATE_CHECKED) != 0) ? slim_true : slim_false;
	TGraphics_FontMetrics(in_g, TGraphics_Font(in_g), &met);

	if (highlight) {
		color = in_compostyle->fSurfaceColor[1];
	} else {
		if (TWnd_IsEnabled(self)) {
			color = in_compostyle->fSurfaceColor[0];
		} else {
			color = in_compostyle->fSurfaceColor[2];
		}
	}
	/* margin (focused condition) */
	TGraphics_SetColor(in_g, color);
	TGraphics_FillRect(in_g, &r);
	thick = in_wndstyle->fFocusFrameThickness - 1;
	if (thick <= 0)
		thick = 1;

	if (focused) {
		TGraphics_SetColor(in_g, in_wndstyle->fCompoFocusColor);
		TGraphics_FrameRect(in_g, &fr, thick);
	}

	TRect_InsetEdgesA(&r, in_compostyle->fMargin);
	TGraphics_SetColor(in_g, in_compostyle->fStyle.fCheckbox.fCheckColor);
#ifdef WAVE_CONFIG_USE_RTL
	if (TWnd_Flag(self) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT) {
		/* right side */
		r.fX += r.fWidth - met.fHeight;
	}
#endif
	r.fWidth = r.fHeight = met.fHeight;
	TGraphics_FrameRect(in_g, &r, thick);
	TRect_Inset(&r, thick, thick);

	/* border */
	thick = in_compostyle->fBorder;

	/* content background (highlight condition or enabed condition) */
	TGraphics_SetColor(in_g, color);
	TGraphics_Frame3DRect(in_g, &r, slim_false, thick);
	TRect_Inset(&r, thick, thick);
	TGraphics_FillRect(in_g, &r);

	/* content (checked condition) */
	if (checked) {
		TGraphics_SetColor(in_g, in_compostyle->fStyle.fCheckbox.fCheckColor);
		lt_x = r.fX;
		lt_y = r.fY;
		rb_x = r.fX + r.fWidth;
		rb_y = r.fY + r.fHeight;
		TGraphics_DrawLine(in_g, lt_x,		lt_y,		rb_x,		rb_y);
		TGraphics_DrawLine(in_g, lt_x,		lt_y + 1,	rb_x - 1,	rb_y);
		TGraphics_DrawLine(in_g, lt_x,		rb_y,		rb_x, 		lt_y);
		TGraphics_DrawLine(in_g, lt_x + 1,	rb_y,		rb_x, 		lt_y + 1);
	}

	/* draw caption */
	TRect_SetRect(&r, in_content);
	TRect_InsetEdgesA(&r, in_compostyle->fMargin);
	if (r.fWidth > r.fHeight) {
		TString caption;
		TColor color;
		slim_char *s;
		slim_int len;
#ifdef WAVE_CONFIG_USE_RTL
		TString bidi_text;
		slim_int bidi_flag;
#endif

		caption = TWnd_Title(self);
		if (caption) {
			len = TString_Length(caption);
			s = TString_Lock(caption);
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
			if (TWnd_Flag(self) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT) {
				slim_int text_width;

				text_width = TGraphics_CharsWidth(in_g, TGraphics_Font(in_g), s, 0, len);
				TRect_InsetEdgesA(&r, in_compostyle->fTextMargin);
				r.fX += (r.fWidth - met.fHeight) - text_width;
				r.fWidth = text_width;
			} else {
#endif
				r.fX += met.fHeight;
				r.fWidth -= met.fHeight;
				TRect_InsetEdgesA(&r, in_compostyle->fTextMargin);
#ifdef WAVE_CONFIG_USE_RTL
			}
#endif
			if (TWnd_IsEnabled(self)) {
				if (focused)
					color = in_compostyle->fTextColor[1];
				else
					color = in_compostyle->fTextColor[0];
			} else {
				TGraphics_SetColor(in_g, in_compostyle->fDisabledTextColor[0]);
				TGraphics_DrawChars(in_g, s, 0, len, r.fX + 1, r.fY + 1);
				color = in_compostyle->fDisabledTextColor[1];
			}
			TGraphics_SetColor(in_g, color);

			TGraphics_DrawChars(in_g, s, 0, len, r.fX, r.fY);
#ifdef WAVE_CONFIG_USE_RTL
			if (bidi_text) {
				TString_Unlock(bidi_text);
				TString_Delete(bidi_text);
			}
#endif
			TString_Unlock(caption);
		}
	}
}

static void
TButtonCompo_DrawRadio(TWnd self, TGraphics *in_g, TRect *in_content, slim_int in_stateflag,
		TGUIStyle *in_wndstyle, TButtonCompoStyle *in_compostyle)
{
	slim_int thick;
	TRect r, fr;
	TColor color;
	slim_bool focused, highlight, checked;
	TFontMetrics met;

	SLIM_ENTER(TButtonCompo_DrawRadio);

	TRect_SetRect(&r, in_content);
	TRect_SetRect(&fr, in_content);
	focused = ((in_stateflag & WAVE_BUTTONCOMPO_STATE_FOCUSED) != 0) ? slim_true : slim_false;
	highlight = ((in_stateflag & WAVE_BUTTONCOMPO_STATE_HIGHLIGHT) != 0) ? slim_true : slim_false;
	checked = ((in_stateflag & WAVE_BUTTONCOMPO_STATE_CHECKED) != 0) ? slim_true : slim_false;
	TGraphics_FontMetrics(in_g, TGraphics_Font(in_g), &met);

	if (highlight) {
		color = in_compostyle->fSurfaceColor[1];
	} else {
		if (TWnd_IsEnabled(self)) {
			color = in_compostyle->fSurfaceColor[0];
		} else {
			color = in_compostyle->fSurfaceColor[2];
		}
	}
	/* window background */
	TGraphics_SetColor(in_g, color);
	TGraphics_FillRect(in_g, &r);

	/* margin (focused condition) */
	thick = in_wndstyle->fFocusFrameThickness - 1;
	if (focused) {
		if (thick <= 0)
			thick = 1;
		TGraphics_SetColor(in_g, in_wndstyle->fCompoFocusColor);
		TGraphics_FrameRect(in_g, &r, thick);
	}

	TRect_InsetEdgesA(&r, in_compostyle->fMargin);
	TGraphics_SetColor(in_g, in_wndstyle->fCompoNonFocusColor);
#ifdef WAVE_CONFIG_USE_RTL
	if (TWnd_Flag(self) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT) {
		/* right side */
		r.fX += r.fWidth - met.fHeight;
	}
#endif
	r.fWidth = r.fHeight = met.fHeight;
	TGraphics_FrameArc(in_g, &r, 0, 360);
	TRect_Inset(&r, 1, 1);

	/* border */
	thick = in_compostyle->fBorder - 1;

	/* padding (highlight condition or enabed condition) */
	TGraphics_SetColor(in_g, color);
	TGraphics_Frame3DArc(in_g, &r, 0, 360, slim_false);
	TRect_Inset(&r, thick, thick);
	TGraphics_FillArc(in_g, &r, 0, 360);
	thick = in_compostyle->fStyle.fRadio.fPadding;
	TRect_Inset(&r, thick, thick);

	/* content (checked condition) */
	if (checked) {
		TGraphics_SetColor(in_g, in_compostyle->fStyle.fRadio.fCheckColor);
		TGraphics_FillArc(in_g, &r, 0, 360);
	}

	/* draw caption */
	TRect_SetRect(&r, in_content);
	TRect_InsetEdgesA(&r, in_compostyle->fMargin);
	if (r.fWidth > r.fHeight) {
		TString caption;
		TColor color;
		slim_char *s;
		slim_int len;
#ifdef WAVE_CONFIG_USE_RTL
		TString bidi_text;
		slim_int bidi_flag;
#endif

		caption = TWnd_Title(self);
		if (caption) {
			len = TString_Length(caption);
			s = TString_Lock(caption);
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

			if (TWnd_Flag(self) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT) {
				slim_int text_width;

				text_width = TGraphics_CharsWidth(in_g, TGraphics_Font(in_g), s, 0, len);
				TRect_InsetEdgesA(&r, in_compostyle->fTextMargin);
				r.fX += (r.fWidth - met.fHeight) - text_width;
				r.fWidth = text_width;
			} else {
#endif
				r.fX += met.fHeight;
				r.fWidth -= met.fHeight;
				TRect_InsetEdgesA(&r, in_compostyle->fTextMargin);
#ifdef WAVE_CONFIG_USE_RTL
			}
#endif
			if (TWnd_IsEnabled(self)) {
				if (focused)
					color = in_compostyle->fTextColor[1];
				else
					color = in_compostyle->fTextColor[0];
			} else {
				TGraphics_SetColor(in_g, in_compostyle->fDisabledTextColor[0]);
				TGraphics_DrawChars(in_g, s, 0, len, r.fX + 1, r.fY + 1);
				color = in_compostyle->fDisabledTextColor[1];
			}
			TGraphics_SetColor(in_g, color);

			TGraphics_DrawChars(in_g, s, 0, len, r.fX, r.fY);
#ifdef WAVE_CONFIG_USE_RTL
			if (bidi_text) {
				TString_Unlock(bidi_text);
				TString_Delete(bidi_text);
			}
#endif
			TString_Unlock(caption);
		}
	}
}

static void
TButtonCompo_Draw(TWnd self, TGraphics *in_g)
{
	TButtonCompoAuxData *auxdata;
	slim_int type, stateflag;
	TGUIStyle *wndstyle;
	TButtonCompoStyle *compostyle;
	TRect content;
	TButtonCompoContext *ctx = (TButtonCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_BUTTON);

	SLIM_ENTER(TButtonCompo_Draw);

	TWnd_ContentRect(self, &content);
	auxdata = TButtonCompo_LocateAuxData(self, ctx);
	stateflag = auxdata->fStateFlag;
	type = auxdata->fType;
	compostyle = auxdata->fStyle;
	TButtonCompo_UnlocateAuxData(self, ctx);
	wndstyle = TWnd_Style(self);

	switch (type) {
	case WAVE_BUTTONCOMPO_TYPE_PUSH:
		TButtonCompo_DrawPush(self, in_g, &content, stateflag, wndstyle, compostyle);
		break;
	case WAVE_BUTTONCOMPO_TYPE_CHECKBOX:
		TButtonCompo_DrawCheckbox(self, in_g, &content, stateflag, wndstyle, compostyle);
		break;
	case WAVE_BUTTONCOMPO_TYPE_RADIO:
		TButtonCompo_DrawRadio(self, in_g, &content, stateflag, wndstyle, compostyle);
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
}

/* class's event handler function */
static slim_bool
TButtonCompo_HandleInitialize(TWnd self, slim_opaque in_auxarg, TEvent *in_event)
{
	TButtonCompoAuxData *auxdata;
	TButtonCompoContext *ctx = (TButtonCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_BUTTON);

	SLIM_ENTER(TButtonCompo_HandleInitialize);

	auxdata = TButtonCompo_LockAuxData(self, ctx);
	auxdata->fStateFlag = 0;
	auxdata->fType = (slim_int)in_auxarg;
	auxdata->fStyle = TWave_ButtonCompo_ClassStyle(TWnd_Wave(self), auxdata->fType);
	TButtonCompo_UnlockAuxData(self, ctx);
	return WAVE_BASE_WBP(self, &ctx->fPushClass, in_event);
}

static slim_bool
TButtonCompo_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	SLIM_ENTER(TButtonCompo_HandlePaint);

	TButtonCompo_Draw(self, in_g);
	return slim_true;
}

static slim_bool
TButtonCompo_HandleKeyPress(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	TButtonCompoContext *ctx = (TButtonCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_BUTTON);
	slim_int type;

	SLIM_ENTER(TButtonCompo_HandleKeyPress);

	SLIM_ASSERT(TWnd_IsEnabled(self));

	if (in_keycode != SLIM_VK_ENTER) {
		return slim_false;
	}

	if (TWave_CaptureWnd(TWnd_Wave(self)) == self) {
		TWave_ReleaseCapture(TWnd_Wave(self));
	}

	TButtonCompo_SetHighlight(self, slim_true);
	TWnd_SetCapture(self);

	type = TButtonCompo_LocateAuxData(self, ctx)->fType;
	TButtonCompo_UnlocateAuxData(self, ctx);
	switch (type) {
	case WAVE_BUTTONCOMPO_TYPE_PUSH:
		TButtonCompo_SendActionEvent(self, WAVE_COMPO_TYPE_BUTTON, slim_true);
		break;
	case WAVE_BUTTONCOMPO_TYPE_CHECKBOX:
		TButtonCompo_SendActionEvent(self, WAVE_COMPO_TYPE_CHECKBOX, TButtonCompo_ReverseChecked(self));
		break;
	case WAVE_BUTTONCOMPO_TYPE_RADIO:
		if (!TButtonCompo_IsChecked(self)) {
			TButtonCompo_SendActionEvent(self, WAVE_COMPO_TYPE_RADIOBUTTON, TButtonCompo_ReverseChecked(self));
		}else{
			TButtonCompo_SendActionEvent(self, WAVE_COMPO_TYPE_RADIOBUTTON, slim_true);
		}
		break;
	}

	return slim_true;
}

static slim_bool
TButtonCompo_HandleKeyRelease(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	SLIM_ENTER(TButtonCompo_HandleKeyRelease);

	SLIM_ASSERT(TWnd_IsEnabled(self));

	if (in_keycode != SLIM_VK_ENTER) {
		return slim_false;
	}

	if (TWave_CaptureWnd(TWnd_Wave(self)) == self) {
		TWave_ReleaseCapture(TWnd_Wave(self));
	}

	TButtonCompo_SetHighlight(self, slim_false);

	return slim_true;
}

static slim_bool
TButtonCompo_HandleMouseDown(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	SLIM_ENTER(TButtonCompo_HandleMouseDown);

	if (!TWave_Event_IsMainMouseButton(TWnd_Wave(self), in_event))
		return slim_false;
	if (TWnd_IsEnabled(self)) {
		TWnd_SetCapture(self);
		TButtonCompo_SetHighlight(self, slim_true);
	}
	return slim_true;
}

static slim_bool
TButtonCompo_HandleMouseUp(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	slim_int stateflag;
	TButtonCompoContext *ctx = (TButtonCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_BUTTON);

	/* Note:  this function is called on MouseUp/FrameMouseUp Event */
	SLIM_ENTER(TButtonCompo_HandleMouseUp);

	if (!TWave_Event_IsMainMouseButton(TWnd_Wave(self), in_event))
		return slim_false;
	if (TWave_CaptureWnd(TWnd_Wave(self)) == self) {
		TWave_ReleaseCapture(TWnd_Wave(self));
		stateflag = TButtonCompo_LocateAuxData(self, ctx)->fStateFlag;
		TButtonCompo_UnlocateAuxData(self, ctx);
		if ((stateflag & WAVE_BUTTONCOMPO_STATE_HIGHLIGHT) != 0) {
			TButtonCompo_SetHighlight(self, slim_false);
 			if (in_event->fID == SLIM_EVENT_MOUSEUP && TWnd_IsEnabled(self)) {
				slim_int type;

				type = TButtonCompo_LocateAuxData(self, ctx)->fType;
				TButtonCompo_UnlocateAuxData(self, ctx);
				switch (type) {
				case WAVE_BUTTONCOMPO_TYPE_PUSH:
					TButtonCompo_SendActionEvent(self, WAVE_COMPO_TYPE_BUTTON, slim_true);
					break;
				case WAVE_BUTTONCOMPO_TYPE_CHECKBOX:
					TButtonCompo_SendActionEvent(self, WAVE_COMPO_TYPE_CHECKBOX, TButtonCompo_ReverseChecked(self));
					break;
				case WAVE_BUTTONCOMPO_TYPE_RADIO:
					if (!TButtonCompo_IsChecked(self)) {
						TButtonCompo_SendActionEvent(self, WAVE_COMPO_TYPE_RADIOBUTTON, TButtonCompo_ReverseChecked(self));
					}
					break;
				}
			}
		}
	}
	return slim_true;
}

static slim_bool
TButtonCompo_HandleMouseEnter(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	SLIM_ENTER(TButtonCompo_HandleMouseEnter);

	if (TWave_CaptureWnd(TWnd_Wave(self)) == self) {
		TButtonCompo_SetHighlight(self, slim_true);
	}
	return slim_true;
}

static slim_bool
TButtonCompo_HandleMouseExit(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	SLIM_ENTER(TButtonCompo_HandleMouseExit);

	if (TWave_CaptureWnd(TWnd_Wave(self)) == self) {
		TButtonCompo_SetHighlight(self, slim_false);
	}
	return slim_true;
}

static slim_bool
TButtonCompo_HandleGotFocus(TWnd self, TWnd in_wnd, TEvent *in_event)
{
	SLIM_ENTER(TButtonCompo_HandleGotFocus);

	TButtonCompo_SetFocused(self, slim_true);
	return slim_false; /* do event bubbling. */
}

static slim_bool
TButtonCompo_HandleLostFocus(TWnd self, TWnd in_wnd, TEvent *in_event)
{
	SLIM_ENTER(TButtonCompo_HandleLostFocus);

	if (TWave_CaptureWnd(TWnd_Wave(self)) == self) {
		TWave_ReleaseCapture(TWnd_Wave(self));
		TButtonCompo_SetHighlight(self, slim_false);
	}
	TButtonCompo_SetFocused(self, slim_false);
	return slim_false; /* do event bubbling. */
}

static slim_bool
TButtonCompo_HandleEnable(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TButtonCompo_HandleEnable);

	TButtonCompo_InvalSelf(self);
	return slim_true;
}

static slim_bool
TButtonCompo_HandleDisable(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TButtonCompo_HandleDisable);

	if (TWave_CaptureWnd(TWnd_Wave(self)) == self) {
		TWave_ReleaseCapture(TWnd_Wave(self));
		TButtonCompo_SetHighlight(self, slim_false);
	}
	TButtonCompo_InvalSelf(self);
	return slim_true;
}

#ifdef SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE
static slim_bool
TButtonCompo_HandleUpdateGuidance(TWnd self, TEvent *inout_event)
{
	TButtonCompoContext *ctx = (TButtonCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_BUTTON);
	TButtonCompoAuxData *auxdata = TButtonCompo_LocateAuxData(self, ctx);
	slim_bool focused = ((auxdata->fStateFlag & WAVE_BUTTONCOMPO_STATE_FOCUSED) != 0) ? slim_true : slim_false;
	slim_int type = auxdata->fType;
	TButtonCompo_UnlocateAuxData(self, ctx);

	SLIM_ENTER(TButtonCompo_HandleUpdateGuidance);

/*	SLIM_DP(("*** TButtonCompo_HandleUpdateGuidance : %08x", self)); */

	/* If someone already set guidance information, preserve this */
	inout_event->fKeyCode &= ~SLIM_GUIDANCE_ENTER;
	if (focused)
		inout_event->fKeyCode |= SLIM_GUIDANCE_ENTER;
	inout_event->fKeyChar |= SLIM_GUIDANCE_ENTER;
	switch (type) {
	case WAVE_BUTTONCOMPO_TYPE_PUSH:
		inout_event->fModifiers = WAVE_COMPO_TYPE_BUTTON;
		break;
	case WAVE_BUTTONCOMPO_TYPE_CHECKBOX:
		inout_event->fModifiers = WAVE_COMPO_TYPE_CHECKBOX;
		break;
	case WAVE_BUTTONCOMPO_TYPE_RADIO:
		inout_event->fModifiers = WAVE_COMPO_TYPE_RADIOBUTTON;
		break;
	}
	inout_event->fArg = self;

	SLIM_ASSERT(TWnd_Parent(self) != slim_nil);
	return slim_false;
}
#endif

/* class's window behavior function */

static slim_bool
TButtonCompo_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TButtonCompo_WndBehaviorProc);

	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_INITIALIZE, in_event, TButtonCompo_HandleInitialize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TButtonCompo_HandlePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYPRESS, in_event, TButtonCompo_HandleKeyPress);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYRELEASE, in_event, TButtonCompo_HandleKeyRelease);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEDOWN, in_event, TButtonCompo_HandleMouseDown);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEUP, in_event, TButtonCompo_HandleMouseUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEMOUSEUP, in_event, TButtonCompo_HandleMouseUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEENTER, in_event, TButtonCompo_HandleMouseEnter);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEEXIT, in_event, TButtonCompo_HandleMouseExit);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_GOTFOCUS, in_event, TButtonCompo_HandleGotFocus);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_LOSTFOCUS, in_event, TButtonCompo_HandleLostFocus);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_ENABLE, in_event, TButtonCompo_HandleEnable);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_DISABLE, in_event, TButtonCompo_HandleDisable);
#ifdef SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_UPDATEGUIDANCE, in_event, TButtonCompo_HandleUpdateGuidance);
#endif
	default:
		{
			TButtonCompoContext *ctx = (TButtonCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_BUTTON);
			return WAVE_BASE_WBP(self, &ctx->fPushClass, in_event);
		}
	}
}

/* API */

TWndClass *
TWave_ButtonCompo_RegisterClass(TWave *in_wave)
{
	TButtonCompoStyle *compostyle;
	TButtonCompoContext *ctx;

	SLIM_ENTER(TWave_ButtonCompo_RegisterClass);

	ctx = slim_memory_alloc(sizeof(TButtonCompoContext));
	if (ctx == slim_nil)
		return slim_nil;
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_BUTTON, (slim_opaque)ctx);

	/* class style initialize */
	/* push */
	compostyle = &ctx->fPushStyle;
	compostyle->fMargin[SLIM_EDGE_LEFT] = WAVE_BUTTONCOMPO_MARGIN;
	compostyle->fMargin[SLIM_EDGE_TOP] = WAVE_BUTTONCOMPO_MARGIN;
	compostyle->fMargin[SLIM_EDGE_RIGHT] = WAVE_BUTTONCOMPO_MARGIN;
	compostyle->fMargin[SLIM_EDGE_BOTTOM] = WAVE_BUTTONCOMPO_MARGIN;
	compostyle->fTextMargin[SLIM_EDGE_LEFT] = WAVE_BUTTONCOMPO_TEXTMARGIN;
	compostyle->fTextMargin[SLIM_EDGE_TOP] = WAVE_BUTTONCOMPO_TEXTMARGIN;
	compostyle->fTextMargin[SLIM_EDGE_RIGHT] = WAVE_BUTTONCOMPO_TEXTMARGIN;
	compostyle->fTextMargin[SLIM_EDGE_BOTTOM] = WAVE_BUTTONCOMPO_TEXTMARGIN;
	compostyle->fBorder = WAVE_BUTTONCOMPO_PUSH_BORDER;
	compostyle->fSurfaceColor[0] = SLIM_COLOR_LIGHTGRAY;
	compostyle->fSurfaceColor[1] = SLIM_COLOR_GRAY;
	compostyle->fSurfaceColor[2] = SLIM_COLOR_LIGHTGRAY;
	compostyle->fTextColor[0] = SLIM_COLOR_BLACK;
	compostyle->fTextColor[1] = SLIM_COLOR_WHITE;
	compostyle->fDisabledTextColor[0] = SLIM_COLOR_GRAY;
	compostyle->fDisabledTextColor[1] = SLIM_COLOR_WHITE;

	/* checkbox */
	compostyle = &ctx->fCheckboxStyle;
	compostyle->fMargin[0] = WAVE_BUTTONCOMPO_MARGIN;
	compostyle->fMargin[1] = WAVE_BUTTONCOMPO_MARGIN;
	compostyle->fMargin[2] = WAVE_BUTTONCOMPO_MARGIN;
	compostyle->fMargin[3] = WAVE_BUTTONCOMPO_MARGIN;
	compostyle->fTextMargin[0] = WAVE_BUTTONCOMPO_TEXTMARGIN;
	compostyle->fTextMargin[1] = WAVE_BUTTONCOMPO_TEXTMARGIN;
	compostyle->fTextMargin[2] = WAVE_BUTTONCOMPO_TEXTMARGIN;
	compostyle->fTextMargin[3] = WAVE_BUTTONCOMPO_TEXTMARGIN;
	compostyle->fBorder = WAVE_BUTTONCOMPO_CHECKBOX_BORDER;
	compostyle->fSurfaceColor[0] = SLIM_COLOR_WHITE;
	compostyle->fSurfaceColor[1] = SLIM_COLOR_GRAY;
	compostyle->fSurfaceColor[2] = SLIM_COLOR_LIGHTGRAY;
	compostyle->fStyle.fCheckbox.fCheckColor = SLIM_COLOR_BLACK;
	compostyle->fTextColor[0] = SLIM_COLOR_BLACK;
	compostyle->fTextColor[1] = SLIM_COLOR_BLACK;
	compostyle->fDisabledTextColor[0] = SLIM_COLOR_GRAY;
	compostyle->fDisabledTextColor[1] = SLIM_COLOR_WHITE;

	/* radio */
	compostyle = &ctx->fRadioStyle;
	compostyle->fMargin[0] = WAVE_BUTTONCOMPO_MARGIN;
	compostyle->fMargin[1] = WAVE_BUTTONCOMPO_MARGIN;
	compostyle->fMargin[2] = WAVE_BUTTONCOMPO_MARGIN;
	compostyle->fMargin[3] = WAVE_BUTTONCOMPO_MARGIN;
	compostyle->fTextMargin[0] = WAVE_BUTTONCOMPO_TEXTMARGIN;
	compostyle->fTextMargin[1] = WAVE_BUTTONCOMPO_TEXTMARGIN;
	compostyle->fTextMargin[2] = WAVE_BUTTONCOMPO_TEXTMARGIN;
	compostyle->fTextMargin[3] = WAVE_BUTTONCOMPO_TEXTMARGIN;
	compostyle->fBorder = WAVE_BUTTONCOMPO_RADIO_BORDER;
	compostyle->fStyle.fRadio.fPadding = WAVE_BUTTONCOMPO_RADIO_PADDING;
	compostyle->fSurfaceColor[0] = SLIM_COLOR_WHITE;
	compostyle->fSurfaceColor[1] = SLIM_COLOR_GRAY;
	compostyle->fSurfaceColor[2] = SLIM_COLOR_LIGHTGRAY;
	compostyle->fStyle.fRadio.fCheckColor = SLIM_COLOR_BLACK;
	compostyle->fTextColor[0] = SLIM_COLOR_BLACK;
	compostyle->fTextColor[1] = SLIM_COLOR_BLACK;
	compostyle->fDisabledTextColor[0] = SLIM_COLOR_GRAY;
	compostyle->fDisabledTextColor[1] = SLIM_COLOR_WHITE;

	ctx->fPushClassHandle = TWave_WndClass_Register(in_wave, &ctx->fPushClass, -1,
										sizeof(TButtonCompoAuxData), TButtonCompo_WndBehaviorProc);
	ctx->fPushClass.fClassStyle = (slim_opaque)&ctx->fPushStyle;
	TWave_WndClass_SetClassName(in_wave, ctx->fPushClassHandle, SLIM_T("Push"));
	ctx->fCheckboxClassHandle = TWave_WndClass_Register(in_wave, &ctx->fCheckboxClass, -1,
										sizeof(TButtonCompoAuxData), TButtonCompo_WndBehaviorProc);
	ctx->fCheckboxClass.fClassStyle = (slim_opaque)&ctx->fCheckboxStyle;
	TWave_WndClass_SetClassName(in_wave, ctx->fCheckboxClassHandle, SLIM_T("Checkbox"));
	ctx->fRadioClassHandle = TWave_WndClass_Register(in_wave, &ctx->fRadioClass, -1,
										sizeof(TButtonCompoAuxData), TButtonCompo_WndBehaviorProc);
	ctx->fRadioClass.fClassStyle = (slim_opaque)&ctx->fRadioStyle;
	TWave_WndClass_SetClassName(in_wave, ctx->fRadioClassHandle, SLIM_T("Radio"));
	return &ctx->fPushClass;
}

void
TWave_ButtonCompo_UnregisterClass(TWave *in_wave)
{
	TButtonCompoContext *ctx = (TButtonCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_BUTTON);
	if (ctx)
		slim_memory_free(ctx);
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_BUTTON, slim_nil);
}

TButtonCompoStyle *
TWave_ButtonCompo_ClassStyle(TWave *in_wave, slim_int in_type)
{
	TButtonCompoContext *ctx = (TButtonCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_BUTTON);
	SLIM_ENTER(TWave_ButtonCompo_ClassStyle);

	switch (in_type) {
	case WAVE_BUTTONCOMPO_TYPE_PUSH:
		return (TButtonCompoStyle *)TWave_WndClass_ClassStyle(in_wave, ctx->fPushClassHandle);
	case WAVE_BUTTONCOMPO_TYPE_CHECKBOX:
		return (TButtonCompoStyle *)TWave_WndClass_ClassStyle(in_wave, ctx->fCheckboxClassHandle);
	case WAVE_BUTTONCOMPO_TYPE_RADIO:
		return (TButtonCompoStyle *)TWave_WndClass_ClassStyle(in_wave, ctx->fRadioClassHandle);
	}
	return slim_nil;
}

TButtonCompoStyle *
TWave_ButtonCompo_ClassDefaultStyle(TWave *in_wave, slim_int in_type)
{
	TButtonCompoContext *ctx = (TButtonCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_BUTTON);
	SLIM_ENTER(TWave_ButtonCompo_ClassDefaultStyle);

	switch (in_type) {
	case WAVE_BUTTONCOMPO_TYPE_PUSH:
		return (TButtonCompoStyle *)&ctx->fPushStyle;
	case WAVE_BUTTONCOMPO_TYPE_CHECKBOX:
		return (TButtonCompoStyle *)&ctx->fCheckboxStyle;
	case WAVE_BUTTONCOMPO_TYPE_RADIO:
		return (TButtonCompoStyle *)&ctx->fRadioStyle;
	}
	return slim_nil;
}

TWnd
TWave_ButtonCompo_New(TWave *in_wave, TWnd in_parent, TRect *in_bounds, slim_char *in_title, slim_int in_titlelen, slim_int in_type)
{
	SLIM_ENTER(TWave_ButtonCompo_New);
	return TWave_ButtonCompo_NewWithFlag(in_wave, in_parent, in_bounds, in_title, in_titlelen, in_type, 0, 0);
}
TWnd
TWave_ButtonCompo_NewWithFlag(TWave *in_wave, TWnd in_parent, TRect *in_bounds, slim_char *in_title, slim_int in_titlelen, slim_int in_type, slim_int in_wndflag_mask, slim_int in_wndflag)
{
	TButtonCompoContext *ctx = (TButtonCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_BUTTON);
	TWnd ret;
	slim_int id;
	slim_int default_flag = WAVE_WNDFLAG_VISIBLE | WAVE_WNDFLAG_CHILD;
	slim_int flag;

	SLIM_ENTER(TWave_ButtonCompo_NewWithFlag);

	SLIM_ASSERT(in_type >= WAVE_BUTTONCOMPO_TYPE_PUSH && in_type < WAVE_BUTTONCOMPO_TYPES);

	flag = (default_flag & (~in_wndflag_mask)) | (in_wndflag_mask & in_wndflag);
	switch (in_type) {
	case WAVE_BUTTONCOMPO_TYPE_PUSH:
		ret = TWave_Wnd_New(in_wave, in_parent, &ctx->fPushClass, in_title, in_titlelen,
			flag, in_bounds, (slim_opaque)in_type);
		id = WAVE_SKIN_PUSH;
		break;
	case WAVE_BUTTONCOMPO_TYPE_CHECKBOX:
		ret = TWave_Wnd_New(in_wave, in_parent, &ctx->fCheckboxClass, in_title, in_titlelen,
			flag, in_bounds, (slim_opaque)in_type);
		id = WAVE_SKIN_CHECKBOX;
		break;
	case WAVE_BUTTONCOMPO_TYPE_RADIO:
		ret = TWave_Wnd_New(in_wave, in_parent, &ctx->fRadioClass, in_title, in_titlelen,
			flag, in_bounds, (slim_opaque)in_type);
		id = WAVE_SKIN_RADIO;
		break;
	default:
		ret = slim_nil;
	}
	if (ret != slim_nil) 
		TWnd_SetSkinID(ret, id);
	return ret;
}

TButtonCompoStyle *
TButtonCompo_Style(TWnd self)
{
	TButtonCompoAuxData *auxdata;
	TButtonCompoStyle *compostyle;
	TButtonCompoContext *ctx = (TButtonCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_BUTTON);

	SLIM_ENTER(TButtonCompo_Style);

	auxdata = TButtonCompo_LocateAuxData(self, ctx);
	compostyle = auxdata->fStyle;
	TButtonCompo_UnlocateAuxData(self, ctx);
	return compostyle;
}

TButtonCompoStyle *
TButtonCompo_SetStyle(TWnd self, TButtonCompoStyle *in_style)
{
	TButtonCompoAuxData *auxdata;
	TButtonCompoStyle *compostyle;
	TButtonCompoContext *ctx = (TButtonCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_BUTTON);

	SLIM_ENTER(TButtonCompo_SetStyle);

	auxdata = TButtonCompo_LocateAuxData(self, ctx);
	compostyle = auxdata->fStyle;
	auxdata->fStyle = in_style;
	TButtonCompo_UnlocateAuxData(self, ctx);
	return compostyle;
}

slim_bool
TButtonCompo_IsChecked(TWnd self)
{
	TButtonCompoAuxData *auxdata;
	slim_bool checked;
	TButtonCompoContext *ctx = (TButtonCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_BUTTON);

	SLIM_ENTER(TButtonCompo_IsChecked);

	auxdata = TButtonCompo_LocateAuxData(self, ctx);
	checked = ((auxdata->fStateFlag & WAVE_BUTTONCOMPO_STATE_CHECKED) != 0) ? slim_true : slim_false;
	TButtonCompo_UnlocateAuxData(self, ctx);
	return checked;
}

void
TButtonCompo_SetChecked(TWnd self, slim_bool in_checked)
{
	TButtonCompoAuxData *auxdata;
	slim_bool checked;
	TButtonCompoContext *ctx = (TButtonCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_BUTTON);

	SLIM_ENTER(TButtonCompo_SetChecked);

	auxdata = TButtonCompo_LockAuxData(self, ctx);
	checked = ((auxdata->fStateFlag & WAVE_BUTTONCOMPO_STATE_CHECKED) != 0) ? slim_true : slim_false;
	if (checked != in_checked) {
		auxdata->fStateFlag ^= WAVE_BUTTONCOMPO_STATE_CHECKED;
		TButtonCompo_InvalSelf(self);
	}
	TButtonCompo_UnlockAuxData(self, ctx);
}

slim_bool
TButtonCompo_ReverseChecked(TWnd self)
{
	slim_bool checked, radio;
	TButtonCompoAuxData *auxdata;
	TButtonCompoContext *ctx = (TButtonCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_BUTTON);

	SLIM_ENTER(TButtonCompo_ReverseChecked);

	auxdata = TButtonCompo_LocateAuxData(self, ctx);
	auxdata->fStateFlag ^= WAVE_BUTTONCOMPO_STATE_CHECKED;
	checked = ((auxdata->fStateFlag & WAVE_BUTTONCOMPO_STATE_CHECKED) != 0) ? slim_true : slim_false;
	radio = auxdata->fType == WAVE_BUTTONCOMPO_TYPE_RADIO;
	TButtonCompo_UnlocateAuxData(self, ctx);
	TButtonCompo_InvalSelf(self);

	if (radio) {
		TWnd sibling;
		slim_bool need_inval;
		/* reverse check for all radio in same group */

		if (!(TWnd_Flag(self) & WAVE_WNDFLAG_GROUP)) {
			sibling = TWnd_PrevSibling(self);
			while (sibling != slim_nil) {
				if (TWnd_IsInstanceOf(sibling, ctx->fRadioClassHandle)) {
					auxdata = TButtonCompo_LocateAuxData(sibling, ctx);
					need_inval = (auxdata->fStateFlag & WAVE_BUTTONCOMPO_STATE_CHECKED);
					auxdata->fStateFlag &= ~WAVE_BUTTONCOMPO_STATE_CHECKED;
					TButtonCompo_UnlocateAuxData(sibling, ctx);
					if (need_inval)
						TButtonCompo_InvalSelf(sibling);
				}
				if (TWnd_Flag(sibling) & WAVE_WNDFLAG_GROUP)
					break;
				sibling = TWnd_PrevSibling(sibling);
			}
		}
		sibling = TWnd_NextSibling(self);
		while (sibling != slim_nil) {
			if (TWnd_Flag(sibling) & WAVE_WNDFLAG_GROUP)
				break;
			if (TWnd_IsInstanceOf(sibling, ctx->fRadioClassHandle)) {
				auxdata = TButtonCompo_LocateAuxData(sibling, ctx);
				need_inval = (auxdata->fStateFlag & WAVE_BUTTONCOMPO_STATE_CHECKED);
				auxdata->fStateFlag &= ~WAVE_BUTTONCOMPO_STATE_CHECKED;
				TButtonCompo_UnlocateAuxData(sibling, ctx);
				if (need_inval)
					TButtonCompo_InvalSelf(sibling);
			}
			sibling = TWnd_NextSibling(sibling);
		}
	}
	return checked;
}

TWndClassHandle
TWave_ButtonCompo_ClassHandle(TWave *in_wave, slim_int in_type)
{
	TButtonCompoContext *ctx = (TButtonCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_BUTTON);
	SLIM_ASSERT(in_type >= WAVE_BUTTONCOMPO_TYPE_PUSH && in_type < WAVE_BUTTONCOMPO_TYPES);
	switch (in_type) {
	case WAVE_BUTTONCOMPO_TYPE_PUSH:
		return ctx->fPushClassHandle;
	case WAVE_BUTTONCOMPO_TYPE_CHECKBOX:
		return ctx->fCheckboxClassHandle;
	case WAVE_BUTTONCOMPO_TYPE_RADIO:
		return ctx->fRadioClassHandle;
	}
	return -1;
}

void
TWave_ButtonCompo_MinSize(TWave *in_wave, TGUIStyle *in_guistyle, TButtonCompoStyle *in_style, slim_int in_type, TRect *out_rect, TRect *out_trect)
{
	TRect r, tr;

	TRect_SetXYWH(&r, 0, 0, 0, 0);
	TRect_SetXYWH(&tr, 0, 0, 0, 0);
	if (in_style == slim_nil)
		in_style = TWave_ButtonCompo_ClassStyle(in_wave, in_type);
	switch (in_type) {
	case WAVE_BUTTONCOMPO_TYPE_CHECKBOX:
		r.fWidth = WAVE_EDGE_WIDTH(in_style->fMargin) + in_style->fBorder * 2;
		r.fHeight = WAVE_EDGE_HEIGHT(in_style->fMargin) + in_style->fBorder * 2;
		tr.fWidth = r.fWidth + WAVE_EDGE_WIDTH(in_style->fTextMargin);
		tr.fHeight = r.fHeight + WAVE_EDGE_HEIGHT(in_style->fTextMargin);
		break;
	case WAVE_BUTTONCOMPO_TYPE_RADIO:
		r.fWidth = WAVE_EDGE_WIDTH(in_style->fMargin) + (in_style->fBorder + in_style->fStyle.fRadio.fPadding + 1) * 2;
		r.fHeight = WAVE_EDGE_HEIGHT(in_style->fMargin) + (in_style->fBorder + in_style->fStyle.fRadio.fPadding + 1) * 2;
		tr.fWidth = WAVE_EDGE_WIDTH(in_style->fMargin) + WAVE_EDGE_WIDTH(in_style->fTextMargin);
		tr.fHeight = WAVE_EDGE_HEIGHT(in_style->fMargin) + WAVE_EDGE_HEIGHT(in_style->fTextMargin);
		break;
	case WAVE_BUTTONCOMPO_TYPE_PUSH:
		r.fWidth = WAVE_EDGE_WIDTH(in_style->fMargin) + WAVE_EDGE_WIDTH(in_style->fTextMargin) + in_style->fBorder * 2;
		r.fHeight = WAVE_EDGE_HEIGHT(in_style->fMargin) + WAVE_EDGE_HEIGHT(in_style->fTextMargin) + in_style->fBorder * 2;
		tr.fWidth = r.fWidth;
		tr.fHeight = r.fHeight;
		break;
	}
	TRect_SetRect(out_rect, &r);
	TRect_SetRect(out_trect, &tr);
}

slim_int
TButtonCompo_State(TWnd self)
{
	slim_int state;
	TButtonCompoContext *ctx = (TButtonCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_BUTTON);

	SLIM_ENTER(TButtonCompo_State);

	state = TButtonCompo_LocateAuxData(self, ctx)->fStateFlag;
	TButtonCompo_UnlocateAuxData(self, ctx);

	return state;
}

slim_int
TButtonCompo_Type(TWnd self)
{
	slim_int type;
	TButtonCompoContext *ctx = (TButtonCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_BUTTON);

	SLIM_ENTER(TButtonCompo_Type);

	type = TButtonCompo_LocateAuxData(self, ctx)->fType;
	TButtonCompo_UnlocateAuxData(self, ctx);

	return type;
}

