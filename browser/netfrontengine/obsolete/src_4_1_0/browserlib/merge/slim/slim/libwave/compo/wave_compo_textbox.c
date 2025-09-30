/*
	wave_compo_textbox.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwave.h>
#ifdef WAVE_CONFIG_USE_RTL
#include <slim/basis/bidi.h>
#endif

/* macro */

#define WAVE_TEXTBOXCOMPO_MARGIN		1
#define WAVE_TEXTBOXCOMPO_BORDER		2
#define WAVE_TEXTBOXCOMPO_TEXTMARGIN	0
#define WAVE_TEXTBOXCOMPO_LINESKIP		2

#define	WAVE_TEXTBOXCOMPO_PASSWORDSTYLE_ECHOCHAR SLIM_C('*')

/* type */

struct TTextBoxCompoAuxData_ {
	slim_int fStateFlag;
	TTextBoxCompoStyle *fStyle;
	TTextBoxCompoMode *fMode;
	TTextBox fTextBox;	
	TRect fCaretRect;
	slim_int fSelectableRangeStart;
	slim_int fSelectableRangeLength;
	slim_int fFormatRestrictionType;
	slim_opaque fFormatRestrictionArg;
#ifdef WAVE_CONFIG_USE_RTL
	slim_int fTextFieldOffset;
#endif
};
typedef struct TTextBoxCompoAuxData_ TTextBoxCompoAuxData;

#define WAVE_TEXTBOXCOMPO_FOCUSED		0x0001 /* for fStateFlag */
#define	WAVE_TEXTBOXCOMPO_EDITING		0x0002
#define	WAVE_TEXTBOXCOMPO_ALWAYS_SHOWCARET	0x0004
#define	WAVE_TEXTBOXCOMPO_NOLOSE_EDITING	0x0008

struct TTextBoxCompoContext_ {
	TWndClassHandle fTextBoxCompoClassHandle;
	TWndClass fTextBoxCompoClass;
	TTextBoxCompoStyle fTextBoxCompoClassStyle;
	TTextBoxCompoMode fTextBoxCompoClassMode;
	TTextBoxCompoMode fTextBoxCompoPasswordClassMode;
};
typedef struct TTextBoxCompoContext_ TTextBoxCompoContext;

/* variable */

/* TTextBox's CallBacks */

SLIM_PRIVATE slim_bool
iTTextBoxWave_CbSendEvent(iTTextBox *iself, TEvent *in_ev);
SLIM_PRIVATE slim_int
iTTextBoxWave_CbNotify(iTTextBox *iself, slim_int in_status, slim_opaque in_arg);
SLIM_PRIVATE slim_int
iTTextBoxWave_CbDrawSS(iTTextBox *iself,
					   slim_opaque in_g,
					   slim_int in_x, slim_int in_y,
					   slim_char *in_s, slim_int in_len, TTextBoxAttr in_attr, slim_bool in_selected);
SLIM_PRIVATE slim_int
iTTextBoxWave_CbWidthEachChars(iTTextBox *iself,
							   slim_char *in_str, slim_int in_len,
							   slim_int *out_array);
SLIM_PRIVATE void
iTTextBoxWave_CbCaretRect(iTTextBox *iself, TRect *in_rect, slim_char *in_s, TRect *out_rect);
SLIM_PRIVATE void
iTTextBoxWave_CbDrawCaret(iTTextBox *iself, slim_opaque in_g, TRect *in_rect, slim_char *in_s);
SLIM_PRIVATE void
iTTextBoxWave_CbFillBG(iTTextBox *iself, slim_opaque in_g, TRect *in_rect, slim_bool in_is_caret_line);
SLIM_PRIVATE void
iTTextBoxWave_CbInvalRect(iTTextBox *iself, TRect *in_rect);
SLIM_PRIVATE void
iTTextBoxWave_CbVisibleRect(iTTextBox *iself, slim_opaque in_g, TRect *out_rect);
SLIM_PRIVATE void
iTTextBoxWave_CbSetVScrollbar(iTTextBox *iself,
							slim_int in_length,
							slim_int in_pos, slim_int in_size);

SLIM_ROM SLIM_PRIVATE TTextBoxCBT cWave_TextBoxCompoCBT = {
	iTTextBoxWave_CbSendEvent,
	iTTextBoxWave_CbNotify, 
	iTTextBoxWave_CbDrawSS,
	iTTextBoxWave_CbWidthEachChars,
	iTTextBoxWave_CbCaretRect,
	iTTextBoxWave_CbDrawCaret,
	iTTextBoxWave_CbFillBG,
	iTTextBoxWave_CbInvalRect,
	iTTextBoxWave_CbVisibleRect,
	iTTextBoxWave_CbSetVScrollbar,
};

/* function */

#define TTextBoxCompo_LockAuxData(self, ctx)		((TTextBoxCompoAuxData *)(TWnd_LockAuxData((self), &ctx->fTextBoxCompoClass)))
#define TTextBoxCompo_UnlockAuxData(self, ctx)		(TWnd_UnlockAuxData((self)))
#define TTextBoxCompo_LocateAuxData(self, ctx)		((TTextBoxCompoAuxData *)(TWnd_LocateAuxData((self), &ctx->fTextBoxCompoClass)))
#define TTextBoxCompo_UnlocateAuxData(self, ctx)	(TWnd_UnlocateAuxData((self)))

static slim_bool TTextBoxCompo_HandleCalcContentRect(TWnd self, TRect *in_frame, TRect *out_content, TEvent *in_event);

static slim_bool TTextBoxCompo_HandleFramePaint(TWnd self, TGraphics *in_g, TEvent *in_event);
static slim_bool TTextBoxCompo_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event);
static slim_bool TTextBoxCompo_HandleKeyPress(TWnd self,  slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event);
static slim_bool TTextBoxCompo_HandleMouseDown(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event);

static slim_bool TTextBoxCompo_HandleScrollLineUp(TWnd self, slim_bool in_horizontal, TEvent *in_event);
static slim_bool TTextBoxCompo_HandleScrollLineDown(TWnd self, slim_bool in_horizontal, TEvent *in_event);
static slim_bool TTextBoxCompo_HandleScrollPageUp(TWnd self, slim_bool in_horizontal, TEvent *in_event);
static slim_bool TTextBoxCompo_HandleScrollPageDown(TWnd self, slim_bool in_horizontal, TEvent *in_event);
static slim_bool TTextBoxCompo_HandleScrollAbsolute(TWnd self, slim_bool in_horizontal, slim_int in_pos, TEvent *in_event);

static slim_bool TTextBoxCompo_HandleShow(TWnd self, TEvent *in_event);
static slim_bool TTextBoxCompo_HandleHide(TWnd self, TEvent *in_event);
static slim_bool TTextBoxCompo_HandleEnable(TWnd self, TEvent *in_event);
static slim_bool TTextBoxCompo_HandleDisable(TWnd self, TEvent *in_event);

static slim_bool TTextBoxCompo_SendActionEvent(TWnd self, slim_int in_action, slim_int in_flag);

/* TTextBox's APIs */

#define iTTextBox_TWnd(iself) ((TWnd)iTTextBox_Wnd(iself))
#define iTTextBox_SetTWnd(iself,in_wnd) iTTextBox_SetWnd(iself,(slim_opaque)(in_wnd))

/* TextBox Call Backs */

SLIM_PRIVATE slim_bool
iTTextBoxWave_CbSendEvent(iTTextBox *iself, TEvent *in_ev)
{
	TWnd wnd;

	wnd = iTTextBox_TWnd(iself);
	in_ev->fTarget = wnd;
	TWnd_SendEvent(wnd, in_ev);
	return slim_true;
}

SLIM_PRIVATE slim_int
iTTextBoxWave_CbNotify(iTTextBox *iself, slim_int in_status, slim_opaque in_arg)
{
	return 0;
}

SLIM_PRIVATE slim_int
iTTextBoxWave_CbDrawSS(iTTextBox *iself,
					slim_opaque in_g, 
					slim_int in_x, slim_int in_y,
					slim_char *in_s, slim_int in_len, TTextBoxAttr in_attr, slim_bool in_selected)
{
	TWnd wnd = iTTextBox_TWnd(iself);
	TRect clip, oclip;
	TGraphics *g = (TGraphics *)in_g;
	TColor tc;
	TFont font;
	TFontMetrics met;
	TTextBoxCompoAuxData *auxdata;
	TWave *wave = TWnd_Wave(wnd);
	slim_bool focused;
	slim_int cw;
#ifdef WAVE_CONFIG_USE_RTL
	TString string;
	TString bidi_text = slim_nil;
	slim_int bidi_flag;
	slim_bool is_field;
	slim_int offset;
	slim_bool need_reorder = slim_true;
#else
	TRect r;
	slim_int style;
#endif
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(wave, WAVE_CLASSCONTEXT_TEXTBOX);

	focused = (TWave_FocusWnd(wave) == wnd);
	font = TGraphics_Font(g);
	TGraphics_FontMetrics(g, font, &met);
#ifdef WAVE_CONFIG_USE_RTL
	is_field = (TTextBoxCompo_Type(wnd) == WAVE_TEXTBOXCOMPO_TYPE_FIELD);
	if (is_field) {
		if (TTextBoxCompo_IsPasswordStyle(wnd)) {
			slim_int length;
			slim_char *buf;

			/* make echo char string */
			length = iTTextBox_Length(iself);
			string = String_NewSS(slim_nil, length);
			if (string == slim_nil) {
				return 0;
			}
			buf = TString_Lock(string);
			slim_memset(buf, TTextBoxCompo_Mode(wnd)->fEchoChar, length);
			buf[length] = SLIM_C('\0');
			TString_Unlock(string);
			need_reorder = slim_false;	/* no need to reorder echo char string */
		} else {
			string = iTTextBox_TString(iself);
		}
		if (string == slim_nil) {
			return 0;
		}
		in_s = TString_Lock(string);
		in_len = TString_Length(string);
	}

	if (need_reorder) {
		bidi_flag = (TWnd_Flag(wnd) & WAVE_WNDFLAG_DIR_RTL) ? SLIM_BIDI_FLAG_RTL : SLIM_BIDI_FLAG_LTR;
		if (TWnd_Flag(wnd) & WAVE_WNDFLAG_DIR_OVERRIDE) {
			bidi_flag |= SLIM_BIDI_FLAG_OVERRIDE;
		}
		slim_bidi_make_display_text(in_s, in_len, TWnd_Charset(wnd), bidi_flag, &bidi_text);
		if (bidi_text) {
			in_s = TString_Lock(bidi_text);
			in_len = slim_strlen(in_s);
		}
	}
#endif
	cw = TGraphics_CharsWidth(g, font, in_s, 0, in_len);
	auxdata =  TTextBoxCompo_LocateAuxData(wnd, ctx);
	in_x += auxdata->fStyle->fTextMargin[SLIM_EDGE_LEFT];
	in_y += auxdata->fStyle->fTextMargin[SLIM_EDGE_TOP];
#ifndef WAVE_CONFIG_USE_RTL
	TRect_SetXYWH(&r, in_x, in_y, cw, met.fHeight);
#endif

	TWnd_ContentRect(wnd, &clip);
	TRect_InsetEdgesA(&clip, auxdata->fStyle->fTextMargin);
#ifdef WAVE_CONFIG_USE_RTL
	if (is_field && focused && (auxdata->fStateFlag & WAVE_TEXTBOXCOMPO_EDITING)) {
		TRect r;
		TRect_SetRect(&r, &clip);
		r.fY = in_y;
		r.fHeight = met.fHeight;
		TGraphics_SetColor(g, auxdata->fStyle->fFocusedReverseBackgroundColor); 
		TGraphics_FillRect(g, &r);
	}
#endif
	TGraphics_ClipRect(g, &oclip);
	TGraphics_SetClipRect(g, &clip);

#ifdef WAVE_CONFIG_USE_RTL
	if (TWnd_Flag(wnd) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT) {
		in_x += clip.fWidth - cw;
	}
	if (is_field) {
		slim_int s_width;

		SLIM_ASSERT(in_len > auxdata->fTextFieldOffset);
		s_width = TGraphics_CharsWidth(g, font, SLIM_T(" "), 0, 1);
		offset = s_width * auxdata->fTextFieldOffset;
		if (offset > cw - clip.fWidth) {
			offset = cw - clip.fWidth;
			if (offset < 0) {
				offset = 0;
			}
			auxdata->fTextFieldOffset = offset / s_width + 1;
		}
		if (TWnd_Flag(wnd) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT) {
			in_x += offset;
		} else {
			in_x -= offset;
		}
	}
#endif
	if(in_selected){
#ifndef WAVE_CONFIG_USE_RTL
		if (focused)
			tc = auxdata->fStyle->fFocusedReverseBackgroundColor;
		else
			tc = auxdata->fStyle->fReverseBackgroundColor;
		TGraphics_SetColor(g, tc);
		TGraphics_FillRect(g, &r);
#endif
		if (focused)
			tc = auxdata->fStyle->fFocusedReverseTextColor;
		else
			tc = auxdata->fStyle->fReverseTextColor;
	} else {
		if (WAVE_TEXT_ATTRIBUTE_COLOR(in_attr))
			tc = (TColor)WAVE_TEXT_ATTRIBUTE_COLOR(in_attr);
		else {
			if (focused)
				tc = auxdata->fStyle->fFocusedTextColor;
			else
				tc = auxdata->fStyle->fTextColor;
		}
	}
	TTextBoxCompo_UnlocateAuxData(wnd, ctx);
	TGraphics_SetColor(g, tc);

	TGraphics_DrawChars(g, in_s, 0, in_len, in_x, in_y);

#ifdef WAVE_CONFIG_USE_RTL
	if (bidi_text) {
		TString_Unlock(bidi_text);
		TString_Delete(bidi_text);
	}
	if (is_field) {
		TString_Unlock(string);
		TString_Delete(string);
	}
#else
	style = WAVE_TEXT_ATTRIBUTE_ATTR(in_attr);
	if (style & WAVE_TEXT_ATTRIBUTE_UNDERLINE) {
		TRect rr;
		TRect_SetXYWH(&rr, r.fX, r.fY + r.fHeight - 1, r.fWidth, 1);
		TGraphics_FillRect(g, &rr);
	}
	if (style & WAVE_TEXT_ATTRIBUTE_STRIKEOUT) {
		TRect rr;
		TRect_SetXYWH(&rr, r.fX, r.fY + (r.fHeight / 2), r.fWidth, 1);
		TGraphics_FillRect(g, &rr);
	}
#endif
	return cw;
}

SLIM_PRIVATE slim_int
iTTextBoxWave_CbWidthEachChars(iTTextBox *iself, slim_char *in_str, slim_int in_len, slim_int *out_array)
{
	TI18NCharLenInfo leninfo;
	TGraphics dc;
	slim_bool is_area;
	slim_char *s;
	slim_int len, first_char_len, result, n;
	TFont font;
	TWnd wnd = iTTextBox_TWnd(iself);

	/* length of out_array is  (in_len + 1) */

	TWnd_CreateTemporaryGraphics(wnd, &dc);	
	font = TGraphics_Font(&dc);
	TI18NCharLenInfo_Init(&leninfo, TWnd_Charset(wnd));

	if (out_array != slim_nil){
		slim_memset(out_array, 0, (in_len + 1) * sizeof(slim_int));

		s = in_str;
		len = in_len;
		n = 0;
		is_area = (TTextBoxCompo_Type(wnd) == WAVE_TEXTBOXCOMPO_TYPE_AREA);
		while (len >= 0){
			first_char_len = slim_i18n_fastcharlen(s, len, &leninfo);
			if (first_char_len == 0){
				break;
			}
			if (first_char_len < 0){
				first_char_len = -first_char_len;
			}
			SLIM_SS_FORWARD(s, len, first_char_len);
			n += first_char_len;
			out_array[n] = TGraphics_CharsWidth(&dc, font, in_str, 0, n);
			if (is_area && out_array[n] > iself->fWidth) {	/* Ugh! dirty trick */
				break;
			}
		}

		result = 0;
		for (len = 0; len <= in_len; len++){
			if (out_array[len]){
				result = out_array[len];
			}else{
				out_array[len] = result;
			}
		}
	} else {
		result = TGraphics_CharsWidth(&dc, font, in_str, 0, in_len);
	}

	return result;
}

SLIM_PRIVATE void
iTTextBoxWave_CbCaretRect(iTTextBox *iself, TRect *in_rect, slim_char *in_s,TRect *out_rect)
{
	*out_rect = *in_rect;
	out_rect->fWidth = 2;
}

SLIM_PRIVATE void
iTTextBoxWave_CbDrawCaret(iTTextBox *iself, slim_opaque in_g, TRect *in_rect, slim_char *in_s)
{
#ifndef WAVE_CONFIG_USE_RTL
	TWnd wnd = iTTextBox_TWnd(iself);
	TTextBoxCompoAuxData *auxdata;
	slim_bool focus;
	TGraphics *g = (TGraphics *)in_g;
	TColor cc;
	TRect r, clip;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(wnd), WAVE_CLASSCONTEXT_TEXTBOX);

	auxdata = TTextBoxCompo_LocateAuxData(wnd, ctx);
	TRect_SetRect(&r, in_rect);
	TRect_Offset(&r, auxdata->fStyle->fTextMargin[SLIM_EDGE_LEFT], auxdata->fStyle->fTextMargin[SLIM_EDGE_TOP]);
	focus = (auxdata->fStateFlag & (WAVE_TEXTBOXCOMPO_EDITING | WAVE_TEXTBOXCOMPO_FOCUSED)) == (WAVE_TEXTBOXCOMPO_EDITING | WAVE_TEXTBOXCOMPO_FOCUSED);
	if((!focus  && !(auxdata->fStateFlag & WAVE_TEXTBOXCOMPO_ALWAYS_SHOWCARET))
		|| !TWnd_IsEnabled(wnd)) {
		TTextBoxCompo_UnlocateAuxData(wnd, ctx);
		return;
	}
	if (focus)
		cc = auxdata->fStyle->fFocusedCaretColor;
	else
		cc = auxdata->fStyle->fCaretColor;
	TWnd_ContentRect(wnd, &clip);
	TRect_InsetEdgesA(&clip, auxdata->fStyle->fTextMargin);
	TTextBoxCompo_UnlocateAuxData(wnd, ctx);
	TGraphics_SetColor(g, cc); 

	r.fWidth = 2;
	TRect_IntersectRect(&r, &clip, &r);
	TGraphics_FillRect(g, &r);
#endif
}

SLIM_PRIVATE void
iTTextBoxWave_CbFillBG(iTTextBox *iself, slim_opaque in_g, TRect *in_rect, slim_bool in_is_caret_line)
{
	TWnd wnd = iTTextBox_TWnd(iself);
	TGraphics *g = (TGraphics *)in_g;
	TRect r;
	TColor bg;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(wnd), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata;

	if (TWave_FocusWnd(TWnd_Wave(wnd)) == wnd)
		bg = TTextBoxCompo_LocateAuxData(wnd, ctx)->fStyle->fFocusedBackgroundColor;
	else
		bg = TTextBoxCompo_LocateAuxData(wnd, ctx)->fStyle->fBackgroundColor;
	TTextBoxCompo_UnlocateAuxData(wnd, ctx);

	if( in_rect ){
		TRect_SetRect(&r, in_rect);

		auxdata =  TTextBoxCompo_LocateAuxData(wnd, ctx);
		TRect_Offset(&r, auxdata->fStyle->fTextMargin[SLIM_EDGE_LEFT], auxdata->fStyle->fTextMargin[SLIM_EDGE_TOP]);
		TTextBoxCompo_UnlocateAuxData(wnd, ctx);
#ifdef WAVE_CONFIG_USE_RTL
		{
			TTextBoxCompoAuxData *auxdata;
			slim_bool focus;

			auxdata = TTextBoxCompo_LocateAuxData(wnd, ctx);
			focus = (auxdata->fStateFlag & (WAVE_TEXTBOXCOMPO_EDITING | WAVE_TEXTBOXCOMPO_FOCUSED)) == (WAVE_TEXTBOXCOMPO_EDITING | WAVE_TEXTBOXCOMPO_FOCUSED);
			TTextBoxCompo_UnlocateAuxData(wnd, ctx);
			if (in_is_caret_line && focus) {
				bg = TTextBoxCompo_LocateAuxData(wnd, ctx)->fStyle->fFocusedReverseBackgroundColor;
				TTextBoxCompo_UnlocateAuxData(wnd, ctx);
			}
		}
#endif
		TGraphics_SetColor(g, bg);
		TGraphics_FillRect(g, &r);
	}
	else {
		TWnd_ContentRect(wnd, &r);
		TGraphics_SetColor(g, bg);
		TGraphics_FillRect(g, &r);
	}
	return;
}

SLIM_PRIVATE void
iTTextBoxWave_CbInvalRect(iTTextBox *iself, TRect *in_rect)
{
	TWnd wnd = iTTextBox_TWnd(iself);
	TRect r;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(wnd), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata;

	TRect_SetRect(&r, in_rect);
	auxdata =  TTextBoxCompo_LocateAuxData(wnd, ctx);
	TTextBoxCompo_UnlocateAuxData(wnd, ctx);
	TRect_Offset(&r, auxdata->fStyle->fTextMargin[SLIM_EDGE_LEFT], auxdata->fStyle->fTextMargin[SLIM_EDGE_TOP]);
	TWnd_InvalRect(wnd, &r);
	return;
}

SLIM_PRIVATE void
iTTextBoxWave_CbVisibleRect(iTTextBox *iself, slim_opaque in_g, TRect *out_rect)
{
	TWnd wnd = iTTextBox_TWnd(iself);
	TGraphics *g = (TGraphics *)in_g;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(wnd), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata;
	TRect r;

	TGraphics_VisibleRect(g, out_rect);

	TWnd_ContentRect(wnd, &r);
	auxdata =  TTextBoxCompo_LocateAuxData(wnd, ctx);
	TTextBoxCompo_UnlocateAuxData(wnd, ctx);
	TRect_InsetEdgesA(&r, auxdata->fStyle->fTextMargin);
	TRect_IntersectRect(&r, out_rect, out_rect);
	TRect_Offset(out_rect, -auxdata->fStyle->fTextMargin[SLIM_EDGE_LEFT], -auxdata->fStyle->fTextMargin[SLIM_EDGE_TOP]);
	return;
}


SLIM_PRIVATE void
iTTextBoxWave_CbSetVScrollbar(iTTextBox *iself,
							slim_int in_length,
							slim_int in_pos, slim_int in_size)
{
	TWnd wnd = iTTextBox_TWnd(iself);
	TRect r;
	slim_int flag;

	flag = TWnd_Flag(wnd);

	if( (in_pos == 0) && (in_length <= in_size)) {
		if (TTextBoxCompo_Mode(wnd)->fNoHideVScrollBar) {
			TWnd_ScrollShow(wnd, WAVE_WNDFLAG_VSCROLL, slim_true);
			TWnd_ScrollSetPos(wnd, slim_false, 0, 0);
		} else {
			TWnd_ScrollShow(wnd, WAVE_WNDFLAG_VSCROLL, slim_false);
		}
	} else {
		slim_int res  = TWnd_ScrollVRes(wnd);
		slim_int min, max;

	    min = in_pos * res / in_length;
        if (in_pos > min * in_length / res){
            min += 1;
        }
		max = SLIM_MIN((in_pos + in_size) * res / in_length, res);

		TWnd_ScrollShow(wnd, WAVE_WNDFLAG_VSCROLL, slim_true);
		TWnd_ScrollSetPos(wnd, slim_false, min, max);
	}

	if( flag != TWnd_Flag(wnd)){
		TTextBoxCompoStyle *pStyle;
		TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(wnd), WAVE_CLASSCONTEXT_TEXTBOX);

		TWnd_ContentRect(wnd, &r);

		pStyle = TTextBoxCompo_LocateAuxData(wnd, ctx)->fStyle;
		TTextBoxCompo_UnlocateAuxData(wnd, ctx);

		iTTextBox_Resize(iself, r.fWidth - WAVE_EDGE_WIDTH(pStyle->fTextMargin), r.fHeight - WAVE_EDGE_HEIGHT(pStyle->fTextMargin));
	}

	return;
}

/* class's event handler function */

static slim_bool
TTextBoxCompo_HandleCalcContentRect(TWnd self, TRect *in_frame, TRect *out_content, TEvent *in_event)
{
	TTextBoxCompoStyle *pStyle;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	SLIM_ENTER(TTextBoxCompo_HandleCalcContentRect);

	pStyle = TTextBoxCompo_LocateAuxData(self, ctx)->fStyle;
	TTextBoxCompo_UnlocateAuxData(self, ctx);
	TRect_SetRect(out_content, in_frame);
	TRect_InsetEdgesA(out_content, pStyle->fMargin);
	TRect_Inset(out_content, pStyle->fBorder, pStyle->fBorder);
	return slim_true;
}

static slim_bool
TTextBoxCompo_HandleInitialize(TWnd self, slim_opaque in_auxarg, TEvent *in_event)
{
	TTextBox tbox;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);

	switch((slim_int)in_auxarg){
	case WAVE_TEXTBOXCOMPO_TYPE_AREA:
		tbox = (TTextBox)TextBoxArea_New((TTextBoxCBT *)&cWave_TextBoxCompoCBT);
		break;
	case WAVE_TEXTBOXCOMPO_TYPE_FIELD:
		tbox = (TTextBox)TextBoxField_New((TTextBoxCBT *)&cWave_TextBoxCompoCBT);
		break;

	default:
		tbox = (TTextBox)TextBoxArea_New((TTextBoxCBT *)&cWave_TextBoxCompoCBT);
		break;
	}
	if (tbox == slim_nil) {
		TTextBoxCompo_UnlockAuxData(self, ctx);
		return slim_false;
	}

	auxdata->fStateFlag = 0;
	auxdata->fTextBox = tbox; 
	auxdata->fSelectableRangeStart = -1;
	auxdata->fSelectableRangeLength = -1;
	auxdata->fFormatRestrictionType = 0;
	auxdata->fFormatRestrictionArg = slim_nil;
#ifdef WAVE_CONFIG_USE_RTL
	auxdata->fTextFieldOffset = 0;
#endif
	TTextBoxCompo_SetStyle(self, TWave_TextBoxCompo_ClassStyle(TWnd_Wave(self)));
	TTextBoxCompo_SetMode(self, TWave_TextBoxCompo_ClassMode(TWnd_Wave(self)));
	TTextBox_SetCharSet(tbox, TWnd_Charset(self));
	iTTextBox_AutoCropString(TTextBox_Lock(tbox), slim_true);
	TTextBox_Unlock(tbox);
	TTextBoxCompo_UnlockAuxData(self, ctx);
	return WAVE_BASE_WBP(self, &ctx->fTextBoxCompoClass, in_event);
}

static slim_bool
TTextBoxCompo_HandleFinalize(TWnd self, TEvent *in_event)
{
	TTextBoxCompoAuxData *auxdata;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);

	SLIM_ENTER(TTextBoxCompo_HandleFinalize);

	auxdata = TTextBoxCompo_LockAuxData(self, ctx);
	TTextBox_Delete(auxdata->fTextBox);
	TTextBoxCompo_UnlockAuxData(self, ctx);

	return WAVE_BASE_WBP(self, &ctx->fTextBoxCompoClass, in_event);
}

static slim_bool
TTextBoxCompo_HandleFramePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TRect r;
	TTextBoxCompoStyle *pStyle;
	TGUIStyle *wndstyle;
	TColor color;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);

	TWnd_FrameRectX(self, &r, self);
	TRect_Offset0(&r);
	pStyle = TTextBoxCompo_LocateAuxData(self, ctx)->fStyle;
	TTextBoxCompo_UnlocateAuxData(self, ctx);
	wndstyle = TWnd_Style(self);

	/* margin (focused condition) */
	if (TWave_FocusWnd(TWnd_Wave(self)) == self) {
		color = wndstyle->fCompoFocusColor;
	} else {
		color = TWnd_BackgroundColor(self);
	}
	TGraphics_SetColor(in_g, color);
	TGraphics_FrameRectEdges(in_g, &r, pStyle->fMargin);
	TRect_InsetEdgesA(&r, pStyle->fMargin);

	TGraphics_SetColor(in_g, pStyle->fBorderColor);
	TGraphics_Frame3DRect(in_g, &r, 0, pStyle->fBorder);

	return WAVE_BASE_WBP(self, &ctx->fTextBoxCompoClass, in_event);
}

static slim_bool
TTextBoxCompo_HandlePaint(TWnd self, TGraphics *in_g, TEvent *in_event)
{
	TTextBox tbox;
	TRect r;
	TTextBoxCompoStyle *pStyle;
	TColor color;
	slim_int thick;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);

	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LocateAuxData(self, ctx);
	tbox = auxdata->fTextBox;
	pStyle = auxdata->fStyle;
	TTextBoxCompo_UnlocateAuxData(self, ctx);

	TWnd_ContentRect(self, &r);
	thick = WAVE_EDGE_MAX(pStyle->fTextMargin);
	if (TWave_FocusWnd(TWnd_Wave(self)) == self) {
		color = pStyle->fFocusedBackgroundColor;
	} else {
		color = pStyle->fBackgroundColor;
	}
	TGraphics_SetColor(in_g, color);
	TGraphics_FrameRect(in_g, &r, thick);
	
	TTextBox_EvPaint(tbox, in_event, (slim_opaque)in_g);

	return slim_true;
}

static slim_bool
TTextBoxCompo_HandleKeyPress(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	iTTextBox *itbox;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);

	if (auxdata->fStateFlag & WAVE_TEXTBOXCOMPO_EDITING) {
		if (in_keycode == SLIM_VK_ESCAPE) {
			TTextBoxCompo_UnlockAuxData(self, ctx);
			TTextBoxCompo_EnterEdit(self, slim_false, WAVE_TEXTBOXCOMPO_EXITFLAG_CANCEL);
			return slim_true;
		} else if (in_keycode == SLIM_VK_ENTER
				&& (TTextBoxCompo_Type(self) == WAVE_TEXTBOXCOMPO_TYPE_FIELD || TTextBoxCompo_IsIgnoreLF(self))) {
			TTextBoxCompo_UnlockAuxData(self, ctx);
			TTextBoxCompo_EnterEdit(self, slim_false, WAVE_TEXTBOXCOMPO_EXITFLAG_OK);
			return slim_true;
		} else {
			slim_int pos;
			itbox = TTextBox_Lock(auxdata->fTextBox);
			switch (in_keycode) {
			case SLIM_VK_UP:
			case SLIM_VK_DOWN:
			case SLIM_VK_LEFT:
			case SLIM_VK_RIGHT:
			case SLIM_VK_PAGE_UP:
			case SLIM_VK_PAGE_DOWN:
#ifdef WAVE_CONFIG_USE_RTL
				if (TTextBoxCompo_Type(self) == WAVE_TEXTBOXCOMPO_TYPE_AREA) {
					if (in_keycode == SLIM_VK_LEFT || in_keycode == SLIM_VK_RIGHT) {
						break;
					}
				} else {
					if (in_keycode != SLIM_VK_LEFT && in_keycode != SLIM_VK_RIGHT) {
						break;
					} else {
						slim_int len;

						len = TTextBoxCompo_Length(self);
						if (TWnd_Flag(self) & WAVE_WNDFLAG_RTL_ALIGN_RIGHT) {
							auxdata->fTextFieldOffset += (in_keycode == SLIM_VK_LEFT) ? 1 : -1;
						} else {
							auxdata->fTextFieldOffset += (in_keycode == SLIM_VK_RIGHT) ? 1 : -1;
						}
						if (auxdata->fTextFieldOffset < 0) {
							auxdata->fTextFieldOffset = 0;
						}
						if (auxdata->fTextFieldOffset >= len) {
							auxdata->fTextFieldOffset = len - 1;
						}
						TWnd_InvalContentRect(self);
						break;
					}
				}
#endif
				pos = iTTextBox_SeekCaretPos(itbox, in_event->fKeyCode);
				if (pos >= 0) {
					if (auxdata->fSelectableRangeStart >= 0 && auxdata->fSelectableRangeLength >= 0) {
						if (auxdata->fSelectableRangeStart <= pos) {
							if (auxdata->fSelectableRangeStart + auxdata->fSelectableRangeLength < pos) {
								pos = auxdata->fSelectableRangeStart + auxdata->fSelectableRangeLength;
							}
						} else {
							pos = auxdata->fSelectableRangeStart;
						}
					}
					iTTextBox_SetSelectedRange(itbox, pos, 0, WAVE_TEXTBOXCOMPO_DIRECTION_RIGHT);
				}
				break;
			default:
				iTTextBox_EvKeyDown(itbox, in_event);
				break;
			}
			TTextBox_Unlock(auxdata->fTextBox);
		}
	} else {
		if (in_keycode == SLIM_VK_ENTER) {
			TTextBoxCompo_UnlockAuxData(self, ctx);
			TTextBoxCompo_EnterEdit(self, slim_true, 0);
			return slim_true;
		} else {
			TTextBoxCompo_UnlockAuxData(self, ctx);
			return slim_false;
		}
	}
	TTextBoxCompo_UnlockAuxData(self, ctx);

	return slim_true;
}

static slim_bool
TTextBoxCompo_HandleKeyRelease(TWnd self, slim_int in_keycode, slim_int in_keychar, slim_int in_modifiers, TEvent *in_event)
{
	TTextBoxCompoAuxData *auxdata;
	TTextBoxCompoContext *ctx;
	slim_int result;

	ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);

	auxdata = TTextBoxCompo_LocateAuxData(self, ctx);
	switch (in_keycode){
	default:
		result = (auxdata->fStateFlag & WAVE_TEXTBOXCOMPO_EDITING) ? slim_true : slim_false;
		break;
	}
	TTextBoxCompo_UnlocateAuxData(self, ctx);
	return result;
}

static slim_bool
TTextBoxCompo_HandleMouseDown(TWnd self, slim_int in_x, slim_int in_y, TEvent *in_event)
{
	iTTextBox *itbox;
	TTextBoxCompoAuxData *auxdata;
	slim_int  pos;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);

	if (!TWave_Event_IsMainMouseButton(TWnd_Wave(self), in_event))
		return slim_false;

	auxdata = TTextBoxCompo_LockAuxData(self, ctx);
	itbox = TTextBox_Lock(auxdata->fTextBox);

	pos = iTTextBox_XY2Pos(itbox, in_x, in_y);
	if (pos >= 0) {
		if (auxdata->fSelectableRangeStart >= 0 && auxdata->fSelectableRangeLength >= 0) {
			if (auxdata->fSelectableRangeStart <= pos) {
				if (auxdata->fSelectableRangeStart + auxdata->fSelectableRangeLength < pos)
					pos = auxdata->fSelectableRangeStart + auxdata->fSelectableRangeLength;
			} else
				pos = auxdata->fSelectableRangeStart;
		}
		iTTextBox_SetSelectedRange(itbox, pos, 0, WAVE_TEXTBOXCOMPO_DIRECTION_RIGHT);
	}

	TTextBox_Unlock(auxdata->fTextBox);
	TTextBoxCompo_UnlockAuxData(self, ctx);

	TTextBoxCompo_EnterEdit(self, slim_true, 0);

	return slim_true;
}

static slim_bool
TTextBoxCompo_HandleGotFocus(TWnd self, TWnd in_wnd, TEvent *in_event)
{
	TTextBoxCompoAuxData *auxdata;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	TTextBox tbox;
#endif
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	SLIM_ENTER(TTextBoxCompo_HandleGotFocus);

	auxdata = TTextBoxCompo_LocateAuxData(self, ctx);
	auxdata->fStateFlag |= WAVE_TEXTBOXCOMPO_FOCUSED;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	tbox = auxdata->fTextBox;
#endif

#ifdef WAVE_CONFIG_USE_RTL
	auxdata->fTextFieldOffset = 0;
#endif
	TTextBoxCompo_UnlocateAuxData(self, ctx);

	TWnd_InvalFrameRect(self);

	return slim_false; /* do event bubbling. */
}

static slim_bool
TTextBoxCompo_HandleLostFocus(TWnd self, TWnd in_wnd, TEvent *in_event)
{
	TTextBoxCompoAuxData *auxdata;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	TTextBox tbox;
#endif
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	slim_bool nolose;
	SLIM_ENTER(TTextBoxCompo_HandleLostFocus);

	auxdata = TTextBoxCompo_LocateAuxData(self, ctx);
	auxdata->fStateFlag &= ~(WAVE_TEXTBOXCOMPO_FOCUSED);
	nolose = (auxdata->fStateFlag & WAVE_TEXTBOXCOMPO_NOLOSE_EDITING) ? slim_true : slim_false;
#ifndef CONFIG_USE_COVERITY_OPTIMIZE_SET_NOT_USED
	tbox = auxdata->fTextBox;
#endif

#ifdef WAVE_CONFIG_USE_RTL
	auxdata->fTextFieldOffset = 0;
#endif
	TTextBoxCompo_UnlocateAuxData(self, ctx);
	if (!nolose)
		TTextBoxCompo_EnterEdit(self, slim_false, 0);

	TWnd_InvalFrameRect(self);

	return WAVE_BASE_WBP(self, &ctx->fTextBoxCompoClass, in_event); /* do scroll cancel mode and event bubbling. */
}

static slim_bool
TTextBoxCompo_HandleScrollLineUp(TWnd self, slim_bool in_horizontal, TEvent *in_event)
{
	iTTextBox *itbox;
	TTextBoxCompoAuxData *auxdata;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);

	SLIM_ENTER(TTextBoxCompo_HandleScrollLineUp);

	SLIM_ASSERT(!in_horizontal);
	auxdata = TTextBoxCompo_LockAuxData(self, ctx);
	itbox = TTextBox_Lock(auxdata->fTextBox);
	iTTextBox_DoScroll(itbox, 0, -1);
	TTextBox_Unlock(auxdata->fTextBox);
	TTextBoxCompo_UnlockAuxData(self, ctx);

	return slim_true;
}

static slim_bool
TTextBoxCompo_HandleScrollLineDown(TWnd self, slim_bool in_horizontal, TEvent *in_event)
{
	iTTextBox *itbox;
	TTextBoxCompoAuxData *auxdata;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);

	SLIM_ENTER(TTextBoxCompo_HandleScrollLineDown);

	SLIM_ASSERT(!in_horizontal);
	auxdata = TTextBoxCompo_LockAuxData(self, ctx);
	itbox = TTextBox_Lock(auxdata->fTextBox);
	iTTextBox_DoScroll(itbox, 0, 1);
	TTextBox_Unlock(auxdata->fTextBox);
	TTextBoxCompo_UnlockAuxData(self, ctx);

	return slim_true;
}

static slim_bool
TTextBoxCompo_HandleScrollPageUp(TWnd self, slim_bool in_horizontal, TEvent *in_event)
{
	iTTextBox *itbox;
	TTextBoxCompoAuxData *auxdata;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);

	SLIM_ENTER(TTextBoxCompo_HandleScrollPageUp);

	SLIM_ASSERT(!in_horizontal);
	auxdata = TTextBoxCompo_LockAuxData(self, ctx);
	itbox = TTextBox_Lock(auxdata->fTextBox);
	iTTextBox_DoScroll(itbox, 0, -iTTextBox_PageSize(itbox));
	TTextBox_Unlock(auxdata->fTextBox);
	TTextBoxCompo_UnlockAuxData(self, ctx);

	return slim_true;
}

static slim_bool
TTextBoxCompo_HandleScrollPageDown(TWnd self, slim_bool in_horizontal, TEvent *in_event)
{
	iTTextBox *itbox;
	TTextBoxCompoAuxData *auxdata;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);

	SLIM_ENTER(TTextBoxCompo_HandleScrollPageDown);

	SLIM_ASSERT(!in_horizontal);
	auxdata = TTextBoxCompo_LockAuxData(self, ctx);
	itbox = TTextBox_Lock(auxdata->fTextBox);
	iTTextBox_DoScroll(itbox, 0, iTTextBox_PageSize(itbox));
	TTextBox_Unlock(auxdata->fTextBox);
	TTextBoxCompo_UnlockAuxData(self, ctx);

	return slim_true;
}

static slim_bool
TTextBoxCompo_HandleScrollAbsolute(TWnd self, slim_bool in_horizontal, slim_int in_pos, TEvent *in_event)
{
	iTTextBox *itbox;
	slim_int res, line;
	TTextBoxCompoAuxData *auxdata;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);

	SLIM_ENTER(TTextBoxCompo_HandleScrollPageDown);

	SLIM_ASSERT(!in_horizontal);
	auxdata = TTextBoxCompo_LockAuxData(self, ctx);
	itbox = TTextBox_Lock(auxdata->fTextBox);

	res = TWnd_ScrollVRes(self);
	line = iTTextBoxArea_NumOfLine((iTTextBoxArea *)itbox) * in_pos / res;
	
	iTTextBox_SetScrollPos(itbox, 0, line);
	TTextBox_Unlock(auxdata->fTextBox);
	TTextBoxCompo_UnlockAuxData(self, ctx);
	
	return slim_true;
}

static slim_bool
TTextBoxCompo_HandleShow(TWnd self, TEvent *in_event)
{
	iTTextBox *itbox;
	TRect crect;
	TTextBoxCompoAuxData *auxdata;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoStyle *pStyle;
	SLIM_ENTER(TTextBoxCompo_HandleShow);

	auxdata= TTextBoxCompo_LockAuxData(self, ctx);
	itbox = TTextBox_Lock(auxdata->fTextBox);

	TWnd_ContentRect(self, &crect);
	pStyle = auxdata->fStyle;
	TTextBox_SetCharSet(auxdata->fTextBox, TWnd_Charset(self));
	iTTextBox_Resize(itbox, crect.fWidth - WAVE_EDGE_WIDTH(pStyle->fTextMargin), crect.fHeight - WAVE_EDGE_HEIGHT(pStyle->fTextMargin));
	iTTextBox_Show(itbox);

	TTextBox_Unlock(auxdata->fTextBox);	
	TTextBoxCompo_UnlockAuxData(self, ctx);

	return slim_true;
}

static slim_bool
TTextBoxCompo_HandleHide(TWnd self, TEvent *in_event)
{
	iTTextBox *itbox;
	TTextBoxCompoAuxData *auxdata;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	SLIM_ENTER(TTextBoxCompo_HandleHide);

	auxdata= TTextBoxCompo_LockAuxData(self, ctx);
	itbox = TTextBox_Lock(auxdata->fTextBox);

	iTTextBox_Hide(itbox);

	TTextBox_Unlock(auxdata->fTextBox);	
	TTextBoxCompo_UnlockAuxData(self, ctx);

	return slim_true;
}

static slim_bool
TTextBoxCompo_HandleEnable(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TTextBoxCompo_HandleEnable);

	/* XXX */
	return slim_true;
}

static slim_bool
TTextBoxCompo_HandleDisable(TWnd self, TEvent *in_event)
{
	SLIM_ENTER(TTextBoxCompo_HandleEnable);

	/* XXX */
	return slim_true;
}

static slim_bool
TTextBoxCompo_HandleReshape(TWnd self, TRect *in_oldbound, TRect *in_newbound, TEvent *in_event)
{
    TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata;
	TTextBoxCompoStyle *style;
	TRect r;

	TRect_SetRect(&r, in_newbound);
	auxdata = TTextBoxCompo_LockAuxData(self, ctx);
	style = auxdata->fStyle;

	/* calc content rect */
	TRect_InsetEdgesA(&r, style->fMargin);
	TRect_Inset(&r, style->fBorder, style->fBorder);

	/* apply text margin */
	TRect_InsetEdgesA(&r, style->fTextMargin);

	TTextBox_Resize(auxdata->fTextBox, r.fWidth, r.fHeight);
	TTextBoxCompo_UnlockAuxData(self, ctx);

    return WAVE_BASE_WBP(self, &ctx->fTextBoxCompoClass, in_event);
}

#ifdef SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE
static slim_bool
TTextBoxCompo_HandleUpdateGuidance(TWnd self, TEvent *inout_event)
{
	slim_int flag, mask;
	TTextBoxCompoAuxData *auxdata;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);

	SLIM_ENTER(TTextBoxCompo_HandleUpdateGuidance);

/*	SLIM_DP(("*** TTextBoxCompo_HandleUpdateGuidance : %08x", self)); */

	auxdata = TTextBoxCompo_LockAuxData(self, ctx);
	/* If someone already set guidance information, preserve this */
	flag = inout_event->fKeyCode;
	mask = inout_event->fKeyChar;
	if (auxdata->fStateFlag & WAVE_TEXTBOXCOMPO_EDITING) {
		slim_int old_pos, pos;
		iTTextBox *itbox = TTextBox_Lock(auxdata->fTextBox);

		flag &= ~(SLIM_GUIDANCE_DIRECTION | SLIM_GUIDANCE_ENTER | SLIM_GUIDANCE_CANCEL);
		flag |= SLIM_GUIDANCE_CANCEL;
		if (!TTextBoxCompo_IsIgnoreLF(self))
			flag |= SLIM_GUIDANCE_ENTER;
		
		old_pos = iTTextBox_CaretPos(itbox);
		pos = iTTextBox_SeekCaretPos(itbox, SLIM_VK_UP);
		if (old_pos != pos)
			flag |= SLIM_GUIDANCE_UP;
		pos = iTTextBox_SeekCaretPos(itbox, SLIM_VK_LEFT);
		if (old_pos != pos)
			flag |= SLIM_GUIDANCE_LEFT;
		pos = iTTextBox_SeekCaretPos(itbox, SLIM_VK_DOWN);
		if (old_pos != pos)
			flag |= SLIM_GUIDANCE_DOWN;
		pos = iTTextBox_SeekCaretPos(itbox, SLIM_VK_RIGHT);
		if (old_pos != pos)
			flag |= SLIM_GUIDANCE_RIGHT;

		mask |= (SLIM_GUIDANCE_DIRECTION | SLIM_GUIDANCE_ENTER | SLIM_GUIDANCE_CANCEL);
		TTextBox_Unlock(auxdata->fTextBox);
	} else {
		flag |= SLIM_GUIDANCE_ENTER;
		mask |= SLIM_GUIDANCE_ENTER;
	}
	TTextBoxCompo_UnlockAuxData(self, ctx);
	inout_event->fKeyCode = flag;
	inout_event->fKeyChar = mask;
	inout_event->fModifiers = (TTextBoxCompo_Type(self) == WAVE_TEXTBOXCOMPO_TYPE_FIELD) ? WAVE_COMPO_TYPE_TEXTFIELD : WAVE_COMPO_TYPE_TEXTAREA;
	inout_event->fArg = self;

	SLIM_ASSERT(TWnd_Parent(self) != slim_nil);
	return slim_false;
}
#endif

/* class's window behavior function */

static slim_bool
TTextBoxCompo_WndBehaviorProc(TWnd self, TEvent *in_event)
{
	switch (in_event->fID) {
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_INITIALIZE, in_event, TTextBoxCompo_HandleInitialize);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FINALIZE, in_event, TTextBoxCompo_HandleFinalize);

	WAVE_HANDLE_EVENT(self, SLIM_EVENT_CALCCONTENTRECT, in_event, TTextBoxCompo_HandleCalcContentRect);

	WAVE_HANDLE_EVENT(self, SLIM_EVENT_FRAMEPAINT, in_event, TTextBoxCompo_HandleFramePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_PAINT, in_event, TTextBoxCompo_HandlePaint);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYPRESS, in_event, TTextBoxCompo_HandleKeyPress);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_KEYRELEASE, in_event, TTextBoxCompo_HandleKeyRelease);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_MOUSEDOWN, in_event, TTextBoxCompo_HandleMouseDown);

	WAVE_HANDLE_EVENT(self, SLIM_EVENT_GOTFOCUS, in_event, TTextBoxCompo_HandleGotFocus);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_LOSTFOCUS, in_event, TTextBoxCompo_HandleLostFocus);

	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SCROLLLINEUP, in_event, TTextBoxCompo_HandleScrollLineUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SCROLLLINEDOWN, in_event, TTextBoxCompo_HandleScrollLineDown);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SCROLLPAGEUP, in_event, TTextBoxCompo_HandleScrollPageUp);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SCROLLPAGEDOWN, in_event, TTextBoxCompo_HandleScrollPageDown);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SCROLLABSOLUTE, in_event, TTextBoxCompo_HandleScrollAbsolute);

	WAVE_HANDLE_EVENT(self, SLIM_EVENT_SHOW, in_event, TTextBoxCompo_HandleShow);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_HIDE, in_event, TTextBoxCompo_HandleHide);

	WAVE_HANDLE_EVENT(self, SLIM_EVENT_ENABLE, in_event, TTextBoxCompo_HandleEnable);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_DISABLE, in_event, TTextBoxCompo_HandleDisable);
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_RESHAPE, in_event, TTextBoxCompo_HandleReshape);
#ifdef SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE
	WAVE_HANDLE_EVENT(self, SLIM_EVENT_UPDATEGUIDANCE, in_event, TTextBoxCompo_HandleUpdateGuidance);
#endif

	default:
		{
			TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
			return WAVE_BASE_WBP(self, &ctx->fTextBoxCompoClass, in_event);
		}
	}
}

static slim_bool
TTextBoxCompo_SendActionEvent(TWnd self, slim_int in_action, slim_int in_flag)
{
	TEvent e;

	slim_memset(&e, 0, sizeof(e));
	e.fID = SLIM_EVENT_ACTION;
	e.fTarget = self;
	e.fKeyCode = (slim_int)in_action;
	e.fArg = (slim_opaque)in_flag;
	
	switch (TTextBoxCompo_Type(self)){
	case WAVE_TEXTBOXCOMPO_TYPE_FIELD:
		e.fKeyChar = WAVE_COMPO_TYPE_TEXTFIELD;
		break;
	case WAVE_TEXTBOXCOMPO_TYPE_AREA:
		e.fKeyChar = WAVE_COMPO_TYPE_TEXTAREA;
		break;
	default:
		SLIM_ASSERT(slim_false);
		e.fKeyChar = WAVE_COMPO_TYPE_TEXTAREA;
		break;
	}

	TWnd_SendEvent(self, &e);
	return slim_true;
}

/* API */

TWndClass *
TWave_TextBoxCompo_RegisterClass(TWave *in_wave)
{
	TTextBoxCompoStyle *compostyle;
	TTextBoxCompoMode *compomode;
	TTextBoxCompoContext *ctx;
	
	
	ctx = (TTextBoxCompoContext *)slim_memory_alloc(sizeof(TTextBoxCompoContext));
	if (ctx == slim_nil)
		return slim_nil;
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_TEXTBOX, (slim_opaque)ctx);

	/* class style initialize */
	compostyle = &ctx->fTextBoxCompoClassStyle;
	compostyle->fBorderColor = SLIM_COLOR_BLACK;
	compostyle->fCaretColor = SLIM_COLOR_BLACK;
	compostyle->fFocusedCaretColor = SLIM_COLOR_BLUE;
	compostyle->fBackgroundColor = SLIM_COLOR_WHITE;
	compostyle->fReverseBackgroundColor = SLIM_COLOR_BLACK;
	compostyle->fFocusedBackgroundColor = SLIM_COLOR_WHITE;
	compostyle->fFocusedReverseBackgroundColor = SLIM_COLOR_BLACK;
	compostyle->fTextColor = SLIM_COLOR_BLACK;
	compostyle->fReverseTextColor = SLIM_COLOR_WHITE;
	compostyle->fFocusedTextColor = SLIM_COLOR_BLACK;
	compostyle->fFocusedReverseTextColor = SLIM_COLOR_WHITE;
	compostyle->fMargin[SLIM_EDGE_LEFT] = WAVE_TEXTBOXCOMPO_MARGIN;
	compostyle->fMargin[SLIM_EDGE_TOP] = WAVE_TEXTBOXCOMPO_MARGIN;
	compostyle->fMargin[SLIM_EDGE_RIGHT] = WAVE_TEXTBOXCOMPO_MARGIN;
	compostyle->fMargin[SLIM_EDGE_BOTTOM] = WAVE_TEXTBOXCOMPO_MARGIN;
	compostyle->fBorder = WAVE_TEXTBOXCOMPO_BORDER;
	compostyle->fTextMargin[SLIM_EDGE_LEFT] = WAVE_TEXTBOXCOMPO_TEXTMARGIN;
	compostyle->fTextMargin[SLIM_EDGE_TOP] = WAVE_TEXTBOXCOMPO_TEXTMARGIN;
	compostyle->fTextMargin[SLIM_EDGE_RIGHT] = WAVE_TEXTBOXCOMPO_TEXTMARGIN;
	compostyle->fTextMargin[SLIM_EDGE_BOTTOM] = WAVE_TEXTBOXCOMPO_TEXTMARGIN;
	compostyle->fLineSkip = WAVE_TEXTBOXCOMPO_LINESKIP;

	compomode = &ctx->fTextBoxCompoClassMode;
	compomode->fEchoChar = 0;
	compomode->fKeyboardProc = 0;
	compomode->fNoHideVScrollBar = slim_false;
	compomode->fIMEStartProc = slim_nil;
	compomode->fIMEAbortProc = slim_nil;
	compomode->fIMEArg = slim_nil;

	compomode = &ctx->fTextBoxCompoPasswordClassMode;
	compomode->fEchoChar = WAVE_TEXTBOXCOMPO_PASSWORDSTYLE_ECHOCHAR;
	compomode->fKeyboardProc = 0;
	compomode->fNoHideVScrollBar = slim_false;
	compomode->fIMEStartProc = slim_nil;
	compomode->fIMEAbortProc = slim_nil;
	compomode->fIMEArg = slim_nil;

	ctx->fTextBoxCompoClassHandle = TWave_WndClass_Register(in_wave, &ctx->fTextBoxCompoClass, -1,
										sizeof(TTextBoxCompoAuxData), TTextBoxCompo_WndBehaviorProc);
	ctx->fTextBoxCompoClass.fClassStyle = (slim_opaque)compostyle;
	ctx->fTextBoxCompoClass.fClassMode = (slim_opaque)&ctx->fTextBoxCompoClassMode;
	TWave_WndClass_SetClassName(in_wave, ctx->fTextBoxCompoClassHandle, SLIM_T("TextBox"));
	return &ctx->fTextBoxCompoClass;
}

void
TWave_TextBoxCompo_UnregisterClass(TWave *in_wave)
{
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_TEXTBOX);
	if (ctx)
		slim_memory_free(ctx);
	TWave_SetClassContext(in_wave, WAVE_CLASSCONTEXT_TEXTBOX, slim_nil);
}

TTextBoxCompoStyle *
TWave_TextBoxCompo_ClassStyle(TWave *in_wave)
{
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_TEXTBOX);

	return (TTextBoxCompoStyle *)TWave_WndClass_ClassStyle(in_wave, ctx->fTextBoxCompoClassHandle);
}

TTextBoxCompoStyle *
TWave_TextBoxCompo_ClassDefaultStyle(TWave *in_wave)
{
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_TEXTBOX);

	return (TTextBoxCompoStyle *)&ctx->fTextBoxCompoClassStyle;
}

TTextBoxCompoMode *
TWave_TextBoxCompo_ClassMode(TWave *in_wave)
{
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_TEXTBOX);

	return (TTextBoxCompoMode *)TWave_WndClass_ClassMode(in_wave, ctx->fTextBoxCompoClassHandle);
}

void
TWave_TextBoxCompo_MinSize(TWave *in_wave, TGUIStyle *in_wndstyle, TTextBoxCompoStyle *in_compostyle, slim_int *out_width, slim_int *out_height, slim_int *out_line_height, slim_int *out_line_skip)
{
	SLIM_ENTER(TWave_TextBoxCompo_MinSize);

	if (in_compostyle == slim_nil)
		in_compostyle = TWave_TextBoxCompo_ClassStyle(in_wave);
	if (out_width)
		*out_width = WAVE_EDGE_WIDTH(in_compostyle->fMargin) + in_compostyle->fBorder * 2 + WAVE_EDGE_WIDTH(in_compostyle->fTextMargin);
	if (out_height)
		*out_height = WAVE_EDGE_HEIGHT(in_compostyle->fMargin) + in_compostyle->fBorder * 2;
	if (out_line_height)
		*out_line_height = WAVE_EDGE_HEIGHT(in_compostyle->fTextMargin);
	if (out_line_skip)
		*out_line_skip = in_compostyle->fLineSkip;
}

TWnd
TWave_TextBoxCompo_New(TWave *in_wave, TWnd in_parent, TRect *in_bounds, slim_int in_type)
{
	SLIM_ENTER(TWave_TextBoxCompo_New);
	return TWave_TextBoxCompo_NewWithFlag(in_wave, in_parent, in_bounds, in_type, 0, 0);
}

TWnd
TWave_TextBoxCompo_NewWithFlag(TWave *in_wave, TWnd in_parent, TRect *in_bounds, slim_int in_type, slim_int in_wndflag_mask, slim_int in_wndflag)
{
	TWnd wnd;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_TEXTBOX);
	slim_int default_flag = WAVE_WNDFLAG_VISIBLE | WAVE_WNDFLAG_CHILD;
	slim_int flag;

	SLIM_ENTER(TWave_TextBoxCompo_NewWithFlag);

	flag = (default_flag & (~in_wndflag_mask)) | (in_wndflag_mask & in_wndflag);
	wnd = TWave_Wnd_New(in_wave, in_parent, &ctx->fTextBoxCompoClass, slim_nil, 0,
				  flag,
				  in_bounds, (slim_opaque)in_type);

	if (wnd) {
		TTextBox_SetWH(TTextBoxCompo_LockAuxData(wnd, ctx)->fTextBox,
			in_bounds->fWidth, in_bounds->fHeight);
		TTextBoxCompo_UnlockAuxData(wnd, ctx);
		TWnd_SetSkinID(wnd, WAVE_SKIN_TEXTBOX);
	}

	return wnd;
}

TWndClassHandle
TWave_TextBoxCompo_ClassHandle(TWave *in_wave)
{
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(in_wave, WAVE_CLASSCONTEXT_TEXTBOX);
	return ctx->fTextBoxCompoClassHandle;
}

void
TWave_TextBoxCompo_SetKeyboardProc(TWave *in_wave, slim_bool (*in_callback)(TWnd self))
{
	TTextBoxCompoMode *mode;
	TWndClassHandle base;

	base = TWave_TextBoxCompo_ClassHandle(in_wave);
	mode = (TTextBoxCompoMode *)TWave_WndClass_ClassMode(in_wave, base);

	mode->fKeyboardProc = in_callback;
}

void
TWave_TextBoxCompo_SetIMEProc(TWave *in_wave, TextBoxIMEStartProc in_start_proc, TextBoxIMEAbortProc in_abort_proc, slim_opaque in_ime_arg)
{
	TTextBoxCompoMode *mode;
	TWndClassHandle base;

	base = TWave_TextBoxCompo_ClassHandle(in_wave);
	mode = (TTextBoxCompoMode *)TWave_WndClass_ClassMode(in_wave, base);

	mode->fIMEStartProc = in_start_proc;
	mode->fIMEAbortProc = in_abort_proc;
	mode->fIMEArg = in_ime_arg;
}

TTextBoxCompoStyle *
TTextBoxCompo_Style(TWnd self)
{
	TTextBoxCompoStyle *compostyle;
	TTextBoxCompoAuxData *auxdata;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	
	SLIM_ENTER(TTextBoxCompo_Style);
	auxdata = TTextBoxCompo_LocateAuxData(self, ctx);
	compostyle = auxdata->fStyle;
	TTextBoxCompo_UnlocateAuxData(self, ctx);
	return compostyle;
}

TTextBoxCompoStyle *
TTextBoxCompo_SetStyle(TWnd self, TTextBoxCompoStyle *in_style)
{
	TTextBoxCompoAuxData *auxdata;
	iTTextBox *itbox;
	TFontMetrics met;
	TGraphics dc;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);

	SLIM_ENTER(TTextBoxCompo_SetStyle);
	auxdata = TTextBoxCompo_LockAuxData(self, ctx);
	auxdata->fStyle = in_style;

	itbox = TTextBox_Lock(auxdata->fTextBox);

	iTTextBox_SetTWnd(itbox, self);
	TWnd_CreateTemporaryGraphics(self, &dc);
	TGraphics_FontMetrics(&dc, TGraphics_Font(&dc), &met);
	iTTextBox_SetFontMetrics(itbox, &met);
	
	switch(iTTextBox_Type(itbox)){
	case WAVE_TEXTBOXCOMPO_TYPE_AREA:
	    iTTextBoxArea_SetLineSkip((iTTextBoxArea *)itbox, in_style->fLineSkip);
		break;
	case WAVE_TEXTBOXCOMPO_TYPE_FIELD:
	    iTTextBoxField_SetMinHStep((iTTextBoxField *)itbox, 3); /* 3 : Style ? */
		break;
	default:
	    SLIM_ASSERT(slim_false);
	}

	TTextBox_Unlock(auxdata->fTextBox);
	TTextBoxCompo_UnlockAuxData(self, ctx);

	return in_style;
}

TTextBoxCompoMode *
TTextBoxCompo_Mode(TWnd self)
{
	TTextBoxCompoMode *ret;
	TTextBoxCompoAuxData *auxdata;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	
	SLIM_ENTER(TTextBoxCompo_Style);
	auxdata = TTextBoxCompo_LocateAuxData(self, ctx);
	ret = auxdata->fMode;
	TTextBoxCompo_UnlocateAuxData(self, ctx);
	return ret;
}

TTextBoxCompoMode *
TTextBoxCompo_SetMode(TWnd self, TTextBoxCompoMode *in_mode)
{
	TTextBoxCompoAuxData *auxdata;
	TTextBoxCompoMode *mode;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);

	SLIM_ENTER(TTextBoxCompo_SetStyle);
	auxdata = TTextBoxCompo_LockAuxData(self, ctx);
	mode = auxdata->fMode;
	auxdata->fMode = in_mode;
	TTextBoxCompo_UnlockAuxData(self, ctx);

	return mode;
}

TTextBox
TTextBoxCompo_TextBox(TWnd self)
{
	TTextBox result;
	TTextBoxCompoAuxData *auxdata;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);

	auxdata = TTextBoxCompo_LocateAuxData(self, ctx);
	result = auxdata->fTextBox;
	TTextBoxCompo_UnlocateAuxData(self, ctx);
	return result;
}

void
TTextBoxCompo_SetRect(TWnd self, TRect *in_rect)
{
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	/* XXX TWnd ? */
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);
	TTextBox_SetWH(auxdata->fTextBox, in_rect->fWidth, in_rect->fHeight);
	TTextBoxCompo_UnlockAuxData(self, ctx);
}

void
TTextBoxCompo_SetSS(TWnd self, slim_char *in_s, slim_int in_len)
{
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);
	TTextBox_SetCharSet(auxdata->fTextBox, TWnd_Charset(self));
	TTextBox_SetSS(auxdata->fTextBox, in_s, in_len);
	TTextBox_SetSelectedRange(auxdata->fTextBox, 0, 0, WAVE_TEXTBOXCOMPO_DIRECTION_RIGHT);
	TTextBoxCompo_UnlockAuxData(self, ctx);
	TWnd_InvalContentRect(self);
}

void
TTextBoxCompo_SetCS(TWnd self, slim_char *in_s)
{
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);
	TTextBox_SetCharSet(auxdata->fTextBox, TWnd_Charset(self));
	TTextBox_SetCS(auxdata->fTextBox, in_s);
	TTextBox_SetSelectedRange(auxdata->fTextBox, 0, 0, WAVE_TEXTBOXCOMPO_DIRECTION_RIGHT);
	TTextBoxCompo_UnlockAuxData(self, ctx);
	TWnd_InvalContentRect(self);
}

void
TTextBoxCompo_SetTS(TWnd self, TString in_s)
{
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);
	TTextBox_SetCharSet(auxdata->fTextBox, TWnd_Charset(self));
	TTextBox_SetTS(auxdata->fTextBox, in_s);
	TTextBox_SetSelectedRange(auxdata->fTextBox, 0, 0, WAVE_TEXTBOXCOMPO_DIRECTION_RIGHT);
	TTextBoxCompo_UnlockAuxData(self, ctx);
	TWnd_InvalContentRect(self);
}

void
TTextBoxCompo_SetFS(TWnd self, TFixedString in_s)
{
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);
	TTextBox_SetCharSet(auxdata->fTextBox, TWnd_Charset(self));
	TTextBox_SetFS(auxdata->fTextBox, in_s);
	TTextBox_SetSelectedRange(auxdata->fTextBox, 0, 0, WAVE_TEXTBOXCOMPO_DIRECTION_RIGHT);
	TTextBoxCompo_UnlockAuxData(self, ctx);
	TWnd_InvalContentRect(self);
}

TString
TTextBoxCompo_TString(TWnd self)
{
	TString result;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);
	result =  TTextBox_TString(auxdata->fTextBox);
	TTextBoxCompo_UnlockAuxData(self, ctx);
	return result;
}

TString
TTextBoxCompo_TStringSubstr(TWnd self, slim_int in_pos, slim_int in_len)
{
	TString result, tmp;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);

	tmp =  TTextBox_TString(auxdata->fTextBox);
	TTextBoxCompo_UnlockAuxData(self, ctx);
	result = slim_nil;
	if (tmp) {
		SLIM_ASSERT(in_pos >= 0 && in_len >= 0 && in_pos + in_len <= TString_Length(tmp));

		result = String_NewSS(TString_Lock(tmp) + in_pos, in_len);
		TString_Unlock(tmp);
		TString_Delete(tmp);
	}
	return result;
}

slim_int
TTextBoxCompo_Length(TWnd self)
{
	slim_int result;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);
	result =  TTextBox_Length(auxdata->fTextBox);
	TTextBoxCompo_UnlockAuxData(self, ctx);
	return result;
}

void
TTextBoxCompo_SetLimitLength(TWnd self, slim_int in_len)
{
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);
	TTextBox_SetLimitLength(auxdata->fTextBox, in_len);
	TTextBoxCompo_UnlockAuxData(self, ctx);
	return;
}

slim_int
TTextBoxCompo_LimitLength(TWnd self)
{
	slim_int result;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);
	result = TTextBox_LimitLength(auxdata->fTextBox);
	TTextBoxCompo_UnlockAuxData(self, ctx);
	return result;
}

void
TTextBoxCompo_SetLimitLines(TWnd self, slim_int in_lines)
{
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);
	/* XXX Charck TextBox instancs */
	TTextBoxArea_SetLimitLines((TTextBoxArea)auxdata->fTextBox, in_lines);
	TTextBoxCompo_UnlockAuxData(self, ctx);
	return;
}

slim_int
TTextBoxCompo_LimitLines(TWnd self)
{
	slim_int result;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);
	/* XXX Charck TextBox instancs */
	result = TTextBoxArea_LimitLines((TTextBoxArea)auxdata->fTextBox);
	TTextBoxCompo_UnlockAuxData(self, ctx);
	return result;
}

void
TTextBoxCompo_SetReadOnly(TWnd self, slim_bool in_flag)
{
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);
	TTextBox_ReadOnly(auxdata->fTextBox, in_flag);
	TTextBoxCompo_UnlockAuxData(self, ctx);
}

slim_bool
TTextBoxCompo_IsReadOnly(TWnd self)
{
	slim_bool ret;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);
	ret = TTextBox_IsReadOnly(auxdata->fTextBox);
	TTextBoxCompo_UnlockAuxData(self, ctx);
	return ret;
}

void
TTextBoxCompo_PasswordStyle(TWnd self, slim_bool in_flag)
{
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata;

	if (TTextBoxCompo_Type(self) != WAVE_TEXTBOXCOMPO_TYPE_FIELD) {
		SLIM_ASSERT(TTextBoxCompo_Type(self) == WAVE_TEXTBOXCOMPO_TYPE_FIELD);
		return;
	}
	auxdata = TTextBoxCompo_LockAuxData(self, ctx);
	if(in_flag){
		slim_memcpy(&ctx->fTextBoxCompoPasswordClassMode, TTextBoxCompo_Mode(self), sizeof(TTextBoxCompoMode));
		ctx->fTextBoxCompoPasswordClassMode.fEchoChar = WAVE_TEXTBOXCOMPO_PASSWORDSTYLE_ECHOCHAR;
		TTextBoxCompo_SetMode(self, &ctx->fTextBoxCompoPasswordClassMode);
		TTextBox_SetEchoChar(auxdata->fTextBox, WAVE_TEXTBOXCOMPO_PASSWORDSTYLE_ECHOCHAR);
	}else{
		TTextBoxCompo_SetMode(self, &ctx->fTextBoxCompoClassMode);
		TTextBox_SetEchoChar(auxdata->fTextBox, 0);
	}
	TTextBoxCompo_UnlockAuxData(self, ctx);

	TWnd_InvalContentRect(self);
}

slim_bool
TTextBoxCompo_IsPasswordStyle(TWnd self)
{
	return (TTextBoxCompo_Mode(self)->fEchoChar == WAVE_TEXTBOXCOMPO_PASSWORDSTYLE_ECHOCHAR) ? slim_true : slim_false;
}

slim_int
TTextBoxCompo_Type(TWnd self)
{
	TTextBoxCompoAuxData *auxdata;
	iTTextBox *itbox;
	slim_int ret;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);

	SLIM_ENTER(TTextBoxCompo_Type);
	auxdata = TTextBoxCompo_LockAuxData(self, ctx);
	itbox = TTextBox_Lock(auxdata->fTextBox);
	ret = iTTextBox_Type(itbox);
	TTextBox_Unlock(auxdata->fTextBox);
	TTextBoxCompo_UnlockAuxData(self, ctx);

	return ret;
}

slim_bool
TTextBoxCompo_IsEditing(TWnd self)
{
	slim_bool ret;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);

	if (!TWnd_IsEnabled(self) || TTextBoxCompo_IsReadOnly(self))
		return slim_false;
	ret = TTextBoxCompo_LocateAuxData(self, ctx)->fStateFlag;
	ret = (ret & WAVE_TEXTBOXCOMPO_EDITING) ? slim_true : slim_false;
	TTextBoxCompo_UnlocateAuxData(self, ctx);

	return ret;
}

/* about in_flag: 1: editing is confirmed. 
			0: editing is canceled. */
slim_bool
TTextBoxCompo_EnterEdit(TWnd self, slim_bool in_enter, slim_int in_flag)
{
	TTextBoxCompoAuxData *auxdata;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoMode *mode;

	if (!TWnd_IsEnabled(self))
		return slim_false;
	auxdata = TTextBoxCompo_LockAuxData(self, ctx);

	if (in_enter) {
		if (auxdata->fStateFlag & WAVE_TEXTBOXCOMPO_EDITING) {
			TTextBoxCompo_UnlockAuxData(self, ctx);
		} else if (!TTextBoxCompo_IsReadOnly(self)) {
			auxdata->fStateFlag |= WAVE_TEXTBOXCOMPO_EDITING;
			TTextBoxCompo_SendActionEvent(self, WAVE_TEXTBOXCOMPO_ACTION_ENTER, 0);
			mode = auxdata->fMode;
			if (mode->fKeyboardProc || mode->fIMEStartProc) {
				slim_bool result;
				TTextBoxCompo_UnlockAuxData(self, ctx);
				if (mode->fIMEStartProc) {
					SLIM_ASSERT_MSG(mode->fKeyboardProc == slim_nil, "Only mode->fIMEStartProc will be called, and mode->fKeyboardProc will be ignored.");
					result = (*mode->fIMEStartProc)(self, mode->fIMEArg);
				} else {
					result = (*mode->fKeyboardProc)(self);
				}
				if (result == slim_false) {
					auxdata = TTextBoxCompo_LockAuxData(self, ctx);
					auxdata->fStateFlag &= ~WAVE_TEXTBOXCOMPO_EDITING;
					TTextBoxCompo_UnlockAuxData(self, ctx);
					TTextBoxCompo_SendActionEvent(self, WAVE_TEXTBOXCOMPO_ACTION_EXIT, WAVE_TEXTBOXCOMPO_EXITFLAG_CANCEL);
				}
			} else {
				TString str;
				slim_int slen;
				slen = 0;
				str =  TTextBox_TString(auxdata->fTextBox);
				if (str) {
					slen = TString_Length(str);
					iTTextBox_SetSelectedRange(TTextBox_Lock(auxdata->fTextBox), 0, slen, WAVE_TEXTBOXCOMPO_DIRECTION_RIGHT);
					TTextBox_Unlock(auxdata->fTextBox);
					TString_Delete(str);
				}
				TTextBox_InvalCaretRect(auxdata->fTextBox);
				TTextBoxCompo_UnlockAuxData(self, ctx);
			}
		} else {	/* if read-only */
			auxdata->fStateFlag |= WAVE_TEXTBOXCOMPO_EDITING;
			TTextBoxCompo_SendActionEvent(self, WAVE_TEXTBOXCOMPO_ACTION_ENTER, 0);
			iTTextBox_SetSelectedRange(TTextBox_Lock(auxdata->fTextBox), 0, 0, WAVE_TEXTBOXCOMPO_DIRECTION_RIGHT);
			TTextBox_Unlock(auxdata->fTextBox);
			TTextBox_InvalCaretRect(auxdata->fTextBox);
			TTextBoxCompo_UnlockAuxData(self, ctx);
		}
	} else {
		if (auxdata->fStateFlag & WAVE_TEXTBOXCOMPO_EDITING) {
			auxdata->fStateFlag &= ~WAVE_TEXTBOXCOMPO_EDITING;
			TTextBox_InvalCaretRect(auxdata->fTextBox);
			TTextBoxCompo_UnlockAuxData(self, ctx);
			TTextBoxCompo_SendActionEvent(self, WAVE_TEXTBOXCOMPO_ACTION_EXIT, in_flag);
		}else{
			TTextBoxCompo_UnlockAuxData(self, ctx);
		}
	}

	return slim_true;
}

void
TTextBoxCompo_AbortIME(TWnd self)
{
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoMode *mode;

	mode = TTextBoxCompo_LockAuxData(self, ctx)->fMode;
	TTextBoxCompo_UnlockAuxData(self, ctx);

	if (mode->fIMEAbortProc) {
		(*mode->fIMEAbortProc)(self, mode->fIMEArg);
	}
}

slim_bool
TTextBoxCompo_SetSelectedRange(TWnd self, slim_int in_start, slim_int in_len, slim_int in_caret_dir)
{
	slim_bool ret;

	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);

	ret = iTTextBox_SetSelectedRange(TTextBox_Lock(auxdata->fTextBox), in_start, in_len, in_caret_dir);
	TTextBox_Unlock(auxdata->fTextBox);
	TTextBoxCompo_UnlockAuxData(self, ctx);
	return ret;
}

slim_bool
TTextBoxCompo_SelectedRange(TWnd self, slim_int *out_start, slim_int *out_len, slim_int *out_caret_dir)
{
	slim_bool ret;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);

	ret = iTTextBox_SelectedRange(TTextBox_Lock(auxdata->fTextBox), out_start, out_len, out_caret_dir);
	TTextBox_Unlock(auxdata->fTextBox);
	TTextBoxCompo_UnlockAuxData(self, ctx);
	return ret;
}

slim_bool
TTextBoxCompo_InsertTS(TWnd self, TString in_str)
{
	slim_bool ret;
	slim_int start, len, strlen, dir;
	iTTextBox *itbox;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);

	itbox = TTextBox_Lock(auxdata->fTextBox);
	iTTextBox_SelectedRange(itbox, &start, &len, &dir);
	if (len > 0)
		start = -1;
	strlen = TString_Length(in_str);
	ret = iTTextBox_InsertSS(itbox, start, TString_Lock(in_str), strlen);
	TString_Unlock(in_str);
	TTextBox_Unlock(auxdata->fTextBox);
	TTextBoxCompo_UnlockAuxData(self, ctx);
	return ret;
}

slim_bool
TTextBoxCompo_InsertSS(TWnd self, slim_char *in_str, slim_int in_len)
{
	slim_bool ret;
	slim_int start, len, dir;
	iTTextBox *itbox;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);

	itbox = TTextBox_Lock(auxdata->fTextBox);
	iTTextBox_SelectedRange(itbox, &start, &len, &dir);
	if (len > 0)
		start = -1;
	ret = iTTextBox_InsertSS(itbox, start, in_str, in_len);
	TTextBox_Unlock(auxdata->fTextBox);
	TTextBoxCompo_UnlockAuxData(self, ctx);
	return ret;
}

slim_bool
TTextBoxCompo_ReplaceTS(TWnd self, slim_int in_start, slim_int in_len, TString in_str)
{
	slim_bool ret;
	iTTextBox *itbox;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);

	itbox = TTextBox_Lock(auxdata->fTextBox);
	ret = iTTextBox_ReplaceSS(itbox, in_start, in_len, TString_Lock(in_str), TString_Length(in_str));
	TString_Unlock(in_str);
	TTextBox_Unlock(auxdata->fTextBox);
	TTextBoxCompo_UnlockAuxData(self, ctx);
	return ret;
}

slim_bool
TTextBoxCompo_ReplaceSS(TWnd self, slim_int in_start, slim_int in_len, slim_char *in_str, slim_int in_strlen)
{
	slim_bool ret;
	iTTextBox *itbox;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);

	itbox = TTextBox_Lock(auxdata->fTextBox);
	ret = iTTextBox_ReplaceSS(itbox, in_start, in_len, in_str, in_strlen);
	TTextBox_Unlock(auxdata->fTextBox);
	TTextBoxCompo_UnlockAuxData(self, ctx);
	return ret;
}

slim_bool
TTextBoxCompo_Attribute(TWnd self, TColor *out_color, slim_int *out_attr)
{
	TTextBoxAttr tattr;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);

	tattr = TTextBox_Attribute(auxdata->fTextBox);
	TTextBoxCompo_UnlockAuxData(self, ctx);
	*out_attr = WAVE_TEXT_ATTRIBUTE_ATTR(tattr);
	*out_color = WAVE_TEXT_ATTRIBUTE_COLOR(tattr);
	return slim_true;
}

slim_bool
TTextBoxCompo_SetAttribute(TWnd self, TColor in_color, slim_int in_attr)
{
	TTextBoxAttr tattr;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);

	tattr = WAVE_TEXT_ATTRIBUTE(in_color, in_attr);
	TTextBox_SetAttribute(auxdata->fTextBox, tattr);
	TTextBoxCompo_UnlockAuxData(self, ctx);
	return slim_true;
}

slim_bool
TTextBoxCompo_TextAttribute(TWnd self, slim_int in_pos, TColor *out_color, slim_int *out_attr, slim_int *out_start, slim_int *out_len)
{
	TTextBoxAttr tattr;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);

	tattr = TTextBox_TextAttribute(auxdata->fTextBox, in_pos, out_start, out_len);
	TTextBoxCompo_UnlockAuxData(self, ctx);
	*out_attr = WAVE_TEXT_ATTRIBUTE_ATTR(tattr);
	*out_color = WAVE_TEXT_ATTRIBUTE_COLOR(tattr);
	return slim_true;
}

slim_bool
TTextBoxCompo_SetTextAttribute(TWnd self, slim_int in_start, slim_int in_length, TColor in_color, slim_int in_attr)
{
	TTextBoxAttr tattr;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);

	tattr = WAVE_TEXT_ATTRIBUTE(in_color, in_attr);
	TTextBox_SetTextAttribute(auxdata->fTextBox, in_start, in_length, tattr, WAVE_TEXT_ATTRIBUTE_NOMASK);
	TTextBoxCompo_UnlockAuxData(self, ctx);
	return slim_true;
}

slim_bool
TTextBoxCompo_SelectableRange(TWnd self, slim_int *out_start, slim_int *out_len)
{
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);

	*out_start = auxdata->fSelectableRangeStart;
	*out_len = auxdata->fSelectableRangeLength;

	TTextBoxCompo_UnlockAuxData(self, ctx);
	return slim_true;
}

slim_bool
TTextBoxCompo_SetSelectableRange(TWnd self, slim_int in_start, slim_int in_len)
{
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);

	auxdata->fSelectableRangeStart = in_start;
	auxdata->fSelectableRangeLength = in_len;

	TTextBoxCompo_UnlockAuxData(self, ctx);
	return slim_true;
}

slim_bool
TTextBoxCompo_FormatRestriction(TWnd self, slim_int *out_restriction_type, slim_opaque *out_arg)
{
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);

	*out_restriction_type = auxdata->fFormatRestrictionType;
	*out_arg = auxdata->fFormatRestrictionArg;

	TTextBoxCompo_UnlockAuxData(self, ctx);
	return slim_true;
}

slim_bool
TTextBoxCompo_SetFormatRestriction(TWnd self, slim_int in_restriction_type, slim_opaque in_arg)
{
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);

	auxdata->fFormatRestrictionType = in_restriction_type;
	auxdata->fFormatRestrictionArg = in_arg;

	TTextBoxCompo_UnlockAuxData(self, ctx);
	return slim_true;
}

slim_bool
TTextBoxCompo_SetIgnoreLF(TWnd self, slim_bool in_flag)
{
	iTTextBox *itbox;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);

	itbox = TTextBox_Lock(auxdata->fTextBox);
	iTTextBox_IgnoreEnter(itbox, in_flag);
	TTextBox_Unlock(auxdata->fTextBox);
	TTextBoxCompo_UnlockAuxData(self, ctx);
	return slim_true;
}

slim_bool
TTextBoxCompo_IsIgnoreLF(TWnd self)
{
	slim_bool ret;
	iTTextBox *itbox;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);

	itbox = TTextBox_Lock(auxdata->fTextBox);
	ret = iTTextBox_IsIgnoreEnter(itbox);
	TTextBox_Unlock(auxdata->fTextBox);
	TTextBoxCompo_UnlockAuxData(self, ctx);
	return ret;
}

slim_bool
TTextBoxCompo_IsAlwaysShowCaret(TWnd self)
{
	slim_bool ret;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);

	ret = slim_false;
	if (auxdata->fStateFlag & WAVE_TEXTBOXCOMPO_ALWAYS_SHOWCARET)
		ret = slim_true;

	TTextBoxCompo_UnlockAuxData(self, ctx);
	return ret;
}

slim_bool
TTextBoxCompo_SetAlwaysShowCaret(TWnd self, slim_bool in_set)
{
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);

	if (in_set)
		auxdata->fStateFlag |= WAVE_TEXTBOXCOMPO_ALWAYS_SHOWCARET;
	else
		auxdata->fStateFlag &= ~WAVE_TEXTBOXCOMPO_ALWAYS_SHOWCARET;

	TTextBoxCompo_UnlockAuxData(self, ctx);
	return slim_true;
}

slim_bool
TTextBoxCompo_IsNoLoseEditing(TWnd self)
{
	slim_bool ret;
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);

	ret = slim_false;
	if (auxdata->fStateFlag & WAVE_TEXTBOXCOMPO_NOLOSE_EDITING)
		ret = slim_true;

	TTextBoxCompo_UnlockAuxData(self, ctx);
	return ret;
}

slim_bool
TTextBoxCompo_SetNoLoseEditing(TWnd self, slim_bool in_nolose)
{
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata = TTextBoxCompo_LockAuxData(self, ctx);

	if (in_nolose)
		auxdata->fStateFlag |= WAVE_TEXTBOXCOMPO_NOLOSE_EDITING;
	else
		auxdata->fStateFlag &= ~WAVE_TEXTBOXCOMPO_NOLOSE_EDITING;

	TTextBoxCompo_UnlockAuxData(self, ctx);
	return slim_true;
}

void
TTextBoxCompo_SetAutoCropString(TWnd self, slim_bool in_enable)
{
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata;
	TTextBox tbox;

	auxdata = TTextBoxCompo_LockAuxData(self, ctx);
	tbox = auxdata->fTextBox;
	iTTextBox_AutoCropString(TTextBox_Lock(tbox), in_enable);
	TTextBox_Unlock(tbox);
	TTextBoxCompo_UnlockAuxData(self, ctx);
}

slim_bool
TTextBoxCompo_IsAutoCropString(TWnd self)
{
	TTextBoxCompoContext *ctx = (TTextBoxCompoContext *)TWave_ClassContext(TWnd_Wave(self), WAVE_CLASSCONTEXT_TEXTBOX);
	TTextBoxCompoAuxData *auxdata;
	TTextBox tbox;
	slim_bool ret;

	auxdata = TTextBoxCompo_LockAuxData(self, ctx);
	tbox = auxdata->fTextBox;
	ret = iTTextBox_IsAutoCropString(TTextBox_Lock(tbox));
	TTextBox_Unlock(tbox);
	TTextBoxCompo_UnlockAuxData(self, ctx);
	return ret;
}

