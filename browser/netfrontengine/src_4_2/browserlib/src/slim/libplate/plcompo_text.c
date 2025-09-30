/*
	plcompo_text.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libplate.h>
#include <slim/private/libplate.h>

#ifdef SLIM_CONFIG_USE_PLATE

#define	PLATE_PASSWORD_ECHOCHAR SLIM_T("*")
#ifdef STB_PATCHES_107
#define	PLATE_PASSWORD_PIPECHAR SLIM_T("|")
#endif /*STB_PATCHES_107*/



#ifdef  CORE_BUG_1049
#define PLTEXT_DEFAULT_PADDING	0
#define PLTEXT_DEFAULT_BORDER	0

#else   /*CORE_BUG_1049*/

#define PLTEXT_DEFAULT_PADDING	2

#ifdef STB_PATCHES_Bug775
#define PLTEXT_DEFAULT_BORDER	1
#else   /*STB_PATCHES_Bug775*/
#define PLTEXT_DEFAULT_BORDER	2
#endif  /*STB_PATCHES_Bug775*/

#endif  /*CORE_BUG_1049*/



#define PLTEXT_DEFAULT_OVERFLOW	SLIM_STYLE_ENUM_AUTO

#define PLATE_CONFIG_TEXTLINE_CHUNK	20

#define PLTEXT_COLOR_DEFAULT_BACKGROUND		SLIM_COLOR_RGB(236, 233, 216)
#define PLTEXT_COLOR_DEFAULT_DISABLED_TEXT	SLIM_COLOR_RGB(196, 193, 176)

#define PLTEXT_FLAG_NONE					0x0000
#define PLTEXT_FLAG_EDITING					0x0001
#define PLTEXT_FLAG_PROHIBITENTERCONTROL	0x0002
#define PLTEXT_FLAG_SUBMIT					0x0004
#define PLTEXT_FLAG_READONLY				0x0008
#define PLTEXT_FLAG_PASSWORD				0x0010
#define PLTEXT_FLAG_FORMATTED				0x0020
#define PLTEXT_FLAG_MULTILINE				0x0040
#define PLTEXT_FLAG_SETLINEHEIGHT			0x0080
#define PLTEXT_FLAG_INPUTREQUIRED			0x0100

struct TPLTextContext_ {
	slim_int fFlag;
	TString fText;
	slim_int fInputType;
	slim_int fCharset;
	TAWSFont fFont;
	slim_int fInputRestriction;
	TString fInputRestrictionArgs;
	slim_int fMode;
	slim_int fMaxLength;
	slim_int fCaretPos;
	slim_int fSelectPos;
	slim_int fSelectLen;
	slim_int fBytesLimit;
	slim_int fCharsLimit;

	slim_int fCols;
	slim_int fColStart;
	slim_int fMaxCol;
	slim_int fColWidth;
	slim_int fRows;
	slim_int fSize;
	slim_vhandle fLineInfo;
	slim_int fLineInfoChunkNum;
	slim_int fLineStart;
	slim_int fLineNum;
	slim_int fLineHeight;
	TPLPlate fVScrollBar;
	TPLPlate fHScrollBar;
	slim_int fTextAlign;
	slim_int fOverflowX;
	slim_int fOverflowY;
	TString fInputMode;
	TString fPlaceholder;
	TPLPlate fDataList;
#ifdef PLATE_CONFIG_USE_LINEHEIGHT
	slim_bool fSetLineHeight;
#endif /* PLATE_CONFIG_USE_LINEHEIGHT*/

};
typedef struct TPLTextContext_ TPLTextContext;

struct TPLTextLineInfo_ {
	slim_int fOff;
	slim_int fLen;
};
typedef struct TPLTextLineInfo_ TPLTextLineInfo;

static void TPLClassText_SetInterface(TPLClass *in_cls);
static void TPLGlobal_ClassText_SetDefaultStyle(TPLGlobal *self);
static slim_int TPLText_AdjustStringBytes(TPLPlate self, slim_char *in_text, slim_int in_size, slim_bool in_placeholder);

static slim_bool TPLText_NewLineInfo(TPLPlate self);
static void TPLText_DeleteLineInfo(TPLPlate self);
static slim_bool PLText_VScrollCallback(TPLPlate in_scrollbar, slim_opaque in_aux_data, slim_int in_position);
static slim_bool PLText_HScrollCallback(TPLPlate in_scrollbar, slim_opaque in_aux_data, slim_int in_position);
static void TPLText_SetShowScrollBar(TPLPlate self, TPLPlate in_scrollbar, slim_bool in_show);
static void TPLText_UpdateScrollbarRect(TPLPlate self);

static slim_int
TPLText_GetState(TPLPlate self)
{
	if (TPLPlate_GetDisabled(self)) {
		return PWS_STATEFLAG_DISABLED;
	} else if (TPLPlate_IsFocused(self)) {
		return PWS_STATEFLAG_FOCUSED;
	} else {
		return PWS_STATEFLAG_NORMAL;
	}
}

static slim_bool
TPLText_GetDrawTextAndColor(TPLPlate self, TString *out_text, TColor *out_color)
{
	TPLTextContext *ctx;
	TString text;
	TColor color;
	slim_bool is_placeholder;

	is_placeholder = slim_false;
	ctx = TPLPlate_LocateContext(self);
	if (ctx->fText != slim_nil && 0 < TString_Length(ctx->fText)) {
		SLIM_ASSERT(ctx->fText != slim_nil);
		text = ctx->fText;
		color = TPLPlate_GetDrawColorForeground(self);
	} else if (ctx->fPlaceholder != slim_nil && 0 < TString_Length(ctx->fPlaceholder)) {
		SLIM_ASSERT(ctx->fPlaceholder != slim_nil);
		text = ctx->fPlaceholder;
		color = PLTEXT_COLOR_DEFAULT_DISABLED_TEXT;
		is_placeholder = slim_true;
	} else {
		SLIM_ASSERT(ctx->fText && 0 == TString_Length(ctx->fText));
		text = ctx->fText;
		color = TPLPlate_GetDrawColorForeground(self);
	}
	TPLPlate_UnlocateContext(self);

	if (out_text != slim_nil) {
		*out_text = text;
	}
	if (out_color != slim_nil) {
		*out_color = color;
	}

	return is_placeholder;
}

slim_bool
TPLGlobal_ClassText_Initialize(TPLGlobal *self)
{
	TPLClass *cls;
	slim_int result;

	cls = PLClass_New();
	if (cls == slim_nil) {
		return slim_false;
	}
	result = TPLClass_Initialize(cls, PLATE_CLASSID_PLATE, sizeof(TPLTextContext));
	if (result != SLIM_E_OK) {
		goto init_error;
	}
	TPLClass_SetType(cls, PLATE_CLASSTYPE_COMPO);
	/* skin */
	TPLClass_SetControlType(cls, PWS_CONTROLTYPE_TEXT);

	TPLGlobal_Class_Register(self, cls);
	TPLClassText_SetInterface(cls);
	/* style */
	TPLGlobal_ClassText_SetDefaultStyle(self);
	return slim_true;

init_error:
	TPLClass_Delete(cls);
	return slim_false;
}

void
TPLGlobal_ClassText_Finalize(TPLGlobal *self)
{
}

static void
TPLGlobal_ClassText_SetDefaultStyle(TPLGlobal *self)
{
	TPLClass *cls;
	TPLStyle *style;
	TPLTextStyle *text_style;

	cls = TPLGlobal_Class_GetById(self, PLATE_CLASSID_TEXT);
	style = cls->fDefaultStyle;
	text_style = &style->u.fText;

	/* fgclor/bgcolor */
	style->fForegroundColor = PLATE_COMPO_COLOR_DEFAULT_NORMAL_TEXT;
	style->fBackgroundColor = PLTEXT_COLOR_DEFAULT_BACKGROUND;
	/* margin */
	style->fBorder[SLIM_STYLE_LEFT] = PLTEXT_DEFAULT_BORDER;
	style->fBorder[SLIM_STYLE_RIGHT] = PLTEXT_DEFAULT_BORDER;
	style->fBorder[SLIM_STYLE_TOP] = PLTEXT_DEFAULT_BORDER;
	style->fBorder[SLIM_STYLE_BOTTOM] = PLTEXT_DEFAULT_BORDER;
	style->fPadding[SLIM_STYLE_LEFT] = PLTEXT_DEFAULT_PADDING;
	style->fPadding[SLIM_STYLE_RIGHT] = PLTEXT_DEFAULT_PADDING;
#ifdef  CORE_BUG_1049
	style->fPadding[SLIM_STYLE_TOP] = 0;
	style->fPadding[SLIM_STYLE_BOTTOM] = 0;
#else
	style->fPadding[SLIM_STYLE_TOP] = PLTEXT_DEFAULT_PADDING;
	style->fPadding[SLIM_STYLE_BOTTOM] = PLTEXT_DEFAULT_PADDING;
#endif
	/* border style */
	style->fBorderStyle[SLIM_STYLE_LEFT] = SLIM_STYLE_ENUM_INSET;
	style->fBorderStyle[SLIM_STYLE_RIGHT] = SLIM_STYLE_ENUM_INSET;
	style->fBorderStyle[SLIM_STYLE_TOP] = SLIM_STYLE_ENUM_INSET;
	style->fBorderStyle[SLIM_STYLE_BOTTOM] = SLIM_STYLE_ENUM_INSET;
	/* border color */
	style->fBorderColor[SLIM_STYLE_LEFT] = PLATE_COMPO_COLOR_DEFAULT_BORDER;
	style->fBorderColor[SLIM_STYLE_RIGHT] = PLATE_COMPO_COLOR_DEFAULT_BORDER;
	style->fBorderColor[SLIM_STYLE_TOP] = PLATE_COMPO_COLOR_DEFAULT_BORDER;
	style->fBorderColor[SLIM_STYLE_BOTTOM] = PLATE_COMPO_COLOR_DEFAULT_BORDER;
	/* text color */
	text_style->fDisabledTextColor = PLTEXT_COLOR_DEFAULT_DISABLED_TEXT;
	text_style->fSelectedTextColor = PLATE_COMPO_COLOR_DEFAULT_SELECTED_TEXT;
	text_style->fFocusedTextColor = PLATE_COMPO_COLOR_DEFAULT_FOCUSED_TEXT;
	text_style->fReverseTextColor = PLATE_COMPO_COLOR_DEFAULT_FOCUSED_TEXT; /* TODO */
	text_style->fFocusedReverseTextColor = PLATE_COMPO_COLOR_DEFAULT_FOCUSED_TEXT; /* TODO */
	/* background color */
	text_style->fFocusedBackgroundColor = PLTEXT_COLOR_DEFAULT_BACKGROUND;
}

static slim_bool
TPLText_Initialize(TPLPlate self)
{
	TPLStyle *style;
	TPLPlate vscrollbar, hscrollbar;
	TAWSControlInfo info;
	TPLTextContext *ctx;
	TPLGlobal *global;
	iTPLPlate *iplate;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	style = TPLPlate_GetClassStyle(self);

	vscrollbar = PLPlate_New(TPLPlate_GetPL(self), PLATE_CLASSID_SCROLLBAR);
	if (!vscrollbar) {
		return slim_false;
	}
	TPLScrollBar_SetScrollBarProc(vscrollbar, PLText_VScrollCallback, self);
	TPLScrollBar_SetButtonDelta(vscrollbar, 1);
	TPLScrollBar_SetDoubleBar(vscrollbar, slim_true);
	TPLScrollBar_SetWidth(vscrollbar, style->u.fText.fScrollBarWidth);
	TPLScrollBar_SetKnobMinSize(vscrollbar, style->u.fText.fScrollBarKnobMinSize);
	TPLPlate_SetVisible(vscrollbar, slim_false);

	slim_memset(&info, 0, sizeof(TAWSControlInfo));
	info.fVertical = slim_true;
	if(!TPLPlate_SetControlInfo(vscrollbar, &info)){
		TPLPlate_Delete(vscrollbar);
		return slim_false;
	}

	hscrollbar = PLPlate_New(TPLPlate_GetPL(self), PLATE_CLASSID_SCROLLBAR);
	if (!hscrollbar) {
		TPLPlate_Delete(vscrollbar);
		return slim_false;
	}
	TPLScrollBar_SetScrollBarProc(hscrollbar, PLText_HScrollCallback, self);
	TPLScrollBar_SetButtonDelta(hscrollbar, 1);
	TPLScrollBar_SetDoubleBar(hscrollbar, slim_true);
	TPLScrollBar_SetWidth(hscrollbar, style->u.fText.fScrollBarWidth);
	TPLScrollBar_SetKnobMinSize(hscrollbar, style->u.fText.fScrollBarKnobMinSize);
	TPLPlate_SetVisible(hscrollbar, slim_false);

	info.fVertical = slim_false;
	if (!TPLPlate_SetControlInfo(hscrollbar, &info)){
		TPLPlate_Delete(hscrollbar);
		TPLPlate_Delete(vscrollbar);
		return slim_false;
	}

	global = TPLPlate_GetGlobal(self);
	ctx = (TPLTextContext *)TPLPlate_LocateContext(self);
	ctx->fFlag = PLTEXT_FLAG_FORMATTED;
	ctx->fText = slim_nil;
	ctx->fInputType = -1;
	ctx->fCharset = SLIM_CHARSET_UNKNOWN;
	ctx->fFont = 0;
	ctx->fInputRestriction = 0;
	ctx->fInputRestrictionArgs = slim_nil;
	ctx->fInputMode = slim_nil;
	ctx->fMode = 0;
	ctx->fMaxLength = -1;
	ctx->fCaretPos = 0;
	ctx->fSelectPos = 0;
	ctx->fSelectLen = 0;
	ctx->fBytesLimit = global->fPref.fTextControlBytesLimit;
	ctx->fCharsLimit = global->fPref.fTextControlCharsLimit;
	ctx->fCols = 0;
	ctx->fColStart = 0;
	ctx->fMaxCol = 0;
	ctx->fColWidth = 0;
	ctx->fRows = 0;
	ctx->fSize = 0;
	ctx->fLineStart = 0;
	ctx->fLineNum = 0;
	ctx->fLineInfoChunkNum = 0;
	ctx->fLineInfo = slim_nil;
	ctx->fLineHeight = 0;
	ctx->fVScrollBar = vscrollbar;
	ctx->fHScrollBar = hscrollbar;
	ctx->fTextAlign = SLIM_STYLE_ENUM_LEFT;
	ctx->fOverflowX = PLTEXT_DEFAULT_OVERFLOW;
	ctx->fOverflowY = PLTEXT_DEFAULT_OVERFLOW;
	ctx->fPlaceholder = slim_nil;
	ctx->fDataList = slim_nil;
	TPLPlate_UnlocateContext(self);

	if (!TPLText_NewLineInfo(self)){
		TPLPlate_Delete(hscrollbar);
		TPLPlate_Delete(vscrollbar);
		return slim_false;
	}

	iplate = TPLPlate_Locate(self);
	slim_memcpy(iplate->fInternalMargin, style->fInternalMargin, sizeof(iplate->fInternalMargin));
	slim_memcpy(iplate->fBorder, style->fBorder, sizeof(iplate->fBorder));
	slim_memcpy(iplate->fPadding, style->fPadding, sizeof(iplate->fPadding));
	slim_memcpy(iplate->fBorderStyle, style->fBorderStyle, sizeof(iplate->fBorderStyle));
	TPLPlate_Unlocate(self);

	return slim_true;
}

static void
TPLText_Finalize(TPLPlate self)
{
	TPLTextContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	TPLText_DeleteLineInfo(self);

	ctx = (TPLTextContext *)TPLPlate_LockContext(self);
	if (ctx->fText){
		TString_Delete(ctx->fText);
		ctx->fText = slim_nil;
	}
	if (ctx->fPlaceholder){
		TString_Delete(ctx->fPlaceholder);
		ctx->fPlaceholder = slim_nil;
	}
	if (ctx->fInputRestrictionArgs){
		TString_Delete(ctx->fInputRestrictionArgs);
		ctx->fInputRestrictionArgs = slim_nil;
	}
	if (ctx->fInputMode){
		TString_Delete(ctx->fInputMode);
		ctx->fInputMode = slim_nil;
	}
	TPLPlate_Delete(ctx->fHScrollBar);
	TPLPlate_Delete(ctx->fVScrollBar);
	TPLPlate_UnlockContext(self);
}

static TPLPlate
TPLText_ScrollBar(TPLPlate self, slim_bool in_vertical)
{
	TPLTextContext *ctx;
	TPLPlate scrollbar;

	ctx = (TPLTextContext *)TPLPlate_LocateContext(self);
	if (in_vertical){
		scrollbar = ctx->fVScrollBar;
	}else{
		scrollbar = ctx->fHScrollBar;
	}
	TPLPlate_UnlocateContext(self);

	return scrollbar;
}

static slim_bool
TPLText_NewLineInfo(TPLPlate self)
{
	slim_bool ret;
	slim_vhandle handle;
	TPLTextContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	ctx = (TPLTextContext *)TPLPlate_LockContext(self);
	handle = slim_vhandle_alloc(sizeof(TPLTextLineInfo) * PLATE_CONFIG_TEXTLINE_CHUNK);
	if (handle){
		ctx->fLineInfo = handle;
		ctx->fLineInfoChunkNum = 1;
		ret = slim_true;
	}else{
		ctx->fLineInfo = slim_nil;
		ctx->fLineInfoChunkNum = 0;
		ret = slim_false;
	}
	TPLPlate_UnlockContext(self);

	return ret;
}

static void
TPLText_DeleteLineInfo(TPLPlate self)
{
	TPLTextContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	ctx = (TPLTextContext *)TPLPlate_LockContext(self);
	if (ctx->fLineInfo){
		slim_vhandle_free(ctx->fLineInfo);
		ctx->fLineInfo = slim_nil;
		ctx->fLineInfoChunkNum = 0;
	}
	TPLPlate_UnlockContext(self);
}

static slim_bool
TPLText_ExpandLineInfo(TPLPlate self)
{
	TPLTextContext *ctx;
	slim_bool ret;
	slim_int new_size;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	ctx = (TPLTextContext *)TPLPlate_LockContext(self);
	ctx->fLineInfoChunkNum = ctx->fLineInfoChunkNum + 1;
	new_size = sizeof(TPLTextLineInfo) * PLATE_CONFIG_TEXTLINE_CHUNK * ctx->fLineInfoChunkNum;
	ret = slim_vhandle_realloc(ctx->fLineInfo, new_size);
	if (!ret){
		slim_vhandle_free(ctx->fLineInfo);
		ctx->fLineInfo = slim_nil;
		ctx->fLineInfoChunkNum = 0;
	}
	TPLPlate_UnlockContext(self);

	return ret;
}

static slim_bool
TPLText_IsFormatted(TPLPlate self)
{
	TPLTextContext *ctx;
	slim_bool formatted;

	ctx = (TPLTextContext *)TPLPlate_LocateContext(self);
	formatted = SLIM_FLAG_CK(ctx, PLTEXT_FLAG_FORMATTED);
	TPLPlate_UnlocateContext(self);
	return formatted;
}

static void
TPLText_SetFormatted(TPLPlate self, slim_bool in_formatted)
{
	TPLTextContext *ctx;

	ctx = (TPLTextContext *)TPLPlate_LocateContext(self);
	SLIM_FLAG_OP(ctx, PLTEXT_FLAG_FORMATTED, in_formatted);
	TPLPlate_UnlocateContext(self);
}

static slim_bool
TPLText_ReformatText(TPLPlate self)
{
	TI18NCharLenInfo leninfo;
	TPLTextContext *ctx;
	TPLTextLineInfo *lineinfo;
	slim_bool found_linebreak;
	TString str;
	slim_char *text;
	slim_int i, j, n, text_len, cols, line, len, width;
	TRect content_rect;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	if (TPLText_IsFormatted(self)){
		return slim_true;
	}

	ctx = (TPLTextContext *)TPLPlate_LockContext(self);
	if (ctx->fText == slim_nil && (ctx->fPlaceholder == slim_nil || TString_Length(ctx->fPlaceholder) <= 0)){
		TPLPlate_UnlockContext(self);
		return slim_false;
	}

	if (TPLText_GetState(self) == PWS_STATEFLAG_FOCUSED) {
		str = ctx->fText;
		if (str == slim_nil) {
			TPLPlate_UnlockContext(self);
			return slim_false;
		}
	} else {
		TPLText_GetDrawTextAndColor(self, &str, slim_nil);
	}

	lineinfo = (TPLTextLineInfo *)slim_vhandle_lock(ctx->fLineInfo);
	text = TString_Lock(str);

	SLIM_ASSERT(SLIM_FLAG_CK(ctx, PLTEXT_FLAG_MULTILINE));
	ctx->fLineNum = 0;
	ctx->fLineStart = 0;
	ctx->fMaxCol = 0;
	ctx->fColStart = 0;
	TPLPlate_GetContentRect(self, &content_rect);

	TI18NCharLenInfo_Init(&leninfo, ctx->fCharset);

	text_len = slim_strlen(text);
	cols = ctx->fCols;
	if (cols < 1){
		cols = 1;
	}

	line = 0;
	for (i = 0; i < text_len;){
		if (line >= ctx->fLineInfoChunkNum * PLATE_CONFIG_TEXTLINE_CHUNK){
			slim_vhandle_unlock(ctx->fLineInfo);
			if (!TPLText_ExpandLineInfo(self)){
				TString_Unlock(str);
				TPLPlate_UnlockContext(self);
				return slim_false;
			}
			lineinfo = (TPLTextLineInfo *)slim_vhandle_lock(ctx->fLineInfo);
		}
		lineinfo[line].fOff = i;
		len = text_len - i;
		found_linebreak = slim_false;
		width = 0;
		for (j = 0; j < len;){
			if (text[i + j] == SLIM_C('\n')){
				found_linebreak = slim_true;
				break;
			}
			n = slim_i18n_fastcharlen(&text[i + j], len - j, &leninfo);
			n = SLIM_ABS(n);
			if (j + n > len || n == 0){
				break;
			}
			width += PWSGetCharsWidth(TPLPlate_GetParent(self), ctx->fFont, &text[i + j], n, ctx->fCharset);
			if (width > content_rect.fWidth){
				break;
			}
			j += n;
		}
		if (text[i + j] == SLIM_C('\n')){
			found_linebreak = slim_true;
		}
		if (j == 0 && !found_linebreak){
			j = slim_i18n_fastcharlen(&text[i], text_len - i, &leninfo);
			j = SLIM_ABS(j);
			if(j == 0 && i == text_len - 1) {
				j = 1;
			}
		}
		lineinfo[line].fLen = j;

		if (found_linebreak){
			i += lineinfo[line].fLen + 1;
		}else{
			SLIM_ASSERT(lineinfo[line].fLen > 0);
			i += lineinfo[line].fLen;
		}
		line++;
	}
	ctx->fLineNum = line;
	TPLText_SetFormatted(self, slim_true);

	TString_Unlock(str);

	slim_vhandle_unlock(ctx->fLineInfo);
	TPLPlate_UnlockContext(self);
	return slim_true;
}

static slim_int
TPLText_GetCharsNum(TPLPlate self)
{
	TI18NCharLenInfo leninfo;
	TPLTextContext *ctx;
	slim_char *text;
	slim_int len, n, total_chars, total_bytes;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	if (TPLText_GetText(self) == slim_nil){
		return 0;
	}

	ctx = (TPLTextContext *)TPLPlate_LockContext(self);
	text = TString_Lock(ctx->fText);
	len = slim_strlen(text);
	TI18NCharLenInfo_Init(&leninfo, ctx->fCharset);
	total_chars = 0;
	total_bytes = 0;
	for (;;){
		n = slim_i18n_fastcharlen(&text[total_bytes], len - total_bytes, &leninfo);
		if (n == 0){
			break;
		}
		total_bytes += SLIM_ABS(n);
		total_chars++;
	}
	TString_Unlock(ctx->fText);
	TPLPlate_UnlockContext(self);

	return total_chars;
}

static void
TPLText_UpdateScrollBar(TPLPlate self)
{
	TPLTextContext *ctx;
	TPageInputValue value;
	slim_bool need_hscroll;
	slim_bool need_vscroll;

	ctx = (TPLTextContext *)TPLPlate_LockContext(self);

	if (ctx->fOverflowX == SLIM_STYLE_ENUM_HIDDEN) {
		need_hscroll = slim_false;
	} else if (ctx->fMaxCol > ctx->fCols) {
		value.fValueType = SLIM_PAGEINPUT_STYLE_DISABLED;
		value.u.fDisabled = TPLPlate_GetDisabled(self);
		TPLPlate_SetControlValue(ctx->fHScrollBar, &value);
		value.fValueType = SLIM_PAGEINPUT_VALUE_SCROLLBAR;
		value.u.fScrollBar.fStart = ctx->fColStart;
		value.u.fScrollBar.fLength = ctx->fCols;
		value.u.fScrollBar.fDenom = ctx->fMaxCol;
		TPLPlate_SetControlValue(ctx->fHScrollBar, &value);
		need_hscroll = slim_true;
	} else {
		value.fValueType = SLIM_PAGEINPUT_STYLE_DISABLED;
		value.u.fDisabled = slim_true;
		TPLPlate_SetControlValue(ctx->fHScrollBar, &value);
		value.fValueType = SLIM_PAGEINPUT_VALUE_SCROLLBAR;
		value.u.fScrollBar.fStart = 0;
		value.u.fScrollBar.fLength = 1;
		value.u.fScrollBar.fDenom = 1;
		TPLPlate_SetControlValue(ctx->fHScrollBar, &value);
		need_hscroll = (ctx->fOverflowX == SLIM_STYLE_ENUM_SCROLL);
	}
	if (ctx->fOverflowY == SLIM_STYLE_ENUM_HIDDEN) {
		need_vscroll = slim_false;
	} else if (ctx->fLineNum > ctx->fRows) {
		value.fValueType = SLIM_PAGEINPUT_STYLE_DISABLED;
		value.u.fDisabled = TPLPlate_GetDisabled(self);
		TPLPlate_SetControlValue(ctx->fVScrollBar, &value);
		value.fValueType = SLIM_PAGEINPUT_VALUE_SCROLLBAR;
		value.u.fScrollBar.fStart = ctx->fLineStart;
		value.u.fScrollBar.fLength = ctx->fRows;
		value.u.fScrollBar.fDenom = ctx->fLineNum;
		TPLPlate_SetControlValue(ctx->fVScrollBar, &value);
		need_vscroll = slim_true;
	} else {
		value.fValueType = SLIM_PAGEINPUT_STYLE_DISABLED;
		value.u.fDisabled = slim_true;
		TPLPlate_SetControlValue(ctx->fVScrollBar, &value);
		value.fValueType = SLIM_PAGEINPUT_VALUE_SCROLLBAR;
		value.u.fScrollBar.fStart = 0;
		value.u.fScrollBar.fLength = 1;
		value.u.fScrollBar.fDenom = 1;
		TPLPlate_SetControlValue(ctx->fVScrollBar, &value);
		need_vscroll = (ctx->fOverflowY == SLIM_STYLE_ENUM_SCROLL);
	}

	TPLText_SetShowScrollBar(self, ctx->fHScrollBar, need_hscroll);
	TPLText_SetShowScrollBar(self, ctx->fVScrollBar, need_vscroll);
	if (need_hscroll && need_vscroll) {
		TPLScrollBar_SetDoubleBar(ctx->fHScrollBar, slim_true);
		TPLScrollBar_SetDoubleBar(ctx->fVScrollBar, slim_true);
	} else {
		if (ctx->fOverflowX != SLIM_STYLE_ENUM_HIDDEN) {
			TPLScrollBar_SetDoubleBar(ctx->fHScrollBar, slim_false);
		}
		if (ctx->fOverflowY != SLIM_STYLE_ENUM_HIDDEN) {
			TPLScrollBar_SetDoubleBar(ctx->fVScrollBar, slim_false);
		}
	}

	TPLPlate_UnlockContext(self);
}

static void
TPLText_VScroll(TPLPlate self, slim_int in_position)
{
	TPLTextContext *ctx;

	ctx = (TPLTextContext *)TPLPlate_LocateContext(self);
	/*SLIM_DP(("->VScroll %d %d %d", ctx->fRows, ctx->fLineNum, ctx->fLineStart));*/

	if (ctx->fLineStart == in_position){
		TPLPlate_UnlocateContext(self);
		return;
	}

	SLIM_ASSERT(ctx->fLineNum > ctx->fRows);
	if (ctx->fLineNum > ctx->fRows){
		ctx->fLineStart = in_position;
	}

	/* check scrollbar region */
	if (ctx->fLineStart < 0){
		ctx->fLineStart = 0;
	}
	if (ctx->fLineNum > ctx->fRows){
		if ((ctx->fLineStart + ctx->fRows) >= ctx->fLineNum){
			ctx->fLineStart = ctx->fLineNum - ctx->fRows;
		}
	}
	/*SLIM_DP(("<-VScroll %d %d %d", ctx->fRows, ctx->fLineNum, ctx->fLineStart));*/
	TPLPlate_UnlocateContext(self);
	
	TPLText_UpdateScrollBar(self);
	TPLPlate_Inval(self);
}

static void
TPLText_HScroll(TPLPlate self, slim_int in_position)
{
	TPLTextContext *ctx;

	ctx = (TPLTextContext *)TPLPlate_LocateContext(self);
	/*SLIM_DP(("->HScroll %d %d %d", ctx->fCols, ctx->fMaxCol, ctx->fColStart));*/

	if (ctx->fLineStart == in_position){
		TPLPlate_UnlocateContext(self);
		return;
	}

	if (ctx->fMaxCol > ctx->fCols){
		ctx->fColStart = in_position;
	}

	/* check scrollbar region */
	if (ctx->fColStart < 0){
		ctx->fColStart = 0;
	}
	if (ctx->fMaxCol > ctx->fCols){
		if ((ctx->fColStart + ctx->fCols) >= ctx->fMaxCol){
			ctx->fColStart = ctx->fMaxCol - ctx->fCols;
		}
	}
	/*SLIM_DP(("<-HScroll %d %d %d", ctx->fCols, ctx->fMaxCol, ctx->fColStart));*/
	TPLPlate_UnlocateContext(self);
	
	TPLText_UpdateScrollBar(self);
	TPLPlate_Inval(self);
}

static slim_bool
PLText_VScrollCallback(TPLPlate in_scrollbar, slim_opaque in_aux_data, slim_int in_position)
{
	TPLPlate textarea;

	textarea = (TPLPlate)in_aux_data;

	SLIM_ASSERT(TPLPlate_IsClassId(in_scrollbar, PLATE_CLASSID_SCROLLBAR));
	SLIM_ASSERT(TPLPlate_IsClassId(textarea, PLATE_CLASSID_TEXT));

	TPLText_VScroll(textarea, in_position);
	
	return slim_true;
}

static slim_bool
PLText_HScrollCallback(TPLPlate in_scrollbar, slim_opaque in_aux_data, slim_int in_position)
{
	TPLPlate textarea;

	textarea = (TPLPlate)in_aux_data;

	SLIM_ASSERT(TPLPlate_IsClassId(in_scrollbar, PLATE_CLASSID_SCROLLBAR));
	SLIM_ASSERT(TPLPlate_IsClassId(textarea, PLATE_CLASSID_TEXT));
	
	TPLText_HScroll(textarea, in_position);

	return slim_true;
}

void
TPLText_CalcNaturalSize(TPLPlate self, TAWSControlInfo *in_info, slim_int *out_width, slim_int *out_height)
{
	TPLTextContext *ctx;
	TFontMetricsInfo met;
	slim_int line_height, w, h;
	slim_int margin_all[SLIM_STYLE_EDGES];

	TPLPlate_GetFontMetricsInfo(TPL_GetRootPane(TPLPlate_GetPL(self)), in_info->fAWSFont, &met);

	ctx = (TPLTextContext *)TPLPlate_LocateContext(self);
#ifdef PLATE_CONFIG_USE_LINEHEIGHT
	if (!ctx->fSetLineHeight){
		line_height	= (met.fLineHeight == -1) ? met.fAscent + met.fDescent : met.fLineHeight;
	}else{
		line_height = ctx->fLineHeight;
	}
#else /* PLATE_CONFIG_USE_LINEHEIGHT */
	line_height	= (met.fLineHeight == -1) ? met.fAscent + met.fDescent : met.fLineHeight;
#endif /* PLATE_CONFIG_USE_LINEHEIGHT */
	if (ctx->fInputType == SLIM_PAGEINPUT_TEXTAREA){
		w = ((met.fAscent + met.fDescent + 1) * in_info->fCols) / 2;
		h = line_height * in_info->fRows;
		w += TPLScrollBar_GetWidth(ctx->fVScrollBar);
		h += TPLScrollBar_GetWidth(ctx->fHScrollBar);
	}else{
		w = ((met.fAscent + met.fDescent + 1) * in_info->fSize) / 2;
		h = line_height;
	}
	TPLPlate_UnlocateContext(self);

	TPLPlate_CalcMarginSum(self, margin_all);

	*out_width = w + margin_all[SLIM_STYLE_LEFT] + margin_all[SLIM_STYLE_RIGHT];
	*out_height = h + margin_all[SLIM_STYLE_TOP] + margin_all[SLIM_STYLE_BOTTOM];
}

void
TPLText_CalcControlSize(TPLPlate self, slim_int *out_width, slim_int *out_height)
{
	TPLTextContext *ctx;
	iTPLPlate *iplate;
	slim_int w, h;

	ctx = (TPLTextContext *)TPLPlate_LocateContext(self);
	if (ctx->fInputType == SLIM_PAGEINPUT_TEXTAREA){
		w = ctx->fColWidth * ctx->fCols;
		w += TPLScrollBar_GetWidth(ctx->fVScrollBar);
		h = ctx->fLineHeight * ctx->fRows;
		h += TPLScrollBar_GetWidth(ctx->fHScrollBar);
	}else{
		w = ctx->fColWidth * ctx->fSize;
		h = ctx->fLineHeight;
	}
	TPLPlate_UnlocateContext(self);

	iplate = TPLPlate_Locate(self);
	w += iplate->fInternalMargin[SLIM_STYLE_LEFT] + iplate->fInternalMargin[SLIM_STYLE_RIGHT]
		+ iplate->fBorder[SLIM_STYLE_LEFT] + iplate->fBorder[SLIM_STYLE_RIGHT]
		+ iplate->fPadding[SLIM_STYLE_LEFT] + iplate->fPadding[SLIM_STYLE_RIGHT];
	h += iplate->fInternalMargin[SLIM_STYLE_TOP] + iplate->fInternalMargin[SLIM_STYLE_BOTTOM]
		+ iplate->fBorder[SLIM_STYLE_TOP] + iplate->fBorder[SLIM_STYLE_BOTTOM]
		+ iplate->fPadding[SLIM_STYLE_TOP] + iplate->fPadding[SLIM_STYLE_BOTTOM];
	TPLPlate_Unlocate(self);

	*out_width = w;
	*out_height = h;
}

static void
TPLText_AdjustLineHeightAndColWidth(TPLPlate self)
{
	TPLTextContext *ctx;
	TFontMetricsInfo met;

	ctx = (TPLTextContext *)TPLPlate_LockContext(self);
	TPLPlate_GetFontMetricsInfo(TPL_GetRootPane(TPLPlate_GetPL(self)), ctx->fFont, &met);
	if (!SLIM_FLAG_CK(ctx, PLTEXT_FLAG_SETLINEHEIGHT)) {
		ctx->fLineHeight = (met.fLineHeight == -1) ? met.fAscent + met.fDescent : met.fLineHeight;
	}
	ctx->fColWidth = (met.fAscent + met.fDescent + 1) / 2;

	TPLPlate_UnlockContext(self);
}

static void
TPLText_SetFontX(TPLPlate self, TAWSFont in_font)
{
	TPLTextContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	ctx = (TPLTextContext *)TPLPlate_LocateContext(self);
	ctx->fFont = in_font;
	TPLPlate_UnlocateContext(self);
}

void
TPLText_SetFont(TPLPlate self, TAWSFont in_font)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	TPLText_SetFontX(self, in_font);
	TPLText_AdjustLineHeightAndColWidth(self);
}

static slim_bool
TPLText_SetTextNoInval(TPLPlate self, TString in_text)
{
	TPLTextContext *ctx;
	TString text;
	slim_char *str;
	slim_int len;
	slim_bool ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	ret = slim_false;
	ctx = (TPLTextContext *)TPLPlate_LockContext(self);
	if (in_text) {
		str = TString_Lock(in_text);
		len = TPLText_AdjustStringBytes(self, str, slim_strlen(str), slim_false);
		text = String_NewSS(str, len);
		TString_Unlock(in_text);
	} else {
		text = String_NewSS(SLIM_T(""), 0);
	}
	if (text) {
		if (ctx->fText) {
			TString_Delete(ctx->fText);
		}
		ctx->fText = text;
		if (SLIM_FLAG_CK(ctx, PLTEXT_FLAG_MULTILINE)) {
			TPLText_SetFormatted(self, slim_false);
		}
		ret = slim_true;
	}
	TPLPlate_UnlockContext(self);
	return ret;
}

static slim_bool
TPLText_SetPlaceholder(TPLPlate self, TString in_text)
{
	TPLTextContext *ctx;
	TString text;
	slim_char *str;
	slim_int len;
	slim_bool ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	ret = slim_false;
	ctx = (TPLTextContext *)TPLPlate_LockContext(self);
	if (in_text) {
		str = TString_Lock(in_text);
		len = TPLText_AdjustStringBytes(self, str, slim_strlen(str), slim_true);
		text = String_NewSS(str, len);
		TString_Unlock(in_text);
	} else {
		text = String_NewSS(SLIM_T(""), 0);
	}
	if (text) {
		if (ctx->fPlaceholder) {
			TString_Delete(ctx->fPlaceholder);
		}
		ctx->fPlaceholder = text;
		if (SLIM_FLAG_CK(ctx, PLTEXT_FLAG_MULTILINE)) {
			TPLText_SetFormatted(self, slim_false);
		}
		ret = slim_true;
	}
	TPLPlate_UnlockContext(self);
	return ret;
}

slim_bool
TPLText_SetText(TPLPlate self, TString in_text)
{
	slim_int ret;

	ret = TPLText_SetTextNoInval(self, in_text);
	TPLPlate_Inval(self);
	return ret;
}

TString
TPLText_GetText(TPLPlate self)
{
	TPLTextContext *ctx;
	TString str;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	ctx = (TPLTextContext *)TPLPlate_LocateContext(self);
	str = ctx->fText;
	TPLPlate_UnlocateContext(self);
	return str;
}

slim_bool
TPLText_InsertText(TPLPlate self, TString in_text)
{
	/* TODO */
	return slim_true;
}

void
TPLText_SetCaretPos(TPLPlate self, slim_int in_pos)
{
	TPLTextContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	ctx = (TPLTextContext *)TPLPlate_LocateContext(self);
	ctx->fCaretPos = in_pos;
	TPLPlate_UnlocateContext(self);
}

void
TPLText_SetSelect(TPLPlate self, slim_int in_pos, slim_int in_len)
{
	TPLTextContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	ctx = (TPLTextContext *)TPLPlate_LocateContext(self);
	ctx->fSelectPos = in_pos;
	ctx->fSelectLen = in_len;
	TPLPlate_UnlocateContext(self);
}

void
TPLText_GetSelect(TPLPlate self, slim_int *out_pos, slim_int *out_len)
{
	TPLTextContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	ctx = (TPLTextContext *)TPLPlate_LocateContext(self);
	*out_pos = ctx->fSelectPos;
	*out_len = ctx->fSelectLen;
	TPLPlate_UnlocateContext(self);
}

void
TPLText_SetBytesLimit(TPLPlate self, slim_int in_len)
{
	TPLTextContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	ctx = (TPLTextContext *)TPLPlate_LocateContext(self);
	ctx->fBytesLimit = in_len;
	TPLPlate_UnlocateContext(self);
}

slim_int
TPLText_GetBytesLimit(TPLPlate self)
{
	TPLTextContext *ctx;
	slim_int limit;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	ctx = (TPLTextContext *)TPLPlate_LocateContext(self);
	limit = ctx->fBytesLimit;
	TPLPlate_UnlocateContext(self);
	return limit;
}

void
TPLText_SetCharsLimit(TPLPlate self, slim_int in_len)
{
	TPLTextContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	ctx = (TPLTextContext *)TPLPlate_LocateContext(self);
	ctx->fCharsLimit = in_len;
	TPLPlate_UnlocateContext(self);
}

slim_int
TPLText_GetCharsLimit(TPLPlate self)
{
	TPLTextContext *ctx;
	slim_int limit;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	ctx = (TPLTextContext *)TPLPlate_LocateContext(self);
	limit = ctx->fCharsLimit;
	TPLPlate_UnlocateContext(self);
	return limit;
}

void
TPLText_SetMaxLength(TPLPlate self, slim_int in_len)
{
	TPLTextContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	ctx = (TPLTextContext *)TPLPlate_LocateContext(self);
	ctx->fMaxLength = in_len;
	TPLPlate_UnlocateContext(self);
}

slim_int
TPLText_GetMaxLength(TPLPlate self)
{
	TPLTextContext *ctx;
	slim_int limit;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	ctx = (TPLTextContext *)TPLPlate_LocateContext(self);
	limit = ctx->fMaxLength;
	TPLPlate_UnlocateContext(self);
	return limit;
}

static void
TPLText_Show(TPLPlate self, slim_bool in_show)
{
	TPLPlate scrollbar;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	TPLPlate_SetShow(self, in_show);

	scrollbar = TPLText_ScrollBar(self, slim_true);
	TPLPlate_Show(scrollbar, in_show);
	scrollbar = TPLText_ScrollBar(self, slim_false);
	TPLPlate_Show(scrollbar, in_show);
}

static void
TPLText_SetTextAlign(TPLPlate self, slim_int in_textalign)
{
	TPLTextContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	ctx = (TPLTextContext *)TPLPlate_LocateContext(self);
	ctx->fTextAlign = in_textalign;
	TPLPlate_UnlocateContext(self);
}

/* event */

slim_bool
TPLText_IsEditing(TPLPlate self)
{
	TPLTextContext *ctx;
	slim_bool ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	ctx = (TPLTextContext *)TPLPlate_LocateContext(self);
	ret = SLIM_FLAG_CK(ctx, PLTEXT_FLAG_EDITING) ? slim_true : slim_false;
	TPLPlate_UnlocateContext(self);

	return ret;
}

void
TPLText_SetEditing(TPLPlate self, slim_bool in_editing)
{
	TPLTextContext *ctx;
	slim_bool editing, changed;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	ctx = (TPLTextContext *)TPLPlate_LocateContext(self);
	editing = SLIM_FLAG_CK(ctx, PLTEXT_FLAG_EDITING) ? slim_true : slim_false;
	changed = ((in_editing && !editing) || (!in_editing && editing)) ? slim_true : slim_false;
	SLIM_FLAG_OP(ctx, PLTEXT_FLAG_EDITING, in_editing);
	TPLPlate_UnlocateContext(self);

	if (changed){
		TPLPlate_NotifyEnterControl(self, in_editing);
	}
}

static slim_bool
TPLText_IsProhibitEnterControl(TPLPlate self)
{
	TPLTextContext *ctx;
	slim_bool ret;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	ctx = (TPLTextContext *)TPLPlate_LocateContext(self);
	ret = SLIM_FLAG_CK(ctx, PLTEXT_FLAG_PROHIBITENTERCONTROL) ? slim_true : slim_false;
	TPLPlate_UnlocateContext(self);

	return ret;
}

static void
TPLText_SetProhibitEnterControl(TPLPlate self, slim_bool in_notenter)
{
	TPLTextContext *ctx;

	ctx = (TPLTextContext *)TPLPlate_LocateContext(self);
	SLIM_FLAG_OP(ctx, PLTEXT_FLAG_PROHIBITENTERCONTROL, in_notenter);
	TPLPlate_UnlocateContext(self);
}

static slim_bool
TPLText_SetControlInfo(TPLPlate self, TAWSControlInfo *in_info)
{
	TPLTextContext *ctx;
	iTPLPlate *iplate;
	slim_bool is_disabled;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	ctx = (TPLTextContext *)TPLPlate_LockContext(self);

	TPLPlate_SetMode(ctx->fVScrollBar, in_info->fMode);
	TPLPlate_SetMode(ctx->fHScrollBar, in_info->fMode);

	if (in_info->fInputType == SLIM_PAGEINPUT_TEXTAREA) {
		SLIM_FLAG_OP(ctx, PLTEXT_FLAG_MULTILINE, slim_true);
	} else {
		if (in_info->fInputType == SLIM_PAGEINPUT_PASSWORD) {
			SLIM_FLAG_OP(ctx, PLTEXT_FLAG_PASSWORD, slim_true);
		}
		SLIM_FLAG_OP(ctx, PLTEXT_FLAG_MULTILINE, slim_false);
	}
	iplate = TPLPlate_Locate(self);
	is_disabled = SLIM_FLAG_CK(iplate, PLATE_FLAG_DISABLED) ? slim_true : slim_false;
	TPLPlate_SetDisabled(ctx->fVScrollBar, is_disabled);
	TPLPlate_SetDisabled(ctx->fHScrollBar, is_disabled);
	TPLPlate_Unlocate(self);
	ctx->fCols = in_info->fCols;
	ctx->fRows = in_info->fRows;
	ctx->fSize = in_info->fSize;
	ctx->fInputType = in_info->fInputType;
	SLIM_FLAG_OP(ctx, PLTEXT_FLAG_READONLY, in_info->fReadonly);
	ctx->fInputRestriction = in_info->fInputRestriction;
	if (in_info->fInputRestrictionArgs){
		ctx->fInputRestrictionArgs = String_NewTS(in_info->fInputRestrictionArgs);
		if (!ctx->fInputRestrictionArgs){
			goto error_exit;		
		}
	}
	if (in_info->fInputModeValue){
		ctx->fInputMode = String_NewTS(in_info->fInputModeValue);
		if (!ctx->fInputMode){
			goto error_exit;
		}
	}
	if (in_info->fPlaceholder){
		ctx->fPlaceholder = String_NewTS(in_info->fPlaceholder);
		if (!ctx->fPlaceholder){
			goto error_exit;
		}
	}
	SLIM_FLAG_OP(ctx, PLTEXT_FLAG_INPUTREQUIRED, in_info->fInputRequired);
	if (TPLPlate_IsRTL(self)){
		ctx->fTextAlign = SLIM_STYLE_ENUM_RIGHT;
	}

	TPLText_SetMaxLength(self, in_info->fMaxLength);

	ctx->fCharset = in_info->fCharset;
	TPLText_SetFont(self, in_info->fAWSFont);
	if (in_info->fText){
		if (!TPLText_SetTextNoInval(self, in_info->fText)){
			goto error_exit;
		}
	}

	/* color */
	TPLPlate_SetContentBackgroundColor(self, in_info->fBackgroundColor);
	TPLPlate_SetContentForegroundColor(self, in_info->fColor);

	if (SLIM_FLAG_CK(ctx, PLTEXT_FLAG_MULTILINE)) {
		TPLPlate_SetParent(ctx->fVScrollBar, (TPLPlate)in_info->fAWSPane);
		TPLPlate_SetParent(ctx->fHScrollBar, (TPLPlate)in_info->fAWSPane);
		TPLText_SetFormatted(self, slim_false);
	}

	TPLPlate_UnlockContext(self);
	return slim_true;

error_exit:
	if (ctx->fInputRestrictionArgs){
		TString_Delete(ctx->fInputRestrictionArgs);
		ctx->fInputRestrictionArgs = slim_nil;
	}
	if (ctx->fInputMode){
		TString_Delete(ctx->fInputMode);
		ctx->fInputMode = slim_nil;
	}
	if (ctx->fPlaceholder){
		TString_Delete(ctx->fPlaceholder);
		ctx->fPlaceholder = slim_nil;
	}
	TPLPlate_UnlockContext(self);
	return slim_false;
}

static void
TPLText_GetControlInfo(TPLPlate self, TAWSControlInfo *out_info)
{
	TPLTextContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	ctx = (TPLTextContext *)TPLPlate_LocateContext(self);
	out_info->fInputType = ctx->fInputType;
	out_info->fReadonly = SLIM_FLAG_CK(ctx, PLTEXT_FLAG_READONLY) ? slim_true : slim_false;
	out_info->fMaxLength = ctx->fMaxLength;
	out_info->fInputRestriction = ctx->fInputRestriction;
	out_info->fInputRestrictionArgs = ctx->fInputRestrictionArgs;
	out_info->fInputRequired = SLIM_FLAG_CK(ctx, PLTEXT_FLAG_INPUTREQUIRED) ? slim_true : slim_false;
	out_info->fInputModeValue = ctx->fInputMode;
	out_info->fCharset = ctx->fCharset;
	out_info->fAWSFont = ctx->fFont;
	out_info->fText = ctx->fText;
	out_info->fSize = ctx->fSize;
	out_info->fPlaceholder = ctx->fPlaceholder;
#ifdef STB_PATCHES_151
#ifdef EZB_USE_NUMPAD_ENTRY
	out_info->fCols = ctx->fCols;
	out_info->fRows = ctx->fRows;
#endif
#endif /*STB_PATCHES_151 */
	TPLPlate_UnlocateContext(self);
}

static slim_bool
TPLText_SetControlValue(TPLPlate self, TPageInputValue *in_value)
{
	TPLTextContext *ctx;
	slim_bool done, needdraw, needreformat;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	done = slim_false;
	needdraw = slim_false;
	needreformat = slim_false;
	ctx = (TPLTextContext *)TPLPlate_LockContext(self);

	switch (in_value->fValueType){
	case SLIM_PAGEINPUT_VALUE_TEXT:
		done = TPLText_SetTextNoInval(self, in_value->u.fText.fText);
		ctx->fCharset = in_value->u.fText.fCharset;
		SLIM_FLAG_OP(ctx, PLTEXT_FLAG_SUBMIT, in_value->u.fText.fSubmit);
		if (done){
			needreformat = slim_true;
			needdraw = slim_true;
		}
		break;
	case SLIM_PAGEINPUT_VALUE_PLACEHOLDER:
		done = TPLText_SetPlaceholder(self, in_value->u.fText.fText);
		ctx->fCharset = in_value->u.fText.fCharset;
		if (done && !TPLText_IsEditing(self)) {
			needreformat = slim_true;
			needdraw = slim_true;
		}
		break;
	case SLIM_PAGEINPUT_VALUE_LIST:
		if (ctx->fDataList == slim_nil) {
			ctx->fDataList = in_value->u.fDataList;
		}
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_STYLE_SIZE:
		TPLPlate_Resize(self, in_value->u.fSize.fWidth, in_value->u.fSize.fHeight);
		needreformat = slim_true;
		needdraw = slim_true;
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_STYLE_DISABLED:
		if (TPLPlate_GetDisabled(self) != in_value->u.fDisabled) {
			TPLPlate_SetDisabled(self, in_value->u.fDisabled);
			needreformat = slim_true;
			needdraw = slim_true;
			/* scroll bar is disabled in TPLText_UpdateScrollBar().*/
		}
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_STYLE_READONLY:
		/* The LeaveControlProc is already called by the PWSSetControlValue */
		SLIM_FLAG_OP(ctx, PLTEXT_FLAG_READONLY, in_value->u.fReadonly);
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_STYLE_MAXLENGTH:
		TPLText_SetMaxLength(self, in_value->u.fMaxLength);
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_STYLE_SELECT:
		/* TODO */
		break;
	case SLIM_PAGEINPUT_STYLE_AWSFONT:
		TPLText_SetFont(self, in_value->u.fAWSFont);
		needreformat = slim_true;
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_STYLE_TEXTALIGN:
		if (ctx->fTextAlign != in_value->u.fTextAlign){
			TPLText_SetTextAlign(self, in_value->u.fTextAlign);
			needreformat = slim_true;
			needdraw = slim_true;
		}
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_STYLE_TEXTINDENT:
		/* TODO */
		break;
	case SLIM_PAGEINPUT_STYLE_TEXTDECORATION:
		/* TODO */
		break;
	case SLIM_PAGEINPUT_STYLE_WHITESPACE:
		/* TODO */
		break;
	case SLIM_PAGEINPUT_STYLE_OVERFLOW:
		SLIM_ASSERT(in_value->u.fOverflow.fOverflowX == SLIM_STYLE_ENUM_VISIBLE ||
			in_value->u.fOverflow.fOverflowX == SLIM_STYLE_ENUM_HIDDEN ||
			in_value->u.fOverflow.fOverflowX == SLIM_STYLE_ENUM_SCROLL ||
			in_value->u.fOverflow.fOverflowX == SLIM_STYLE_ENUM_AUTO);
		SLIM_ASSERT(in_value->u.fOverflow.fOverflowY == SLIM_STYLE_ENUM_VISIBLE ||
			in_value->u.fOverflow.fOverflowY == SLIM_STYLE_ENUM_HIDDEN ||
			in_value->u.fOverflow.fOverflowY == SLIM_STYLE_ENUM_SCROLL ||
			in_value->u.fOverflow.fOverflowY == SLIM_STYLE_ENUM_AUTO);
		if (ctx->fOverflowX != in_value->u.fOverflow.fOverflowX ||
			ctx->fOverflowY != in_value->u.fOverflow.fOverflowY){
			ctx->fOverflowX = in_value->u.fOverflow.fOverflowX;
			ctx->fOverflowY = in_value->u.fOverflow.fOverflowY;
			TPLText_UpdateScrollBar(self);
			needreformat = slim_true;
			needdraw = slim_true;
		}
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_STYLE_COLOR:
		TPLPlate_SetContentBackgroundColor(self, in_value->u.fColor.fBackgroundColor);
		TPLPlate_SetContentForegroundColor(self, in_value->u.fColor.fColor);
		needdraw = slim_true;
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_STYLE_LINEHEIGHT:
#ifdef PLATE_CONFIG_USE_LINEHEIGHT
		if (ctx->fLineHeight != in_value->u.fLineHeight){
			ctx->fLineHeight = in_value->u.fLineHeight;
			needdraw = slim_true;
		}
		ctx->fSetLineHeight = slim_true;
		done = slim_true;
#endif /* PLATE_CONFIG_USE_LINEHEIGHT */
		break;
	}
	if (needreformat) {
		if (SLIM_FLAG_CK(ctx, PLTEXT_FLAG_MULTILINE)) {
			TPLText_SetFormatted(self, slim_false);
		}
	}
	if (needdraw){
		TPLPlate_Inval(self);
	}
	TPLPlate_UnlockContext(self);
	return done;
}

static TPLPlate
TPLText_GetDataList(TPLPlate self) 
{
	TPLPlate *parent;
	TBrowserPane *brpane;
	TPageDepot *depot;
	TPageInput *page_input, *list_input;
	slim_pix input_pix, list_pix;
	TPageMaker *pmaker;
	THTMLBox *list_box;
	TPLPlate list;
	TPLTextContext *ctx;
	slim_bool ok;

	parent = TPLPlate_GetParent(self);
	if (parent == slim_nil) {
		return slim_nil;
	}
	brpane = TPLPane_GetBrowserPane(parent);
	if (brpane == slim_nil) {
		return slim_nil;
	}
	depot = TBrowserPane_PageDepot(brpane);
	ctx = (TPLTextContext *)TPLPlate_LocateContext(self);
	ok = TPageDepot_CheckHTMLInputTypeForDataList(depot, ctx->fInputType);
	TPLPlate_UnlocateContext(self);
	if (!ok) {
		return slim_nil;
	}

	input_pix = TPLPlate_GetPix(self);
	if (input_pix == slim_pix_nil) {
		return slim_nil;
	}
	page_input = TPageDepot_LocateItem(depot, input_pix);
	list_pix = page_input->uInputCommon.fDataListPix;
	if (list_pix == slim_pix_nil) {
		TPageDepot_UnlocateItem(depot, input_pix);
		return slim_nil;
	}
	pmaker = TBrowserPane_PageMaker(brpane);
	list_box = THTMLPageMaker_LocateItem(pmaker, list_pix);
	if (list_box->uInputElement.fPageInput == slim_pix_nil) {
		THTMLPageMaker_UnlocateItem(pmaker, list_pix);
		TPageDepot_UnlocateItem(depot, input_pix);
		return slim_nil;
	}
	list_input = TPageDepot_LocateItem(depot, list_box->uInputElement.fPageInput);
	list = list_input->uInputCommon.fAWSControl;
	TPageDepot_UnlocateItem(depot, list_box->uInputElement.fPageInput);
	THTMLPageMaker_UnlocateItem(pmaker, list_pix);
	TPageDepot_UnlocateItem(depot, input_pix);

	return list;
}

static slim_bool
TPLText_GetControlValue(TPLPlate self, TPageInputValue *out_value)
{
	slim_bool done;
	TString str;
	TPLTextContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	done = slim_false;
	switch (out_value->fValueType){
	case SLIM_PAGEINPUT_VALUE_TEXT:
		str = TPLText_GetText(self);
		if (str){
			out_value->u.fText.fText = String_NewTS(str);
		}else{
			out_value->u.fText.fText = String_NewCS(SLIM_T(""));
		}
		ctx = (TPLTextContext *)TPLPlate_LocateContext(self);
		out_value->u.fText.fCharset = ctx->fCharset;
		out_value->u.fText.fSubmit = SLIM_FLAG_CK(ctx, PLTEXT_FLAG_SUBMIT) ? slim_true : slim_false;
		TPLPlate_UnlocateContext(self);
		done = (out_value->u.fText.fText) ? slim_true : slim_false;
		break;
	case SLIM_PAGEINPUT_VALUE_LIST:
		ctx = (TPLTextContext *)TPLPlate_LocateContext(self);
		if (ctx->fDataList == slim_nil) {
			ctx->fDataList = TPLText_GetDataList(self);
		}
		out_value->u.fDataList = ctx->fDataList;
		TPLPlate_UnlocateContext(self);
		done = slim_true;
		break;
	case SLIM_PAGEINPUT_STYLE_SIZE:
		/* doing special for text compo in this case is nothing. This case is processed at TPLPlate_GetControlValue(). */
		break;
	case SLIM_PAGEINPUT_STYLE_NATURALSIZE:
		TPLText_CalcNaturalSize(self, out_value->u.fNaturalSize.fAWSControlInfo, &out_value->u.fNaturalSize.fWidth, &out_value->u.fNaturalSize.fHeight);
		done = slim_true;
		break;
	}
	return done;
}

static void
TPLText_CalcContentRectFromBoundRect(TPLPlate self)
{
	TRect content_r, bound_r;
	TPLTextContext *ctx;
	slim_int margin_all[SLIM_STYLE_EDGES];

	TPLPlate_GetBoundRect(self, &bound_r);
	TRect_SetRect(&content_r, &bound_r);
	TPLPlate_CalcMarginSum(self, margin_all);
	PLPlate_InsetStyleEdges(&content_r, margin_all);
	
	ctx = (TPLTextContext *)TPLPlate_LocateContext(self);
	if (ctx->fInputType == SLIM_PAGEINPUT_TEXTAREA) {
		content_r.fWidth -= TPLScrollBar_GetWidth(ctx->fVScrollBar);
		if (TPLPlate_IsRTL(self)) {
			content_r.fX += TPLScrollBar_GetWidth(ctx->fVScrollBar);
		}
		content_r.fHeight -= TPLScrollBar_GetWidth(ctx->fHScrollBar);
	}
	TPLPlate_UnlocateContext(self);

	if (content_r.fWidth < 0) {
		content_r.fWidth = 0;
		content_r.fX = bound_r.fX;
	}
	if (content_r.fHeight < 0) {
		content_r.fHeight = 0;
		content_r.fY = bound_r.fY;
	}
	TPLPlate_SetContentRect(self, &content_r);
}

static void
TPLText_DrawText(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane)
{
	TColor text_color;
	TPLTextLineInfo *lineinfo;
	TRect old_clip, new_clip;
	TString str;
	slim_char *text;
	slim_int line, n;
	slim_int max_echo, echo_width, repeat, i, x, y, bottom, height, x_extra;
	TRect content_rect;
	TPLTextContext *ctx;
	TDrawTextInfo info;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	ctx = TPLPlate_LockContext(self);
	
	if (!ctx->fText && (!ctx->fPlaceholder || TString_Length(ctx->fPlaceholder) <= 0)) {
		goto escape;
	}
	if (!TPLText_IsFormatted(self)) {
		if (TPLText_ReformatText(self)) {
			TPLText_UpdateScrollBar(self);
			TPLText_CalcContentRectFromBoundRect(self);
		}else{
			goto escape;
		}
	}

	TPLPlate_GetContentRect(self, &content_rect);

	/* draw text */
 	PWSGetClipRect(in_pane, in_dc, &old_clip);
	if (!TRect_IntersectRect(&old_clip, &content_rect, &new_clip)) {
		goto escape_with_recover_clip;
	}
	PWSSetClipRect(in_pane, in_dc, &new_clip);

	height = SLIM_MIN(content_rect.fHeight, ctx->fLineHeight);
	if (height <= 0) {
		goto escape_with_recover_clip;
	}

	x_extra = ctx->fColStart * ctx->fColWidth;
	x = content_rect.fX;
	y = content_rect.fY;
	if (TPLText_GetState(self) == PWS_STATEFLAG_FOCUSED) {
		str = ctx->fText;
		if (str == slim_nil) {
			goto escape_with_recover_clip;
		}
		text_color = TPLPlate_GetDrawColorForeground(self);
	} else {
		TPLText_GetDrawTextAndColor(self, &str, &text_color);
	}
	text = TString_Lock(str);
	if (!SLIM_FLAG_CK(ctx, PLTEXT_FLAG_MULTILINE)) {
		if (!SLIM_FLAG_CK(ctx, PLTEXT_FLAG_PASSWORD)) {
			TDrawTextInfo_Initialize(&info, ctx->fCharset, x - x_extra, y, content_rect.fWidth + x_extra, height, 0, 0, 0, ctx->fFont, text_color);
			TPLPlate_DrawText(self, ctx->fTextAlign, in_pane, in_dc, text, slim_strlen(text), &info);
		} else {
			echo_width = PWSGetCharsWidth(in_pane, ctx->fFont, PLATE_PASSWORD_ECHOCHAR, 1, ctx->fCharset);
			max_echo = content_rect.fWidth / echo_width;
			repeat = SLIM_MIN(max_echo, TPLText_GetCharsNum(self));
			for (i = 0; i < repeat; i++) {
				TDrawTextInfo_Initialize(&info, ctx->fCharset, x - x_extra, y, echo_width + x_extra, height, 0, 0, 0, ctx->fFont, text_color);
				TPLPlate_DrawText(self, ctx->fTextAlign, in_pane, in_dc, PLATE_PASSWORD_ECHOCHAR, 1, &info);
				x += echo_width;
			}
			if (repeat == 0) {
				SLIM_ASSERT(!ctx->fText || TString_Length(ctx->fText) <= 0);
				TDrawTextInfo_Initialize(&info, ctx->fCharset, x - x_extra, y, content_rect.fWidth + x_extra, height, 0, 0, 0, ctx->fFont, text_color);
				TPLPlate_DrawText(self, ctx->fTextAlign, in_pane, in_dc, text, slim_strlen(text), &info);
			}
		}
	} else {
		lineinfo = (TPLTextLineInfo *)slim_vhandle_lock(ctx->fLineInfo);
		line = ctx->fLineStart;
		bottom = y + height;
		for (n = 0; n < ctx->fRows; n++) {
			if (line >= ctx->fLineNum) {
				break;
			}
			TDrawTextInfo_Initialize(&info, ctx->fCharset, x - x_extra, y, content_rect.fWidth + x_extra, height, 0, 0, 0, ctx->fFont, text_color);
			TPLPlate_DrawText(self, ctx->fTextAlign, in_pane, in_dc, text + lineinfo[line].fOff, lineinfo[line].fLen, &info);
			line++;
			x = content_rect.fX;
			y += ctx->fLineHeight;
			if (bottom < content_rect.fY + content_rect.fHeight) {
				bottom = SLIM_MIN(y + height, content_rect.fY + content_rect.fHeight);
				height = bottom - y;
				if (height <= 0) {
					break;
				}
			}
		}
		slim_vhandle_unlock(ctx->fLineInfo);
	}
	TString_Unlock(str);

escape_with_recover_clip:
	PWSSetClipRect(in_pane, in_dc, &old_clip);
escape:
	TPLPlate_UnlockContext(self);
}

static void
TPLText_DrawBuiltin(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane)
{
	TPLTextContext *ctx;
	TColor base_color;
	TRect rect, surface;
	TPLPlate scrollbar;
	iTPLPlate *iplate;
	TColor border_colors[SLIM_STYLE_EDGES];

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	base_color = TPLPlate_GetDrawColorBackground(self);
	TPLPlate_GetDrawBorderColors(self, border_colors);

	TPLPlate_GetSurfaceRect(self, &surface);
	if (surface.fWidth > 4 && surface.fHeight > 4) {
		TPLPlate_FillRect(in_pane, in_dc, &surface, base_color);
		TRect_SetRect(&rect, &surface);
		iplate = TPLPlate_Lock(self);
		PLPlate_InsetStyleEdges(&rect, iplate->fBorder);
		PWSDrawBorder((TAWSPane)in_pane, in_dc, &surface, &rect, border_colors, iplate->fBorderStyle);
		TPLPlate_Unlock(self);
	} else {
		TPLPlate_FillRect(in_pane, in_dc, &surface, base_color);
	}

	TPLText_DrawText(self, in_dc, in_pane);

	ctx = (TPLTextContext *)TPLPlate_LockContext(self);
	if (SLIM_FLAG_CK(ctx, PLTEXT_FLAG_MULTILINE)) {
		scrollbar = TPLText_ScrollBar(self, slim_true);
		TPLPlate_Draw(in_pane, in_dc, scrollbar, slim_true);
		scrollbar = TPLText_ScrollBar(self, slim_false);
		TPLPlate_Draw(in_pane, in_dc, scrollbar, slim_true);
	}
	TPLPlate_UnlockContext(self);
}


static TPLSkin
TPLText_GetSkin(TPLPlate self)
{
	TPLClass *cls;
	TPLGlobal *global;
	TRect bound;

	cls = TPLPlate_GetClass(self);
	global = TPLPlate_GetGlobal(self);
	TPLPlate_GetBoundRect(self, &bound);

	/* surface */
	return TPLGlobal_Class_GetSkin(global, cls, TPLText_GetState(self), PWS_SKIN_TEXT_ID_NORMAL, bound.fHeight);
}

static void
TPLText_DrawSkin(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane)
{
	TRect bound;
	TPLTextContext *ctx;
	TPLSkin skin;
	TPLPlate scrollbar;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	TPLPlate_GetBoundRect(self, &bound);
	skin = TPLText_GetSkin(self);
	if (skin){
		TPLPlate_DrawSkin(in_pane, in_dc, skin, &bound);
	}
	/* text */
	TPLText_DrawText(self, in_dc, in_pane);

	ctx = (TPLTextContext *)TPLPlate_LockContext(self);
	if (SLIM_FLAG_CK(ctx, PLTEXT_FLAG_MULTILINE)) {
		scrollbar = TPLText_ScrollBar(self, slim_true);
		TPLPlate_Draw(in_pane, in_dc, scrollbar, slim_true);
		scrollbar = TPLText_ScrollBar(self, slim_false);
		TPLPlate_Draw(in_pane, in_dc, scrollbar, slim_true);
	}
	TPLPlate_UnlockContext(self);
}

void
TPLText_CalcDrawColorsDefaultProc(TPLPlate self, TPWSDrawColors *out_colors, TPWSControlStatus *in_status)
{
	TPLStyle *style;
	TPLTextStyle *text_style;
	TColor active_fg_color;
	TPWSContentColors *content_colors;

	style = TPLPlate_GetClassStyle(self);
	text_style = &style->u.fText;
	content_colors = in_status->fContentColors;

	if (content_colors->fForeground != SLIM_COLOR_TRANSPARENT){
		active_fg_color = content_colors->fForeground;
	}else{
		active_fg_color = style->fForegroundColor;
	}

	if (content_colors->fBackground != SLIM_COLOR_TRANSPARENT){
		out_colors->fBackground = content_colors->fBackground;
		switch(in_status->fState){
		case PWS_STATEFLAG_DISABLED:
			out_colors->fForeground = PLPlate_CalcDisabledTextColorByBackgroundColor(out_colors->fBackground);
			break;
		case PWS_STATEFLAG_FOCUSED:
			out_colors->fForeground = PLPlate_CalcFocusedTextColorByBackgroundColor(out_colors->fBackground);
			break;
		case PWS_STATEFLAG_NORMAL:
			out_colors->fForeground = content_colors->fForeground;
			break;
		default:
			SLIM_ASSERT(slim_false);
			out_colors->fForeground = content_colors->fForeground;
		}
	}else{
		switch(in_status->fState){
		case PWS_STATEFLAG_DISABLED:
			out_colors->fForeground = text_style->fDisabledTextColor;
			out_colors->fBackground = style->fBackgroundColor;
			break;
		case PWS_STATEFLAG_FOCUSED:
			out_colors->fForeground = text_style->fFocusedTextColor;
			out_colors->fBackground = text_style->fFocusedBackgroundColor;
			break;
		case PWS_STATEFLAG_NORMAL:
			out_colors->fForeground = active_fg_color;
			out_colors->fBackground = style->fBackgroundColor;
			break;
		default:
			SLIM_ASSERT(slim_false);
			out_colors->fForeground = active_fg_color;
			out_colors->fBackground = style->fBackgroundColor;
		}
	}

	/* border color */
	slim_memcpy(out_colors->fBorder, style->fBorderColor, sizeof(TColor) * SLIM_STYLE_EDGES);
}

static void
TPLText_Draw(TPLPlate self, TPLDrawContext in_dc, TPLPlate in_pane)
{
	slim_int drawtype;
	TPLTextContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	drawtype = TPLPlate_CalcDrawType(self);

	ctx = (TPLTextContext *)TPLPlate_LockContext(self);
	if (drawtype == PWS_CONTROL_DRAWTYPE_BUILTIN){
		TPLScrollBar_SetDrawType(ctx->fVScrollBar, drawtype);
		TPLScrollBar_SetDrawType(ctx->fHScrollBar, drawtype);
	}else{
		TPLScrollBar_SetDrawType(ctx->fVScrollBar, PWS_CONTROL_DRAWTYPE_DEFAULT);
		TPLScrollBar_SetDrawType(ctx->fHScrollBar, PWS_CONTROL_DRAWTYPE_DEFAULT);
	}
	TPLPlate_CalcDrawColors(self, drawtype, TPLText_GetState(self), TPLText_GetSkin(self), TPLText_CalcDrawColorsDefaultProc);
	TPLPlate_UnlockContext(self);

	switch (drawtype){
	case PWS_CONTROL_DRAWTYPE_BUILTIN:
		TPLText_DrawBuiltin(self, in_dc, in_pane);
		break;
	case PWS_CONTROL_DRAWTYPE_SKIN:
		TPLText_DrawSkin(self, in_dc, in_pane);
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
}

static void
TPLText_MoveTo(TPLPlate self, slim_int in_x, slim_int in_y)
{
	TPLPlate scrollbar;
	iTPLPlate *iplate;

	iplate = TPLPlate_Locate(self);
	iplate->fBoundRect.fX = in_x;
	iplate->fBoundRect.fY = in_y;
	TPLPlate_Unlocate(self);

	TPLText_UpdateScrollbarRect(self);

	TPLText_CalcContentRectFromBoundRect(self);

	if (TPLPlate_IsRTL(self)){
		scrollbar = TPLText_ScrollBar(self, slim_true);
		TPLPlate_ChangeScrollBarPosition(self, scrollbar);
	}
}


static void
TPLText_UpdateScrollbarRect(TPLPlate self)
{
	TPLPlate v_scrollbar, h_scrollbar;
	slim_int x, y, width, height, v_scrollbar_width, h_scrollbar_height;
	TRect bound, scrollbar_r;
	iTPLPlate *iplate;

	TPLPlate_GetBoundRect(self, &bound);
	iplate = TPLPlate_Locate(self);

	v_scrollbar = TPLText_ScrollBar(self, slim_true);
	v_scrollbar_width = TPLScrollBar_GetWidth(v_scrollbar);
	x = bound.fX + bound.fWidth - v_scrollbar_width - iplate->fInternalMargin[SLIM_STYLE_RIGHT] - iplate->fBorder[SLIM_STYLE_RIGHT];
	y = bound.fY + iplate->fInternalMargin[SLIM_STYLE_TOP] + iplate->fBorder[SLIM_STYLE_TOP];
	width = v_scrollbar_width;
	height = bound.fHeight - iplate->fInternalMargin[SLIM_STYLE_TOP] - iplate->fInternalMargin[SLIM_STYLE_BOTTOM]
		- iplate->fBorder[SLIM_STYLE_TOP] - iplate->fBorder[SLIM_STYLE_BOTTOM];
	TRect_SetXYWH(&scrollbar_r, x, y, width, height);
	TPLPlate_SetBoundRect(v_scrollbar, &scrollbar_r);

	h_scrollbar = TPLText_ScrollBar(self, slim_false);
	h_scrollbar_height = TPLScrollBar_GetWidth(h_scrollbar);
	x = bound.fX + iplate->fInternalMargin[SLIM_STYLE_LEFT] + iplate->fBorder[SLIM_STYLE_LEFT];
	y = bound.fY + bound.fHeight - h_scrollbar_height - iplate->fInternalMargin[SLIM_STYLE_BOTTOM] - iplate->fBorder[SLIM_STYLE_BOTTOM];
	width = bound.fWidth - iplate->fInternalMargin[SLIM_STYLE_LEFT] - iplate->fInternalMargin[SLIM_STYLE_RIGHT]
		- iplate->fBorder[SLIM_STYLE_LEFT] - iplate->fBorder[SLIM_STYLE_RIGHT];
	height = h_scrollbar_height;
	TRect_SetXYWH(&scrollbar_r, x, y, width, height);
	TPLPlate_SetBoundRect(h_scrollbar, &scrollbar_r);

	TPLPlate_Unlocate(self);

	if (TPLPlate_IsRTL(self)){
		TPLPlate_ChangeScrollBarPosition(self, v_scrollbar);
	}
}

static void
TPLText_Resize(TPLPlate self, slim_int in_width, slim_int in_height)
{
	iTPLPlate *iplate;
	TPLTextContext *ctx;

	iplate = TPLPlate_Lock(self);
	iplate->fBoundRect.fWidth = in_width;
	iplate->fBoundRect.fHeight = in_height;

	TPLText_UpdateScrollbarRect(self);

	TPLText_CalcContentRectFromBoundRect(self);
	
	ctx = (TPLTextContext *)TPLPlate_LocateContext(self);
	if (ctx->fColWidth > 0){
		ctx->fCols = iplate->fContentRect.fWidth / ctx->fColWidth;
	}
	if (ctx->fLineHeight > 0){
		ctx->fRows = iplate->fContentRect.fHeight / ctx->fLineHeight;
	}
	TPLPlate_UnlocateContext(self);
	TPLPlate_Unlock(self);

	TPLText_UpdateScrollBar(self);
}

static void
TPLText_EnterControl(TPLPlate self)
{
	TPLGlobal *global;
	slim_bool ret;
	TPLTextContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	if (TPLText_IsProhibitEnterControl(self))
		return;

	global = TPLPlate_GetGlobal(self);
	ret = slim_false;

	ctx = (TPLTextContext *)TPLPlate_LockContext(self);
	if (global->fTextControlEnterProc && !SLIM_FLAG_CK(ctx, PLTEXT_FLAG_READONLY)) {
		ret = (global->fTextControlEnterProc)(self, global->fTextControlEnterArg);
	}
	TPLPlate_UnlockContext(self);

	TPLText_SetEditing(self, ret);
}

static void
TPLText_LeaveControl(TPLPlate self)
{
	TPLGlobal *global;
	slim_bool ret;
	TPLTextContext *ctx;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	global = TPLPlate_GetGlobal(self);
	ret = slim_false;

	ctx = (TPLTextContext *)TPLPlate_LockContext(self);
	if (global->fTextControlLeaveProc && !SLIM_FLAG_CK(ctx, PLTEXT_FLAG_READONLY)) {
		ret = (global->fTextControlLeaveProc)(self, global->fTextControlLeaveArg);
	}
	TPLPlate_UnlockContext(self);

	if (ret){
		TPLText_SetEditing(self, slim_false);
		TPLPlate_Inval(self);
	}
}

static slim_bool
TPLText_Blur(TPLPlate self)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	if (TPLText_IsEditing(self)) {
		TPLPlate_LeaveCompo(self);
	}
	TPLText_SetEditing(self, slim_false);
	return slim_true;
}

static void
TPLText_SetDisabled(TPLPlate self, slim_bool in_disabled)
{
	iTPLPlate *iplate;
	TPageInputValue value;

	if (TPLText_IsEditing(self)){
		TPLText_SetEditing(self, slim_false);
	}

	iplate = TPLPlate_Locate(self);
	SLIM_FLAG_OP(iplate, PLATE_FLAG_DISABLED, in_disabled);
	TPLPlate_Unlocate(self);

	value.fValueType = SLIM_PAGEINPUT_STYLE_DISABLED;
	value.u.fDisabled = in_disabled;
	TPLPlate_SetControlValue(TPLText_ScrollBar(self, slim_true), &value);
	TPLPlate_SetControlValue(TPLText_ScrollBar(self, slim_false), &value);
}

static slim_int
TPLText_QueryCursor(TPLPlate self, slim_int in_x, slim_int in_y)
{
	TPLPlate scrollbar;
	slim_int x, y;

	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	if (!TPLPlate_GetDisabled(self)) {
		x = in_x;
		y = in_y;
		scrollbar = TPLText_ScrollBar(self, slim_true);
		if (TPLPlate_IsOnScrollBar(self, scrollbar, x, y)) {
			TPLPlate_ConvertPositionToScrollbarLocal(self, scrollbar, &x, &y);
			return TPLPlate_QueryCursor(scrollbar, x, y);
		}
		scrollbar = TPLText_ScrollBar(self, slim_false);
		if (TPLPlate_IsOnScrollBar(self, scrollbar, x, y)) {
			TPLPlate_ConvertPositionToScrollbarLocal(self, scrollbar, &x, &y);
			return TPLPlate_QueryCursor(scrollbar, x, y);
		}
		return SLIM_CURSOR_SHAPE_TEXT;
	}
	/* TODO: When textcompo is disabled, Cursor on charactor (not content rect) should be SLIM_CURSOR_SHAPE_TEXT. */
	return SLIM_CURSOR_SHAPE_DEFAULT;
}

static slim_int
TPLText_AdjustStringBytes(TPLPlate self, slim_char *in_text, slim_int in_size, slim_bool in_placeholder)
{
	TPLTextContext *ctx;
	TI18NCharLenInfo leninfo;
	slim_int n, max_chars, total_chars, total_bytes, limit_bytes;
	
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));
	SLIM_ASSERT(in_text != slim_nil);

	ctx = (TPLTextContext *)TPLPlate_LockContext(self);

	TI18NCharLenInfo_Init(&leninfo, ctx->fCharset);

	if (ctx->fBytesLimit > 0){
		limit_bytes = SLIM_MIN(ctx->fBytesLimit, in_size);
	}else{
		limit_bytes = in_size;
	}
	if (ctx->fCharsLimit > 0){
		max_chars = SLIM_MIN(ctx->fCharsLimit, ctx->fMaxLength);
	}else{
		max_chars = ctx->fMaxLength;
	}
	if (in_placeholder) {
		max_chars = -1;
	}
	total_chars = 0;
	total_bytes = 0;
	for (;;){
		if (0 <= max_chars && max_chars <= total_chars){
			break;
		}
		n = slim_i18n_fastcharlen(&in_text[total_bytes], limit_bytes - total_bytes, &leninfo);
		if (n == 0){
			if (total_bytes == limit_bytes - 1) {
				total_bytes += 1;
			} 
			break;
		}
		total_bytes += SLIM_ABS(n);
		total_chars++;
	}
	TPLPlate_UnlockContext(self);

	return total_bytes;
}

static slim_bool
TPLText_OnKeyPress(TPLPlate self, TPLEvent *in_event)
{
	TPLTextContext *ctx;
	slim_int rows;
	slim_bool ret;

	/*SLIM_DP(("TPLText_OnKeyPress(): code:%08x, char:%08x, modifier:%08x", in_event->u.Key.fCode, in_event->u.Key.fChar, in_event->u.Key.fModifier));*/

	TPLPlate_DefaultControl_OnKeyPress(self, in_event);

	ctx = (TPLTextContext *)TPLPlate_LocateContext(self);
	rows = ctx->fRows;
	TPLPlate_UnlocateContext(self);

	ret = slim_false;
	switch (in_event->u.Key.fCode) {
	case SLIM_VK_PAGE_UP:
		TPLText_VScroll(self, -rows);
		ret = slim_true;
		break;
	case SLIM_VK_PAGE_DOWN:
		TPLText_VScroll(self, rows);
		ret = slim_true;
		break;
	case SLIM_VK_LEFT:
		TPLText_HScroll(self, -1);
		ret = slim_true;
		break;
	case SLIM_VK_RIGHT:
		TPLText_HScroll(self, 1);
		ret = slim_true;
		break;
	case SLIM_VK_UP:
		TPLText_VScroll(self, -1);
		ret = slim_true;
		break;
	case SLIM_VK_DOWN:
		TPLText_VScroll(self, 1);
		ret = slim_true;
		break;
	default:
		break;
	}
	return ret;
}

static slim_bool
TPLText_NotifyMouseEvent(TPLPlate self, TPLEvent *in_event)
{
	slim_bool ret;
	TPLPlate scrollbar;
	slim_bool is_onscrollbar;
	TPLEvent event;

	is_onscrollbar = slim_false;
	scrollbar = TPLText_ScrollBar(self, slim_true);
	if (scrollbar){
		if (TPLPlate_IsOnScrollBar(self, scrollbar, in_event->u.Mouse.fX, in_event->u.Mouse.fY))
			is_onscrollbar = slim_true;
	}
	if (!is_onscrollbar){
		scrollbar = TPLText_ScrollBar(self, slim_false);
		if (scrollbar){
			if (TPLPlate_IsOnScrollBar(self, scrollbar, in_event->u.Mouse.fX, in_event->u.Mouse.fY))
				is_onscrollbar = slim_true;
		}
	} 
	
	if (is_onscrollbar){
		TPLText_SetProhibitEnterControl(self, slim_true);
	}

	switch (in_event->fType){
	case PLATE_EVENT_MouseMove:
		TPLPlate_DefaultControl_OnMouseMove(self, in_event);
		break;
	case PLATE_EVENT_MouseDrag:
		TPLPlate_DefaultControl_OnMouseDrag(self, in_event);
		break;
	case PLATE_EVENT_MouseDown:
		TPLPlate_DefaultControl_OnMouseDown(self, in_event);
		break;
	case PLATE_EVENT_MouseUp:
		TPLPlate_DefaultControl_OnMouseUp(self, in_event);
		break;
	case PLATE_EVENT_MouseWheel:
		TPLPlate_DefaultControl_OnMouseWheel(self, in_event);
		break;
	case PLATE_EVENT_DblClick:
		TPLPlate_DefaultControl_OnDblClick(self, in_event);
		break;
	case PLATE_EVENT_ContextMenu:
		TPLPlate_DefaultControl_OnContextMenu(self, in_event);
		break;
	case PLATE_EVENT_Click:
		TPLPlate_DefaultControl_OnClick(self, in_event);
		break;
	default:
		SLIM_ASSERT(slim_false);
	}
	
	ret = slim_false;
	if (is_onscrollbar){
		TPLText_SetProhibitEnterControl(self, slim_false);
		if (!TPLPlate_GetDisabled(scrollbar)){
			TPLEvent_Duplicate(&event, in_event);
			TPLPlate_ConvertPositionToScrollbarLocal(self, scrollbar, &event.u.Mouse.fX, &event.u.Mouse.fY);
			TPLEvent_Redirect(&event, scrollbar);
			ret = slim_true;
		}
	}

	return ret;
}

static slim_bool
TPLText_OnMouseMove(TPLPlate self, TPLEvent *in_event)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));
	if (TPLText_NotifyMouseEvent(self, in_event))
		return slim_true;

	return slim_true;
}

static slim_bool
TPLText_OnMouseDrag(TPLPlate self, TPLEvent *in_event)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));
	if (TPLText_NotifyMouseEvent(self, in_event))
		return slim_true;

	return slim_true;
}

static slim_bool
TPLText_OnMouseDown(TPLPlate self, TPLEvent *in_event)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));
	if (TPLText_NotifyMouseEvent(self, in_event))
		return slim_true;

	return slim_true;
}

static slim_bool
TPLText_OnMouseUp(TPLPlate self, TPLEvent *in_event)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));
	if (TPLText_NotifyMouseEvent(self, in_event))
		return slim_true;

	return slim_true;
}

static slim_bool
TPLText_OnMouseWheel(TPLPlate self, TPLEvent *in_event)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));
	if (TPLText_NotifyMouseEvent(self, in_event))
		return slim_true;

	return slim_true;
}

static slim_bool
TPLText_OnClick(TPLPlate self, TPLEvent *in_event)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));
	if (TPLText_NotifyMouseEvent(self, in_event))
		return slim_true;

	return slim_true;
}

static slim_bool
TPLText_OnDblClick(TPLPlate self, TPLEvent *in_event)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));
	if (TPLText_NotifyMouseEvent(self, in_event))
		return slim_true;

	return slim_true;
}

static slim_bool
TPLText_OnContextMenu(TPLPlate self, TPLEvent *in_event)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));
	if (TPLText_NotifyMouseEvent(self, in_event))
		return slim_true;

	return slim_true;
}

static void
TPLClassText_SetInterface(TPLClass *in_cls)
{
	TPLClassInterface interface;
	TPLClassInterface_Clear(&interface);
	TPLClassInterface_SetDefaultControlKeyEventProc(&interface);
	TPLClassInterface_SetDefaultControlMouseEventProc(&interface);
	interface.fInitializeProc = TPLText_Initialize;
	interface.fFinalizeProc = TPLText_Finalize;
	interface.fShowProc = TPLText_Show;
	interface.fDrawProc = TPLText_Draw;
	interface.fMoveToProc = TPLText_MoveTo;
	interface.fResizeProc = TPLText_Resize;
	interface.fEnterControlProc = TPLText_EnterControl;
	interface.fLeaveControlProc = TPLText_LeaveControl;
	interface.fBlurProc = TPLText_Blur;
	interface.fSetDisabledProc = TPLText_SetDisabled;
	interface.fQueryCursorProc = TPLText_QueryCursor;
	interface.fQueryUIGuidanceProc = TPLPlate_DefaultControl_QueryUIGuidance;
	interface.fSetControlInfoProc = TPLText_SetControlInfo;
	interface.fGetControlInfoProc = TPLText_GetControlInfo;
	interface.fSetControlValueProc = TPLText_SetControlValue;
	interface.fGetControlValueProc = TPLText_GetControlValue;
	interface.fHandleEventProc[PLATE_EVENT_KeyPress] = TPLText_OnKeyPress;
	interface.fHandleEventProc[PLATE_EVENT_MouseMove] = TPLText_OnMouseMove;
	interface.fHandleEventProc[PLATE_EVENT_MouseDrag] = TPLText_OnMouseDrag;
	interface.fHandleEventProc[PLATE_EVENT_MouseDown] = TPLText_OnMouseDown;
	interface.fHandleEventProc[PLATE_EVENT_MouseUp] = TPLText_OnMouseUp;
	interface.fHandleEventProc[PLATE_EVENT_MouseWheel] = TPLText_OnMouseWheel;
	interface.fHandleEventProc[PLATE_EVENT_Click] = TPLText_OnClick;
	interface.fHandleEventProc[PLATE_EVENT_DblClick] = TPLText_OnDblClick;
	interface.fHandleEventProc[PLATE_EVENT_ContextMenu] = TPLText_OnContextMenu;
	TPLClass_SetInterface(in_cls, &interface);
}

static void
TPLText_SetShowScrollBar(TPLPlate self, TPLPlate in_scrollbar, slim_bool in_show)
{
	SLIM_ASSERT(TPLPlate_IsClassId(self, PLATE_CLASSID_TEXT));

	if (in_show){
		TPLPlate_SetVisible(in_scrollbar, slim_true);
		if (TPLPlate_IsShow(self))
			TPLPlate_Show(in_scrollbar, slim_true);
	}else{
		TPLPlate_Show(in_scrollbar, slim_false);
		TPLPlate_SetVisible(in_scrollbar, slim_false);
	}
}

#endif
